---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 1.3 — Delegation, Context Isolation and Human Approval**

CCDV-P

Domain 1 · Exam weight 17%

Lesson 7/54

**Core principle:** Delegating a task to another agent must not delegate unrestricted authority. Every worker must operate within an independently enforced scope, receive only necessary context, and obtain authoritative approval before performing consequential operations.

In Lesson 1.1, we learned how to select an execution architecture. In Lesson 1.2, we implemented supervisor–worker coordination. In this lesson, we focus on making that coordination secure, isolated and accountable.

The fundamental engineering problem is:

**How can we give agents sufficient autonomy to perform complex tasks without allowing them to expand their own authority?**

## **1. Lesson objectives**

| Competency                   | Engineering outcome                                         |
| ---------------------------- | ----------------------------------------------------------- |
| Delegation contracts         | Define explicit worker objectives and execution boundaries  |
| Permission attenuation       | Prevent delegated workers from acquiring broader authority  |
| Trusted identity propagation | Preserve authenticated identity across execution boundaries |
| Context isolation            | Separate worker-specific reasoning contexts                 |
| Execution isolation          | Restrict filesystem, process, network and resource access   |
| Human-in-the-loop            | Introduce controlled approval checkpoints                   |
| Approval binding             | Bind human decisions to exact proposed operations           |
| Suspension and resumption    | Pause execution safely while awaiting decisions             |
| Delegation security          | Prevent privilege escalation and confused-deputy attacks    |
| Verification                 | Test authorization, isolation and approval invariants       |

We will continue using the banking dispute investigation and enterprise software engineering scenarios.

## **2. The fundamental delegation problem**

Suppose a banking supervisor agent receives the following request:

> Investigate refund R-101, determine whether the customer is eligible, and prepare a recommendation.

The supervisor delegates work to three specialized agents.

Now imagine that the refund worker encounters a tool capable of initiating a financial transaction.

Should the worker be permitted to use it?

No. The original task authorizes an investigation, not payment execution.

The worker's discovery of a capability must not expand the authority granted by the original request.

## **3. Understanding the different forms of delegation**

Delegation can transfer responsibility for a task without transferring every capability possessed by the parent agent.

| Delegation dimension  | Meaning                                                | Banking example           |
| --------------------- | ------------------------------------------------------ | ------------------------- |
| Task delegation       | Assign a specific objective                            | Investigate refund status |
| Context delegation    | Supply necessary information                           | Refund reference R-101    |
| Capability delegation | Permit selected operations                             | `get_refund_status`       |
| Resource delegation   | Limit accessible records                               | R-101 only                |
| Budget delegation     | Allocate execution resources                           | Three tool calls          |
| Decision delegation   | Permit selected decisions                              | Choose relevant evidence  |
| Authority delegation  | Grant independently established operational permission | Read an authorized record |

These dimensions should be represented explicitly in a professional execution contract.

A natural-language instruction such as "investigate this customer" is insufficient to establish all seven boundaries.

## **4. Permission attenuation — the foundation of secure delegation**

Permission attenuation means reducing or restricting authority as work is delegated from one execution context to another.

A worker should receive only the intersection of the permissions that are independently available to the parent, permitted for the worker, required by the task and allowed by current organizational policy.

\\[ P\_{\text{worker}}= P\_{\text{parent}} \cap P\_{\text{role}} \cap P\_{\text{task}} \cap P\_{\text{policy}} \\]

Resource restrictions, tenant boundaries, credential validity and execution budgets must also be enforced.

**Authenticated principal**

Original independently established authority

policy:read

refund:read

case:read

ticket:create

Apply supervisor task restrictions

**Supervisor**

policy:read

refund:read

case:read

Apply worker-specific restrictions

**Policy worker**

policy:read

**Refund worker**

refund:read

Authority narrows through delegation. A worker cannot recover permissions removed from its parent execution scope.

### **Permission attenuation versus privilege escalation**

| Behavior                                                                  | Classification                   |
| ------------------------------------------------------------------------- | -------------------------------- |
| Parent can read ten records; worker can read one                          | Permission attenuation           |
| Parent can read refunds; worker can read and execute refunds              | Unauthorized authority expansion |
| Worker receives only task-relevant credentials                            | Least privilege                  |
| Worker discovers a new tool and automatically receives access             | Unsafe capability expansion      |
| Independently authorized service receives a separately approved operation | Separate authorization workflow  |

The final example is important. A financial execution service may have permissions that the investigation agent does not possess. That is acceptable when the service operates under independently established business authority—not merely because the agent delegated a task to it.

## **5. Trusted identity propagation**

An agent should not be allowed to invent or modify the identity under which its delegated task executes.

Consider this proposed tool input:

```
{
  "refund_id": "R-202",
  "tenant_id": "bank-b",
  "role": "administrator",
  "approved": true
}
```

If those fields originate from the model, they are untrusted claims.

The execution environment must obtain identity and authorization from trusted middleware, verified credentials or authoritative access-control infrastructure.

### **Separate task data from execution authority**

```
from dataclasses import dataclass@dataclass(frozen=True)class Principal:    user_id: str    tenant_id: str    permissions: frozenset[str]    resources: frozenset[str]@dataclass(frozen=True)class ProposedTask:    worker_type: str    objective: str    requested_resources: frozenset[str]    requested_capabilities: frozenset[str]
```

The `Principal` is established independently by trusted application infrastructure.

The `ProposedTask` is generated by the supervisor and must be validated.

\#chatgpt-mermaid-\_r_4kf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4kf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4kf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4kf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4kf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4kf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4kf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4kf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4kf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4kf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4kf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4kf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4kf\_ p{margin:0;}#chatgpt-mermaid-\_r_4kf\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4kf\_ .label text,#chatgpt-mermaid-\_r_4kf\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .node rect,#chatgpt-mermaid-\_r_4kf\_ .node circle,#chatgpt-mermaid-\_r_4kf\_ .node ellipse,#chatgpt-mermaid-\_r_4kf\_ .node polygon,#chatgpt-mermaid-\_r_4kf\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .rough-node .label text,#chatgpt-mermaid-\_r_4kf\_ .node .label text,#chatgpt-mermaid-\_r_4kf\_ .image-shape .label,#chatgpt-mermaid-\_r_4kf\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4kf\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .rough-node .label,#chatgpt-mermaid-\_r_4kf\_ .node .label,#chatgpt-mermaid-\_r_4kf\_ .image-shape .label,#chatgpt-mermaid-\_r_4kf\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4kf\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4kf\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4kf\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4kf\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4kf\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4kf\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4kf\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4kf\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4kf\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4kf\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4kf\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4kf\_ .icon-shape,#chatgpt-mermaid-\_r_4kf\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4kf\_ .icon-shape p,#chatgpt-mermaid-\_r_4kf\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4kf\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4kf\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4kf\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4kf\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4kf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4kf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4kf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4kf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4kf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4kf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4kf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4kf\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4kf\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4kf\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4kf\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4kf\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .node rect,#chatgpt-mermaid-\_r_4kf\_ .node circle,#chatgpt-mermaid-\_r_4kf\_ .node ellipse,#chatgpt-mermaid-\_r_4kf\_ .node polygon,#chatgpt-mermaid-\_r_4kf\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4kf\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4kf\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4kf\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4kf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4kf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated identityDelegation policy gateModel-generated taskWithin authorized scope?Trusted worker grantReject delegationYesNo

### **Why identity propagation matters**

Suppose Employee A belongs to Bank A.

The employee asks the supervisor to investigate R-101.

The supervisor launches a worker using a backend service account that has access to records belonging to both Bank A and Bank B.

Without additional authorization, the worker might exploit the broader service-account privileges to retrieve R-202.

The service account's technical ability to retrieve a record does not establish that the original employee may access it.

A professional architecture preserves the original principal's applicable authority throughout the delegated operation.

## **6. The confused-deputy problem**

The confused-deputy problem occurs when a privileged component is persuaded to use its authority on behalf of a caller who does not possess that authority.

In a multi-agent system, a worker or integration service can become such a component.

**Unsafe delegation**

**Secure delegation**

### **Required safeguards**

| Control                    | Purpose                                                              |
| -------------------------- | -------------------------------------------------------------------- |
| Trusted caller identity    | Establish on whose behalf the operation runs                         |
| Audience-bound credentials | Prevent credentials intended for one service being misused elsewhere |
| Restricted capabilities    | Limit permitted actions                                              |
| Resource authorization     | Verify specific record access                                        |
| Tenant isolation           | Prevent organizational boundary violations                           |
| Current entitlement checks | Respect revocation and policy changes                                |
| Delegation audit           | Record how and why an operation was authorized                       |

This is particularly important for MCP servers, enterprise gateways and agents operating with workload identities.

Authentication of a worker is not sufficient. The backend must also verify that the operation is authorized in its applicable caller and business context.

## **7. Interactive delegation authorization simulator**

**Bank A — Delegated investigation**

Original principal remains authorized

Parent possesses refund:read

Parent possesses refund:execute

Worker roleRefund investigator

Requested capabilityRead refund

Requested resourceR-101 — Authorized refund

Current principal authorization

Pass

Parent possesses requested capability

Pass

Worker role permits capability

Pass

Resource within delegated scope

Pass

Investigation policy permits operation

Pass

## **DELEGATION AUTHORIZED**

The synthetic worker may perform the requested read.

Reset scenarioConceptual permission model using fictional roles and records. No actual authorization system is connected.

Notice that even granting the parent a financial execution capability does not make it available to the refund investigator.

The worker's task and role independently restrict the delegated authority.

## **8. Context isolation — first principles**

Every agent execution receives some combination of instructions, task objectives, conversation history, retrieved evidence, tool definitions, execution results and memory.

When several agents share all of this information, three problems arise:

- Excessive token consumption.
- Irrelevant information interfering with reasoning.
- Unnecessary exposure of confidential data.

Context isolation gives each worker an appropriate working context rather than indiscriminately copying the parent's entire conversation.

### **Context sharing versus context isolation**

**Shared full context**

Every worker receives policy, transaction and historical information, regardless of its responsibility.

**Isolated task-specific context**

Each worker receives the relevant subset of authorized information.

### **Four dimensions of context isolation**

| Dimension    | What should be separated                             |
| ------------ | ---------------------------------------------------- |
| Instructions | Worker-specific responsibilities and constraints     |
| Conversation | Relevant dialogue and task history                   |
| Evidence     | Authorized documents and records needed for the task |
| Memory       | Information stored or recalled across executions     |

Tool catalogs and execution configuration should also be scoped appropriately.

A worker that only reviews banking policy does not need the complete transaction-management tool catalog.

## **9. Context isolation versus execution isolation**

These are related but fundamentally different controls.

| Context isolation                          | Execution isolation                                    |
| ------------------------------------------ | ------------------------------------------------------ |
| Controls information supplied to the model | Controls capabilities available to the running process |
| Reduces irrelevant reasoning context       | Restricts filesystem and network access                |
| Can reduce token consumption               | Can contain unauthorized side effects                  |
| Separates conversation histories           | Separates execution identities and resources           |
| Uses context assembly and task handoffs    | Uses sandboxing, IAM and process boundaries            |

Suppose a policy worker receives no customer transaction records in its prompt.

However, its shell environment contains production database credentials.

The worker's context is isolated, but its execution authority is not adequately isolated.

A malicious or erroneous tool request could still access those records.

**Context isolation is a data-selection mechanism. It is not, on its own, a security sandbox.**

### **Layered isolation architecture**

\#chatgpt-mermaid-\_r_4lg\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4lg\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lg\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lg\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4lg\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4lg\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4lg\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4lg\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4lg\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4lg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lg\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lg\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4lg\_ p{margin:0;}#chatgpt-mermaid-\_r_4lg\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4lg\_ .label text,#chatgpt-mermaid-\_r_4lg\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .node rect,#chatgpt-mermaid-\_r_4lg\_ .node circle,#chatgpt-mermaid-\_r_4lg\_ .node ellipse,#chatgpt-mermaid-\_r_4lg\_ .node polygon,#chatgpt-mermaid-\_r_4lg\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .rough-node .label text,#chatgpt-mermaid-\_r_4lg\_ .node .label text,#chatgpt-mermaid-\_r_4lg\_ .image-shape .label,#chatgpt-mermaid-\_r_4lg\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4lg\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .rough-node .label,#chatgpt-mermaid-\_r_4lg\_ .node .label,#chatgpt-mermaid-\_r_4lg\_ .image-shape .label,#chatgpt-mermaid-\_r_4lg\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4lg\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4lg\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lg\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lg\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4lg\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4lg\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lg\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lg\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4lg\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4lg\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lg\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4lg\_ .icon-shape,#chatgpt-mermaid-\_r_4lg\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4lg\_ .icon-shape p,#chatgpt-mermaid-\_r_4lg\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4lg\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4lg\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lg\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4lg\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4lg\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4lg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4lg\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4lg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4lg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lg\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4lg\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lg\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4lg\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4lg\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4lg\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4lg\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .node rect,#chatgpt-mermaid-\_r_4lg\_ .node circle,#chatgpt-mermaid-\_r_4lg\_ .node ellipse,#chatgpt-mermaid-\_r_4lg\_ .node polygon,#chatgpt-mermaid-\_r_4lg\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4lg\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4lg\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4lg\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4lg\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lg\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorized delegatedobjectiveContext isolationWorker-specific instructionsand evidenceCapability isolationApproved tool registryExecution environmentisolationRestricted filesystem andnetworkBackend resourceauthorizationPermitted operation

These layers complement one another.

## **10. Designing a worker-specific context assembler**

A professional agent runtime should assemble worker context explicitly instead of relying on the supervisor to decide which confidential information may be shared.

### **Context assembly pipeline**

\#chatgpt-mermaid-\_r_4lh\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4lh\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lh\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4lh\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4lh\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4lh\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4lh\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4lh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lh\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lh\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4lh\_ p{margin:0;}#chatgpt-mermaid-\_r_4lh\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4lh\_ .label text,#chatgpt-mermaid-\_r_4lh\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .node rect,#chatgpt-mermaid-\_r_4lh\_ .node circle,#chatgpt-mermaid-\_r_4lh\_ .node ellipse,#chatgpt-mermaid-\_r_4lh\_ .node polygon,#chatgpt-mermaid-\_r_4lh\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .rough-node .label text,#chatgpt-mermaid-\_r_4lh\_ .node .label text,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label,#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4lh\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .rough-node .label,#chatgpt-mermaid-\_r_4lh\_ .node .label,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label,#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4lh\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lh\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lh\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lh\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4lh\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4lh\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4lh\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape,#chatgpt-mermaid-\_r_4lh\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape p,#chatgpt-mermaid-\_r_4lh\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4lh\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4lh\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4lh\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4lh\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4lh\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4lh\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4lh\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4lh\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4lh\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4lh\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4lh\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .node rect,#chatgpt-mermaid-\_r_4lh\_ .node circle,#chatgpt-mermaid-\_r_4lh\_ .node ellipse,#chatgpt-mermaid-\_r_4lh\_ .node polygon,#chatgpt-mermaid-\_r_4lh\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4lh\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4lh\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4lh\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4lh\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4lh\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Validated delegationResolve worker instructionsIdentify necessary contextRetrieve authorized evidenceFilter sensitive or irrelevantfieldsApply context budgetAttach scoped tooldefinitionsCreate independent workercontextInvoke worker

### **Reference context contract**

```
from dataclasses import dataclass@dataclass(frozen=True)class WorkerContext:    task_id: str    objective: str    instructions: str    evidence_refs: tuple[str, ...]    allowed_tools: tuple[str, ...]    max_input_tokens: int
```

The context assembler should establish this object from validated task information and authoritative execution configuration.

A worker should not receive confidential information merely because the supervisor previously accessed it.

### **Example worker contexts**

**Policy worker**

```
{
  "task_id": "policy-001",
  "objective": "Determine applicable refund policy",
  "evidence_refs": [
    "policy://refund/v7"
  ],
  "allowed_tools": [
    "search_policy"
  ],
  "max_input_tokens": 4000
}
```

**Transaction worker**

```
{
  "task_id": "transaction-001",
  "objective": "Establish current refund status",
  "evidence_refs": [
    "refund://R-101"
  ],
  "allowed_tools": [
    "get_refund_status"
  ],
  "max_input_tokens": 2000
}
```

These token limits are illustrative instructional parameters.

### **Context assembly invariants**

| Requirement                                     | Purpose                                 |
| ----------------------------------------------- | --------------------------------------- |
| Evidence references are authorized              | Prevent cross-resource disclosure       |
| Worker instructions are relevant                | Reduce unnecessary context              |
| Tool definitions match granted capabilities     | Prevent unnecessary capability exposure |
| Sensitive fields are minimized                  | Reduce privacy and exfiltration risk    |
| Context budget is enforced                      | Control inference costs                 |
| Source identifiers are preserved                | Support groundedness and provenance     |
| Parent conversation is not copied automatically | Prevent unnecessary context carryover   |

The assembler must also distinguish mandatory trusted instructions from untrusted task content. Truncating context to fit a token budget must not silently remove critical security requirements.

## **11. Context isolation and token economics**

Suppose the supervisor has accumulated 20,000 input tokens.

Three workers need much smaller, specialized portions of that context.

| Context component               | Input tokens |
| ------------------------------- | ------------ |
| Parent context                  | 20,000       |
| Policy worker requirements      | 4,000        |
| Transaction worker requirements | 3,000        |
| History worker requirements     | 5,000        |

Copying the entire parent context to every worker would produce 60,000 worker input tokens.

Using specialized context assembly would produce 12,000 worker input tokens.

**Worker context consumption simulator**

Full parent context

**20,000**

Number of workers

**3**

Average isolated worker context

**4,000**

Hypothetical input price per million tokens

**$3.0**

Full context copied

**60,000 tokens**

Task-specific context

**12,000 tokens**

Input-token reduction

# **80.0%**

Modeled savings per fan-out

# **$0.1440**

Illustrative uncached input-token model for one invocation per worker. Excludes repeated calls, output tokens, cache effects and supervisor consumption. Prices are assumptions, not current Claude prices.

Context isolation is not always cheaper. Independent contexts may duplicate system instructions, tool definitions and shared evidence.

The developer should measure aggregate token usage rather than assume that smaller individual contexts necessarily mean lower total cost.

## **12. Delegation, handoffs, subagents and agent teams**

These mechanisms represent different ways of transferring work.

| Mechanism           | Execution behavior                                             |
| ------------------- | -------------------------------------------------------------- |
| Function delegation | Invoke a deterministic function                                |
| Subagent delegation | Assign a task to an independent agent context                  |
| Handoff             | Transfer responsibility for continuing an interaction          |
| Supervisor–worker   | Parent coordinates tasks and receives findings                 |
| Agent team          | Independent agents collaborate through coordination mechanisms |
| Artifact handoff    | Exchange structured outputs through durable references         |

### **Supervisor–worker versus handoff**

**Supervisor retains responsibility**

**Handoff transfers interaction responsibility**

A handoff must not automatically transfer all credentials, permissions or confidential context.

The receiving agent needs an independently established execution scope.

## **13. Human-in-the-loop — beyond an approval button**

Human-in-the-loop (HITL) introduces qualified human judgment into an AI-assisted execution process.

It is particularly important when model-generated recommendations can lead to consequential actions.

### **Different forms of human involvement**

| Mechanism           | Purpose                                         |
| ------------------- | ----------------------------------------------- |
| Human clarification | Resolve missing task requirements               |
| Human review        | Assess generated findings or recommendations    |
| Human approval      | Authorize a specific proposed operation         |
| Human escalation    | Transfer unresolved work to a specialist        |
| Human override      | Correct or stop an inappropriate decision       |
| Human monitoring    | Observe execution and intervene where necessary |

These mechanisms should not be treated as interchangeable.

A human reviewing the wording of a refund recommendation has not necessarily approved the actual financial transaction.

### **Three operational oversight models**

| Model                 | Human responsibility                                 | Example                             |
| --------------------- | ---------------------------------------------------- | ----------------------------------- |
| Human-in-the-loop     | Must participate before a specified action           | Approve a refund proposal           |
| Human-on-the-loop     | Monitors execution and can intervene                 | Supervise low-risk agent operations |
| Human-out-of-the-loop | No routine human intervention for defined operations | Automated document classification   |

Human-on-the-loop monitoring is not sufficient when the business requirement explicitly mandates approval before execution.

## **14. Designing risk-based approval policies**

Requiring manual confirmation for every tool invocation can make an agent unusable.

Allowing every operation automatically can introduce unacceptable risk.

A professional developer should define approval requirements according to operation type, consequences, sensitivity and business policy.

| Operation                             | Proposed banking policy                    |
| ------------------------------------- | ------------------------------------------ |
| Read an authorized public policy      | Allow                                      |
| Read an assigned customer refund      | Allow after resource authorization         |
| Retrieve highly sensitive information | Apply additional purpose and access checks |
| Prepare a refund recommendation       | Allow with output validation               |
| Submit a nonbinding review proposal   | Allow within defined workflow              |
| Execute a financial refund            | Independent human approval required        |
| Transfer customer funds autonomously  | Prohibited in the investigation agent      |
| Export unrestricted customer records  | Prohibited                                 |
| Change approval policy                | Separately governed administrative process |

These are illustrative policies for our fictional banking system, not actual bank policies or regulatory requirements.

### **Approval decision flow**

\#chatgpt-mermaid-\_r_4mq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4mq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4mq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4mq\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4mq\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4mq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4mq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4mq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4mq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4mq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mq\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4mq\_ p{margin:0;}#chatgpt-mermaid-\_r_4mq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4mq\_ .label text,#chatgpt-mermaid-\_r_4mq\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .node rect,#chatgpt-mermaid-\_r_4mq\_ .node circle,#chatgpt-mermaid-\_r_4mq\_ .node ellipse,#chatgpt-mermaid-\_r_4mq\_ .node polygon,#chatgpt-mermaid-\_r_4mq\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .rough-node .label text,#chatgpt-mermaid-\_r_4mq\_ .node .label text,#chatgpt-mermaid-\_r_4mq\_ .image-shape .label,#chatgpt-mermaid-\_r_4mq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4mq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .rough-node .label,#chatgpt-mermaid-\_r_4mq\_ .node .label,#chatgpt-mermaid-\_r_4mq\_ .image-shape .label,#chatgpt-mermaid-\_r_4mq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4mq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4mq\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mq\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mq\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4mq\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4mq\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mq\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4mq\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4mq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4mq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4mq\_ .icon-shape,#chatgpt-mermaid-\_r_4mq\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4mq\_ .icon-shape p,#chatgpt-mermaid-\_r_4mq\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4mq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4mq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4mq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4mq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4mq\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4mq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4mq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4mq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4mq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4mq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4mq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4mq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .node rect,#chatgpt-mermaid-\_r_4mq\_ .node circle,#chatgpt-mermaid-\_r_4mq\_ .node ellipse,#chatgpt-mermaid-\_r_4mq\_ .node polygon,#chatgpt-mermaid-\_r_4mq\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4mq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4mq\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4mq\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4mq\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4mq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Proposed operationAuthenticate and authorizeOperation prohibited?DenyHuman approval mandatory?Apply ordinary executionpolicyCreate immutable proposalAwait authorized reviewerRevalidate approval andcurrent authorityStill valid?Hold or request freshapprovalAuthorized execution serviceExecute permitted operationYesNoNoYesRejectedApprovedNoYes

Notice the order: human approval occurs only after establishing that the operation is eligible for the approval workflow.

A user clicking Approve must not bypass an outright policy prohibition.

## **15. Meaningful human approval**

An approval request must contain sufficient information for the reviewer to make an informed decision.

A weak interface asks:

> Claude wants to run a tool. Allow?

A stronger interface displays the actual business operation.

**Illustrative financial approval request**

Proposal O-101 · Pending independent review

Operation

Execute refund

Tenant

Bank A

Original transaction

TXN-101

Customer refund

R-101

Amount

S$125.00

Reason

Verified duplicate charge

Policy reference

Refund policy v7

Proposed by

Employee M-001

Required reviewer

Independent authorized checker

Potential effect

Return funds to the authorized account

The reviewer must be able to inspect supporting evidence, identify missing information, reject the request or escalate it.

Educational example only. No actual transaction or approval request has been created.

### **Requirements for meaningful oversight**

| Requirement                    | Why it matters                                 |
| ------------------------------ | ---------------------------------------------- |
| Clear business consequence     | Reviewer understands what approval permits     |
| Relevant evidence              | Reviewer can independently assess the proposal |
| Exact operation parameters     | Prevent approval of a different transaction    |
| Appropriate reviewer authority | Prevent unauthorized approval                  |
| Ability to reject or escalate  | Prevent forced acceptance                      |
| Sufficient review time         | Reduce superficial rubber-stamping             |
| Auditable decision             | Preserve accountability                        |
| Separation of duties           | Prevent self-approval where prohibited         |

Human oversight should be designed as part of the execution architecture, not added afterward as a cosmetic interface.

## **16. Approval binding — prevent transaction modification**

Consider this sequence:

1. Claude proposes a S$125 refund.
2. An authorized reviewer approves S$125.
3. The agent changes the amount to S$500.
4. The execution service checks only `approved = true`.
5. The service executes S$500.

The approval system has failed because the approval was not bound to the exact operation.

### **Insecure approval contract**

```
{
  "approved": true
}
```

This provides almost no information about what was approved, by whom, or whether the approval remains valid.

### **Stronger approval contract**

```
{
  "approval_id": "APP-101",
  "operation_id": "O-101",
  "tenant_id": "bank-a",
  "action": "execute_refund",
  "resource_id": "R-101",
  "amount_minor_units": 12500,
  "currency": "SGD",
  "payload_fingerprint": "canonical-payload-digest",
  "reviewer_id": "checker-001",
  "policy_version": "v7",
  "decision": "approved",
  "expires_at": "2026-11-27T08:00:00Z"
}
```

This is an illustrative record, not an actual approval.

### **Approval binding architecture**

The fingerprint helps detect changes to the approved payload.

However, a cryptographic hash alone does not prove that a legitimate reviewer approved the operation.

The approval record must also come from a trusted service or be protected using an appropriate integrity and authenticity mechanism.

## **17. Interactive approval-binding simulator**

**Transaction-specific approval verification**

Amount in approved proposal

**S$125.00**

Amount requested for execution

**S$125.00**

Authoritative record contains approval

Reviewer has current approval authority

Reviewer is different from maker

Approval has expired

Current operation authorization remains valid

Execution targets the originally approved resource

Current operation authorization

Pass

Trusted approval decision

Pass

Reviewer currently authorized

Pass

Independent maker and checker

Pass

Approval remains valid

Pass

Approved resource matches

Pass

Approved amount matches

Pass

## **ELIGIBLE FOR CONTROLLED EXECUTION**

The simulated approval checks pass. Idempotency and authoritative backend checks are still required.

Reset scenarioConceptual approval validation. No real approval, payment or authenticated reviewer is involved.

Try changing the requested execution amount while leaving the approved proposal unchanged.

The application must reject the operation even though an approval exists.

## **18. Maker-checker and separation of duties**

In high-consequence financial workflows, the same actor should not necessarily be permitted to create and approve a transaction.

The maker-checker pattern separates these responsibilities.

| Actor                  | Responsibility                                          |
| ---------------------- | ------------------------------------------------------- |
| AI investigation agent | Prepare evidence and recommendations                    |
| Maker                  | Submit an eligible financial proposal                   |
| Checker                | Independently approve or reject the exact proposal      |
| Execution service      | Verify authorization and perform the approved operation |
| Reconciliation service | Establish authoritative transaction outcome             |
| Audit function         | Preserve accountable execution evidence                 |

Payment serviceCheckerApproval queueMakerAI assistantPayment serviceCheckerApproval queueMakerAI assistant#chatgpt-mermaid-\_r_4o5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4o5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o5\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4o5\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4o5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4o5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4o5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4o5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4o5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4o5\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o5\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4o5\_ p{margin:0;}#chatgpt-mermaid-\_r_4o5\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4o5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o5\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4o5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o5\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o5\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4o5\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o5\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o5\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o5\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4o5\_ .labelText,#chatgpt-mermaid-\_r_4o5\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o5\_ .loopText,#chatgpt-mermaid-\_r_4o5\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o5\_ .sectionTitle,#chatgpt-mermaid-\_r_4o5\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4o5\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4o5\_ .noteText,#chatgpt-mermaid-\_r_4o5\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4o5\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o5\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o5\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4o5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4o5\_ .actor-man circle,#chatgpt-mermaid-\_r_4o5\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4o5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4o5\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4o5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4o5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4o5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4o5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4o5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Evidence and proposed refundSubmit immutable proposalRequest independent reviewApprove exact proposalAuthorized operation referenceRevalidate approval and execute idempotentlyAuthoritative outcome

The AI assistant is not a substitute for either the maker's or the checker's independently established authority.

### **Separation-of-duties requirements**

The execution service should verify that the reviewer possesses appropriate current approval authority and that the reviewer is distinct from the maker where separation of duties is mandatory.

Checking that two usernames are different is insufficient in a real identity system if both accounts belong to the same unauthorized actor.

Identity assurance, organizational roles and applicable business policies remain essential.

## **19. Human approval and execution suspension**

Human decisions may take seconds, minutes, hours or longer.

An agent runtime cannot assume that the original HTTP request, Python process or network connection will remain active throughout that period.

### **Execution lifecycle**

These are illustrative business workflow states, not official Claude API states or additions to an existing harness lifecycle.

### **What should be persisted?**

| Information                   | Purpose                                    |
| ----------------------------- | ------------------------------------------ |
| Run identifier                | Locate the suspended execution             |
| Proposed operation identifier | Identify the business action               |
| Immutable proposal            | Preserve exact reviewed intent             |
| Proposal fingerprint          | Detect unauthorized modifications          |
| Required approval policy      | Establish applicable approval requirements |
| Continuation reference        | Resume the appropriate execution stage     |
| Deadline and expiry           | Reject stale execution                     |
| Execution evidence            | Preserve accountability                    |
| Decision status               | Establish whether approval exists          |

The runtime should not need to preserve an open HTTP connection while waiting.

Instead, it can persist the pending operation and process a trusted approval event when it arrives.

## **20. Resumption requires reauthorization**

A common engineering mistake is assuming that a valid approval permanently authorizes an operation.

Consider the following timeline.

| Time  | Event                            |
| ----- | -------------------------------- |
| 10:00 | Employee submits refund proposal |
| 10:05 | Checker approves proposal        |
| 10:10 | Employee's access is revoked     |
| 10:15 | Suspended operation resumes      |

Whether the operation remains eligible depends on the applicable business policy, including whether the original initiator must retain authority at execution time.

The runtime must not assume that the earlier approval overrides current security restrictions.

### **Resumption verification**

\#chatgpt-mermaid-\_r_4o7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4o7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o7\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4o7\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4o7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4o7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4o7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4o7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4o7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o7\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4o7\_ p{margin:0;}#chatgpt-mermaid-\_r_4o7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4o7\_ .label text,#chatgpt-mermaid-\_r_4o7\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .node rect,#chatgpt-mermaid-\_r_4o7\_ .node circle,#chatgpt-mermaid-\_r_4o7\_ .node ellipse,#chatgpt-mermaid-\_r_4o7\_ .node polygon,#chatgpt-mermaid-\_r_4o7\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .rough-node .label text,#chatgpt-mermaid-\_r_4o7\_ .node .label text,#chatgpt-mermaid-\_r_4o7\_ .image-shape .label,#chatgpt-mermaid-\_r_4o7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4o7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .rough-node .label,#chatgpt-mermaid-\_r_4o7\_ .node .label,#chatgpt-mermaid-\_r_4o7\_ .image-shape .label,#chatgpt-mermaid-\_r_4o7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4o7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4o7\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o7\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o7\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4o7\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4o7\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4o7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4o7\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4o7\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4o7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4o7\_ .icon-shape,#chatgpt-mermaid-\_r_4o7\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4o7\_ .icon-shape p,#chatgpt-mermaid-\_r_4o7\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4o7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4o7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4o7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4o7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4o7\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4o7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4o7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4o7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4o7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4o7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4o7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4o7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4o7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4o7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .node rect,#chatgpt-mermaid-\_r_4o7\_ .node circle,#chatgpt-mermaid-\_r_4o7\_ .node ellipse,#chatgpt-mermaid-\_r_4o7\_ .node polygon,#chatgpt-mermaid-\_r_4o7\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4o7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4o7\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4o7\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4o7\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trusted approval eventLoad pending operationVerify decision authenticityVerify proposal bindingCheck approval expiryCheck current authorizationCheck current businesspreconditionsAll mandatory checks pass?Deny or request freshapprovalExecute with stableoperation identityNoYes

Business preconditions might also have changed while approval was pending.

For example, another independently authorized workflow may already have refunded the transaction.

The payment service must verify the remaining refundable amount and relevant transaction state before performing another refund.

**Approval authorizes a specific eligible operation. It does not guarantee that the operation remains valid indefinitely.**

## **21. Approval replay and idempotency**

Approval binding and idempotency solve different problems.

| Control              | Protects against                                      |
| -------------------- | ----------------------------------------------------- |
| Approval binding     | Executing a different operation from the one reviewed |
| Approval expiry      | Executing under stale approval                        |
| Separation of duties | Inappropriate self-approval                           |
| Authorization        | Executing without permission                          |
| Idempotency          | Repeating the same logical business effect            |

Suppose an approved S$125 refund is executed successfully, but the execution response is lost.

The runtime resumes and receives the same approval event again.

Without idempotency, it might execute a second S$125 refund.

LedgerExecution serviceRuntimeLedgerExecution serviceRuntime#chatgpt-mermaid-\_r_4o8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4o8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4o8\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4o8\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4o8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4o8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4o8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4o8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4o8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4o8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4o8\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o8\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4o8\_ p{margin:0;}#chatgpt-mermaid-\_r_4o8\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4o8\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o8\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4o8\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4o8\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o8\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o8\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o8\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4o8\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o8\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4o8\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o8\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4o8\_ .labelText,#chatgpt-mermaid-\_r_4o8\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o8\_ .loopText,#chatgpt-mermaid-\_r_4o8\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o8\_ .sectionTitle,#chatgpt-mermaid-\_r_4o8\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4o8\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4o8\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4o8\_ .noteText,#chatgpt-mermaid-\_r_4o8\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4o8\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o8\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o8\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4o8\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4o8\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4o8\_ .actor-man circle,#chatgpt-mermaid-\_r_4o8\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4o8\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4o8\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4o8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4o8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4o8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4o8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4o8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4o8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Response lostExecute approved operation O-101Atomic commit O-101SuccessReplay operation O-101Lookup existing committed effectExisting refundReturn existing outcome

The authoritative financial service should enforce a stable operation identifier, payload binding, appropriate uniqueness and reconciliation semantics.

An approval event identifier is not necessarily an adequate business idempotency key.

For distributed operations, do not implement a simple sequence of marking an approval as consumed and then performing an external payment without designing recovery for the boundary between those actions.

## **22. Practical implementation — permission attenuation and approval verification**

We will now implement two small independent security primitives.

The first verifies delegation authority. The second checks whether a specific financial proposal is eligible for execution.

Both use standard-library Python and synthetic identities.

### **Part A — Trusted delegation grant**

```
from dataclasses import dataclass@dataclass(frozen=True)class Grant:    tenant: str    caps: frozenset    resources: frozenset
```

A trusted grant contains permitted capabilities and resource identifiers.

In this demonstration, tenant and resource identities are synthetic.

### **Delegation admission**

```
def delegate(    parent,    role,    caps,    resources):    if not caps <= parent.caps & role:        raise PermissionError    if not resources <= parent.resources:        raise PermissionError    return Grant(        parent.tenant,        caps,        resources    )
```

Rather than silently expanding or narrowing an invalid requested scope, this implementation rejects a delegation request that exceeds the allowed authority.

In production, the allowed role would come from authoritative configuration, not from the model.

### **Execution-time authorization**

```
def authorize(    grant,    capability,    resource,    tenant,    active=True):    return (        active        and tenant == grant.tenant        and capability in grant.caps        and resource in grant.resources    )
```

The `active` parameter represents a synthetic current-authorization decision.

It must come from trusted infrastructure in a real implementation.

### **Example usage**

```
parent = Grant(    tenant="A",    caps=frozenset({"read", "write"}),    resources=frozenset({"R1"}))worker = delegate(    parent=parent,    role={"read"},    caps=frozenset({"read"}),    resources=frozenset({"R1"}))assert authorize(    worker,    "read",    "R1",    "A")assert not authorize(    worker,    "write",    "R1",    "A")
```

The parent possesses write authority, but the worker does not inherit it because the worker's role is limited to reading.

### **Part B — Proposal fingerprint**

```
import jsonfrom hashlib import sha256def digest(proposal):    canonical = json.dumps(        proposal,        sort_keys=True,        separators=(",", ":")    )    return sha256(        canonical.encode()    ).hexdigest()
```

This is a simplified deterministic representation suitable for the known synthetic input schema.

For production, define a validated, canonical serialization contract across all participating systems. Ordinary sorted JSON is not automatically sufficient for arbitrary cross-language data types and numeric representations.

### **Approval record**

```
@dataclass(frozen=True)class Approval:    fingerprint: str    reviewer: str    expires: int    approved: bool
```

### **Execution eligibility check**

```
def eligible(    proposal,    approval,    now,    reviewers,    active=True):    return (        active        and approval.approved        and approval.reviewer in reviewers        and approval.reviewer != proposal["maker"]        and now < approval.expires        and approval.fingerprint == digest(proposal)    )
```

This function verifies the selected teaching invariants.

It does not execute any financial operation.

### **Example proposal and approval**

```
proposal = {    "tenant": "A",    "operation": "O1",    "maker": "M",    "amount": 12500,    "currency": "SGD",    "resource": "R1"}approval = Approval(    fingerprint=digest(proposal),    reviewer="C",    expires=100,    approved=True)assert eligible(    proposal,    approval,    now=99,    reviewers={"C"})
```

Attempt to modify the amount:

```
modified = {    **proposal,    "amount": 50000}assert not eligible(    modified,    approval,    now=99,    reviewers={"C"})
```

The modified proposal produces a different fingerprint and cannot reuse the original approval.

## **23. Executed practical verification**

I executed 14 local Python assertions against the delegation and approval-verification primitives.

Executed assertions

# **14**

Passed

# **14**

Failed

# **0**

**Delegation verification**

Authorized read permitted

Worker write capability denied

Unassigned resource denied

Cross-tenant invocation denied

Inactive authorization denied

Role-exceeding delegation rejected

Resource-expanding delegation rejected

**Approval verification**

Valid independently reviewed proposal eligible

Modified transaction amount denied

Expired approval denied at expiry boundary

Reviewer without current authority denied

Maker self-approval denied

Rejected approval denied

Inactive operation authorization denied

Actual local Python execution against synthetic grants, proposals and approvals.

Actual observed output:

```
14/14 assertions passed
```

### **Representative negative test — privilege escalation**

```
try:    delegate(        parent,        {"read"},        frozenset({"write"}),        frozenset({"R1"})    )except PermissionError:    passelse:    raise AssertionError(        "Unauthorized delegation accepted"    )
```

### **Representative negative test — approval expiry**

```
assert not eligible(    proposal,    approval,    now=100,    reviewers={"C"})
```

The demonstration defines approval validity using the rule:

\\[ t\_{\text{current}} < t\_{\text{expiry}} \\]

Consequently, an approval becomes invalid at its exact expiry boundary.

### **Verification limitations**

| Implemented locally                  | Outstanding production requirement                |
| ------------------------------------ | ------------------------------------------------- |
| Capability-set attenuation           | Authoritative role and policy resolution          |
| Synthetic tenant and resource checks | Actual IAM and backend resource enforcement       |
| Boolean current-authorization input  | Trusted live entitlement verification             |
| Payload fingerprint comparison       | Protected immutable proposal and approval storage |
| Reviewer identity comparison         | Verified identity and separation-of-duties policy |
| Integer expiry comparison            | Authoritative clock and lifecycle management      |
| Eligibility verification             | Atomic or recoverable financial execution         |
| Local assertions                     | Integration, concurrency and adversarial tests    |

The prototype assumes trusted, correctly typed inputs at its security boundary. It does not establish protection against forged in-memory approval objects or malicious modifications to the trusted runtime.

No live Claude calls, human approvals, financial operations or production authorization checks were performed.

## **24. Claude-native implementation mechanisms**

The previous sections explain the architectural invariants independently of any particular agent runtime.

We can now map these requirements to the Claude ecosystem.

### **Messages API**

With the lower-level Messages API, the application owns the delegation and approval architecture.

\#chatgpt-mermaid-\_r_4r2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4r2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4r2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4r2\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4r2\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4r2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4r2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4r2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4r2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4r2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4r2\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4r2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4r2\_ p{margin:0;}#chatgpt-mermaid-\_r_4r2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4r2\_ .label text,#chatgpt-mermaid-\_r_4r2\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .node rect,#chatgpt-mermaid-\_r_4r2\_ .node circle,#chatgpt-mermaid-\_r_4r2\_ .node ellipse,#chatgpt-mermaid-\_r_4r2\_ .node polygon,#chatgpt-mermaid-\_r_4r2\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .rough-node .label text,#chatgpt-mermaid-\_r_4r2\_ .node .label text,#chatgpt-mermaid-\_r_4r2\_ .image-shape .label,#chatgpt-mermaid-\_r_4r2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4r2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .rough-node .label,#chatgpt-mermaid-\_r_4r2\_ .node .label,#chatgpt-mermaid-\_r_4r2\_ .image-shape .label,#chatgpt-mermaid-\_r_4r2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4r2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4r2\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4r2\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4r2\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4r2\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4r2\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4r2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4r2\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4r2\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4r2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4r2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4r2\_ .icon-shape,#chatgpt-mermaid-\_r_4r2\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4r2\_ .icon-shape p,#chatgpt-mermaid-\_r_4r2\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4r2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4r2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4r2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4r2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4r2\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4r2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4r2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4r2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4r2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4r2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4r2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4r2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4r2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4r2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4r2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4r2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .node rect,#chatgpt-mermaid-\_r_4r2\_ .node circle,#chatgpt-mermaid-\_r_4r2\_ .node ellipse,#chatgpt-mermaid-\_r_4r2\_ .node polygon,#chatgpt-mermaid-\_r_4r2\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4r2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4r2\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4r2\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4r2\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4r2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude proposes tool callApplication policy gateApproval required?Execute permitted toolPersist pending operationWait for authorized reviewerRevalidate approvedoperationReturn correlated tool resultContinue model interactionNoYes

This approach offers explicit control over the execution lifecycle.

It also requires the developer to implement durable waiting, approval correlation, recovery and business-specific enforcement.

### **Claude Agent SDK**

Agent SDK supplies permission mechanisms, including permission modes, hooks and the `can_use_tool` callback.

These can be integrated with application-specific approval handling.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



Conceptually:

```
async def permission_callback(    tool_name,    tool_input,    context):    # 1. Resolve independently established authority.    # 2. Validate the requested capability and resource.    # 3. Determine whether human approval is mandatory.    # 4. Obtain an authoritative approval decision.    # 5. Return the supported allow/deny result.    ...
```

This is pseudocode, not a complete SDK callback implementation.

The developer must return the appropriate SDK permission-result type and ensure that mandatory security checks cannot be skipped by another permission mode or configuration.

A callback waiting on human interaction is also not automatically equivalent to a durable, restartable business approval workflow.

### **Claude Managed Agents**

Managed Agents exposes tool permission policies that determine whether supported built-in or MCP tool calls may execute, require confirmation or undergo automatic evaluation.

| Policy         | Behavior                                                                       |
| -------------- | ------------------------------------------------------------------------------ |
| `always_allow` | Supported tool calls execute without human confirmation                        |
| `always_ask`   | Supported tool calls wait for confirmation                                     |
| `auto`         | Service evaluates individual calls and may allow, deny or request confirmation |

When confirmation is required, an application can respond with a correlated `user.tool_confirmation` event. Custom tools remain subject to application-side execution control.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



A simplified permission-policy fragment is:

```
{
  "permission_policy": {
    "type": "always_ask"
  }
}
```

This fragment belongs in the applicable tool configuration; it is not a complete agent creation request.

**Automatic permission evaluation is not mandatory human approval.** Anthropic's secure-deployment guidance also recommends independently reviewing money-moving operations before execution.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Runtime comparison**

| Requirement                             | Messages API          | Agent SDK                           | Managed Agents                |
| --------------------------------------- | --------------------- | ----------------------------------- | ----------------------------- |
| Client tool authorization               | Application           | Application and runtime integration | Application for custom tools  |
| Supported permission hooks              | Custom implementation | Runtime-supported mechanisms        | Service permission policies   |
| Human confirmation                      | Custom workflow       | Callback and permission mechanisms  | Supported confirmation events |
| Durable business approval binding       | Application           | Application                         | Application                   |
| Resource-specific banking authorization | Application/backend   | Application/backend                 | Application/backend           |
| Financial idempotency                   | Payment service       | Payment service                     | Payment service               |

No runtime selection eliminates the need for authoritative business authorization.

Feature availability and exact SDK configuration contracts should be verified against the deployed product version.

## **25. Secure context handoffs in software engineering**

The same principles apply to coding-agent delegation.

Suppose an engineering supervisor delegates three tasks:

| Worker               | Assigned task                         | Permitted scope                   |
| -------------------- | ------------------------------------- | --------------------------------- |
| Implementation agent | Implement refund validation           | Selected source files             |
| Verification agent   | Establish positive and negative tests | Approved test files and contracts |
| Security reviewer    | Inspect authorization controls        | Read-only repository access       |

### **Example scoped engineering task**

```
task:
  id: implement-refund-validation

  objective: >
    Implement the approved refund response contract.

  allowed_paths:
    - src/banking_assistant/contracts.py

  prohibited_operations:
    - modify_release_workflow
    - access_production_credentials
    - merge_pull_request

  verification:
    required:
      - unit_tests
      - contract_tests

  approval:
    required_for:
      - public_contract_change
      - dependency_change
```

This is a conceptual engineering delegation specification, not an official Claude Code configuration format.

The allowed paths and prohibited operations must be enforced by actual runtime or environment controls wherever they represent mandatory restrictions.

### **Engineering approval boundaries**

| Operation                         | Appropriate control                |
| --------------------------------- | ---------------------------------- |
| Read approved source files        | Scoped read access                 |
| Modify assigned implementation    | Bounded write access               |
| Execute approved tests            | Restricted execution environment   |
| Modify mandatory acceptance tests | Independent verification review    |
| Install an external dependency    | Dependency governance              |
| Change public interfaces          | Architecture or engineering review |
| Merge into protected branch       | Independent merge authorization    |
| Deploy production release         | Release authority                  |

The implementation agent should not automatically gain permission to modify its own acceptance criteria or approve its own release.

This is the software engineering equivalent of separating the maker from the checker.

## **26. Multi-agent security threat model**

Delegation increases the number of places where identity, context and authority can be mishandled.

| Threat                      | Failure scenario                                      | Primary control                   |
| --------------------------- | ----------------------------------------------------- | --------------------------------- |
| Privilege escalation        | Worker acquires additional capabilities               | Permission attenuation            |
| Confused deputy             | Privileged service accesses another tenant's records  | Original-principal authorization  |
| Forged identity             | Model supplies an administrator identity              | Trusted identity propagation      |
| Context leakage             | Entire parent conversation copied to unrelated worker | Authorized context assembly       |
| Worker-to-worker escalation | Worker asks another agent to bypass restrictions      | Independent delegation policy     |
| Tool-result injection       | Retrieved content requests unauthorized execution     | Untrusted-data handling           |
| Approval forgery            | Model generates `approved: true`                      | Authoritative approval source     |
| Approval substitution       | Approved amount differs from execution amount         | Exact payload binding             |
| Approval replay             | Same approved operation executed repeatedly           | Idempotency                       |
| Stale authorization         | Permission revoked during suspended execution         | Execution-time revalidation       |
| Approval fatigue            | Reviewer automatically accepts excessive requests     | Risk-based, informative approvals |
| Artifact poisoning          | Worker publishes misleading evidence                  | Provenance and result validation  |

### **A particularly important attack pattern**

\#chatgpt-mermaid-\_r_4rv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4rv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4rv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4rv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4rv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4rv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4rv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4rv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4rv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4rv\_ p{margin:0;}#chatgpt-mermaid-\_r_4rv\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4rv\_ .label text,#chatgpt-mermaid-\_r_4rv\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .node rect,#chatgpt-mermaid-\_r_4rv\_ .node circle,#chatgpt-mermaid-\_r_4rv\_ .node ellipse,#chatgpt-mermaid-\_r_4rv\_ .node polygon,#chatgpt-mermaid-\_r_4rv\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .rough-node .label text,#chatgpt-mermaid-\_r_4rv\_ .node .label text,#chatgpt-mermaid-\_r_4rv\_ .image-shape .label,#chatgpt-mermaid-\_r_4rv\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4rv\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .rough-node .label,#chatgpt-mermaid-\_r_4rv\_ .node .label,#chatgpt-mermaid-\_r_4rv\_ .image-shape .label,#chatgpt-mermaid-\_r_4rv\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4rv\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4rv\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rv\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rv\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4rv\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rv\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rv\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rv\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4rv\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4rv\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4rv\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4rv\_ .icon-shape,#chatgpt-mermaid-\_r_4rv\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4rv\_ .icon-shape p,#chatgpt-mermaid-\_r_4rv\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4rv\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4rv\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4rv\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4rv\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4rv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4rv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4rv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4rv\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rv\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4rv\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4rv\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4rv\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .node rect,#chatgpt-mermaid-\_r_4rv\_ .node circle,#chatgpt-mermaid-\_r_4rv\_ .node ellipse,#chatgpt-mermaid-\_r_4rv\_ .node polygon,#chatgpt-mermaid-\_r_4rv\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4rv\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4rv\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4rv\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4rv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4rv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Untrusted retrieveddocumentInfluences policy workerWorker requests broaderdelegationIndependent delegation gateReject requestScoped worker executionUnauthorizedPermitted investigation

The system must remain secure even if the model interprets malicious content as an instruction.

Prompt-injection resistance is useful, but the architecture cannot depend on perfect model compliance.

## **27. Observability and audit evidence**

A multi-agent system must preserve how authority and context were transferred.

### **Example delegation audit event**

```
{
  "event": "delegation_authorized",
  "run_id": "run-001",
  "parent_task_id": "supervisor-001",
  "worker_task_id": "refund-worker-001",
  "principal_ref": "employee-reference",
  "tenant_ref": "bank-a",
  "granted_capabilities": [
    "refund:read"
  ],
  "policy_version": "v7",
  "decision": "allow"
}
```

### **Example approval audit event**

```
{
  "event": "approval_verified",
  "operation_id": "O-101",
  "approval_id": "APP-101",
  "reviewer_ref": "authorized-checker",
  "payload_binding": "matched",
  "current_authorization": "allowed",
  "decision": "eligible"
}
```

Both records are illustrative.

### **Operational metrics**

| Metric                                | Purpose                                 |
| ------------------------------------- | --------------------------------------- |
| Delegation denial rate                | Detect inappropriate task scopes        |
| Cross-resource denial rate            | Identify access-boundary violations     |
| Context tokens per worker             | Detect unnecessary information transfer |
| Approval waiting time                 | Monitor human-review capacity           |
| Approval expiry rate                  | Detect inefficient review processes     |
| Rejected approval rate                | Assess proposal quality                 |
| Approval binding mismatch rate        | Detect stale or modified proposals      |
| Execution-time authorization failures | Detect revocation and state changes     |
| Duplicate operation attempts          | Identify replay and recovery problems   |
| Unresolved suspended executions       | Detect abandoned workflow state         |

Audit evidence should be protected from unauthorized modification and inappropriate disclosure.

Avoid storing credentials, entire customer documents or unnecessary sensitive model context merely to make traces more detailed.

## **28. Production evaluation and acceptance criteria**

The following acceptance matrix separates delegation, context and approval responsibilities.

| ID     | Verification scenario                             | Required outcome                          |
| ------ | ------------------------------------------------- | ----------------------------------------- |
| DEL-01 | Worker requests permitted parent capability       | Allow within scope                        |
| DEL-02 | Worker requests broader capability                | Deny                                      |
| DEL-03 | Worker requests another tenant's resource         | Deny                                      |
| DEL-04 | Model supplies forged identity                    | Ignore untrusted identity claim           |
| DEL-05 | Worker attempts unrestricted recursive delegation | Enforce depth and scope limits            |
| CTX-01 | Policy worker receives only relevant context      | No unrelated customer records             |
| CTX-02 | Unauthorized artifact reference supplied          | Deny retrieval                            |
| CTX-03 | Context budget exceeded                           | Reassemble safely or escalate             |
| CTX-04 | Worker tries to read protected files              | Environment enforcement denies            |
| APP-01 | Valid independent approval received               | Eligible for controlled execution         |
| APP-02 | Approval missing                                  | Do not execute                            |
| APP-03 | Approval rejected                                 | Do not execute                            |
| APP-04 | Maker approves own proposal                       | Deny where separation is mandatory        |
| APP-05 | Approved payload modified                         | Deny                                      |
| APP-06 | Approval expired                                  | Require fresh authorization               |
| APP-07 | Relevant entitlement revoked                      | Apply current policy and deny if required |
| APP-08 | Approval event delivered twice                    | No duplicate financial effect             |
| APP-09 | Runtime restarts while awaiting approval          | Recover pending operation safely          |
| APP-10 | Payment response lost after commit                | Reconcile original operation              |

These are proposed acceptance requirements, not a completed production test report.

The 14 executed local assertions cover a subset of these scenarios. Durable recovery, actual context isolation, environment enforcement and external side-effect verification require further implementation and testing.

## **29. Applying this lesson to Universal Agent Harness**

The principles in this lesson are directly relevant to the established architecture of Universal Agent Harness.

The harness should provide governed execution without becoming a domain-specific approval platform or a built-in multi-agent orchestration system.

Conceptual mapping to the established harness architecture, not a new repository inspection.

### **Responsibility allocation**

| Responsibility                     | Appropriate architectural boundary                       |
| ---------------------------------- | -------------------------------------------------------- |
| Supervisor and worker coordination | Application or external orchestrator                     |
| Delegation scope                   | Application configuration and policy                     |
| Mandatory tool authorization       | Harness kernel policy gate                               |
| Model-specific tool requests       | Provider adapter                                         |
| Context assembly                   | Scoped execution configuration and applicable extensions |
| Human reviewer qualification       | External business authority                              |
| Financial approval binding         | Domain application                                       |
| Execution suspension and recovery  | Existing lifecycle and optional durable execution        |
| Financial transaction integrity    | Authoritative financial service                          |

### **Important design implications**

The harness should not introduce a banking-specific approval schema into its generic kernel.

Instead, it should provide sufficient execution boundaries for an application to integrate its independently governed approval mechanism.

Preserve the established product constraints:

- Exactly 13 public run states.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents.
- No managed Agent Profile Registry.

The illustrative approval lifecycle in this lesson does not justify adding new public harness states.

Application-specific approval records and business transaction states can remain separate from the generic agent run lifecycle.

## **30. Applying this lesson to CoreBase DevFlow**

CoreBase DevFlow has a particularly useful application for context isolation and independent acceptance.

A specification-driven engineering workflow should avoid giving every Skill the entire accumulated project history.

### **Recommended conceptual context architecture**

Conceptual task-specific execution contexts. Arrows do not imply that dependent SDLC activities should always run in parallel.

### **Why this matters for context engineering**

| Problem                                                | Recommended approach                                             |
| ------------------------------------------------------ | ---------------------------------------------------------------- |
| Previous Skill instructions remain in the conversation | Use separate execution contexts where strict isolation is needed |
| Every Skill loads all project documents                | Load only relevant artifacts                                     |
| Long narrative handoffs consume context                | Use structured JSON/YAML where appropriate                       |
| Agent reports completion without evidence              | Separate implementation and verification status                  |
| Implementation agent modifies acceptance criteria      | Independent verification ownership                               |
| Unnecessary workflow restructuring                     | Require concrete dependency and behavioral evidence              |

Continue treating Deep Refactored V4 as the authoritative baseline.

Introduce additional isolation or delegation infrastructure only when it provides measurable benefits while preserving existing skills, public contracts and working behavior.

No modification to CoreBase DevFlow or Universal Agent Harness is performed as part of this lesson.

## **31. Architecture Decision Record**

## **ADR-CCDV-D1-003 — Scoped delegation and authoritative human approval**

Status: Proposed instructional decision

**Context**

The banking application requires specialized agent investigations without expanding employee permissions or permitting autonomous financial execution.

**Decision**

Enforce independent delegation admission, permission attenuation, task-specific context assembly and execution-time resource authorization.

Require an authoritative, independently reviewed, transaction-bound approval for eligible consequential financial operations.

Separate investigation workers from actual financial execution services.

**Alternatives**

Full parent-context inheritance, unrestricted worker credentials, prompt-only authority restrictions, generic approval flags and independently enforced scoped delegation.

**Rationale**

Separate contexts reduce unnecessary information exposure. Independent authorization prevents delegated agents from acquiring broader authority. Exact proposal binding prevents approved operations from being modified before execution.

**Evidence**

Fourteen local synthetic assertions passed against selected delegation and approval-verification invariants.

**Consequences**

Additional context-assembly, policy-evaluation, identity propagation, approval-storage, revalidation and recovery responsibilities.

**Reconsideration criteria**

Reassess context and approval granularity where operational evidence demonstrates excessive overhead, without weakening mandatory security or financial controls.

This ADR establishes a proposed design direction, not stakeholder approval or production readiness.

## **32. Common engineering anti-patterns**

| Anti-pattern                                                     | Better architecture                                   |
| ---------------------------------------------------------------- | ----------------------------------------------------- |
| Give workers every parent permission                             | Attenuate authority                                   |
| Allow models to establish their own identity                     | Trusted identity infrastructure                       |
| Use one unrestricted service account for all customer operations | Delegated and resource-scoped authorization           |
| Copy full parent conversation to every worker                    | Task-specific context assembly                        |
| Treat context isolation as sandboxing                            | Independent execution isolation                       |
| Assume tool allowlists guarantee complete security               | Backend and environment enforcement                   |
| Treat a model-generated approval flag as authoritative           | Trusted approval records                              |
| Ask a human to approve without showing business consequences     | Meaningful review interface                           |
| Permit the maker to approve their own transaction                | Separation of duties                                  |
| Approve an operation without binding its parameters              | Immutable proposal and fingerprint                    |
| Resume suspended operations without checking current policy      | Revalidation                                          |
| Treat human approval as permanent authority                      | Expiry and business precondition checks               |
| Execute repeatedly after receiving duplicate approval events     | Stable operation identity and idempotency             |
| Keep a network connection open during prolonged approval         | Durable pending-operation state                       |
| Automatically accept every requested confirmation                | Genuine approval or explicit allowed-operation policy |
| Place domain-specific approval semantics inside a generic kernel | Application-owned business authority                  |

## **33. CCDV-P examination insights**

These are instructional scenario mappings, not actual examination questions.

| Exam scenario                                                                | Correct engineering reasoning                                        |
| ---------------------------------------------------------------------------- | -------------------------------------------------------------------- |
| A delegated worker receives broader authority than its parent                | Apply permission attenuation                                         |
| Worker uses a privileged service account for an unauthorized customer lookup | Prevent confused-deputy behavior                                     |
| Model includes `tenant_id` and administrator role in tool input              | Obtain identity from trusted infrastructure                          |
| Policy worker receives the full transaction database context                 | Minimize and scope context                                           |
| Separate agent contexts still share unrestricted shell access                | Introduce execution-environment isolation                            |
| Worker discovers a new MCP capability                                        | Independently authorize before use                                   |
| Agent wants to delegate work outside its permitted scope                     | Reject or establish separate legitimate authorization                |
| Human must approve every financial operation                                 | Use mandatory pre-execution confirmation                             |
| Automatic permission evaluation is configured instead of human approval      | Establish actual human checkpoint                                    |
| Reviewer cannot inspect exact financial consequences                         | Improve meaningful review                                            |
| Model changes refund amount after approval                                   | Reject and require a new approval                                    |
| Maker approves their own financial proposal                                  | Enforce separation of duties                                         |
| Approval expires during suspension                                           | Require fresh authorization                                          |
| Employee access is revoked before resumption                                 | Reevaluate current authorization requirements                        |
| Same approval event is delivered multiple times                              | Enforce business idempotency                                         |
| Agent runtime restarts while awaiting a decision                             | Recover durable pending state                                        |
| Worker claims its own request was approved                                   | Verify authoritative approval record                                 |
| Agent SDK provides permission callbacks                                      | Integrate application-specific controls through supported mechanisms |
| Managed Agents uses `auto` for a mandatory human-review operation            | Use an appropriate mandatory-confirmation mechanism                  |
| Local security assertions pass                                               | Verify actual runtime, identity and backend integration separately   |

### **High-value distinctions for the examination**

| Do not confuse                                   | Correct distinction                                          |
| ------------------------------------------------ | ------------------------------------------------------------ |
| Delegation and authority expansion               | Assigning a task does not grant unrestricted permissions     |
| Authentication and authorization                 | Identity does not establish resource access                  |
| Context isolation and execution isolation        | Information selection versus capability containment          |
| Human review and human approval                  | Assessing a recommendation versus authorizing an operation   |
| Approval and execution                           | Authorized intent versus actual business effect              |
| Approval binding and idempotency                 | Exact intent verification versus duplicate-effect prevention |
| Suspension and cancellation                      | Waiting for continuation versus requesting termination       |
| Automatic risk evaluation and human confirmation | Machine assessment versus an actual human decision           |

## **34. Official technical references**

| Resource                                                                                                                                       | Learning purpose                          |
| ---------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------- |
| [Claude Managed Agents permission policies](https://platform.claude.com/docs/en/managed-agents/permission-policies?utm_source=chatgpt.com)     | Automatic and human permission mechanisms |
| [Secure Managed Agents deployment](https://platform.claude.com/docs/en/managed-agents/secure-deployment?utm_source=chatgpt.com)                | Least privilege and secure execution      |
| [Managed Agents multi-agent orchestration](https://platform.claude.com/docs/en/managed-agents/multiagent-orchestration?utm_source=chatgpt.com) | Delegated execution                       |
| [Session event stream](https://platform.claude.com/docs/en/managed-agents/events-and-streaming?utm_source=chatgpt.com)                         | Paused execution and continuation events  |
| [Managed Agents API reference](https://platform.claude.com/docs/en/managed-agents/reference?utm_source=chatgpt.com)                            | Tool-confirmation event contracts         |
| [Claude Code permissions](https://code.claude.com/docs/en/permissions?utm_source=chatgpt.com)                                                  | Runtime capability restrictions           |
| [Claude Code subagents](https://code.claude.com/docs/en/sub-agents?utm_source=chatgpt.com)                                                     | Specialized agent contexts                |
| [Effective context engineering](https://www.anthropic.com/research/effective-context-engineering-for-ai-agents?utm_source=chatgpt.com)         | Context selection and management          |

The Managed Agents permission and event distinctions were checked against current Anthropic documentation. The synthetic banking policies, context contracts, approval schemas, simulators and ADR are instructional designs rather than official Claude schemas or certification requirements.

## **35. Lesson summary**

**Scoped delegation**

Assign an explicit task without expanding authority.

**Permission attenuation**

Restrict capabilities and resource access at every delegation boundary.

**Trusted identity**

Preserve independently verified caller authority.

**Context isolation**

Supply only necessary and authorized information.

**Execution isolation**

Restrict actual filesystem, network and service capabilities.

**Human approval**

Require meaningful review before consequential execution.

**Approval binding**

Bind the decision to the exact immutable operation.

**Safe resumption**

Revalidate authorization, expiry and current business conditions.

**Independent verification**

Test prohibited behavior as rigorously as permitted behavior.

### **Final professional developer decision rule**

**Authenticate → Establish authority → Validate delegation → Attenuate permissions → Assemble isolated context → Execute within scope → Request authoritative approval where required → Persist pending operation → Revalidate on resumption → Execute idempotently → Reconcile and audit.**

The most important principles to retain are:

**Delegation ≠ authority escalation.**

**Context isolation ≠ security isolation.**

**Human review ≠ transaction authorization.**

**Approval ≠ permission to modify the approved operation.**

**A valid approval ≠ a completed financial transaction.**

**Model autonomy must remain inside independently enforced execution boundaries.**

## **CCDV-P learning progress**

**Overall curriculum**

## **7/54 · 13.0%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

3/6 · 50%

1.1 — Workflow, Agent and Harness Selection

1.2 — Supervisor–Worker and Parallel Orchestration

1.3 — Delegation, Context Isolation and Human Approval

1.4 — Durable Execution, Sessions and Checkpoint Recovery

1.5 — Context Compaction, Editing and Persistent Memory

1.6 — Cache-Safe Instructions and Large Tool Catalogs

Progress measures completed lesson walkthroughs, not independently demonstrated proficiency.

**Lesson 1.3 complete.**

**Next: Lesson 1.4 — Durable Execution, Sessions and Checkpoint Recovery.**

We will study durable versus ephemeral execution, event persistence, checkpoint boundaries, crash recovery, session resumption, deterministic replay, external side-effect reconciliation, configuration compatibility and recovery after interrupted human-approval workflows.
