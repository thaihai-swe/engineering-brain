# **Lesson 54 — Event Sourcing & CQRS**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Dimension            | Scope                                                                              |
| -------------------- | ---------------------------------------------------------------------------------- |
| Lesson               | 54 of 104                                                                          |
| Phase                | 04 — Lesson 10 of 14                                                               |
| Previous lesson      | Distributed Indexing Architecture                                                  |
| Implementation       | BankDDS v0.9 → v0.10                                                               |
| Core topics          | Event stores, aggregate streams, CQRS, projection consistency, replay and recovery |
| Technologies         | C#/.NET, Python, SQL Server, PostgreSQL, MySQL, KurrentDB, Marten, Kafka, Azure    |
| Learning standard    | 16 sections                                                                        |
| Knowledge assessment | None                                                                               |

In Lesson 53, we developed persistent secondary-index projections and established the distinction between index soundness and completeness.

In Lesson 54, we extend these principles into a broader architectural model: **persisting authoritative domain events and deriving application state, query models and indexes from those events.**

The central engineering challenge is maintaining a durable, correctly ordered history while allowing independently maintained read models to recover, rebuild and evolve without compromising financial correctness.

## **1. Event sourcing and CQRS fundamentals**

### **1.1 State-oriented persistence**

Traditional applications persist the current state of an entity.

```sql
CREATE TABLE Accounts
(
    AccountId BIGINT PRIMARY KEY,
    BalanceMinor BIGINT NOT NULL,
    Version BIGINT NOT NULL
);
```

A deposit changes the current balance:

```sql
UPDATE Accounts
SET BalanceMinor = BalanceMinor + 5000,
    Version = Version + 1
WHERE AccountId = 1001;
```

The database may retain transaction logs, temporal history or audit records, but the application generally treats the current row as its authoritative domain state.

### **1.2 Event-oriented persistence**

Event sourcing persists the domain facts that caused state transitions.

### **Account event stream**

1. **AccountOpened**

   Version 1

   SGD 0
2. **MoneyDeposited**

   Version 2 · + SGD 1,000

   SGD 1,000
3. **MoneyWithdrawn**

   Version 3 · − SGD 250

   SGD 750
4. **MoneyDeposited**

   Version 4 · + SGD 500

   SGD 1,250

Reconstructed account balance

# **SGD 1,250.00**

The event stream is authoritative. The balance is derived from the ordered history.

### **1.3 State-oriented versus event-oriented persistence**

| Dimension                    | State-oriented              | Event sourced                       |
| ---------------------------- | --------------------------- | ----------------------------------- |
| Authoritative representation | Current state               | Domain event history                |
| Update mechanism             | INSERT/UPDATE/DELETE        | Append events                       |
| Historical reconstruction    | Requires additional history | Replay retained events              |
| Read performance             | Direct state access         | Usually requires projections        |
| Write validation             | Current transactional state | Reconstructed aggregate state       |
| Schema evolution             | Table migrations            | Event and projection evolution      |
| Auditability                 | Additional mechanisms       | Historical facts retained by design |
| Recovery                     | Backup and transaction logs | Backup, logs and event replay       |
| Complexity                   | Generally lower             | Generally higher                    |

Event sourcing does not eliminate the need for backups, database recovery, security controls or transaction isolation.

### **1.4 Commands, events and queries**

A command expresses an intention.

```plaintext
WithdrawMoney
    AccountId: A1001
    AmountMinor: 25000
```

An event records an accepted domain fact.

```plaintext
MoneyWithdrawn
    AccountId: A1001
    AmountMinor: 25000
```

A query retrieves information without intentionally changing domain state.

```plaintext
GetAccountBalance
    AccountId: A1001
```

| Message           | Meaning                              | Can be rejected?                |
| ----------------- | ------------------------------------ | ------------------------------- |
| Command           | Request to perform an action         | Yes                             |
| Domain event      | Accepted historical fact             | Not retroactively               |
| Query             | Request for information              | Can fail                        |
| Integration event | Published contract for other systems | Consumers may reject processing |

A rejected withdrawal command must not produce a successful `MoneyWithdrawn` event.

### **1.5 CQRS**

Command Query Responsibility Segregation separates the model used to validate and execute commands from the model used to answer queries.

\#chatgpt-mermaid-\_r_852\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_852\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_852\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_852\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_852\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_852\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_852\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_852\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_852\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_852\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_852\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_852\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_852\_ p{margin:0;}#chatgpt-mermaid-\_r_852\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_852\_ .label text,#chatgpt-mermaid-\_r_852\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .node rect,#chatgpt-mermaid-\_r_852\_ .node circle,#chatgpt-mermaid-\_r_852\_ .node ellipse,#chatgpt-mermaid-\_r_852\_ .node polygon,#chatgpt-mermaid-\_r_852\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .rough-node .label text,#chatgpt-mermaid-\_r_852\_ .node .label text,#chatgpt-mermaid-\_r_852\_ .image-shape .label,#chatgpt-mermaid-\_r_852\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_852\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .rough-node .label,#chatgpt-mermaid-\_r_852\_ .node .label,#chatgpt-mermaid-\_r_852\_ .image-shape .label,#chatgpt-mermaid-\_r_852\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_852\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_852\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_852\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_852\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_852\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_852\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_852\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_852\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_852\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_852\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_852\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_852\_ .icon-shape,#chatgpt-mermaid-\_r_852\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_852\_ .icon-shape p,#chatgpt-mermaid-\_r_852\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_852\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_852\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_852\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_852\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_852\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_852\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_852\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_852\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_852\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_852\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_852\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_852\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_852\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_852\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_852\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_852\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_852\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .node rect,#chatgpt-mermaid-\_r_852\_ .node circle,#chatgpt-mermaid-\_r_852\_ .node ellipse,#chatgpt-mermaid-\_r_852\_ .node polygon,#chatgpt-mermaid-\_r_852\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_852\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_852\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_852\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_852\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_852\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CommandCommand handlerDomain aggregateAuthoritative event storeProjection workerRead modelQueryQuery result

CQRS does not require separate databases, asynchronous messaging, microservices or event sourcing.

A single relational database can contain both command-oriented tables and query-oriented views.

### **1.6 Related architectural patterns**

| Pattern                   | Primary responsibility                     |
| ------------------------- | ------------------------------------------ |
| Event sourcing            | Authoritative domain history               |
| CQRS                      | Separation of command and query models     |
| Event-driven architecture | Communication through events               |
| CDC                       | Capture committed database changes         |
| Transactional outbox      | Reliably record publication intent         |
| Saga                      | Coordinate long-running business workflows |
| Materialized view         | Persist derived query results              |
| Audit log                 | Record relevant actions and evidence       |
| Temporal table            | Preserve historical row versions           |
| Message broker            | Transport and distribute messages          |

These patterns can complement each other, but they are not interchangeable.

### **1.7 When event sourcing is appropriate**

Event sourcing is particularly useful when historical domain decisions, reconstruction, multiple read models and complex lifecycle transitions are central requirements.

Examples include payment lifecycle management, trading orders, insurance claims, workflow orchestration and financial posting systems.

It is often unnecessary for simple reference-data administration, ordinary CRUD applications and systems with no meaningful historical reconstruction requirements.

## **2. Event streams, envelopes and aggregate architecture**

### **2.1 Event stream identity**

An event stream is an ordered sequence of events associated with a logical entity or aggregate.

```plaintext
account-A1001
    Revision 1: AccountOpened
    Revision 2: MoneyDeposited
    Revision 3: MoneyWithdrawn

payment-P2001
    Revision 1: PaymentCreated
    Revision 2: PaymentAuthorized
    Revision 3: PaymentSettled
```

The stream identity should remain stable throughout the aggregate's lifecycle.

### **2.2 Production event envelope**

A production-grade event envelope might look like this:

```json
{
  "eventId": "evt-000023",
  "eventType": "MoneyWithdrawn",
  "schemaVersion": 2,
  "streamId": "account-A1001",
  "streamRevision": 17,
  "globalPosition": 9823017,
  "commandId": "cmd-000008",
  "correlationId": "payment-P2001",
  "causationId": "evt-000022",
  "occurredAt": "2026-12-26T10:00:00Z",
  "recordedAt": "2026-12-26T10:00:01Z",
  "data": {
    "amountMinor": 25000,
    "currency": "SGD"
  }
}
```

| Attribute       | Responsibility                                  |
| --------------- | ----------------------------------------------- |
| Event ID        | Stable identity for an individual event         |
| Event type      | Domain meaning                                  |
| Schema version  | Payload interpretation                          |
| Stream ID       | Aggregate identity                              |
| Stream revision | Ordering within one aggregate                   |
| Global position | Position within a particular event-log ordering |
| Command ID      | Idempotent command execution                    |
| Correlation ID  | Related business workflow                       |
| Causation ID    | Message or event causing this event             |
| Occurred at     | Business occurrence time                        |
| Recorded at     | Persistence time                                |
| Data            | Domain-specific facts                           |

BankDDS v0.10 implements a smaller envelope containing event identity, stream identity, revision, global position, command identity, event kind and integer amount.

### **2.3 Stream revision versus global position**

A global position is meaningful only within its defined log or ordering domain.

A distributed event store with independently replicated partitions may have multiple independent offsets rather than one universal position.

### **2.4 Aggregate boundaries**

An aggregate is a domain consistency boundary.

For example, an account aggregate can enforce:

\\[ Balance\geq0 \\]

A payment aggregate can enforce:

\#chatgpt-mermaid-\_r_86p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_86p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_86p\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86p\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_86p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_86p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_86p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_86p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_86p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_86p\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_86p\_ p{margin:0;}#chatgpt-mermaid-\_r_86p\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_86p\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_86p\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86p\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_86p\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_86p\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_86p\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_86p\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86p\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_86p\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_86p\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_86p\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_86p\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_86p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_86p\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_86p\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_86p\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_86p\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_86p\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_86p\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_86p\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_86p\_ .cluster-label,#chatgpt-mermaid-\_r_86p\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_86p\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86p\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_86p\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_86p\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86p\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_86p\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_86p\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_86p\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_86p\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_86p\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_86p\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_86p\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_86p\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_86p\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_86p\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_86p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_86p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_86p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_86p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_86p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_86p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CreatedAuthorizedRejectedSettledCancelledReversed

A command attempting to settle a rejected payment must fail.

An aggregate should not be expanded merely to simplify query access. Large aggregates increase contention, reconstruction cost and transaction scope.

### **2.5 Aggregate reconstruction**

Given an initial state \\(S_0\\) and ordered events \\(e_1,\ldots,e_n\\):

\\[ S_i=Apply(S\_{i-1},e_i) \\]

Therefore:

\\[ S_n=Fold(S_0,[e_1,\ldots,e_n]) \\]

A deterministic reducer must produce the same state from the same supported event history.

```python
def reconstruct(events):
    balance = 0

    for event in events:
        if event["kind"] == "deposit":
            balance += event["amount"]
        elif event["kind"] == "withdraw":
            balance -= event["amount"]
        else:
            raise ValueError("Unknown event")

    return balance
```

A production reducer should also validate event versions, ordering, currency, domain invariants and supported event types.

### **2.6 Deterministic replay**

Replay must not depend on:

- Current wall-clock time.
- Random numbers generated during reconstruction.
- External service responses.
- Current exchange rates.
- Mutable configuration that changes historical interpretation.
- Unrecorded decisions made by an earlier software version.

For example, a historical currency conversion must retain the applied exchange rate rather than retrieve today's exchange rate during replay.

## **3. Mathematical foundations**

### **3.1 Event-store capacity**

Let:

\\[ \lambda_c=CommandsPerSecond \\]

\\[ E=AverageEventsPerCommand \\]

\\[ B=AverageEventBytes \\]

Logical ingestion bandwidth is:

\\[ R=\lambda_c EB \\]

For 10,000 commands/s, 2.5 events per command and 800 bytes per event:

\\[ R=10000\times2.5\times800 =20MB/s \\]

Daily logical event volume:

\\[ 20\times86400=1728GB \\]

Approximately 1.728 TB per day.

With replication factor 3, the modeled replicated logical volume is 5.184 TB/day, before compression, indexes and storage-engine overhead.

### **3.2 Interactive capacity model**

### **Event-store capacity calculator**

Commands per second

10,000

Average events per command2.5

Average event size

800 bytes

Replication factor

135

Retention period

30 days

Event ingestion

# **25,000**

events/s

Logical bandwidth

# **20.00 MB/s**

Daily logical storage

# **1.73 TB**

Replicated retained volume

# **155.52 TB**

Decimal storage units. Excludes compression, snapshots, indexes, backups, metadata and compaction overhead.

### **3.3 Aggregate reconstruction cost**

For an aggregate with \\(n\\) events:

\\[ T\_{replay}=T\_{fetch}+nC\_{apply} \\]

If a reducer processes one event in 5 microseconds, replaying 100,000 events consumes approximately 500 ms of reducer CPU time alone.

This is why indefinitely growing, frequently accessed aggregate streams require careful snapshot and aggregate-boundary design.

### **3.4 Snapshot interval selection**

Suppose a snapshot is created every \\(K\\) events.

Under uniformly distributed reconstruction points within a snapshot interval:

\\[ E[EventsReplayed]\approx\frac{K-1}{2} \\]

An illustrative amortized cost model is:

\\[ C(K)=\frac{rC_eK}{2}+\frac{wC_s}{K} \\]

Where \\(r\\) is reconstruction rate, \\(w\\) is event-write rate, \\(C_e\\) is event-application cost and \\(C_s\\) is snapshot-creation cost.

Differentiating gives an approximate optimum:

\\[ K^\*=\sqrt{\frac{2wC_s}{rC_e}} \\]

This simplified model excludes storage retrieval latency, cache hits and snapshot validation.

### **3.5 Projection backlog and catch-up**

Let \\(B(t)\\) be the number of unprocessed events.

\\[ \frac{dB}{dt}=\lambda-\mu \\]

Where \\(\lambda\\) is ingestion throughput and \\(\mu\\) is projection throughput.

When \\(\mu>\lambda\\):

\\[ T\_{catchup}=\frac{B_0}{\mu-\lambda} \\]

Example:

| Parameter               | Value             |
| ----------------------- | ----------------- |
| Existing backlog        | 50 million events |
| Incoming events         | 25,000/s          |
| Projection capacity     | 40,000/s          |
| Net catch-up rate       | 15,000/s          |
| Estimated catch-up time | 55.56 minutes     |

0M15M30M45M60M0102030405055.56

If the projection can process only 20,000 events/s, its backlog grows indefinitely while ingestion remains at 25,000 events/s.

### **3.6 Optimistic concurrency conflict probability**

Assume competing updates to one aggregate follow a Poisson process with rate \\(\lambda\\), and a command has a vulnerable read-to-commit interval \\(t\\).

An illustrative probability of at least one competing update is:

\\[ P(conflict)=1-e^{-\lambda t} \\]

For a 20 ms interval:

| Competing update rate | Modeled conflict probability |
| --------------------- | ---------------------------- |
| 1/s                   | 1.98%                        |
| 10/s                  | 18.13%                       |
| 50/s                  | 63.21%                       |
| 100/s                 | 86.47%                       |

This explains why optimistic concurrency works well for independently accessed aggregates but can perform poorly for extremely hot accounts.

### **3.7 Partition skew**

If one partition receives fraction \\(f\_{max}\\) of all events and can process \\(\mu_p\\) events/s:

\\[ \lambda\_{max}\leq\frac{\mu_p}{f\_{max}} \\]

For 16 partitions, each capable of 10,000 events/s:

| Distribution  | Hottest partition share | Cluster ceiling  |
| ------------- | ----------------------- | ---------------- |
| Uniform       | 6.25%                   | 160,000 events/s |
| Moderate skew | 20%                     | 50,000 events/s  |
| Severe skew   | 50%                     | 20,000 events/s  |

Adding partitions does not solve contention caused by one aggregate that must preserve sequential domain decisions.

### **3.8 Projection recovery time**

A complete rebuild has a lower bound:

\\[ T\_{rebuild}\geq\frac{N}{\mu} \\]

For one billion events processed at 50,000 events/s:

\\[ T\_{rebuild}\geq20000s\approx5.56h \\]

This excludes ongoing ingestion, index creation, validation and publication.

A projection recovery-time objective of 15 minutes cannot depend exclusively on replaying that entire history at the assumed throughput.

## **4. Transactional event-store internals**

### **4.1 Expected-version concurrency control**

Consider two commands operating on account A at revision 10.

Event storeCommand BCommand AEvent storeCommand BCommand A#chatgpt-mermaid-\_r_88i\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_88i\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88i\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_88i\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_88i\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_88i\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_88i\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_88i\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_88i\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_88i\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_88i\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_88i\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88i\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88i\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_88i\_ p{margin:0;}#chatgpt-mermaid-\_r_88i\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_88i\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88i\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_88i\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_88i\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_88i\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_88i\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_88i\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_88i\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_88i\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_88i\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88i\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_88i\_ .labelText,#chatgpt-mermaid-\_r_88i\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88i\_ .loopText,#chatgpt-mermaid-\_r_88i\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88i\_ .sectionTitle,#chatgpt-mermaid-\_r_88i\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_88i\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_88i\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_88i\_ .noteText,#chatgpt-mermaid-\_r_88i\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_88i\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88i\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88i\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_88i\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_88i\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_88i\_ .actor-man circle,#chatgpt-mermaid-\_r_88i\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_88i\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_88i\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_88i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_88i\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_88i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_88i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_88i\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_88i\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read streamRevision 10Read streamRevision 10Append expected revision 10Success, revision 11Append expected revision 10Version conflictReload and revalidate

Command B must reconstruct the new aggregate state and evaluate its business rules again.

Blindly retrying the original event with a higher expected version can violate domain invariants.

### **4.2 Atomic multi-event append**

One accepted command can produce multiple events.

```plaintext
Command: AuthorizePayment

Events:
    PaymentAuthorized
    FundsReserved
    AuthorizationRecorded
```

The append contract may require all events to commit together or none to commit.

A partial append could leave an impossible domain state.

Atomic append is a storage transaction property. It does not automatically guarantee that downstream consumers observe all events simultaneously.

### **4.3 Idempotent commands**

Event identity and command identity solve different problems.

| Identity           | Prevents                                               |
| ------------------ | ------------------------------------------------------ |
| Event ID           | Duplicate persistence of the same event identity       |
| Command ID         | Reexecution of the same accepted command               |
| Stream revision    | Conflicting events occupying the same stream position  |
| Business reference | Duplicate business operations within its defined scope |

A robust command registry stores the request fingerprint and original outcome.

```plaintext
CommandId → RequestFingerprint + CommittedResult
```

When a retry arrives:

- Identical command ID and identical fingerprint: return the original result.
- Identical command ID but different fingerprint: reject the conflicting reuse.
- New command ID: perform normal validation.

The idempotency check should occur before rejecting an expected-version mismatch, allowing a retry of an already committed command to recover its original result.

### **4.4 Unknown append outcome**

Event storeClientEvent storeClient#chatgpt-mermaid-\_r_891\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_891\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_891\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_891\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_891\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_891\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_891\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_891\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_891\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_891\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_891\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_891\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_891\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_891\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_891\_ p{margin:0;}#chatgpt-mermaid-\_r_891\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_891\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_891\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_891\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_891\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_891\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_891\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_891\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_891\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_891\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_891\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_891\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_891\_ .labelText,#chatgpt-mermaid-\_r_891\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_891\_ .loopText,#chatgpt-mermaid-\_r_891\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_891\_ .sectionTitle,#chatgpt-mermaid-\_r_891\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_891\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_891\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_891\_ .noteText,#chatgpt-mermaid-\_r_891\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_891\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_891\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_891\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_891\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_891\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_891\_ .actor-man circle,#chatgpt-mermaid-\_r_891\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_891\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_891\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_891\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_891\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_891\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_891\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_891\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_891\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_891\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transaction commitsOutcome unknownAppend command C100Response lostRetry identical C100Original committed result

A network timeout is not evidence of an aborted transaction.

This principle connects directly to distributed transaction recovery from Lesson 49.

### **4.5 Relational event-store schema**

A representative SQL Server schema:

```sql
CREATE TABLE dbo.Events
(
    Position BIGINT IDENTITY(1,1) NOT NULL,
    StreamId NVARCHAR(200) NOT NULL,
    Revision BIGINT NOT NULL,
    EventId UNIQUEIDENTIFIER NOT NULL,
    CommandId UNIQUEIDENTIFIER NOT NULL,
    EventType NVARCHAR(200) NOT NULL,
    SchemaVersion INT NOT NULL,
    Payload NVARCHAR(MAX) NOT NULL,
    RecordedAt DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    CONSTRAINT PK_Events
        PRIMARY KEY (Position),

    CONSTRAINT UQ_Events_StreamRevision
        UNIQUE (StreamId, Revision),

    CONSTRAINT UQ_Events_EventId
        UNIQUE (EventId),

    CONSTRAINT CK_Events_Payload
        CHECK (ISJSON(Payload) = 1)
);
```

A stream-head table can serialize competing appends:

```sql
CREATE TABLE dbo.StreamHeads
(
    StreamId NVARCHAR(200) PRIMARY KEY,
    Revision BIGINT NOT NULL
);
```

A conditional update within the same transaction:

```sql
UPDATE dbo.StreamHeads
SET Revision = Revision + @EventCount
WHERE StreamId = @StreamId
  AND Revision = @ExpectedRevision;

IF @@ROWCOUNT <> 1
    THROW 50001, 'Stream version conflict', 1;
```

The transaction must also insert all events and the command's idempotency record.

This example assumes that the stream-head row already exists. Stream creation requires a separate concurrency-safe initialization path.

### **4.6 The global-position trap**

An identity column or database sequence does not necessarily represent transaction commit order.

Consider:

```plaintext
Transaction A allocates position 100.
Transaction B allocates position 101.
Transaction B commits.
Consumer reads position 101 and checkpoints 101.
Transaction A commits position 100.
```

A naive consumer using:

```sql
WHERE Position > @Checkpoint
```

may permanently miss position 100.

Solutions include a commit-ordered change feed, serialized append allocation, appropriate log positions or an explicit protocol for tracking unresolved gaps.

BankDDS v0.10 uses SQLite `BEGIN IMMEDIATE`, which serializes its write transactions. This avoids that particular concurrent-allocation race within the implemented local store.

It does not establish globally ordered commits across distributed databases.

### **4.7 PostgreSQL implementation pattern**

```sql
CREATE TABLE events
(
    position BIGINT GENERATED ALWAYS AS IDENTITY
        PRIMARY KEY,

    stream_id TEXT NOT NULL,
    revision BIGINT NOT NULL,
    event_id UUID NOT NULL UNIQUE,
    command_id UUID NOT NULL,
    event_type TEXT NOT NULL,
    schema_version INTEGER NOT NULL,
    payload JSONB NOT NULL,

    UNIQUE (stream_id, revision)
);
```

A transaction can lock the stream-head row using:

```sql
SELECT revision
FROM stream_heads
WHERE stream_id = $1
FOR UPDATE;
```

The transaction then validates the expected revision, inserts the events, advances the stream head and commits.

PostgreSQL sequence allocation also must not be confused with commit ordering.

### **4.8 MySQL implementation pattern**

```sql
CREATE TABLE events
(
    position BIGINT NOT NULL AUTO_INCREMENT,
    stream_id VARCHAR(200) NOT NULL,
    revision BIGINT NOT NULL,
    event_id BINARY(16) NOT NULL,
    command_id BINARY(16) NOT NULL,
    event_type VARCHAR(200) NOT NULL,
    schema_version INT NOT NULL,
    payload JSON NOT NULL,

    PRIMARY KEY (position),
    UNIQUE KEY uq_stream_revision
        (stream_id, revision),
    UNIQUE KEY uq_event_id (event_id)
) ENGINE=InnoDB;
```

An InnoDB transaction can combine stream-head locking, event insertion and command registration.

As with SQL Server and PostgreSQL, an auto-increment position alone is insufficient to establish a safe commit-ordered subscription.

### **4.9 Distributed event-store architecture**

\#chatgpt-mermaid-\_r_8af\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8af\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8af\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8af\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8af\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8af\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8af\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8af\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8af\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8af\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8af\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8af\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8af\_ p{margin:0;}#chatgpt-mermaid-\_r_8af\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8af\_ .label text,#chatgpt-mermaid-\_r_8af\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .node rect,#chatgpt-mermaid-\_r_8af\_ .node circle,#chatgpt-mermaid-\_r_8af\_ .node ellipse,#chatgpt-mermaid-\_r_8af\_ .node polygon,#chatgpt-mermaid-\_r_8af\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .rough-node .label text,#chatgpt-mermaid-\_r_8af\_ .node .label text,#chatgpt-mermaid-\_r_8af\_ .image-shape .label,#chatgpt-mermaid-\_r_8af\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8af\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .rough-node .label,#chatgpt-mermaid-\_r_8af\_ .node .label,#chatgpt-mermaid-\_r_8af\_ .image-shape .label,#chatgpt-mermaid-\_r_8af\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8af\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8af\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8af\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8af\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8af\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8af\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8af\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8af\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8af\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8af\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8af\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8af\_ .icon-shape,#chatgpt-mermaid-\_r_8af\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8af\_ .icon-shape p,#chatgpt-mermaid-\_r_8af\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8af\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8af\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8af\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8af\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8af\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8af\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8af\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8af\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8af\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8af\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8af\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8af\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .node rect,#chatgpt-mermaid-\_r_8af\_ .node circle,#chatgpt-mermaid-\_r_8af\_ .node ellipse,#chatgpt-mermaid-\_r_8af\_ .node polygon,#chatgpt-mermaid-\_r_8af\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8af\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8af\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8af\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8af\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8af\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Command gatewayStream partition routerPartition A leaderPartition B leaderPartition C leaderReplicated log AReplicated log BReplicated log CProjection subscriptionsRead models

A stream should normally have one authoritative ordering domain.

Replication can protect that stream's committed history. Cross-stream transactions and global ordering require additional coordination.

Partitioned logs commonly preserve per-partition ordering rather than one total order across every event.

## **5. Snapshots, temporal history and schema evolution**

### **5.1 Snapshot architecture**

A snapshot is a derived representation of aggregate state at a particular revision.

A snapshot should contain the stream identity, revision, state representation, schema version and appropriate integrity evidence.

Snapshots normally remain subordinate to the authoritative event history.

### **5.2 Snapshot validation**

A snapshot must not silently replace authoritative history if its state is corrupt or belongs to another stream.

Validation can include:

| Check                   | Purpose                             |
| ----------------------- | ----------------------------------- |
| Stream identity         | Prevent cross-stream reuse          |
| Revision boundary       | Prevent invalid or future snapshots |
| Schema version          | Select compatible deserializer      |
| Checksum                | Detect accidental corruption        |
| History-prefix evidence | Bind snapshot to event history      |
| Domain invariants       | Detect invalid reconstructed state  |

BankDDS v0.10 deliberately validates its snapshot by replaying the associated historical prefix.

This provides an educational correctness check, but sacrifices the principal performance benefit of snapshots. It is not a production snapshot acceleration implementation.

### **5.3 Event schema evolution**

Suppose version 1 of an event contains:

```json
{
  "type": "MoneyDeposited",
  "version": 1,
  "amount": 10000
}
```

Version 2 introduces explicit currency:

```json
{
  "type": "MoneyDeposited",
  "version": 2,
  "amountMinor": 10000,
  "currency": "SGD"
}
```

An upcaster transforms an older representation into a currently supported representation.

```python
def upcast(event):
    if event["version"] == 1:
        return {
            "type": event["type"],
            "version": 2,
            "amountMinor": event["amount"],
            "currency": "SGD"
        }

    return event
```

The default currency is valid only if historical version-1 events were guaranteed to represent SGD. Otherwise, the upcaster would fabricate financial information.

### **5.4 Evolution strategies**

| Strategy                  | Characteristics                                         |
| ------------------------- | ------------------------------------------------------- |
| Additive fields           | Compatible when consumers handle missing fields         |
| Explicit event versions   | Preserve different historical interpretations           |
| Upcasting                 | Transform older representations during reading          |
| Version-specific reducers | Preserve historical application semantics               |
| New event types           | Appropriate for genuinely different domain facts        |
| Controlled migration      | Requires governed evidence and compatibility validation |

Never reinterpret an old financial event merely because current business rules have changed.

### **5.5 Compensating events**

An incorrect historical posting should normally be corrected through another authorized event.

```plaintext
Position 100: PaymentPosted, SGD 100
Position 101: PaymentReversed, SGD 100
Position 102: PaymentPosted, SGD 90
```

The resulting net effect is SGD 90, while the original mistake and its correction remain visible.

Compensation is not equivalent to database rollback. The original transaction happened, and downstream systems may already have acted upon it.

### **5.6 Temporal and bitemporal queries**

Event position, recorded time and business-effective time are distinct.

Example:

| Event      | Effective date | Recorded date | Amount |
| ---------- | -------------- | ------------- | ------ |
| Deposit    | Dec 20         | Dec 20        | +100   |
| Adjustment | Dec 20         | Dec 26        | −10    |

On December 21, the system knew about a balance of 100.

After recording the adjustment on December 26, the corrected effective balance for December 21 may be 90.

Bitemporal modeling distinguishes:

- **Valid time:** When a fact applies in the business domain.
- **Transaction time:** When the system recorded or knew the fact.

An event store does not automatically provide bitemporal semantics. Those semantics must be explicitly represented and implemented.

### **5.7 Retention and immutability**

Append-only application behavior does not guarantee tamper-proof storage.

Privileged database administrators, compromised services or faulty maintenance scripts may still modify underlying records.

Production controls can include restricted database permissions, immutable backup policies, independent audit evidence, signed records and externally anchored hash chains.

A hash chain without a trusted external anchor does not prevent an attacker with full write access from rewriting the entire chain.

## **6. CQRS projection architecture and consistency**

### **6.1 One history, multiple read models**

Each projection may have a different schema, storage engine, partitioning strategy and freshness requirement.

### **6.2 Projection checkpoint**

A checkpoint identifies the event-log boundary processed by a projection.

```plaintext
Event-store head:       1,000,000
Balance checkpoint:       999,950
Payment checkpoint:       998,000
Audit checkpoint:       1,000,000
```

Each projection has independent progress.

For contiguous positions in one log:

\\[ Lag\_{positions}=Head-Checkpoint \\]

When positions contain gaps, the numerical difference is not necessarily the number of pending events.

### **6.3 The checkpoint atomicity problem**

A projection processes event E100:

```plaintext
1. Increase balance by 500.
2. Save checkpoint 100.
```

If these operations commit independently, two failure windows appear.

| Failure window                        | Consequence                       |
| ------------------------------------- | --------------------------------- |
| Balance updated, checkpoint not saved | Replay may increase balance twice |
| Checkpoint saved, balance not updated | Event may be permanently skipped  |

The safest local design stores the projection update and checkpoint in one transaction.

Projection databaseProjection workerProjection databaseProjection worker#chatgpt-mermaid-\_r_8bi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8bi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8bi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8bi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8bi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8bi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8bi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8bi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8bi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8bi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8bi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8bi\_ p{margin:0;}#chatgpt-mermaid-\_r_8bi\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_8bi\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8bi\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8bi\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8bi\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8bi\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8bi\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8bi\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8bi\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8bi\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8bi\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8bi\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_8bi\_ .labelText,#chatgpt-mermaid-\_r_8bi\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8bi\_ .loopText,#chatgpt-mermaid-\_r_8bi\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8bi\_ .sectionTitle,#chatgpt-mermaid-\_r_8bi\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8bi\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_8bi\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8bi\_ .noteText,#chatgpt-mermaid-\_r_8bi\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8bi\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8bi\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8bi\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8bi\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8bi\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8bi\_ .actor-man circle,#chatgpt-mermaid-\_r_8bi\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_8bi\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8bi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8bi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8bi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin transactionApply event E100Save checkpoint 100CommitSuccess

If the event source and projection target are separate systems, the worker can still achieve atomic local effects by storing its deduplication record or checkpoint alongside the target update.

It cannot generally guarantee atomic external side effects without an additional protocol.

### **6.4 Inbox deduplication**

For a message-driven projection:

```sql
CREATE TABLE ProjectionInbox
(
    ConsumerName VARCHAR(200) NOT NULL,
    EventId VARCHAR(200) NOT NULL,
    PRIMARY KEY (ConsumerName, EventId)
);
```

A consumer transaction should insert the inbox record and update the projection together.

If the inbox insertion detects a duplicate, the consumer can avoid applying the same event again.

Deduplication does not solve out-of-order delivery. A withdrawal arriving before its preceding deposit may still require buffering, sequencing or stream-version checks.

### **6.5 Delta versus absolute-state projections**

Suppose a deposit event increases a balance by 100.

A delta projection performs:

```plaintext
Balance = Balance + 100
```

Duplicate application produces an incorrect result.

An absolute-state projection performs:

```plaintext
Balance = 700
Version = 17
```

Repeating the same version and value can be idempotent.

However, an older absolute-state update must not overwrite a newer one.

A production conditional update might require:

```sql
UPDATE AccountReadModel
SET BalanceMinor = @Balance,
    Revision = @Revision
WHERE AccountId = @AccountId
  AND Revision < @Revision;
```

Conflicting values at the same revision should be detected rather than silently accepted.

### **6.6 Read-your-writes consistency**

A command response can include a committed position or stream revision.

```json
{
  "status": "Committed",
  "streamRevision": 17,
  "eventPosition": 9823017
}
```

A subsequent query can request a projection that has reached that boundary.

Possible strategies:

| Strategy                | Behavior                                             |
| ----------------------- | ---------------------------------------------------- |
| Wait for watermark      | Block until the projection catches up or timeout     |
| Authoritative fallback  | Read directly from the event store or command model  |
| Session overlay         | Combine known committed changes with projected state |
| Explicit pending status | Return a clear freshness indication                  |
| Synchronous projection  | Update the read model in the command transaction     |

A timeout while waiting for a projection must not change a committed command into a failed command.

### **6.7 Projection rebuild**

A production shadow rebuild should follow a lifecycle:

\#chatgpt-mermaid-\_r_8cg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8cg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8cg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8cg\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8cg\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8cg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8cg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8cg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8cg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8cg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8cg\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8cg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8cg\_ p{margin:0;}#chatgpt-mermaid-\_r_8cg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8cg\_ .label text,#chatgpt-mermaid-\_r_8cg\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .node rect,#chatgpt-mermaid-\_r_8cg\_ .node circle,#chatgpt-mermaid-\_r_8cg\_ .node ellipse,#chatgpt-mermaid-\_r_8cg\_ .node polygon,#chatgpt-mermaid-\_r_8cg\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .rough-node .label text,#chatgpt-mermaid-\_r_8cg\_ .node .label text,#chatgpt-mermaid-\_r_8cg\_ .image-shape .label,#chatgpt-mermaid-\_r_8cg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8cg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .rough-node .label,#chatgpt-mermaid-\_r_8cg\_ .node .label,#chatgpt-mermaid-\_r_8cg\_ .image-shape .label,#chatgpt-mermaid-\_r_8cg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8cg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8cg\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8cg\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8cg\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8cg\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8cg\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8cg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8cg\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8cg\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8cg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8cg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8cg\_ .icon-shape,#chatgpt-mermaid-\_r_8cg\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8cg\_ .icon-shape p,#chatgpt-mermaid-\_r_8cg\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8cg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8cg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8cg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8cg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8cg\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8cg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8cg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8cg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8cg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8cg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8cg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8cg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8cg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8cg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8cg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8cg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .node rect,#chatgpt-mermaid-\_r_8cg\_ .node circle,#chatgpt-mermaid-\_r_8cg\_ .node ellipse,#chatgpt-mermaid-\_r_8cg\_ .node polygon,#chatgpt-mermaid-\_r_8cg\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8cg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8cg\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8cg\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8cg\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8cg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Create projection generationV2Replay historical eventsCatch up to current headValidate against authoritativehistoryValidation passedPublish generation V2Retire generation V1 safelyNoYes

This avoids exposing an empty or partially reconstructed read model to users.

BankDDS v0.10 instead implements an in-place rebuild with an explicit sequential maintenance assumption.

### **6.8 Poison events**

A poison event repeatedly fails projection processing.

Causes include unsupported schemas, corrupted payloads, invalid domain transitions and software defects.

For a financial projection, skipping the event and advancing the checkpoint may create permanent incompleteness.

A safe response is to stop the affected ordering domain, retain the event and failure evidence, repair the consumer, replay and reconcile.

A dead-letter queue is a diagnostic and recovery mechanism, not automatic permission to omit financial events.

## **7. Distributed subscriptions and event processing**

### **7.1 Subscription models**

An event store can expose several consumption models.

| Subscription             | Behavior                                       |
| ------------------------ | ---------------------------------------------- |
| Historical replay        | Read events from a specified starting position |
| Catch-up subscription    | Replay history and transition to live events   |
| Persistent subscription  | Maintain durable consumer progress             |
| Competing consumers      | Distribute processing across workers           |
| Partitioned subscription | Assign independent ordering domains            |
| Filtered subscription    | Deliver selected event types or streams        |

A catch-up subscription must avoid a gap between historical replay and live delivery.

### **7.2 Historical-to-live transition**

Event storeProjectionEvent storeProjection#chatgpt-mermaid-\_r_8d4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8d4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8d4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8d4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8d4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8d4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8d4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8d4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8d4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8d4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8d4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8d4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8d4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8d4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8d4\_ p{margin:0;}#chatgpt-mermaid-\_r_8d4\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_8d4\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8d4\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8d4\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_8d4\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8d4\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8d4\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8d4\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8d4\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8d4\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_8d4\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8d4\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_8d4\_ .labelText,#chatgpt-mermaid-\_r_8d4\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8d4\_ .loopText,#chatgpt-mermaid-\_r_8d4\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8d4\_ .sectionTitle,#chatgpt-mermaid-\_r_8d4\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_8d4\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_8d4\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8d4\_ .noteText,#chatgpt-mermaid-\_r_8d4\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_8d4\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8d4\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8d4\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_8d4\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_8d4\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_8d4\_ .actor-man circle,#chatgpt-mermaid-\_r_8d4\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_8d4\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8d4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8d4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8d4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8d4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8d4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8d4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8d4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Read committed high watermark HReplay checkpoint through HHistorical eventsPersist projection and checkpointSubscribe from H exclusivelySubsequent committed events

The event store must retain events after H while the historical replay runs.

An alternative implementation subscribes first, buffers live events and then catches up from historical storage.

Both approaches require careful handling of duplicates and retention boundaries.

### **7.3 Partitioned checkpoint vectors**

For a partitioned event store, a single scalar checkpoint may be insufficient.

```json
{
  "partition-0": 10023,
  "partition-1": 9088,
  "partition-2": 11092,
  "partition-3": 7501
}
```

The projection has processed a different position in each partition.

A checkpoint vector \\(C\\) covers a required position vector \\(R\\) when:

\\[ C\succeq R \iff \forall i,\ C_i\geq R_i \\]

This resembles the componentwise comparison introduced in Lesson 46.

However, a vector of consumed offsets does not automatically establish a transactionally consistent cross-partition snapshot.

### **7.4 Parallel processing and ordering**

Events belonging to different aggregates can often be processed concurrently.

Events belonging to the same aggregate usually require sequential processing.

```plaintext
Worker 1: A1 → A2 → A3
Worker 2: B1 → B2 → B3
Worker 3: C1 → C2 → C3
```

A common routing function is:

\\[ Worker=Hash(StreamId)\bmod P \\]

Changing the number of workers can change ownership. Rebalancing must prevent obsolete workers from continuing to write after ownership transfers.

### **7.5 Contiguous checkpoint advancement**

Suppose a worker processes these positions concurrently:

| Position | Status    |
| -------- | --------- |
| 101      | Completed |
| 102      | Failed    |
| 103      | Completed |
| 104      | Completed |

The safe contiguous checkpoint is 101.

Advancing it to 104 would incorrectly declare event 102 processed.

A production parallel consumer may maintain a completed-position set and advance its checkpoint only when every preceding required event has completed.

### **7.6 Delivery guarantees**

| Guarantee                       | Interpretation                                            |
| ------------------------------- | --------------------------------------------------------- |
| At-most-once delivery           | An event may be lost but is not intentionally redelivered |
| At-least-once delivery          | An event may be delivered multiple times                  |
| Exactly-once local effect       | Deduplication and mutation share an atomic boundary       |
| Exactly-once distributed effect | Requires an explicitly established end-to-end protocol    |

A broker's exactly-once feature does not automatically make a downstream bank transfer, email, HTTP request or database mutation exactly once.

### **7.7 Event sourcing versus CDC**

| Dimension             | Event sourcing      | CDC                                  |
| --------------------- | ------------------- | ------------------------------------ |
| Source                | Domain events       | Committed database changes           |
| Meaning               | Business facts      | Storage-level or row-level mutations |
| Authoritative history | Domain event stream | Usually the source database          |
| Typical payload       | PaymentAuthorized   | Row updated                          |
| Reconstruction        | Domain reducer      | Row-state reconstruction             |
| Producer              | Domain application  | Database or connector                |
| Primary use           | Domain persistence  | Data integration and replication     |

A CDC record might report:

```json
{
  "operation": "UPDATE",
  "before": {"status": "PENDING"},
  "after": {"status": "AUTHORIZED"}
}
```

A domain event might report:

```json
{
  "type": "PaymentAuthorized",
  "authorizationId": "AUTH-100",
  "policyVersion": 7
}
```

The domain event can retain business context that is not recoverable from a row mutation alone.

Lesson 55 will investigate CDC internals in greater depth.

### **7.8 Transactional outbox integration**

\#chatgpt-mermaid-\_r_8du\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8du\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8du\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8du\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8du\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8du\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8du\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8du\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8du\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8du\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8du\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8du\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8du\_ p{margin:0;}#chatgpt-mermaid-\_r_8du\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8du\_ .label text,#chatgpt-mermaid-\_r_8du\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .node rect,#chatgpt-mermaid-\_r_8du\_ .node circle,#chatgpt-mermaid-\_r_8du\_ .node ellipse,#chatgpt-mermaid-\_r_8du\_ .node polygon,#chatgpt-mermaid-\_r_8du\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .rough-node .label text,#chatgpt-mermaid-\_r_8du\_ .node .label text,#chatgpt-mermaid-\_r_8du\_ .image-shape .label,#chatgpt-mermaid-\_r_8du\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8du\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .rough-node .label,#chatgpt-mermaid-\_r_8du\_ .node .label,#chatgpt-mermaid-\_r_8du\_ .image-shape .label,#chatgpt-mermaid-\_r_8du\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8du\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8du\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8du\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8du\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8du\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8du\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8du\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8du\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8du\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8du\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8du\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8du\_ .icon-shape,#chatgpt-mermaid-\_r_8du\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8du\_ .icon-shape p,#chatgpt-mermaid-\_r_8du\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8du\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8du\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8du\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8du\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8du\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8du\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8du\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8du\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8du\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8du\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8du\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8du\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8du\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8du\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8du\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8du\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .node rect,#chatgpt-mermaid-\_r_8du\_ .node circle,#chatgpt-mermaid-\_r_8du\_ .node ellipse,#chatgpt-mermaid-\_r_8du\_ .node polygon,#chatgpt-mermaid-\_r_8du\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8du\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8du\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8du\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8du\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8du\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CommandDatabase transactionDomain eventsOutbox recordsPublisherMessage brokerConsumer inboxConsumer transaction

The domain events and outbox records commit atomically.

The publisher may deliver a message more than once if it crashes after publication but before marking the outbox record complete.

Consumers therefore need appropriate idempotency controls.

### **7.9 Domain events versus integration events**

Publishing every internal domain event directly to external consumers creates unnecessary coupling.

A domain event may contain sensitive attributes, internal implementation details or schemas that evolve frequently.

An integration event should be an explicitly governed external contract.

```plaintext
Internal domain event:
    PaymentAuthorizationEvaluated

External integration event:
    PaymentAuthorizedV2
```

The transformation between them should preserve causation, correlation and business identity.

## **8. Cross-platform event-store architecture**

### **8.1 KurrentDB / EventStoreDB**

KurrentDB is a purpose-built event-store technology centered on streams, append operations, stream revisions and subscriptions.

Its architectural concepts include expected-revision concurrency, stream reads, global-log reads and persistent subscriptions.

It is a natural candidate when event sourcing is a primary persistence model rather than an auxiliary audit mechanism.

### **8.2 Marten**

Marten provides event-sourcing and document-persistence capabilities over PostgreSQL.

Representative architectural capabilities include aggregate reconstruction, event streams, inline projections, asynchronous projections and projection rebuilding.

The relational foundation allows event persistence and supported document mutations to participate in local PostgreSQL transactions.

### **8.3 SQL Server**

SQL Server can implement an event store using relational tables, transactional stream-head updates, unique constraints and command registries.

Additional features such as temporal tables, CDC and Service Broker can complement the architecture.

They do not independently turn an ordinary relational model into an event-sourced domain model.

### **8.4 PostgreSQL**

PostgreSQL provides a strong foundation for a custom event store through:

- ACID transactions and MVCC.
- Unique constraints.
- JSONB payloads.
- Row-level locking.
- Table partitioning.
- Logical decoding.
- Transactional projection tables.

A major engineering consideration is establishing a safe subscription position that reflects committed visibility rather than naive sequence allocation.

### **8.5 MySQL**

MySQL InnoDB provides transactional persistence, row-level locking, JSON storage and binary-log-based change capture.

A custom event store can use InnoDB transactions to atomically append events and update stream revisions.

Binary-log positions and GTIDs may support integration pipelines, but their semantics differ from domain stream revisions.

### **8.6 Kafka**

Apache Kafka provides durable partitioned event logs, consumer groups, offsets and replay.

Kafka is particularly useful for distributing event streams and maintaining downstream projections.

However, using Kafka as an authoritative domain event store requires additional design.

| Requirement               | Kafka consideration                                  |
| ------------------------- | ---------------------------------------------------- |
| Aggregate ordering        | Partition consistently by aggregate identity         |
| Expected-version append   | Not a native general-purpose aggregate CAS operation |
| Stream reconstruction     | Requires suitable retention and access strategy      |
| Multi-event transactions  | Supported within Kafka's transaction boundaries      |
| External database effects | Require additional coordination                      |
| Long-term history         | Must explicitly configure retention and archival     |
| Aggregate lookup          | May require a separate index or state store          |

Kafka can be part of an event-sourced architecture, but it is not automatically equivalent to a purpose-built transactional aggregate store.

### **8.7 Azure Event Hubs**

Azure Event Hubs is a partitioned event-streaming service suited to high-volume ingestion and replay within its configured retention model.

It is useful for integration events, telemetry and projection pipelines.

Authoritative aggregate-version checks and financial transaction invariants normally require another transactional component.

### **8.8 Azure Service Bus**

Azure Service Bus provides enterprise messaging capabilities such as queues, topics, subscriptions, sessions and dead-letter handling.

It is appropriate for workflow coordination and reliable message delivery.

A completed queue message is not necessarily retained as permanent authoritative domain history.

### **8.9 Azure Cosmos DB**

Cosmos DB can support event-oriented persistence using append-only documents and partition-scoped transactional batches.

An aggregate's events and stream metadata can be colocated under a common logical partition key.

The change feed can support downstream projections.

Cross-partition financial transactions require careful attention to the service's actual transaction scope.

### **8.10 DynamoDB**

DynamoDB can model event streams using:

```plaintext
Partition key: AggregateId
Sort key: Revision
```

Conditional writes and transactions can support expected-version checks and atomic mutations within supported service limits.

DynamoDB Streams can distribute committed changes to projection consumers.

Applications must account for retention, transaction limits, stream ordering and eventual consistency of secondary indexes.

### **8.11 Distributed SQL event stores**

CockroachDB, Spanner and similar distributed transactional databases can provide a relational foundation for event-store implementations.

The database may coordinate replicated transactions across partitions.

The application still needs to define:

- Aggregate identity and version semantics.
- Command idempotency.
- Event ordering and subscription boundaries.
- Projection correctness.
- Domain invariants.

Distributed ACID is a useful foundation, not a replacement for domain architecture.

### **8.12 Consolidated comparison**

| Technology      | Primary strength                         | Event-store suitability               |
| --------------- | ---------------------------------------- | ------------------------------------- |
| KurrentDB       | Native streams and subscriptions         | Purpose-built                         |
| Marten          | .NET event sourcing over PostgreSQL      | Strong application-level framework    |
| SQL Server      | Enterprise relational transactions       | Custom implementation                 |
| PostgreSQL      | Transactional and extensible persistence | Custom implementation                 |
| MySQL           | Transactional storage and binary logs    | Custom implementation                 |
| Kafka           | Partitioned durable event streaming      | Requires aggregate-specific design    |
| Event Hubs      | High-throughput streaming                | Integration and projection transport  |
| Service Bus     | Reliable enterprise messaging            | Workflow and integration              |
| Cosmos DB       | Partition-scoped document transactions   | Partition-oriented event store        |
| DynamoDB        | Conditional writes and key-value scaling | Custom partition-oriented event store |
| Distributed SQL | Distributed transactional persistence    | Custom distributed event store        |

These comparisons describe architectural characteristics. Current release-specific capabilities, service limits and licensing were not live-verified in this lesson.

## **9. Source-code investigation**

### **9.1 Representative upstream investigation targets**

| Repository | Investigation area                                                |
| ---------- | ----------------------------------------------------------------- |
| KurrentDB  | Stream append, expected revisions, transaction log, subscriptions |
| Marten     | Event graph, aggregate loading, projection daemon                 |
| PostgreSQL | Transaction commit, WAL, logical decoding                         |
| MySQL      | InnoDB transactions, binary log, group commit                     |
| Kafka      | Partition log, producer transactions, consumer offsets            |
| SQLite     | Pager, transaction journal, WAL and B-tree implementation         |
| Debezium   | Source offsets, transaction metadata, snapshot processing         |

### **9.2 Representative source paths**

```plaintext
PostgreSQL
├── src/backend/access/transam/
├── src/backend/replication/logical/
└── src/backend/storage/

MySQL
├── storage/innobase/trx/
├── storage/innobase/log/
└── sql/binlog.cc

SQLite
├── src/pager.c
├── src/btree.c
├── src/wal.c
└── src/vdbe.c
```

These are source-investigation entry points, not verified call graphs for a specific release.

### **9.3 Event append investigation**

Trace the following responsibilities in a production event-store implementation:

```plaintext
Append request
    → Request validation
    → Stream identity resolution
    → Expected-version validation
    → Event serialization
    → Duplicate identity detection
    → Transaction construction
    → Persistent commit
    → Replication acknowledgement
    → Committed position returned
```

The important question is where each guarantee becomes authoritative.

For example, expected-version validation must be protected against concurrent changes until the append commits.

### **9.4 Projection investigation**

```plaintext
Subscription
    → Read committed events
    → Deserialize and upcast
    → Determine projection target
    → Apply deterministic reducer
    → Persist read model
    → Persist checkpoint
    → Acknowledge processing
```

Investigate whether the projection and checkpoint share a transaction and whether processing is safe after duplicate delivery.

### **9.5 Actual inherited implementation inspection**

For BankDDS v0.10, I accessed and extracted the actual `bankdds_v09.zip` archive.

The inherited implementation provides the following integration boundaries:

| Module                 | Integration responsibility                     |
| ---------------------- | ---------------------------------------------- |
| `storage.py`           | Persistent integer-valued primary storage      |
| `indexing.py`          | Local/global secondary-index projections       |
| `sharding.py`          | Partition routing and placement                |
| `distributed_query.py` | Materialized distributed query tables          |
| `transactions.py`      | Inherited educational transaction coordination |
| `raft.py`              | Inherited educational consensus implementation |

The new implementation directly uses the inherited index, storage and query interfaces.

It does not integrate SQLite event commits into the inherited Raft or distributed transaction protocols.

No external upstream database-engine repository was downloaded, compiled or audited.

## **10. Build from scratch — BankDDS v0.10**

### **10.1 Actual implementation deliverable**

**BankDDS v0.10 — Persistent Event Store & CQRS**

Download complete BankDDS v0.10 package

Built from the actual BankDDS v0.9 archive

Complete regression suite

# **139 / 139**

Actual test runtime

# **3.508 s**

Inherited tests passed

# **123**

New tests passed

# **16**

All 36 inherited files preserved byte-for-byte

Actual SQLite transactional persistence

Inherited LSM, index and query integration

40-file ZIP archive integrity verified

### **10.2 Implementation scope**

| Capability                            | Status          |
| ------------------------------------- | --------------- |
| Persistent event store                | Implemented     |
| Stable stream identity                | Implemented     |
| Stream revisions                      | Implemented     |
| Stable event IDs                      | Implemented     |
| Stable command IDs                    | Implemented     |
| Local global event positions          | Implemented     |
| Expected-version concurrency          | Implemented     |
| Atomic multi-event append             | Implemented     |
| Idempotent command retry              | Implemented     |
| Conflicting command detection         | Implemented     |
| Deterministic replay                  | Implemented     |
| Persistent snapshots                  | Implemented     |
| Snapshot validation                   | Implemented     |
| Persistent projection checkpoints     | Implemented     |
| Atomic local projection processing    | Implemented     |
| Projection rebuild                    | Implemented     |
| Independent balance reconciliation    | Implemented     |
| Persistent LSM projection export      | Implemented     |
| Secondary-index integration           | Implemented     |
| Distributed query integration         | Implemented     |
| Nonnegative account balance invariant | Implemented     |
| Double-entry ledger                   | Not implemented |
| Multi-stream atomic transfer          | Not implemented |
| Replicated event-store durability     | Not implemented |
| External projection atomicity         | Not implemented |
| Shadow projection publication         | Not implemented |
| Event schema upcasting                | Theory only     |
| Bitemporal history                    | Theory only     |

### **10.3 Package structure**

```plaintext
bankdds_v10/
├── All 36 inherited v0.9 files
├── event_store.py
├── test_event_store.py
├── README-v10.md
└── regression-v10.txt
```

### **10.4 Actual implementation architecture**

The architecture contains two deliberately different consistency boundaries:

1. The local SQLite event store and transactional balance projection.
2. The external LSM and secondary-index projections, which are independently persistent but not atomically updated with SQLite.

### **10.5 Why SQLite was selected**

The existing BankDDS LSM engine supports individually durable integer mutations but does not provide the atomic multi-key transaction mechanism needed for the event-store contract.

SQLite provides a practical educational foundation for:

| Requirement                    | Mechanism                          |
| ------------------------------ | ---------------------------------- |
| Atomic append                  | Local database transaction         |
| Unique event identity          | Unique constraint                  |
| Stream revision uniqueness     | Composite unique constraint        |
| Command deduplication          | Primary-key command registry       |
| Projection atomicity           | Shared transaction with checkpoint |
| Restart persistence            | Database file                      |
| Concurrent write serialization | `BEGIN IMMEDIATE`                  |

This was an implementation decision made to establish actual local transactional behavior without rewriting inherited modules.

The result is a local transactional event store, not a distributed replicated event store.

### **10.6 Actual transaction implementation**

```python
@contextmanager
def tx(self):
    c = sqlite3.connect(
        self.path,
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

`BEGIN IMMEDIATE` acquires a write transaction before performing validation and mutations.

This serializes competing writers to the same database.

The trade-off is limited write concurrency. Even the implemented read methods use this transaction helper, which unnecessarily serializes readers with writers.

The code does not explicitly configure SQLite WAL mode.

### **10.7 Actual persistent schema**

The event-store schema contains five tables.

| Table        | Purpose                                   |
| ------------ | ----------------------------------------- |
| `events`     | Authoritative append-only domain events   |
| `commands`   | Command fingerprints and original results |
| `snapshots`  | Validated aggregate snapshots             |
| `checkpoint` | Persistent projection progress            |
| `balances`   | Materialized account balances             |

The actual event table is equivalent to:

```sql
CREATE TABLE IF NOT EXISTS events
(
    pos INTEGER PRIMARY KEY,
    stream TEXT NOT NULL,
    revision INTEGER NOT NULL,
    eid TEXT UNIQUE NOT NULL,
    kind TEXT NOT NULL,
    amount INTEGER NOT NULL,
    command TEXT NOT NULL,

    UNIQUE(stream, revision)
);
```

The uniqueness constraints protect event identity and stream-revision identity.

Immutability is enforced by the application append API, not by database triggers or privileged access restrictions.

### **10.8 Actual financial reducer**

```python
def evolve(balance, kind, amount):
    if type(amount) is not int or amount <= 0:
        raise ValueError("amount")

    if kind not in ("deposit", "withdraw"):
        raise ValueError("kind")

    b = (
        balance + amount
        if kind == "deposit"
        else balance - amount
    )

    if not 0 <= b < 2**63:
        raise ValueError("balance invariant")

    return b
```

The implemented invariant is:

\\[ 0\leq Balance<2^{63} \\]

The reducer rejects negative amounts, unsupported event kinds, overdrafts and balances outside the signed 64-bit positive range.

It does not model currencies, account opening, account closure, credit limits, reservations or double-entry accounting.

### **10.9 Actual deterministic replay**

```python
def fold(self, rows):
    b = 0

    for i, (r, k, a) in enumerate(rows, 1):
        if r != i:
            raise ValueError("revision gap")

        b = evolve(b, k, a)

    return b
```

Events must have contiguous revisions beginning at 1.

The aggregate's initial balance is zero.

The result is deterministic for the supported event kinds and valid history.

### **10.10 Actual canonical command fingerprint**

```python
def canonical(x):
    return json.dumps(
        x,
        sort_keys=True,
        separators=(",", ":"),
        allow_nan=False
    )

def digest(x):
    return hashlib.sha256(
        canonical(x).encode()
    ).hexdigest()
```

The append request fingerprint includes:

```python
fp = digest([
    stream,
    expected,
    events
])
```

A retry must retain the same stream identity, expected revision, event IDs, event types, amounts and event ordering.

Changing any of these fields changes the request fingerprint.

This is an exact append-request idempotency contract, not a generalized semantic business-command equivalence mechanism.

### **10.11 Actual append transaction**

The core transaction is:

```python
with self.tx() as c:
    old = c.execute(
        """
        SELECT fingerprint, result
        FROM commands
        WHERE id=?
        """,
        (command,)
    ).fetchone()

    if old:
        if old[0] != fp:
            raise Conflict("command reuse")

        return tuple(json.loads(old[1]))

    rows = self.history(c, stream)

    if len(rows) != expected:
        raise Conflict("expected revision")

    b = self.fold(rows)
    positions = []

    for i, (eid, k, a) in enumerate(
        events,
        expected + 1
    ):
        b = evolve(b, k, a)

        positions.append(
            c.execute(
                """
                INSERT INTO events
                    (stream, revision, eid,
                     kind, amount, command)
                VALUES (?, ?, ?, ?, ?, ?)
                """,
                (stream, i, eid, k, a, command)
            ).lastrowid
        )

    c.execute(
        "INSERT INTO commands VALUES (?, ?, ?)",
        (command, fp, canonical(positions))
    )

    return tuple(positions)
```

The full implementation also validates request identifiers, expected revisions, event kinds and amounts before entering the transaction.

### **10.12 Append state machine**

\#chatgpt-mermaid-\_r_8gl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8gl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8gl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8gl\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8gl\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8gl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8gl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8gl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8gl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8gl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gl\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8gl\_ p{margin:0;}#chatgpt-mermaid-\_r_8gl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8gl\_ .label text,#chatgpt-mermaid-\_r_8gl\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .node rect,#chatgpt-mermaid-\_r_8gl\_ .node circle,#chatgpt-mermaid-\_r_8gl\_ .node ellipse,#chatgpt-mermaid-\_r_8gl\_ .node polygon,#chatgpt-mermaid-\_r_8gl\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .rough-node .label text,#chatgpt-mermaid-\_r_8gl\_ .node .label text,#chatgpt-mermaid-\_r_8gl\_ .image-shape .label,#chatgpt-mermaid-\_r_8gl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8gl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .rough-node .label,#chatgpt-mermaid-\_r_8gl\_ .node .label,#chatgpt-mermaid-\_r_8gl\_ .image-shape .label,#chatgpt-mermaid-\_r_8gl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8gl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8gl\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gl\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gl\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8gl\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8gl\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8gl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8gl\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8gl\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8gl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8gl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8gl\_ .icon-shape,#chatgpt-mermaid-\_r_8gl\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8gl\_ .icon-shape p,#chatgpt-mermaid-\_r_8gl\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8gl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8gl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8gl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8gl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8gl\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8gl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8gl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8gl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8gl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8gl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8gl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8gl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .node rect,#chatgpt-mermaid-\_r_8gl\_ .node circle,#chatgpt-mermaid-\_r_8gl\_ .node ellipse,#chatgpt-mermaid-\_r_8gl\_ .node polygon,#chatgpt-mermaid-\_r_8gl\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8gl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8gl\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8gl\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8gl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8gl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive append requestValidate requestBegin immediate transactionCommand already existsReturn original resultReject conflicting reuseLoad aggregate historyExpected revision matchesReject version conflictReconstruct and validateInsert eventsRegister command outcomeCommit transactionReturn positionsSame fingerprintDifferent fingerprintNoNoYes

Any exception before a successful commit causes the transaction helper to roll back.

### **10.13 Atomic multi-event append example**

```python
positions = store.append(
    "ACCOUNT-A",
    0,
    "COMMAND-001",
    [
        ("EVENT-001", "deposit", 10000),
        ("EVENT-002", "withdraw", 2500)
    ]
)

assert positions == (1, 2)
assert store.replay("ACCOUNT-A") == 7500
```

The two events and the command result commit together.

If the second event violates the balance invariant, the first event is rolled back as well.

### **10.14 Duplicate event behavior**

An event ID must be globally unique within the local database.

If a new command attempts to insert an existing event ID, SQLite raises an integrity error.

The complete append transaction rolls back.

The implementation does not treat arbitrary duplicate event IDs as successful retries. Successful idempotent retry requires the original command ID and identical request fingerprint.

### **10.15 Actual snapshot creation**

```python
def snapshot(self, stream):
    with self.tx() as c:
        rows = self.history(c, stream)

        b = self.fold(rows)
        r = len(rows)

        c.execute(
            """
            INSERT OR REPLACE INTO snapshots
            VALUES (?, ?, ?, ?)
            """,
            (
                stream,
                r,
                b,
                digest([stream, rows, b])
            )
        )

        return r, b
```

The snapshot checksum binds the stream identity, replay-relevant historical prefix and reconstructed balance.

It is not an authenticated integrity signature and does not include every event-envelope attribute.

### **10.16 Actual snapshot restoration**

```python
def restore(self, stream):
    with self.tx() as c:
        rows = self.history(c, stream)

        s = c.execute(
            """
            SELECT revision, balance, checksum
            FROM snapshots
            WHERE stream=?
            """,
            (stream,)
        ).fetchone()

        if not s:
            return self.fold(rows)

        r, b, h = s

        if (
            not 0 <= r <= len(rows)
            or self.fold(rows[:r]) != b
            or digest([stream, rows[:r], b]) != h
        ):
            raise ValueError("invalid snapshot")

        for _, k, a in rows[r:]:
            b = evolve(b, k, a)

        return b
```

This validates the snapshot by reconstructing its prefix.

The method assumes intact append-only history. It does not independently check revision continuity in the post-snapshot tail.

### **10.17 Actual projection processing**

```python
def project(self, limit=100, fail=False):
    if type(limit) is not int or limit <= 0:
        raise ValueError("limit")

    with self.tx() as c:
        p = c.execute(
            "SELECT pos FROM checkpoint"
        ).fetchone()[0]

        rows = c.execute(
            """
            SELECT pos, stream, kind, amount
            FROM events
            WHERE pos > ?
            ORDER BY pos
            LIMIT ?
            """,
            (p, limit)
        ).fetchall()

        for p, s, k, a in rows:
            old = c.execute(
                """
                SELECT balance FROM balances
                WHERE stream=?
                """,
                (s,)
            ).fetchone()

            b = evolve(
                old[0] if old else 0,
                k,
                a
            )

            c.execute(
                """
                INSERT OR REPLACE INTO balances
                VALUES (?, ?)
                """,
                (s, b)
            )

        if fail:
            raise RuntimeError("injected rollback")

        c.execute(
            "UPDATE checkpoint SET pos=?",
            (p,)
        )

        return len(rows)
```

The projection updates and checkpoint share the same transaction.

If the injected failure occurs, neither becomes committed.

The projection can subsequently retry the same batch.

### **10.18 Important batch-visibility distinction**

An append can atomically persist multiple events, but the projection processes a configurable number of events per batch.

For example:

```plaintext
Command C1:
    Position 1: Deposit 100
    Position 2: Withdraw 30
```

Calling:

```python
store.project(limit=1)
```

can expose an intermediate projected balance of 100 before the second event reduces it to 70.

Thus:

- Event append atomicity is implemented.
- Projection transaction atomicity is implemented.
- Preservation of complete command-batch visibility in the projection is not implemented.

A production projection requiring command-level visibility would need transaction-envelope-aware processing.

### **10.19 Actual independent reconciliation**

```python
def validate(self):
    with self.tx() as c:
        expected = {
            s: self.fold(self.history(c, s))
            for s, in c.execute(
                "SELECT DISTINCT stream FROM events"
            )
        }

        actual = dict(c.execute(
            "SELECT stream,balance FROM balances"
        ))

        return {
            s: (
                expected.get(s),
                actual.get(s)
            )
            for s in expected.keys() | actual.keys()
            if expected.get(s) != actual.get(s)
        }
```

The expected state is derived independently from authoritative events.

Example discrepancy:

```python
{
    "ACCOUNT-A": (7500, 10000)
}
```

The validator compares the latest authoritative balances with the current projection.

It does not distinguish legitimate projection lag from corruption, validate checkpoint integrity or prove that every historical event was processed correctly.

### **10.20 Actual projection rebuild**

```python
def rebuild(self):
    with self.tx() as c:
        c.execute("DELETE FROM balances")
        c.execute("UPDATE checkpoint SET pos=0")

    while self.project():
        pass

    return self.validate()
```

This clears the existing projection and replays authoritative events.

The rebuild is repeatable under the intended sequential-driver assumptions.

Because clearing and replaying occur across multiple transactions, readers may observe an empty or incomplete projection during rebuild.

### **10.21 Actual external LSM and index integration**

```python
def export_index(self, index):
    desired = self.view()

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

The exporter writes absolute projected balances into the inherited persistent LSM storage through the actual v0.9 index adapter.

It removes obsolete primary keys and reconciles secondary-index entries.

Repeated export can repair interrupted external updates under stable state and exclusive ownership.

It must only target a dedicated read-model dataset because it deletes keys absent from the desired projection.

### **10.22 External projection failure windows**

| Failure point          | SQLite projection | External storage                  |
| ---------------------- | ----------------- | --------------------------------- |
| Before export          | Current           | Possibly stale                    |
| During primary updates | Current           | Partially updated                 |
| During index updates   | Current           | Missing or extra entries possible |
| During index rebuild   | Current           | Partially repaired                |
| After completed export | Exported snapshot | Expected matching state           |

There is no atomic transaction spanning SQLite, LSM storage and the secondary-index stores.

There is also no durable external-export checkpoint.

Recovery requires repeating export and validation while the source and target remain appropriately controlled.

### **10.23 Actual distributed query integration**

```python
def table(self, mapping):
    return Table(
        mapping,
        ("key", "value"),
        "key",
        [
            {"key": k, "value": v}
            for k, v in self.view().items()
        ]
    )
```

The inherited query engine receives a materialized table of projected account balances.

The integration is real, but execution remains an educational local simulation rather than network-distributed SQL execution.

## **11. C#/.NET event sourcing implementation patterns**

### **11.1 Domain event contracts**

```csharp
public interface IDomainEvent;

public sealed record MoneyDeposited(
    long AmountMinor
) : IDomainEvent;

public sealed record MoneyWithdrawn(
    long AmountMinor
) : IDomainEvent;

public sealed record EventEnvelope(
    Guid EventId,
    string StreamId,
    long Revision,
    Guid CommandId,
    int SchemaVersion,
    IDomainEvent Data
);
```

A production serializer should use an explicit event-type registry rather than arbitrary runtime type deserialization.

### **11.2 Account aggregate**

```csharp
public sealed class Account
{
    private readonly List<IDomainEvent> _pending = [];

    public long BalanceMinor { get; private set; }

    public long Revision { get; private set; }

    public IReadOnlyList<IDomainEvent> Pending
        => _pending;

    public void Deposit(long amount)
    {
        if (amount <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amount));

        Raise(new MoneyDeposited(amount));
    }

    public void Withdraw(long amount)
    {
        if (amount <= 0)
            throw new ArgumentOutOfRangeException(
                nameof(amount));

        if (amount > BalanceMinor)
            throw new InvalidOperationException(
                "Insufficient funds");

        Raise(new MoneyWithdrawn(amount));
    }

    private void Raise(IDomainEvent e)
    {
        Apply(e);
        _pending.Add(e);
    }

    private void Apply(IDomainEvent e)
    {
        BalanceMinor = e switch
        {
            MoneyDeposited d when d.AmountMinor > 0
                => checked(BalanceMinor + d.AmountMinor),

            MoneyWithdrawn w
                when w.AmountMinor > 0
                && w.AmountMinor <= BalanceMinor
                => BalanceMinor - w.AmountMinor,

            _ => throw new InvalidOperationException(
                "Invalid historical event")
        };
    }

    public void Replay(
        IEnumerable<EventEnvelope> history)
    {
        if (Revision != 0 || _pending.Count != 0)
            throw new InvalidOperationException(
                "Aggregate must be fresh");

        foreach (var envelope in history)
        {
            if (envelope.Revision != Revision + 1)
                throw new InvalidOperationException(
                    "Revision gap");

            Apply(envelope.Data);
            Revision++;
        }
    }
}
```

This aggregate separates historical replay from new event creation.

The persisted revision remains the expected revision for appending pending events.

### **11.3 Event-store abstraction**

```csharp
public sealed record AppendResult(
    long NewRevision,
    IReadOnlyList<long> Positions
);

public interface IEventStore
{
    Task<IReadOnlyList<EventEnvelope>> LoadAsync(
        string streamId,
        CancellationToken cancellationToken);

    Task<AppendResult> AppendAsync(
        string streamId,
        long expectedRevision,
        Guid commandId,
        IReadOnlyList<EventEnvelope> events,
        CancellationToken cancellationToken);
}
```

The implementation contract should explicitly define duplicate commands, conflicting event IDs, cancellation behavior and unknown commit outcomes.

### **11.4 Command handler**

```csharp
public sealed record WithdrawCommand(
    Guid CommandId,
    Guid EventId,
    string AccountId,
    long AmountMinor
);
```

A simplified handler:

```csharp
public sealed class WithdrawHandler(
    IEventStore eventStore)
{
    public async Task<AppendResult> HandleAsync(
        WithdrawCommand command,
        CancellationToken cancellationToken)
    {
        var history = await eventStore.LoadAsync(
            command.AccountId,
            cancellationToken);

        var account = new Account();

        account.Replay(history);

        account.Withdraw(command.AmountMinor);

        var events = account.Pending
            .Select((e, i) => new EventEnvelope(
                command.EventId,
                command.AccountId,
                account.Revision + i + 1,
                command.CommandId,
                1,
                e))
            .ToArray();

        return await eventStore.AppendAsync(
            command.AccountId,
            account.Revision,
            command.CommandId,
            events,
            cancellationToken);
    }
}
```

This example produces one event per withdrawal.

An important production limitation is that retrying this entire handler after an unknown successful append may reconstruct a newer revision and attempt to create a different append request.

A robust implementation should consult the authoritative command outcome before reexecuting the domain command, or persist and retry the exact original append request.

### **11.5 Projection worker architecture**

\#chatgpt-mermaid-\_r_8jl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8jl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8jl\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8jl\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8jl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8jl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8jl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8jl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8jl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jl\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8jl\_ p{margin:0;}#chatgpt-mermaid-\_r_8jl\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8jl\_ .label text,#chatgpt-mermaid-\_r_8jl\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .node rect,#chatgpt-mermaid-\_r_8jl\_ .node circle,#chatgpt-mermaid-\_r_8jl\_ .node ellipse,#chatgpt-mermaid-\_r_8jl\_ .node polygon,#chatgpt-mermaid-\_r_8jl\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .rough-node .label text,#chatgpt-mermaid-\_r_8jl\_ .node .label text,#chatgpt-mermaid-\_r_8jl\_ .image-shape .label,#chatgpt-mermaid-\_r_8jl\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8jl\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .rough-node .label,#chatgpt-mermaid-\_r_8jl\_ .node .label,#chatgpt-mermaid-\_r_8jl\_ .image-shape .label,#chatgpt-mermaid-\_r_8jl\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8jl\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8jl\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jl\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jl\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8jl\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8jl\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8jl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8jl\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8jl\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8jl\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8jl\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8jl\_ .icon-shape,#chatgpt-mermaid-\_r_8jl\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8jl\_ .icon-shape p,#chatgpt-mermaid-\_r_8jl\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8jl\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8jl\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8jl\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8jl\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8jl\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8jl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8jl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8jl\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jl\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8jl\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8jl\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8jl\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .node rect,#chatgpt-mermaid-\_r_8jl\_ .node circle,#chatgpt-mermaid-\_r_8jl\_ .node ellipse,#chatgpt-mermaid-\_r_8jl\_ .node polygon,#chatgpt-mermaid-\_r_8jl\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8jl\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8jl\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8jl\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8jl\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8jl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BackgroundServiceRead committed event batchBegin projection transactionCheck inbox and orderingApply eventsSave checkpointCommitAcknowledge delivery

An ASP.NET Core `BackgroundService` can host the projection loop.

The production worker needs cancellation handling, retry classification, bounded batches, poison-event management, lease fencing and observability.

### **11.6 EF Core transactional projection**

Conceptual example:

```csharp
await using var transaction =
    await db.Database.BeginTransactionAsync(ct);

var checkpoint = await db.Checkpoints
    .SingleAsync(
        x => x.Name == "account-balances",
        ct);

foreach (var envelope in batch)
{
    if (envelope.Position <= checkpoint.Position)
        continue;

    await ApplyProjectionAsync(
        db,
        envelope,
        ct);

    checkpoint.Position = envelope.Position;
}

await db.SaveChangesAsync(ct);

await transaction.CommitAsync(ct);
```

This requires an ordered, gap-safe input batch and appropriate concurrency control around the checkpoint row.

Multiple workers must not independently advance the same checkpoint without coordination.

The C# and EF Core examples in this lesson are instructional. They were not compiled or executed.

## **12. Performance engineering and observability**

### **12.1 Event-store write-path cost**

An append operation can be decomposed into:

\\[ T\_{append}= T\_{queue} +T\_{load} +T\_{replay} +T\_{validate} +T\_{insert} +T\_{commit} +T\_{replication} \\]

For BankDDS v0.10, the replication component is absent.

The current implementation reconstructs the complete aggregate history for each new append.

For \\(N\\) successive single-event appends to one stream:

\\[ TotalReplayWork= \sum\_{i=0}^{N-1}i =\frac{N(N-1)}2 \\]

Therefore, cumulative replay work is:

\\[ O(N^2) \\]

This is a significant scalability limitation.

### **12.2 Complexity analysis**

| Operation                    | BankDDS v0.10 complexity                                      |
| ---------------------------- | ------------------------------------------------------------- |
| Command fingerprint          | Linear in request size                                        |
| Command lookup               | Indexed database lookup                                       |
| Expected revision validation | Full stream-history retrieval                                 |
| Aggregate reconstruction     | O(stream events)                                              |
| Multi-event append           | Replay plus event insertions                                  |
| Snapshot creation            | O(stream events)                                              |
| Snapshot restoration         | O(stream events)                                              |
| Projection batch             | O(batch events), excluding database index costs               |
| Projection validation        | O(total events + projected accounts), with per-stream queries |
| Projection rebuild           | Full event replay                                             |
| External export              | Full projected-state materialization and index reconciliation |

### **12.3 Group commit and batching**

Suppose durable commit overhead is 2 ms.

An idealized serialized writer performing one event per transaction has a commit-bound ceiling of:

\\[ \frac1{0.002}=500\ transactions/s \\]

With batches of 20 events:

\\[ 500\times20=10000\ events/s \\]

This is an illustrative upper bound, not a measured BankDDS throughput result.

Larger batches can increase throughput but also increase transaction duration, memory consumption, contention and retry cost.

### **12.4 Event-store performance metrics**

| Metric                     | Diagnostic purpose            |
| -------------------------- | ----------------------------- |
| Append throughput          | Write workload                |
| Append p50/p95/p99         | Command persistence latency   |
| Expected-version conflicts | Aggregate contention          |
| Command deduplication hits | Retry behavior                |
| Event bytes written        | Storage growth                |
| Events per stream          | Aggregate growth              |
| Replay duration            | Reconstruction cost           |
| Snapshot age               | Snapshot effectiveness        |
| Projection throughput      | Consumer capacity             |
| Projection backlog         | Unprocessed work              |
| Projection lag seconds     | Business freshness            |
| Projection failures        | Consumer reliability          |
| Reconciliation mismatches  | Correctness                   |
| External export duration   | Derived-store synchronization |
| Oldest unprocessed event   | Retention and recovery risk   |

### **12.5 Illustrative operational dashboard**

### **Event sourcing operational health**

Synthetic telemetry

Append throughput

# **25,000**

events/s

Append p99

# **18.7 ms**

Projection lag

# **8.2 s**

Version conflicts

# **2.4%**

Projection backlog

# **205,000**

Reconciliation mismatches

# **0**

Ingestion events/sProjection events/s

20K25K30K35K40K09:0009:0509:1009:1509:2009:25

When ingestion exceeds projection capacity, backlog grows. These values are illustrative, not measured from BankDDS.

### **12.6 Proposed Prometheus metrics**

```plaintext
dds_event_append_total
dds_event_append_duration_seconds
dds_event_append_conflicts_total
dds_command_duplicate_total
dds_event_store_bytes
dds_aggregate_replay_duration_seconds
dds_projection_processed_total
dds_projection_checkpoint
dds_projection_backlog_events
dds_projection_lag_seconds
dds_projection_failures_total
dds_projection_reconciliation_mismatches
dds_projection_rebuild_duration_seconds
dds_external_export_duration_seconds
```

These are proposed production instrumentation contracts. BankDDS v0.10 does not implement a Prometheus exporter.

### **12.7 Projection processing rate**

```promql
sum by (projection) (
    rate(dds_projection_processed_total[5m])
)
```

### **12.8 Optimistic concurrency conflict ratio**

```promql
sum(rate(dds_event_append_conflicts_total[5m]))
/
sum(rate(dds_event_append_total[5m]))
```

The denominator should include all relevant append attempts, not only successful ones.

### **12.9 Backlog convergence estimate**

```promql
dds_projection_backlog_events
/
(
    rate(dds_projection_processed_total[5m])
    -
    rate(dds_event_append_total[5m])
)
```

This estimate is meaningful only when the denominator is positive and the projection processes the same event population represented by the ingestion metric.

### **12.10 OpenTelemetry tracing**

A representative trace:

```plaintext
payment.command
├── eventstore.load
├── aggregate.reconstruct
├── domain.validate
├── eventstore.append
│   ├── command.deduplicate
│   ├── stream.validate_revision
│   └── database.commit
└── command.response

projection.consume
├── projection.deserialize
├── projection.apply
├── projection.checkpoint
└── projection.commit
```

Asynchronous projection traces should use appropriate span links or correlation metadata rather than pretending that all background work is part of the original synchronous request.

Do not use customer identifiers, account numbers or event IDs as unbounded Prometheus label values.

### **12.11 Optimization decision matrix**

| Symptom                       | Investigation                       | Candidate optimization                              |
| ----------------------------- | ----------------------------------- | --------------------------------------------------- |
| Slow aggregate reconstruction | Stream length and reducer CPU       | Validated snapshots                                 |
| High append conflicts         | Hot aggregate                       | Aggregate redesign or serialized command processing |
| High commit latency           | Storage and transaction overhead    | Batching and durable storage tuning                 |
| Growing projection lag        | Consumer capacity                   | Parallel partition processing                       |
| Frequent duplicate delivery   | Broker and acknowledgement behavior | Transactional inbox                                 |
| Slow projection rebuild       | History volume                      | Checkpointed rebuild and shadow generations         |
| Large event storage           | Payload size and retention          | Compression and governed archival                   |
| High external export cost     | Full-state synchronization          | Versioned incremental export                        |
| Projection query slowdown     | Read-model design                   | Specialized indexes                                 |
| Reconciliation mismatch       | Event or projection correctness     | Stop unsafe reads and investigate                   |

## **13. Enterprise banking event sourcing architecture**

### **13.1 Payment lifecycle**

A payment aggregate can represent a lifecycle through domain events.

1. **PaymentCreated**

   Payment identity and original instruction established.
2. **PaymentValidated**

   Instruction passed applicable validation rules.
3. **PaymentAuthorized**

   Authorization decision recorded.
4. **FundsReserved**

   Available funds reduced according to reservation rules.
5. **PaymentSubmitted**

   Instruction submitted to the external payment network.
6. **PaymentSettled**

   Authoritative settlement evidence recorded.
7. **PaymentReconciled**

   Internal posting and external settlement evidence matched.

These are illustrative domain events. Different payment rails and banking products require different lifecycle models.

### **13.2 Payment status versus financial posting**

A payment status is not itself a financial ledger entry.

```plaintext
PaymentAuthorized
```

does not necessarily mean funds have been settled.

Likewise:

```plaintext
PaymentSettled
```

must be supported by authoritative settlement evidence and appropriate accounting postings.

The payment workflow and financial ledger should have explicitly defined consistency and reconciliation relationships.

### **13.3 Double-entry ledger invariants**

For every balanced journal transaction and currency:

\\[ \sum\_{i=1}^{n}EntryAmount_i=0 \\]

Consider an internal transfer of SGD 100.

| Account             | Signed amount in minor units |
| ------------------- | ---------------------------- |
| Source account      | −10,000                      |
| Destination account | +10,000                      |
| Total               | 0                            |

The two postings must be part of one authoritative accounting transaction or an equivalent rigorously established protocol.

Two independent account streams do not automatically provide atomic double-entry posting.

### **13.4 Illustrative financial journal event**

```json
{
  "eventType": "JournalPosted",
  "journalId": "JOURNAL-001",
  "paymentId": "PAYMENT-001",
  "currency": "SGD",
  "entries": [
    {
      "accountId": "ACCOUNT-A",
      "amountMinor": -10000
    },
    {
      "accountId": "ACCOUNT-B",
      "amountMinor": 10000
    }
  ]
}
```

A validator could enforce:

```python
def validate_journal(entries):
    totals = {}

    for entry in entries:
        currency = entry["currency"]
        amount = entry["amountMinor"]

        if type(amount) is not int:
            raise ValueError("Invalid amount")

        totals[currency] = (
            totals.get(currency, 0) + amount
        )

    if not entries:
        raise ValueError("Empty journal")

    if any(total != 0 for total in totals.values()):
        raise ValueError("Unbalanced journal")
```

This illustrative validator expects currency on each input entry. A journal-envelope currency would need to be propagated during validation.

Balanced entries alone do not establish accounting correctness. Account validity, authorization, currency rules, duplicate prevention and posting semantics also matter.

### **13.5 Cross-stream transfer failure**

Consider this unsafe sequence:

```plaintext
Append withdrawal to Account A.
Append deposit to Account B.
```

If the first append commits and the second fails, funds may disappear from the modeled total.

Possible production approaches include:

| Architecture                    | Consideration                                   |
| ------------------------------- | ----------------------------------------------- |
| Atomic multi-stream transaction | Strong transactional boundary                   |
| Authoritative journal aggregate | One balanced posting transaction                |
| Distributed transaction         | Coordination across independent participants    |
| Escrow/reservation protocol     | Carefully designed invariant preservation       |
| Saga with compensation          | Eventual business recovery, not atomic transfer |

BankDDS v0.10 implements single-stream deposit and withdrawal invariants only. It must not be used as a double-entry banking ledger.

### **13.6 Compensating financial events**

Suppose a payment of SGD 100 was incorrectly posted.

A correction should retain the original posting and introduce an authorized reversal.

```plaintext
J100: Original posting
J101: Reversal referencing J100
J102: Corrected posting
```

A reversal must itself satisfy accounting invariants and idempotency rules.

It should reference the original journal identity rather than merely applying an unrelated negative amount.

### **13.7 Financial reconciliation sets**

Define:

\\[ A=\text{acknowledged payment identities} \\]

\\[ J=\text{authoritative journal identities} \\]

\\[ S=\text{external settlement identities} \\]

\\[ P=\text{projected payment identities} \\]

Depending on lifecycle rules and reconciliation boundaries, investigate differences such as:

\\[ A-J \\]

Acknowledged operations without expected accounting evidence.

\\[ S-J \\]

Externally settled operations without matching internal journal evidence.

\\[ J-P \\]

Authoritative postings missing from a read projection.

Identity matching must also compare amounts, currencies, references and other required payload evidence.

### **13.8 Authoritative balance versus projected balance**

Authoritative balance

# **SGD 750**

Revision 17

Projected balance

# **SGD 1,000**

Revision 16

If a customer requests a withdrawal of SGD 900, the command handler must not authorize it using the stale projected balance.

The command-side authoritative state is required for the financial decision.

### **13.9 Enterprise reference architecture**

\#chatgpt-mermaid-\_r_8m5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8m5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8m5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8m5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8m5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8m5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8m5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8m5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8m5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8m5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8m5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8m5\_ p{margin:0;}#chatgpt-mermaid-\_r_8m5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8m5\_ .label text,#chatgpt-mermaid-\_r_8m5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .node rect,#chatgpt-mermaid-\_r_8m5\_ .node circle,#chatgpt-mermaid-\_r_8m5\_ .node ellipse,#chatgpt-mermaid-\_r_8m5\_ .node polygon,#chatgpt-mermaid-\_r_8m5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .rough-node .label text,#chatgpt-mermaid-\_r_8m5\_ .node .label text,#chatgpt-mermaid-\_r_8m5\_ .image-shape .label,#chatgpt-mermaid-\_r_8m5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8m5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .rough-node .label,#chatgpt-mermaid-\_r_8m5\_ .node .label,#chatgpt-mermaid-\_r_8m5\_ .image-shape .label,#chatgpt-mermaid-\_r_8m5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8m5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8m5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8m5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8m5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8m5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8m5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8m5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8m5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8m5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8m5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8m5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8m5\_ .icon-shape,#chatgpt-mermaid-\_r_8m5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8m5\_ .icon-shape p,#chatgpt-mermaid-\_r_8m5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8m5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8m5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8m5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8m5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8m5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8m5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8m5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8m5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8m5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8m5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8m5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8m5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8m5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .node rect,#chatgpt-mermaid-\_r_8m5\_ .node circle,#chatgpt-mermaid-\_r_8m5\_ .node ellipse,#chatgpt-mermaid-\_r_8m5\_ .node polygon,#chatgpt-mermaid-\_r_8m5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8m5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8m5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8m5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8m5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8m5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking channelsPayment command servicePayment domain aggregateAuthoritative event storeAuthoritative ledger serviceTransactional outboxEvent brokerPayment search projectionOperations projectionFraud investigationprojectionAudit projectionFinancial reconciliationExternal settlement evidenceProjection reconciliation

The event store, ledger and payment network have distinct responsibilities.

Their interactions must be designed around explicit transaction boundaries and unknown-outcome recovery.

### **13.10 Privacy and regulatory considerations**

An event store can retain sensitive historical information for long periods.

The architecture should minimize unnecessary personal information inside immutable event payloads.

Useful approaches include separating personal information from event identities, tokenization, encryption with governed key management and explicit retention policies.

Cryptographic erasure may be appropriate in some architectures, but it does not automatically satisfy every legal deletion, audit or retention obligation.

Banking deployments require jurisdiction-specific legal, compliance and records-management review.

## **14. Practical laboratories and complete regression testing**

### **14.1 Laboratory environment**

Download and extract the actual implementation:

```bash
unzip bankdds_v10.zip -d bankdds_v10
cd bankdds_v10

python3 -m unittest -v
```

Requirements:

- Python 3.10 or later.
- Compatible POSIX filesystem.
- Python standard library, including SQLite.
- Dedicated laboratory directories.

No external database server or third-party Python dependency is required.

### **14.2 Lab A — Create event store**

```python
from event_store import EventStore

store = EventStore("banking-events.db")
```

Use a fresh database file for the following examples.

### **14.3 Lab B — Append and reconstruct**

```python
store.append(
    "ACCOUNT-A",
    0,
    "CMD-001",
    [
        ("EVT-001", "deposit", 10000)
    ]
)

store.append(
    "ACCOUNT-A",
    1,
    "CMD-002",
    [
        ("EVT-002", "withdraw", 2500)
    ]
)

assert store.replay("ACCOUNT-A") == 7500
```

The account balance is reconstructed from its event history.

### **14.4 Lab C — Expected-version conflict**

```python
from event_store import Conflict

try:
    store.append(
        "ACCOUNT-A",
        1,
        "CMD-003",
        [
            ("EVT-003", "deposit", 1000)
        ]
    )
except Conflict as e:
    print(e)
```

Expected:

```plaintext
expected revision
```

The actual aggregate revision is 2.

### **14.5 Lab D — Idempotent retry**

```python
result = store.append(
    "ACCOUNT-A",
    1,
    "CMD-002",
    [
        ("EVT-002", "withdraw", 2500)
    ]
)

assert result == (2,)
assert store.replay("ACCOUNT-A") == 7500
```

The original committed result is returned.

The withdrawal is not applied twice.

### **14.6 Lab E — Conflicting command reuse**

```python
try:
    store.append(
        "ACCOUNT-A",
        1,
        "CMD-002",
        [
            ("EVT-002", "withdraw", 5000)
        ]
    )
except Conflict as e:
    print(e)
```

Expected:

```plaintext
command reuse
```

The same command identity cannot be reused with a different amount.

### **14.7 Lab F — Atomic batch rollback**

```python
try:
    store.append(
        "ACCOUNT-B",
        0,
        "CMD-004",
        [
            ("EVT-004", "deposit", 100),
            ("EVT-005", "withdraw", 101)
        ]
    )
except ValueError:
    pass

assert store.replay("ACCOUNT-B") == 0
```

The invalid withdrawal causes the entire batch to roll back.

### **14.8 Lab G — Snapshot and subsequent replay**

```python
assert store.snapshot("ACCOUNT-A") == (
    2,
    7500
)

store.append(
    "ACCOUNT-A",
    2,
    "CMD-005",
    [
        ("EVT-006", "deposit", 500)
    ]
)

assert store.restore("ACCOUNT-A") == 8000
```

The snapshot is validated against its historical prefix before applying subsequent events.

### **14.9 Lab H — Projection lag**

Before processing events:

```python
assert store.view() == {}
```

Process one event:

```python
assert store.project(limit=1) == 1

assert store.view() == {
    "ACCOUNT-A": 10000
}
```

The projected state is behind the authoritative state.

```python
assert store.replay("ACCOUNT-A") == 8000
```

### **14.10 Lab I — Interrupted projection processing**

```python
before = store.view()

try:
    store.project(fail=True)
except RuntimeError:
    pass

assert store.view() == before
```

The projection transaction rolls back.

Retry processing:

```python
while store.project():
    pass

assert store.view() == {
    "ACCOUNT-A": 8000
}
```

### **14.11 Lab J — Persistent checkpoint**

```python
reopened = EventStore("banking-events.db")

assert reopened.project() == 0

assert reopened.view() == {
    "ACCOUNT-A": 8000
}
```

The committed checkpoint prevents the same history from being reapplied during normal reopening and polling.

This does not constitute a general duplicate-message inbox implementation.

### **14.12 Lab K — Rebuild and reconcile**

```python
assert reopened.rebuild() == {}

assert reopened.view() == {
    "ACCOUNT-A": 8000
}

assert reopened.validate() == {}
```

The projection is recreated from authoritative events.

### **14.13 Lab L — Persistent LSM and secondary-index export**

```python
from pathlib import Path
from sharding import PartitionMap
from storage import PartitionStorage
from indexing import Index

root = Path("./event-projection-lab")

mapping = PartitionMap(
    ["A", "B", "C"],
    buckets=64
)

primary = PartitionStorage(
    root / "balances",
    mapping
)

index = Index(
    root / "balance-index",
    primary,
    mode="global"
)

assert reopened.export_index(index) == {
    "missing": set(),
    "extra": set()
}

assert index.lookup(8000) == [
    ("ACCOUNT-A", 8000)
]
```

This uses the actual inherited persistent storage and index implementations.

### **14.14 Lab M — Distributed query integration**

```python
from distributed_query import Engine, Scan

table = reopened.table(mapping)

engine = Engine(mapping)

result = engine.aggregate(
    Scan(table, ("key", "value")),
    group="key",
    amount="value"
)

assert result == {
    "ACCOUNT-A": 8000
}
```

The event-derived balance projection becomes an input to the inherited query engine.

### **14.15 Actual executed regression suite**

# **139 tests passed**

123 inherited tests + 16 new event-store tests

test_append

Persistent append and returned position

PASS

test_replay

Deterministic aggregate reconstruction

PASS

test_conflict

Expected-revision conflict rejection

PASS

test_retry

Idempotent identical command retry

PASS

test_changed_command

Conflicting command fingerprint rejection

PASS

test_batch

Successful atomic multi-event append

PASS

test_rollback

Complete rollback after invariant violation

PASS

test_duplicate_event

Duplicate event identity rolls back batch

PASS

test_restart

Event persistence across reopening

PASS

test_snapshot

Snapshot and subsequent event replay

PASS

test_corrupt_snapshot

Invalid snapshot rejection

PASS

test_checkpoint

Persistent checkpoint and no reapplication

PASS

test_projection_failure

Atomic projection rollback and retry

PASS

test_rebuild

Projection rebuild and reconciliation

PASS

test_index

Actual inherited LSM and index integration

PASS

test_query

Actual inherited query-engine integration

PASS

Actual inherited baseline execution:

```plaintext
----------------------------------------------------------------------
Ran 123 tests in 2.828s

OK
```

Actual extended regression execution:

```plaintext
----------------------------------------------------------------------
Ran 139 tests in 3.508s

OK
```

These are measured test-suite runtimes from the current execution environment.

They are not event-store throughput benchmarks and should not be directly compared with timings from earlier sessions using different runtime conditions.

### **14.16 Extended laboratory roadmap**

| Lab   | Experiment                                   | Status   |
| ----- | -------------------------------------------- | -------- |
| 01–16 | New event-store regression cases             | Executed |
| 17    | Concurrent writers competing on one stream   | Proposed |
| 18    | Actual process termination during append     | Proposed |
| 19    | Actual process termination during projection | Proposed |
| 20    | Corrupted checkpoint detection               | Proposed |
| 21    | External export interruption and recovery    | Proposed |
| 22    | Missing external projection record repair    | Proposed |
| 23    | Duplicate message inbox                      | Proposed |
| 24    | Out-of-order event processing                | Proposed |
| 25    | Command-batch projection visibility          | Proposed |
| 26    | Snapshot acceleration benchmark              | Proposed |
| 27    | Versioned event upcasting                    | Proposed |
| 28    | Bitemporal reconstruction                    | Proposed |
| 29    | Shadow projection publication                | Proposed |
| 30    | Multi-stream atomic journal posting          | Proposed |
| 31    | Partitioned subscription checkpoints         | Proposed |
| 32    | PostgreSQL/Marten implementation             | Proposed |
| 33    | KurrentDB expected-version experiment        | Proposed |
| 34    | Kafka duplicate-delivery experiment          | Proposed |
| 35    | .NET projection worker integration           | Proposed |
| 36    | Replicated event-store recovery              | Proposed |

## **15. Production readiness, runbooks and architecture decisions**

### **15.1 Event sourcing adoption matrix**

| Requirement                        | Recommended candidate                  |
| ---------------------------------- | -------------------------------------- |
| Simple current-state CRUD          | Traditional relational persistence     |
| Complex domain lifecycle           | Event sourcing                         |
| Historical row auditing            | Temporal tables or audit history       |
| Independent read optimization      | CQRS                                   |
| Reliable external publication      | Transactional outbox                   |
| Database replication/integration   | CDC                                    |
| High-volume event distribution     | Partitioned event broker               |
| Financial accounting               | Authoritative balanced journal         |
| Historical business reconstruction | Event sourcing with governed retention |
| Search and investigation           | Rebuildable projections                |
| Strict current-state authorization | Authoritative command model            |

Event sourcing should be adopted because its domain and historical benefits justify its operational complexity.

### **15.2 Runbook — projection lag**

\#chatgpt-mermaid-\_r_8r8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8r8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8r8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8r8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8r8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8r8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8r8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8r8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8r8\_ p{margin:0;}#chatgpt-mermaid-\_r_8r8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8r8\_ .label text,#chatgpt-mermaid-\_r_8r8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .node rect,#chatgpt-mermaid-\_r_8r8\_ .node circle,#chatgpt-mermaid-\_r_8r8\_ .node ellipse,#chatgpt-mermaid-\_r_8r8\_ .node polygon,#chatgpt-mermaid-\_r_8r8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .rough-node .label text,#chatgpt-mermaid-\_r_8r8\_ .node .label text,#chatgpt-mermaid-\_r_8r8\_ .image-shape .label,#chatgpt-mermaid-\_r_8r8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8r8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .rough-node .label,#chatgpt-mermaid-\_r_8r8\_ .node .label,#chatgpt-mermaid-\_r_8r8\_ .image-shape .label,#chatgpt-mermaid-\_r_8r8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8r8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8r8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8r8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8r8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8r8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8r8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8r8\_ .icon-shape,#chatgpt-mermaid-\_r_8r8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8r8\_ .icon-shape p,#chatgpt-mermaid-\_r_8r8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8r8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8r8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8r8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8r8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8r8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8r8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8r8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8r8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8r8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8r8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8r8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .node rect,#chatgpt-mermaid-\_r_8r8\_ .node circle,#chatgpt-mermaid-\_r_8r8\_ .node ellipse,#chatgpt-mermaid-\_r_8r8\_ .node polygon,#chatgpt-mermaid-\_r_8r8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8r8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8r8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8r8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8r8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Projection freshness alertCheck event ingestion rateCheck processingthroughputInspect checkpoint progressCheckpoint advancingInvestigate poison event orworker failureInvestigate capacity andcontentionRepair and resumeValidate convergenceReconcile projected stateNoYes

For financially sensitive queries, temporarily use authoritative reads or return an explicit unavailable/pending status rather than presenting stale values as current.

### **15.3 Runbook — unknown append outcome**

| Step | Action                                           |
| ---- | ------------------------------------------------ |
| 1    | Preserve command ID and original request         |
| 2    | Query authoritative command outcome              |
| 3    | If committed, return original result             |
| 4    | If unknown, retry the identical request safely   |
| 5    | Reject conflicting reuse of command identity     |
| 6    | Reconcile related financial and external effects |

Never generate a new payment identity solely because a response was lost.

### **15.4 Runbook — poison event**

Preserve the event, stream revision, consumer version and failure evidence.

Stop unsafe advancement of the affected projection checkpoint. Determine whether the problem is schema incompatibility, invalid historical data or a projection defect.

Deploy the appropriate repair, replay from a safe boundary and reconcile before restoring authoritative reliance on the projection.

### **15.5 Runbook — projection corruption**

\#chatgpt-mermaid-\_r_8r9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8r9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8r9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8r9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8r9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8r9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8r9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8r9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8r9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8r9\_ p{margin:0;}#chatgpt-mermaid-\_r_8r9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8r9\_ .label text,#chatgpt-mermaid-\_r_8r9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .node rect,#chatgpt-mermaid-\_r_8r9\_ .node circle,#chatgpt-mermaid-\_r_8r9\_ .node ellipse,#chatgpt-mermaid-\_r_8r9\_ .node polygon,#chatgpt-mermaid-\_r_8r9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .rough-node .label text,#chatgpt-mermaid-\_r_8r9\_ .node .label text,#chatgpt-mermaid-\_r_8r9\_ .image-shape .label,#chatgpt-mermaid-\_r_8r9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8r9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .rough-node .label,#chatgpt-mermaid-\_r_8r9\_ .node .label,#chatgpt-mermaid-\_r_8r9\_ .image-shape .label,#chatgpt-mermaid-\_r_8r9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8r9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8r9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8r9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8r9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8r9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8r9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8r9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8r9\_ .icon-shape,#chatgpt-mermaid-\_r_8r9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8r9\_ .icon-shape p,#chatgpt-mermaid-\_r_8r9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8r9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8r9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8r9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8r9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8r9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8r9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8r9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8r9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8r9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8r9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8r9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8r9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8r9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8r9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .node rect,#chatgpt-mermaid-\_r_8r9\_ .node circle,#chatgpt-mermaid-\_r_8r9\_ .node ellipse,#chatgpt-mermaid-\_r_8r9\_ .node polygon,#chatgpt-mermaid-\_r_8r9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8r9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8r9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8r9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8r9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8r9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Reconciliation mismatchIdentify affected projectionDisable unsafe query routingEstablish authoritative eventboundaryInspect event and checkpointintegrityBuild or repair projectionIndependent reconciliationValidation passedPublish validated projectionNoYes

BankDDS v0.10 supports in-place rebuilding, not the production shadow-publication workflow shown here.

### **15.6 Runbook — snapshot corruption**

A corrupt snapshot should not be treated as authoritative.

The production recovery procedure is to quarantine the snapshot, verify the underlying event history, reconstruct from a trusted earlier boundary and create a new validated snapshot.

The current implementation rejects invalid snapshots but does not automatically quarantine or regenerate them.

### **15.7 Runbook — external projection inconsistency**

For BankDDS v0.10:

```python
store.rebuild()

result = store.export_index(index)

assert result == {
    "missing": set(),
    "extra": set()
}
```

This procedure requires stable authoritative state and exclusive control over the dedicated external projection.

The returned result validates index consistency against its LSM primary data. A production system should additionally compare the exported primary data with the exact source projection generation and checkpoint.

### **15.8 Architecture decision records**

Continuing the Lesson 53 ADR register:

| ADR         | Decision                                                             |
| ----------- | -------------------------------------------------------------------- |
| ADR-DDS-071 | Separate domain events from commands and integration events          |
| ADR-DDS-072 | Use explicit aggregate stream revisions                              |
| ADR-DDS-073 | Require expected-version concurrency checks                          |
| ADR-DDS-074 | Atomically persist event batches and command outcomes                |
| ADR-DDS-075 | Use local SQLite transactions for educational event persistence      |
| ADR-DDS-076 | Preserve deterministic aggregate reconstruction                      |
| ADR-DDS-077 | Treat snapshots as derived state                                     |
| ADR-DDS-078 | Atomically persist projection updates and checkpoints                |
| ADR-DDS-079 | Export absolute state to external projections                        |
| ADR-DDS-080 | Distinguish local transaction guarantees from distributed guarantees |
| ADR-DDS-081 | Require authoritative financial journal invariants                   |
| ADR-DDS-082 | Independently reconcile event-derived read models                    |

#### **ADR-DDS-075 — Local transactional event store**

**Context:** The inherited LSM engine lacks atomic multi-key transactions suitable for event append and command registration.

**Decision:** Use SQLite transactions for the new event-store subsystem while preserving all inherited modules.

**Consequences:** The implementation establishes actual local transactional persistence and atomic append behavior.

**Limitations:** Single-database writer serialization, no replicated durability and no integration with the inherited distributed consensus protocol.

#### **ADR-DDS-078 — Atomic projection checkpoints**

**Context:** Independent projection updates and checkpoints create duplicate-application and skipped-event failure windows.

**Decision:** Persist both within one SQLite transaction.

**Consequences:** An injected exception rolls back both the projected state and its checkpoint.

**Limitations:** This guarantee applies only to the local SQLite projection. It does not extend to external LSM or secondary-index updates.

#### **ADR-DDS-079 — Absolute-state export**

**Context:** External storage mutations cannot participate in the SQLite transaction.

**Decision:** Export absolute balances rather than repeatedly applying financial deltas.

**Consequences:** Repeated export can converge under stable state and exclusive ownership.

**Limitations:** No atomic publication, durable external watermark or concurrent export safety.

### **15.9 Risk register**

| Risk ID     | Risk                                     | Severity | Required control                                  |
| ----------- | ---------------------------------------- | -------- | ------------------------------------------------- |
| DDS-R054-01 | Duplicate financial command              | Critical | Authoritative command registry                    |
| DDS-R054-02 | Conflicting stream append                | Critical | Expected-version validation                       |
| DDS-R054-03 | Partial event batch                      | Critical | Atomic append                                     |
| DDS-R054-04 | Incorrect event ordering                 | Critical | Stream revision enforcement                       |
| DDS-R054-05 | Duplicate projection application         | Critical | Atomic checkpoint or inbox                        |
| DDS-R054-06 | Skipped event                            | Critical | Gap-safe checkpoint                               |
| DDS-R054-07 | Corrupt snapshot                         | High     | History-bound validation                          |
| DDS-R054-08 | Historical schema incompatibility        | Critical | Versioned reducers and upcasters                  |
| DDS-R054-09 | Stale balance used for authorization     | Critical | Authoritative command-side reads                  |
| DDS-R054-10 | Cross-stream unbalanced transfer         | Critical | Atomic journal posting                            |
| DDS-R054-11 | Partial external projection              | High     | Reconciliation and safe publication               |
| DDS-R054-12 | Event history tampering                  | Critical | Access control and independent integrity evidence |
| DDS-R054-13 | Excessive aggregate growth               | High     | Aggregate design and snapshots                    |
| DDS-R054-14 | Projection rebuild exceeds RTO           | High     | Capacity and shadow rebuild                       |
| DDS-R054-15 | Sensitive data retained indefinitely     | Critical | Data minimization and retention governance        |
| DDS-R054-16 | Incorrect global-position assumptions    | Critical | Commit-safe subscription boundaries               |
| DDS-R054-17 | Projection exposes partial command batch | High     | Transaction-envelope-aware processing             |
| DDS-R054-18 | Export targets wrong dataset             | Critical | Persistent dataset identity                       |

### **15.10 Technical debt register**

Continuing from DDS-TD183 in Lesson 53:

| ID        | Outstanding capability                          | Priority |
| --------- | ----------------------------------------------- | -------- |
| DDS-TD184 | Full immutable event-envelope model             | High     |
| DDS-TD185 | Explicit event schema versions                  | Critical |
| DDS-TD186 | Event upcasting registry                        | Critical |
| DDS-TD187 | Persistent stream-head optimization             | High     |
| DDS-TD188 | Efficient snapshot-assisted append              | High     |
| DDS-TD189 | Snapshot schema evolution                       | High     |
| DDS-TD190 | Post-snapshot revision-gap validation           | High     |
| DDS-TD191 | Authenticated history integrity                 | Critical |
| DDS-TD192 | Privileged mutation protection                  | Critical |
| DDS-TD193 | Multi-stream atomic append                      | Critical |
| DDS-TD194 | Double-entry journal events                     | Critical |
| DDS-TD195 | Currency and precision contracts                | Critical |
| DDS-TD196 | Account lifecycle and reservation model         | High     |
| DDS-TD197 | Replicated event-store durability               | Critical |
| DDS-TD198 | Distributed stream ownership fencing            | Critical |
| DDS-TD199 | Partitioned subscription checkpoints            | High     |
| DDS-TD200 | General duplicate-event inbox                   | Critical |
| DDS-TD201 | Out-of-order delivery handling                  | Critical |
| DDS-TD202 | Command-batch projection visibility             | Critical |
| DDS-TD203 | Checkpoint integrity validation                 | Critical |
| DDS-TD204 | Projection lag versus corruption classification | High     |
| DDS-TD205 | Shadow projection rebuild                       | Critical |
| DDS-TD206 | Atomic projection publication                   | Critical |
| DDS-TD207 | Projection schema generations                   | High     |
| DDS-TD208 | Durable external export watermark               | Critical |
| DDS-TD209 | Incremental versioned external export           | High     |
| DDS-TD210 | Persistent external dataset identity            | Critical |
| DDS-TD211 | Concurrent export fencing                       | Critical |
| DDS-TD212 | Transactional outbox implementation             | High     |
| DDS-TD213 | Poison-event recovery workflow                  | High     |
| DDS-TD214 | Bitemporal reconstruction                       | High     |
| DDS-TD215 | Concurrent append stress tests                  | Critical |
| DDS-TD216 | Actual process-crash recovery tests             | Critical |
| DDS-TD217 | Event-store telemetry exporter                  | High     |
| DDS-TD218 | Native .NET and database integration tests      | High     |
| DDS-TD219 | Event retention and privacy governance          | Critical |
| DDS-TD220 | Bounded-memory replay and reconciliation        | High     |

Inherited technical debt remains outstanding unless explicitly resolved by a later implementation.

### **15.11 Production readiness checklist**

### **Event sourcing production readiness**

0/24

Define aggregate consistency boundaries

Define stable event and command identities

Enforce expected-version concurrency

Guarantee atomic event batch append

Validate idempotent command outcomes

Protect immutable event history

Implement deterministic replay

Validate snapshot identity and revision

Support event schema evolution

Define commit-safe subscription positions

Persist projection updates and checkpoints atomically

Handle duplicate and out-of-order delivery

Preserve required command-batch visibility

Implement projection freshness contracts

Independently reconcile projections

Implement shadow rebuild and safe publication

Fence distributed projection workers

Enforce authoritative double-entry financial invariants

Test crash recovery and unknown outcomes

Validate backup and disaster recovery

Budget event retention and replay capacity

Protect sensitive historical data

Monitor event-store and projection health

Validate external projection recovery

Copy checklist

## **16. References, implementation summary and next milestone**

### **16.1 Foundational reading**

| Reference                                                | Main contribution                              |
| -------------------------------------------------------- | ---------------------------------------------- |
| Martin Fowler — Event Sourcing                           | Event-oriented domain persistence              |
| Martin Fowler — CQRS                                     | Command/query model separation                 |
| Eric Evans — Domain-Driven Design                        | Aggregates and domain modeling                 |
| Greg Young — CQRS Documents                              | Event sourcing and CQRS architecture           |
| Pat Helland — Life Beyond Distributed Transactions       | Identity and distributed business workflows    |
| Martin Kleppmann — Designing Data-Intensive Applications | Logs, derived data and distributed consistency |
| Jim Gray and Andreas Reuter — Transaction Processing     | Transaction and recovery foundations           |

### **16.2 Official documentation and repositories**

| Technology         | Reference                                                                                                                     |
| ------------------ | ----------------------------------------------------------------------------------------------------------------------------- |
| Event sourcing     | [Martin Fowler — Event Sourcing](https://martinfowler.com/eaaDev/EventSourcing.html?utm_source=chatgpt.com)                   |
| CQRS               | [Martin Fowler — CQRS](https://martinfowler.com/bliki/CQRS.html?utm_source=chatgpt.com)                                       |
| Azure architecture | [Event Sourcing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/event-sourcing?utm_source=chatgpt.com) |
| Azure architecture | [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs?utm_source=chatgpt.com)                     |
| KurrentDB          | [Official documentation](https://docs.kurrent.io/?utm_source=chatgpt.com)                                                     |
| Marten             | [Official documentation](https://martendb.io/?utm_source=chatgpt.com)                                                         |
| Marten             | [Source repository](https://github.com/JasperFx/marten?utm_source=chatgpt.com)                                                |
| SQLite             | [Transaction documentation](https://www.sqlite.org/lang_transaction.html?utm_source=chatgpt.com)                              |
| SQLite             | [Atomic commit](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                                              |
| SQLite             | [Isolation](https://www.sqlite.org/isolation.html?utm_source=chatgpt.com)                                                     |
| PostgreSQL         | [Official documentation](https://www.postgresql.org/docs/current/?utm_source=chatgpt.com)                                     |
| SQL Server         | [Official documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                                       |
| MySQL              | [InnoDB documentation](https://dev.mysql.com/doc/refman/8.4/en/innodb-storage-engine.html?utm_source=chatgpt.com)             |
| Kafka              | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                      |
| Azure Event Hubs   | [Documentation](https://learn.microsoft.com/en-us/azure/event-hubs/?utm_source=chatgpt.com)                                   |
| Azure Service Bus  | [Documentation](https://learn.microsoft.com/en-us/azure/service-bus-messaging/?utm_source=chatgpt.com)                        |
| Cosmos DB          | [Change feed](https://learn.microsoft.com/en-us/azure/cosmos-db/change-feed?utm_source=chatgpt.com)                           |
| DynamoDB           | [Transactions](https://docs.aws.amazon.com/amazondynamodb/latest/developerguide/transactions.html?utm_source=chatgpt.com)     |
| Debezium           | [Documentation](https://debezium.io/documentation/?utm_source=chatgpt.com)                                                    |

These are reference entry points. Their current contents were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                         | Result           |
| ------------------------------------ | ---------------- |
| Actual BankDDS v0.9 archive accessed | Successful       |
| Inherited interfaces inspected       | Yes              |
| Original regression suite            | 123 passed       |
| Original regression duration         | 2.828 seconds    |
| Inherited files preserved            | 36 of 36         |
| New implementation                   | `event_store.py` |
| New regression tests                 | 16 passed        |
| Complete regression suite            | 139 passed       |
| Complete regression duration         | 3.508 seconds    |
| Atomic append rollback               | Passed           |
| Command idempotency                  | Passed           |
| Duplicate event rejection            | Passed           |
| Snapshot validation                  | Passed           |
| Projection transaction rollback      | Passed           |
| Persistent checkpoint                | Passed           |
| Projection rebuild                   | Passed           |
| LSM and index integration            | Passed           |
| Query-engine integration             | Passed           |
| Final archive                        | 40 files         |
| ZIP integrity                        | Verified         |

### **16.4 Implementation limitations and decisions**

The principal decision was to implement an actual local transactional event store using SQLite while preserving the entire inherited BankDDS v0.9 package.

The following limitations must remain explicit:

| Area                | Limitation                                                             |
| ------------------- | ---------------------------------------------------------------------- |
| Distribution        | Event persistence is local, not Raft-replicated                        |
| Durability          | SQLite durability depends on filesystem and hardware behavior          |
| Immutability        | Application convention, not privileged tamper resistance               |
| Concurrency         | SQLite serializes writers; concurrent stress tests were not executed   |
| Financial model     | Single-stream nonnegative balances, not double-entry accounting        |
| Transactions        | No atomic cross-stream transfer                                        |
| Snapshots           | Full-prefix validation prevents replay acceleration                    |
| Schema evolution    | Upcasting and versioned reducers were discussed but not implemented    |
| Temporal model      | No recorded-time or bitemporal query implementation                    |
| Projection ordering | Local polling only, not distributed subscription processing            |
| Duplicate delivery  | Checkpoint-based local replay protection, not a general message inbox  |
| Batch visibility    | Projection batches can split an atomic command's event batch           |
| Reconciliation      | Latest-state comparison cannot prove historical processing correctness |
| Rebuild             | In-place reconstruction, not atomic shadow publication                 |
| External export     | No cross-store transaction or persistent external checkpoint           |
| Performance         | No production throughput or latency benchmark                          |
| Testing             | No process-kill, power-loss, native database or cloud tests            |
| C#                  | Examples were not compiled                                             |

All 139 tests passed, establishing the tested educational behavior. They do not establish production distributed event-store correctness.

### **16.5 Essential engineering principles**

| Principle                                    | Engineering implication                                |
| -------------------------------------------- | ------------------------------------------------------ |
| Events represent accepted domain facts       | Do not confuse commands with events                    |
| Event history is authoritative               | Read models remain derived                             |
| CQRS is independent of event sourcing        | Choose patterns separately                             |
| Stream revision protects aggregate ordering  | Use expected-version concurrency                       |
| Command identity protects retry semantics    | Preserve original request and outcome                  |
| Atomic append protects event batches         | Do not assume downstream atomic visibility             |
| Replay must be deterministic                 | Persist historical decisions and inputs                |
| Snapshots are derived state                  | Validate identity, revision and integrity              |
| Checkpoint and projection must agree         | Share a local transaction where possible               |
| Delivery is not the same as effect           | Establish idempotency at the actual effect boundary    |
| Global offsets have defined scope            | Do not confuse sequence allocation with commit order   |
| Projections may be stale or incomplete       | Authorize financial commands using authoritative state |
| Financial history requires invariants        | An event stream is not automatically a ledger          |
| Rebuildability requires operational capacity | Measure replay and recovery costs                      |
| Local ACID is not distributed ACID           | State transaction boundaries explicitly                |

### **16.6 BankDDS implementation evolution**

04080120160v0.1v0.2v0.3v0.4v0.5v0.6v0.7v0.8v0.9v0.10

| Version | Implemented capability                      |
| ------- | ------------------------------------------- |
| v0.1    | Deterministic distributed communication     |
| v0.2    | Consistency models and history checking     |
| v0.3    | Educational Raft consensus                  |
| v0.4    | Committed-state replication                 |
| v0.5    | Persistent transaction coordination         |
| v0.6    | Partition placement and controlled movement |
| v0.7    | Distributed query planning and execution    |
| v0.8    | Persistent LSM storage                      |
| v0.9    | Persistent secondary-index projections      |
| v0.10   | Persistent event store and CQRS             |
| v0.11   | Change Data Capture — next                  |

### **16.7 Master curriculum progress**

# **51.92%**

54 covered · 50 remaining

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

10/14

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
| 55     | Change Data Capture Engineering      | v0.11   | Next     |
| 56     | Distributed Caching Architecture     | v0.12   | Pending  |
| 57     | Distributed Messaging Architecture   | v0.13   | Pending  |
| 58     | Distributed Data Platform Capstone   | v1.0    | Pending  |

# **Next lesson — Lesson 55: Change Data Capture Engineering**

Lesson 54 established authoritative event persistence and rebuildable read projections.

Lesson 55 will investigate how to capture committed changes from existing transactional databases and deliver them reliably into downstream data systems.

\#chatgpt-mermaid-\_r_8v9\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_8v9\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8v9\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_8v9\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_8v9\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_8v9\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_8v9\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_8v9\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_8v9\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_8v9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8v9\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8v9\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_8v9\_ p{margin:0;}#chatgpt-mermaid-\_r_8v9\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_8v9\_ .label text,#chatgpt-mermaid-\_r_8v9\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .node rect,#chatgpt-mermaid-\_r_8v9\_ .node circle,#chatgpt-mermaid-\_r_8v9\_ .node ellipse,#chatgpt-mermaid-\_r_8v9\_ .node polygon,#chatgpt-mermaid-\_r_8v9\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .rough-node .label text,#chatgpt-mermaid-\_r_8v9\_ .node .label text,#chatgpt-mermaid-\_r_8v9\_ .image-shape .label,#chatgpt-mermaid-\_r_8v9\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_8v9\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .rough-node .label,#chatgpt-mermaid-\_r_8v9\_ .node .label,#chatgpt-mermaid-\_r_8v9\_ .image-shape .label,#chatgpt-mermaid-\_r_8v9\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_8v9\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_8v9\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8v9\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8v9\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_8v9\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8v9\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8v9\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8v9\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_8v9\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_8v9\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_8v9\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_8v9\_ .icon-shape,#chatgpt-mermaid-\_r_8v9\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_8v9\_ .icon-shape p,#chatgpt-mermaid-\_r_8v9\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_8v9\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_8v9\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_8v9\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_8v9\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_8v9\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_8v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_8v9\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_8v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_8v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8v9\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_8v9\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_8v9\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8v9\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_8v9\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_8v9\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_8v9\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .node rect,#chatgpt-mermaid-\_r_8v9\_ .node circle,#chatgpt-mermaid-\_r_8v9\_ .node ellipse,#chatgpt-mermaid-\_r_8v9\_ .node polygon,#chatgpt-mermaid-\_r_8v9\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_8v9\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_8v9\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_8v9\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_8v9\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_8v9\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source databaseTransaction logCDC connectorDurable change streamConsumer checkpointTarget databaseSearch indexAnalyticsReconciliation

## **Complete Lesson 55 prompt**

Start Lesson 55 — Change Data Capture Engineering.

Continue Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Include CDC fundamentals, log-based CDC, trigger-based CDC, polling-based CDC, timestamp-based extraction, transaction-log mining, physical versus logical changes, row-level changes, before and after images, insert/update/delete events, tombstones, primary-key changes, transaction boundaries, transaction envelopes, commit ordering, source positions, LSNs, WAL positions, binlog coordinates, GTIDs, offsets, checkpoints, watermarks, source epochs, transaction identity, event identity and schema history.

Include SQL Server transaction-log architecture, SQL Server CDC, Change Tracking, capture and cleanup jobs, LSN mapping, PostgreSQL WAL, logical decoding, replication slots, publication/subscription, pgoutput, replica identity, MySQL binary logs, row-based replication, GTIDs, binlog retention, Oracle redo and GoldenGate architectural concepts, Debezium, Kafka Connect, Azure Data Factory, Azure Event Hubs, Databricks Lakeflow Connect and representative managed CDC architectures.

Include consistent initial snapshots, snapshot isolation, snapshot-plus-streaming boundaries, incremental snapshots, chunked backfill, low and high watermarks, concurrent mutations during snapshots, duplicate changes, missing changes, out-of-order delivery, transaction-preserving application, idempotent upserts, conditional version checks, delete propagation, schema evolution, DDL handling, connector restart, offset recovery, source failover, timeline changes, log retention, replication-slot retention, backpressure, poison records, dead-letter handling, rebootstrap, target reconciliation, shadow targets and safe cutover.

Distinguish CDC from event sourcing, transactional outbox, database replication, ordinary ETL, streaming ingestion, audit logging and message brokers. Explain why allocated sequence values are not necessarily commit-ordered positions, why a checkpoint does not independently prove target correctness and why exactly-once delivery does not establish exactly-once financial effects.

Include mathematical models for change generation, network bandwidth, log retention, backlog growth, catch-up duration, snapshot duration, target apply capacity, replication amplification, partition skew, batch sizing, checkpoint frequency and recovery-time objectives.

Implement BankDDS v0.10 to v0.11 using the actual previous package. Inspect all relevant inherited interfaces and preserve inherited files and regression tests.

Implement an educational persistent CDC subsystem with a transactional source mutation and change-log boundary, stable change identities, committed transaction envelopes, source history identity, ordered change positions, consistent snapshot extraction, snapshot boundary tracking, durable consumer checkpoints, atomic local target application and checkpoint persistence, idempotent replay, delete propagation, transaction-batch preservation, conflicting duplicate detection, source-position validation, restart recovery and independent source-to-target reconciliation.

Where feasible, integrate the actual v0.10 event store as a committed-event source adapter, v0.8 LSM storage as an external target, v0.9 secondary-index projections and v0.7 query engine. Clearly distinguish event-store subscriptions from actual database transaction-log CDC. Clearly distinguish atomic local target application from nontransactional external target updates.

Do not claim actual SQL Server transaction-log mining, PostgreSQL logical decoding, MySQL binlog parsing, replicated durability, distributed atomicity or exactly-once external effects unless actually implemented and validated.

Include executable tests for committed versus rolled-back changes, snapshot boundaries, concurrent snapshot mutation modeling, ordered transaction batches, duplicate delivery, conflicting duplicates, checkpoint recovery, interrupted apply, deletion, missing changes, stale source identity, reconciliation, restart persistence and inherited integration. Execute the complete inherited and new regression suite.

Include enterprise banking scenarios for core banking replication, payment reconciliation, ledger CDC, fraud analytics, regulatory reporting, operational data stores, data warehouses, zero-downtime migration, source failover and settlement correctness. Preserve authoritative financial transaction boundaries and explain why row-level change capture does not independently establish accounting correctness.

Include mathematical foundations, internal architecture diagrams, message-sequence diagrams, SQL Server, PostgreSQL, MySQL, Python and C# examples, representative source-code investigation, actual implementation measurements, observability, controlled laboratories, production recovery runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Build upon Lessons 37, 43 and 45–54 without unnecessary repetition. Follow our established 16-section learning standard. Distinguish actual executed tests and measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 55&#x20;

## **Lesson 54 deliverables**

**BankDDS v0.10 — Complete package**

40 files, including all inherited modules and the new transactional event store

**Event-store implementation**

Atomic append, command identity, replay, snapshots, projections and inherited integration

**Event-store regression tests**

16 new executable tests

**Implementation documentation**

Transaction contracts, execution instructions and implementation limitations

**Complete regression evidence**

139 tests passed in 3.508 seconds — actual execution

**Lesson 54 completed.** BankDDS v0.10 is ready as the educational implementation baseline for Lesson 55 — Change Data Capture Engineering. Four lessons remain in Phase 04, and 50 lessons remain in the complete master curriculum.
