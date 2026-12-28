# **Lesson 009 — High-Level Design, Low-Level Design and Architecture Diagrams**

# **1. Lesson Context and Engineering Motivation**

Software architecture is the process of transforming business objectives, functional requirements, quality attributes and engineering constraints into a coherent system that can be implemented, deployed, operated, maintained and evolved.

A system design is not simply a diagram containing an API gateway, load balancer, Redis cache, database and message broker.

A complete system design must explain:

- What the system must accomplish.
- How responsibilities are divided.
- How components communicate.
- Where authoritative data resides.
- How correctness and business invariants are preserved.
- How the system behaves under concurrency and failure.
- How quality requirements are satisfied.
- Why particular architectural decisions were made.
- How the proposed design can be implemented and verified.

The central objective of this lesson is to learn how to progressively transform an abstract business problem into an implementable engineering design.

## **1.1. Position in our learning roadmap**

| Lesson  | Engineering foundation                                            |
| ------- | ----------------------------------------------------------------- |
| 001     | Systems and system design                                         |
| 002     | Components, interfaces and boundaries                             |
| 003     | Functional and business requirements                              |
| 004     | Non-functional requirements and quality attributes                |
| 005     | Client-server architecture                                        |
| 006     | State, sessions and persistence                                   |
| 007     | Correctness, invariants and contracts                             |
| 008     | Abstraction, encapsulation, coupling and cohesion                 |
| **009** | **High-level design, low-level design and architecture diagrams** |
| 010     | Engineering trade-offs and system design methodology              |

Lesson 009 integrates the preceding eight lessons into a systematic architectural design process.

## **1.2. From business requirements to running software**

This is a conceptual progression, not a mandatory waterfall process. Real engineering teams repeatedly revisit requirements, architecture and implementation as new information becomes available.

## **1.3. Running engineering scenario**

Throughout this lesson, we will design a simplified enterprise banking transfer system.

The system must support:

- Account-to-account transfers in SGD.
- Account balance validation.
- Atomic debit and credit.
- Double-entry journal recording.
- Concurrent transfer processing.
- Idempotent request handling.
- Transaction auditing.
- Failure recovery.
- Asynchronous notification.
- Operational monitoring.

We will progressively refine this design from business requirements through architecture, database schema, API contracts, concurrency control and standalone C# implementation.

The production architecture and the standalone educational implementation will be explicitly distinguished.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisites**

| Knowledge area             | Required understanding                          |
| -------------------------- | ----------------------------------------------- |
| Programming                | C#, classes, interfaces, records and exceptions |
| Data structures            | Dictionaries, collections and graphs            |
| Client-server architecture | Requests, responses and service boundaries      |
| Databases                  | Tables, primary keys and transactions           |
| Correctness                | Preconditions, postconditions and invariants    |
| Concurrency                | Shared mutable state and race conditions        |
| Modularity                 | Abstraction, coupling and cohesion              |
| Requirements               | Functional requirements and quality attributes  |

Advanced distributed transactions, consensus, networking and database internals will be developed in later phases.

## **2.2. Learning objectives**

By the end of this lesson, you should be able to transform requirements into architecture views, distinguish HLD from LLD, select appropriate diagram types, model static and dynamic system behavior, define interfaces and transaction boundaries, maintain architectural traceability, and evaluate whether an implementation conforms to its design.

The goal is not memorizing diagram notation. It is learning to communicate and reason about engineering decisions at the appropriate abstraction level.

# **3. Terminology and Foundational Concepts**

## **3.1. Architecture versus design versus implementation**

| Concept           | Definition                                                            | Banking example                               |
| ----------------- | --------------------------------------------------------------------- | --------------------------------------------- |
| Architecture      | Fundamental system structures, relationships and governing principles | Ledger ownership and transaction boundaries   |
| High-level design | Major components and their interactions                               | Transfer API, ledger and notification worker  |
| Low-level design  | Detailed behavior and internal structure                              | Transfer service methods and locking strategy |
| Implementation    | Executable realization of the design                                  | ASP.NET Core endpoints and SQL transactions   |
| Deployment        | Placement of software onto execution environments                     | Application replicas and managed SQL database |
| Operation         | Running and maintaining the deployed system                           | Monitoring, recovery and incident response    |

All architecture is design, but not every design decision is architecturally significant.

Changing a local variable name is a design or implementation decision. Changing from a single transactional ledger to independently owned distributed account balances is likely an architectural decision because it changes correctness, failure modes, operational complexity and coordination requirements.

## **3.2. Architecturally significant decisions**

A decision becomes architecturally significant when it materially affects one or more of the following:

| Dimension          | Example                                                 |
| ------------------ | ------------------------------------------------------- |
| System structure   | Modular monolith versus microservices                   |
| Quality attributes | Synchronous versus asynchronous processing              |
| Data ownership     | Centralized versus partitioned ledger                   |
| Correctness        | Atomic transaction versus eventual consistency          |
| Security           | Public versus private network boundary                  |
| Cost               | Managed database versus self-managed cluster            |
| Evolution          | Versioned API versus tightly coupled internal interface |
| Risk               | Single-region versus multi-region deployment            |

Architectural significance is contextual. A seemingly small database indexing decision can become architecturally significant if the system cannot satisfy its latency requirements without it.

## **3.3. High-Level Design**

HLD describes the system at the level of major architectural building blocks.

Typical HLD contents include system boundaries, external actors, major applications and services, communication protocols, data stores, data ownership, deployment topology, security boundaries, scalability strategy, failure handling and important architectural decisions.

\#chatgpt-mermaid-\_r_a5e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a5e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5e\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a5e\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a5e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a5e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a5e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a5e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a5e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5e\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a5e\_ p{margin:0;}#chatgpt-mermaid-\_r_a5e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a5e\_ .label text,#chatgpt-mermaid-\_r_a5e\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .node rect,#chatgpt-mermaid-\_r_a5e\_ .node circle,#chatgpt-mermaid-\_r_a5e\_ .node ellipse,#chatgpt-mermaid-\_r_a5e\_ .node polygon,#chatgpt-mermaid-\_r_a5e\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .rough-node .label text,#chatgpt-mermaid-\_r_a5e\_ .node .label text,#chatgpt-mermaid-\_r_a5e\_ .image-shape .label,#chatgpt-mermaid-\_r_a5e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a5e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .rough-node .label,#chatgpt-mermaid-\_r_a5e\_ .node .label,#chatgpt-mermaid-\_r_a5e\_ .image-shape .label,#chatgpt-mermaid-\_r_a5e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a5e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a5e\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5e\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5e\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a5e\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a5e\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5e\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a5e\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a5e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a5e\_ .icon-shape,#chatgpt-mermaid-\_r_a5e\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a5e\_ .icon-shape p,#chatgpt-mermaid-\_r_a5e\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a5e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a5e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a5e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a5e\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a5e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a5e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a5e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a5e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a5e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a5e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a5e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a5e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a5e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .node rect,#chatgpt-mermaid-\_r_a5e\_ .node circle,#chatgpt-mermaid-\_r_a5e\_ .node ellipse,#chatgpt-mermaid-\_r_a5e\_ .node polygon,#chatgpt-mermaid-\_r_a5e\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a5e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a5e\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a5e\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a5e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking CustomerAPI GatewayTransfer ApplicationFinancial DatabaseOutbox DispatcherMessage BrokerNotification WorkerExternal Notification Provider

This diagram communicates the major building blocks. It does not specify the transfer method signature, SQL locking behavior or idempotency implementation.

## **3.4. Low-Level Design**

LLD refines architectural components into implementable structures and algorithms.

Typical LLD contents include classes, interfaces, methods, data structures, algorithms, API schemas, database constraints, transaction boundaries, synchronization mechanisms, state transitions, exception handling and detailed execution flows.

\#chatgpt-mermaid-\_r_a5f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a5f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a5f\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a5f\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a5f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a5f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a5f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a5f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a5f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a5f\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5f\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a5f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a5f\_ p{margin:0;}#chatgpt-mermaid-\_r_a5f\_ g.classGroup text{fill:rgb(31, 78, 148);stroke:none;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:10px;}#chatgpt-mermaid-\_r_a5f\_ g.classGroup text .title{font-weight:bolder;}#chatgpt-mermaid-\_r_a5f\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a5f\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a5f\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .nodeLabel,#chatgpt-mermaid-\_r_a5f\_ .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .noteLabel .nodeLabel,#chatgpt-mermaid-\_r_a5f\_ .noteLabel .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a5f\_ .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .labelBkg{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a5f\_ .edgeLabel .label span{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a5f\_ .classTitle{font-weight:bolder;}#chatgpt-mermaid-\_r_a5f\_ .node rect,#chatgpt-mermaid-\_r_a5f\_ .node circle,#chatgpt-mermaid-\_r_a5f\_ .node ellipse,#chatgpt-mermaid-\_r_a5f\_ .node polygon,#chatgpt-mermaid-\_r_a5f\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ .divider{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ g.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a5f\_ g.classGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a5f\_ g.classGroup line{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ .classLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_a5f\_ .classLabel .label{fill:rgb(31, 78, 148);font-size:10px;}#chatgpt-mermaid-\_r_a5f\_ .relation{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_a5f\_ .dashed-line{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a5f\_ .dotted-line{stroke-dasharray:1 2;}#chatgpt-mermaid-\_r_a5f\_ [id$="-compositionStart"],#chatgpt-mermaid-\_r_a5f\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-compositionEnd"],#chatgpt-mermaid-\_r_a5f\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_a5f\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-dependencyEnd"],#chatgpt-mermaid-\_r_a5f\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-extensionStart"],#chatgpt-mermaid-\_r_a5f\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-extensionEnd"],#chatgpt-mermaid-\_r_a5f\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-aggregationStart"],#chatgpt-mermaid-\_r_a5f\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-aggregationEnd"],#chatgpt-mermaid-\_r_a5f\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-lollipopStart"],#chatgpt-mermaid-\_r_a5f\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ [id$="-lollipopEnd"],#chatgpt-mermaid-\_r_a5f\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a5f\_ .edgeTerminals{font-size:11px;line-height:initial;}#chatgpt-mermaid-\_r_a5f\_ .classTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a5f\_ .edgeLabel[data-look="neo"]{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a5f\_ .edgeLabel[data-look="neo"] p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5f\_ .edgeLabel[data-look="neo"] rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a5f\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a5f\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a5f\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a5f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a5f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a5f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}TransferService+Execute(TransferCommand) : TransferReceiptTransferCommand+Guid RequestId+string SourceAccount+string DestinationAccount+long AmountMinor«interface»ITransferStore+ExecuteAtomically(command) : TransferReceiptSqlTransferStore+ExecuteAtomically(command) : TransferReceiptTransferReceipt+Guid TransferId+long AmountMinor

## **3.5. HLD versus LLD comparison**

| Dimension        | HLD                                        | LLD                                   |
| ---------------- | ------------------------------------------ | ------------------------------------- |
| Primary concern  | System organization                        | Detailed implementation               |
| Granularity      | Systems, applications, modules             | Classes, methods, tables              |
| Audience         | Architects, leads, stakeholders            | Developers, technical leads           |
| Communication    | Protocols and service relationships        | Method calls and exact contracts      |
| Data             | Ownership and storage selection            | Columns, indexes and constraints      |
| Concurrency      | Overall coordination strategy              | Locks, isolation and algorithms       |
| Security         | Trust boundaries and identity architecture | Authorization checks and validation   |
| Failure handling | Recovery and resilience strategy           | Exception paths and state transitions |
| Performance      | Capacity and latency budgets               | Allocation, query and algorithm costs |
| Typical output   | Architecture document                      | Technical design specification        |

There is no universal boundary separating HLD and LLD. The appropriate level depends on the decision being communicated.

## **3.6. Architecture description terminology**

| Term                   | Meaning                                                     |
| ---------------------- | ----------------------------------------------------------- |
| Stakeholder            | Person, team or organization with an interest in the system |
| Concern                | A stakeholder interest, such as security or availability    |
| Viewpoint              | Conventions for constructing and interpreting a view        |
| View                   | Architecture representation addressing particular concerns  |
| Model                  | Structured representation of some system aspect             |
| Diagram                | Visual presentation of a model or part of it                |
| Architecture rationale | Explanation of why decisions were made                      |
| Correspondence         | Relationship between architecture elements across views     |

A diagram is not necessarily a complete model, and a collection of diagrams is not automatically a complete architecture description.

# **4. Conceptual Mental Models and Architecture Abstraction Levels**

## **4.1. Architecture as progressive refinement**

The same system can be described at multiple abstraction levels.

ContextContainerComponentCode

**System context:** Show users, the system boundary and external systems.

Four representations of the same proposed system, not four different architectures.

## **4.2. Conceptual, logical and physical architecture**

These three abstraction levels answer different questions.

| Level      | Main question                                           | Example                                  |
| ---------- | ------------------------------------------------------- | ---------------------------------------- |
| Conceptual | What capabilities and concepts exist?                   | Payment initiation and financial posting |
| Logical    | How are responsibilities and information organized?     | Transfer module and ledger module        |
| Physical   | Which concrete technologies realize the logical design? | ASP.NET Core and Azure SQL Database      |
| Deployment | Where and how do those technologies execute?            | Application replicas in an Azure region  |

A logical architecture should generally remain understandable without knowledge of a particular cloud vendor.

**Conceptual**

Business capabilities

**Logical**

Software responsibilities

**Physical**

Technology realization

The mapping is not necessarily one-to-one. Multiple logical modules may execute within a single ASP.NET Core application.

## **4.3. Architecture domains**

Enterprise architecture often organizes concerns into several domains.

| Architecture domain         | Focus                                      | Banking example                              |
| --------------------------- | ------------------------------------------ | -------------------------------------------- |
| Business architecture       | Capabilities, processes and value streams  | Payment processing capability                |
| Application architecture    | Software responsibilities and interactions | Transfer and ledger modules                  |
| Data architecture           | Data models, ownership and lifecycle       | Accounts, journals and audit records         |
| Technology architecture     | Technology platforms and standards         | .NET, SQL Server and messaging               |
| Infrastructure architecture | Compute, storage and networking            | Virtual networks and database infrastructure |
| Security architecture       | Trust, identity and protection             | Authorization and private endpoints          |
| Deployment architecture     | Runtime placement and topology             | Application instances across zones           |
| Operational architecture    | Monitoring, support and recovery           | Telemetry and recovery runbooks              |

These are overlapping concern areas, not mutually exclusive layers.

## **4.4. Multiple views of one system**

An architecture resembles a building engineering specification.

A floor plan, electrical diagram, structural model and plumbing diagram all describe the same building but emphasize different concerns.

Similarly, a banking architecture needs several views.

No single diagram can adequately communicate every architectural concern.

# **5. Mathematical Foundations and Formal Architecture Models**

## **5.1. Architecture as a graph**

A simplified architecture can be represented as a directed, labeled multigraph:

\\[ G=(V,E,\tau,\lambda) \\]

Where:

| Symbol        | Meaning                        |
| ------------- | ------------------------------ |
| \\(V\\)       | Architectural elements         |
| \\(E\\)       | Relationships between elements |
| \\(\tau\\)    | Element-type mapping           |
| \\(\lambda\\) | Relationship-type mapping      |

Example:

\\[ V=\\{API,Transfer,Ledger,DB,Worker\\} \\]

Relationships can be labeled as synchronous calls, asynchronous messages, data reads, data writes, deployment relationships or compile-time dependencies.

Two components may have multiple different relationships. A single unlabeled arrow can therefore hide important architectural information.

## **5.2. Architecture adjacency matrix**

Consider the following synchronous dependency graph.

\#chatgpt-mermaid-\_r_a67\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a67\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a67\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a67\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a67\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a67\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a67\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a67\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a67\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a67\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a67\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a67\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a67\_ p{margin:0;}#chatgpt-mermaid-\_r_a67\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a67\_ .label text,#chatgpt-mermaid-\_r_a67\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .node rect,#chatgpt-mermaid-\_r_a67\_ .node circle,#chatgpt-mermaid-\_r_a67\_ .node ellipse,#chatgpt-mermaid-\_r_a67\_ .node polygon,#chatgpt-mermaid-\_r_a67\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .rough-node .label text,#chatgpt-mermaid-\_r_a67\_ .node .label text,#chatgpt-mermaid-\_r_a67\_ .image-shape .label,#chatgpt-mermaid-\_r_a67\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a67\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .rough-node .label,#chatgpt-mermaid-\_r_a67\_ .node .label,#chatgpt-mermaid-\_r_a67\_ .image-shape .label,#chatgpt-mermaid-\_r_a67\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a67\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a67\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a67\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a67\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a67\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a67\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a67\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a67\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a67\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a67\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a67\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a67\_ .icon-shape,#chatgpt-mermaid-\_r_a67\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a67\_ .icon-shape p,#chatgpt-mermaid-\_r_a67\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a67\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a67\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a67\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a67\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a67\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a67\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a67\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a67\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a67\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a67\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a67\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a67\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a67\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a67\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a67\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a67\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .node rect,#chatgpt-mermaid-\_r_a67\_ .node circle,#chatgpt-mermaid-\_r_a67\_ .node ellipse,#chatgpt-mermaid-\_r_a67\_ .node polygon,#chatgpt-mermaid-\_r_a67\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a67\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a67\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a67\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a67\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a67\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}APITransferLedgerRiskDatabase

Using the ordering API, Transfer, Ledger, Risk, Database:

\\[ M= \begin{bmatrix} 0&1&0&0&0\\\ 0&0&1&1&0\\\ 0&0&0&0&1\\\ 0&0&0&0&1\\\ 0&0&0&0&0 \end{bmatrix} \\]

The entry \\(M\_{ij}=1\\) indicates a direct dependency from element \\(i\\) to element \\(j\\).

The matrix power \\(M^k\\) counts directed walks of length \\(k\\) in this simple graph.

For example:

\\[ (M^3)\_{API,Database}=2 \\]

There are two length-three dependency paths:

\\[ API\rightarrow Transfer\rightarrow Ledger\rightarrow DB \\]

\\[ API\rightarrow Transfer\rightarrow Risk\rightarrow DB \\]

This helps analyze transitive dependencies, potential change propagation and failure propagation.

## **5.3. Architectural decomposition**

Let a system consist of implementation elements:

\\[ S=\\{e_1,e_2,\ldots,e_n\\} \\]

A decomposition into modules can be modeled as a partition:

\\[ P=\\{M_1,M_2,\ldots,M_k\\} \\]

For exclusive module ownership:

\\[ \bigcup\_{i=1}^{k}M_i=S \\]

\\[ M_i\cap M_j=\varnothing,\quad i\ne j \\]

Real architecture models may also contain overlapping concerns and shared infrastructure. The partition model is most appropriate when reasoning about exclusive ownership.

## **5.4. Abstraction mapping**

Define a mapping from detailed implementation elements to architectural components:

\\[ \alpha:V\_{LLD}\rightarrow V\_{HLD} \\]

For example:

| LLD element        | HLD component                 |
| ------------------ | ----------------------------- |
| TransferController | Transfer API                  |
| TransferService    | Transfer API                  |
| TransferValidator  | Transfer API                  |
| SqlTransferStore   | Financial persistence adapter |
| OutboxPublisher    | Outbox worker                 |

An HLD relationship can summarize many LLD relationships.

A design-conformance rule might require that every cross-component implementation dependency correspond to a permitted architectural relationship.

\\[ (u,v)\in E\_{LLD} \\]

\\[ \alpha(u)\ne\alpha(v) \Rightarrow (\alpha(u),\alpha(v))\in E\_{allowed} \\]

This is the mathematical basis for architecture dependency tests.

## **5.5. Requirements traceability**

Define:

\\[ R=\\{r_1,r_2,\ldots,r_m\\} \\]

\\[ D=\\{d_1,d_2,\ldots,d_n\\} \\]

\\[ T=\\{t_1,t_2,\ldots,t_k\\} \\]

Where \\(R\\) is the requirements set, \\(D\\) the design decisions and \\(T\\) the verification artifacts.

Traceability relationships:

\\[ Trace\_{RD}\subseteq R\times D \\]

\\[ Trace\_{DT}\subseteq D\times T \\]

Requirement design coverage:

\\[ C_D= \frac{|\\{r\in R:\exists d,(r,d)\in Trace\_{RD}\\}|} {|R|} \\]

Requirement verification coverage:

\\[ C_T= \frac{|\\{r\in R:\exists d,t,\ r\rightarrow d\rightarrow t\\}|} {|R|} \\]

Coverage does not prove correctness. A requirement may be linked to an inadequate design or an insufficient test.

## **5.6. Architecture as a constrained optimization problem**

Let \\(x\\) represent an architectural candidate.

An illustrative optimization model is:

\\[ \min_x \left( w_L L(x)+w_C C(x)+w_O O(x) \right) \\]

Subject to:

\\[ Availability(x)\geq A\_{min} \\]

\\[ Throughput(x)\geq X\_{min} \\]

\\[ Correctness(x)=true \\]

\\[ SecurityConstraints(x)=true \\]

Where:

- \\(L(x)\\): normalized latency cost.
- \\(C(x)\\): normalized financial cost.
- \\(O(x)\\): normalized operational complexity.
- \\(w_L,w_C,w_O\\): stakeholder-defined weights.

Financial correctness should generally be treated as a hard constraint rather than a quality that can be traded away for lower latency.

## **5.7. Design-space complexity**

For \\(n\\) labeled elements, the number of possible directed simple graphs without self-loops is:

\\[ 2^{n(n-1)} \\]

For ten elements:

\\[ 2^{90}\approx1.238\times10^{27} \\]

Most graphs are not meaningful architectures, but the result illustrates why architecture cannot be approached through exhaustive enumeration.

Engineers reduce the design space using requirements, domain knowledge, established patterns, constraints and empirical evidence.

# **6. Architecture Description Frameworks and Internal Mechanisms**

## **6.1. ISO/IEC/IEEE 42010 fundamentals**

ISO/IEC/IEEE 42010 provides concepts and requirements for architecture descriptions.

Its central idea is that architecture must be described in relation to stakeholders, concerns, viewpoints, views and architectural models.

\#chatgpt-mermaid-\_r_a6e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6e\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6e\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6e\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6e\_ p{margin:0;}#chatgpt-mermaid-\_r_a6e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6e\_ .label text,#chatgpt-mermaid-\_r_a6e\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .node rect,#chatgpt-mermaid-\_r_a6e\_ .node circle,#chatgpt-mermaid-\_r_a6e\_ .node ellipse,#chatgpt-mermaid-\_r_a6e\_ .node polygon,#chatgpt-mermaid-\_r_a6e\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6e\_ .node .label text,#chatgpt-mermaid-\_r_a6e\_ .image-shape .label,#chatgpt-mermaid-\_r_a6e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .rough-node .label,#chatgpt-mermaid-\_r_a6e\_ .node .label,#chatgpt-mermaid-\_r_a6e\_ .image-shape .label,#chatgpt-mermaid-\_r_a6e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6e\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6e\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6e\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6e\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6e\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6e\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6e\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6e\_ .icon-shape,#chatgpt-mermaid-\_r_a6e\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6e\_ .icon-shape p,#chatgpt-mermaid-\_r_a6e\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6e\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .node rect,#chatgpt-mermaid-\_r_a6e\_ .node circle,#chatgpt-mermaid-\_r_a6e\_ .node ellipse,#chatgpt-mermaid-\_r_a6e\_ .node polygon,#chatgpt-mermaid-\_r_a6e\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6e\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6e\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}System of InterestArchitectureArchitecture DescriptionStakeholdersConcernsViewpointsArchitecture ViewsArchitecture ModelsArchitecture RationaleCross-viewCorrespondences

This is a simplified teaching model, not a normative reproduction of the standard's complete metamodel.

## **6.2. Stakeholder and viewpoint mapping**

| Stakeholder        | Primary concerns                        | Appropriate views                  |
| ------------------ | --------------------------------------- | ---------------------------------- |
| Business sponsor   | Value, scope and business outcomes      | Business capability view           |
| Solution architect | System structure and trade-offs         | Context and container views        |
| Developer          | Interfaces and implementation           | Component and class views          |
| DBA                | Data integrity and database performance | ERD and transaction views          |
| Security engineer  | Trust, identity and attack surface      | Trust boundary and data flow views |
| SRE                | Availability and recoverability         | Deployment and runtime views       |
| Auditor            | Evidence and financial traceability     | Audit and lineage views            |
| Finance team       | Cost and financial correctness          | Cost model and ledger design       |

A viewpoint specifies how a view is constructed and interpreted. The view is the resulting representation.

## **6.3. The 4+1 architectural view model**

Philippe Kruchten's 4+1 model organizes architecture into four principal views connected through scenarios.

| View        | Banking representation                               |
| ----------- | ---------------------------------------------------- |
| Logical     | Account, payment and ledger domain objects           |
| Development | .NET assemblies, packages and module dependencies    |
| Process     | Request handling, concurrency and background workers |
| Physical    | Compute instances, databases and network topology    |
| Scenarios   | Successful transfer, rejection, retry and recovery   |

The scenarios help discover and validate relationships across the other four views.

## **6.4. The C4 model**

The C4 model, developed by Simon Brown, provides a hierarchical approach to software architecture visualization.

| Level | Name           | Focus                                        |
| ----- | -------------- | -------------------------------------------- |
| C1    | System context | People, systems and external relationships   |
| C2    | Container      | Applications and data stores                 |
| C3    | Component      | Internal responsibilities within a container |
| C4    | Code           | Implementation-level elements                |

In C4 terminology, a container is an application or data store that hosts functionality or data. It does not necessarily mean a Docker container.

C4 also supports supplementary system landscape, dynamic and deployment diagrams.

## **6.5. Framework comparison**

| Approach           | Primary purpose                                                |
| ------------------ | -------------------------------------------------------------- |
| ISO/IEC/IEEE 42010 | Architecture description concepts and requirements             |
| 4+1                | Organizing architectural concerns into complementary views     |
| C4                 | Communicating software structure through hierarchical diagrams |
| UML                | Standardized modeling of structure and behavior                |
| ArchiMate          | Enterprise architecture modeling                               |
| TOGAF              | Enterprise architecture development and governance framework   |
| ERD                | Data entities and relationships                                |
| DFD                | Data movement and transformation                               |

These approaches can be combined. For example, a C4 container diagram, UML sequence diagram and ERD can coexist within an architecture description organized around ISO 42010 concepts.

# **7. Detailed Architecture Design Process**

## **7.1. Engineering workflow**

\#chatgpt-mermaid-\_r_a6l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6l\_ p{margin:0;}#chatgpt-mermaid-\_r_a6l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6l\_ .label text,#chatgpt-mermaid-\_r_a6l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .node rect,#chatgpt-mermaid-\_r_a6l\_ .node circle,#chatgpt-mermaid-\_r_a6l\_ .node ellipse,#chatgpt-mermaid-\_r_a6l\_ .node polygon,#chatgpt-mermaid-\_r_a6l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6l\_ .node .label text,#chatgpt-mermaid-\_r_a6l\_ .image-shape .label,#chatgpt-mermaid-\_r_a6l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .rough-node .label,#chatgpt-mermaid-\_r_a6l\_ .node .label,#chatgpt-mermaid-\_r_a6l\_ .image-shape .label,#chatgpt-mermaid-\_r_a6l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6l\_ .icon-shape,#chatgpt-mermaid-\_r_a6l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6l\_ .icon-shape p,#chatgpt-mermaid-\_r_a6l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .node rect,#chatgpt-mermaid-\_r_a6l\_ .node circle,#chatgpt-mermaid-\_r_a6l\_ .node ellipse,#chatgpt-mermaid-\_r_a6l\_ .node polygon,#chatgpt-mermaid-\_r_a6l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify business objectivesIdentify stakeholders andconcernsDefine requirements andconstraintsModel domain and invariantsEstimate workload andcapacityDefine system contextIdentify architecturecandidatesEvaluate quality attributesand risksSelect and document HLDRefine components andinterfacesDefine data and transactionboundariesModel failure andconcurrency behaviorProduce LLDImplement and verifyRequirements satisfied?Deploy and operateNoYes

## **7.2. Worked banking requirements**

The following requirements are selected for our hypothetical banking system.

| ID   | Functional requirement                                     |
| ---- | ---------------------------------------------------------- |
| FR01 | Transfer funds between two valid accounts                  |
| FR02 | Reject invalid or nonpositive transfer amounts             |
| FR03 | Reject transfers with insufficient funds                   |
| FR04 | Commit debit and credit atomically                         |
| FR05 | Record a balanced financial journal                        |
| FR06 | Prevent duplicate effects for repeated request identifiers |
| FR07 | Record an event for downstream notification                |
| FR08 | Return a committed receipt or a defined rejection          |

Illustrative quality requirements:

| ID   | Quality requirement                                                          |
| ---- | ---------------------------------------------------------------------------- |
| QR01 | Support 500 peak transfer requests per second                                |
| QR02 | Achieve p95 response latency of at most 200 ms under the defined workload    |
| QR03 | Achieve 99.95% monthly service availability                                  |
| QR04 | Preserve committed transfers within the defined durability failure model     |
| QR05 | Recover critical transfer processing within 15 minutes of specified failures |
| QR06 | Enforce account-level authorization                                          |
| QR07 | Support financial audit and reconciliation                                   |
| QR08 | Allow notification processing to fail without reversing committed transfers  |

These are assumed design targets, not measured production capabilities.

## **7.3. Business invariants**

For a transfer of amount \\(a\\) from account \\(s\\) to account \\(d\\):

\\[ a>0 \\]

\\[ s\ne d \\]

\\[ B_s\geq a \\]

Successful state transition:

\\[ B'\_s=B_s-a \\]

\\[ B'\_d=B_d+a \\]

Conservation:

\\[ B'\_s+B'\_d=B_s+B_d \\]

Nonnegative balances:

\\[ B'\_s\geq0 \\]

\\[ B'\_d\geq0 \\]

For the simplified signed journal representation:

\\[ \sum\_{e\in Journal(t)}e.Amount=0 \\]

A production double-entry accounting model would also define account types, debit and credit conventions, currencies, posting dates, reversals and settlement semantics.

## **7.4. Identify architectural boundaries**

| Boundary             | Responsibility                   |
| -------------------- | -------------------------------- |
| Channel boundary     | Customer interaction             |
| Identity boundary    | Authentication and authorization |
| Application boundary | Transfer orchestration           |
| Transaction boundary | Atomic financial state changes   |
| Persistence boundary | Durable storage                  |
| Messaging boundary   | Asynchronous event delivery      |
| Operational boundary | Monitoring and recovery          |

A crucial decision is that the two balance updates, financial journal, successful idempotency record and outbox event must share one atomic transaction in the proposed baseline architecture.

This avoids introducing a distributed transaction into a problem that can initially be solved using one relational database.

# **8. Visual Architecture Diagrams and Modeling Techniques**

## **8.1. Architecture diagram catalog**

| Diagram          | Primary question                                            |
| ---------------- | ----------------------------------------------------------- |
| System context   | Who interacts with the system?                              |
| Container        | What applications and data stores exist?                    |
| Component        | How is an application internally organized?                 |
| Class            | What types and relationships implement behavior?            |
| Object           | What concrete objects exist at a particular instant?        |
| Sequence         | In what order do interactions occur?                        |
| Communication    | Which participants collaborate?                             |
| Activity         | What workflow and decision paths exist?                     |
| State machine    | How does an entity transition between states?               |
| Package          | How is source code organized?                               |
| Deployment       | Where do execution units run?                               |
| ERD              | How are data entities related?                              |
| DFD              | How does information move?                                  |
| Data lineage     | Where did information originate and how was it transformed? |
| Network topology | How are network resources connected?                        |
| Trust boundary   | Where do security assumptions change?                       |
| Timing           | How do events and states evolve over time?                  |
| Dependency graph | Which elements depend on others?                            |

## **8.2. C4 Level 1 — System context diagram**

\#chatgpt-mermaid-\_r_a6s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6s\_ p{margin:0;}#chatgpt-mermaid-\_r_a6s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6s\_ .label text,#chatgpt-mermaid-\_r_a6s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .node rect,#chatgpt-mermaid-\_r_a6s\_ .node circle,#chatgpt-mermaid-\_r_a6s\_ .node ellipse,#chatgpt-mermaid-\_r_a6s\_ .node polygon,#chatgpt-mermaid-\_r_a6s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6s\_ .node .label text,#chatgpt-mermaid-\_r_a6s\_ .image-shape .label,#chatgpt-mermaid-\_r_a6s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .rough-node .label,#chatgpt-mermaid-\_r_a6s\_ .node .label,#chatgpt-mermaid-\_r_a6s\_ .image-shape .label,#chatgpt-mermaid-\_r_a6s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6s\_ .icon-shape,#chatgpt-mermaid-\_r_a6s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6s\_ .icon-shape p,#chatgpt-mermaid-\_r_a6s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .node rect,#chatgpt-mermaid-\_r_a6s\_ .node circle,#chatgpt-mermaid-\_r_a6s\_ .node ellipse,#chatgpt-mermaid-\_r_a6s\_ .node polygon,#chatgpt-mermaid-\_r_a6s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking CustomerBanking Transfer SystemBank Operations OfficerAuditorIdentity ProviderNotification ProviderReporting PlatformInitiates transferInvestigates transactionsRequests audit evidenceValidates identitySends notificationPublishes financial information

This diagram intentionally hides internal services and databases.

It establishes system scope and external relationships.

## **8.3. C4 Level 2 — Container diagram**

\#chatgpt-mermaid-\_r_a6t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6t\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6t\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6t\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6t\_ p{margin:0;}#chatgpt-mermaid-\_r_a6t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6t\_ .label text,#chatgpt-mermaid-\_r_a6t\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .node rect,#chatgpt-mermaid-\_r_a6t\_ .node circle,#chatgpt-mermaid-\_r_a6t\_ .node ellipse,#chatgpt-mermaid-\_r_a6t\_ .node polygon,#chatgpt-mermaid-\_r_a6t\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6t\_ .node .label text,#chatgpt-mermaid-\_r_a6t\_ .image-shape .label,#chatgpt-mermaid-\_r_a6t\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6t\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .rough-node .label,#chatgpt-mermaid-\_r_a6t\_ .node .label,#chatgpt-mermaid-\_r_a6t\_ .image-shape .label,#chatgpt-mermaid-\_r_a6t\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6t\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6t\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6t\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6t\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6t\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6t\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6t\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6t\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6t\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6t\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6t\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6t\_ .icon-shape,#chatgpt-mermaid-\_r_a6t\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6t\_ .icon-shape p,#chatgpt-mermaid-\_r_a6t\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6t\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6t\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6t\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6t\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6t\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6t\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6t\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6t\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6t\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6t\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .node rect,#chatgpt-mermaid-\_r_a6t\_ .node circle,#chatgpt-mermaid-\_r_a6t\_ .node ellipse,#chatgpt-mermaid-\_r_a6t\_ .node polygon,#chatgpt-mermaid-\_r_a6t\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6t\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6t\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6t\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking Transfer SystemTransfer API - ASP.NET CoreFinancial Database - SQLOutbox Dispatcher - .NETWorkerMessage BrokerNotification WorkerCustomerMobile or Web ApplicationAPI GatewayIdentity and AuthorizationServicesNotification ProviderHTTPSHTTPS JSONSQL transactionRead and update outboxPublish eventsDeliver events

The gateway and identity integration are proposed production components. They are not part of the standalone in-memory implementation later in this lesson.

## **8.4. C4 Level 3 — Component diagram**

\#chatgpt-mermaid-\_r_a6u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6u\_ p{margin:0;}#chatgpt-mermaid-\_r_a6u\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6u\_ .label text,#chatgpt-mermaid-\_r_a6u\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .node rect,#chatgpt-mermaid-\_r_a6u\_ .node circle,#chatgpt-mermaid-\_r_a6u\_ .node ellipse,#chatgpt-mermaid-\_r_a6u\_ .node polygon,#chatgpt-mermaid-\_r_a6u\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .rough-node .label text,#chatgpt-mermaid-\_r_a6u\_ .node .label text,#chatgpt-mermaid-\_r_a6u\_ .image-shape .label,#chatgpt-mermaid-\_r_a6u\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a6u\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .rough-node .label,#chatgpt-mermaid-\_r_a6u\_ .node .label,#chatgpt-mermaid-\_r_a6u\_ .image-shape .label,#chatgpt-mermaid-\_r_a6u\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a6u\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6u\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6u\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6u\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a6u\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6u\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6u\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6u\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a6u\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a6u\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6u\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a6u\_ .icon-shape,#chatgpt-mermaid-\_r_a6u\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6u\_ .icon-shape p,#chatgpt-mermaid-\_r_a6u\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a6u\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a6u\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6u\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6u\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6u\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6u\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a6u\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a6u\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a6u\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .node rect,#chatgpt-mermaid-\_r_a6u\_ .node circle,#chatgpt-mermaid-\_r_a6u\_ .node ellipse,#chatgpt-mermaid-\_r_a6u\_ .node polygon,#chatgpt-mermaid-\_r_a6u\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a6u\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a6u\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a6u\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a6u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transfer APITransfer EndpointAuthorization ComponentCommand ValidatorTransfer Application ServiceDomain PolicyTransactional PersistenceAdapterFinancial DatabaseIdentity Provider

The diagram describes logical responsibilities. It does not require each component to be a separately deployed service or even a separate class.

## **8.5. C4 Level 4 — Code and UML class diagram**

\#chatgpt-mermaid-\_r_a6v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a6v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a6v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a6v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a6v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a6v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a6v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a6v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a6v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a6v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a6v\_ p{margin:0;}#chatgpt-mermaid-\_r_a6v\_ g.classGroup text{fill:rgb(31, 78, 148);stroke:none;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:10px;}#chatgpt-mermaid-\_r_a6v\_ g.classGroup text .title{font-weight:bolder;}#chatgpt-mermaid-\_r_a6v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a6v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a6v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .nodeLabel,#chatgpt-mermaid-\_r_a6v\_ .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .noteLabel .nodeLabel,#chatgpt-mermaid-\_r_a6v\_ .noteLabel .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a6v\_ .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .labelBkg{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a6v\_ .edgeLabel .label span{background:rgb(9, 23, 44);}#chatgpt-mermaid-\_r_a6v\_ .classTitle{font-weight:bolder;}#chatgpt-mermaid-\_r_a6v\_ .node rect,#chatgpt-mermaid-\_r_a6v\_ .node circle,#chatgpt-mermaid-\_r_a6v\_ .node ellipse,#chatgpt-mermaid-\_r_a6v\_ .node polygon,#chatgpt-mermaid-\_r_a6v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ .divider{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ g.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a6v\_ g.classGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6v\_ g.classGroup line{stroke:rgb(31, 78, 148);stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ .classLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_a6v\_ .classLabel .label{fill:rgb(31, 78, 148);font-size:10px;}#chatgpt-mermaid-\_r_a6v\_ .relation{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_a6v\_ .dashed-line{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a6v\_ .dotted-line{stroke-dasharray:1 2;}#chatgpt-mermaid-\_r_a6v\_ [id$="-compositionStart"],#chatgpt-mermaid-\_r_a6v\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-compositionEnd"],#chatgpt-mermaid-\_r_a6v\_ .composition{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_a6v\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-dependencyEnd"],#chatgpt-mermaid-\_r_a6v\_ .dependency{fill:rgb(175, 175, 175)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-extensionStart"],#chatgpt-mermaid-\_r_a6v\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-extensionEnd"],#chatgpt-mermaid-\_r_a6v\_ .extension{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-aggregationStart"],#chatgpt-mermaid-\_r_a6v\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-aggregationEnd"],#chatgpt-mermaid-\_r_a6v\_ .aggregation{fill:transparent!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-lollipopStart"],#chatgpt-mermaid-\_r_a6v\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ [id$="-lollipopEnd"],#chatgpt-mermaid-\_r_a6v\_ .lollipop{fill:rgb(9, 23, 44)!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a6v\_ .edgeTerminals{font-size:11px;line-height:initial;}#chatgpt-mermaid-\_r_a6v\_ .classTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a6v\_ .edgeLabel[data-look="neo"]{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a6v\_ .edgeLabel[data-look="neo"] p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6v\_ .edgeLabel[data-look="neo"] rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a6v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a6v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a6v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a6v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a6v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a6v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}TransferCommand+Guid RequestId+string Source+string Destination+long AmountMinorTransferService-ITransferStore store+Execute(command) : TransferReceipt«interface»ITransferStore+ExecuteAtomically(command) : TransferReceiptInMemoryTransferStore-object gate-StoreState state+ExecuteAtomically(command) : TransferReceiptTransferReceipt+Guid TransferId+Guid RequestId+long AmountMinor

## **8.6. UML relationship notation**

Composition and aggregation express modeling semantics; they should not be inferred automatically from every object reference in C#.

## **8.7. UML object diagram**

A class diagram defines types. An object diagram shows concrete instances at a particular moment.

Object diagrams are useful for explaining memory state, domain relationships and concrete execution examples.

## **8.8. UML sequence diagram — successful transfer**

Financial DatabaseTransfer ServiceTransfer APIFinancial DatabaseTransfer ServiceTransfer API#chatgpt-mermaid-\_r_a7c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7c\_ p{margin:0;}#chatgpt-mermaid-\_r_a7c\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_a7c\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_a7c\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7c\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_a7c\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_a7c\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_a7c\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_a7c\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7c\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_a7c\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_a7c\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_a7c\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_a7c\_ .labelText,#chatgpt-mermaid-\_r_a7c\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_a7c\_ .loopText,#chatgpt-mermaid-\_r_a7c\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_a7c\_ .sectionTitle,#chatgpt-mermaid-\_r_a7c\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_a7c\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_a7c\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7c\_ .noteText,#chatgpt-mermaid-\_r_a7c\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_a7c\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_a7c\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_a7c\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_a7c\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_a7c\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_a7c\_ .actor-man circle,#chatgpt-mermaid-\_r_a7c\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_a7c\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomerPOST /transfersAuthenticate and authorizeExecute(command)Begin transactionCheck idempotency and lock accountsAccount stateValidate financial invariantsUpdate both balancesInsert journal and receiptInsert outbox eventCommitCommit confirmedTransfer receipt201 CreatedCustomer

Time progresses downward.

The sequence diagram makes the transaction boundary and response timing explicit.

## **8.9. UML communication diagram**

A communication diagram emphasizes participant relationships rather than vertical timelines.

Numbered messages communicate ordering and nesting.

## **8.10. UML activity diagram**

\#chatgpt-mermaid-\_r_a7d\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7d\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7d\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7d\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7d\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7d\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7d\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7d\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7d\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7d\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7d\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7d\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7d\_ p{margin:0;}#chatgpt-mermaid-\_r_a7d\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a7d\_ .label text,#chatgpt-mermaid-\_r_a7d\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .node rect,#chatgpt-mermaid-\_r_a7d\_ .node circle,#chatgpt-mermaid-\_r_a7d\_ .node ellipse,#chatgpt-mermaid-\_r_a7d\_ .node polygon,#chatgpt-mermaid-\_r_a7d\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .rough-node .label text,#chatgpt-mermaid-\_r_a7d\_ .node .label text,#chatgpt-mermaid-\_r_a7d\_ .image-shape .label,#chatgpt-mermaid-\_r_a7d\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a7d\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .rough-node .label,#chatgpt-mermaid-\_r_a7d\_ .node .label,#chatgpt-mermaid-\_r_a7d\_ .image-shape .label,#chatgpt-mermaid-\_r_a7d\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a7d\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a7d\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7d\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7d\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a7d\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7d\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7d\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7d\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a7d\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a7d\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7d\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a7d\_ .icon-shape,#chatgpt-mermaid-\_r_a7d\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7d\_ .icon-shape p,#chatgpt-mermaid-\_r_a7d\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a7d\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a7d\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7d\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a7d\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a7d\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7d\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7d\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7d\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7d\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7d\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a7d\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a7d\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .node rect,#chatgpt-mermaid-\_r_a7d\_ .node circle,#chatgpt-mermaid-\_r_a7d\_ .node ellipse,#chatgpt-mermaid-\_r_a7d\_ .node polygon,#chatgpt-mermaid-\_r_a7d\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a7d\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a7d\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a7d\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a7d\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7d\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}StartReceive transfer requestValid and authorized?Return rejectionBegin transactionExisting request ID?Return existing receiptReject key conflictRead and lock accountsSufficient funds and validaccounts?RollbackApply debit and creditWrite journal, receipt andoutboxCommitReturn receiptEndNoYesMatching commandDifferent commandNoNoYes

The activity diagram emphasizes decisions, workflow and alternative paths.

## **8.11. UML state machine diagram**

A proposed durable transfer workflow may have the following lifecycle.

\#chatgpt-mermaid-\_r_a7k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7k\_ p{margin:0;}#chatgpt-mermaid-\_r_a7k\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a7k\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a7k\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ g.stateGroup rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7k\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_a7k\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_a7k\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_a7k\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_a7k\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7k\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_a7k\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_a7k\_ .edgeLabel .label rect{fill:rgb(9, 23, 44);opacity:0.5;}#chatgpt-mermaid-\_r_a7k\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7k\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7k\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_a7k\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_a7k\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_a7k\_ .node rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7k\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7k\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7k\_ .statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7k\_ .cluster-label,#chatgpt-mermaid-\_r_a7k\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7k\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7k\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7k\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_a7k\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_a7k\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_a7k\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_a7k\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(9, 23, 44);stroke:url(#chatgpt-mermaid-\_r_a7k\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ReceivedRejectedProcessingCommittedOutcomeUnknownValidation failedAcceptedTransaction committedDefinitive businessrejectionConfirmation unavailableDurable receipt foundSafe retry established

`OutcomeUnknown` describes uncertainty from an observer's perspective. It does not imply that the database itself has committed an ambiguous financial state.

The standalone implementation later in the lesson stores successful receipts rather than implementing this complete durable workflow state machine.

## **8.12. UML package diagram**

\#chatgpt-mermaid-\_r_a7l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7l\_ p{margin:0;}#chatgpt-mermaid-\_r_a7l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a7l\_ .label text,#chatgpt-mermaid-\_r_a7l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .node rect,#chatgpt-mermaid-\_r_a7l\_ .node circle,#chatgpt-mermaid-\_r_a7l\_ .node ellipse,#chatgpt-mermaid-\_r_a7l\_ .node polygon,#chatgpt-mermaid-\_r_a7l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .rough-node .label text,#chatgpt-mermaid-\_r_a7l\_ .node .label text,#chatgpt-mermaid-\_r_a7l\_ .image-shape .label,#chatgpt-mermaid-\_r_a7l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a7l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .rough-node .label,#chatgpt-mermaid-\_r_a7l\_ .node .label,#chatgpt-mermaid-\_r_a7l\_ .image-shape .label,#chatgpt-mermaid-\_r_a7l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a7l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a7l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a7l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a7l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a7l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a7l\_ .icon-shape,#chatgpt-mermaid-\_r_a7l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7l\_ .icon-shape p,#chatgpt-mermaid-\_r_a7l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a7l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a7l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a7l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a7l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a7l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a7l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .node rect,#chatgpt-mermaid-\_r_a7l\_ .node circle,#chatgpt-mermaid-\_r_a7l\_ .node ellipse,#chatgpt-mermaid-\_r_a7l\_ .node polygon,#chatgpt-mermaid-\_r_a7l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a7l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a7l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a7l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a7l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking.ApiBanking.ApplicationBanking.InfrastructureBanking.DomainBanking.Tests

This diagram describes source-code dependency direction.

It does not describe network traffic or runtime deployment.

## **8.13. UML deployment diagram**

\#chatgpt-mermaid-\_r_a7m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7m\_ p{margin:0;}#chatgpt-mermaid-\_r_a7m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a7m\_ .label text,#chatgpt-mermaid-\_r_a7m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .node rect,#chatgpt-mermaid-\_r_a7m\_ .node circle,#chatgpt-mermaid-\_r_a7m\_ .node ellipse,#chatgpt-mermaid-\_r_a7m\_ .node polygon,#chatgpt-mermaid-\_r_a7m\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .rough-node .label text,#chatgpt-mermaid-\_r_a7m\_ .node .label text,#chatgpt-mermaid-\_r_a7m\_ .image-shape .label,#chatgpt-mermaid-\_r_a7m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a7m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .rough-node .label,#chatgpt-mermaid-\_r_a7m\_ .node .label,#chatgpt-mermaid-\_r_a7m\_ .image-shape .label,#chatgpt-mermaid-\_r_a7m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a7m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a7m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a7m\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7m\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7m\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a7m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a7m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a7m\_ .icon-shape,#chatgpt-mermaid-\_r_a7m\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a7m\_ .icon-shape p,#chatgpt-mermaid-\_r_a7m\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a7m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a7m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a7m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a7m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a7m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a7m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a7m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .node rect,#chatgpt-mermaid-\_r_a7m\_ .node circle,#chatgpt-mermaid-\_r_a7m\_ .node ellipse,#chatgpt-mermaid-\_r_a7m\_ .node polygon,#chatgpt-mermaid-\_r_a7m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a7m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a7m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a7m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a7m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Azure Region - ProposedManaged Data ServicesAvailability Zone 2Availability Zone 1Zone-redundant Azure SQLService BusTransfer API Instance 2Transfer API Instance 1Outbox and NotificationWorkersCustomer DevicePublic Gateway

Actual zone support, failover behavior, service tiers and regional capabilities must be verified before selecting a production Azure configuration.

## **8.14. Entity-relationship diagram**

\#chatgpt-mermaid-\_r_a7t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a7t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a7t\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7t\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a7t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a7t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a7t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a7t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a7t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a7t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7t\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a7t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a7t\_ p{margin:0;}#chatgpt-mermaid-\_r_a7t\_ .entityBox{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7t\_ .relationshipLabelBox{fill:rgb(48, 48, 48);opacity:0.7;background-color:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a7t\_ .relationshipLabelBox rect{opacity:0.5;}#chatgpt-mermaid-\_r_a7t\_ .labelBkg{background-color:rgba(48, 48, 48, 0.5);}#chatgpt-mermaid-\_r_a7t\_ .edgeLabel{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7t\_ .edgeLabel .label rect{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a7t\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7t\_ .edgeLabel .label{fill:rgb(31, 78, 148);font-size:14px;}#chatgpt-mermaid-\_r_a7t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a7t\_ .edge-pattern-dashed{stroke-dasharray:8,8;}#chatgpt-mermaid-\_r_a7t\_ .node rect,#chatgpt-mermaid-\_r_a7t\_ .node circle,#chatgpt-mermaid-\_r_a7t\_ .node ellipse,#chatgpt-mermaid-\_r_a7t\_ .node polygon{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a7t\_ .relationshipLine{stroke:rgb(175, 175, 175);stroke-width:1px;fill:none;}#chatgpt-mermaid-\_r_a7t\_ .marker{fill:none!important;stroke:rgb(175, 175, 175)!important;stroke-width:1;}#chatgpt-mermaid-\_r_a7t\_ [data-look=neo].labelBkg{background-color:rgba(48, 48, 48, 0.5);}#chatgpt-mermaid-\_r_a7t\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a7t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a7t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a7t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a7t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a7t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a7t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ACCOUNTstringaccount_idPKstringcurrencybigintbalance_minorJOURNAL_ENTRYuuidtransfer_idPK,FKintline_numberPKstringaccount_idFKbigintsigned_amount_minorTRANSFERuuidtransfer_idPKstringsource_accountFKstringdestination_accountFKbigintamount_minorIDEMPOTENCY_RECORDstringclient_idPKuuidrequest_idPKuuidtransfer_idFKstringrequest_fingerprintOUTBOX_EVENTuuidevent_idPKuuidtransfer_idFKstringevent_typestringdelivery_statusreceivescontainsidentifiesproduces

The ERD describes structural relationships. It does not by itself guarantee that a transfer has exactly two balanced journal entries.

That requires additional transaction logic and integrity enforcement.

## **8.15. Data flow diagram**

\#chatgpt-mermaid-\_r_a84\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a84\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a84\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a84\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a84\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a84\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a84\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a84\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a84\_ p{margin:0;}#chatgpt-mermaid-\_r_a84\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a84\_ .label text,#chatgpt-mermaid-\_r_a84\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .node rect,#chatgpt-mermaid-\_r_a84\_ .node circle,#chatgpt-mermaid-\_r_a84\_ .node ellipse,#chatgpt-mermaid-\_r_a84\_ .node polygon,#chatgpt-mermaid-\_r_a84\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .rough-node .label text,#chatgpt-mermaid-\_r_a84\_ .node .label text,#chatgpt-mermaid-\_r_a84\_ .image-shape .label,#chatgpt-mermaid-\_r_a84\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a84\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .rough-node .label,#chatgpt-mermaid-\_r_a84\_ .node .label,#chatgpt-mermaid-\_r_a84\_ .image-shape .label,#chatgpt-mermaid-\_r_a84\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a84\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a84\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a84\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a84\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a84\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a84\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a84\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a84\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a84\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a84\_ .icon-shape,#chatgpt-mermaid-\_r_a84\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a84\_ .icon-shape p,#chatgpt-mermaid-\_r_a84\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a84\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a84\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a84\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a84\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a84\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a84\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a84\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a84\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .node rect,#chatgpt-mermaid-\_r_a84\_ .node circle,#chatgpt-mermaid-\_r_a84\_ .node ellipse,#chatgpt-mermaid-\_r_a84\_ .node polygon,#chatgpt-mermaid-\_r_a84\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a84\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a84\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a84\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a84\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Customer1. Validate request2. Post transferAccount balancesJournalOutbox3. Notify customerTransfer commandValidated commandAccount stateUpdated balancesFinancial entriesCommitted eventReceiptNotification

DFDs emphasize data movement and transformation rather than method invocation.

## **8.16. Data lineage diagram**

\#chatgpt-mermaid-\_r_a85\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a85\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a85\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a85\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a85\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a85\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a85\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a85\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a85\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a85\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a85\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a85\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a85\_ p{margin:0;}#chatgpt-mermaid-\_r_a85\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a85\_ .label text,#chatgpt-mermaid-\_r_a85\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .node rect,#chatgpt-mermaid-\_r_a85\_ .node circle,#chatgpt-mermaid-\_r_a85\_ .node ellipse,#chatgpt-mermaid-\_r_a85\_ .node polygon,#chatgpt-mermaid-\_r_a85\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .rough-node .label text,#chatgpt-mermaid-\_r_a85\_ .node .label text,#chatgpt-mermaid-\_r_a85\_ .image-shape .label,#chatgpt-mermaid-\_r_a85\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a85\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .rough-node .label,#chatgpt-mermaid-\_r_a85\_ .node .label,#chatgpt-mermaid-\_r_a85\_ .image-shape .label,#chatgpt-mermaid-\_r_a85\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a85\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a85\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a85\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a85\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a85\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a85\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a85\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a85\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a85\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a85\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a85\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a85\_ .icon-shape,#chatgpt-mermaid-\_r_a85\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a85\_ .icon-shape p,#chatgpt-mermaid-\_r_a85\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a85\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a85\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a85\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a85\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a85\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a85\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a85\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a85\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a85\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a85\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a85\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a85\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a85\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a85\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a85\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a85\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .node rect,#chatgpt-mermaid-\_r_a85\_ .node circle,#chatgpt-mermaid-\_r_a85\_ .node ellipse,#chatgpt-mermaid-\_r_a85\_ .node polygon,#chatgpt-mermaid-\_r_a85\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a85\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a85\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a85\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a85\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a85\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Customer transfer requestValidated transfer commandCommitted transfer recordFinancial journal entriesOutbox eventCDC or batch extractionBronze financial recordsSilver validated transactionsGold regulatory aggregatesRegulatory and managementreports

A production lineage model should also capture transformation versions, timestamps, source identifiers, data ownership and reconciliation controls.

This connects directly to data engineering and lakehouse architecture.

## **8.17. Network topology diagram**

\#chatgpt-mermaid-\_r_a8c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a8c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a8c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a8c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a8c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a8c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a8c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a8c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a8c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a8c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a8c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a8c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a8c\_ p{margin:0;}#chatgpt-mermaid-\_r_a8c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a8c\_ .label text,#chatgpt-mermaid-\_r_a8c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .node rect,#chatgpt-mermaid-\_r_a8c\_ .node circle,#chatgpt-mermaid-\_r_a8c\_ .node ellipse,#chatgpt-mermaid-\_r_a8c\_ .node polygon,#chatgpt-mermaid-\_r_a8c\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .rough-node .label text,#chatgpt-mermaid-\_r_a8c\_ .node .label text,#chatgpt-mermaid-\_r_a8c\_ .image-shape .label,#chatgpt-mermaid-\_r_a8c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a8c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .rough-node .label,#chatgpt-mermaid-\_r_a8c\_ .node .label,#chatgpt-mermaid-\_r_a8c\_ .image-shape .label,#chatgpt-mermaid-\_r_a8c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a8c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a8c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a8c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a8c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a8c\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a8c\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a8c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a8c\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a8c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a8c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a8c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a8c\_ .icon-shape,#chatgpt-mermaid-\_r_a8c\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a8c\_ .icon-shape p,#chatgpt-mermaid-\_r_a8c\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a8c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a8c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a8c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a8c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a8c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a8c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a8c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a8c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a8c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a8c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a8c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a8c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .node rect,#chatgpt-mermaid-\_r_a8c\_ .node circle,#chatgpt-mermaid-\_r_a8c\_ .node ellipse,#chatgpt-mermaid-\_r_a8c\_ .node polygon,#chatgpt-mermaid-\_r_a8c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a8c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a8c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a8c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a8c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a8c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Private Virtual NetworkPrivate Endpoint NetworkApplication NetworkSQL Private EndpointMessaging Private EndpointTransfer APIBackground WorkersInternet ClientWAF and Public IngressManaged SQL ServiceManaged Message Broker

This is a conceptual network topology, not a deployable Azure network configuration.

A detailed network design would additionally specify CIDR ranges, routes, DNS resolution, network security rules, outbound access and firewall policies.

## **8.18. Trust boundary diagram**

Crossing a trust boundary requires explicit consideration of authentication, authorization, encryption, validation and audit.

Private networking alone does not establish trust.

## **8.19. Timing diagram**

Illustrative timing diagram. Notification execution occurs after the financial commit and outside the synchronous transfer response path.

# **9. Worked Calculations and Engineering Examples**

## **9.1. Workload assumptions**

Suppose the hypothetical bank has:

| Parameter                             | Assumption     |
| ------------------------------------- | -------------- |
| Registered customers                  | 5,000,000      |
| Daily active customers                | 1,000,000      |
| Transfers per active customer per day | 3              |
| Peak-to-average traffic ratio         | 10             |
| Provisioned peak target               | 500 requests/s |

Daily transfers:

\\[ N=1,000,000\times3=3,000,000 \\]

Average throughput:

\\[ \lambda\_{avg}=\frac{3,000,000}{86,400} \\]

\\[ \lambda\_{avg}\approx34.72\text{ transfers/s} \\]

Estimated peak:

\\[ \lambda\_{peak}=34.72\times10 \\]

\\[ \lambda\_{peak}\approx347.22\text{ transfers/s} \\]

Provisioning for 500 requests/s gives approximately 44% headroom above this estimated peak, before accounting for retries, skew and growth.

## **9.2. Latency budget**

A proposed 200 ms response-time budget:

# **200 ms**

Allocated end-to-end budget

Network and gateway

30 ms

Authentication and authorization

20 ms

Application processing

20 ms

Database transaction

90 ms

Response processing

15 ms

Contingency

25 ms

\\[ 30+20+20+90+15+25=200\text{ ms} \\]

These are engineering allocations, not measured component percentiles. Summing component p95 values does not generally produce the end-to-end p95.

## **9.3. Critical-path analysis**

Suppose authentication and an independent risk lookup can run concurrently.

Sequential execution:

\\[ T\_{seq}=30+20+40+90+20 \\]

\\[ T\_{seq}=200\text{ ms} \\]

Ideal parallel execution:

\\[ T\_{par}=30+\max(20,40)+90+20 \\]

\\[ T\_{par}=180\text{ ms} \\]

The theoretical improvement is:

\\[ \frac{200-180}{200}=10\\% \\]

Parallelization is only valid when dependencies, security requirements and consistency semantics permit it.

## **9.4. Storage estimation**

Assume the following average logical storage per successful transfer:

| Record              | Bytes |
| ------------------- | ----- |
| Transfer record     | 256   |
| Two journal entries | 384   |
| Idempotency record  | 192   |
| Outbox event        | 512   |
| Total               | 1,344 |

Daily logical storage:

\\[ 3,000,000\times1,344 =4.032\times10^9\text{ bytes} \\]

Approximately 4.032 GB per day, using decimal units.

Annual logical storage:

\\[ 4.032\times365=1,471.68\text{ GB} \\]

Approximately 1.47 TB per year.

Indexes, database pages, transaction logs, replicas, backups, compression and retention policies change the actual physical storage requirements.

## **9.5. Interactive architecture capacity calculator**

### **Banking workload and capacity model**

Daily active customers

1,000,000

Daily transfers per customer3

Peak-to-average factor

10×

Mean response time

120 ms

Logical bytes per transfer

1,344 B

Daily transfers

# **3,000,000**

Average TPS

# **34.72**

Estimated peak TPS

# **347.22**

Mean peak in-flight requests

# **41.7**

Daily logical storage

# **4.03 GB**

Annual logical storage

# **1.47 TB**

Deterministic estimates using uniform daily averages, a configurable peak factor and Little's Law. These are not benchmark results.Reset assumptions

# **10. Architectural Alternatives and Trade-off Analysis**

## **10.1. Alternative A — Modular monolith**

\#chatgpt-mermaid-\_r_a9v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a9v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a9v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a9v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_a9v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a9v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a9v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a9v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a9v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a9v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a9v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a9v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a9v\_ p{margin:0;}#chatgpt-mermaid-\_r_a9v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a9v\_ .label text,#chatgpt-mermaid-\_r_a9v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .node rect,#chatgpt-mermaid-\_r_a9v\_ .node circle,#chatgpt-mermaid-\_r_a9v\_ .node ellipse,#chatgpt-mermaid-\_r_a9v\_ .node polygon,#chatgpt-mermaid-\_r_a9v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .rough-node .label text,#chatgpt-mermaid-\_r_a9v\_ .node .label text,#chatgpt-mermaid-\_r_a9v\_ .image-shape .label,#chatgpt-mermaid-\_r_a9v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a9v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .rough-node .label,#chatgpt-mermaid-\_r_a9v\_ .node .label,#chatgpt-mermaid-\_r_a9v\_ .image-shape .label,#chatgpt-mermaid-\_r_a9v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a9v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a9v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a9v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a9v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_a9v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a9v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a9v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a9v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_a9v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a9v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_a9v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a9v\_ .icon-shape,#chatgpt-mermaid-\_r_a9v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_a9v\_ .icon-shape p,#chatgpt-mermaid-\_r_a9v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_a9v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a9v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_a9v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a9v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a9v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a9v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a9v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a9v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a9v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_a9v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a9v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a9v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .node rect,#chatgpt-mermaid-\_r_a9v\_ .node circle,#chatgpt-mermaid-\_r_a9v\_ .node ellipse,#chatgpt-mermaid-\_r_a9v\_ .node polygon,#chatgpt-mermaid-\_r_a9v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a9v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a9v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a9v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a9v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_a9v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Single Banking ApplicationTransfer ModuleLedger ModuleRisk ModuleClientFinancial Database

Advantages include simple deployment, in-process communication, straightforward transactional coordination and lower operational complexity.

Limitations include shared deployment lifecycle, potentially shared resource contention and less independent scaling.

## **10.2. Alternative B — Independently deployed microservices**

\#chatgpt-mermaid-\_r_aai\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aai\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aai\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aai\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aai\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aai\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aai\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aai\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aai\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aai\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aai\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aai\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aai\_ p{margin:0;}#chatgpt-mermaid-\_r_aai\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aai\_ .label text,#chatgpt-mermaid-\_r_aai\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .node rect,#chatgpt-mermaid-\_r_aai\_ .node circle,#chatgpt-mermaid-\_r_aai\_ .node ellipse,#chatgpt-mermaid-\_r_aai\_ .node polygon,#chatgpt-mermaid-\_r_aai\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .rough-node .label text,#chatgpt-mermaid-\_r_aai\_ .node .label text,#chatgpt-mermaid-\_r_aai\_ .image-shape .label,#chatgpt-mermaid-\_r_aai\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aai\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .rough-node .label,#chatgpt-mermaid-\_r_aai\_ .node .label,#chatgpt-mermaid-\_r_aai\_ .image-shape .label,#chatgpt-mermaid-\_r_aai\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aai\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aai\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aai\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aai\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_aai\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aai\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aai\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aai\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_aai\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aai\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aai\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aai\_ .icon-shape,#chatgpt-mermaid-\_r_aai\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aai\_ .icon-shape p,#chatgpt-mermaid-\_r_aai\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_aai\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aai\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aai\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aai\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aai\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aai\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aai\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aai\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aai\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aai\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aai\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aai\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aai\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .node rect,#chatgpt-mermaid-\_r_aai\_ .node circle,#chatgpt-mermaid-\_r_aai\_ .node ellipse,#chatgpt-mermaid-\_r_aai\_ .node polygon,#chatgpt-mermaid-\_r_aai\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aai\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aai\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aai\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aai\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aai\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientGatewayPayment ServiceAccount ServiceLedger ServiceRisk ServicePayment DBAccount DBLedger DBRisk DB

This design introduces multiple independent data ownership and failure boundaries.

If account balance changes and financial posting are distributed across independently committed databases, a local SQL transaction is no longer sufficient to preserve the original cross-component atomicity guarantee.

The architecture requires a redesigned consistency model or an appropriate distributed coordination mechanism.

## **10.3. Alternative C — Transactional core with asynchronous peripheral services**

\#chatgpt-mermaid-\_r_aaj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aaj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aaj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aaj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aaj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aaj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aaj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aaj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aaj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aaj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aaj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aaj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aaj\_ p{margin:0;}#chatgpt-mermaid-\_r_aaj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_aaj\_ .label text,#chatgpt-mermaid-\_r_aaj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .node rect,#chatgpt-mermaid-\_r_aaj\_ .node circle,#chatgpt-mermaid-\_r_aaj\_ .node ellipse,#chatgpt-mermaid-\_r_aaj\_ .node polygon,#chatgpt-mermaid-\_r_aaj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .rough-node .label text,#chatgpt-mermaid-\_r_aaj\_ .node .label text,#chatgpt-mermaid-\_r_aaj\_ .image-shape .label,#chatgpt-mermaid-\_r_aaj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_aaj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .rough-node .label,#chatgpt-mermaid-\_r_aaj\_ .node .label,#chatgpt-mermaid-\_r_aaj\_ .image-shape .label,#chatgpt-mermaid-\_r_aaj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_aaj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_aaj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aaj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aaj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_aaj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aaj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aaj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aaj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_aaj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_aaj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aaj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_aaj\_ .icon-shape,#chatgpt-mermaid-\_r_aaj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_aaj\_ .icon-shape p,#chatgpt-mermaid-\_r_aaj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_aaj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_aaj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aaj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_aaj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_aaj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aaj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aaj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aaj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aaj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aaj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aaj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aaj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aaj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_aaj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_aaj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_aaj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .node rect,#chatgpt-mermaid-\_r_aaj\_ .node circle,#chatgpt-mermaid-\_r_aaj\_ .node ellipse,#chatgpt-mermaid-\_r_aaj\_ .node polygon,#chatgpt-mermaid-\_r_aaj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_aaj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_aaj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_aaj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_aaj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aaj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientTransfer ApplicationTransactional Financial CoreOutbox DispatcherMessage BrokerNotification ServiceReporting ServiceReconciliation Service

The core financial transaction remains cohesive. Peripheral workloads can scale and fail independently.

This is the proposed baseline for the remainder of the lesson.

## **10.4. Architecture decision matrix**

The following scores are illustrative judgments on a scale of 1–5, not benchmark results.

### **Weighted architecture evaluation**

Financial correctness simplicity30

Latency20

Independent scalability15

Deployment independence15

Operational simplicity20

Transactional core + events

## **4.30/5**

Modular monolith

## **4.10/5**

Microservices

## **3.10/5**

Scores are normalized by the sum of selected weights. Hard correctness and security constraints must be evaluated before weighted scoring.

## **10.5. Architecture Decision Record**

An ADR captures an important decision and its rationale.

```markdown
# ADR-0001: Preserve a Single Financial Transaction Boundary

## Status
Proposed for the educational banking architecture.

## Context
Transfers require atomic debit, credit, balanced journal,
idempotency receipt and event recording.

## Decision
Store authoritative financial records and the outbox
within one relational transaction.

Publish downstream events asynchronously after commit.

## Alternatives
- Independently committed microservices.
- Distributed transaction coordination.
- Transactional modular monolith.

## Positive consequences
- Simpler financial correctness reasoning.
- No distributed commit in the baseline transfer path.
- Notification failures do not reverse committed transfers.

## Negative consequences
- Shared financial database capacity constraints.
- Potential contention on hot accounts.
- Additional outbox delivery and cleanup mechanisms.

## Reconsideration triggers
- Measured database capacity limits.
- Regulatory isolation requirements.
- Independent regional ownership requirements.
```

An ADR should record the decision and its consequences, not merely announce a preferred technology.

# **11. Performance, Scalability and Capacity Modeling**

## **11.1. Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where:

- \\(L\\): mean number of requests in the system.
- \\(\lambda\\): mean arrival or completion rate in steady state.
- \\(W\\): mean time spent in the system.

At 500 requests/s and mean response time of 120 ms:

\\[ L=500\times0.12=60 \\]

Approximately 60 requests are in flight on average.

This does not mean that exactly 60 application threads or database connections are required.

## **11.2. Database connection capacity**

Assume each transfer occupies a database connection for an average of 40 ms.

\\[ L\_{DB}=500\times0.04=20 \\]

At steady state, approximately 20 connections would be occupied by this workload on average.

A preliminary pool-size estimate at a target mean utilization of 70% is:

\\[ P\approx\left\lceil\frac{20}{0.7}\right\rceil=29 \\]

This is not a sufficient production sizing method. Connection pool sizing must account for variance, lock waits, database worker limits, other queries and the number of application replicas.

## **11.3. Application replica estimation**

Assume, hypothetically, that a single API instance sustains 200 requests/s at saturation.

Target utilization:

\\[ u=0.65 \\]

Usable capacity per instance:

\\[ 200\times0.65=130\text{ requests/s} \\]

Required instances:

\\[ N=\left\lceil\frac{500}{130}\right\rceil=4 \\]

To tolerate one instance failure while maintaining that target utilization:

\\[ N\_{redundant}=5 \\]

These estimates assume that the database and other shared dependencies do not become bottlenecks.

## **11.4. Hot-account contention**

Even if the application scales horizontally, transfers involving the same account may serialize on database locks.

Suppose the average exclusive critical section for a particular hot account is 5 ms.

Its idealized maximum serialized throughput is:

\\[ X\_{hot}\leq\frac{1}{0.005}=200 \\]

Approximately 200 operations/s involving that serialized resource.

Adding application replicas cannot eliminate an authoritative state contention bottleneck.

## **11.5. Outbox backlog modeling**

Let:

\\[ \lambda=500\text{ events/s} \\]

\\[ \mu=800\text{ events/s} \\]

Suppose the publisher is unavailable for ten minutes.

\\[ B=500\times600=300,000 \\]

After recovery, the net drain rate is:

\\[ \mu-\lambda=300\text{ events/s} \\]

Recovery time:

\\[ T=\frac{300,000}{300}=1,000\text{ s} \\]

Approximately 16 minutes and 40 seconds.

### **Outbox failure and recovery simulator**

Incoming events per second500

Publisher capacity per second800

Publisher outage

10 min

Accumulated events

# **300,000**

Recovery duration

# **16.7 min**

Idealized backlog shape, with illustrative horizontal scaling. Constant arrival and processing rates are assumed.

## **11.6. Availability modeling**

For three independent, mandatory serial dependencies:

\\[ A\_{system}=A_1A_2A_3 \\]

Assuming each has availability of 99.99%:

\\[ A\_{system}=0.9999^3 \\]

\\[ A\_{system}\approx99.970003\\% \\]

Real failures are often correlated, so independence cannot simply be assumed.

Moving notification processing outside the synchronous path means its availability need not directly determine whether a financial transfer can commit.

# **12. Correctness, Consistency and Invariants**

## **12.1. Transaction boundary design**

The transaction boundary is an architectural decision because it determines which business effects become visible together.

## **12.2. Concurrency failure without synchronization**

Initial balance:

\\[ B=100 \\]

Two concurrent transfers each attempt to withdraw 80.

| Step | Transaction T1     | Transaction T2     |
| ---- | ------------------ | ------------------ |
| 1    | Read balance = 100 |                    |
| 2    |                    | Read balance = 100 |
| 3    | Validate 100 ≥ 80  |                    |
| 4    |                    | Validate 100 ≥ 80  |
| 5    | Write balance = 20 |                    |
| 6    |                    | Write balance = 20 |

Both transactions may believe they succeeded, even though the original account could fund only one.

Depending on the implementation, this can produce a lost update, an overdraft or an unbalanced financial state.

## **12.3. Correct serialized execution**

| Step | Transaction T1       | Transaction T2            |
| ---- | -------------------- | ------------------------- |
| 1    | Acquire account lock |                           |
| 2    | Read balance = 100   | Wait                      |
| 3    | Debit 80             | Wait                      |
| 4    | Commit balance = 20  | Wait                      |
| 5    | Release lock         | Acquire lock              |
| 6    |                      | Read balance = 20         |
| 7    |                      | Reject insufficient funds |

The financial invariant is preserved.

## **12.4. Deadlock prevention through ordered locking**

Suppose two transfers operate in opposite directions:

\\[ T_1:A\rightarrow B \\]

\\[ T_2:B\rightarrow A \\]

If each transaction locks its source first, a deadlock is possible.

**Unordered acquisition**

Each transaction holds one resource and waits for the other.

**Ordered acquisition**

Both transactions acquire accounts in the same global order.

If all locks are acquired according to a strict global ordering, a cycle involving only those ordered locks cannot form.

Other database resources, indexes, triggers and execution paths can still introduce deadlocks.

## **12.5. Idempotency design**

An idempotency key identifies a logical request.

For command \\(c\\), key \\(k\\) and state \\(s\\):

\\[ Execute(s,k,c)=(s',r) \\]

A repeated matching command should produce:

\\[ Execute(s',k,c)=(s',r) \\]

The second execution does not change financial state.

For a different command \\(c_2\\):

\\[ c_2\ne c \\]

Reusing the same key must produce a conflict rather than silently executing a different transfer.

The key should be scoped to an authenticated client or equivalent security principal in a production API.

## **12.6. Outbox correctness**

A successful financial transaction must atomically create an event record.

\\[ CommittedTransfer(t)\Rightarrow ExistsOutboxEvent(t) \\]

The outbox dispatcher may publish an event more than once if it crashes after publishing but before recording delivery.

Therefore:

- Transactional outbox solves atomic recording of the business effect and event intent.
- It does not automatically guarantee exactly-once broker delivery.
- Consumers must tolerate duplicates or implement durable deduplication.

## **12.7. Formal preservation of invariants**

Let \\(I(s)\\) denote the financial invariant over state \\(s\\).

Correct transfer execution requires:

\\[ I(s)\land Pre(s,c) \Rightarrow I(Execute(s,c)) \\]

A rejected operation must preserve the relevant business state:

\\[ Reject(s,c)\Rightarrow s'=s \\]

An idempotent replay must preserve state while returning the previous result.

This gives us three fundamental implementation paths: successful transition, rejected transition and replay without transition.

# **13. Failure Scenarios, Reliability and Security**

## **13.1. Failure-path sequence diagram**

The database commits successfully, but the response is lost.

DatabaseTransfer APIDatabaseTransfer API#chatgpt-mermaid-\_r_acn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_acn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_acn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_acn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_acn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_acn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_acn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_acn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_acn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_acn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_acn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_acn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_acn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_acn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_acn\_ p{margin:0;}#chatgpt-mermaid-\_r_acn\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_acn\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_acn\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_acn\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_acn\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_acn\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_acn\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_acn\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_acn\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_acn\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_acn\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_acn\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_acn\_ .labelText,#chatgpt-mermaid-\_r_acn\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_acn\_ .loopText,#chatgpt-mermaid-\_r_acn\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_acn\_ .sectionTitle,#chatgpt-mermaid-\_r_acn\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_acn\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_acn\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_acn\_ .noteText,#chatgpt-mermaid-\_r_acn\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_acn\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_acn\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_acn\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_acn\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_acn\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_acn\_ .actor-man circle,#chatgpt-mermaid-\_r_acn\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_acn\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_acn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_acn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_acn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_acn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_acn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_acn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_acn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Outcome unknownNo second debit or creditCustomerTransfer with request ID KExecute transactionCommit confirmedResponse lostRetry same command and KLookup durable receipt for KExisting committed receiptOriginal transfer resultCustomer

The client must not interpret a network timeout as proof that the financial transaction failed.

## **13.2. Failure mode analysis**

| Failure                                 | Financial state                     | Required behavior                  |
| --------------------------------------- | ----------------------------------- | ---------------------------------- |
| Invalid request                         | Unchanged                           | Return validation error            |
| Insufficient funds                      | Unchanged                           | Return business rejection          |
| Database unavailable before transaction | Unchanged by this attempt           | Return transient failure           |
| Transaction fails before commit         | Rolled back if definitively aborted | Retry according to policy          |
| Commit confirmation lost                | Unknown to caller                   | Resolve through durable request ID |
| API crashes after commit                | Committed                           | Recover receipt on retry           |
| Broker unavailable                      | Committed                           | Retain outbox event                |
| Publisher crashes after sending         | Committed                           | Permit duplicate delivery          |
| Notification fails                      | Committed                           | Retry or escalate notification     |
| Database corruption                     | Potentially compromised             | Restore, reconcile and investigate |

## **13.3. Failure domains**

A failure domain is a set of resources that may fail together.

Examples include a process, virtual machine, availability zone, cloud region, shared database cluster, network segment or identity provider.

Two application replicas do not provide complete system redundancy if both depend on a single unavailable financial database.

## **13.4. Availability versus durability**

A transfer service can be temporarily unavailable while preserving every committed transfer.

Conversely, a service can respond successfully while failing to durably preserve financial records.

These are different properties.

The in-memory implementation in Section 15 demonstrates atomicity within one process, but it does not provide crash durability.

## **13.5. Recovery objectives**

For a 30-day month, a 99.95% time-based availability target permits:

\\[ 43,200\times(1-0.9995)=21.6\text{ minutes} \\]

A 15-minute recovery objective for one failure does not guarantee that the monthly availability target will be met. Multiple incidents may exhaust the error budget.

An RPO of zero must also be defined against a specific failure model. Synchronous replication within one region does not necessarily guarantee zero loss under complete regional destruction.

## **13.6. Threat modeling with STRIDE**

| Threat                 | Banking example              | Proposed control                       |
| ---------------------- | ---------------------------- | -------------------------------------- |
| Spoofing               | Impersonated customer        | Strong identity verification           |
| Tampering              | Modified transfer amount     | TLS, validation and integrity controls |
| Repudiation            | Disputed financial operation | Authenticated audit evidence           |
| Information disclosure | Exposed account information  | Authorization and encryption           |
| Denial of service      | Excessive transfer requests  | Rate limiting and admission control    |
| Elevation of privilege | Unauthorized account debit   | Resource-level authorization           |

The transfer service must verify that the authenticated principal is permitted to debit the source account.

A valid access token alone does not establish account ownership or transaction authority.

## **13.7. Security-sensitive idempotency**

Idempotency records must not become an information-disclosure channel.

For example, a client should not be able to guess another client's request identifier and retrieve that client's transfer receipt.

A production key should resemble:

\\[ Key=(ClientIdentity,RequestId) \\]

Authorization must be enforced for both initial execution and receipt retrieval.

# **14. Technology Comparison and Architecture Modeling Tools**

## **14.1. Architecture modeling tools**

| Tool                 | Primary purpose                         | Representation   |
| -------------------- | --------------------------------------- | ---------------- |
| Mermaid              | Lightweight diagrams in documentation   | Text-based       |
| PlantUML             | Detailed UML and architecture modeling  | Text-based       |
| Structurizr          | C4 architecture models and views        | Model-based      |
| diagrams.net         | General architecture diagrams           | Graphical        |
| Microsoft Visio      | Enterprise and infrastructure diagrams  | Graphical        |
| Enterprise Architect | Formal software and enterprise modeling | Model-based      |
| Archi                | ArchiMate enterprise architecture       | Model-based      |
| DBML                 | Database schema modeling                | Text-based       |
| OpenAPI              | HTTP interface specifications           | Machine-readable |
| AsyncAPI             | Event-driven interface specifications   | Machine-readable |

The most important distinction is between **diagram-centric modeling** and **model-centric architecture**.

In diagram-centric modeling, each diagram may independently define its elements.

In model-centric architecture, multiple diagrams are generated from a shared architecture model.

## **14.2. Diagrams as code**

A traditional architecture diagram may be stored as an image or proprietary graphical file.

Diagrams as code instead represent architectural information using text.

```plaintext
architecture/
├── context.mmd
├── containers.mmd
├── components.mmd
├── transfer-sequence.puml
├── deployment.puml
├── workspace.dsl
├── openapi.yaml
├── schema.sql
└── decisions/
    ├── ADR-0001.md
    └── ADR-0002.md
```

Benefits include version control, pull-request review, reproducibility, automated rendering and easier change comparison.

However, storing diagrams in Git does not automatically keep them synchronized with the implementation.

## **14.3. Mermaid implementation**

\#chatgpt-mermaid-\_r_ad5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ad5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ad5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ad5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ad5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ad5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ad5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ad5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ad5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ad5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ad5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ad5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ad5\_ p{margin:0;}#chatgpt-mermaid-\_r_ad5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ad5\_ .label text,#chatgpt-mermaid-\_r_ad5\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .node rect,#chatgpt-mermaid-\_r_ad5\_ .node circle,#chatgpt-mermaid-\_r_ad5\_ .node ellipse,#chatgpt-mermaid-\_r_ad5\_ .node polygon,#chatgpt-mermaid-\_r_ad5\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .rough-node .label text,#chatgpt-mermaid-\_r_ad5\_ .node .label text,#chatgpt-mermaid-\_r_ad5\_ .image-shape .label,#chatgpt-mermaid-\_r_ad5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ad5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .rough-node .label,#chatgpt-mermaid-\_r_ad5\_ .node .label,#chatgpt-mermaid-\_r_ad5\_ .image-shape .label,#chatgpt-mermaid-\_r_ad5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ad5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ad5\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ad5\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ad5\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ad5\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ad5\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ad5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ad5\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ad5\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ad5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ad5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ad5\_ .icon-shape,#chatgpt-mermaid-\_r_ad5\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ad5\_ .icon-shape p,#chatgpt-mermaid-\_r_ad5\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ad5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ad5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ad5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ad5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ad5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ad5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ad5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ad5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ad5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ad5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ad5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ad5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ad5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ad5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ad5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ad5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .node rect,#chatgpt-mermaid-\_r_ad5\_ .node circle,#chatgpt-mermaid-\_r_ad5\_ .node ellipse,#chatgpt-mermaid-\_r_ad5\_ .node polygon,#chatgpt-mermaid-\_r_ad5\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ad5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ad5\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ad5\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ad5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ad5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomerTransfer APIFinancial DatabaseOutbox WorkerMessage BrokerNotification WorkerHTTPSSQLPollPublish

Source:

```plaintext
flowchart LR
    C[Customer] -->|HTTPS| A[Transfer API]
    A -->|SQL| D[(Financial Database)]
    O[Outbox Worker] -->|Poll| D
    O -->|Publish| B[Message Broker]
    B --> N[Notification Worker]
```

Mermaid is particularly useful for Markdown-based engineering documentation.

## **14.4. PlantUML implementation**

The following PlantUML specification describes a transfer sequence.

```plantuml
@startuml

actor Customer
participant "Transfer API" as API
participant "Transfer Service" as Service
database "Financial Database" as DB

Customer -> API: POST /transfers
activate API

API -> Service: Execute(command)
activate Service

Service -> DB: BEGIN TRANSACTION

Service -> DB: Lookup request identifier

alt Matching committed request

    DB --> Service: Existing receipt

    Service -> DB: End transaction

else New request

    Service -> DB: Lock accounts
    Service -> DB: Validate balance

    alt Sufficient funds

        Service -> DB: Debit source
        Service -> DB: Credit destination
        Service -> DB: Insert journal
        Service -> DB: Insert receipt
        Service -> DB: Insert outbox event
        Service -> DB: COMMIT

    else Insufficient funds

        Service -> DB: ROLLBACK

    end

end

Service --> API: Result
deactivate Service

API --> Customer: HTTP response
deactivate API

@enduml
```

PlantUML provides extensive support for sequence, class, component, deployment, activity and state diagrams.

## **14.5. Structurizr DSL implementation**

Structurizr allows multiple architecture views to be generated from one model.

```plaintext
workspace "Banking Transfer System" {

    model {

        customer = person "Banking Customer"

        provider = softwareSystem "Notification Provider"

        bank = softwareSystem "Banking Transfer System" {

            api = container "Transfer API" {
                technology "ASP.NET Core"
            }

            database = container "Financial Database" {
                technology "SQL Server"
                tags "Database"
            }

            dispatcher = container "Outbox Dispatcher" {
                technology ".NET Worker"
            }

            broker = container "Message Broker" {
                technology "Azure Service Bus"
            }

            notification = container "Notification Worker" {
                technology ".NET Worker"
            }
        }

        customer -> api "Initiates transfers" "HTTPS"

        api -> database "Executes transactions" "SQL"

        dispatcher -> database "Reads pending events"

        dispatcher -> broker "Publishes events"

        broker -> notification "Delivers events"

        notification -> provider "Sends notifications"
    }

    views {

        systemContext bank "SystemContext" {
            include *
            autoLayout lr
        }

        container bank "Containers" {
            include *
            autoLayout lr
        }

        styles {

            element "Database" {
                shape Cylinder
            }
        }
    }
}
```

The same model defines both the context and container views.

This reduces duplicated architecture definitions and supports cross-view consistency.

## **14.6. Diagram-centric versus model-centric architecture**

**Diagram-centric**

Consistency must be maintained across independent diagrams.

**Model-centric**

Multiple views derive from common architecture elements.

## **14.7. Architecture reverse engineering**

Architecture information can also be extracted from implementation artifacts.

| Artifact              | Extractable information                      |
| --------------------- | -------------------------------------------- |
| `.csproj`             | Project dependencies and package references  |
| C# source             | Classes, interfaces and method relationships |
| Compiled assemblies   | Type and assembly dependencies               |
| OpenAPI specification | HTTP endpoints and schemas                   |
| SQL metadata          | Tables, constraints and relationships        |
| Terraform             | Infrastructure resources and dependencies    |
| Kubernetes manifests  | Workloads, services and configuration        |
| OpenTelemetry traces  | Observed runtime interactions                |
| Network telemetry     | Observed communication relationships         |

Useful .NET tools include:

| Tool          | Investigation                                 |
| ------------- | --------------------------------------------- |
| Roslyn        | Semantic source-code analysis                 |
| ILSpy         | Intermediate language and assembly inspection |
| NDepend       | Dependency graphs and architecture metrics    |
| NetArchTest   | Automated dependency rules                    |
| ArchUnitNET   | Architecture conformance testing              |
| EF Core       | Persistence models and database mappings      |
| OpenTelemetry | Runtime architecture observations             |

Reverse-engineered architecture describes what can be observed in the implementation. It does not necessarily explain why the architecture exists.

ADRs and requirements provide that missing rationale.

# **15. Practical Standalone C#/.NET Implementation**

We will implement an independent banking transfer laboratory.

It is deliberately not a cumulative engineering project.

The implementation demonstrates:

- Explicit application contracts.
- Dependency inversion.
- Atomic in-memory state transitions.
- Concurrent request serialization.
- Successful-request idempotency.
- Balanced financial journals.
- Atomic outbox event recording.
- Immutable snapshots.
- Failure injection.
- Invariant verification.

## **15.1. Implementation scope**

| Capability               | Implementation                  |
| ------------------------ | ------------------------------- |
| Financial transfers      | In-memory                       |
| Atomicity                | Copy-on-write state publication |
| Concurrency              | Process-local lock              |
| Idempotency              | Client ID and request ID        |
| Journal                  | Signed financial entries        |
| Outbox                   | In-memory event records         |
| Durability               | Not implemented                 |
| HTTP transport           | Optional adapter                |
| Authentication           | Not implemented                 |
| Authorization            | Proposed production boundary    |
| Message delivery         | Not implemented                 |
| Distributed coordination | Not implemented                 |

## **15.2. Project organization**

```plaintext
BankingDesignLab/
├── BankingDesignLab.csproj
├── Program.cs
├── Contracts.cs
├── TransferService.cs
└── InMemoryTransferStore.cs
```

Create the project:

```bash
dotnet new console -n BankingDesignLab
cd BankingDesignLab
```

The examples use standard modern C# and .NET libraries.

## **15.3. Low-level interface specifications**

| Operation         | Input           | Output          | Contract                           |
| ----------------- | --------------- | --------------- | ---------------------------------- |
| Execute           | TransferCommand | TransferReceipt | Validates and executes transfer    |
| ExecuteAtomically | TransferCommand | TransferReceipt | Publishes all effects together     |
| Snapshot          | None            | StoreSnapshot   | Returns independent state snapshot |

### **Contracts.cs**

```csharp
public sealed record TransferCommand(
    string ClientId,
    Guid RequestId,
    string Source,
    string Destination,
    long AmountMinor);

public sealed record TransferReceipt(
    Guid TransferId,
    Guid RequestId,
    string Source,
    string Destination,
    long AmountMinor,
    string Currency);

public sealed record JournalEntry(
    Guid TransferId,
    int LineNumber,
    string AccountId,
    long SignedAmountMinor);

public sealed record OutboxEvent(
    Guid EventId,
    Guid TransferId,
    string EventType);

public sealed record StoreSnapshot(
    IReadOnlyDictionary<string, long> Balances,
    IReadOnlyList<TransferReceipt> Receipts,
    IReadOnlyList<JournalEntry> Journal,
    IReadOnlyList<OutboxEvent> Outbox);

public sealed class TransferException : Exception
{
    public string Code { get; }

    public TransferException(string code)
        : base(code)
    {
        Code = code;
    }
}

public interface ITransferStore
{
    TransferReceipt ExecuteAtomically(
        TransferCommand command);

    StoreSnapshot Snapshot();
}
```

## **15.4. Application service**

### **TransferService.cs**

```csharp
public sealed class TransferService
{
    private readonly ITransferStore _store;

    public TransferService(ITransferStore store)
    {
        _store = store
            ?? throw new ArgumentNullException(nameof(store));
    }

    public TransferReceipt Execute(TransferCommand command)
    {
        ArgumentNullException.ThrowIfNull(command);

        if (string.IsNullOrWhiteSpace(command.ClientId))
            throw new TransferException("invalid_client");

        if (command.RequestId == Guid.Empty)
            throw new TransferException("invalid_request_id");

        if (string.IsNullOrWhiteSpace(command.Source) ||
            string.IsNullOrWhiteSpace(command.Destination))
        {
            throw new TransferException("invalid_account");
        }

        if (command.Source == command.Destination)
            throw new TransferException("same_account");

        if (command.AmountMinor <= 0)
            throw new TransferException("invalid_amount");

        return _store.ExecuteAtomically(command);
    }
}
```

The application service validates request shape.

State-dependent validation must occur inside the atomic transaction boundary because account balances may change concurrently.

The persistence adapter below also validates its direct input so that its invariants do not depend solely on callers using the application service.

## **15.5. Internal state representation**

Instead of modifying the current state incrementally, the store constructs a replacement state and publishes it only after all operations succeed.

## **15.6. Transactional persistence adapter**

### **InMemoryTransferStore.cs**

```csharp
using System.Collections.ObjectModel;

public sealed class InMemoryTransferStore : ITransferStore
{
    private readonly object _gate = new();

    private readonly bool _failBeforePublish;

    private sealed record CompletedRequest(
        TransferCommand Command,
        TransferReceipt Receipt);

    private sealed record StoreState(
        Dictionary<string, long> Balances,
        Dictionary<(string, Guid), CompletedRequest> Completed,
        List<JournalEntry> Journal,
        List<OutboxEvent> Outbox);

    private StoreState _state;

    public InMemoryTransferStore(
        bool failBeforePublish = false)
    {
        _failBeforePublish = failBeforePublish;

        _state = new StoreState(
            new Dictionary<string, long>(
                StringComparer.Ordinal)
            {
                ["A001"] = 100_000,
                ["A002"] = 50_000
            },
            new(),
            new(),
            new());
    }

    public TransferReceipt ExecuteAtomically(
        TransferCommand command)
    {
        Validate(command);

        lock (_gate)
        {
            StoreState current = _state;

            var key = (
                command.ClientId,
                command.RequestId);

            // 1. Idempotency lookup.

            if (current.Completed.TryGetValue(
                key,
                out var existing))
            {
                if (existing.Command != command)
                {
                    throw new TransferException(
                        "idempotency_conflict");
                }

                return existing.Receipt;
            }

            // 2. Validate authoritative account state.

            if (!current.Balances.TryGetValue(
                    command.Source,
                    out long sourceBalance) ||
                !current.Balances.TryGetValue(
                    command.Destination,
                    out long destinationBalance))
            {
                throw new TransferException(
                    "account_not_found");
            }

            if (sourceBalance < command.AmountMinor)
            {
                throw new TransferException(
                    "insufficient_funds");
            }

            // 3. Calculate new balances before publication.

            long newSource =
                sourceBalance - command.AmountMinor;

            long newDestination = checked(
                destinationBalance + command.AmountMinor);

            Guid transferId = Guid.NewGuid();

            var receipt = new TransferReceipt(
                transferId,
                command.RequestId,
                command.Source,
                command.Destination,
                command.AmountMinor,
                "SGD");

            // 4. Construct candidate state.

            var balances = new Dictionary<string, long>(
                current.Balances,
                StringComparer.Ordinal)
            {
                [command.Source] = newSource,
                [command.Destination] = newDestination
            };

            var completed =
                new Dictionary<(string, Guid), CompletedRequest>(
                    current.Completed)
                {
                    [key] = new CompletedRequest(
                        command,
                        receipt)
                };

            var journal =
                new List<JournalEntry>(current.Journal)
                {
                    new(
                        transferId,
                        1,
                        command.Source,
                        -command.AmountMinor),

                    new(
                        transferId,
                        2,
                        command.Destination,
                        command.AmountMinor)
                };

            var outbox =
                new List<OutboxEvent>(current.Outbox)
                {
                    new(
                        Guid.NewGuid(),
                        transferId,
                        "TransferCommitted")
                };

            var candidate = new StoreState(
                balances,
                completed,
                journal,
                outbox);

            // 5. Controlled failure injection.

            if (_failBeforePublish)
            {
                throw new InvalidOperationException(
                    "Injected failure before publication.");
            }

            // 6. Atomic publication under the lock.

            _state = candidate;

            return receipt;
        }
    }

    public StoreSnapshot Snapshot()
    {
        lock (_gate)
        {
            return new StoreSnapshot(
                new ReadOnlyDictionary<string, long>(
                    new Dictionary<string, long>(
                        _state.Balances,
                        StringComparer.Ordinal)),

                Array.AsReadOnly(
                    _state.Completed.Values
                        .Select(x => x.Receipt)
                        .ToArray()),

                Array.AsReadOnly(
                    _state.Journal.ToArray()),

                Array.AsReadOnly(
                    _state.Outbox.ToArray()));
        }
    }

    private static void Validate(TransferCommand command)
    {
        ArgumentNullException.ThrowIfNull(command);

        if (string.IsNullOrWhiteSpace(command.ClientId) ||
            command.RequestId == Guid.Empty ||
            string.IsNullOrWhiteSpace(command.Source) ||
            string.IsNullOrWhiteSpace(command.Destination) ||
            command.Source == command.Destination ||
            command.AmountMinor <= 0)
        {
            throw new TransferException(
                "invalid_transfer");
        }
    }
}
```

## **15.7. Copy-on-write transaction mechanism**

The linearization point of a successful transfer is the assignment:

```csharp
_state = candidate;
```

Because all store operations acquire the same lock, another thread cannot observe a partially published financial state.

This provides process-local atomicity and serialization, not database durability.

## **15.8. Console application**

### **Program.cs**

```csharp
var store = new InMemoryTransferStore();

var service = new TransferService(store);

var command = new TransferCommand(
    ClientId: "CUSTOMER-001",
    RequestId: Guid.NewGuid(),
    Source: "A001",
    Destination: "A002",
    AmountMinor: 10_000);

TransferReceipt first = service.Execute(command);

TransferReceipt replay = service.Execute(command);

StoreSnapshot snapshot = store.Snapshot();

Console.WriteLine(
    $"Same receipt: {first == replay}");

foreach (var account in snapshot.Balances)
{
    Console.WriteLine(
        $"{account.Key}: {account.Value}");
}

Console.WriteLine(
    $"Receipts: {snapshot.Receipts.Count}");

Console.WriteLine(
    $"Journal entries: {snapshot.Journal.Count}");

Console.WriteLine(
    $"Outbox events: {snapshot.Outbox.Count}");

Console.WriteLine(
    $"Journal sum: " +
    $"{snapshot.Journal.Sum(x => x.SignedAmountMinor)}");
```

Expected output:

```plaintext
Same receipt: True
A001: 90000
A002: 60000
Receipts: 1
Journal entries: 2
Outbox events: 1
Journal sum: 0
```

The generated transfer and event identifiers are intentionally nondeterministic.

## **15.9. Interactive execution trace**

The following simulator illustrates the financial behavior of the design. It is a separate client-side model, not execution of the C# implementation.

A001 balance

# **S$1000.00**

A002 balance

# **S$500.00**

Total balance: S$1500.00Transfer direction

A001 → A002A002 → A001

Amount in minor units (cents)

Idempotency request identifier

Inject failure before commit

Execute transfer

Ready

Receipts

# **0**

Journal entries

# **0**

Outbox events

# **0**

Conservation invariant preserved

Journal sum: 0

New request IDReset

Execute the same request twice, change its amount without changing its identifier, and then inject a failure using a new identifier. Observe the different state-transition paths.

## **15.10. Complexity analysis**

Let:

- \\(A\\): number of accounts.
- \\(T\\): number of committed transfers.
- \\(J=2T\\): number of journal entries.
- \\(O=T\\): number of outbox events.

A successful transfer copies all four collections.

\\[ T\_{success}=O(A+T+J+O) \\]

Therefore:

\\[ T\_{success}=O(A+T) \\]

The temporary additional memory is also:

\\[ Space\_{temporary}=O(A+T) \\]

A matching idempotency replay requires an expected constant-time dictionary lookup:

\\[ T\_{replay}=O(1) \\]

This excludes lock waiting and input comparison costs.

The copy-on-write implementation prioritizes educational clarity and atomicity reasoning. It is not suitable for millions of financial records.

A production database uses mechanisms such as transaction logging, locking, MVCC and page-level storage management rather than copying the entire financial database for every transfer.

# **16. Enterprise Banking Engineering Scenario — Production Design Refinement**

## **16.1. Complete design hierarchy**

| Design level          | Banking deliverable                              |
| --------------------- | ------------------------------------------------ |
| Business architecture | Transfer processing capability                   |
| Requirements          | FR01–FR08 and QR01–QR08                          |
| System context        | Customers, auditors and external systems         |
| HLD                   | Transfer API, SQL database, outbox and messaging |
| Component design      | Validation, orchestration and persistence        |
| Interface design      | HTTP and application contracts                   |
| Data design           | Accounts, transfers, journal and outbox          |
| Concurrency design    | Transaction isolation and ordered locking        |
| Failure design        | Retry, idempotency and recovery                  |
| LLD                   | Classes, algorithms and SQL operations           |
| Implementation        | Standalone C# model                              |
| Verification          | Contract, invariant and concurrency tests        |

## **16.2. HTTP API contract**

Proposed endpoint:

```http
POST /v1/transfers
Authorization: Bearer <access-token>
Idempotency-Key: 9a69d012-41de-4e0e-a2cc-4512cc52af32
Content-Type: application/json
```

Request:

```json
{
  "sourceAccountId": "A001",
  "destinationAccountId": "A002",
  "amountMinor": 10000,
  "currency": "SGD"
}
```

Successful response:

```http
HTTP/1.1 201 Created
Location: /v1/transfers/93dd91f2-9a87-4d54-a17e-732b3b3e00c8
Content-Type: application/json
```

```json
{
  "transferId": "93dd91f2-9a87-4d54-a17e-732b3b3e00c8",
  "sourceAccountId": "A001",
  "destinationAccountId": "A002",
  "amountMinor": 10000,
  "currency": "SGD",
  "status": "committed"
}
```

A matching replay returns the original committed receipt without repeating the financial operation.

## **16.3. HTTP error contract**

| Status | Error code           | Meaning                                   |
| ------ | -------------------- | ----------------------------------------- |
| 400    | invalid_transfer     | Invalid request shape                     |
| 401    | unauthenticated      | Missing or invalid authentication         |
| 403    | forbidden            | Principal lacks permission                |
| 404    | account_not_found    | Required account unavailable to caller    |
| 409    | insufficient_funds   | Current financial state prevents transfer |
| 409    | idempotency_conflict | Key reused for a different command        |
| 429    | rate_limited         | Request admission rejected                |
| 503    | service_unavailable  | Temporary dependency failure              |

The API must avoid exposing account existence to unauthorized users.

A timeout or 503 response is not necessarily evidence that no transfer committed. Clients should resolve uncertain outcomes using the original idempotency key.

## **16.4. OpenAPI specification**

```yaml
openapi: 3.1.0

info:
  title: Banking Transfer API
  version: 1.0.0

paths:
  /v1/transfers:
    post:
      operationId: createTransfer

      security:
        - bearerAuth: []

      parameters:
        - name: Idempotency-Key
          in: header
          required: true
          schema:
            type: string
            format: uuid

      requestBody:
        required: true
        content:
          application/json:
            schema:
              type: object
              additionalProperties: false
              required:
                - sourceAccountId
                - destinationAccountId
                - amountMinor
                - currency
              properties:
                sourceAccountId:
                  type: string
                  minLength: 1
                destinationAccountId:
                  type: string
                  minLength: 1
                amountMinor:
                  type: integer
                  format: int64
                  minimum: 1
                  maximum: 9223372036854775807
                currency:
                  const: SGD

      responses:
        '201':
          description: Transfer committed or matching replay
        '400':
          description: Invalid request
        '401':
          description: Authentication required
        '403':
          description: Access denied
        '404':
          description: Account not found
        '409':
          description: Financial or idempotency conflict
        '429':
          description: Rate limited
        '503':
          description: Temporary service failure

components:
  securitySchemes:
    bearerAuth:
      type: http
      scheme: bearer
```

This is an illustrative interface specification. A complete production contract should additionally define response schemas, standardized problem details, operation deadlines and compatibility policies.

## **16.5. SQL Server logical database design**

```sql
CREATE TABLE dbo.Accounts
(
    AccountId varchar(32)
        COLLATE Latin1_General_100_BIN2
        NOT NULL PRIMARY KEY,

    Currency char(3) NOT NULL,

    BalanceMinor bigint NOT NULL,

    CONSTRAINT CK_Account_Balance
        CHECK (BalanceMinor >= 0),

    CONSTRAINT CK_Account_Currency
        CHECK (Currency = 'SGD')
);
```

Transfer table:

```sql
CREATE TABLE dbo.Transfers
(
    TransferId uniqueidentifier NOT NULL
        PRIMARY KEY,

    SourceAccountId varchar(32)
        COLLATE Latin1_General_100_BIN2 NOT NULL,

    DestinationAccountId varchar(32)
        COLLATE Latin1_General_100_BIN2 NOT NULL,

    AmountMinor bigint NOT NULL,

    CreatedAt datetime2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    CONSTRAINT FK_Transfer_Source
        FOREIGN KEY (SourceAccountId)
        REFERENCES dbo.Accounts(AccountId),

    CONSTRAINT FK_Transfer_Destination
        FOREIGN KEY (DestinationAccountId)
        REFERENCES dbo.Accounts(AccountId),

    CONSTRAINT CK_Transfer_Amount
        CHECK (AmountMinor > 0),

    CONSTRAINT CK_Transfer_Accounts
        CHECK (SourceAccountId <> DestinationAccountId)
);
```

Journal table:

```sql
CREATE TABLE dbo.JournalEntries
(
    TransferId uniqueidentifier NOT NULL,

    LineNumber tinyint NOT NULL,

    AccountId varchar(32)
        COLLATE Latin1_General_100_BIN2 NOT NULL,

    SignedAmountMinor bigint NOT NULL,

    CONSTRAINT PK_JournalEntries
        PRIMARY KEY (TransferId, LineNumber),

    CONSTRAINT FK_Journal_Transfer
        FOREIGN KEY (TransferId)
        REFERENCES dbo.Transfers(TransferId),

    CONSTRAINT FK_Journal_Account
        FOREIGN KEY (AccountId)
        REFERENCES dbo.Accounts(AccountId),

    CONSTRAINT CK_Journal_Line
        CHECK (LineNumber IN (1, 2)),

    CONSTRAINT CK_Journal_Amount
        CHECK (SignedAmountMinor <> 0)
);
```

Idempotency table:

```sql
CREATE TABLE dbo.IdempotencyRecords
(
    ClientId varchar(128)
        COLLATE Latin1_General_100_BIN2 NOT NULL,

    RequestId uniqueidentifier NOT NULL,

    TransferId uniqueidentifier NOT NULL,

    RequestFingerprint binary(32) NOT NULL,

    CONSTRAINT PK_Idempotency
        PRIMARY KEY (ClientId, RequestId),

    CONSTRAINT UQ_Idempotency_Transfer
        UNIQUE (TransferId),

    CONSTRAINT FK_Idempotency_Transfer
        FOREIGN KEY (TransferId)
        REFERENCES dbo.Transfers(TransferId)
);
```

Outbox table:

```sql
CREATE TABLE dbo.OutboxEvents
(
    EventId uniqueidentifier NOT NULL
        PRIMARY KEY,

    TransferId uniqueidentifier NOT NULL,

    EventType varchar(100) NOT NULL,

    Payload nvarchar(max) NOT NULL,

    CreatedAt datetime2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    PublishedAt datetime2 NULL,

    CONSTRAINT FK_Outbox_Transfer
        FOREIGN KEY (TransferId)
        REFERENCES dbo.Transfers(TransferId),

    CONSTRAINT UQ_Outbox_Transfer_Event
        UNIQUE (TransferId, EventType),

    CONSTRAINT CK_Outbox_Json
        CHECK (ISJSON(Payload) = 1)
);
```

Potential supporting indexes:

```sql
CREATE INDEX IX_Journal_Account
ON dbo.JournalEntries
(
    AccountId,
    TransferId
)
INCLUDE (SignedAmountMinor);
```

```sql
CREATE INDEX IX_Outbox_Pending
ON dbo.OutboxEvents
(
    CreatedAt,
    EventId
)
WHERE PublishedAt IS NULL;
```

These indexes are candidates based on anticipated access patterns. Their effectiveness must be verified with actual execution plans and representative workloads.

## **16.6. Database integrity limitations**

The preceding constraints guarantee several local properties:

| Property                             | Enforcement                             |
| ------------------------------------ | --------------------------------------- |
| Nonnegative balance                  | CHECK constraint                        |
| Valid account reference              | Foreign key                             |
| Unique transfer identifier           | Primary key                             |
| Unique idempotency key               | Composite primary key                   |
| Positive transfer amount             | CHECK constraint                        |
| Maximum two journal line numbers     | CHECK and primary key                   |
| Exactly two balanced journal entries | Additional transactional logic required |

A row-level CHECK constraint cannot generally enforce an aggregate invariant spanning multiple journal rows.

The posting procedure and database write permissions must ensure that journal creation cannot bypass the required transaction protocol.

## **16.7. Production transaction algorithm**

```plaintext
EXECUTE_TRANSFER(command, authenticatedPrincipal):

    Validate command
    Authorize source account

    BEGIN TRANSACTION

    Serialize access to scoped idempotency key

    IF committed request exists:
        IF stored command matches:
            Return existing receipt
        ELSE:
            Reject key conflict

    Acquire account locks in canonical order

    Read authoritative account balances

    Validate account existence and eligibility

    IF insufficient funds:
        ROLLBACK
        Return rejection

    Validate destination balance arithmetic

    Update source balance

    Update destination balance

    Insert transfer record

    Insert exactly two balanced journal entries

    Insert successful idempotency record

    Insert outbox event

    COMMIT

    Return committed receipt
```

For SQL Server, a possible implementation strategy is to serialize the idempotency lookup using an appropriately indexed `UPDLOCK, HOLDLOCK` access path, and then acquire account locks in a consistent order.

Illustrative locking operation:

```sql
SELECT BalanceMinor
FROM dbo.Accounts WITH (UPDLOCK, HOLDLOCK)
WHERE AccountId = @FirstAccountId;
```

The second account is acquired using a separate lookup.

A single query containing `ORDER BY` should not automatically be assumed to guarantee physical lock acquisition order.

Actual locking behavior depends on isolation level, access path, indexes, optimizer choices and database engine internals.

## **16.8. Transactional outbox publication**

Notification ConsumerMessage BrokerOutbox DispatcherFinancial DatabaseNotification ConsumerMessage BrokerOutbox DispatcherFinancial Database#chatgpt-mermaid-\_r_aho\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_aho\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aho\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_aho\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aho\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_aho\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_aho\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_aho\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_aho\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_aho\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_aho\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_aho\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aho\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aho\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_aho\_ p{margin:0;}#chatgpt-mermaid-\_r_aho\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_aho\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_aho\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_aho\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_aho\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_aho\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_aho\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_aho\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_aho\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_aho\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_aho\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_aho\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_aho\_ .labelText,#chatgpt-mermaid-\_r_aho\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_aho\_ .loopText,#chatgpt-mermaid-\_r_aho\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_aho\_ .sectionTitle,#chatgpt-mermaid-\_r_aho\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_aho\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_aho\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_aho\_ .noteText,#chatgpt-mermaid-\_r_aho\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_aho\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_aho\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_aho\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_aho\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_aho\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_aho\_ .actor-man circle,#chatgpt-mermaid-\_r_aho\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_aho\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aho\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_aho\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_aho\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_aho\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_aho\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_aho\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_aho\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claim pending eventEvent and leasePublish EventIdBroker acknowledgementMark event publishedDeliver eventDeduplicate EventIdProcess notificationAcknowledge message

A production dispatcher needs safe event claiming, leases or equivalent coordination, retry policies, monitoring, retention and duplicate-handling semantics.

If notification calls an external provider, exactly-once notification effects may also depend on the provider's idempotency support.

## **16.9. Financial reconciliation queries**

Identify transfers whose journals do not contain exactly two balanced entries:

```sql
SELECT
    t.TransferId,
    COUNT(j.LineNumber) AS EntryCount,
    SUM(
        CAST(j.SignedAmountMinor AS decimal(38, 0))
    ) AS JournalSum
FROM dbo.Transfers AS t
LEFT JOIN dbo.JournalEntries AS j
    ON j.TransferId = t.TransferId
GROUP BY
    t.TransferId
HAVING
    COUNT(j.LineNumber) <> 2
    OR COALESCE(
        SUM(
            CAST(j.SignedAmountMinor AS decimal(38, 0))
        ),
        0
    ) <> 0;
```

A stronger reconciliation also verifies that each entry matches the transfer amount and correct source or destination account.

Identify missing outbox events:

```sql
SELECT t.TransferId
FROM dbo.Transfers AS t
LEFT JOIN dbo.OutboxEvents AS o
    ON o.TransferId = t.TransferId
    AND o.EventType = 'TransferCommitted'
WHERE o.EventId IS NULL;
```

These queries support detection of inconsistencies. They do not replace preventative transaction controls.

## **16.10. Requirements traceability matrix**

| Requirement | Architecture decision        | Implementation        | Verification                     |
| ----------- | ---------------------------- | --------------------- | -------------------------------- |
| FR01        | Transfer application service | Execute               | Valid transfer test              |
| FR02        | Input validation boundary    | Validate              | Invalid amount test              |
| FR03        | State-dependent validation   | Balance check         | Insufficient funds test          |
| FR04        | Single atomic boundary       | State publication     | Failure injection                |
| FR05        | Balanced journal             | Two signed entries    | Journal invariant                |
| FR06        | Scoped idempotency           | Completed dictionary  | Replay and conflict tests        |
| FR07        | Atomic outbox recording      | Candidate outbox      | Event count test                 |
| FR08        | Explicit result contract     | Receipt and exception | Contract tests                   |
| QR01        | Scalable API tier            | Proposed              | Load testing required            |
| QR02        | Latency budget               | Proposed              | Performance testing required     |
| QR03        | Redundant deployment         | Proposed              | Availability evidence required   |
| QR04        | Durable database             | Proposed              | Crash recovery testing required  |
| QR05        | Recovery architecture        | Proposed              | DR exercise required             |
| QR06        | Authorization boundary       | Proposed              | Security testing required        |
| QR07        | Financial journal            | Partial               | Reconciliation and audit testing |
| QR08        | Asynchronous outbox          | Partial               | Broker outage testing required   |

This matrix distinguishes a requirement being designed from a requirement being implemented and verified.

# **17. Practical Laboratories and Controlled Experiments**

## **Laboratory 1 — Progressive architecture refinement**

**Objective:** Understand how architectural detail increases without losing consistency.

Create four Mermaid or Structurizr views:

| View      | Required content                                   |
| --------- | -------------------------------------------------- |
| Context   | Customer, banking system and external providers    |
| Container | API, database, dispatcher and broker               |
| Component | Validation, application service and persistence    |
| Code      | Commands, receipts, interfaces and implementations |

Use stable identifiers across views.

For example, the financial database shown in the container view must correspond to the same authoritative database used in the sequence and deployment views.

## **Laboratory 2 — Execute the standalone transfer**

Use the C# implementation from Section 15.

```bash
dotnet run -c Release
```

Initial state:

| Account | Balance |
| ------- | ------- |
| A001    | 100,000 |
| A002    | 50,000  |
| Total   | 150,000 |

Execute a transfer of 10,000 minor units.

Expected final state:

| Account | Balance |
| ------- | ------- |
| A001    | 90,000  |
| A002    | 60,000  |
| Total   | 150,000 |

Expected records:

| Record             | Count |
| ------------------ | ----- |
| Successful receipt | 1     |
| Journal entries    | 2     |
| Outbox events      | 1     |

## **Laboratory 3 — Failure before publication**

```csharp
var store = new InMemoryTransferStore(
    failBeforePublish: true);

var service = new TransferService(store);

try
{
    service.Execute(
        new TransferCommand(
            "CLIENT-001",
            Guid.NewGuid(),
            "A001",
            "A002",
            10_000));
}
catch (InvalidOperationException ex)
{
    Console.WriteLine(ex.Message);
}

var snapshot = store.Snapshot();

Console.WriteLine(snapshot.Balances["A001"]);
Console.WriteLine(snapshot.Balances["A002"]);
Console.WriteLine(snapshot.Journal.Count);
Console.WriteLine(snapshot.Outbox.Count);
```

Expected output:

```plaintext
Injected failure before publication.
100000
50000
0
0
```

The candidate state is discarded without publishing any financial effect.

This tests an injected exception, not a process crash or storage failure.

## **Laboratory 4 — Concurrent withdrawal protection**

```csharp
var store = new InMemoryTransferStore();

var service = new TransferService(store);

int succeeded = 0;
int rejected = 0;

Parallel.For(0, 1000, i =>
{
    try
    {
        service.Execute(
            new TransferCommand(
                "CLIENT-001",
                Guid.NewGuid(),
                "A001",
                "A002",
                1000));

        Interlocked.Increment(ref succeeded);
    }
    catch (TransferException ex)
        when (ex.Code == "insufficient_funds")
    {
        Interlocked.Increment(ref rejected);
    }
});

var snapshot = store.Snapshot();

Console.WriteLine($"Succeeded: {succeeded}");
Console.WriteLine($"Rejected: {rejected}");
Console.WriteLine($"A001: {snapshot.Balances["A001"]}");
Console.WriteLine($"A002: {snapshot.Balances["A002"]}");
```

Expected output:

```plaintext
Succeeded: 100
Rejected: 900
A001: 0
A002: 150000
```

The exact thread scheduling is nondeterministic, but the final counts are deterministic under the specified initial state and workload.

## **Laboratory 5 — Concurrent idempotency**

```csharp
var store = new InMemoryTransferStore();

var service = new TransferService(store);

var command = new TransferCommand(
    "CLIENT-001",
    Guid.NewGuid(),
    "A001",
    "A002",
    1000);

var results =
    new System.Collections.Concurrent
        .ConcurrentBag<TransferReceipt>();

Parallel.For(0, 1000, _ =>
{
    results.Add(service.Execute(command));
});

var snapshot = store.Snapshot();

Console.WriteLine($"Responses: {results.Count}");

Console.WriteLine(
    $"Distinct transfers: " +
    $"{results.Select(x => x.TransferId).Distinct().Count()}");

Console.WriteLine(
    $"Journal entries: {snapshot.Journal.Count}");
```

Expected output:

```plaintext
Responses: 1000
Distinct transfers: 1
Journal entries: 2
```

The architecture must distinguish request attempts from successful business effects.

## **Laboratory 6 — Architecture graph validation**

A standalone Python implementation can verify that component dependencies conform to the intended HLD.

```python
allowed = {
    ("API", "Application"),
    ("API", "Infrastructure"),
    ("Application", "Domain"),
    ("Infrastructure", "Application"),
    ("Infrastructure", "Domain"),
}

actual = {
    ("API", "Application"),
    ("Application", "Domain"),
    ("Infrastructure", "Application"),
    ("Domain", "Infrastructure"),
}

violations = actual - allowed

for consumer, supplier in sorted(violations):
    print(f"Forbidden: {consumer} -> {supplier}")

assert not violations, "Architecture violation detected"
```

Expected result:

```plaintext
Forbidden: Domain -> Infrastructure
AssertionError: Architecture violation detected
```

This demonstrates how architectural constraints can become executable rules.

## **Laboratory 7 — SQL transaction and execution-plan investigation**

Use a local SQL Server instance or an isolated development database.

Create the tables from Section 16 and insert two test accounts.

Investigate:

| Experiment                   | Observation                |
| ---------------------------- | -------------------------- |
| Primary-key account lookup   | Index seek versus scan     |
| Concurrent account updates   | Lock waits                 |
| Opposite-direction transfers | Potential deadlocks        |
| Ordered account locking      | Reduced deadlock risk      |
| Duplicate request identifier | Unique-key enforcement     |
| Outbox pending-event query   | Filtered-index access      |
| Journal reconciliation       | Join and aggregation costs |

Useful SQL Server instrumentation:

```sql
SET STATISTICS IO ON;
SET STATISTICS TIME ON;
```

```sql
SELECT *
FROM sys.dm_tran_locks;
```

```sql
SELECT *
FROM sys.dm_exec_requests
WHERE blocking_session_id <> 0;
```

These investigations connect architecture decisions to actual database behavior and execution-plan analysis.

## **Laboratory 8 — Copy-on-write performance investigation**

The educational implementation copies increasingly large collections for every successful transfer.

For a workload of \\(N\\) successful transfers:

\\[ TotalWork \approx\sum\_{i=1}^{N}O(A+i) \\]

\\[ TotalWork=O(NA+N^2) \\]

If the number of accounts is fixed:

\\[ TotalWork=O(N^2) \\]

Cumulative copy workIdealized incremental work

015M30M45M60M10003,50060008,50010000

Mathematical operation-count model using N(N+1)/2 versus N. These are not measured execution times or database performance results.

The architecture lesson is that an implementation can be correct while remaining unsuitable for its intended workload.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Verification strategy**

A complete architecture requires verification at several levels.

Different tests provide evidence about different architectural claims.

A unit test cannot establish multi-region availability. A load test cannot establish financial correctness unless it also verifies financial invariants.

## **18.2. Create the xUnit test project**

```bash
dotnet new xunit -n BankingDesignLab.Tests

dotnet add BankingDesignLab.Tests/BankingDesignLab.Tests.csproj \
    reference BankingDesignLab/BankingDesignLab.csproj
```

## **18.3. Successful transfer and conservation test**

```csharp
using Xunit;

public sealed class TransferTests
{
    [Fact]
    public void Transfer_PreservesFinancialInvariants()
    {
        var store = new InMemoryTransferStore();

        var service = new TransferService(store);

        service.Execute(
            new TransferCommand(
                "CLIENT",
                Guid.NewGuid(),
                "A001",
                "A002",
                10_000));

        var state = store.Snapshot();

        Assert.Equal(90_000, state.Balances["A001"]);
        Assert.Equal(60_000, state.Balances["A002"]);

        Assert.Equal(
            150_000,
            state.Balances.Values.Sum());

        Assert.Single(state.Receipts);

        Assert.Equal(2, state.Journal.Count);

        Assert.Equal(
            0,
            state.Journal.Sum(
                x => x.SignedAmountMinor));

        Assert.Single(state.Outbox);
    }
}
```

## **18.4. Insufficient funds test**

```csharp
[Fact]
public void InsufficientFunds_DoesNotChangeState()
{
    var store = new InMemoryTransferStore();

    var service = new TransferService(store);

    var ex = Assert.Throws<TransferException>(() =>
        service.Execute(
            new TransferCommand(
                "CLIENT",
                Guid.NewGuid(),
                "A001",
                "A002",
                100_001)));

    Assert.Equal("insufficient_funds", ex.Code);

    var state = store.Snapshot();

    Assert.Equal(100_000, state.Balances["A001"]);
    Assert.Equal(50_000, state.Balances["A002"]);

    Assert.Empty(state.Receipts);
    Assert.Empty(state.Journal);
    Assert.Empty(state.Outbox);
}
```

## **18.5. Idempotency replay test**

```csharp
[Fact]
public void Replay_ReturnsOriginalReceipt()
{
    var store = new InMemoryTransferStore();

    var service = new TransferService(store);

    var command = new TransferCommand(
        "CLIENT",
        Guid.NewGuid(),
        "A001",
        "A002",
        1000);

    var first = service.Execute(command);

    var second = service.Execute(command);

    Assert.Equal(first, second);

    var state = store.Snapshot();

    Assert.Single(state.Receipts);
    Assert.Equal(2, state.Journal.Count);
    Assert.Single(state.Outbox);

    Assert.Equal(99_000, state.Balances["A001"]);
}
```

## **18.6. Idempotency conflict test**

```csharp
[Fact]
public void SameKeyWithDifferentAmount_IsRejected()
{
    var store = new InMemoryTransferStore();

    var service = new TransferService(store);

    var command = new TransferCommand(
        "CLIENT",
        Guid.NewGuid(),
        "A001",
        "A002",
        1000);

    service.Execute(command);

    var changed = command with
    {
        AmountMinor = 2000
    };

    var ex = Assert.Throws<TransferException>(
        () => service.Execute(changed));

    Assert.Equal("idempotency_conflict", ex.Code);

    Assert.Single(store.Snapshot().Receipts);
}
```

## **18.7. Atomic publication failure test**

```csharp
[Fact]
public void FailureBeforePublication_PreservesState()
{
    var store = new InMemoryTransferStore(
        failBeforePublish: true);

    var service = new TransferService(store);

    Assert.Throws<InvalidOperationException>(() =>
        service.Execute(
            new TransferCommand(
                "CLIENT",
                Guid.NewGuid(),
                "A001",
                "A002",
                1000)));

    var state = store.Snapshot();

    Assert.Equal(100_000, state.Balances["A001"]);
    Assert.Equal(50_000, state.Balances["A002"]);

    Assert.Empty(state.Receipts);
    Assert.Empty(state.Journal);
    Assert.Empty(state.Outbox);
}
```

## **18.8. Concurrent execution test**

```csharp
[Fact]
public void ConcurrentTransfers_CannotOverdrawAccount()
{
    var store = new InMemoryTransferStore();

    var service = new TransferService(store);

    int succeeded = 0;

    Parallel.For(0, 1000, _ =>
    {
        try
        {
            service.Execute(
                new TransferCommand(
                    "CLIENT",
                    Guid.NewGuid(),
                    "A001",
                    "A002",
                    1000));

            Interlocked.Increment(ref succeeded);
        }
        catch (TransferException ex)
            when (ex.Code == "insufficient_funds")
        {
        }
    });

    var state = store.Snapshot();

    Assert.Equal(100, succeeded);

    Assert.Equal(0, state.Balances["A001"]);
    Assert.Equal(150_000, state.Balances["A002"]);

    Assert.Equal(100, state.Receipts.Count);
    Assert.Equal(200, state.Journal.Count);
    Assert.Equal(100, state.Outbox.Count);
}
```

Place the test methods inside the `TransferTests` class.

Run:

```bash
dotnet test -c Release
```

## **18.9. Actual executed reference-model experiment**

I executed an independent Python reference model to verify the financial state-transition mathematics using deterministic randomized requests.

Experiment configuration:

| Parameter                | Value           |
| ------------------------ | --------------- |
| Random seed              | 9               |
| Request attempts         | 10,000          |
| Initial A balance        | 100,000         |
| Initial B balance        | 50,000          |
| Request identifier space | 7,000           |
| Transfer amount range    | 1–4,999         |
| Transfer directions      | Both directions |

The reference model checked conservation and nonnegative balances after every request.

Actual results:

Request attempts

# **10,000**

Committed transfers

# **5,307**

Journal entries

# **10,614**

Outbox records

# **5,307**

**Request outcome distribution**

Committed

5,307 (53.07%)

Idempotency conflict

4,582 (45.82%)

Insufficient funds

111 (1.11%)

Matching replay

0 (0.00%)

Final account balances:

Account A

# **106,617**

Account B

# **43,383**

Initial total

**150,000**

Final total

**150,000**

**Conservation assertions passed**

All executed assertions completed successfully.

## **18.10. Reproducible Python reference experiment**

```python
import random
from collections import defaultdict

rng = random.Random(9)

balances = {
    "A": 100_000,
    "B": 50_000,
}

receipts = {}
journal = []
outbox = []

committed = 0
rejected = 0
replayed = 0
conflicts = 0

for _ in range(10_000):

    key = rng.randrange(7000)

    source, destination = rng.choice([
        ("A", "B"),
        ("B", "A"),
    ])

    amount = rng.randrange(1, 5000)

    command = (source, destination, amount)

    before = balances.copy()

    if key in receipts:

        if receipts[key] == command:
            replayed += 1
        else:
            conflicts += 1

        assert balances == before

    elif balances[source] < amount:

        rejected += 1

        assert balances == before

    else:

        balances[source] -= amount
        balances[destination] += amount

        receipts[key] = command

        journal.extend([
            (key, -amount),
            (key, amount),
        ])

        outbox.append(key)

        committed += 1

    assert sum(balances.values()) == 150_000

    assert min(balances.values()) >= 0

journal_totals = defaultdict(int)

for key, amount in journal:
    journal_totals[key] += amount

assert all(
    total == 0
    for total in journal_totals.values()
)

assert len(outbox) == len(receipts) == committed

print("Committed:", committed)
print("Rejected:", rejected)
print("Replayed:", replayed)
print("Conflicts:", conflicts)
print("Balances:", balances)
print("Journal entries:", len(journal))
print("Outbox events:", len(outbox))
```

Actual output:

```plaintext
Committed: 5307
Rejected: 111
Replayed: 0
Conflicts: 4582
Balances: {'A': 106617, 'B': 43383}
Journal entries: 10614
Outbox events: 5307
```

An important experimental limitation is that this workload generated many conflicting keys but no matching replays. It therefore does not establish replay correctness through randomized execution.

The explicit C# replay tests are designed to cover that behavior, but they have not been executed here.

## **18.11. Actual versus proposed verification**

| Verification                                        | Status                     |
| --------------------------------------------------- | -------------------------- |
| Python reference model                              | Executed                   |
| 10,000 randomized request attempts                  | Executed                   |
| Balance conservation assertions                     | Passed                     |
| Nonnegative balance assertions                      | Passed                     |
| Journal balancing assertions                        | Passed                     |
| Receipt/outbox count assertions                     | Passed                     |
| C# compilation                                      | Not executed               |
| C# xUnit tests                                      | Not executed               |
| Concurrent C# workload                              | Not executed               |
| SQL Server schema and locking experiments           | Not executed               |
| Azure deployment                                    | Proposed                   |
| Mermaid, PlantUML and Structurizr source validation | Not independently executed |
| Production security controls                        | Proposed                   |
| Production latency and availability targets         | Unverified                 |

The .NET SDK was unavailable in the execution environment.

Consequently, the Python experiment provides evidence for the simplified financial model, not proof that the C# implementation compiles or behaves equivalently under concurrency.

# **19. Best Practices, Anti-patterns and Architecture Documentation**

## **19.1. Complete HLD document structure**

A professional HLD document should generally include:

| Section                      | Contents                                        |
| ---------------------------- | ----------------------------------------------- |
| 1. Executive summary         | Business problem and proposed solution          |
| 2. Business context          | Objectives, stakeholders and capabilities       |
| 3. Scope                     | In-scope and out-of-scope functionality         |
| 4. Requirements              | Functional and quality requirements             |
| 5. Constraints               | Technical, financial and regulatory constraints |
| 6. Assumptions               | Unverified planning assumptions                 |
| 7. System context            | External actors and system boundaries           |
| 8. Architecture overview     | Major building blocks                           |
| 9. Application architecture  | Modules and services                            |
| 10. Data architecture        | Ownership and storage                           |
| 11. Integration architecture | APIs, messaging and external systems            |
| 12. Security architecture    | Identity and trust boundaries                   |
| 13. Deployment architecture  | Runtime infrastructure                          |
| 14. Performance architecture | Workload and capacity estimates                 |
| 15. Reliability architecture | Failure handling and recovery                   |
| 16. Operational architecture | Monitoring and support                          |
| 17. Alternatives             | Candidate designs and trade-offs                |
| 18. Architecture decisions   | ADR references                                  |
| 19. Migration strategy       | Implementation and rollout                      |
| 20. Risks and open issues    | Unresolved engineering concerns                 |

## **19.2. Complete LLD document structure**

| Section                        | Contents                            |
| ------------------------------ | ----------------------------------- |
| 1. Component purpose           | Responsibilities and boundaries     |
| 2. Dependencies                | Required interfaces and services    |
| 3. Class design                | Types and relationships             |
| 4. Interface specifications    | Methods and contracts               |
| 5. Data structures             | Internal representation             |
| 6. API specification           | Requests, responses and errors      |
| 7. Database schema             | Tables, indexes and constraints     |
| 8. Algorithms                  | Detailed execution logic            |
| 9. Sequence diagrams           | Normal and alternative paths        |
| 10. State machines             | Legal state transitions             |
| 11. Concurrency                | Synchronization and isolation       |
| 12. Transaction management     | Commit and rollback                 |
| 13. Error handling             | Failure classification              |
| 14. Security controls          | Authorization and validation        |
| 15. Observability              | Logs, metrics and traces            |
| 16. Configuration              | Runtime parameters                  |
| 17. Performance considerations | Complexity and resource costs       |
| 18. Testing strategy           | Contract and invariant verification |
| 19. Implementation plan        | Development sequence                |
| 20. Limitations                | Known gaps and assumptions          |

The distinction is about abstraction and audience, not document length.

## **19.3. Architecture documentation as a living knowledge base**

```plaintext
docs/
├── architecture/
│   ├── README.md
│   ├── business-context.md
│   ├── requirements.md
│   ├── high-level-design.md
│   ├── low-level-design.md
│   ├── security-design.md
│   ├── deployment-design.md
│   ├── capacity-model.md
│   ├── failure-model.md
│   └── traceability.md
│
├── diagrams/
│   ├── context.mmd
│   ├── containers.mmd
│   ├── components.mmd
│   ├── transfer-sequence.mmd
│   ├── state-machine.mmd
│   ├── database-erd.mmd
│   └── deployment.mmd
│
├── decisions/
│   ├── ADR-0001-transaction-boundary.md
│   ├── ADR-0002-idempotency.md
│   └── ADR-0003-transactional-outbox.md
│
├── contracts/
│   ├── openapi.yaml
│   └── transfer-committed.schema.json
│
└── operations/
    ├── recovery-runbook.md
    ├── reconciliation-runbook.md
    └── monitoring.md
```

Architecture documentation should be reviewed alongside implementation changes.

## **19.4. Cross-view consistency**

Suppose an HLD states that notification processing is asynchronous.

The sequence diagram must not then require notification delivery before the transfer commits.

The deployment diagram must contain the necessary worker infrastructure.

The data model must contain the required event persistence.

The LLD must define event creation and delivery behavior.

The tests must verify that notification failures do not invalidate committed financial operations.

\#chatgpt-mermaid-\_r_amv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_amv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_amv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_amv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_amv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_amv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_amv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_amv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_amv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_amv\_ p{margin:0;}#chatgpt-mermaid-\_r_amv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_amv\_ .label text,#chatgpt-mermaid-\_r_amv\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .node rect,#chatgpt-mermaid-\_r_amv\_ .node circle,#chatgpt-mermaid-\_r_amv\_ .node ellipse,#chatgpt-mermaid-\_r_amv\_ .node polygon,#chatgpt-mermaid-\_r_amv\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .rough-node .label text,#chatgpt-mermaid-\_r_amv\_ .node .label text,#chatgpt-mermaid-\_r_amv\_ .image-shape .label,#chatgpt-mermaid-\_r_amv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_amv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .rough-node .label,#chatgpt-mermaid-\_r_amv\_ .node .label,#chatgpt-mermaid-\_r_amv\_ .image-shape .label,#chatgpt-mermaid-\_r_amv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_amv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_amv\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amv\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amv\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_amv\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amv\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amv\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_amv\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_amv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_amv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_amv\_ .icon-shape,#chatgpt-mermaid-\_r_amv\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_amv\_ .icon-shape p,#chatgpt-mermaid-\_r_amv\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_amv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_amv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_amv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_amv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_amv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_amv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_amv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_amv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_amv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_amv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_amv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_amv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_amv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_amv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .node rect,#chatgpt-mermaid-\_r_amv\_ .node circle,#chatgpt-mermaid-\_r_amv\_ .node ellipse,#chatgpt-mermaid-\_r_amv\_ .node polygon,#chatgpt-mermaid-\_r_amv\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_amv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_amv\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_amv\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_amv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_amv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Requirement: asynchronousnotificationHLD: outbox and workerERD: outbox eventSequence: publish aftercommitDeployment: backgroundworkerLLD: atomic event recordingIntegration testsVerification evidence

Architecture consistency is a relationship across artifacts, not a property of any individual diagram.

## **19.5. Architecture drift versus erosion**

| Concept                | Meaning                                                            |
| ---------------------- | ------------------------------------------------------------------ |
| Architecture drift     | Implementation diverges from the documented design                 |
| Architecture erosion   | Divergence progressively damages intended architectural properties |
| Architecture evolution | Deliberate architecture change responding to new requirements      |

Not every divergence is harmful.

A design may legitimately evolve after measurement reveals that the original architecture is inadequate.

The important requirement is that changes are intentional, evaluated and documented.

## **19.6. Anti-pattern — Technology-first design**

```plaintext
Use Kubernetes.
Use Kafka.
Use Redis.
Use microservices.
Use a service mesh.
```

This is a technology inventory, not a system design.

A defensible design starts with requirements, constraints, workload characteristics and correctness obligations.

Technology selection follows those decisions.

## **19.7. Anti-pattern — One diagram for everything**

A single diagram that mixes business capabilities, C# classes, SQL columns, Kubernetes pods, HTTP requests, trust boundaries and cloud regions becomes difficult to interpret.

Use separate views for separate concerns.

## **19.8. Anti-pattern — Unlabeled arrows**

**Ambiguous**

Relationship semantics are unknown.

**Explicit**

Protocol and communication semantics are visible.

For important relationships, specify direction, purpose, protocol, synchronization semantics and relevant security requirements.

## **19.9. Anti-pattern — Happy-path-only design**

A sequence diagram showing only successful execution hides the most difficult engineering questions.

A banking transfer design must account for insufficient funds, concurrent requests, duplicate attempts, deadlocks, database outages, lost responses, unknown commit outcomes and downstream failures.

## **19.10. Anti-pattern — Diagram-driven false guarantees**

Examples of unsupported claims:

| Diagram feature      | Unsupported conclusion                |
| -------------------- | ------------------------------------- |
| Two replicas         | Guaranteed high availability          |
| Redis                | Guaranteed low latency                |
| Message broker       | Exactly-once business effects         |
| Private subnet       | Complete security                     |
| Database transaction | All distributed operations are atomic |
| Microservices        | Independent scalability               |
| Backup storage       | Guaranteed recoverability             |
| Monitoring dashboard | Complete observability                |

Every important architectural guarantee requires a mechanism, assumptions and verification evidence.

## **19.11. Architecture design review checklist**

**Architecture design review**

0/18

Business objectives and scope are explicit.

Functional and quality requirements are measurable.

System boundaries and external actors are identified.

Logical and physical architecture are distinguished.

Data ownership and authoritative state are documented.

Components have cohesive responsibilities.

Interfaces define behavioral and failure contracts.

Financial invariants have enforceable transaction boundaries.

Concurrency and idempotency mechanisms are specified.

Normal and failure-path sequences are documented.

Trust boundaries and authorization requirements are explicit.

Capacity estimates state their assumptions.

Deployment and recovery designs identify failure domains.

Architecture alternatives and trade-offs are recorded.

HLD, LLD, data models and runtime views are consistent.

Requirements are traceable to verification artifacts.

Actual results are distinguished from proposed guarantees.

Known limitations and unresolved decisions are documented.

&#x20;Copy review checklist

This is an engineering design review artifact, not a knowledge assessment.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Consolidated engineering knowledge**

| Concept                  | Fundamental understanding                               |
| ------------------------ | ------------------------------------------------------- |
| Architecture             | Fundamental structures and governing decisions          |
| HLD                      | Major building blocks and relationships                 |
| LLD                      | Detailed implementable mechanisms                       |
| Conceptual architecture  | Business capabilities and concepts                      |
| Logical architecture     | Responsibilities and information organization           |
| Physical architecture    | Concrete technology realization                         |
| Deployment architecture  | Runtime placement                                       |
| Viewpoint                | Conventions for addressing concerns                     |
| View                     | Representation constructed for those concerns           |
| ISO 42010                | Architecture description framework                      |
| 4+1                      | Complementary architecture views and scenarios          |
| C4                       | Hierarchical software architecture visualization        |
| UML                      | Structural and behavioral modeling                      |
| ERD                      | Data entities and relationships                         |
| DFD                      | Information movement and transformation                 |
| Data lineage             | Information origin and transformation history           |
| ADR                      | Architectural decision and rationale                    |
| Traceability             | Relationships between requirements, design and evidence |
| Transaction boundary     | Scope of atomic state changes                           |
| Architecture conformance | Implementation compliance with design constraints       |
| Architecture evolution   | Deliberate adaptation of architectural decisions        |

## **20.2. Master mathematical formula reference**

| Concept                           | Formula                                   |
| --------------------------------- | ----------------------------------------- |
| Architecture graph                | \\(G=(V,E,\tau,\lambda)\\)                |
| Directed graph design space       | \\(2^{n(n-1)}\\)                          |
| Abstraction mapping               | \\(\alpha:V\_{LLD}\rightarrow V\_{HLD}\\) |
| Requirement design coverage       | \\(\|R\_{designed}\|/\|R\|\\)             |
| Requirement verification coverage | \\(\|R\_{verified}\|/\|R\|\\)             |
| Average throughput                | \\(N/T\\)                                 |
| Estimated peak throughput         | \\(\lambda\_{avg}F\_{peak}\\)             |
| Little's Law                      | \\(L=\lambda W\\)                         |
| Sequential latency                | \\(\sum T_i\\)                            |
| Ideal parallel latency            | \\(\max(T_i)\\)                           |
| Required replicas                 | \\(\lceil\lambda/(Xu)\rceil\\)            |
| Logical storage                   | \\(N\times BytesPerRecord\\)              |
| Backlog accumulation              | \\(\lambda T\_{outage}\\)                 |
| Backlog recovery                  | \\(B/(\mu-\lambda)\\)                     |
| Independent serial availability   | \\(\prod A_i\\)                           |
| Time-based error budget           | \\(T(1-A)\\)                              |
| Financial conservation            | \\(B'\_s+B'\_d=B_s+B_d\\)                 |
| Balanced journal                  | \\(\sum e_i.Amount=0\\)                   |
| Copy-on-write cumulative work     | \\(O(NA+N^2)\\)                           |

## **20.3. Fundamental architecture principles**

**Architecture is a collection of decisions, not a collection of diagrams.** Diagrams communicate the structure and consequences of those decisions.

**HLD and LLD must preserve the same requirements.** Progressive refinement should add detail without silently weakening correctness guarantees.

**Different stakeholders need different views.** Business sponsors, developers, security engineers, DBAs and SREs require different representations of the same system.

**Data and transaction boundaries are first-class architectural concerns.** In financial systems, these boundaries frequently matter more than the number of deployed services.

**Architecture must describe failure behavior.** Successful execution alone is insufficient for designing reliable systems.

**Implementation evidence is stronger than architectural intention.** A proposed architecture is not a verified production capability.

## **20.4. Recommended textbook references**

| Book                                                 | Author                               | Relevant topics                              |
| ---------------------------------------------------- | ------------------------------------ | -------------------------------------------- |
| Software Architecture in Practice                    | Bass, Clements and Kazman            | Architecture, quality attributes and tactics |
| Documenting Software Architectures: Views and Beyond | Clements and collaborators           | Architecture views and documentation         |
| Fundamentals of Software Architecture                | Mark Richards and Neal Ford          | Architecture characteristics and styles      |
| Software Architecture: The Hard Parts                | Neal Ford and collaborators          | Architectural trade-offs                     |
| The Software Architect Elevator                      | Gregor Hohpe                         | Enterprise architecture communication        |
| Software Systems Architecture                        | Nick Rozanski and Eóin Woods         | Viewpoints and perspectives                  |
| UML Distilled                                        | Martin Fowler                        | Practical UML modeling                       |
| Designing Data-Intensive Applications                | Martin Kleppmann and Chris Riccomini | Data architecture and correctness            |
| Patterns of Enterprise Application Architecture      | Martin Fowler                        | Application design patterns                  |
| Enterprise Integration Patterns                      | Gregor Hohpe and Bobby Woolf         | Messaging architecture                       |
| Domain-Driven Design                                 | Eric Evans                           | Domain and responsibility boundaries         |
| Building Microservices                               | Sam Newman                           | Distributed architecture and service design  |
| Clean Architecture                                   | Robert C. Martin                     | Software structure and dependency boundaries |
| A Philosophy of Software Design                      | John Ousterhout                      | Abstraction and complexity management        |

## **20.5. Foundational standards and research**

| Reference                                                                           | Contribution                                   |
| ----------------------------------------------------------------------------------- | ---------------------------------------------- |
| ISO/IEC/IEEE 42010:2022                                                             | Architecture description                       |
| The 4+1 View Model of Architecture — Philippe Kruchten, 1995                        | Multi-view architecture modeling               |
| On the Criteria To Be Used in Decomposing Systems into Modules — David Parnas, 1972 | Modular decomposition                          |
| UML Specification — Object Management Group                                         | Structural and behavioral modeling             |
| Architectural Blueprints — The 4+1 View Model                                       | Architecture scenarios and views               |
| Architecture Tradeoff Analysis Method                                               | Evaluation of architectural quality trade-offs |

## **20.6. Technical references**

| Resource                                                                                                             | Relevant material                               |
| -------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| [C4 Model](https://c4model.com/?utm_source=chatgpt.com)                                                              | Context, container, component and code diagrams |
| [Structurizr](https://structurizr.com/?utm_source=chatgpt.com)                                                       | Model-based architecture documentation          |
| [Structurizr DSL](https://docs.structurizr.com/dsl?utm_source=chatgpt.com)                                           | Architecture models as code                     |
| [Mermaid](https://mermaid.js.org/?utm_source=chatgpt.com)                                                            | Text-based diagrams                             |
| [PlantUML](https://plantuml.com/?utm_source=chatgpt.com)                                                             | UML and architecture diagrams                   |
| [OpenAPI Specification](https://spec.openapis.org/oas/latest.html?utm_source=chatgpt.com)                            | HTTP interface contracts                        |
| [AsyncAPI](https://www.asyncapi.com/?utm_source=chatgpt.com)                                                         | Event-driven contracts                          |
| [Microsoft .NET Architecture Guides](https://learn.microsoft.com/en-us/dotnet/architecture/?utm_source=chatgpt.com)  | .NET application architecture                   |
| [Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/?utm_source=chatgpt.com)            | Cloud architecture patterns                     |
| [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/?utm_source=chatgpt.com) | Cloud quality attributes                        |
| [Microsoft SQL Server Documentation](https://learn.microsoft.com/en-us/sql/?utm_source=chatgpt.com)                  | Database design and transaction management      |
| [Architecture Decision Records](https://adr.github.io/?utm_source=chatgpt.com)                                       | Architecture decision documentation             |
| [Object Management Group UML](https://www.omg.org/spec/UML/?utm_source=chatgpt.com)                                  | UML specification                               |

These references are provided for further study; their latest revisions were not independently audited during this lesson.

## **20.7. Learning progression**

Phase 01 — System Design and Engineering Fundamentals

# **9 / 10 lessons**

**90%**

001 — Introduction to Systems and System Design

002 — Systems Thinking, Components, Interfaces and Boundaries

003 — Functional Requirements and Business Requirements

004 — Non-Functional Requirements and Quality Attributes

005 — Client-Server Architecture and Request-Response Models

006 — State, Statelessness, Sessions and Persistence

007 — Correctness, Invariants and Contracts

008 — Abstraction, Encapsulation, Coupling and Cohesion

009 — High-Level Design, Low-Level Design and Architecture Diagrams

010 — Engineering Trade-offs, Constraints and System Design Methodology

Overall roadmap delivery: 9 of 330 lessons (2.73%). Progress represents lesson delivery, not independently verified mastery.

## **20.8. Next lesson**

### **Lesson 010 — Engineering Trade-offs, Constraints and System Design Methodology**

Lesson 010 completes Phase 01 of our System Design Engineering Master Roadmap.

We will integrate requirements engineering, quality attributes, correctness, modularity, HLD and LLD into a repeatable engineering methodology for designing real-world systems.

The emphasis will be on making defensible architecture decisions rather than memorizing architecture patterns.

**Prompt for the next lesson:**

Start Lesson 010 — Engineering Trade-offs, Constraints and System Design Methodology.\
\
Complete Phase 01 — System Design and Engineering Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including engineering trade-offs, hard and soft constraints, design objectives, design-space exploration, multi-objective optimization, Pareto optimality, Pareto frontiers, weighted decision matrices, sensitivity analysis, opportunity cost, total cost of ownership, risk analysis, uncertainty, reversible and irreversible decisions, architectural decision records, architecture fitness functions, essential versus accidental complexity, simplicity, YAGNI, KISS, technical debt, evolutionary architecture, build-versus-buy decisions, scalability versus complexity, latency versus throughput, consistency versus availability, durability versus performance, security versus usability, cost versus reliability, coupling versus cohesion, synchronous versus asynchronous communication, monolith versus microservices, centralized versus distributed architecture, relational versus nonrelational storage, architectural tactics, ATAM, architecture review methodology, requirements traceability, workload estimation, bottleneck identification, failure modeling, capacity planning, design validation and iterative architecture refinement.\
\
Include mathematical models, internal architecture diagrams, interactive trade-off demonstrations, standalone C#/.NET and Python implementations, controlled experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete end-to-end banking system design case study consolidating Lessons 001–010, from business requirements through architecture alternatives, capacity estimation, HLD, LLD, transaction correctness, security, reliability, implementation and verification. Distinguish actual execution from proposed architecture and illustrative calculations.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 010&#x20;
