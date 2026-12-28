# **Lesson 010 — Engineering Trade-offs, Constraints and System Design Methodology**

# **Phase 01 — System Design and Engineering Fundamentals**

# **1. Lesson Context and Engineering Motivation**

System design is fundamentally a **constrained engineering decision-making problem**.

A software architect rarely has the opportunity to design a system that simultaneously achieves:

- Minimum latency and maximum throughput.
- Perfect consistency and uninterrupted availability.
- Maximum security and minimum user friction.
- Unlimited scalability and minimum infrastructure cost.
- Maximum flexibility and minimum implementation complexity.
- Immediate delivery and perfect maintainability.
- Zero data loss and instantaneous disaster recovery.

These objectives compete for finite resources.

The responsibility of a software architect, solution architect, technical lead or staff engineer is to understand these competing objectives, identify feasible alternatives, evaluate their consequences and select an architecture that satisfies the organization's actual needs.

## **1.1. From requirements to engineering decisions**

Architecture decisions should be derived from business requirements and validated through engineering evidence.

They should not be derived solely from technology popularity.

## **1.2. The wrong way to design a system**

Consider the following proposed banking architecture:

```plaintext
ASP.NET Core microservices
Kubernetes
Kafka
Redis
MongoDB
SQL Server
Elasticsearch
API Gateway
Service Mesh
Event Sourcing
CQRS
Multi-region deployment
```

Every technology may have a legitimate purpose.

However, this list does not explain:

- What business problem is being solved?
- Which financial invariants must be preserved?
- What workload must be supported?
- Why are multiple databases required?
- What failure modes are introduced?
- What operational skills are available?
- What is the expected cost?
- What simpler alternatives were considered?

A technology inventory is not an architecture.

## **1.3. The engineering mindset**

A defensible architecture decision has the following structure:

\\[ Decision = f(Requirements, Constraints, Alternatives, Evidence, Risk) \\]

For example:

> Use a modular ASP.NET Core application with a relational financial database because the initial workload fits within the validated database capacity, financial operations require a shared transaction boundary, and the organization wants to minimize distributed coordination and operational complexity.

This decision is conditional.

If the workload, organizational structure or business requirements change, the architecture may also need to change.

## **1.4. Consolidating Lessons 001–010**

| Lesson                           | Contribution to system design                 |
| -------------------------------- | --------------------------------------------- |
| 001 — Systems and system design  | Define the system and its purpose             |
| 002 — Components and boundaries  | Identify responsibilities and interactions    |
| 003 — Functional requirements    | Define required business behavior             |
| 004 — Quality attributes         | Define measurable system characteristics      |
| 005 — Client-server architecture | Establish communication models                |
| 006 — State and persistence      | Identify state ownership and lifecycle        |
| 007 — Correctness and invariants | Establish non-negotiable guarantees           |
| 008 — Abstraction and modularity | Manage dependencies and complexity            |
| 009 — HLD and LLD                | Represent architecture at multiple levels     |
| 010 — Engineering trade-offs     | Select, justify and validate the architecture |

Lesson 010 combines these foundations into a repeatable system design methodology.

# **2. Prerequisites and Learning Objectives**

## **2.1. Prerequisite knowledge**

This lesson builds upon the following engineering foundations:

| Foundation               | Required understanding                                 |
| ------------------------ | ------------------------------------------------------ |
| Requirements engineering | Functional requirements and business rules             |
| Quality attributes       | Performance, reliability, security and maintainability |
| System boundaries        | Components, interfaces and dependencies                |
| State management         | Persistent and transient state                         |
| Correctness              | Preconditions, postconditions and invariants           |
| Modularity               | Abstraction, coupling and cohesion                     |
| Architecture modeling    | HLD, LLD, C4, UML and ADRs                             |
| Programming              | C#, Python, collections and basic concurrency          |
| Mathematics              | Algebra, probability and basic optimization            |

## **2.2. Learning objectives**

By the end of this lesson, you should understand how to formulate architecture problems mathematically, distinguish mandatory constraints from optimization objectives, eliminate infeasible designs, identify Pareto-optimal alternatives, analyze decision sensitivity, calculate capacity and total cost of ownership, evaluate architectural risks, document decisions, and validate architecture assumptions through experiments.

The practical banking case study will consolidate all ten lessons into one complete design.

# **3. Terminology and Foundational Concepts**

## **3.1. Engineering terminology**

| Term                 | Definition                                                                        |
| -------------------- | --------------------------------------------------------------------------------- |
| Trade-off            | A decision in which improving one property may worsen another                     |
| Constraint           | A restriction on acceptable solutions                                             |
| Objective            | A property that should be optimized                                               |
| Design variable      | A configurable architectural decision                                             |
| Design space         | The collection of possible designs                                                |
| Feasible solution    | A design satisfying all mandatory constraints                                     |
| Optimal solution     | A feasible design maximizing or minimizing a defined objective                    |
| Pareto optimality    | A state where no objective can improve without worsening another                  |
| Dominance            | One alternative is at least as good in every objective and better in at least one |
| Utility              | A numerical representation of stakeholder preference                              |
| Opportunity cost     | Value sacrificed by choosing one alternative over another                         |
| TCO                  | Total cost of ownership across a defined lifecycle                                |
| Risk                 | Uncertainty affecting objectives                                                  |
| Sensitivity          | Degree to which a decision changes when assumptions change                        |
| Architectural tactic | A design decision intended to influence a quality attribute                       |
| Fitness function     | A mechanism that evaluates an architectural characteristic                        |
| Technical debt       | Future engineering burden associated with present design choices                  |
| Reversibility        | Ease of changing or undoing a decision                                            |

## **3.2. Hard constraints versus soft constraints**

A hard constraint must be satisfied for a design to be considered acceptable.

A soft constraint represents a preference that may be negotiated or traded against another objective.

| Requirement                                                      | Classification                      |
| ---------------------------------------------------------------- | ----------------------------------- |
| A transfer must not create money                                 | Hard                                |
| Unauthorized users must not debit accounts                       | Hard                                |
| Financial records must satisfy applicable retention requirements | Hard                                |
| Infrastructure must use an approved region                       | Hard, if mandated                   |
| Monthly cost should remain below $10,000                         | Soft, unless formally capped        |
| Prefer ASP.NET Core                                              | Soft, unless mandated               |
| Prefer fewer deployable services                                 | Soft                                |
| Prefer p95 latency below 100 ms                                  | Depends on contractual requirements |
| Prefer open-source components                                    | Soft                                |

The classification depends on the actual business agreement.

For example, a latency requirement becomes a hard design constraint when it is a mandatory contractual acceptance criterion.

## **3.3. Constraints must not be averaged away**

Suppose three architectures receive these scores:

| Architecture | Correctness | Performance | Cost efficiency | Average |
| ------------ | ----------- | ----------- | --------------- | ------- |
| A            | 100         | 75          | 70              | 81.7    |
| B            | 100         | 85          | 65              | 83.3    |
| C            | 0           | 100         | 100             | 66.7    |

Architecture C violates financial correctness.

Even if its average score were higher, it must be eliminated.

**Hard constraints are feasibility gates, not weighted preferences.**

This is one of the most important principles in enterprise architecture evaluation.

## **3.4. Essential versus accidental complexity**

Fred Brooks distinguished complexity inherent in the problem from complexity introduced by the solution.

| Essential complexity          | Accidental complexity                 |
| ----------------------------- | ------------------------------------- |
| Financial accounting rules    | Unnecessary serialization formats     |
| Concurrent account transfers  | Unnecessary distributed transactions  |
| Regulatory audit obligations  | Duplicate audit pipelines             |
| Fraud detection policies      | Excessive framework layers            |
| Disaster recovery obligations | Unnecessary infrastructure components |
| Currency and rounding rules   | Inconsistent data representations     |

A banking system cannot eliminate the complexity of financial correctness.

It can, however, avoid introducing five independently deployed services into a workflow that could initially execute within one database transaction.

## **3.5. KISS, YAGNI and simplicity**

| Principle              | Meaning                                                                     |
| ---------------------- | --------------------------------------------------------------------------- |
| KISS                   | Keep the design as simple as its requirements permit                        |
| YAGNI                  | Do not implement speculative functionality without sufficient justification |
| DRY                    | Avoid unnecessary duplication of knowledge                                  |
| Separation of concerns | Separate responsibilities with different reasons to change                  |
| Least privilege        | Grant only the permissions required                                         |
| Fail-safe defaults     | Default to safe behavior when uncertainty exists                            |

Simplicity does not mean ignoring future requirements.

It means distinguishing justified preparation from speculative implementation.

For example, defining a clean persistence interface may be inexpensive and useful. Building a custom distributed database in anticipation of future growth may be unjustified.

# **4. Conceptual Mental Models**

## **4.1. Architecture as a design space**

Suppose a banking transfer system has five major architectural decisions.

| Decision                 | Alternatives                              |
| ------------------------ | ----------------------------------------- |
| Application architecture | Monolith, modular monolith, microservices |
| Database                 | SQL Server, PostgreSQL, distributed SQL   |
| Communication            | Synchronous, asynchronous, hybrid         |
| Deployment               | VM, containers, Kubernetes                |
| Geographic topology      | Single zone, multi-zone, multi-region     |

The number of combinations is:

\\[ 3\times3\times3\times3\times3=243 \\]

Adding more design variables rapidly increases the number of possible architectures.

Not every combination is compatible or feasible.

The architect's task is to progressively reduce this design space using constraints, evidence and stakeholder priorities.

## **4.2. Architecture as resource allocation**

Every system has finite budgets.

| Budget      | Examples                                            |
| ----------- | --------------------------------------------------- |
| Latency     | End-to-end response deadline                        |
| CPU         | Available processing capacity                       |
| Memory      | Heap, cache and working-set capacity                |
| Storage     | Data, indexes, backups and logs                     |
| Network     | Bandwidth and connection capacity                   |
| Reliability | Permitted failures or downtime                      |
| Financial   | Infrastructure and engineering expenditure          |
| Complexity  | Team's ability to understand and operate the system |

For example, a 200 ms latency target must be allocated across multiple components.

**Illustrative transfer latency budget**

30

20

25

80

15

30

Network

30 ms

Gateway and authentication

20 ms

Application processing

25 ms

Database transaction

80 ms

Response serialization

15 ms

Contingency

30 ms

Total allocated budget

**200 ms**

These are planning allocations, not measured component percentiles. Adding individual p95 measurements does not generally produce the end-to-end p95.

## **4.3. Architecture as a feedback control loop**

\#chatgpt-mermaid-\_r_b46\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b46\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b46\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b46\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b46\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b46\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b46\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b46\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b46\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b46\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b46\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b46\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b46\_ p{margin:0;}#chatgpt-mermaid-\_r_b46\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b46\_ .label text,#chatgpt-mermaid-\_r_b46\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .node rect,#chatgpt-mermaid-\_r_b46\_ .node circle,#chatgpt-mermaid-\_r_b46\_ .node ellipse,#chatgpt-mermaid-\_r_b46\_ .node polygon,#chatgpt-mermaid-\_r_b46\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .rough-node .label text,#chatgpt-mermaid-\_r_b46\_ .node .label text,#chatgpt-mermaid-\_r_b46\_ .image-shape .label,#chatgpt-mermaid-\_r_b46\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b46\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .rough-node .label,#chatgpt-mermaid-\_r_b46\_ .node .label,#chatgpt-mermaid-\_r_b46\_ .image-shape .label,#chatgpt-mermaid-\_r_b46\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b46\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b46\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b46\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b46\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b46\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b46\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b46\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b46\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b46\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b46\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b46\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b46\_ .icon-shape,#chatgpt-mermaid-\_r_b46\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b46\_ .icon-shape p,#chatgpt-mermaid-\_r_b46\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b46\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b46\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b46\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b46\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b46\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b46\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b46\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b46\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b46\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b46\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b46\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b46\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b46\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .node rect,#chatgpt-mermaid-\_r_b46\_ .node circle,#chatgpt-mermaid-\_r_b46\_ .node ellipse,#chatgpt-mermaid-\_r_b46\_ .node polygon,#chatgpt-mermaid-\_r_b46\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b46\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b46\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b46\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b46\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b46\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business requirementsArchitecture hypothesisPrototype or implementationMeasurement andverificationRequirements satisfied?Accept and monitorIdentify bottleneck or riskRefine architectureChanging workload andrequirementsYesNo

Architecture is not a one-time document.

It is an evolving set of engineering hypotheses supported or challenged by evidence.

## **4.4. Local optimization versus global optimization**

Suppose a team optimizes database execution time by adding a cache.

Database reads decrease, but the system introduces cache invalidation, network calls, stale data, additional infrastructure and new failure modes.

A local performance improvement may therefore worsen overall system correctness or reliability.

The correct optimization boundary is the complete business operation.

# **5. Mathematical Foundations and Formal Definitions**

## **5.1. Constrained optimization**

Let the architectural decision vector be:

\\[ x=(x_1,x_2,\ldots,x_n) \\]

For example:

\\[ x=(replicas,cacheSize,batchSize,regions) \\]

A general constrained optimization problem is:

\\[ \min\_{x\in X} f(x) \\]

Subject to:

\\[ g_i(x)\leq0,\quad i=1,\ldots,m \\]

\\[ h_j(x)=0,\quad j=1,\ldots,k \\]

Where:

- \\(X\\) is the design space.
- \\(f(x)\\) is the optimization objective.
- \\(g_i(x)\\) represents inequality constraints.
- \\(h_j(x)\\) represents equality constraints.

For a banking system, an illustrative problem is:

\\[ \min Cost(x) \\]

Subject to:

\\[ Throughput(x)\geq500\ TPS \\]

\\[ Latency\_{p95}(x)\leq200\ ms \\]

\\[ Availability(x)\geq0.9995 \\]

\\[ FinancialInvariantViolations(x)=0 \\]

The final equality is a required correctness property, not something that can be proven merely by observing zero failures during a finite test.

## **5.2. Multi-objective optimization**

Real architecture problems have multiple objectives.

\\[ \min F(x)= \left[ Cost(x), Latency(x), Complexity(x), Risk(x) \right] \\]

A single architecture may not minimize every objective.

Therefore, we often search for a collection of efficient alternatives rather than one mathematically universal optimum.

## **5.3. Pareto dominance**

For minimization objectives, design \\(a\\) dominates design \\(b\\) if:

\\[ \forall i,\quad f_i(a)\leq f_i(b) \\]

And:

\\[ \exists j,\quad f_j(a)\<f_j(b) \\]

A feasible solution is Pareto optimal if no other feasible solution dominates it.

## **5.4. Pareto frontier example**

Consider six hypothetical architectures.

| Design | Monthly cost | p95 latency |
| ------ | ------------ | ----------- |
| A      | $2,000       | 220 ms      |
| B      | $3,000       | 160 ms      |
| C      | $4,000       | 110 ms      |
| D      | $6,000       | 80 ms       |
| E      | $5,000       | 180 ms      |
| F      | $8,000       | 65 ms       |

Design E is dominated by B and C because both cost less and have lower latency.

The other five designs form the Pareto frontier for these two objectives.

**Interactive Pareto frontier**

Maximum monthly cost

**$6,000**

Maximum p95 latency

**200 ms**

Feasible alternatives

**B, C, D, E**

Pareto-optimal alternatives

**B, C, D**

Green points are feasible and nondominated. Red points are feasible but dominated. Gray points violate a selected constraint. All data is illustrative.

Pareto optimality does not automatically identify the best architecture. It identifies alternatives that deserve further consideration.

## **5.5. Weighted decision matrices**

Suppose architecture \\(a\\) receives normalized utility scores:

\\[ s_1(a),s_2(a),\ldots,s_n(a) \\]

Stakeholders assign weights:

\\[ w_i\geq0 \\]

\\[ \sum\_{i=1}^{n}w_i=1 \\]

The weighted utility is:

\\[ U(a)=\sum\_{i=1}^{n}w_is_i(a) \\]

A design with the highest utility is preferred under the specified scoring model.

However, weighted sums assume that objectives can compensate for one another. That is why hard constraints must be evaluated first.

## **5.6. Normalization**

Different engineering measurements use different units.

| Metric       | Unit                    |
| ------------ | ----------------------- |
| Latency      | Milliseconds            |
| Cost         | Dollars                 |
| Throughput   | Transactions per second |
| Availability | Proportion              |
| Complexity   | Defined scoring scale   |

For a benefit criterion where higher is better:

\\[ s(x)=\frac{x-x\_{min}}{x\_{max}-x\_{min}} \\]

For a cost criterion where lower is better:

\\[ s(x)=\frac{x\_{max}-x}{x\_{max}-x\_{min}} \\]

When the minimum equals the maximum, the criterion does not distinguish alternatives and requires special handling.

In professional architecture evaluation, fixed business-derived utility scales are often preferable to candidate-relative normalization because adding a new candidate can otherwise change existing scores.

## **5.7. Sensitivity analysis**

Suppose two alternatives have utility functions:

\\[ U_A(w)=0.9w+0.5(1-w) \\]

\\[ U_B(w)=0.6w+0.9(1-w) \\]

The decision changes when:

\\[ U_A(w)=U_B(w) \\]

\\[ 0.5+0.4w=0.9-0.3w \\]

\\[ w=\frac{0.4}{0.7}\approx0.5714 \\]

Therefore:

- Below 57.14%, B is preferred.
- Above 57.14%, A is preferred.
- At 57.14%, both receive equal utility.

Sensitivity analysis identifies the assumptions capable of reversing an architecture decision.

## **5.8. Expected utility under uncertainty**

If future workloads are uncertain, architecture utility can be evaluated across scenarios.

\\[ E[U(a)]=\sum\_{s=1}^{m}P(s)U(a,s) \\]

For example:

| Future workload | Probability |
| --------------- | ----------- |
| Low growth      | 0.30        |
| Expected growth | 0.50        |
| High growth     | 0.20        |

These probabilities must be treated as assumptions unless supported by historical or forecasting evidence.

Expected utility is useful, but it may hide unacceptable worst-case outcomes.

## **5.9. Robust optimization**

A conservative alternative is to maximize worst-case utility:

\\[ a^\*=\arg\max_a\min_s U(a,s) \\]

Another approach is minimax regret:

\\[ Regret(a,s)= \max_b U(b,s)-U(a,s) \\]

\\[ a^\*=\arg\min_a\max_s Regret(a,s) \\]

These models are particularly useful when architecture decisions are expensive to reverse.

# **6. Internal Architecture and Engineering Trade-off Mechanisms**

## **6.1. Scalability versus complexity**

**Scale up**

Increase resources within one machine.

**Scale out**

Distribute work across multiple machines.

| Property                  | Vertical scaling       | Horizontal scaling                    |
| ------------------------- | ---------------------- | ------------------------------------- |
| Implementation complexity | Usually lower          | Usually higher                        |
| Hardware limits           | Single-machine ceiling | Potentially larger aggregate capacity |
| Shared-state coordination | Simpler                | Often more difficult                  |
| Failure isolation         | Limited                | Potentially improved                  |
| Load balancing            | Less important         | Required                              |
| Network overhead          | Lower                  | Potentially higher                    |
| Elasticity                | Hardware dependent     | Often easier to automate              |

Horizontal scaling does not guarantee linear performance improvement.

Shared databases, synchronization and hot partitions can remain bottlenecks.

## **6.2. Latency versus throughput**

Batching can increase throughput by amortizing fixed operation costs.

Suppose:

\\[ T\_{batch}=F+nS \\]

Where:

- \\(F\\) is fixed batch overhead.
- \\(S\\) is per-item processing time.
- \\(n\\) is batch size.

Then:

\\[ Throughput(n)=\frac{n}{F+nS} \\]

Larger batches improve throughput but may increase waiting time before processing begins.

**Batching trade-off simulator**

Batch size

**20 items**

Arrival rate

**1000 items/s**

Service capacity

# **5,000**

items/s

Average batch-fill wait

# **9.50 ms**

Batch service time

## **4.00 ms**

Fill wait + service

## **13.50 ms**



Assumes 2 ms fixed overhead, 0.1 ms per item, regular arrivals, full batches and no additional queueing. This is a mathematical illustration, not a benchmark.

Batching is common in database group commit, Kafka producers, bulk ingestion, network transmission, GPU inference and analytical execution.

## **6.3. Consistency versus availability**

Consider two database replicas separated by a network partition.

If both replicas independently authorize an $80 withdrawal against the same $100 balance, the global financial invariant may be violated.

A system preserving linearizable account operations may need to reject or delay operations on a partitioned replica.

The CAP theorem concerns the impossibility of simultaneously guaranteeing linearizable consistency and availability as formally defined during a network partition.

It does not mean that every system permanently chooses only two of three properties.

For banking, different operations can use different consistency guarantees.

| Operation                    | Candidate consistency requirement              |
| ---------------------------- | ---------------------------------------------- |
| Authorize debit              | Strong coordination over authoritative balance |
| Post financial transfer      | Atomic transaction                             |
| Display marketing content    | Eventual consistency acceptable                |
| Generate analytics dashboard | Bounded or eventual staleness                  |
| Send transfer notification   | Asynchronous delivery                          |
| Read account after transfer  | Read-your-writes or stronger guarantee         |

## **6.4. Durability versus performance**

\#chatgpt-mermaid-\_r_b4v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b4v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b4v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b4v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b4v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b4v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b4v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b4v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b4v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b4v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b4v\_ p{margin:0;}#chatgpt-mermaid-\_r_b4v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b4v\_ .label text,#chatgpt-mermaid-\_r_b4v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .node rect,#chatgpt-mermaid-\_r_b4v\_ .node circle,#chatgpt-mermaid-\_r_b4v\_ .node ellipse,#chatgpt-mermaid-\_r_b4v\_ .node polygon,#chatgpt-mermaid-\_r_b4v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .rough-node .label text,#chatgpt-mermaid-\_r_b4v\_ .node .label text,#chatgpt-mermaid-\_r_b4v\_ .image-shape .label,#chatgpt-mermaid-\_r_b4v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b4v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .rough-node .label,#chatgpt-mermaid-\_r_b4v\_ .node .label,#chatgpt-mermaid-\_r_b4v\_ .image-shape .label,#chatgpt-mermaid-\_r_b4v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b4v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b4v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b4v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b4v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b4v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b4v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b4v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b4v\_ .icon-shape,#chatgpt-mermaid-\_r_b4v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b4v\_ .icon-shape p,#chatgpt-mermaid-\_r_b4v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b4v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b4v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b4v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b4v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b4v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b4v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b4v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b4v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b4v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b4v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b4v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b4v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b4v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b4v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b4v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .node rect,#chatgpt-mermaid-\_r_b4v\_ .node circle,#chatgpt-mermaid-\_r_b4v\_ .node ellipse,#chatgpt-mermaid-\_r_b4v\_ .node polygon,#chatgpt-mermaid-\_r_b4v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b4v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b4v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b4v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b4v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b4v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ApplicationDatabase transactionTransaction log bufferDurable log storageCommit acknowledgement

Durable commit normally requires the relevant transaction log records to reach the durability boundary defined by the database configuration.

Potential performance mechanisms include group commit, asynchronous replication, log buffering and faster storage.

| Strategy                 | Benefit                                                              | Cost or limitation                          |
| ------------------------ | -------------------------------------------------------------------- | ------------------------------------------- |
| Durable local commit     | Protects acknowledged transactions against supported crash scenarios | Log-flush latency                           |
| Group commit             | Amortizes flush overhead                                             | Potential batching delay                    |
| Asynchronous replication | Lower primary commit latency                                         | Replica lag and possible failover data loss |
| Synchronous replication  | Stronger acknowledged-data protection under defined failures         | Network and replica dependency              |
| Delayed durability       | Higher throughput in some workloads                                  | Acknowledged transactions may be lost       |

A bank should not weaken durability merely to improve a benchmark.

The durability mechanism must satisfy the agreed financial loss and recovery requirements.

## **6.5. Security versus usability**

Security controls consume resources and may introduce user friction.

| Control                    | Security benefit                       | Potential cost                         |
| -------------------------- | -------------------------------------- | -------------------------------------- |
| Multifactor authentication | Reduces account takeover risk          | Additional user interaction            |
| Short token lifetime       | Limits exposure duration               | More token refresh operations          |
| Step-up authentication     | Protects sensitive transactions        | Transfer friction                      |
| Rate limiting              | Reduces abuse                          | Legitimate requests may be throttled   |
| Encryption                 | Protects confidentiality               | Key management and processing overhead |
| Dual approval              | Reduces unauthorized high-risk actions | Longer processing time                 |

A risk-based architecture can apply stronger controls to higher-risk operations rather than imposing identical friction everywhere.

## **6.6. Cost versus reliability**

For two independent replicas, each with availability \\(A\\), assuming perfect failover and either replica can serve:

\\[ A\_{parallel}=1-(1-A)^2 \\]

If:

\\[ A=0.99 \\]

Then:

\\[ A\_{parallel}=0.9999 \\]

This is an idealized result.

Real systems have shared dependencies, correlated failures, failover delays and operational errors.

Adding replicas does not eliminate a shared database, identity provider or network failure domain.

## **6.7. Coupling versus cohesion**

High cohesion means that responsibilities within a module belong together.

Low coupling means that modules depend on each other as little as practical.

\#chatgpt-mermaid-\_r_b56\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b56\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b56\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b56\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b56\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b56\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b56\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b56\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b56\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b56\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b56\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b56\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b56\_ p{margin:0;}#chatgpt-mermaid-\_r_b56\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b56\_ .label text,#chatgpt-mermaid-\_r_b56\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .node rect,#chatgpt-mermaid-\_r_b56\_ .node circle,#chatgpt-mermaid-\_r_b56\_ .node ellipse,#chatgpt-mermaid-\_r_b56\_ .node polygon,#chatgpt-mermaid-\_r_b56\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .rough-node .label text,#chatgpt-mermaid-\_r_b56\_ .node .label text,#chatgpt-mermaid-\_r_b56\_ .image-shape .label,#chatgpt-mermaid-\_r_b56\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b56\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .rough-node .label,#chatgpt-mermaid-\_r_b56\_ .node .label,#chatgpt-mermaid-\_r_b56\_ .image-shape .label,#chatgpt-mermaid-\_r_b56\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b56\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b56\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b56\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b56\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b56\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b56\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b56\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b56\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b56\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b56\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b56\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b56\_ .icon-shape,#chatgpt-mermaid-\_r_b56\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b56\_ .icon-shape p,#chatgpt-mermaid-\_r_b56\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b56\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b56\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b56\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b56\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b56\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b56\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b56\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b56\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b56\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b56\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b56\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b56\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b56\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b56\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b56\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b56\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .node rect,#chatgpt-mermaid-\_r_b56\_ .node circle,#chatgpt-mermaid-\_r_b56\_ .node ellipse,#chatgpt-mermaid-\_r_b56\_ .node polygon,#chatgpt-mermaid-\_r_b56\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b56\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b56\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b56\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b56\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b56\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Transfer APITransfer application moduleFinancial domainPersistence interfaceSQL persistence adapterOutbox interfaceImplements

Introducing interfaces can reduce implementation coupling, but excessive abstractions can increase accidental complexity.

An interface should normally protect a meaningful responsibility, dependency boundary or variation point.

## **6.8. Synchronous versus asynchronous communication**

| Property               | Synchronous                   | Asynchronous                           |
| ---------------------- | ----------------------------- | -------------------------------------- |
| Caller waits           | Usually yes                   | Not necessarily                        |
| Immediate result       | Natural                       | Requires status or correlation         |
| Temporal coupling      | Higher                        | Lower                                  |
| Failure propagation    | More direct                   | Often delayed                          |
| Backpressure           | Immediate or connection-based | Queue-based                            |
| Operational complexity | Often lower initially         | Requires delivery and retry management |
| Duplicate handling     | Sometimes required            | Commonly required                      |
| Consistency            | Not inherently strong         | Not inherently eventual                |

For banking transfers, a hybrid model is often appropriate:

\#chatgpt-mermaid-\_r_b57\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b57\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b57\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b57\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b57\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b57\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b57\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b57\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b57\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b57\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b57\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b57\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b57\_ p{margin:0;}#chatgpt-mermaid-\_r_b57\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b57\_ .label text,#chatgpt-mermaid-\_r_b57\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .node rect,#chatgpt-mermaid-\_r_b57\_ .node circle,#chatgpt-mermaid-\_r_b57\_ .node ellipse,#chatgpt-mermaid-\_r_b57\_ .node polygon,#chatgpt-mermaid-\_r_b57\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .rough-node .label text,#chatgpt-mermaid-\_r_b57\_ .node .label text,#chatgpt-mermaid-\_r_b57\_ .image-shape .label,#chatgpt-mermaid-\_r_b57\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b57\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .rough-node .label,#chatgpt-mermaid-\_r_b57\_ .node .label,#chatgpt-mermaid-\_r_b57\_ .image-shape .label,#chatgpt-mermaid-\_r_b57\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b57\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b57\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b57\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b57\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b57\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b57\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b57\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b57\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b57\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b57\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b57\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b57\_ .icon-shape,#chatgpt-mermaid-\_r_b57\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b57\_ .icon-shape p,#chatgpt-mermaid-\_r_b57\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b57\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b57\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b57\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b57\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b57\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b57\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b57\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b57\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b57\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b57\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b57\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b57\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b57\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b57\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b57\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b57\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .node rect,#chatgpt-mermaid-\_r_b57\_ .node circle,#chatgpt-mermaid-\_r_b57\_ .node ellipse,#chatgpt-mermaid-\_r_b57\_ .node polygon,#chatgpt-mermaid-\_r_b57\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b57\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b57\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b57\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b57\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b57\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CustomerTransfer APIFinancial databaseOutbox dispatcherMessage brokerNotification workerSynchronous requestAtomic transactionCommitted receiptHTTP responsePending event

The financial commit remains synchronous, while noncritical downstream effects can be asynchronous.

# **7. Detailed Algorithms and System Design Methodology**

## **7.1. Complete architecture design process**

A repeatable system design methodology consists of the following stages.

| Stage | Engineering activity           | Output                             |
| ----- | ------------------------------ | ---------------------------------- |
| 1     | Understand business objectives | Business context                   |
| 2     | Identify stakeholders          | Stakeholder concerns               |
| 3     | Establish scope                | System boundary                    |
| 4     | Define functional requirements | Behavioral contracts               |
| 5     | Define quality requirements    | Measurable targets                 |
| 6     | Identify constraints           | Feasibility rules                  |
| 7     | Model workload                 | Traffic and data estimates         |
| 8     | Identify invariants            | Correctness specification          |
| 9     | Explore alternatives           | Candidate architectures            |
| 10    | Eliminate infeasible designs   | Feasible set                       |
| 11    | Evaluate trade-offs            | Decision matrix and risk analysis  |
| 12    | Select architecture            | ADR                                |
| 13    | Develop HLD                    | System and component architecture  |
| 14    | Develop LLD                    | Interfaces, algorithms and schema  |
| 15    | Model failures                 | Recovery and resilience design     |
| 16    | Prototype critical mechanisms  | Experimental implementation        |
| 17    | Verify requirements            | Test and measurement evidence      |
| 18    | Review and refine              | Updated architecture               |
| 19    | Plan rollout                   | Deployment and migration strategy  |
| 20    | Monitor production             | Continuous architecture validation |

The process is iterative rather than strictly sequential.

## **7.2. Candidate elimination algorithm**

```plaintext
INPUT:
    Candidate architectures
    Hard constraints
    Optimization objectives
    Evaluation evidence

FOR each candidate:

    Evaluate mandatory constraints

    IF any mandatory constraint is violated:
        Reject candidate

    ELSE IF mandatory constraint is unverified:
        Mark candidate conditionally feasible

    ELSE:
        Mark candidate verified feasible

FOR each feasible candidate:

    Calculate objective values

    Identify dominated alternatives

    Calculate stakeholder utility

    Evaluate uncertainty and risk

RETURN:
    Feasible alternatives
    Pareto frontier
    Decision rationale
    Unverified assumptions
```

An important distinction is between:

- A design that is known to satisfy a requirement.
- A design that is expected to satisfy a requirement.
- A design that is known to violate a requirement.

Unknown must not silently be treated as verified.

## **7.3. Bottleneck identification**

For a sequential processing pipeline with stage capacities:

\\[ C_1,C_2,\ldots,C_n \\]

The maximum steady-state throughput is bounded by:

\\[ C\_{system}\leq\min(C_1,C_2,\ldots,C_n) \\]

For example:

**Illustrative processing capacities**

API gateway

3,000 ops/s

Application tier

1,800 ops/s

Database transactions

650 ops/s

Outbox dispatcher

1,200 ops/s

The synchronous transfer path is bounded by the database's 650 TPS capacity. The asynchronous dispatcher has a separate backlog-stability requirement.

Increasing application capacity from 1,800 to 3,600 requests per second does not remove the database bottleneck.

## **7.4. Architecture refinement algorithm**

```plaintext
REPEAT:

    Measure the current system

    Identify the violated requirement

    Identify the responsible bottleneck

    Form a testable hypothesis

    Propose the smallest sufficient change

    Predict side effects

    Execute controlled experiments

    Verify correctness and quality attributes

    Compare results with baseline

    Accept or reject the change

UNTIL:
    Requirements are satisfied
    OR constraints require renegotiation
```

This process prevents premature optimization and technology-driven redesign.

# **8. Visual Architecture Models and Decision Flows**

## **8.1. Centralized architecture**

\#chatgpt-mermaid-\_r_b63\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b63\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b63\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b63\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b63\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b63\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b63\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b63\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b63\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b63\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b63\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b63\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b63\_ p{margin:0;}#chatgpt-mermaid-\_r_b63\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b63\_ .label text,#chatgpt-mermaid-\_r_b63\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .node rect,#chatgpt-mermaid-\_r_b63\_ .node circle,#chatgpt-mermaid-\_r_b63\_ .node ellipse,#chatgpt-mermaid-\_r_b63\_ .node polygon,#chatgpt-mermaid-\_r_b63\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .rough-node .label text,#chatgpt-mermaid-\_r_b63\_ .node .label text,#chatgpt-mermaid-\_r_b63\_ .image-shape .label,#chatgpt-mermaid-\_r_b63\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b63\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .rough-node .label,#chatgpt-mermaid-\_r_b63\_ .node .label,#chatgpt-mermaid-\_r_b63\_ .image-shape .label,#chatgpt-mermaid-\_r_b63\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b63\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b63\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b63\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b63\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b63\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b63\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b63\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b63\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b63\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b63\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b63\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b63\_ .icon-shape,#chatgpt-mermaid-\_r_b63\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b63\_ .icon-shape p,#chatgpt-mermaid-\_r_b63\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b63\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b63\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b63\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b63\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b63\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b63\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b63\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b63\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b63\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b63\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b63\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b63\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b63\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b63\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b63\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b63\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .node rect,#chatgpt-mermaid-\_r_b63\_ .node circle,#chatgpt-mermaid-\_r_b63\_ .node ellipse,#chatgpt-mermaid-\_r_b63\_ .node polygon,#chatgpt-mermaid-\_r_b63\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b63\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b63\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b63\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b63\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b63\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientsBanking applicationTransfer moduleReporting moduleNotification moduleShared relational database

Advantages include simpler transaction boundaries, fewer network dependencies and easier initial deployment.

Disadvantages include potentially shared failure domains, deployment coupling and resource contention.

## **8.2. Distributed architecture**

\#chatgpt-mermaid-\_r_b6g\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b6g\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b6g\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b6g\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b6g\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b6g\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b6g\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b6g\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b6g\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b6g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6g\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6g\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b6g\_ p{margin:0;}#chatgpt-mermaid-\_r_b6g\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b6g\_ .label text,#chatgpt-mermaid-\_r_b6g\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .node rect,#chatgpt-mermaid-\_r_b6g\_ .node circle,#chatgpt-mermaid-\_r_b6g\_ .node ellipse,#chatgpt-mermaid-\_r_b6g\_ .node polygon,#chatgpt-mermaid-\_r_b6g\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .rough-node .label text,#chatgpt-mermaid-\_r_b6g\_ .node .label text,#chatgpt-mermaid-\_r_b6g\_ .image-shape .label,#chatgpt-mermaid-\_r_b6g\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b6g\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .rough-node .label,#chatgpt-mermaid-\_r_b6g\_ .node .label,#chatgpt-mermaid-\_r_b6g\_ .image-shape .label,#chatgpt-mermaid-\_r_b6g\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b6g\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b6g\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6g\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6g\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b6g\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b6g\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6g\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6g\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b6g\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b6g\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6g\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b6g\_ .icon-shape,#chatgpt-mermaid-\_r_b6g\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b6g\_ .icon-shape p,#chatgpt-mermaid-\_r_b6g\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b6g\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b6g\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6g\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b6g\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b6g\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b6g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b6g\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b6g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b6g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6g\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b6g\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6g\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b6g\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b6g\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b6g\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b6g\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .node rect,#chatgpt-mermaid-\_r_b6g\_ .node circle,#chatgpt-mermaid-\_r_b6g\_ .node ellipse,#chatgpt-mermaid-\_r_b6g\_ .node polygon,#chatgpt-mermaid-\_r_b6g\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b6g\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b6g\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b6g\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b6g\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6g\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ClientsAPI gatewayAccount servicePayment serviceReporting serviceAccount databasePayment databaseReporting databaseMessage brokerNotification service

This architecture introduces independent state ownership, network communication, asynchronous delivery, schema evolution and distributed failure modes.

Independent deployability can be valuable, but it must justify the additional coordination cost.

## **8.3. Modular monolith as an intermediate design**

A modular monolith separates business responsibilities without requiring every module to become a network service.

It can provide an evolutionary path toward selective service extraction when there is sufficient evidence.

## **8.4. Decision flow for service decomposition**

\#chatgpt-mermaid-\_r_b6h\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b6h\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b6h\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b6h\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b6h\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b6h\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b6h\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b6h\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b6h\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b6h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6h\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6h\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b6h\_ p{margin:0;}#chatgpt-mermaid-\_r_b6h\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b6h\_ .label text,#chatgpt-mermaid-\_r_b6h\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .node rect,#chatgpt-mermaid-\_r_b6h\_ .node circle,#chatgpt-mermaid-\_r_b6h\_ .node ellipse,#chatgpt-mermaid-\_r_b6h\_ .node polygon,#chatgpt-mermaid-\_r_b6h\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .rough-node .label text,#chatgpt-mermaid-\_r_b6h\_ .node .label text,#chatgpt-mermaid-\_r_b6h\_ .image-shape .label,#chatgpt-mermaid-\_r_b6h\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b6h\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .rough-node .label,#chatgpt-mermaid-\_r_b6h\_ .node .label,#chatgpt-mermaid-\_r_b6h\_ .image-shape .label,#chatgpt-mermaid-\_r_b6h\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b6h\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b6h\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6h\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6h\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b6h\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b6h\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6h\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6h\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b6h\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b6h\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b6h\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b6h\_ .icon-shape,#chatgpt-mermaid-\_r_b6h\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b6h\_ .icon-shape p,#chatgpt-mermaid-\_r_b6h\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b6h\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b6h\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b6h\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b6h\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b6h\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b6h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b6h\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b6h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b6h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6h\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b6h\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b6h\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b6h\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b6h\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b6h\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b6h\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .node rect,#chatgpt-mermaid-\_r_b6h\_ .node circle,#chatgpt-mermaid-\_r_b6h\_ .node ellipse,#chatgpt-mermaid-\_r_b6h\_ .node polygon,#chatgpt-mermaid-\_r_b6h\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b6h\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b6h\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b6h\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b6h\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b6h\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Candidate business moduleClear responsibility andownership?Improve domain boundariesIndependent scaling ordeployment needed?Keep as internal moduleCan state and invariants beseparated safely?Redesign transaction orownership boundaryOperational benefits justifydistributed complexity?Consider service extractionPrototype and verifyNoYesNoYesNoYesNoYes

This is a decision aid, not a universal rule. Regulatory isolation, team autonomy and technology constraints may also justify decomposition.

# **9. Worked Calculations and Architecture Decision Analysis**

## **9.1. Banking architecture alternatives**

Consider three proposed designs:

| ID | Architecture                                  |
| -- | --------------------------------------------- |
| A  | Modular monolith with relational database     |
| B  | Microservices with separate relational stores |
| C  | Distributed SQL-based financial platform      |

Assume all three are conditionally feasible after preliminary design review. Their actual production feasibility remains unverified.

The following scores are illustrative stakeholder utilities on a 0–100 scale.

| Criterion                         | A  | B  | C  |
| --------------------------------- | -- | -- | -- |
| Financial correctness suitability | 95 | 75 | 90 |
| Performance suitability           | 80 | 85 | 85 |
| Scalability                       | 70 | 95 | 95 |
| Operational simplicity            | 95 | 45 | 60 |
| Cost efficiency                   | 90 | 55 | 50 |
| Modifiability                     | 80 | 90 | 75 |

These scores do not establish measured performance or correctness.

## **9.2. Interactive weighted decision matrix**

**Architecture preference simulator**

Adjust stakeholder priorities. Weights are normalized automatically.

Correctness suitability

30.0%

Performance

20.0%

Scalability

15.0%

Operational simplicity

15.0%

Cost efficiency

10.0%

Modifiability

10.0%

A — Modular monolith

## **86.25**

C — Distributed SQL

## **79.75**

B — Microservices

## **75.00**

Highest modeled utility: **A — Modular monolith**

Reset weights

With the default weights:

\\[ U_A=86.25 \\]

\\[ U_B=75.00 \\]

\\[ U_C=79.75 \\]

Architecture A is preferred under the stated scoring assumptions.

Changing the scalability weight can change the result.

## **9.3. Opportunity cost**

Suppose the organization has eight engineers and a fixed six-month delivery window.

Total engineering capacity:

\\[ 8\times6=48\ engineer\text{-}months \\]

Assume the microservices platform requires 18 engineer-months of additional platform engineering.

Remaining capacity:

\\[ 48-18=30\ engineer\text{-}months \\]

The opportunity cost may include delayed fraud detection, customer features, reconciliation automation or security improvements.

Engineering time is a scarce resource even when infrastructure appears inexpensive.

## **9.4. Total cost of ownership**

A lifecycle TCO model can be expressed as:

\\[ TCO=C\_{initial} +\sum\_{t=1}^{T} (C\_{infra,t}+C\_{ops,t}+C\_{maintenance,t} +C\_{license,t}+C\_{risk,t}) +C\_{exit} \\]

For longer time horizons, discounted cash flows can be used:

\\[ PV=C_0+\sum\_{t=1}^{T}\frac{C_t}{(1+r)^t} \\]

Where \\(r\\) is the assumed discount rate.

### **Illustrative three-year comparison**

| Cost category         | Modular monolith | Microservices |
| --------------------- | ---------------- | ------------- |
| Initial engineering   | $180,000         | $300,000      |
| Annual infrastructure | $72,000          | $120,000      |
| Annual operations     | $90,000          | $180,000      |
| Annual maintenance    | $60,000          | $100,000      |
| Three-year TCO        | $846,000         | $1,500,000    |

Difference:

\\[ 1,500,000-846,000=654,000 \\]

Modular monolith

Microservices

$0$150K$300K$450KInitialYear 1Year 2Year 3

These figures are invented planning assumptions, not cloud-provider quotations or universal architecture cost differences.

## **9.5. Interactive lifecycle cost model**

**Architecture TCO calculator**

Planning horizon

**3 years**

**Architecture A**

Monthly infrastructure ($)

Annual operations and maintenance ($)

Initial engineering: $180,000

**Architecture B**

Monthly infrastructure ($)

Annual operations and maintenance ($)

Initial engineering: $300,000

Architecture A TCO

# **$846,000**

Architecture B TCO

# **$1,500,000**

Absolute cost difference

**$654,000**

Undiscounted model excluding inflation, migration, licensing, revenue impact and incident losses unless included in the entered costs.

# **10. Architectural Alternatives and Trade-off Analysis**

## **10.1. Monolith versus modular monolith versus microservices**

| Characteristic           | Monolith                       | Modular monolith               | Microservices                  |
| ------------------------ | ------------------------------ | ------------------------------ | ------------------------------ |
| Deployable units         | One                            | One                            | Multiple                       |
| Internal boundaries      | Variable                       | Explicit                       | Network and service boundaries |
| Local transactions       | Straightforward                | Straightforward                | Limited to local ownership     |
| Independent deployment   | Limited                        | Limited                        | Possible                       |
| Independent scaling      | Limited                        | Limited                        | Possible                       |
| Network overhead         | Low                            | Low                            | Higher                         |
| Observability complexity | Lower                          | Lower                          | Higher                         |
| Distributed consistency  | Usually unnecessary internally | Usually unnecessary internally | Often required                 |
| Team autonomy            | Variable                       | Moderate                       | Potentially high               |
| Operational burden       | Lower                          | Lower to moderate              | Higher                         |

Microservices are not inherently superior to monoliths.

The appropriate architecture depends on the workload, organizational structure, transaction boundaries and operational capabilities.

## **10.2. Relational versus nonrelational storage**

| Property                | Relational database                        | Nonrelational database                                                  |
| ----------------------- | ------------------------------------------ | ----------------------------------------------------------------------- |
| Data model              | Tables and relationships                   | Document, key-value, graph or other models                              |
| Constraints             | Commonly declarative                       | Varies substantially                                                    |
| Transactions            | Mature multi-row support in many engines   | Engine-specific                                                         |
| Query flexibility       | SQL and relational operations              | Model-specific                                                          |
| Horizontal distribution | Engine-dependent                           | Often a design focus                                                    |
| Schema                  | Explicit schema                            | Flexible or explicit, depending on engine                               |
| Suitable workloads      | Financial transactions, relational queries | Specialized access patterns, flexible documents, large-scale key access |

A NoSQL database is not necessarily nontransactional. A relational database is not necessarily limited to one machine.

Storage selection should follow access patterns, consistency requirements, data ownership and operational constraints.

### **Banking storage allocation**

| Workload                       | Candidate technology        |
| ------------------------------ | --------------------------- |
| Authoritative financial ledger | SQL Server or PostgreSQL    |
| Account balance projection     | Relational database         |
| Ephemeral cache                | Redis                       |
| Financial event transport      | Azure Service Bus or Kafka  |
| Document archive               | Object storage              |
| Analytical processing          | Databricks lakehouse        |
| Transaction search             | Search engine, if justified |

Each additional storage system creates another data lifecycle, security boundary, failure mode and reconciliation obligation.

## **10.3. Build versus buy**

| Criterion               | Build internally    | Buy or managed service   |
| ----------------------- | ------------------- | ------------------------ |
| Customization           | High                | Product-dependent        |
| Initial engineering     | Often high          | Often lower              |
| Operational ownership   | Internal            | Shared or vendor-managed |
| Vendor lock-in          | Potentially lower   | Potentially higher       |
| Time to market          | Often slower        | Potentially faster       |
| Specialized expertise   | Required internally | Partly provided          |
| Security responsibility | Internal            | Shared responsibility    |
| Long-term economics     | Workload-dependent  | Pricing-dependent        |

For a banking platform, building custom financial domain logic may be necessary.

Building a custom general-purpose message broker, identity provider or database engine is usually harder to justify when established alternatives satisfy the requirements.

## **10.4. Reversible versus irreversible decisions**

| Decision                               | Typical reversibility |
| -------------------------------------- | --------------------- |
| Logging library                        | High                  |
| Internal method name                   | High                  |
| Cache TTL                              | High                  |
| Replica count                          | High                  |
| Public API contract                    | Moderate to low       |
| Database schema used by many consumers | Moderate to low       |
| Financial ledger semantics             | Low                   |
| Data residency strategy                | Low                   |
| Cross-region transaction architecture  | Low                   |

Reversibility is not binary. It depends on migration cost, data volume, compatibility obligations and organizational dependencies.

The more difficult a decision is to reverse, the stronger the required evidence should be.

## **10.5. Technical debt**

Technical debt can be modeled as a present saving that creates future engineering costs.

\\[ DebtCost(T)=RemediationCost+ \sum\_{t=1}^{T}ExtraMaintenanceCost_t \\]

Suppose a shortcut saves 10 engineering days now but creates two extra maintenance days each month.

After six months:

\\[ ExtraCost=2\times6=12\ days \\]

The accumulated maintenance cost has already exceeded the initial saving, excluding remediation.

Not every shortcut is bad. Deliberate debt may be rational when its business benefit exceeds its lifecycle cost and its risk is controlled.

## **10.6. Evolutionary architecture**

Evolutionary architecture supports guided, incremental change.

A possible banking evolution is:

\#chatgpt-mermaid-\_r_b8c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b8c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b8c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b8c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b8c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b8c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b8c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b8c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b8c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b8c\_ p{margin:0;}#chatgpt-mermaid-\_r_b8c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b8c\_ .label text,#chatgpt-mermaid-\_r_b8c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .node rect,#chatgpt-mermaid-\_r_b8c\_ .node circle,#chatgpt-mermaid-\_r_b8c\_ .node ellipse,#chatgpt-mermaid-\_r_b8c\_ .node polygon,#chatgpt-mermaid-\_r_b8c\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .rough-node .label text,#chatgpt-mermaid-\_r_b8c\_ .node .label text,#chatgpt-mermaid-\_r_b8c\_ .image-shape .label,#chatgpt-mermaid-\_r_b8c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b8c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .rough-node .label,#chatgpt-mermaid-\_r_b8c\_ .node .label,#chatgpt-mermaid-\_r_b8c\_ .image-shape .label,#chatgpt-mermaid-\_r_b8c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b8c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b8c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b8c\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b8c\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8c\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b8c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b8c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b8c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b8c\_ .icon-shape,#chatgpt-mermaid-\_r_b8c\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b8c\_ .icon-shape p,#chatgpt-mermaid-\_r_b8c\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b8c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b8c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b8c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b8c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b8c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b8c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b8c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b8c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b8c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b8c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b8c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b8c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .node rect,#chatgpt-mermaid-\_r_b8c\_ .node circle,#chatgpt-mermaid-\_r_b8c\_ .node ellipse,#chatgpt-mermaid-\_r_b8c\_ .node polygon,#chatgpt-mermaid-\_r_b8c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b8c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b8c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b8c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b8c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b8c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Modular monolith andrelational databaseHorizontally scaled APIAsynchronous outbox andnotificationsSeparate reporting workloadSelective service extractionPartitioned or distributedfinancial architecture

These are possible stages, not mandatory steps.

A system may remain at an earlier stage indefinitely if it continues to satisfy business requirements.

# **11. Performance, Scalability and Capacity Modeling**

Architecture alternatives must be evaluated against a realistic workload model. Otherwise, the architect cannot determine whether additional infrastructure or complexity is justified.

## **11.1. Banking workload assumptions**

For our consolidated banking case study, assume the following initial requirements.

| Parameter                      | Planning assumption |
| ------------------------------ | ------------------- |
| Registered customers           | 5 million           |
| Daily active customers         | 500,000             |
| Daily committed transfers      | 2 million           |
| Daily balance inquiries        | 20 million          |
| Peak-to-average traffic factor | 10                  |
| Annual transaction growth      | 30%                 |
| Financial record retention     | 7 years             |
| Target transfer p95 latency    | 200 ms              |
| Monthly availability objective | 99.95%              |
| Regional disaster RPO          | 5 minutes           |
| Regional disaster RTO          | 30 minutes          |

The retention period, workload and recovery objectives are hypothetical business requirements, not verified regulatory obligations.

## **11.2. Average and peak throughput**

There are 86,400 seconds in a day.

Average transfer throughput:

\\[ \lambda\_{transfer}= \frac{2,000,000}{86,400} =23.15\ TPS \\]

Estimated peak:

\\[ 23.15\times10=231.48\ TPS \\]

Average balance inquiry throughput:

\\[ \lambda\_{read}= \frac{20,000,000}{86,400} =231.48\ RPS \\]

Estimated peak:

\\[ 231.48\times10=2314.81\ RPS \\]

Combined estimated peak:

\\[ 231.48+2314.81=2546.29\ RPS \\]

This assumes that the two workloads reach their estimated peaks simultaneously.

## **11.3. Growth forecasting**

With annual growth rate \\(g\\):

\\[ V_t=V_0(1+g)^t \\]

At 30% annual growth:

| Year | Daily transfers | Estimated peak TPS |
| ---- | --------------- | ------------------ |
| 0    | 2,000,000       | 231                |
| 1    | 2,600,000       | 301                |
| 2    | 3,380,000       | 391                |
| 3    | 4,394,000       | 509                |
| 4    | 5,712,200       | 661                |
| 5    | 7,425,860       | 859                |

Projected peak TPSIllustrative database capacity70% utilization threshold

02505007501KYear 0Year 1Year 2Year 3Year 4Year 5

If the database can sustain 650 TPS under the required mixed workload and latency conditions, a 70% utilization planning threshold would be exceeded during Year 3.

This provides a possible capacity review trigger, rather than an immediate justification for distributed SQL.

## **11.4. Interactive capacity planning model**

**Banking transaction capacity planner**

Daily transfers

**2,000,000**

Annual growth

**30%**

Peak traffic factor

**10×**

Database capacity

**650 TPS**

Target utilization

**70%**

Current peak demand

# **231 TPS**

Year 5 peak demand

# **859 TPS**

Planning threshold exceeded

**Year 3**

Modeled capacity exceeded

**Year 4**

Constant annual growth and fixed peak factor. Database capacity must be established experimentally with representative reads, writes, contention and durability settings.

## **11.5. Application replica estimation**

Suppose a load test establishes that one application instance supports 800 mixed requests per second while satisfying the latency target.

At a target utilization of 70%:

\\[ C\_{usable}=800\times0.7=560\ RPS \\]

For estimated peak demand of 2,546.29 RPS:

\\[ N=\left\lceil\frac{2546.29}{560}\right\rceil=5 \\]

To tolerate one instance failure while remaining within the utilization target:

\\[ N\_{deployed}=5+1=6 \\]

This is an N+1 capacity model.

It assumes reasonably balanced traffic, independent instance capacity and sufficient downstream resources.

## **11.6. Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where \\(L\\) is average in-flight work, \\(\lambda\\) is throughput and \\(W\\) is average time in the system.

At 500 transfers per second and an average response time of 100 ms:

\\[ L=500\times0.1=50 \\]

Approximately 50 transfers are in flight on average.

This is not necessarily the number of database connections required. Connections may be occupied for only part of the request lifetime.

## **11.7. Database connection pool trade-offs**

A larger connection pool does not necessarily increase throughput.

\#chatgpt-mermaid-\_r_b9b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b9b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b9b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b9b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b9b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b9b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b9b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b9b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b9b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b9b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b9b\_ p{margin:0;}#chatgpt-mermaid-\_r_b9b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b9b\_ .label text,#chatgpt-mermaid-\_r_b9b\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .node rect,#chatgpt-mermaid-\_r_b9b\_ .node circle,#chatgpt-mermaid-\_r_b9b\_ .node ellipse,#chatgpt-mermaid-\_r_b9b\_ .node polygon,#chatgpt-mermaid-\_r_b9b\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .rough-node .label text,#chatgpt-mermaid-\_r_b9b\_ .node .label text,#chatgpt-mermaid-\_r_b9b\_ .image-shape .label,#chatgpt-mermaid-\_r_b9b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b9b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .rough-node .label,#chatgpt-mermaid-\_r_b9b\_ .node .label,#chatgpt-mermaid-\_r_b9b\_ .image-shape .label,#chatgpt-mermaid-\_r_b9b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b9b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b9b\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9b\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9b\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b9b\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b9b\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9b\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b9b\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b9b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b9b\_ .icon-shape,#chatgpt-mermaid-\_r_b9b\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b9b\_ .icon-shape p,#chatgpt-mermaid-\_r_b9b\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b9b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b9b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b9b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b9b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b9b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b9b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b9b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b9b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b9b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b9b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .node rect,#chatgpt-mermaid-\_r_b9b\_ .node circle,#chatgpt-mermaid-\_r_b9b\_ .node ellipse,#chatgpt-mermaid-\_r_b9b\_ .node polygon,#chatgpt-mermaid-\_r_b9b\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b9b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b9b\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b9b\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b9b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming requestsApplication workersConnection poolDatabase executionCPU, locks and storage

An excessively large pool can transfer queueing from the application into the database, increasing lock contention, memory consumption and tail latency.

Connection pool sizing should consider database concurrency capacity, transaction duration, workload composition and the total number of application replicas.

For six application replicas with a maximum pool size of 100:

\\[ Connections\_{potential}=6\times100=600 \\]

This must be evaluated against the database's actual resource limits.

## **11.8. Storage estimation**

Assume each committed transfer produces the following logical records.

| Record              | Estimated bytes |
| ------------------- | --------------- |
| Transfer record     | 200             |
| Two journal entries | 240             |
| Idempotency record  | 160             |
| Outbox event        | 500             |
| Total               | 1,100           |

Daily logical data:

\\[ 2,000,000\times1100=2.2\ GB \\]

Annual logical data:

\\[ 2.2\times365=803\ GB \\]

Seven years without growth:

\\[ 803\times7=5621\ GB \\]

With 30% annual growth:

\\[ S_7=803\sum\_{i=0}^{6}1.3^i \\]

\\[ S_7\approx14.12\ TB \\]

This excludes account records, indexes, transaction logs, backups, replicas, page overhead and compression.

It also assumes all four record types share the same retention period. In practice, outbox and idempotency retention may differ substantially from financial journal retention.

## **11.9. Outbox backlog capacity**

Suppose the notification broker is unavailable for 30 minutes while transfers continue at 500 TPS.

\\[ Backlog=500\times1800=900,000 \\]

After recovery, assume the dispatcher processes 1,200 events per second while new events continue arriving at 500 per second.

\\[ NetDrainRate=1200-500=700 \\]

\\[ RecoveryTime=\frac{900,000}{700} =1285.71\ seconds \\]

Approximately 21.43 minutes are required to clear the backlog.

If processing capacity is less than or equal to the arrival rate, the backlog cannot drain under sustained traffic.

## **11.10. Queueing and utilization**

Under an idealized M/M/1 queue:

\\[ W=\frac{1}{\mu-\lambda} \\]

For a service rate of 1,000 operations per second:

| Arrival rate | Utilization | Mean time in system |
| ------------ | ----------- | ------------------- |
| 100/s        | 10%         | 1.11 ms             |
| 500/s        | 50%         | 2 ms                |
| 700/s        | 70%         | 3.33 ms             |
| 900/s        | 90%         | 10 ms               |
| 950/s        | 95%         | 20 ms               |
| 990/s        | 99%         | 100 ms              |

0 ms30 ms60 ms90 ms120 ms1035608599

The M/M/1 model assumes Poisson arrivals, exponentially distributed service times, one server and a stable arrival rate below service capacity.

Real databases do not necessarily satisfy these assumptions. We will investigate queueing models in Phase 02 and Phase 08.

# **12. Correctness, Consistency and Architectural Fitness Functions**

## **12.1. Correctness as a feasibility constraint**

Financial correctness is not an optimization preference.

Define the state of a simplified closed banking system:

\\[ S=(B,J,R,O) \\]

Where:

- \\(B\\): account balances.
- \\(J\\): financial journal.
- \\(R\\): committed request receipts.
- \\(O\\): recorded outbox events.

A transfer is a state transition:

\\[ T(S,c)\rightarrow S' \\]

For a valid internal transfer of amount \\(a\\):

\\[ B'\_s=B_s-a \\]

\\[ B'\_d=B_d+a \\]

## **12.2. Required financial invariants**

| ID    | Invariant                                                                                      |
| ----- | ---------------------------------------------------------------------------------------------- |
| INV01 | No account becomes negative when overdrafts are prohibited                                     |
| INV02 | Internal transfers conserve the total balance                                                  |
| INV03 | Each committed transfer produces exactly two matching journal entries in this simplified model |
| INV04 | The signed journal entries for each transfer sum to zero                                       |
| INV05 | A successfully committed idempotency key identifies one financial effect                       |
| INV06 | Rejected transfers do not modify financial state                                               |
| INV07 | Financial state and its outbox record commit atomically                                        |
| INV08 | Unauthorized principals cannot initiate financial effects                                      |

Conservation:

\\[ \sum_i B'\_i=\sum_i B_i \\]

Balanced journal:

\\[ \sum\_{e\in Journal(t)}e.Amount=0 \\]

Successful-request idempotency:

\\[ T(T(S,c),c)=T(S,c) \\]

The idempotency equation concerns the resulting financial state for a matching successfully committed request.

A rejected request may be reevaluated later if its rejection is not persisted as a terminal result.

## **12.3. Architecture fitness functions**

An architecture fitness function evaluates whether an architectural characteristic remains within an acceptable boundary.

The concept is particularly associated with evolutionary architecture.

| Architectural characteristic | Example fitness function                            |
| ---------------------------- | --------------------------------------------------- |
| Dependency direction         | No domain-to-infrastructure dependency              |
| Financial correctness        | Journal reconciliation returns zero violations      |
| Performance                  | p95 latency satisfies target under defined workload |
| Reliability                  | Recovery exercise satisfies RTO                     |
| Security                     | No unapproved public database endpoints             |
| API compatibility            | No breaking contract changes                        |
| Maintainability              | Module dependency graph remains acyclic             |
| Cost efficiency              | Cost per successful transfer remains within budget  |
| Observability                | Required operations emit correlated telemetry       |

## **12.4. Types of fitness functions**

| Type       | Description                                     |
| ---------- | ----------------------------------------------- |
| Static     | Evaluates source code or configuration          |
| Dynamic    | Evaluates running software                      |
| Atomic     | Evaluates one architectural characteristic      |
| Holistic   | Evaluates interactions between characteristics  |
| Continuous | Executes repeatedly through CI/CD or monitoring |
| Triggered  | Executes during specific reviews or events      |

A dependency test may run on every pull request. A disaster recovery exercise may run periodically in an isolated environment.

## **12.5. Dependency graph fitness function**

Let:

\\[ G=(V,E) \\]

Where \\(V\\) represents components and \\(E\\) represents directed dependencies.

Let \\(E\_{allowed}\\) be the approved dependency relationships.

The architecture conforms if:

\\[ E\_{actual}\subseteq E\_{allowed} \\]

Violations are:

\\[ E\_{violations}=E\_{actual}\setminus E\_{allowed} \\]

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

assert not violations, (
    f"Forbidden dependencies: {violations}"
)
```

This example intentionally fails because the domain depends on infrastructure.

A real implementation should extract actual dependencies from source code, compiled assemblies or build metadata rather than maintaining a manually entered graph.

## **12.6. Fitness functions in CI/CD**

\#chatgpt-mermaid-\_r_b9v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_b9v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b9v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_b9v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_b9v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_b9v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_b9v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_b9v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_b9v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_b9v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_b9v\_ p{margin:0;}#chatgpt-mermaid-\_r_b9v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_b9v\_ .label text,#chatgpt-mermaid-\_r_b9v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .node rect,#chatgpt-mermaid-\_r_b9v\_ .node circle,#chatgpt-mermaid-\_r_b9v\_ .node ellipse,#chatgpt-mermaid-\_r_b9v\_ .node polygon,#chatgpt-mermaid-\_r_b9v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .rough-node .label text,#chatgpt-mermaid-\_r_b9v\_ .node .label text,#chatgpt-mermaid-\_r_b9v\_ .image-shape .label,#chatgpt-mermaid-\_r_b9v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_b9v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .rough-node .label,#chatgpt-mermaid-\_r_b9v\_ .node .label,#chatgpt-mermaid-\_r_b9v\_ .image-shape .label,#chatgpt-mermaid-\_r_b9v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_b9v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_b9v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_b9v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b9v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_b9v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_b9v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_b9v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_b9v\_ .icon-shape,#chatgpt-mermaid-\_r_b9v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_b9v\_ .icon-shape p,#chatgpt-mermaid-\_r_b9v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_b9v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_b9v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_b9v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_b9v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_b9v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_b9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_b9v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_b9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_b9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_b9v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_b9v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b9v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_b9v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_b9v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_b9v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .node rect,#chatgpt-mermaid-\_r_b9v\_ .node circle,#chatgpt-mermaid-\_r_b9v\_ .node ellipse,#chatgpt-mermaid-\_r_b9v\_ .node polygon,#chatgpt-mermaid-\_r_b9v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_b9v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_b9v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_b9v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_b9v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_b9v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Source code changeBuildUnit and contract testsArchitecture dependencytestsSecurity and schema checksIntegration testsControlled performance testsMandatory gates passed?Deployment approvalReject or investigateCanary and productionmonitoringYesNo

Performance fitness functions require particular care because shared CI environments can introduce measurement noise.

Correctness assertions should normally be deterministic. Performance regression gates require controlled workloads, representative environments and statistically meaningful comparisons.

# **13. Failure Scenarios, Reliability, Security and Risk Analysis**

## **13.1. Risk as an engineering variable**

A simplified quantitative risk model is:

\\[ ExpectedLoss=P(Failure)\times Impact \\]

For multiple scenarios:

\\[ E[L]=\sum_i P_iL_i \\]

This expression requires appropriately defined scenarios and probabilities.

## **13.2. Illustrative annual risk analysis**

| Risk                   | Assumed annual probability | Financial impact | Expected annual loss |
| ---------------------- | -------------------------- | ---------------- | -------------------- |
| Major database outage  | 5%                         | $200,000         | $10,000              |
| Reconciliation failure | 2%                         | $500,000         | $10,000              |
| Credential compromise  | 1%                         | $2,000,000       | $20,000              |
| Broker outage          | 20%                        | $10,000          | $2,000               |

Illustrative total:

\\[ E[L]=42,000 \\]

These probabilities and impacts are invented for teaching purposes.

Expected loss does not fully capture catastrophic risk, regulatory exposure, reputational damage or organizational risk tolerance.

A low-probability event may still require mandatory prevention controls.

## **13.3. Failure Mode and Effects Analysis — FMEA**

| Failure mode               | Effect                             | Detection                           | Mitigation                        |
| -------------------------- | ---------------------------------- | ----------------------------------- | --------------------------------- |
| API process crash          | Interrupted request                | Health checks and telemetry         | Replica failover                  |
| Database deadlock          | Transaction aborted                | Database diagnostics                | Ordered locking and bounded retry |
| Database unavailable       | Financial operations cannot commit | Connection errors                   | Fail closed and recover           |
| Response lost after commit | Unknown client outcome             | Timeout and receipt lookup          | Idempotent replay                 |
| Broker unavailable         | Notification delay                 | Outbox backlog metrics              | Durable outbox and retry          |
| Duplicate event            | Repeated downstream processing     | Consumer deduplication              | Stable event identifier           |
| Region outage              | Service interruption               | External monitoring                 | Disaster recovery plan            |
| Unauthorized request       | Potential financial loss           | Security telemetry                  | Authentication and authorization  |
| Data corruption            | Incorrect financial state          | Reconciliation and integrity checks | Recovery and investigation        |

A common FMEA scoring method uses:

\\[ RPN=Severity\times Occurrence\times Detection \\]

Risk priority numbers are ordinal prioritization aids, not precise probabilities or monetary loss estimates.

## **13.4. Fault tree analysis**

\#chatgpt-mermaid-\_r_ba0\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ba0\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ba0\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ba0\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ba0\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ba0\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ba0\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ba0\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ba0\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ba0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba0\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba0\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ba0\_ p{margin:0;}#chatgpt-mermaid-\_r_ba0\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ba0\_ .label text,#chatgpt-mermaid-\_r_ba0\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .node rect,#chatgpt-mermaid-\_r_ba0\_ .node circle,#chatgpt-mermaid-\_r_ba0\_ .node ellipse,#chatgpt-mermaid-\_r_ba0\_ .node polygon,#chatgpt-mermaid-\_r_ba0\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .rough-node .label text,#chatgpt-mermaid-\_r_ba0\_ .node .label text,#chatgpt-mermaid-\_r_ba0\_ .image-shape .label,#chatgpt-mermaid-\_r_ba0\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ba0\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .rough-node .label,#chatgpt-mermaid-\_r_ba0\_ .node .label,#chatgpt-mermaid-\_r_ba0\_ .image-shape .label,#chatgpt-mermaid-\_r_ba0\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ba0\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ba0\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba0\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba0\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ba0\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ba0\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba0\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba0\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ba0\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ba0\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba0\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ba0\_ .icon-shape,#chatgpt-mermaid-\_r_ba0\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ba0\_ .icon-shape p,#chatgpt-mermaid-\_r_ba0\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ba0\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ba0\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba0\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ba0\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ba0\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ba0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ba0\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ba0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ba0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba0\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ba0\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba0\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ba0\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ba0\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ba0\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ba0\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .node rect,#chatgpt-mermaid-\_r_ba0\_ .node circle,#chatgpt-mermaid-\_r_ba0\_ .node ellipse,#chatgpt-mermaid-\_r_ba0\_ .node polygon,#chatgpt-mermaid-\_r_ba0\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ba0\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ba0\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ba0\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ba0\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba0\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incorrect financial outcomeDuplicate financial effectUnauthorized financial effectPartial financial commitIncorrect amountMissing idempotencyAuthorization failureBroken transaction boundaryValidation or arithmeticdefect

Fault trees identify combinations of failures that can produce an unacceptable outcome.

For independent events:

\\[ P(A\cap B)=P(A)P(B) \\]

\\[ P(A\cup B)=P(A)+P(B)-P(A\cap B) \\]

Independence must not be assumed automatically. A deployment defect, shared identity system or regional outage may cause correlated failures.

## **13.5. Availability and error budgets**

For a time-based availability objective of 99.95% over 30 days:

\\[ Budget=30\times24\times60\times(1-0.9995) \\]

\\[ Budget=21.6\ minutes \\]

| Availability objective | Downtime budget per 30 days |
| ---------------------- | --------------------------- |
| 99%                    | 7 hours 12 minutes          |
| 99.9%                  | 43.2 minutes                |
| 99.95%                 | 21.6 minutes                |
| 99.99%                 | 4.32 minutes                |
| 99.999%                | 25.92 seconds               |

For request-based SLOs, the error budget is instead based on eligible request counts and unsuccessful outcomes.

## **13.6. Reliability of serial dependencies**

Suppose the transfer path requires three independently available components:

- Gateway: 99.99%.
- Application: 99.99%.
- Database: 99.95%.

Under a simplified independent serial model:

\\[ A\_{system}=0.9999^2\times0.9995 \\]

\\[ A\_{system}\approx99.9300\\% \\]

The resulting architecture would not satisfy a 99.95% system availability objective under this model.

Component availability objectives cannot simply be copied from the system-level target.

## **13.7. RPO and RTO trade-offs**

| Recovery strategy  | Potential RPO       | Potential RTO     | Relative cost   |
| ------------------ | ------------------- | ----------------- | --------------- |
| Backup and restore | Larger              | Longer            | Lower           |
| Pilot light        | Workload-dependent  | Moderate to long  | Low to moderate |
| Warm standby       | Smaller             | Moderate          | Moderate        |
| Hot standby        | Smaller             | Shorter           | Higher          |
| Active-active      | Mechanism-dependent | Potentially short | High            |

RPO and RTO depend on replication semantics, failover procedures, data volume, infrastructure readiness and recovery verification.

An active-active deployment does not automatically provide zero data loss or instantaneous recovery.

## **13.8. Important conflict in our banking requirements**

The hypothetical regional disaster RPO is five minutes.

That could permit loss of some locally committed transactions during a catastrophic regional failure if replication is asynchronous.

This must be reconciled with the business definition of an acknowledged financial transfer.

Possible decisions include synchronous cross-region durability, independently recoverable transaction evidence, an explicit pending-settlement state, or a formally approved nonzero regional RPO with reconciliation procedures.

The selected architecture must not claim both unconditional zero acknowledged-transfer loss and a five-minute loss window for the same failure scope.

This is an example of a requirements conflict that architecture review must resolve before production approval.

# **14. Technology Comparison and Architecture Evaluation Methodology**

## **14.1. Architectural tactics**

An architectural tactic is a design decision intended to improve a specific quality attribute.

| Quality attribute | Architectural tactics                          |
| ----------------- | ---------------------------------------------- |
| Performance       | Caching, batching, concurrency, indexing       |
| Availability      | Redundancy, health checks, failover            |
| Reliability       | Retry, timeout, circuit breaker, isolation     |
| Durability        | WAL, synchronous commit, replication           |
| Modifiability     | Encapsulation, abstraction, modularity         |
| Security          | Authentication, authorization, encryption      |
| Testability       | Dependency injection, deterministic interfaces |
| Operability       | Structured telemetry, health endpoints         |
| Scalability       | Partitioning, replication, load balancing      |
| Recoverability    | Backups, checkpoints, recovery automation      |

A tactic may improve one quality attribute while harming another.

For example, synchronous replication may improve durability but increase commit latency and reduce availability during network failures.

## **14.2. Architecture Tradeoff Analysis Method — ATAM**

ATAM is an architecture evaluation methodology developed by the Software Engineering Institute.

Its purpose is to identify architectural risks, sensitivity points and trade-off points by evaluating architecture decisions against stakeholder quality concerns.

ATAM is not merely a weighted scoring matrix.

### **Typical ATAM activities**

| Step | Activity                                           |
| ---- | -------------------------------------------------- |
| 1    | Present the evaluation method                      |
| 2    | Present business drivers                           |
| 3    | Present the architecture                           |
| 4    | Identify architectural approaches                  |
| 5    | Generate the quality attribute utility tree        |
| 6    | Analyze architectural approaches                   |
| 7    | Brainstorm and prioritize scenarios                |
| 8    | Analyze architectural approaches against scenarios |
| 9    | Present findings                                   |

A full ATAM evaluation involves stakeholder participation. The following is a simplified educational application of its principles.

## **14.3. Quality attribute utility tree**

\#chatgpt-mermaid-\_r_ba7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_ba7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ba7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_ba7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_ba7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_ba7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_ba7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_ba7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_ba7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_ba7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_ba7\_ p{margin:0;}#chatgpt-mermaid-\_r_ba7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_ba7\_ .label text,#chatgpt-mermaid-\_r_ba7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .node rect,#chatgpt-mermaid-\_r_ba7\_ .node circle,#chatgpt-mermaid-\_r_ba7\_ .node ellipse,#chatgpt-mermaid-\_r_ba7\_ .node polygon,#chatgpt-mermaid-\_r_ba7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .rough-node .label text,#chatgpt-mermaid-\_r_ba7\_ .node .label text,#chatgpt-mermaid-\_r_ba7\_ .image-shape .label,#chatgpt-mermaid-\_r_ba7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_ba7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .rough-node .label,#chatgpt-mermaid-\_r_ba7\_ .node .label,#chatgpt-mermaid-\_r_ba7\_ .image-shape .label,#chatgpt-mermaid-\_r_ba7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_ba7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_ba7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_ba7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ba7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_ba7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_ba7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_ba7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_ba7\_ .icon-shape,#chatgpt-mermaid-\_r_ba7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_ba7\_ .icon-shape p,#chatgpt-mermaid-\_r_ba7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_ba7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_ba7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_ba7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_ba7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_ba7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_ba7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_ba7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_ba7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_ba7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_ba7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_ba7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ba7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_ba7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_ba7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_ba7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .node rect,#chatgpt-mermaid-\_r_ba7\_ .node circle,#chatgpt-mermaid-\_r_ba7\_ .node ellipse,#chatgpt-mermaid-\_r_ba7\_ .node polygon,#chatgpt-mermaid-\_r_ba7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_ba7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_ba7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_ba7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_ba7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_ba7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business utilityPerformanceReliabilitySecurityModifiabilityPeak load: p95 below 200 msSupport 500 transfer TPSRecover region within 30minutesPrevent duplicate financialeffectsReject unauthorized debitProtect financial dataChange transfer policy safelyExtract reportingindependently

Each leaf should become a concrete scenario.

## **14.4. Quality attribute scenario structure**

A quality attribute scenario contains six elements.

| Element          | Banking example                                      |
| ---------------- | ---------------------------------------------------- |
| Source           | Customer traffic                                     |
| Stimulus         | 500 transfer attempts per second                     |
| Environment      | Normal operation with peak balance inquiries         |
| Artifact         | Transfer processing subsystem                        |
| Response         | Process valid transfers without violating invariants |
| Response measure | p95 at most 200 ms and agreed success-rate target    |

This is more useful than the vague requirement that the system should be fast.

## **14.5. Sensitivity points and trade-off points**

A sensitivity point is an architectural property that significantly affects a quality attribute.

A trade-off point affects multiple quality attributes.

| Decision variable             | Sensitive attributes                   |
| ----------------------------- | -------------------------------------- |
| Database connection pool size | Throughput, memory, latency            |
| Replication mode              | Durability, availability, latency      |
| Batch size                    | Throughput, latency, memory            |
| Cache TTL                     | Performance, freshness                 |
| Service granularity           | Modifiability, reliability, complexity |
| Retry count                   | Reliability, latency, overload risk    |
| Region count                  | Availability, cost, consistency        |

The database replication mode is a classic trade-off point because changing it may influence several quality attributes simultaneously.

## **14.6. Simplified ATAM findings**

| Finding                                                  | Classification                              | Required action                       |
| -------------------------------------------------------- | ------------------------------------------- | ------------------------------------- |
| Database is the authoritative transaction boundary       | Architectural approach                      | Verify transaction correctness        |
| Pool size strongly affects contention                    | Sensitivity point                           | Benchmark multiple pool sizes         |
| Synchronous replication increases commit dependency      | Trade-off point                             | Measure latency and failure behavior  |
| Regional RPO conflicts with some durability expectations | Risk                                        | Resolve business requirement          |
| Notification is outside financial commit path            | Potential nonrisk for transfer availability | Verify backlog and delivery semantics |
| Hot-account contention is unmeasured                     | Risk                                        | Execute skewed workload tests         |

A nonrisk is specific to the analyzed scenario and assumptions. It is not a permanent guarantee that an architectural decision cannot cause problems.

## **14.7. Architecture Decision Records**

An ADR records the context, decision and consequences of a significant architectural choice.

Example:

```markdown
# ADR-001 — Financial transaction architecture

Status: Proposed

## Context

The banking platform requires atomic internal
transfers, balanced journal entries, idempotency
and controlled operational complexity.

The initial estimated peak workload is approximately
232 committed transfers per second.

## Alternatives

1. Modular monolith with relational database.
2. Microservices with independent databases.
3. Distributed SQL financial platform.

## Decision

Select a modular ASP.NET Core application with a
relational financial database as the initial
architecture candidate.

Record transfer, journal, idempotency and outbox
effects within one database transaction.

## Consequences

Benefits:
- Explicit local transaction boundary.
- Lower initial distributed coordination complexity.
- Simpler reconciliation and deployment.

Limitations:
- Shared database capacity must be validated.
- Independent financial-module deployment is limited.
- Database failures affect the transfer subsystem.

## Verification

- Concurrent transfer tests.
- Financial reconciliation.
- Mixed-workload performance testing.
- Database failover and recovery exercises.
- Security and authorization tests.

## Reconsideration triggers

- Forecast demand exceeds validated capacity.
- Operational SLOs cannot be maintained.
- Independent service ownership becomes necessary.
- New regulatory or business requirements arise.
```

The ADR remains proposed until the required evidence and approvals are available.

# **15. Practical Standalone C#/.NET and Python Implementations**

We will implement independent laboratories that demonstrate architecture decision analysis and transaction correctness.

There is no cumulative engineering project in this lesson.

## **15.1. Architecture decision engine**

The first implementation evaluates architecture candidates using:

- Hard constraint filtering.
- Pareto dominance.
- Weighted utility.
- Explicit evaluation results.
- Deterministic candidate ranking.

### **C# implementation**

Create a standalone console application:

```bash
dotnet new console -n ArchitectureDecisionLab
cd ArchitectureDecisionLab
```

Replace `Program.cs` with:

```csharp
using System;
using System.Collections.Generic;
using System.Linq;

public sealed record ArchitectureCandidate(
    string Name,
    decimal MonthlyCost,
    double P95LatencyMs,
    double CapacityTps,
    bool SupportsRequiredAtomicity,
    double[] UtilityScores);

public sealed record Requirements(
    decimal MaximumMonthlyCost,
    double MaximumP95LatencyMs,
    double MinimumCapacityTps);

public sealed record Evaluation(
    ArchitectureCandidate Candidate,
    bool Feasible,
    IReadOnlyList<string> Violations,
    double Utility);

public static class DecisionEngine
{
    public static Evaluation Evaluate(
        ArchitectureCandidate candidate,
        Requirements requirements,
        double[] weights)
    {
        var violations = new List<string>();

        if (!candidate.SupportsRequiredAtomicity)
        {
            violations.Add(
                "Required atomicity unsupported");
        }

        if (candidate.MonthlyCost >
            requirements.MaximumMonthlyCost)
        {
            violations.Add("Budget exceeded");
        }

        if (candidate.P95LatencyMs >
            requirements.MaximumP95LatencyMs)
        {
            violations.Add("Latency exceeded");
        }

        if (candidate.CapacityTps <
            requirements.MinimumCapacityTps)
        {
            violations.Add("Insufficient capacity");
        }

        return new Evaluation(
            candidate,
            violations.Count == 0,
            violations,
            WeightedUtility(
                candidate.UtilityScores,
                weights));
    }

    public static double WeightedUtility(
        double[] scores,
        double[] weights)
    {
        if (scores.Length != weights.Length ||
            scores.Length == 0)
        {
            throw new ArgumentException(
                "Invalid scoring dimensions");
        }

        if (weights.Any(
                x => !double.IsFinite(x) || x < 0) ||
            scores.Any(
                x => !double.IsFinite(x) ||
                     x < 0 || x > 100))
        {
            throw new ArgumentException(
                "Invalid scores or weights");
        }

        double totalWeight = weights.Sum();

        if (totalWeight <= 0 ||
            !double.IsFinite(totalWeight))
        {
            throw new ArgumentException(
                "Invalid total weight");
        }

        return scores
            .Zip(weights, (s, w) => s * (w / totalWeight))
            .Sum();
    }

    public static bool Dominates(
        ArchitectureCandidate a,
        ArchitectureCandidate b)
    {
        bool noWorse =
            a.MonthlyCost <= b.MonthlyCost &&
            a.P95LatencyMs <= b.P95LatencyMs &&
            a.CapacityTps >= b.CapacityTps;

        bool strictlyBetter =
            a.MonthlyCost < b.MonthlyCost ||
            a.P95LatencyMs < b.P95LatencyMs ||
            a.CapacityTps > b.CapacityTps;

        return noWorse && strictlyBetter;
    }

    public static ArchitectureCandidate[] ParetoFrontier(
        IEnumerable<ArchitectureCandidate> candidates)
    {
        var items = candidates.ToArray();

        return items
            .Where(a => !items.Any(
                b => Dominates(b, a)))
            .ToArray();
    }
}

public static class Program
{
    public static void Main()
    {
        var requirements = new Requirements(
            MaximumMonthlyCost: 10_000,
            MaximumP95LatencyMs: 200,
            MinimumCapacityTps: 500);

        double[] weights =
        {
            30, 20, 15, 15, 10, 10
        };

        ArchitectureCandidate[] candidates =
        {
            new(
                "Modular monolith",
                6000,
                120,
                650,
                true,
                new double[]
                {
                    95, 80, 70, 95, 90, 80
                }),

            new(
                "Microservices",
                10000,
                150,
                1500,
                true,
                new double[]
                {
                    75, 85, 95, 45, 55, 90
                }),

            new(
                "Distributed SQL",
                9000,
                140,
                1800,
                true,
                new double[]
                {
                    90, 85, 95, 60, 50, 75
                }),

            new(
                "Unsafe asynchronous ledger",
                2000,
                40,
                3000,
                false,
                new double[]
                {
                    20, 100, 100, 90, 100, 80
                })
        };

        var results = candidates
            .Select(c => DecisionEngine.Evaluate(
                c,
                requirements,
                weights))
            .ToArray();

        foreach (var result in results)
        {
            Console.WriteLine(
                $"{result.Candidate.Name}: " +
                $"Feasible={result.Feasible}, " +
                $"Utility={result.Utility:F2}");

            foreach (string violation in result.Violations)
            {
                Console.WriteLine(
                    $"  Rejected: {violation}");
            }
        }

        var feasible = results
            .Where(x => x.Feasible)
            .OrderByDescending(x => x.Utility)
            .ToArray();

        var frontier = DecisionEngine.ParetoFrontier(
            feasible.Select(x => x.Candidate));

        Console.WriteLine("\nPareto frontier:");

        foreach (var candidate in frontier)
        {
            Console.WriteLine(candidate.Name);
        }

        Console.WriteLine(
            feasible.Length == 0
                ? "\nNo feasible architecture"
                : $"\nPreferred: " +
                  feasible[0].Candidate.Name);
    }
}
```

Expected output:

```plaintext
Modular monolith: Feasible=True, Utility=86.25
Microservices: Feasible=True, Utility=75.00
Distributed SQL: Feasible=True, Utility=79.75
Unsafe asynchronous ledger: Feasible=False, Utility=72.50
  Rejected: Required atomicity unsupported

Pareto frontier:
Modular monolith
Microservices
Distributed SQL

Preferred: Modular monolith
```

The candidate measurements are hypothetical inputs. The implementation evaluates the supplied model; it does not benchmark or independently verify the architectures.

The `SupportsRequiredAtomicity` Boolean is an educational simplification. A production evaluation should represent verified, failed and unknown evidence separately.

## **15.2. Computational complexity**

For \\(n\\) candidates and \\(m\\) scoring criteria:

Weighted scoring:

\\[ O(nm) \\]

Sorting candidates:

\\[ O(n\log n) \\]

Naive Pareto frontier calculation:

\\[ O(n^2m) \\]

For a small architecture decision matrix, this is entirely reasonable.

Large automated design-space searches may require more efficient nondominated sorting or optimization algorithms.

## **15.3. Python reference implementation**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class Candidate:
    name: str
    cost: int
    latency: float


def dominates(a: Candidate, b: Candidate) -> bool:
    return (
        a.cost <= b.cost
        and a.latency <= b.latency
        and (
            a.cost < b.cost
            or a.latency < b.latency
        )
    )


def pareto_frontier(candidates):
    return [
        a
        for a in candidates
        if not any(
            dominates(b, a)
            for b in candidates
        )
    ]


def weighted_utility(scores, weights):
    if len(scores) != len(weights):
        raise ValueError("Dimension mismatch")

    if not scores or any(w < 0 for w in weights):
        raise ValueError("Invalid weights")

    total = sum(weights)

    if total <= 0:
        raise ValueError("Zero total weight")

    return sum(
        s * w
        for s, w in zip(scores, weights)
    ) / total


candidates = [
    Candidate("A", 2000, 220),
    Candidate("B", 3000, 160),
    Candidate("C", 4000, 110),
    Candidate("D", 6000, 80),
    Candidate("E", 5000, 180),
    Candidate("F", 8000, 65),
]

frontier = pareto_frontier(candidates)

print(
    "Pareto frontier:",
    [c.name for c in frontier]
)

weights = [30, 20, 15, 15, 10, 10]

scores = {
    "Modular monolith":
        [95, 80, 70, 95, 90, 80],

    "Microservices":
        [75, 85, 95, 45, 55, 90],

    "Distributed SQL":
        [90, 85, 95, 60, 50, 75],
}

for name, values in scores.items():
    print(
        name,
        weighted_utility(values, weights)
    )
```

Actual results from the equivalent Python calculations executed during this lesson:

```plaintext
Pareto frontier: ['A', 'B', 'C', 'D', 'F']

Modular monolith 86.25
Microservices 75.0
Distributed SQL 79.75
```

The numerical results confirm the worked examples from Sections 5 and 9.

# **16. Enterprise Banking Engineering Scenario — Complete System Design Case Study**

# **Design an Enterprise Banking Transfer Platform**

This case study consolidates Lessons 001–010 into a complete architecture design.

## **16.1. Business context**

A retail bank requires a platform supporting internal account transfers, balance inquiries, financial transaction history, customer notifications, audit records and operational reconciliation.

The initial scope is same-currency internal transfers.

### **Business objectives**

| ID   | Objective                                          |
| ---- | -------------------------------------------------- |
| BO01 | Provide reliable digital banking transfers         |
| BO02 | Prevent incorrect or duplicate financial effects   |
| BO03 | Support growing customer transaction volumes       |
| BO04 | Maintain auditable financial records               |
| BO05 | Control operational and infrastructure expenditure |
| BO06 | Support future business capability expansion       |

## **16.2. Stakeholder analysis**

| Stakeholder        | Primary concerns                               |
| ------------------ | ---------------------------------------------- |
| Customers          | Correct balances, speed and reliability        |
| Product management | Business functionality and delivery            |
| Finance            | Balanced journals and reconciliation           |
| Risk management    | Financial exposure and fraud                   |
| Compliance         | Auditability and regulatory obligations        |
| Security           | Identity, authorization and confidentiality    |
| Developers         | Maintainability and testability                |
| DBAs               | Transaction integrity and database performance |
| SREs               | Availability, observability and recovery       |
| Architecture board | Technology governance and long-term evolution  |

## **16.3. Scope definition**

| In scope                        | Out of scope                      |
| ------------------------------- | --------------------------------- |
| Internal SGD transfers          | Foreign exchange                  |
| Balance inquiries               | International settlement          |
| Transfer history                | Card processing                   |
| Idempotent financial operations | Lending                           |
| Financial journal               | Full general ledger integration   |
| Transfer notifications          | Complete fraud detection platform |
| Audit and reconciliation        | Interbank clearing                |

Out-of-scope functionality may influence future architecture evolution, but it is not automatically part of the initial implementation.

## **16.4. Functional requirements**

| ID   | Requirement                                                  |
| ---- | ------------------------------------------------------------ |
| FR01 | Authorized customers can initiate internal transfers         |
| FR02 | The system validates source, destination and amount          |
| FR03 | The system prevents unauthorized overdrafts                  |
| FR04 | Debit and credit occur atomically                            |
| FR05 | Committed transfers produce balanced journal entries         |
| FR06 | Matching successful-request replays do not duplicate effects |
| FR07 | Customers receive a committed transfer receipt               |
| FR08 | Transfer events are recorded for asynchronous delivery       |
| FR09 | Customers can retrieve authorized account balances           |
| FR10 | Customers can retrieve transfer history                      |
| FR11 | Financial records can be reconciled                          |
| FR12 | Relevant actions produce security and audit evidence         |

## **16.5. Nonfunctional requirements**

| ID   | Proposed requirement                                                               |
| ---- | ---------------------------------------------------------------------------------- |
| QR01 | Transfer p95 latency at most 200 ms                                                |
| QR02 | Support at least 500 committed transfers per second under a defined mixed workload |
| QR03 | Monthly service availability objective of 99.95%                                   |
| QR04 | Preserve financial invariants under concurrency                                    |
| QR05 | Regional RTO at most 30 minutes                                                    |
| QR06 | Regional RPO at most 5 minutes, pending durability conflict resolution             |
| QR07 | Enforce authenticated and authorized access                                        |
| QR08 | Encrypt sensitive information according to approved policy                         |
| QR09 | Provide correlated operational telemetry                                           |
| QR10 | Maintain required financial records for the agreed retention period                |
| QR11 | Keep architecture dependencies within approved boundaries                          |
| QR12 | Support backward-compatible API evolution                                          |

These targets require formal business approval and measurable acceptance criteria before production use.

## **16.6. System context diagram — C4 Level 1**

\#chatgpt-mermaid-\_r_bbi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bbi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bbi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bbi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bbi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bbi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bbi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bbi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bbi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bbi\_ p{margin:0;}#chatgpt-mermaid-\_r_bbi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bbi\_ .label text,#chatgpt-mermaid-\_r_bbi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .node rect,#chatgpt-mermaid-\_r_bbi\_ .node circle,#chatgpt-mermaid-\_r_bbi\_ .node ellipse,#chatgpt-mermaid-\_r_bbi\_ .node polygon,#chatgpt-mermaid-\_r_bbi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .rough-node .label text,#chatgpt-mermaid-\_r_bbi\_ .node .label text,#chatgpt-mermaid-\_r_bbi\_ .image-shape .label,#chatgpt-mermaid-\_r_bbi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bbi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .rough-node .label,#chatgpt-mermaid-\_r_bbi\_ .node .label,#chatgpt-mermaid-\_r_bbi\_ .image-shape .label,#chatgpt-mermaid-\_r_bbi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bbi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bbi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bbi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bbi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bbi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bbi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bbi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bbi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bbi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bbi\_ .icon-shape,#chatgpt-mermaid-\_r_bbi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bbi\_ .icon-shape p,#chatgpt-mermaid-\_r_bbi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bbi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bbi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bbi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bbi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bbi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bbi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bbi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bbi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bbi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bbi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bbi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bbi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bbi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bbi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bbi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .node rect,#chatgpt-mermaid-\_r_bbi\_ .node circle,#chatgpt-mermaid-\_r_bbi\_ .node ellipse,#chatgpt-mermaid-\_r_bbi\_ .node polygon,#chatgpt-mermaid-\_r_bbi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bbi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bbi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bbi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bbi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bbi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking customerBanking transfer platformOperations teamFinancial auditorIdentity providerNotification providerReporting and reconciliationsystemsTransfer and inquiryMonitor and operateReview recordsIdentity validationNotification requestApproved financial export

The banking transfer platform owns internal transfer execution and its authoritative financial state.

External identity, notification and reporting systems are explicit dependencies.

## **16.7. Architecture alternatives**

| Alternative | Description                                                                                 | Decision                                                 |
| ----------- | ------------------------------------------------------------------------------------------- | -------------------------------------------------------- |
| A           | Modular monolith with relational financial database                                         | Preferred initial candidate                              |
| B           | Microservices with independent data ownership                                               | Defer pending justified decomposition                    |
| C           | Distributed SQL financial platform                                                          | Reconsider if capacity or geographic requirements demand |
| D           | Independent eventually consistent debit and credit without a sufficient invariant mechanism | Reject                                                   |

Alternative D is rejected because its proposed mechanism cannot establish the required atomic financial effects.

Alternative A is selected conditionally because of its transaction model, operational simplicity and illustrative decision-matrix result.

## **16.8. High-level design — C4 Level 2**

The authoritative financial database is the central correctness boundary.

The analytical platform must not become an independent authority for available account balances.

## **16.9. Application component architecture — C4 Level 3**

### **Component responsibilities**

| Component                 | Responsibility                         |
| ------------------------- | -------------------------------------- |
| Transfer endpoint         | HTTP transport and response mapping    |
| Request validator         | Input shape and amount validation      |
| Authorization policy      | Verify permitted source-account access |
| Application service       | Orchestrate transfer use case          |
| Financial domain policy   | Define business invariants             |
| Transactional persistence | Execute atomic financial changes       |
| SQL adapter               | Implement database-specific behavior   |
| Outbox dispatcher         | Deliver recorded events                |
| Reconciliation worker     | Detect financial inconsistencies       |

## **16.10. Data architecture**

The ERD represents logical relationships. Additional constraints and transaction logic are required to enforce exactly two correct journal entries per simplified transfer.

## **16.11. Data ownership**

| Data                        | Authoritative owner      |
| --------------------------- | ------------------------ |
| Customer identity           | Approved identity system |
| Account state               | Financial database       |
| Committed transfers         | Financial database       |
| Financial journal           | Financial database       |
| Successful request receipts | Financial database       |
| Pending transfer events     | Transactional outbox     |
| Notification delivery state | Notification subsystem   |
| Analytical aggregates       | Analytical platform      |

Derived data may be rebuilt or reconciled from authoritative records according to the approved data lifecycle.

## **16.12. API design**

| Method | Endpoint                      | Purpose                             |
| ------ | ----------------------------- | ----------------------------------- |
| POST   | `/v1/transfers`               | Execute transfer                    |
| GET    | `/v1/transfers/{id}`          | Retrieve committed transfer         |
| GET    | `/v1/accounts/{id}`           | Retrieve authorized balance         |
| GET    | `/v1/accounts/{id}/transfers` | Retrieve paginated transfer history |

Example transfer request:

```http
POST /v1/transfers
Authorization: Bearer <access-token>
Idempotency-Key: 06e3e2ad-8c47-4fa0-b2be-b58c8fb945a0
Content-Type: application/json
```

```json
{
  "sourceAccountId": "A001",
  "destinationAccountId": "A002",
  "amountMinor": 10000,
  "currency": "SGD"
}
```

The principal identifier must be derived from trusted authentication context rather than accepted as an arbitrary client-supplied identity.

## **16.13. Low-level execution sequence**

## **16.14. Transaction boundary**

A notification-provider call is deliberately excluded from this transaction.

External network effects cannot generally be rolled back by a local SQL transaction.

## **16.15. Concurrency design**

Consider two simultaneous transfers from account A.

Initial balance:

\\[ B_A=100 \\]

Request 1:

\\[ Transfer(A,B,80) \\]

Request 2:

\\[ Transfer(A,C,70) \\]

Without appropriate concurrency control, both operations could read the same initial balance and authorize independently.

The correct transaction design serializes conflicting balance modifications or uses an equivalent atomic conditional-update mechanism.

One possible SQL statement is:

```sql
UPDATE dbo.Accounts
SET BalanceMinor = BalanceMinor - @Amount
WHERE AccountId = @SourceAccountId
  AND BalanceMinor >= @Amount;
```

The affected-row count determines whether the conditional debit succeeded.

The destination update, financial journal, receipt and outbox must remain in the same transaction.

Deadlocks remain possible and require a bounded retry policy that preserves the original idempotency key.

## **16.16. Security and trust boundaries**

Required controls include authenticated requests, source-account authorization, workload identity, least-privilege database permissions, protected secrets, encryption, network restrictions, audit logging and controlled administrative access.

Network isolation is one control, not a substitute for authorization.

## **16.17. Proposed Azure deployment architecture**

The deployment is a conceptual Azure candidate.

Actual service tiers, regional capabilities, replication semantics, network topology, quotas and costs must be verified before implementation.

## **16.18. Reliability design**

| Failure                      | Required behavior                                    |
| ---------------------------- | ---------------------------------------------------- |
| Application instance failure | Route new traffic to healthy instances               |
| Database transaction abort   | Roll back and classify error                         |
| Unknown commit outcome       | Resolve using original idempotency key               |
| Broker outage                | Retain pending outbox events                         |
| Duplicate event delivery     | Apply consumer idempotency                           |
| Database failover            | Recover connections and resolve uncertain operations |
| Regional outage              | Execute approved disaster recovery plan              |
| Financial inconsistency      | Alert, investigate and reconcile                     |
| Overload                     | Apply bounded admission control                      |
| Identity service failure     | Preserve security requirements and fail safely       |

## **16.19. Observability design**

| Signal                       | Measurement                                    |
| ---------------------------- | ---------------------------------------------- |
| Transfer attempt rate        | Requests per second                            |
| Committed transfer rate      | Successful business effects per second         |
| Technical error rate         | Failed eligible operations                     |
| Business rejection rate      | Insufficient funds and other domain rejections |
| Transfer latency             | End-to-end latency histogram                   |
| Database transaction latency | Database operation timing                      |
| Lock contention              | Wait duration and blocked operations           |
| Idempotency replay rate      | Matching committed replays                     |
| Outbox backlog               | Pending event count and oldest-event age       |
| Reconciliation violations    | Financial invariant discrepancies              |
| Recovery readiness           | Backup and recovery verification results       |

Business rejections should not automatically be counted as infrastructure availability failures.

The SLI specification must explicitly define eligible requests and good outcomes.

## **16.20. Requirements traceability**

| Requirement | Design mechanism                    | Verification                    |
| ----------- | ----------------------------------- | ------------------------------- |
| FR03        | Conditional debit and transaction   | Concurrent withdrawal test      |
| FR04        | Single SQL transaction              | Failure-injection test          |
| FR05        | Balanced journal                    | Reconciliation test             |
| FR06        | Scoped unique idempotency key       | Replay and conflict tests       |
| FR08        | Transactional outbox                | Atomic event-recording test     |
| QR01        | Latency budgets and capacity design | Controlled mixed-load test      |
| QR02        | Application and database sizing     | Sustained throughput test       |
| QR03        | Redundant deployment                | Availability monitoring         |
| QR04        | Transaction isolation               | Concurrency and invariant tests |
| QR05        | Recovery architecture               | Regional recovery exercise      |
| QR06        | Replication and recovery policy     | Data-loss measurement           |
| QR07        | Authorization boundary              | Security integration tests      |
| QR11        | Modular dependency rules            | Architecture fitness functions  |

## **16.21. Architecture evolution triggers**

| Observed condition                           | Potential response                      |
| -------------------------------------------- | --------------------------------------- |
| Database CPU saturation                      | Query optimization or capacity increase |
| Hot-account contention                       | Reevaluate transaction access patterns  |
| Reporting impacts financial transactions     | Isolate analytical workloads            |
| Notification backlog grows persistently      | Increase dispatcher capacity            |
| Deployment coupling delays teams             | Evaluate selective service extraction   |
| Regional latency violates requirements       | Reevaluate geographic topology          |
| Infrastructure cost grows disproportionately | Optimize resource utilization           |
| Financial invariants cannot be established   | Stop unsafe operations and redesign     |

The architecture should evolve in response to evidence, not merely because a newer architecture style becomes popular.

# **17. Practical Laboratories and Controlled Experiments**

## **Laboratory 1 — Architecture design-space exploration**

**Objective:** Demonstrate the difference between feasible, dominated and preferred designs.

Use the Python decision engine from Section 15.

Apply the constraints:

\\[ Cost\leq6000 \\]

\\[ Latency\leq200\ ms \\]

```python
feasible = [
    c
    for c in candidates
    if c.cost <= 6000
    and c.latency <= 200
]

print([c.name for c in feasible])

print([
    c.name
    for c in pareto_frontier(feasible)
])
```

Expected results:

```plaintext
Feasible: B, C, D, E
Pareto frontier: B, C, D
```

Design A violates latency, design F violates cost, and design E is dominated.

## **Laboratory 2 — Controlled batching performance experiment**

**Objective:** Investigate the trade-off between fixed per-batch overhead and batch size.

The following experiment performs the same arithmetic workload using different batch sizes.

```python
import statistics
import time

N = 100_000

EXPECTED = N * (N - 1) // 2

for batch_size in [1, 10, 100, 1000]:

    durations = []

    for repetition in range(7):

        started = time.perf_counter_ns()

        total = 0

        for start in range(0, N, batch_size):

            end = min(start + batch_size, N)

            total += sum(range(start, end))

        elapsed_ms = (
            time.perf_counter_ns() - started
        ) / 1_000_000

        assert total == EXPECTED

        durations.append(elapsed_ms)

    print(
        batch_size,
        "median:", statistics.median(durations),
        "minimum:", min(durations),
        "maximum:", max(durations),
    )
```

### **Actual execution results**

I executed this experiment using Python in the available execution environment.

| Batch size | Median    | Minimum   | Maximum   |
| ---------- | --------- | --------- | --------- |
| 1          | 22.015 ms | 20.734 ms | 23.312 ms |
| 10         | 3.076 ms  | 3.014 ms  | 3.285 ms  |
| 100        | 1.102 ms  | 1.057 ms  | 1.248 ms  |
| 1,000      | 0.890 ms  | 0.865 ms  | 0.954 ms  |

**Measured median execution time**

Batch 1

22.015 ms

Batch 10

3.076 ms

Batch 100

1.102 ms

Batch 1,000

0.890 ms

Measured speedup, batch 1,000 versus batch 1

# **24.74×**

Arithmetic result assertions

# **28 / 28**

All 28 measured runs produced the same arithmetic result:

\\[ 4,999,950,000 \\]

### **Interpretation**

Larger batches reduce Python loop iterations and repeated function invocation overhead in this particular implementation.

The experiment demonstrates overhead amortization, but it does not isolate every interpreter-level effect.

It does not establish a 24.74× improvement for SQL Server, Kafka, ASP.NET Core or financial transactions.

### **Experimental limitations**

The experiment used seven repetitions per batch size, sequential execution, no explicit warm-up phase and no dedicated hardware isolation. It did not model network communication, database durability or batch-fill waiting time.

Therefore, these are actual microbenchmark observations, not production capacity estimates.

## **Laboratory 3 — Standalone transactional banking implementation**

**Objective:** Demonstrate a relational transaction boundary with actual commit and rollback behavior.

We will use Python and SQLite to verify the simplified financial mechanism independently of the proposed Azure and SQL Server architecture.

SQLite is used because it is available in the execution environment.

### **Database initialization**

```python
import sqlite3
import random
from collections import Counter

db = sqlite3.connect(
    ":memory:",
    isolation_level=None
)

db.executescript("""
CREATE TABLE account (
    id TEXT PRIMARY KEY,
    balance INTEGER NOT NULL
        CHECK (balance >= 0)
);

INSERT INTO account VALUES
    ('A', 100000),
    ('B', 50000);

CREATE TABLE receipt (
    k INTEGER PRIMARY KEY,
    src TEXT NOT NULL,
    dst TEXT NOT NULL,
    amount INTEGER NOT NULL
);

CREATE TABLE journal (
    k INTEGER NOT NULL,
    line INTEGER NOT NULL,
    amount INTEGER NOT NULL,
    PRIMARY KEY (k, line)
);

CREATE TABLE outbox (
    k INTEGER PRIMARY KEY
);
""")
```

### **Transaction implementation**

```python
def transfer(
    key,
    source,
    destination,
    amount,
    fail_before_commit=False
):
    # Educational contract:
    # A and B are the only supported accounts.

    if (
        source not in {"A", "B"}
        or destination not in {"A", "B"}
        or source == destination
        or type(amount) is not int
        or amount <= 0
        or amount > 2**63 - 1
    ):
        return "invalid"

    db.execute("BEGIN IMMEDIATE")

    try:
        existing = db.execute(
            """
            SELECT src, dst, amount
            FROM receipt
            WHERE k = ?
            """,
            (key,)
        ).fetchone()

        if existing:
            result = (
                "replay"
                if existing == (
                    source,
                    destination,
                    amount
                )
                else "conflict"
            )

        else:
            debit = db.execute(
                """
                UPDATE account
                SET balance = balance - ?
                WHERE id = ?
                  AND balance >= ?
                """,
                (amount, source, amount)
            )

            if debit.rowcount == 0:
                result = "funds"

            else:
                db.execute(
                    """
                    UPDATE account
                    SET balance = balance + ?
                    WHERE id = ?
                    """,
                    (amount, destination)
                )

                db.execute(
                    """
                    INSERT INTO receipt
                    VALUES (?, ?, ?, ?)
                    """,
                    (
                        key,
                        source,
                        destination,
                        amount
                    )
                )

                db.executemany(
                    """
                    INSERT INTO journal
                    VALUES (?, ?, ?)
                    """,
                    [
                        (key, 1, -amount),
                        (key, 2, amount),
                    ]
                )

                db.execute(
                    """
                    INSERT INTO outbox
                    VALUES (?)
                    """,
                    (key,)
                )

                result = "commit"

                if fail_before_commit:
                    raise RuntimeError(
                        "Injected failure"
                    )

        db.execute("COMMIT")

        return result

    except RuntimeError:
        db.execute("ROLLBACK")
        return "rollback"

    except Exception:
        db.execute("ROLLBACK")
        raise
```

This is a hardened presentation of the core transaction algorithm executed during the lesson. The executed version used fixed valid account identifiers and positive amounts supplied by the test harness; the additional input validation and general exception handling above were not separately executed.

## **Laboratory 4 — Failure injection**

```python
assert transfer(
    -1,
    "A",
    "B",
    1000,
    fail_before_commit=True
) == "rollback"

balances = db.execute("""
    SELECT balance
    FROM account
    ORDER BY id
""").fetchall()

assert balances == [
    (100000,),
    (50000,)
]
```

The actual executed failure-injection experiment preserved both initial balances.

This demonstrates transactional rollback for an injected application exception. It does not demonstrate crash recovery or physical storage durability.

## **Laboratory 5 — Idempotency and conflict handling**

```python
assert transfer(
    0, "A", "B", 1000
) == "commit"

assert transfer(
    0, "A", "B", 1000
) == "replay"

assert transfer(
    0, "A", "B", 2000
) == "conflict"
```

These three behavioral assertions were executed successfully.

The matching replay did not create a second committed transfer. Reusing the same key with a different amount produced a conflict.

## **Laboratory 6 — Randomized financial workload**

```python
rng = random.Random(10)

counts = Counter()

for key in range(1, 5001):

    source, destination = rng.choice([
        ("A", "B"),
        ("B", "A"),
    ])

    amount = rng.randrange(1, 5000)

    result = transfer(
        key,
        source,
        destination,
        amount
    )

    counts[result] += 1

    total, minimum = db.execute("""
        SELECT
            SUM(balance),
            MIN(balance)
        FROM account
    """).fetchone()

    assert total == 150000
    assert minimum >= 0

print(counts)
```

### **Actual randomized workload results**

Randomized transfer attempts

# **5,000**

Committed randomized transfers

# **4,918**

Insufficient-funds rejections

# **82**

Conservation or negative-balance assertion failures

# **0**

Committed: 98.36%

Rejected: 1.64%

The randomized workload used unique request identifiers. Matching replays and conflicting replays were exercised separately in Laboratory 5.

## **Laboratory 7 — Financial reconciliation**

```python
violations = db.execute("""
    SELECT k
    FROM journal
    GROUP BY k
    HAVING
        COUNT(*) <> 2
        OR SUM(amount) <> 0
""").fetchall()

assert not violations

for table in [
    "receipt",
    "journal",
    "outbox"
]:
    count = db.execute(
        f"SELECT COUNT(*) FROM {table}"
    ).fetchone()[0]

    print(table, count)
```

Actual final database contents, including the initial successful idempotency test:

| Record                                            | Count |
| ------------------------------------------------- | ----- |
| Committed receipts                                | 4,919 |
| Journal entries                                   | 9,838 |
| Outbox events                                     | 4,919 |
| Detected unbalanced or incorrectly sized journals | 0     |

### **Final financial state**

Initial account balances

## **S$1,000.00**

Account A

## **S$500.00**

Account B

Actual final account balances

## **S$323.31**

Account A

## **S$1,176.69**

Account B

Initial total

**S$1,500.00**

Final total

**S$1,500.00**

Conservation preserved in the executed workload

The actual experiment provides evidence for the simplified transaction mechanism using SQLite.

It does not establish SQL Server locking behavior, distributed transaction correctness, concurrent execution correctness or durable crash recovery.

# **18. Software Testing, Regression Testing and Result Analysis**

## **18.1. Architecture decision-engine tests**

Create a standalone xUnit project referencing the C# console application.

```bash
dotnet new xunit -n ArchitectureDecisionLab.Tests

dotnet add ArchitectureDecisionLab.Tests \
  reference ArchitectureDecisionLab
```

### **Hard constraint verification**

```csharp
using Xunit;

public sealed class DecisionEngineTests
{
    [Fact]
    public void InvalidAtomicity_IsRejected()
    {
        var candidate = new ArchitectureCandidate(
            "Unsafe",
            1000,
            10,
            10000,
            false,
            new double[] { 100, 100 });

        var requirements = new Requirements(
            10000,
            200,
            500);

        var result = DecisionEngine.Evaluate(
            candidate,
            requirements,
            new double[] { 50, 50 });

        Assert.False(result.Feasible);

        Assert.Contains(
            "Required atomicity unsupported",
            result.Violations);
    }

    [Fact]
    public void WeightedUtility_IsNormalized()
    {
        double result =
            DecisionEngine.WeightedUtility(
                new double[] { 80, 100 },
                new double[] { 1, 3 });

        Assert.Equal(95.0, result, 8);
    }

    [Fact]
    public void DominatedCandidate_IsExcluded()
    {
        var a = new ArchitectureCandidate(
            "A",
            3000,
            100,
            500,
            true,
            new double[] { 80 });

        var b = new ArchitectureCandidate(
            "B",
            4000,
            150,
            400,
            true,
            new double[] { 70 });

        var frontier =
            DecisionEngine.ParetoFrontier(
                new[] { a, b });

        Assert.Single(frontier);

        Assert.Equal(
            "A",
            frontier[0].Name);
    }

    [Fact]
    public void EqualCandidates_DoNotDominate()
    {
        var a = new ArchitectureCandidate(
            "A",
            3000,
            100,
            500,
            true,
            new double[] { 80 });

        var b = a with { Name = "B" };

        Assert.False(
            DecisionEngine.Dominates(a, b));

        Assert.False(
            DecisionEngine.Dominates(b, a));
    }

    [Fact]
    public void ZeroWeights_AreRejected()
    {
        Assert.Throws<ArgumentException>(() =>
            DecisionEngine.WeightedUtility(
                new double[] { 80, 90 },
                new double[] { 0, 0 }));
    }
}
```

Execute locally:

```bash
dotnet test ArchitectureDecisionLab.Tests \
  -c Release
```

The .NET SDK was unavailable in the current execution environment, so these C# tests were not compiled or executed.

## **18.2. Production verification strategy**

| Test category              | Required evidence                             |
| -------------------------- | --------------------------------------------- |
| Unit tests                 | Business rules and arithmetic                 |
| Property-based tests       | Financial invariants across generated inputs  |
| Contract tests             | HTTP and event interface behavior             |
| Database integration tests | Real transaction and constraint semantics     |
| Concurrency tests          | Conflicting transfer behavior                 |
| Idempotency tests          | Duplicate and conflicting requests            |
| Crash tests                | Recovery of committed and uncommitted work    |
| Load tests                 | Latency and throughput under expected traffic |
| Stress tests               | Saturation and overload behavior              |
| Soak tests                 | Long-running resource stability               |
| Security tests             | Authentication and authorization controls     |
| Resilience tests           | Dependency failures and recovery              |
| DR exercises               | Measured RPO and RTO                          |
| Architecture tests         | Dependency and deployment conformance         |

## **18.3. Mixed workload performance test design**

The banking platform must not be tested using only uniform transfer requests.

A representative workload should include:

| Operation                 | Example proportion |
| ------------------------- | ------------------ |
| Balance inquiries         | 80%                |
| Internal transfers        | 10%                |
| Transfer history          | 7%                 |
| Idempotent replays        | 2%                 |
| Other eligible operations | 1%                 |

The actual proportions must come from business forecasts or production observations.

Important workload dimensions include hot-account skew, transfer amount distribution, data volume, cache state, concurrent clients, connection pool settings, database indexes, transaction isolation, replication configuration and background maintenance.

## **18.4. Actual execution versus proposed behavior**

| Experiment or artifact                           | Verification status           |
| ------------------------------------------------ | ----------------------------- |
| Python Pareto frontier calculation               | Executed                      |
| Python weighted utility calculation              | Executed                      |
| Python batching microbenchmark                   | 28 runs executed              |
| Arithmetic result assertions                     | Passed                        |
| SQLite injected rollback                         | Executed successfully         |
| SQLite matching idempotency replay               | Executed successfully         |
| SQLite conflicting replay                        | Executed successfully         |
| SQLite randomized transfer workload              | 5,000 attempts executed       |
| Financial conservation assertions                | Passed                        |
| Nonnegative balance assertions                   | Passed                        |
| Journal count and balancing query                | Passed                        |
| C# architecture decision engine                  | Source provided; not compiled |
| C# xUnit tests                                   | Not executed                  |
| Additional validation in presented SQLite code   | Not separately executed       |
| Concurrent database workload                     | Not executed                  |
| SQL Server production transaction implementation | Proposed                      |
| Azure deployment                                 | Proposed                      |
| Regional disaster recovery                       | Proposed                      |
| 500 TPS production capacity                      | Unverified                    |
| 200 ms production p95 latency                    | Unverified                    |
| 99.95% production availability                   | Unverified                    |

## **18.5. Evidence hierarchy**

Different evidence levels answer different questions.

Mathematical models help identify promising designs. Reference implementations verify simplified mechanisms. Representative system tests evaluate implementation behavior. Production measurements establish operational characteristics within observed conditions.

None of these should be misrepresented as another.

# **19. Best Practices, Anti-patterns and Architecture Review**

## **19.1. Engineering best practices**

| Practice                                 | Reason                                      |
| ---------------------------------------- | ------------------------------------------- |
| Start with business objectives           | Establishes the actual optimization problem |
| Separate constraints from preferences    | Prevents invalid architecture selection     |
| Preserve correctness before optimization | Protects fundamental business guarantees    |
| Model realistic workloads                | Avoids misleading capacity assumptions      |
| Evaluate multiple alternatives           | Reduces premature technology commitment     |
| Prefer sufficient simplicity             | Controls accidental complexity              |
| Identify expensive-to-reverse decisions  | Directs engineering investigation           |
| Document assumptions                     | Makes decisions reviewable                  |
| Measure bottlenecks                      | Prevents ineffective optimization           |
| Record ADRs                              | Preserves decision rationale                |
| Automate fitness functions               | Detects architecture erosion                |
| Plan for failure                         | Improves reliability and recoverability     |
| Revisit decisions periodically           | Supports architecture evolution             |

## **19.2. Anti-patterns**

| Anti-pattern                                      | Problem                                                              |
| ------------------------------------------------- | -------------------------------------------------------------------- |
| Resume-driven architecture                        | Technology chosen for popularity rather than requirements            |
| Premature microservices                           | Distributed complexity without demonstrated need                     |
| Premature optimization                            | Engineering effort spent on unmeasured bottlenecks                   |
| Unlimited retry                                   | Amplifies failures and overload                                      |
| Infinite queue                                    | Converts overload into uncontrolled latency and resource consumption |
| Cache everything                                  | Introduces unnecessary consistency problems                          |
| Database per service by default                   | May fragment financial transaction boundaries                        |
| Maximum availability everywhere                   | Increases cost without business justification                        |
| Architecture by average latency                   | Hides tail-latency problems                                          |
| Weighted scoring of mandatory safety requirements | Allows invalid candidates to appear acceptable                       |
| Unverified capacity claims                        | Confuses estimates with evidence                                     |
| Permanent architecture decisions                  | Ignores changing workloads and requirements                          |
| Architecture without operations                   | Neglects ownership, monitoring and recovery                          |

## **19.3. Architecture review methodology**

A professional architecture review should cover at least five dimensions.

| Review dimension        | Questions                                                            |
| ----------------------- | -------------------------------------------------------------------- |
| Business suitability    | Does the design solve the intended problem?                          |
| Technical correctness   | Are invariants and transaction boundaries enforceable?               |
| Quality attributes      | Can performance, reliability and security requirements be satisfied? |
| Operational feasibility | Can the organization deploy, monitor and recover the system?         |
| Economic feasibility    | Are lifecycle costs and risks justified?                             |

Reviewers should challenge assumptions and mechanisms rather than simply express preferences for particular technologies.

## **19.4. Architecture review checklist**

**Engineering architecture review**

0/20

Business objectives, scope and stakeholders are explicit.

Hard constraints are separated from optimization preferences.

Financial invariants and transaction boundaries are documented.

Workload and growth assumptions are quantified.

Alternative architectures have been evaluated.

Pareto dominance and stakeholder priorities are understood.

Capacity and latency estimates identify their assumptions.

Bottlenecks have been measured or marked unverified.

Failure modes and recovery mechanisms are documented.

Security and trust boundaries are explicit.

Data ownership and consistency requirements are defined.

TCO, opportunity cost and operational burden are considered.

Irreversible decisions receive appropriate investigation.

HLD, LLD and interface contracts are consistent.

Architecture decisions have documented rationale.

Fitness functions protect important architectural properties.

Requirements traceability connects design to evidence.

Actual experiments are distinguished from proposed guarantees.

Unresolved risks and requirement conflicts are visible.

Architecture evolution and reconsideration triggers are defined.

&#x20;Copy engineering checklist

This is a reusable architecture review artifact, not a knowledge assessment.

## **19.5. When should architecture be reconsidered?**

Architecture reconsideration is justified when a previously valid assumption no longer holds.

Examples include:

- Demand exceeds validated capacity.
- Operational costs exceed the business value delivered.
- A regulatory requirement changes.
- Existing transaction boundaries no longer support business workflows.
- The team cannot maintain the required delivery velocity.
- Reliability targets cannot be achieved with the existing design.
- New geographic requirements change latency or durability constraints.

Architecture should not be replaced merely because it is old.

# **20. Summary, Further Reading and Next Lesson**

## **20.1. Consolidated engineering knowledge**

| Concept                      | Fundamental understanding                         |
| ---------------------------- | ------------------------------------------------- |
| Engineering trade-off        | Improving one characteristic may worsen another   |
| Hard constraint              | Mandatory feasibility condition                   |
| Soft constraint              | Negotiable preference                             |
| Design space                 | Collection of candidate architectures             |
| Multi-objective optimization | Evaluate competing objectives together            |
| Pareto dominance             | Identify objectively inferior alternatives        |
| Pareto frontier              | Set of nondominated feasible alternatives         |
| Weighted utility             | Evaluate stakeholder preferences                  |
| Sensitivity analysis         | Determine decision stability                      |
| Opportunity cost             | Value sacrificed by allocating resources          |
| TCO                          | Lifecycle ownership cost                          |
| Risk analysis                | Evaluate uncertain negative outcomes              |
| Reversibility                | Cost and difficulty of changing a decision        |
| Essential complexity         | Complexity inherent in the problem                |
| Accidental complexity        | Complexity introduced by the solution             |
| Technical debt               | Future engineering burden                         |
| Evolutionary architecture    | Guided incremental architecture change            |
| Architectural tactic         | Mechanism influencing a quality attribute         |
| Fitness function             | Executable architectural evaluation               |
| ATAM                         | Scenario-driven architecture trade-off evaluation |
| ADR                          | Recorded architectural decision and rationale     |
| Traceability                 | Connection between requirements and evidence      |

## **20.2. Master mathematical formula reference**

| Concept                             | Formula                                 |
| ----------------------------------- | --------------------------------------- |
| Constrained optimization            | \\(\min f(x),\ g_i(x)\leq0\\)           |
| Weighted utility                    | \\(U(a)=\sum_iw_is_i(a)\\)              |
| Expected utility                    | \\(E[U]=\sum_iP_iU_i\\)                 |
| Expected loss                       | \\(E[L]=\sum_iP_iL_i\\)                 |
| Minimax regret                      | \\(\min_a\max_s Regret(a,s)\\)          |
| Discounted lifecycle cost           | \\(C_0+\sum_t C_t/(1+r)^t\\)            |
| Compound growth                     | \\(V_t=V_0(1+g)^t\\)                    |
| Average throughput                  | \\(N/T\\)                               |
| Estimated peak throughput           | \\(\lambda\_{avg}F\_{peak}\\)           |
| Replica requirement                 | \\(\lceil\lambda/(Cu)\rceil\\)          |
| Little's Law                        | \\(L=\lambda W\\)                       |
| Bottleneck capacity                 | \\(\min(C_1,\ldots,C_n)\\)              |
| M/M/1 mean response time            | \\(1/(\mu-\lambda)\\)                   |
| Batch service capacity              | \\(n/(F+nS)\\)                          |
| Backlog accumulation                | \\(\lambda T\\)                         |
| Backlog recovery time               | \\(B/(\mu-\lambda)\\)                   |
| Independent serial availability     | \\(\prod_i A_i\\)                       |
| Ideal parallel availability         | \\(1-\prod_i(1-A_i)\\)                  |
| Time-based error budget             | \\(T(1-A)\\)                            |
| Financial conservation              | \\(\sum_iB'\_i=\sum_iB_i\\)             |
| Journal balancing                   | \\(\sum_ie_i.Amount=0\\)                |
| Architecture dependency conformance | \\(E\_{actual}\subseteq E\_{allowed}\\) |

## **20.3. Recommended books**

| Book                                                | Author                               | Relevant subject                            |
| --------------------------------------------------- | ------------------------------------ | ------------------------------------------- |
| Software Architecture in Practice                   | Bass, Clements and Kazman            | Quality attributes and architecture tactics |
| Software Architecture: The Hard Parts               | Neal Ford and collaborators          | Architectural trade-offs                    |
| Fundamentals of Software Architecture               | Mark Richards and Neal Ford          | Architecture fundamentals                   |
| Building Evolutionary Architectures                 | Ford and collaborators               | Fitness functions and guided evolution      |
| Designing Data-Intensive Applications               | Martin Kleppmann and Chris Riccomini | Data consistency and distributed trade-offs |
| Systems Performance                                 | Brendan Gregg                        | Performance methodology                     |
| Performance Modeling and Design of Computer Systems | Mor Harchol-Balter                   | Queueing and capacity modeling              |
| A Philosophy of Software Design                     | John Ousterhout                      | Complexity management                       |
| Release It!                                         | Michael Nygard                       | Production reliability                      |
| The Software Architect Elevator                     | Gregor Hohpe                         | Enterprise architecture decisions           |
| Site Reliability Engineering                        | Google SRE contributors              | Reliability and operational engineering     |
| Staff Engineer                                      | Will Larson                          | Technical leadership and decision-making    |

## **20.4. Foundational research and technical references**

| Reference                                   | Contribution                                          |
| ------------------------------------------- | ----------------------------------------------------- |
| No Silver Bullet — Fred Brooks              | Essential and accidental complexity                   |
| Architecture Tradeoff Analysis Method — SEI | Scenario-driven architecture evaluation               |
| Amdahl's Law                                | Limits of parallel speedup                            |
| Universal Scalability Law — Neil Gunther    | Contention and coherency costs                        |
| CAP theorem — Gilbert and Lynch             | Distributed consistency and availability limits       |
| PACELC — Daniel Abadi                       | Partition and normal-operation trade-offs             |
| ISO/IEC/IEEE 42010                          | Architecture description                              |
| Little's Law — John Little                  | Relationship between throughput, concurrency and time |

Technical resources:

| Resource                         | Link                                                                                                                 |
| -------------------------------- | -------------------------------------------------------------------------------------------------------------------- |
| Software Engineering Institute   | [SEI Architecture Research](https://www.sei.cmu.edu/?utm_source=chatgpt.com)                                         |
| Azure Architecture Center        | [Architecture guidance](https://learn.microsoft.com/en-us/azure/architecture/?utm_source=chatgpt.com)                |
| Azure Well-Architected Framework | [Quality and architecture pillars](https://learn.microsoft.com/en-us/azure/well-architected/?utm_source=chatgpt.com) |
| Google SRE                       | [SRE books](https://sre.google/books/?utm_source=chatgpt.com)                                                        |
| AWS Builders' Library            | [Distributed engineering articles](https://aws.amazon.com/builders-library/?utm_source=chatgpt.com)                  |
| Microsoft .NET                   | [.NET architecture guides](https://learn.microsoft.com/en-us/dotnet/architecture/?utm_source=chatgpt.com)            |
| Architecture Decision Records    | [ADR resources](https://adr.github.io/?utm_source=chatgpt.com)                                                       |
| SQLite                           | [Transaction documentation](https://www.sqlite.org/lang_transaction.html?utm_source=chatgpt.com)                     |
| C4 Model                         | [Architecture visualization](https://c4model.com/?utm_source=chatgpt.com)                                            |
| Jepsen                           | [Consistency models](https://jepsen.io/consistency?utm_source=chatgpt.com)                                           |

These references are provided for further study. Their latest revisions were not independently audited in this lesson.

## **20.5. Phase 01 completion**

Phase 01 — System Design and Engineering Fundamentals

# **10 / 10 lessons**

001 — Introduction to Systems and System Design

002 — Systems Thinking, Components, Interfaces and Boundaries

003 — Functional Requirements and Business Requirements

004 — Non-Functional Requirements and Quality Attributes

005 — Client-Server Architecture and Request-Response Models

006 — State, Statelessness, Sessions and Persistence

007 — Correctness, Invariants, Preconditions and Postconditions

008 — Abstraction, Encapsulation, Coupling and Cohesion

009 — High-Level Design, Low-Level Design and Architecture Diagrams

010 — Engineering Trade-offs, Constraints and System Design Methodology

Overall roadmap progress

**10 / 330 lessons**

3.03% of the complete roadmap. Progress represents lesson delivery, not independently verified mastery.

## **20.6. Phase 01 milestone — Engineering foundations**

The original Phase 01 milestone is a basic client-server banking application. Under the updated standalone-learning approach, we have instead consolidated its educational objectives through independent implementations, architecture models, financial transaction experiments and the complete banking design case study.

No cumulative project or ZIP artifact was created.

The principal implementation limitation is the unavailable .NET SDK. The C# code remains unverified, while the Python calculations, batching experiments and SQLite financial transaction experiments were actually executed.

The architecture choice, stakeholder scores, workload forecasts, infrastructure costs and Azure deployment are illustrative engineering decisions made for the case study rather than approved production requirements.

## **20.7. Next phase — Performance, Mathematics and Measurement Fundamentals**

Phase 02 develops the quantitative foundations required for advanced performance engineering, capacity planning, distributed systems and large-scale architecture.

| Lesson | Topic                                                             |
| ------ | ----------------------------------------------------------------- |
| 011    | Time, Units, Data Sizes and Engineering Calculations              |
| 012    | Latency, Response Time, Service Time and Waiting Time             |
| 013    | Throughput, Goodput, Bandwidth, RPS, QPS, TPS and IOPS            |
| 014    | Concurrency, Parallelism and In-Flight Requests                   |
| 015    | Utilization, Saturation, Capacity and Bottlenecks                 |
| 016    | Mean, Median, Variance, Standard Deviation and Probability        |
| 017    | Percentiles, Quantiles, Histograms and Distributions              |
| 018    | Tail Latency, Fan-Out, Jitter and Latency Amplification           |
| 019    | Queueing Theory Fundamentals and Little's Law                     |
| 020    | Benchmarking, Sampling, Measurement Bias and Coordinated Omission |

This phase will establish the mathematical and experimental foundations needed to reason about system performance rather than rely on intuition.

## **20.8. Prompt for Lesson 011**

Start Lesson 011 — Time, Units, Data Sizes and Engineering Calculations.\
\
Begin Phase 02 — Performance, Mathematics and Measurement Fundamentals of our System Design Engineering Master Roadmap and follow our established 20-section learning standard.\
\
Teach me in full technical detail, including dimensional analysis, SI units, IEC binary units, bits and bytes, decimal versus binary prefixes, KB versus KiB, MB versus MiB, GB versus GiB, TB versus TiB, network bandwidth units, storage capacity units, time units from nanoseconds to years, frequency and clock cycles, CPU frequency, CPU time versus wall-clock time, monotonic versus wall clocks, timer resolution, measurement precision and accuracy, timestamp representations, Unix time, .NET DateTime, DateTimeOffset, TimeSpan, Stopwatch, Python time and perf_counter_ns, floating-point precision, integer overflow, rounding errors, checked arithmetic, BigInteger, decimal arithmetic, significant figures, scientific notation, orders of magnitude, unit conversion, data serialization overhead, encoding sizes, Unicode and UTF-8, memory alignment, object overhead, storage amplification, compression ratios, replication factors, bandwidth-delay calculations, transfer-time estimation, daily and annual data-volume estimation, exponential growth, capacity headroom and back-of-the-envelope engineering calculations.\
\
Include detailed mathematical derivations, internal diagrams, interactive unit-conversion and capacity calculators, standalone C#/.NET and Python implementations, controlled timing and data-size experiments, enterprise banking scenarios and practical laboratories.\
\
Include a complete worked banking capacity-estimation case study covering API traffic, transaction records, financial journals, database storage, indexes, replication, backups, network bandwidth, memory requirements and long-term growth. Distinguish actual execution results from theoretical calculations and illustrative assumptions.\
\
No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 011&#x20;
