# **Lesson 003 — Functional and Business Requirements**

PHASE 01 — SYSTEM DESIGN & ENGINEERING FUNDAMENTALS

# **From business objectives to precise, implementable system behavior**

Lesson

**003 / 330**

Difficulty

**Foundational → Engineering**

Prerequisite

Lesson 002 — Systems Thinking

Learning standard

20 sections

Implementation

C# / ASP.NET Core / Python

Engineering project

MiniSystem — M01

In Lesson 001, we learned what a system is. In Lesson 002, we learned how to organize a system into components, interfaces, contracts and ownership boundaries.

Today, we investigate a question that must be answered before designing any production system:

**What exactly must the system accomplish, for whom, under which conditions, and according to which business rules?**

This is requirements engineering — a fundamental competency for software engineers, solution architects, technical leads and staff engineers.

# **1. Lesson context and engineering motivation**

## **1.1 Why requirements precede architecture**

Suppose a bank asks you to design a payment system.

An inexperienced engineer might immediately propose Kubernetes, Kafka, Redis, microservices and a distributed database.

An experienced architect first investigates the business problem.

Does the system support internal transfers or interbank payments? Are transactions reversible? Can customers overdraw their accounts? What happens when a payment is submitted twice? Which system owns the authoritative balance? When is a payment considered complete?

Each answer can fundamentally change the architecture.

**Business objectives**

Why should the system exist?

**Stakeholder needs**

Who needs what from the system?

**Business capabilities**

What must the organization be able to do?

**System requirements**

What behavior must the system provide?

**Architecture**

How should responsibilities and mechanisms be organized?

**Implementation**

How is the behavior realized in software?

**Verification and validation**

Does the implementation satisfy the requirements and business needs?

Requirements engineering is not necessarily a one-time waterfall process. Requirements, architecture and implementation evolve through feedback and discovery. However, technology decisions should remain traceable to genuine needs.

## **1.2 The cost of misunderstanding requirements**

Consider the requirement:

> The banking system shall support money transfers.

This statement leaves many questions unanswered.

| Ambiguity                           | Potential consequence                   |
| ----------------------------------- | --------------------------------------- |
| Currency not specified              | Incorrect cross-currency transfers      |
| Atomicity not specified             | Debit without corresponding credit      |
| Duplicate behavior not specified    | Customer charged twice                  |
| Authorization not specified         | Unauthorized transfers                  |
| Amount representation not specified | Monetary rounding errors                |
| Completion not specified            | Customer sees misleading success        |
| Failure behavior not specified      | Unknown financial outcome               |
| Account eligibility not specified   | Transfers involving restricted accounts |

A technically sophisticated implementation can still be fundamentally wrong if it satisfies the wrong requirements.

## **1.3 Verification versus validation**

Verification asks whether we built the system according to its specification.

Validation asks whether the specified system actually satisfies stakeholder needs.

For example, an application might correctly implement a daily transfer limit of SGD 1,000, while the bank actually needs different limits for retail and corporate customers.

The implementation passes verification but fails business validation.

# **2. Prerequisites and learning objectives**

## **2.1 Knowledge carried forward**

We will use the system models, state transitions, component contracts, dependency graphs, information hiding and transaction boundaries introduced in Lessons 001 and 002.

Our existing MiniSystem contains an HTTP API, a `Bank` application component, an `IAccountStore` abstraction and an in-memory account store responsible for protecting balances.

## **2.2 Learning objectives**

| Domain                   | Technical knowledge                                     |
| ------------------------ | ------------------------------------------------------- |
| Business analysis        | Objectives, outcomes, capabilities and value streams    |
| Stakeholder engineering  | Stakeholder identification, interests and conflicts     |
| Requirements elicitation | Interviews, workshops, observation and discovery        |
| Requirements modeling    | Functional requirements, rules and constraints          |
| Behavioral modeling      | Use cases, user stories and acceptance criteria         |
| Formal methods           | Predicates, state transitions and invariants            |
| Decision modeling        | Decision tables, rule precedence and completeness       |
| Architecture             | Requirement allocation and component responsibility     |
| Governance               | Scope, baselines, change control and traceability       |
| Implementation           | Executable behavioral contracts                         |
| Testing                  | Requirements-based, boundary and property-based testing |

Our practical objective is to make MiniSystem's existing banking behavior explicit, traceable and independently verifiable.

# **3. Terminology and foundational concepts**

## **3.1 Requirements engineering vocabulary**

| Term                       | Definition                                            | Banking example                                |
| -------------------------- | ----------------------------------------------------- | ---------------------------------------------- |
| Business objective         | Desired organizational outcome                        | Reduce failed payments                         |
| Stakeholder need           | Outcome or capability required by an interested party | Customers need to transfer money               |
| Business capability        | What an organization is able to do                    | Process internal payments                      |
| Requirement                | Necessary capability, behavior or condition           | Reject transfers with insufficient funds       |
| Functional requirement     | Behavior the system must provide                      | Retrieve an account balance                    |
| Non-functional requirement | Required quality or operating condition               | p99 latency below 200 ms                       |
| Business rule              | Policy or constraint governing business behavior      | Transfer amounts must be positive              |
| Domain constraint          | Restriction inherent in the modeled domain            | Money has a currency                           |
| Acceptance criterion       | Observable condition for accepting behavior           | Both balances remain unchanged after rejection |
| Use case                   | Actor-system interaction toward a goal                | Transfer money                                 |
| User story                 | Concise expression of user need and value             | As a customer, I want to transfer funds        |
| Assumption                 | Proposition provisionally treated as true             | All current accounts use SGD                   |
| Dependency                 | External condition or capability relied upon          | Authoritative account storage                  |
| Specification              | Precise description of required behavior              | Transfer preconditions and postconditions      |

## **3.2 The requirements hierarchy**

\#chatgpt-mermaid-\_r_56v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_56v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_56v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_56v\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_56v\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_56v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_56v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_56v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_56v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_56v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56v\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_56v\_ p{margin:0;}#chatgpt-mermaid-\_r_56v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_56v\_ .label text,#chatgpt-mermaid-\_r_56v\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .node rect,#chatgpt-mermaid-\_r_56v\_ .node circle,#chatgpt-mermaid-\_r_56v\_ .node ellipse,#chatgpt-mermaid-\_r_56v\_ .node polygon,#chatgpt-mermaid-\_r_56v\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .rough-node .label text,#chatgpt-mermaid-\_r_56v\_ .node .label text,#chatgpt-mermaid-\_r_56v\_ .image-shape .label,#chatgpt-mermaid-\_r_56v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_56v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .rough-node .label,#chatgpt-mermaid-\_r_56v\_ .node .label,#chatgpt-mermaid-\_r_56v\_ .image-shape .label,#chatgpt-mermaid-\_r_56v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_56v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_56v\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56v\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56v\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_56v\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_56v\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56v\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_56v\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_56v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_56v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_56v\_ .icon-shape,#chatgpt-mermaid-\_r_56v\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_56v\_ .icon-shape p,#chatgpt-mermaid-\_r_56v\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_56v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_56v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_56v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_56v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_56v\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_56v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_56v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_56v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_56v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_56v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_56v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_56v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_56v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_56v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_56v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .node rect,#chatgpt-mermaid-\_r_56v\_ .node circle,#chatgpt-mermaid-\_r_56v\_ .node ellipse,#chatgpt-mermaid-\_r_56v\_ .node polygon,#chatgpt-mermaid-\_r_56v\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_56v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_56v\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_56v\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_56v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_56v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business objectiveStakeholder requirementsBusiness capabilitiesSystem requirementsFunctional requirementsQuality requirementsConstraintsComponent requirementsImplementationVerification tests

This hierarchy is a useful engineering model, not a mandatory classification standard for every organization.

## **3.3 Functional versus non-functional requirements**

Functional requirements describe what the system does.

Non-functional requirements describe how well it must operate or conditions under which it must operate.

| Functional requirement   | Related quality requirement                    |
| ------------------------ | ---------------------------------------------- |
| Retrieve account balance | Respond within a specified latency budget      |
| Transfer money           | Preserve correctness under concurrent requests |
| Generate bank statements | Complete within the reporting deadline         |
| Authenticate customers   | Resist specified security threats              |
| Store transactions       | Retain records according to applicable policy  |
| Search transactions      | Sustain a defined workload                     |

Correctness and security can involve both functional behavior and quality attributes. The classification is less important than ensuring the requirement is precise, allocated and verified.

We will study quality attributes comprehensively in Lesson 004.

# **4. Conceptual mental models**

## **4.1 Problem space versus solution space**

**Problem space**

Customers need to transfer money.

Balances must remain correct.

Failed transfers must not lose funds.

Needs, objectives and constraints.

**Solution space**

ASP.NET Core API

SQL database transaction

Synchronization mechanism

Technologies, architecture and mechanisms.

A requirement should generally avoid prescribing implementation unless the implementation itself is a legitimate constraint.

For example:

- Poor: The system shall use Redis to retrieve account balances.
- Better: The system shall retrieve the authoritative balance for a specified account.
- Separate quality requirement: Balance inquiries shall meet a specified latency objective under a defined workload.

Redis might eventually be selected, but the business requirement alone does not justify it.

## **4.2 Business objectives and measurable outcomes**

A business objective explains why an investment is worthwhile.

A useful objective includes a baseline, target, measurement method, timeframe and accountable owner.

Consider these hypothetical banking objectives:

| ID     | Objective                              | Baseline        | Target                   |
| ------ | -------------------------------------- | --------------- | ------------------------ |
| BO-001 | Reduce technical payment failures      | 2%              | 0.2%                     |
| BO-002 | Reduce manual reconciliation work      | 10 hours/day    | 2 hours/day              |
| BO-003 | Increase successful payment completion | 96%             | 99%                      |
| BO-004 | Prevent unexplained monetary imbalance | Not established | Zero detected violations |

These numbers are illustrative, not actual banking metrics or approved MiniSystem production targets.

## **4.3 Business capabilities**

A capability describes what the organization can do independently of a particular technology or workflow.

\#chatgpt-mermaid-\_r_57g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_57g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_57g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_57g\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_57g\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_57g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_57g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_57g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_57g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_57g\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_57g\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_57g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_57g\_ p{margin:0;}#chatgpt-mermaid-\_r_57g\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_57g\_ .label text,#chatgpt-mermaid-\_r_57g\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .node rect,#chatgpt-mermaid-\_r_57g\_ .node circle,#chatgpt-mermaid-\_r_57g\_ .node ellipse,#chatgpt-mermaid-\_r_57g\_ .node polygon,#chatgpt-mermaid-\_r_57g\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .rough-node .label text,#chatgpt-mermaid-\_r_57g\_ .node .label text,#chatgpt-mermaid-\_r_57g\_ .image-shape .label,#chatgpt-mermaid-\_r_57g\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_57g\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .rough-node .label,#chatgpt-mermaid-\_r_57g\_ .node .label,#chatgpt-mermaid-\_r_57g\_ .image-shape .label,#chatgpt-mermaid-\_r_57g\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_57g\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_57g\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_57g\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_57g\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_57g\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_57g\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_57g\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_57g\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_57g\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_57g\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_57g\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_57g\_ .icon-shape,#chatgpt-mermaid-\_r_57g\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_57g\_ .icon-shape p,#chatgpt-mermaid-\_r_57g\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_57g\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_57g\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_57g\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_57g\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_57g\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_57g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_57g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_57g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_57g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_57g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_57g\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_57g\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_57g\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_57g\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_57g\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .node rect,#chatgpt-mermaid-\_r_57g\_ .node circle,#chatgpt-mermaid-\_r_57g\_ .node ellipse,#chatgpt-mermaid-\_r_57g\_ .node polygon,#chatgpt-mermaid-\_r_57g\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_57g\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_57g\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_57g\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_57g\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_57g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Digital bankingCustomer managementAccount managementPayment managementFinancial accountingPayment initiationPayment validationPayment executionPayment trackingLedger postingReconciliation

A capability is not automatically a microservice, database table or application.

It provides a business-oriented way to understand the system's responsibilities.

## **4.4 Value streams**

A value stream describes the activities that collectively deliver value to a stakeholder.

For an internal transfer:

Customer initiates transfer

System validates eligibility

System verifies available funds

System executes financial operation

Customer receives outcome

Financial records are reconciled

The capability map describes what the bank can do. The value stream describes how those capabilities cooperate to deliver an outcome.

# **5. Mathematical foundations and formal specifications**

## **5.1 Requirements as predicates**

A requirement can be expressed as a predicate over system state, input and output.

Let:

\\[ S=\text{system state} \\]

\\[ U=\text{input space} \\]

\\[ Y=\text{output space} \\]

A system operation can be modeled as:

\\[ F:S\times U\rightarrow S\times Y \\]

A behavioral requirement is a predicate:

\\[ R(s,u,s',y) \\]

It evaluates whether a particular execution satisfies the specification.

An implementation satisfies the requirement when every relevant execution fulfills that predicate under the stated assumptions.

## **5.2 Formal transfer input**

Let a transfer request be:

\\[ u=(f,t,a) \\]

Where \\(f\\) is the source account, \\(t\\) is the destination account and \\(a\\) is the amount in integer minor currency units.

Let the balance mapping be:

\\[ B:AccountId\rightarrow\mathbb{Z}\_{\geq0} \\]

A valid request shape satisfies:

\\[ V(u)= NonBlank(f)\land NonBlank(t) \land f\neq t\land a>0 \\]

Account existence:

\\[ E(u)=f\in dom(B)\land t\in dom(B) \\]

Sufficient funds:

\\[ H(B,u)=B(f)\geq a \\]

The simplified transfer authorization predicate for our current educational model is:

\\[ Allowed(B,u)=V(u)\land E(u)\land H(B,u) \\]

Here, "allowed" concerns the modeled business rules, not security authorization. Authentication and customer permissions are not yet implemented.

## **5.3 Successful transfer postconditions**

For an allowed transfer:

\\[ B'(f)=B(f)-a \\]

\\[ B'(t)=B(t)+a \\]

For every unrelated account:

\\[ \forall i\notin\\{f,t\\}:B'(i)=B(i) \\]

The total balance must be preserved:

\\[ \sum_i B'(i)=\sum_i B(i) \\]

This is a conservation property for internal transfers in a single currency.

## **5.4 Rejection postcondition**

For a rejected business operation:

\\[ \neg Allowed(B,u)\Rightarrow B'=B \\]

This requirement is stronger than merely returning an error response.

The system must not mutate financial state when it rejects a transfer.

## **5.5 Safety and liveness**

Safety means that an undesirable event never occurs.

Liveness means that a desired event eventually occurs, under appropriate assumptions.

For MiniSystem:

\\[ \Box(B(i)\geq0) \\]

This temporal logic expression states that balances always remain non-negative.

A conceptual liveness requirement is:

\\[ \Box(AcceptedRequest\Rightarrow \Diamond TerminalOutcome) \\]

Every accepted request eventually reaches a terminal outcome, assuming the relevant execution and availability conditions.

A system that never processes any transfer may satisfy some safety properties while failing its functional and liveness requirements.

## **5.6 Requirements consistency and satisfiability**

Let the requirement set be:

\\[ \mathcal{R}=\\{R_1,R_2,\ldots,R_n\\} \\]

A valid behavior must satisfy:

\\[ R_1\land R_2\land\cdots\land R_n \\]

Consider two proposed requirements:

\\[ R_1:Approved(a)\Rightarrow a\leq1000 \\]

\\[ R_2:Approved(1500) \\]

They cannot both hold in the same context.

Requirements engineering must identify such conflicts before they become contradictory implementation logic.

# **6. Internal architecture and requirements engineering mechanisms**

## **6.1 Requirements engineering lifecycle**

Requirements engineering is a continuous discipline throughout the software development lifecycle.

\#chatgpt-mermaid-\_r_59d\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_59d\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_59d\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_59d\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_59d\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_59d\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_59d\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_59d\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_59d\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_59d\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_59d\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_59d\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_59d\_ p{margin:0;}#chatgpt-mermaid-\_r_59d\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_59d\_ .label text,#chatgpt-mermaid-\_r_59d\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .node rect,#chatgpt-mermaid-\_r_59d\_ .node circle,#chatgpt-mermaid-\_r_59d\_ .node ellipse,#chatgpt-mermaid-\_r_59d\_ .node polygon,#chatgpt-mermaid-\_r_59d\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .rough-node .label text,#chatgpt-mermaid-\_r_59d\_ .node .label text,#chatgpt-mermaid-\_r_59d\_ .image-shape .label,#chatgpt-mermaid-\_r_59d\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_59d\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .rough-node .label,#chatgpt-mermaid-\_r_59d\_ .node .label,#chatgpt-mermaid-\_r_59d\_ .image-shape .label,#chatgpt-mermaid-\_r_59d\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_59d\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_59d\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_59d\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_59d\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_59d\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_59d\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_59d\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_59d\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_59d\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_59d\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_59d\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_59d\_ .icon-shape,#chatgpt-mermaid-\_r_59d\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_59d\_ .icon-shape p,#chatgpt-mermaid-\_r_59d\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_59d\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_59d\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_59d\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_59d\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_59d\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_59d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_59d\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_59d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_59d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59d\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_59d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_59d\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_59d\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_59d\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_59d\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_59d\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .node rect,#chatgpt-mermaid-\_r_59d\_ .node circle,#chatgpt-mermaid-\_r_59d\_ .node ellipse,#chatgpt-mermaid-\_r_59d\_ .node polygon,#chatgpt-mermaid-\_r_59d\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_59d\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_59d\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_59d\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_59d\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_59d\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business problem discoveryRequirements elicitationAnalysis and modelingNegotiation and prioritizationRequirements specificationRequirements validationArchitecture andimplementationVerificationOperational feedback

| Activity      | Engineering purpose                         | Deliverable                 |
| ------------- | ------------------------------------------- | --------------------------- |
| Discovery     | Understand the business problem             | Problem statement           |
| Elicitation   | Discover stakeholder needs                  | Candidate requirements      |
| Analysis      | Resolve ambiguity and identify dependencies | Requirements models         |
| Negotiation   | Resolve conflicting expectations            | Agreed priorities           |
| Specification | Describe required behavior precisely        | Requirements specification  |
| Validation    | Confirm business suitability                | Stakeholder approval        |
| Verification  | Confirm implementation correctness          | Test evidence               |
| Management    | Control requirements evolution              | Baseline and change history |

Requirements are rarely complete at the beginning of a project. They become more precise through investigation, experimentation and feedback.

## **6.2 Stakeholder analysis**

A stakeholder is an individual, group or organization that affects or is affected by the system.

In enterprise banking, the customer is only one stakeholder.

| Stakeholder          | Primary interest          | Typical requirement                  |
| -------------------- | ------------------------- | ------------------------------------ |
| Retail customer      | Convenience               | Simple money transfers               |
| Corporate customer   | Business efficiency       | Bulk payment processing              |
| Product owner        | Business outcomes         | Higher payment completion            |
| Finance              | Accounting correctness    | Balanced financial postings          |
| Risk management      | Financial exposure        | Transaction limits                   |
| Compliance           | Regulatory obligations    | Auditable operations                 |
| Security             | Protection of assets      | Authorized transactions              |
| Operations           | Service continuity        | Recoverable processing               |
| Customer support     | Issue resolution          | Transaction status visibility        |
| Database engineering | Data integrity            | Controlled concurrent mutations      |
| Solution architect   | Architectural suitability | Traceable architecture decisions     |
| Executive management | Strategic value           | Sustainable cost and business growth |

Different stakeholders may have incompatible expectations.

For example, customers want frictionless payments, while risk management may require additional verification.

Requirements engineering must make these conflicts explicit.

## **6.3 Stakeholder power-interest matrix**

Illustrative stakeholder classification. Actual influence and interest depend on the organization and project.

This model helps determine communication and engagement strategies. It does not determine whose legal rights or safety requirements may be ignored.

## **6.4 Requirements elicitation techniques**

Elicitation means discovering requirements rather than simply receiving a list of requested features.

| Technique                | Best use                              | Limitation                                        |
| ------------------------ | ------------------------------------- | ------------------------------------------------- |
| Stakeholder interviews   | Discover individual needs             | Individual bias                                   |
| Workshops                | Resolve cross-team requirements       | Dominant participants                             |
| Observation              | Understand actual workflows           | Expensive and time-consuming                      |
| Document analysis        | Discover existing policies            | Documentation may be outdated                     |
| Existing system analysis | Identify current behavior             | Existing defects may be mistaken for requirements |
| Prototyping              | Clarify uncertain interactions        | Prototype may be mistaken for finished design     |
| Surveys                  | Gather broad stakeholder feedback     | Limited technical depth                           |
| Event storming           | Discover domain events and workflows  | Requires domain participation                     |
| Process mining           | Analyze recorded operational behavior | Cannot reveal every undocumented need             |
| Incident analysis        | Discover missing failure requirements | Focuses on historical failures                    |

A mature architect combines several techniques.

## **6.5 Example stakeholder interview**

Suppose the product owner says:

> Customers should be able to transfer money instantly.

The architect investigates the meaning of "instantly."

| Question                                    | Requirement discovered                      |
| ------------------------------------------- | ------------------------------------------- |
| Between which accounts?                     | Internal and external transfers may differ  |
| What currencies?                            | Currency compatibility rules                |
| What is the maximum amount?                 | Transaction limit policy                    |
| What does completion mean?                  | Financial posting versus request acceptance |
| Can transfers be cancelled?                 | Lifecycle and cancellation rules            |
| What if the account has insufficient funds? | Rejection behavior                          |
| What if the client times out?               | Unknown outcome handling                    |
| What if the same request arrives twice?     | Idempotency policy                          |
| What if the database is unavailable?        | Failure and recovery behavior               |

The initial sentence is not a sufficient implementation specification.

# **7. Detailed algorithms and behavioral modeling**

## **7.1 Functional requirement specification**

A functional requirement should identify the actor or trigger, required operation, applicable conditions, observable result and exceptional behavior.

A useful requirement structure is:

```plaintext
Requirement ID:
Title:
Business objective:
Source:
Actor:
Trigger:
Preconditions:
Required behavior:
Postconditions:
Alternative behavior:
Business rules:
Priority:
Verification method:
```

Not every requirement needs every field. The appropriate level of detail depends on complexity and risk.

## **7.2 MiniSystem functional requirements**

| ID     | Required behavior                                                          |
| ------ | -------------------------------------------------------------------------- |
| FR-001 | The system shall expose a basic hello endpoint.                            |
| FR-002 | The system shall retrieve the balance and currency of an existing account. |
| FR-003 | The system shall process internal transfers between eligible accounts.     |
| FR-004 | The system shall reject invalid transfer requests.                         |
| FR-005 | The system shall reject transfers involving nonexistent accounts.          |
| FR-006 | The system shall reject transfers exceeding available funds.               |
| FR-007 | The system shall return a receipt after a successful transfer.             |
| FR-008 | Rejected business operations shall leave account balances unchanged.       |

These describe the existing educational application rather than introducing unapproved new financial policies.

## **7.3 Business rules**

Business rules govern the conditions under which functional behavior is permitted.

| ID     | Business rule                                                                                                          |
| ------ | ---------------------------------------------------------------------------------------------------------------------- |
| BR-001 | Source and destination identifiers must be nonblank and distinct; the amount must be a positive signed 64-bit integer. |
| BR-002 | Both accounts must exist.                                                                                              |
| BR-003 | The source balance must be sufficient.                                                                                 |
| BR-004 | A successful transfer must debit and credit the exact same amount and return an SGD receipt.                           |
| BR-005 | Request validation precedes account existence checks, which precede funds checks.                                      |
| BR-006 | Internal transfers preserve total funds and non-negative balances; rejection preserves state.                          |
| BR-007 | Repeated requests currently execute independently.                                                                     |
| BR-008 | Account inquiries must not modify financial state.                                                                     |

BR-007 characterizes current behavior. It is a known limitation, not a recommended production banking policy.

## **7.4 Decision tables**

A decision table represents combinations of conditions and their corresponding outcomes.

For MiniSystem:

| Condition            | Rule 1           | Rule 2            | Rule 3             | Rule 4  |
| -------------------- | ---------------- | ----------------- | ------------------ | ------- |
| Request shape valid? | No               | Yes               | Yes                | Yes     |
| Both accounts exist? | —                | No                | Yes                | Yes     |
| Sufficient funds?    | —                | —                 | No                 | Yes     |
| HTTP status          | 400              | 404               | 409                | 200     |
| Financial mutation   | No               | No                | No                 | Yes     |
| Outcome              | Invalid transfer | Account not found | Insufficient funds | Success |

The dash indicates that the condition is irrelevant to the selected outcome.

A decision table is particularly valuable for payment eligibility, fraud policies, loan approval, pricing rules and regulatory workflows.

## **7.5 Interactive decision table laboratory**

### **MiniSystem transfer decision engine**

Change the input conditions to evaluate the business rules in precedence order.

Request shape is valid

Both accounts exist

Source has sufficient funds

Validate request shape

Passed

Check account existence

Passed

Check available funds

Passed

Execute atomic transfer

Passed

HTTP status

# **200**

Financial state

## **Updated**

Outcome: `{["invalid_transfer","account_not_found","insufficient_funds","success"][decision]}`

This is a conceptual rule evaluator, not a live connection to the MiniSystem server.

## **7.6 Decision table completeness**

With \\(n\\) independent Boolean conditions, the maximum number of combinations is:

\\[ N=2^n \\]

For three conditions:

\\[ N=2^3=8 \\]

For ten conditions:

\\[ N=2^{10}=1024 \\]

However, many combinations can be consolidated using irrelevant conditions.

Our three-condition decision table reduces eight combinations into four mutually exclusive rules.

A complete decision model should satisfy:

\\[ \forall x\in D,\ \exists r:Match(r,x) \\]

Every valid input in the decision domain must match a rule.

For mutually exclusive rules:

\\[ \forall x\in D,\  \sum\_{r\in R}\mathbf{1}\_{Match(r,x)}=1 \\]

Exactly one rule applies.

Alternatively, overlapping rules require explicit precedence or another deterministic conflict-resolution policy.

## **7.7 Rule evaluation algorithm**

```csharp
if (!ValidRequest(request))
    return InvalidTransfer;

if (!AccountsExist(request))
    return AccountNotFound;

if (!HasSufficientFunds(request))
    return InsufficientFunds;

return ExecuteTransfer(request);
```

The ordering is significant.

The existence check must occur before accessing account balances. The funds check and financial mutation must occur inside the same appropriate synchronization or transaction boundary.

Otherwise, concurrent operations could invalidate the decision between checking and executing.

This is the classic **time-of-check to time-of-use problem**, commonly abbreviated TOCTOU.

# **8. Internal diagrams, use cases and state machines**

## **8.1 Use case modeling**

A use case describes interactions between an actor and the system to accomplish a goal.

An actor represents a role external to the modeled system. It may be a person, organization or another system.

## **8.2 Detailed use case — UC-001 Transfer Money**

| Field                  | Specification                              |
| ---------------------- | ------------------------------------------ |
| Use case ID            | UC-001                                     |
| Name                   | Transfer money                             |
| Primary actor          | Customer or API client                     |
| Trigger                | Transfer request submitted                 |
| Goal                   | Move funds between two internal accounts   |
| Preconditions          | System initialized and available           |
| Input                  | Source, destination and amount             |
| Success outcome        | Both balances updated and receipt returned |
| Failure outcome        | Business rejection with unchanged balances |
| Related requirements   | FR-003 through FR-008                      |
| Related business rules | BR-001 through BR-006                      |

### **Main success scenario**

1. The client submits a transfer request.
2. The system validates the request shape.
3. The system verifies both accounts exist.
4. The system checks available funds.
5. The system atomically debits and credits the accounts.
6. The system returns a successful receipt.

### **Alternative flows**

| Flow | Condition                         | Required outcome                            |
| ---- | --------------------------------- | ------------------------------------------- |
| A1   | Invalid request shape             | Return invalid transfer                     |
| A2   | Missing account                   | Return account not found                    |
| A3   | Insufficient funds                | Return insufficient funds                   |
| A4   | Malformed JSON                    | Reject at transport boundary                |
| A5   | Unexpected infrastructure failure | Production handling remains to be specified |

An important distinction is that invalid business input and infrastructure failure are not the same category of outcome.

## **8.3 User stories**

A user story expresses a need from a stakeholder's perspective.

The common structure is:

```plaintext
As a [role],
I want [capability],
so that [business value].
```

For example:

> As a banking customer, I want to transfer money between my accounts so that I can manage my available funds.

A user story alone is usually insufficient for implementing a financial transaction.

It needs acceptance criteria, business rules, exceptional scenarios and relevant quality requirements.

## **8.4 Acceptance criteria using Given-When-Then**

Behavior-driven development frequently expresses scenarios using Given, When and Then.

```gherkin
Feature: Internal account transfers

  Scenario: Successful transfer
    Given account A001 has 100000 minor units
    And account A002 has 50000 minor units
    When the customer transfers 10000 minor units
    Then account A001 has 90000 minor units
    And account A002 has 60000 minor units
    And the system returns a successful receipt

  Scenario: Insufficient funds
    Given account A001 has 100000 minor units
    And account A002 has 50000 minor units
    When the customer transfers 100001 minor units
    Then the system rejects the transfer
    And account A001 still has 100000 minor units
    And account A002 still has 50000 minor units
```

These scenarios describe observable behavior independently of the storage mechanism.

The supplied implementation uses Python `unittest` rather than a Gherkin execution framework.

## **8.5 INVEST criteria for user stories**

| Letter | Principle   | Meaning                                         |
| ------ | ----------- | ----------------------------------------------- |
| I      | Independent | Minimize unnecessary dependencies               |
| N      | Negotiable  | Allow discussion and refinement                 |
| V      | Valuable    | Deliver meaningful stakeholder value            |
| E      | Estimable   | Provide sufficient understanding for estimation |
| S      | Small       | Fit within a manageable delivery increment      |
| T      | Testable    | Have observable acceptance conditions           |

INVEST is a practical heuristic, not a formal proof that a story is well specified.

## **8.6 State machine fundamentals**

A finite state machine can be represented as:

\\[ M=(Q,\Sigma,\delta,q_0,F) \\]

Where:

| Symbol       | Meaning                      |
| ------------ | ---------------------------- |
| \\(Q\\)      | Set of states                |
| \\(\Sigma\\) | Set of input events          |
| \\(\delta\\) | Transition function          |
| \\(q_0\\)    | Initial state                |
| \\(F\\)      | Terminal or accepting states |

A transfer-processing operation can be modeled as follows:

\#chatgpt-mermaid-\_r_5ak\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5ak\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ak\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5ak\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ak\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5ak\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5ak\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5ak\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5ak\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5ak\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5ak\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5ak\_ p{margin:0;}#chatgpt-mermaid-\_r_5ak\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5ak\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5ak\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5ak\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_5ak\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_5ak\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_5ak\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_5ak\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ak\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5ak\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_5ak\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_5ak\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5ak\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ak\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5ak\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_5ak\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5ak\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5ak\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5ak\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5ak\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5ak\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5ak\_ .cluster-label,#chatgpt-mermaid-\_r_5ak\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5ak\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ak\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5ak\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5ak\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_5ak\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_5ak\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_5ak\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_5ak\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5ak\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5ak\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5ak\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5ak\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5ak\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5ak\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ReceivedValidatingRejectedCheckingAccountsCheckingFundsExecutingSucceededInvalid requestValid requestMissing accountAccounts existInsufficient fundsSufficient fundsAtomic update

This is a conceptual state machine for normal business processing. The current MiniSystem does not persist transfer lifecycle states.

## **8.7 Production payment state machine**

A production payment system may require substantially more states.

\#chatgpt-mermaid-\_r_5al\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5al\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5al\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5al\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5al\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5al\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5al\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5al\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5al\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5al\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5al\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5al\_ p{margin:0;}#chatgpt-mermaid-\_r_5al\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5al\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5al\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5al\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_5al\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_5al\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_5al\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_5al\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5al\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_5al\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_5al\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_5al\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5al\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5al\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5al\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_5al\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5al\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_5al\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5al\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5al\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5al\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5al\_ .cluster-label,#chatgpt-mermaid-\_r_5al\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5al\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5al\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5al\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_5al\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5al\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_5al\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_5al\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5al\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_5al\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5al\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_5al\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_5al\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_5al\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_5al\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_5al\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5al\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5al\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5al\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5al\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5al\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5al\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}InitiatedPendingValidationRejectedPendingApprovalAuthorizedProcessingCompletedFailedOutcomeUnknownReconcilingReversalPendingReversed

A production payment reversal should normally be represented as a new compensating financial operation rather than deleting historical ledger entries.

This extended state machine is proposed architecture, not functionality implemented in Lesson 003.

## **8.8 Sequence diagram**

AccountStoreTransferRequirementsBankAPIAccountStoreTransferRequirementsBankAPI#chatgpt-mermaid-\_r_5am\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5am\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5am\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5am\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5am\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5am\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5am\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5am\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5am\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5am\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5am\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5am\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5am\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5am\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5am\_ p{margin:0;}#chatgpt-mermaid-\_r_5am\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_5am\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5am\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5am\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5am\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5am\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5am\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5am\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5am\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5am\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5am\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5am\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_5am\_ .labelText,#chatgpt-mermaid-\_r_5am\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5am\_ .loopText,#chatgpt-mermaid-\_r_5am\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5am\_ .sectionTitle,#chatgpt-mermaid-\_r_5am\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5am\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_5am\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5am\_ .noteText,#chatgpt-mermaid-\_r_5am\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5am\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5am\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5am\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5am\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5am\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5am\_ .actor-man circle,#chatgpt-mermaid-\_r_5am\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_5am\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5am\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5am\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5am\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5am\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5am\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5am\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5am\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Lock protects existence check,funds check and both updatesalt[Invalid request][Valid request]CustomerSubmit transferTransfer(request)IsValid(request)Validation resultinvalid_transferHTTP 400Move(request)IsValid(request)Validation resultTransfer resultTransfer resultMapped responseCustomer

This diagram connects business requirements to the actual component architecture introduced in Lesson 002.

# **9. Worked calculations and engineering examples**

## **9.1 Monetary representation**

Financial values should not ordinarily be represented using binary floating-point arithmetic when exact decimal monetary behavior is required.

For example, in common IEEE 754 binary floating-point implementations:

```python
>>> 0.1 + 0.2
0.30000000000000004
```

MiniSystem represents SGD amounts in integer minor units.

\\[ Amount\_{minor}=Amount\_{major}\times100 \\]

| SGD amount | Minor units |
| ---------- | ----------- |
| 0.01       | 1           |
| 1.00       | 100         |
| 10.50      | 1,050       |
| 100.00     | 10,000      |
| 1,000.00   | 100,000     |

Not every currency uses two decimal places. A production multicurrency system needs currency-specific precision and rounding rules.

## **9.2 Interactive executable transfer model**

### **Banking requirements simulator**

Account A001

# **SGD 1,000.00**

Account A002

# **SGD 500.00**

A001 to A002A002 to A001Self-transfer

Transfer amount (SGD)

Execute transferReset

Total funds

## **SGD 1,500.00**

A001A002

Conservation invariant: total remains SGD 1,500.00

Interactive educational model using local state. It does not execute the downloaded C# or Python application.

## **9.3 Boundary value analysis**

Suppose account A001 contains 100,000 minor units.

| Transfer amount           | Expected result | Reason                      |
| ------------------------- | --------------- | --------------------------- |
| -1                        | Reject          | Negative amount             |
| 0                         | Reject          | Non-positive amount         |
| 1                         | Success         | Minimum positive amount     |
| 99,999                    | Success         | Below available balance     |
| 100,000                   | Success         | Exactly available balance   |
| 100,001                   | Reject          | Exceeds available balance   |
| 9,223,372,036,854,775,808 | Reject          | Exceeds signed 64-bit range |

Each example assumes the original account state is independently restored.

Boundary values frequently reveal off-by-one defects.

For example:

```csharp
if (source <= amount)
    return InsufficientFunds;
```

This incorrectly rejects a transfer equal to the available balance.

The correct comparison for our current business rule is:

```csharp
if (source < amount)
    return InsufficientFunds;
```

## **9.4 Requirements traceability mathematics**

Let \\(R\\) be the set of requirements and \\(T\\) the set of tests.

Define a traceability relation:

\\[ M\subseteq R\times T \\]

An entry \\((r,t)\\) means test \\(t\\) verifies some aspect of requirement \\(r\\).

A simple requirement coverage metric is:

\\[ Coverage= \frac{|\\{r\in R:\exists t\in T,(r,t)\in M\\}|} {|R|}\times100\\% \\]

If eight requirements exist and six have associated tests:

\\[ Coverage=\frac{6}{8}\times100=75\\% \\]

However, 100% traceability coverage does not establish 100% behavioral correctness.

A single weak test may be associated with a requirement while leaving important conditions unverified.

# **10. Architectural alternatives and engineering trade-offs**

## **10.1 Requirements-driven architecture**

Different requirements lead to different architectural decisions.

| Requirement                    | Potential architecture                |
| ------------------------------ | ------------------------------------- |
| Local internal transfers       | Single transactional store            |
| Durable financial records      | Persistent transactional database     |
| Independent reporting          | Read models or analytical replicas    |
| Duplicate payment prevention   | Durable idempotency records           |
| Asynchronous settlement        | Messaging and workflow orchestration  |
| Real-time transaction tracking | Payment lifecycle state machine       |
| Multi-region availability      | Replication and failover architecture |
| Regulatory auditing            | Controlled append-only audit records  |
| High-volume analytics          | Streaming and lakehouse architecture  |

These are candidate solutions, not automatic technology selections.

## **10.2 Centralized versus distributed business rules**

**Duplicated rule definitions**

API validation

Bank validation

Store validation

Rules may diverge as implementations evolve.

**Shared pure rule**

Bank component

TransferRequirements

Account store

One rule definition, enforced at multiple boundaries.

In Lesson 003, we extract the pure request-shape validation rule into a shared function.

We do not move state-dependent financial checks outside the storage transaction boundary.

## **10.3 Hard-coded rules versus configurable rules**

| Approach                  | Advantages                      | Disadvantages                               |
| ------------------------- | ------------------------------- | ------------------------------------------- |
| Hard-coded rules          | Simple, compile-time visibility | Requires deployment to change               |
| Configuration-based rules | Operational flexibility         | Configuration errors and governance risks   |
| Decision tables           | Readable and auditable          | Complexity increases with rule interactions |
| Rules engine              | Dynamic evaluation              | Additional runtime and debugging complexity |
| Database constraints      | Strong integrity enforcement    | Limited business workflow expressiveness    |
| Workflow engine           | Explicit lifecycle management   | Infrastructure and operational overhead     |

A production bank may use several approaches simultaneously.

Fundamental invariants should not become casually editable configuration.

For example, a transaction limit may be configurable. Conservation of money should remain an enforced financial invariant.

## **10.4 Scope management**

Scope defines what the system is responsible for and what it is not responsible for.

### **In scope — MiniSystem Lesson 003**

Existing three HTTP endpoints

Account balance inquiry

Internal SGD transfers

Explicit business rules

Shared request validation

Behavioral contracts

Requirements traceability

Regression testing

### **Out of scope — future lessons**

External bank transfers

Foreign exchange

Customer authentication

Durable double-entry ledger

Payment idempotency

Distributed transactions

Fraud detection

Production regulatory compliance

Scope management prevents uncontrolled feature expansion and premature architectural complexity.

## **10.5 Requirements conflicts**

| Requirement A           | Requirement B                        | Potential resolution                            |
| ----------------------- | ------------------------------------ | ----------------------------------------------- |
| Instant payments        | Manual fraud approval                | Risk-based approval                             |
| Unlimited transfers     | Financial exposure limits            | Customer-specific policies                      |
| Immutable audit history | Personal data deletion               | Data separation and applicable retention policy |
| Maximum availability    | Strict consistency during partitions | Explicit operation-specific guarantees          |
| Low infrastructure cost | Very high throughput                 | Workload and capacity trade-offs                |
| Rapid releases          | Strict change governance             | Automated controls and risk-based approval      |

Some conflicts can be resolved through engineering. Others require business decisions, legal interpretation or explicit acceptance of trade-offs.

Architects should not silently invent business policies to resolve stakeholder disagreements.

## **10.6 MoSCoW prioritization**

| Priority             | Meaning                         | MiniSystem example              |
| -------------------- | ------------------------------- | ------------------------------- |
| Must have            | Essential to current delivery   | Correct atomic transfer         |
| Should have          | Important but not indispensable | Improved error documentation    |
| Could have           | Beneficial if capacity permits  | Additional diagnostic interface |
| Won't have this time | Explicitly deferred             | Multicurrency settlement        |

Prioritization applies within an agreed scope and delivery horizon.

A production safety or regulatory obligation cannot simply be treated as optional because implementation is inconvenient.

# **11. Performance, scalability and capacity modeling**

Functional requirements establish what operations exist. Their usage patterns determine much of the system's performance workload.

## **11.1 Workload derivation from functional requirements**

Suppose a hypothetical banking platform processes:

| Operation                   | Daily requests |
| --------------------------- | -------------- |
| Account inquiries           | 12,000,000     |
| Internal transfers          | 1,200,000      |
| Transaction history queries | 3,000,000      |
| Total                       | 16,200,000     |

Average request rate:

\\[ \lambda=\frac{16,200,000}{86,400} \\]

\\[ \lambda=187.5\text{ requests/s} \\]

With a hypothetical peak-to-average ratio of eight:

\\[ \lambda\_{peak}=187.5\times8 \\]

\\[ \lambda\_{peak}=1500\text{ requests/s} \\]

This is an initial capacity estimate, not a benchmark result.

## **11.2 Read-write workload amplification**

One business operation may generate multiple internal operations.

Suppose one transfer requires:

- Two account reads.
- Two balance updates.
- Two ledger postings.
- One audit record.

That is seven logical storage operations per successful transfer.

At 1,000 transfers/s:

\\[ D\_{storage}=1000\times7 \\]

\\[ D\_{storage}=7000\text{ logical operations/s} \\]

These logical operations do not necessarily correspond one-to-one with SQL statements, disk IOPS or database transactions.

Batching, indexing, caching, logging and transaction design affect physical resource consumption.

## **11.3 Interactive workload estimator**

### **Requirements-to-capacity estimator**

Daily active customers

**1,000,000**

Operations per customer/day

**10**

Peak-to-average multiplier

**8×**

Transfer workload

**10%**

Logical storage operations per transfer

**7**

Daily requests

# **10,000,000**

Average RPS

# **115.7**

Estimated peak RPS

# **925.9**

Peak transfer rate

# **92.6**

Transfer-related logical storage operations/s at peak

# **648.1**

Assumes the operation mix remains constant during peak periods. Excludes retries, background workloads and physical storage amplification.

## **11.4 Business objectives and engineering metrics**

A business objective should connect to measurable system behavior.

For example:

\\[ PaymentSuccessRate= \frac{SuccessfulPayments}{EligiblePaymentAttempts} \\]

The definition of an eligible attempt matters.

Should insufficient-funds rejections count as technical failures? Usually they should be distinguished from infrastructure failures.

| Outcome                              | Classification              |
| ------------------------------------ | --------------------------- |
| Successful transfer                  | Business success            |
| Insufficient funds                   | Expected business rejection |
| Invalid request                      | Validation rejection        |
| Database unavailable                 | Technical failure           |
| Client timeout after possible commit | Unknown outcome             |
| Duplicate debit                      | Correctness violation       |

A system could report excellent HTTP availability while producing financially incorrect outcomes.

This is why business-level metrics and technical metrics must be designed together.

# **12. Correctness, consistency and invariants**

## **12.1 Executable behavioral contracts**

An executable contract expresses a requirement in a form that software can evaluate.

A requirement may be represented as:

| Contract type        | Purpose                                                          |
| -------------------- | ---------------------------------------------------------------- |
| Preconditions        | Determine whether operation assumptions hold                     |
| Postconditions       | Verify operation outcomes                                        |
| Invariants           | Protect valid system state                                       |
| Frame conditions     | Restrict which state may change                                  |
| Assertions           | Detect violated implementation assumptions                       |
| Acceptance tests     | Verify observable stakeholder requirements                       |
| Property-based tests | Verify generalized behavioral properties across generated inputs |

In Lesson 003, we implement a pure validation predicate and add requirements-based executable tests.

## **12.2 Design by contract**

Consider a transfer operation.

Its contract includes:

**Preconditions for successful execution**

\\[ a>0\land f\neq t \\]

\\[ f,t\in dom(B) \\]

\\[ B(f)\geq a \\]

**Postconditions**

\\[ B'(f)=B(f)-a \\]

\\[ B'(t)=B(t)+a \\]

**Invariant**

\\[ \forall i:B(i)\geq0 \\]

**Frame condition**

\\[ \forall i\notin\\{f,t\\}:B'(i)=B(i) \\]

The public API may accept requests that fail these success preconditions and return defined rejection outcomes.

That differs from an internal function whose contract requires callers never to supply invalid inputs.

## **12.3 Formal proof of balance conservation**

Before transfer:

\\[ Total=B(f)+B(t)+C \\]

Where \\(C\\) represents all unrelated balances.

After transfer:

\\[ Total'=(B(f)-a)+(B(t)+a)+C \\]

Rearranging:

\\[ Total'=B(f)+B(t)+C \\]

Therefore:

\\[ Total'=Total \\]

The transfer preserves total funds.

## **12.4 Proof of non-negative balances**

Given:

\\[ B(f)\geq a \\]

Then:

\\[ B(f)-a\geq0 \\]

Also, given:

\\[ B(t)\geq0\land a>0 \\]

Then:

\\[ B(t)+a\geq0 \\]

Thus, both resulting balances remain non-negative.

This proof assumes exact arithmetic, valid initial state and an atomic transition. Finite integer overflow must also be considered in a real implementation.

## **12.5 Inductive invariant reasoning**

Let:

\\[ I(B)= \left(\sum_i B(i)=150000\right) \land \left(\forall i:B(i)\geq0\right) \\]

Base case:

\\[ B_0=(100000,50000) \\]

The invariant holds initially.

Inductive step:

Assume \\(I(B_k)\\) holds.

For a successful transfer, conservation and non-negativity are preserved.

For a rejected transfer:

\\[ B\_{k+1}=B_k \\]

Therefore, the invariant remains true.

Under the modeled assumptions:

\\[ \forall k\geq0:I(B_k) \\]

This is a mathematical argument about the specified transition system. It is not a formal machine-checked proof of the C# implementation.

## **12.6 Concurrent correctness**

Consider two concurrent requests attempting to transfer SGD 800 from an account containing SGD 1,000.

**Unsafe check-then-act**

T1 reads 1,000

T2 reads 1,000

T1 approves 800

T2 approves 800

Both execute

Invariant violation possible

**Protected transaction**

T1 acquires lock

T1 checks and transfers 800

T1 releases lock

T2 acquires lock

T2 sees 200 and rejects

Invariant preserved

The requirement is not merely to check available funds.

It is to check available funds and perform the corresponding state transition atomically relative to competing operations.

This is why our funds rule remains inside `InMemoryAccountStore.Move()`.

# **13. Failure scenarios, reliability and security**

## **13.1 Specify negative behavior**

Requirements specifications must describe what happens when operations cannot succeed.

| Failure condition     | Current behavior or required future behavior |
| --------------------- | -------------------------------------------- |
| Invalid amount        | Reject without mutation                      |
| Missing account       | Reject without mutation                      |
| Insufficient funds    | Reject without mutation                      |
| Malformed JSON        | Transport-level rejection                    |
| Concurrent transfers  | Preserve financial invariants                |
| Process crash         | Current volatile state is lost               |
| Duplicate submission  | Currently executes independently             |
| Unauthorized customer | Not implemented                              |
| Network timeout       | Outcome may be unknown to client             |
| Storage outage        | Production recovery contract not established |

A complete specification includes both successful and unsuccessful execution paths.

## **13.2 Unknown transaction outcomes**

Consider:

DatabaseBanking SystemClientDatabaseBanking SystemClient#chatgpt-mermaid-\_r_5e8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5e8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5e8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5e8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5e8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5e8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5e8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5e8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5e8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5e8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5e8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5e8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5e8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5e8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5e8\_ p{margin:0;}#chatgpt-mermaid-\_r_5e8\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_5e8\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5e8\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5e8\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_5e8\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5e8\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5e8\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5e8\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5e8\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5e8\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_5e8\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5e8\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_5e8\_ .labelText,#chatgpt-mermaid-\_r_5e8\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5e8\_ .loopText,#chatgpt-mermaid-\_r_5e8\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5e8\_ .sectionTitle,#chatgpt-mermaid-\_r_5e8\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_5e8\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_5e8\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5e8\_ .noteText,#chatgpt-mermaid-\_r_5e8\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_5e8\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5e8\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5e8\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_5e8\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_5e8\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_5e8\_ .actor-man circle,#chatgpt-mermaid-\_r_5e8\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_5e8\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5e8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5e8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5e8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5e8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5e8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5e8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5e8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client cannot determine outcomeDuplicate execution riskTransfer 100Execute transactionCommit successfulResponse lostRetry same transfer

A client timeout does not establish that the operation failed.

The transaction may already have committed.

A future requirement could state:

> Requests with the same idempotency key and equivalent payload shall not create more than one committed financial transfer within the defined key scope and retention period.

This requires further decisions about key ownership, payload comparison, retention, concurrent requests and recovery.

We will implement idempotency later in the roadmap.

## **13.3 Security requirements discovery**

Even a simple banking operation requires careful security analysis.

| Security requirement | Purpose                                       |
| -------------------- | --------------------------------------------- |
| Authentication       | Establish caller identity                     |
| Authorization        | Verify permission to access or transfer funds |
| Input validation     | Reject malformed requests                     |
| Auditability         | Establish accountability                      |
| Confidentiality      | Protect financial information                 |
| Integrity            | Prevent unauthorized modification             |
| Replay protection    | Limit unauthorized repeated operations        |
| Abuse prevention     | Protect system resources                      |

Our current application only implements basic input validation and process-local state protection.

It is not suitable for handling real customer funds.

## **13.4 Requirements risk assessment**

A simplified risk exposure model is:

\\[ RiskExposure=P(Failure)\times Impact(Failure) \\]

Suppose a hypothetical duplicate-payment defect has:

\\[ P=0.001 \\]

\\[ Impact=100000 \\]

Then:

\\[ ExpectedLoss=100 \\]

This is an illustrative expected-value calculation.

Actual banking risk assessments must account for correlated failures, tail losses, regulatory consequences, operational exposure and uncertainty. Expected financial loss alone is not sufficient to determine acceptable risk.

# **14. Technology comparison and implementation investigation**

## **14.1 Requirements modeling standards and techniques**

| Technique                           | Primary purpose                                |
| ----------------------------------- | ---------------------------------------------- |
| Software Requirements Specification | Structured requirements documentation          |
| UML use case diagram                | Actor-system interactions                      |
| UML state machine                   | Lifecycle and transition modeling              |
| BPMN                                | Business process modeling                      |
| DMN                                 | Business decision modeling                     |
| Gherkin                             | Behavior examples and acceptance scenarios     |
| OpenAPI                             | HTTP interface contracts                       |
| JSON Schema                         | Structured input validation                    |
| TLA+                                | Formal system behavior and temporal properties |
| Alloy                               | Relational specification and bounded analysis  |
| Property-based testing              | Generated behavioral verification              |

No single modeling language adequately represents every type of requirement.

## **14.2 Requirements specification versus API specification**

An OpenAPI specification can describe:

```yaml
type: object
required:
  - from
  - to
  - amountMinor
properties:
  from:
    type: string
    minLength: 1
  to:
    type: string
    minLength: 1
  amountMinor:
    type: integer
    format: int64
    minimum: 1
    maximum: 9223372036854775807
```

This describes some structural constraints.

It does not fully establish that:

- The account identifiers are nonblank after whitespace handling.
- Source and destination differ.
- Both accounts exist.
- The source has sufficient funds.
- The financial operation is atomic.

Those requirements need additional semantic validation and transactional enforcement.

## **14.3 Validation layers**

**Transport validation**

JSON parsing, request format and supported data types

**Structural validation**

Required identifiers and valid amount representation

**Semantic validation**

Distinct source and destination accounts

**State-dependent validation**

Account existence and sufficient funds

**Transactional enforcement**

Atomic mutation and invariant preservation

Validation should be placed where the necessary information and enforcement authority exist.

For example, an API gateway cannot reliably determine whether an account has sufficient funds without consulting the authoritative financial state.

## **14.4 Implementation technology comparison**

| Technology       | Requirements enforcement mechanism           |
| ---------------- | -------------------------------------------- |
| ASP.NET Core     | Model binding, validation, domain services   |
| FluentValidation | Composable validation rules                  |
| Python           | Predicates, typed models and assertions      |
| Pydantic         | Structural data validation                   |
| SQL Server       | Constraints, transactions, stored procedures |
| PostgreSQL       | Constraints, transactions and triggers       |
| Cucumber         | Executable Gherkin scenarios                 |
| xUnit            | C# behavioral and integration tests          |
| Hypothesis       | Python property-based testing                |
| FsCheck          | .NET property-based testing                  |
| Drools           | Business rule evaluation                     |

For this lesson, we intentionally use standard-library Python and straightforward C# rather than introducing additional dependencies.

# **15. Practical C#/.NET implementation — MiniSystem**

## **MiniSystem — Lesson 003**

Actual extended source code, requirements specification, behavioral tests, ADRs and execution evidence

Download minisystem-lesson003.zip

Existing tests

# **17/17**

New tests

# **8/8**

Total passed

# **25/25**

Actual Python execution. The .NET SDK is unavailable in this environment, so C# compilation and execution remain unverified.

## **15.1 Actual implementation changes**

I extracted the existing `minisystem-lesson002.zip` archive, ran its original tests and extended its actual source files.

The implementation changes are intentionally conservative:

| Change                                      | Status                   |
| ------------------------------------------- | ------------------------ |
| Preserve original HTTP endpoints            | Implemented              |
| Preserve account seed data                  | Implemented              |
| Preserve transfer error semantics           | Implemented              |
| Extract shared C# validation predicate      | Implemented              |
| Extract shared Python validation predicate  | Implemented and tested   |
| Retain storage synchronization              | Preserved                |
| Document explicit business requirements     | Implemented              |
| Add requirements-to-test traceability       | Implemented              |
| Add behavioral contract tests               | Implemented and executed |
| Add deterministic randomized testing        | Implemented and executed |
| Introduce new production financial policies | Deferred                 |

## **15.2 Updated project structure**

```plaintext
minisystem-lesson003/
├── README.md
├── src/
│   └── MiniSystem.Api/
│       ├── MiniSystem.Api.csproj
│       ├── Program.cs
│       ├── Bank.cs
│       └── TransferRequirements.cs       NEW
├── reference/
│   ├── server.py                        UPDATED
│   └── requirements.py                  NEW
├── tests/
│   ├── test_http.py
│   ├── test_components.py
│   ├── test_requirements.py             NEW
│   └── measure_hello.py
├── docs/
│   ├── ADR-0001.md
│   ├── ADR-0002.md
│   ├── ADR-0003.md                      NEW
│   └── REQUIREMENTS.md                  NEW
└── evidence/
    ├── Previous execution evidence
    ├── lesson003-baseline.txt           NEW
    └── lesson003-regression.txt         NEW
```

## **15.3 Updated component architecture**

\#chatgpt-mermaid-\_r_5fh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5fh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5fh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5fh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5fh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5fh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5fh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5fh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5fh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5fh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5fh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5fh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5fh\_ p{margin:0;}#chatgpt-mermaid-\_r_5fh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5fh\_ .label text,#chatgpt-mermaid-\_r_5fh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .node rect,#chatgpt-mermaid-\_r_5fh\_ .node circle,#chatgpt-mermaid-\_r_5fh\_ .node ellipse,#chatgpt-mermaid-\_r_5fh\_ .node polygon,#chatgpt-mermaid-\_r_5fh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .rough-node .label text,#chatgpt-mermaid-\_r_5fh\_ .node .label text,#chatgpt-mermaid-\_r_5fh\_ .image-shape .label,#chatgpt-mermaid-\_r_5fh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5fh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .rough-node .label,#chatgpt-mermaid-\_r_5fh\_ .node .label,#chatgpt-mermaid-\_r_5fh\_ .image-shape .label,#chatgpt-mermaid-\_r_5fh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5fh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5fh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5fh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5fh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5fh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5fh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5fh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5fh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5fh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5fh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5fh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5fh\_ .icon-shape,#chatgpt-mermaid-\_r_5fh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5fh\_ .icon-shape p,#chatgpt-mermaid-\_r_5fh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5fh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5fh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5fh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5fh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5fh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5fh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5fh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5fh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5fh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5fh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5fh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5fh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .node rect,#chatgpt-mermaid-\_r_5fh\_ .node circle,#chatgpt-mermaid-\_r_5fh\_ .node ellipse,#chatgpt-mermaid-\_r_5fh\_ .node polygon,#chatgpt-mermaid-\_r_5fh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5fh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5fh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5fh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5fh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5fh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP APIBankTransferRequirementsIAccountStoreInMemoryAccountStoreState-dependent businessrulesProtected account stateRequirements specificationBehavioral testsImplementsSpecifiesSpecifiesVerifiesVerifies

The shared requirements component contains a pure request-shape predicate.

It does not own balances, execute transfers or acquire locks.

## **15.4 C# — TransferRequirements.cs**

This is the actual new C# source file included in the archive.

```csharp
// BR-001: transfer request shape; no state access.
public static class TransferRequirements
{
    public static bool IsValid(TransferRequest request) =>
        !string.IsNullOrWhiteSpace(request.From) &&
        !string.IsNullOrWhiteSpace(request.To) &&
        request.From != request.To &&
        request.AmountMinor > 0;
}
```

The function is deterministic for a given request and does not modify system state.

Its signed 64-bit amount representation is inherited from the existing `TransferRequest` record.

## **15.5 Updated Bank component**

```csharp
public sealed class Bank(IAccountStore store)
{
    public Account? Read(string id) =>
        store.Read(id);

    public TransferResult Transfer(
        TransferRequest request)
    {
        if (!TransferRequirements.IsValid(request))
            return new(null, "invalid_transfer");

        return store.Move(request);
    }
}
```

The original duplicated expression has been replaced with the shared requirement predicate.

The application-level validation boundary remains intact.

## **15.6 Updated account store**

```csharp
public TransferResult Move(
    TransferRequest request)
{
    if (!TransferRequirements.IsValid(request))
        return new(null, "invalid_transfer");

    lock (gate)
    {
        if (!balances.TryGetValue(
                request.From!, out long source) ||
            !balances.TryGetValue(
                request.To!, out long destination))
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

        balances[request.From!] = nextSource;
        balances[request.To!] = nextDestination;

        return new(
            new Receipt(
                request.From!,
                request.To!,
                request.AmountMinor,
                "SGD"),
            null);
    }
}
```

The critical engineering decision is that only the pure request-shape rule was extracted.

The account existence check, funds check and state mutation remain protected by the original lock.

## **15.7 Python executable requirement predicate**

The new `reference/requirements.py` file contains:

```python
"""BR-001: transfer request shape; no state access."""

def valid_transfer(request):
    if not isinstance(request, dict):
        return False

    src, dst, amount = (
        request.get(k)
        for k in ("from", "to", "amountMinor")
    )

    return (
        isinstance(src, str)
        and bool(src.strip())
        and isinstance(dst, str)
        and bool(dst.strip())
        and src != dst
        and type(amount) is int
        and 0 < amount <= 2**63 - 1
    )
```

Why use:

```python
type(amount) is int
```

instead of:

```python
isinstance(amount, int)
```

Because Python's `bool` is a subclass of `int`.

```python
isinstance(True, int)  # True
```

A Boolean value should not be accepted as a monetary amount.

The explicit type comparison preserves the intended input contract.

## **15.8 Requirements traceability matrix**

The archive includes `docs/REQUIREMENTS.md`.

| Requirement                         | Responsible component | Executable verification                 |
| ----------------------------------- | --------------------- | --------------------------------------- |
| BR-001 — Valid request shape        | Bank and store        | `test_BR001_shape`                      |
| BR-002 — Account existence          | Store                 | `test_BR002_missing`                    |
| BR-003 — Sufficient funds           | Store                 | `test_BR003_insufficient`               |
| BR-004 — Exact transfer             | Store                 | `test_BR004_exact_balance`              |
| BR-005 — Rule precedence            | Bank and store        | `test_BR005_precedence`                 |
| BR-006 — Financial invariants       | Store                 | `test_BR006_random_sequences`           |
| BR-007 — Current duplicate behavior | Bank and store        | `test_BR007_duplicate_characterization` |
| BR-008 — Read-only inquiry          | Store                 | `test_BR008_read_only`                  |

These are internal project requirement identifiers, not external reference-source mappings.

## **15.9 Independent behavioral test oracle**

A test oracle determines whether an observed result is correct.

A poor test might calculate its expected outcome by calling the same production validation function that it is supposed to verify.

That could allow the implementation and test to share the same defect.

Our new tests independently specify expected status codes, error codes, balance changes and conservation properties.

```python
before = self.snapshot()

code, body = self.bank.transfer({
    "from": f,
    "to": t,
    "amountMinor": a
})

self.assertEqual(code, status)

if status != 200:
    self.assertEqual(self.snapshot(), before)

self.assertEqual(sum(self.snapshot()), 150000)
self.assertGreaterEqual(min(self.snapshot()), 0)
```

This excerpt illustrates how the behavioral contract is verified independently of the internal rule implementation.

# **16. Enterprise banking engineering scenario**

## **16.1 From business objectives to architecture**

Consider an enterprise bank modernizing its payment platform.

Its hypothetical strategic objective is to provide reliable digital payments while reducing operational risk and manual reconciliation.

\#chatgpt-mermaid-\_r_5hd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5hd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5hd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5hd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5hd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5hd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5hd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5hd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5hd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5hd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5hd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5hd\_ p{margin:0;}#chatgpt-mermaid-\_r_5hd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5hd\_ .label text,#chatgpt-mermaid-\_r_5hd\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .node rect,#chatgpt-mermaid-\_r_5hd\_ .node circle,#chatgpt-mermaid-\_r_5hd\_ .node ellipse,#chatgpt-mermaid-\_r_5hd\_ .node polygon,#chatgpt-mermaid-\_r_5hd\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .rough-node .label text,#chatgpt-mermaid-\_r_5hd\_ .node .label text,#chatgpt-mermaid-\_r_5hd\_ .image-shape .label,#chatgpt-mermaid-\_r_5hd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5hd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .rough-node .label,#chatgpt-mermaid-\_r_5hd\_ .node .label,#chatgpt-mermaid-\_r_5hd\_ .image-shape .label,#chatgpt-mermaid-\_r_5hd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5hd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5hd\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5hd\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5hd\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5hd\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5hd\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5hd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5hd\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5hd\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5hd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5hd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5hd\_ .icon-shape,#chatgpt-mermaid-\_r_5hd\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5hd\_ .icon-shape p,#chatgpt-mermaid-\_r_5hd\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5hd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5hd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5hd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5hd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5hd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5hd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5hd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5hd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5hd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5hd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5hd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5hd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .node rect,#chatgpt-mermaid-\_r_5hd\_ .node circle,#chatgpt-mermaid-\_r_5hd\_ .node ellipse,#chatgpt-mermaid-\_r_5hd\_ .node polygon,#chatgpt-mermaid-\_r_5hd\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5hd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5hd\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5hd\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5hd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5hd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business objective: Reliabledigital paymentsCapability: Payment initiationCapability: PaymentexecutionCapability: FinancialreconciliationValidate payment requestsAuthorize customerPrevent duplicate postingPreserve accountinginvariantsTrack settlement outcomesDetect discrepanciesPayment APIIdentity and authorizationIdempotency mechanismTransactional ledgerWorkflow state storeReconciliation pipeline

Each architectural component should have a reason to exist that can be traced to business capabilities and requirements.

## **16.2 Enterprise payment requirement catalog**

| Domain         | Example requirement                 |
| -------------- | ----------------------------------- |
| Customer       | Retrieve payment status             |
| Accounts       | Verify account eligibility          |
| Payments       | Initiate and track payment requests |
| Ledger         | Record balanced financial postings  |
| Risk           | Apply transaction risk policies     |
| Compliance     | Apply required compliance controls  |
| Settlement     | Track external settlement outcomes  |
| Reconciliation | Detect unmatched financial records  |
| Operations     | Recover interrupted workflows       |
| Security       | Enforce access permissions          |
| Reporting      | Produce required financial reports  |
| Governance     | Maintain traceable policy changes   |

These are illustrative enterprise requirements, not an approved regulatory specification.

## **16.3 Domain constraints**

A domain constraint differs from a technology limitation.

| Domain constraint                        | Engineering implication                     |
| ---------------------------------------- | ------------------------------------------- |
| Money has a currency                     | Currency must accompany monetary values     |
| Financial records require accountability | Preserve relevant transaction history       |
| Payments have lifecycle states           | Model valid state transitions               |
| Accounts have ownership and eligibility  | Enforce authorization and business policy   |
| Financial postings must balance          | Use explicit accounting invariants          |
| External settlement may be asynchronous  | Separate acceptance from completion         |
| A timeout does not prove failure         | Support unknown outcomes and reconciliation |

A database migration does not remove these constraints.

They originate from the business domain rather than the implementation technology.

## **16.4 Requirements change example**

Suppose the bank introduces a daily transfer limit.

A simplistic requirement is:

> Customers cannot transfer more than SGD 10,000 per day.

The architect must clarify:

| Question                                     | Architectural significance            |
| -------------------------------------------- | ------------------------------------- |
| Per account or per customer?                 | State ownership and aggregation key   |
| Calendar day or rolling 24 hours?            | Time-window algorithm                 |
| Which timezone?                              | Window boundary semantics             |
| Do pending transfers count?                  | Reservation and lifecycle behavior    |
| Do failed transfers count?                   | Counter update semantics              |
| Do reversals restore capacity?               | Compensation policy                   |
| Is the limit currency-specific?              | Currency conversion and rounding      |
| Can multiple channels transfer concurrently? | Atomic limit enforcement              |
| Can limits change during the day?            | Policy versioning and effective dates |

A seemingly simple requirement can introduce a new consistency-sensitive subsystem.

## **16.5 Proposed daily limit formalization**

Suppose stakeholders approve a per-customer calendar-day limit \\(L\\).

Let:

\\[ Used(c,d)= \sum\_{\substack{p.customer=c\\\p.day=d\\\p.status=Completed}} p.amount \\]

A simplified eligibility rule is:

\\[ Used(c,d)+a\leq L \\]

However, this is insufficient if multiple transfers execute concurrently.

A stronger design may need:

\\[ Used+Reserved+a\leq L \\]

Where `Reserved` represents capacity already allocated to in-flight operations.

The exact semantics depend on approved business policy.

This daily limit feature has deliberately not been added to MiniSystem Lesson 003.

# **17. Practical laboratories and controlled experiments**

These are engineering laboratories, not knowledge assessments.

## **Laboratory 01 — Inspect the actual requirements baseline**

Download and extract the new package.

```bash
unzip minisystem-lesson003.zip

cd minisystem-lesson003
```

Inspect:

```bash
cat docs/REQUIREMENTS.md

cat docs/ADR-0003.md
```

Observe the relationship between business rules, responsible components and verification tests.

## **Laboratory 02 — Run the Python reference**

```bash
python reference/server.py --port 5080
```

In a separate terminal:

```bash
curl http://127.0.0.1:5080/accounts/A001
```

Expected initial response:

```json
{
  "id": "A001",
  "currency": "SGD",
  "balanceMinor": 100000
}
```

Submit a valid transfer:

```bash
curl -i -X POST \
  http://127.0.0.1:5080/transfers \
  -H "Content-Type: application/json" \
  -d '{
    "from": "A001",
    "to": "A002",
    "amountMinor": 10000
  }'
```

Expected outcome:

```json
{
  "from": "A001",
  "to": "A002",
  "amountMinor": 10000,
  "currency": "SGD"
}
```

Expected new balances:

| Account | Before  | After   |
| ------- | ------- | ------- |
| A001    | 100,000 | 90,000  |
| A002    | 50,000  | 60,000  |
| Total   | 150,000 | 150,000 |

## **Laboratory 03 — Observe business rejection**

Submit a transfer exceeding the remaining source balance:

```bash
curl -i -X POST \
  http://127.0.0.1:5080/transfers \
  -H "Content-Type: application/json" \
  -d '{
    "from": "A001",
    "to": "A002",
    "amountMinor": 90001
  }'
```

Expected response:

```plaintext
HTTP 409
```

```json
{
  "error": "insufficient_funds"
}
```

Both balances should remain unchanged.

This verifies the rejection postcondition.

## **Laboratory 04 — Observe rule precedence**

Submit:

```bash
curl -i -X POST \
  http://127.0.0.1:5080/transfers \
  -H "Content-Type: application/json" \
  -d '{
    "from": "MISSING",
    "to": "MISSING",
    "amountMinor": 0
  }'
```

Several conditions are invalid simultaneously.

The expected outcome is:

```json
{
  "error": "invalid_transfer"
}
```

The system rejects the request shape before investigating account existence.

This behavior is explicitly documented as BR-005.

## **Laboratory 05 — Boundary and mutation testing**

In a disposable copy of the Python implementation, locate:

```python
if self.balances[src] < amount:
```

Temporarily change it to:

```python
if self.balances[src] <= amount:
```

Run:

```bash
python -m unittest discover \
  -s tests \
  -p test_requirements.py \
  -v
```

The exact-balance transfer test should fail because the modified implementation violates BR-004.

Restore the original comparison afterward.

This is a proposed local mutation experiment. I have not executed this mutation against the delivered archive.

## **Laboratory 06 — Deterministic randomized contract testing**

The archive includes a randomized transfer sequence using a fixed seed.

```python
rng = random.Random(303)
```

It generates 1,000 successive transfer attempts across the two accounts.

After each operation, the test verifies:

- Expected success or rejection.
- Exact resulting balances.
- Successful receipt contents.
- Unchanged balances after rejection.
- Total monetary conservation.
- Non-negative balances.

Run the requirements suite:

```bash
python -m unittest discover \
  -s tests \
  -p test_requirements.py \
  -v
```

This laboratory has been executed successfully as part of the actual regression suite.

## **Laboratory 07 — Build and run the C# implementation**

With the appropriate .NET SDK installed:

```bash
dotnet --info
```

```bash
dotnet build src/MiniSystem.Api
```

```bash
dotnet run --project src/MiniSystem.Api \
  --urls http://127.0.0.1:5080
```

Stop any Python server using the same port first.

The original HTTP regression tests can then be directed at the running C# application with fresh initial state:

```bash
MINISYSTEM_URL=http://127.0.0.1:5080 \
python -m unittest discover \
  -s tests \
  -p test_http.py \
  -v
```

The new Python component tests do not execute C# code.

# **18. Software testing, regression testing and result analysis**

## **18.1 Actual execution workflow**

The following steps were performed in the available execution environment:

\#chatgpt-mermaid-\_r_5l3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5l3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5l3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5l3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5l3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5l3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5l3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5l3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5l3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5l3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5l3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5l3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5l3\_ p{margin:0;}#chatgpt-mermaid-\_r_5l3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5l3\_ .label text,#chatgpt-mermaid-\_r_5l3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .node rect,#chatgpt-mermaid-\_r_5l3\_ .node circle,#chatgpt-mermaid-\_r_5l3\_ .node ellipse,#chatgpt-mermaid-\_r_5l3\_ .node polygon,#chatgpt-mermaid-\_r_5l3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .rough-node .label text,#chatgpt-mermaid-\_r_5l3\_ .node .label text,#chatgpt-mermaid-\_r_5l3\_ .image-shape .label,#chatgpt-mermaid-\_r_5l3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5l3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .rough-node .label,#chatgpt-mermaid-\_r_5l3\_ .node .label,#chatgpt-mermaid-\_r_5l3\_ .image-shape .label,#chatgpt-mermaid-\_r_5l3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5l3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5l3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5l3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5l3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5l3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5l3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5l3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5l3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5l3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5l3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5l3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5l3\_ .icon-shape,#chatgpt-mermaid-\_r_5l3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5l3\_ .icon-shape p,#chatgpt-mermaid-\_r_5l3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5l3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5l3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5l3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5l3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5l3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5l3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5l3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5l3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5l3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5l3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5l3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5l3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .node rect,#chatgpt-mermaid-\_r_5l3\_ .node circle,#chatgpt-mermaid-\_r_5l3\_ .node ellipse,#chatgpt-mermaid-\_r_5l3\_ .node polygon,#chatgpt-mermaid-\_r_5l3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5l3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5l3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5l3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5l3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5l3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Extract actual Lesson 002ZIPRun original 17 testsExtract shared requirementspredicatesAdd requirementsdocumentationAdd eight behavioral testsRun complete regressionsuitePreserve execution logsCreate Lesson 003 ZIPVerify ZIP integrity

## **18.2 Actual test results**

### **Lesson 003 — Regression execution results**

Tests executed

# **25**

Passed

# **25**

Failed

# **0**

Original HTTP regression tests

12/12

Lesson 002 component tests

5/5

Lesson 003 requirements tests

8/8

Actual Python unittest execution. All original and new test methods passed.

## **18.3 Before-and-after comparison**

| Metric                       | Lesson 002 baseline | Lesson 003     |
| ---------------------------- | ------------------- | -------------- |
| Original HTTP tests          | 12                  | 12             |
| Original component tests     | 5                   | 5              |
| New requirements tests       | 0                   | 8              |
| Total test methods           | 17                  | 25             |
| Passed                       | 17                  | 25             |
| Failed                       | 0                   | 0              |
| Actual suite runtime         | 0.620 s             | 0.623 s        |
| Randomized transfer sequence | Not present         | 1,000 attempts |

The number of test methods increased by:

\\[ \frac{25-17}{17}\times100 =47.06\\% \\]

This does not imply that code coverage or defect detection improved by exactly 47.06%.

Test count is only one measurement.

## **18.4 New test results**

| Test                             | Verified behavior                          | Result |
| -------------------------------- | ------------------------------------------ | ------ |
| BR001 shape                      | Invalid input types and boundary values    | Passed |
| BR002 missing                    | Missing account rejection                  | Passed |
| BR003 insufficient               | Insufficient funds rejection               | Passed |
| BR004 exact balance              | Transfer of entire available balance       | Passed |
| BR005 precedence                 | Deterministic rejection ordering           | Passed |
| BR006 random sequences           | Financial invariants across 1,000 attempts | Passed |
| BR007 duplicate characterization | Existing duplicate execution behavior      | Passed |
| BR008 read-only                  | Inquiry preserves financial state          | Passed |

The shape test also evaluates multiple invalid input combinations through subtests.

## **18.5 Actual randomized testing implementation**

```python
def test_BR006_random_sequences(self):
    rng = random.Random(303)

    for _ in range(1000):
        f, t = rng.choice([
            ("A001", "A002"),
            ("A002", "A001")
        ])

        a = rng.randint(1, 150001)

        funds = self.snapshot()[
            0 if f == "A001" else 1
        ]

        self.check_case(
            f,
            t,
            a,
            200 if a <= funds else 409,
            None if a <= funds
            else "insufficient_funds"
        )
```

The fixed seed provides reproducibility.

This is deterministic randomized property checking, not exhaustive verification and not a full property-based testing framework with automatic shrinking.

## **18.6 Actual execution logs**

Original Lesson 002 baseline:

```plaintext
----------------------------------------------------------------------
Ran 17 tests in 0.620s

OK
```

Extended Lesson 003 regression:

```plaintext
----------------------------------------------------------------------
Ran 25 tests in 0.623s

OK
```

Archive integrity verification:

```plaintext
No errors detected in compressed data of
/mnt/data/minisystem-lesson003.zip.
```

The execution logs are preserved inside the archive.

## **18.7 Verification limitations**

| Verification activity                   | Status                 |
| --------------------------------------- | ---------------------- |
| Original Lesson 002 archive inspected   | Verified               |
| Original regression suite executed      | Verified               |
| Actual Python implementation extended   | Verified               |
| Python requirements predicate exercised | Verified               |
| 1,000 randomized transfer attempts      | Verified               |
| Existing concurrency regression tests   | Passed                 |
| ZIP archive integrity                   | Verified               |
| C# source refactored                    | Completed              |
| C# compilation                          | Not executed           |
| C# runtime verification                 | Not executed           |
| C# and Python cross-runtime equivalence | Not established        |
| Formal machine-checked verification     | Not performed          |
| Code coverage measurement               | Not performed          |
| Production load testing                 | Not performed          |
| Mutation testing laboratory             | Proposed, not executed |

The small runtime difference between the two suites is not evidence of a performance improvement or regression.

There are also potential differences between C# and Python in JSON binding, numeric parsing and Unicode whitespace handling. We have not established complete equivalence between the two implementations.

# **19. Best practices, anti-patterns and limitations**

## **19.1 Characteristics of good requirements**

| Characteristic | Meaning                                      |
| -------------- | -------------------------------------------- |
| Necessary      | Addresses a genuine need                     |
| Correct        | Accurately represents the intended behavior  |
| Unambiguous    | Has a sufficiently precise interpretation    |
| Complete       | Includes relevant conditions and outcomes    |
| Consistent     | Does not contradict other requirements       |
| Feasible       | Can be implemented within constraints        |
| Verifiable     | Can be checked through evidence              |
| Traceable      | Connects to its source and verification      |
| Atomic         | Expresses a manageable individual obligation |
| Modifiable     | Can evolve without unnecessary confusion     |
| Prioritized    | Has an understood business importance        |

## **19.2 Common requirements anti-patterns**

| Anti-pattern                  | Poor requirement                       | Improved approach                                  |
| ----------------------------- | -------------------------------------- | -------------------------------------------------- |
| Ambiguity                     | Payments must be fast                  | Specify measurable latency conditions              |
| Technology-first design       | Use Kafka for payments                 | Define delivery and recovery needs first           |
| Missing failure behavior      | Process transfers                      | Define rejection and failure outcomes              |
| Unbounded scope               | Support every payment type             | Define supported payment categories                |
| Hidden assumptions            | Customers have enough money            | Explicitly define funds checks                     |
| Unverifiable requirement      | System must be user-friendly           | Define observable usability criteria               |
| Conflicting requirements      | Always available and always consistent | Specify behavior during failures                   |
| Duplicate requirements        | Same policy in multiple documents      | Establish authoritative definitions                |
| Premature implementation      | Build a separate service for each rule | Decompose according to engineering evidence        |
| Happy-path-only specification | Describe successful transfer           | Include invalid, concurrent and uncertain outcomes |

## **19.3 Requirements change control**

Requirements evolve. A controlled change process prevents unintended consequences.

\#chatgpt-mermaid-\_r_5md\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_5md\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5md\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_5md\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_5md\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_5md\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_5md\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_5md\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_5md\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_5md\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5md\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5md\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_5md\_ p{margin:0;}#chatgpt-mermaid-\_r_5md\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_5md\_ .label text,#chatgpt-mermaid-\_r_5md\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .node rect,#chatgpt-mermaid-\_r_5md\_ .node circle,#chatgpt-mermaid-\_r_5md\_ .node ellipse,#chatgpt-mermaid-\_r_5md\_ .node polygon,#chatgpt-mermaid-\_r_5md\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .rough-node .label text,#chatgpt-mermaid-\_r_5md\_ .node .label text,#chatgpt-mermaid-\_r_5md\_ .image-shape .label,#chatgpt-mermaid-\_r_5md\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_5md\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .rough-node .label,#chatgpt-mermaid-\_r_5md\_ .node .label,#chatgpt-mermaid-\_r_5md\_ .image-shape .label,#chatgpt-mermaid-\_r_5md\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_5md\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_5md\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5md\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5md\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_5md\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5md\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5md\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5md\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_5md\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_5md\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_5md\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_5md\_ .icon-shape,#chatgpt-mermaid-\_r_5md\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_5md\_ .icon-shape p,#chatgpt-mermaid-\_r_5md\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_5md\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_5md\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_5md\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_5md\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_5md\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_5md\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_5md\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_5md\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_5md\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5md\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_5md\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_5md\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5md\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_5md\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_5md\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_5md\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .node rect,#chatgpt-mermaid-\_r_5md\_ .node circle,#chatgpt-mermaid-\_r_5md\_ .node ellipse,#chatgpt-mermaid-\_r_5md\_ .node polygon,#chatgpt-mermaid-\_r_5md\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_5md\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_5md\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_5md\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_5md\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_5md\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Change requestIdentify affectedrequirementsAnalyze business andtechnical impactReview security and financialriskStakeholder decisionUpdate specificationUpdate architecture andimplementationUpdate verification testsRegression verificationRelease and operationalmonitoring

For a change to payment limits, the impact analysis might include customer experience, concurrent execution, audit history, reconciliation, existing pending transactions and deployment compatibility.

## **19.4 Architecture Decision Record — ADR-0003**

| Field                | Decision                                                       |
| -------------------- | -------------------------------------------------------------- |
| Title                | Explicit behavioral requirements                               |
| Status               | Accepted for educational project                               |
| Context              | Existing rules are partly implicit in implementation and tests |
| Decision             | Document rules and extract a shared pure validation predicate  |
| Preserved boundary   | State-dependent checks remain inside storage synchronization   |
| Positive consequence | More explicit contracts and reduced rule duplication           |
| Negative consequence | Additional documentation and test maintenance                  |
| Verification         | 25 passing Python test methods                                 |
| Deferred work        | C# runtime verification and production financial requirements  |

## **19.5 Engineering decisions made in this lesson**

I selected a behavior-preserving refactoring rather than introducing new business policies such as transfer limits, fees or customer eligibility rules.

This was intentional because those policies require stakeholder approval and would change existing application behavior.

The requirements baseline documents the current educational system. It is not an approved enterprise banking requirements specification.

# **20. Summary, further reading and next lesson**

## **20.1 Engineering knowledge acquired**

| Concept                  | Essential understanding                                     |
| ------------------------ | ----------------------------------------------------------- |
| Business objective       | Explains why the system is needed                           |
| Stakeholder              | Person or organization affected by the system               |
| Business capability      | What the organization can do                                |
| Value stream             | Activities delivering stakeholder value                     |
| Functional requirement   | Required system behavior                                    |
| Business rule            | Governing policy or constraint                              |
| Domain constraint        | Restriction originating from the business domain            |
| Use case                 | Actor-system interaction toward a goal                      |
| User story               | Concise stakeholder need                                    |
| Acceptance criterion     | Observable condition for acceptance                         |
| Decision table           | Systematic representation of conditional rules              |
| State machine            | Valid states and transitions                                |
| Preconditions            | Conditions required before an operation                     |
| Postconditions           | Conditions guaranteed after an operation                    |
| Invariants               | Properties preserved across valid transitions               |
| Traceability             | Relationship between requirements and engineering artifacts |
| Scope management         | Control over included and excluded responsibilities         |
| Requirements negotiation | Resolution of conflicting expectations                      |
| Executable contract      | Software-verifiable behavioral specification                |
| Regression testing       | Verification that existing behavior remains intact          |

## **20.2 Engineering formula handbook**

| Concept                        | Formula                                   |
| ------------------------------ | ----------------------------------------- |
| System operation               | \\(F:S\times U\rightarrow S\times Y\\)    |
| Behavioral requirement         | \\(R(s,u,s',y)\\)                         |
| Combined specification         | \\(\bigwedge\_{i=1}^{n}R_i\\)             |
| Boolean condition combinations | \\(2^n\\)                                 |
| State machine                  | \\(M=(Q,\Sigma,\delta,q_0,F)\\)           |
| Balance conservation           | \\(\sum_i B'(i)=\sum_i B(i)\\)            |
| Rejection contract             | \\(B'=B\\)                                |
| Requirements coverage          | \\(R\_{covered}/R\_{total}\times100\\%\\) |
| Average request rate           | \\(N\_{daily}/86400\\)                    |
| Peak request estimate          | \\(\lambda\_{avg}\times PeakFactor\\)     |
| Storage operation demand       | \\(\lambda\times OperationsPerRequest\\)  |
| Simplified risk exposure       | \\(Probability\times Impact\\)            |

## **20.3 Recommended reference books**

| Reference                             | Relevant topics                                          |
| ------------------------------------- | -------------------------------------------------------- |
| Software Requirements                 | Requirements elicitation, analysis and management        |
| Software Architecture in Practice     | Architecture requirements and quality attributes         |
| Fundamentals of Software Architecture | Architecture characteristics and trade-offs              |
| Domain-Driven Design                  | Domain models, business language and boundaries          |
| Learning Domain-Driven Design         | Business domains and strategic design                    |
| Designing Data-Intensive Applications | Correctness, consistency and data-system guarantees      |
| Specification by Example              | Executable specifications and collaborative requirements |
| User Stories Applied                  | User stories and acceptance criteria                     |
| A Philosophy of Software Design       | Complexity management and information hiding             |

Requirements-specific books in this table are supplementary lesson references where they are not already part of our master reference library.

## **20.4 Standards and further reading**

| Resource                                                                                                      | Purpose                              |
| ------------------------------------------------------------------------------------------------------------- | ------------------------------------ |
| ISO/IEC/IEEE 29148                                                                                            | Requirements engineering             |
| ISO/IEC/IEEE 15288                                                                                            | System lifecycle processes           |
| ISO/IEC 25010                                                                                                 | System and software quality models   |
| BABOK Guide                                                                                                   | Business analysis practices          |
| [OMG UML](https://www.omg.org/spec/UML/?utm_source=chatgpt.com)                                               | Structural and behavioral modeling   |
| [OMG BPMN](https://www.omg.org/spec/BPMN/?utm_source=chatgpt.com)                                             | Business process modeling            |
| [OMG DMN](https://www.omg.org/spec/DMN/?utm_source=chatgpt.com)                                               | Decision modeling                    |
| [Gherkin Reference](https://cucumber.io/docs/gherkin/reference/?utm_source=chatgpt.com)                       | Behavioral specification             |
| [OpenAPI Specification](https://spec.openapis.org/oas/latest.html?utm_source=chatgpt.com)                     | API contracts                        |
| [Microsoft Azure Architecture Center](https://learn.microsoft.com/azure/architecture/?utm_source=chatgpt.com) | Architecture guidance                |
| [TAM System Design Reference](https://brain.tamnd.com/programming/system-design/?utm_source=chatgpt.com)      | Supplementary system design concepts |

These are recommended further-reading resources. Their latest editions and individual sections have not been independently audited during this lesson.

## **20.5 Learning progress**

### **System Design Engineering Master Roadmap**

Lessons delivered

# **3**

Total lessons

# **330**

Overall progress

# **0.91%**

**Phase 01 — System Design & Engineering Fundamentals**

3 of 10 lessons delivered

**30%**

001 — Systems and System Design

002 — Systems Thinking, Components, Interfaces and Boundaries

003 — Functional and Business Requirements

004 — Non-functional Requirements and Quality Attributes

005 — Client-Server Architecture and Request-Response Models

006 — State, Statelessness, Sessions and Persistence

007 — Correctness, Invariants, Preconditions and Postconditions

008 — Abstraction, Encapsulation, Coupling and Cohesion

009 — High-Level Design, Low-Level Design and Architecture Diagrams

010 — Engineering Trade-offs, Constraints and System Design Methodology

Milestone M01 — MiniSystem foundations

In progress

## **20.6 MiniSystem implementation evolution**

### **Progressive engineering implementation**

- **Lesson 001 — Initial banking system**

  HTTP API, account balances, internal transfers and synchronization.

  12 passing reference tests
- **Lesson 002 — Component architecture**

  Storage abstraction, dependency injection, information hiding and state ownership.

  17 passing reference tests
- **Lesson 003 — Requirements engineering**

  Explicit requirements, shared validation, traceability, behavioral contracts and randomized verification.

  25 passing reference tests
- **Lesson 004 — Quality attributes**

  Measurable quality requirements, performance objectives, reliability scenarios and operational instrumentation.

07142128001002003

Cumulative Python reference test methods. C# verification remains outstanding.

## **20.7 Next lesson preview**

**Lesson 004 — Non-functional Requirements and Quality Attributes**

The next lesson is particularly important for becoming a solution architect and mastering large-scale system design.

We will investigate performance, scalability, availability, reliability, durability, consistency, security, maintainability, modifiability, operability, interoperability, portability, testability, accessibility, cost efficiency and sustainability.

We will also learn how to convert vague expectations such as "highly available," "fast" and "scalable" into measurable architectural requirements.

## **20.8 Next lesson prompt**

### **Start Lesson 004**

Start Lesson 004 — Non-functional Requirements and Quality Attributes.

Follow our System Design Engineering Master Roadmap and established 20-section learning standard.

Teach me in full technical detail, including functional versus non-functional requirements, ISO/IEC 25010, quality attribute scenarios, architecture characteristics, performance, latency, throughput, scalability, elasticity, availability, reliability, durability, consistency, resilience, recoverability, RPO, RTO, security, privacy, maintainability, modifiability, testability, operability, observability, interoperability, portability, accessibility, cost efficiency, quality attribute trade-offs, measurable requirements, SLI, SLO, SLA, architectural tactics, ATAM fundamentals, mathematical models, internal diagrams, C#/.NET implementations, enterprise banking scenarios and practical laboratories.

Extend the actual MiniSystem implementation from Lesson 003, introduce measurable quality requirements, basic instrumentation and controlled performance experiments, preserve existing functionality and run regression tests where supported.

Distinguish actual execution from proposed behavior and illustrative calculations.

No knowledge assessment.

&#x20;Copy next lesson prompt

**Lesson 003 — Completed.**

**MiniSystem Lesson 003 — Complete implementation**

C# source, Python reference, requirements specification, behavioral contracts, 25 passing tests and regression evidence.

Download minisystem-lesson003.zip

The most important engineering principle from this lesson is:

**A successful system design begins with a precise understanding of the required business behavior, not with a selection of technologies. Every significant architectural decision should be justified by a requirement, constraint, invariant or measurable engineering objective.**
