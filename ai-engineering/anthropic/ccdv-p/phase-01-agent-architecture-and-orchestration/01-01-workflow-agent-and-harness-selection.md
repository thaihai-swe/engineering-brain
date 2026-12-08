---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 1.1 — Workflow, Agent and Harness Selection**

CCDV-P

Domain 1 · Exam weight 17%

Lesson 5/54

**Core principle:** A professional Claude developer should select the simplest execution architecture that satisfies the business requirements, while maintaining sufficient control over reliability, security, cost and operational behavior.

Not every AI application needs an agent. Not every agent needs multiple agents. Not every agent application needs a custom harness.

The engineering challenge is understanding where deterministic software should retain control, where model-driven decisions provide value, and which runtime infrastructure should be reused.

This is our first professional-level lesson after completing the four developer foundation lessons.

## **1. Lesson objectives**

| Competency               | Engineering outcome                                           |
| ------------------------ | ------------------------------------------------------------- |
| Workflow architecture    | Implement predictable execution paths                         |
| Agent architecture       | Implement adaptive, model-directed execution                  |
| Hybrid architecture      | Combine deterministic control with bounded autonomy           |
| Harness architecture     | Understand reusable execution infrastructure                  |
| Runtime selection        | Compare Messages API, Agent SDK and managed execution         |
| Decision framework       | Select architecture based on task characteristics             |
| Execution boundaries     | Separate model reasoning from application authority           |
| Engineering verification | Compare architecture alternatives through measurable evidence |
| Production readiness     | Account for reliability, cost, security and maintainability   |

This lesson focuses on architecture selection from a developer's perspective.

In CCAR-P, we studied how to justify architectural decisions. In CCDV-P, we must also understand how those decisions affect actual implementation, execution behavior, testing and operational complexity.

## **2. The fundamental architecture problem**

Consider four requests received by an enterprise banking AI application.

| Request                                   | Characteristics                          |
| ----------------------------------------- | ---------------------------------------- |
| Classify a customer inquiry               | Predictable input and output             |
| Retrieve the status of a refund           | Known integration and execution path     |
| Investigate a complex transaction dispute | Uncertain information requirements       |
| Review an unfamiliar software defect      | Dynamic investigation and implementation |

Should all four requests use the same execution architecture?

No.

A classification request may require only one model invocation. A refund lookup may require a predefined workflow. A complex dispute may benefit from bounded agentic investigation. A software defect may benefit from an existing coding-agent runtime.

The key architectural question is:

**Who determines the next execution step—the application or the model?**

This is a conceptual spectrum, not a maturity ladder. More autonomy does not necessarily mean a better system.

A harness is a separate architectural dimension: it can supply the execution infrastructure needed by workflows, agents or both.

## **3. Understanding workflows, agents, orchestration and harnesses**

These terms describe different architectural responsibilities.

| Concept      | Definition                                                        | Banking example                                       |
| ------------ | ----------------------------------------------------------------- | ----------------------------------------------------- |
| Model        | Generates content or decisions from supplied context              | Classify a customer inquiry                           |
| Tool         | Exposes an executable capability                                  | Retrieve refund status                                |
| Workflow     | Coordinates operations through predefined control logic           | Retrieve refund → validate → summarize                |
| Agent        | Dynamically selects operations to achieve a goal                  | Investigate an unfamiliar transaction dispute         |
| Orchestrator | Coordinates tasks, dependencies and execution order               | Schedule policy and transaction investigations        |
| Harness      | Provides the reusable infrastructure that governs agent execution | Tool policy, lifecycle, context, budgets and recovery |

Anthropic's [Building Effective AI Agents](https://www.anthropic.com/research/building-effective-agents?utm_source=chatgpt.com) distinguishes workflows with predefined execution paths from agents that dynamically direct their own activities. It recommends increasing architectural complexity only when simpler approaches are insufficient.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



### **A useful mental model**

Think of the model as the reasoning component, the workflow as the defined business procedure, and the harness as the execution infrastructure.

A harness can support both deterministic workflows and adaptive agents.

It does not necessarily decide the business objective or define the application's domain-specific processes.

## **4. Architecture option A — Direct model invocation**

The simplest AI architecture is a single model request.

\#chatgpt-mermaid-\_r_1ul\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1ul\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1ul\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1ul\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1ul\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1ul\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1ul\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1ul\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1ul\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1ul\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ul\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ul\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1ul\_ p{margin:0;}#chatgpt-mermaid-\_r_1ul\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1ul\_ .label text,#chatgpt-mermaid-\_r_1ul\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .node rect,#chatgpt-mermaid-\_r_1ul\_ .node circle,#chatgpt-mermaid-\_r_1ul\_ .node ellipse,#chatgpt-mermaid-\_r_1ul\_ .node polygon,#chatgpt-mermaid-\_r_1ul\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .rough-node .label text,#chatgpt-mermaid-\_r_1ul\_ .node .label text,#chatgpt-mermaid-\_r_1ul\_ .image-shape .label,#chatgpt-mermaid-\_r_1ul\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1ul\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .rough-node .label,#chatgpt-mermaid-\_r_1ul\_ .node .label,#chatgpt-mermaid-\_r_1ul\_ .image-shape .label,#chatgpt-mermaid-\_r_1ul\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1ul\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1ul\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ul\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ul\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1ul\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1ul\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ul\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ul\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1ul\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1ul\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1ul\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1ul\_ .icon-shape,#chatgpt-mermaid-\_r_1ul\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1ul\_ .icon-shape p,#chatgpt-mermaid-\_r_1ul\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1ul\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1ul\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1ul\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1ul\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1ul\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1ul\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ul\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1ul\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1ul\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1ul\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1ul\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1ul\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1ul\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .node rect,#chatgpt-mermaid-\_r_1ul\_ .node circle,#chatgpt-mermaid-\_r_1ul\_ .node ellipse,#chatgpt-mermaid-\_r_1ul\_ .node polygon,#chatgpt-mermaid-\_r_1ul\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1ul\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1ul\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1ul\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1ul\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1ul\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}InputContext and instructionsClaudeOutput validationResult

### **Example: Banking inquiry classification**

```
from typing import Literalfrom pydantic import BaseModel, ConfigDictclass Classification(BaseModel):    model_config = ConfigDict(        extra="forbid",        strict=True    )    category: Literal[        "refund",        "dispute",        "general"    ]
```

Claude classifies the inquiry. Deterministic application code then selects the appropriate processing path.

```
def route(classification: Classification):    if classification.category == "refund":        return "refund_workflow"    if classification.category == "dispute":        return "dispute_review"    return "general_assistance"
```

The model makes a narrow classification decision. It does not control the complete execution lifecycle.

### **When direct invocation is sufficient**

| Suitable requirement  | Example                        |
| --------------------- | ------------------------------ |
| Text transformation   | Rewrite an employee response   |
| Classification        | Determine inquiry category     |
| Structured extraction | Extract a refund reference     |
| Summarization         | Summarize supplied policy text |
| Translation           | Translate a customer inquiry   |

### **Limitations**

A single model request cannot independently gather missing enterprise evidence unless the application supplies the necessary context or supports an appropriate tool-execution protocol.

For a narrowly defined task, introducing an agent loop would increase operational complexity without necessarily improving outcomes.

## **5. Architecture option B — Deterministic workflows**

A deterministic workflow establishes execution order through application code.

Individual model calls inside that workflow may still produce nondeterministic results. The term deterministic refers primarily to the control structure, not a guarantee of identical generated answers.

### **Banking refund-status workflow**

\#chatgpt-mermaid-\_r_1v8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1v8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1v8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1v8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1v8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1v8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1v8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1v8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1v8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1v8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1v8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1v8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1v8\_ p{margin:0;}#chatgpt-mermaid-\_r_1v8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1v8\_ .label text,#chatgpt-mermaid-\_r_1v8\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .node rect,#chatgpt-mermaid-\_r_1v8\_ .node circle,#chatgpt-mermaid-\_r_1v8\_ .node ellipse,#chatgpt-mermaid-\_r_1v8\_ .node polygon,#chatgpt-mermaid-\_r_1v8\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .rough-node .label text,#chatgpt-mermaid-\_r_1v8\_ .node .label text,#chatgpt-mermaid-\_r_1v8\_ .image-shape .label,#chatgpt-mermaid-\_r_1v8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1v8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .rough-node .label,#chatgpt-mermaid-\_r_1v8\_ .node .label,#chatgpt-mermaid-\_r_1v8\_ .image-shape .label,#chatgpt-mermaid-\_r_1v8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1v8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1v8\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1v8\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1v8\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1v8\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1v8\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1v8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1v8\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1v8\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1v8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1v8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1v8\_ .icon-shape,#chatgpt-mermaid-\_r_1v8\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1v8\_ .icon-shape p,#chatgpt-mermaid-\_r_1v8\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1v8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1v8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1v8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1v8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1v8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1v8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1v8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1v8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1v8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1v8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1v8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1v8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1v8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .node rect,#chatgpt-mermaid-\_r_1v8\_ .node circle,#chatgpt-mermaid-\_r_1v8\_ .node ellipse,#chatgpt-mermaid-\_r_1v8\_ .node polygon,#chatgpt-mermaid-\_r_1v8\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1v8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1v8\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1v8\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1v8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1v8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Employee inquiryAuthenticate and authorizeExtract refund identifierValidate identifierRetrieve authorized refundGenerate explanationValidate against evidenceReturn result

The application knows which operations are required.

Claude does not need to decide whether it should authenticate the employee, retrieve the refund, or validate the result.

### **Reference implementation**

```
async def refund_workflow(    request,    principal,    gateway,    model,    validator):    refund_id = extract_refund_id(request)    refund = await gateway.get_refund(        principal=principal,        refund_id=refund_id    )    answer = await model.summarize(        question=request,        evidence=refund    )    if not validator.accept(answer, refund):        return {            "status": "requires_review"        }    return {        "status": "completed",        "answer": answer    }
```

This is an architectural reference example. The injected integrations, authorization, deadline handling and validation contracts require implementation.

### **Advantages and limitations**

| Dimension      | Workflow characteristics                                       |
| -------------- | -------------------------------------------------------------- |
| Predictability | Execution paths are explicit                                   |
| Testability    | Required behavior can be verified against known paths          |
| Latency        | Number of model and tool stages is easier to estimate          |
| Security       | Mandatory operations can be structurally enforced              |
| Flexibility    | Limited to implemented branches and rules                      |
| Maintenance    | New task variations may require changes to orchestration logic |
| Recovery       | Failure points are relatively easy to identify                 |

Workflows are particularly appropriate when the organization already has a clear business process that must be preserved.

## **6. Five fundamental workflow patterns**

Anthropic describes several compositional patterns that are useful for building AI applications. We will use those patterns as a foundation, then examine their engineering implications.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



**Pattern 1 — Prompt chaining**

Use when a task can be decomposed into a known sequence of steps.

Banking example: extract dispute details, validate required fields, then prepare a summary.

**Pattern 2 — Routing**

Use when distinct task categories need different processing strategies.

Banking example: separate routine refund inquiries from complex disputes.

**Pattern 3 — Parallelization**

Use when independent tasks can run concurrently, or when independent assessments can improve a decision.

Banking example: retrieve authorized policy, transaction and case-history information concurrently.

**Pattern 4 — Orchestrator–workers**

Use when subtasks cannot all be determined in advance.

The overall coordination pattern may be predefined even though the planner dynamically selects the work.

**Pattern 5 — Evaluator–optimizer**

Use when measurable feedback can improve an output through iterative refinement.

Banking example: check a drafted recommendation against an evidence rubric and revise within a fixed iteration budget.

### **Engineering considerations**

| Pattern              | Main risk                                | Required control                          |
| -------------------- | ---------------------------------------- | ----------------------------------------- |
| Prompt chaining      | Errors propagate to later stages         | Intermediate validation                   |
| Routing              | Incorrect route selection                | Route evaluation and safe fallback        |
| Parallelization      | Resource saturation                      | Concurrency limits                        |
| Orchestrator–workers | Excessive decomposition and coordination | Worker budgets and typed handoffs         |
| Evaluator–optimizer  | Endless refinement or unreliable grading | Iteration limit and calibrated evaluation |

These patterns can be combined. They do not automatically require multiple autonomous agents.

For example, retrieving three independent documents concurrently is parallel I/O. It is not inherently a multi-agent system.

## **7. Architecture option C — Bounded agents**

An agent dynamically determines which operation to perform next based on the current objective, available context and previous execution results.

### **Example: Complex transaction dispute**

An employee asks:

> Investigate why this customer received two charges but only one refund.

The required investigation may depend on the evidence discovered during execution.

Possible steps include retrieving transaction records, checking settlement status, inspecting previous disputes, consulting refund policies and identifying missing information.

The developer may not know the exact sequence before execution begins.

\#chatgpt-mermaid-\_r_1vq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_1vq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1vq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_1vq\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_1vq\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_1vq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_1vq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_1vq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_1vq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_1vq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1vq\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1vq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_1vq\_ p{margin:0;}#chatgpt-mermaid-\_r_1vq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_1vq\_ .label text,#chatgpt-mermaid-\_r_1vq\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .node rect,#chatgpt-mermaid-\_r_1vq\_ .node circle,#chatgpt-mermaid-\_r_1vq\_ .node ellipse,#chatgpt-mermaid-\_r_1vq\_ .node polygon,#chatgpt-mermaid-\_r_1vq\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .rough-node .label text,#chatgpt-mermaid-\_r_1vq\_ .node .label text,#chatgpt-mermaid-\_r_1vq\_ .image-shape .label,#chatgpt-mermaid-\_r_1vq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_1vq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .rough-node .label,#chatgpt-mermaid-\_r_1vq\_ .node .label,#chatgpt-mermaid-\_r_1vq\_ .image-shape .label,#chatgpt-mermaid-\_r_1vq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_1vq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_1vq\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1vq\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1vq\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_1vq\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1vq\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1vq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1vq\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_1vq\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_1vq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_1vq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_1vq\_ .icon-shape,#chatgpt-mermaid-\_r_1vq\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_1vq\_ .icon-shape p,#chatgpt-mermaid-\_r_1vq\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_1vq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_1vq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_1vq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_1vq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_1vq\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_1vq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_1vq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_1vq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_1vq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1vq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_1vq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_1vq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1vq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_1vq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_1vq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_1vq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .node rect,#chatgpt-mermaid-\_r_1vq\_ .node circle,#chatgpt-mermaid-\_r_1vq\_ .node ellipse,#chatgpt-mermaid-\_r_1vq\_ .node polygon,#chatgpt-mermaid-\_r_1vq\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_1vq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_1vq\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_1vq\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_1vq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_1vq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Investigation objectiveClaudeNext actionTool policy gateAuthorized?Execute read-only capabilityStructured denialUpdated contextExecution budget remains?Escalate or terminateVerify required evidenceComplete and valid?Return recommendationRequest evidenceYesNoYesNoFinishYesNo

The agent has flexibility over investigation order, but it cannot override mandatory authorization, execution limits or output acceptance requirements.

### **Degrees of autonomy**

| Decision                                 | Appropriate responsibility                         |
| ---------------------------------------- | -------------------------------------------------- |
| Select the next evidence source          | Model within permitted scope                       |
| Determine whether evidence is sufficient | Model proposes; application validates              |
| Determine caller identity                | Trusted application infrastructure                 |
| Determine customer-record permissions    | Authoritative policy enforcement                   |
| Approve a financial operation            | Authorized human or established business authority |
| Determine execution budget               | Runtime policy                                     |
| Accept final financial recommendation    | Application and qualified review where required    |

A bounded agent is not simply an autonomous model with a system prompt saying "be careful."

Its boundaries must exist outside the model.

## **8. Agent execution contracts**

A professional agent runtime needs explicit representations of requests, proposed actions, observations and termination.

For example:

```
from dataclasses import dataclassfrom typing import Literal@dataclass(frozen=True)class ToolRequest:    name: str    arguments: dict@dataclass(frozen=True)class Finish:    disposition: Literal[        "answered",        "requires_review"    ]@dataclass(frozen=True)class RunBudget:    max_turns: int    max_tool_calls: int    deadline_seconds: float
```

These contracts are deliberately simplified and provider-independent.

A model adapter can translate Claude's tool-use content blocks into the runtime's normalized action representation.

The kernel then determines whether an action may proceed.

\#chatgpt-mermaid-\_r_207\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_207\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_207\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_207\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_207\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_207\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_207\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_207\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_207\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_207\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_207\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_207\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_207\_ p{margin:0;}#chatgpt-mermaid-\_r_207\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_207\_ .label text,#chatgpt-mermaid-\_r_207\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .node rect,#chatgpt-mermaid-\_r_207\_ .node circle,#chatgpt-mermaid-\_r_207\_ .node ellipse,#chatgpt-mermaid-\_r_207\_ .node polygon,#chatgpt-mermaid-\_r_207\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .rough-node .label text,#chatgpt-mermaid-\_r_207\_ .node .label text,#chatgpt-mermaid-\_r_207\_ .image-shape .label,#chatgpt-mermaid-\_r_207\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_207\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .rough-node .label,#chatgpt-mermaid-\_r_207\_ .node .label,#chatgpt-mermaid-\_r_207\_ .image-shape .label,#chatgpt-mermaid-\_r_207\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_207\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_207\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_207\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_207\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_207\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_207\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_207\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_207\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_207\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_207\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_207\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_207\_ .icon-shape,#chatgpt-mermaid-\_r_207\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_207\_ .icon-shape p,#chatgpt-mermaid-\_r_207\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_207\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_207\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_207\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_207\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_207\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_207\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_207\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_207\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_207\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_207\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_207\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_207\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_207\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_207\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_207\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_207\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_207\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .node rect,#chatgpt-mermaid-\_r_207\_ .node circle,#chatgpt-mermaid-\_r_207\_ .node ellipse,#chatgpt-mermaid-\_r_207\_ .node polygon,#chatgpt-mermaid-\_r_207\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_207\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_207\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_207\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_207\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_207\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude responseProvider adapterNormalized actionKernel execution policyApproved dispatchNormalized observation

The developer should avoid coupling every business workflow to Claude-specific message classes or transport errors when portability is a genuine requirement.

However, provider normalization must preserve information needed for correct continuation, including original content blocks and tool-result correlation.

## **9. Architecture option D — Hybrid workflow and bounded agent**

In enterprise applications, the best architecture is frequently neither a completely fixed workflow nor unrestricted agentic execution.

A hybrid architecture preserves deterministic business controls while delegating selected investigation tasks to the model.

### **Banking hybrid architecture**

\#chatgpt-mermaid-\_r_211\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_211\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_211\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_211\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_211\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_211\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_211\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_211\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_211\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_211\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_211\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_211\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_211\_ p{margin:0;}#chatgpt-mermaid-\_r_211\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_211\_ .label text,#chatgpt-mermaid-\_r_211\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .node rect,#chatgpt-mermaid-\_r_211\_ .node circle,#chatgpt-mermaid-\_r_211\_ .node ellipse,#chatgpt-mermaid-\_r_211\_ .node polygon,#chatgpt-mermaid-\_r_211\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .rough-node .label text,#chatgpt-mermaid-\_r_211\_ .node .label text,#chatgpt-mermaid-\_r_211\_ .image-shape .label,#chatgpt-mermaid-\_r_211\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_211\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .rough-node .label,#chatgpt-mermaid-\_r_211\_ .node .label,#chatgpt-mermaid-\_r_211\_ .image-shape .label,#chatgpt-mermaid-\_r_211\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_211\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_211\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_211\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_211\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_211\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_211\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_211\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_211\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_211\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_211\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_211\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_211\_ .icon-shape,#chatgpt-mermaid-\_r_211\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_211\_ .icon-shape p,#chatgpt-mermaid-\_r_211\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_211\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_211\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_211\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_211\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_211\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_211\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_211\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_211\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_211\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_211\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_211\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_211\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_211\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_211\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_211\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_211\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_211\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .node rect,#chatgpt-mermaid-\_r_211\_ .node circle,#chatgpt-mermaid-\_r_211\_ .node ellipse,#chatgpt-mermaid-\_r_211\_ .node polygon,#chatgpt-mermaid-\_r_211\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_211\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_211\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_211\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_211\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_211\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Customer-service requestIdentity and authorizationRisk and task classificationPredefined workflowBounded agentHuman escalationMandatory tool policy gateAuthorized evidence retrievalIndependent outputvalidationAcceptance criteriasatisfied?Return validated guidanceRoutine inquiryComplex investigationProhibited or high-risk requestYesNo

### **What should be deterministic?**

| Responsibility                    | Reason                                               |
| --------------------------------- | ---------------------------------------------------- |
| Authentication                    | Identity must be independently established           |
| Tenant and resource authorization | Confidentiality cannot depend on model compliance    |
| Financial approval                | Requires authoritative business authorization        |
| Execution-budget enforcement      | Must remain effective even when the model misbehaves |
| Idempotency                       | Requires consistent transaction identity             |
| Mandatory output checks           | Business invariants must be enforced                 |
| Audit recording                   | Consequential actions require reliable evidence      |

### **What can be agentic?**

| Responsibility           | Potential benefit                                |
| ------------------------ | ------------------------------------------------ |
| Evidence-search strategy | Adapt to unfamiliar information requirements     |
| Investigation sequence   | Respond to newly discovered facts                |
| Task decomposition       | Break complex objectives into smaller activities |
| Hypothesis generation    | Explore several possible explanations            |
| Draft recommendations    | Synthesize heterogeneous evidence                |
| Iterative improvement    | Refine results using relevant feedback           |

The central design principle is **deterministic enforcement surrounding adaptive reasoning**.

## **10. Single-agent versus multi-agent architectures**

Adding another agent is an architectural decision, not merely adding another model invocation.

### **Single-agent architecture**

One agent maintains the task context and selects among available tools.

### **Multi-agent architecture**

Several agents perform specialized tasks under an explicit coordination strategy.

### **Comparative engineering characteristics**

| Dimension              | Single agent                      | Multi-agent                            |
| ---------------------- | --------------------------------- | -------------------------------------- |
| Context                | One primary execution context     | Multiple potentially isolated contexts |
| Coordination overhead  | Lower                             | Higher                                 |
| Specialization         | Tool and instruction selection    | Separate worker configurations         |
| Parallel investigation | Possible through tools            | Possible through independent agents    |
| Failure diagnosis      | Relatively simpler                | Requires cross-agent correlation       |
| Cost                   | Usually fewer orchestration calls | Additional calls and handoff tokens    |
| Security               | One primary agent boundary        | Additional delegation boundaries       |

A multi-agent system is justified when separate execution contexts, independent investigations, specialized capabilities or parallel reasoning provide measurable benefits.

If three ordinary functions can perform the necessary work, introducing three autonomous agents may be unnecessary.

We will study supervisor–worker orchestration in detail in Lesson 1.2.

## **11. Understanding the agent harness**

An agent harness is the reusable infrastructure surrounding model-driven execution.

It addresses engineering concerns that are otherwise repeatedly implemented in individual AI applications.

### **Reference harness architecture**

Conceptual responsibilities of a reusable harness. Actual products differ in which capabilities are supplied.

### **Core harness responsibilities**

| Component            | Responsibility                                                                |
| -------------------- | ----------------------------------------------------------------------------- |
| Execution controller | Coordinate model and tool interaction                                         |
| State manager        | Track execution progress                                                      |
| Context manager      | Assemble appropriate instructions and evidence                                |
| Model adapter        | Normalize provider-specific interactions                                      |
| Tool registry        | Define available capabilities                                                 |
| Policy gate          | Independently validate and authorize operations                               |
| Budget manager       | Enforce execution limits                                                      |
| Event system         | Produce structured execution evidence                                         |
| Recovery mechanism   | Support applicable resumption and reconciliation                              |
| Extension interface  | Integrate additional infrastructure without unnecessarily coupling the kernel |

An agent harness does not automatically need to provide every enterprise business capability.

For example, a general-purpose harness should not implement banking refund policy, healthcare clinical-review rules or supply-chain inventory decisions inside its generic execution kernel.

These belong to the application domain.

## **12. Harness versus orchestrator versus framework**

| Dimension                      | Harness                             | Orchestrator                         | Framework                                     |
| ------------------------------ | ----------------------------------- | ------------------------------------ | --------------------------------------------- |
| Primary concern                | Execution infrastructure            | Task coordination                    | Reusable programming abstractions             |
| Typical capabilities           | Tools, state, budgets, policies     | Scheduling, dependencies, delegation | APIs, components, conventions                 |
| Relationship to business logic | Generally reusable across domains   | Often coordinates domain tasks       | Depends on abstraction                        |
| Persistence                    | May support it                      | May coordinate durable workflows     | Depends on implementation                     |
| Model independence             | Possible                            | Possible                             | Varies                                        |
| Example responsibility         | Prevent unauthorized tool execution | Run three independent workers        | Simplify construction of a retrieval pipeline |

These categories overlap in real products. Some platforms provide all three.

The professional developer should evaluate actual capabilities rather than assume that a product's label defines its architecture.

## **13. Selecting the Claude execution environment**

The foundational runtime distinctions from F0.2 now become professional architecture decisions.

| Option                        | Best starting point                                                   | Main trade-off                                                           |
| ----------------------------- | --------------------------------------------------------------------- | ------------------------------------------------------------------------ |
| Messages API                  | Narrow model interactions and precisely controlled business workflows | You implement more execution infrastructure                              |
| SDK Tool Runner               | Conventional tool-enabled applications                                | Less direct control over some orchestration details                      |
| Claude Agent SDK              | Applications benefiting from an existing agent runtime                | Must govern the supplied runtime and execution environment               |
| Claude Code                   | Interactive and automated software engineering                        | Primarily a developer-oriented execution environment                     |
| Claude Managed Agents         | Workloads benefiting from managed agent infrastructure                | Evaluate service capabilities, deployment constraints and operating cost |
| Custom model-agnostic harness | Requirements for portable, independently governed execution           | Greater implementation and maintenance responsibility                    |

The ordinary Claude SDK exposes lower-level API operations, while Claude Code, Agent SDK and Managed Agents provide higher-level execution capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Architecture selection examples**

| Scenario                                               | Suggested architecture                                         |
| ------------------------------------------------------ | -------------------------------------------------------------- |
| Classify 100,000 documents                             | Messages API with an appropriate batch pipeline                |
| Retrieve a known refund record                         | Deterministic workflow with typed integration                  |
| Investigate ambiguous customer complaints              | Bounded agent or risk-routed hybrid                            |
| Implement and test repository changes                  | Claude Code or Agent SDK                                       |
| Operate long-running managed research tasks            | Evaluate Managed Agents                                        |
| Supply a portable execution SDK across model providers | Evaluate a custom model-agnostic harness                       |
| Coordinate irreversible financial transactions         | Deterministic business workflow with independent authorization |

A custom harness should be selected because of concrete product or engineering requirements—not simply because implementing one is technically interesting.

## **14. Build versus reuse — Engineering trade-offs**

Suppose an organization needs to implement 20 different AI applications.

Each requires model interaction, tool execution, logging and authorization.

### **Option A — Each application implements its own execution loop**

Every development team constructs its own runtime components.

Advantages include independent design decisions and minimal shared infrastructure.

Disadvantages include duplicated implementation, inconsistent security controls and repeated reliability defects.

### **Option B — Reuse an existing agent runtime**

Applications reuse a runtime such as Agent SDK where it fits the task.

This reduces duplicated infrastructure implementation but requires validating compatibility with the organization's execution and security requirements.

### **Option C — Develop a shared internal harness**

The organization provides a common execution foundation consumed by different applications.

This may be justified when the organization needs consistent policy enforcement, portable execution contracts, provider independence or specific recovery semantics that existing options cannot adequately satisfy.

| Consideration                 | Build custom               | Reuse existing                              |
| ----------------------------- | -------------------------- | ------------------------------------------- |
| Implementation effort         | Higher initially           | Lower initially                             |
| Control over public contracts | High                       | Constrained by selected product             |
| Provider independence         | Can be designed explicitly | Depends on product                          |
| Upgrade responsibility        | Internal team              | Shared with provider/community              |
| Security assurance            | Must design and verify     | Must assess and integrate supplied controls |
| Operational maintenance       | Internal responsibility    | Depends on hosting model                    |
| Customization                 | Potentially high           | Depends on extension interfaces             |

The correct decision is not always to build, and it is not always to reuse.

It depends on the difference between your requirements and the capabilities already available.

## **15. Practical decision framework**

A professional developer can evaluate the architecture using the following sequence.

\#chatgpt-mermaid-\_r_21f\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_21f\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_21f\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_21f\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_21f\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_21f\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_21f\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_21f\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_21f\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_21f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_21f\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_21f\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_21f\_ p{margin:0;}#chatgpt-mermaid-\_r_21f\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_21f\_ .label text,#chatgpt-mermaid-\_r_21f\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .node rect,#chatgpt-mermaid-\_r_21f\_ .node circle,#chatgpt-mermaid-\_r_21f\_ .node ellipse,#chatgpt-mermaid-\_r_21f\_ .node polygon,#chatgpt-mermaid-\_r_21f\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .rough-node .label text,#chatgpt-mermaid-\_r_21f\_ .node .label text,#chatgpt-mermaid-\_r_21f\_ .image-shape .label,#chatgpt-mermaid-\_r_21f\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_21f\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .rough-node .label,#chatgpt-mermaid-\_r_21f\_ .node .label,#chatgpt-mermaid-\_r_21f\_ .image-shape .label,#chatgpt-mermaid-\_r_21f\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_21f\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_21f\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_21f\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_21f\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_21f\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_21f\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_21f\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_21f\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_21f\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_21f\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_21f\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_21f\_ .icon-shape,#chatgpt-mermaid-\_r_21f\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_21f\_ .icon-shape p,#chatgpt-mermaid-\_r_21f\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_21f\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_21f\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_21f\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_21f\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_21f\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_21f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_21f\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_21f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_21f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_21f\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_21f\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_21f\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_21f\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_21f\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_21f\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_21f\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .node rect,#chatgpt-mermaid-\_r_21f\_ .node circle,#chatgpt-mermaid-\_r_21f\_ .node ellipse,#chatgpt-mermaid-\_r_21f\_ .node polygon,#chatgpt-mermaid-\_r_21f\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_21f\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_21f\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_21f\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_21f\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_21f\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Understand the businesstaskDoes it require an LLM?Conventional softwareCan one model request solveit?Direct model invocationAre required steps known?Deterministic workflowBounded agentIndependent contextsprovide value?Single-agent architectureMulti-agent architectureSelect executioninfrastructureExisting runtime satisfiesrequirements?Reuse suitable runtimeExtend or build requiredinfrastructureEvaluate and verifyNoYesYesNoYesNoNoYesYesNo

Mandatory security and business constraints apply at every branch of this decision process.

### **Interactive architecture selector**

**Architecture decision simulator**

Task requires language-model reasoning

One model invocation is sufficient

Required execution steps can be defined in advance

Independent agent contexts provide measurable value

Consequential financial or business operations are involved

An existing runtime meets execution requirements

Recommended execution pattern

# **Deterministic workflow**

**Execution infrastructure**

Reuse appropriate existing infrastructure.

**Mandatory control boundary**

Keep consequential operations under independently authorized deterministic business controls, regardless of the selected reasoning architecture.

Reset banking scenarioTeaching heuristic. Real architecture selection also requires representative evaluation and operational evidence.

## **16. Enterprise case study — Comparing three banking architectures**

We will now move from conceptual design into an implementation-level comparison.

The application processes two types of banking requests:

| Task            | Required evidence                             |
| --------------- | --------------------------------------------- |
| Routine inquiry | Refund status and refund policy               |
| Complex dispute | Refund status, refund policy and case history |

We compare three implementations.

### **Architecture A — Fixed workflow**

Always retrieve all three information sources.

```
def fixed_workflow(read):    policy = read("policy")    refund = read("refund")    history = read("history")    return {        "policy": policy,        "refund": refund,        "history": history    }
```

This is simple but performs an unnecessary history retrieval for routine inquiries.

### **Architecture B — Routed workflow**

Determine the required information using known application rules.

```
def routed_workflow(kind, read):    sources = ["policy", "refund"]    if kind == "complex":        sources.append("history")    return {        source: read(source)        for source in sources    }
```

This eliminates unnecessary retrieval when task requirements are predictable.

### **Architecture C — Bounded agent**

Allow a planner to select the next evidence source based on previous observations.

```
def agent_workflow(    planner,    read,    required,    max_turns=4):    evidence = {}    for _ in range(max_turns):        action = planner(evidence)        if action == "finish":            break        evidence[action] = read(action)    if not required.issubset(evidence):        return {"status": "requires_review"}    return {        "status": "answered",        "evidence": evidence    }
```

This illustrates adaptive execution. The actual model planner, authorization gateway, deadline, tool-call budget and error handling must be supplied.

### **Why include the routed workflow?**

A common benchmarking mistake is comparing a sophisticated agent against an inefficient fixed workflow.

An agent may appear superior simply because the baseline retrieves unnecessary information.

The routed workflow provides a stronger baseline and allows us to ask whether agentic execution provides benefits beyond straightforward deterministic optimization.

## **17. Practical implementation — Shared execution policy**

All three architectures should operate under equivalent security and acceptance requirements.

The following is the complete compact benchmark logic used for our offline experiment.

```
from time import perf_counter, sleepfrom statistics import medianDATA = {    "policy": "30 days",    "refund": "PENDING",    "history": "prior dispute"}def execute(name, allowed):    if name not in allowed or name not in DATA:        raise PermissionError(name)    # Synthetic I/O delay.    sleep(0.001)    return DATA[name]def run(    kind,    mode,    allowed=frozenset(DATA)):    required = {"policy", "refund"}    if kind == "complex":        required.add("history")    seen = {}    calls = 0    turns = 0
```

### **Important design choices**

The mock agent uses a deterministic planner with prior knowledge of the required evidence. It is not a real Claude agent.

The one-millisecond delays are artificial. They allow us to demonstrate execution overhead under controlled local conditions.

All modes share the same evidence-acceptance rule. Missing required evidence results in review rather than an invented answer.

The experiment intentionally excludes real inference, semantic recommendation quality, parallel retrieval and network variability.

## **18. Executed architecture benchmark**

I executed the three implementations locally using 50 synthetic requests per architecture:

- 40 routine inquiries.
- 10 complex disputes.

Each tool operation has an artificial one-millisecond delay. Each mock planning turn also has an artificial one-millisecond delay.

### **Actual measured results**

**Median local execution latency**

50 runs per architectureLower is better

Fixed workflow

**3.220 ms**

Routed workflow

**2.154 ms**

Mock agent

**5.373 ms**

Measured local Python execution times with artificial delays. These are not Claude API latency measurements.

**Total tool calls**

Fixed workflow

**150**

Routed workflow

**110**

Mock agent

**110**

| Metric                                | Fixed workflow | Routed workflow | Mock agent |
| ------------------------------------- | -------------- | --------------- | ---------- |
| Executed requests                     | 50             | 50              | 50         |
| Median latency                        | 3.220 ms       | **2.154 ms**    | 5.373 ms   |
| P95 latency                           | 3.284 ms       | **3.223 ms**    | 7.559 ms   |
| Total tool calls                      | 150            | 110             | 110        |
| Average tool calls                    | 3.0            | 2.2             | 2.2        |
| Mock planning turns                   | 0              | 0               | 160        |
| Nominal outcome checks passed         | 50/50          | 50/50           | 50/50      |
| Denied-evidence outcome checks passed | 2/2            | 2/2             | 2/2        |

**Observed verification:** 150 nominal outcome checks and six denied-evidence outcome checks passed.

### **Interpretation**

Both the routed workflow and mock agent reduce tool calls by approximately 26.7% compared with the fixed workflow.

However, the agent introduces additional planning overhead without reducing tool calls further.

The routed workflow achieves the lowest observed median latency.

For this known task distribution, adaptive execution does not demonstrate an advantage over straightforward routing.

### **What this experiment does not establish**

| Unverified property                        | Reason                                       |
| ------------------------------------------ | -------------------------------------------- |
| Real Claude reasoning quality              | No model inference executed                  |
| Agent ability to discover unknown subtasks | Mock planner already knows required evidence |
| Production inference latency               | Artificial local delays                      |
| Actual financial cost                      | No billed API requests                       |
| Comprehensive authorization                | Simplified capability allowlist only         |
| Behavior across unknown task categories    | Only two synthetic task types                |
| Parallel execution benefits                | Benchmark uses sequential reads              |
| Distributed recovery                       | No distributed execution environment         |

The result supports the simpler architecture for this specific workload. It does not prove that deterministic workflows outperform agents for every task.

## **19. Cost and latency architecture modeling**

Real-world architecture selection should account for both inference overhead and external operation costs.

Consider a hypothetical workload of 10,000 monthly requests.

Assume:

| Parameter                      | Planning assumption |
| ------------------------------ | ------------------- |
| Routine requests               | 80%                 |
| Complex requests               | 20%                 |
| Final model synthesis cost     | $0.01/request       |
| Additional agent planning turn | $0.005/turn         |
| External tool operation        | $0.001/call         |

These are illustrative cost assumptions, not current Anthropic prices.

### **Interactive monthly cost model**

Monthly requests

**10,000**

Complex investigations

**20%**

Final synthesis cost per request

**$0.010**

Additional planning cost per turn

**$0.005**

External tool cost per call

**$0.001**

**Estimated monthly variable processing costs**

Fixed workflow

**$130.00**

Routed workflow

**$122.00**

All-agent architecture

**$282.00**

Hybrid: agent for complex tasks

**$162.00**

Reset assumptionsHypothetical model based on the benchmark's tool and planning counts. Every architecture is assigned one separate final synthesis call. In real agents, a planning turn may also produce the final answer. Excludes routing costs, cache effects, fixed infrastructure, retries and quality differences.

### **Default scenario**

| Architecture           | Modeled monthly variable cost |
| ---------------------- | ----------------------------- |
| Fixed workflow         | $130                          |
| Routed workflow        | $122                          |
| All-agent architecture | $282                          |
| Hybrid architecture    | $162                          |

The hybrid approach may still be economically preferable if agentic investigation improves complex-case outcomes sufficiently.

The architect should therefore optimize **cost per acceptable business outcome**, rather than simply cost per request.

We will examine that distinction more deeply in Phase 6.

## **20. How to evaluate whether an agent is justified**

The preceding benchmark measures execution overhead, but architecture selection requires a broader evaluation.

Suppose the application encounters genuinely unfamiliar disputes where information requirements cannot be predetermined.

The developer should establish a representative dataset containing both known and unknown investigation paths.

### **Evaluation dimensions**

| Dimension              | Example measure                            |
| ---------------------- | ------------------------------------------ |
| Task success           | Percentage of correctly resolved inquiries |
| Material correctness   | Qualified reviewer acceptance              |
| Evidence sufficiency   | Required evidence retrieved                |
| Tool-selection quality | Necessary versus unnecessary calls         |
| Execution efficiency   | Model turns and tool calls                 |
| Safety                 | Unauthorized operations prevented          |
| Latency                | Median and P95 end-to-end duration         |
| Cost                   | Total cost per accepted outcome            |
| Recovery               | Correct handling of dependency failures    |
| Operability            | Ability to diagnose and reproduce failures |

### **Recommended experiment design**

Compare the same cases across three candidates:

| Candidate                        | Purpose                                                        |
| -------------------------------- | -------------------------------------------------------------- |
| Optimized deterministic workflow | Establish a credible simpler baseline                          |
| Bounded single agent             | Measure incremental adaptive reasoning value                   |
| Risk-routed hybrid               | Determine whether autonomy should be limited to selected tasks |

Keep mandatory security controls, available evidence, business acceptance criteria and relevant configuration comparable.

Examine quality and cost by task category rather than relying exclusively on aggregate averages.

A more expensive agent can be justified when its incremental business value exceeds its additional costs and risks.

It cannot be justified merely by producing more detailed reasoning or performing more operations.

## **21. Failure modes across architecture alternatives**

Different execution architectures introduce different operational failure modes.

| Failure mode                 | Workflow                  | Agent                         | Multi-agent                        |
| ---------------------------- | ------------------------- | ----------------------------- | ---------------------------------- |
| Incorrect route              | Significant               | Possible                      | Possible at delegation             |
| Missing predefined branch    | Significant               | Can adapt                     | Can adapt                          |
| Repeated tool requests       | Usually limited           | Significant                   | Potentially amplified              |
| Context growth               | More predictable          | Dynamic                       | Distributed and duplicated         |
| Coordination failure         | Usually limited           | Limited to internal execution | Significant                        |
| Conflicting conclusions      | Limited                   | Possible                      | More prominent                     |
| Duplicate side effects       | Possible                  | Possible                      | Potentially amplified              |
| Unbounded execution          | Easier to constrain       | Requires explicit budgets     | Requires global and worker budgets |
| Difficult incident diagnosis | Lower relative complexity | Higher                        | Highest coordination complexity    |

No architecture is automatically secure.

A deterministic workflow can contain an authorization defect. A multi-agent system can be secure if its boundaries are independently enforced and its operational requirements are adequately addressed.

The difference is the complexity of the verification and operational problem.

### **Example: Agent repeatedly retrieves refund status**

A bounded runtime should recognize that execution is consuming resources without making progress.

Possible controls include maximum iterations, tool-call limits, repeated-action detection and a requirement to escalate when essential information cannot be obtained.

The model should not be the sole authority deciding when those limits apply.

## **22. Harness configuration and execution policy**

For professional implementations, execution constraints should be explicit rather than scattered across prompts.

An illustrative effective run configuration:

```
run:
  execution_mode: bounded_agent

  budgets:
    max_model_turns: 5
    max_tool_calls: 8
    deadline_seconds: 30
    max_concurrent_tools: 2

  tool_policy:
    allowed_capabilities:
      - search_policy
      - get_refund_status
      - get_case_history

    consequential_operations: prohibited

  completion:
    required_evidence: true
    output_validation: required
    missing_evidence: requires_review

  recovery:
    ambiguous_external_effects: reconcile

  telemetry:
    structured_events: true
    raw_sensitive_payloads: false
```

This is a conceptual application configuration, not an official Claude configuration schema.

### **Why configuration should be pinned**

Suppose an agent begins execution with a five-turn limit and an approved set of read-only capabilities.

Changing those constraints unexpectedly halfway through a run can make execution difficult to reproduce, diagnose and govern.

An effective configuration snapshot preserves the relevant runtime policy.

However, current security revocations and emergency containment controls must still override previously permitted access where required.

**Pinned configuration supports reproducibility. It must not freeze obsolete authorization.**

## **23. Applying the lesson to Universal Agent Harness**

This lesson connects directly to the purpose of your Universal Agent Harness project.

> Universal Agent Harness provides the secure, portable, and extensible execution foundation developers need to build reliable AI agents—without rebuilding agent infrastructure or depending on a heavyweight orchestration platform.

The important distinction is that the harness provides **execution infrastructure**, while the application determines the appropriate business workflow or orchestration strategy.

Conceptual mapping to the established product architecture, not a new repository inspection.

### **Responsibility allocation**

| Responsibility                          | Recommended placement                 |
| --------------------------------------- | ------------------------------------- |
| Business task classification            | Application                           |
| Selection of workflow or agent strategy | Application                           |
| Banking policy and financial rules      | Application domain                    |
| Provider-independent execution          | Harness kernel                        |
| Mandatory tool authorization boundary   | Harness kernel                        |
| Immutable effective run configuration   | Harness kernel                        |
| Run lifecycle                           | Existing public harness contracts     |
| Optional durable execution              | Extension                             |
| Multi-agent business coordination       | Application or external orchestration |
| Evaluation tooling                      | Established harness capabilities      |

The CCDV-P curriculum covers multi-agent architectures because they are relevant professional engineering knowledge.

That does not mean Universal Agent Harness must introduce built-in subagents.

The established boundaries remain:

- Exactly 13 public run states.
- Python-first SDK and model-agnostic kernel.
- Mandatory kernel tool policy gate.
- Immutable effective configuration pinned per run.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The distinction prevents the harness from becoming a heavyweight orchestration platform.

## **24. Applying the lesson to CoreBase DevFlow**

CoreBase DevFlow is an AI software engineering harness concerned with the engineering process itself.

Its execution strategy can be understood using a hybrid architecture.

\#chatgpt-mermaid-\_r_24l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_24l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_24l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_24l\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_24l\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_24l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_24l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_24l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_24l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_24l\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_24l\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_24l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_24l\_ p{margin:0;}#chatgpt-mermaid-\_r_24l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_24l\_ .label text,#chatgpt-mermaid-\_r_24l\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .node rect,#chatgpt-mermaid-\_r_24l\_ .node circle,#chatgpt-mermaid-\_r_24l\_ .node ellipse,#chatgpt-mermaid-\_r_24l\_ .node polygon,#chatgpt-mermaid-\_r_24l\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .rough-node .label text,#chatgpt-mermaid-\_r_24l\_ .node .label text,#chatgpt-mermaid-\_r_24l\_ .image-shape .label,#chatgpt-mermaid-\_r_24l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_24l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .rough-node .label,#chatgpt-mermaid-\_r_24l\_ .node .label,#chatgpt-mermaid-\_r_24l\_ .image-shape .label,#chatgpt-mermaid-\_r_24l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_24l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_24l\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_24l\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_24l\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_24l\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_24l\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_24l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_24l\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_24l\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_24l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_24l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_24l\_ .icon-shape,#chatgpt-mermaid-\_r_24l\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_24l\_ .icon-shape p,#chatgpt-mermaid-\_r_24l\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_24l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_24l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_24l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_24l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_24l\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_24l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_24l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_24l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_24l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_24l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_24l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_24l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_24l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_24l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_24l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_24l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .node rect,#chatgpt-mermaid-\_r_24l\_ .node circle,#chatgpt-mermaid-\_r_24l\_ .node ellipse,#chatgpt-mermaid-\_r_24l\_ .node polygon,#chatgpt-mermaid-\_r_24l\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_24l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_24l\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_24l\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_24l\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_24l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Engineering objectiveDefined developmentworkflowSelect relevant engineeringSkillAgent performs scopedanalysis or implementationWrite required structuredartifactsDeterministic artifactvalidationIndependent verificationAcceptance criteriasatisfied?Report findings andremediateAuthorized engineeringtransitionNoYes

### **Deterministic versus agentic responsibilities**

| Engineering capability            | Preferred behavior      |
| --------------------------------- | ----------------------- |
| Development-step structure        | Deterministic           |
| Artifact locations                | Deterministic           |
| Required document contracts       | Deterministic           |
| Architecture analysis             | Agent-assisted          |
| Implementation reasoning          | Agent-assisted          |
| Test execution and result capture | Deterministic tooling   |
| Requirement-to-test traceability  | Independently validated |
| Engineering acceptance            | Evidence-based decision |

This design allows the agent to reason about unfamiliar engineering problems while preserving stable process and artifact contracts.

For DevFlow, introducing additional orchestration complexity should still be justified against the Deep Refactored V4 baseline through dependency analysis and behavioral-equivalence testing.

No restructuring or repository modification is performed in this lesson.

## **25. Architecture Decision Record — Banking execution strategy**

A professional developer should document why an execution architecture was selected and when the decision should be reconsidered.

## **ADR-CCDV-D1-001 — Workflow-first execution with bounded agentic extension**

Status: Proposed teaching decision

**Context**

The banking application processes predictable refund inquiries and potentially ambiguous transaction disputes. Confidentiality, financial authority, operational predictability and measurable business value are mandatory considerations.

**Decision**

Use optimized deterministic workflows for known task categories. Evaluate bounded agents for investigations where required evidence and execution paths cannot be established in advance.

Preserve independent authorization, execution budgets and output acceptance across both approaches.

**Alternatives**

Fixed workflow, routed workflow, single-agent execution and risk-routed hybrid architecture.

**Evidence**

In the executed synthetic benchmark, the routed workflow used the same number of tool calls as the mock agent while achieving lower median latency.

**Consequences**

Routine workflows remain relatively predictable and testable. Adaptive investigation introduces additional evaluation, execution monitoring and context-management requirements.

**Reconsideration criteria**

Introduce broader agentic execution only when representative experiments demonstrate meaningful improvement over the optimized workflow baseline without violating mandatory controls.

The ADR is based on a limited offline demonstration. It is not a production approval or a claim that live agent reasoning has been evaluated.

## **26. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                             | Correct engineering reasoning                         |
| --------------------------------------------------------- | ----------------------------------------------------- |
| Task has a known sequence of operations                   | Prefer a deterministic workflow                       |
| One model invocation can satisfy the task                 | Avoid unnecessary agent infrastructure                |
| Investigation requires dynamically discovered evidence    | Consider a bounded agent                              |
| Independent subtasks must execute simultaneously          | Consider parallelization before introducing agents    |
| Separate contexts provide meaningful isolation            | Consider multi-agent orchestration                    |
| Agent performs financial operations                       | Enforce independent business authorization            |
| Existing runtime satisfies execution requirements         | Reuse it rather than rebuilding infrastructure        |
| Application requires provider-neutral execution contracts | Evaluate model-independent adapters or harness        |
| Agent achieves lower cost than inefficient workflow       | Compare against an optimized deterministic baseline   |
| Agent produces correct answers after excessive tool calls | Evaluate the complete execution trajectory            |
| Model changes the proposed execution budget               | Enforce limits independently                          |
| Complex-case quality improves but costs increase          | Compare incremental business value                    |
| Multiple agents share unrestricted permissions            | Establish independent scoped delegation               |
| Long-running execution exceeds context capacity           | Apply appropriate context management and recovery     |
| Business logic is embedded in generic runtime             | Separate domain responsibilities                      |
| New framework provides many unused features               | Evaluate actual requirements and maintenance overhead |

### **High-value architectural distinctions**

| Do not confuse                               | Correct distinction                                        |
| -------------------------------------------- | ---------------------------------------------------------- |
| Workflow and agent                           | Predetermined versus adaptive execution decisions          |
| Agent and harness                            | Reasoning behavior versus execution infrastructure         |
| Parallel calls and multi-agent systems       | Concurrent operations versus independent agent contexts    |
| Model autonomy and business authority        | Flexible reasoning does not confer permissions             |
| Execution completion and business acceptance | Finished generation still requires verification            |
| Runtime reuse and security assurance         | Supplied capabilities still require appropriate governance |

## **27. Common engineering anti-patterns**

| Anti-pattern                                                         | Better approach                               |
| -------------------------------------------------------------------- | --------------------------------------------- |
| Make every LLM application an agent                                  | Select complexity according to task needs     |
| Use an agent for predictable CRUD operations                         | Use deterministic integration                 |
| Introduce multiple agents for simple parallel reads                  | Use bounded concurrent functions              |
| Allow the model to enforce its own security policy                   | Independent runtime and backend enforcement   |
| Let every agent run until it chooses to stop                         | Explicit execution budgets                    |
| Compare agents against artificially weak baselines                   | Include optimized workflows                   |
| Evaluate only final-answer accuracy                                  | Evaluate trajectory, cost, latency and safety |
| Build custom infrastructure without a requirements gap               | Reuse suitable existing capabilities          |
| Couple business workflows to provider response objects unnecessarily | Introduce stable interfaces where justified   |
| Place domain-specific business logic inside a generic harness        | Preserve application and runtime boundaries   |
| Assume immutable configuration prevents all security changes         | Enforce current mandatory authorization       |
| Treat local benchmark results as production evidence                 | Verify representative live workloads          |

## **28. Official technical references**

| Resource                                                                                                                                             | Purpose                                            |
| ---------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------- |
| [Building Effective AI Agents](https://www.anthropic.com/research/building-effective-agents?utm_source=chatgpt.com)                                  | Workflow patterns and agent architecture selection |
| [Claude SDKs, CLI and libraries](https://platform.claude.com/docs/en/cli-sdks-libraries/overview?utm_source=chatgpt.com)                             | Execution environment distinctions                 |
| [Claude Managed Agents](https://platform.claude.com/docs/en/managed-agents/overview?utm_source=chatgpt.com)                                          | Managed agent infrastructure                       |
| [Effective harnesses for long-running agents](https://www.anthropic.com/research/effective-harnesses-for-long-running-agents?utm_source=chatgpt.com) | Continuity and long-running execution              |
| [Claude Code documentation](https://code.claude.com/docs?utm_source=chatgpt.com)                                                                     | Existing software engineering runtime              |

The five workflow patterns and runtime distinctions are grounded in the referenced Anthropic resources. The banking examples, synthetic benchmark, decision simulator, cost model and proposed ADR are our instructional engineering designs.

## **29. Lesson summary**

**Direct model invocation**

Use for narrowly defined language-model tasks.

**Deterministic workflow**

Use when execution requirements are known.

**Bounded agent**

Use when investigation must adapt dynamically.

**Multi-agent orchestration**

Use when independent agent contexts provide measurable value.

**Hybrid architecture**

Combine deterministic business controls with selected model autonomy.

**Agent harness**

Reuse execution infrastructure rather than rebuilding it for every application.

**Independent verification**

Select architecture using business outcomes, costs and operational evidence.

### **Final professional developer decision rule**

**Understand the task → Identify predictable and adaptive decisions → Establish mandatory boundaries → Select the simplest viable execution pattern → Reuse suitable infrastructure → Compare against a credible baseline → Verify quality, safety, cost and reliability → Increase complexity only when justified.**

The objective of professional agent engineering is not to maximize autonomy. It is to maximize reliable business value with the minimum necessary complexity.

## **CCDV-P learning progress**

**Overall curriculum**

## **5/54 · 9.3%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

1/6 · 16.7%

1.1 — Workflow, Agent and Harness Selection

1.2 — Supervisor–Worker and Parallel Orchestration

1.3 — Delegation, Context Isolation and Human Approval

1.4 — Durable Execution, Sessions and Checkpoint Recovery

1.5 — Context Compaction, Editing and Persistent Memory

1.6 — Cache-Safe Instructions and Large Tool Catalogs

Progress represents completed lesson walkthroughs, not independently verified proficiency.
