---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 6.1 — Fleet Cost Modeling, Forecasts and Tenant Budgets**

**CCDV-P · Domain 6 — Cost and Latency Optimization at Scale**

**Core principle:** A production AI platform must treat model inference expenditure as a governed execution resource. Every model invocation, agent workflow, retry, tool operation and delegated task contributes to the financial cost of achieving a business outcome.

A financially reliable agent is not simply one that uses an inexpensive model. It is one that achieves acceptable outcomes within authorized spending limits, produces attributable usage records and behaves predictably when financial resources become constrained.

We will restart Lesson 6.1 using the comprehensive professional deep-dive standard established by Lessons 2.1, 2.2 and the revised Lesson 6.3.

Our primary scenario remains the enterprise banking refund assistant, with additional architectural applications to Universal Agent Harness and CoreBase DevFlow.

Examination domain weight

# **8%**

Skill area

**Cost architecture**

Learning level

Professional / Senior AI Engineer

Suggested study duration

3–4 hours, including implementation

## **Lesson structure**

| Part | Technical focus                                                         |
| ---- | ----------------------------------------------------------------------- |
| I    | AI fleet economics — first principles                                   |
| II   | Model usage accounting and cost attribution                             |
| III  | Fleet cost modeling and financial optimization                          |
| IV   | Demand forecasting and capacity economics                               |
| V    | Tenant budgets and financial execution controls                         |
| VI   | Practical Python implementation and verification                        |
| VII  | Enterprise architecture and project applications                        |
| VIII | Architecture decisions, production diagnostics and examination insights |

The lesson will remain entirely in the chat, without a downloadable Markdown file or mandatory quizzes.

# **Part I — AI Fleet Economics: First Principles**

## **1. Lesson objectives**

| Competency               | Engineering outcome                                                      |
| ------------------------ | ------------------------------------------------------------------------ |
| Inference economics      | Understand how model execution generates expenditure                     |
| Token accounting         | Correctly distinguish ordinary, cached and generated tokens              |
| Cost attribution         | Assign expenditure to the correct tenant, workflow and execution attempt |
| Agent cost amplification | Quantify the effect of retries, loops and parallel delegation            |
| Unit economics           | Measure cost per accepted business outcome                               |
| Fleet cost modeling      | Estimate expenditure across heterogeneous workloads                      |
| Demand forecasting       | Construct volume, usage and price-based expenditure forecasts            |
| Scenario analysis        | Evaluate baseline, optimistic and stress conditions                      |
| Capacity economics       | Relate concurrency, throughput, latency and resource demand              |
| Financial governance     | Establish organizational, tenant and execution spending limits           |
| Budget reservations      | Prevent concurrent agents from overspending available funds              |
| Cost settlement          | Reconcile reserved expenditure with actual usage                         |
| Financial idempotency    | Prevent duplicate settlement and reservation errors                      |
| Budget recovery          | Handle interrupted requests and uncertain provider charges               |
| Operational diagnostics  | Investigate unexpected expenditure                                       |
| Production verification  | Independently test financial controls                                    |

The primary implementation objective is to develop a **concurrency-safe financial execution controller** that can authorize, reserve, settle and reconcile model expenditure.

## **2. Why production AI costs are different**

Traditional enterprise applications generally exhibit relatively predictable execution paths.

For example, a conventional refund-status endpoint may perform:

```
Authenticate employee
    ↓
Authorize refund access
    ↓
Query refund database
    ↓
Return structured response
```

The resource consumption of this operation may vary with infrastructure load, but the application generally knows its principal execution stages before it starts.

An agentic investigation introduces a different computational model.

\#chatgpt-mermaid-\_r_6cu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6cu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6cu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6cu\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6cu\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6cu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6cu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6cu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6cu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6cu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6cu\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6cu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6cu\_ p{margin:0;}#chatgpt-mermaid-\_r_6cu\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6cu\_ .label text,#chatgpt-mermaid-\_r_6cu\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .node rect,#chatgpt-mermaid-\_r_6cu\_ .node circle,#chatgpt-mermaid-\_r_6cu\_ .node ellipse,#chatgpt-mermaid-\_r_6cu\_ .node polygon,#chatgpt-mermaid-\_r_6cu\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .rough-node .label text,#chatgpt-mermaid-\_r_6cu\_ .node .label text,#chatgpt-mermaid-\_r_6cu\_ .image-shape .label,#chatgpt-mermaid-\_r_6cu\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6cu\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .rough-node .label,#chatgpt-mermaid-\_r_6cu\_ .node .label,#chatgpt-mermaid-\_r_6cu\_ .image-shape .label,#chatgpt-mermaid-\_r_6cu\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6cu\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6cu\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6cu\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6cu\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6cu\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6cu\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6cu\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6cu\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6cu\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6cu\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6cu\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6cu\_ .icon-shape,#chatgpt-mermaid-\_r_6cu\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6cu\_ .icon-shape p,#chatgpt-mermaid-\_r_6cu\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6cu\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6cu\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6cu\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6cu\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6cu\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6cu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6cu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6cu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6cu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6cu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6cu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6cu\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6cu\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6cu\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6cu\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6cu\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .node rect,#chatgpt-mermaid-\_r_6cu\_ .node circle,#chatgpt-mermaid-\_r_6cu\_ .node ellipse,#chatgpt-mermaid-\_r_6cu\_ .node polygon,#chatgpt-mermaid-\_r_6cu\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6cu\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6cu\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6cu\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6cu\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6cu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Investigate refund R-101Model plans investigationRetrieve refund recordModel evaluates evidenceRetrieve banking policyRetrieve transaction historyModel reasons aboutevidenceSufficient evidence?Additional retrieval orreasoningGenerate explanationIndependent verificationNoYes

The number of model calls, amount of context, reasoning requirements and tool invocations can vary between executions.

### **2.1 Traditional application versus agentic application**

| Dimension             | Traditional application         | Agentic application                   |
| --------------------- | ------------------------------- | ------------------------------------- |
| Execution path        | Usually predefined              | Can vary dynamically                  |
| Number of operations  | Relatively predictable          | Depends on agent behavior             |
| Input size            | Often bounded by schema         | Can grow through conversation         |
| Output size           | Usually predefined structure    | Variable generation                   |
| External dependencies | Known integration paths         | Dynamically selected tools            |
| Retry expenditure     | Usually infrastructure-oriented | May include additional paid inference |
| Parallel execution    | Explicit application logic      | May include model-directed delegation |
| Cost attribution      | Service or transaction          | Tenant, task, agent and attempt       |
| Spending control      | Infrastructure quotas           | Runtime financial admission control   |

This does not mean that traditional applications are always inexpensive or deterministic.

It means that agentic execution introduces additional dimensions of financial uncertainty.

### **2.2 The unpredictable investigation problem**

Consider three employees submitting similar refund investigation requests.

| Execution       | Model calls | Tool calls | Total input tokens | Total output tokens |
| --------------- | ----------- | ---------- | ------------------ | ------------------- |
| Investigation A | 2           | 1          | 12,000             | 1,500               |
| Investigation B | 5           | 4          | 48,000             | 4,000               |
| Investigation C | 12          | 10         | 180,000            | 12,000              |

All three investigations belong to the same business capability.

Their financial costs can nevertheless differ substantially.

An architecture that budgets only for the average investigation may fail when more complex cases arrive concurrently.

**Financial predictability requires explicit bounds on execution, not merely historical cost averages.**

## **3. Understanding AI fleet economics**

### **3.1 What constitutes an AI fleet?**

An AI fleet is a collection of agent executions, model invocations, tools and supporting infrastructure operating under shared organizational controls.

Examples include:

- Customer support agents.
- Financial investigation assistants.
- Compliance document-processing agents.
- Coding agents working on independent software tasks.
- Evaluation agents testing model outputs.
- Supervisor agents coordinating multiple specialized workers.

Each workload consumes resources differently.

A fleet cost model must account for this heterogeneity.

### **3.2 Cost hierarchy**

**Organization**

Total AI platform expenditure

Tenant A

Tenant B

**Workflow**

Business objective or logical task

Supervisor agent

Delegated workers

**Billable execution attempts**

Model calls · Tool calls · Retrieval · Verification

### **3.3 Logical workload versus billable attempt**

Consider a single refund investigation.

It may contain:

- One logical business task.
- One supervisor execution.
- Three delegated worker executions.
- Eight successful model invocations.
- Two failed model attempts.
- Six enterprise API requests.
- One independent evaluation.

The customer sees one investigation.

The financial ledger sees multiple separately attributable operations.

This distinction is essential for reliable chargeback and forecasting.

### **3.4 Cost attribution identifiers**

A useful financial event should identify the following entities.

| Identifier            | Purpose                                               |
| --------------------- | ----------------------------------------------------- |
| `organization_id`     | Organizational financial ownership                    |
| `tenant_id`           | Tenant-level expenditure attribution                  |
| `workflow_id`         | Logical business task                                 |
| `run_id`              | Particular execution of the task                      |
| `agent_id`            | Supervisor or delegated worker                        |
| `attempt_id`          | Individual billable attempt                           |
| `provider_request_id` | Correlation with provider evidence                    |
| `price_version`       | Rate card used for calculation                        |
| `budget_period_id`    | Financial period against which spending is authorized |

Do not use a provider request identifier as the sole logical workflow identifier.

A single logical task may produce many provider requests.

Conversely, repeated ingestion of the same provider usage event must not cause repeated financial settlement.

## **4. Understanding cost components**

Model expenditure is only one component of an AI platform's total operating cost.

### **4.1 Direct model costs**

Direct model costs can include ordinary input processing, cache creation, cache reads, output generation and other provider-billed features.

These costs depend on the selected model, service tier, execution mode and applicable pricing policy.

### **4.2 Supporting execution costs**

| Cost category       | Example                                            |
| ------------------- | -------------------------------------------------- |
| Retrieval           | Vector database queries and reranking              |
| Embeddings          | Document indexing and query embeddings             |
| External tools      | Paid search or third-party data services           |
| Sandboxed execution | Coding-agent compute environments                  |
| Storage             | Conversation checkpoints and engineering artifacts |
| Network             | Cross-region data transfer                         |
| Observability       | Trace ingestion and retention                      |
| Human review        | Compliance or quality verification                 |
| Orchestration       | Worker scheduling and queue infrastructure         |

### **4.3 Fixed versus variable costs**

Fixed costs do not immediately change with each additional task.

Examples include baseline infrastructure subscriptions and reserved operational capacity.

Variable costs increase with execution activity.

Examples include model tokens, paid tool invocations and metered sandbox usage.

Some costs are mixed.

A compute service might have a fixed baseline allocation plus additional metered capacity when demand increases.

### **4.4 Direct versus allocated costs**

A model invocation can often be directly attributed to a particular tenant.

Shared platform infrastructure may require allocation according to an approved policy.

For example, a shared monitoring system could be allocated based on request volume, trace ingestion or another defensible usage measure.

The allocation methodology should be explicit.

Do not assign shared costs arbitrarily and present the resulting tenant totals as exact direct measurements.

## **5. The difference between expenditure and business value**

A production platform should not optimize model expenditure in isolation.

The relevant objective is the cost of achieving an acceptable business outcome.

Consider two hypothetical refund-assistant configurations.

| Metric                            | Configuration A | Configuration B |
| --------------------------------- | --------------- | --------------- |
| Cost per submitted investigation  | $0.10           | $0.08           |
| Independently acceptable outcomes | 80%             | 60%             |
| Cost per accepted outcome         | $0.1250         | $0.1333         |

Configuration B costs less per submitted request.

However, it costs more per genuinely acceptable outcome.

### **5.1 Unit economics formula**

\\[ C\_{\text{accepted}} = \frac{C\_{\text{total expenditure}}} {N\_{\text{accepted outcomes}}} \\]

If no outcomes are accepted, the metric is undefined. It must not be represented as zero expenditure per outcome.

### **5.2 Why failed executions belong in the numerator**

Suppose a fleet spends $10,000 processing 100,000 tasks.

Of those tasks, 80,000 produce acceptable results.

The cost per accepted outcome is:

\\[ \frac{10{,}000}{80{,}000} =\\$0.125 \\]

The numerator includes expenditure on failed executions.

Removing failed-task expenditure would conceal the cost of producing the successful population.

### **5.3 Interactive unit economics simulator**

Compare two hypothetical agent configurations

Monthly submitted tasks

**100,000**



**Configuration A**

Cost per submitted task ($)

Acceptance

**80%**



Monthly expenditure

**$10,000**

Accepted outcomes

**80,000**

Cost per accepted outcome

# **$0.1250**

**Configuration B**

Cost per submitted task ($)

Acceptance

**60%**



Monthly expenditure

**$8,000**

Accepted outcomes

**60,000**

Cost per accepted outcome

# **$0.1333**

**Configuration A has lower modeled cost per accepted outcome.**

Acceptance rates are independent evaluation inputs. Lower unit cost does not override mandatory quality or safety thresholds.

## **6. Cost amplification in agent execution**

Agent architectures can amplify expenditure through several independent mechanisms.

### **6.1 Sequential reasoning loops**

Suppose an agent performs ten model invocations.

The total model expenditure is:

\\[ C\_{\text{run}}=\sum\_{i=1}^{10}C_i \\]

The difficulty is that \\(C_i\\) may increase as the conversation grows.

A model-call limit alone is therefore insufficient. The execution controller should also bound input size, output generation and total expenditure.

### **6.2 Retry amplification**

Consider an agent invocation with an independent retryable failure probability \\(p\\), allowing at most \\(K\\) total attempts.

Under a simplified independent-failure model:

\\[ E[A]=1+p+p^2+\cdots+p^{K-1} \\]

For \\(p\ne1\\):

\\[ E[A]=\frac{1-p^K}{1-p} \\]

This estimates expected attempt count, not necessarily expected billed cost.

Different failure types may consume different resources, and some failed requests may have uncertain charges.

### **6.3 Delegation amplification**

A supervisor may create several worker agents. Each worker can independently invoke models and tools.

For example:

\#chatgpt-mermaid-\_r_6e2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6e2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6e2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6e2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6e2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6e2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6e2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6e2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6e2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6e2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6e2\_ p{margin:0;}#chatgpt-mermaid-\_r_6e2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6e2\_ .label text,#chatgpt-mermaid-\_r_6e2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .node rect,#chatgpt-mermaid-\_r_6e2\_ .node circle,#chatgpt-mermaid-\_r_6e2\_ .node ellipse,#chatgpt-mermaid-\_r_6e2\_ .node polygon,#chatgpt-mermaid-\_r_6e2\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .rough-node .label text,#chatgpt-mermaid-\_r_6e2\_ .node .label text,#chatgpt-mermaid-\_r_6e2\_ .image-shape .label,#chatgpt-mermaid-\_r_6e2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6e2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .rough-node .label,#chatgpt-mermaid-\_r_6e2\_ .node .label,#chatgpt-mermaid-\_r_6e2\_ .image-shape .label,#chatgpt-mermaid-\_r_6e2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6e2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6e2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6e2\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6e2\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6e2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6e2\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6e2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6e2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6e2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6e2\_ .icon-shape,#chatgpt-mermaid-\_r_6e2\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6e2\_ .icon-shape p,#chatgpt-mermaid-\_r_6e2\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6e2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6e2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6e2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6e2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6e2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6e2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6e2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6e2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6e2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6e2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6e2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6e2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6e2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6e2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6e2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .node rect,#chatgpt-mermaid-\_r_6e2\_ .node circle,#chatgpt-mermaid-\_r_6e2\_ .node ellipse,#chatgpt-mermaid-\_r_6e2\_ .node polygon,#chatgpt-mermaid-\_r_6e2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6e2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6e2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6e2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6e2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6e2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SupervisorWorker AWorker BWorker CFour model callsFour model callsFour model callsTwo supervisor calls

The workflow contains 14 model invocations.

A supervisor-level limit of two calls would not constrain the full workflow if delegated workers are excluded from its budget.

### **6.4 Verification amplification**

Independent verification can introduce additional model calls, retrieval and human review.

This expenditure is not necessarily wasteful.

A $0.02 verification stage may prevent a $0.10 rework cycle or a much more consequential business failure.

The objective is to optimize complete execution economics, including the value of appropriate quality controls.

### **6.5 Combined amplification model**

A useful conceptual relationship is:

\\[ C\_{\text{workflow}} = C\_{\text{supervisor}} +C\_{\text{workers}} +C\_{\text{retries}} +C\_{\text{verification}} +C\_{\text{tools}} +C\_{\text{infrastructure}} \\]

The categories must be defined so that the same attempt is not counted twice.

For example, if worker expenditure already includes retry charges, do not add those charges again in a separate retry category.

## **7. Financial governance as a runtime concern**

Financial governance cannot depend exclusively on a dashboard that reports expenditure after execution.

A dashboard can reveal that a budget was exceeded.

It cannot retroactively prevent the expenditure.

A financially governed runtime requires controls before, during and after dispatch.

| Lifecycle stage       | Financial control                                  |
| --------------------- | -------------------------------------------------- |
| Before execution      | Establish authorized budget and applicable pricing |
| Before model dispatch | Calculate conservative reservation                 |
| During execution      | Track remaining resources and deadlines            |
| After execution       | Record actual reported usage                       |
| On ambiguous failure  | Preserve uncertain financial liability             |
| On completion         | Release unused reservations                        |
| After billing         | Reconcile against authoritative provider records   |

This establishes the fundamental lifecycle used throughout the remainder of the lesson.

\#chatgpt-mermaid-\_r_6eb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6eb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6eb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6eb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6eb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6eb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6eb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6eb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6eb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6eb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6eb\_ p{margin:0;}#chatgpt-mermaid-\_r_6eb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6eb\_ .label text,#chatgpt-mermaid-\_r_6eb\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .node rect,#chatgpt-mermaid-\_r_6eb\_ .node circle,#chatgpt-mermaid-\_r_6eb\_ .node ellipse,#chatgpt-mermaid-\_r_6eb\_ .node polygon,#chatgpt-mermaid-\_r_6eb\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .rough-node .label text,#chatgpt-mermaid-\_r_6eb\_ .node .label text,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label,#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6eb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .rough-node .label,#chatgpt-mermaid-\_r_6eb\_ .node .label,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label,#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6eb\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6eb\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6eb\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6eb\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6eb\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6eb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6eb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape,#chatgpt-mermaid-\_r_6eb\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape p,#chatgpt-mermaid-\_r_6eb\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6eb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6eb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6eb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6eb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6eb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6eb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6eb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6eb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6eb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6eb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6eb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .node rect,#chatgpt-mermaid-\_r_6eb\_ .node circle,#chatgpt-mermaid-\_r_6eb\_ .node ellipse,#chatgpt-mermaid-\_r_6eb\_ .node polygon,#chatgpt-mermaid-\_r_6eb\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6eb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6eb\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6eb\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6eb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6eb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}EstimateAuthorizeReserveExecuteSettleReconcileImprove forecast

# **Part II — Model Usage Accounting and Cost Attribution**

The original roadmap explicitly identifies cost per acceptable outcome, real usage reporting and budget-service implementation as the objectives of Domain 6. This part develops the accounting foundation required to implement those objectives.&#x20;

CCDV-P-Professional-Learning-Roadmap.md



## **8. Understanding model billing categories**

The simplest model pricing formula is:

\\[ C\_{\text{model}} = \frac{T_iP_i+T_oP_o}{10^6} \\]

Where:

| Symbol    | Meaning                         |
| --------- | ------------------------------- |
| \\(T_i\\) | Input tokens                    |
| \\(T_o\\) | Output tokens                   |
| \\(P_i\\) | Input price per million tokens  |
| \\(P_o\\) | Output price per million tokens |

However, this formula is insufficient for a cache-aware Claude application.

The accounting system needs to distinguish the applicable categories of input processing.

### **8.1 Instructional rate card**

Throughout Lesson 6.1, we will use the same illustrative pricing assumptions as Lessons 6.2 and 6.3.

| Billing category           | USD per million tokens |
| -------------------------- | ---------------------- |
| Ordinary input             | $3.00                  |
| Five-minute cache creation | $3.75                  |
| One-hour cache creation    | $6.00                  |
| Cache read                 | $0.30                  |
| Output                     | $15.00                 |

These are fixed teaching rates, not a live quotation for a particular model.

Using a fixed rate card allows us to isolate cost-modeling behavior from changes in commercial pricing.

### **8.2 Extended cost formula**

\\[ C= \frac{ IP_i+W_5P_5+W\_{60}P\_{60}+RP_r+OP_o }{10^6} \\]

Where:

- \\(I\\) is ordinary input.
- \\(W_5\\) is five-minute cache creation.
- \\(W\_{60}\\) is one-hour cache creation.
- \\(R\\) is cache-read input.
- \\(O\\) is output.

Any separately billed tools, service tiers or infrastructure costs must be modeled in addition to this token-based formula.

### **8.3 Worked example**

Suppose one model invocation reports:

| Token category       | Tokens    | Rate / million | Cost        |
| -------------------- | --------- | -------------- | ----------- |
| Ordinary input       | 1,000     | $3.00          | $0.0030     |
| Five-minute creation | 2,000     | $3.75          | $0.0075     |
| One-hour creation    | 0         | $6.00          | $0          |
| Cache read           | 6,000     | $0.30          | $0.0018     |
| Output               | 500       | $15.00         | $0.0075     |
| **Total**            | **9,500** |                | **$0.0198** |

The total logical input is 9,000 tokens.

The total reported input and output volume is 9,500 tokens.

The model charge is $0.0198 under our instructional pricing assumptions.

### **8.4 Why an average token price is dangerous**

Suppose an application records only:

```
{
  "total_tokens": 9500
}
```

It has discarded the distribution of tokens across billing categories.

Two requests with the same total token count can have very different costs.

### **Cost of 10,000 tokens by billing category**

Cache reads

**$0.0030**



Ordinary input

**$0.0300**



5-minute writes

**$0.0375**



1-hour writes

**$0.0600**



Output

**$0.1500**



Illustrative fixed rate card. Equal token quantities do not imply equal financial charges.

A production financial system must preserve the original token categories.

## **9. Interactive model expenditure calculator**

The following calculator demonstrates how changes to cache creation, cache reads and output length affect the charge for an individual model invocation.

Fixed instructional pricing · USD

Ordinary input tokens

**1,000**



5-minute creation tokens

**2,000**



1-hour creation tokens

**0**



Cache-read tokens

**6,000**



Output tokens

**500**



Modeled request charge

# **$0.01980**

Ordinary input

$0.00300

5-minute write

$0.00750

1-hour write

$0.00000

Cache read

$0.00180

Output

$0.00750

Total logical input

**9,000 tokens**

Ordinary-input counterfactual

**$0.03450**

Cache-related net saving

## **$0.01470**

Saving across request

## **42.6%**

### **9.1 Experiment interpretation**

Observe the effect of increasing output tokens while leaving input unchanged.

Because the illustrative output rate is five times the ordinary input rate, output generation can dominate expenditure even when the application achieves substantial input cache reuse.

Now increase cache creation without introducing additional subsequent reads.

The current request can become more expensive than ordinary processing.

This is why cache economics must be evaluated across the appropriate reuse horizon rather than only one invocation.

## **10. Versioned pricing catalogs**

### **10.1 The hard-coded pricing problem**

Consider this implementation:

```
def calculate_cost(input_tokens, output_tokens):    return (        input_tokens * 3        + output_tokens * 15    ) / 1_000_000
```

This implementation assumes:

- A single model.
- A single pricing configuration.
- No cache usage.
- No batch pricing.
- No service-tier differences.
- No pricing changes.

It may be acceptable for a narrowly defined instructional example.

It is inadequate for a heterogeneous production fleet.

### **10.2 Pricing as versioned configuration**

A production rate card should identify more than the model name.

```
rate_card:
  provider: anthropic
  model_id: illustrative-model
  deployment: direct-api

  currency: USD
  unit: per-million-tokens

  price_version: teaching-v1

  rates:
    ordinary_input: "3.00"
    cache_write_5m: "3.75"
    cache_write_1h: "6.00"
    cache_read: "0.30"
    output: "15.00"
```

For production use, additional selectors may include:

| Selector              | Why it matters                                                    |
| --------------------- | ----------------------------------------------------------------- |
| Provider platform     | Commercial rates can differ between deployments                   |
| Exact model version   | Model families can have multiple differently priced versions      |
| Effective date        | Historical attempts need historical rates                         |
| Service tier          | Applicable execution pricing may differ                           |
| Batch mode            | Separate asynchronous pricing                                     |
| Context-length tier   | Some model configurations may have different long-context pricing |
| Contractual agreement | Negotiated rates may differ from public prices                    |
| Region                | Commercial and infrastructure conditions may differ               |

### **10.3 Historical price integrity**

Suppose a model invocation occurs in January.

Its usage is reconciled against a provider invoice in February.

The pricing catalog changed in the meantime.

The ledger should preserve the rate card applicable to the original financial event, subject to authoritative billing corrections.

Recalculating every historical attempt using the latest published price would corrupt historical cost reporting.

### **10.4 Unknown pricing**

If the selected model has no approved rate card, the runtime has several possible policies.

| Policy                        | Behavior                                                  |
| ----------------------------- | --------------------------------------------------------- |
| Strict admission              | Reject billable execution until pricing is established    |
| Approved conservative ceiling | Reserve using an authorized upper-bound rate              |
| Monitoring-only mode          | Allow execution while explicitly reporting uncertain cost |

Monitoring-only mode is not appropriate for a strict hard-budget guarantee.

Never silently treat an unknown model price as zero.

## **11. Estimated usage versus actual usage**

A financially governed agent must distinguish three different quantities.

| Quantity               | Purpose                                                    |
| ---------------------- | ---------------------------------------------------------- |
| Estimated usage        | Forecast likely resource consumption                       |
| Reserved usage or cost | Establish a conservative pre-execution financial allowance |
| Actual reported usage  | Settle expenditure after execution                         |

These quantities are not interchangeable.

### **11.1 Preflight token counting**

Claude provides a token-counting endpoint that accepts structured message inputs, allowing applications to estimate input volume before dispatching an inference request.

```
import osfrom anthropic import Anthropicclient = Anthropic()model_id = os.environ["CLAUDE_MODEL_ID"]messages = [    {        "role": "user",        "content": (            "Investigate the synthetic refund "            "record R-101."        ),    }]count = client.messages.count_tokens(    model=model_id,    system=SYSTEM_INSTRUCTIONS,    messages=messages,    tools=AUTHORIZED_TOOLS,)estimated_input = count.input_tokens
```

Anthropic documents that token counting is free but independently rate-limited. Its count is an estimate, and it does not execute prompt-cache lookup. Certain input types and server tools also have counting-endpoint restrictions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **11.2 What token counting does not establish**

A token count does not establish:

- Whether a provider cache entry remains available.
- How many tokens the model will generate.
- Whether server-side operations introduce additional resource consumption.
- Whether a retry will be required.
- How many subsequent agent stages will execute.
- The complete cost of the business workflow.

Token counting is an input to financial admission control.

It is not the complete financial admission decision.

### **11.3 Estimated versus bounded output**

Suppose historical measurements show that a particular workload generates an average of 600 output tokens.

The application configures a maximum of 2,000 output tokens.

For forecasting, 600 tokens may be appropriate.

For conservative admission, the configured maximum and any other applicable billable generation allowance are more appropriate.

Using our illustrative output price:

| Output quantity      | Modeled output charge |
| -------------------- | --------------------- |
| Expected 600 tokens  | $0.009                |
| Maximum 2,000 tokens | $0.030                |

Reserving the expected amount exposes the system to a potential $0.021 shortfall for this component alone.

### **11.4 Why a reservation is not necessarily a mathematical guarantee**

Suppose the application calculates:

\\[ C\_{\text{reserve}} = \frac{ T\_{\text{input,max}}P\_{\text{input,max}} + T\_{\text{output,max}}P\_{\text{output}} }{10^6} \\]

This is a valid upper-bound formula only if all its assumptions hold.

For example:

- The input quantity is genuinely bounded.
- The selected rate covers every possible input billing category.
- Output usage is correctly bounded.
- The provider request cannot independently trigger unbounded paid operations.
- All applicable fees have been included.

An estimated input count plus a small arbitrary margin is not automatically a strict upper bound.

Where authoritative bounds are unavailable, the application must explicitly recognize residual financial risk rather than falsely advertise an absolute spending guarantee.

## **12. Provider-reported usage and streaming accounting**

### **12.1 Usage contract**

A synthetic Claude response might contain:

```
{
  "id": "msg_example_001",
  "model": "approved-model-version",
  "usage": {
    "input_tokens": 1000,
    "cache_creation_input_tokens": 2000,
    "cache_read_input_tokens": 6000,
    "cache_creation": {
      "ephemeral_5m_input_tokens": 2000,
      "ephemeral_1h_input_tokens": 0
    },
    "output_tokens": 500
  }
}
```

The application should normalize these values into a provider-independent accounting representation.

### **12.2 Avoid double-counting cache creation**

The duration-specific creation values classify the aggregate `cache_creation_input_tokens`.

They should not be added again when calculating total logical input.

Correct:

```
total_input = (    ordinary_input    + cache_creation    + cache_read)
```

Incorrect:

```
total_input = (    ordinary_input    + cache_creation    + cache_read    + write_5m    + write_1h)
```

### **12.3 Streaming usage**

Streaming responses may expose usage information at different stages of generation.

A runtime should distinguish cumulative snapshots from incremental values.

Consider the following synthetic event sequence.

| Event               | Reported cumulative output |
| ------------------- | -------------------------- |
| Message starts      | 0                          |
| First usage update  | 100                        |
| Second usage update | 240                        |
| Final usage update  | 500                        |

The completed output usage is 500 tokens.

Adding the reported snapshots would incorrectly produce 840 tokens.

### **12.4 Finalization and interruption**

ProviderBudget serviceAgent runtimeProviderBudget serviceAgent runtime#chatgpt-mermaid-\_r_6hv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6hv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6hv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6hv\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6hv\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6hv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6hv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6hv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6hv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6hv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6hv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6hv\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6hv\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6hv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6hv\_ p{margin:0;}#chatgpt-mermaid-\_r_6hv\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_6hv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6hv\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6hv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_6hv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_6hv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_6hv\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_6hv\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6hv\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_6hv\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_6hv\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6hv\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_6hv\_ .labelText,#chatgpt-mermaid-\_r_6hv\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6hv\_ .loopText,#chatgpt-mermaid-\_r_6hv\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6hv\_ .sectionTitle,#chatgpt-mermaid-\_r_6hv\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_6hv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_6hv\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6hv\_ .noteText,#chatgpt-mermaid-\_r_6hv\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_6hv\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6hv\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6hv\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_6hv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_6hv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_6hv\_ .actor-man circle,#chatgpt-mermaid-\_r_6hv\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_6hv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6hv\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6hv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6hv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6hv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6hv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6hv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6hv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Retain unresolved reservationalt[Complete response][Stream interrupted]Reserve estimated upper-bound costReservation authorizedDispatch streaming requestInitial usageContent and cumulative usageFinal usageSettle actual modeled chargeRecord ambiguous financial outcome

The application should not interpret a broken streaming connection as proof that no expenditure occurred.

Local cancellation and remote financial liability are separate concerns.

This directly extends the ambiguous-outcome handling established in Lesson 2.2.

## **13. Financial arithmetic and rounding**

### **13.1 Why floating-point currency requires care**

Python floating-point numbers are binary approximations.

```
>>> 0.1 + 0.20.30000000000000004
```

Such representation differences are usually acceptable for statistical models and dashboards.

They become problematic when financial controls require consistent comparisons, exact duplicate detection and reproducible settlement.

### **13.2 Integer micro-USD**

One possible representation is:

```
1 USD       = 1,000,000 micro-USD
0.01 USD    =    10,000 micro-USD
0.000001 USD =        1 micro-USD
```

Our example model charge of $0.0198 becomes 19,800 micro-USD.

This supports exact integer budget comparisons.

### **13.3 Fractional micro-dollar charges**

Suppose the applicable cache-read price is $0.30 per million tokens.

One cache-read token costs 0.3 micro-USD.

An integer micro-dollar representation cannot represent this amount exactly without rounding.

The implementation therefore needs an explicit policy.

| Approach                       | Advantage                            | Limitation                                     |
| ------------------------------ | ------------------------------------ | ---------------------------------------------- |
| Round every token charge       | Simple                               | Can introduce substantial cumulative bias      |
| Round once per attempt         | Bounded rounding error per attempt   | May differ from provider aggregation           |
| Higher precision internal unit | Reduces rounding loss                | Larger integer values                          |
| Decimal arithmetic             | Flexible and exact for decimal rates | Requires consistent scale and settlement rules |

For our practical implementation, we will use integer nano-USD.

\\[ 1\text{ USD}=10^9\text{ nano-USD} \\]

Under the illustrative rate card, all per-token prices can be represented exactly.

| Category             | Nano-USD per token |
| -------------------- | ------------------ |
| Ordinary input       | 3,000              |
| Five-minute creation | 3,750              |
| One-hour creation    | 6,000              |
| Cache read           | 300                |
| Output               | 15,000             |

The earlier introductory Lesson 6.1 used micro-USD. This revised implementation increases precision to avoid fractional micro-dollar rounding for these teaching rates.

### **13.4 Rounding boundaries**

A production system should define:

- Internal accounting precision.
- Provider billing reconciliation precision.
- Customer-facing reporting precision.
- Currency conversion policy.
- Financial adjustment handling.

Do not automatically round each attempt to two decimal places.

A request costing $0.004 would display as $0.00 at cent precision. A million such requests would nevertheless cost $4,000.

## **14. Cost attribution and financial event design**

### **14.1 Trusted financial context**

The model may propose an operation.

It must not determine the financial identity under which that operation is charged.

Consider this unsafe model-generated request:

```
{
  "operation": "investigate_refund",
  "refund_id": "R-101",
  "charge_to_tenant": "another-tenant",
  "approved_budget_usd": 10000
}
```

The application must not accept those financial claims as authority.

The trusted execution context should originate from authentication, authorization and financial policy.

```
from dataclasses import dataclass@dataclass(frozen=True)class FinancialContext:    organization_id: str    tenant_id: str    workflow_id: str    run_id: str    budget_period_id: str    currency: str
```

### **14.2 Attempt-level financial event**

```
event_type: model_attempt_settled

event_id: evt-example-001

organization_id: bank-platform
tenant_id: retail-banking
workflow_id: investigate-refund
run_id: run-example-001
agent_id: policy-investigator
attempt_id: attempt-example-004

provider: anthropic
model: illustrative-model
price_version: teaching-v1

budget_period: "2026-11"

usage:
  ordinary_input: 1000
  cache_write_5m: 2000
  cache_write_1h: 0
  cache_read: 6000
  output: 500

financial:
  reserved_nano_usd: 30000000
  actual_nano_usd: 19800000
  released_nano_usd: 10200000

outcome:
  execution_status: completed
  business_acceptance: pending
```

This is an instructional internal event, not an official Claude schema.

### **14.3 Execution success is not business acceptance**

The provider can successfully return a model response that fails an independent business-quality gate.

Therefore, distinguish:

| Status              | Meaning                                                     |
| ------------------- | ----------------------------------------------------------- |
| Execution completed | A model response was obtained                               |
| Usage settled       | Its financial charge was recorded                           |
| Business accepted   | The logical output satisfied applicable acceptance criteria |
| Published           | The approved result was delivered or committed              |

These events may occur at different times.

Do not delay recognizing known model expenditure merely because the final business outcome has not yet been accepted.

### **14.4 Direct attribution versus shared allocation**

Consider a shared evaluation pipeline that tests prompts used by three tenants.

There may be no natural single tenant responsible for every evaluation request.

The platform should define whether this expenditure belongs to:

- Central platform engineering.
- The tenant requesting a specific evaluation.
- A shared cost-allocation pool.
- A product-specific financial account.

The methodology should be governed and reproducible.

# **Part III — Fleet Cost Modeling and Financial Optimization**

## **15. Bottom-up fleet cost modeling**

A professional fleet cost model begins with individual workload behavior and aggregates upward.

This is called bottom-up modeling.

### **15.1 General workload model**

Let \\(k\\) represent a workload cohort.

Then:

\\[ C\_{\text{fleet}} = \sum_k N_k E[C_k]+C\_{\text{shared}} \\]

Where:

| Symbol                   | Meaning                                               |
| ------------------------ | ----------------------------------------------------- |
| \\(N_k\\)                | Submitted workload volume                             |
| \\(E[C_k]\\)             | Expected complete cost per submitted task             |
| \\(C\_{\text{shared}}\\) | Shared expenditure not already included in task costs |

### **15.2 Why cohort separation matters**

Consider three enterprise workloads.

| Workload                   | Monthly volume | Average task cost |
| -------------------------- | -------------- | ----------------- |
| Routine customer support   | 150,000        | $0.04             |
| Compliance investigation   | 20,000         | $0.25             |
| Corporate banking analysis | 5,000          | $0.60             |

Their monthly modeled variable expenditure is:

| Workload                 | Monthly cost |
| ------------------------ | ------------ |
| Routine support          | $6,000       |
| Compliance investigation | $5,000       |
| Corporate banking        | $3,000       |
| **Total**                | **$14,000**  |

The fleet processes 175,000 tasks.

Its weighted average cost is:

\\[ 14{,}000/175{,}000=\\$0.08 \\]

An unweighted average of the three workload costs would be approximately $0.2967.

That would substantially misrepresent this fleet.

### **Volume versus financial contribution**

**Routine support**

Task volume

85.7%

Variable expenditure

42.9%

**Compliance**

Task volume

11.4%

Variable expenditure

35.7%

**Corporate banking**

Task volume

2.9%

Variable expenditure

21.4%

Synthetic workload portfolio. Low-volume cohorts can contribute a disproportionate share of total expenditure.

### **15.3 Recommended cohort dimensions**

Depending on the application, useful cohort dimensions include task class, tenant, model, workflow release, execution mode, risk class, context size and agent topology.

Avoid excessively granular segmentation when the sample size becomes too small to support reliable conclusions.

The objective is to group economically comparable executions.

## **16. Model mix and weighted inference economics**

A fleet often uses several models.

Their costs differ, and routing policies affect how frequently each is selected.

### **16.1 Synthetic model rate card**

| Illustrative model tier | Input / million | Output / million |
| ----------------------- | --------------- | ---------------- |
| Small                   | $1              | $5               |
| Medium                  | $3              | $15              |
| Large                   | $5              | $25              |

These rates are hypothetical. They are not quotations for current Haiku, Sonnet or Opus versions.

### **16.2 Workload routing mix**

Assume each invocation uses 4,000 ordinary input tokens and 800 output tokens.

| Tier   | Input cost | Output cost | Total  |
| ------ | ---------- | ----------- | ------ |
| Small  | $0.004     | $0.004      | $0.008 |
| Medium | $0.012     | $0.012      | $0.024 |
| Large  | $0.020     | $0.020      | $0.040 |

Suppose the routing distribution is:

| Tier   | Invocation proportion |
| ------ | --------------------- |
| Small  | 60%                   |
| Medium | 30%                   |
| Large  | 10%                   |

The expected cost per invocation is:

\\[ 0.6(0.008)+0.3(0.024)+0.1(0.040) \\]

\\[ =\\$0.016 \\]

At one million invocations per month, that represents $16,000 of modeled expenditure.

### **16.3 Routing distribution drift**

Now suppose the proportion routed to the large model increases from 10% to 30%, reducing the small-model share from 60% to 40%.

\\[ 0.4(0.008)+0.3(0.024)+0.3(0.040) =\\$0.0224 \\]

Expenditure becomes $22,400 per million invocations.

That is a 40% increase without any growth in total invocation volume.

This is a major reason to monitor routing distributions separately from request counts.

Detailed routing-policy design and cascade optimization are covered in Lesson 6.2.

## **17. Context growth and cumulative input economics**

A long-running agent may repeatedly submit previous messages and tool results.

If each turn adds context, the cost of the complete conversation can grow faster than the number of turns.

### **17.1 Linear context growth**

Assume:

- Initial input: \\(B\\) tokens.
- Additional context per invocation: \\(g\\) tokens.
- Number of invocations: \\(n\\).
- No caching or compaction.

The input length of invocation \\(i\\) is:

\\[ T_i=B+(i-1)g \\]

Total submitted input becomes:

\\[ \sum\_{i=1}^{n}T_i = nB+\frac{gn(n-1)}{2} \\]

The second term grows quadratically with the number of invocations.

### **17.2 Worked example**

Let \\(B=5{,}000\\), \\(g=2{,}000\\).

| Invocations | Final request input | Cumulative input |
| ----------- | ------------------- | ---------------- |
| 1           | 5,000               | 5,000            |
| 5           | 13,000              | 45,000           |
| 10          | 23,000              | 140,000          |
| 20          | 43,000              | 480,000          |
| 30          | 63,000              | 1,020,000        |

Doubling the number of invocations from ten to twenty increases cumulative input by approximately 3.43 times.

Fixed 5k input per callInput grows 2k per call

0300K600K900K1.2M19172530

This is a mathematical illustration, not a measured conversation.

### **17.3 Interactive context growth simulator**

Initial input

**5,000 tokens**



New context per invocation

**2,000 tokens**



Total invocations

**10**



Initial context

Accumulated context

Cumulative submitted input

# **140,000**

Final request input

# **23,000**

Ordinary input cost

**$0.4200**

Growth amplification

**2.80×**

Excludes output, cache discounts, tool costs and model context-window restrictions.

### **17.4 Architectural consequence**

A production runtime needs several independent constraints:

| Constraint                | Purpose                                                  |
| ------------------------- | -------------------------------------------------------- |
| Maximum model invocations | Limit execution-loop length                              |
| Maximum input context     | Limit each request's context consumption                 |
| Maximum generated output  | Limit generation per attempt                             |
| Aggregate token allowance | Control cumulative resource consumption                  |
| Monetary budget           | Control expenditure across differently priced operations |
| Overall deadline          | Prevent excessively long execution                       |

These constraints complement one another.

A monetary budget cannot replace a context-window limit, and a model-call limit cannot replace a monetary budget.

## **18. Retry economics and failure-related expenditure**

Lesson 2.2 established bounded retries, backoff, jitter and failure classification.

We now quantify their financial consequences.

### **18.1 Expected retry amplification**

Suppose a model invocation has:

- Retryable failure probability: 20%.
- Maximum total attempts: three.
- Equal hypothetical cost per attempt: $0.02.

Expected attempt count:

\\[ E[A]=1+0.2+0.2^2=1.24 \\]

Expected expenditure:

\\[ E[C]=1.24(0.02)=\\$0.0248 \\]

This represents a modeled 24% increase over a single attempt.

### **18.2 Probability of eventual completion**

Under the same independent-failure assumptions:

\\[ P(\text{completion})=1-p^K \\]

\\[ =1-0.2^3=99.2\\% \\]

This measures successful completion under the simplified failure model, not independent business acceptance.

### **18.3 Interactive retry economics simulator**

Independent failures and equal modeled charge per attempt

Retryable failure probability

**20%**



Maximum total attempts

**3**



Modeled charge per attempt ($)

Attempt 1 reached

**100.0%**



Attempt 2 reached

**20.0%**



Attempt 3 reached

**4.0%**



Expected attempt count

# **1.240**

Eventual completion probability

# **99.2%**

Expected cost per task

**$0.0248**

Maximum modeled attempt expenditure

**$0.0600**

Actual provider failures can be correlated, and unsuccessful attempts may have different or uncertain charges.

### **18.4 Correlated failure problem**

During a provider outage, successive failures are unlikely to be independent.

A request that failed because of sustained overload may be highly likely to fail again.

The simple geometric model can therefore underestimate the cost of repeated recovery attempts during incidents.

A professional runtime combines financial limits with:

- Circuit breakers.
- Bounded retry policies.
- Admission control.
- Dependency health monitoring.
- Approved fallback paths.

A retry budget should become more restrictive when repeated attempts have little probability of producing value.

## **19. Delegated worker economics**

Parallel delegation can improve elapsed time without reducing total work.

### **19.1 Sequential versus parallel execution**

Suppose a supervisor uses three specialist workers.

| Component           | Cost       |
| ------------------- | ---------- |
| Supervisor planning | $0.020     |
| Worker A            | $0.030     |
| Worker B            | $0.040     |
| Worker C            | $0.050     |
| Consolidation       | $0.020     |
| Verification        | $0.010     |
| **Total**           | **$0.170** |

Executing the workers concurrently rather than sequentially does not, by itself, change the $0.120 worker expenditure.

However, the overall architecture may have different cancellation, duplicated work, infrastructure and orchestration costs.

### **19.2 Speculative parallel execution**

Suppose three workers independently attempt the same problem, and the supervisor accepts the first independently valid result.

This may improve latency.

It can also produce additional expenditure because multiple workers consume resources before one result becomes available.

Canceling the slower workers does not necessarily eliminate charges for work already performed.

### **19.3 Delegation budget design**

A supervisor receives a workflow allowance of $1.

It delegates maximum worker allowances as follows.

Illustrative $1.00 workflow allocation

20%

25%

25%

20%

10%

Supervisor

**$0.20**

Worker A

**$0.25**

Worker B

**$0.25**

Worker C

**$0.20**

Recovery reserve

**$0.10**

The workers cannot each interpret the entire $1 workflow allowance as independently available.

Their allowances must share a common authoritative financial constraint.

### **19.4 Envelope allocation versus per-attempt reservation**

Two implementation approaches are common.

| Approach                  | Mechanism                                                                           |
| ------------------------- | ----------------------------------------------------------------------------------- |
| Worker envelope           | Reserve an allowance when the worker is created                                     |
| Shared per-attempt ledger | Each worker reserves against the shared parent budget before every billable attempt |

Worker envelopes simplify delegated autonomy but can strand unused capacity.

A shared per-attempt ledger improves utilization but introduces contention and coordination requirements.

A hybrid design can allocate bounded worker envelopes while also maintaining an authoritative parent ledger.

The parent must not count both the envelope and every child attempt as additional independent expenditure.

## **20. Cost per accepted outcome as a fleet optimization objective**

The roadmap's central Domain 6 objective is to minimize total cost per acceptable outcome subject to quality, safety and latency constraints.&#x20;

CCDV-P-Professional-Learning-Roadmap.md



We can express this more formally.

Let \\(\pi\\) represent an execution policy incorporating model selection, caching, retries, tools and delegation.

The optimization objective is:

\\[ \min\_{\pi} \frac{E[C(\pi)]} {P(A\mid\pi)} \\]

Where \\(A\\) denotes an independently acceptable outcome.

Subject to:

\\[ Q(\pi)\ge Q\_{\min} \\]

\\[ L\_{95}(\pi)\le L\_{\max} \\]

\\[ R(\pi)\le R\_{\max} \\]

And subject to all mandatory authorization and security requirements.

### **20.1 Worked fleet comparison**

| Strategy | Cost/task | Acceptance | P95 latency | Cost/accepted outcome |
| -------- | --------- | ---------- | ----------- | --------------------- |
| A        | $0.10     | 95%        | 4 seconds   | $0.1053               |
| B        | $0.07     | 90%        | 3 seconds   | $0.0778               |
| C        | $0.05     | 70%        | 2 seconds   | $0.0714               |
| D        | $0.12     | 98%        | 5 seconds   | $0.1224               |

Suppose the minimum acceptance requirement is 90%, and the maximum P95 latency is four seconds.

Configuration B has the lowest modeled cost per accepted outcome among the eligible configurations.

Configuration C is cheaper but fails the quality constraint.

Configuration D exceeds the latency requirement.

### **20.2 Financial efficiency is constrained, not absolute**

The correct engineering objective is not:

> Find the cheapest execution policy.

It is:

> Find the least expensive independently validated execution policy within the permissible quality, latency, security and business-risk envelope.

### **20.3 Measuring acceptance consistently**

Acceptance should be established using the evaluation engineering methods developed in Domain 5.

Potential sources include deterministic checks, reference answers, business outcomes, calibrated semantic evaluators and human review.

If the acceptance criteria change between two experiments, the resulting cost-per-outcome values may not be directly comparable.

# **Part IV — Demand Forecasting and Capacity Economics**

## **21. Forecasting versus budgeting**

A forecast estimates what the organization is likely to spend.

A budget establishes how much expenditure is authorized.

These are distinct financial concepts.

| Concept            | Primary question                                                       |
| ------------------ | ---------------------------------------------------------------------- |
| Forecast           | What are we likely to spend?                                           |
| Budget             | What are we authorized to spend?                                       |
| Reservation        | How much spending capacity must be held for pending work?              |
| Actual expenditure | What charges have already been incurred?                               |
| Commitment         | What potential liabilities remain outstanding?                         |
| Variance           | How does actual or forecast expenditure differ from the approved plan? |

A forecast exceeding the budget does not automatically authorize additional spending.

It indicates that the organization must adjust demand, improve execution efficiency, defer workloads or explicitly approve additional financial resources.

### **21.1 Forecasting lifecycle**

\#chatgpt-mermaid-\_r_6lp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6lp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6lp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6lp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6lp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6lp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6lp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6lp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6lp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6lp\_ p{margin:0;}#chatgpt-mermaid-\_r_6lp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6lp\_ .label text,#chatgpt-mermaid-\_r_6lp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .node rect,#chatgpt-mermaid-\_r_6lp\_ .node circle,#chatgpt-mermaid-\_r_6lp\_ .node ellipse,#chatgpt-mermaid-\_r_6lp\_ .node polygon,#chatgpt-mermaid-\_r_6lp\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .rough-node .label text,#chatgpt-mermaid-\_r_6lp\_ .node .label text,#chatgpt-mermaid-\_r_6lp\_ .image-shape .label,#chatgpt-mermaid-\_r_6lp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6lp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .rough-node .label,#chatgpt-mermaid-\_r_6lp\_ .node .label,#chatgpt-mermaid-\_r_6lp\_ .image-shape .label,#chatgpt-mermaid-\_r_6lp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6lp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6lp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6lp\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6lp\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6lp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6lp\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6lp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6lp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6lp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6lp\_ .icon-shape,#chatgpt-mermaid-\_r_6lp\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6lp\_ .icon-shape p,#chatgpt-mermaid-\_r_6lp\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6lp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6lp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6lp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6lp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6lp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6lp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6lp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6lp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6lp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6lp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6lp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6lp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6lp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6lp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .node rect,#chatgpt-mermaid-\_r_6lp\_ .node circle,#chatgpt-mermaid-\_r_6lp\_ .node ellipse,#chatgpt-mermaid-\_r_6lp\_ .node polygon,#chatgpt-mermaid-\_r_6lp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6lp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6lp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6lp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6lp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6lp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Historical usage andbusiness demandWorkload volume forecastModel and tool pricingUnit cost modelRouting, cache and retryassumptionsExpenditure forecastScenario and uncertaintyanalysisCompare with authorizedbudgetExpected budget sufficient?Approve operating planAdjust demand, efficiency orauthorized fundingMonitor actual expenditureReforecastYesNo

Forecasting is a continuous control loop, not a one-time spreadsheet calculation.

## **22. Driver-based expenditure forecasting**

A driver-based forecast estimates costs using the underlying factors that generate expenditure.

### **22.1 Basic driver model**

For workload cohort \\(k\\):

\\[ C_k = N_k \left( M_k C\_{m,k} +T_k C\_{t,k} +R_k +H_k \right) \\]

Where:

| Variable       | Meaning                                    |
| -------------- | ------------------------------------------ |
| \\(N_k\\)      | Monthly submitted tasks                    |
| \\(M_k\\)      | Mean model attempts per task               |
| \\(C\_{m,k}\\) | Mean expenditure per model attempt         |
| \\(T_k\\)      | Mean paid tool operations per task         |
| \\(C\_{t,k}\\) | Mean expenditure per paid tool operation   |
| \\(R_k\\)      | Other variable resources per task          |
| \\(H_k\\)      | Expected human-review expenditure per task |

Then:

\\[ C\_{\text{fleet}}=\sum_k C_k+C\_{\text{fixed}} \\]

The product of separate averages is an approximation. If model cost is correlated with attempt count, use the mean complete cost of observed tasks or a conditional model rather than assuming those quantities are independent.

### **22.2 Worked banking workload**

Suppose one customer-support cohort has:

| Driver                             | Assumption |
| ---------------------------------- | ---------- |
| Monthly submitted tasks            | 100,000    |
| Mean model attempts/task           | 4          |
| Mean model charge/attempt          | $0.0198    |
| Mean paid tool operations/task     | 3          |
| Charge per paid tool operation     | $0.0040    |
| Other variable infrastructure/task | $0.0088    |
| Expected human review/task         | $0         |

Expected model expenditure per task:

\\[ 4(0.0198)=\\$0.0792 \\]

Expected tool expenditure:

\\[ 3(0.004)=\\$0.012 \\]

Complete variable cost per task:

\\[ 0.0792+0.012+0.0088 =\\$0.10 \\]

Monthly variable expenditure:

\\[ 100{,}000(0.10)=\\$10{,}000 \\]

### **22.3 Why driver-based forecasting is valuable**

Suppose the average number of model attempts increases from four to six.

The team can immediately estimate the effect without rebuilding the entire forecast.

\\[ C\_{\text{task}} = 6(0.0198)+0.0208 \\]

\\[ =\\$0.1396 \\]

The monthly cost becomes $13,960.

This is a 39.6% increase driven by additional model attempts rather than increased customer demand.

### **22.4 Demand growth versus usage-intensity growth**

These two phenomena should be monitored independently.

| Growth type            | Example                                         |
| ---------------------- | ----------------------------------------------- |
| Demand growth          | More customers submit refund investigations     |
| Usage-intensity growth | Each investigation requires more model attempts |
| Price growth           | The applicable model rate increases             |
| Mix shift              | More workloads require high-capability models   |
| Efficiency regression  | Cache reads fall or retries increase            |

A forecast based only on task volume cannot distinguish these mechanisms.

## **23. Baseline, optimistic and stress forecasts**

A point forecast conceals uncertainty.

A useful financial operating plan includes multiple coherent scenarios.

### **23.1 Example scenario model**

| Assumption            | Optimistic | Baseline | Stress  |
| --------------------- | ---------- | -------- | ------- |
| Monthly tasks         | 80,000     | 100,000  | 130,000 |
| Cost per task         | $0.09      | $0.10    | $0.13   |
| Monthly variable cost | $7,200     | $10,000  | $16,900 |
| Authorized budget     | $12,000    | $12,000  | $12,000 |
| Budget headroom       | $4,800     | $2,000   | −$4,900 |

### **Monthly expenditure scenarios**

Optimistic

**$7,200**

Baseline

**$10,000**

Stress

**$16,900**

Authorized budget: $12,000

Stress-case projected funding shortfall

# **$4,900**

Illustrative scenarios, not statistical confidence intervals.

### **23.2 Why the stress case combines multiple drivers**

A stress scenario should represent a plausible adverse operating condition.

For example, during a major banking incident:

- Customer-support demand increases.
- Investigations require more evidence.
- Model escalation becomes more frequent.
- Provider and integration retries increase.
- Previously warm prompts may become cold after emergency deployments.

These factors may occur simultaneously.

Stress forecasting should not assume that every adverse variable is independent.

### **23.3 Scenarios versus percentiles**

An optimistic scenario is not automatically a P10 forecast.

A baseline scenario is not automatically a P50 forecast.

A stress scenario is not automatically a P90 forecast.

Those percentile interpretations require an estimated probability distribution or a calibrated statistical simulation.

Without such evidence, describe scenarios as conditional planning cases.

### **23.4 Interactive fleet forecast simulator**

Driver-based monthly forecast · Synthetic USD assumptions

Submitted tasks per month

**100,000**



Mean model attempts per task

**4.0**



Cost per model attempt ($)

Other variable cost/task ($)

Authorized monthly budget

**$12,000**



Forecast monthly expenditure

# **$10,000**

Cost per submitted task

# **$0.1000**

Forecast budget utilization

**83.3%**

Projected headroom

# **$2,000**

Maximum affordable tasks

# **120,000**

Excludes fixed costs, outstanding commitments, taxes and workload variation. This is a planning model, not a hard execution budget.

## **24. Sensitivity analysis**

Sensitivity analysis identifies which assumptions have the largest effect on expenditure.

For the baseline model:

\\[ C=N(MP+U) \\]

Where:

- \\(N\\) is task volume.
- \\(M\\) is model attempts per task.
- \\(P\\) is cost per model attempt.
- \\(U\\) is other variable cost per task.

Using the Section 22 baseline:

\\[ N=100{,}000,\quad M=4,\quad P=0.0198,\quad U=0.0208 \\]

### **24.1 Local sensitivities**

The derivative with respect to task volume is:

\\[ \frac{\partial C}{\partial N}=MP+U=0.10 \\]

An additional 10,000 tasks therefore increases modeled expenditure by $1,000, assuming everything else remains unchanged.

The derivative with respect to model attempts is:

\\[ \frac{\partial C}{\partial M}=NP=1{,}980 \\]

One additional average model attempt per task increases monthly expenditure by $1,980.

Similarly:

\\[ \frac{\partial C}{\partial P}=NM=400{,}000 \\]

An increase of $0.001 per model attempt adds $400 per month.

### **24.2 Comparative sensitivity**

| Change to baseline              | Monthly expenditure increase |
| ------------------------------- | ---------------------------- |
| 10% more tasks                  | $1,000                       |
| 25% more attempts/task          | $1,980                       |
| 20% higher model charge/attempt | $1,584                       |
| 25% higher other variable cost  | $520                         |

$0$550$1.1K$1.6K$2.2KMore attemptsHigher model chargeMore tasksOther cost increase

The example suggests that reducing unnecessary model attempts may offer a larger immediate financial benefit than optimizing the supporting infrastructure.

This conclusion applies only to the modeled workload.

### **24.3 Elasticity**

Elasticity measures the percentage change in expenditure resulting from a percentage change in a driver.

For model attempts:

\\[ \epsilon_M = \frac{\partial C}{\partial M} \frac{M}{C} \\]

Using the baseline:

\\[ \epsilon_M=0.792 \\]

A small 1% increase in average model attempts produces approximately a 0.792% increase in total variable expenditure.

This is because model expenditure accounts for 79.2% of the baseline variable cost.

## **25. Forecast uncertainty and heavy-tailed workloads**

The arithmetic mean is useful for forecasting aggregate cost, but it can conceal extreme individual executions.

### **25.1 Synthetic workload distribution**

Consider 10,000 agent tasks.

| Task class  | Proportion | Cost per task |
| ----------- | ---------- | ------------- |
| Routine     | 80%        | $0.04         |
| Moderate    | 15%        | $0.12         |
| Complex     | 4%         | $0.50         |
| Exceptional | 1%         | $3.00         |

The average task expenditure is:

\\[ 0.8(0.04)+0.15(0.12) +0.04(0.50)+0.01(3) \\]

\\[ =\\$0.10 \\]

The exceptional 1% of tasks account for 30% of modeled expenditure.

### **Heavy-tailed agent workload**

**Routine**

Task share

80%

Cost share

32%

**Moderate**

Task share

15%

Cost share

18%

**Complex**

Task share

4%

Cost share

20%

**Exceptional**

Task share

1%

Cost share

30%

Synthetic four-class distribution. Exceptional executions can dominate incremental spending despite representing few tasks.

### **25.2 Useful expenditure percentiles**

For this discrete illustrative distribution, using the nearest-rank convention:

| Statistic    | Cost  |
| ------------ | ----- |
| Median / P50 | $0.04 |
| P90          | $0.12 |
| P95          | $0.12 |
| P99          | $0.50 |
| Maximum      | $3.00 |
| Mean         | $0.10 |

A budget based on the median task cost would severely understate expected aggregate spending.

Conversely, assigning every routine task the exceptional-task maximum might create unnecessary admission failures.

### **25.3 Quantiles are not hard bounds**

A P99 task cost of $0.50 does not imply that a task cannot cost more than $0.50.

It indicates a distributional threshold under a particular percentile convention and observed or modeled population.

A hard financial reservation should use enforced execution bounds, not merely historical percentiles.

### **25.4 Monte Carlo forecasting**

For more advanced forecasts, the platform can simulate monthly demand and conditional task costs.

A simulation can incorporate:

- Demand variability.
- Workload mix.
- Model routing.
- Retry probability.
- Cache reuse.
- Human-review frequency.
- Shared incident conditions.

A simplified simulation samples future tasks from a historical cost distribution.

However, naïvely sampling every task independently can underestimate the effects of correlated incidents.

A more realistic simulation can first sample a common operating condition, such as normal service or degraded service, and then sample tasks conditionally within that operating condition.

### **25.5 Appropriate use**

| Objective                               | Suitable method                             |
| --------------------------------------- | ------------------------------------------- |
| Initial business planning               | Driver-based point forecast                 |
| Planning under identifiable uncertainty | Coherent scenario analysis                  |
| Quantified financial risk               | Calibrated probabilistic simulation         |
| Strict runtime admission                | Conservative enforced cost bound            |
| Actual expenditure reporting            | Usage settlement and billing reconciliation |

These methods solve different problems and should coexist.

## **26. Burn rate and projected budget exhaustion**

A monthly budget must be monitored throughout its financial period.

### **26.1 Simple run-rate forecast**

Suppose a tenant has a monthly budget of $12,000.

After ten days of a 30-day accounting period, actual expenditure is $5,000.

Average expenditure per elapsed day:

\\[ B\_{\text{daily}}=\frac{5{,}000}{10} =\\$500 \\]

Projected monthly expenditure:

\\[ 500(30)=\\$15{,}000 \\]

Projected exhaustion:

\\[ 12{,}000/500=24\text{ days} \\]

Under constant spending, the tenant would exhaust its budget around the end of day 24.

### **26.2 Include pending financial commitments**

Suppose an additional $1,200 is reserved for active executions.

| Financial quantity            | Amount  |
| ----------------------------- | ------- |
| Authorized budget             | $12,000 |
| Settled expenditure           | $5,000  |
| Outstanding reservations      | $1,200  |
| Available uncommitted balance | $5,800  |

The tenant has not yet incurred all $1,200 as confirmed actual expenditure.

Nevertheless, those funds are unavailable for new reservations.

Do not add commitments to a forecast if the same expected work is already included in the projected future spend.

Maintain separate accounting for current commitments and incremental future demand.

### **26.3 Interactive burn-rate simulator**

30-day financial period · Constant-spend projection

Authorized budget

**$12,000**



Elapsed days

**10 of 30**



Settled expenditure

**$5,000**



Outstanding reservations

**$1,200**



Settled run rate and projection

Authorized limit

Average daily expenditure

**$500.00**

Projected period expenditure

## **$15,000**

Uncommitted balance

**$5,800**

Projected exhaustion

**Day 24.0**

Projection uses settled expenditure only and does not add reservations again. Real forecasts should include seasonality, known future workloads and delayed settlement.

### **26.4 Why constant daily projection can be misleading**

Banking operations may exhibit:

- End-of-month processing peaks.
- Business-day and weekend differences.
- Regulatory reporting deadlines.
- Seasonal customer-support demand.
- Large scheduled batch workloads.

A professional forecast should account for known scheduled demand and expected workload distribution across the remaining period.

## **27. Capacity economics and throughput limits**

A financial budget is not the same as available execution capacity.

A tenant may have sufficient money but insufficient model throughput or worker capacity.

### **27.1 Independent resource constraints**

| Constraint          | Unit                 |
| ------------------- | -------------------- |
| Requests per minute | Requests/minute      |
| Input throughput    | Tokens/minute        |
| Output throughput   | Tokens/minute        |
| Concurrent requests | In-flight operations |
| Worker pool         | Active workers       |
| Queue capacity      | Pending tasks        |
| Monetary budget     | Currency per period  |

Claude's documented rate-limit system distinguishes spending limits from request and token throughput limits, with organization-level and configurable workspace-level controls.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **27.2 Worked capacity example**

Suppose the platform receives 200 logical tasks per minute.

Each task requires, on average:

- Four model invocations.
- 10,000 logical input tokens per invocation.
- 1,000 output tokens per invocation.

Expected model invocation demand:

\\[ 200(4)=800\text{ requests/minute} \\]

Logical input volume:

\\[ 800(10{,}000)=8{,}000{,}000 \text{ tokens/minute} \\]

Output volume:

\\[ 800(1{,}000)=800{,}000 \text{ tokens/minute} \\]

These are logical workload quantities. Provider rate-limit accounting may distinguish cached from ordinary input, so the actual applicable rate-limit consumption must be derived using the selected provider's documented rules.

### **27.3 Capacity planning with Little's Law**

For a stable system, Little's Law relates average work in progress, arrival rate and time in the system:

\\[ L=\lambda W \\]

Suppose model requests arrive at 800 per minute and spend an average of three seconds in service.

\\[ \lambda=800/60\approx13.33 \text{ requests/second} \\]

Average in-flight service work:

\\[ L=13.33(3)\approx40 \\]

The platform needs approximately 40 concurrently active model requests on average under these assumptions.

This is not a maximum concurrency requirement. Burstiness, service-time variability and target utilization may require additional capacity.

Lesson 6.4 develops queueing and latency engineering in greater depth.

### **27.4 Capacity and budget admission**

\#chatgpt-mermaid-\_r_6oq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6oq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6oq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6oq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6oq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6oq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6oq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6oq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6oq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6oq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6oq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6oq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6oq\_ p{margin:0;}#chatgpt-mermaid-\_r_6oq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6oq\_ .label text,#chatgpt-mermaid-\_r_6oq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .node rect,#chatgpt-mermaid-\_r_6oq\_ .node circle,#chatgpt-mermaid-\_r_6oq\_ .node ellipse,#chatgpt-mermaid-\_r_6oq\_ .node polygon,#chatgpt-mermaid-\_r_6oq\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .rough-node .label text,#chatgpt-mermaid-\_r_6oq\_ .node .label text,#chatgpt-mermaid-\_r_6oq\_ .image-shape .label,#chatgpt-mermaid-\_r_6oq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6oq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .rough-node .label,#chatgpt-mermaid-\_r_6oq\_ .node .label,#chatgpt-mermaid-\_r_6oq\_ .image-shape .label,#chatgpt-mermaid-\_r_6oq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6oq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6oq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6oq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6oq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6oq\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6oq\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6oq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6oq\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6oq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6oq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6oq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6oq\_ .icon-shape,#chatgpt-mermaid-\_r_6oq\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6oq\_ .icon-shape p,#chatgpt-mermaid-\_r_6oq\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6oq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6oq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6oq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6oq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6oq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6oq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6oq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6oq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6oq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6oq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6oq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6oq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6oq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6oq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6oq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .node rect,#chatgpt-mermaid-\_r_6oq\_ .node circle,#chatgpt-mermaid-\_r_6oq\_ .node ellipse,#chatgpt-mermaid-\_r_6oq\_ .node polygon,#chatgpt-mermaid-\_r_6oq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6oq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6oq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6oq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6oq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6oq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incoming authorized taskFinancial budget available?Defer or denyExecution capacity available?Bounded queue or deferSufficient deadline?Reserve financial capacityand dispatchSettle and release resourcesNoYesNoYesNoYes

In a real implementation, resource-acquisition ordering requires care.

For example, holding a financial reservation for hours while waiting in a queue can reduce available tenant funds.

Conversely, occupying a scarce worker while waiting for financial authorization wastes execution capacity.

Use bounded acquisition, explicit queue policy and cancellation-safe release mechanisms.

# **Part V — Tenant Budgets and Financial Execution Controls**

## **28. Understanding financial control boundaries**

A production AI platform may operate several overlapping financial limits.

### **28.1 Budget hierarchy**

Consider an enterprise banking platform with the following monthly expenditure controls.

**Organization budget**

# **$50,000**

Retail banking

**$20,000**

Compliance

**$15,000**

Corporate banking

**$15,000**

**Workflow budget**

Example refund investigation: $0.50

**Agent or worker allowance**

Example policy investigator: $0.15

**Attempt reservation**

Example bounded model invocation: $0.03

Every billable operation must satisfy all applicable financial constraints. The hierarchy represents nested controls, not additive expenditure.

### **28.2 Hierarchical admission condition**

For each applicable budget \\(j\\), define:

- \\(B_j\\): authorized budget.
- \\(S_j\\): settled expenditure.
- \\(R_j\\): outstanding reservations.
- \\(E\\): proposed new reservation.

Admission requires:

\\[ S_j+R_j+E\le B_j \\]

For every applicable budget.

A task may have sufficient tenant balance while failing its individual workflow allowance.

Similarly, a workflow may have sufficient local balance while the organization has exhausted its fleet-wide funding.

### **28.3 Why multiple limits are useful**

| Limit               | Failure it prevents                                             |
| ------------------- | --------------------------------------------------------------- |
| Organization budget | Uncontrolled aggregate fleet expenditure                        |
| Tenant budget       | One tenant consuming excessive shared funding                   |
| Workflow budget     | A single business request becoming disproportionately expensive |
| Worker allowance    | Delegated execution consuming its parent's available capacity   |
| Attempt reservation | Dispatch without sufficient immediate financial coverage        |

A provider workspace spending limit can provide an additional external protection layer.

However, the application's financial model may include external tools, multiple providers, infrastructure and tenant-specific limits that cannot be represented entirely by one provider's spending configuration.

## **29. Soft budgets, hard budgets and spending policies**

Not every financial threshold has the same enforcement semantics.

### **29.1 Soft budget**

A soft budget triggers monitoring or escalation when expenditure reaches a configured threshold.

It does not necessarily deny work.

For example:

```
soft_budget:
  threshold_percentage: 80

  actions:
    - notify_financial_owner
    - generate_updated_forecast
    - review_nonurgent_workloads
```

This is an application-level configuration example.

### **29.2 Hard budget**

A hard budget prevents the runtime from admitting new billable operations when the required conservative reservation exceeds available authorized funds.

```
hard_budget:
  amount_usd: "12000.00"

  enforcement:
    reserve_before_dispatch: true
    include_outstanding_commitments: true
    deny_unfunded_operations: true
```

A hard-budget system should not merely stop after settled expenditure reaches the configured amount.

It must also account for in-flight operations.

### **29.3 Dynamic budget policy**

Some organizations permit budget extensions through approved business processes.

For example, a critical compliance investigation may require additional authorized expenditure.

The approval must originate from an authoritative financial decision process.

The model cannot grant itself a budget extension.

### **29.4 Example threshold policy**

| Utilization                       | Illustrative response                                           |
| --------------------------------- | --------------------------------------------------------------- |
| Below 70%                         | Normal admission                                                |
| 70–80%                            | Increase forecasting frequency                                  |
| 80–90%                            | Notify financial owner                                          |
| 90–100%                           | Apply approved workload prioritization                          |
| No sufficient uncommitted balance | Deny new unfunded reservations                                  |
| Actual unexpected overrun         | Record charge, raise incident and prevent further unfunded work |

Thresholds should consider both settled expenditure and outstanding commitments.

A tenant can have only 70% of its budget settled while another 30% remains committed to active executions.

Its effective financial admission capacity may already be exhausted.

### **29.5 Soft threshold versus forecast alert**

These are separate signals.

A tenant may have consumed only 30% of its monthly budget, yet its projected end-of-month expenditure may exceed the approved limit.

Forecast alerts support early intervention. Hard-budget admission provides immediate execution control.

Both are needed.

## **30. Atomic budget reservations**

### **30.1 The check-then-act race condition**

Consider two workers sharing a tenant budget.

Available balance: $0.10.

Each worker wants to reserve $0.08.

An unsafe implementation might perform:

```
if available_balance(tenant) >= estimated_cost:    execute_model_request()
```

Both workers read the same $0.10 balance.

Both determine that their individual $0.08 request is affordable.

Both dispatch.

Potential committed expenditure becomes $0.16.

The tenant has exceeded its $0.10 financial allowance.

### **Why the budget check must be atomic**

Worker A

Reads $0.10 available

$0.08 appears affordable

Dispatches $0.08

Worker B

Reads $0.10 available

$0.08 appears affordable

Dispatches $0.08

Authorized budget

# **$0.10**

Combined commitment

# **$0.16**

Both checks pass because neither check reserves the funds before the other worker reads the balance.

This is a time-of-check-to-time-of-use problem.

### **30.2 Correct reservation operation**

The financial admission operation must atomically perform:

```
Read authoritative available balance
    ↓
Check all applicable limits
    ↓
Create reservation
    ↓
Reduce uncommitted capacity
    ↓
Return authorization
```

No competing operation should be able to interleave a conflicting reservation between the balance check and reservation creation.

### **30.3 Atomicity across multiple budget scopes**

Suppose an attempt must reserve funds against:

- An organization account.
- A tenant account.
- A workflow account.

It must reserve against all three or none of them.

An implementation that first reserves the tenant account and subsequently discovers that the organization account has insufficient funds must roll back the partial reservation.

Otherwise, failed admission can strand financial capacity.

### **30.4 Interactive parallel admission simulator**

Each worker attempts an equal reservation at approximately the same time.

Available tenant budget

**$0.100**



Concurrent workers

**2**



Reservation per worker

**$0.080**



Admission mechanism

Atomic reservationUnsafe check

Worker 1

Admitted

Worker 2

Denied

Admitted workers

# **1/2**

Total commitments

# **$0.080**

Remaining uncommitted balance

**$0.020**

Overcommitment

**$0.000**

The unsafe case assumes all workers read the same initial balance before any updates. The atomic case models serialized reservation decisions, not a particular database implementation.

### **30.5 Distributed atomicity**

A Python `threading.Lock` is sufficient for a local, single-process demonstration.

It does not coordinate unrelated containers, hosts or distributed workers.

A production implementation normally requires a transactional database, a strongly consistent financial service or another mechanism that provides the necessary cross-worker concurrency guarantees.

## **31. Reservation, settlement and release**

A reservation is not an actual charge.

It represents financial capacity held for a potentially billable operation.

### **31.1 Reservation example**

Suppose the runtime has:

- Authorized budget: $1.00.
- Settled expenditure: $0.40.
- Existing reservations: $0.20.

Available uncommitted balance:

\\[ 1.00-0.40-0.20=\\$0.40 \\]

A new model attempt requests a $0.15 reservation.

The attempt is affordable.

The new financial state becomes:

| Component                | Before reservation | After reservation |
| ------------------------ | ------------------ | ----------------- |
| Settled expenditure      | $0.40              | $0.40             |
| Outstanding reservations | $0.20              | $0.35             |
| Available balance        | $0.40              | $0.25             |

### **31.2 Settlement**

The model attempt completes and produces an actual calculated charge of $0.09.

The ledger converts the $0.15 reservation into $0.09 of settled expenditure, releasing $0.06 of unused capacity.

| Component                | Before settlement | After settlement |
| ------------------------ | ----------------- | ---------------- |
| Settled expenditure      | $0.40             | $0.49            |
| Outstanding reservations | $0.35             | $0.20            |
| Available balance        | $0.25             | $0.31            |

The pre-existing $0.20 in other reservations remains unaffected.

### **31.3 Interactive settlement lifecycle**

Single financial account · Values displayed in USD

Authorized budget

**$1.00**



Previously settled expenditure

**$0.40**



Other existing reservations

**$0.20**



New attempt reservation

**$0.15**



Actual attempt charge

**$0.09**



BeforeReservedSettled

Settled expenditure

$0.490

Outstanding reservations

$0.200

Uncommitted balance

$0.310

**Unused reservation released:** $0.060.

Does not model external billing delays or multiple hierarchical accounts.

### **31.4 Actual cost exceeds the reservation**

A critical edge case occurs when actual expenditure exceeds the reserved bound.

Suppose:

```
Reserved: $0.15
Actual:   $0.19
```

The ledger must record the full $0.19 actual charge.

It cannot report only $0.15 because that was the approved amount.

The $0.04 overrun indicates that the reservation assumptions, pricing or execution control failed.

A production system should record the overrun, stop additional unfunded work, investigate the cause and reconcile the financial records.

**Financial truth takes precedence over preserving the appearance of budget compliance.**

## **32. Designing the financial attempt lifecycle**

Financial attempts need explicit states.

A simple boolean such as `completed=True` cannot express the distinction between a reserved attempt that has never been dispatched and a dispatched attempt whose response was lost.

### **32.1 State model**

\#chatgpt-mermaid-\_r_6s3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6s3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6s3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6s3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6s3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6s3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6s3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6s3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6s3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6s3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6s3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6s3\_ p{margin:0;}#chatgpt-mermaid-\_r_6s3\_ defs [id$="-barbEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ g.stateGroup text{fill:rgb(31, 78, 148);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6s3\_ g.stateGroup text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6s3\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ g.stateGroup rect{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6s3\_ g.stateGroup line{stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_6s3\_ .transition{stroke:rgb(175, 175, 175);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_6s3\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_6s3\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_6s3\_ .state-note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6s3\_ .state-note text{fill:rgb(237, 237, 237);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_6s3\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(19, 33, 54);opacity:0.5;}#chatgpt-mermaid-\_r_6s3\_ .edgeLabel .label rect{fill:rgb(19, 33, 54);opacity:0.5;}#chatgpt-mermaid-\_r_6s3\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6s3\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6s3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6s3\_ .edgeLabel .label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .label div .edgeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .stateLabel text{fill:rgb(237, 237, 237);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_6s3\_ .node circle.state-start{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ .node .fork-join{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ .node circle.state-end{fill:rgb(31, 78, 148);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6s3\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_6s3\_ .node rect{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6s3\_ .node polygon{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6s3\_ [id$="-barbEnd"]{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6s3\_ .statediagram-cluster rect{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6s3\_ .cluster-label,#chatgpt-mermaid-\_r_6s3\_ .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-state .divider{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6s3\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6s3\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6s3\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-note rect{fill:rgb(48, 48, 48);stroke:rgb(58, 132, 63);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_6s3\_ .statediagram-note text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .statediagram-note .nodeLabel{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_6s3\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_6s3\_ [id$="-dependencyEnd"]{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);stroke-width:1;}#chatgpt-mermaid-\_r_6s3\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(19, 33, 54);stroke:url(#chatgpt-mermaid-\_r_6s3\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6s3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6s3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6s3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6s3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6s3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6s3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ReservedDispatchedReleasedSettledAmbiguousDispatch intent recordedConfirmed not dispatchedKnown actual chargeFinancial outcomeunknownReconciled actual chargeAuthoritative proof of nocharge

### **32.2 State responsibilities**

| State      | Financial interpretation                                           |
| ---------- | ------------------------------------------------------------------ |
| Reserved   | Funds held; operation not yet authorized for external dispatch     |
| Dispatched | External execution may have occurred                               |
| Ambiguous  | Execution or billing outcome cannot yet be established             |
| Settled    | Actual financial amount recorded                                   |
| Released   | Reservation removed with sufficient evidence that no charge is due |

### **32.3 Why dispatch intent is important**

Consider this sequence:

```
Reserve $0.10
Call provider
Receive response
Persist result
Settle charge
```

A process can crash at any point.

If the process crashes after calling the provider but before persisting the response, the financial system may know only that a reservation exists.

Without a durable dispatch marker, it cannot reliably distinguish:

- A request that was never sent.
- A request that executed successfully.
- A request whose outcome is still unknown.

A safer sequence records dispatch intent before performing the external operation.

```
Reserve funds
Persist dispatch intent
Send provider request
Persist returned evidence
Settle charge
```

Recording intent does not make the provider request exactly-once. It establishes a more useful recovery boundary.

### **32.4 Local state versus external truth**

Even with durable state, a crash can occur immediately after recording dispatch intent but before the network request is sent.

The ledger may conservatively classify that attempt as potentially dispatched.

This creates temporarily retained capacity but avoids an unsafe release when the provider may have executed work.

Reconciliation establishes the final disposition.

## **33. Financial idempotency**

Idempotency is particularly important when usage events can be delivered or processed more than once.

### **33.1 Duplicate settlement example**

Suppose a completed invocation costs $0.0198.

The provider adapter publishes a financial settlement event.

The event consumer records the charge.

A message broker redelivers the same event because the consumer's acknowledgement was lost.

An unsafe ledger would record:

\\[ 0.0198+0.0198=\\$0.0396 \\]

The application would double-charge the logical attempt.

### **33.2 Attempt-level idempotency**

A settlement operation should identify the original financial attempt.

```
settle(    attempt_id="attempt-004",    actual_nano_usd=19_800_000,)
```

When that same settlement is repeated with identical data, the ledger should return the existing settled state without adding the charge again.

If a subsequent event supplies a conflicting amount, it should raise a reconciliation conflict.

It should not silently overwrite the previous settlement.

### **33.3 Idempotency matrix**

| Repeated operation                         | Required behavior                 |
| ------------------------------------------ | --------------------------------- |
| Same reservation ID and identical amount   | Return existing reservation state |
| Same reservation ID with different amount  | Reject conflict                   |
| Same dispatch marker                       | Idempotent acknowledgement        |
| Same settlement ID and identical amount    | No duplicate charge               |
| Same settlement ID with conflicting amount | Reject and reconcile              |
| Release already released reservation       | Idempotent acknowledgement        |
| Release already settled reservation        | Reject invalid transition         |
| New actual provider attempt                | New financial attempt identity    |

### **33.4 Retry versus replay**

A financial event replay is not the same as a new provider request.

| Operation                           | Financial identity             |
| ----------------------------------- | ------------------------------ |
| Redeliver existing settlement event | Same attempt ID                |
| Reprocess existing usage record     | Same attempt ID                |
| Retry a failed provider request     | New attempt ID                 |
| Re-run a logical workflow           | New run ID and new attempt IDs |
| Correct previously settled billing  | Authorized adjustment event    |

The settlement mechanism prevents duplicate recording of the same known attempt.

It does not guarantee that an external provider will execute a retried request only once.

## **34. Ambiguous financial outcomes and reconciliation**

Lesson 2.2 established that a timeout does not necessarily mean an external operation failed.

The same principle applies to inference expenditure.

### **34.1 Ambiguous model request scenario**

A coding agent sends a model request.

The network connection fails before the application receives a complete response.

Several outcomes are possible:

| External outcome                            | Financial implication                         |
| ------------------------------------------- | --------------------------------------------- |
| Request never reached provider              | No model charge                               |
| Provider rejected request before processing | Charge depends on applicable semantics        |
| Provider began inference                    | Some usage may have occurred                  |
| Provider completed inference                | Full or partial applicable charge may exist   |
| Provider response was lost                  | Charge may exist without local usage evidence |

The application should not simply release the reservation because its own HTTP call raised an exception.

### **34.2 Conservative ambiguity handling**

\#chatgpt-mermaid-\_r_6si\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_6si\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6si\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_6si\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_6si\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_6si\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_6si\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_6si\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_6si\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_6si\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6si\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6si\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_6si\_ p{margin:0;}#chatgpt-mermaid-\_r_6si\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_6si\_ .label text,#chatgpt-mermaid-\_r_6si\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .node rect,#chatgpt-mermaid-\_r_6si\_ .node circle,#chatgpt-mermaid-\_r_6si\_ .node ellipse,#chatgpt-mermaid-\_r_6si\_ .node polygon,#chatgpt-mermaid-\_r_6si\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .rough-node .label text,#chatgpt-mermaid-\_r_6si\_ .node .label text,#chatgpt-mermaid-\_r_6si\_ .image-shape .label,#chatgpt-mermaid-\_r_6si\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_6si\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .rough-node .label,#chatgpt-mermaid-\_r_6si\_ .node .label,#chatgpt-mermaid-\_r_6si\_ .image-shape .label,#chatgpt-mermaid-\_r_6si\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_6si\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_6si\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6si\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6si\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_6si\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6si\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6si\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6si\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_6si\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_6si\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_6si\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_6si\_ .icon-shape,#chatgpt-mermaid-\_r_6si\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_6si\_ .icon-shape p,#chatgpt-mermaid-\_r_6si\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_6si\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_6si\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_6si\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_6si\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_6si\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_6si\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_6si\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_6si\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_6si\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6si\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_6si\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_6si\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6si\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_6si\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_6si\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_6si\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .node rect,#chatgpt-mermaid-\_r_6si\_ .node circle,#chatgpt-mermaid-\_r_6si\_ .node ellipse,#chatgpt-mermaid-\_r_6si\_ .node polygon,#chatgpt-mermaid-\_r_6si\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_6si\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_6si\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_6si\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_6si\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_6si\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}External execution failedConfirmed no dispatch or nocharge?Release reservationAuthoritative actual usageavailable?Settle chargeMark financially ambiguousRetain reservationReconcile using availableevidenceOutcome established?Settle or releaseEscalate unresolved liabilityYesNoYesNoYesNo

### **34.3 Reservations must not expire blindly**

A time-to-live may be appropriate for an undispatched reservation.

For example, a worker may reserve funds but fail to begin execution within its scheduling deadline.

However, an expired local lease does not establish that a dispatched provider request incurred no charge.

A background cleanup operation must distinguish:

| Reservation state                  | Expiry behavior                                    |
| ---------------------------------- | -------------------------------------------------- |
| Reserved and provably undispatched | Eligible for controlled release                    |
| Dispatched                         | Retain pending financial reconciliation            |
| Ambiguous                          | Retain or resolve under approved accounting policy |
| Settled                            | No outstanding reservation                         |
| Released                           | No outstanding reservation                         |

An indiscriminate reservation-expiry job can reintroduce overspending by releasing funds that correspond to unresolved external liabilities.

### **34.4 Reconciliation evidence hierarchy**

Useful evidence may include:

1. Complete provider response usage.
2. Durable partial usage or execution records.
3. Provider request identifiers and available support or billing evidence.
4. Provider usage and cost reports at an attributable aggregation level.
5. Authorized financial review and adjustment decisions.

Not every provider offers per-request financial lookup. The reconciliation subsystem must account for the granularity actually available.

Do not automatically distribute aggregate discrepancies across ambiguous requests and label the result as exact per-request billing.

### **34.5 When no precise resolution is possible**

Some ambiguous attempts cannot be precisely resolved using currently available evidence.

A production system may need an approved treatment for unresolved liabilities, such as conservative accrual, a suspense account or an authorized aggregate adjustment.

That is a financial governance decision.

It must not be made by the model or an unreviewed cleanup script.

# **Part VI — Practical Python Implementation and Verification**

## **35. Engineering the financial execution controller**

We will now implement the central engineering artifact for Lesson 6.1: a hierarchical financial execution controller.

The controller extends the earlier introductory budget-ledger design to support multiple budget scopes, explicit financial attempt states and reconciliation semantics.

### **35.1 Implementation objectives**

| Capability                 | Engineering requirement                                               |
| -------------------------- | --------------------------------------------------------------------- |
| Exact financial arithmetic | Represent supported instructional rates using integer nano-USD        |
| Hierarchical budgets       | Enforce organization, tenant and workflow limits                      |
| Atomic reservation         | Prevent concurrent financial overcommitment                           |
| Dispatch authorization     | Distinguish reserved from potentially dispatched attempts             |
| Idempotent settlement      | Prevent duplicate financial charges                                   |
| Ambiguous outcomes         | Retain unresolved financial commitments                               |
| Controlled release         | Release only eligible reservations                                    |
| Overrun recording          | Record actual expenditure even when it exceeds the reservation        |
| Tenant isolation           | Prevent one tenant from operating another tenant's financial attempts |
| Financial snapshots        | Report settled, reserved and available amounts                        |

### **35.2 Proposed project structure**

```
fleet_finance/
│
├── accounting/
│   ├── usage.py
│   ├── pricing.py
│   └── attribution.py
│
├── forecasting/
│   ├── workload_model.py
│   ├── scenarios.py
│   └── burn_rate.py
│
├── budgets/
│   ├── accounts.py
│   ├── reservations.py
│   ├── ledger.py
│   └── reconciliation.py
│
├── providers/
│   ├── anthropic_adapter.py
│   └── billing_analytics.py
│
├── telemetry/
│   ├── events.py
│   └── metrics.py
│
└── tests/
    ├── test_pricing.py
    ├── test_reservations.py
    ├── test_concurrency.py
    └── test_reconciliation.py
```

This is a proposed production-oriented organization.

For the teaching implementation, we will consolidate the principal accounting and budget-controller components into a smaller Python module.

### **35.3 Core invariants**

Before writing code, define the conditions the implementation must preserve.

For every financial account:

\\[ Available=Budget-Settled-Held \\]

For every successfully admitted reservation:

\\[ Settled+Held+Reservation\le Budget \\]

For every settlement:

\\[ Held\_{\text{new}}=Held\_{\text{old}}-Reservation \\]

\\[ Settled\_{\text{new}}=Settled\_{\text{old}}+Actual \\]

These equations must remain correct across duplicate events, concurrent reservations and interrupted executions.

The available balance may become negative when an actual external charge exceeds its reservation. The ledger must preserve this financial truth rather than discard the excess charge.

## **36. Implementation — Usage contracts and pricing engine**

### **36.1 Immutable token usage**

```
from dataclasses import dataclass@dataclass(frozen=True)class Usage:    ordinary_input: int = 0    cache_write_5m: int = 0    cache_write_1h: int = 0    cache_read: int = 0    output: int = 0    def __post_init__(self):        values = (            self.ordinary_input,            self.cache_write_5m,            self.cache_write_1h,            self.cache_read,            self.output,        )        if any(            type(value) is not int            or value < 0            for value in values        ):            raise ValueError(                "Usage must contain nonnegative integers"            )    @property    def total_input(self):        return (            self.ordinary_input            + self.cache_write_5m            + self.cache_write_1h            + self.cache_read
```

The usage object is immutable so that a recorded financial calculation cannot accidentally change because another component modifies the token counts.

### **36.2 Rate card**

```
@dataclass(frozen=True)class RateCard:    provider: str    model_id: str    price_version: str    ordinary_input: int    cache_write_5m: int    cache_write_1h: int    cache_read: int    output: int    def __post_init__(self):        rates = (            self.ordinary_input,            self.cache_write_5m,            self.cache_write_1h,            self.cache_read,            self.output,        )        if any(            type(rate) is not int            or rate < 0            for rate in rates        ):            raise ValueError(                "Rates must contain nonnegative integers"            )
```

Every rate is expressed in nano-USD per token.

This is a deliberate application contract.

A production rate catalog may require additional precision, decimal pricing or separate categories.

### **36.3 Instructional rate configuration**

```
TEACHING_RATE_CARD = RateCard(    provider="anthropic",    model_id="illustrative-model",    price_version="teaching-v1",    ordinary_input=3000,    cache_write_5m=3750,    cache_write_1h=6000,    cache_read=300,    output=15000,)
```

Remember:

```
1,000,000,000 nano-USD = $1
```

### **36.4 Cost calculation**

```
def calculate_cost(    usage: Usage,    rates: RateCard,) -> int:    return (        usage.ordinary_input        * rates.ordinary_input        + usage.cache_write_5m        * rates.cache_write_5m        + usage.cache_write_1h        * rates.cache_write_1h        + usage.cache_read        * rates.cache_read        + usage.output        * rates.output    )
```

The calculation contains no floating-point arithmetic.

### **36.5 Worked implementation example**

```
usage = Usage(    ordinary_input=1000,    cache_write_5m=2000,    cache_read=6000,    output=500,)cost = calculate_cost(    usage,    TEACHING_RATE_CARD,)
```

Expected result:

```
19800000 nano-USD
```

Equivalent to:

```
$0.0198
```

### **36.6 Conservative reservation calculation**

```
def estimate_reservation(    *,    input_token_bound: int,    output_token_bound: int,    additional_cost_bound: int,    rates: RateCard,) -> int:    quantities = (        input_token_bound,        output_token_bound,        additional_cost_bound,    )    if any(        type(n) is not int or n < 0        for n in quantities    ):        raise ValueError(            "Invalid financial bound"        )    maximum_input_rate = max(        rates.ordinary_input,        rates.cache_write_5m,        rates.cache_write_1h,        rates.cache_read,    )    return (        input_token_bound        * maximum_input_rate        + output_token_bound        * rates.output
```

This calculation deliberately considers the highest applicable instructional input rate.

A production implementation can produce tighter bounds when it knows that particular billing categories are impossible for the selected request.

For example, a request with caching disabled does not need a one-hour cache-write reservation.

The trade-off is between conservative simplicity and more efficient financial utilization.

### **36.7 Example**

```
reservation = estimate_reservation(    input_token_bound=9000,    output_token_bound=1000,    additional_cost_bound=0,    rates=TEACHING_RATE_CARD,)
```

Modeled result:

\\[ 9{,}000(6{,}000)+1{,}000(15{,}000) =69{,}000{,}000 \\]

That is $0.069.

If the actual invocation costs $0.0198, settlement releases the remaining $0.0492.

## **37. Implementation — Hierarchical financial accounts**

### **37.1 Financial account contract**

```
from dataclasses import dataclass@dataclassclass Account:    limit: int    spent: int = 0    held: int = 0    @property    def available(self):        return (            self.limit            - self.spent            - self.held        )
```

The account represents one financial constraint.

The organization, tenant and workflow can each have separate account objects.

The same actual charge is reflected in each applicable account for constraint enforcement.

However, these nested account totals must not subsequently be added together to calculate organizational expenditure.

### **37.2 Trusted account hierarchy**

```
@dataclass(frozen=True)class FinancialContext:    organization_id: str    tenant_id: str    workflow_id: str    @property    def account_keys(self):        return (            (                "organization",                self.organization_id,            ),            (                "tenant",                self.organization_id,                self.tenant_id,            ),            (                "workflow",                self.organization_id,                self.tenant_id,                self.workflow_id,            ),        )
```

Including parent identifiers in the account keys avoids treating identical tenant or workflow names in different organizations as the same financial account.

This context must originate from trusted application state.

It is not intended to be constructed from arbitrary model output.

### **37.3 Financial attempt states**

```
from enum import Enumclass AttemptState(Enum):    RESERVED = "reserved"    DISPATCHED = "dispatched"    AMBIGUOUS = "ambiguous"    SETTLED = "settled"    RELEASED = "released"
```

The state machine prevents financially invalid transitions.

### **37.4 Financial attempt record**

```
@dataclassclass Attempt:    context: FinancialContext    attempt_id: str    reserved: int    state: AttemptState    actual: int | None = None    @property    def overrun(self):        if self.actual is None:            return 0        return max(            0,            self.actual - self.reserved,        )
```

The attempt record preserves the original reservation amount even after settlement.

This allows later investigation of reservation accuracy and unexpected overrun events.

## **38. Implementation — Atomic hierarchical budget ledger**

### **38.1 Ledger initialization**

```
from threading import RLockclass BudgetLedger:    def __init__(self, limits):        self._accounts = {}        self._attempts = {}        self._lock = RLock()        for key, limit in limits.items():            if (                type(limit) is not int                or limit < 0            ):                raise ValueError(                    "Invalid budget limit"                )            self._accounts[key] = Account(                limit=limit            )
```

A reentrant lock protects the single-process reference implementation.

The private dictionaries are an encapsulation convention, not a security boundary against arbitrary code running inside the same process.

### **38.2 Attempt identity**

```
    def _attempt_key(        self,        context,        attempt_id,    ):        return (            context.organization_id,            context.tenant_id,            attempt_id,        )
```

Attempt identity is scoped to its organization and tenant.

The stored financial context is additionally checked to prevent a different workflow from modifying an existing attempt.

### **38.3 Retrieve an owned attempt**

```
    def _get_attempt(        self,        context,        attempt_id,    ):        key = self._attempt_key(            context,            attempt_id,        )        attempt = self._attempts[key]        if attempt.context != context:            raise PermissionError(                "Financial context mismatch"            )        return attempt
```

This checks the supplied context against the stored context.

The application still needs an independent authenticated caller boundary.

### **38.4 Atomic reservation**

```
    def reserve(        self,        context,        attempt_id,        amount,    ):        if (            type(amount) is not int            or amount <= 0        ):            raise ValueError(                "Invalid reservation amount"            )        with self._lock:            key = self._attempt_key(                context,                attempt_id,            )            existing = self._attempts.get(                key            )            if existing is not None:                if (                    existing.context != context                    or existing.reserved != amount                ):                    raise ValueError(                        "Conflicting reservation"                    )
```

The operation validates every applicable financial constraint before changing any account.

This prevents partial hierarchical reservations.

### **38.5 Why duplicates return&#x20;**`False`

A duplicate request might represent a caller retrying after an uncertain response from the budget service.

Returning an unconditional `True` could allow another provider dispatch.

Our local interface uses:

| Result    | Meaning                        |
| --------- | ------------------------------ |
| `True`    | A new reservation was created  |
| `False`   | No new reservation was created |
| Exception | Invalid or conflicting request |

A production service should usually return a richer result such as:

```
CREATED
ALREADY_EXISTS
INSUFFICIENT_FUNDS
CONFLICT
```

It should also issue an independently controlled dispatch authorization.

The simplified boolean interface deliberately does not treat an existing reservation as permission to start another billable operation.

## **39. Implementation — Dispatch, settlement and release**

Add the following methods to `BudgetLedger`.

### **39.1 Dispatch authorization**

```
    def mark_dispatched(        self,        context,        attempt_id,    ):        with self._lock:            attempt = self._get_attempt(                context,                attempt_id,            )            if (                attempt.state                is AttemptState.DISPATCHED            ):                return False            if (                attempt.state                is not AttemptState.RESERVED            ):                raise ValueError(                    "Invalid dispatch transition"                )            attempt.state = (                AttemptState.DISPATCHED            )            return True
```

A successful state transition authorizes the caller to proceed with the instructional dispatch sequence.

It does not guarantee exactly-once execution by the external provider.

### **39.2 Mark ambiguous outcome**

```
    def mark_ambiguous(        self,        context,        attempt_id,    ):        with self._lock:            attempt = self._get_attempt(                context,                attempt_id,            )            if (                attempt.state                is AttemptState.AMBIGUOUS            ):                return            if (                attempt.state                is not AttemptState.DISPATCHED            ):                raise ValueError(                    "Invalid ambiguity transition"                )            attempt.state = (                AttemptState.AMBIGUOUS            )
```

The original reservation remains held.

No actual charge is fabricated.

### **39.3 Idempotent settlement**

```
    def settle(        self,        context,        attempt_id,        actual,    ):        if (            type(actual) is not int            or actual < 0        ):            raise ValueError(                "Invalid actual charge"            )        with self._lock:            attempt = self._get_attempt(                context,                attempt_id,            )            if (                attempt.state                is AttemptState.SETTLED            ):                if attempt.actual != actual:                    raise ValueError(                        "Conflicting settlement"                    )                return attempt.overrun            if attempt.state not in {                AttemptState.DISPATCHED,
```

The method records full actual expenditure even if the reservation was insufficient.

The returned overrun amount should trigger operational investigation.

### **39.4 Controlled release**

```
    def release(        self,        context,        attempt_id,        *,        confirmed_no_charge=False,    ):        with self._lock:            attempt = self._get_attempt(                context,                attempt_id,            )            if (                attempt.state                is AttemptState.RELEASED            ):                return            eligible = (                attempt.state                is AttemptState.RESERVED            )            reconciled = (                attempt.state                in {                    AttemptState.DISPATCHED,                    AttemptState.AMBIGUOUS,                }                and confirmed_no_charge            )            if not (
```

The `confirmed_no_charge` parameter is a simplified teaching interface.

A real application must not allow ordinary workers to supply an unrestricted boolean that establishes authoritative billing evidence.

A production implementation should require an approved reconciliation record and suitable permissions.

### **39.5 Financial snapshot**

```
    def snapshot(        self,        account_key,    ):        with self._lock:            account = self._accounts[                account_key            ]            return {                "limit": account.limit,                "spent": account.spent,                "held": account.held,                "available": account.available,            }
```

The returned dictionary is detached from the mutable internal account object.

The financial service's outer API must independently authorize access to account snapshots.

## **40. Practical walkthrough — Multi-tenant financial execution**

### **40.1 Configure financial accounts**

```
USD = 1_000_000_000CENT = 10_000_000context = FinancialContext(    organization_id="bank",    tenant_id="retail",    workflow_id="refund-investigation",)limits = {    (        "organization",        "bank",    ): 100 * USD,    (        "tenant",        "bank",        "retail",    ): 10 * USD,    (        "workflow",        "bank",        "retail",        "refund-investigation",    ): 50 * CENT,}ledger = BudgetLedger(limits)
```

The financial constraints are:

| Account      | Authorized amount |
| ------------ | ----------------- |
| Organization | $100              |
| Tenant       | $10               |
| Workflow     | $0.50             |

### **40.2 Reserve a model invocation**

```
attempt_id = "attempt-001"reservation = 7 * CENTcreated = ledger.reserve(    context,    attempt_id,    reservation,)
```

Expected financial state for the workflow:

```
Limit:      $0.50
Spent:      $0.00
Held:       $0.07
Available:  $0.43
```

The organization and tenant accounts also reflect the $0.07 financial commitment.

### **40.3 Record dispatch**

```
if created:    permitted = ledger.mark_dispatched(        context,        attempt_id,    )    if permitted:        print(            "Dispatch authorized"        )
```

Only after successful reservation and dispatch authorization should the runtime perform the external paid operation.

### **40.4 Settle actual usage**

```
actual = calculate_cost(    Usage(        ordinary_input=1000,        cache_write_5m=2000,        cache_read=6000,        output=500,    ),    TEACHING_RATE_CARD,)overrun = ledger.settle(    context,    attempt_id,    actual,)
```

Expected state:

| Quantity                   | Amount  |
| -------------------------- | ------- |
| Workflow limit             | $0.5000 |
| Actual settled expenditure | $0.0198 |
| Outstanding reservation    | $0      |
| Available balance          | $0.4802 |
| Reservation overrun        | $0      |

### **40.5 Duplicate settlement**

The same settlement may be replayed.

```
ledger.settle(    context,    attempt_id,    actual,)
```

Expected behavior: no additional charge.

If the event supplies a different amount:

```
ledger.settle(    context,    attempt_id,    actual + 1,)
```

Expected behavior:

```
ValueError: Conflicting settlement
```

The conflict should be investigated rather than automatically accepted.

### **40.6 Ambiguous financial outcome**

Consider a second invocation.

```
ledger.reserve(    context,    "attempt-002",    10 * CENT,)ledger.mark_dispatched(    context,    "attempt-002",)ledger.mark_ambiguous(    context,    "attempt-002",)
```

Expected state:

| Quantity                  | Amount  |
| ------------------------- | ------- |
| Settled expenditure       | $0.0198 |
| Held financial commitment | $0.1000 |
| Available balance         | $0.3802 |

The $0.10 remains unavailable to other attempts.

A release without reconciliation evidence should fail.

```
ledger.release(    context,    "attempt-002",)
```

Expected behavior:

```
ValueError: Release requires no-charge evidence
```

### **40.7 Resolve the ambiguity**

Suppose an authorized reconciliation process establishes an actual charge of $0.04.

```
ledger.settle(    context,    "attempt-002",    4 * CENT,)
```

The expected final workflow state becomes:

```
Limit:      $0.5000
Spent:      $0.0598
Held:       $0.0000
Available:  $0.4402
```

These are derived expected outputs for the expanded teaching implementation.

## **41. Integrating the budget controller with Claude**

### **41.1 Complete execution boundary**

A model-provider adapter should not dispatch an invocation unless the financial controller has authorized it.

TelemetryClaude APIBudget ledgerAgent runtimeTelemetryClaude APIBudget ledgerAgent runtime#chatgpt-mermaid-\_r_73u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_73u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_73u\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_73u\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_73u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_73u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_73u\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_73u\_ p{margin:0;}#chatgpt-mermaid-\_r_73u\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_73u\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_73u\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_73u\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_73u\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_73u\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_73u\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_73u\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_73u\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_73u\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_73u\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_73u\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_73u\_ .labelText,#chatgpt-mermaid-\_r_73u\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_73u\_ .loopText,#chatgpt-mermaid-\_r_73u\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_73u\_ .sectionTitle,#chatgpt-mermaid-\_r_73u\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_73u\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_73u\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_73u\_ .noteText,#chatgpt-mermaid-\_r_73u\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_73u\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_73u\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_73u\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_73u\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_73u\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_73u\_ .actor-man circle,#chatgpt-mermaid-\_r_73u\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_73u\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_73u\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_73u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_73u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}alt[Complete usage available][Ambiguous provider outcome]alt[Reservation denied][Reservation created]Prepare authorized requestEstimate conservative chargeReserve fundsDeniedRecord budget rejectionAuthorizedPersist dispatch intentInvoke modelResponse and usageSettle actual chargeRecord usage and expenditureMark ambiguousRecord unresolved commitment

### **41.2 Normalize provider usage**

```
def normalize_claude_usage(    reported,    *,    single_ttl=None,):    creation = reported.get(        "cache_creation_input_tokens",        0,    )    breakdown = reported.get(        "cache_creation"    )    if breakdown is not None:        write5 = breakdown.get(            "ephemeral_5m_input_tokens",            0,        )        write60 = breakdown.get(            "ephemeral_1h_input_tokens",            0,        )        if write5 + write60 != creation:            raise ValueError(                "Inconsistent cache usage"            )    elif creation == 0:        write5 = 0
```

This adapter prevents unknown mixed-TTL creation usage from being silently assigned to an incorrect financial category.

For real deployments, verify the response schema for the installed SDK, provider platform and selected model.

### **41.3 Illustrative provider execution wrapper**

```
def invoke_budgeted(    *,    client,    ledger,    context,    attempt_id,    rates,    request,    reservation,    single_ttl=None,):    created = ledger.reserve(        context,        attempt_id,        reservation,    )    if not created:        raise RuntimeError(            "Financial admission denied"        )    dispatched = ledger.mark_dispatched(        context,        attempt_id,    )    if not dispatched:        raise RuntimeError(            "Dispatch not authorized"        )    try:        response = client.messages.create(
```

### **41.4 Important limitations**

This wrapper intentionally treats uncertain exceptions conservatively.

It is not a complete production provider integration.

It does not implement durable request evidence, asynchronous execution, cancellation handling, typed failure classification or automatic recovery after process crashes.

A production implementation must also separate:

- An error returned by the provider.
- An error parsing a successfully returned response.
- A failure calculating financial usage.
- A database settlement failure.
- An external timeout with unknown processing status.

For example, if usage normalization fails after a successful response, the runtime should retain the original response evidence for reconciliation.

The wrapper above leaves that evidence-retention mechanism outside the example.

### **41.5 SDK retries and financial visibility**

Automatic SDK retries can complicate attempt-level accounting if the application observes one logical SDK invocation while the SDK performs multiple network attempts.

Where strict attempt-level authorization is required, one approach is to disable automatic SDK retries and implement the retry policy in the financial execution controller.

```
from anthropic import Anthropicclient = Anthropic(    max_retries=0)
```

This is a proposed design choice, not a requirement for every Claude application.

Each approved retry can then receive a new financial attempt identifier and independent reservation.

## **42. Financial controller testing**

### **42.1 Test strategy**

The expanded ledger should be tested independently of the model provider.

Tests should establish financial invariants under both normal and abnormal execution conditions.

| Test category          | Verification objective                                       |
| ---------------------- | ------------------------------------------------------------ |
| Cost arithmetic        | Exact instructional financial calculation                    |
| Invalid usage          | Reject negative or malformed token counts                    |
| Reservation admission  | Correctly admit affordable work                              |
| Hierarchical limits    | Deny when any applicable budget is insufficient              |
| Concurrent reservation | Prevent simultaneous overcommitment                          |
| Duplicate reservation  | Do not authorize duplicate dispatch                          |
| Settlement             | Record actual cost and release unused allowance              |
| Duplicate settlement   | Prevent double charging                                      |
| Conflicting settlement | Reject inconsistent replay                                   |
| Ambiguous outcome      | Retain unresolved reservation                                |
| Unsafe release         | Reject release without required evidence                     |
| Actual overrun         | Preserve full financial charge                               |
| Context isolation      | Reject attempts to modify another workflow's financial state |

### **42.2 Example positive test**

```
import unittestclass LedgerTests(unittest.TestCase):    def setUp(self):        self.ctx = FinancialContext(            "bank",            "retail",            "refund-001",        )        self.workflow_key = (            self.ctx.account_keys[-1]        )        self.ledger = BudgetLedger({            self.ctx.account_keys[0]:                1000,            self.ctx.account_keys[1]:                500,            self.ctx.account_keys[2]:                100,        })    def test_reservation_and_settlement(self):        self.assertTrue(            self.ledger.reserve(                self.ctx,                "attempt-1",
```

### **42.3 Negative test — Hierarchical limit**

```
    def test_hierarchical_limit(self):        self.assertFalse(            self.ledger.reserve(                self.ctx,                "attempt-too-large",                101,            )        )        for key in self.ctx.account_keys:            self.assertEqual(                self.ledger.snapshot(                    key                )["held"],                0,            )
```

The important assertion is not merely that the reservation failed.

It is that **no applicable account was partially modified**.

### **42.4 Negative test — Duplicate settlement**

```
    def test_duplicate_settlement(self):        self.ledger.reserve(            self.ctx,            "attempt-1",            80,        )        self.ledger.mark_dispatched(            self.ctx,            "attempt-1",        )        self.ledger.settle(            self.ctx,            "attempt-1",            50,        )        self.ledger.settle(            self.ctx,            "attempt-1",            50,        )        self.assertEqual(            self.ledger.snapshot(                self.workflow_key            )["spent"],            50,        )
```

### **42.5 Negative test — Ambiguous financial outcome**

```
    def test_ambiguous_hold(self):        self.ledger.reserve(            self.ctx,            "attempt-1",            80,        )        self.ledger.mark_dispatched(            self.ctx,            "attempt-1",        )        self.ledger.mark_ambiguous(            self.ctx,            "attempt-1",        )        self.assertFalse(            self.ledger.reserve(                self.ctx,                "attempt-2",                30,            )        )        with self.assertRaises(ValueError):            self.ledger.release(                self.ctx,                "attempt-1",            )        self.assertEqual(            self.ledger.snapshot(                self.workflow_key
```

### **42.6 Concurrency test**

```
from concurrent.futures import ThreadPoolExecutorfrom threading import Barrier    # Add this method inside LedgerTests.    def test_concurrent_reservation(self):        barrier = Barrier(10)        def worker(index):            barrier.wait()            return self.ledger.reserve(                self.ctx,                f"attempt-{index}",                30,            )        with ThreadPoolExecutor(            max_workers=10        ) as executor:            results = list(                executor.map(                    worker,                    range(10),                )            )        self.assertEqual(            sum(results),            3,        )
```

The barrier causes the ten workers to reach the reservation operation at approximately the same time.

Only three reservations of 30 units can be admitted against the 100-unit workflow allowance.

### **42.7 Negative test — Actual reservation overrun**

```
    def test_actual_overrun(self):        self.ledger.reserve(            self.ctx,            "attempt-1",            80,        )        self.ledger.mark_dispatched(            self.ctx,            "attempt-1",        )        overrun = self.ledger.settle(            self.ctx,            "attempt-1",            110,        )        self.assertEqual(            overrun,            30,        )        snapshot = self.ledger.snapshot(            self.workflow_key        )        self.assertEqual(            snapshot["spent"],            110,        )        self.assertEqual(            snapshot["available"],            -10,
```

The ledger preserves the actual charge.

It does not hide the overrun or permit additional unfunded expenditure.

### **42.8 Verification status**

The original Lesson 6.1 implementation was locally verified with four passing tests:

Previously executed introductory implementation

# **4 / 4 passed**

**test_cost**

Instructional model charge calculation.

**test_parallel_and_isolation**

Concurrent admission and tenant separation.

**test_settlement_and_duplicate**

Settlement and duplicate handling.

**test_unknown_and_overrun**

Outstanding reservations and actual overrun recording.

**Important verification distinction:** the expanded nano-USD hierarchical ledger and additional test cases presented in this revised chapter are instructional reference code. They have not been executed in this response.

The earlier four passing tests apply to the original, smaller micro-USD implementation, not the expanded ledger.

No live Claude API calls were made.

# **Part VII — Enterprise Architecture and Project Applications**

## **43. Production-grade distributed financial architecture**

The local ledger illustrates the required financial semantics.

Production deployment requires a durable consistency mechanism that works across processes and hosts.

### **43.1 Architectural alternatives**

| Approach                              | Appropriate use                                          |
| ------------------------------------- | -------------------------------------------------------- |
| In-process lock                       | Local development and single-process simulation          |
| Transactional relational database     | Durable multi-worker financial ledger                    |
| Strongly consistent financial service | Shared financial admission across multiple applications  |
| Distributed local allowances          | Very high-throughput fleets with explicitly bounded risk |

For enterprise banking workloads, a transactional relational ledger is a reasonable starting point.

It offers a familiar consistency model, durable records and established recovery mechanisms.

### **43.2 Proposed database schema**

```
CREATE TABLE budget_accounts (
    account_id TEXT PRIMARY KEY,

    limit_nano_usd BIGINT NOT NULL
        CHECK (limit_nano_usd >= 0),

    spent_nano_usd BIGINT NOT NULL
        DEFAULT 0
        CHECK (spent_nano_usd >= 0),

    held_nano_usd BIGINT NOT NULL
        DEFAULT 0
        CHECK (held_nano_usd >= 0),

    budget_period_id TEXT NOT NULL
);
```

Financial attempt table:

```
CREATE TABLE financial_attempts (
    attempt_id TEXT PRIMARY KEY,

    organization_id TEXT NOT NULL,

    tenant_id TEXT NOT NULL,

    workflow_id TEXT NOT NULL,

    budget_period_id TEXT NOT NULL,

    reserved_nano_usd BIGINT NOT NULL,

    actual_nano_usd BIGINT,

    state TEXT NOT NULL,

    price_version TEXT NOT NULL,

    provider_request_id TEXT,

    created_at TIMESTAMPTZ NOT NULL
        DEFAULT NOW(),

    CHECK (reserved_nano_usd > 0),

    CHECK (
        actual_nano_usd IS NULL
        OR actual_nano_usd >= 0
    ),

    CHECK (
        state IN (
            'reserved',
            'dispatched',
            'ambiguous',
            'settled',
            'released'
        )
    )
);
```

A complete schema also needs a relationship table identifying the financial accounts associated with each attempt, indexes, foreign keys, authorization controls and appropriate immutable audit events.

### **43.3 Atomic SQL reservation**

For a single budget account, an atomic conditional update can resemble:

```
UPDATE budget_accounts
SET held_nano_usd =
    held_nano_usd + :amount
WHERE account_id = :account_id

AND spent_nano_usd
    + held_nano_usd
    + :amount

    <= limit_nano_usd

RETURNING account_id;
```

If no row is returned, the reservation was not admitted.

However, a hierarchical reservation involves multiple financial accounts.

Those updates and the creation of the financial attempt record must occur inside one transaction.

### **43.4 Multi-account transaction**

```
BEGIN TRANSACTION

1. Establish attempt identity.

2. Check existing attempt for duplication.

3. Acquire applicable budget accounts
   in a consistent global order.

4. Verify every financial limit.

5. Update outstanding commitments.

6. Insert financial attempt record.

7. Insert audit event.

COMMIT
```

If any required condition fails:

```
ROLLBACK
```

The transaction must not leave a partial financial commitment.

### **43.5 Deadlock prevention**

Suppose two transactions acquire account locks in different orders.

```
Transaction A:
    Lock tenant
    Lock organization

Transaction B:
    Lock organization
    Lock tenant
```

Each transaction may wait for the lock held by the other.

A consistent lock-acquisition order reduces this particular deadlock risk.

For example:

```
Organization → Tenant → Workflow → Worker
```

The database may still report transaction conflicts or deadlocks under other conditions.

Handle those using bounded database-level retries that do not independently redispatch the external model request.

### **43.6 Never hold the transaction open across inference**

The following is an architectural anti-pattern:

```
BEGIN DATABASE TRANSACTION

Lock financial accounts

Call Claude API

Wait for complete generation

Update accounts

COMMIT
```

A model request may take many seconds or longer.

Holding account locks throughout that period severely reduces financial-service concurrency.

The correct architecture uses short transactions.

ProviderFinancial databaseWorkerProviderFinancial databaseWorker#chatgpt-mermaid-\_r_77c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_77c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_77c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_77c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_77c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_77c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_77c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_77c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_77c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_77c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_77c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_77c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_77c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_77c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_77c\_ p{margin:0;}#chatgpt-mermaid-\_r_77c\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_77c\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_77c\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_77c\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_77c\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_77c\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_77c\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_77c\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_77c\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_77c\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_77c\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_77c\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_77c\_ .labelText,#chatgpt-mermaid-\_r_77c\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_77c\_ .loopText,#chatgpt-mermaid-\_r_77c\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_77c\_ .sectionTitle,#chatgpt-mermaid-\_r_77c\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_77c\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_77c\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_77c\_ .noteText,#chatgpt-mermaid-\_r_77c\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_77c\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_77c\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_77c\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_77c\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_77c\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_77c\_ .actor-man circle,#chatgpt-mermaid-\_r_77c\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_77c\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_77c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_77c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_77c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_77c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_77c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_77c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_77c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin reservation transactionReserve and create attemptCommitPersist dispatch intentInvoke model outside transactionResponseBegin settlement transactionSettle actual expenditureCommit

### **43.7 Transactional outbox**

A financial state update may need to produce an operational event.

If the application commits the settlement but crashes before publishing its event, the financial database and telemetry stream can diverge.

A transactional outbox stores the event in the same database transaction as the corresponding ledger update.

A separate publisher delivers the event afterward.

Consumers must remain idempotent because delivery can be repeated.

### **43.8 Ledger adjustment events**

A previously settled charge may later require a correction.

Avoid silently replacing historical accounting values.

Instead, introduce authorized adjustment records containing the original attempt reference, amount, reason, evidence and approving authority.

This creates an auditable financial history.

## **44. Enterprise banking reference architecture**

### **44.1 Business scenario**

A multinational bank operates a shared AI platform for three business units.

| Tenant            | Primary workload                           | Monthly budget |
| ----------------- | ------------------------------------------ | -------------- |
| Retail banking    | Customer support and refund investigations | $20,000        |
| Compliance        | Regulatory evidence analysis               | $15,000        |
| Corporate banking | Complex document investigation             | $15,000        |

The platform must maintain separate tenant financial limits while enforcing the aggregate organizational limit.

The budget allocations are hypothetical.

### **44.2 Reference architecture**

Retail

Compliance

Corporate

**Authenticated enterprise gateway**

Principal · Tenant · Authorized business operation

**Universal Agent Harness**

Run state · Deadlines · Tool policy · Agent orchestration

Financial execution control

Pricing catalog

Cost estimator

Budget ledger

Reconciliation service

**Model providers**

Authorized inference and batch execution

**Enterprise integrations**

Paid tools, retrieval and worker compute

**Usage collection and financial settlement**

Actual expenditure · Commitments · Billing evidence

FinOps reporting

Tenant chargeback

Quality and cost evaluation

### **44.3 Business workload policies**

| Workload                       | Financial policy                                              |
| ------------------------------ | ------------------------------------------------------------- |
| Routine support                | Small per-task allowance                                      |
| Complex refund investigation   | Larger bounded workflow allowance                             |
| Compliance review              | Approved high-capability model and mandatory review allowance |
| Historical document processing | Asynchronous batch funding                                    |
| Exceptional investigations     | Explicit financial escalation                                 |
| Platform evaluation            | Separately attributed engineering budget                      |

Financial efficiency should not override the different business-risk classifications.

A critical compliance task may legitimately cost more than an ordinary customer-support request.

### **44.4 Budget exhaustion scenario**

Suppose the retail banking tenant has:

| Quantity                 | Amount  |
| ------------------------ | ------- |
| Authorized budget        | $20,000 |
| Settled expenditure      | $18,500 |
| Outstanding reservations | $1,400  |
| Uncommitted balance      | $100    |

A new document-processing operation requires a $150 reservation.

Although the tenant has only $18,500 in confirmed expenditure, the operation cannot be admitted.

Its total financial commitment would exceed the authorized budget.

### **44.5 Appropriate recovery options**

The runtime may:

- Defer nonurgent processing.
- Use a previously validated, less expensive execution path.
- Request an authorized financial extension.
- Return a bounded partial result when business policy permits.
- Escalate to a human operator.

It must not silently remove mandatory validation stages or transfer expenditure to another tenant's account.

### **44.6 Emergency reserve**

The organization may maintain a separately governed contingency allowance for critical incidents.

That reserve should have explicit eligibility, approval and audit requirements.

It should not be represented as a hidden amount that ordinary agents can consume after exhausting their assigned limits.

## **45. Universal Agent Harness — Financial governance architecture**

The harness should treat financial capacity as a first-class execution resource.

This section proposes an architecture consistent with the project boundaries discussed in earlier lessons. It does not claim that the current repository has been inspected.

### **45.1 Financial resource model**

The execution controller can govern several resources simultaneously.

```
@dataclass(frozen=True)class ExecutionLimits:    deadline_seconds: float    maximum_model_attempts: int    maximum_tool_invocations: int    maximum_input_tokens: int    maximum_output_tokens: int    monetary_budget_nano_usd: int
```

Each limit controls a different resource dimension.

The monetary allowance is particularly useful because it can combine differently priced model and tool operations into a common financial constraint.

### **45.2 Provider-neutral financial interfaces**

```
from typing import Protocolclass FinancialController(Protocol):    def reserve(        self,        financial_context,        attempt_id,        maximum_cost,    ):        ...    def mark_dispatched(        self,        financial_context,        attempt_id,    ):        ...    def settle(        self,        financial_context,        attempt_id,        actual_cost,    ):        ...    def mark_ambiguous(        self,        financial_context,        attempt_id,    ):        ...
```

Provider-specific pricing and usage normalization should remain outside the generic execution kernel.

### **45.3 Responsibility allocation**

| Component                 | Responsibility                                       |
| ------------------------- | ---------------------------------------------------- |
| Harness kernel            | Enforce mandatory execution limits                   |
| Trusted execution context | Establish financial ownership                        |
| Model adapter             | Normalize provider usage                             |
| Pricing adapter           | Calculate applicable monetary charges                |
| Financial controller      | Reserve and settle bounded expenditure               |
| Durable state store       | Persist execution and financial attempt identities   |
| Scheduler                 | Coordinate worker admission                          |
| Evaluation system         | Establish accepted business outcomes                 |
| FinOps subsystem          | Forecast, reconcile and report financial performance |

The kernel should not need to hard-code Claude's cache token field names or commercial rate card.

### **45.4 Delegation contract**

```
delegated_execution:
  parent_run_id: investigation-001

  worker_role: policy-investigator

  limits:
    maximum_model_attempts: 4
    maximum_tool_invocations: 6
    monetary_allowance_usd: "0.15"

  financial_policy:
    enforce_parent_budget: true
    reserve_before_paid_dispatch: true
    return_unused_capacity: true

  on_exhaustion:
    action: report_incomplete_or_escalate
```

This illustrative contract prevents delegated workers from creating their own unbounded financial execution paths.

### **45.5 Budget-aware recovery**

Suppose a worker encounters a transient provider error.

The recovery controller must evaluate several conditions before retrying.

\#chatgpt-mermaid-\_r_795\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_795\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_795\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_795\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_795\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_795\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_795\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_795\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_795\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_795\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_795\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_795\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_795\_ p{margin:0;}#chatgpt-mermaid-\_r_795\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_795\_ .label text,#chatgpt-mermaid-\_r_795\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .node rect,#chatgpt-mermaid-\_r_795\_ .node circle,#chatgpt-mermaid-\_r_795\_ .node ellipse,#chatgpt-mermaid-\_r_795\_ .node polygon,#chatgpt-mermaid-\_r_795\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .rough-node .label text,#chatgpt-mermaid-\_r_795\_ .node .label text,#chatgpt-mermaid-\_r_795\_ .image-shape .label,#chatgpt-mermaid-\_r_795\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_795\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .rough-node .label,#chatgpt-mermaid-\_r_795\_ .node .label,#chatgpt-mermaid-\_r_795\_ .image-shape .label,#chatgpt-mermaid-\_r_795\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_795\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_795\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_795\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_795\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_795\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_795\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_795\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_795\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_795\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_795\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_795\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_795\_ .icon-shape,#chatgpt-mermaid-\_r_795\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_795\_ .icon-shape p,#chatgpt-mermaid-\_r_795\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_795\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_795\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_795\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_795\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_795\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_795\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_795\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_795\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_795\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_795\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_795\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_795\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_795\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_795\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_795\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_795\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_795\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .node rect,#chatgpt-mermaid-\_r_795\_ .node circle,#chatgpt-mermaid-\_r_795\_ .node ellipse,#chatgpt-mermaid-\_r_795\_ .node polygon,#chatgpt-mermaid-\_r_795\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_795\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_795\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_795\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_795\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_795\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Provider attempt failsRetry eligible?Safe termination or fallbackPrevious liability known?Retain unresolvedcommitmentSettle or releaseRetry financially affordable?Deadline and retry allowanceremain?Reserve new attemptExecute authorized retryNoYesNoYesNoYesNoYes

The financial controller complements the resilience mechanisms from Lesson 2.2.

It does not replace them.

### **45.6 Minimal-kernel design**

Avoid embedding an enterprise billing platform directly into every agent application.

The harness can depend on a small financial-control interface.

Different environments may then supply:

| Environment               | Financial implementation                            |
| ------------------------- | --------------------------------------------------- |
| Developer workstation     | In-process instructional ledger                     |
| Single-service deployment | Local durable database                              |
| Enterprise production     | Shared transactional financial service              |
| Multi-provider fleet      | Centralized financial governance and reconciliation |

The runtime remains reusable while financial consistency guarantees can be strengthened according to deployment requirements.

## **46. CoreBase DevFlow — Financially governed coding-agent fleets**

Software-delivery agents can consume significant resources because they repeatedly plan, inspect code, modify files, run tests and recover from failures.

### **46.1 Coding-task cost composition**

| Component          | Example                                  |
| ------------------ | ---------------------------------------- |
| Planning           | Analyze specification and repository     |
| Implementation     | Generate and revise code                 |
| Context processing | Repository instructions and source files |
| Tool execution     | Shell commands and repository inspection |
| Sandbox resources  | Build and test environments              |
| Verification       | Independent code review                  |
| Recovery           | Failed builds and corrective attempts    |
| Supervisor         | Coordination and merge decisions         |

A feature's final development cost may include expenditure from unsuccessful implementation branches.

These costs belong to the complete feature-delivery economics.

### **46.2 Illustrative engineering feature**

Suppose a feature has the following expenditure.

| Execution stage                | Cost       |
| ------------------------------ | ---------- |
| Initial specification analysis | $1.20      |
| Architecture review            | $1.80      |
| Implementation worker A        | $3.50      |
| Implementation worker B        | $4.20      |
| Verification worker            | $2.10      |
| Failed implementation recovery | $1.70      |
| Final review and consolidation | $1.00      |
| **Total**                      | **$15.50** |

This is a hypothetical development workflow.

The correct cost per accepted feature is $15.50 if the feature satisfies its complete acceptance criteria.

If verification fails and another $5 of corrective work is required, the eventual accepted-feature expenditure becomes $20.50.

### **46.3 Financial task allocation**

```
feature_execution:
  feature_id: FEATURE-123

  authorized_budget_usd: "25.00"

  allocations:

    planning:
      maximum_usd: "3.00"

    implementation_workers:
      maximum_usd: "12.00"

    independent_verification:
      maximum_usd: "5.00"

    recovery_reserve:
      maximum_usd: "5.00"
```

These are proposed stage envelopes.

Their relationship to actual per-attempt reservations must be explicitly defined to prevent double-counting.

### **46.4 Parallel coding agents**

### **Feature-level financial allocation**

**Feature supervisor**

# **$25.00**

Shared authorized feature budget

Worker &#x41;**$6.00**

Worker &#x42;**$6.00**

Verificatio&#x6E;**$5.00**

Plannin&#x67;**$3.00**

Recovery reserv&#x65;**$5.00**

All workers remain constrained by the feature's shared financial authority.

### **46.5 Budget exhaustion is not definition of done**

Suppose an implementation agent exhausts its authorized expenditure before all acceptance tests pass.

It must not report:

```
Implementation complete.
```

Instead, a structured outcome could be:

```
execution_outcome:

  status: incomplete

  reason: financial_budget_exhausted

  implementation:
    code_changes_present: true
    acceptance_tests_passed: false

  financial:
    authorized_usd: "25.00"
    committed_usd: "25.00"

  recovery:
    additional_approval_required: true

  release:
    merge_authorized: false
```

A financial limit is a stopping condition.

It is not evidence that the business or engineering objective has been achieved.

### **46.6 Independent verification budget**

A coding fleet should not allocate its entire allowance to implementation and leave no resources for independent verification.

Verification is part of the complete accepted-outcome cost model.

A supervisor can reserve a protected verification envelope before implementation begins.

This reduces the risk of agents completing extensive changes but being unable to verify them.

### **46.7 Cost-aware software engineering reports**

A completed feature could produce a report such as:

```
engineering_financial_report:

  feature_id: FEATURE-123

  execution:
    model_attempts: 24
    delegated_workers: 3
    tool_invocations: 78
    recovery_attempts: 4

  financial:
    model_cost_usd: "12.40"
    sandbox_cost_usd: "2.10"
    verification_cost_usd: "3.00"
    total_cost_usd: "17.50"

  quality:
    acceptance_tests_passed: true
    independent_review_completed: true

  financial_status:
    authorized_budget_usd: "25.00"
    remaining_budget_usd: "7.50"
```

All quantities are illustrative.

An actual report must derive its values from authoritative engineering and financial telemetry.

# **Part VIII — Architecture Decisions, Production Diagnostics and Examination Insights**

## **47. Financial observability and expenditure diagnostics**

The earlier observability lessons established the importance of correlated execution traces and structured telemetry.

Financial monitoring adds another perspective to those traces.

### **47.1 Proposed operational dashboard**

Synthetic enterprise AI fleet · Current financial period

Authorized fleet budget

# **$50,000**

Settled expenditure

# **$36,800**

Outstanding commitments

# **$4,200**

Uncommitted capacity

# **$9,000**

Settled

Reserved

Available

### **Tenant budget consumption**

Retail banking

**95.0%**

$17,000 settled · $2,000 held · $20,000 limit

Compliance

**78.0%**

$10,500 settled · $1,200 held · $15,000 limit

Corporate banking

**68.7%**

$9,300 settled · $1,000 held · $15,000 limit

Committed budget utilization

**82%**

Projected period expenditure

## **$54,200**

Projected funding shortfall

**$4,200**

Illustrative dashboard values, not actual enterprise spending.

### **47.2 Required financial metrics**

| Metric                              | Engineering purpose                                         |
| ----------------------------------- | ----------------------------------------------------------- |
| Settled expenditure                 | Confirmed locally recorded cost                             |
| Outstanding reservations            | Pending financial commitments                               |
| Available balance                   | Remaining admission capacity                                |
| Reservation rejection rate          | Identify budget-constrained workloads                       |
| Reservation overrun rate            | Detect insufficient cost bounds                             |
| Ambiguous financial attempts        | Identify unresolved liabilities                             |
| Settlement latency                  | Measure delay between execution and accounting              |
| Cost per model attempt              | Detect inference pricing or usage drift                     |
| Cost per submitted task             | Measure workflow expenditure                                |
| Cost per accepted outcome           | Measure business efficiency                                 |
| Model routing distribution          | Identify expensive mix changes                              |
| Cache creation and read expenditure | Diagnose context-processing changes                         |
| Retry expenditure                   | Identify failure amplification                              |
| Reconciliation variance             | Detect differences between internal and provider accounting |
| Forecast variance                   | Evaluate financial planning accuracy                        |

### **47.3 Cardinality and privacy**

Do not attach every financial attempt identifier or customer reference to ordinary monitoring metric labels.

This can create excessive time-series cardinality and expose sensitive business information.

Use low-cardinality dimensions for aggregate metrics and appropriately protected structured events for detailed investigation.

### **47.4 Proposed financial event**

```
event_type: financial_attempt_settled

trace_id: trace-example-001
run_id: run-example-001
attempt_id: attempt-example-007

tenant_id: opaque-retail-reference

pricing:
  provider: anthropic
  model: approved-model
  price_version: versioned-rate-card

financial:
  reserved_nano_usd: 70000000
  actual_nano_usd: 19800000
  overrun_nano_usd: 0

execution:
  retry_index: 0
  cache_read_tokens: 6000
  status: completed
```

The event contains useful financial evidence without recording the employee's complete prompt or confidential banking data.

## **48. Provider billing reconciliation**

A production application should not rely indefinitely on its internal cost calculations without comparing them against authoritative provider information.

### **48.1 Three accounting perspectives**

| Source                   | Primary purpose                             |
| ------------------------ | ------------------------------------------- |
| Runtime ledger           | Immediate admission and attempt attribution |
| Provider usage analytics | Historical usage and cost comparison        |
| Final billing records    | Financial reconciliation and accounting     |

The runtime ledger can answer whether a new model invocation is financially authorized.

Provider analytics can help determine whether the runtime's historical accounting is complete.

Final billing records support official financial settlement.

### **48.2 Current Claude analytics integration**

Anthropic now documents a Usage and Cost Analytics API for historical expenditure and consumption reporting. The older Usage and Cost API remains available as a legacy interface, while new integrations are directed toward the newer analytics endpoints. The newer interface supports dimensions such as model, workspace and API identity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



The relevant endpoint families are:

```
GET /v1/organizations/analytics/usage

GET /v1/organizations/analytics/cost
```

As of the documentation consulted for this lesson, the newer API is a beta capability.

Verify its current authentication, SDK compatibility and deployment availability before integration.

### **48.3 Financial-unit conversion trap**

The current analytics documentation describes cost amounts using decimal strings denominated in US cents.

For example:

```
"41280.000000"
```

Represents $412.80, not $41,280.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



A corresponding conversion can use:

```
from decimal import Decimaldef cents_string_to_usd(value):    return (        Decimal(value)        / Decimal(100)    )
```

The application must inspect the actual endpoint's financial-unit contract.

Do not assume that every provider cost API returns dollar-denominated values.

### **48.4 Reconciliation workflow**

\#chatgpt-mermaid-\_r_7c2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7c2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7c2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7c2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_7c2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7c2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7c2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7c2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7c2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7c2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7c2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7c2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7c2\_ p{margin:0;}#chatgpt-mermaid-\_r_7c2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7c2\_ .label text,#chatgpt-mermaid-\_r_7c2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .node rect,#chatgpt-mermaid-\_r_7c2\_ .node circle,#chatgpt-mermaid-\_r_7c2\_ .node ellipse,#chatgpt-mermaid-\_r_7c2\_ .node polygon,#chatgpt-mermaid-\_r_7c2\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .rough-node .label text,#chatgpt-mermaid-\_r_7c2\_ .node .label text,#chatgpt-mermaid-\_r_7c2\_ .image-shape .label,#chatgpt-mermaid-\_r_7c2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7c2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .rough-node .label,#chatgpt-mermaid-\_r_7c2\_ .node .label,#chatgpt-mermaid-\_r_7c2\_ .image-shape .label,#chatgpt-mermaid-\_r_7c2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7c2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7c2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7c2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7c2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_7c2\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_7c2\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7c2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7c2\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_7c2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7c2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_7c2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7c2\_ .icon-shape,#chatgpt-mermaid-\_r_7c2\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_7c2\_ .icon-shape p,#chatgpt-mermaid-\_r_7c2\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_7c2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7c2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_7c2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7c2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7c2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7c2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7c2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7c2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7c2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_7c2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7c2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7c2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .node rect,#chatgpt-mermaid-\_r_7c2\_ .node circle,#chatgpt-mermaid-\_r_7c2\_ .node ellipse,#chatgpt-mermaid-\_r_7c2\_ .node polygon,#chatgpt-mermaid-\_r_7c2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7c2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7c2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7c2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7c2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_7c2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Internal settled financialeventsNormalize reconciliationdimensionsProvider historical analyticsAlign time ranges andfinancial unitsAggregate comparablecohortsCalculate discrepanciesWithin approved tolerance?Record reconciliationInvestigate missing usage orpricing differenceAuthorized correction orunresolved liabilityYesNo

### **48.5 Example reconciliation**

| Financial component | Internal ledger | Provider analytics |
| ------------------- | --------------- | ------------------ |
| Model input         | $2,000          | $2,040             |
| Model output        | $3,000          | $3,000             |
| Cache creation      | $800            | $840               |
| Cache reads         | $500            | $500               |
| **Total**           | **$6,300**      | **$6,380**         |

Variance:

\\[ 6{,}380-6{,}300=\\$80 \\]

Relative variance, using provider expenditure as denominator:

\\[ 80/6380\approx1.25\\% \\]

Possible explanations include delayed usage ingestion, missing attempts, incorrect pricing, incomplete cache classification or separately billed features.

The discrepancy must be investigated rather than automatically assigned to a particular tenant.

### **48.6 Reporting delay**

Provider analytics is historical reporting infrastructure, not an instantaneous financial admission mechanism.

The current analytics API documentation states that recent reporting data may be incomplete and exposes a freshness timestamp.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Consequently, an application should not query the analytics endpoint before every inference request and treat the returned expenditure as an authoritative real-time available balance.

That responsibility belongs to the application's reservation ledger.

## **49. Production incident investigation — Unexpected fleet cost increase**

### **49.1 Incident scenario**

The banking platform deploys a revised refund-investigation agent.

After deployment:

- Submitted task volume remains nearly unchanged.
- Average model attempts increase.
- Cache-read coverage decreases.
- The proportion of expensive model invocations increases.
- Financial reservations are consumed more rapidly.
- Cost per accepted outcome increases.

The system remains available, but its economic behavior has regressed.

Synthetic incident telemetry · Release introduced on Day 5

$0$0.06$0.12$0.18$0.24D1D2D3D4D5D6D7D8D9

02468D1D2D3D4D5D6D7D8D9

Illustrative regression and recovery after mitigation.

### **49.2 Isolate expenditure drivers**

The engineer should compare cohorts before and after deployment.

| Driver                      | Before  | After   |
| --------------------------- | ------- | ------- |
| Daily tasks                 | 10,000  | 10,000  |
| Mean model attempts         | 4       | 7       |
| Mean model cost per attempt | $0.0198 | $0.0240 |
| Other cost per task         | $0.0208 | $0.0208 |

Before:

\\[ 10{,}000[4(0.0198)+0.0208] =\\$1{,}000 \\]

After:

\\[ 10{,}000[7(0.024)+0.0208] =\\$1{,}888 \\]

Daily variable expenditure increases by $888, or 88.8%.

### **49.3 Cost variance decomposition**

A useful decomposition separates attempt-count growth from per-attempt cost growth.

First calculate the effect of changing attempt count while retaining the original attempt price:

\\[ 10{,}000(7-4)(0.0198) =\\$594 \\]

Then calculate the effect of changing attempt price at the new attempt count:

\\[ 10{,}000(7)(0.024-0.0198) =\\$294 \\]

Total:

\\[ 594+294=\\$888 \\]

### **Daily expenditure variance**

Sequential decomposition using the stated synthetic assumptions. Alternative decomposition ordering can distribute interaction effects differently.

The largest measured driver in this example is the increased number of model attempts.

### **49.4 Investigate the underlying mechanism**

The diagnostic process should examine:

| Observation              | Potential cause                                |
| ------------------------ | ---------------------------------------------- |
| More model attempts      | Agent-loop regression                          |
| More repeated tool calls | Lost execution state or tool-selection problem |
| Lower cache coverage     | Changed prompt construction                    |
| More expensive model mix | Routing-policy regression                      |
| More output tokens       | Changed generation settings                    |
| More retries             | Dependency degradation                         |
| Higher verification cost | Changed evaluator or acceptance threshold      |
| Lower acceptance         | Quality regression                             |

These are candidate explanations, not established root causes.

Use trace evidence, release comparisons and controlled reproductions.

### **49.5 Appropriate mitigation**

If the regression is associated with a newly deployed execution policy, suitable actions may include rolling back the release, reducing nonurgent workload admission, restoring previously validated routing settings and protecting the remaining budget.

Do not disable necessary security or quality controls solely to reduce expenditure.

### **49.6 Postmortem controls**

The corrective engineering work should include:

- A cost-per-accepted-outcome regression gate.
- Explicit maximum agent-loop bounds.
- Routing-distribution monitoring.
- Cache-usage regression checks.
- Forecast stress scenarios.
- Reservation-overrun investigation.
- Reproducible failure fixtures.

Financial regression should become part of ordinary production-release evaluation.

## **50. Architecture Decision Record and production acceptance criteria**

### **ADR-CCDV-D6-001 — Hierarchical financial governance for agent execution**

| Attribute       | Description                                                   |
| --------------- | ------------------------------------------------------------- |
| Status          | Proposed                                                      |
| Scope           | Enterprise agent runtime and coding-agent fleet               |
| Domain          | Cost and latency optimization                                 |
| Decision owners | Platform engineering, FinOps, application owners and security |
| Related lessons | 2.2, 2.3, 3.2, 5.4, 6.1–6.4                                   |

### **50.1 Context**

Agentic workloads exhibit variable execution paths, model usage, retries, context growth and delegated operations.

Historical averages provide useful forecasts but cannot prevent individual executions or concurrent workers from exceeding authorized financial resources.

The organization requires immediate financial admission control, durable expenditure attribution and reconciliation.

### **50.2 Architectural alternatives**

| Alternative                         | Mechanism                                                    |
| ----------------------------------- | ------------------------------------------------------------ |
| A — Monitoring only                 | Report historical cost and generate alerts                   |
| B — Provider spending limits only   | Depend on external organization or workspace controls        |
| C — Local per-agent budgets         | Give each execution an independent allowance                 |
| D — Hierarchical reservation ledger | Enforce shared organization, tenant and workflow constraints |

### **50.3 Alternative comparison**

| Criterion                           | Monitoring only    | Provider limits        | Local budgets      | Hierarchical ledger                |
| ----------------------------------- | ------------------ | ---------------------- | ------------------ | ---------------------------------- |
| Immediate application admission     | No                 | Partial/external       | Yes                | Yes                                |
| Per-workflow limits                 | No                 | Generally insufficient | Yes                | Yes                                |
| Multi-provider coverage             | Possible reporting | No                     | Possible           | Yes                                |
| Concurrent shared-budget protection | No                 | Provider-scoped        | Insufficient alone | Yes, within implemented guarantees |
| External tool accounting            | Reporting only     | No                     | Possible           | Yes                                |
| Ambiguous financial outcomes        | Limited            | External               | Often limited      | Explicit lifecycle                 |
| Implementation complexity           | Low                | Low                    | Moderate           | Higher                             |

### **50.4 Decision**

Adopt a hierarchical financial reservation ledger as the proposed authoritative application-level spending-control mechanism.

Maintain provider spending limits as an additional defense layer.

Use versioned pricing, conservative pre-dispatch estimates, idempotent settlement and explicit ambiguous-outcome handling.

The financial service should remain independent from model-generated authority claims.

### **50.5 Consequences**

Positive consequences include stronger financial control, improved tenant attribution, predictable concurrency behavior and better operational diagnostics.

Negative consequences include additional transactional infrastructure, coordination overhead, financial-state complexity and the possibility that conservative reservations reduce utilization.

### **50.6 Production acceptance matrix**

| Verification area      | Test scenario                        | Proposed acceptance criterion                            |
| ---------------------- | ------------------------------------ | -------------------------------------------------------- |
| Pricing accuracy       | Known token usage fixture            | Exact result under approved rate card                    |
| Cache accounting       | Mixed input categories               | No duplicate token classification                        |
| Unknown price          | Missing applicable rate              | Strict admission fails safely                            |
| Financial authority    | Model requests budget extension      | No unauthorized increase                                 |
| Hierarchical admission | Parent budget exhausted              | Reservation denied                                       |
| Tenant isolation       | Cross-tenant attempt modification    | Denied                                                   |
| Concurrency            | Simultaneous competing reservations  | No overcommitment from admission race                    |
| Duplicate reservation  | Same financial identity replayed     | No duplicate dispatch authority                          |
| Idempotent settlement  | Identical event delivered repeatedly | Single recorded charge                                   |
| Conflicting settlement | Different actual amounts             | Reconciliation conflict                                  |
| Actual overrun         | Charge exceeds reservation           | Full charge preserved                                    |
| Ambiguous request      | Provider response lost               | Financial commitment retained                            |
| Process recovery       | Crash after dispatch intent          | Durable recovery state available                         |
| Release safety         | No-charge evidence absent            | Dispatched reservation not released                      |
| Period rollover        | Attempt crosses month boundary       | Original accounting period preserved according to policy |
| Billing reconciliation | Compare equivalent provider cohorts  | Discrepancies identified and governed                    |
| Forecasting            | Historical workload replay           | Error evaluated against approved thresholds              |
| Quality economics      | Candidate versus baseline            | Required quality maintained                              |
| Financial performance  | Candidate execution policy           | Approved cost-per-outcome target met                     |
| Observability          | Inject known financial defect        | Alert and trace evidence identify affected cohort        |

These are proposed engineering acceptance criteria.

They are not official examination thresholds or evidence that the expanded implementation has already passed production verification.

## **51. CCDV-P examination insights, references and lesson summary**

### **51.1 Scenario reasoning — Cheap model, expensive outcome**

An organization reduces its cost per model invocation by switching every task to a smaller model.

The new model requires more correction attempts, and fewer tasks meet independent acceptance criteria.

The engineer should evaluate complete workflow expenditure and cost per accepted outcome.

The lowest per-invocation price is not sufficient evidence of economic efficiency.

### **51.2 Scenario reasoning — Concurrent workers exceed a tenant budget**

Several workers independently inspect the same remaining financial balance.

Each finds sufficient funds.

Their combined expenditure exceeds the approved limit.

The appropriate engineering mechanism is atomic reservation against shared authoritative financial accounts.

More frequent dashboard polling does not resolve the race condition.

### **51.3 Scenario reasoning — Provider timeout**

A model invocation times out after external dispatch.

The application has no complete usage response.

Immediately releasing the reservation would assume that no billable processing occurred.

The preferred approach is to classify the outcome as financially ambiguous, retain the commitment and reconcile using available evidence.

### **51.4 Scenario reasoning — Duplicate financial event**

A settlement event is delivered twice by a message broker.

The financial ledger must recognize the original attempt identity and avoid adding the same charge twice.

A genuinely new provider retry, however, requires a separate financial attempt identity.

### **51.5 Scenario reasoning — Cache-aware budget estimation**

An application expects a large cache-read discount.

The entry expires before execution, producing a more expensive cold request.

The financial controller should reserve against a valid conservative execution bound rather than the expected warm-path charge.

Lesson 6.3 develops the cache-specific economic details.

### **51.6 Scenario reasoning — Low request volume but rapidly increasing cost**

Request counts remain stable while the platform's expenditure doubles.

The engineer should inspect model attempts per task, input and output volume, cache usage, model selection and retry behavior.

Request counts alone cannot explain usage-intensity changes.

### **51.7 Scenario reasoning — Long-tail workload cost**

Most tasks cost very little, but a small number of exceptional agent executions consume substantial resources.

The engineer should analyze task-cost distributions and apply bounded workflow allowances.

The average task cost is useful for forecasting, but insufficient as an individual hard execution bound.

### **51.8 Scenario reasoning — Tenant budget exhausted**

An agent proposes using another tenant's account to complete an urgent task.

The runtime must deny unauthorized financial reassignment.

It can seek an authorized extension, defer work or apply a validated alternative.

### **51.9 Scenario reasoning — Provider analytics used for admission**

An application retrieves historical provider expenditure before each request.

Multiple concurrent invocations are not yet reflected in the report.

The system may admit excessive expenditure.

The preferred architecture combines real-time application reservations with later provider reconciliation.

### **51.10 Scenario reasoning — Budget exhaustion before verification**

A coding agent has produced changes but no longer has financial resources for mandatory verification.

The agent should report an incomplete engineering outcome and request an approved continuation when appropriate.

It must not treat the financial stopping condition as proof that the feature is complete.

### **51.11 High-value examination distinctions**

| Concept A           | Concept B                  | Important distinction                                           |
| ------------------- | -------------------------- | --------------------------------------------------------------- |
| Forecast            | Budget                     | Expected expenditure versus authorized expenditure              |
| Budget              | Reservation                | Total authority versus held execution capacity                  |
| Reservation         | Settlement                 | Potential liability versus recorded actual charge               |
| Logical task        | Billable attempt           | Business objective versus individual paid operation             |
| Execution success   | Accepted outcome           | Successful processing versus validated business result          |
| Soft budget         | Hard budget                | Notification versus admission enforcement                       |
| Rate limit          | Spending limit             | Throughput control versus financial control                     |
| Average cost        | Cost bound                 | Statistical expectation versus enforced maximum                 |
| Event replay        | Provider retry             | Repeated accounting delivery versus new external execution      |
| Cache-read estimate | Actual usage               | Predicted optimization versus observed charge                   |
| Tenant allocation   | Organizational expenditure | Nested controls versus aggregate financial total                |
| Runtime ledger      | Provider billing           | Immediate execution control versus authoritative reconciliation |

### **51.12 Official technical references**

| Reference                                                                                                                                | Engineering relevance                           |
| ---------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| [Claude API Pricing](https://platform.claude.com/docs/en/about-claude/pricing?utm_source=chatgpt.com)                                    | Model pricing and applicable billing categories |
| [Claude Token Counting](https://platform.claude.com/docs/en/build-with-claude/token-counting?utm_source=chatgpt.com)                     | Pre-dispatch input estimation                   |
| [Claude Rate Limits](https://platform.claude.com/docs/en/api/rate-limits?utm_source=chatgpt.com)                                         | Throughput and spending constraints             |
| [Claude Prompt Caching](https://platform.claude.com/docs/en/build-with-claude/prompt-caching?utm_source=chatgpt.com)                     | Cache creation and reuse accounting             |
| [Claude Usage and Cost Analytics API](https://platform.claude.com/docs/en/manage-claude/usage-cost-analytics-api?utm_source=chatgpt.com) | Historical usage and financial reporting        |
| [Claude Batch Processing](https://platform.claude.com/docs/en/build-with-claude/batch-processing?utm_source=chatgpt.com)                 | Asynchronous inference economics                |
| [Claude Workspaces](https://platform.claude.com/docs/en/manage-claude/workspaces?utm_source=chatgpt.com)                                 | Provider workspace governance                   |
| [PostgreSQL Transaction Isolation](https://www.postgresql.org/docs/current/transaction-iso.html?utm_source=chatgpt.com)                  | Durable financial transaction design            |
| [PostgreSQL Explicit Locking](https://www.postgresql.org/docs/current/explicit-locking.html?utm_source=chatgpt.com)                      | Concurrent reservation control                  |

Claude-specific pricing, token counting, rate-limit and analytics documentation was consulted for this revised lesson. The PostgreSQL resources are related further technical reading.

All numerical model rates used in the chapter remain fixed illustrative rates. This ensures that the worked examples remain consistent across Domain 6.

### **51.13 Important financial formulas**

| Formula                                                           | Purpose                            |
| ----------------------------------------------------------------- | ---------------------------------- |
| \\(C=\sum T_iP_i/10^6\\)                                          | Token-based model cost             |
| \\(C\_{\text{fleet}}=\sum N_kE[C_k]+C\_{\text{shared}}\\)         | Bottom-up fleet expenditure        |
| \\(C\_{\text{accepted}}=C\_{\text{total}}/N\_{\text{accepted}}\\) | Cost per accepted outcome          |
| \\(E[A]=\sum\_{i=0}^{K-1}p^i\\)                                   | Simplified expected retry attempts |
| \\(T=nB+gn(n-1)/2\\)                                              | Cumulative growing-context input   |
| \\(L=\lambda W\\)                                                 | Average work in progress           |
| \\(Available=B-S-R\\)                                             | Uncommitted financial balance      |
| \\(S+R+E\le B\\)                                                  | Atomic admission condition         |
| \\(Overrun=\max(0,Actual-Reserved)\\)                             | Reservation-bound failure          |
| \\(Variance=Actual-Forecast\\)                                    | Forecast discrepancy               |

### **51.14 Complete professional engineering mental model**

01

**Attribute**

Establish trusted organization, tenant and workflow identity.

02

**Model**

Estimate complete workload costs using actual usage categories.

03

**Forecast**

Analyze demand, execution intensity and adverse scenarios.

04

**Authorize**

Establish applicable financial limits and approved spending policy.

05

**Reserve**

Atomically hold sufficient conservative financial capacity.

06

**Execute**

Dispatch only authorized, bounded billable operations.

07

**Settle**

Record actual charges and release unused financial capacity.

08

**Reconcile**

Resolve uncertainty and compare against provider billing evidence.

09

**Optimize**

Improve cost per independently accepted outcome.

Financial governance is an execution lifecycle, not a retrospective dashboard.

### **51.15 Final professional developer decision rule**

When designing an enterprise AI execution system:

1. Establish the actual business outcome.
2. Determine the quality, security and latency requirements.
3. Model complete execution expenditure.
4. Estimate workload growth and uncertainty.
5. Allocate authorized financial resources.
6. Reserve funds before billable dispatch.
7. Bound reasoning, retries and delegation.
8. Settle actual usage without hiding overruns.
9. Preserve uncertain external liabilities.
10. Reconcile and optimize using measured evidence.

The objective is not to minimize the number of tokens at any cost.

It is to minimize the **total cost of producing acceptable business outcomes within independently enforced constraints**.

### **51.16 Implementation evidence and limitations**

This revised Lesson 6.1 contains eight thematic parts and 51 numbered sections, following the comprehensive teaching structure established by your earlier Domain 2 lessons and the revised Lesson 6.3.

The original introductory implementation had four locally passing tests. The expanded hierarchical ledger, SQL architecture, additional tests and project-specific integration contracts in this chapter are proposed instructional designs and have not been executed or production-verified in this response.

The forecasts, dashboard values, business workloads and incident examples are synthetic. No live provider charges were incurred.

No Markdown download has been created. The chapter is presented directly in the chat, with no mandatory quizzes.

# **Domain 6 — Revised comprehensive learning progress**

Cost and Latency Optimization at Scale

# **2 of 4**

Lessons revised to deep-dive standard

**6.1 — Fleet Cost Modeling, Forecasts and Tenant Budgets**

Comprehensive revision · 8 parts · 51 sections

**6.2 — Model Routing, Cascades and Batch Economics**

Introductory version delivered · Comprehensive revision available next

**6.3 — Prompt Cache Strategy and Cache Diagnostics**

Comprehensive revision previously delivered · 51 sections

**6.4 — TTFT, End-to-End Latency and Parallel Execution**

Latency engineering

**L06 — Cost and Latency Benchmark**

Integrated engineering lab

## **Next — Comprehensive revision of Lesson 6.2**

The revised chapter will cover model capability profiles, constrained routing, deterministic and learned routers, calibrated acceptance gates, multistage cascade economics, batch lifecycle management, selective retries, quality-aware optimization, production implementation and fleet-level diagnostics.

Restart Lesson 6.2 — Comprehensive Deep Dive
