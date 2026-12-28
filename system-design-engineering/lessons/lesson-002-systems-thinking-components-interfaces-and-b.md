# **Lesson 002 — Systems Thinking, Components, Interfaces and Boundaries**

PHASE 01 — SYSTEM DESIGN & ENGINEERING FUNDAMENTALS

# **Understanding how complex systems are organized and behave**

Lesson

**002 / 330**

Difficulty

**Foundational**

Prerequisite

Lesson 001 — Systems and System Design

Implementation

C# / ASP.NET Core

Engineering project

MiniSystem — M01

Learning standard

20 sections

In Lesson 001, we established what a system is, how it processes inputs, maintains state and produces outputs. We implemented a simple banking application with account inquiries, internal transfers and concurrency protection.

In this lesson, we will move from understanding individual systems to understanding **the relationships between their components**.

This is the foundation of software architecture, distributed systems, domain-driven design, microservices, enterprise architecture and technical leadership.

# **1. Lesson context and engineering motivation**

## **1.1 Why systems thinking matters**

Imagine that you are responsible for an enterprise banking application experiencing slow payment processing.

Different engineering teams report different observations:

| Team           | Observation                         | Proposed solution             |
| -------------- | ----------------------------------- | ----------------------------- |
| Application    | Requests are slow                   | Add application servers       |
| Database       | Too many active connections         | Reduce connection concurrency |
| Infrastructure | CPU utilization is high             | Add CPU capacity              |
| Networking     | Requests are timing out             | Increase timeouts             |
| Business       | Customers submit duplicate payments | Improve the user interface    |
| Operations     | Retry traffic is increasing         | Disable automatic retries     |

Each team is looking at one part of the system.

However, the actual problem could be an interaction between all these parts.

\#chatgpt-mermaid-\_r_4li\_ :is(.node,.pele-node).warning :is(rect,circle,ellipse,polygon,path):where(:not(.label \*)) {fill:#fef6f1;stroke:#fdede4}#chatgpt-mermaid-\_r_4li\_ :is(.node,.pele-node).warning [fill="none"]\:where(:not(.label \*)) {fill:none}#chatgpt-mermaid-\_r_4li\_ :is(.node,.pele-node).warning [stroke="none"]\:where(:not(.label \*)) {stroke:none}#chatgpt-mermaid-\_r_4li\_ :is(.node,.pele-node).warning :where(text,.label,.nodeLabel) {fill:#87401d;color:#87401d}#chatgpt-mermaid-\_r_4li\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4li\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4li\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4li\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4li\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4li\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4li\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4li\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4li\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4li\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4li\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4li\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4li\_ p{margin:0;}#chatgpt-mermaid-\_r_4li\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4li\_ .label text,#chatgpt-mermaid-\_r_4li\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .node rect,#chatgpt-mermaid-\_r_4li\_ .node circle,#chatgpt-mermaid-\_r_4li\_ .node ellipse,#chatgpt-mermaid-\_r_4li\_ .node polygon,#chatgpt-mermaid-\_r_4li\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .rough-node .label text,#chatgpt-mermaid-\_r_4li\_ .node .label text,#chatgpt-mermaid-\_r_4li\_ .image-shape .label,#chatgpt-mermaid-\_r_4li\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4li\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .rough-node .label,#chatgpt-mermaid-\_r_4li\_ .node .label,#chatgpt-mermaid-\_r_4li\_ .image-shape .label,#chatgpt-mermaid-\_r_4li\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4li\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4li\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4li\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4li\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4li\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4li\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4li\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4li\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4li\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4li\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4li\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4li\_ .icon-shape,#chatgpt-mermaid-\_r_4li\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4li\_ .icon-shape p,#chatgpt-mermaid-\_r_4li\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4li\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4li\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4li\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4li\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4li\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4li\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4li\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4li\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4li\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4li\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4li\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4li\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4li\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .node rect,#chatgpt-mermaid-\_r_4li\_ .node circle,#chatgpt-mermaid-\_r_4li\_ .node ellipse,#chatgpt-mermaid-\_r_4li\_ .node polygon,#chatgpt-mermaid-\_r_4li\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4li\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4li\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4li\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4li\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4li\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Database contentionSlow transactionsApplication timeoutsClient retriesMore database transactionsPoor customer experience

Adding application servers could make the database contention worse. Increasing timeouts might retain resources for longer. Increasing retries might amplify the workload.

Systems thinking helps us investigate the entire causal structure instead of optimizing isolated components.

## **1.2 Reductionism versus systems thinking**

**Reductionism** studies a complex system by breaking it into smaller parts.

**Systems thinking** studies the parts, their relationships, their environment and their collective behavior.

Both approaches are necessary.

| Dimension          | Reductionism                      | Systems thinking                               |
| ------------------ | --------------------------------- | ---------------------------------------------- |
| Focus              | Individual components             | Relationships and collective behavior          |
| Question           | How does this component work?     | How do components influence one another?       |
| Database example   | How does a B-tree work?           | How does database latency affect API capacity? |
| Networking example | How does TCP retransmission work? | How does packet loss affect payment retries?   |
| Strength           | Deep technical understanding      | End-to-end engineering understanding           |
| Limitation         | Can overlook interactions         | Can overlook implementation details            |

A strong system design engineer combines both perspectives.

# **2. Prerequisites and learning objectives**

## **2.1 Knowledge carried forward**

We will build upon the following concepts from Lesson 001:

- System objectives, inputs, outputs and state.
- Client-server communication.
- State transitions and invariants.
- Monolithic architecture.
- Basic latency, throughput and concurrency.
- Banking transfer correctness.

## **2.2 Learning objectives**

This lesson covers:

| Domain                  | Knowledge                                                       |
| ----------------------- | --------------------------------------------------------------- |
| Systems theory          | Holism, hierarchy, emergence, feedback and causality            |
| Mathematical modeling   | State-space models, graphs, composition and dependency matrices |
| Architecture            | Components, connectors, interfaces and contracts                |
| Software design         | Decomposition, information hiding, coupling and cohesion        |
| Reliability             | Failure propagation, shared dependencies and isolation          |
| Enterprise architecture | Ownership, trust, transaction and deployment boundaries         |
| Implementation          | Dependency inversion and component extraction                   |
| Practical engineering   | Contract tests, fault injection and regression testing          |

Our implementation objective is to decompose the original MiniSystem `Bank` component without changing its existing external behavior.

# **3. Terminology and foundational concepts**

## **3.1 The vocabulary of system structure**

| Concept    | Definition                                          | Banking example                              |
| ---------- | --------------------------------------------------- | -------------------------------------------- |
| System     | Interacting elements organized toward an objective  | Digital banking platform                     |
| Subsystem  | A smaller system within a larger system             | Payment processing                           |
| Component  | A unit with defined responsibilities and interfaces | Transfer processor                           |
| Module     | A logical unit of code organization                 | Accounts namespace                           |
| Connector  | Mechanism through which components interact         | Function call or HTTP connection             |
| Interface  | Defined interaction surface                         | `IAccountStore`                              |
| Contract   | Behavioral guarantees and obligations               | A rejected transfer must not change balances |
| Dependency | Something a component relies upon                   | Transfer service relies on account storage   |
| Boundary   | Separation between responsibilities or environments | API-to-domain boundary                       |
| Ownership  | Accountability and authority over a responsibility  | Ledger team owns financial records           |
| Invariant  | Condition that must remain true                     | Conservation of money                        |
| Emergence  | Collective behavior resulting from interactions     | Retry storm                                  |

## **3.2 Components and connectors**

A component performs work. A connector enables interaction.

**Component A — Transfer service**

Coordinates a banking operation

Connector: method call

**Interface — IAccountStore**

Defines available operations and their contracts

Implementation relationship

**Component B — Account store**

Owns and protects account state

Connectors may take many forms.

| Connector           | Interaction mechanism         | Typical failure    |
| ------------------- | ----------------------------- | ------------------ |
| Function call       | In-process invocation         | Exception          |
| Shared memory       | Common memory location        | Race condition     |
| HTTP                | Network request-response      | Timeout            |
| gRPC                | Remote procedure call         | Connection failure |
| Message queue       | Asynchronous message delivery | Duplicate delivery |
| Database connection | Database protocol             | Transaction abort  |
| File                | Persistent data exchange      | Partial write      |

Choosing a connector changes the system's failure model, latency, consistency guarantees and operational complexity.

## **3.3 Interface versus implementation versus contract**

Consider:

```csharp
public interface IAccountReader
{
    Account? Read(string id);
}
```

The interface specifies the callable operation.

The implementation determines how the operation executes:

```csharp
public sealed class InMemoryAccountReader : IAccountReader
{
    // Implementation details
}
```

The contract defines its expected behavior:

- Return an account snapshot when the identifier exists.
- Return `null` when it does not exist.
- Do not modify the account balance.
- Do not expose mutable internal state.

An interface signature alone does not establish these guarantees.

Two implementations may have identical method signatures while exhibiting very different behavior.

# **4. Conceptual mental models**

## **4.1 Holism**

Holism considers the behavior of the whole system rather than assuming that it is simply the sum of its individual parts.

For example, three independently reliable services do not automatically produce an equally reliable end-to-end system.

Their interactions introduce additional dependencies, timing constraints and failure possibilities.

## **4.2 Hierarchical decomposition**

Systems are frequently organized into levels of abstraction.

Level 0

**Enterprise**

Banking organization and its business capabilities

Level 1

**System**

Digital banking platform

Level 2

**Subsystem**

Payment processing

Level 3

**Component**

Transfer application service

Level 4

**Module**

Transfer validation and account storage

Level 5

**Implementation**

Classes, functions, algorithms and data structures

The appropriate level depends on the engineering question.

A solution architect may primarily work at levels 0–3. A backend engineer may frequently work at levels 3–5. Neither should ignore the other levels.

## **4.3 Emergent behavior**

Emergent behavior arises from component interactions rather than from an isolated component.

Examples include:

| Individual behavior                            | Emergent system behavior |
| ---------------------------------------------- | ------------------------ |
| Clients retry failed requests                  | Retry storm              |
| Cache entries expire simultaneously            | Cache stampede           |
| Services acquire resources in different orders | Distributed deadlock     |
| Multiple applications share a database         | Resource contention      |
| Autoscalers independently adjust capacity      | Scaling oscillation      |
| Distributed nodes exchange information         | Eventual convergence     |

Emergence can be beneficial or harmful. A system may provide capabilities that no individual component possesses.

## **4.4 Local optimization versus global optimization**

Suppose an application team reduces API processing time by parallelizing every database request.

The application's local processing time may decrease while database concurrency increases.

Eventually:

- Database lock contention increases.
- Query latency increases.
- Application threads remain occupied longer.
- More requests time out.
- Overall throughput decreases.

The optimization succeeds locally but fails globally.

The engineering objective should therefore be defined at the appropriate system boundary: successful customer operations, financial correctness, end-to-end latency and sustainable resource consumption.

# **5. Mathematical foundations and formal system models**

## **5.1 Formal representation of a system**

We can represent a system as a mathematical structure:

\\[ \mathcal{S}=(C,E,X,U,Y,F,H) \\]

| Symbol  | Meaning                                 |
| ------- | --------------------------------------- |
| \\(C\\) | Set of components                       |
| \\(E\\) | Set of relationships between components |
| \\(X\\) | State space                             |
| \\(U\\) | Input space                             |
| \\(Y\\) | Output space                            |
| \\(F\\) | State transition function               |
| \\(H\\) | Output function                         |

For MiniSystem:

\\[ C=\\{API,Bank,AccountStore\\} \\]

\\[ E=\\{(API,Bank),(Bank,AccountStore)\\} \\]

The system is defined not only by its components but also by their relationships.

## **5.2 State-space representation**

Consider a system composed of \\(n\\) stateful components.

Its global state can be represented as:

\\[ x(t)= \begin{bmatrix} x_1(t)\\\ x_2(t)\\\ \vdots\\\ x_n(t) \end{bmatrix} \\]

The discrete-time system evolves according to:

\\[ x(t+1)=F(x(t),u(t)) \\]

\\[ y(t)=H(x(t),u(t)) \\]

For our banking system:

\\[ x(t)= \begin{bmatrix} B_A(t)\\\ B_B(t) \end{bmatrix} \\]

A transfer of amount \\(a\\) from A to B produces:

\\[ x(t+1)=x(t)+ \begin{bmatrix} -1\\\ 1 \end{bmatrix}a \\]

For example:

\\[ \begin{bmatrix} 1000\\\ 500 \end{bmatrix} + \begin{bmatrix} -1\\\ 1 \end{bmatrix}100 = \begin{bmatrix} 900\\\ 600 \end{bmatrix} \\]

The conservation invariant is:

\\[ \begin{bmatrix}1&1\end{bmatrix}x(t)=1500 \\]

Because:

\\[ \begin{bmatrix}1&1\end{bmatrix} \begin{bmatrix}-1\\\1\end{bmatrix}=0 \\]

Every valid internal transfer preserves the total balance.

This mathematical representation is an introduction to state-transition systems and conservation laws, which will become increasingly important when designing distributed financial systems.

## **5.3 Function composition**

Suppose we have three processing components:

\\[ f:A\rightarrow B \\]

\\[ g:B\rightarrow C \\]

\\[ h:C\rightarrow D \\]

Their composition is:

\\[ S(x)=h(g(f(x))) \\]

For pure functions, composition is relatively straightforward.

Stateful components are more difficult because they may introduce side effects, resource contention, exceptions, nondeterministic execution and timing dependencies.

## **5.4 Component contracts using Hoare logic**

A component operation can be described as:

\\[ \\{P\\}\ C\ \\{Q\\} \\]

Where:

- \\(P\\): precondition.
- \\(C\\): operation.
- \\(Q\\): postcondition.

For a successful transfer:

\\[ \\{A\geq a\land a>0\\} \\]

\\[ Transfer(A,B,a) \\]

\\[ \\{A'=A-a\land B'=B+a\\} \\]

A rejected transfer should satisfy:

\\[ A'=A\land B'=B \\]

This is a simplified specification. A complete specification also defines account existence, currency compatibility, termination, exceptional behavior and concurrency semantics.

## **5.5 Assume-guarantee reasoning**

A component contract can be represented as:

\\[ Contract=(Assumptions,Guarantees) \\]

For example:

| Component     | Assumption                                 | Guarantee                                        |
| ------------- | ------------------------------------------ | ------------------------------------------------ |
| API           | Request conforms to transport requirements | Correctly maps domain outcomes to HTTP responses |
| Bank          | Account store satisfies its contract       | Validates transfer requests before delegation    |
| Account store | Initialized with valid account state       | Preserves balance invariants                     |
| Client        | Server implements documented API           | Interprets returned outcomes correctly           |

This allows engineers to reason about a component without understanding every detail of the entire system.

However, composition is correct only when the assumptions and guarantees of interacting components are compatible.

# **6. Internal architecture and component mechanisms**

## **6.1 The internal structure of a component**

External caller

COMPONENT BOUNDARY

Public interface

Validation and contract enforcement

Private algorithms

Private state

Callers interact with the public interface rather than directly manipulating private implementation details.

A well-designed component has a clear purpose, a controlled interaction surface, defined behavior and ownership of its internal implementation.

## **6.2 Information hiding**

Information hiding means concealing design decisions that callers do not need to know.

Consider an unsafe account store:

```csharp
public class Bank
{
    public Dictionary<string, long> Balances = new();
}
```

Any caller can modify balances:

```csharp
bank.Balances["A001"] = -100000;
```

This bypasses validation, concurrency protection and business invariants.

A better design exposes controlled operations:

```csharp
public interface IAccountStore
{
    Account? Read(string id);

    TransferResult Move(TransferRequest request);
}
```

The caller does not know whether balances are stored in a dictionary, relational database or another persistence mechanism.

## **6.3 Encapsulation versus abstraction**

| Concept            | Meaning                                                          |
| ------------------ | ---------------------------------------------------------------- |
| Encapsulation      | Controls access to internal implementation and state             |
| Abstraction        | Presents the essential behavior while hiding unnecessary details |
| Information hiding | Conceals design decisions likely to change                       |
| Interface          | Defines the available interaction surface                        |
| Polymorphism       | Allows different implementations to satisfy a common abstraction |

These concepts are closely related but not interchangeable.

We will examine them in greater detail in Lesson 008.

## **6.4 Deep modules and shallow modules**

A deep module provides substantial functionality through a relatively simple interface.

**Shallow module**

Callers must understand many implementation details.

**Deep module**

Complex implementation behind a simpler contract.

This is an important principle from John Ousterhout's *A Philosophy of Software Design*.

A module is not automatically better because it contains fewer lines of code. Its value depends on how effectively it manages complexity.

# **7. Detailed algorithms and dependency graphs**

## **7.1 Graph representation of a system**

A system's dependencies can be represented as a directed graph:

\\[ G=(V,E) \\]

Where:

- \\(V\\) represents components.
- \\(E\\) represents directed dependencies.

If component A depends on component B:

\\[ (A,B)\in E \\]

Our convention is that arrows point from the dependent component toward its dependency.

\#chatgpt-mermaid-\_r_4ne\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ne\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ne\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ne\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4ne\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ne\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ne\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ne\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ne\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ne\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ne\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ne\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ne\_ p{margin:0;}#chatgpt-mermaid-\_r_4ne\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ne\_ .label text,#chatgpt-mermaid-\_r_4ne\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .node rect,#chatgpt-mermaid-\_r_4ne\_ .node circle,#chatgpt-mermaid-\_r_4ne\_ .node ellipse,#chatgpt-mermaid-\_r_4ne\_ .node polygon,#chatgpt-mermaid-\_r_4ne\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ne\_ .node .label text,#chatgpt-mermaid-\_r_4ne\_ .image-shape .label,#chatgpt-mermaid-\_r_4ne\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ne\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .rough-node .label,#chatgpt-mermaid-\_r_4ne\_ .node .label,#chatgpt-mermaid-\_r_4ne\_ .image-shape .label,#chatgpt-mermaid-\_r_4ne\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ne\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ne\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ne\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ne\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4ne\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ne\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ne\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ne\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4ne\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ne\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ne\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ne\_ .icon-shape,#chatgpt-mermaid-\_r_4ne\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ne\_ .icon-shape p,#chatgpt-mermaid-\_r_4ne\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4ne\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ne\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ne\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ne\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ne\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ne\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ne\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ne\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ne\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ne\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ne\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ne\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ne\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ne\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ne\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ne\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .node rect,#chatgpt-mermaid-\_r_4ne\_ .node circle,#chatgpt-mermaid-\_r_4ne\_ .node ellipse,#chatgpt-mermaid-\_r_4ne\_ .node polygon,#chatgpt-mermaid-\_r_4ne\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ne\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ne\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ne\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ne\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ne\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}APIBankAccount StoreAccount State

Graph theory provides useful tools for understanding architecture, dependency management and failure propagation.

## **7.2 Direct and transitive dependencies**

Given:

\\[ A\rightarrow B\rightarrow C \\]

A directly depends on B.

A transitively depends on C.

Even if the API never directly accesses the account dictionary, its ability to process a transfer depends on that dictionary.

This distinction is important for incident response and dependency inventory.

## **7.3 Adjacency matrix**

For the graph:

\\[ API\rightarrow Bank\rightarrow Store\rightarrow State \\]

The adjacency matrix is:

\\[ M= \begin{bmatrix} 0&1&0&0\\\ 0&0&1&0\\\ 0&0&0&1\\\ 0&0&0&0 \end{bmatrix} \\]

| From / To | API | Bank | Store | State |
| --------- | --- | ---- | ----- | ----- |
| API       | 0   | 1    | 0     | 0     |
| Bank      | 0   | 0    | 1     | 0     |
| Store     | 0   | 0    | 0     | 1     |
| State     | 0   | 0    | 0     | 0     |

Matrix powers reveal paths through the graph.

\\[ M^2= \begin{bmatrix} 0&0&1&0\\\ 0&0&0&1\\\ 0&0&0&0\\\ 0&0&0&0 \end{bmatrix} \\]

The entry in row API and column Store indicates a dependency path of length two.

For a finite graph with \\(n\\) vertices, reachability can be derived by checking positive entries in:

\\[ R=I+M+M^2+\cdots+M^{n-1} \\]

Here, we interpret positive entries as reachable rather than as Boolean values directly.

## **7.4 Fan-in and fan-out**

Fan-in measures incoming dependency edges.

Fan-out measures outgoing dependency edges.

High fan-in may indicate a widely reused component. It may also indicate a large blast radius if that component fails.

High fan-out may indicate substantial coordination responsibility or excessive dependency complexity.

Neither metric is inherently good or bad.

## **7.5 Cyclic dependencies**

A cycle occurs when a dependency path returns to its starting component.

\#chatgpt-mermaid-\_r_4nf\_ :is(.node,.pele-node).warning :is(rect,circle,ellipse,polygon,path):where(:not(.label \*)) {fill:#fef6f1;stroke:#fdede4}#chatgpt-mermaid-\_r_4nf\_ :is(.node,.pele-node).warning [fill="none"]\:where(:not(.label \*)) {fill:none}#chatgpt-mermaid-\_r_4nf\_ :is(.node,.pele-node).warning [stroke="none"]\:where(:not(.label \*)) {stroke:none}#chatgpt-mermaid-\_r_4nf\_ :is(.node,.pele-node).warning :where(text,.label,.nodeLabel) {fill:#87401d;color:#87401d}#chatgpt-mermaid-\_r_4nf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nf\_ p{margin:0;}#chatgpt-mermaid-\_r_4nf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4nf\_ .label text,#chatgpt-mermaid-\_r_4nf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .node rect,#chatgpt-mermaid-\_r_4nf\_ .node circle,#chatgpt-mermaid-\_r_4nf\_ .node ellipse,#chatgpt-mermaid-\_r_4nf\_ .node polygon,#chatgpt-mermaid-\_r_4nf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .rough-node .label text,#chatgpt-mermaid-\_r_4nf\_ .node .label text,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label,#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4nf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .rough-node .label,#chatgpt-mermaid-\_r_4nf\_ .node .label,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label,#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4nf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4nf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4nf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape,#chatgpt-mermaid-\_r_4nf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape p,#chatgpt-mermaid-\_r_4nf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4nf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4nf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4nf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4nf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4nf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4nf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .node rect,#chatgpt-mermaid-\_r_4nf\_ .node circle,#chatgpt-mermaid-\_r_4nf\_ .node ellipse,#chatgpt-mermaid-\_r_4nf\_ .node polygon,#chatgpt-mermaid-\_r_4nf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4nf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4nf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Account ServicePayment ServiceCustomer Service

Cyclic dependencies can complicate initialization, testing, deployment and reasoning about changes.

In distributed systems, cycles can also contribute to recursive requests, deadlocks and failure amplification.

A directed acyclic graph is called a **DAG**.

## **7.6 Cycle detection using depth-first search**

We can classify graph vertices into three states:

| State | Meaning                  |
| ----- | ------------------------ |
| WHITE | Not visited              |
| GRAY  | Currently being explored |
| BLACK | Fully explored           |

An edge to a GRAY vertex indicates a directed cycle.

```csharp
static bool HasCycle(
    Dictionary<string, string[]> graph)
{
    var state = new Dictionary<string, int>();

    bool Visit(string node)
    {
        if (state.TryGetValue(node, out int color))
            return color == 1;

        state[node] = 1;

        foreach (var next in graph.GetValueOrDefault(node)
                     ?? Array.Empty<string>())
        {
            if (Visit(next))
                return true;
        }

        state[node] = 2;
        return false;
    }

    return graph.Keys.Any(Visit);
}
```

Time complexity:

\\[ O(|V|+|E|) \\]

Space complexity:

\\[ O(|V|) \\]

The recursive implementation can exhaust the call stack for very deep graphs. An iterative traversal is preferable for sufficiently large dependency graphs.

This is an illustrative algorithm, not an additional tested feature of today's MiniSystem package.

## **7.7 Topological ordering**

A DAG permits a topological ordering.

With arrows representing dependencies:

```plaintext
API → Bank → Store
```

A dependency-first initialization order would be:

```plaintext
Store → Bank → API
```

This is the reverse of the conventional topological order for the specified edge direction.

Applications include build systems, infrastructure provisioning, dependency injection, batch processing pipelines and deployment orchestration.

# **8. Internal diagrams and architectural views**

## **8.1 MiniSystem before decomposition**

In Lesson 001, the `Bank` class handled multiple responsibilities.

\#chatgpt-mermaid-\_r_4nt\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nt\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nt\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nt\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nt\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nt\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nt\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nt\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nt\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nt\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nt\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nt\_ p{margin:0;}#chatgpt-mermaid-\_r_4nt\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4nt\_ .label text,#chatgpt-mermaid-\_r_4nt\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .node rect,#chatgpt-mermaid-\_r_4nt\_ .node circle,#chatgpt-mermaid-\_r_4nt\_ .node ellipse,#chatgpt-mermaid-\_r_4nt\_ .node polygon,#chatgpt-mermaid-\_r_4nt\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .rough-node .label text,#chatgpt-mermaid-\_r_4nt\_ .node .label text,#chatgpt-mermaid-\_r_4nt\_ .image-shape .label,#chatgpt-mermaid-\_r_4nt\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4nt\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .rough-node .label,#chatgpt-mermaid-\_r_4nt\_ .node .label,#chatgpt-mermaid-\_r_4nt\_ .image-shape .label,#chatgpt-mermaid-\_r_4nt\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4nt\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4nt\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nt\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nt\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4nt\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nt\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nt\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nt\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4nt\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4nt\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nt\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4nt\_ .icon-shape,#chatgpt-mermaid-\_r_4nt\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nt\_ .icon-shape p,#chatgpt-mermaid-\_r_4nt\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4nt\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4nt\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nt\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4nt\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4nt\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nt\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nt\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nt\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nt\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nt\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nt\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4nt\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4nt\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .node rect,#chatgpt-mermaid-\_r_4nt\_ .node circle,#chatgpt-mermaid-\_r_4nt\_ .node ellipse,#chatgpt-mermaid-\_r_4nt\_ .node polygon,#chatgpt-mermaid-\_r_4nt\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nt\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4nt\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4nt\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4nt\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nt\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Bank componentInput validationTransfer processingAccount dictionarySynchronization lockHTTP API

This was a reasonable starting point for a small application.

However, storage implementation, business-operation coordination and state ownership were combined within one class.

## **8.2 MiniSystem after decomposition**

\#chatgpt-mermaid-\_r_4nu\_ :is(.node,.pele-node).info :is(rect,circle,ellipse,polygon,path):where(:not(.label \*)) {fill:#f7faff;stroke:#f0f5ff}#chatgpt-mermaid-\_r_4nu\_ :is(.node,.pele-node).info [fill="none"]\:where(:not(.label \*)) {fill:none}#chatgpt-mermaid-\_r_4nu\_ :is(.node,.pele-node).info [stroke="none"]\:where(:not(.label \*)) {stroke:none}#chatgpt-mermaid-\_r_4nu\_ :is(.node,.pele-node).info :where(text,.label,.nodeLabel) {fill:#000000;color:#000000}#chatgpt-mermaid-\_r_4nu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nu\_ p{margin:0;}#chatgpt-mermaid-\_r_4nu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4nu\_ .label text,#chatgpt-mermaid-\_r_4nu\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .node rect,#chatgpt-mermaid-\_r_4nu\_ .node circle,#chatgpt-mermaid-\_r_4nu\_ .node ellipse,#chatgpt-mermaid-\_r_4nu\_ .node polygon,#chatgpt-mermaid-\_r_4nu\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .rough-node .label text,#chatgpt-mermaid-\_r_4nu\_ .node .label text,#chatgpt-mermaid-\_r_4nu\_ .image-shape .label,#chatgpt-mermaid-\_r_4nu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4nu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .rough-node .label,#chatgpt-mermaid-\_r_4nu\_ .node .label,#chatgpt-mermaid-\_r_4nu\_ .image-shape .label,#chatgpt-mermaid-\_r_4nu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4nu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4nu\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nu\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nu\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4nu\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nu\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nu\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4nu\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4nu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4nu\_ .icon-shape,#chatgpt-mermaid-\_r_4nu\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4nu\_ .icon-shape p,#chatgpt-mermaid-\_r_4nu\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4nu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4nu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4nu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4nu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4nu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4nu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4nu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .node rect,#chatgpt-mermaid-\_r_4nu\_ .node circle,#chatgpt-mermaid-\_r_4nu\_ .node ellipse,#chatgpt-mermaid-\_r_4nu\_ .node polygon,#chatgpt-mermaid-\_r_4nu\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4nu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4nu\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4nu\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4nu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}HTTP APIBank application componentIAccountStore contractInMemoryAccountStorePrivate account dictionaryPrivate synchronization lockImplements

The application remains a single deployable process.

We are changing the logical architecture, not introducing a distributed system.

## **8.3 Runtime view**

Account StoreBankAPI endpointHTTP clientAccount StoreBankAPI endpointHTTP client#chatgpt-mermaid-\_r_4nv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nv\_ p{margin:0;}#chatgpt-mermaid-\_r_4nv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4nv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4nv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4nv\_ .labelText,#chatgpt-mermaid-\_r_4nv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nv\_ .loopText,#chatgpt-mermaid-\_r_4nv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nv\_ .sectionTitle,#chatgpt-mermaid-\_r_4nv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4nv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nv\_ .noteText,#chatgpt-mermaid-\_r_4nv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4nv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4nv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4nv\_ .actor-man circle,#chatgpt-mermaid-\_r_4nv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4nv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}POST /transfersTransfer(request)Validate requestMove(request)Validate and acquire lockCheck accounts and fundsCalculate both balancesApply both updatesTransferResultTransferResultHTTP response

## **8.4 Architectural responsibilities**

| Component            | Owns                                           | Does not own           |
| -------------------- | ---------------------------------------------- | ---------------------- |
| API                  | HTTP contract and response mapping             | Account state          |
| Bank                 | Transfer use-case coordination                 | Storage implementation |
| IAccountStore        | Storage interaction contract                   | Runtime data           |
| InMemoryAccountStore | Account state and synchronization              | HTTP transport         |
| Client               | Request initiation and response interpretation | Authoritative balance  |

Notice that the interface does not itself own data or execute business operations. The implementing component fulfills its contract.

# **9. Worked calculations and engineering examples**

## **9.1 Complexity of component interactions**

Suppose a system contains \\(n\\) components.

If every component can directly depend on every other component, excluding itself, the maximum number of directed edges is:

\\[ E\_{\max}=n(n-1) \\]

For undirected connections:

\\[ E\_{\max}=\frac{n(n-1)}{2} \\]

| Components | Maximum directed dependencies | Simple chain dependencies |
| ---------- | ----------------------------- | ------------------------- |
| 5          | 20                            | 4                         |
| 10         | 90                            | 9                         |
| 20         | 380                           | 19                        |
| 50         | 2,450                         | 49                        |
| 100        | 9,900                         | 99                        |

### **Interactive component dependency model**

Number of components

**6**

Full meshChainHub

Undirected connections

# **15**

Average node degree

# **5.00**

A hub reduces connection count but concentrates dependency risk. A chain reduces connections but may increase path length. This visualization models undirected connectivity.

The objective is not to minimize edges at any cost. It is to create relationships that reflect genuine responsibilities and requirements.

## **9.2 Sequential component latency**

Suppose a payment operation executes four components sequentially.

| Component        | Processing latency |
| ---------------- | ------------------ |
| API gateway      | 5 ms               |
| Authentication   | 15 ms              |
| Transfer service | 10 ms              |
| Database         | 40 ms              |

Under simplified assumptions:

\\[ T=5+15+10+40=70\text{ ms} \\]

If there are three additional network interactions, each taking 2 ms:

\\[ T=70+3(2)=76\text{ ms} \\]

This excludes queuing and other overhead.

## **9.3 Parallel component latency**

Suppose two independent validations execute concurrently.

- Fraud validation: 40 ms.
- Account eligibility validation: 25 ms.
- Final transaction: 20 ms.

Sequential execution:

\\[ T_s=40+25+20=85\text{ ms} \\]

Ideal parallel execution:

\\[ T_p=\max(40,25)+20=60\text{ ms} \\]

### **Sequential versus parallel execution**

Illustrative timings assuming independent validations, sufficient resources and no additional parallelization overhead.

The critical path determines the minimum completion time under these assumptions.

## **9.4 Architecture instability metric**

Robert C. Martin's package instability metric uses:

\\[ I=\frac{C_e}{C_a+C_e} \\]

Where:

- \\(C_a\\): afferent coupling.
- \\(C_e\\): efferent coupling.
- \\(I\\): instability metric.

If \\(C_a=8\\) and \\(C_e=2\\):

\\[ I=\frac{2}{10}=0.2 \\]

If \\(C_a=2\\) and \\(C_e=8\\):

\\[ I=\frac{8}{10}=0.8 \\]

The first component has more incoming than outgoing dependencies.

The second relies more heavily on other components.

This metric concerns structural dependency characteristics, not runtime availability or measured reliability. It is undefined when both coupling counts are zero unless a convention is chosen.

# **10. Architectural alternatives and trade-offs**

## **10.1 System decomposition strategies**

There are several ways to divide a system.

| Strategy            | Decomposition basis              | Example                           |
| ------------------- | -------------------------------- | --------------------------------- |
| Functional          | Functions performed              | Validation, processing, reporting |
| Technical           | Technology responsibilities      | API, business logic, persistence  |
| Domain-oriented     | Business capabilities            | Accounts, payments, lending       |
| Data-oriented       | Data ownership and access        | Customer records, ledger records  |
| Workflow-oriented   | Business process stages          | Initiation, approval, settlement  |
| Organizational      | Team ownership                   | Payments team, lending team       |
| Deployment-oriented | Runtime and scaling requirements | Independently deployed services   |

These strategies can be combined.

## **10.2 Horizontal versus vertical decomposition**

**Horizontal decomposition**

Presentation

Application

Domain

Persistence

Organized by technical responsibility.

**Vertical decomposition**

Accounts

API

Logic

Data

Payments

API

Logic

Data

Loans

API

Logic

Data

Organized by business capability.

Horizontal decomposition simplifies separation of technical concerns.

Vertical decomposition can improve business ownership and independent evolution.

A modular monolith can combine vertical business modules with internal technical layers.

## **10.3 Coupling**

Coupling describes the degree and nature of dependency between components.

| Coupling type        | Example                                                |
| -------------------- | ------------------------------------------------------ |
| Data coupling        | Passing required values through a method               |
| Control coupling     | Passing flags that determine another module's behavior |
| Stamp coupling       | Passing an entire object when only one field is needed |
| Common coupling      | Sharing mutable global state                           |
| Content coupling     | Directly modifying another component's internals       |
| Temporal coupling    | Requiring operations to occur in a specific order      |
| Deployment coupling  | Requiring coordinated deployments                      |
| Semantic coupling    | Sharing assumptions about business meaning             |
| Operational coupling | Depending on the same runtime resources                |

Loose coupling does not mean eliminating all dependencies. It means controlling unnecessary dependencies and making necessary ones explicit.

## **10.4 Cohesion**

Cohesion describes how closely related the responsibilities within a component are.

| Cohesion type   | Description                                      |
| --------------- | ------------------------------------------------ |
| Coincidental    | Unrelated responsibilities grouped together      |
| Logical         | Similar categories of operations                 |
| Temporal        | Operations performed at the same time            |
| Procedural      | Operations following a particular sequence       |
| Communicational | Operations working on related data               |
| Sequential      | One operation's output becomes another's input   |
| Functional      | Responsibilities contribute to a focused purpose |

These are traditional cohesion classifications, not a universal numerical ranking for every architecture.

A component named `CommonUtilities` that handles authentication, email, currency conversion, SQL queries and logging probably lacks a focused responsibility.

## **10.5 Avoiding over-decomposition**

The opposite problem is creating too many small components.

```plaintext
TransferController
    → TransferCoordinator
        → TransferOrchestrator
            → TransferManager
                → TransferProcessor
                    → TransferExecutor
```

If each layer merely forwards the same call, the architecture gains indirection without meaningful separation.

Good decomposition should provide tangible benefits:

- Independent reasoning.
- Information hiding.
- Testability.
- Ownership clarity.
- Correctness enforcement.
- Controlled change propagation.

# **11. Performance, scalability and capacity modeling**

## **11.1 Component capacity and service demand**

Suppose each successful request visits three components.

| Component     | Sustainable capacity |
| ------------- | -------------------- |
| API           | 5,000 operations/s   |
| Bank service  | 2,000 operations/s   |
| Account store | 800 operations/s     |

If each request visits every component exactly once:

\\[ X\_{\max}\leq\min(5000,2000,800) \\]

\\[ X\_{\max}\leq800\text{ requests/s} \\]

If every request requires four operations from the account store:

\\[ X\_{\max}\leq\frac{800}{4}=200 \\]

The visit ratio matters.

A generalized capacity bound is:

\\[ X\_{\max}\leq\min_i\left(\frac{C_i}{V_i}\right) \\]

Where \\(C_i\\) is component capacity and \\(V_i\\) is average visits per completed system operation.

## **11.2 Dependency fan-out and tail latency**

Suppose an API simultaneously calls \\(n\\) independent downstream services and must wait for all of them.

If each service completes within 100 ms with probability 0.99:

\\[ P(T\_{\max}\leq100)=0.99^n \\]

### **Fan-out latency amplification**

Independent downstream requests, all required for completion.

Downstream calls

**10**

Each call completes within 100 ms

**99%**

All calls within 100 ms

# **90.44%**

At least one slow call

# **9.56%**

Correlation, shared infrastructure and application overhead can substantially change real results.

This explains why excellent individual service latency does not necessarily produce excellent end-to-end latency.

We will investigate this deeply in Lesson 018 and the research paper *The Tail at Scale*.

## **11.3 Boundary crossing costs**

An in-process method call and a remote network call have very different characteristics.

| Cost                  | In-process call   | Remote call                         |
| --------------------- | ----------------- | ----------------------------------- |
| Serialization         | Often unnecessary | Frequently required                 |
| Network transport     | None              | Required                            |
| Connection management | None              | Often required                      |
| Timeout handling      | Usually simpler   | Essential                           |
| Partial failure       | More limited      | Fundamental concern                 |
| Version compatibility | Often coordinated | Must be explicitly managed          |
| Observability         | Local stack trace | Distributed tracing may be required |

A logical component boundary does not need to become a network boundary.

This is one of the most important architectural principles in this lesson.

# **12. Correctness, consistency and invariants**

## **12.1 Correctness under decomposition**

A system may be correct before decomposition and incorrect afterward.

Consider the following storage interface:

```csharp
public interface IAccountStore
{
    long GetBalance(string id);

    void SetBalance(string id, long balance);
}
```

It appears flexible, but callers must implement their own read-modify-write coordination.

An unsafe transfer implementation might be:

```csharp
var source = store.GetBalance(from);
var destination = store.GetBalance(to);

store.SetBalance(from, source - amount);
store.SetBalance(to, destination + amount);
```

Problems include lost updates, partial transfers and unauthorized state modification.

## **12.2 Preserve the atomicity boundary**

**Unsafe boundary**

Debit A

Failure possible

Credit B

Two independently executed mutations.

**Controlled boundary**

One atomic operation

Debit A

Credit B

Other callers cannot observe intermediate state through the protected interface.

Our new storage interface exposes a complete conditional transfer:

```csharp
TransferResult Move(TransferRequest request);
```

The account store owns both updates and the synchronization mechanism.

For our in-memory implementation, atomicity means synchronized visibility to other callers using the same store and lock. It does not mean durable crash recovery.

## **12.3 Behavioral substitutability**

Suppose we replace:

```plaintext
InMemoryAccountStore
```

with:

```plaintext
SqlAccountStore
```

The new implementation must preserve the expected behavior of `IAccountStore`.

It must not merely compile successfully.

| Contract                         | In-memory implementation | SQL implementation             |
| -------------------------------- | ------------------------ | ------------------------------ |
| Account read                     | Dictionary lookup        | SQL query                      |
| Atomic transfer                  | Synchronization lock     | Database transaction           |
| Insufficient funds               | Conditional rejection    | Transactional condition        |
| Rejection leaves state unchanged | No mutation              | Rollback or no update          |
| Durability                       | None                     | Depends on database guarantees |

Durability is an additional quality of a possible SQL implementation, not a guarantee currently provided by the shared contract.

This introduces the Liskov substitution principle at an architectural level.

## **12.4 Frame conditions**

A frame condition specifies which parts of the state an operation may modify.

For a transfer between accounts A and B:

\\[ \forall i\notin\\{A,B\\}:Balance_i'=Balance_i \\]

A valid transfer must not modify unrelated accounts.

Frame conditions become essential when reasoning about large systems with many independently owned state variables.

# **13. Failure scenarios, reliability and security**

## **13.1 Failure propagation**

When a component fails, the effects can propagate to components that depend upon it.

The propagation direction is opposite to our dependency-arrow convention.

### **Interactive failure propagation**

Unavailable componentDatabase

Failed

Potentially affected

Unaffected in model

Potentially affected components, including failed component

# **5 / 6**

Database, Payments, Accounts, Reporting, GatewayAssumes hard dependencies without fallback or redundancy. Real failure propagation is conditional on runtime behavior.

## **13.2 Blast radius**

Blast radius describes the scope of impact caused by a failure or change.

A shared database can create a large blast radius if many critical operations depend on it.

A possible graph-based impact measure is:

\\[ B(v)=|\\{u:u\leadsto v\\}| \\]

This counts components that directly or transitively depend on \\(v\\), including \\(v\\) if zero-length paths are permitted.

It is a structural estimate, not a complete operational risk model.

## **13.3 Serial dependency availability**

Suppose a request requires three independent components, each with 99.9% availability.

\\[ A\_{\text{system}}=0.999^3 \\]

\\[ A\_{\text{system}}=99.7002999\\% \\]

Under a simplified time-based availability model, the expected annual unavailable duration is approximately:

\\[ (1-0.997002999)\times8760 \\]

\\[ \approx26.25\text{ hours/year} \\]

Even highly available individual components can produce lower end-to-end availability.

Independence, aligned observation periods and the requirement that all components be available are important assumptions.

## **13.4 Feedback loops and retry amplification**

Suppose each failed attempt generates one additional retry with probability \\(p\\), independently, without a retry limit.

The expected number of attempts per original request is:

\\[ E[N]=1+p+p^2+\cdots \\]

For \\(0\leq p<1\\):

\\[ E[N]=\frac{1}{1-p} \\]

### **Retry workload amplification**

Original requests/s

**100**

Probability of another retry

**30%**

Expected attempts/s

# **142.9**

Amplification factor

# **1.43×**

Original traffic

Traffic including retries

Illustrative steady-rate model with unlimited retries and constant independent retry probability. Production systems require retry limits and overload protection.

If the probability of failure itself increases with traffic, the system develops a nonlinear feedback loop.

That is considerably more dangerous than the fixed-probability model above.

## **13.5 Trust boundaries**

A trust boundary exists wherever security assumptions change.

\#chatgpt-mermaid-\_r_4rc\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4rc\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rc\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rc\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4rc\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4rc\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4rc\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4rc\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4rc\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4rc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rc\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rc\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4rc\_ p{margin:0;}#chatgpt-mermaid-\_r_4rc\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4rc\_ .label text,#chatgpt-mermaid-\_r_4rc\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .node rect,#chatgpt-mermaid-\_r_4rc\_ .node circle,#chatgpt-mermaid-\_r_4rc\_ .node ellipse,#chatgpt-mermaid-\_r_4rc\_ .node polygon,#chatgpt-mermaid-\_r_4rc\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .rough-node .label text,#chatgpt-mermaid-\_r_4rc\_ .node .label text,#chatgpt-mermaid-\_r_4rc\_ .image-shape .label,#chatgpt-mermaid-\_r_4rc\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4rc\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .rough-node .label,#chatgpt-mermaid-\_r_4rc\_ .node .label,#chatgpt-mermaid-\_r_4rc\_ .image-shape .label,#chatgpt-mermaid-\_r_4rc\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4rc\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4rc\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rc\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rc\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4rc\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rc\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rc\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rc\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4rc\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4rc\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rc\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4rc\_ .icon-shape,#chatgpt-mermaid-\_r_4rc\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rc\_ .icon-shape p,#chatgpt-mermaid-\_r_4rc\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4rc\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4rc\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rc\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4rc\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4rc\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4rc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4rc\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4rc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4rc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rc\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4rc\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rc\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rc\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rc\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4rc\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4rc\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .node rect,#chatgpt-mermaid-\_r_4rc\_ .node circle,#chatgpt-mermaid-\_r_4rc\_ .node ellipse,#chatgpt-mermaid-\_r_4rc\_ .node polygon,#chatgpt-mermaid-\_r_4rc\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rc\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4rc\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4rc\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4rc\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rc\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Untrusted customer devicePublic API boundaryAuthenticated applicationcontextAuthorization boundaryBanking domainRestricted financial data

An internal network location does not automatically establish trust.

Authentication, authorization, input validation and least privilege must be considered at appropriate boundaries.

# **14. Technology comparison and implementation investigation**

## **14.1 Logical interfaces across technologies**

| Technology | Boundary mechanism                          |
| ---------- | ------------------------------------------- |
| C#         | Interface, abstract class, assembly         |
| Java       | Interface, package, module                  |
| Python     | Protocol, abstract base class, duck typing  |
| Rust       | Trait, module, crate                        |
| Go         | Interface, package                          |
| REST       | HTTP resource and representation contract   |
| gRPC       | Protocol Buffers service definition         |
| Kafka      | Topic, event schema and delivery contract   |
| SQL        | Schema, view, stored procedure, transaction |

An interface is a general engineering concept, not merely a C# language feature.

## **14.2 Dependency inversion principle**

High-level business logic should not unnecessarily depend on low-level implementation details.

### **Before dependency inversion**

\#chatgpt-mermaid-\_r_4rd\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4rd\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rd\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rd\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4rd\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4rd\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4rd\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4rd\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4rd\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4rd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rd\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rd\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4rd\_ p{margin:0;}#chatgpt-mermaid-\_r_4rd\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4rd\_ .label text,#chatgpt-mermaid-\_r_4rd\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .node rect,#chatgpt-mermaid-\_r_4rd\_ .node circle,#chatgpt-mermaid-\_r_4rd\_ .node ellipse,#chatgpt-mermaid-\_r_4rd\_ .node polygon,#chatgpt-mermaid-\_r_4rd\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .rough-node .label text,#chatgpt-mermaid-\_r_4rd\_ .node .label text,#chatgpt-mermaid-\_r_4rd\_ .image-shape .label,#chatgpt-mermaid-\_r_4rd\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4rd\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .rough-node .label,#chatgpt-mermaid-\_r_4rd\_ .node .label,#chatgpt-mermaid-\_r_4rd\_ .image-shape .label,#chatgpt-mermaid-\_r_4rd\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4rd\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4rd\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rd\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rd\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4rd\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rd\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rd\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rd\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4rd\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4rd\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rd\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4rd\_ .icon-shape,#chatgpt-mermaid-\_r_4rd\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rd\_ .icon-shape p,#chatgpt-mermaid-\_r_4rd\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4rd\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4rd\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rd\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4rd\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4rd\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4rd\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rd\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4rd\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rd\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rd\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rd\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4rd\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4rd\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .node rect,#chatgpt-mermaid-\_r_4rd\_ .node circle,#chatgpt-mermaid-\_r_4rd\_ .node ellipse,#chatgpt-mermaid-\_r_4rd\_ .node polygon,#chatgpt-mermaid-\_r_4rd\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rd\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4rd\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4rd\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4rd\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rd\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankConcrete account storage

### **After dependency inversion**

\#chatgpt-mermaid-\_r_4re\_ :is(.node,.pele-node).info :is(rect,circle,ellipse,polygon,path):where(:not(.label \*)) {fill:#f7faff;stroke:#f0f5ff}#chatgpt-mermaid-\_r_4re\_ :is(.node,.pele-node).info [fill="none"]\:where(:not(.label \*)) {fill:none}#chatgpt-mermaid-\_r_4re\_ :is(.node,.pele-node).info [stroke="none"]\:where(:not(.label \*)) {stroke:none}#chatgpt-mermaid-\_r_4re\_ :is(.node,.pele-node).info :where(text,.label,.nodeLabel) {fill:#000000;color:#000000}#chatgpt-mermaid-\_r_4re\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4re\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4re\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4re\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4re\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4re\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4re\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4re\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4re\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4re\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4re\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4re\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4re\_ p{margin:0;}#chatgpt-mermaid-\_r_4re\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4re\_ .label text,#chatgpt-mermaid-\_r_4re\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .node rect,#chatgpt-mermaid-\_r_4re\_ .node circle,#chatgpt-mermaid-\_r_4re\_ .node ellipse,#chatgpt-mermaid-\_r_4re\_ .node polygon,#chatgpt-mermaid-\_r_4re\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .rough-node .label text,#chatgpt-mermaid-\_r_4re\_ .node .label text,#chatgpt-mermaid-\_r_4re\_ .image-shape .label,#chatgpt-mermaid-\_r_4re\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4re\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .rough-node .label,#chatgpt-mermaid-\_r_4re\_ .node .label,#chatgpt-mermaid-\_r_4re\_ .image-shape .label,#chatgpt-mermaid-\_r_4re\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4re\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4re\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4re\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4re\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4re\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4re\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4re\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4re\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4re\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4re\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4re\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4re\_ .icon-shape,#chatgpt-mermaid-\_r_4re\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4re\_ .icon-shape p,#chatgpt-mermaid-\_r_4re\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4re\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4re\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4re\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4re\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4re\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4re\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4re\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4re\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4re\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4re\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4re\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4re\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4re\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .node rect,#chatgpt-mermaid-\_r_4re\_ .node circle,#chatgpt-mermaid-\_r_4re\_ .node ellipse,#chatgpt-mermaid-\_r_4re\_ .node polygon,#chatgpt-mermaid-\_r_4re\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4re\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4re\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4re\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4re\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4re\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BankIAccountStoreInMemoryAccountStoreFuture SQLAccountStoreImplementsImplements

The application depends on a contract. Concrete storage implementations fulfill that contract.

This does not remove the runtime dependency on storage. It changes how the source code is coupled to the implementation.

## **14.3 Dependency injection versus dependency inversion**

| Concept              | Meaning                                                      |
| -------------------- | ------------------------------------------------------------ |
| Dependency inversion | Design principle concerning dependency direction             |
| Dependency injection | Supplying dependencies from outside a component              |
| IoC container        | Infrastructure that constructs and manages dependency graphs |
| Composition root     | Location where implementations are assembled                 |

Dependency injection does not require a framework.

Manual construction is valid:

```csharp
IAccountStore store = new InMemoryAccountStore();

var bank = new Bank(store);
```

ASP.NET Core can automate this composition.

## **14.4 .NET dependency injection lifetimes**

| Lifetime  | Instance behavior                                 |
| --------- | ------------------------------------------------- |
| Singleton | One instance per root service provider            |
| Scoped    | One instance per scope, typically an HTTP request |
| Transient | New instance when resolved                        |

For our in-memory account store, singleton lifetime is appropriate because all requests must observe the same process-local account state.

If we accidentally create a new account store per request, each request could receive newly initialized balances.

However, singleton lifetime introduces shared-state concurrency requirements.

It is not a universal recommendation for database contexts or all application services.

# **15. Practical C#/.NET implementation — MiniSystem**

## **MiniSystem — Lesson 002**

Extended original project · C# source · Python reference · Regression evidence · ADRs

Download minisystem-lesson002.zip

Original regression tests

# **12 / 12**

New component tests

# **5 / 5**

Actual Python execution. C# compilation remains unverified because the .NET SDK is unavailable.

## **15.1 Implementation objectives**

I extracted the actual Lesson 001 archive and modified its source files.

The implementation preserves the original endpoints, seed balances, response behavior and concurrency-protected transfer operation.

Today's architectural changes are:

- Extract the account storage contract.
- Separate use-case coordination from state ownership.
- Introduce constructor dependency injection.
- Preserve the atomic transfer boundary.
- Add component-level regression tests.
- Record the architectural decision.

## **15.2 Project structure**

```plaintext
minisystem-lesson002/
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
│   ├── test_components.py
│   └── measure_hello.py
├── docs/
│   ├── ADR-0001.md
│   └── ADR-0002.md
└── evidence/
    ├── lesson002-baseline.txt
    ├── lesson002-regression.txt
    └── Previous Lesson 001 evidence
```

The original HTTP test file is retained.

## **15.3 Domain contracts**

```csharp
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
```

The domain records remain compatible with Lesson 001.

## **15.4 Define the storage boundary**

```csharp
public interface IAccountStore
{
    Account? Read(string id);

    // Atomic conditional move.
    // Rejection leaves state unchanged.
    TransferResult Move(TransferRequest request);
}
```

The storage abstraction exposes two meaningful operations instead of unrestricted access to the underlying dictionary.

## **15.5 Refactor the Bank component**

```csharp
public sealed class Bank(IAccountStore store)
{
    public Account? Read(string id)
    {
        return store.Read(id);
    }

    public TransferResult Transfer(
        TransferRequest request)
    {
        if (string.IsNullOrWhiteSpace(request.From) ||
            string.IsNullOrWhiteSpace(request.To) ||
            request.From == request.To ||
            request.AmountMinor <= 0)
        {
            return new(null, "invalid_transfer");
        }

        return store.Move(request);
    }
}
```

The `Bank` component no longer owns the account dictionary or synchronization lock.

Its responsibility is to coordinate the banking operation and reject invalid requests before delegating.

## **15.6 Implement the account store**

```csharp
public sealed class InMemoryAccountStore
    : IAccountStore
{
    private readonly object gate = new();

    private readonly Dictionary<string, long> balances =
        new(StringComparer.Ordinal)
        {
            ["A001"] = 100_000,
            ["A002"] = 50_000
        };

    public Account? Read(string id)
    {
        lock (gate)
        {
            return balances.TryGetValue(
                id, out long balance)
                ? new Account(id, "SGD", balance)
                : null;
        }
    }

    public TransferResult Move(
        TransferRequest request)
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
}
```

### **Why validate at both boundaries?**

The `Bank` validates input to avoid unnecessary calls to storage.

The account store also validates input because it owns the financial state and must protect its invariants even when invoked directly.

There is some duplicated validation. For this small lesson, that duplication is an explicit design trade-off. Later, we can extract shared validation rules without weakening either boundary.

## **15.7 Configure dependency injection**

In `Program.cs`:

```csharp
var builder = WebApplication.CreateBuilder(args);

builder.Services
    .AddSingleton<IAccountStore, InMemoryAccountStore>();

builder.Services.AddSingleton<Bank>();

var app = builder.Build();
```

The composition root now determines which account store implementation is used.

The existing endpoint registrations remain unchanged.

## **15.8 Before-and-after responsibility comparison**

| Responsibility        | Lesson 001        | Lesson 002                    |
| --------------------- | ----------------- | ----------------------------- |
| HTTP processing       | API               | API                           |
| Input validation      | Bank              | Bank and storage boundary     |
| Use-case coordination | Bank              | Bank                          |
| Account dictionary    | Bank              | InMemoryAccountStore          |
| Synchronization       | Bank              | InMemoryAccountStore          |
| Storage abstraction   | None              | IAccountStore                 |
| Dependency injection  | Bank registration | Bank and storage registration |
| Deployment            | Single process    | Single process                |
| Public API            | Three endpoints   | Same three endpoints          |

We have improved the internal organization without changing the intended external functionality.

## **15.9 Future SQL Server implementation**

A future implementation could use:

```csharp
public sealed class SqlAccountStore : IAccountStore
{
    public Account? Read(string id)
    {
        // Execute database query.
        throw new NotImplementedException();
    }

    public TransferResult Move(
        TransferRequest request)
    {
        // Execute a database transaction.
        throw new NotImplementedException();
    }
}
```

This is an architectural illustration only.

A production SQL implementation would need transaction isolation, concurrency control, failure handling, durable commit semantics and connection management.

It has not been implemented in today's package.

# **16. Enterprise banking engineering scenario**

## **16.1 Business capability decomposition**

Consider a larger digital banking platform.

\#chatgpt-mermaid-\_r_4ss\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ss\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ss\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ss\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4ss\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ss\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ss\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ss\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ss\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ss\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ss\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ss\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ss\_ p{margin:0;}#chatgpt-mermaid-\_r_4ss\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ss\_ .label text,#chatgpt-mermaid-\_r_4ss\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .node rect,#chatgpt-mermaid-\_r_4ss\_ .node circle,#chatgpt-mermaid-\_r_4ss\_ .node ellipse,#chatgpt-mermaid-\_r_4ss\_ .node polygon,#chatgpt-mermaid-\_r_4ss\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ss\_ .node .label text,#chatgpt-mermaid-\_r_4ss\_ .image-shape .label,#chatgpt-mermaid-\_r_4ss\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ss\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .rough-node .label,#chatgpt-mermaid-\_r_4ss\_ .node .label,#chatgpt-mermaid-\_r_4ss\_ .image-shape .label,#chatgpt-mermaid-\_r_4ss\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ss\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ss\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ss\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ss\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4ss\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ss\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ss\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ss\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4ss\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ss\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ss\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ss\_ .icon-shape,#chatgpt-mermaid-\_r_4ss\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ss\_ .icon-shape p,#chatgpt-mermaid-\_r_4ss\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4ss\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ss\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ss\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ss\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ss\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ss\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ss\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ss\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ss\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ss\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ss\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ss\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ss\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .node rect,#chatgpt-mermaid-\_r_4ss\_ .node circle,#chatgpt-mermaid-\_r_4ss\_ .node ellipse,#chatgpt-mermaid-\_r_4ss\_ .node polygon,#chatgpt-mermaid-\_r_4ss\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ss\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ss\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ss\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ss\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ss\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Digital Banking PlatformCustomer ManagementAccountsPaymentsLendingRisk and ComplianceFinancial LedgerReporting

Each business capability has its own responsibilities, data, rules and lifecycle.

However, these do not automatically become seven independently deployed microservices.

## **16.2 Ownership boundaries**

| Domain     | Authoritative responsibility                 |
| ---------- | -------------------------------------------- |
| Customer   | Customer identity and profile                |
| Accounts   | Account lifecycle and account metadata       |
| Payments   | Payment initiation and processing lifecycle  |
| Ledger     | Authoritative financial postings             |
| Risk       | Risk assessment and policy decisions         |
| Compliance | Compliance controls and regulatory workflows |
| Reporting  | Derived analytical and reporting views       |

A payment component should not arbitrarily modify another domain's authoritative records.

It should use defined business operations and contracts.

## **16.3 Multiple boundary types**

**Business boundary**

Separates accounts, payments and lending.

**Ownership boundary**

Defines who can change and operate a capability.

**Transaction boundary**

Defines which state changes must succeed together.

**Data boundary**

Defines authoritative records and permitted access.

**Trust boundary**

Defines security and authorization assumptions.

**Deployment boundary**

Defines independently deployed runtime units.

**Failure boundary**

Defines how failures are contained.

These boundaries may overlap, but they are not identical.

For example, accounts and payments may be separate business modules while sharing one database transaction boundary and one deployment.

## **16.4 Conway's Law**

Conway's Law observes that organizations tend to design systems reflecting their communication structures.

If an organization consists of isolated application, database, infrastructure and security teams, its software may develop corresponding technical silos.

Cross-functional teams organized around business capabilities may instead produce vertically integrated modules or services.

This is a tendency, not an immutable rule.

We will study organizational architecture and Team Topologies in Phase 24.

## **16.5 Financial transaction boundary**

Consider transferring money between two accounts.

A poor decomposition would create separate remote operations:

```plaintext
Payment Service
    → Account A Service: Debit
    → Account B Service: Credit
```

If the debit succeeds and the credit fails, the system has a partially completed financial operation.

A stronger design keeps the authoritative financial postings within an appropriate atomic transaction boundary or uses a carefully designed distributed business protocol with explicit intermediate states and reconciliation.

For an internal double-entry ledger transaction:

\\[ \sum\_{i=1}^{n}Posting_i=0 \\]

This assumes a consistent signed representation and appropriate currency grouping.

The system must preserve accounting correctness regardless of how the application components are decomposed.

# **17. Practical laboratories and controlled experiments**

These laboratories build directly on the supplied MiniSystem archive.

## **Laboratory 01 — Inspect the component boundaries**

Open:

```plaintext
src/MiniSystem.Api/Bank.cs
```

Compare the original Lesson 001 `Bank` class with the new `Bank`, `IAccountStore` and `InMemoryAccountStore`.

The important change is the relocation of state ownership and synchronization, not merely the introduction of another interface.

Expected dependency structure:

```plaintext
API
 └── Bank
      └── IAccountStore
           └── InMemoryAccountStore at runtime
```

## **Laboratory 02 — Run the application**

Extract the archive:

```bash
unzip minisystem-lesson002.zip
cd minisystem-lesson002
```

For .NET 10:

```bash
dotnet build src/MiniSystem.Api
```

```bash
dotnet run --project src/MiniSystem.Api \
  --urls http://127.0.0.1:5080
```

Alternatively, run the Python reference:

```bash
python reference/server.py --port 5080
```

Verify the original endpoints:

```bash
curl http://127.0.0.1:5080/hello

curl http://127.0.0.1:5080/accounts/A001
```

Execute a transfer:

```bash
curl -X POST http://127.0.0.1:5080/transfers \
  -H "Content-Type: application/json" \
  -d '{"from":"A001","to":"A002","amountMinor":10000}'
```

Expected balances:

```plaintext
A001: 90000 cents
A002: 60000 cents
Total: 150000 cents
```

These are expected C# results and verified behavior of the Python reference.

## **Laboratory 03 — Replace a dependency with a test double**

The new component tests contain a spy implementation.

```python
class Spy:
    def __init__(self):
        self.calls = []

    def move(self, request):
        self.calls.append(request)

        return 503, {
            "error": "unavailable"
        }

    def read(self, id):
        return 503, {
            "error": "unavailable"
        }
```

Inject the dependency:

```python
spy = Spy()
bank = Bank(spy)
```

Submit an invalid request:

```python
result = bank.transfer({
    "from": "A001",
    "to": "A002",
    "amountMinor": 0
})
```

Expected result:

```plaintext
Status: 400
Storage calls: 0
```

Submit a valid request:

```python
result = bank.transfer({
    "from": "A001",
    "to": "A002",
    "amountMinor": 100
})
```

Expected result:

```plaintext
Status: 503
Storage calls: 1
```

This demonstrates dependency injection, early validation and propagation of a dependency result at the Python component boundary.

It does not establish that the C# HTTP API supports a 503 storage-unavailable contract.

## **Laboratory 04 — Verify shared ownership**

Construct two banking components using the same account store:

```python
store = InMemoryAccountStore()

bank_a = Bank(store)
bank_b = Bank(store)

bank_a.transfer({
    "from": "A001",
    "to": "A002",
    "amountMinor": 100
})

print(bank_b.read("A001"))
```

Expected balance:

```plaintext
99900 cents
```

Both banking components observe the same authoritative process-local state.

If each receives a separate store, they instead maintain independent states.

This is a small-scale demonstration of why state ownership matters.

## **Laboratory 05 — Investigate feedback loops**

Consider a system receiving 100 original requests per second with a fixed retry probability of 50%.

Using the earlier mathematical model:

\\[ \lambda\_{\text{effective}}=\frac{100}{1-0.5}=200 \\]

If service capacity is 150 attempts/s, the workload exceeds capacity by 50 attempts/s.

In the simplified deterministic backlog model, after 60 seconds:

\\[ Q=50\times60=3000 \\]

Use the retry visualization in Section 13 to explore how dependency failures can amplify demand.

This laboratory is mathematical simulation, not a measured MiniSystem overload experiment.

# **18. Software testing, regression testing and result analysis**

## **18.1 Actual execution procedure**

I performed the following operations on the original Lesson 001 package:

1. Extracted the existing source and test files.
2. Executed the original Python HTTP test suite before modification.
3. Refactored the C# and Python component boundaries.
4. Added five new Python component tests.
5. Executed the complete Python test suite.
6. Preserved both test logs.
7. Created and checked the integrity of the new ZIP archive.

## **18.2 Actual test results**

Tests executed

# **17**

Passed

# **17**

Failed

# **0**

Actual Python reference execution — 0.567 seconds total test-suite runtime.

| Test group              | Before refactoring | After refactoring |
| ----------------------- | ------------------ | ----------------- |
| Original HTTP tests     | 12 passed          | 12 passed         |
| New component tests     | Not present        | 5 passed          |
| Total                   | 12 passed          | 17 passed         |
| Test execution duration | 0.571 s            | 0.567 s           |

The small difference in test execution duration is not evidence of a performance improvement.

## **18.3 Original functionality regression results**

| Original test                            | Result |
| ---------------------------------------- | ------ |
| Hello endpoint                           | Passed |
| Initial account balances                 | Passed |
| Missing account handling                 | Passed |
| Successful transfer and conservation     | Passed |
| Non-positive amount rejection            | Passed |
| Self-transfer rejection                  | Passed |
| Unknown destination handling             | Passed |
| Insufficient funds rejection             | Passed |
| Malformed JSON handling                  | Passed |
| Concurrent transfers                     | Passed |
| Duplicate execution characterization     | Passed |
| Concurrent insufficient-funds protection | Passed |

Duplicate requests still execute twice, as in Lesson 001. Durable idempotency remains future work.

## **18.4 New component tests**

| New test                          | Verified behavior                                           | Result |
| --------------------------------- | ----------------------------------------------------------- | ------ |
| Invalid input never calls storage | Application boundary validation                             | Passed |
| Dependency result propagation     | Injected dependency outcome reaches caller                  | Passed |
| Direct invalid storage call       | State boundary protects itself                              | Passed |
| Account read returns snapshot     | Caller cannot mutate internal balance through returned data | Passed |
| Shared store                      | Multiple banking components observe shared state            | Passed |

## **18.5 Testing the storage boundary**

One of the new tests verifies information hiding:

```python
def test_read_is_snapshot(self):
    store = InMemoryAccountStore()

    result = store.read("A001")[1]

    result["balanceMinor"] = 0

    self.assertEqual(
        store.read("A001")[1]["balanceMinor"],
        100000
    )
```

The caller modifies the returned object, but the internal balance remains unchanged.

This is a concrete software test of the component boundary.

## **18.6 Test pyramid**

The pyramid is a testing heuristic, not a mandatory ratio.

Our 12 HTTP tests exercise the Python application through localhost networking. The five new tests exercise component behavior directly.

## **18.7 Reproduce the tests**

From the extracted project directory:

```bash
python -m unittest discover -s tests -v
```

The actual regression log ends with:

```plaintext
----------------------------------------------------------------------
Ran 17 tests in 0.567s

OK
```

To test a running C# application with fresh seed state:

```bash
MINISYSTEM_URL=http://127.0.0.1:5080 \
python -m unittest discover -s tests -p test_http.py -v
```

The five component tests are Python-specific. They do not execute the C# classes.

## **18.8 Implementation verification limitations**

| Capability                              | Status          |
| --------------------------------------- | --------------- |
| Original archive inspected and extended | Verified        |
| Original Python baseline                | Verified        |
| Refactored Python implementation        | Verified        |
| Original HTTP regression suite          | Verified        |
| New Python component tests              | Verified        |
| ZIP integrity                           | Verified        |
| C# compilation                          | Not executed    |
| C# runtime behavior                     | Not executed    |
| Production performance                  | Not measured    |
| Database-backed account store           | Not implemented |
| Distributed failure recovery            | Not implemented |

The environment still has no .NET SDK. The C# source is therefore an implementation artifact requiring local build and execution verification.

# **19. Best practices, anti-patterns and limitations**

## **19.1 Fundamental component design principles**

| Principle              | Application                                                |
| ---------------------- | ---------------------------------------------------------- |
| Single responsibility  | Give components focused responsibilities                   |
| Information hiding     | Conceal internal state and implementation decisions        |
| High cohesion          | Group closely related behavior                             |
| Controlled coupling    | Minimize unnecessary dependencies                          |
| Explicit contracts     | Specify guarantees, failures and assumptions               |
| Dependency inversion   | Depend on appropriate abstractions                         |
| Ownership clarity      | Establish authoritative responsibility for state           |
| Atomicity preservation | Keep invariant-sensitive operations within safe boundaries |
| Failure isolation      | Prevent unnecessary propagation                            |
| Evolutionary design    | Introduce boundaries when justified                        |

## **19.2 Common architectural anti-patterns**

| Anti-pattern             | Description                                                  | Consequence                             |
| ------------------------ | ------------------------------------------------------------ | --------------------------------------- |
| God component            | One component owns too many responsibilities                 | Difficult modification and testing      |
| Big ball of mud          | No meaningful internal structure                             | Unpredictable dependencies              |
| Distributed monolith     | Services require coordinated changes and execution           | Distributed complexity without autonomy |
| Shared mutable state     | Multiple components modify common state freely               | Race conditions and broken invariants   |
| Cyclic dependency        | Components depend on each other recursively                  | Initialization and change difficulties  |
| Chatty interface         | Excessive small interactions                                 | Latency and resource overhead           |
| Leaky abstraction        | Callers must understand hidden implementation details        | Tight coupling                          |
| Anemic abstraction       | Interface merely forwards calls without meaningful behavior  | Unnecessary indirection                 |
| Premature decomposition  | Splitting components without engineering justification       | Increased complexity                    |
| Shared database coupling | Independent services directly manipulate each other's tables | Ownership and evolution problems        |

## **19.3 When should a component become a service?**

A separate service may be justified when there is evidence of:

- Independent scaling requirements.
- Independent release cycles.
- Distinct security or compliance requirements.
- Clear business and data ownership.
- Different reliability requirements.
- Meaningful failure isolation.
- Independent team ownership.

But these benefits must outweigh the costs of networking, distributed consistency, operational complexity and compatibility management.

## **19.4 Architecture Decision Record — ADR-0002**

| Field                 | Decision                                                           |
| --------------------- | ------------------------------------------------------------------ |
| Title                 | Extract account storage boundary                                   |
| Status                | Accepted for MiniSystem                                            |
| Context               | Original Bank component combines state and coordination            |
| Decision              | Introduce IAccountStore and InMemoryAccountStore                   |
| Positive consequence  | Clearer ownership and dependency substitution                      |
| Negative consequence  | Additional abstraction and some duplicated validation              |
| Preserved behavior    | Original API and banking invariants                                |
| Deployment impact     | None                                                               |
| Alternatives rejected | Independent debit/credit writes; premature microservice extraction |

The complete decision is included in the package.

## **19.5 Current MiniSystem limitations**

Our system still uses one process, one global storage lock and volatile account state.

It has no durable ledger, authentication, authorization, persistent auditing, idempotency, production telemetry or distributed coordination.

The new abstraction is intentionally narrow. It should evolve when requirements justify changes rather than becoming a generic repository for every future banking operation.

# **20. Summary, reference mapping and next lesson**

## **20.1 Engineering knowledge acquired**

| Concept              | Essential understanding                             |
| -------------------- | --------------------------------------------------- |
| Systems thinking     | Understand relationships and collective behavior    |
| Reductionism         | Investigate individual components deeply            |
| Emergence            | Interactions can produce unexpected system behavior |
| Component            | Unit with focused responsibilities                  |
| Connector            | Interaction mechanism                               |
| Interface            | Available interaction surface                       |
| Contract             | Behavioral assumptions and guarantees               |
| Decomposition        | Divide a system into meaningful responsibilities    |
| Coupling             | Dependency relationships between components         |
| Cohesion             | Relatedness of responsibilities within components   |
| Dependency graph     | Formal representation of architectural dependencies |
| Fan-in               | Incoming dependencies                               |
| Fan-out              | Outgoing dependencies                               |
| Critical path        | Dependency path determining completion time         |
| Ownership boundary   | Authority over responsibilities and state           |
| Transaction boundary | Scope of coordinated state changes                  |
| Blast radius         | Scope of failure or change impact                   |
| Dependency inversion | Depend on appropriate contracts                     |
| Dependency injection | Supply dependencies externally                      |
| Feedback loop        | Outcomes influence future system behavior           |

## **20.2 Engineering formula handbook**

| Concept                         | Formula                           |
| ------------------------------- | --------------------------------- |
| Directed graph                  | \\(G=(V,E)\\)                     |
| State transition                | \\(x\_{t+1}=F(x_t,u_t)\\)         |
| Maximum directed edges          | \\(n(n-1)\\)                      |
| Maximum undirected edges        | \\(n(n-1)/2\\)                    |
| Sequential latency              | \\(T=\sum_i T_i\\)                |
| Ideal parallel latency          | \\(T=\max_i T_i\\)                |
| Capacity bound                  | \\(X\leq\min_i(C_i/V_i)\\)        |
| Structural instability          | \\(I=C_e/(C_a+C_e)\\)             |
| Independent serial availability | \\(A=\prod_i A_i\\)               |
| Independent fan-out latency CDF | \\(F\_{\max}(t)=\prod_i F_i(t)\\) |
| Unlimited retry amplification   | \\(1/(1-p)\\)                     |
| Cycle detection complexity      | \\(O(V+E)\\)                      |
| Transfer conservation           | \\(A+B=A'+B'\\)                   |

These formulas have different assumptions. They should not be applied indiscriminately to production systems.

## **20.3 Reference books**

The following references from our master roadmap are particularly relevant to this lesson.

| Reference                                                           | Relevant knowledge                                                      |
| ------------------------------------------------------------------- | ----------------------------------------------------------------------- |
| A Philosophy of Software Design — John Ousterhout                   | Deep modules, information hiding, complexity management                 |
| Fundamentals of Software Architecture — Mark Richards and Neal Ford | Modularity, coupling, cohesion and architecture characteristics         |
| Software Architecture in Practice — Bass, Clements and Kazman       | Architectural structures, components, connectors and quality attributes |
| Domain-Driven Design — Eric Evans                                   | Domain boundaries, models and ownership                                 |
| Building Microservices — Sam Newman                                 | Service boundaries, coupling and decomposition                          |
| Team Topologies — Skelton and Pais                                  | Team ownership, communication and architectural evolution               |
| Designing Data-Intensive Applications                               | State ownership, reliability and distributed system interactions        |
| Thinking in Systems: A Primer — Donella Meadows                     | Supplementary reading on feedback, emergence and systems thinking       |

The last book is a supplementary recommendation for this lesson rather than a change to our authoritative 35-book reference library.

### **Official and supplementary resources**

- [C4 Model for Software Architecture](https://c4model.com/?utm_source=chatgpt.com)
- [Microsoft — .NET Dependency Injection](https://learn.microsoft.com/dotnet/core/extensions/dependency-injection?utm_source=chatgpt.com)
- [Microsoft — Azure Architecture Styles](https://learn.microsoft.com/azure/architecture/guide/architecture-styles/?utm_source=chatgpt.com)
- [Martin Fowler — Software Architecture](https://martinfowler.com/architecture/?utm_source=chatgpt.com)
- [AWS Builders' Library](https://aws.amazon.com/builders-library/?utm_source=chatgpt.com)
- [System Design Reference](https://brain.tamnd.com/programming/system-design/?utm_source=chatgpt.com)

Reference mapping is thematic rather than an exhaustive chapter-by-chapter audit.

## **20.4 Learning progress**

### **System Design Engineering — Learning progress**

Lessons delivered

# **2**

Total lessons

# **330**

Curriculum progress

# **0.61%**

**Phase 01 — System Design & Engineering Fundamentals**

2 of 10 lessons delivered

001 — Systems and System Design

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

## **20.5 MiniSystem implementation evolution**

**Lesson 001 — Initial system**

HTTP API, account state, internal transfers, local synchronization and 12 reference tests.

**Lesson 002 — Component architecture**

Storage abstraction, explicit ownership, dependency injection, preserved atomicity and 17 passing reference tests.

**Lesson 003 — Requirements engineering**

Business capabilities, stakeholder requirements, functional specifications, use cases and traceability.

## **20.6 Next lesson prompt**

### **Lesson 003 — Functional and Business Requirements**

The next lesson will establish how engineers translate business objectives into precise system requirements before choosing an architecture.

Start Lesson 003 — Functional and Business Requirements.

Follow our System Design Engineering Master Roadmap and established 20-section learning standard.

Teach me in full technical detail, including business objectives, stakeholder analysis, business capabilities, requirements elicitation, functional requirements, business rules, use cases, user stories, acceptance criteria, formal specifications, decision tables, state machines, requirements traceability, domain constraints, scope management, requirements conflicts, internal diagrams, enterprise banking scenarios and practical laboratories.

Extend the actual MiniSystem implementation from Lesson 002, introduce explicit business requirements and executable behavioral contracts, preserve existing functionality and run regression tests where supported. Distinguish actual execution from proposed behavior.

No knowledge assessment.

&#x20;Copy next lesson prompt

**Lesson 002 — Completed.**

Download the complete MiniSystem Lesson 002 implementation and regression evidence.

The most important engineering principle from this lesson is that **a good architecture is not simply a collection of well-designed components. It is a collection of components whose relationships, contracts, ownership boundaries and collective behavior preserve the objectives of the entire system.**
