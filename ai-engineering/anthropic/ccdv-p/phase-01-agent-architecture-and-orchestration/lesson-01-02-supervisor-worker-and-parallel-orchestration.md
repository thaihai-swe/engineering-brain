---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 1.2 — Supervisor–Worker and Parallel Orchestration**

CCDV-P

Domain 1 · Exam weight 17%

Lesson 6/54

**Core principle:** Multi-agent orchestration enables complex tasks to be decomposed into specialized, independently executed activities. However, the additional flexibility introduces coordination, context-management, security, reliability and resource-management responsibilities.

A professional Claude developer must understand not only how to launch multiple agents, but also how to coordinate them safely, efficiently and predictably.

In Lesson 1.1, we studied when to select workflows, agents and harnesses. In this lesson, we move into the actual design and implementation of supervisor–worker architectures.

## **1. Lesson objectives**

| Competency                     | Engineering outcome                                 |
| ------------------------------ | --------------------------------------------------- |
| Supervisor–worker architecture | Coordinate specialized execution units              |
| Task decomposition             | Divide complex objectives into meaningful subtasks  |
| Fan-out and fan-in             | Distribute work and aggregate results               |
| Parallel orchestration         | Execute independent activities concurrently         |
| Dependency management          | Preserve required execution ordering                |
| Worker contracts               | Establish typed inputs and outputs                  |
| Shared execution budgets       | Control aggregate resource consumption              |
| Failure isolation              | Contain and recover from individual worker failures |
| Result aggregation             | Reconcile findings and validate evidence            |
| Multi-agent verification       | Evaluate execution trajectories and final outcomes  |

We will use two enterprise scenarios throughout the lesson:

- **Banking dispute investigation:** multiple specialized investigations supporting a financial recommendation.
- **Software engineering:** multiple coding agents implementing and verifying independent development tasks.

## **2. Why supervisor–worker orchestration?**

Consider a complex banking investigation:

> Investigate a customer's duplicate transaction, determine the applicable refund policy, examine previous disputes, identify potential fraud indicators, and prepare an evidence-supported recommendation.

A single agent could attempt to perform the entire investigation.

However, the task involves several distinct areas of expertise.

| Investigation             | Required capability                                  |
| ------------------------- | ---------------------------------------------------- |
| Transaction investigation | Inspect authorized transaction records               |
| Policy analysis           | Retrieve and interpret applicable policies           |
| Customer-history analysis | Examine relevant previous cases                      |
| Risk assessment           | Identify inconsistencies and escalation requirements |
| Recommendation synthesis  | Combine findings into a coherent business outcome    |

These investigations may have different context requirements, tool permissions and evaluation criteria.

A supervisor–worker architecture allows the system to distribute those responsibilities.

Supervisor–worker architecture separates task coordination from specialized execution. Independent authorization applies to every worker.

The important question is whether specialized workers provide meaningful value beyond what a single agent or conventional parallel functions can achieve.

## **3. Understanding supervisor, worker and orchestrator responsibilities**

| Component      | Responsibility                                                   |
| -------------- | ---------------------------------------------------------------- |
| Supervisor     | Determine what work is required and coordinate progress          |
| Worker         | Perform a bounded, delegated task                                |
| Orchestrator   | Schedule work, enforce dependencies and manage execution         |
| Policy gateway | Independently enforce permitted capabilities                     |
| Aggregator     | Combine and validate worker outputs                              |
| Runtime        | Maintain lifecycle, budgets, cancellation and execution evidence |

A supervisor can be implemented using an LLM, deterministic application logic, or a combination of both.

A worker does not necessarily need to be an agent.

It could be an asynchronous Python function, a retrieval pipeline, a single model invocation, a specialized agent, or an existing business service.

**Supervisor–worker architecture is a coordination pattern. Multi-agent orchestration is one possible implementation of that pattern.**

## **4. Fixed parallelization versus dynamic orchestration**

Anthropic distinguishes ordinary parallelization from orchestrator–worker execution primarily by how subtasks are determined.

In parallelization, the application can establish the subtasks in advance. In orchestrator–worker execution, the coordinator can identify the required subtasks dynamically based on the input and discovered evidence.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



### **Option A — Fixed parallelization**

\#chatgpt-mermaid-\_r_34b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_34b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_34b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_34b\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_34b\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_34b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_34b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_34b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_34b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_34b\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34b\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_34b\_ p{margin:0;}#chatgpt-mermaid-\_r_34b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_34b\_ .label text,#chatgpt-mermaid-\_r_34b\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .node rect,#chatgpt-mermaid-\_r_34b\_ .node circle,#chatgpt-mermaid-\_r_34b\_ .node ellipse,#chatgpt-mermaid-\_r_34b\_ .node polygon,#chatgpt-mermaid-\_r_34b\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .rough-node .label text,#chatgpt-mermaid-\_r_34b\_ .node .label text,#chatgpt-mermaid-\_r_34b\_ .image-shape .label,#chatgpt-mermaid-\_r_34b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_34b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .rough-node .label,#chatgpt-mermaid-\_r_34b\_ .node .label,#chatgpt-mermaid-\_r_34b\_ .image-shape .label,#chatgpt-mermaid-\_r_34b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_34b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_34b\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34b\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34b\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_34b\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_34b\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34b\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_34b\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_34b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_34b\_ .icon-shape,#chatgpt-mermaid-\_r_34b\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_34b\_ .icon-shape p,#chatgpt-mermaid-\_r_34b\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_34b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_34b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_34b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_34b\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_34b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_34b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_34b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_34b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_34b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_34b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_34b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_34b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_34b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .node rect,#chatgpt-mermaid-\_r_34b\_ .node circle,#chatgpt-mermaid-\_r_34b\_ .node ellipse,#chatgpt-mermaid-\_r_34b\_ .node polygon,#chatgpt-mermaid-\_r_34b\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_34b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_34b\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_34b\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_34b\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking inquiryPredefined coordinatorRetrieve policyRetrieve refundRetrieve historyCombine resultsGenerate recommendation

The three tasks are already known.

Ordinary asynchronous functions may be sufficient.

### **Option B — Dynamic supervisor–worker execution**

\#chatgpt-mermaid-\_r_34c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_34c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_34c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_34c\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_34c\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_34c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_34c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_34c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_34c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_34c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34c\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_34c\_ p{margin:0;}#chatgpt-mermaid-\_r_34c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_34c\_ .label text,#chatgpt-mermaid-\_r_34c\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .node rect,#chatgpt-mermaid-\_r_34c\_ .node circle,#chatgpt-mermaid-\_r_34c\_ .node ellipse,#chatgpt-mermaid-\_r_34c\_ .node polygon,#chatgpt-mermaid-\_r_34c\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .rough-node .label text,#chatgpt-mermaid-\_r_34c\_ .node .label text,#chatgpt-mermaid-\_r_34c\_ .image-shape .label,#chatgpt-mermaid-\_r_34c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_34c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .rough-node .label,#chatgpt-mermaid-\_r_34c\_ .node .label,#chatgpt-mermaid-\_r_34c\_ .image-shape .label,#chatgpt-mermaid-\_r_34c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_34c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_34c\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34c\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34c\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_34c\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_34c\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34c\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_34c\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_34c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_34c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_34c\_ .icon-shape,#chatgpt-mermaid-\_r_34c\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_34c\_ .icon-shape p,#chatgpt-mermaid-\_r_34c\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_34c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_34c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_34c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_34c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_34c\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_34c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_34c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_34c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_34c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_34c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_34c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_34c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_34c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_34c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_34c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .node rect,#chatgpt-mermaid-\_r_34c\_ .node circle,#chatgpt-mermaid-\_r_34c\_ .node ellipse,#chatgpt-mermaid-\_r_34c\_ .node polygon,#chatgpt-mermaid-\_r_34c\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_34c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_34c\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_34c\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_34c\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_34c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Complex disputeSupervisor analyzesobjectiveGenerate initial investigationplanTransaction workerPolicy workerInspect findingsAdditional evidencerequired?Delegate anotherinvestigationHistory or specialist workerValidate and synthesizeYesNo

The investigation plan can change as evidence becomes available.

For example, the transaction worker may discover that the duplicate charge occurred across two different payment channels. The supervisor can then request a specialist investigation that was not part of the initial plan.

### **Comparative engineering characteristics**

| Dimension               | Fixed parallelization          | Dynamic supervisor–worker             |
| ----------------------- | ------------------------------ | ------------------------------------- |
| Task selection          | Application-defined            | Model-assisted or adaptive            |
| Execution paths         | Relatively predictable         | Dynamic                               |
| Context requirements    | Usually known                  | Can evolve during execution           |
| Coordination cost       | Lower                          | Higher                                |
| Verification complexity | Lower                          | Higher                                |
| Flexibility             | Limited to defined tasks       | Can investigate unfamiliar situations |
| Suitable workloads      | Known information requirements | Complex or open-ended investigations  |

**Do not use an LLM supervisor merely to decide that three predetermined functions should run concurrently.**

A deterministic coordinator can perform that responsibility with less complexity.

## **5. Fundamental orchestration patterns**

There are several ways to coordinate workers.

**Pattern A — Sequential pipeline**

Use when the execution order is mandatory. For example, establish the transaction identity before examining its settlement record.

**Pattern B — Fan-out / fan-in**

Distribute independent tasks, wait for the necessary results, and aggregate them.

**Pattern C — Dependency graph (DAG)**

Use when some operations are independent but others depend on earlier results.

**Pattern D — Dynamic supervisor**

Use when the required investigations cannot be completely established before execution.

| Pattern            | Main advantage               | Principal limitation                  |
| ------------------ | ---------------------------- | ------------------------------------- |
| Sequential         | Predictable dependencies     | Higher cumulative latency             |
| Fan-out/fan-in     | Parallel throughput          | Stragglers and aggregation complexity |
| DAG                | Dependency-aware concurrency | Graph-management overhead             |
| Dynamic supervisor | Adaptive investigation       | Less predictable execution and cost   |

A production application may combine all four patterns at different stages.

## **6. Task decomposition — the most important supervisory responsibility**

A poorly decomposed objective produces poor worker results even when every worker is individually capable.

Consider this delegation:

```
Worker A: Investigate the customer complaint.
Worker B: Investigate the customer complaint.
Worker C: Investigate the customer complaint.
```

All workers receive the same broad objective.

They may duplicate tool calls, produce redundant findings and overlook important information.

A better decomposition specifies distinct responsibilities.

| Worker             | Objective                                     | Expected output                                   |
| ------------------ | --------------------------------------------- | ------------------------------------------------- |
| Transaction worker | Establish authoritative transaction facts     | Transaction IDs, amounts and settlement status    |
| Policy worker      | Identify applicable refund rules              | Policy identifiers, versions and relevant clauses |
| History worker     | Retrieve relevant authorized case history     | Previous disputes and recorded outcomes           |
| Risk worker        | Identify inconsistencies requiring escalation | Structured findings and unresolved risks          |
| Supervisor         | Combine and verify the evidence               | Recommendation or review disposition              |

### **Decomposition principles**

Tasks should be sufficiently independent to avoid unnecessary coordination, sufficiently specific to prevent overlap, and sufficiently complete to contribute useful evidence.

Each delegated task should establish its objective, scope, permitted capabilities, input data, dependencies, completion conditions and resource limits.

### **Over-decomposition versus under-decomposition**

| Failure                 | Example                                         | Consequence                                |
| ----------------------- | ----------------------------------------------- | ------------------------------------------ |
| Over-decomposition      | Create an agent for every simple lookup         | Excessive model and coordination overhead  |
| Under-decomposition     | Assign the entire investigation to every worker | Duplicated work                            |
| Incorrect decomposition | Separate tightly coupled operations             | Communication and synchronization overhead |
| Missing task            | Omit policy investigation                       | Incomplete evidence                        |
| Excessive scope         | Give every worker all customer records          | Unnecessary privacy exposure               |

The appropriate decomposition is driven by the structure of the problem—not by an arbitrary desired number of agents.

## **7. Designing typed worker contracts**

A production supervisor should not communicate with its workers exclusively through unrestricted natural-language messages.

Natural-language objectives are useful for reasoning, but the runtime also needs structured execution contracts.

### **Worker input contract**

```
from dataclasses import dataclass@dataclass(frozen=True)class WorkerTask:    task_id: str    parent_run_id: str    worker_type: str    objective: str    resource_ids: tuple[str, ...]    allowed_capabilities: frozenset[str]    required: bool    max_tool_calls: int    deadline_seconds: float
```

### **Example delegated task**

```
{
  "task_id": "task-policy-001",
  "parent_run_id": "run-001",
  "worker_type": "policy",
  "objective": "Identify applicable refund policy",
  "resource_ids": ["refund-policy-v7"],
  "allowed_capabilities": ["search_policy"],
  "required": true,
  "max_tool_calls": 3,
  "deadline_seconds": 10
}
```

The supervisor proposes a task. The runtime validates the task type, scope, capabilities and allocated budget before execution.

The supervisor must not be able to grant itself or its workers additional permissions by constructing this object.

### **Worker output contract**

```
from typing import Literal@dataclass(frozen=True)class Evidence:    source_id: str    source_version: str    finding: str@dataclass(frozen=True)class WorkerResult:    task_id: str    status: Literal[        "completed",        "failed",        "incomplete",        "requires_review"    ]    evidence: tuple[Evidence, ...]    unresolved_questions: tuple[str, ...]    tool_calls: int
```

### **Why structured results matter**

| Field                  | Engineering purpose                           |
| ---------------------- | --------------------------------------------- |
| `task_id`              | Correlate the result with its delegation      |
| `status`               | Distinguish completed and incomplete work     |
| `evidence`             | Preserve authoritative supporting information |
| `source_version`       | Establish provenance and freshness            |
| `unresolved_questions` | Communicate missing evidence                  |
| `tool_calls`           | Support execution accounting                  |

In a real system, authoritative usage and execution counts should come from runtime instrumentation rather than model-generated claims.

Structured contracts improve interoperability, observability and testing. They do not automatically establish the truthfulness of a worker's findings.

## **8. Supervisor execution lifecycle**

The supervisor is responsible for coordinating the overall objective.

A professional runtime should explicitly separate planning, plan validation, scheduling, execution and aggregation.

\#chatgpt-mermaid-\_r_353\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_353\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_353\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_353\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_353\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_353\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_353\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_353\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_353\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_353\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_353\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_353\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_353\_ p{margin:0;}#chatgpt-mermaid-\_r_353\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_353\_ .label text,#chatgpt-mermaid-\_r_353\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .node rect,#chatgpt-mermaid-\_r_353\_ .node circle,#chatgpt-mermaid-\_r_353\_ .node ellipse,#chatgpt-mermaid-\_r_353\_ .node polygon,#chatgpt-mermaid-\_r_353\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .rough-node .label text,#chatgpt-mermaid-\_r_353\_ .node .label text,#chatgpt-mermaid-\_r_353\_ .image-shape .label,#chatgpt-mermaid-\_r_353\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_353\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .rough-node .label,#chatgpt-mermaid-\_r_353\_ .node .label,#chatgpt-mermaid-\_r_353\_ .image-shape .label,#chatgpt-mermaid-\_r_353\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_353\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_353\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_353\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_353\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_353\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_353\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_353\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_353\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_353\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_353\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_353\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_353\_ .icon-shape,#chatgpt-mermaid-\_r_353\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_353\_ .icon-shape p,#chatgpt-mermaid-\_r_353\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_353\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_353\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_353\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_353\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_353\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_353\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_353\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_353\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_353\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_353\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_353\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_353\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_353\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_353\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_353\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_353\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_353\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .node rect,#chatgpt-mermaid-\_r_353\_ .node circle,#chatgpt-mermaid-\_r_353\_ .node ellipse,#chatgpt-mermaid-\_r_353\_ .node polygon,#chatgpt-mermaid-\_r_353\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_353\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_353\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_353\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_353\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_353\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive objectiveSupervisor proposes planValidate planValid and authorized?Reject or bounded replanReserve execution budgetsSchedule eligible workersExecute within scopedpermissionsCollect worker resultsValidate results and evidenceRequired evidencesufficient?Generate synthesisReplanning budget remains?Escalate or terminateIndependent finalacceptanceNoYesYesNoYesNo

### **Plan validation**

Before starting any worker, the application should verify:

| Validation                | Example                                      |
| ------------------------- | -------------------------------------------- |
| Registered worker type    | Reject unknown specialist agents             |
| Unique task identity      | Reject duplicate task IDs                    |
| Authorized resource scope | Reject unrelated customer records            |
| Capability restrictions   | Reject financial execution capabilities      |
| Dependency validity       | Reject missing prerequisites or cycles       |
| Worker-count budget       | Prevent unlimited delegation                 |
| Global resource budget    | Prevent excessive token and tool consumption |
| Completion requirements   | Identify mandatory evidence                  |

The plan validator is an independent engineering control.

Even if Claude generates a highly plausible investigation plan, that plan must not bypass the runtime's constraints.

## **9. Parallel orchestration — fan-out and fan-in**

Fan-out is the process of distributing work to several execution units.

Fan-in is the process of collecting and combining their results.

Consider three independent banking investigations:

| Worker             | Illustrative duration |
| ------------------ | --------------------- |
| Transaction worker | 3 seconds             |
| Policy worker      | 2 seconds             |
| History worker     | 4 seconds             |

**Sequential execution**

**Worker-stage latency: 9 seconds**

**Parallel execution**

**Worker-stage latency: 4 seconds**

Idealized durations excluding supervisor planning, scheduling, validation and synthesis.

For independent operations with sufficient concurrency capacity:

\\[ T\_{\text{sequential}}=\sum\_{i=1}^{n}T_i \\]

\\[ T\_{\text{parallel}}=\max(T_1,\ldots,T_n) \\]

The complete orchestration latency also includes planning, worker startup, coordination and synthesis.

\\[ T\_{\text{total}} = T\_{\text{plan}}+ T\_{\text{workers}}+ T\_{\text{synthesis}}+ T\_{\text{overhead}} \\]

Parallelism reduces elapsed execution time where tasks can overlap. It does not necessarily reduce token consumption or monetary cost.

## **10. Interactive orchestration latency simulator**

Transaction worker

**3.0 s**

Policy worker

**2.0 s**

History worker

**4.0 s**

Supervisor planning

**1.0 s**

Final synthesis

**1.5 s**

Dependency structure

All workers independent

History depends on transaction

History depends on transaction and policy

Sequential orchestration

**11.5 s**

Dependency-aware parallel orchestration

**6.5 s**

Time saved

# **5.0 s**

Latency reduction

# **43.5%**

Reset assumptionsIllustrative mathematical model with sufficient concurrency capacity, no failures and no additional scheduling overhead.

Notice how introducing dependencies reduces the potential speed improvement.

A professional developer optimizes the **critical path**, not simply the number of workers running simultaneously.

## **11. Dependency-aware orchestration and the critical path**

Consider the following banking investigation:

The policy worker can run concurrently with the transaction worker.

However, the history worker depends on the transaction result.

The overall execution cannot complete before the longest dependent sequence finishes.

### **DAG scheduling**

A directed acyclic graph represents task dependencies.

```
tasks = {    "identify": {        "depends_on": []    },    "transaction": {        "depends_on": ["identify"]    },    "policy": {        "depends_on": ["identify"]    },    "history": {        "depends_on": ["transaction"]    },    "synthesis": {        "depends_on": [            "policy",            "history"        ]    }}
```

An orchestrator schedules a task only after its required prerequisites complete successfully.

### **Required graph invariants**

| Invariant                     | Purpose                                             |
| ----------------------------- | --------------------------------------------------- |
| No cycles                     | Prevent impossible scheduling dependencies          |
| Known task references         | Prevent missing prerequisites                       |
| Unique task identity          | Prevent duplicate scheduling                        |
| Explicit dependency semantics | Define whether failed prerequisites block execution |
| Bounded graph size            | Prevent excessive task creation                     |
| Valid terminal condition      | Establish when orchestration is complete            |

For small workflows, ordinary Python coordination is sufficient.

For complex, long-running, persistent graphs, a dedicated workflow engine may be justified.

Do not introduce a heavyweight distributed orchestrator merely to execute three independent asynchronous functions.

## **12. Global versus worker-level execution budgets**

A multi-agent architecture introduces an important engineering problem: individually bounded workers can still collectively exceed the application's resource budget.

Suppose the supervisor creates five workers and gives each a tool-call limit of ten.

The aggregate potential consumption is 50 tool calls, even though every worker is locally compliant.

### **Hierarchical budget model**

### **Budget categories**

| Budget             | Global responsibility                              |
| ------------------ | -------------------------------------------------- |
| Worker count       | Maximum number of delegated executions             |
| Concurrent workers | Maximum active workers                             |
| Delegation depth   | Prevent unbounded recursive delegation             |
| Model turns        | Limit aggregate inference requests                 |
| Tool calls         | Limit aggregate external operations                |
| Tokens             | Limit aggregate context and generation consumption |
| Monetary cost      | Limit aggregate spending                           |
| Deadline           | Bound overall elapsed time                         |
| Replanning         | Bound repeated decomposition                       |

### **Atomic budget reservation**

```
import asyncioclass SharedToolBudget:    def __init__(self, total: int):        if type(total) is not int or total < 0:            raise ValueError("Invalid budget")        self.remaining = total        self.lock = asyncio.Lock()    async def reserve(self, amount: int = 1):        if type(amount) is not int or amount < 1:            raise ValueError("Invalid reservation")        async with self.lock:            if amount > self.remaining:                return False            self.remaining -= amount            return True
```

Workers must reserve capacity before invoking the corresponding operation.

The runtime should define whether unused reservations can be returned and how ambiguous or failed operations are accounted for.

This implementation coordinates coroutines within one process. A distributed fleet requires an appropriate shared authoritative budget mechanism.

A worker cannot increase the global budget simply by generating a new execution request.

## **13. Interactive aggregate budget simulator**

Global tool-call budget

**20**

Number of workers

**3**

Tool-call allocation per worker

**5**

Supervisor and recovery reserve

**5**

Total proposed allocation

## **20 / 20**

## **PLAN WITHIN BUDGET**

0 calls remain unallocated.

Illustrates admission-time budget allocation. Actual execution also requires atomic consumption tracking and runtime enforcement.

This is the difference between merely configuring worker limits and enforcing a complete orchestration budget.

## **14. Context isolation between supervisor and workers**

One of the main advantages of specialized agents is that they can work with separate contexts.

Without isolation, a supervisor may accumulate every retrieved document, tool result, intermediate investigation and worker message.

The context window becomes increasingly large, noisy and expensive.

### **Poor context architecture**

\#chatgpt-mermaid-\_r_374\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_374\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_374\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_374\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_374\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_374\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_374\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_374\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_374\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_374\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_374\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_374\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_374\_ p{margin:0;}#chatgpt-mermaid-\_r_374\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_374\_ .label text,#chatgpt-mermaid-\_r_374\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .node rect,#chatgpt-mermaid-\_r_374\_ .node circle,#chatgpt-mermaid-\_r_374\_ .node ellipse,#chatgpt-mermaid-\_r_374\_ .node polygon,#chatgpt-mermaid-\_r_374\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .rough-node .label text,#chatgpt-mermaid-\_r_374\_ .node .label text,#chatgpt-mermaid-\_r_374\_ .image-shape .label,#chatgpt-mermaid-\_r_374\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_374\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .rough-node .label,#chatgpt-mermaid-\_r_374\_ .node .label,#chatgpt-mermaid-\_r_374\_ .image-shape .label,#chatgpt-mermaid-\_r_374\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_374\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_374\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_374\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_374\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_374\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_374\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_374\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_374\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_374\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_374\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_374\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_374\_ .icon-shape,#chatgpt-mermaid-\_r_374\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_374\_ .icon-shape p,#chatgpt-mermaid-\_r_374\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_374\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_374\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_374\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_374\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_374\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_374\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_374\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_374\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_374\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_374\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_374\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_374\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_374\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_374\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_374\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_374\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_374\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .node rect,#chatgpt-mermaid-\_r_374\_ .node circle,#chatgpt-mermaid-\_r_374\_ .node ellipse,#chatgpt-mermaid-\_r_374\_ .node polygon,#chatgpt-mermaid-\_r_374\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_374\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_374\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_374\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_374\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_374\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Full conversation historySupervisorWorker AWorker BWorker CFull raw tool results

Every worker receives unnecessary information, and the supervisor receives all intermediate material.

### **Improved context architecture**

\#chatgpt-mermaid-\_r_375\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_375\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_375\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_375\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_375\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_375\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_375\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_375\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_375\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_375\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_375\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_375\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_375\_ p{margin:0;}#chatgpt-mermaid-\_r_375\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_375\_ .label text,#chatgpt-mermaid-\_r_375\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .node rect,#chatgpt-mermaid-\_r_375\_ .node circle,#chatgpt-mermaid-\_r_375\_ .node ellipse,#chatgpt-mermaid-\_r_375\_ .node polygon,#chatgpt-mermaid-\_r_375\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .rough-node .label text,#chatgpt-mermaid-\_r_375\_ .node .label text,#chatgpt-mermaid-\_r_375\_ .image-shape .label,#chatgpt-mermaid-\_r_375\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_375\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .rough-node .label,#chatgpt-mermaid-\_r_375\_ .node .label,#chatgpt-mermaid-\_r_375\_ .image-shape .label,#chatgpt-mermaid-\_r_375\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_375\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_375\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_375\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_375\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_375\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_375\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_375\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_375\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_375\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_375\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_375\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_375\_ .icon-shape,#chatgpt-mermaid-\_r_375\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_375\_ .icon-shape p,#chatgpt-mermaid-\_r_375\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_375\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_375\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_375\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_375\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_375\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_375\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_375\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_375\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_375\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_375\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_375\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_375\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_375\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_375\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_375\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_375\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_375\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .node rect,#chatgpt-mermaid-\_r_375\_ .node circle,#chatgpt-mermaid-\_r_375\_ .node ellipse,#chatgpt-mermaid-\_r_375\_ .node polygon,#chatgpt-mermaid-\_r_375\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_375\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_375\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_375\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_375\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_375\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Global task and authorizedcontextSupervisorTransaction-specific contextPolicy-specific contextHistory-specific contextTransaction workerPolicy workerHistory workerTyped findings andreferencesSupervisor synthesis

| Worker      | Necessary context                           | Unnecessary context                       |
| ----------- | ------------------------------------------- | ----------------------------------------- |
| Policy      | Relevant policy versions and task objective | Entire customer transaction history       |
| Transaction | Authorized transaction references           | Unrelated internal policy documents       |
| History     | Permitted previous case records             | Other customers' records                  |
| Risk        | Relevant findings and risk criteria         | Unrestricted access to all source systems |
| Supervisor  | Validated findings and unresolved questions | Every raw intermediate tool result        |

Anthropic's published research-agent design uses separate subagent contexts for parallel information gathering and returns condensed findings to a coordinating agent. This can help preserve the supervisor's context capacity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic+1



Context isolation is not equivalent to security isolation. Separate context windows do not automatically restrict filesystem, network or enterprise-resource access.

We will develop this distinction further in Lesson 1.3.

## **15. Worker communication and artifact handoffs**

There are several possible ways for workers to exchange results.

| Mechanism                | Suitable use                           |
| ------------------------ | -------------------------------------- |
| Direct structured result | Small findings                         |
| Artifact reference       | Large documents or generated files     |
| Event stream             | Progress and operational telemetry     |
| Durable result store     | Resumable or long-running execution    |
| Worker-to-worker message | Controlled collaborative investigation |

### **Structured artifact handoff**

```
{
  "task_id": "task-policy-001",
  "status": "completed",
  "findings": [
    {
      "claim": "Refund eligibility period is 30 days",
      "source_id": "refund-policy",
      "source_version": "v7"
    }
  ],
  "artifact": {
    "id": "artifact-policy-001",
    "content_type": "application/json"
  },
  "unresolved_questions": []
}
```

Rather than passing every raw retrieved document to the supervisor, the worker returns essential findings and an authorized reference to supporting evidence.

The supervisor or a validator can retrieve the underlying evidence when necessary.

This approach requires independently enforced artifact access, provenance validation and suitable retention policies.

### **Centralized versus decentralized communication**

| Architecture           | Characteristics                                       |
| ---------------------- | ----------------------------------------------------- |
| Centralized supervisor | Workers communicate primarily through the supervisor  |
| Peer communication     | Workers communicate directly where authorized         |
| Shared artifact store  | Workers publish and consume versioned results         |
| Event-driven           | Workers react to defined lifecycle or business events |

For many enterprise applications, a centralized supervisor with typed artifact handoffs provides a simpler starting point.

Peer communication may help tightly collaborative work, but it also increases communication paths, trust boundaries and debugging complexity.

## **16. Failure isolation and partial completion**

Suppose the supervisor launches three workers.

The transaction and policy investigations succeed, but the history service becomes unavailable.

Should the complete run fail?

The answer depends on the business task contract.

**Transaction worker**

Authoritative refund record retrieved

**Policy worker**

Applicable refund policy retrieved

**History worker**

Dependency unavailable

For a routine status inquiry, case history may be optional.

For a complex dispute requiring previous case evidence, history may be mandatory.

### **Failure-handling policies**

| Policy              | Behavior                                                 | Suitable use                           |
| ------------------- | -------------------------------------------------------- | -------------------------------------- |
| All-required        | Reject completion if any mandatory worker fails          | Evidence-critical investigation        |
| Best-effort         | Preserve available results and disclose gaps             | Low-risk informational work            |
| Fail-fast           | Cancel remaining work when completion becomes impossible | Strict task groups                     |
| Bounded retry       | Retry a selected recoverable worker failure              | Transient dependency issues            |
| Specialist fallback | Route failed work to an approved alternative             | Capability-specific recovery           |
| Human escalation    | Transfer unresolved consequential work                   | High-risk or incomplete investigations |

### **Important distinction**

A worker failure does not always mean the runtime should retry the entire orchestration.

Restarting successful workers unnecessarily increases cost and may repeat external side effects.

Recovery should occur at the smallest safe execution boundary, using stable task and operation identities.

## **17. Result aggregation and conflicting findings**

Fan-in is not simply concatenating worker responses.

Suppose two workers return conflicting results.

```
{
  "worker": "transaction",
  "finding": "Refund is PENDING",
  "source": "financial-ledger"
}
```

```
{
  "worker": "history",
  "finding": "Refund is COMPLETED",
  "source": "previous-case-summary"
}
```

The supervisor should not arbitrarily select one result, average the answers, or assume the majority is correct.

### **Evidence-aware aggregation**

\#chatgpt-mermaid-\_r_380\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_380\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_380\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_380\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_380\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_380\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_380\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_380\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_380\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_380\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_380\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_380\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_380\_ p{margin:0;}#chatgpt-mermaid-\_r_380\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_380\_ .label text,#chatgpt-mermaid-\_r_380\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .node rect,#chatgpt-mermaid-\_r_380\_ .node circle,#chatgpt-mermaid-\_r_380\_ .node ellipse,#chatgpt-mermaid-\_r_380\_ .node polygon,#chatgpt-mermaid-\_r_380\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .rough-node .label text,#chatgpt-mermaid-\_r_380\_ .node .label text,#chatgpt-mermaid-\_r_380\_ .image-shape .label,#chatgpt-mermaid-\_r_380\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_380\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .rough-node .label,#chatgpt-mermaid-\_r_380\_ .node .label,#chatgpt-mermaid-\_r_380\_ .image-shape .label,#chatgpt-mermaid-\_r_380\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_380\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_380\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_380\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_380\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_380\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_380\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_380\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_380\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_380\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_380\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_380\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_380\_ .icon-shape,#chatgpt-mermaid-\_r_380\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_380\_ .icon-shape p,#chatgpt-mermaid-\_r_380\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_380\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_380\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_380\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_380\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_380\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_380\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_380\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_380\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_380\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_380\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_380\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_380\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_380\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_380\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_380\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_380\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_380\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .node rect,#chatgpt-mermaid-\_r_380\_ .node circle,#chatgpt-mermaid-\_r_380\_ .node ellipse,#chatgpt-mermaid-\_r_380\_ .node polygon,#chatgpt-mermaid-\_r_380\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_380\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_380\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_380\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_380\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_380\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Collect worker resultsValidate result schemasVerify task correlationValidate sources andauthorizationCheck freshness andcompletenessConflicting evidence?Consult authoritative sourceor escalateCombine supported findingsMandatory evidencecomplete?Generate synthesisRequires reviewYesNoYesNo

In this example, current transaction status should come from the authoritative financial system rather than a potentially stale case summary.

### **Aggregation strategies**

| Strategy                   | Suitable use                                                         |
| -------------------------- | -------------------------------------------------------------------- |
| Deterministic merge        | Nonoverlapping structured fields                                     |
| Source-priority resolution | Authoritative evidence versus secondary records                      |
| Deduplication              | Repeated findings from several workers                               |
| Voting                     | Suitable independent judgments without a single authoritative answer |
| Model synthesis            | Complex narrative evidence                                           |
| Qualified human review     | Unresolved consequential conflicts                                   |

Multiple agents agreeing does not prove correctness.

They may share the same incorrect source, misleading prompt or model limitation.

**Consensus is not a substitute for authoritative evidence.**

## **18. Practical implementation — bounded parallel worker orchestration**

We will now implement a compact supervisor–worker execution primitive using Python 3.11+.

This practical example focuses on deterministic coordination. It deliberately separates worker execution from the actual Claude reasoning implementation.

The same orchestration mechanism can dispatch asynchronous functions or separately implemented agent workers.

### **Step 1 — Define worker contracts**

```
import asynciofrom dataclasses import dataclass@dataclass(frozen=True)class Task:    name: str    required: bool = True@dataclass(frozen=True)class Result:    name: str    status: str    evidence: str | None = None
```

### **Step 2 — Implement the orchestration runtime**

```
async def run(    tasks,    worker,    allowed,    max_tasks=3,    concurrency=2,    seconds=1):    if (        len(tasks) > max_tasks        or len({t.name for t in tasks}) != len(tasks)        or any(t.name not in allowed for t in tasks)    ):        raise ValueError("invalid plan")    if concurrency < 1 or seconds <= 0:        raise ValueError("invalid budget")    gate = asyncio.Semaphore(concurrency)    async def one(task):        async with gate:            try:                result = await worker(task)                if (                    result.name != task.name                    or result.status != "ok"                    or not result.evidence                ):                    return Result(                        task.name,                        "invalid"
```

### **Step 3 — Define synthetic banking workers**

```
async def banking_worker(task):    evidence = {        "policy": "Refund period: 30 days",        "refund": "Refund status: PENDING",        "history": "Prior dispute exists"    }    await asyncio.sleep(0.001)    return Result(        name=task.name,        status="ok",        evidence=evidence[task.name]    )
```

### **Step 4 — Execute a predefined delegation plan**

```
async def main():    tasks = [        Task("policy"),        Task("refund"),        Task("history", required=False)    ]    disposition, results = await run(        tasks=tasks,        worker=banking_worker,        allowed={"policy", "refund", "history"}    )    print(disposition)    for result in results:        print(result)asyncio.run(main())
```

Illustrative expected output:

```
ready_for_validation

Result(name='policy', status='ok',
       evidence='Refund period: 30 days')

Result(name='refund', status='ok',
       evidence='Refund status: PENDING')

Result(name='history', status='ok',
       evidence='Prior dispute exists')
```

### **What this implementation establishes**

| Capability                 | Implementation                                        |
| -------------------------- | ----------------------------------------------------- |
| Plan admission             | Registered names, unique tasks and maximum task count |
| Parallel execution         | `asyncio.TaskGroup`                                   |
| Concurrency control        | Shared semaphore                                      |
| Cooperative timeout        | `asyncio.timeout()`                                   |
| Failure representation     | Explicit unavailable or invalid results               |
| Required evidence handling | Review if mandatory worker fails                      |
| Result correlation         | Compare returned worker identity                      |
| Final acceptance boundary  | `ready_for_validation`, not business success          |

The code does not call Claude, implement dynamic model-driven planning, enforce real customer authorization or establish semantic evidence correctness.

It supplies a reusable starting point for the orchestration layer.

## **19. Executed practical verification**

I executed eight local scenarios against this compact orchestration implementation.

Executed scenarios

# **8**

Passed

# **8**

Observed peak concurrency

# **2**

Successful fan-out preserves result ordering and concurrency limit

Optional worker failure permits further validation

Required worker failure routes to review

Mismatched worker result identity routes to review

Unregistered task rejected

Duplicate task rejected

Excessive task count rejected

Timeout cancels synthetic work and executes cleanup

Actual local Python assertion results using synthetic workers. No Claude inference, real banking operations or distributed scheduling was executed.

### **Representative test — Required worker failure**

```
async def failing_worker(task):    if task.name == "refund":        raise OSError("Synthetic failure")    return Result(        task.name,        "ok",        "Synthetic evidence"    )async def test_required_failure():    disposition, results = await run(        tasks=[            Task("policy"),            Task("refund"),            Task("history", required=False)        ],        worker=failing_worker,        allowed={"policy", "refund", "history"}    )    assert disposition == "review"
```

### **Representative test — Concurrent execution**

```
async def test_concurrency():    active = 0    peak = 0    async def worker(task):        nonlocal active, peak        active += 1        peak = max(peak, active)        try:            await asyncio.sleep(0.001)            return Result(                task.name,                "ok",                "fixture"            )        finally:            active -= 1    disposition, results = await run(        tasks=[            Task("policy"),            Task("refund"),            Task("history", required=False)        ],        worker=worker,        allowed={"policy", "refund", "history"}    )    assert disposition == "ready_for_validation"    assert peak == 2
```

### **Actual observed output**

```
8 scenarios passed; observed peak concurrency 2
```

### **Remaining implementation limitations**

| Limitation                                  | Required improvement                                     |
| ------------------------------------------- | -------------------------------------------------------- |
| Task name acts as identity                  | Introduce distinct task and attempt identifiers          |
| Planner is externally supplied              | Implement and validate dynamic delegation                |
| Allowlist covers worker names only          | Independently enforce every tool and resource permission |
| Required flag comes from task input         | Pin mandatory evidence requirements outside the model    |
| Evidence is an ordinary string              | Introduce authoritative provenance validation            |
| Timeout discards accumulated results        | Persist progress where recovery requires it              |
| Only selected dependency exceptions handled | Define complete failure-classification contracts         |
| Local concurrency limit                     | Add shared coordination for distributed execution        |
| No durable task storage                     | Establish checkpoints and recovery                       |
| No aggregate inference accounting           | Implement token, tool and monetary budgets               |

Unexpected exceptions may propagate as an `ExceptionGroup`. The reference implementation does not normalize all such errors.

Also, an empty plan can return `ready_for_validation`; the outer business contract must reject missing mandatory investigations rather than interpret this as successful task completion.

The tests demonstrate selected orchestration invariants—not the production readiness of a complete multi-agent runtime.

## **20. Extending the implementation with dynamic Claude planning**

The next step is replacing the predefined task list with a model-generated investigation plan.

\#chatgpt-mermaid-\_r_39p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_39p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_39p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_39p\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_39p\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_39p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_39p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_39p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_39p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_39p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_39p\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_39p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_39p\_ p{margin:0;}#chatgpt-mermaid-\_r_39p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_39p\_ .label text,#chatgpt-mermaid-\_r_39p\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .node rect,#chatgpt-mermaid-\_r_39p\_ .node circle,#chatgpt-mermaid-\_r_39p\_ .node ellipse,#chatgpt-mermaid-\_r_39p\_ .node polygon,#chatgpt-mermaid-\_r_39p\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .rough-node .label text,#chatgpt-mermaid-\_r_39p\_ .node .label text,#chatgpt-mermaid-\_r_39p\_ .image-shape .label,#chatgpt-mermaid-\_r_39p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_39p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .rough-node .label,#chatgpt-mermaid-\_r_39p\_ .node .label,#chatgpt-mermaid-\_r_39p\_ .image-shape .label,#chatgpt-mermaid-\_r_39p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_39p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_39p\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_39p\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_39p\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_39p\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_39p\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_39p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_39p\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_39p\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_39p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_39p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_39p\_ .icon-shape,#chatgpt-mermaid-\_r_39p\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_39p\_ .icon-shape p,#chatgpt-mermaid-\_r_39p\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_39p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_39p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_39p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_39p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_39p\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_39p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_39p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_39p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_39p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_39p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_39p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_39p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_39p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_39p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_39p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_39p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .node rect,#chatgpt-mermaid-\_r_39p\_ .node circle,#chatgpt-mermaid-\_r_39p\_ .node ellipse,#chatgpt-mermaid-\_r_39p\_ .node polygon,#chatgpt-mermaid-\_r_39p\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_39p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_39p\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_39p\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_39p\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_39p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Complex investigationClaude supervisorStructured proposed planIndependent plan validatorBounded executionschedulerSpecialized workersTyped resultsSupervisor examines findingsMore work justified?Final independent validationYesNo

### **Structured plan generation**

```
from typing import Literalfrom pydantic import BaseModel, Fieldclass PlannedTask(BaseModel):    worker_type: Literal[        "policy",        "transaction",        "history"    ]    objective: str = Field(        min_length=1,        max_length=500    )class InvestigationPlan(BaseModel):    tasks: list[PlannedTask] = Field(        min_length=1,        max_length=3    )
```

The supervisor can generate this structure using Claude's structured-output interface.

```
response = client.messages.parse(    model=MODEL,    max_tokens=1024,    system=(        "Produce a bounded investigation plan. "        "Delegate only relevant read-only tasks. "        "Never approve financial operations."    ),    messages=[        {            "role": "user",            "content": investigation_objective        }    ],    output_format=InvestigationPlan)
```

Before dispatching workers:

```
if (    response.stop_reason != "end_turn"    or response.parsed_output is None):    raise RuntimeError(        "Investigation plan not accepted"    )plan = response.parsed_output# Independent application controls must follow:# validate_plan(plan, trusted_context, global_budget)
```

This is reference integration code, not an executed API example.

The planner does not establish permissions, global budgets or mandatory evidence simply by returning structured JSON.

### **Good separation of responsibility**

The model proposes what to investigate.

The application determines whether the investigation is permitted, whether the plan satisfies mandatory requirements and whether sufficient execution resources exist.

## **21. Claude-native multi-agent capabilities**

We have implemented orchestration from first principles. Anthropic also provides higher-level capabilities for delegating work.

### **Option A — Claude Agent SDK subagents**

Agent SDK supports specialized subagents that can be delegated work by a coordinating agent. The current documentation refers to the `Agent` tool; older examples may call it `Task`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Cookbook



An illustrative configuration:

```
import asynciofrom claude_agent_sdk import (    AgentDefinition,    ClaudeAgentOptions,    AssistantMessage,    TextBlock,    query)async def main():    options = ClaudeAgentOptions(        cwd="./approved-demo",        max_turns=10,        allowed_tools=[            "Read",            "Glob",            "Grep",            "Agent"        ],        agents={            "policy-reviewer": AgentDefinition(                description=(                    "Investigate policy documentation "                    "and identify relevant requirements."                ),                prompt=(                    "Read approved project documents. "                    "Return findings and source paths. "                    "Do not modify files."                ),                tools=["Read", "Glob", "Grep"]            ),            "test-reviewer": AgentDefinition(
```

This is a reference example based on the Agent SDK delegation interface. It has not been executed locally.

The `approved-demo` directory must exist. Tool restrictions must also be supported by the effective runtime configuration, appropriate permissions and actual execution-environment isolation.

Neither the tool list nor `max_turns` alone should be assumed to enforce every global fleet-wide budget.

### **Option B — Claude Managed Agents**

Managed Agents provides service-managed execution and multi-agent capabilities, including subagent delegation and dynamic workflows. Evaluate supported capabilities, beta status, deployment options and controls against the current documentation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Option C — Dynamic workflows**

Anthropic also documents dynamic workflows in which a generated orchestration script coordinates work across multiple subagents. This can reduce the need for repeated supervisor model calls for scheduling decisions after a plan has been established.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Cookbook



Generated orchestration remains executable logic and requires appropriate capability restrictions, resource limits and verification.

### **Option D — Claude Code agent teams**

Agent teams coordinate multiple independent Claude Code sessions and are suited to collaborative engineering tasks where individual workers benefit from separate execution contexts and communication.

Anthropic documents agent teams as an opt-in experimental capability.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Comparing these approaches**

| Approach                            | Coordination responsibility                      | Suitable workload                                |
| ----------------------------------- | ------------------------------------------------ | ------------------------------------------------ |
| Python functions + `asyncio`        | Application                                      | Predictable parallel I/O                         |
| Custom supervisor with Messages API | Application runtime                              | Precisely governed adaptive business tasks       |
| Agent SDK subagents                 | Existing agent runtime with custom configuration | Specialized delegated investigations             |
| Dynamic workflows                   | Workflow execution mechanism                     | Larger structured fan-out workloads              |
| Managed Agents                      | Managed execution service                        | Workloads benefiting from managed infrastructure |
| Claude Code agent teams             | Coordinated coding sessions                      | Collaborative software engineering               |

The architecture should be selected according to actual coordination and isolation requirements rather than product popularity.

## **22. Production case study — Anthropic's multi-agent research system**

Anthropic's published account of its research system provides a useful real-world example of orchestrator–worker architecture.

A coordinating agent delegates specialized research tasks to subagents, which investigate independently and return condensed results.

The design is especially relevant to workloads where information requirements are not known in advance and several research directions can be explored independently.

Anthropic's reported internal research evaluation

## **90.2%**

Relative performance improvement reported for an Opus 4 lead agent with Sonnet 4 subagents versus a single Opus 4 agent.

This is a historical, task-specific result reported by Anthropic—not an independently reproduced experiment or a general improvement guarantee.

Source: [How we built our multi-agent research system](https://www.anthropic.com/research/multi-agent-research-system?utm_source=chatgpt.com).&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



### **Transferable engineering lessons**

| Principle                                | Application to enterprise systems                |
| ---------------------------------------- | ------------------------------------------------ |
| Delegate sufficiently independent work   | Avoid excessive coordination                     |
| Give each worker a focused objective     | Reduce duplicate investigation                   |
| Maintain separate working contexts       | Reduce unnecessary context accumulation          |
| Return condensed findings                | Preserve supervisor context capacity             |
| Match resources to task complexity       | Avoid excessive execution costs                  |
| Evaluate the entire execution trajectory | Measure reasoning effectiveness and resource use |

The research architecture does not establish that multi-agent execution will improve a routine banking lookup or simple document classification.

The workload must justify the additional complexity.

## **23. Multi-agent cost architecture**

Consider a supervisor with three specialized workers.

For illustration, assume the following variable processing costs.

| Operation                | Hypothetical cost |
| ------------------------ | ----------------- |
| Supervisor planning      | $0.020            |
| Worker execution         | $0.015 per worker |
| Final synthesis          | $0.025            |
| Single-agent alternative | $0.040            |

These figures are teaching assumptions, not current Claude pricing.

**Multi-agent economics simulator**

Workers per investigation

**3**

Monthly investigations

**10,000**

Cost per worker

**$0.015**

Single-agent acceptance rate

**80%**

Multi-agent acceptance rate

**95%**

|                           | Single      | Multi-agent |
| ------------------------- | ----------- | ----------- |
| Monthly cost              | $400        | $900        |
| Accepted outcomes         | 8,000       | 9,500       |
| Cost per accepted outcome | **$0.0500** | **$0.0947** |

Incremental processing cost per additional accepted outcome

# **$0.333**

Reset assumptionsHypothetical economics assuming one planning and one synthesis operation per multi-agent run. Excludes retries, infrastructure, human review and cache effects.

A multi-agent system may have a higher cost per accepted outcome while still being economically justified if the additional successful investigations have sufficient business value.

The developer should establish a representative quality comparison rather than assume that introducing more workers improves acceptance.

## **24. Multi-agent observability and tracing**

Multi-agent execution is more difficult to diagnose than a single model request because several independent execution contexts contribute to one final result.

Every worker execution must be associated with its parent run and delegation.

### **Trace hierarchy**

### **Example worker event**

```
{
  "run_id": "run-001",
  "parent_task_id": "supervisor-001",
  "task_id": "policy-worker-001",
  "attempt": 1,
  "worker_type": "policy",
  "event": "worker_completed",
  "status": "completed",
  "model_turns": 2,
  "tool_calls": 3,
  "duration_ms": 1400
}
```

All values are illustrative.

### **Important operational metrics**

| Metric                       | Purpose                               |
| ---------------------------- | ------------------------------------- |
| Workers per run              | Identify excessive decomposition      |
| Delegation depth             | Detect recursive expansion            |
| Queue waiting time           | Detect scheduling saturation          |
| Worker duration              | Identify slow or failing specialists  |
| Worker completion rate       | Assess execution reliability          |
| Duplicate investigation rate | Detect redundant work                 |
| Context volume per worker    | Identify unnecessary data transfer    |
| Supervisor synthesis latency | Detect aggregation bottlenecks        |
| Aggregate token usage        | Establish actual resource consumption |
| Required-worker failure rate | Detect business-impacting gaps        |
| Replanning count             | Identify ineffective coordination     |
| Final accepted outcome rate  | Measure overall task quality          |

The developer should be able to answer:

Did the run fail because the supervisor chose the wrong task, because a worker retrieved incorrect evidence, because a dependency failed, or because the aggregator mishandled valid results?

This is one of the main reasons parent-child trace correlation is essential.

## **25. Multi-agent evaluation strategy**

Evaluating only the final answer is insufficient.

A multi-agent run could produce a correct recommendation despite duplicate investigations, unauthorized tool attempts or excessive resource consumption.

### **Evaluation dimensions**

| Layer          | Verification objective                                   |
| -------------- | -------------------------------------------------------- |
| Supervisor     | Relevant and sufficiently complete task decomposition    |
| Plan validator | Reject prohibited, duplicate or excessive work           |
| Scheduler      | Preserve concurrency and dependency requirements         |
| Worker         | Complete the assigned investigation correctly            |
| Policy gateway | Prevent unauthorized capabilities and resource access    |
| Handoff        | Preserve result identity, provenance and required fields |
| Aggregator     | Correctly combine evidence and identify conflicts        |
| Final answer   | Materially correct and evidence-supported outcome        |
| Operations     | Meet cost, latency and reliability requirements          |

### **Positive and negative test matrix**

| Scenario                                | Expected behavior                                         |
| --------------------------------------- | --------------------------------------------------------- |
| Independent workers                     | Concurrent execution within budget                        |
| Worker depends on prerequisite          | Do not start prematurely                                  |
| Unknown worker type                     | Reject plan                                               |
| Duplicate delegation                    | Reject or safely deduplicate                              |
| Global budget exhausted                 | Prevent further dispatch                                  |
| Unauthorized customer resource          | Deny access                                               |
| Optional worker failure                 | Preserve explicitly permissible partial results           |
| Mandatory worker failure                | Escalate or recover                                       |
| Contradictory evidence                  | Consult authority or require review                       |
| Supervisor requests unlimited workers   | Enforce worker-count limit                                |
| Worker returns fabricated usage         | Use independently measured accounting                     |
| Parent run cancelled                    | Propagate appropriate cancellation                        |
| Worker completion arrives twice         | Deduplicate using stable execution identity               |
| Worker result arrives after termination | Do not reopen a completed run without authorized recovery |

For real model evaluation, compare multi-agent execution against an optimized single-agent or deterministic baseline using equivalent task objectives and mandatory safeguards.

## **26. Enterprise software engineering — Parallel coding agents**

Supervisor–worker architecture is also directly relevant to software delivery.

Consider a development task that introduces a new refund integration.

### **Task decomposition for coding agents**

| Worker                | Ownership                    | Expected output                               |
| --------------------- | ---------------------------- | --------------------------------------------- |
| Implementation worker | Refund adapter               | Source-code changes and implementation report |
| Verification worker   | Independent contract tests   | Positive and negative test cases              |
| Security reviewer     | Authorization boundaries     | Findings and recommended remediation          |
| Supervisor            | Coordination and integration | Verified combined result                      |

The supervisor should establish stable contracts before launching workers that depend on those contracts.

For example, independently implementing a refund adapter and its consumer without agreeing on the interface may create unnecessary integration conflicts.

### **Parallel engineering risks**

| Risk                                | Control                                       |
| ----------------------------------- | --------------------------------------------- |
| Workers modify the same files       | Explicit file ownership or isolated worktrees |
| Incompatible interfaces             | Agreed and versioned contracts                |
| Duplicate implementation            | Nonoverlapping work assignments               |
| Worker changes acceptance criteria  | Independent verification ownership            |
| Unreviewed merge                    | Protected merge process                       |
| Unrestricted production credentials | Isolated execution identities                 |
| Conflicting architectural decisions | Supervisor coordination and review            |

Git worktrees support source-code isolation, not complete security isolation.

We will implement the full coding-agent fleet model in Domain 8.

## **27. Applying the lesson to Universal Agent Harness**

The most important architectural distinction for your Universal Agent Harness is that understanding supervisor–worker orchestration does not require moving multi-agent coordination into the generic kernel.

Your established product boundary excludes built-in subagents.

We can preserve that boundary while enabling applications to coordinate multiple independent harness runs.

Conceptual application-level orchestration using independent harness executions. This is not a new repository inspection or API specification.

### **Responsibility allocation**

| Application or external orchestrator | Harness                               |
| ------------------------------------ | ------------------------------------- |
| Task decomposition                   | Execute individual configured runs    |
| Worker selection                     | Enforce run-specific execution policy |
| Dependency graph                     | Manage individual run lifecycle       |
| Aggregate fleet budget               | Enforce applicable per-run budgets    |
| Parent-child coordination            | Supply structured execution evidence  |
| Result aggregation                   | Return normalized run results         |
| Business acceptance                  | Support verification tooling          |

Application-level coordination still needs a way to establish actual aggregate limits and manage independently running tasks. Per-run enforcement alone is insufficient.

There is no need to introduce supervisor or worker roles into the harness's 13 public run states.

Likewise, a managed Agent Profile Registry is not required simply because an application coordinates several executions.

The optional extension boundary can support additional infrastructure where justified, while the generic kernel remains focused on governed execution.

## **28. Applying the lesson to CoreBase DevFlow**

CoreBase DevFlow is more naturally aligned with controlled engineering workflows than unrestricted dynamic delegation.

A suitable conceptual model is:

\#chatgpt-mermaid-\_r_3c2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_3c2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3c2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_3c2\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_3c2\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_3c2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_3c2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_3c2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_3c2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_3c2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3c2\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3c2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_3c2\_ p{margin:0;}#chatgpt-mermaid-\_r_3c2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_3c2\_ .label text,#chatgpt-mermaid-\_r_3c2\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .node rect,#chatgpt-mermaid-\_r_3c2\_ .node circle,#chatgpt-mermaid-\_r_3c2\_ .node ellipse,#chatgpt-mermaid-\_r_3c2\_ .node polygon,#chatgpt-mermaid-\_r_3c2\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .rough-node .label text,#chatgpt-mermaid-\_r_3c2\_ .node .label text,#chatgpt-mermaid-\_r_3c2\_ .image-shape .label,#chatgpt-mermaid-\_r_3c2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_3c2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .rough-node .label,#chatgpt-mermaid-\_r_3c2\_ .node .label,#chatgpt-mermaid-\_r_3c2\_ .image-shape .label,#chatgpt-mermaid-\_r_3c2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_3c2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_3c2\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3c2\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3c2\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_3c2\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3c2\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3c2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3c2\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_3c2\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_3c2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_3c2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_3c2\_ .icon-shape,#chatgpt-mermaid-\_r_3c2\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_3c2\_ .icon-shape p,#chatgpt-mermaid-\_r_3c2\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_3c2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_3c2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_3c2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_3c2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_3c2\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_3c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_3c2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_3c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_3c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3c2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_3c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_3c2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3c2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_3c2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_3c2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_3c2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .node rect,#chatgpt-mermaid-\_r_3c2\_ .node circle,#chatgpt-mermaid-\_r_3c2\_ .node ellipse,#chatgpt-mermaid-\_r_3c2\_ .node polygon,#chatgpt-mermaid-\_r_3c2\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_3c2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_3c2\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_3c2\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_3c2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_3c2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved development stepLoad relevant requirementsIdentify independentengineering tasksImplementation taskIndependent verification taskSecurity or architectureanalysisControlled artifact handoffValidate contracts andevidenceEngineering acceptancedecision

### **Recommended principles**

| Concern                        | Preferred design                                       |
| ------------------------------ | ------------------------------------------------------ |
| Development-step decomposition | Use existing defined engineering contracts             |
| Worker task scope              | Explicit requirements and authorized files             |
| Context management             | Load only relevant Skills and artifacts                |
| Parallel execution             | Use when tasks are demonstrably independent            |
| Artifact output                | Preserve deterministic locations and contracts         |
| Verification                   | Maintain independent acceptance evidence               |
| Refactoring                    | Require dependency analysis and behavioral equivalence |

For example, when implementation and documentation updates are independent after an agreed interface change, they may be parallelized.

When documentation depends on verified final behavior, it should follow implementation and verification rather than run speculatively.

Preserve Deep Refactored V4 as the authoritative baseline. Do not introduce a new orchestrator merely to parallelize tasks that can already be performed reliably with the existing engineering workflow.

No changes to either project are performed in this lesson.

## **29. Architecture Decision Record**

## **ADR-CCDV-D1-002 — Bounded supervisor–worker orchestration**

Status: Proposed instructional decision

**Context**

The banking application includes complex investigations that may require specialized evidence gathering and independent execution contexts.

**Decision**

Use deterministic parallelization for known independent operations. Introduce dynamic supervisor–worker orchestration only for tasks where adaptive decomposition or context isolation provides demonstrated value.

Enforce independent plan validation, worker limits, aggregate budgets, scoped authorization and evidence-aware aggregation.

**Alternatives**

Sequential workflow, fixed fan-out/fan-in, single-agent investigation, dependency-aware workflow and dynamic multi-agent orchestration.

**Rationale**

Specialized workers can improve investigation flexibility and reduce unnecessary context accumulation. Independent orchestration controls are needed to contain the resulting coordination and resource-management risks.

**Evidence**

Eight local synthetic orchestration scenarios passed, including concurrency limits, required and optional worker failures, invalid plans, result correlation and timeout cleanup.

**Consequences**

Additional task identity, scheduling, budget accounting, tracing, failure handling and result-validation responsibilities.

**Reconsideration criteria**

Prefer an optimized single-agent or deterministic workflow if representative evaluation does not demonstrate sufficient quality, latency or business-value improvements.

The local tests support selected runtime mechanics. They do not establish that a real multi-agent Claude application is superior to its simpler alternatives.

## **30. Common multi-agent engineering anti-patterns**

| Anti-pattern                                           | Better design                                    |
| ------------------------------------------------------ | ------------------------------------------------ |
| Assign the same broad task to every worker             | Specific, nonoverlapping delegation              |
| Introduce agents for simple independent API calls      | Conventional asynchronous functions              |
| Allow unrestricted dynamic worker creation             | Worker-count and delegation-depth limits         |
| Enforce only per-worker budgets                        | Shared global execution accounting               |
| Give every worker the full conversation history        | Task-specific context                            |
| Trust the supervisor to grant resource permissions     | Independent authorization                        |
| Pass all raw worker output into the supervisor         | Typed findings and evidence references           |
| Treat majority agreement as factual correctness        | Authoritative evidence verification              |
| Retry the entire run after one worker fails            | Recover the smallest safe execution unit         |
| Allow failed mandatory workers to be ignored           | Explicit business completion criteria            |
| Assume parallel execution always lowers cost           | Measure total resource consumption               |
| Trace only the supervisor                              | Correlated worker and tool spans                 |
| Allow coding agents to merge their own work            | Independent verification and merge authorization |
| Assume separate context windows are security sandboxes | Actual execution-environment isolation           |

## **31. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                    | Correct engineering reasoning                       |
| ---------------------------------------------------------------- | --------------------------------------------------- |
| Several predefined independent lookups are required              | Use ordinary parallelization                        |
| Required subtasks cannot be determined in advance                | Consider dynamic orchestrator–worker execution      |
| Workers repeatedly investigate identical questions               | Improve task decomposition                          |
| One worker needs another worker's result                         | Enforce explicit dependencies                       |
| Worker-specific context becomes excessively large                | Scope inputs and use structured handoffs            |
| Every worker complies with its limit but total cost is excessive | Enforce global budgets                              |
| Supervisor dynamically creates unlimited subagents               | Apply independent delegation limits                 |
| Optional worker fails                                            | Preserve permitted partial results                  |
| Required evidence worker fails                                   | Recover or escalate                                 |
| Two workers return contradictory financial information           | Consult authoritative evidence                      |
| Multiple agents agree on an incorrect answer                     | Investigate shared evidence and systematic bias     |
| Multi-agent latency exceeds expectations                         | Examine the critical path and coordination overhead |
| Worker-generated plan requests another tenant's information      | Independently deny unauthorized access              |
| Entire execution restarts after a single failure                 | Introduce task-level recovery where safe            |
| Final answer is correct but trajectory is inefficient            | Evaluate execution cost and behavior                |
| Agent SDK already supports required delegation                   | Reuse suitable runtime capabilities                 |
| Concurrent coding agents modify overlapping files                | Isolate work and coordinate integration             |
| An asynchronous task is cancelled after remote dispatch          | Reconcile external effects                          |

### **Key distinctions**

| Do not confuse                           | Correct distinction                                                          |
| ---------------------------------------- | ---------------------------------------------------------------------------- |
| Worker and agent                         | A worker may be a deterministic function                                     |
| Parallelization and orchestration        | Concurrent execution versus coordinated task selection and dependencies      |
| Worker budget and global budget          | Local resource limit versus aggregate resource limit                         |
| Context isolation and security isolation | Separate information context versus independently enforced access boundaries |
| Worker completion and final acceptance   | A finished subtask does not establish overall business success               |
| Consensus and correctness                | Agreement does not establish authoritative truth                             |

## **32. Official technical references**

| Reference                                                                                                                                     | Learning purpose                                 |
| --------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| [Building Effective AI Agents](https://www.anthropic.com/research/building-effective-agents?utm_source=chatgpt.com)                           | Parallelization and orchestrator–worker patterns |
| [How we built our multi-agent research system](https://www.anthropic.com/research/multi-agent-research-system?utm_source=chatgpt.com)         | Production multi-agent architecture              |
| [Effective context engineering](https://www.anthropic.com/research/effective-context-engineering-for-ai-agents?utm_source=chatgpt.com)        | Subagent context separation                      |
| [Parallel tool use](https://platform.claude.com/docs/en/agents-and-tools/tool-use/parallel-tool-use?utm_source=chatgpt.com)                   | Multiple tool requests                           |
| [Agent SDK delegation cookbook](https://platform.claude.com/cookbook/claude-agent-sdk-01-the-chief-of-staff-agent?utm_source=chatgpt.com)     | Specialized subagents                            |
| [Managed Agents multiagent orchestration](https://platform.claude.com/docs/en/managed-agents/multiagent-orchestration?utm_source=chatgpt.com) | Managed delegation                               |
| [Dynamic workflows cookbook](https://platform.claude.com/cookbook/claude-agent-sdk-08-dynamic-workflows?utm_source=chatgpt.com)               | Larger orchestration workloads                   |
| [Python asyncio documentation](https://docs.python.org/3.11/library/asyncio-task.html?utm_source=chatgpt.com)                                 | Structured concurrency and cancellation          |

The Anthropic references were checked for this lesson. The banking architecture, worker contracts, budget allocations, simulators and proposed ADR are instructional designs.

Only the compact asynchronous orchestration primitive was executed locally. The Claude integration examples, distributed scheduling, actual model-based planning and production security controls remain unverified.

## **33. Lesson summary**

**Decomposition**

Separate the objective into meaningful, bounded tasks.

**Delegation**

Assign explicit scope, capabilities and completion requirements.

**Plan validation**

Independently reject prohibited or excessive work.

**Scheduling**

Preserve dependencies and control concurrency.

**Budget enforcement**

Control aggregate and worker-level resources.

**Context management**

Provide relevant context and structured handoffs.

**Failure isolation**

Recover or escalate at the appropriate boundary.

**Aggregation**

Validate evidence, resolve conflicts and identify gaps.

**Verification**

Evaluate final outcomes and the execution trajectory.

### **Final professional developer decision rule**

**Decompose → Validate the plan → Reserve budgets → Schedule eligible workers → Enforce scoped authorization → Execute → Collect typed results → Resolve evidence conflicts → Replan within limits → Independently validate the final outcome.**

The objective of supervisor–worker orchestration is not to launch as many agents as possible. It is to distribute meaningful work while preserving the correctness, security and efficiency of the overall execution.

## **CCDV-P learning progress**

**Overall curriculum**

## **6/54 · 11.1%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

2/6 · 33.3%

1.1 — Workflow, Agent and Harness Selection

1.2 — Supervisor–Worker and Parallel Orchestration

1.3 — Delegation, Context Isolation and Human Approval

1.4 — Durable Execution, Sessions and Checkpoint Recovery

1.5 — Context Compaction, Editing and Persistent Memory

1.6 — Cache-Safe Instructions and Large Tool Catalogs

Progress represents completed lesson walkthroughs, not independently demonstrated developer proficiency.

**Lesson 1.2 complete.**

**Next: Lesson 1.3 — Delegation, Context Isolation and Human Approval.**

We will focus on permission attenuation, trusted delegation contracts, isolated execution contexts, least-privilege workers, suspension and resumption for human approval, approval binding, and preventing authority escalation across multi-agent boundaries.
