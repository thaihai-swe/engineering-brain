Lesson 001 — Systems and System Design
PHASE 01 — SYSTEM DESIGN & ENGINEERING FUNDAMENTALSFrom zero knowledge to engineering thinking
Lesson 001 / 330
Beginner

PrerequisitesNone

Practical projectMiniSystem — M01 foundation

ImplementationC# / ASP.NET Core

Engineering domainEnterprise banking



We will follow our established 20-section learning standard.

This first lesson is deliberately fundamental. Before learning load balancers, Kafka, Redis, sharding, Kubernetes or distributed consensus, you must understand what a system is, how its components interact, where its boundaries lie, and how engineers make design decisions.
1. Context and motivation
1.1 What is a system?
A system is a collection of interacting elements organized to accomplish one or more objectives.

A system is not necessarily software.
System	Components	Objective
Human circulatory system	Heart, blood, blood vessels	Transport oxygen and nutrients
Transportation system	Roads, vehicles, traffic signals	Move people and goods
Banking system	Accounts, ledgers, applications, payment networks	Safely manage and transfer money
Database system	Storage engine, query processor, transaction manager	Store and retrieve data correctly
E-commerce system	Catalog, inventory, orders, payments	Enable customers to purchase products
Operating system	Scheduler, memory manager, device drivers	Manage computing resources
The key idea is that the components interact to achieve an outcome that they cannot necessarily achieve independently.
1.2 What is software system design?
Software system design is the engineering process of determining:
- What a system must accomplish.
- How it should be divided into components.
- How components communicate.
- How data flows and is stored.
- How correctness is maintained.
- How demand, failures and security risks are handled.
- How the system can evolve over time.
- What trade-offs are acceptable.
For example, consider a simple banking application.

A programmer might ask:
How do I implement a function to transfer money?

A system design engineer must additionally ask:
- Where is the authoritative account balance stored?
- What happens if the payment request is submitted twice?
- What happens if a transaction partially fails?
- What happens if thousands of customers transfer money concurrently?
- What happens if the server crashes?
- How do we detect incorrect financial records?
- How do we recover the system?
- How much does operating the system cost?
System design looks beyond individual functions toward the behavior of the entire system.
1.3 Coding versus system design versus architecture
Discipline	Primary concern	Example
Programming	Implementing instructions	Write a balance calculation
Software design	Organizing code	Design an account class
System design	Organizing interacting components	Design a payment processing system
Software architecture	Fundamental structural decisions	Select transaction and service boundaries
Solution architecture	Solving a business problem within constraints	Design a bank's digital payment platform
Enterprise architecture	Aligning business, technology and organizational strategy	Plan a bank's modernization
These activities overlap. A strong technical architect needs to understand the implementation details behind architectural decisions.
2. Prerequisites and objectives
2.1 Prerequisites
No previous system design knowledge is required.

We will introduce the necessary concepts as we progress through the curriculum, including:
- Programming and application execution.
- Computing resources.
- Operating systems.
- Networking.
- Databases.
- Mathematics.
- Distributed computing.
2.2 Learning objectives
By the end of this lesson, you will have studied:
1. Systems, subsystems and components.
2. System objectives and boundaries.
3. Inputs, processing, outputs and state.
4. Open and closed systems.
5. Feedback loops.
6. Functional and non-functional requirements.
7. Architecture versus implementation.
8. Monolithic and distributed architectures.
9. Basic quantitative system modeling.
10. The design and implementation of a simple client-server banking application.
3. Terminology and foundations
3.1 Fundamental parts of a system
A conceptual system receives inputs, processes them using its current state, produces outputs, and may use feedback to influence future behavior.
Element	Definition	Banking example
Objective	Intended outcome	Safely transfer money
Input	Information or action entering a system	Transfer request
Processing	Transformation of input	Validate and execute transfer
Output	Result produced by the system	Payment confirmation
State	Information retained between operations	Account balance
Component	Element responsible for a particular function	Payment processor
Interface	Defined mechanism for interaction	HTTP API
Boundary	Separation between a system and its environment	Bank-controlled infrastructure
Environment	Everything outside the defined system	Customer devices and external payment networks
Feedback	Observed outcomes influencing future operation	Temporarily restricting new requests during overload
3.2 System, subsystem and component
A large system can be divided hierarchically.
Digital banking system

Account subsystem
Account management

Balance calculation



Payment subsystem
Transfer processing

Payment validation



Identity subsystem
Authentication

Authorization



Reporting subsystem
Audit reporting

Reconciliation





The decomposition depends on the purpose of the design. A component may itself be considered a complete system when investigated in greater detail.

For example, a database is one component from a banking architect's perspective, but it is a complex system from a database engineer's perspective.
3.3 State
State represents information about a system at a particular moment.

For an account:
Account ID: A001
Currency: SGD
Balance: 1,000.00
Status: ACTIVE


After a successful withdrawal of SGD 100:
Account ID: A001
Currency: SGD
Balance: 900.00
Status: ACTIVE


The withdrawal causes a state transition.

State is one of the most fundamental concepts in computing. Distributed systems become difficult largely because multiple components may maintain or interact with state while operating independently and experiencing failures.
3.4 System boundaries
A boundary tells us what is inside and outside the system under consideration.

Consider an internet banking service.
External customer / mobile application
BANKING SYSTEM BOUNDARYBanking API

Payment logic

Account database

Audit subsystem



External payment network

Correct boundaries help determine:
- System ownership.
- Responsibilities.
- Security and trust boundaries.
- Dependencies.
- Failure propagation.
- What can be modified independently.
A customer device may be outside the application team's ownership boundary while still being part of a broader end-to-end banking solution.

Boundaries are design decisions, not necessarily physical machines.
3.5 Open and closed systems
System type	Meaning
Open system	Interacts with an external environment
Closed system	Modeled without relevant exchanges across its boundary
Isolated test model	Deliberately excludes external dependencies for controlled investigation
Most production software systems are open systems. They receive requests, exchange data and depend on infrastructure or other external services.

A test simulation can intentionally restrict those interactions to make behavior reproducible.
4. Mental models
4.1 The black-box model
When examining a system as a black box, we consider observable inputs, outputs and behavior without inspecting the internal implementation.
Input

Transfer SGD 100

Banking system

Output

Confirmation


The customer need not understand the database engine or server runtime.
The black-box model is useful for:
- Defining API contracts.
- Writing acceptance tests.
- Evaluating external dependencies.
- Comparing alternative implementations.
- Reasoning about interfaces.
4.2 The white-box model
The white-box model exposes internal structure.
#chatgpt-mermaid-_r_32o_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_32o_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_32o_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_32o_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_32o_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_32o_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_32o_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_32o_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_32o_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_32o_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_32o_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_32o_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_32o_ p{margin:0;}#chatgpt-mermaid-_r_32o_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_32o_ .label text,#chatgpt-mermaid-_r_32o_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .node rect,#chatgpt-mermaid-_r_32o_ .node circle,#chatgpt-mermaid-_r_32o_ .node ellipse,#chatgpt-mermaid-_r_32o_ .node polygon,#chatgpt-mermaid-_r_32o_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .rough-node .label text,#chatgpt-mermaid-_r_32o_ .node .label text,#chatgpt-mermaid-_r_32o_ .image-shape .label,#chatgpt-mermaid-_r_32o_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_32o_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .rough-node .label,#chatgpt-mermaid-_r_32o_ .node .label,#chatgpt-mermaid-_r_32o_ .image-shape .label,#chatgpt-mermaid-_r_32o_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_32o_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_32o_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_32o_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_32o_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_32o_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_32o_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_32o_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_32o_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_32o_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_32o_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_32o_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_32o_ .icon-shape,#chatgpt-mermaid-_r_32o_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_32o_ .icon-shape p,#chatgpt-mermaid-_r_32o_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_32o_ .icon-shape .label rect,#chatgpt-mermaid-_r_32o_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_32o_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_32o_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_32o_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_32o_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_32o_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_32o_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_32o_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_32o_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_32o_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_32o_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_32o_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_32o_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_32o_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_32o_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_32o_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_32o_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_32o_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_32o_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_32o_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .node rect,#chatgpt-mermaid-_r_32o_ .node circle,#chatgpt-mermaid-_r_32o_ .node ellipse,#chatgpt-mermaid-_r_32o_ .node polygon,#chatgpt-mermaid-_r_32o_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_32o_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_32o_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_32o_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_32o_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_32o_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transfer requestAPI endpointInput validationPayment logicAccount stateAudit recordResponse





This is useful when investigating:
- Performance bottlenecks.
- Component failures.
- Algorithm correctness.
- Security controls.
- Resource consumption.
An architect must be comfortable switching between both perspectives.
4.3 The systems-thinking model
Systems thinking examines how individual parts interact and how those interactions influence outcomes.

For instance, increasing application server capacity may produce no benefit if the database is already saturated.
Illustrative service capacities
API gateway

5,000 requests/s


Application server

2,000 requests/s


Database

800 requests/s


Assuming every request passes through every component and these capacities are sustainable, the database limits throughput to 800 requests/s. These are hypothetical numbers.
Optimizing one component does not necessarily optimize the whole system.
4.4 Feedback loops
Feedback occurs when a system's observed outputs influence its future inputs or behavior.
Negative feedback
Negative feedback counteracts a deviation from a desired state.

For example:
#chatgpt-mermaid-_r_336_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_336_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_336_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_336_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_336_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_336_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_336_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_336_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_336_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_336_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_336_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_336_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_336_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_336_ p{margin:0;}#chatgpt-mermaid-_r_336_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_336_ .label text,#chatgpt-mermaid-_r_336_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .node rect,#chatgpt-mermaid-_r_336_ .node circle,#chatgpt-mermaid-_r_336_ .node ellipse,#chatgpt-mermaid-_r_336_ .node polygon,#chatgpt-mermaid-_r_336_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_336_ .rough-node .label text,#chatgpt-mermaid-_r_336_ .node .label text,#chatgpt-mermaid-_r_336_ .image-shape .label,#chatgpt-mermaid-_r_336_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_336_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_336_ .rough-node .label,#chatgpt-mermaid-_r_336_ .node .label,#chatgpt-mermaid-_r_336_ .image-shape .label,#chatgpt-mermaid-_r_336_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_336_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_336_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_336_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_336_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_336_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_336_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_336_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_336_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_336_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_336_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_336_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_336_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_336_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_336_ .icon-shape,#chatgpt-mermaid-_r_336_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_336_ .icon-shape p,#chatgpt-mermaid-_r_336_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_336_ .icon-shape .label rect,#chatgpt-mermaid-_r_336_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_336_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_336_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_336_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_336_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_336_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_336_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_336_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_336_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_336_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_336_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_336_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_336_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_336_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_336_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_336_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_336_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_336_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_336_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_336_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_336_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_336_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_336_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_336_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_336_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_336_ .node rect,#chatgpt-mermaid-_r_336_ .node circle,#chatgpt-mermaid-_r_336_ .node ellipse,#chatgpt-mermaid-_r_336_ .node polygon,#chatgpt-mermaid-_r_336_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_336_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_336_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_336_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_336_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_336_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CPU utilization increasesMonitoring detects high loadAutoscaler adds capacityLoad per server decreasesCPU utilization decreases





Negative feedback can stabilize a system when appropriately designed.
Positive feedback
Positive feedback reinforces a change.
#chatgpt-mermaid-_r_33d_ :is(.node,.pele-node).warning :is(rect,circle,ellipse,polygon,path):where(:not(.label *)) {fill:#442d21;stroke:#613721}#chatgpt-mermaid-_r_33d_ :is(.node,.pele-node).warning [fill="none"]:where(:not(.label *)) {fill:none}#chatgpt-mermaid-_r_33d_ :is(.node,.pele-node).warning [stroke="none"]:where(:not(.label *)) {stroke:none}#chatgpt-mermaid-_r_33d_ :is(.node,.pele-node).warning :where(text,.label,.nodeLabel) {fill:#ffffff;color:#ffffff}#chatgpt-mermaid-_r_33d_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_33d_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_33d_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_33d_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_33d_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_33d_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_33d_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_33d_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_33d_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_33d_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_33d_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_33d_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_33d_ p{margin:0;}#chatgpt-mermaid-_r_33d_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_33d_ .label text,#chatgpt-mermaid-_r_33d_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .node rect,#chatgpt-mermaid-_r_33d_ .node circle,#chatgpt-mermaid-_r_33d_ .node ellipse,#chatgpt-mermaid-_r_33d_ .node polygon,#chatgpt-mermaid-_r_33d_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .rough-node .label text,#chatgpt-mermaid-_r_33d_ .node .label text,#chatgpt-mermaid-_r_33d_ .image-shape .label,#chatgpt-mermaid-_r_33d_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_33d_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .rough-node .label,#chatgpt-mermaid-_r_33d_ .node .label,#chatgpt-mermaid-_r_33d_ .image-shape .label,#chatgpt-mermaid-_r_33d_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_33d_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_33d_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_33d_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_33d_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_33d_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_33d_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_33d_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_33d_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_33d_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_33d_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_33d_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_33d_ .icon-shape,#chatgpt-mermaid-_r_33d_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_33d_ .icon-shape p,#chatgpt-mermaid-_r_33d_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_33d_ .icon-shape .label rect,#chatgpt-mermaid-_r_33d_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_33d_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_33d_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_33d_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_33d_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_33d_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_33d_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_33d_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_33d_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_33d_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_33d_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_33d_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_33d_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_33d_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_33d_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_33d_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_33d_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_33d_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_33d_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_33d_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .node rect,#chatgpt-mermaid-_r_33d_ .node circle,#chatgpt-mermaid-_r_33d_ .node ellipse,#chatgpt-mermaid-_r_33d_ .node polygon,#chatgpt-mermaid-_r_33d_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_33d_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_33d_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_33d_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_33d_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_33d_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Server overloadRequests time outClients retryMore requests arrive





This can create a retry storm.

A seemingly reasonable decision at the client — retrying failed requests — may worsen the behavior of the whole system.

We will examine these dynamics in depth in the later performance and reliability phases.
5. Mathematics and formal definitions
A strong system design engineer must eventually be able to describe systems mathematically, not only through architecture diagrams.

We will start with simple models.
5.1 Mathematical representation of a system
A stateless system can be represented as a function:
\[
y=f(x)
\]

Where:
- \(x\) is the input.
- \(f\) represents the processing logic.
- \(y\) is the output.
For example, a currency conversion calculator with a fixed conversion rate:
\[
\text{converted amount}=\text{original amount}\times\text{rate}
\]

Under the same assumptions, identical inputs produce identical outputs.
5.2 Stateful system model
A stateful system requires another variable:
\[
y_t=f(x_t,s_t)
\]

\[
s_{t+1}=g(x_t,s_t)
\]

Where:
Symbol	Meaning
\(x_t\)	Input at time or step \(t\)
\(s_t\)	Current system state
\(y_t\)	Produced output
\(s_{t+1}\)	State after processing
\(f\)	Output function
\(g\)	State transition function
For a withdrawal operation:
\[
B_{t+1}=B_t-W_t
\]

Where:
- \(B_t\) is the current account balance.
- \(W_t\) is the withdrawal amount.
- \(B_{t+1}\) is the new balance.
The operation is permitted only when the withdrawal is positive and sufficient funds exist.
5.3 Interactive state transition model
This simulation demonstrates how the same system processes different inputs based on its current state.
Bank account state machine
Simulation · Synthetic SGD accountCurrent system stateS$1,000.00

Transaction amount (whole SGD)
Deposit
Withdraw

 Reset system state
Notice that an invalid operation must not modify the state.

This principle will become particularly important when we study transactions, concurrency control and distributed consensus.
5.4 State transition invariants
An invariant is a condition that must remain true across valid system operations.

For a basic account without an overdraft facility:
\[
B_t\geq 0
\]

For an internal transfer between two accounts, without fees or external funds:
\[
A_{\text{before}}+B_{\text{before}}
=
A_{\text{after}}+B_{\text{after}}
\]

The system must preserve the total amount of money.

Correctness is not simply about returning a successful response. The state itself must remain valid.
6. Internal architecture
6.1 Anatomy of a basic software system
Almost every application can initially be understood through four responsibilities.
Presentation layer
Web browser, mobile application, CLI
Application layer

Request handling and use-case coordination

Domain layer
Business rules and invariants
Data and infrastructure layer
Databases, files, external integrations

These layers are logical responsibilities. They do not necessarily require separate servers, containers or even separate projects.

Our first MiniSystem will place the application and domain logic in one process.
6.2 Logical architecture versus physical architecture
Logical architecture	Physical architecture
Describes system responsibilities	Describes where components execute
Payment module	Application process
Account module	Container or virtual machine
Persistence interface	Database server
Authentication responsibility	Identity service deployment
A module is not the same thing as a microservice. Multiple modules can execute within the same application process.
6.3 Processes, threads and components
Concept	Meaning
Program	Instructions stored in executable or source form
Process	A running instance of a program
Thread	An execution path managed by a runtime or operating system
Component	A logically defined piece of functionality
Server	Software or infrastructure that serves requests
Client	Software that initiates requests
Consider ASP.NET Core:
Operating system
└── MiniSystem application process
    ├── ASP.NET Core / Kestrel
    ├── .NET runtime
    ├── HTTP endpoint handlers
    ├── Bank component
    └── In-memory account state


Kestrel provides the web-server functionality used by our ASP.NET Core application. 

Microsoft Learn

We will study processes, threads, CPU scheduling and asynchronous I/O in Phase 03.
7. Algorithms and execution flows
An algorithm is a defined sequence of operations used to solve a problem.

System design combines multiple algorithms and components into a larger flow.
7.1 Simple transfer algorithm
TRANSFER(source, destination, amount):

    Validate input

    Acquire exclusive access to account state

    Find source account
    Find destination account

    If either account does not exist:
        Reject request

    If source has insufficient funds:
        Reject request

    Calculate both new balances

    Update source balance
    Update destination balance

    Release exclusive access

    Return confirmation


Why calculate both new balances before updating either account?

Because validation and computation can fail. We want to minimize the possibility that one account is modified before discovering that the other update cannot proceed.

This does not substitute for a durable database transaction.
7.2 Success and failure flow
#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).warning :is(rect,circle,ellipse,polygon,path):where(:not(.label *)) {fill:#442d21;stroke:#613721}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).warning [fill="none"]:where(:not(.label *)) {fill:none}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).warning [stroke="none"]:where(:not(.label *)) {stroke:none}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).warning :where(text,.label,.nodeLabel) {fill:#ffffff;color:#ffffff}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).success :is(rect,circle,ellipse,polygon,path):where(:not(.label *)) {fill:#1d3827;stroke:#194b2d}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).success [fill="none"]:where(:not(.label *)) {fill:none}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).success [stroke="none"]:where(:not(.label *)) {stroke:none}#chatgpt-mermaid-_r_38j_ :is(.node,.pele-node).success :where(text,.label,.nodeLabel) {fill:#53b559;color:#53b559}#chatgpt-mermaid-_r_38j_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_38j_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38j_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38j_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_38j_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_38j_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_38j_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_38j_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_38j_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_38j_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38j_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38j_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_38j_ p{margin:0;}#chatgpt-mermaid-_r_38j_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_38j_ .label text,#chatgpt-mermaid-_r_38j_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .node rect,#chatgpt-mermaid-_r_38j_ .node circle,#chatgpt-mermaid-_r_38j_ .node ellipse,#chatgpt-mermaid-_r_38j_ .node polygon,#chatgpt-mermaid-_r_38j_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .rough-node .label text,#chatgpt-mermaid-_r_38j_ .node .label text,#chatgpt-mermaid-_r_38j_ .image-shape .label,#chatgpt-mermaid-_r_38j_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_38j_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .rough-node .label,#chatgpt-mermaid-_r_38j_ .node .label,#chatgpt-mermaid-_r_38j_ .image-shape .label,#chatgpt-mermaid-_r_38j_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_38j_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_38j_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38j_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38j_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_38j_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38j_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38j_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38j_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_38j_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_38j_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38j_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_38j_ .icon-shape,#chatgpt-mermaid-_r_38j_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38j_ .icon-shape p,#chatgpt-mermaid-_r_38j_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_38j_ .icon-shape .label rect,#chatgpt-mermaid-_r_38j_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38j_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_38j_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_38j_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_38j_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_38j_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_38j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38j_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_38j_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_38j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38j_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_38j_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_38j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38j_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_38j_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38j_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38j_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38j_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_38j_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_38j_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .node rect,#chatgpt-mermaid-_r_38j_ .node circle,#chatgpt-mermaid-_r_38j_ .node ellipse,#chatgpt-mermaid-_r_38j_ .node polygon,#chatgpt-mermaid-_r_38j_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_38j_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_38j_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_38j_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_38j_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38j_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive transfer requestValid input?400 Invalid requestAccounts exist?404 Account not foundSufficient funds?409 Insufficient fundsCalculate and updatebalances under lock200 Transfer successfulNoYesNoYesNoYes





The particular HTTP status codes are part of our chosen API contract. They are not the only possible valid design.
8. Architecture diagrams
Engineers use several types of diagrams because no single diagram answers every architectural question.
8.1 System context diagram
#chatgpt-mermaid-_r_38k_ :is(.node,.pele-node).info :is(rect,circle,ellipse,polygon,path):where(:not(.label *)) {fill:#1d2e3e;stroke:#1a3957}#chatgpt-mermaid-_r_38k_ :is(.node,.pele-node).info [fill="none"]:where(:not(.label *)) {fill:none}#chatgpt-mermaid-_r_38k_ :is(.node,.pele-node).info [stroke="none"]:where(:not(.label *)) {stroke:none}#chatgpt-mermaid-_r_38k_ :is(.node,.pele-node).info :where(text,.label,.nodeLabel) {fill:#539af8;color:#539af8}#chatgpt-mermaid-_r_38k_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_38k_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38k_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38k_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_38k_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_38k_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_38k_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_38k_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_38k_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_38k_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38k_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38k_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_38k_ p{margin:0;}#chatgpt-mermaid-_r_38k_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_38k_ .label text,#chatgpt-mermaid-_r_38k_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .node rect,#chatgpt-mermaid-_r_38k_ .node circle,#chatgpt-mermaid-_r_38k_ .node ellipse,#chatgpt-mermaid-_r_38k_ .node polygon,#chatgpt-mermaid-_r_38k_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .rough-node .label text,#chatgpt-mermaid-_r_38k_ .node .label text,#chatgpt-mermaid-_r_38k_ .image-shape .label,#chatgpt-mermaid-_r_38k_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_38k_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .rough-node .label,#chatgpt-mermaid-_r_38k_ .node .label,#chatgpt-mermaid-_r_38k_ .image-shape .label,#chatgpt-mermaid-_r_38k_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_38k_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_38k_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38k_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38k_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_38k_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38k_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38k_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38k_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_38k_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_38k_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38k_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_38k_ .icon-shape,#chatgpt-mermaid-_r_38k_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38k_ .icon-shape p,#chatgpt-mermaid-_r_38k_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_38k_ .icon-shape .label rect,#chatgpt-mermaid-_r_38k_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38k_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_38k_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_38k_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_38k_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_38k_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_38k_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38k_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_38k_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_38k_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38k_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_38k_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_38k_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38k_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_38k_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38k_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38k_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38k_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_38k_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_38k_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .node rect,#chatgpt-mermaid-_r_38k_ .node circle,#chatgpt-mermaid-_r_38k_ .node ellipse,#chatgpt-mermaid-_r_38k_ .node polygon,#chatgpt-mermaid-_r_38k_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_38k_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_38k_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_38k_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_38k_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38k_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Bank customerMiniSystem banking APIAccount state





This answers: what interacts with our system?
8.2 Component diagram
#chatgpt-mermaid-_r_38l_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_38l_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38l_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38l_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_38l_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_38l_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_38l_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_38l_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_38l_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_38l_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38l_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38l_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_38l_ p{margin:0;}#chatgpt-mermaid-_r_38l_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_38l_ .label text,#chatgpt-mermaid-_r_38l_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .node rect,#chatgpt-mermaid-_r_38l_ .node circle,#chatgpt-mermaid-_r_38l_ .node ellipse,#chatgpt-mermaid-_r_38l_ .node polygon,#chatgpt-mermaid-_r_38l_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .rough-node .label text,#chatgpt-mermaid-_r_38l_ .node .label text,#chatgpt-mermaid-_r_38l_ .image-shape .label,#chatgpt-mermaid-_r_38l_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_38l_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .rough-node .label,#chatgpt-mermaid-_r_38l_ .node .label,#chatgpt-mermaid-_r_38l_ .image-shape .label,#chatgpt-mermaid-_r_38l_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_38l_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_38l_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38l_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38l_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_38l_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38l_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38l_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38l_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_38l_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_38l_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38l_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_38l_ .icon-shape,#chatgpt-mermaid-_r_38l_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_38l_ .icon-shape p,#chatgpt-mermaid-_r_38l_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_38l_ .icon-shape .label rect,#chatgpt-mermaid-_r_38l_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38l_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_38l_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_38l_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_38l_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_38l_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_38l_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38l_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_38l_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_38l_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38l_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_38l_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_38l_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38l_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_38l_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38l_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38l_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_38l_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_38l_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_38l_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .node rect,#chatgpt-mermaid-_r_38l_ .node circle,#chatgpt-mermaid-_r_38l_ .node ellipse,#chatgpt-mermaid-_r_38l_ .node polygon,#chatgpt-mermaid-_r_38l_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_38l_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_38l_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_38l_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_38l_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38l_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}MiniSystem application processKestrel web serverAPI endpointsBank componentIn-memory accountdictionarySynchronization lockHTTP client





This answers: how is the application organized internally?
8.3 Sequence diagram
Account stateBank componentAPI endpointHTTP clientAccount stateBank componentAPI endpointHTTP client#chatgpt-mermaid-_r_38m_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_38m_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38m_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_38m_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_38m_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_38m_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_38m_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_38m_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_38m_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_38m_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_38m_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_38m_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38m_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38m_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_38m_ p{margin:0;}#chatgpt-mermaid-_r_38m_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-_r_38m_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_38m_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_38m_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-_r_38m_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_38m_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_38m_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_38m_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_38m_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-_r_38m_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_38m_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_38m_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-_r_38m_ .labelText,#chatgpt-mermaid-_r_38m_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_38m_ .loopText,#chatgpt-mermaid-_r_38m_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_38m_ .sectionTitle,#chatgpt-mermaid-_r_38m_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_38m_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-_r_38m_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_38m_ .noteText,#chatgpt-mermaid-_r_38m_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-_r_38m_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_38m_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_38m_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_38m_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-_r_38m_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-_r_38m_ .actor-man circle,#chatgpt-mermaid-_r_38m_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-_r_38m_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_38m_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_38m_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_38m_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_38m_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_38m_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_38m_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_38m_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_38m_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_38m_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_38m_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}POST /transfersTransfer(A001, A002, 10000)Validate input and acquire lockRead both balances100000 and 50000Update both balancesTransfer receiptHTTP 200 + JSON





This answers: in what order do interactions occur?
8.4 Deployment diagram
Developer computer
│
├── Terminal / curl / Python HTTP client
│       │
│       │ HTTP localhost:5080
│       ▼
└── MiniSystem API process
        └── Account state in RAM


This answers: where do the components physically execute?

We will study C4, UML and architectural viewpoints formally in Lesson 009.
9. Worked calculations
9.1 Transfer mathematics
Initial account balances:
Account	Balance
A001	SGD 1,000
A002	SGD 500
Total	SGD 1,500
Transfer SGD 100 from A001 to A002.
\[
A'=1000-100=900
\]

\[
B'=500+100=600
\]

\[
900+600=1500
\]

The conservation invariant is preserved.
Account balance conservation
Before transfer — total SGD 1,500A001: $1,000

A002: $500


SGD 100 transferred

After transfer — total SGD 1,500A001: $900

A002: $600



For implementation, we represent SGD 100 as 10,000 integer cents, rather than a binary floating-point value.
9.2 Estimating request demand
Suppose a banking system receives 864,000 requests per day.

There are 86,400 seconds in a day.
\[
\text{Average RPS}=\frac{864000}{86400}=10
\]

If peak demand is ten times average demand:
\[
\text{Peak RPS}=10\times10=100
\]

The average workload is 10 requests per second, but a peak capacity target of 100 requests per second might be required under these assumptions.

Real traffic should be measured rather than assuming a constant multiplier.
9.3 Bandwidth estimation
Suppose each completed operation exchanges 4 KB of application data, and demand is 100 requests per second.
\[
100\times4{,}000=400{,}000\text{ bytes/s}
\]

\[
400{,}000\times8=3.2\text{ Mbit/s}
\]

This calculation excludes protocol overhead, retransmissions and other network traffic.
9.4 Little's Law — introduction
One of the most important equations in performance engineering is:
\[
L=\lambda W
\]

Where:
- \(L\): average number of operations within a system.
- \(\lambda\): average arrival/completion rate in a stable system.
- \(W\): average time an operation spends within the same system boundary.
For 100 requests/s and an average response time of 50 ms:
\[
L=100\times0.05=5
\]

There are approximately five requests in flight on average.

We will study the assumptions, queueing models and applications of Little's Law in Lesson 019.
10. Alternatives and engineering trade-offs
10.1 Monolithic architecture
A monolith packages an application's functionality into one deployable unit.
Client
SINGLE APPLICATION PROCESSAccounts

Payments

Customers

Reporting



Shared relational database

A well-structured monolith can be modular internally and support substantial workloads.
10.2 Microservice architecture
Client / gateway
Accounts service
Owned data


Payments service
Owned data


Customers service
Owned data



Separate services introduce network communication and independently managed state.
10.3 Architectural trade-off matrix
Characteristic	Monolith	Microservices
Initial development	Generally simpler	More infrastructure
Deployment	One application unit	Independent service deployments
Communication	In-process calls possible	Often network calls
Transactions	Local database transactions possible	Cross-service coordination may be required
Debugging	Fewer boundaries	Distributed diagnostics
Scaling	Scale deployable unit	Selective service scaling
Failure isolation	More shared failure modes	Potentially greater isolation
Team autonomy	Depends on module design	Can support independent teams
Operational complexity	Lower initially	Usually higher
Independent deployment and targeted scaling are valuable benefits of microservices, but they introduce communication, consistency and operational challenges. 

Microsoft Learn

10.4 Recommended evolution
#chatgpt-mermaid-_r_3ap_ :is(.node,.pele-node).success :is(rect,circle,ellipse,polygon,path):where(:not(.label *)) {fill:#1d3827;stroke:#194b2d}#chatgpt-mermaid-_r_3ap_ :is(.node,.pele-node).success [fill="none"]:where(:not(.label *)) {fill:none}#chatgpt-mermaid-_r_3ap_ :is(.node,.pele-node).success [stroke="none"]:where(:not(.label *)) {stroke:none}#chatgpt-mermaid-_r_3ap_ :is(.node,.pele-node).success :where(text,.label,.nodeLabel) {fill:#53b559;color:#53b559}#chatgpt-mermaid-_r_3ap_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_3ap_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3ap_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3ap_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_3ap_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_3ap_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_3ap_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_3ap_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_3ap_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_3ap_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3ap_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3ap_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_3ap_ p{margin:0;}#chatgpt-mermaid-_r_3ap_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_3ap_ .label text,#chatgpt-mermaid-_r_3ap_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .node rect,#chatgpt-mermaid-_r_3ap_ .node circle,#chatgpt-mermaid-_r_3ap_ .node ellipse,#chatgpt-mermaid-_r_3ap_ .node polygon,#chatgpt-mermaid-_r_3ap_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .rough-node .label text,#chatgpt-mermaid-_r_3ap_ .node .label text,#chatgpt-mermaid-_r_3ap_ .image-shape .label,#chatgpt-mermaid-_r_3ap_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_3ap_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .rough-node .label,#chatgpt-mermaid-_r_3ap_ .node .label,#chatgpt-mermaid-_r_3ap_ .image-shape .label,#chatgpt-mermaid-_r_3ap_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_3ap_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_3ap_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3ap_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3ap_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_3ap_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3ap_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3ap_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3ap_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_3ap_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_3ap_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3ap_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_3ap_ .icon-shape,#chatgpt-mermaid-_r_3ap_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3ap_ .icon-shape p,#chatgpt-mermaid-_r_3ap_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_3ap_ .icon-shape .label rect,#chatgpt-mermaid-_r_3ap_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3ap_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_3ap_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_3ap_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_3ap_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_3ap_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_3ap_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_3ap_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_3ap_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3ap_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_3ap_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3ap_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3ap_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3ap_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_3ap_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_3ap_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .node rect,#chatgpt-mermaid-_r_3ap_ .node circle,#chatgpt-mermaid-_r_3ap_ .node ellipse,#chatgpt-mermaid-_r_3ap_ .node polygon,#chatgpt-mermaid-_r_3ap_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_3ap_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_3ap_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_3ap_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_3ap_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3ap_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Simple monolithWell-structured modularmonolithEvidence that independentservices are needed?Continue modular evolutionExtract selected serviceValidate reliability, cost andperformanceNoYes





This is an evolutionary option, not a mandatory progression.

A system should not become distributed merely because microservices are popular.
10.5 MiniSystem architecture decision
ADR 0001 — Start with a single deployable
Decision factor	Choice
Architecture	Single-process application
Language	C#
Framework	ASP.NET Core
Persistence	In-memory storage
Communication	HTTP
Data representation	JSON
Concurrency protection	In-process lock
Currency representation	Integer minor units
Deployment	Local development environment
We accept the absence of durability and production security because the present objective is learning system boundaries, processing and state.

These limitations will be addressed progressively.
11. Performance and capacity engineering
Performance describes how a system behaves while carrying out work.

Capacity describes how much work it can handle under specified requirements and conditions.
11.1 Essential performance terminology
Metric	Definition	Example
Latency	Time required to complete an operation	50 ms
Throughput	Completed work per unit time	1,000 requests/s
Goodput	Useful successful work per unit time	980 successful requests/s
Concurrency	Operations in progress simultaneously	50 requests
Parallelism	Work executing at the same time	Four CPU cores executing tasks
Utilization	Fraction of a resource's capacity or observation time in use	CPU busy 70% of the time
Saturation	Work waiting because a resource is constrained	100 queued requests
Bottleneck	Resource or constraint limiting performance	Database transaction capacity
Availability	Proportion of defined service opportunities meeting availability criteria	99.9%
Error rate	Failed operations divided by observed operations	0.5%
11.2 Latency and throughput are not interchangeable
Suppose a system handles one request in 100 ms.

With one sequential worker, ignoring other overhead:
\[
X=\frac{1}{0.1}=10\text{ requests/s}
\]

With ten ideal independent workers:
\[
X=\frac{10}{0.1}=100\text{ requests/s}
\]

The latency of each operation might remain approximately 100 ms even though throughput has increased by ten times.

Real systems are limited by contention, dependencies and shared resources.
11.3 Understanding percentiles
A percentile describes the position of an observation within a distribution.
Percentile	Meaning
P50	Median latency
P90	Approximately 90% of observations are at or below this latency
P95	Approximately 95% are at or below
P99	Approximately 99% are at or below
P99.9	Approximately 99.9% are at or below
Illustrative latency distribution
Hypothetical request timings0 ms300 ms600 ms900 ms1.2K msP50P90P95P99P99.9













A low median can conceal slow experiences affecting a smaller percentage of users.

Percentiles will be studied in full mathematical detail in Lesson 017.
11.4 Queue formation and saturation
Interactive throughput and saturation model
Deterministic model with no initial backlog and constant arrival/service rates.Arrival rate8 requests/s

Service capacity10 requests/s

Observation period10s

Incoming requests80

Completed requests80

Outstanding backlog0

Offered load / capacity80%


Spare service capacity
The model has 2 requests/s of unused capacity.

Real queueing systems exhibit variable arrivals, service times and scheduling behavior. Those differences are central to Phase 02 and Phase 08.
12. Correctness and invariants
A fast system that produces incorrect results is not a successful system.

This is especially important in financial applications.
12.1 Functional correctness
Functional correctness means that a system produces results satisfying its defined specification.

For our MiniSystem:
- Valid transfers modify both account balances.
- Negative transfer amounts are rejected.
- Unknown accounts are rejected.
- Insufficient funds prevent execution.
- Successful internal transfers preserve the combined balance.
12.2 Preconditions and postconditions
A precondition must hold before an operation is allowed.

A postcondition describes what must hold after successful execution.

For a transfer of amount \(a\):

Preconditions
\[
a>0
\]

\[
B_{\text{source}}\geq a
\]

The source and destination accounts must exist and must be different.

Postconditions
\[
B'_{\text{source}}=B_{\text{source}}-a
\]

\[
B'_{\text{destination}}=B_{\text{destination}}+a
\]

12.3 Concurrency and race conditions
Suppose two concurrent requests each attempt to withdraw SGD 80 from an account containing SGD 100.
Without proper concurrency protection
Step	Request A	Request B
1	Read $100	
2		Read $100
3	Validate $80	
4		Validate $80
5	Write $20	
6		Write $20
Both operations may report success.

Although the account balance is SGD 20, the system may have paid out SGD 160.


This is an example of an unsafe read-modify-write operation and a lost update.

Our local prototype uses a lock to serialize accesses to the shared account state.

The lock is effective only inside the single process. It does not coordinate separate application instances.

We will study logical correctness, locks, atomic operations, isolation and race conditions in later lessons.
13. Failures, reliability and security
13.1 Fundamental failure scenarios
Failure	Potential consequence
Invalid input	Incorrect processing
Application exception	Failed request
Process crash	Loss of active work
Machine crash	Loss of local application state
Network timeout	Uncertain operation outcome
Database failure	Persistent data becomes unavailable
Duplicate request	Repeated unintended business operation
Concurrent updates	Incorrect balances
Unauthorized access	Disclosure or unauthorized activity
Resource exhaustion	Slow or unavailable service
13.2 Ambiguous outcomes
Consider a transfer request where the application completes the update, but the client loses its connection before receiving confirmation.
ServerClientServerClient#chatgpt-mermaid-_r_3bo_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_3bo_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3bo_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3bo_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_3bo_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bo_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_3bo_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_3bo_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_3bo_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_3bo_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_3bo_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_3bo_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bo_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bo_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_3bo_ p{margin:0;}#chatgpt-mermaid-_r_3bo_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-_r_3bo_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_3bo_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bo_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-_r_3bo_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_3bo_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_3bo_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_3bo_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3bo_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-_r_3bo_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-_r_3bo_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_3bo_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-_r_3bo_ .labelText,#chatgpt-mermaid-_r_3bo_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_3bo_ .loopText,#chatgpt-mermaid-_r_3bo_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_3bo_ .sectionTitle,#chatgpt-mermaid-_r_3bo_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-_r_3bo_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-_r_3bo_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_3bo_ .noteText,#chatgpt-mermaid-_r_3bo_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-_r_3bo_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_3bo_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_3bo_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-_r_3bo_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-_r_3bo_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-_r_3bo_ .actor-man circle,#chatgpt-mermaid-_r_3bo_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-_r_3bo_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_3bo_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_3bo_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_3bo_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_3bo_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_3bo_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_3bo_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_3bo_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bo_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Outcome unknownTransfer SGD 100Update account stateResponse not receivedRetry transferMay execute again





The central problem is that a timeout does not prove the operation failed.

Later, we will introduce idempotency keys and durable transaction records to address this problem.
13.3 Security fundamentals
Three core information security objectives form the CIA triad.
Objective	Meaning in banking
Confidentiality	Prevent unauthorized access to account information
Integrity	Prevent unauthorized or incorrect modification of financial records
Availability	Make legitimate banking operations accessible when needed
Our MiniSystem must only use synthetic data on localhost.

It does not implement authentication, authorization, TLS, persistent auditing or production-grade attack protection.
14. Technology comparison and implementation investigation
System design principles are transferable across languages and technology stacks.
Responsibility	.NET ecosystem	Java ecosystem	Python ecosystem
Web application	ASP.NET Core	Spring Boot	FastAPI or Django
Runtime	CLR	JVM	Python runtime
Serialization	System.Text.Json	Jackson	JSON libraries
Database access	ADO.NET, EF Core	JDBC, JPA	DB-API, SQLAlchemy
Relational storage	SQL Server, PostgreSQL	SQL Server, PostgreSQL	SQL Server, PostgreSQL
Testing	xUnit, NUnit, MSTest	JUnit	unittest, pytest
The language choice does not eliminate the need for architecture, correctness or operational design.
14.1 ASP.NET Core internal request path
A simplified execution path:
#chatgpt-mermaid-_r_3bv_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_3bv_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3bv_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3bv_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_3bv_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_3bv_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_3bv_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_3bv_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_3bv_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_3bv_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bv_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bv_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_3bv_ p{margin:0;}#chatgpt-mermaid-_r_3bv_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_3bv_ .label text,#chatgpt-mermaid-_r_3bv_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .node rect,#chatgpt-mermaid-_r_3bv_ .node circle,#chatgpt-mermaid-_r_3bv_ .node ellipse,#chatgpt-mermaid-_r_3bv_ .node polygon,#chatgpt-mermaid-_r_3bv_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .rough-node .label text,#chatgpt-mermaid-_r_3bv_ .node .label text,#chatgpt-mermaid-_r_3bv_ .image-shape .label,#chatgpt-mermaid-_r_3bv_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_3bv_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .rough-node .label,#chatgpt-mermaid-_r_3bv_ .node .label,#chatgpt-mermaid-_r_3bv_ .image-shape .label,#chatgpt-mermaid-_r_3bv_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_3bv_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_3bv_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bv_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bv_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_3bv_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3bv_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3bv_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3bv_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_3bv_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_3bv_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3bv_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_3bv_ .icon-shape,#chatgpt-mermaid-_r_3bv_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3bv_ .icon-shape p,#chatgpt-mermaid-_r_3bv_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_3bv_ .icon-shape .label rect,#chatgpt-mermaid-_r_3bv_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3bv_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_3bv_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_3bv_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_3bv_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_3bv_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_3bv_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_3bv_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_3bv_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bv_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_3bv_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3bv_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3bv_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3bv_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_3bv_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_3bv_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .node rect,#chatgpt-mermaid-_r_3bv_ .node circle,#chatgpt-mermaid-_r_3bv_ .node ellipse,#chatgpt-mermaid-_r_3bv_ .node polygon,#chatgpt-mermaid-_r_3bv_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_3bv_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_3bv_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_3bv_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_3bv_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3bv_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientOS network stackKestrelASP.NET Core requestpipelineRouting and bindingEndpoint handlerBank business logicIn-memory stateJSON serializationHTTP response





This is a conceptual execution flow for our application, rather than a verified runtime trace of Kestrel internals.

ASP.NET Core integrates HTTP hosting with request handling, dependency injection and application configuration. 

Microsoft Learn

Understanding network handling, managed memory, runtime execution and request scheduling will help us investigate bottlenecks in later phases.
15. C#/.NET implementation — MiniSystem
MiniSystem — Lesson 001
C# application · Python reference · HTTP tests · Raw timing data · Architecture decision recordminisystem-lesson001.zip


C# source implementation
Created

Python HTTP tests
12 passed

C# compilation and execution
Pending SDK


This is the first implementation artifact toward Milestone M01 — MiniSystem v0.1.

The milestone is designed to be completed at the end of Phase 01, rather than at the end of this lesson.
15.1 Project structure
minisystem-lesson001/
├── README.md
├── src/
│   └── MiniSystem.Api/
│       ├── MiniSystem.Api.csproj
│       ├── Program.cs
│       └── Bank.cs
├── reference/
│   └── server.py
├── tests/
│   ├── test_http.py
│   └── measure_hello.py
├── docs/
│   └── ADR-0001.md
└── evidence/
    ├── environment.txt
    ├── python-http-tests.txt
    ├── hello-summary.txt
    └── hello-timings.csv


15.2 Create a minimal web application
The complete package targets .NET 10.

The simplest possible system contains one endpoint:
var builder = WebApplication.CreateBuilder(args);

var app = builder.Build();

app.MapGet("/hello", () =>
{
    return Results.Ok(new
    {
        message = "Hello, MiniSystem!"
    });
});

app.Run();


The statements represent different responsibilities:
Code	Responsibility
CreateBuilder	Configure application hosting
Build	Construct the configured application
MapGet	Register an HTTP GET endpoint
Results.Ok	Construct a successful HTTP response
Run	Start the application host
15.3 Complete application endpoints
Our actual project registers three endpoints.
var builder = WebApplication.CreateBuilder(args);

builder.Services.AddSingleton<Bank>();

var app = builder.Build();

app.MapGet("/hello",
    () => Results.Ok(new
    {
        message = "Hello, MiniSystem!"
    }));

app.MapGet("/accounts/{id}",
    (string id, Bank bank) =>
        ReadAccount(id, bank));

app.MapPost("/transfers",
    (TransferRequest request, Bank bank) =>
        Transfer(request, bank));

app.Run();


The Bank component is registered as a singleton, so endpoint handlers in the same application process access a shared instance.

The package also contains the complete ReadAccount and Transfer handler implementations.
15.4 Bank domain model
public sealed record Account(
    string Id,
    string Currency,
    long BalanceMinor);

public sealed record TransferRequest(
    string? From,
    string? To,
    long AmountMinor);

public sealed record Receipt(
    string From,
    string To,
    long AmountMinor,
    string Currency);

public sealed record TransferResult(
    Receipt? Receipt,
    string? Error);


Using long for integer minor units avoids binary floating-point rounding errors for our single-currency transfer operations.
15.5 State storage and transaction logic
public sealed class Bank
{
    private readonly object gate = new();

    private readonly Dictionary<string, long> balances = new()
    {
        ["A001"] = 100_000,
        ["A002"] = 50_000
    };

    public Account? Read(string id)
    {
        lock (gate)
        {
            return balances.TryGetValue(id, out long balance)
                ? new Account(id, "SGD", balance)
                : null;
        }
    }

    public TransferResult Transfer(TransferRequest request)
    {
        if (string.IsNullOrWhiteSpace(request.From) ||
            string.IsNullOrWhiteSpace(request.To) ||
            request.From == request.To ||
            request.AmountMinor <= 0)
        {
            return new(null, "invalid_transfer");
        }

        lock (gate)
        {
            if (!balances.TryGetValue(
                    request.From, out long source) ||
                !balances.TryGetValue(
                    request.To, out long destination))
            {
                return new(null, "account_not_found");
            }

            if (source < request.AmountMinor)
            {
                return new(null, "insufficient_funds");
            }

            long nextSource =
                checked(source - request.AmountMinor);

            long nextDestination =
                checked(destination + request.AmountMinor);

            balances[request.From] = nextSource;
            balances[request.To] = nextDestination;

            return new(
                new Receipt(
                    request.From,
                    request.To,
                    request.AmountMinor,
                    "SGD"),
                null);
        }
    }
}


The important design decisions are:
- Validation occurs before mutation.
- Both account balances are accessed under the same synchronization lock.
- Both new values are calculated before either balance is updated.
- Integer arithmetic is checked for overflow.
- Account reads use the same lock.
- The API layer is separated from the business-state logic.
The implementation serializes access to the bank component inside one application process. It does not provide crash durability or distributed transaction guarantees.
15.6 API contract
Method	Endpoint	Purpose
GET	/hello	Verify client-server communication
GET	/accounts/{id}	Retrieve account information
POST	/transfers	Execute an internal transfer
Status	Meaning in MiniSystem
200	Successful operation
400	Invalid input
404	Account not found
409	Insufficient funds
16. Enterprise banking scenario
Internal account-to-account transfer
Imagine that our prototype must eventually evolve into a production digital banking platform.

The production architecture might include the following responsibilities:
#chatgpt-mermaid-_r_3d9_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-_r_3d9_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3d9_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-_r_3d9_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-_r_3d9_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-_r_3d9_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-_r_3d9_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-_r_3d9_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-_r_3d9_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-_r_3d9_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3d9_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3d9_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-_r_3d9_ p{margin:0;}#chatgpt-mermaid-_r_3d9_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-_r_3d9_ .label text,#chatgpt-mermaid-_r_3d9_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .node rect,#chatgpt-mermaid-_r_3d9_ .node circle,#chatgpt-mermaid-_r_3d9_ .node ellipse,#chatgpt-mermaid-_r_3d9_ .node polygon,#chatgpt-mermaid-_r_3d9_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .rough-node .label text,#chatgpt-mermaid-_r_3d9_ .node .label text,#chatgpt-mermaid-_r_3d9_ .image-shape .label,#chatgpt-mermaid-_r_3d9_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-_r_3d9_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .rough-node .label,#chatgpt-mermaid-_r_3d9_ .node .label,#chatgpt-mermaid-_r_3d9_ .image-shape .label,#chatgpt-mermaid-_r_3d9_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-_r_3d9_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-_r_3d9_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3d9_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3d9_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-_r_3d9_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3d9_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3d9_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3d9_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-_r_3d9_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-_r_3d9_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-_r_3d9_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-_r_3d9_ .icon-shape,#chatgpt-mermaid-_r_3d9_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-_r_3d9_ .icon-shape p,#chatgpt-mermaid-_r_3d9_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-_r_3d9_ .icon-shape .label rect,#chatgpt-mermaid-_r_3d9_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-_r_3d9_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-_r_3d9_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-_r_3d9_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node rect,#chatgpt-mermaid-_r_3d9_ [data-look="neo"].cluster rect,#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-_r_3d9_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-_r_3d9_-gradient);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-_r_3d9_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-_r_3d9_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3d9_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-_r_3d9_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-_r_3d9_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3d9_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-_r_3d9_ .node tspan[font-weight="normal"],#chatgpt-mermaid-_r_3d9_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-_r_3d9_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .node rect,#chatgpt-mermaid-_r_3d9_ .node circle,#chatgpt-mermaid-_r_3d9_ .node ellipse,#chatgpt-mermaid-_r_3d9_ .node polygon,#chatgpt-mermaid-_r_3d9_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-_r_3d9_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-_r_3d9_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-_r_3d9_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-_r_3d9_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-_r_3d9_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile banking clientAPI gatewayIdentity and access controlsTransfer applicationBusiness validation and limitsTransactional ledgerAudit and reconciliationReliable event publicationNotification processing





This is a proposed future architecture, not the application implemented in this lesson.
16.1 Business rules
A realistic banking transfer must consider:
- Account existence and status.
- Customer authorization.
- Available funds.
- Transaction limits.
- Currency and fees.
- Duplicate request protection.
- Balanced accounting entries.
- Fraud and compliance controls.
- Auditability.
- Reconciliation.
- Operational recovery.
16.2 Educational prototype versus banking platform
Capability	MiniSystem today	Future banking design
Balance inquiry	Implemented	Authorized account access
Fund transfer	Implemented	Validated financial transaction
Concurrency protection	Local lock	Transactional concurrency control
State persistence	RAM	Durable database and ledger
Accounting entries	Not implemented	Balanced double-entry ledger
Idempotency	Not implemented	Durable duplicate protection
Audit	Not implemented	Controlled, append-oriented audit evidence
Authentication	Not implemented	Identity integration
Disaster recovery	Not implemented	Tested backup and recovery
An enterprise banking system must not rely on modifying two in-memory balance variables as its financial system of record.

We will build the more comprehensive banking architecture in Phase 20.
17. Practical laboratories
Laboratory 01 — Identify the system boundary
Use the MiniSystem component diagram and the included ADR.

Document:
- Objective: process a synthetic internal transfer.
- External actor: HTTP client.
- Inputs: account identifiers and transfer amount.
- Outputs: greeting, account information or transfer result.
- State: in-memory account balances.
- Internal components: HTTP endpoint and bank component.
- Failure boundary: one application process.
Laboratory 02 — Run the C# client-server application
After extracting the supplied ZIP, install a compatible .NET 10 SDK if necessary.

Open a terminal in the extracted project directory.
dotnet --info


Start the API:
dotnet run --project src/MiniSystem.Api --urls http://127.0.0.1:5080


From a second terminal:
curl http://127.0.0.1:5080/hello


Expected output:
{
  "message": "Hello, MiniSystem!"
}


Retrieve an account:
curl http://127.0.0.1:5080/accounts/A001


Expected initial output:
{
  "id": "A001",
  "currency": "SGD",
  "balanceMinor": 100000
}


Execute a SGD 100 transfer:
curl -X POST http://127.0.0.1:5080/transfers \
  -H "Content-Type: application/json" \
  -d '{"from":"A001","to":"A002","amountMinor":10000}'


The expected new balances are:
A001: 90000 cents
A002: 60000 cents
Total: 150000 cents


Laboratory 03 — Execute the Python reference
For environments without .NET:
python reference/server.py --port 5080


The reference uses only Python standard-library modules.

It is designed to demonstrate the same intended business behavior over an actual local HTTP connection.
Laboratory 04 — Observe the consequences of volatile state
1. Start the application.
2. Execute a transfer.
3. Read both account balances.
4. Stop the process.
5. Restart the process.
6. Read both account balances again.
Expected result: the seed balances are restored because account state is stored only in application memory.

This demonstrates why persistence is an architectural requirement for financial applications.
Laboratory 05 — Run the contract and correctness tests
Run the Python reference test suite:
python -m unittest discover -s tests -v


To run the shared HTTP tests against the C# application, restart the application with fresh seed state and set the target URL:
MINISYSTEM_URL=http://127.0.0.1:5080 \
python -m unittest discover -s tests -v


The package includes instructions for PowerShell as well.

These are software engineering tests, not a knowledge assessment.
18. Software tests and result analysis
18.1 Actual executed results
The Python reference implementation was executed in this environment. Testing used a real localhost HTTP server, not merely mocked response objects.
Total tests12

Passed12

Failed0


Python 3.12.16 · Linux x86-64 · 0.587 seconds total test execution
Test	Actual result
Hello HTTP endpoint	Passed
Initial account balances	Passed
Unknown account handling	Passed
Successful transfer and conservation	Passed
Zero and negative amount rejection	Passed
Self-transfer rejection	Passed
Unknown destination handling	Passed
Insufficient funds rejection	Passed
Malformed JSON rejection	Passed
20 concurrent transfers	Passed
Duplicate execution characterization	Passed
Concurrent insufficient-funds protection	Passed
The duplicate-execution test deserves particular attention.

It confirms a known limitation: submitting the same transfer twice executes it twice. It does not demonstrate that the implementation is idempotent.
18.2 Actual local latency measurements
I also ran a lightweight performance experiment against the Python reference's /hello endpoint.

Experiment configuration:
- 20 warm-up requests.
- 200 measured sequential requests.
- One local client.
- Localhost HTTP communication.
- In-memory processing.
- No external database.
Measured MiniSystem reference latency
Mean0.632 ms

P990.914 ms


0 ms0.25 ms0.5 ms0.75 ms1 msMeanP50P95P99













Observed sequential completion rate1,577.4 requests/s
Measured on the Python reference in this environment. Not a C# benchmark or maximum-capacity measurement.
The raw observations are preserved in evidence/hello-timings.csv within the package.
18.3 Interpretation
These measurements show that the reference server can receive and respond to local HTTP requests.

They do not establish:
- Maximum sustainable throughput.
- Production banking transaction capacity.
- Performance over a real customer network.
- SQL Server or PostgreSQL performance.
- Multi-instance scalability.
- C# or ASP.NET Core performance.
Furthermore, a sample of 200 requests provides limited evidence about extreme tail latency.
18.4 C# validation status
The environment did not have a .NET SDK installed. Therefore:
- C# source files were created.
- The ASP.NET Core project was configured.
- Shared HTTP test cases were written.
- C# compilation and execution remain unverified.
- The 12 successful tests and benchmark results apply only to the Python reference.
This distinction is important throughout our engineering program.
19. Best practices and limitations
19.1 Fundamental engineering principles
1. Understand the objective before choosing technology.
2. Define what is inside and outside the system.
3. Make component responsibilities explicit.
4. Understand how data and state change.
5. Define correctness conditions before optimizing performance.
6. Prefer simple architectures when they satisfy requirements.
7. Introduce complexity only to address demonstrated needs.
8. Consider failure behavior as part of normal design.
9. Measure before optimizing.
10. Document assumptions, trade-offs and architectural decisions.
19.2 Common beginner mistakes
Mistake	Better approach
Beginning with Kubernetes	Begin with the simplest working application
Choosing microservices automatically	Identify actual service boundaries
Adding caching immediately	Measure database or computation bottlenecks
Focusing only on throughput	Also measure latency, correctness and failures
Assuming every successful response is durable	Examine persistence and transaction guarantees
Retrying every failed request	Understand uncertain outcomes and idempotency
Using architecture diagrams without requirements	Derive architecture from system objectives
Treating benchmark estimates as measurements	Preserve actual experimental evidence
19.3 MiniSystem evolution
Our program will gradually transform this simple system into a more capable engineering platform.
Upcoming area	Expected advancement
Phase 01	Components, contracts, boundaries and architecture fundamentals
Phase 02	Performance measurements and mathematical models
Phase 03	Concurrent server and computing resources
Phase 04	Network architecture and diagnostics
Phase 06	Reliable and idempotent APIs
Phase 07	Durable storage and database correctness
Phase 10	Distributed state and consistency
Phase 11	Replication, sharding and consensus
Phase 12	Reliable messaging
Phase 15	Failure recovery and resilience
Phase 20	Integrated core banking architecture
We will introduce technologies when their underlying engineering problems have been established.
20. Summary, references and next lesson
20.1 Engineering knowledge acquired
Concept	Key takeaway
System	Interacting components organized toward an objective
Boundary	Defines what belongs to the system under consideration
Interface	Contract for component interaction
Input and output	Information entering and leaving a system
State	Information retained across operations
State transition	Change caused by an operation
Invariant	Condition preserved across valid operations
Feedback loop	Outcomes influencing future behavior
Architecture	Fundamental structural decisions
Implementation	Concrete realization of a design
Bottleneck	Constraint limiting system-wide performance
Monolith	Single deployable application
Distributed system	Independently operating components communicating across boundaries
20.2 Key formulas
Concept	Formula
Stateless system	\(y=f(x)\)
Stateful system output	\(y_t=f(x_t,s_t)\)
State transition	\(s_{t+1}=g(x_t,s_t)\)
Internal transfer conservation	\(A+B=A'+B'\)
Average throughput	\(X=N/T\)
Little's Law	\(L=\lambda W\)
Bandwidth demand	\(RPS\times bytes/request\times8\)
20.3 Reference books
The following books from our reference library are especially relevant to today's lesson.


Fundamentals of Software Architecture

Mark Richards and Neal Ford
Architecture thinking, characteristics, architectural decisions and trade-offs.



Software Architecture in Practice

Len Bass, Paul Clements and Rick Kazman
Architectural structures, reasoning about quality attributes and architecture evaluation.



A Philosophy of Software Design

John Ousterhout
Complexity management, abstraction, modularity and information hiding.



Designing Data-Intensive Applications

Martin Kleppmann and Chris Riccomini, depending on edition
Reliability, scalability, maintainability and data-intensive system foundations.

Reference reading is thematic; exact chapter numbers depend on your editions.
Official and supplementary resources
- Microsoft — Azure Architecture Styles
- Microsoft — Microservices Architecture
- Microsoft — ASP.NET Core Kestrel
- C4 Architecture Model
- System Design Primer
- System Design Reference Index
20.4 Learning progress
System Design Engineering progress
Lesson 001 delivered

1 / 330

Phase 01 — System Design & Engineering Fundamentals001 — Systems and System Design

002 — Systems Thinking, Components, Interfaces and Boundaries

003 — Functional and Business Requirements

004 — Non-functional Requirements and Quality Attributes

005 — Client-Server and Request-Response

006 — State, Sessions and Persistence

007 — Correctness, Invariants and Contracts

008 — Abstraction, Encapsulation, Coupling and Cohesion

009 — HLD, LLD and Architecture Diagrams

010 — Engineering Trade-offs and Design Methodology

Milestone M01 — MiniSystem v0.1
In progress


20.5 Next lesson prompt
Lesson 002 — Systems Thinking, Components, Interfaces and Boundaries
In the next lesson, we will go deeper into component contracts, dependency graphs, system decomposition, coupling, emergent behavior, ownership boundaries and failure propagation. We will extend the actual MiniSystem implementation created in Lesson 001.
Start Lesson 002 — Systems Thinking, Components, Interfaces and Boundaries. Follow our System Design Engineering Master Roadmap and established 20-section learning standard. Teach me in full technical detail, including mathematical system models, component contracts, dependency graphs, system decomposition, emergent behavior, feedback loops, failure propagation, ownership boundaries, internal diagrams, C#/.NET implementations, enterprise banking scenarios and practical laboratories. Extend the actual MiniSystem implementation from Lesson 001, preserve existing functionality and run regression tests where supported. Distinguish actual execution from proposed behavior. No knowledge assessment.
 Copy next lesson prompt
Lesson 001 — Completed.

The most important principle to carry forward is that system design begins with understanding the problem, boundaries, state, interactions and correctness requirements — not with selecting technologies.
