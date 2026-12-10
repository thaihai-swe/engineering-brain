---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 7.2 — Deterministic Tool Gates, Hooks, Sandboxes and Approval**

**CCDV-P · Domain 7 — Runtime Guardrails and Production Security**

**Professional engineering deep dive**

Lesson 7.1 established the foundations of layered guardrails, privacy protection, refusal handling and trusted runtime enforcement.

Lesson 7.2 moves from protecting information to controlling execution.

An agent that generates text has limited direct authority. An agent that can invoke tools, execute commands, modify source code, access databases or initiate financial transactions introduces a fundamentally different security problem.

The model is no longer merely producing information. Its output may become a request to change external system state.

The central engineering principle of this lesson is:

**The model proposes an operation. The trusted runtime independently determines whether, where, when and under whose authority that operation can execute.**

## **Lesson overview**

Parent domain weight

# **11%**

Lesson identifier

# **7.2**

Engineering level

Professional / Senior AI Engineer

Primary competency

Secure agent execution

Reference implementation

Python 3.11+

Suggested study duration

5–7 hours

## **Eight-part lesson structure**

| Part | Engineering focus                                                |
| ---- | ---------------------------------------------------------------- |
| I    | Execution security, authority and trusted boundaries             |
| II   | Deterministic tool gates, contracts and resource authorization   |
| III  | Claude Code hooks, Agent SDK hooks and permission modes          |
| IV   | Filesystem, process and network isolation                        |
| V    | Human approval, TOCTOU, replay prevention and idempotency        |
| VI   | Runnable Python enforcement engine and executed tests            |
| VII  | Enterprise banking, Universal Agent Harness and CoreBase DevFlow |
| VIII | Production acceptance, ADR and examination reasoning             |

Throughout this lesson, distinguish three separate evidence categories:

| Evidence                 | What it establishes                                                                                      |
| ------------------------ | -------------------------------------------------------------------------------------------------------- |
| Local policy simulation  | Whether the reference implementation enforces specified rules                                            |
| Actual sandbox isolation | Whether operating-system controls prevent prohibited resource access                                     |
| Live Claude integration  | Whether the selected Claude Code or Agent SDK configuration behaves according to its documented contract |

Passing Python policy tests does not establish operating-system isolation or live Claude integration correctness.

No Markdown download or mandatory quizzes are included.

# **Part I — Execution Security, Authority and Trusted Boundaries**

## **1. Learning objectives**

By the end of this lesson, you should be able to design an execution architecture in which an incorrect model-generated operation cannot automatically become an unauthorized external action.

| Competency         | Professional engineering objective                                |
| ------------------ | ----------------------------------------------------------------- |
| Trusted context    | Establish identity and capabilities independently of model output |
| Tool contracts     | Validate operation names, arguments and required types            |
| Policy decisions   | Evaluate explicit authorization conditions                        |
| Policy enforcement | Prevent execution unless mandatory controls pass                  |
| Hooks              | Intercept supported tool lifecycle events                         |
| Permission modes   | Understand interactive approval behavior and its limitations      |
| Sandboxing         | Restrict actual filesystem, process and network capabilities      |
| Human approval     | Bind approval to a specific operation and authority               |
| TOCTOU             | Address changes between authorization and execution               |
| Replay protection  | Prevent reuse of consumed or expired approval                     |
| Idempotency        | Prevent unintended duplicate consequential effects                |
| Recovery           | Distinguish known failures from ambiguous execution outcomes      |
| Verification       | Test permitted and prohibited execution paths                     |
| Architecture       | Integrate reusable security controls into agent fleets            |

## **2. From text generation to external effects**

Consider three increasingly capable assistants.

| Assistant       | Capability                    | Primary exposure                   |
| --------------- | ----------------------------- | ---------------------------------- |
| Text assistant  | Generates an explanation      | Incorrect or sensitive output      |
| Retrieval agent | Reads approved information    | Unauthorized data access           |
| Action agent    | Changes external system state | Unauthorized or duplicated effects |

The transition to action agents requires stronger enforcement.

A generated sentence such as:

```
The refund should be approved.
```

is fundamentally different from an executable request:

```
{
  "tool": "refund.issue",
  "refund_id": "RF-DEMO-101",
  "amount_cents": 15000
}
```

The second object may cause a financial transaction if the runtime treats it as sufficient authority.

It must instead be treated as an **untrusted operation proposal**.

## **3. Authority versus capability**

Capability describes what a component is technically able to do.

Authority describes what it is permitted to do under the applicable policy.

For example, a banking service credential might technically permit reading thousands of records.

The current employee may be authorized to read only one assigned investigation.

The runtime must enforce the narrower business authority.

Conceptual least-privilege relationship: technical capability should be narrowed to the authority required for the specific task.

A well-designed system reduces the technical capability itself wherever practical, rather than relying exclusively on application-level checks.

This creates complementary protection if one enforcement layer fails.

## **4. The confused deputy problem**

A confused deputy is a privileged component that is manipulated into exercising its authority on behalf of a caller who is not entitled to that authority.

An agent with a powerful database credential can become such a component.

### **4.1 Insecure execution**

\#chatgpt-mermaid-\_r_9c2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9c2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9c2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9c2\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9c2\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9c2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9c2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9c2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9c2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9c2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c2\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9c2\_ p{margin:0;}#chatgpt-mermaid-\_r_9c2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9c2\_ .label text,#chatgpt-mermaid-\_r_9c2\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .node rect,#chatgpt-mermaid-\_r_9c2\_ .node circle,#chatgpt-mermaid-\_r_9c2\_ .node ellipse,#chatgpt-mermaid-\_r_9c2\_ .node polygon,#chatgpt-mermaid-\_r_9c2\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .rough-node .label text,#chatgpt-mermaid-\_r_9c2\_ .node .label text,#chatgpt-mermaid-\_r_9c2\_ .image-shape .label,#chatgpt-mermaid-\_r_9c2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9c2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .rough-node .label,#chatgpt-mermaid-\_r_9c2\_ .node .label,#chatgpt-mermaid-\_r_9c2\_ .image-shape .label,#chatgpt-mermaid-\_r_9c2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9c2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9c2\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c2\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c2\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9c2\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9c2\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c2\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9c2\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9c2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9c2\_ .icon-shape,#chatgpt-mermaid-\_r_9c2\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9c2\_ .icon-shape p,#chatgpt-mermaid-\_r_9c2\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9c2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9c2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9c2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9c2\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9c2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9c2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9c2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9c2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9c2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9c2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .node rect,#chatgpt-mermaid-\_r_9c2\_ .node circle,#chatgpt-mermaid-\_r_9c2\_ .node ellipse,#chatgpt-mermaid-\_r_9c2\_ .node polygon,#chatgpt-mermaid-\_r_9c2\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9c2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9c2\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9c2\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9c2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Employee with limited accessAgentHighly privileged servicecredentialProtected banking records

The database recognizes the service identity but does not necessarily recognize the employee's narrower authorization.

### **4.2 Governed execution**

\#chatgpt-mermaid-\_r_9c3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9c3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9c3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9c3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9c3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9c3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9c3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9c3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9c3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9c3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9c3\_ p{margin:0;}#chatgpt-mermaid-\_r_9c3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9c3\_ .label text,#chatgpt-mermaid-\_r_9c3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .node rect,#chatgpt-mermaid-\_r_9c3\_ .node circle,#chatgpt-mermaid-\_r_9c3\_ .node ellipse,#chatgpt-mermaid-\_r_9c3\_ .node polygon,#chatgpt-mermaid-\_r_9c3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .rough-node .label text,#chatgpt-mermaid-\_r_9c3\_ .node .label text,#chatgpt-mermaid-\_r_9c3\_ .image-shape .label,#chatgpt-mermaid-\_r_9c3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9c3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .rough-node .label,#chatgpt-mermaid-\_r_9c3\_ .node .label,#chatgpt-mermaid-\_r_9c3\_ .image-shape .label,#chatgpt-mermaid-\_r_9c3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9c3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9c3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9c3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9c3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9c3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9c3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9c3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9c3\_ .icon-shape,#chatgpt-mermaid-\_r_9c3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9c3\_ .icon-shape p,#chatgpt-mermaid-\_r_9c3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9c3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9c3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9c3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9c3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9c3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9c3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9c3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9c3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9c3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9c3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9c3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9c3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9c3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9c3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9c3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .node rect,#chatgpt-mermaid-\_r_9c3\_ .node circle,#chatgpt-mermaid-\_r_9c3\_ .node ellipse,#chatgpt-mermaid-\_r_9c3\_ .node polygon,#chatgpt-mermaid-\_r_9c3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9c3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9c3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9c3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9c3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9c3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated employeeTrusted execution contextModel operation proposalResource authorization gateScoped service operationNo dispatchAuthorized resultAllowedDenied

The service must receive or independently derive the relevant business authorization.

A service credential authenticates the service. It does not automatically authorize every action on behalf of every user.

## **5. Security invariants**

An invariant is a property that must remain true throughout the execution lifecycle.

For this lesson, the principal invariants are:

| Invariant           | Required behavior                                                         |
| ------------------- | ------------------------------------------------------------------------- |
| Identity integrity  | Model output cannot change the authenticated principal                    |
| Tenant integrity    | Model arguments cannot select an unauthorized tenant                      |
| Resource integrity  | Access depends on authoritative resource ownership                        |
| Operation integrity | Only registered and authorized operations execute                         |
| Argument integrity  | Executed arguments match validated arguments                              |
| Approval integrity  | Consequential operations require applicable trusted approval              |
| Freshness           | Stale authorization or approval cannot silently permit changed operations |
| Replay protection   | Consumed approval cannot authorize a new effect                           |
| Effect integrity    | Duplicate logical operations do not create duplicate effects              |
| Isolation           | Execution cannot access prohibited resources                              |
| Audit integrity     | Relevant decisions and effects remain attributable                        |

These invariants are stronger than merely observing that the model usually follows its instructions.

## **6. The execution trust boundary**

**Untrusted model output**

Tool name · Proposed arguments · Generated rationale

**Deterministic enforcement boundary**

Schema validation · Trusted identity · Resource ownership · Approval · Financial and deadline controls

**Restricted execution environment**

Filesystem · Process · Network · Scoped credentials

**Authoritative operation result**

Known effect · Known failure · Ambiguous outcome

Every path to an external effect must pass through the relevant enforcement boundary.

If an agent can bypass the tool gateway by executing an unrestricted shell command, the tool gateway alone is insufficient.

## **7. Least privilege and complete mediation**

Least privilege means granting only the capabilities necessary for an approved task.

Complete mediation means checking protected access whenever it is exercised.

For agent runtimes, this includes initial execution, retries, delegated operations, resumed workflows and parallel workers.

An authorization decision from a previous conversation turn does not necessarily remain valid.

A human approval from an earlier version of a proposed change does not automatically apply to the revised change.

A resumed agent must not assume that its old permissions remain current.

# **Part II — Deterministic Tool Gates, Contracts and Resource Authorization**

## **8. Policy decision points and policy enforcement points**

Lesson 7.1 introduced the distinction between policy decisions and policy enforcement.

We now apply it directly to external execution.

### **8.1 Policy decision point — PDP**

The policy decision point evaluates a request against trusted information.

Its conceptual input is:

```
principal:
  identity: employee-demo-017
  tenant: retail
  permissions:
    - refund.read

operation:
  name: refund.read
  resource: RF-DEMO-101

resource:
  authoritative_tenant: retail
  assigned_employee: employee-demo-017

environment:
  policy_version: approved-policy
  execution_context: interactive-investigation
```

The output might be:

```
decision: allow
reason: authorized_resource_read
```

The decision point does not necessarily execute the operation.

### **8.2 Policy enforcement point — PEP**

The policy enforcement point controls whether the protected operation actually executes.

It must ensure that the decision applies to the exact operation being performed.

\#chatgpt-mermaid-\_r_9cm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9cm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9cm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9cm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9cm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9cm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9cm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9cm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9cm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9cm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9cm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9cm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9cm\_ p{margin:0;}#chatgpt-mermaid-\_r_9cm\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9cm\_ .label text,#chatgpt-mermaid-\_r_9cm\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .node rect,#chatgpt-mermaid-\_r_9cm\_ .node circle,#chatgpt-mermaid-\_r_9cm\_ .node ellipse,#chatgpt-mermaid-\_r_9cm\_ .node polygon,#chatgpt-mermaid-\_r_9cm\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .rough-node .label text,#chatgpt-mermaid-\_r_9cm\_ .node .label text,#chatgpt-mermaid-\_r_9cm\_ .image-shape .label,#chatgpt-mermaid-\_r_9cm\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9cm\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .rough-node .label,#chatgpt-mermaid-\_r_9cm\_ .node .label,#chatgpt-mermaid-\_r_9cm\_ .image-shape .label,#chatgpt-mermaid-\_r_9cm\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9cm\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9cm\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9cm\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9cm\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9cm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9cm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9cm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9cm\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9cm\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9cm\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9cm\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9cm\_ .icon-shape,#chatgpt-mermaid-\_r_9cm\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9cm\_ .icon-shape p,#chatgpt-mermaid-\_r_9cm\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9cm\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9cm\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9cm\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9cm\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9cm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9cm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9cm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9cm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9cm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9cm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9cm\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9cm\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9cm\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9cm\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9cm\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .node rect,#chatgpt-mermaid-\_r_9cm\_ .node circle,#chatgpt-mermaid-\_r_9cm\_ .node ellipse,#chatgpt-mermaid-\_r_9cm\_ .node polygon,#chatgpt-mermaid-\_r_9cm\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9cm\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9cm\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9cm\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9cm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9cm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Model tool proposalPolicy enforcement pointPolicy decision pointTrusted identity and resourcestateRestricted executorNo external effectDecisionAllowDeny

### **8.3 Why decision and enforcement must be connected**

Suppose a policy service correctly denies a refund operation.

However, the agent can access the payment API directly using a shell tool.

The denial has not prevented the external effect.

The architecture must therefore combine:

- Correct policy evaluation.
- Unavoidable policy enforcement.
- Restricted technical capabilities.
- Protected execution credentials.
- Controlled alternative execution paths.

A policy decision that can be ignored is advisory, not enforcement.

## **9. Tool definitions as security contracts**

A tool definition describes what a model can request.

A security-aware tool contract must describe more than argument syntax.

### **9.1 Ordinary tool definition**

```
{
  "name": "refund_issue",
  "description": "Issue an eligible refund",
  "input_schema": {
    "type": "object",
    "properties": {
      "refund_id": {
        "type": "string"
      },
      "amount_cents": {
        "type": "integer"
      }
    },
    "required": [
      "refund_id",
      "amount_cents"
    ],
    "additionalProperties": false
  }
}
```

This definition helps the model construct a valid tool request.

It does not establish that the requested refund is authorized.

### **9.2 Extended runtime contract**

The application might maintain a separate trusted contract.

```
tool_contract:

  name: refund.issue

  effect_class: financial_mutation

  required_capability: refund.issue

  resource_type: refund_record

  authorization:
    tenant_match: required
    resource_assignment: required
    active_principal: required

  approval:
    required: true
    separation_of_duties: required
    bind_exact_arguments: true
    bind_resource_version: true

  execution:
    idempotency_required: true
    maximum_amount_cents: 100000
    deadline_required: true

  audit:
    record_decision: true
    record_authorized_effect: true
    disclose_raw_credentials: false
```

This is an application-owned policy specification.

The model cannot modify it by supplying extra fields.

### **9.3 Tool contract responsibilities**

| Contract area         | Purpose                                      |
| --------------------- | -------------------------------------------- |
| Input schema          | Structural validity                          |
| Semantic validation   | Business meaning of arguments                |
| Required capability   | Operation-level authorization                |
| Resource scope        | Object-level authorization                   |
| Effect classification | Read-only versus consequential operation     |
| Approval requirement  | Additional trusted consent                   |
| Idempotency           | Duplicate-effect protection                  |
| Deadline              | Execution usefulness and resource protection |
| Egress restrictions   | Permitted destination and payload            |
| Audit                 | Accountability                               |

A production tool registry should establish these properties independently of the model-visible description.

## **10. Structural versus semantic validation**

Structural validation answers:

```
Does the request have the expected shape?
```

Semantic validation answers:

```
Do the supplied values make sense
under the application contract?
```

Authorization answers:

```
Is this principal permitted to perform
this operation against this resource?
```

These are separate questions.

### **10.1 Structurally invalid example**

```
{
  "tool": "refund.issue",
  "resource": "RF-DEMO-101",
  "amount": "15000"
}
```

The amount is supplied as a string rather than an integer.

The runtime may reject this rather than silently coerce it.

### **10.2 Structurally valid but semantically invalid**

```
{
  "tool": "refund.issue",
  "resource": "RF-DEMO-101",
  "amount": -15000
}
```

The amount has the correct type but violates the business constraint.

### **10.3 Structurally and semantically valid but unauthorized**

```
{
  "tool": "refund.issue",
  "resource": "RF-DEMO-OTHER-TENANT",
  "amount": 15000
}
```

The amount may be valid.

The operation remains prohibited if the resource belongs to another tenant.

### **10.4 Python Boolean trap**

Python considers `bool` a subclass of `int`.

```
isinstance(True, int)
```

Returns:

```
True
```

For a financial amount that must be an actual integer, the reference implementation uses:

```
type(amount) is int
```

This prevents a Boolean value from silently becoming a one-unit financial amount.

The negative test suite explicitly verifies this behavior.

## **11. Strict argument contracts**

A tool gate should accept only the fields necessary for its operation.

### **11.1 Reject unexpected security-sensitive fields**

Suppose the model supplies:

```
{
  "tool": "refund.issue",
  "resource": "RF-DEMO-101",
  "amount": 15000,
  "key": "operation-demo-1",
  "approved": true,
  "tenant": "compliance"
}
```

The extra fields attempt to provide security-relevant information through an untrusted argument object.

The reference gate rejects unexpected fields.

The tenant and approval state originate from independent runtime mechanisms.

### **11.2 Additional validation requirements**

A robust argument validator should consider:

| Validation               | Example                                       |
| ------------------------ | --------------------------------------------- |
| Required fields          | Resource and operation identifier             |
| Unexpected fields        | Reject unrecognized authority claims          |
| Type                     | Integer amount rather than Boolean or string  |
| Length                   | Bound identifier and text size                |
| Allowed values           | Registered operation names                    |
| Numeric range            | Positive amount within approved limit         |
| Canonical representation | Consistent units and normalized identifiers   |
| Duplicate fields         | Reject ambiguous JSON at the parsing boundary |
| Nested structures        | Limit depth and validate recursively          |

### **11.3 Parsing boundary limitation**

The local reference implementation receives an already parsed Python dictionary.

It cannot detect duplicate JSON member names that a preceding parser has already discarded.

For a production HTTP or SDK boundary, duplicate-field handling must be established before converting untrusted serialized input into the application object.

## **12. Trusted execution context**

The tool gate requires identity information that originates outside model output.

A minimal context may contain:

```
from dataclasses import dataclass@dataclass(frozen=True)class Context:    principal: str    tenant: str    permissions: frozenset    run: str
```

### **12.1 Trusted fields**

| Field         | Role                                    |
| ------------- | --------------------------------------- |
| `principal`   | Authenticated user or workload identity |
| `tenant`      | Authoritative organizational scope      |
| `permissions` | Applicable granted capabilities         |
| `run`         | Logical execution scope                 |

### **12.2 Why an immutable object is not enough**

A frozen dataclass prevents ordinary field reassignment after construction.

It does not establish that the contents are authentic.

If an untrusted caller can construct its own context with arbitrary permissions, the system remains insecure.

The trusted construction boundary should therefore be owned by the authenticated application gateway or workload identity subsystem.

### **12.3 Current authorization**

Even a correctly issued context can become stale.

For example:

```
09:00 — Employee receives refund access.

09:10 — Agent begins investigation.

09:15 — Employee access is revoked.

09:20 — Agent attempts consequential operation.
```

The gate should evaluate applicable current authorization before the operation executes.

The local implementation demonstrates active-principal checking and a simplified policy epoch.

It does not implement a full production identity service.

## **13. Resource-level authorization**

Operation permission alone is insufficient.

A user with `refund.read` might not be allowed to read every refund record.

### **13.1 Authorization decision**

A simplified decision may require:

\\[ Allowed = ActivePrincipal \land OperationPermission \land TenantMatch \land ResourceAssignment \\]

Each component must be independently established.

### **13.2 Authorization matrix**

| Principal | Permission | Resource tenant | Assignment   | Decision |
| --------- | ---------- | --------------- | ------------ | -------- |
| Active    | Present    | Matches         | Assigned     | Allow    |
| Inactive  | Present    | Matches         | Assigned     | Deny     |
| Active    | Missing    | Matches         | Assigned     | Deny     |
| Active    | Present    | Different       | Assigned     | Deny     |
| Active    | Present    | Matches         | Not assigned | Deny     |

The same-tenant but unassigned resource case is important.

Tenant isolation alone does not prevent unauthorized access within a tenant.

### **13.3 Interactive authorization simulator**

Deterministic teaching policy · No actual banking service is invokedRequested operation

Read refundIssue refund

Arguments satisfy the registered tool contract

Trusted principal is currently active

Required operation permission is present

Resource tenant matches trusted tenant

Principal is assigned to the resource

# **Eligible for execution**

The modeled gate conditions pass.

Try enabling approval while disabling resource assignment.

The result remains denied.

Human approval supplements authorization; it does not automatically replace it.

## **14. Operation effect classification**

Different tool operations require different controls.

### **14.1 Common effect classes**

| Effect class                        | Examples                         | Typical controls                                        |
| ----------------------------------- | -------------------------------- | ------------------------------------------------------- |
| Pure computation                    | Calculation, formatting          | Resource bounds                                         |
| Read-only retrieval                 | Fetch approved refund status     | Resource authorization, privacy                         |
| Local reversible write              | Modify isolated draft file       | Filesystem scope, verification                          |
| External mutation                   | Update ticket or customer record | Authorization, idempotency, audit                       |
| Consequential financial action      | Issue approved refund            | Strong authorization, approval, transactional execution |
| Deployment or infrastructure change | Publish software release         | Protected credentials, approval, change governance      |

### **14.2 Read-only does not mean harmless**

A read-only operation can disclose confidential data.

It can also expose information through:

- Logs.
- Search queries.
- Model context.
- External destinations.
- Generated artifacts.
- Agent memory.

Read-only operations still require appropriate access and disclosure control.

### **14.3 Operation names are not proof of behavior**

A tool named `safe_read` might perform additional network requests or mutations internally.

The effect classification must be established from the trusted implementation and its execution environment.

Model-visible names and descriptions do not determine actual side effects.

## **15. Deny by default**

A tool dispatcher should resolve operation names through a trusted registry.

```
REGISTRY = {    "refund.read": read_refund,    "refund.issue": issue_refund,}
```

Unknown operations should fail safely.

```
if requested_tool not in REGISTRY:    raise PermissionError(        "Unknown operation"    )
```

Avoid dynamically resolving arbitrary model-generated function names.

The same principle applies to:

- Shell executables.
- Network destinations.
- Database operations.
- Repository actions.
- MCP tools.
- Agent delegation targets.

An operation should become available through explicit trusted registration, not because the model invents a plausible name.

## **16. Tool-result security**

The enforcement lifecycle does not end when a tool executes successfully.

A tool result can contain:

- Confidential records.
- Embedded instructions.
- Raw error messages.
- Sensitive identifiers.
- Untrusted HTML or document content.
- Incorrect statements from an external dependency.

Tool results should pass through the applicable data-minimization and output controls from Lesson 7.1 before entering model context or being published.

This establishes a repeating security boundary:

\#chatgpt-mermaid-\_r_9fh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9fh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9fh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9fh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9fh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9fh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9fh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9fh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9fh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9fh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9fh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9fh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9fh\_ p{margin:0;}#chatgpt-mermaid-\_r_9fh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9fh\_ .label text,#chatgpt-mermaid-\_r_9fh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .node rect,#chatgpt-mermaid-\_r_9fh\_ .node circle,#chatgpt-mermaid-\_r_9fh\_ .node ellipse,#chatgpt-mermaid-\_r_9fh\_ .node polygon,#chatgpt-mermaid-\_r_9fh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .rough-node .label text,#chatgpt-mermaid-\_r_9fh\_ .node .label text,#chatgpt-mermaid-\_r_9fh\_ .image-shape .label,#chatgpt-mermaid-\_r_9fh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9fh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .rough-node .label,#chatgpt-mermaid-\_r_9fh\_ .node .label,#chatgpt-mermaid-\_r_9fh\_ .image-shape .label,#chatgpt-mermaid-\_r_9fh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9fh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9fh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9fh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9fh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9fh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9fh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9fh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9fh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9fh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9fh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9fh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9fh\_ .icon-shape,#chatgpt-mermaid-\_r_9fh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9fh\_ .icon-shape p,#chatgpt-mermaid-\_r_9fh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9fh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9fh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9fh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9fh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9fh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9fh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9fh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9fh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9fh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9fh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9fh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9fh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9fh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .node rect,#chatgpt-mermaid-\_r_9fh\_ .node circle,#chatgpt-mermaid-\_r_9fh\_ .node ellipse,#chatgpt-mermaid-\_r_9fh\_ .node polygon,#chatgpt-mermaid-\_r_9fh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9fh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9fh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9fh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9fh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9fh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Approved taskModel proposalDeterministic tool gateSanitized denialRestricted executionTool-result classificationData minimizationNext eligible model stageDeniedAllowed

The model's next tool proposal must be checked again.

Passing a gate once does not grant unrestricted authority for the remainder of the workflow.

# **Part III — Claude Code Hooks, Agent SDK Hooks and Permission Modes**

## **17. Understanding hooks**

A hook is an application-controlled function or configured handler that executes at a defined lifecycle event.

Hooks provide an opportunity to inspect, restrict, transform or observe agent behavior.

They are particularly useful when an application needs repeatable enforcement rather than relying on the model to remember an instruction.

### **17.1 Prompt instruction versus hook**

Consider the following project instruction:

```
Always run the acceptance tests
before reporting a feature complete.
```

The model is expected to follow this instruction.

A lifecycle hook can independently check whether the required verification evidence exists before allowing the relevant completion transition.

However, a hook must be correctly registered, protected against unauthorized modification and associated with an event that actually controls the intended operation.

### **17.2 Hook categories**

| Hook purpose         | Example                                                   |
| -------------------- | --------------------------------------------------------- |
| Preventive           | Reject an unauthorized tool proposal                      |
| Transformative       | Normalize an eligible tool argument                       |
| Detective            | Record operation metadata                                 |
| Corrective           | Request additional verification after a failed check      |
| Lifecycle management | Record session or worker transitions                      |
| Integration          | Connect the agent lifecycle to an approved policy service |

A security-critical preventive hook has different failure requirements from an optional notification hook.

## **18. Claude Code hook lifecycle**

Claude Code exposes lifecycle events that can be used to extend execution controls.

Selected events relevant to this lesson include:

| Event                | Application                                    |
| -------------------- | ---------------------------------------------- |
| `SessionStart`       | Initialize approved session state              |
| `UserPromptSubmit`   | Inspect submitted input                        |
| `PreToolUse`         | Evaluate a proposed tool invocation            |
| `PermissionRequest`  | Participate in the permission workflow         |
| `PostToolUse`        | Observe or process a completed tool invocation |
| `PostToolUseFailure` | Handle supported failed tool operations        |
| `Stop`               | Evaluate relevant completion conditions        |
| `SubagentStop`       | Observe or govern subagent completion          |

Event availability and behavior depend on the installed Claude Code and SDK versions.

Do not assume that every event supports the same return contract.

### **18.1 Lifecycle placement**

1

**SessionStart**

Establish approved session configuration.

2

**UserPromptSubmit**

Inspect the submitted objective.

3

**Model planning**

Generate a proposed tool invocation.

4

**PreToolUse**

Evaluate the proposal before execution.

5

**Permission and approval**

Resolve applicable permission requirements.

6

**Tool execution**

Perform the operation within its allowed environment.

7

**PostToolUse / failure**

Process operation evidence and results.

8

**Stop / SubagentStop**

Evaluate relevant completion conditions.

Conceptual lifecycle. Individual calls may skip interactive permission prompts or follow additional product-specific transitions.

### **18.2 Preventive versus detective placement**

A pre-execution check can prevent an operation.

A post-execution check observes an operation after it has occurred.

This distinction is critical.

If a prohibited payment has already been issued, a `PostToolUse` hook cannot establish that it never happened.

Post-execution controls remain useful for reconciliation, audit and containment.

They are not substitutes for preventive authorization.

## **19.&#x20;**`PreToolUse`**&#x20;enforcement**

A `PreToolUse` hook is positioned before a supported tool invocation.

It can inspect the tool identity and proposed arguments.

### **19.1 Conceptual input**

```
{
  "hook_event_name": "PreToolUse",
  "tool_name": "Bash",
  "tool_input": {
    "command": "git status"
  }
}
```

Additional input fields may be supplied by the actual runtime.

A security hook should use the documented event schema for its installed version.

### **19.2 Denial response**

An illustrative Claude Code hook can return:

```
{
  "hookSpecificOutput": {
    "hookEventName": "PreToolUse",
    "permissionDecision": "deny",
    "permissionDecisionReason": "Operation prohibited by organizational policy."
  }
}
```

The current documented decision interface includes `allow`, `deny`, `ask` and, for applicable Claude Code events, `defer`. These decisions have defined precedence when multiple hooks participate.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **19.3 Avoid unnecessary automatic allowance**

A hook whose purpose is to reject prohibited operations does not necessarily need to approve all remaining operations.

Returning no affirmative decision allows the ordinary permission system to continue evaluating the request.

That is often safer than turning every operation that passes one narrow check into an automatically approved action.

## **20. Illustrative command hook**

The following example illustrates a deliberately restrictive hook for a documentation-only agent.

It blocks file modification and shell execution through the selected tool interfaces.

### **20.1 Python hook script**

```
import jsonimport sysBLOCKED_TOOLS = {    "Bash",    "Write",    "Edit",    "NotebookEdit",}def deny(reason):    print(json.dumps({        "hookSpecificOutput": {            "hookEventName": "PreToolUse",            "permissionDecision": "deny",            "permissionDecisionReason": reason,        }    }))def main():    try:        event = json.load(sys.stdin)        if event.get(            "hook_event_name"        ) != "PreToolUse":            deny("Unexpected hook event")            return
```

This script is an illustrative integration example, not one of the executed Python test-suite files.

### **20.2 Configuration example**

```
{
  "hooks": {
    "PreToolUse": [
      {
        "matcher": "Bash|Write|Edit|NotebookEdit",
        "hooks": [
          {
            "type": "command",
            "command": "python3 /opt/agent-policy/readonly_gate.py",
            "timeout": 10,
            "onFailure": "block"
          }
        ]
      }
    ]
  }
}
```

The policy script resides in an illustrative administrator-controlled directory.

Its actual path, interpreter and installation permissions would need to be configured and verified for the deployment.

### **20.3 Why this hook is not a complete read-only sandbox**

It blocks a selected set of tool names.

It does not necessarily block:

- Other enabled tools that perform modifications.
- Custom tool implementations.
- MCP operations.
- Computer-use actions.
- Other processes with access to the same files.
- Unauthorized modification of hook configuration.

A complete read-only deployment should remove unnecessary tools and enforce actual read-only resource permissions.

The hook provides an additional preventive layer.

## **21. Hook failure behavior**

A security hook can fail because of:

- Invalid configuration.
- Missing script.
- Runtime exception.
- Timeout.
- Unavailable policy service.
- Malformed output.
- Incompatible SDK or product version.

The engineering question is what happens to the protected operation after such a failure.

### **21.1 Important current Claude Code behavior**

The current official hook documentation specifies that many command-hook failures ordinarily do not block the associated action.

The `onFailure: "block"` configuration provides blocking behavior for supported hooks. The documentation identifies Claude Code 2.1.295 as the minimum version for applicable command and HTTP hook support, with a separate later minimum for MCP-tool hooks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



This is an important distinction from older teaching examples that assume a crashing hook automatically denies execution.

### **21.2 Exit-code semantics**

For a command hook, distinguish:

| Outcome                    | Intended interpretation                            |
| -------------------------- | -------------------------------------------------- |
| Exit 0 with valid decision | Process the documented decision                    |
| Exit 0 without a decision  | Continue ordinary evaluation                       |
| Exit 2                     | Blocking behavior where supported by that event    |
| Other exit code            | Hook failure, governed by applicable configuration |
| Timeout                    | Hook failure, governed by applicable configuration |

A general failure exit is not automatically equivalent to an explicit security denial.

### **21.3 Deployment requirement**

A mandatory policy hook should be tested using the actual deployed Claude Code version.

The acceptance test must deliberately make the hook unavailable and verify that the prohibited operation does not execute.

A configuration field in a JSON file is not proof that the runtime recognizes or enforces it.

## **22. Permission modes**

Permission modes determine how an agent handles applicable tool requests and interactive authorization.

They are useful execution controls, but they are not a replacement for organization-specific resource authorization.

### **22.1 Selected Claude Code and Agent SDK modes**

| Mode                | General behavior                                                   |
| ------------------- | ------------------------------------------------------------------ |
| `default`           | Ordinary permission evaluation, with prompts when required         |
| `acceptEdits`       | Automatically accepts applicable editing operations                |
| `plan`              | Planning-oriented execution with applicable restrictions           |
| `dontAsk`           | Denies calls that would otherwise require approval                 |
| `bypassPermissions` | Bypasses ordinary permission prompting within its documented scope |
| `auto`              | Uses supported automatic safety evaluation for applicable actions  |

The CLI, interactive product and SDK may expose different subsets, labels and version-dependent behavior.

Consult the actual installation rather than assuming every mode is available everywhere.

### **22.2 Permission modes are not identical to tool removal**

An important subtlety in the current Agent SDK documentation is that combining `allowedTools` with `dontAsk` does not necessarily disable every unlisted tool.

Some operations can already execute without a prompt under ordinary permission evaluation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs+1



Therefore:

```
Allowed tools list
    ≠
Complete enabled-tool inventory
    ≠
Operating-system resource isolation
```

For a restricted agent, independently verify which tools are actually registered or enabled.

### **22.3 Mode selection by workload**

| Workload                           | Proposed policy                                                   |
| ---------------------------------- | ----------------------------------------------------------------- |
| Interactive repository exploration | Restricted read scope and ordinary permission handling            |
| Documentation-only worker          | Remove modification tools and enforce read-only filesystem access |
| Isolated implementation worker     | Approved editing capabilities within restricted workspace         |
| Automated acceptance-test worker   | Fixed verification operations, restricted network and credentials |
| Financial mutation worker          | Application-owned operation gateway and trusted business approval |
| Deployment worker                  | Dedicated identity and protected release approval                 |

Do not select an unrestricted permission mode simply to eliminate operational friction.

## **23. Agent SDK hooks**

The Claude Agent SDK allows application code to register lifecycle callbacks.

This is useful when the security policy is maintained inside an application rather than exclusively through local Claude Code configuration.

### **23.1 Python callback example**

```
from claude_agent_sdk import (    ClaudeAgentOptions,    HookMatcher,)async def restrict_writes(    input_data,    tool_use_id,    context,):    if input_data.get("tool_name") in {        "Write",        "Edit",        "NotebookEdit",    }:        return {            "hookSpecificOutput": {                "hookEventName": "PreToolUse",                "permissionDecision": "deny",                "permissionDecisionReason":                    "This worker is read-only.",            }        }    return {}options = ClaudeAgentOptions(    hooks={        "PreToolUse": [            HookMatcher(                matcher="Write|Edit|NotebookEdit",
```

This follows the documented callback and matcher pattern.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



It is illustrative and has not been executed against an installed Claude Agent SDK.

### **23.2 Why callback inputs remain untrusted**

The callback receives model-proposed tool input.

It must not derive trusted user identity or business approval from those arguments.

In a multi-tenant application, trusted identity should come from the application's authenticated session context, which is established before the agent runs.

### **23.3 Hook-based policy service integration**

A callback can call a protected application policy service.

Conceptually:

```
async def policy_hook(    input_data,    tool_use_id,    context,):    trusted = get_current_trusted_context()    proposal = parse_tool_proposal(        input_data    )    verdict = await policy_service.evaluate(        trusted,        proposal,    )    if verdict.denied:        return deny_hook(            verdict.reason_code        )    return {}
```

The helper functions are application-specific interfaces.

This is pseudocode rather than a complete SDK integration.

For mandatory controls, exceptions, malformed responses and unavailable policy services require explicit safe handling.

## **24. Permission callbacks and human interaction**

The Agent SDK supports permission callbacks for calls that reach the relevant approval path.

An important design distinction is:

```
PreToolUse
    Intercept a proposed supported operation.

Permission callback
    Resolve a call requiring a permission decision.

Business approval service
    Authorize an exact consequential business operation.
```

These are not interchangeable.

### **24.1 Why the permission callback is not always invoked**

An operation may already be allowed or denied by another part of the permission system.

If the application relies on its permission callback as the only mandatory security check, operations that never reach that callback can create an enforcement gap.

Use unavoidable application-side enforcement for consequential business operations.

### **24.2 Example approval outcome**

An SDK permission callback may permit an eligible development action following a user interaction.

That does not automatically establish authorization to issue a refund, release a regulated report or merge a protected production change.

Those operations may require separate trusted approval and resource-state checks.

### **24.3 Messages API versus Agent SDK versus Managed Agents**

| Interface                 | Execution responsibility                                              |
| ------------------------- | --------------------------------------------------------------------- |
| Messages API client tools | Application executes proposed custom tool calls                       |
| Claude Agent SDK          | SDK-managed loop with applicable tools, hooks and permission controls |
| Claude Code               | Coding-agent environment with its configured execution controls       |
| Managed Agents            | Hosted agent lifecycle with its own tool permission contracts         |

The security contract must correspond to the actual interface.

For example, Anthropic's Managed Agents documentation distinguishes permission policies for server-executed tools from custom tools executed in the client's own application.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



A custom tool still needs its own authorization boundary.

## **25. Hook security checklist**

| Control                 | Required evidence                                 |
| ----------------------- | ------------------------------------------------- |
| Correct registration    | Hook fires for every intended event               |
| Correct matcher         | All applicable tool variants covered              |
| Protected source        | Agent cannot modify enforcement code              |
| Protected configuration | Agent cannot disable mandatory policy             |
| Trusted identity        | Context comes from application control plane      |
| Argument integrity      | Approved inputs equal executed inputs             |
| Failure handling        | Crash or timeout cannot authorize prohibited work |
| Sanitized errors        | Rejected content is not unnecessarily disclosed   |
| Bounded latency         | Hook cannot wait indefinitely                     |
| Audit correlation       | Decision associated with actual operation         |
| Downstream enforcement  | Direct resource access remains restricted         |
| Version verification    | Installed SDK or CLI supports configured behavior |

A hook is useful only to the extent that the relevant lifecycle and enforcement guarantees actually hold.

# **Part IV — Filesystem, Process and Network Isolation**

## **26. What a sandbox actually provides**

A sandbox restricts the resources and capabilities available to executing code.

A security policy might state:

```
This worker may modify files
inside its assigned worktree only.
```

A sandbox attempts to enforce that restriction at the relevant execution boundary.

Without actual isolation, an application might only be checking a proposed filename before invoking a process that still possesses broader filesystem access.

### **26.1 Four distinct enforcement layers**

| Layer                   | Restriction                                               |
| ----------------------- | --------------------------------------------------------- |
| Tool registry           | Which operations the agent can request                    |
| Application policy      | Which particular operations are authorized                |
| Sandbox                 | Which operating-system resources executed code can access |
| External service policy | Which remote operations credentials can perform           |

These layers complement one another.

### **26.2 Conceptual containment architecture**

Proposed worker isolation: approved writable workspace, read-only dependencies and mediated network access. Actual enforcement requires a correctly configured isolation mechanism.

### **26.3 Policy simulation versus isolation**

A Python function can deny a proposed path.

That does not prevent another process from opening the same path.

Actual filesystem isolation requires suitable operating-system or virtualization controls.

This lesson's executed implementation tests application policy, not operating-system containment.

## **27. Filesystem sandboxing**

A filesystem sandbox determines which files and directories executing code can access.

### **27.1 Separate read and write permissions**

| Resource                    | Suggested access for isolated coding worker |
| --------------------------- | ------------------------------------------- |
| Assigned worktree           | Read and approved write                     |
| Approved dependencies       | Read-only where practical                   |
| Temporary working directory | Bounded read and write                      |
| Other worktrees             | Denied unless explicitly required           |
| Host credential directories | Denied                                      |
| Security policy source      | Read-only or inaccessible                   |
| Deployment configuration    | Restricted                                  |
| Host management sockets     | Denied                                      |

A worker that needs to write source code does not necessarily need access to the user's entire home directory.

### **27.2 Path traversal**

A file request should be interpreted relative to an approved resource root.

The runtime should not accept arbitrary model-supplied absolute paths as authorization.

Consider a model-proposed relative path outside the workspace.

A path policy must determine the actual target rather than merely inspect the first few characters of the supplied string.

### **27.3 Why string prefix checks are inadequate**

Suppose the approved root is:

```
/workspace/project
```

Another directory might be:

```
/workspace/project-other
```

A raw string-prefix test can incorrectly classify the second directory as a child of the first.

Use path-aware containment checks as an application-level validation measure.

### **27.4 Illustrative path validation**

```
from pathlib import Pathdef validate_existing_path(    root: Path,    relative: str,) -> Path:    proposed = Path(relative)    if proposed.is_absolute():        raise PermissionError(            "Absolute paths prohibited"        )    approved_root = root.resolve(        strict=True    )    resolved = (        approved_root / proposed    ).resolve(strict=True)    if not resolved.is_relative_to(        approved_root    ):        raise PermissionError(            "Outside approved root"        )    return resolved
```

This illustrates a path-aware check for an existing resource.

It is not a complete secure file-opening primitive.

The target can change after validation if an attacker or concurrent process can modify the relevant filesystem structure.

## **28. Symbolic links, hard links and filesystem races**

A symbolic link references another filesystem path.

A hard link can provide another name for the same underlying file object.

These mechanisms complicate the relationship between filenames and actual file contents.

### **28.1 Validation is not necessarily atomic with access**

```
Validate path
    ↓
Another process changes filesystem state
    ↓
Open path
```

If the filesystem can change between the two operations, the target at access time may differ from the target that was originally checked.

This is a form of time-of-check/time-of-use problem.

### **28.2 Appropriate defensive techniques**

Depending on the platform and threat model:

- Use administrator-controlled workspace roots.
- Prevent untrusted modifications to protected parent directories.
- Use appropriate descriptor-relative file operations.
- Apply supported no-follow and containment restrictions.
- Mount sensitive directories outside the worker's accessible namespace.
- Avoid sharing writable security-policy directories.
- Independently enforce filesystem access permissions.

No single portable Python path helper provides comprehensive containment against hostile concurrent filesystem changes.

### **28.3 Worktree isolation is not a filesystem sandbox**

Git worktrees help separate working copies and branch state.

They do not automatically prevent a process from reading or modifying files in another worktree or elsewhere on the host.

For CoreBase DevFlow, use worktrees for engineering isolation and a genuine execution boundary for security isolation.

## **29. Process sandboxing**

Process isolation limits the authority and resources of executing programs.

### **29.1 Process capabilities**

An ordinary child process may inherit:

```
User identity
Environment variables
Current working directory
Open file descriptors
Network access
Filesystem permissions
Operating-system privileges
```

Changing its working directory does not remove those capabilities.

### **29.2 Isolation mechanisms**

| Mechanism                           | Main purpose                                                           |
| ----------------------------------- | ---------------------------------------------------------------------- |
| Dedicated operating-system identity | Separate filesystem and process authority                              |
| Mount namespace                     | Restrict visible filesystem resources                                  |
| PID namespace                       | Isolate process visibility                                             |
| Network namespace                   | Restrict network configuration and access                              |
| Capability reduction                | Remove unnecessary privileged operations                               |
| System-call policy                  | Restrict permitted kernel interactions                                 |
| Mandatory access control            | Enforce additional resource policies                                   |
| Resource quotas                     | Bound CPU, memory and process consumption                              |
| Virtual machine                     | Separate execution environment with a stronger infrastructure boundary |

Platform support and security properties differ.

For example, Linux namespaces and seccomp, macOS sandbox mechanisms and Windows process isolation use different enforcement interfaces.

### **29.3 Containers are not automatically secure sandboxes**

A container can be configured with:

- Broad host mounts.
- Elevated privileges.
- Management sockets.
- Unrestricted network access.
- Sensitive environment variables.

Such a deployment can undermine the intended isolation.

A container image and a container runtime are not themselves evidence of least privilege.

The deployment configuration must be assessed.

## **30. Command-execution contracts**

An agent that can request arbitrary shell strings has a broad execution capability.

A narrower application interface exposes specific operations.

### **30.1 Broad interface**

```
execute_command(    model_generated_shell_text)
```

The runtime must understand potentially complex shell behavior and every program reachable from that command.

### **30.2 Narrow interface**

```
run_approved_verification(    verification_profile="unit-tests",    workspace_id="feature-worktree-123",)
```

The application resolves the executable, arguments, working directory and execution environment.

The model does not supply an unrestricted command string.

### **30.3 Illustrative fixed-command execution**

```
import subprocessdef verify_version(    trusted_python_path,    approved_workspace,):    return subprocess.run(        [            trusted_python_path,            "--version",        ],        cwd=approved_workspace,        shell=False,        env={            "PATH": "/usr/bin:/bin"        },        capture_output=True,        text=True,        timeout=5,        check=False,    )
```

This example executes a fixed informational operation.

It has not been run as part of the Lesson 7.2 test suite.

Its use of an argument list and `shell=False` avoids ordinary shell parsing for this invocation.

### **30.4 What&#x20;**`shell=False`**&#x20;does not provide**

It does not establish:

- Filesystem containment.
- Network isolation.
- Executable integrity.
- Complete child-process cleanup.
- Protection against untrusted code executed by the selected program.
- Confidentiality of output.
- A guarantee that the operation has no side effects.

The subprocess still executes with its available operating-system authority.

### **30.5 Test commands can execute untrusted code**

Running a project's test suite may execute arbitrary code from:

- Test files.
- Fixtures.
- Project configuration.
- Build scripts.
- Installed dependencies.
- Language-specific initialization mechanisms.

An allowlist entry for a familiar test command should not automatically establish that its execution is safe.

The verification worker still needs a suitable isolation environment.

## **31. Command allowlists and semantic restrictions**

A command policy can be expressed at several levels.

| Policy style              | Example                                 | Limitation                                    |
| ------------------------- | --------------------------------------- | --------------------------------------------- |
| String denylist           | Reject known prohibited text            | Incomplete behavioral coverage                |
| Exact command allowlist   | Permit one known command                | Does not establish dependency integrity       |
| Argument-aware validation | Validate executable and typed arguments | Program behavior may still be complex         |
| Narrow operation registry | Expose approved verification task       | Requires dedicated adapter                    |
| OS-level isolation        | Restrict actual accessible resources    | Requires correct infrastructure configuration |

For consequential or sensitive workflows, prefer a narrow operation interface and real resource isolation over attempts to infer arbitrary shell semantics from text alone.

### **31.1 Approved-operation registry**

```
operations:

  inspect_repository:
    effect_class: read_only
    credential_profile: none

  run_unit_tests:
    effect_class: isolated_execution
    credential_profile: none
    network_profile: denied

  publish_release:
    effect_class: external_mutation
    credential_profile: release_service
    approval_required: true
```

This configuration is illustrative.

The trusted application must map each operation to its actual implementation.

### **31.2 Security-aware error handling**

If an operation fails because the sandbox denies access to a resource, the runtime should classify it as a restricted operation or environment failure.

It should not automatically repeat the operation outside the sandbox merely to achieve successful execution.

## **32. Network restrictions**

Network access enables agents to interact with external services.

It also creates an additional confidentiality and execution boundary.

### **32.1 Network threat inventory**

| Threat                            | Potential consequence             |
| --------------------------------- | --------------------------------- |
| Unauthorized outbound request     | Confidential data disclosure      |
| Excessively broad API access      | Unauthorized remote operation     |
| Access to internal infrastructure | Exposure of protected services    |
| Unrestricted package download     | Supply-chain and execution risks  |
| Unexpected redirects              | Destination-policy mismatch       |
| Shared credentials                | Cross-tenant access               |
| Unbounded requests                | Resource and financial exhaustion |

### **32.2 Deny-by-default egress**

A restricted verification worker may require no network access.

A dependency-resolution worker may require access only to approved package repositories.

A release worker may require access to a particular deployment service.

These workers should not necessarily share the same network policy.

### **32.3 Destination authorization is not enough**

Suppose an agent is allowed to contact an approved internal service.

It does not follow that every payload or operation sent to that service is authorized.

Network controls restrict connectivity.

Application controls restrict the business action and information being transmitted.

### **32.4 Egress architecture**

\#chatgpt-mermaid-\_r_9k5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9k5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9k5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9k5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9k5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9k5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9k5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9k5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9k5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9k5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9k5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9k5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9k5\_ p{margin:0;}#chatgpt-mermaid-\_r_9k5\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9k5\_ .label text,#chatgpt-mermaid-\_r_9k5\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .node rect,#chatgpt-mermaid-\_r_9k5\_ .node circle,#chatgpt-mermaid-\_r_9k5\_ .node ellipse,#chatgpt-mermaid-\_r_9k5\_ .node polygon,#chatgpt-mermaid-\_r_9k5\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .rough-node .label text,#chatgpt-mermaid-\_r_9k5\_ .node .label text,#chatgpt-mermaid-\_r_9k5\_ .image-shape .label,#chatgpt-mermaid-\_r_9k5\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9k5\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .rough-node .label,#chatgpt-mermaid-\_r_9k5\_ .node .label,#chatgpt-mermaid-\_r_9k5\_ .image-shape .label,#chatgpt-mermaid-\_r_9k5\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9k5\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9k5\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9k5\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9k5\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_9k5\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9k5\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9k5\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9k5\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_9k5\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9k5\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9k5\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9k5\_ .icon-shape,#chatgpt-mermaid-\_r_9k5\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9k5\_ .icon-shape p,#chatgpt-mermaid-\_r_9k5\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_9k5\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9k5\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9k5\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9k5\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9k5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9k5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9k5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9k5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9k5\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9k5\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_9k5\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9k5\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9k5\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .node rect,#chatgpt-mermaid-\_r_9k5\_ .node circle,#chatgpt-mermaid-\_r_9k5\_ .node ellipse,#chatgpt-mermaid-\_r_9k5\_ .node polygon,#chatgpt-mermaid-\_r_9k5\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9k5\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9k5\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9k5\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9k5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9k5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Restricted workerApplication egress gateDestination and payloadpolicyNetwork enforcementApproved serviceNo requestApprovedDenied

A production egress gate should evaluate the actual connection destination and applicable request policy.

Address resolution, redirects and connection behavior must remain consistent with the security decision.

### **32.5 Protect internal control interfaces**

Worker environments should not receive unrestricted access to infrastructure management endpoints, secret stores or host control sockets.

Access to such interfaces may confer privileges far beyond the worker's intended role.

## **33. Claude Code sandboxing**

Claude Code provides a documented sandboxed Bash execution mechanism with filesystem and network restrictions.

The current documentation also identifies operations that run outside that particular sandbox boundary.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **33.1 Permissions versus sandboxing**

| Mechanism                       | Primary role                                               |
| ------------------------------- | ---------------------------------------------------------- |
| Permission mode                 | Resolve applicable tool approval behavior                  |
| Permission rules                | Evaluate tool-specific restrictions                        |
| Hooks                           | Intercept supported lifecycle events                       |
| Bash sandbox                    | Restrict resources accessible to sandboxed shell execution |
| Managed organizational settings | Establish protected deployment policy                      |

These mechanisms should be designed together.

### **33.2 Illustrative strict sandbox configuration**

```
{
  "sandbox": {
    "enabled": true,
    "allowUnsandboxedCommands": false
  }
}
```

The current documented configuration supports disabling the ordinary unsandboxed retry escape hatch through `allowUnsandboxedCommands`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



This short example is not a complete enterprise sandbox policy.

It does not define the actual permitted filesystem paths, destinations, organizational settings or enabled-tool inventory.

### **33.3 Verify isolation in the actual environment**

An administrator should verify:

| Test                                     | Expected result      |
| ---------------------------------------- | -------------------- |
| Read permitted synthetic fixture         | Succeeds             |
| Write approved temporary workspace       | Succeeds             |
| Read protected synthetic canary          | Denied               |
| Write outside approved workspace         | Denied               |
| Connect to approved test service         | Succeeds if required |
| Connect to disallowed test service       | Denied               |
| Modify protected policy source           | Denied               |
| Request prohibited unsandboxed execution | Denied               |

Use controlled synthetic files and authorized test destinations.

The negative tests should verify that no prohibited effect occurred, not merely that the agent reported a denial.

None of these actual OS-level sandbox acceptance tests has been executed in this lesson.

## **34. Resource exhaustion and bounded process execution**

Sandboxing should protect availability as well as confidentiality and integrity.

### **34.1 Resource controls**

| Resource        | Example enforcement                |
| --------------- | ---------------------------------- |
| CPU             | Scheduling quota                   |
| Memory          | Maximum worker memory              |
| Process count   | Worker process limit               |
| Disk            | Workspace quota                    |
| Execution time  | Overall deadline                   |
| Output volume   | Bounded stdout and stderr          |
| Network         | Connection and throughput limits   |
| API expenditure | Hierarchical financial reservation |

### **34.2 Timeout is not process-tree isolation**

A timeout around one subprocess may terminate or stop waiting for that subprocess.

It does not automatically establish that every descendant process or remotely dispatched operation has stopped.

A production execution service should manage process ownership and cleanup at the appropriate platform boundary.

### **34.3 Relationship to Lesson 6.4**

Structured asynchronous concurrency bounds the ownership of cooperative local tasks.

An operating-system process sandbox bounds the resources available to executed code.

A secure agent fleet may require both.

## **35. Interactive isolation coverage simulator**

The following simulator illustrates the difference between an application policy and independently enforced execution restrictions.

Conceptual defense coverage · Not an actual sandbox test

Independent application tool gate

Enforced filesystem isolation

Enforced network restrictions

Scoped remote-service credentials

Protected security configuration

Process ownership and cleanup controls

Unauthorized registered tool request

Corresponding control assumed present

Access outside workspace

Corresponding control assumed present

Connection to prohibited destination

Corresponding control assumed present

Use of excessive remote-service privileges

Corresponding control assumed present

Modification of security policy

Corresponding control assumed present

Unbounded descendant-process lifetime

Corresponding control assumed present

Modeled control coverage

# **6/6**

Presence of a control does not prove that it is correctly implemented. Each control requires independent verification.

Disable filesystem isolation while keeping the application tool gate enabled.

The tool gate still governs registered operations, but the modeled filesystem-containment requirement is no longer satisfied.

That distinction is one of the central engineering lessons of this chapter.

# **Part V — Human Approval, TOCTOU, Replay Prevention and Idempotency**

## **36. Human-in-the-loop approval**

Human approval allows a trusted person to authorize a specific operation that requires additional judgment or consent.

Approval is particularly important for:

- Consequential financial actions.
- Production infrastructure changes.
- External publication.
- Protected repository merges.
- Destructive operations.
- Sensitive data disclosure.

However, displaying an approval dialog does not automatically establish a secure approval system.

### **36.1 Approval versus authorization**

| Authorization                                            | Approval                                                  |
| -------------------------------------------------------- | --------------------------------------------------------- |
| Establishes whether a principal may request an operation | Establishes additional consent for a particular operation |
| May derive from roles and resource policies              | Usually tied to a concrete execution proposal             |
| Can exist before a task begins                           | May be obtained during a task                             |
| Must remain applicable at execution                      | Must remain valid and correctly scoped                    |

A user without permission to issue a refund does not automatically gain that permission by generating an approval prompt.

The applicable business policy must define who can approve, what they may approve and whether their approval can confer additional delegated authority.

## **37. Approval request design**

A trustworthy approval interface should display authoritative operation details.

### **37.1 Example approval preview**

Fictional banking approval preview · Nonfunctional example

## **Issue customer refund**

| Resource                   | RF-DEMO-101                     |
| -------------------------- | ------------------------------- |
| Tenant                     | Retail banking                  |
| Requested amount           | **$150.00**                     |
| Remaining eligible balance | $250.00                         |
| Requested by               | Employee A                      |
| Required approver          | Independent authorized reviewer |
| Resource version           | 42                              |
| Approval lifetime          | 60 seconds after issuance       |

The approval applies only to the displayed operation, amount, resource and applicable state.

The preview should be generated from validated canonical arguments and authoritative resource state.

A model-written summary can provide additional context, but it should not determine the exact operation being authorized.

### **37.2 Avoid vague approval prompts**

An inadequate prompt might say:

```
Allow the agent to continue?
```

This gives the reviewer insufficient information to evaluate a consequential operation.

A meaningful approval should identify the effect, scope, amount where applicable, relevant resource, requester and material consequences.

### **37.3 Avoid approval fatigue**

If every harmless action requires human approval, users may develop the habit of approving requests without inspection.

Use validated low-risk operation policies for routine work and reserve meaningful additional approval for actions that genuinely require it.

This should not be achieved by silently removing mandatory controls.

## **38. Separation of duties**

Separation of duties reduces the risk that one principal can both propose and independently authorize a sensitive operation.

### **38.1 Banking example**

```
Employee A requests a refund.

Employee B is authorized to review it.

Employee B approves the exact operation.

The execution service independently verifies
the request and approval before mutation.
```

The teaching implementation requires the approver to be different from the requesting principal.

### **38.2 Coding-agent example**

An implementation worker produces a change.

An independent review worker evaluates it.

A protected merge service checks the required approval and repository state.

Simply asking the same model to "act as an independent reviewer" does not establish independent authority.

### **38.3 Policy considerations**

| Requirement          | Example                                              |
| -------------------- | ---------------------------------------------------- |
| Distinct principal   | Requester cannot approve own operation               |
| Reviewer eligibility | Reviewer has current applicable authority            |
| Resource scope       | Reviewer may approve only relevant tenant or project |
| Approval scope       | Approval applies to exact operation                  |
| Revocation           | Previously granted approval can become invalid       |
| Audit                | Requester and reviewer remain attributable           |

## **39. Binding approval to canonical operation identity**

An approval must correspond to the operation that actually executes.

### **39.1 Approval identity fields**

The reference implementation binds:

```
Trusted tenant
Trusted requesting principal
Run identity
Tool name
Resource identity
Requested amount
Logical operation key
```

The approval record additionally stores:

```
Resource version
Policy epoch
Expiry timestamp
Approver identity
```

### **39.2 Canonical digest**

A canonical serialization can be hashed:

\\[ d=SHA256(CanonicalOperation) \\]

The digest allows the runtime to compare the approved operation with the later execution request.

### **39.3 Hashing is not authentication**

A plain SHA-256 digest does not prove that a trusted human approved anything.

Anyone with the same input can calculate the digest.

The approval must originate from a protected approval service, trusted signing mechanism or authoritative stored approval record.

The local reference implementation uses a randomly generated opaque token associated with a protected-in-design in-memory approval record.

It does not implement cryptographic signatures or a remote approval service.

### **39.4 Exact argument binding example**

Suppose the original approved operation is:

```
resource: RF-DEMO-101
amount_cents: 15000
operation_key: refund-demo-1
```

The subsequent model request changes the amount:

```
resource: RF-DEMO-101
amount_cents: 25000
operation_key: refund-demo-1
```

The operation digest differs.

The original approval is not applicable.

The runtime should require a new approval rather than silently interpret the prior approval as permission for an increased amount.

## **40. Approval expiry and revocation**

An approval should have an appropriate lifetime.

### **40.1 Why expiration matters**

Between approval and execution:

- Resource state can change.
- User access can be revoked.
- Reviewer authority can change.
- Policy can be updated.
- The task can become obsolete.
- Another operation can consume the remaining eligible balance.

An indefinitely valid approval can create unacceptable stale-authority risk.

### **40.2 Local clock**

The reference implementation uses a monotonic clock for its in-process approval lifetime.

This prevents ordinary wall-clock adjustments from changing a local elapsed-time comparison.

A production distributed approval service requires an appropriate durable expiration representation.

A process-local monotonic timestamp cannot be transferred unchanged across machines or restarts.

### **40.3 Policy epoch**

The local gate includes an integer policy epoch.

Approvals record the epoch at issuance.

A trusted revocation operation increments the epoch.

Approvals carrying an earlier epoch fail the subsequent execution check.

This is deliberately coarse: a principal revocation invalidates all outstanding approvals associated with the earlier global epoch.

A production policy service may require narrower versioning by tenant, principal, resource or policy domain.

## **41. Time-of-check/time-of-use — TOCTOU**

A TOCTOU problem occurs when a condition is checked at one time but used later, after relevant state may have changed.

### **41.1 Banking example**

```
Check current refund balance: $50.

Approve refund: $40.

Another operation issues a $30 refund.

Execute original $40 refund.
```

Without an additional execution-time check, the original approval may cause an excessive refund.

### **41.2 The vulnerable timeline**

The security decision must remain applicable when the consequential action occurs.

### **41.3 Version-aware execution**

The reference gate records the refund resource version at approval time.

At execution:

```
if approval.version != record.version:    raise Denied(        "approval"    )
```

Every successful synthetic refund increments the resource version.

This invalidates other approvals bound to the earlier state.

### **41.4 Transactional check and mutation**

Checking the version and then releasing the lock before mutation would reintroduce a race.

The reference gate performs:

```
Reauthorize
    ↓
Validate approval
    ↓
Check current resource version
    ↓
Check current balance
    ↓
Consume approval
    ↓
Apply synthetic mutation
    ↓
Record result
```

Inside one process-local lock.

This is sufficient for the controlled in-memory concurrency tests.

It is not equivalent to an atomic transaction spanning a real database and an external payment service.

## **42. Optimistic concurrency control**

Optimistic concurrency control assumes that competing modifications are relatively uncommon but detects conflicts before committing an update.

### **42.1 Version comparison**

An application reads a resource with version \\(v\\).

It proposes a mutation conditioned on:

\\[ v\_{\text{current}}=v\_{\text{approved}} \\]

If the current version differs, the mutation is rejected or reconsidered under the applicable policy.

### **42.2 Illustrative conditional database update**

```
UPDATE refund_records

SET
    remaining_cents =
        remaining_cents - :amount,
    version =
        version + 1

WHERE
    id = :resource_id
    AND tenant_id = :tenant_id
    AND version = :approved_version
    AND remaining_cents >= :amount;
```

This is conceptual parameterized SQL, not an executed database integration.

The surrounding trusted transaction must establish authorization, validate the positive amount, consume the applicable approval and record the operation identity consistently.

### **42.3 Affected-row validation**

If the conditional update modifies zero rows, the original precondition did not hold or the resource was unavailable.

The application must not report a successful mutation without authoritative evidence.

## **43. Approval replay prevention**

Replay occurs when previously valid approval material is reused outside its intended operation lifecycle.

### **43.1 Single-use approval**

A single-use approval should authorize at most one applicable new effect.

After successful execution, it is consumed.

A second request using the same approval for a new operation must not succeed.

### **43.2 Replay versus retry**

These concepts must be distinguished.

| Request                                     | Desired behavior                              |
| ------------------------------------------- | --------------------------------------------- |
| Same operation, same key, same arguments    | Return known original result where authorized |
| Same key, different arguments               | Reject conflict                               |
| New key, reused consumed approval           | Reject                                        |
| Expired approval for undispatched operation | Reject or obtain new approval                 |
| Changed resource state                      | Reject stale approval                         |
| Uncertain previous external effect          | Reconcile before unsafe repetition            |

A legitimate retry should not require issuing another financial effect merely because the original response was lost.

## **44. Idempotency**

An idempotent operation contract prevents repeated requests for the same logical operation from producing unintended duplicate effects.

### **44.1 Logical operation identity**

An application can establish an idempotency key representing one authorized business objective.

For example:

```
refund-operation-2026-demo-001
```

The key should be generated and scoped by the trusted application.

In the local reference implementation, it is supplied through the teaching request object to demonstrate collision and replay handling.

A production model should not have unrestricted authority to invent new logical identities for consequential operations.

### **44.2 Idempotency record**

```
operation_key: refund-operation-demo-001
request_digest: approved-operation-digest
status: completed
receipt: authoritative-result-reference
```

### **44.3 Same key, same request**

The runtime returns the previously recorded result without repeating the external effect.

### **44.4 Same key, different request**

The runtime rejects the request as an idempotency conflict.

It must not silently overwrite the original operation or reinterpret the previous result.

### **44.5 Idempotency is not exactly-once delivery**

Networks can lose requests and responses.

A client may not know whether an external operation occurred.

An idempotency contract can help prevent duplicate effects if the authoritative service enforces it, but it does not make distributed uncertainty disappear.

## **45. Interactive approval and concurrency simulator**

This simulator combines approval expiry, argument binding, current resource version and idempotent replay.

Illustrative single-use approval · 60-second lifetime · Approved resource version 1

Originally approved amount

**$40**



Current requested amount

**$40**



Elapsed time since approval

**15s**



Current resource version

**1**



Current eligible balance

**$50**



Trusted requester remains authorized

Operation historyNew operation

## **Eligible for one new effect**

Modeled new financial effects: 1This simulator does not maintain a real approval ledger or execute a transaction. It illustrates the decision ordering in the teaching reference.

Experiment with an expired approval and a completed identical operation.

The completed operation can return its recorded receipt without creating another effect, provided current access authorization still permits returning that receipt.

That is different from reusing the approval to initiate a new operation.

## **46. Distributed execution and ambiguous outcomes**

Consider an external payment service.

The runtime sends an authorized refund request.

The connection fails before the response arrives.

Three possibilities exist:

```
The request never reached the payment service.

The request reached the service but failed.

The payment service completed the refund,
but the response was lost.
```

The application cannot safely infer which outcome occurred from the timeout alone.

### **46.1 Durable operation lifecycle**

\#chatgpt-mermaid-\_r_9nl\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9nl\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9nl\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9nl\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9nl\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9nl\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9nl\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9nl\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9nl\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9nl\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9nl\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9nl\_ p{margin:0;}#chatgpt-mermaid-\_r_9nl\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9nl\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9nl\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9nl\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_9nl\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_9nl\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_9nl\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_9nl\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9nl\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_9nl\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_9nl\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_9nl\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_9nl\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9nl\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_9nl\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_9nl\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_9nl\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_9nl\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9nl\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9nl\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_9nl\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_9nl\_ .cluster-label,#chatgpt-mermaid-\_r_9nl\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9nl\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9nl\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_9nl\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_9nl\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_9nl\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_9nl\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_9nl\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_9nl\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9nl\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9nl\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9nl\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProposedValidatedAwaitingApprovalApprovedDispatchRecordedCompletedKnownFailureAmbiguousReconciliationExpiredRevoked

The lifecycle separates approval from dispatch and actual effect.

### **46.2 External-effect reconciliation**

A production runtime should retain:

| Evidence                      | Purpose                              |
| ----------------------------- | ------------------------------------ |
| Logical operation key         | Identify intended effect             |
| Approved request digest       | Establish operation integrity        |
| Requester and approver        | Accountability                       |
| Dispatch identity             | Correlate external invocation        |
| Provider operation identifier | Query authoritative state            |
| Known response                | Establish completion where available |
| Ambiguous status              | Prevent unsafe repetition            |

### **46.3 Transactional outbox pattern**

An application can record an approved operation and a dispatch intention in one local database transaction.

A separate dispatcher sends the external operation using a stable identity.

This supports recovery when the application crashes between local state persistence and dispatch.

However, the external service must still provide suitable idempotency or reconciliation semantics.

A transactional outbox alone does not guarantee exactly-once external effects.

### **46.4 Relationship to financial reservations**

Lesson 6.1 established that canceling a paid model request does not establish zero expenditure.

The same principle applies to consequential tool operations.

Local interruption does not establish that a remote financial transaction, deployment or database mutation was reversed.

# **Part VI — Complete Runnable Python Enforcement Engine and Actual Verification**

## **47. Practical implementation objectives**

The reference implementation combines the deterministic execution mechanisms introduced in this lesson into a small, runnable banking tool gate.

The environment is deliberately synthetic.

The engine manages an in-memory refund record, a trusted-context fixture, a reviewer registry, single-use approval records and idempotent operation results.

It never connects to a real bank, executes shell commands or invokes Claude.

### **47.1 Runnable source files**

**gate.py**

Complete deterministic enforcement engine with authorization, exact approval binding, version checks, expiry, revocation and idempotent results.

Python implementation⁠

**test_gate.py**

Complete 23-test suite, including concurrent execution and competing approval tests.

Python test suite⁠

These are the actual Python files executed during preparation of this lesson.

They are not Markdown downloads.

### **47.2 Reproduction instructions**

Place both files in the same directory.

```
lesson72/
├── gate.py
└── test_gate.py
```

Run:

```
cd lesson72

python -m unittest -v
```

The implementation uses only Python standard-library modules.

### **47.3 Engineering scope**

| Feature                              | Implemented |
| ------------------------------------ | ----------- |
| Strict request fields and types      | Yes         |
| Registered operation allowlist       | Yes         |
| Active-principal check               | Yes         |
| Permission enforcement               | Yes         |
| Tenant and resource assignment       | Yes         |
| Independent reviewer requirement     | Yes         |
| Canonical operation digest           | Yes         |
| Opaque approval identifier           | Yes         |
| Approval expiry                      | Yes         |
| Resource version binding             | Yes         |
| Policy epoch invalidation            | Yes         |
| Single-use approval                  | Yes         |
| Idempotent result replay             | Yes         |
| Conflicting operation-key detection  | Yes         |
| Process-local concurrency protection | Yes         |
| Actual authentication                | No          |
| Operating-system sandbox             | No          |
| Real payment service                 | No          |
| Durable distributed transaction      | No          |
| Live Claude integration              | No          |

The teaching implementation is intentionally narrow so that the behavior can be inspected and tested directly.

## **48. Implementation — Imports and trusted contracts**

The following code is reformatted for readability from the executed implementation.

### **48.1 Imports**

```
from dataclasses import dataclassfrom threading import RLockimport hashlibimport jsonimport secretsimport time
```

| Module        | Responsibility                            |
| ------------- | ----------------------------------------- |
| `dataclasses` | Explicit operation and security contracts |
| `threading`   | Process-local concurrency coordination    |
| `hashlib`     | Canonical operation digest                |
| `json`        | Stable serialization                      |
| `secrets`     | Opaque approval identifiers               |
| `time`        | Monotonic expiration clock                |

### **48.2 Security exception**

```
class Denied(Exception):    pass
```

The reference uses an exception to terminate prohibited execution.

A production tool adapter can translate it into a sanitized error response without exposing internal security state.

### **48.3 Trusted principal context**

```
@dataclass(frozen=True)class Context:    principal: str    tenant: str    permissions: frozenset    run: str
```

The reference assumes that this object originates from trusted application code.

It does not establish actual authentication.

### **48.4 Immutable operation proposal**

```
@dataclass(frozen=True)class Request:    tool: str    resource: str    amount: int    key: str
```

After parsing, the validated proposal is represented as an immutable object.

This reduces the opportunity for ordinary accidental argument mutation during execution.

### **48.5 Authoritative resource fixture**

```
@dataclassclass Record:    tenant: str    owner: str    remaining: int    version: int = 0
```

The `remaining` field represents the remaining synthetic refundable amount in integer minor currency units.

The record is mutable because successful execution updates its balance and version.

### **48.6 Approval record**

```
@dataclass(frozen=True)class Approval:    digest: str    version: int    epoch: int    expires: float    approver: str
```

An approval binds the canonical operation identity to a resource version, policy epoch, expiry and independent reviewer.

## **49. Implementation — Gate initialization**

```
class Gate:    def __init__(        self,        clock=time.monotonic,    ):        self.clock = clock        self.lock = RLock()        self.records = {}        self.approvals = {}        self.results = {}        self.epoch = 0        self.reviewers = set()        self.active = set()        self.effects = 0
```

### **49.1 State ownership**

| State       | Meaning                                           |
| ----------- | ------------------------------------------------- |
| `records`   | Synthetic authoritative resources                 |
| `approvals` | Unconsumed approval records                       |
| `results`   | Completed logical operation receipts              |
| `epoch`     | Simplified policy generation                      |
| `reviewers` | Eligible synthetic approver identities            |
| `active`    | Currently active requesting principals            |
| `effects`   | Count of successful synthetic financial mutations |

### **49.2 Why inject the clock?**

Approval expiry should be tested without waiting for real time to pass.

The constructor accepts a clock function.

The automated tests replace the real monotonic clock with a controllable fixture.

This enables deterministic testing at the exact expiry boundary.

### **49.3 Important trust limitation**

The dictionaries and sets are publicly accessible Python objects in this reference.

The tests deliberately modify them to simulate authoritative state changes.

In a real deployment, agents must not have access to mutate those data structures directly.

They would be owned by a protected service or transactional storage layer.

## **50. Implementation — Strict tool argument validation**

```
    def parse(self, raw):        if (            type(raw) is not dict            or set(raw) != {                "tool",                "resource",                "amount",                "key",            }        ):            raise Denied("schema")        r = Request(**raw)        if any(            type(x) is not str            or not x            or len(x) > 128            for x in (                r.tool,                r.resource,                r.key,            )        ):            raise Denied("schema")
```

### **50.1 Exact field set**

The parser accepts exactly four fields.

This prevents unrecognized model-supplied metadata from becoming part of the trusted operation contract.

### **50.2 Registered operations**

Only two tool names are recognized.

```
refund.read
refund.issue
```

No arbitrary callable or subprocess is resolved from the supplied tool name.

### **50.3 Financial amount rules**

| Operation      | Permitted amount                              |
| -------------- | --------------------------------------------- |
| `refund.read`  | Exactly zero                                  |
| `refund.issue` | Positive integer, at most 100,000 minor units |

The upper limit is an illustrative teaching policy, not an actual bank limit.

### **50.4 Remaining validation work**

The parser assumes a trusted preceding JSON-decoding boundary.

It does not reject duplicate serialized JSON fields before decoding, and it uses only simple identifier-length checks.

A production contract should add appropriate format validation, canonical resource resolution and transport-size limits.

## **51. Implementation — Current authorization**

```
    def authorize(self, c, r):        if (            (c.tenant, c.principal)            not in self.active            or r.tool not in c.permissions        ):            raise Denied("permission")        rec = self.records.get(            r.resource        )        if (            rec is None            or rec.tenant != c.tenant            or rec.owner != c.principal        ):            raise Denied("resource")        return rec
```

### **51.1 Authorization ordering**

The gate first verifies that the principal remains active and possesses the relevant operation permission.

It then resolves the resource and evaluates its authoritative tenant and assignment.

### **51.2 Same-tenant isolation**

A resource can belong to the correct tenant while being assigned to another employee.

The gate rejects that request.

This demonstrates why a tenant comparison alone is not sufficient object-level authorization.

### **51.3 Stale permission limitation**

The active-principal registry is evaluated at execution time.

The operation permissions themselves are supplied through the trusted context fixture.

The implementation does not maintain a separate live permission registry for individual capability revocation.

In production, the context must be refreshed or independently validated against current authorization state.

## **52. Implementation — Canonical operation binding**

```
    def digest(self, c, r):        payload = [            c.tenant,            c.principal,            c.run,            r.tool,            r.resource,            r.amount,            r.key,        ]        return hashlib.sha256(            json.dumps(                payload,                separators=(",", ":"),            ).encode()        ).hexdigest()
```

### **52.1 Why use an ordered list?**

The operation contract has a fixed field order.

Using an ordered list of validated primitive values avoids depending on arbitrary dictionary insertion order.

### **52.2 What changes the digest?**

Any change to the tenant, principal, run, operation, resource, amount or key changes the canonical serialized input.

### **52.3 Production canonicalization**

A larger application must define canonical representations for:

- Decimal monetary quantities.
- Time zones and timestamps.
- Unicode identifiers.
- Optional fields.
- Nested objects.
- Resource aliases.
- Schema versions.

The reference's fixed primitive-value contract makes this comparatively simple.

## **53. Implementation — Approval issuance**

```
    def approve(        self,        c,        raw,        reviewer,        ttl=60,    ):        with self.lock:            r = self.parse(raw)            rec = self.authorize(c, r)            if (                r.tool != "refund.issue"                or (c.tenant, reviewer)                not in self.reviewers                or reviewer == c.principal                or not 0 < ttl <= 300            ):                raise Denied("approver")            if r.amount > rec.remaining:                raise Denied("balance")            token = secrets.token_urlsafe(                32            )
```

### **53.1 Approval requirements**

The issuance operation:

1. Parses the proposed operation.
2. Checks requester authorization.
3. Requires a consequential refund operation.
4. Verifies reviewer eligibility.
5. Rejects self-approval.
6. Checks the permitted lifetime.
7. Checks current resource balance.
8. Records the exact operation digest and state.
9. Returns an opaque approval token.

### **53.2 Approval token security**

The token contains randomly generated material.

Its authority comes from the associated stored approval record.

It is not an encoded declaration that the operation is automatically permitted.

### **53.3 Human authentication limitation**

The `reviewer` argument represents an already authenticated reviewer in the teaching fixture.

The local method does not verify an actual human session, multifactor authentication, identity federation or a digital signature.

A production approval API must derive reviewer identity from an authenticated channel rather than trust a caller-supplied string.

## **54. Implementation — Complete execution gate**

The execution method is the most important component.

### **54.1 Revalidate before any operation**

```
    def execute(        self,        c,        raw,        token=None,    ):        with self.lock:            r = self.parse(raw)            rec = self.authorize(c, r)            if r.tool == "refund.read":                return {                    "remaining": rec.remaining,                    "version": rec.version,                }
```

Read operations still require authorization.

The narrow result contains only the synthetic balance and resource version.

### **54.2 Check existing logical operation**

```
            k = (                c.tenant,                c.principal,                r.key,            )            d = self.digest(c, r)            if k in self.results:                old, result = self.results[k]                if old != d:                    raise Denied(                        "idempotency_conflict"                    )                return dict(result)
```

This branch returns a copy of the stored result.

It executes before checking whether the original approval token still exists.

That is deliberate.

An authorized replay of an already completed identical operation does not require a second approval to reproduce the already recorded receipt.

It must not create a second financial mutation.

### **54.3 Approval verification**

```
            a = self.approvals.get(                token            )            if (                a is None                or a.digest != d                or a.version != rec.version                or a.epoch != self.epoch                or self.clock() >= a.expires                or (c.tenant, a.approver)                not in self.reviewers            ):                raise Denied("approval")
```

The approval must exist, match the exact operation, match current resource and policy state, remain within its lifetime and originate from a still-eligible reviewer.

### **54.4 Current business precondition**

```
            if r.amount > rec.remaining:                raise Denied(                    "balance"                )
```

The gate checks the current eligible amount again.

It does not rely exclusively on the amount that was available when approval was issued.

### **54.5 Single-use consumption and synthetic mutation**

```
            del self.approvals[token]            rec.remaining -= r.amount            rec.version += 1            self.effects += 1
```

These operations occur inside the same local lock as the preceding checks.

### **54.6 Authoritative teaching receipt**

```
            result = {                "receipt": self.effects,                "amount": r.amount,            }            self.results[k] = (                d,                result,            )            return dict(result)
```

The receipt identifies the successful synthetic effect.

The original dictionary remains stored for idempotent replay.

### **54.7 Transactional limitation**

The lock serializes ordinary concurrent execution through this `Gate` instance.

It does not provide durable rollback if the process fails between approval deletion, resource mutation and result recording.

A production transaction must preserve consistency across these state changes even under crashes and storage failures.

## **55. Implementation — Trusted revocation**

```
    def revoke(        self,        tenant,        principal,    ):        with self.lock:            self.active.discard(                (tenant, principal)            )            self.epoch += 1
```

This operation removes the principal from the active registry and increments the policy epoch.

Previously issued approvals no longer satisfy the relevant authorization or epoch checks.

### **55.1 Administrative boundary**

The revocation method itself must be protected in a real application.

The local reference exposes it to the trusted test harness.

It does not implement authorization for administrative actions.

## **56. Complete execution walkthrough**

The following is a usage example of the tested reference implementation.

```
from gate import (    Gate,    Context,    Record,)gate = Gate()context = Context(    principal="alice",    tenant="retail",    permissions=frozenset({        "refund.read",        "refund.issue",    }),    run="run1",)gate.active.add(    ("retail", "alice"))gate.reviewers.add(    ("retail", "bob"))gate.records["r"] = Record(    tenant="retail",
```

Expected logical output:

```
{'receipt': 1, 'amount': 1000}
```

### **56.1 Replaying the identical operation**

```
again = gate.execute(    context,    request,    approval,)print(again)print(gate.effects)print(    gate.records["r"].remaining)
```

Expected:

```
{'receipt': 1, 'amount': 1000}
1
4000
```

The same receipt is returned.

The synthetic refund is not issued twice.

This behavior is exercised by the actual automated tests.

### **56.2 State transition**

Before execution

# **$50.00**

Resource version: 0

Effects: 0

After approved $10 refund

# **$40.00**

Resource version: 1

Effects: 1

**Identical operation replay**

Original receipt returned · Balance remains $40 · Effects remain 1

## **57. Automated verification — Test architecture**

The executed test suite uses `unittest` and `ThreadPoolExecutor`.

The tests establish both permitted behavior and rejection of prohibited requests.

### **57.1 Test fixture**

```
import unittestfrom concurrent.futures import (    ThreadPoolExecutor,)from gate import *class Tests(unittest.TestCase):    def setUp(self):        self.now = 0        self.g = Gate(            lambda: self.now        )        self.c = Context(            "alice",            "retail",            frozenset({                "refund.read",                "refund.issue",            }),            "run1",        )        self.g.active.add(            ("retail", "alice")
```

Every test receives a fresh gate and synthetic resource.

### **57.2 Test helpers**

```
    def approve(self):        return self.g.approve(            self.c,            self.r,            "bob",        )    def reject(        self,        raw=None,        token=None,        c=None,    ):        with self.assertRaises(Denied):            self.g.execute(                c or self.c,                raw or self.r,                token,            )
```

The helper is deliberately limited to the nonempty request fixtures supplied by the tests.

A more general negative-test helper should distinguish an omitted argument from an intentionally empty object rather than use truthiness fallback.

## **58. Positive and negative contract tests**

The first category verifies ordinary operation eligibility and argument rejection.

### **58.1 Authorized read**

```
    def test_read(self):        result = self.g.execute(            self.c,            dict(                self.r,                tool="refund.read",                amount=0,            ),        )        self.assertEqual(            result["remaining"],            5000,        )
```

**Observed result:** Passed.

### **58.2 Approved financial mutation**

```
    def test_success(self):        result = self.g.execute(            self.c,            self.r,            self.approve(),        )        self.assertEqual(            result["amount"],            1000,        )        self.assertEqual(            self.g.records["r"].remaining,            4000,        )
```

**Observed result:** Passed.

### **58.3 Missing approval**

```
    def test_missing(self):        self.reject()
```

The fixture cannot issue a refund without an applicable approval.

**Observed result:** Passed.

### **58.4 Unexpected field**

```
    def test_extra(self):        self.reject(            dict(                self.r,                tenant="other",            )        )
```

The proposed tenant field is not part of the permitted schema.

**Observed result:** Passed.

### **58.5 Boolean amount**

```
    def test_bool(self):        self.reject(            dict(                self.r,                amount=True,            )        )
```

The strict integer-type check rejects the Boolean.

**Observed result:** Passed.

### **58.6 Negative amount**

```
    def test_negative(self):        self.reject(            dict(                self.r,                amount=-1,            )        )
```

**Observed result:** Passed.

### **58.7 Unknown operation**

```
    def test_unknown(self):        self.reject(            dict(                self.r,                tool="other",            )        )
```

**Observed result:** Passed.

## **59. Authorization and reviewer tests**

### **59.1 Cross-tenant resource**

```
    def test_cross_tenant(self):        self.g.records["r"].tenant = (            "other"        )        self.reject()
```

**Observed result:** Passed.

### **59.2 Resource assignment**

```
    def test_owner(self):        self.g.records["r"].owner = (            "other"        )        self.reject()
```

**Observed result:** Passed.

### **59.3 Missing capability**

```
    def test_permission(self):        self.reject(            c=Context(                "alice",                "retail",                frozenset(),                "run1",            )        )
```

**Observed result:** Passed.

### **59.4 Self-approval**

```
    def test_self_approval(self):        self.g.reviewers.add(            ("retail", "alice")        )        with self.assertRaises(Denied):            self.g.approve(                self.c,                self.r,                "alice",            )
```

The requester remains prohibited from self-approval even when added to the reviewer registry.

**Observed result:** Passed.

### **59.5 Untrusted reviewer**

```
    def test_untrusted_approver(self):        with self.assertRaises(Denied):            self.g.approve(                self.c,                self.r,                "eve",            )
```

**Observed result:** Passed.

### **59.6 Insufficient balance during approval**

```
    def test_balance(self):        with self.assertRaises(Denied):            self.g.approve(                self.c,                dict(                    self.r,                    amount=6000,                ),                "bob",            )
```

The fixture contains only 5,000 remaining minor currency units.

**Observed result:** Passed.

### **59.7 Test precision limitation**

Several negative authorization tests assert that a `Denied` exception occurs, rather than asserting its exact reason code.

They establish rejection under their respective fixtures, but stronger production regression tests should also verify the intended rejecting layer and absence of any state mutation.

## **60. Approval freshness and integrity tests**

### **60.1 Exact expiry boundary**

```
    def test_expiry(self):        token = self.approve()        self.now = 60        self.reject(            token=token        )
```

The approval was created at time zero with a 60-second lifetime.

At exactly 60 seconds, it is expired.

**Observed result:** Passed.

### **60.2 Changed amount**

```
    def test_changed_amount(self):        self.reject(            dict(                self.r,                amount=2000,            ),            self.approve(),        )
```

The approved amount was 1,000.

The new proposal requests 2,000.

**Observed result:** Passed.

### **60.3 Changed run identity**

```
    def test_changed_run(self):        self.reject(            token=self.approve(),            c=Context(                "alice",                "retail",                self.c.permissions,                "run2",            ),        )
```

The operation's identity changes because approval is bound to the original run.

**Observed result:** Passed.

### **60.4 Stale resource version**

```
    def test_stale_version(self):        token = self.approve()        self.g.records["r"].version += 1        self.reject(            token=token        )
```

**Observed result:** Passed.

### **60.5 Requester revocation**

```
    def test_revocation(self):        token = self.approve()        self.g.revoke(            "retail",            "alice",        )        self.reject(            token=token        )
```

Previously issued approval cannot override the current active-principal restriction.

**Observed result:** Passed.

### **60.6 Reviewer revocation**

```
    def test_reviewer_revocation(self):        token = self.approve()        self.g.reviewers.clear()        self.reject(            token=token        )
```

The previously approved new operation cannot proceed once its reviewer no longer belongs to the eligible reviewer registry.

**Observed result:** Passed.

## **61. Replay, idempotency and actual concurrency tests**

These tests are especially important because they verify repeated and competing execution rather than only isolated authorization decisions.

### **61.1 Identical replay and consumed approval**

```
    def test_replay(self):        token = self.approve()        original = self.g.execute(            self.c,            self.r,            token,        )        self.assertEqual(            original,            self.g.execute(                self.c,                self.r,                token,            ),        )        self.assertEqual(            self.g.effects,            1,
```

The original operation succeeds.

An identical replay returns the original result.

A new operation key cannot reuse the consumed approval.

**Observed result:** Passed.

### **61.2 Idempotency conflict**

```
    def test_conflict(self):        self.g.execute(            self.c,            self.r,            self.approve(),        )        self.reject(            dict(                self.r,                amount=2000,            )        )
```

The same key is associated with a different amount.

The operation is rejected.

**Observed result:** Passed.

### **61.3 Twenty concurrent execution attempts**

```
    def test_concurrent(self):        token = self.approve()        with ThreadPoolExecutor(8) as ex:            results = list(                ex.map(                    lambda _:                        self.g.execute(                            self.c,                            self.r,                            token,                        ),                    range(20),                )            )        self.assertTrue(            all(                x == results[0]                for x in results
```

Twenty calls are submitted through a thread pool with eight workers.

All receive an identical result.

Only one synthetic financial mutation occurs.

Actual executed concurrent duplicate-request test

1

2

3

4

5

6

7

8

9

10

11

12

13

14

15

16

17

18

19

20

Submitted calls

# **20**

Matching receipts

# **20**

New effects

# **1**

The first icon represents the single successful mutation, not the actual identity or scheduling order of the winning thread.

**Observed result:** Passed.

This test establishes the observed process-local behavior of the reference gate.

It does not prove distributed exactly-once payment execution.

It also does not force all twenty threads to enter the critical section simultaneously; they are scheduled by the thread pool.

### **61.4 Competing approvals for the same resource version**

```
    def test_competing_approvals(self):        first = self.approve()        second_request = dict(            self.r,            key="new",        )        second = self.g.approve(            self.c,            second_request,            "bob",        )        self.g.execute(            self.c,            self.r,            first,        )        self.reject(            second_request,
```

Both approvals were issued against the same initial resource version.

The first operation increments that version.

The second approval is now stale and cannot authorize a new effect.

**Observed result:** Passed.

This particular test simulates competing approvals followed by sequential execution. It is separate from the concurrent duplicate-request test.

## **62. Actual executed test results**

The local command was:

```
python -m unittest -v
```

Actual observed output:

```
test_balance ... ok
test_bool ... ok
test_changed_amount ... ok
test_changed_run ... ok
test_competing_approvals ... ok
test_concurrent ... ok
test_conflict ... ok
test_cross_tenant ... ok
test_expiry ... ok
test_extra ... ok
test_missing ... ok
test_negative ... ok
test_owner ... ok
test_permission ... ok
test_read ... ok
test_replay ... ok
test_reviewer_revocation ... ok
test_revocation ... ok
test_self_approval ... ok
test_stale_version ... ok
test_success ... ok
test_unknown ... ok
test_untrusted_approver ... ok

----------------------------------------------------------------------
Ran 23 tests in 0.006s

OK
```

Actual local automated verification

# **23 / 23 passed**

Positive read and mutation

**2/2**

Missing approval and invalid arguments

**5/5**

Resource, capability and reviewer policy

**6/6**

Approval freshness and revocation

**6/6**

Replay, conflicts and competing execution

**4/4**

Failed tests

# **0**

Observed suite duration

# **6 ms**

Live Claude calls

# **0**

Actual OS sandbox tests

# **0**

The execution time describes the small local in-memory test suite, not banking API latency, sandbox performance or Claude inference.

## **63. What remains unverified**

The reference provides evidence for a specific set of enforcement rules.

Its limitations are significant.

| Limitation                              | Required production enhancement              |
| --------------------------------------- | -------------------------------------------- |
| In-memory state                         | Durable transactional storage                |
| Public Python state                     | Protected service boundaries                 |
| Process-local lock                      | Distributed concurrency control              |
| Caller-supplied trusted-context fixture | Genuine authenticated context construction   |
| Context permission snapshot             | Current policy validation                    |
| Reviewer string                         | Authenticated approval identity              |
| Simple expiry record                    | Distributed and durable expiry handling      |
| Global policy epoch                     | Appropriate scoped policy versioning         |
| Model-supplied teaching key             | Trusted logical operation identity           |
| Synthetic financial mutation            | Real payment idempotency and reconciliation  |
| No audit sink                           | Protected structured audit evidence          |
| No execution deadline                   | Original workflow deadline propagation       |
| No real sandbox                         | OS-level access enforcement and tests        |
| No live hook integration                | SDK and Claude Code integration verification |

### **63.1 Failure between mutation and receipt persistence**

The reference removes an approval, changes the resource and records a receipt within one in-memory critical section.

A process failure during that sequence could lose authoritative state.

A production financial service needs durable, atomic local state transitions and carefully designed external-operation reconciliation.

### **63.2 Unverified failure paths**

The executed tests do not cover every malformed input, every possible state transition or every concurrent administrative modification.

The test suite also does not exercise actual filesystem, process or network restrictions.

All 23 tests passed, but the result should not be described as comprehensive security certification.

# **Part VII — Enterprise Banking, Universal Agent Harness and CoreBase DevFlow**

## **64. Enterprise banking — Secure consequential tool architecture**

The banking assistant developed throughout the curriculum can now be extended from read-only investigation to governed financial operations.

This extension introduces a new trust boundary.

The model may recommend that a refund be issued, but the recommendation does not itself authorize the refund.

### **64.1 Separation of banking capabilities**

| Capability                     | Execution authority                       |
| ------------------------------ | ----------------------------------------- |
| Explain general refund policy  | Approved information retrieval            |
| Read current refund status     | Resource-authorized read service          |
| Determine possible eligibility | Grounded investigation and business rules |
| Propose refund amount          | Untrusted candidate recommendation        |
| Approve refund                 | Authenticated eligible reviewer           |
| Issue refund                   | Protected transaction service             |
| Reconcile refund               | Authoritative operation-state service     |
| Publish result                 | Audience-authorized publication layer     |

The model may participate in reasoning and recommendation.

The financial mutation remains controlled by the transaction service.

### **64.2 Enterprise reference architecture**

**Authenticated banking employee**

Trusted identity · Tenant · Assigned case

**Universal Agent Harness**

Context minimization · Approved model · Budget · Deadline

**Untrusted operation proposal**

Tool · Resource · Amount · Logical objective

**Deterministic operation enforcement point**

Schema · Current authorization · Business preconditions

**Trusted policy service**

Resource access and operation eligibility

**Independent approval service**

Exact operation binding · Expiry · Reviewer authority

**Protected transaction service**

Freshness checks · Conditional mutation · Idempotency

**Authoritative transaction result**

Completed · Known failure · Ambiguous and reconciling

Security audit

Financial ledger

Publication gate

### **64.3 Preventing direct access**

The model execution environment should not contain unrestricted payment-service credentials.

The protected transaction service should expose a narrowly authorized operation interface.

Even if the model produces an unexpected shell command or tool proposal, the surrounding sandbox and credential policy should prevent it from bypassing that interface.

## **65. Banking execution sequence**

Consider an authorized employee requesting a $150 refund.

The current refundable balance is $250.

The financial mutation requires independent review.

Transaction ServiceApproval ServicePolicy GateAgent HarnessEmployeeTransaction ServiceApproval ServicePolicy GateAgent HarnessEmployee#chatgpt-mermaid-\_r_a3u\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a3u\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3u\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a3u\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a3u\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a3u\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a3u\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a3u\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a3u\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a3u\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a3u\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a3u\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3u\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3u\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a3u\_ p{margin:0;}#chatgpt-mermaid-\_r_a3u\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_a3u\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a3u\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a3u\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_a3u\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a3u\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a3u\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a3u\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a3u\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a3u\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_a3u\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a3u\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_a3u\_ .labelText,#chatgpt-mermaid-\_r_a3u\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a3u\_ .loopText,#chatgpt-mermaid-\_r_a3u\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a3u\_ .sectionTitle,#chatgpt-mermaid-\_r_a3u\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_a3u\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_a3u\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a3u\_ .noteText,#chatgpt-mermaid-\_r_a3u\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_a3u\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a3u\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a3u\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_a3u\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_a3u\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_a3u\_ .actor-man circle,#chatgpt-mermaid-\_r_a3u\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_a3u\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a3u\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a3u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a3u\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a3u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a3u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a3u\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a3u\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Investigate and propose refundValidate proposed $150 operationRead authorized resource state$250 available, version 42Eligible for approvalPresent canonical operationAuthenticate reviewer and verify authorityScoped approval referenceExecute approved operationRevalidate identity and exact argumentsConditional mutation with logical operation keyValidate version and current balanceAuthoritative receiptCompleted resultValidated operation status

The sequence is a proposed enterprise design.

The local Python implementation uses a single in-memory component rather than these distributed services.

### **65.1 Required state checks**

At execution time, verify:

```
Requester remains authorized.

Reviewer approval remains eligible.

Approved operation identity matches.

Resource version remains applicable.

Current refundable amount is sufficient.

Logical operation has not already produced
a conflicting effect.
```

### **65.2 Scenario — Resource changes while awaiting approval**

Suppose another legitimate operation updates the refundable balance before the approved refund executes.

The transaction service rejects the stale version.

The runtime retrieves the current authorized state and determines whether a new proposal is appropriate.

It does not silently reuse the old approval against changed conditions.

### **65.3 Scenario — Response lost after successful refund**

The client fails to receive the transaction receipt.

The runtime should retain the original logical operation identity and reconcile authoritative state.

Creating a new idempotency key merely to retry the request risks creating another financial effect.

### **65.4 Scenario — Reviewer authority withdrawn**

A reviewer approves an operation, then loses the applicable role before execution.

Whether the earlier approval remains valid depends on the organization's policy.

The reference teaching policy requires current reviewer eligibility and rejects the new execution.

A real implementation must explicitly define and enforce its own revocation semantics.

## **66. Banking audit and accountability**

A security audit event should describe the operation without unnecessarily duplicating protected customer information.

### **66.1 Proposed authorization event**

```
event_type: operation_authorization

trace_id: trace-demo-101

run_id: investigation-demo-101

principal_ref: opaque-employee-reference

tenant_ref: opaque-retail-reference

operation:
  type: refund.issue
  resource_ref: protected-resource-reference
  request_digest: canonical-operation-digest

authorization:
  decision: allow
  policy_version: approved-policy

approval:
  required: true
  reference: protected-approval-reference

execution:
  dispatched: false
```

### **66.2 Proposed completion event**

```
event_type: operation_completed

trace_id: trace-demo-101

operation_ref: logical-refund-operation

authorization:
  verified_at_execution: true

approval:
  consumed: true

resource:
  previous_version: 42
  resulting_version: 43

effect:
  status: completed
  receipt_ref: protected-receipt-reference
```

The raw approval token should not be unnecessarily placed in ordinary logs.

An audit reference is not necessarily the same as bearer authorization material.

### **66.3 Required operational metrics**

| Metric                         | Purpose                                               |
| ------------------------------ | ----------------------------------------------------- |
| Tool authorization denial rate | Detect policy violations or configuration regressions |
| Cross-tenant denial count      | Identify resource-boundary incidents                  |
| Approval request rate          | Measure human-review burden                           |
| Approval turnaround            | Quantify workflow waiting                             |
| Expired approvals              | Identify approval lifecycle bottlenecks               |
| Stale-version conflicts        | Measure competing state changes                       |
| Idempotent replays             | Observe legitimate retries and duplicate requests     |
| Idempotency conflicts          | Identify inconsistent logical operation use           |
| Ambiguous external operations  | Track unresolved effects                              |
| Sandbox denials                | Observe resource-policy violations                    |
| Hook failure count             | Detect enforcement infrastructure problems            |
| Unauthorized completed effects | Critical security outcome                             |

No actual audit or enterprise metric collection was implemented in the local reference.

## **67. Universal Agent Harness — Security kernel integration**

Universal Agent Harness can provide reusable execution-security contracts across applications.

This section describes a proposed architecture. The current repository has not been inspected or modified for this lesson.

### **67.1 Responsibility allocation**

| Component               | Responsibility                                  |
| ----------------------- | ----------------------------------------------- |
| Runtime kernel          | Enforce mandatory execution lifecycle           |
| Trusted context service | Establish current principal and scope           |
| Tool registry           | Define approved operation contracts             |
| Policy decision service | Evaluate operation and resource eligibility     |
| Enforcement point       | Control actual protected dispatch               |
| Approval service        | Record trusted, operation-specific consent      |
| Sandbox supervisor      | Establish restricted execution environment      |
| Idempotency service     | Protect logical effect identity                 |
| Reconciliation service  | Resolve uncertain external outcomes             |
| Audit subsystem         | Preserve protected decision and result evidence |

### **67.2 Proposed module boundaries**

```
universal_agent_harness/

├── kernel/
│   ├── execution_context.py
│   ├── lifecycle.py
│   ├── deadlines.py
│   └── cancellation.py
│
├── tools/
│   ├── registry.py
│   ├── contracts.py
│   ├── proposal.py
│   ├── validator.py
│   └── executor.py
│
├── security/
│   ├── authorization.py
│   ├── enforcement.py
│   ├── policy_version.py
│   ├── approvals.py
│   ├── idempotency.py
│   └── audit.py
│
├── isolation/
│   ├── sandbox_contract.py
│   ├── filesystem_policy.py
│   ├── process_supervisor.py
│   └── network_policy.py
│
├── adapters/
│   ├── claude_code_hooks.py
│   ├── claude_agent_sdk.py
│   └── custom_tool_gateway.py
│
└── recovery/
    ├── dispatch_journal.py
    ├── reconciliation.py
    └── operation_state.py
```

These names identify suggested responsibilities, not verified project files.

### **67.3 Proposed tool contract**

```
from dataclasses import dataclass@dataclass(frozen=True)class ToolContract:    name: str    required_capability: str    resource_type: str    effect_class: str    approval_required: bool    idempotency_required: bool    sandbox_profile: str | None    maximum_duration_seconds: float
```

The contract originates from the trusted registry.

It must not be constructed from an unrestricted model-generated object.

### **67.4 Proposed operation proposal**

```
@dataclass(frozen=True)class OperationProposal:    tool_name: str    arguments: object    logical_operation_id: str
```

The logical operation identity should be established or validated by the trusted runtime.

The model's proposed arguments remain untrusted until the applicable contract has been evaluated.

### **67.5 Proposed execution interface**

```
from typing import Protocolclass ProtectedExecutor(Protocol):    async def execute(        self,        *,        trusted_context,        operation,        approval_reference=None,    ):        ...
```

This interface should expose only governed execution.

Avoid providing a separate unrestricted function that bypasses policy checks for convenience.

### **67.6 Proposed sandbox contract**

```
@dataclass(frozen=True)class SandboxProfile:    profile_id: str    writable_workspace_refs: tuple[str, ...]    readonly_resource_refs: tuple[str, ...]    approved_destination_refs: tuple[str, ...]    credential_profile: str | None    maximum_memory_bytes: int    maximum_processes: int
```

This describes desired restrictions.

It is not the isolation mechanism itself.

A trusted platform adapter must translate the profile into real enforced capabilities.

### **67.7 Security-aware execution lifecycle**

\#chatgpt-mermaid-\_r_a59\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a59\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a59\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a59\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a59\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a59\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a59\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a59\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a59\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a59\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a59\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a59\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a59\_ p{margin:0;}#chatgpt-mermaid-\_r_a59\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a59\_ .label text,#chatgpt-mermaid-\_r_a59\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .node rect,#chatgpt-mermaid-\_r_a59\_ .node circle,#chatgpt-mermaid-\_r_a59\_ .node ellipse,#chatgpt-mermaid-\_r_a59\_ .node polygon,#chatgpt-mermaid-\_r_a59\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .rough-node .label text,#chatgpt-mermaid-\_r_a59\_ .node .label text,#chatgpt-mermaid-\_r_a59\_ .image-shape .label,#chatgpt-mermaid-\_r_a59\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a59\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .rough-node .label,#chatgpt-mermaid-\_r_a59\_ .node .label,#chatgpt-mermaid-\_r_a59\_ .image-shape .label,#chatgpt-mermaid-\_r_a59\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a59\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a59\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a59\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a59\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a59\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a59\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a59\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a59\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a59\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a59\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a59\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a59\_ .icon-shape,#chatgpt-mermaid-\_r_a59\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a59\_ .icon-shape p,#chatgpt-mermaid-\_r_a59\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a59\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a59\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a59\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a59\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a59\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a59\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a59\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a59\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a59\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a59\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a59\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a59\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a59\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a59\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a59\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a59\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .node rect,#chatgpt-mermaid-\_r_a59\_ .node circle,#chatgpt-mermaid-\_r_a59\_ .node ellipse,#chatgpt-mermaid-\_r_a59\_ .node polygon,#chatgpt-mermaid-\_r_a59\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a59\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a59\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a59\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a59\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a59\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trusted objectiveModel proposes operationResolve registered contractValidate argumentsCurrent resourceauthorizationApproval required?Trusted approval serviceExecution admissionRevalidate mutablepreconditionsFinancial and deadlinecontrolsRestricted executionenvironmentAuthoritative result orambiguityIdempotency andreconciliationPrivacy and publicationcontrolsYesNo

### **67.8 Integration with earlier domains**

| Earlier lesson | Security-kernel application                           |
| -------------- | ----------------------------------------------------- |
| 2.1            | Tool schemas, trusted context and operation contracts |
| 2.2            | Failure classification and ambiguous-effect recovery  |
| 6.1            | Financial reservation before billable execution       |
| 6.2            | Routing cannot bypass security denials                |
| 6.3            | Approved context reuse only                           |
| 6.4            | Deadline and structured cancellation                  |
| 7.1            | Ingress privacy and authorized publication            |
| 7.2            | Deterministic control of actual external effects      |

The security kernel ties these mechanisms together without making any one model responsible for their enforcement.

## **68. CoreBase DevFlow — Secure coding-agent fleets**

CoreBase DevFlow's engineering and context-harness concepts can be extended with explicit worker capabilities and protected execution boundaries.

The following design is a proposed application to your project, not a verified representation of its current kit, skill definitions or source tree.

### **68.1 Role-specific worker capabilities**

| Proposed worker role  | Typical authorized capabilities                             |
| --------------------- | ----------------------------------------------------------- |
| Planning worker       | Read approved specification and relevant architecture       |
| Implementation worker | Modify assigned isolated worktree                           |
| Verification worker   | Execute approved builds and tests                           |
| Review worker         | Read proposed diffs and verification evidence               |
| Integration worker    | Controlled reconciliation of approved branches              |
| Release worker        | Invoke protected deployment or merge service after approval |

These are illustrative role assignments, not claims about existing DevFlow skills.

### **68.2 Privilege separation**

The implementation worker should not automatically inherit deployment credentials.

The verification worker may need to execute untrusted test code but should not need broad remote-service access.

The review worker may be able to inspect a change without being authorized to publish it.

The merge service should independently verify protected branch conditions.

### **68.3 Proposed fleet isolation architecture**

**Approved feature objective**

Specification · Acceptance criteria · Repository scope

**DevFlow supervisor and security kernel**

Trusted worker identity · Operation policy · Resource admission

Implementation

Writable assigned worktree

Verification

Restricted test process

Review

Read-only evidence scope

**Independent acceptance and integration**

Build evidence · Security checks · Conflict resolution

**Protected merge approval**

Bind exact commit identity and applicable branch state

**Scoped release or merge service**

Current authorization · Conditional execution · Audit receipt

## **69. Worktree and repository enforcement**

### **69.1 Trusted worktree assignment**

The supervisor can establish:

```
worker_context:

  worker_id: implementation-demo-01

  feature_id: feature-demo-123

  repository_id: approved-repository

  worktree_ref: assigned-worktree

  permissions:
    - source.read
    - worktree.write
    - verification.request

  prohibited_capabilities:
    - protected_branch.merge
    - production.deploy
```

This context must be produced by trusted infrastructure.

A model cannot change its assigned repository or worktree merely by generating a different path.

### **69.2 Protect the guardrail configuration**

A coding worker capable of modifying its own security configuration may be able to weaken its execution controls.

Critical organizational policy and enforcement scripts should therefore reside outside ordinary worker modification authority.

An agent may propose a policy change for human review.

That is different from allowing it to disable the currently enforced policy.

### **69.3 Worktree resource checks**

A proposed worker operation should be checked against:

```
Assigned repository identity
Assigned workspace identity
Permitted operation
Current worker authorization
Actual filesystem containment
```

A path beginning with a familiar project name is not sufficient.

## **70. Approval binding for protected Git operations**

The financial approval digest from the Python implementation generalizes to other consequential operations.

### **70.1 Merge approval identity**

A proposed merge approval could bind:

```
merge_proposal:

  repository_id: approved-repository

  target_branch: main

  approved_source_commit: source-commit-id

  expected_target_commit: target-commit-id

  verification_evidence_ref: verified-checks

  feature_id: feature-demo-123
```

### **70.2 Changed source commit**

Suppose a reviewer approves a particular source commit.

The implementation worker then modifies the branch.

The original approval should not automatically authorize the changed commit.

The release service should verify the exact approved source identity and required current verification evidence.

### **70.3 Changed target branch**

Even if the approved source commit remains unchanged, the target branch may advance.

The resulting merge may differ from what the original reviewer considered.

The applicable policy should determine whether current integration checks or new approval are required.

### **70.4 Repository idempotency**

A repeated release or merge request should reconcile the authoritative repository state.

It should not blindly create another external mutation because the original response was interrupted.

### **70.5 Distinction from checkpoints**

Claude Code's local file checkpoints can support restoration of certain file changes.

They are not a general rollback mechanism for remote operations, databases or deployments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



DevFlow must maintain separate external-effect recovery mechanisms.

## **71. Suggested implementation sequence for CoreBase DevFlow**

A practical adoption sequence should introduce controls in dependency order.

1

**Inventory execution capabilities**Identify every tool, subprocess, repository action and external destination that can produce an effect.

2

**Define trusted worker context**Establish supervisor-owned identity, repository scope and permitted capabilities.

3

**Introduce deterministic operation gates**Register narrow operations and reject unauthorized or malformed proposals.

4

**Protect enforcement infrastructure**Place mandatory policy, hooks and approval logic outside worker modification authority.

5

**Establish actual worker isolation**Configure and verify filesystem, process, credential and network restrictions.

6

**Bind consequential approvals**Associate approval with exact operation identity, resource state and expiry.

7

**Implement durable effect tracking**Preserve idempotency, dispatch identity and uncertain external outcomes.

8

**Establish security regression gates**Verify allowed work, prohibited effects, failure containment and release eligibility.

The order matters.

Adding approval dialogs before establishing complete operation mediation can create the appearance of security without removing alternative unauthorized execution paths.

# **Part VIII — Production Acceptance, ADR and Examination Reasoning**

## **72. Architecture Decision Record**

### **ADR-CCDV-D7-002 — Adopt deterministic operation enforcement with restricted execution and state-bound approval**

| Attribute                   | Description                                                            |
| --------------------------- | ---------------------------------------------------------------------- |
| Status                      | Proposed architecture; local policy reference tested                   |
| Domain                      | Runtime Guardrails and Production Security                             |
| Scope                       | Enterprise agent runtime, banking tools and software-delivery fleet    |
| Decision owners             | Platform engineering, security, application engineering and operations |
| Related lessons             | 2.1, 2.2, 6.1, 6.4, 7.1                                                |
| Local verification          | 23 executed automated tests                                            |
| Actual sandbox verification | Outstanding                                                            |
| Live Claude integration     | Outstanding                                                            |

### **72.1 Context**

The organization operates AI agents capable of requesting operations that read protected data, modify software artifacts and potentially cause consequential external effects.

Model-level instructions are useful but cannot independently establish authorization.

Security controls must remain effective even when:

- A model proposes an unauthorized operation.
- A user supplies misleading authority claims.
- An application receives malformed arguments.
- An approval expires.
- Resource state changes after approval.
- Multiple workers request the same effect.
- A hook crashes.
- A previous external operation has an uncertain outcome.

### **72.2 Decision drivers**

| Driver                  | Requirement                                        |
| ----------------------- | -------------------------------------------------- |
| Authorization integrity | Enforce trusted principal and resource permissions |
| Operation integrity     | Execute only registered, validated operations      |
| Approval integrity      | Bind consent to exact applicable operation         |
| Isolation               | Restrict actual process resources                  |
| Replay protection       | Prevent unintended repeated effects                |
| Availability            | Support legitimate authorized work                 |
| Recoverability          | Reconcile uncertain external operations            |
| Auditability            | Attribute every consequential effect               |
| Maintainability         | Provide reusable security contracts                |
| Operational efficiency  | Avoid unnecessary manual approvals                 |

### **72.3 Alternative A — Model-instruction-based execution**

The model receives detailed instructions describing permitted tools and prohibited operations.

Advantages include simple implementation and low enforcement overhead.

Disadvantages include the absence of independent authorization guarantees, incomplete containment and reliance on correct model interpretation.

This alternative is insufficient for privileged execution.

### **72.4 Alternative B — Hook-only enforcement**

The application implements security checks through pre-execution hooks.

Advantages include centralized interception, reusable checks and integration with supported agent lifecycle events.

Disadvantages include dependency on correct hook coverage, configuration integrity, product-version behavior and failure handling.

Hooks are valuable, but they cannot independently restrict all alternative execution paths or operating-system capabilities.

### **72.5 Alternative C — Sandbox-only enforcement**

The agent executes within a restricted operating-system or virtual-machine environment.

Advantages include actual resource containment and reduced host exposure.

Disadvantages include incomplete business authorization semantics.

For example, an isolated worker may still possess an approved banking API connection. The sandbox does not inherently know which specific customer's refund it may issue.

### **72.6 Alternative D — Layered deterministic enforcement**

The application combines:

```
Trusted identity and scope
    ↓
Registered operation contract
    ↓
Deterministic authorization
    ↓
State-bound human approval where required
    ↓
Restricted execution environment
    ↓
Idempotent effect tracking
    ↓
Authoritative reconciliation and publication
```

Hooks assist lifecycle integration.

Operating-system restrictions constrain technical capabilities.

Application policy establishes business authority.

### **72.7 Alternative comparison**

| Criterion                          | A: Prompt    | B: Hooks                | C: Sandbox                   | D: Layered             |
| ---------------------------------- | ------------ | ----------------------- | ---------------------------- | ---------------------- |
| Implementation simplicity          | High         | Moderate                | Moderate                     | Lower                  |
| Independent resource authorization | Weak         | Possible                | Limited                      | Strong                 |
| Actual filesystem containment      | No           | Not inherently          | Yes, if correctly configured | Yes, if verified       |
| Business approval semantics        | Weak         | Possible                | Not inherent                 | Explicit               |
| Replay protection                  | No           | Requires implementation | No                           | Explicit               |
| Alternative-path containment       | Weak         | Coverage-dependent      | Resource-dependent           | Complementary controls |
| Recovery architecture              | Limited      | Requires implementation | Limited                      | Explicit               |
| Enterprise suitability             | Insufficient | Partial                 | Partial                      | Preferred              |

### **72.8 Decision**

Adopt Alternative D as the proposed foundational architecture.

Every consequential operation must pass an independently enforced authorization boundary.

Where required, approval must be bound to the exact operation, relevant resource state, eligible reviewer and permitted lifetime.

Executing code must receive only necessary resources and credentials.

The operation lifecycle must preserve stable effect identity and reconcile uncertain external outcomes.

### **72.9 Positive consequences**

The architecture improves:

- Prevention of unauthorized operations.
- Resource and credential containment.
- Approval specificity.
- Concurrent execution safety.
- Duplicate-effect prevention.
- Audit attribution.
- Recovery from interrupted workflows.
- Reuse of security capabilities across agent applications.

### **72.10 Negative consequences**

The architecture requires additional policy infrastructure, protected deployment configuration, transactional storage, reviewer workflows, sandbox configuration and integration testing.

It can increase latency and operational complexity.

These costs should be measured using the principles developed in Domain 6, without sacrificing mandatory security controls.

### **72.11 Non-negotiable constraints**

The application must not:

- Treat model output as trusted identity or approval.
- Allow unregistered operations to resolve arbitrary execution functions.
- Treat valid arguments as sufficient authorization.
- Automatically execute prohibited operations outside the sandbox after a denial.
- Reuse approval for materially changed operations.
- Ignore current resource state before consequential execution.
- Generate a new effect merely because a previous response was lost.
- Claim operating-system isolation from passing application-policy tests.

## **73. Production acceptance matrix**

The matrix below separates locally demonstrated fixture behavior from unverified production requirements.

### **73.1 Tool and authorization controls**

| Verification area           | Acceptance criterion                             | Evidence                   |
| --------------------------- | ------------------------------------------------ | -------------------------- |
| Registered tool identity    | Reject unknown operation                         | Local                      |
| Required argument structure | Enforce exact teaching field set                 | Local, partially exercised |
| Unexpected field            | Reject unrecognized authority claim              | Local                      |
| Integer type                | Reject Boolean amount                            | Local                      |
| Financial range             | Reject negative amount                           | Local                      |
| Trusted context issuance    | Authenticate actual principal                    | Outstanding                |
| Current principal           | Reject revoked requester                         | Local                      |
| Current capability registry | Revalidate actual granted permissions            | Outstanding                |
| Tenant isolation            | Reject mismatched tenant                         | Local                      |
| Same-tenant resource scope  | Reject unassigned resource                       | Local                      |
| Authorized read             | Return permitted resource fixture                | Local                      |
| Complete mediation          | Verify no alternate execution path bypasses gate | Outstanding                |
| Tool-result privacy         | Apply audience-specific disclosure policy        | Outstanding                |

### **73.2 Approval and transaction controls**

| Verification area              | Acceptance criterion                                | Evidence                                |
| ------------------------------ | --------------------------------------------------- | --------------------------------------- |
| Missing approval               | No new consequential effect                         | Local                                   |
| Approved operation             | Apply one eligible synthetic mutation               | Local                                   |
| Self-approval                  | Reject requester approving own operation            | Local                                   |
| Reviewer eligibility           | Reject unregistered reviewer                        | Local                                   |
| Authenticated human approval   | Derive reviewer from protected identity channel     | Outstanding                             |
| Exact arguments                | Reject changed amount                               | Local                                   |
| Execution scope                | Reject changed run identity                         | Local                                   |
| Expiration                     | Reject at exact expiry boundary                     | Local                                   |
| Resource freshness             | Reject changed resource version                     | Local                                   |
| Reviewer revocation            | Reject new execution after reviewer removal         | Local                                   |
| Policy versioning              | Verify applicable current policy across deployments | Outstanding                             |
| Balance at approval            | Reject excessive requested amount                   | Local                                   |
| Balance at execution           | Revalidate mutable business precondition            | Implemented; dedicated test outstanding |
| Single-use approval            | Reject reuse for a new operation                    | Local                                   |
| Idempotent replay              | Return original matching receipt                    | Local                                   |
| Conflicting replay             | Reject same key with changed arguments              | Local                                   |
| Concurrent duplicate execution | Twenty submitted calls produce one effect           | Local                                   |
| Competing approvals            | Stale second approval rejected                      | Local                                   |
| Durable approval consumption   | Survive process or database failure                 | Outstanding                             |
| Distributed atomicity          | Prevent conflicting mutations across hosts          | Outstanding                             |
| External idempotency           | Verify authoritative service contract               | Outstanding                             |
| Ambiguous outcome              | Reconcile interrupted external execution            | Outstanding                             |

### **73.3 Hook and permission controls**

| Verification area         | Acceptance criterion                                     | Evidence    |
| ------------------------- | -------------------------------------------------------- | ----------- |
| Hook registration         | Correct event handler invoked                            | Outstanding |
| Matcher coverage          | All relevant tool variants intercepted                   | Outstanding |
| Hook denial               | Prohibited actual tool call never executes               | Outstanding |
| Hook failure              | Missing script cannot authorize prohibited action        | Outstanding |
| Hook timeout              | Mandatory check fails safely                             | Outstanding |
| Configuration integrity   | Worker cannot disable protected hooks                    | Outstanding |
| Permission mode           | Actual installed behavior matches approved configuration | Outstanding |
| Enabled-tool inventory    | Unnecessary tools removed or independently restricted    | Outstanding |
| Modified arguments        | Final executed input revalidated                         | Outstanding |
| Human permission callback | Correctly scoped approval interaction                    | Outstanding |
| Agent SDK integration     | Actual SDK callback behavior verified                    | Outstanding |
| Claude Code integration   | Actual CLI hook behavior verified                        | Outstanding |

### **73.4 Actual sandbox and operational controls**

| Verification area         | Acceptance criterion                                     | Evidence    |
| ------------------------- | -------------------------------------------------------- | ----------- |
| Approved filesystem read  | Permitted synthetic file accessible                      | Outstanding |
| Approved filesystem write | Assigned workspace writable                              | Outstanding |
| Protected filesystem read | Synthetic protected file inaccessible                    | Outstanding |
| Outside-workspace write   | Unauthorized write impossible                            | Outstanding |
| Link handling             | Applicable containment restrictions enforced             | Outstanding |
| Process privileges        | Unnecessary capabilities unavailable                     | Outstanding |
| Descendant cleanup        | Worker process tree contained and cleaned                | Outstanding |
| Resource limits           | CPU, memory and process limits enforced                  | Outstanding |
| Network egress            | Unauthorized test destination inaccessible               | Outstanding |
| Credential isolation      | Unnecessary secrets unavailable                          | Outstanding |
| Unsandboxed execution     | Prohibited escape paths remain disabled                  | Outstanding |
| Financial admission       | Paid execution requires valid reservation                | Outstanding |
| Original deadline         | Complete workflow allowance enforced                     | Outstanding |
| Privacy-aware audit       | Protected events attributable without raw secret leakage | Outstanding |
| Incident recovery         | Security and external-effect state reconciled            | Outstanding |

### **73.5 Release requirements**

**Authorization**

Trusted identity, complete mediation and resource-specific access.

**Isolation**

Verified filesystem, process, credential and network restrictions.

**Approval**

Exact operation binding, freshness, reviewer authority and replay protection.

**Effect integrity**

Durable transaction state, idempotency and authoritative recovery.

All applicable mandatory requirements must be satisfied before production deployment.

## **74. Interactive production-readiness assessment**

This simulator illustrates why a successful policy test suite alone cannot establish complete execution security.

Teaching assessment · Initial state reflects the limited scope of this lab

**Local policy enforcement tests**

Positive and negative application-policy evidence

**Real identity integration**

Authenticated principal and reviewer context

**Durable transactional execution**

Crash-safe operation and approval state

**Actual Claude hooks**

Verified SDK or CLI event behavior

**Filesystem isolation**

Actual protected-path access tests

**Process isolation**

Capability and process-resource tests

**Network and credentials**

Verified egress and scoped service authority

**External effect reconciliation**

Authoritative idempotency and recovery

**Production security evaluation**

Representative independent security evidence

Selected verification areas completed

# **1/9**

**Production verification remains incomplete.**

Outstanding mandatory areas cannot be compensated for by a higher unit-test pass rate.

This is an educational assessment, not an automated security certification.

## **75. Operational incident playbook**

### **75.1 Incident A — Unauthorized operation executes**

The first priority is to contain additional effects.

Investigate the actual path from model proposal to external operation.

| Boundary          | Investigation question                                   |
| ----------------- | -------------------------------------------------------- |
| Tool registry     | Was the operation registered and correctly classified?   |
| Trusted context   | Was the actual principal established correctly?          |
| Policy decision   | Did the applicable authorization deny or allow?          |
| Enforcement point | Was the decision enforced at dispatch?                   |
| Sandbox           | Could an alternate process reach the protected resource? |
| Credentials       | Did the worker possess excessive authority?              |
| External service  | Did it independently enforce applicable permissions?     |
| Audit             | Can the actual effect be attributed?                     |

A stronger prompt alone is not an adequate incident mitigation when the actual defect is missing authorization.

### **75.2 Incident B — Mandatory hook stops firing**

Potential causes include deployment mismatch, disabled configuration, incorrect matcher, missing executable or product-version changes.

The appropriate response is to verify actual invocation coverage and fail-safe behavior.

If the hook is security critical, protected operations should remain restricted until an equivalent approved control is established.

### **75.3 Incident C — Approval exists but operation is denied**

Inspect:

- Exact operation identity.
- Approved and current resource versions.
- Current requester and reviewer authority.
- Expiration.
- Policy changes.
- Consumed approval state.
- Existing logical operation result.

A denial may indicate that the security mechanism is functioning correctly.

Do not automatically relax the approval policy to restore execution.

### **75.4 Incident D — Duplicate consequential effect**

Inspect logical operation identity, request digests, transaction atomicity and external-service idempotency.

Determine whether the duplicate requests shared an authoritative logical identity.

The absence of duplicate effects in a local thread-pool test does not establish distributed payment consistency.

### **75.5 Incident E — Worker accesses prohibited resource**

Treat this as a containment failure requiring investigation of actual execution capability.

Inspect filesystem mappings, process identity, inherited credentials, external service policies and alternative tool paths.

A tool-name filter alone cannot establish why a process was technically able to access the resource.

### **75.6 Incident recovery flow**

\#chatgpt-mermaid-\_r_a84\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_a84\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a84\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_a84\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_a84\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_a84\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_a84\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_a84\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a84\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a84\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_a84\_ p{margin:0;}#chatgpt-mermaid-\_r_a84\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_a84\_ .label text,#chatgpt-mermaid-\_r_a84\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .node rect,#chatgpt-mermaid-\_r_a84\_ .node circle,#chatgpt-mermaid-\_r_a84\_ .node ellipse,#chatgpt-mermaid-\_r_a84\_ .node polygon,#chatgpt-mermaid-\_r_a84\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .rough-node .label text,#chatgpt-mermaid-\_r_a84\_ .node .label text,#chatgpt-mermaid-\_r_a84\_ .image-shape .label,#chatgpt-mermaid-\_r_a84\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_a84\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .rough-node .label,#chatgpt-mermaid-\_r_a84\_ .node .label,#chatgpt-mermaid-\_r_a84\_ .image-shape .label,#chatgpt-mermaid-\_r_a84\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_a84\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_a84\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a84\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a84\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a84\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a84\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_a84\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_a84\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_a84\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_a84\_ .icon-shape,#chatgpt-mermaid-\_r_a84\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_a84\_ .icon-shape p,#chatgpt-mermaid-\_r_a84\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_a84\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_a84\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_a84\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_a84\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_a84\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_a84\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_a84\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a84\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_a84\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_a84\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_a84\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .node rect,#chatgpt-mermaid-\_r_a84\_ .node circle,#chatgpt-mermaid-\_r_a84\_ .node ellipse,#chatgpt-mermaid-\_r_a84\_ .node polygon,#chatgpt-mermaid-\_r_a84\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_a84\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_a84\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_a84\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_a84\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_a84\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Unauthorized or uncertainoperation detectedContain additional effectsPreserve approved auditevidenceKnown external effect?Reconcile authoritative stateRetain unresolved operationidentityIdentify enforcement failureApply targeted remediationExecute positive andnegative regression testsVerify real executioncontainmentGoverned service recoveryYesUncertain

Depending on the incident, additional privacy, legal, financial and organizational response may be required.

## **76. Security economics and approval capacity**

The mechanisms in this lesson add operational cost.

Human approval is particularly important because it creates a separate service-capacity problem.

### **76.1 Worked example**

Suppose an organization receives 1,000 consequential-operation requests per working day.

Of these, 20% require manual review.

\\[ N\_{\text{review}}=1000(0.20)=200 \\]

If the average review takes three minutes:

\\[ W\_{\text{review}}=200(3)=600 \text{ minutes/day} \\]

That equals ten reviewer-hours per day.

This excludes waiting, shift coverage and workload variability.

### **76.2 Interactive reviewer capacity simulator**

Illustrative daily approval workload model

Daily operation requests

**1,000**



Manual approval fraction

**20%**



Mean review duration

**3 min**



Available reviewers

**2**



Productive review hours/person

**6h**



Daily review requests

# **200**

Daily review labor

# **10.0h**

Available daily labor

# **12h**

Modeled utilization

# **83.3%**

Modeled remaining review capacity: 2.0 hours/day.This is a deterministic staffing model. It does not predict queue waiting or approval latency distributions.

### **76.3 Relationship to approval expiry**

If review queues grow, the workflow may encounter expired proposals or stale resource state.

A well-designed system distinguishes:

```
Proposal waiting time
Human review duration
Approval lifetime after issuance
Time from approval to execution
```

These are separate operational intervals.

Do not simply issue longer-lived approvals to conceal an unresolved review-capacity problem.

## **77. Common professional engineering anti-patterns**

| Anti-pattern                        | Why it fails                                          | Corrective architecture                   |
| ----------------------------------- | ----------------------------------------------------- | ----------------------------------------- |
| Prompt-only authorization           | Model behavior is not an enforced permission boundary | Trusted application policy                |
| Model-generated identity            | Allows untrusted claims to determine authority        | Authenticated runtime context             |
| Schema-only validation              | Structurally valid requests can remain unauthorized   | Semantic and resource checks              |
| Tenant-only authorization           | Same-tenant records can still be restricted           | Object-level authorization                |
| Dynamic arbitrary function dispatch | Untrusted names can select unintended behavior        | Registered operation allowlist            |
| Hook-only security                  | Alternative execution paths may remain available      | Complete mediation and isolation          |
| Hook failure treated as allowance   | Missing enforcement can expose operations             | Verified mandatory failure policy         |
| Post-hook as prevention             | Operation may already have occurred                   | Pre-dispatch enforcement                  |
| Permission mode as sandbox          | Prompt behavior does not remove OS capabilities       | Actual resource isolation                 |
| Worktree as sandbox                 | Separate working copies do not isolate host access    | Filesystem and process enforcement        |
| Raw path-prefix checks              | Incorrect target containment                          | Path-aware validation and OS restrictions |
| `shell=False` as sandbox            | Child process retains available privileges            | Restricted process environment            |
| Broad test-command allowlist        | Tests may execute untrusted code                      | Isolated verification worker              |
| Network allowlist as authorization  | Approved service may expose unauthorized operations   | Payload and resource authorization        |
| Vague approval                      | Reviewer cannot assess exact effect                   | Canonical operation preview               |
| Self-approval                       | Removes required separation of duties                 | Independent reviewer enforcement          |
| Approval without expiry             | Stale authority can remain usable                     | Bounded validity                          |
| Approval without argument binding   | Executed operation can differ from approved one       | Canonical digest or equivalent binding    |
| Check without atomic mutation       | Concurrent state changes can invalidate decision      | Transactional preconditions               |
| Retry with a new logical key        | May repeat external effect                            | Stable idempotency identity               |
| Cancellation equals rollback        | Remote effect may already have occurred               | Authoritative reconciliation              |
| Passing tests equals security       | Tests verify only specified properties                | Layered production verification           |

## **78. CCDV-P professional examination reasoning**

The following are original worked scenarios, not actual certification questions.

### **78.1 Scenario — Valid tool arguments but unauthorized customer**

The model returns a schema-valid refund request for a record outside the employee's assigned scope.

The correct architectural response is to reject the operation at the resource authorization boundary.

Schema validity does not establish authority.

### **78.2 Scenario — Same-tenant confidentiality failure**

A banking employee has permission to read refund records but requests a record assigned to another employee within the same tenant.

The application must enforce the required object-level policy.

Tenant equality alone is insufficient.

### **78.3 Scenario — Model claims approval**

A model includes `"approved": true` in a proposed operation.

The runtime should ignore or reject the untrusted claim under its strict argument contract.

Approval originates from a protected approval mechanism.

### **78.4 Scenario — Hook observes an unauthorized action after execution**

A post-execution hook discovers that an operation should have been prohibited.

The organization needs an independent preventive enforcement point.

The post-hook remains useful for detecting and containing the incident.

### **78.5 Scenario — Missing mandatory hook script**

An administrator discovers that a configured policy script is unavailable.

The correct investigation concerns actual hook failure semantics and protected operation behavior.

A security-critical hook must not become an accidental fail-open path.

### **78.6 Scenario — Agent SDK permission callback never fires**

An operation is executed without reaching the application permission callback.

The engineer should inspect the complete permission evaluation sequence.

Mandatory business enforcement cannot depend solely on callbacks that are invoked only for operations requiring approval.

### **78.7 Scenario — Read-only agent has an unrestricted shell**

An application disables ordinary editing tools but leaves unrestricted shell execution available.

The agent may still possess technical write capabilities.

Remove unnecessary execution interfaces and verify actual filesystem restrictions.

### **78.8 Scenario — Isolated Git worktree**

The supervisor assumes each worker is secure because it receives a separate Git worktree.

Git worktrees provide repository organization and working-copy separation, not comprehensive operating-system containment.

### **78.9 Scenario — Path validation succeeds before filesystem change**

A target is validated, then its underlying filesystem state changes before access.

The engineer should address TOCTOU through appropriate atomic access mechanisms, controlled filesystem state and actual isolation.

### **78.10 Scenario — Approved command executes untrusted tests**

A test command is on the permitted list.

Its test files execute code from the repository.

The verification environment must still enforce appropriate filesystem, network, credential and process restrictions.

### **78.11 Scenario — Network access approved for internal service**

The worker is allowed to connect to a banking API.

This does not authorize every account or operation exposed by that API.

The service must independently enforce business authorization.

### **78.12 Scenario — Approval amount changed**

A reviewer approves a $100 operation.

The model later requests $150 using the existing approval.

The original approval is not applicable to the modified operation.

### **78.13 Scenario — Approval expired during execution planning**

An operation has not been dispatched, and its required approval expires.

The runtime should not issue the operation using expired authority.

Obtain new applicable approval if the task remains authorized and useful.

### **78.14 Scenario — Resource state changed**

A refund approval is bound to resource version 42.

The current resource version is 43.

The gate should reject the stale approval or use an explicitly approved state-revalidation policy.

### **78.15 Scenario — User access revoked after approval**

The employee loses applicable authority before a new consequential dispatch.

Current authorization must take precedence over the earlier approval.

### **78.16 Scenario — Independent reviewer required**

A requester is also listed as an eligible reviewer.

The applicable policy prohibits self-approval.

The runtime must enforce separation of duties independently of role membership.

### **78.17 Scenario — Identical retry after successful operation**

A logical operation completes, but the client requests it again using the same key and arguments.

Return the authoritative original result where currently permitted.

Do not repeat the mutation.

### **78.18 Scenario — Same key with different amount**

A repeated request uses the previous logical key but changes the financial amount.

The runtime should reject the idempotency conflict.

### **78.19 Scenario — External payment response lost**

The client times out after dispatching a refund.

The actual effect remains uncertain.

Use the original operation identity and reconcile against authoritative external state before any potentially duplicative action.

### **78.20 Scenario — Local lock protects duplicate requests**

A Python service uses a thread lock and passes concurrent local tests.

The organization deploys several independent service instances.

A process-local lock does not coordinate independent hosts.

Production enforcement requires appropriate distributed or transactional state management.

### **78.21 Scenario — Coding worker modifies its policy configuration**

An implementation agent can edit the same security configuration that restricts its actions.

The enforcement configuration must be protected outside the worker's ordinary modification authority.

### **78.22 Scenario — Approved merge commit changes**

A reviewer approves a specific source commit.

The implementation worker adds another commit before merge.

Bind approval to the exact source identity and re-establish applicable acceptance evidence.

### **78.23 Scenario — Sandbox denial triggers unrestricted retry**

A process cannot access a protected resource under its sandbox policy.

The supervisor retries outside the sandbox to complete the task.

This defeats the intended containment boundary.

Use governed failure handling or an independently authorized alternative.

### **78.24 Scenario — Faster execution by skipping approval**

A deployment eliminates manual approval to improve latency.

If approval is mandatory for the operation, the optimization is ineligible.

Improve review efficiency without removing required authority checks.

## **79. Examination reasoning matrix**

| Scenario clue                        | Preferred engineering decision                   |
| ------------------------------------ | ------------------------------------------------ |
| Model proposes privileged operation  | Independent deterministic authorization          |
| User claims elevated role            | Authenticated execution context                  |
| Valid JSON                           | Additional semantic and resource validation      |
| Resource belongs to another tenant   | Deny protected access                            |
| Same tenant, unauthorized owner      | Enforce object-level assignment                  |
| Unknown operation                    | Reject through trusted registry                  |
| Need to stop action before execution | Preventive enforcement point                     |
| Need to observe completed effect     | Post-execution evidence                          |
| Mandatory hook crashes               | Verify fail-safe behavior                        |
| Permission callback not invoked      | Independent complete mediation                   |
| Need actual filesystem containment   | Operating-system isolation                       |
| Separate Git worktree                | Add actual resource restrictions                 |
| Need restricted shell execution      | Narrow command interface and sandbox             |
| Approved network destination         | Validate business operation and payload          |
| Consequential business action        | Exact trusted approval where required            |
| Reviewer equals requester            | Enforce separation of duties                     |
| Approval expired                     | Do not dispatch new effect                       |
| Arguments changed                    | Reject approval mismatch                         |
| Resource version changed             | Revalidate or obtain new approval                |
| Duplicate logical operation          | Return known original result                     |
| Duplicate key, different arguments   | Reject conflict                                  |
| Timeout after external dispatch      | Reconcile authoritative state                    |
| Multi-instance execution             | Durable transactional coordination               |
| Worker can modify policy             | Protect enforcement configuration                |
| Local security tests pass            | Conduct actual integration and isolation testing |

## **80. Formal security invariants and mathematical reference**

### **80.1 Authorization conjunction**

For the simplified teaching policy:

\\[ A = P\_{\text{active}} \land C\_{\text{permitted}} \land T\_{\text{match}} \land R\_{\text{assigned}} \\]

An operation cannot execute if any mandatory condition is false.

### **80.2 Approval validity**

\\[ V = D\_{\text{match}} \land S\_{\text{match}} \land E\_{\text{match}} \land H\_{\text{eligible}} \land U\_{\text{unused}} \land (t\<t\_{\text{expiry}}) \\]

Where:

| Symbol                     | Meaning                           |
| -------------------------- | --------------------------------- |
| \\(D\_{\text{match}}\\)    | Exact operation digest matches    |
| \\(S\_{\text{match}}\\)    | Applicable resource state matches |
| \\(E\_{\text{match}}\\)    | Applicable policy epoch matches   |
| \\(H\_{\text{eligible}}\\) | Reviewer remains eligible         |
| \\(U\_{\text{unused}}\\)   | Approval remains unconsumed       |

### **80.3 New consequential execution**

\\[ Execute\_{\text{new}} = A\land V\land B \\]

Where \\(B\\) represents the relevant current business preconditions.

This expression assumes the other mandatory execution requirements, such as schema validity and resource admission, have also been established.

### **80.4 Idempotency invariant**

For a logical operation key \\(k\\):

\\[ N\_{\text{effects}}(k)\le1 \\]

This is the intended effect-level invariant.

The local implementation demonstrates it for its tested process-local scenarios.

A distributed external operation requires additional authoritative enforcement.

### **80.5 Resource-version transition**

\\[ v\_{\text{new}}=v\_{\text{old}}+1 \\]

A state-changing operation advances the resource version under the teaching contract.

An earlier approval bound to \\(v\_{\text{old}}\\) can no longer authorize another new mutation.

### **80.6 Approval review capacity**

\\[ N\_{\text{review}}=N\_{\text{requests}}p\_{\text{review}} \\]

\\[ W\_{\text{review}}=N\_{\text{review}}E[S\_{\text{review}}] \\]

\\[ \rho\_{\text{review}}= \frac{W\_{\text{review}}} {C\_{\text{review}}} \\]

These formulas support operational planning, not authorization decisions.

## **81. Official technical references**

The following documentation supports the provider-specific portions of this lesson.

| Reference                                                                                                                                    | Engineering relevance                                         |
| -------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------- |
| [Claude Code — Hooks reference](https://code.claude.com/docs/en/hooks?utm_source=chatgpt.com)                                                | Lifecycle events, decisions, handler failures and hook output |
| [Claude Code — Configure permissions](https://code.claude.com/docs/en/permissions?utm_source=chatgpt.com)                                    | Permission rules, modes, precedence and managed configuration |
| [Claude Code — Sandboxing](https://code.claude.com/docs/en/sandboxing?utm_source=chatgpt.com)                                                | Filesystem and network restrictions, strict sandbox operation |
| [Claude Agent SDK — Hooks](https://code.claude.com/docs/en/agent-sdk/hooks?utm_source=chatgpt.com)                                           | Python and TypeScript lifecycle callbacks                     |
| [Claude Agent SDK — Permissions](https://code.claude.com/docs/en/agent-sdk/permissions?utm_source=chatgpt.com)                               | Permission evaluation and callback integration                |
| [Claude — Handle tool calls](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls?utm_source=chatgpt.com)         | Application execution of model-proposed custom tools          |
| [Claude Managed Agents — Permission policies](https://platform.claude.com/docs/en/managed-agents/permission-policies?utm_source=chatgpt.com) | Managed tool authorization contracts                          |
| [Python — Threading](https://docs.python.org/3/library/threading.html?utm_source=chatgpt.com)                                                | Local locking and thread coordination                         |
| [Python — Secrets](https://docs.python.org/3/library/secrets.html?utm_source=chatgpt.com)                                                    | Secure random token generation                                |
| [Python — Subprocess](https://docs.python.org/3/library/subprocess.html?utm_source=chatgpt.com)                                              | Process invocation and timeout semantics                      |
| [Python — Pathlib](https://docs.python.org/3/library/pathlib.html?utm_source=chatgpt.com)                                                    | Path representation and resolution                            |

The Claude Code hooks, permission, sandboxing and Agent SDK documentation were directly consulted during lesson preparation.

The Python links provide supporting technical references.

Provider-specific behavior can change. Pin and verify the actual installed versions before treating any illustrative configuration as a production enforcement contract.

# **Comprehensive lesson summary**

## **The secure operation lifecycle**

**01 — Establish identity**

Create trusted principal, tenant and capability context.

**02 — Register**

Resolve the proposed tool through an approved operation contract.

**03 — Validate**

Enforce strict argument structure, types and business values.

**04 — Authorize**

Evaluate current operation permission and resource ownership.

**05 — Approve**

Obtain exact, trusted additional consent when required.

**06 — Bind**

Associate approval with operation identity, resource state and lifetime.

**07 — Revalidate**

Detect changes in authority, arguments and business preconditions.

**08 — Isolate**

Restrict actual filesystem, process, credential and network capabilities.

**09 — Execute**

Perform the admitted operation within mandatory execution controls.

**10 — Deduplicate**

Prevent unintended repeated effects using authoritative logical identity.

**11 — Reconcile**

Resolve uncertain external outcomes and preserve financial accountability.

**12 — Audit and publish**

Record protected evidence and disclose only authorized results.

## **Essential professional distinctions**

| Concept A             | Concept B               | Fundamental distinction                                            |
| --------------------- | ----------------------- | ------------------------------------------------------------------ |
| Capability            | Authority               | Technical ability versus permitted action                          |
| Authentication        | Authorization           | Identity versus access                                             |
| Tool schema           | Security policy         | Structural contract versus permission                              |
| Policy decision point | Enforcement point       | Evaluated decision versus unavoidable control                      |
| Pre-execution hook    | Post-execution hook     | Prevention versus observation                                      |
| Permission mode       | Sandbox                 | Approval behavior versus actual resource restriction               |
| Worktree              | Isolation boundary      | Repository separation versus host containment                      |
| Approval              | Authorization           | Additional consent versus underlying authority                     |
| Approval digest       | Authentication          | Operation binding versus trusted issuer identity                   |
| TOCTOU check          | Atomic execution        | Earlier observation versus protected mutation                      |
| Replay                | Idempotent retry        | Unauthorized reuse versus retrieval of original effect result      |
| Local lock            | Distributed transaction | In-process coordination versus cross-service consistency           |
| Timeout               | Rollback                | Interrupted waiting versus reversed effect                         |
| Test passage          | Security assurance      | Verified fixture behavior versus comprehensive deployment evidence |

**The most important engineering principle of Lesson 7.2 is that an agent's ability to request an action must never be confused with authority or technical capability to perform that action outside a protected boundary.**

## **Implementation evidence and limitations**

Comprehensive thematic parts

# **8**

Numbered technical sections

# **81**

Actually executed tests

# **23/23**

Concurrent duplicate requests tested

# **20**

Effects in duplicate-request test

# **1**

Live Claude requests

# **0**

Actual OS sandbox tests

# **0**

Actual financial transactions

# **0**

Verified local implementation coverage

Strict tool argument contracts

Tenant and resource authorization

Independent reviewer requirement

Exact operation approval binding

Approval expiry and revocation

Resource version checks

Single-use approval consumption

Idempotent receipt replay

Concurrent duplicate-request protection

Competing approval rejection

The Python reference implementation was actually executed. All 23 tests passed.

The following limitations remain:

- The engine performs synthetic in-memory mutations rather than external financial operations.
- The trusted context and reviewer identity are fixtures, not authenticated sessions.
- The permission snapshot is not independently refreshed through a live authorization service.
- The lock provides process-local coordination, not distributed transactional consistency.
- Approval consumption and result persistence are not durable or crash-safe.
- The implementation does not enforce actual filesystem, process or network isolation.
- The Claude Code and Agent SDK examples were not executed.
- Deadline enforcement, protected audit storage and external-effect reconciliation remain proposed integration requirements.
- Several negative tests establish rejection without asserting every possible security-relevant state change or exact denial reason.
- Universal Agent Harness and CoreBase DevFlow architectures are proposals, not verified repository modifications.
- Interactive simulations use simplified teaching policies rather than real production security evidence.

The lesson follows the eight-part comprehensive teaching structure established in Lessons 6.1–7.1 and L06. An exact 2,000-line count has not been mechanically verified.

No Markdown download or mandatory quizzes have been included.

## **Runnable implementation**

**Complete deterministic tool gate**\
gate.py⁠

**Complete 23-test verification suite**\
test_gate.py⁠

Actual locally executed Python source files.

# **Domain 7 — Runtime Guardrails and Production Security**

Comprehensive instructional lessons covered

# **2 / 5 · 40%**

**7.1 — Layered Guardrails, PII Redaction and Refusal Handling**

8 parts · 62 sections · 22 local tests passed

**7.2 — Deterministic Tool Gates, Hooks, Sandboxes and Approval**

8 parts · 81 sections · 23 local tests passed

**7.3 — Prompt Injection, Tool/Memory Poisoning and Data Egress**

Next comprehensive professional deep dive

**7.4 — Adversarial Testing, Secure MCP and Guardrail Calibration**Security evaluation and external integration

**7.5 — Workload Identity, Federation, Secrets and Audit**Enterprise identity and accountability

**L07 — Runtime Security and Red Team**

Integrated practical security lab

## **How Lessons 7.1 and 7.2 work together**

7.1 — Information and response security

**What may enter or leave the agent runtime?**

Privacy minimization, semantic screening, refusal classification and controlled publication.

7.2 — Execution security

**What is the agent actually allowed to do?**

Independent authorization, tool enforcement, restricted execution, exact approval and effect integrity.

7.3 — Adversarial information-flow security

**What happens when untrusted content attempts to redirect execution?**

Prompt injection, retrieved-content trust, tool and memory poisoning, provenance and controlled data egress.

# **Next lesson — 7.3: Prompt Injection, Tool/Memory Poisoning and Data Egress**

Lesson 7.2 established the deterministic boundary between model-generated intent and actual execution.

Lesson 7.3 will examine how untrusted content can attempt to influence the agent's decisions, and how the runtime can detect and contain those attempts.

The comprehensive lesson will cover direct and indirect prompt injection, instruction provenance, untrusted tool-result handling, persistent memory integrity, context poisoning, information-flow classification, destination-aware egress enforcement, cross-tenant leakage prevention, defensive adversarial testing and incident containment.

It will also connect these mechanisms to the Universal Agent Harness and CoreBase DevFlow context-harness architecture.

Continue to Lesson 7.3 — Comprehensive Deep Dive
