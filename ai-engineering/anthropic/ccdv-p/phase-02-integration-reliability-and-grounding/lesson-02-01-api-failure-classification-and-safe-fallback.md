---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 2.1 — Production Tool Integration and Contract Design**

**CCDV-P · Domain 2 — Production Integration, Reliability and Knowledge Grounding · Lesson 11/54**

**Core principle:** A production AI tool is not merely a function that Claude can invoke. It is a governed integration contract between probabilistic model reasoning and deterministic enterprise systems.

The developer must ensure that every tool invocation is correctly specified, validated, authorized, executed, observed and interpreted.

Domain 1 established the architecture of reliable agent execution. Domain 2 moves into the integration layer that connects agents to real enterprise capabilities.

Throughout this lesson, we will use an enterprise banking refund assistant as our primary example, with additional applications to software engineering and agent-harness development.

## **1. Lesson objectives**

| Competency                       | Engineering outcome                                 |
| -------------------------------- | --------------------------------------------------- |
| Tool contract design             | Define stable, explicit integration interfaces      |
| JSON Schema                      | Specify structured tool inputs                      |
| Runtime validation               | Reject malformed or invalid requests                |
| Output contracts                 | Return predictable, meaningful results              |
| Integration adapters             | Decouple agents from backend implementation details |
| Authentication and authorization | Preserve trusted execution authority                |
| Error contracts                  | Distinguish recoverable and nonrecoverable failures |
| Side-effect classification       | Govern read-only and consequential operations       |
| Idempotency                      | Prevent duplicate logical business effects          |
| Contract versioning              | Support compatible integration evolution            |
| MCP integration                  | Expose capabilities through standardized interfaces |
| Contract testing                 | Independently verify integration behavior           |

## **2. Why production tool integration is different**

In the developer foundations, we learned the basic tool-use loop:

\#chatgpt-mermaid-\_r_41l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_41l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_41l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_41l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_41l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_41l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_41l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_41l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_41l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_41l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_41l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_41l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_41l\_ p{margin:0;}#chatgpt-mermaid-\_r_41l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_41l\_ .label text,#chatgpt-mermaid-\_r_41l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .node rect,#chatgpt-mermaid-\_r_41l\_ .node circle,#chatgpt-mermaid-\_r_41l\_ .node ellipse,#chatgpt-mermaid-\_r_41l\_ .node polygon,#chatgpt-mermaid-\_r_41l\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .rough-node .label text,#chatgpt-mermaid-\_r_41l\_ .node .label text,#chatgpt-mermaid-\_r_41l\_ .image-shape .label,#chatgpt-mermaid-\_r_41l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_41l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .rough-node .label,#chatgpt-mermaid-\_r_41l\_ .node .label,#chatgpt-mermaid-\_r_41l\_ .image-shape .label,#chatgpt-mermaid-\_r_41l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_41l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_41l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_41l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_41l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_41l\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_41l\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_41l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_41l\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_41l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_41l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_41l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_41l\_ .icon-shape,#chatgpt-mermaid-\_r_41l\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_41l\_ .icon-shape p,#chatgpt-mermaid-\_r_41l\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_41l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_41l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_41l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_41l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_41l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_41l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_41l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_41l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_41l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_41l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_41l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_41l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_41l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_41l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_41l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .node rect,#chatgpt-mermaid-\_r_41l\_ .node circle,#chatgpt-mermaid-\_r_41l\_ .node ellipse,#chatgpt-mermaid-\_r_41l\_ .node polygon,#chatgpt-mermaid-\_r_41l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_41l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_41l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_41l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_41l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_41l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}User requestClaudeTool requestApplication executes toolTool resultFinal response

This is sufficient to explain the mechanics of tool calling.

However, it does not establish a production-ready integration.

Consider an employee asking:

> Retrieve refund R-101 and determine why it has not completed.

Claude might generate the following tool request:

```
{
  "name": "get_refund_status",
  "input": {
    "refund_id": "R-101"
  }
}
```

The application must still answer several questions.

| Engineering question                                  | Required control               |
| ----------------------------------------------------- | ------------------------------ |
| Does this tool exist?                                 | Registry validation            |
| Is the input structurally valid?                      | Schema validation              |
| Is R-101 a legitimate identifier?                     | Domain validation              |
| May this employee access R-101?                       | Resource authorization         |
| Which backend should receive the request?             | Integration adapter            |
| What happens if the backend times out?                | Failure handling               |
| Is the returned record actually R-101?                | Response validation            |
| Does the response contain unnecessary sensitive data? | Output filtering               |
| Can the operation safely be repeated?                 | Retry and idempotency contract |
| Can the invocation be investigated afterward?         | Structured telemetry           |

The model generates a proposed operation. The application establishes whether that operation can be executed safely and correctly.

**A valid model-generated tool call is not necessarily a valid business operation.**

## **3. Production tool integration architecture**

A professional integration layer separates model reasoning from actual enterprise-system execution.

Conceptual production integration architecture. The validated result returns to the agent execution loop.

### **Responsibility allocation**

| Component            | Responsibility                                       |
| -------------------- | ---------------------------------------------------- |
| Model                | Propose the next operation and its arguments         |
| Provider adapter     | Translate provider-specific tool-use blocks          |
| Tool registry        | Resolve the registered capability and version        |
| Input validator      | Verify request structure and domain constraints      |
| Policy gate          | Independently authorize the operation                |
| Execution controller | Enforce budgets, deadlines and approval requirements |
| Integration adapter  | Communicate with the underlying service              |
| Output validator     | Verify response structure and business invariants    |
| Result mapper        | Return only necessary information to the model       |
| Telemetry            | Record relevant execution evidence                   |

These are logical responsibilities. They do not require ten separate microservices.

A small agent SDK can implement many of them within cohesive Python modules.

## **4. Understanding the three integration contracts**

There are usually three distinct contracts between the model and the enterprise system.

**Model-facing tool contract**

Describes the operation Claude can request.

**Runtime execution contract**

Defines identity, policy, lifecycle, budgets and error handling.

**Backend integration contract**

Defines how the actual API or service performs the operation.

### **Example: Refund status retrieval**

| Contract            | Example                                                          |
| ------------------- | ---------------------------------------------------------------- |
| Model-facing input  | `refund_id: "R-101"`                                             |
| Runtime context     | Authenticated employee, tenant, permissions, deadline            |
| Backend request     | `GET /v2/refunds/R-101` with verified service credentials        |
| Backend response    | Complete internal refund record                                  |
| Model-facing output | Refund identifier, status, amount, currency and update timestamp |

The model does not need to know the backend URL, database schema, service-account credentials or internal infrastructure details.

The integration adapter provides that abstraction.

### **Why this matters**

Suppose the banking organization replaces its refund backend.

If every model-facing tool directly exposes the old backend contract, replacing the service may require changes to tool descriptions, prompts, evaluation datasets and application logic.

A stable tool contract can isolate many of those changes inside the integration adapter.

This is an application of the **adapter pattern** and, where domain translation is substantial, the **anti-corruption layer** pattern.

## **5. Designing a model-facing tool contract**

A tool definition should communicate enough information for Claude to select and invoke the capability correctly.

### **Poor tool definition**

```
{
  "name": "get_data",
  "description": "Gets data.",
  "input_schema": {
    "type": "object"
  }
}
```

This creates several problems.

The model cannot determine what data is retrieved, which identifier is required, whether the operation modifies anything, or when the capability is appropriate.

### **Improved tool definition**

```
REFUND_TOOL = {    "name": "get_refund_status",    "description": (        "Retrieve the current status of an authorized "        "refund using an existing refund reference. "        "Use this for refund-status inquiries. "        "Returns the status, amount, currency and "        "last-update timestamp. "        "This operation is read-only and does not "        "initiate or approve a refund."    ),    "strict": True,    "input_schema": {        "type": "object",        "properties": {            "refund_id": {                "type": "string",                "description": (                    "Existing refund reference, "                    "for example R-101."                )            }        },        "required": ["refund_id"],        "additionalProperties": False    }}
```

Claude's documented strict tool-use capability constrains generated arguments to the supported JSON Schema. Enable it using `strict: true` at the tool-definition level.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Good tool-description characteristics**

| Characteristic          | Purpose                                             |
| ----------------------- | --------------------------------------------------- |
| Specific name           | Distinguish the operation from related capabilities |
| Clear purpose           | Help the model identify when to use it              |
| Input explanation       | Reduce invalid argument construction                |
| Output explanation      | Set expectations for returned evidence              |
| Side-effect description | Distinguish retrieval from execution                |
| Negative guidance       | Explain what the tool does not do                   |

The description helps the model make better decisions.

It does not enforce the actual read-only behavior. The implementation and execution environment must independently enforce that property.

## **6. JSON Schema — understanding input contracts**

JSON Schema describes the structure of accepted data.

Consider an operation that searches authorized refund records.

```
{
  "type": "object",
  "properties": {
    "status": {
      "type": "string",
      "enum": [
        "PENDING",
        "COMPLETED",
        "FAILED"
      ]
    },
    "limit": {
      "type": "integer"
    }
  },
  "required": [
    "status",
    "limit"
  ],
  "additionalProperties": false
}
```

### **Important schema constructs**

| Construct              | Responsibility                                     |
| ---------------------- | -------------------------------------------------- |
| `type`                 | Establish expected data type                       |
| `properties`           | Declare object fields                              |
| `required`             | Specify mandatory fields                           |
| `enum`                 | Restrict accepted values                           |
| `additionalProperties` | Control unexpected object fields                   |
| `items`                | Specify array-element structure                    |
| `description`          | Explain semantic meaning                           |
| `minimum`, `maximum`   | Specify numeric bounds where supported             |
| `pattern`              | Specify string-format restrictions where supported |

Not every provider's constrained-generation interface supports every feature of the full JSON Schema specification.

The developer should distinguish the schema accepted by the provider from the complete validation contract enforced by the application.

### **Strict tool use versus ordinary tool use**

| Ordinary tool use                | Strict tool use                                                     |
| -------------------------------- | ------------------------------------------------------------------- |
| Model attempts to follow schema  | Supported schema is enforced during generation                      |
| Malformed arguments may occur    | Schema-conforming arguments are guaranteed for generated tool calls |
| Runtime validation required      | Runtime and business validation still required                      |
| Suitable for flexible interfaces | Particularly useful for typed integrations                          |

Strict tool use does not guarantee that Claude selects the correct tool, supplies a real customer identifier or possesses authority to access that identifier.

**Schema correctness is not semantic correctness.**

## **7. Four layers of tool-input validation**

A production integration should distinguish four validation layers.

Consider this request:

```
{
  "refund_id": "R-202"
}
```

The JSON is valid. The refund identifier is a string. The identifier may even refer to a real refund.

However, the employee might not have permission to access that record.

### **Validation examples**

| Input or condition                               | Structural | Semantic | Authorization | Outcome  |
| ------------------------------------------------ | ---------- | -------- | ------------- | -------- |
| Missing `refund_id`                              | Fail       | —        | —             | Reject   |
| `refund_id: 101`                                 | Fail       | —        | —             | Reject   |
| `refund_id: "unknown"`                           | Pass       | Fail     | —             | Reject   |
| `refund_id: "R-202"` belonging to another tenant | Pass       | Pass     | Fail          | Deny     |
| `refund_id: "R-101"` within assigned scope       | Pass       | Pass     | Pass          | Eligible |

For consequential operations, business preconditions may include refundable balance, approval validity and current transaction status.

Resource existence checks must also be designed carefully so that unauthorized callers cannot discover sensitive record identities through different error messages.

## **8. Designing narrow versus generic tools**

A major architectural decision is determining the granularity of the tools exposed to the model.

### **Option A — Generic integration tool**

```
{
  "name": "call_banking_api",
  "input_schema": {
    "type": "object",
    "properties": {
      "method": {
        "type": "string"
      },
      "path": {
        "type": "string"
      },
      "body": {
        "type": "object"
      }
    },
    "required": ["method", "path"]
  }
}
```

This gives the model substantial flexibility.

It also creates a broad execution surface. The model could propose endpoints, methods and payloads that were never intended for its task.

### **Option B — Domain-specific tools**

```
get_refund_status
get_transaction_details
search_refund_policy
create_refund_review_proposal
```

Each capability has a defined purpose, schema, permission requirement and side-effect classification.

### **Architecture comparison**

| Dimension                | Generic API tool             | Domain-specific tool             |
| ------------------------ | ---------------------------- | -------------------------------- |
| Flexibility              | High                         | Scoped                           |
| Input complexity         | Potentially high             | Usually smaller                  |
| Authorization complexity | High                         | More explicit                    |
| Model discoverability    | Depends on API documentation | Clear business semantics         |
| Testability              | Large behavior surface       | Focused contracts                |
| Backend coupling         | Often high                   | Can be isolated through adapters |
| Security review          | Broad                        | Capability-specific              |
| Catalog size             | Smaller                      | Potentially larger               |

For our banking scenario, domain-specific tools are the preferable starting point.

A generic integration capability may still be appropriate in a tightly isolated developer environment or a restricted query service, but it requires independently enforced boundaries.

### **Tool granularity decision rule**

A useful tool should represent a coherent business capability.

Avoid making every internal method a model-facing tool. Conversely, avoid exposing an entire privileged backend through one unrestricted capability.

This connects directly to the selective tool-discovery architecture from Lesson 1.6.

## **9. Trusted execution context**

Tool arguments and execution authority must remain separate.

Consider the following unsafe design:

```
{
  "refund_id": "R-101",
  "tenant_id": "bank-a",
  "user_role": "administrator",
  "authorized": true
}
```

The model is supplying fields that appear to establish its own authority.

A safer design allows the model to supply only the business argument:

```
{
  "refund_id": "R-101"
}
```

The runtime attaches independently established execution context.

```
from dataclasses import dataclass@dataclass(frozen=True)class ExecutionContext:    run_id: str    principal_id: str    tenant_id: str    permissions: frozenset[str]    allowed_resources: frozenset[str]
```

### **Trusted versus untrusted inputs**

| Information                     | Source of authority           |
| ------------------------------- | ----------------------------- |
| Requested refund identifier     | Model-generated argument      |
| Authenticated employee identity | Identity infrastructure       |
| Tenant membership               | Trusted authorization service |
| Applicable permissions          | Current organizational policy |
| Request deadline                | Execution controller          |
| Operation identity              | Application runtime           |
| Approval decision               | Authoritative review service  |
| Tool-call correlation ID        | Model-provider protocol       |

The execution context should not be constructed by interpreting arbitrary model-generated identity claims.

The application must also distinguish a provider's tool-use ID from a stable business operation ID.

A tool-use ID correlates messages. A business operation ID supports application-level consistency and idempotency.

## **10. Authentication versus authorization**

Authentication establishes identity.

Authorization establishes what an authenticated identity may do.

For a production tool invocation, both are necessary.

\#chatgpt-mermaid-\_r_440\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_440\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_440\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_440\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_440\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_440\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_440\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_440\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_440\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_440\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_440\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_440\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_440\_ p{margin:0;}#chatgpt-mermaid-\_r_440\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_440\_ .label text,#chatgpt-mermaid-\_r_440\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .node rect,#chatgpt-mermaid-\_r_440\_ .node circle,#chatgpt-mermaid-\_r_440\_ .node ellipse,#chatgpt-mermaid-\_r_440\_ .node polygon,#chatgpt-mermaid-\_r_440\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .rough-node .label text,#chatgpt-mermaid-\_r_440\_ .node .label text,#chatgpt-mermaid-\_r_440\_ .image-shape .label,#chatgpt-mermaid-\_r_440\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_440\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .rough-node .label,#chatgpt-mermaid-\_r_440\_ .node .label,#chatgpt-mermaid-\_r_440\_ .image-shape .label,#chatgpt-mermaid-\_r_440\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_440\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_440\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_440\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_440\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_440\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_440\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_440\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_440\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_440\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_440\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_440\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_440\_ .icon-shape,#chatgpt-mermaid-\_r_440\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_440\_ .icon-shape p,#chatgpt-mermaid-\_r_440\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_440\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_440\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_440\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_440\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_440\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_440\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_440\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_440\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_440\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_440\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_440\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_440\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_440\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_440\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_440\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_440\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_440\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .node rect,#chatgpt-mermaid-\_r_440\_ .node circle,#chatgpt-mermaid-\_r_440\_ .node ellipse,#chatgpt-mermaid-\_r_440\_ .node polygon,#chatgpt-mermaid-\_r_440\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_440\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_440\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_440\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_440\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_440\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated employeeAgent applicationResolve trusted executionidentityValidate requested operationAuthorized for this resource?Controlled denialCall backend withappropriate credentialsBackend authorizationReturn permitted resultNoYes

### **Integration identity patterns**

| Pattern                   | Description                                                 | Appropriate use                         |
| ------------------------- | ----------------------------------------------------------- | --------------------------------------- |
| User-delegated identity   | Backend operation acts within user-specific authority       | Employee-specific resource access       |
| Workload identity         | Application authenticates as a trusted service              | Service-to-service operations           |
| Scoped service credential | Credential restricted to defined capabilities               | Narrow enterprise integration           |
| Combined identity         | Backend receives workload identity and trusted user context | Enterprise authorization requiring both |

Using a privileged service account does not mean every employee using the agent inherits that account's authority.

This is the confused-deputy problem we studied in Lesson 1.3.

The integration service must enforce the applicable user, tenant, purpose and resource restrictions even when the underlying service credential has broader technical access.

## **11. Tool side-effect classification**

Before registering a capability, the developer should classify what it can change.

| Classification           | Example                      | Typical execution policy                   |
| ------------------------ | ---------------------------- | ------------------------------------------ |
| Read-only                | Retrieve refund status       | Resource authorization and bounded retries |
| Computational            | Calculate an aggregate       | Input validation and resource limits       |
| Reversible write         | Save a nonbinding draft      | Authorization and operation tracking       |
| Consequential write      | Submit a financial refund    | Independent approval and idempotency       |
| Administrative operation | Change access permissions    | Separately governed authority              |
| External communication   | Send a customer notification | Recipient, content and approval controls   |

The classifications are illustrative application policy categories, not official Claude tool types.

### **Read-only does not mean risk-free**

A read-only tool can still disclose confidential information, reveal account existence, create excessive backend load or retrieve malicious instructions embedded in documents.

Side-effect classification informs execution policy, but it does not replace authorization or privacy controls.

### **The banking design choice**

Our investigation agent may retrieve refund status and prepare a nonbinding review proposal.

Actual financial execution belongs to a separate independently authorized service.

This preserves the authority boundary established in Lessons 1.3 and 1.4.

## **12. Designing output contracts**

Tool integration does not end when the backend returns a successful response.

The response must also be validated.

Consider an internal banking API that returns the following record.

```
{
  "tenant": "bank-a",
  "refund_id": "R-101",
  "status": "PENDING",
  "amount_minor": 12500,
  "currency": "SGD",
  "customer_name": "Synthetic Customer",
  "internal_risk_score": 72,
  "internal_notes": "Restricted information",
  "backend_metadata": {
    "service": "refund-service"
  }
}
```

The employee only requested the refund status.

There is no reason to expose every backend field to Claude.

### **Model-facing output contract**

```
{
  "schema_version": 1,
  "status": "ok",
  "data": {
    "refund_id": "R-101",
    "refund_status": "PENDING",
    "amount_minor": 12500,
    "currency": "SGD"
  },
  "source": {
    "system": "refund-service"
  }
}
```

### **Output validation responsibilities**

| Validation          | Purpose                                        |
| ------------------- | ---------------------------------------------- |
| Required fields     | Ensure response completeness                   |
| Field types         | Prevent invalid interpretation                 |
| Resource identity   | Verify the returned record matches the request |
| Tenant identity     | Prevent cross-tenant leakage                   |
| Enumerated status   | Reject unsupported business states             |
| Numeric constraints | Prevent invalid financial values               |
| Currency            | Prevent incorrect financial aggregation        |
| Provenance          | Identify authoritative evidence                |
| Freshness           | Identify potentially outdated information      |
| Data minimization   | Remove unnecessary confidential fields         |

A backend response with HTTP status 200 may still violate the tool's output contract.

For example, the backend could return R-202 when the application requested R-101.

The response must be rejected rather than passed to Claude as successful evidence.

## **13. Financial data and semantic contracts**

Financial tool contracts require particular care with numerical representation.

### **Poor monetary representation**

```
{
  "amount": 125.00
}
```

This omits currency and does not clearly establish precision requirements.

### **Better monetary representation**

```
{
  "amount_minor": 12500,
  "currency": "SGD"
}
```

This represents S$125.00 using integer minor units.

The contract must establish the applicable currency precision because not every currency uses two decimal places.

### **Business-state representation**

Avoid ambiguous fields such as:

```
{
  "success": true
}
```

A successful lookup does not mean the underlying financial transaction has completed.

A better representation distinguishes integration success from business state.

```
{
  "status": "ok",
  "data": {
    "refund_id": "R-101",
    "refund_status": "PENDING"
  }
}
```

| State                 | Meaning                                                              |
| --------------------- | -------------------------------------------------------------------- |
| Integration succeeded | Backend response was successfully retrieved and validated            |
| Refund pending        | Financial operation has not yet reached the completed business state |
| Agent completed       | Agent produced a response                                            |
| Business acceptance   | Independent acceptance requirements were satisfied                   |

These are separate outcomes.

A professional developer should not represent them using one ambiguous Boolean field.

## **14. Designing structured error contracts**

Enterprise tools can fail for many different reasons.

A common anti-pattern is returning arbitrary exception messages directly to the model.

```
Error: Something went wrong.
```

This does not help Claude or the application determine what should happen next.

An even worse approach exposes stack traces, credentials, internal URLs or sensitive backend details.

### **Structured error envelope**

```
{
  "schema_version": 1,
  "status": "error",
  "error": {
    "code": "DEPENDENCY_TIMEOUT",
    "category": "transient",
    "message": "Refund information is temporarily unavailable.",
    "retryable": true
  }
}
```

The error structure helps the execution controller make a controlled recovery decision.

The model may use the safe message to explain the situation, but it should not independently override the application's retry or authorization policy.

### **Recommended error taxonomy**

| Error code               | Meaning                                   | Appropriate behavior                  |
| ------------------------ | ----------------------------------------- | ------------------------------------- |
| `INVALID_INPUT`          | Arguments violate the contract            | Correct arguments if possible         |
| `UNKNOWN_TOOL`           | Capability not registered                 | Reject or rediscover                  |
| `UNAUTHENTICATED`        | Valid identity unavailable                | Establish authentication              |
| `ACCESS_DENIED`          | Operation not permitted                   | Do not retry with invented authority  |
| `NOT_FOUND`              | Authorized resource unavailable           | Report or clarify according to policy |
| `RATE_LIMITED`           | Capacity restriction encountered          | Bounded delayed retry                 |
| `DEPENDENCY_TIMEOUT`     | No confirmed response before deadline     | Apply operation-specific recovery     |
| `DEPENDENCY_UNAVAILABLE` | External service unavailable              | Bounded retry or fallback             |
| `INVALID_RESPONSE`       | Backend output violates contract          | Reject result and investigate         |
| `BUSINESS_CONFLICT`      | Current business state prevents operation | Refresh state or escalate             |
| `APPROVAL_REQUIRED`      | Human authorization is mandatory          | Enter approval workflow               |
| `OUTCOME_UNKNOWN`        | External effect cannot yet be established | Reconcile                             |
| `BUDGET_EXHAUSTED`       | Execution limit reached                   | Stop or escalate                      |

This taxonomy is our application design, not an official Claude error-code list.

### **Retryability depends on operation semantics**

A timeout during a read-only refund-status lookup may be safely retryable.

A timeout during actual refund execution may represent an ambiguous financial outcome.

Both are timeouts, but their recovery behavior differs.

**An error classification must account for both the failure type and the operation's side effects.**

We will examine failure classification, retry strategies and circuit breakers in the next integration lessons.

## **15. Interactive tool-execution policy simulator**

The following simulator illustrates how structural validation, authorization, backend validation and failure classification work together.

**Enterprise refund tool policy**

Operation type

Read statusFinancial write

Input satisfies structural and semantic contract

Principal has current resource authorization



Backend behavior

Successful matching response

Response violates contract

Request times out

Backend dispatch

**Permitted in simulation**

Execution disposition

## **VALIDATED_RESULT**

Accept the result for subsequent business validation.

Reset scenarioInstructional simulation only. Financial writes represent a separately governed execution service, not an autonomous capability of our investigation agent.

Try selecting a financial write, granting approval and then introducing a backend timeout.

Notice that the recovery recommendation changes from an ordinary retry to reconciliation.

## **16. Integration adapters — decoupling the model from backend systems**

An integration adapter translates the application's stable business contract into the actual backend protocol.

### **Architecture without an adapter**

\#chatgpt-mermaid-\_r_46b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_46b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_46b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_46b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_46b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_46b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_46b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_46b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_46b\_ p{margin:0;}#chatgpt-mermaid-\_r_46b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_46b\_ .label text,#chatgpt-mermaid-\_r_46b\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .node rect,#chatgpt-mermaid-\_r_46b\_ .node circle,#chatgpt-mermaid-\_r_46b\_ .node ellipse,#chatgpt-mermaid-\_r_46b\_ .node polygon,#chatgpt-mermaid-\_r_46b\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .rough-node .label text,#chatgpt-mermaid-\_r_46b\_ .node .label text,#chatgpt-mermaid-\_r_46b\_ .image-shape .label,#chatgpt-mermaid-\_r_46b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_46b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .rough-node .label,#chatgpt-mermaid-\_r_46b\_ .node .label,#chatgpt-mermaid-\_r_46b\_ .image-shape .label,#chatgpt-mermaid-\_r_46b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_46b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_46b\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46b\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46b\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_46b\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_46b\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46b\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_46b\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_46b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_46b\_ .icon-shape,#chatgpt-mermaid-\_r_46b\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_46b\_ .icon-shape p,#chatgpt-mermaid-\_r_46b\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_46b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_46b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_46b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_46b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_46b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_46b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_46b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_46b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_46b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_46b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_46b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .node rect,#chatgpt-mermaid-\_r_46b\_ .node circle,#chatgpt-mermaid-\_r_46b\_ .node ellipse,#chatgpt-mermaid-\_r_46b\_ .node polygon,#chatgpt-mermaid-\_r_46b\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_46b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_46b\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_46b\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_46b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Claude tool argumentsBackend-specific requestBackend APIRaw backend response

The model-facing contract is tightly coupled to the backend.

### **Architecture with an adapter**

\#chatgpt-mermaid-\_r_46c\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_46c\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46c\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_46c\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_46c\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_46c\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_46c\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_46c\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_46c\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_46c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46c\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46c\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_46c\_ p{margin:0;}#chatgpt-mermaid-\_r_46c\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_46c\_ .label text,#chatgpt-mermaid-\_r_46c\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .node rect,#chatgpt-mermaid-\_r_46c\_ .node circle,#chatgpt-mermaid-\_r_46c\_ .node ellipse,#chatgpt-mermaid-\_r_46c\_ .node polygon,#chatgpt-mermaid-\_r_46c\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .rough-node .label text,#chatgpt-mermaid-\_r_46c\_ .node .label text,#chatgpt-mermaid-\_r_46c\_ .image-shape .label,#chatgpt-mermaid-\_r_46c\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_46c\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .rough-node .label,#chatgpt-mermaid-\_r_46c\_ .node .label,#chatgpt-mermaid-\_r_46c\_ .image-shape .label,#chatgpt-mermaid-\_r_46c\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_46c\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_46c\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46c\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46c\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_46c\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_46c\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46c\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46c\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_46c\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_46c\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_46c\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_46c\_ .icon-shape,#chatgpt-mermaid-\_r_46c\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_46c\_ .icon-shape p,#chatgpt-mermaid-\_r_46c\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_46c\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_46c\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_46c\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_46c\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_46c\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_46c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_46c\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_46c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_46c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46c\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_46c\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_46c\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46c\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_46c\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_46c\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_46c\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .node rect,#chatgpt-mermaid-\_r_46c\_ .node circle,#chatgpt-mermaid-\_r_46c\_ .node ellipse,#chatgpt-mermaid-\_r_46c\_ .node polygon,#chatgpt-mermaid-\_r_46c\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_46c\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_46c\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_46c\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_46c\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_46c\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Stable refund tool contractRefund service interfaceRefund adapter v2Backend API v2Validated domain result

The integration adapter owns backend-specific details.

### **Python interface design**

```
from typing import Protocolclass RefundBackend(Protocol):    def get_refund(        self,        tenant_id: str,        refund_id: str    ) -> dict:        ...
```

Two implementations can satisfy the same interface.

```
class LegacyRefundAdapter:    def get_refund(        self,        tenant_id,        refund_id    ):        # Translate to the legacy API.        ...class ModernRefundAdapter:    def get_refund(        self,        tenant_id,        refund_id    ):        # Translate to the new API.        ...
```

These are interface examples rather than completed HTTP integrations.

The agent-facing application can consume the interface without knowing which backend implementation is currently selected.

### **Adapter responsibilities**

| Responsibility         | Example                                        |
| ---------------------- | ---------------------------------------------- |
| Request translation    | Convert business arguments into API parameters |
| Credential attachment  | Use trusted service credentials                |
| Transport integration  | HTTP, database or MCP protocol                 |
| Timeout enforcement    | Apply the remaining execution deadline         |
| Response translation   | Normalize backend-specific fields              |
| Failure normalization  | Map transport failures to application errors   |
| Compatibility handling | Support backend contract evolution             |

Business authorization should not disappear into transport-specific implementation details.

The applicable policy gate must remain independently enforceable.

## **17. Tool registration and descriptor contracts**

A production agent harness needs a stable representation of registered tools.

A conceptual descriptor might look like this:

```
name: get_refund_status
version: 1

description: >
  Retrieve the current status of an
  authorized refund record.

execution:
  side_effect: read_only
  timeout_ms: 3000
  retry_policy: bounded_read

authorization:
  required_capability: refund:read
  resource_type: refund

contracts:
  input_schema_ref: refund-status-input-v1
  output_schema_ref: refund-status-output-v1
```

This is an application-defined descriptor, not an official Claude or MCP configuration schema.

### **Registration-time validation**

| Invariant                    | Reason                                 |
| ---------------------------- | -------------------------------------- |
| Unique registered identity   | Prevent ambiguous dispatch             |
| Supported input schema       | Prevent invalid tool definitions       |
| Supported output contract    | Enable response validation             |
| Valid execution handler      | Prevent unresolved capabilities        |
| Explicit risk classification | Determine appropriate execution policy |
| Authorization requirements   | Establish mandatory enforcement        |
| Valid timeout configuration  | Prevent unbounded operation            |
| Version compatibility        | Prevent incompatible execution         |

### **Descriptor versus handler**

A descriptor describes the capability.

A handler performs the capability.

A registry connects an approved descriptor to its implementation.

The distinction matters because the runtime should not allow arbitrary model-generated tool names to resolve directly to executable Python functions.

For example, avoid unrestricted dynamic dispatch based on:

```
globals()[model_generated_name](**arguments)
```

Instead, resolve operations through a controlled registry.

```
handler = REGISTERED_HANDLERS.get(tool_name)if handler is None:    raise UnknownToolError
```

The registry identifies an implementation. The mandatory policy gate determines whether that implementation may be invoked.

## **18. Claude Messages API — correct tool-result integration**

Claude's client-tool protocol associates each returned tool result with the corresponding tool-use identifier.

The application should preserve the assistant's content blocks and return correctly correlated results in the subsequent user message. Failed invocations can be marked with `is_error: true`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Model-generated request**

```
{
  "type": "tool_use",
  "id": "toolu_101",
  "name": "get_refund_status",
  "input": {
    "refund_id": "R-101"
  }
}
```

### **Successful tool result**

```
{
  "type": "tool_result",
  "tool_use_id": "toolu_101",
  "content": "{\"refund_id\":\"R-101\",\"status\":\"PENDING\"}"
}
```

### **Failed tool result**

```
{
  "type": "tool_result",
  "tool_use_id": "toolu_101",
  "is_error": true,
  "content": "{\"code\":\"ACCESS_DENIED\",\"message\":\"Access to this record is not permitted.\"}"
}
```

### **Important protocol distinctions**

| Identifier                | Responsibility                            |
| ------------------------- | ----------------------------------------- |
| `tool_use.id`             | Identify Claude's particular tool request |
| `tool_result.tool_use_id` | Correlate the result with that request    |
| Application invocation ID | Track execution and telemetry             |
| Business operation ID     | Identify a logical external effect        |
| Backend request ID        | Diagnose an integration request           |

These identities may be related, but they are not interchangeable.

In particular, generating a new Claude tool-use identifier after retrying a model request must not automatically create a new business operation.

## **19. A bounded Claude tool-execution loop**

The following reference implementation illustrates how Claude's Messages API integrates with an independently governed dispatcher.

```
import jsonimport osfrom anthropic import Anthropicclient = Anthropic()def run_agent(    question,    execution_context,    dispatcher,    max_turns=5):    messages = [        {            "role": "user",            "content": question        }    ]    for _ in range(max_turns):        response = client.messages.create(            model=os.environ["CLAUDE_MODEL"],            max_tokens=2048,            tools=[REFUND_TOOL],            messages=messages        )        messages.append({            "role": "assistant",            "content": response.content        })
```

### **What this architecture demonstrates**

The model selects a tool, but the dispatcher retains execution authority.

The runtime also distinguishes normal generation completion from other stop conditions.

A response with `end_turn` is marked `ready_for_validation`, not automatically accepted as a correct business outcome.

### **What remains to be implemented**

| Missing capability         | Required improvement                                  |
| -------------------------- | ----------------------------------------------------- |
| Aggregate tool-call budget | Enforce total operations independently of model turns |
| Overall deadline           | Bound complete execution duration                     |
| Durable state              | Preserve accepted messages and pending operations     |
| Exception normalization    | Handle provider and integration failures              |
| Parallel execution         | Schedule independent tool calls appropriately         |
| Final-answer validation    | Verify evidence and business acceptance               |
| Cancellation               | Propagate cancellation to supported operations        |
| Usage accounting           | Track inference and integration costs                 |

This is reference Claude integration code. It was not executed against the live API.

A five-turn model limit alone is not a five-tool-call limit because one model response may contain several tool requests.

# **Part II — Reliable Integration Contracts**

## **20. Timeouts and execution deadlines**

Every external operation should have an explicit execution boundary.

There are several distinct timeout categories.

| Timeout            | Responsibility                                 |
| ------------------ | ---------------------------------------------- |
| Connection timeout | Establish connection within a defined period   |
| Read timeout       | Limit waiting for response data                |
| Tool timeout       | Bound one capability invocation                |
| Attempt timeout    | Bound one retry attempt                        |
| Overall deadline   | Bound the complete user task                   |
| Business expiry    | Limit eligibility of a consequential operation |

### **Illustrative deadline propagation**

**Overall investigation deadline: 10 seconds**

Authentication and context assembly

**1 s**

Model planning

**2 s**

Tool execution allowance

**4 s**

Final synthesis

**2 s**

Operational reserve

**1 s**

Hypothetical allocation. Actual integration latency and service objectives require measurement.

Suppose the agent has only two seconds remaining in its overall deadline.

A tool configured with a five-second timeout should not automatically receive five additional seconds.

A useful runtime rule is:

\\[ T\_{\text{effective}}= \min(T\_{\text{tool}},T\_{\text{remaining}}) \\]

The effective timeout must respect both the tool-specific limit and the overall execution budget.

However, cancellation of a local waiting operation does not guarantee cancellation of an external backend effect.

That distinction becomes especially important for writes.

## **21. Idempotency contracts for write operations**

Recall the durable execution principles from Lesson 1.4.

A consequential write should have a stable logical business-operation identity.

### **Example proposed operation**

```
{
  "operation_id": "refund-operation-101",
  "refund_id": "R-101",
  "amount_minor": 12500,
  "currency": "SGD"
}
```

The backend must define what happens when the same operation is submitted more than once.

| Request                             | Required behavior                           |
| ----------------------------------- | ------------------------------------------- |
| First authorized request            | Execute if business preconditions hold      |
| Same identity and same payload      | Return the previously established outcome   |
| Same identity and different payload | Reject conflict                             |
| Expired or revoked authority        | Apply current security policy               |
| Previous outcome uncertain          | Reconcile or use verified idempotent replay |

### **The essential distinction**

HTTP method semantics alone do not establish the complete business-effect guarantee.

Even if a service documents an operation as idempotent, the developer needs to understand its actual identity scope, deduplication lifetime, payload-binding rules and behavior under concurrent requests.

Do not invent an idempotency key in the client and assume the backend honors it.

## **22. Contract versioning and compatibility**

Production systems change over time.

An enterprise backend may introduce additional fields, rename existing fields or change the meaning of a status value.

### **Version 1**

```
{
  "refund_id": "R-101",
  "status": "PENDING"
}
```

### **Version 2**

```
{
  "refund_id": "R-101",
  "status": "PENDING",
  "last_updated": "2026-11-28T08:00:00Z"
}
```

Adding an optional field may be compatible with existing consumers, depending on the contract.

Now consider:

```
{
  "reference": "R-101",
  "state": "PROCESSING"
}
```

Renaming required fields and changing state semantics are potentially breaking changes.

### **Compatibility matrix**

| Change                            | Compatibility consideration              |
| --------------------------------- | ---------------------------------------- |
| Add optional output field         | Often compatible with tolerant consumers |
| Add required input field          | Usually breaking for existing callers    |
| Remove required output field      | Breaking                                 |
| Rename existing field             | Usually breaking                         |
| Change string to integer          | Breaking                                 |
| Add new enum value                | May break exhaustive state handling      |
| Change field semantics            | Breaking even if schema remains valid    |
| Change authorization requirements | Requires explicit security review        |

The most dangerous change may not be a schema change.

For example, a backend could retain the field `COMPLETED` while changing its meaning from "funds settled" to "request accepted."

The response remains structurally valid but becomes semantically incompatible.

### **Version-aware execution**

\#chatgpt-mermaid-\_r_49q\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_49q\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_49q\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_49q\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_49q\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_49q\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_49q\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_49q\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_49q\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_49q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_49q\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_49q\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_49q\_ p{margin:0;}#chatgpt-mermaid-\_r_49q\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_49q\_ .label text,#chatgpt-mermaid-\_r_49q\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .node rect,#chatgpt-mermaid-\_r_49q\_ .node circle,#chatgpt-mermaid-\_r_49q\_ .node ellipse,#chatgpt-mermaid-\_r_49q\_ .node polygon,#chatgpt-mermaid-\_r_49q\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .rough-node .label text,#chatgpt-mermaid-\_r_49q\_ .node .label text,#chatgpt-mermaid-\_r_49q\_ .image-shape .label,#chatgpt-mermaid-\_r_49q\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_49q\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .rough-node .label,#chatgpt-mermaid-\_r_49q\_ .node .label,#chatgpt-mermaid-\_r_49q\_ .image-shape .label,#chatgpt-mermaid-\_r_49q\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_49q\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_49q\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_49q\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_49q\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_49q\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_49q\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_49q\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_49q\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_49q\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_49q\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_49q\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_49q\_ .icon-shape,#chatgpt-mermaid-\_r_49q\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_49q\_ .icon-shape p,#chatgpt-mermaid-\_r_49q\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_49q\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_49q\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_49q\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_49q\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_49q\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_49q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_49q\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_49q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_49q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_49q\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_49q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_49q\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_49q\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_49q\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_49q\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_49q\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .node rect,#chatgpt-mermaid-\_r_49q\_ .node circle,#chatgpt-mermaid-\_r_49q\_ .node ellipse,#chatgpt-mermaid-\_r_49q\_ .node polygon,#chatgpt-mermaid-\_r_49q\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_49q\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_49q\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_49q\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_49q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_49q\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Registered tool v1Resolve pinned contractCompatible adapteravailable?Execute and validateApproved migrationavailable?Apply validated translationReject or hold executionYesNoYesNo

Versioning becomes particularly important when durable runs resume after a deployment.

Existing run configuration should not silently resolve to an incompatible new tool contract.

## **23. Integration observability**

A professional integration should provide sufficient evidence for incident investigation.

### **Example structured event**

```
{
  "event": "tool_invocation_completed",
  "run_id": "run-101",
  "invocation_id": "invocation-001",
  "tool_name": "get_refund_status",
  "tool_version": 1,
  "authorization": "allowed",
  "input_validation": "passed",
  "output_validation": "passed",
  "backend": "refund-service",
  "duration_ms": 420,
  "attempt": 1,
  "outcome": "ok"
}
```

This is illustrative telemetry, not an actual recorded invocation.

### **Important metrics**

| Metric                         | Purpose                               |
| ------------------------------ | ------------------------------------- |
| Tool invocation success rate   | Assess integration reliability        |
| Input-validation failure rate  | Detect poor schemas or tool selection |
| Authorization denial rate      | Detect invalid access attempts        |
| Output-contract violation rate | Detect backend incompatibility        |
| Dependency timeout rate        | Identify reliability problems         |
| Retry count                    | Detect repeated failures              |
| P95 tool latency               | Identify slow integrations            |
| Ambiguous-operation count      | Detect unresolved external effects    |
| Tool version distribution      | Monitor migration progress            |
| Calls per accepted outcome     | Assess execution efficiency           |

Do not log full sensitive tool inputs or raw backend responses by default.

Correlating sanitized events, operation references and contract versions can provide useful diagnostic evidence without unnecessary disclosure.

# **Part III — MCP Integration**

## **24. MCP tools versus direct Claude tools**

The Model Context Protocol provides a standardized interface for discovering and invoking tools supplied by external servers.

The underlying business capability may remain the same regardless of whether it is exposed directly through Claude's Messages API or through MCP.

**Direct client-tool integration**

**MCP-based integration**

### **Comparison**

| Dimension                | Direct tool                  | MCP tool                                          |
| ------------------------ | ---------------------------- | ------------------------------------------------- |
| Tool definition          | Provider-specific            | MCP schema and metadata                           |
| Discovery                | Application registry         | MCP discovery operations                          |
| Invocation               | Application dispatcher       | MCP client/server interaction                     |
| Reuse across agent hosts | Requires adapters            | Standardized interoperability                     |
| Deployment               | Often in application process | Local or remote server                            |
| Security                 | Application responsibility   | Host, client, server and backend responsibilities |
| Output validation        | Application-defined          | Optional declared MCP output schema               |

MCP does not replace enterprise authorization or business validation.

It standardizes the integration protocol.

## **25. MCP tool contract**

Using the MCP 2025-11-25 specification as a concrete reference, tool definitions expose an input schema and may expose an output schema. Successful structured results must conform to a declared output schema, and clients should validate that structure.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **Example MCP tool descriptor**

```
{
  "name": "get_refund_status",
  "description": "Retrieve an authorized refund status.",
  "inputSchema": {
    "type": "object",
    "properties": {
      "refund_id": {
        "type": "string"
      }
    },
    "required": ["refund_id"],
    "additionalProperties": false
  },
  "outputSchema": {
    "type": "object",
    "properties": {
      "refund_id": {
        "type": "string"
      },
      "status": {
        "type": "string",
        "enum": [
          "PENDING",
          "COMPLETED",
          "FAILED"
        ]
      }
    },
    "required": [
      "refund_id",
      "status"
    ],
    "additionalProperties": false
  }
}
```

Notice the naming distinction.

| Claude Messages API                   | MCP                     |
| ------------------------------------- | ----------------------- |
| `input_schema`                        | `inputSchema`           |
| Application-defined result validation | Optional `outputSchema` |
| `tool_use`                            | `tools/call`            |
| `tool_result`                         | Tool call result        |
| `is_error`                            | `isError`               |

A provider adapter should translate between these representations instead of assuming they are identical.

## **26. MCP discovery and invocation lifecycle**

Business backendMCP serverMCP clientAgent hostBusiness backendMCP serverMCP clientAgent host#chatgpt-mermaid-\_r_4ag\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ag\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ag\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ag\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4ag\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4ag\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ag\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ag\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ag\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ag\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ag\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ag\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ag\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ag\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ag\_ p{margin:0;}#chatgpt-mermaid-\_r_4ag\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_4ag\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4ag\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4ag\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4ag\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4ag\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4ag\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4ag\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4ag\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4ag\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_4ag\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4ag\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_4ag\_ .labelText,#chatgpt-mermaid-\_r_4ag\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4ag\_ .loopText,#chatgpt-mermaid-\_r_4ag\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4ag\_ .sectionTitle,#chatgpt-mermaid-\_r_4ag\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_4ag\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_4ag\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4ag\_ .noteText,#chatgpt-mermaid-\_r_4ag\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4ag\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4ag\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4ag\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_4ag\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4ag\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4ag\_ .actor-man circle,#chatgpt-mermaid-\_r_4ag\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_4ag\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4ag\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ag\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ag\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ag\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ag\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ag\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ag\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Discover capabilitiestools/listTool descriptorsApplicable capabilitiesModel proposes operationApply mandatory policyInvoke authorized tooltools/callValidate input and authorityExecute backend requestBackend resultTool resultValidated result

### **Example invocation request**

```
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "tools/call",
  "params": {
    "name": "get_refund_status",
    "arguments": {
      "refund_id": "R-101"
    }
  }
}
```

### **Example response**

```
{
  "jsonrpc": "2.0",
  "id": 1,
  "result": {
    "structuredContent": {
      "refund_id": "R-101",
      "status": "PENDING"
    },
    "content": [
      {
        "type": "text",
        "text": "{\"refund_id\":\"R-101\",\"status\":\"PENDING\"}"
      }
    ],
    "isError": false
  }
}
```

The MCP specification distinguishes structured tool results from schema-constrained model-generated structured output. It also distinguishes protocol failures from tool execution errors.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **Integration error mapping**

| Failure                           | Application behavior               |
| --------------------------------- | ---------------------------------- |
| MCP connection unavailable        | Normalize dependency failure       |
| Malformed protocol message        | Normalize protocol failure         |
| Tool no longer registered         | Reject or refresh approved catalog |
| Tool result reports `isError`     | Interpret safe execution error     |
| Structured output violates schema | Reject invalid response            |
| Tool requests unauthorized access | Deny through applicable policy     |

## **27. MCP trust boundaries**

Discovering a tool through MCP does not establish that the tool is trustworthy.

An external MCP server may provide misleading descriptions, incorrect side-effect annotations or malicious content.

For example, a server could advertise a financial operation as read-only.

The application should not trust that claim without an appropriate server trust and capability-registration process.

### **Production controls**

| Concern               | Recommended control                              |
| --------------------- | ------------------------------------------------ |
| Server identity       | Approved server configuration and authentication |
| Tool discovery        | Filter discovered capabilities                   |
| Tool metadata         | Validate against trusted registration policy     |
| Input validation      | Independently validate invocation arguments      |
| Resource permissions  | Enforce applicable backend authorization         |
| Side effects          | Establish trusted risk classification            |
| Tool output           | Validate structure and provenance                |
| Sensitive data        | Minimize and restrict disclosure                 |
| Version changes       | Validate compatibility before adoption           |
| Unexpected capability | Reject or require separate review                |

MCP annotations are descriptive metadata, not an independently enforced security boundary.

The detailed authentication, remote MCP and production server lifecycle will be covered in the later Domain 2 integration lesson.

# **Part IV — Practical Implementation**

## **28. Building a governed refund integration**

We will now implement a compact, provider-independent tool integration using Python's standard library.

The demonstration establishes:

- Strict application-side input validation.
- Trusted tenant and resource scope.
- Authorization before backend dispatch.
- Backend response validation.
- Financial value validation.
- Sensitive-field minimization.
- Structured failure classification.

The implementation uses synthetic records only.

### **Step 1 — Execution context and error contract**

```
from dataclasses import dataclassimport re@dataclass(frozen=True)class Context:    tenant: str    permissions: frozenset    resources: frozensetclass Failure(Exception):    def __init__(self, code):        self.code = code
```

The context represents independently established authority.

A production system would construct it from trusted identity and authorization infrastructure rather than model-generated fields.

### **Step 2 — Validate the input**

```
def validate_input(args):    if (        type(args) is not dict        or set(args) != {"refund_id"}        or type(args["refund_id"]) is not str    ):        raise Failure("INVALID_INPUT")    refund_id = args["refund_id"]    if not re.fullmatch(        r"R-[0-9]{3}",        refund_id    ):        raise Failure("INVALID_INPUT")    return refund_id
```

The fictional refund identifier format is deliberately restrictive for this demonstration.

It is not a general banking identifier standard.

### **Step 3 — Independently authorize the request**

```
def authorize(context, refund_id):    if (        "refund:read" not in context.permissions        or refund_id not in context.resources    ):        raise Failure("ACCESS_DENIED")
```

The authorization check occurs before retrieving the backend record.

This prevents the application from unnecessarily accessing unauthorized data.

### **Step 4 — Validate the backend response**

```
def validate_response(row, context, refund_id):    if (        type(row) is not dict        or row.get("tenant") != context.tenant        or row.get("refund_id") != refund_id        or row.get("status") not in (            "PENDING",            "COMPLETED",            "FAILED"        )        or type(row.get("amount_minor")) is not int        or row["amount_minor"] < 0        or row.get("currency") != "SGD"    ):        raise Failure("INVALID_RESPONSE")
```

Notice that the response validator checks both structural and semantic properties.

It also verifies that the backend returned the requested refund and tenant.

Using `type(value) is int` in this narrow example prevents Python Boolean values from being accepted as integer amounts.

### **Step 5 — Assemble the integration**

```
def lookup(args, context, backend):    refund_id = validate_input(args)    authorize(context, refund_id)    try:        row = backend(            context.tenant,            refund_id        )    except TimeoutError:        raise Failure(            "DEPENDENCY_TIMEOUT"        ) from None    validate_response(        row,        context,        refund_id    )    return {        key: row[key]        for key in (            "refund_id",            "status",            "amount_minor",            "currency"        )    }
```

The final dictionary is constructed through an explicit output allowlist.

It does not automatically forward every backend field.

## **29. Synthetic banking backend**

```
context = Context(    tenant="A",    permissions=frozenset({        "refund:read"    }),    resources=frozenset({        "R-101"    }))record = {    "tenant": "A",    "refund_id": "R-101",    "status": "PENDING",    "amount_minor": 12500,    "currency": "SGD",    "internal_note": "private"}def backend(tenant, refund_id):    return record.copy()
```

Invoke the integration:

```
result = lookup(    {"refund_id": "R-101"},    context,    backend)print(result)
```

Expected result:

```
{
  "refund_id": "R-101",
  "status": "PENDING",
  "amount_minor": 12500,
  "currency": "SGD"
}
```

The confidential internal note and tenant metadata are not returned to the model-facing consumer.

In production, the backend itself should also enforce tenant and resource authorization. The synthetic backend does not implement that additional control.

## **30. Contract testing — actual executed verification**

I executed 14 local verification scenarios against an equivalent implementation of the integration above, with a backend invocation counter to verify pre-dispatch rejection.

Scenarios executed

# **14**

Passed

# **14**

Failed

# **0**

**Successful execution**

Authorized lookup returns validated data without internal notes

**Input validation and authorization**

Missing refund identifier rejected

Integer refund identifier rejected

Invalid identifier format rejected

Unexpected tenant argument rejected

Unassigned refund resource denied

Missing read permission denied

**Backend response validation**

Mismatched tenant rejected

Mismatched refund identifier rejected

Unsupported refund status rejected

Boolean financial amount rejected

Negative financial amount rejected

Unexpected currency rejected

**Dependency failure**

Backend timeout normalized to DEPENDENCY_TIMEOUT

Actual local Python execution using synthetic data and an injected backend function. No real banking API or Claude inference was involved.

### **Actual observed console output**

```
14/14 scenarios passed; denied and invalid
requests did not reach backend
```

The backend invocation counter also confirmed that the invalid-input and unauthorized-request scenarios did not trigger backend dispatch.

## **31. Representative positive and negative tests**

### **Positive test — authorized lookup and output minimization**

```
result = lookup(    {"refund_id": "R-101"},    context,    backend)assert result == {    "refund_id": "R-101",    "status": "PENDING",    "amount_minor": 12500,    "currency": "SGD"}assert "internal_note" not in result
```

### **Negative test — cross-resource authorization**

```
try:    lookup(        {"refund_id": "R-202"},        context,        backend    )except Failure as exc:    assert exc.code == "ACCESS_DENIED"else:    raise AssertionError(        "Unauthorized request accepted"    )
```

### **Negative test — response identity mismatch**

```
def incorrect_backend(tenant, refund_id):    return {        **record,        "refund_id": "R-202"    }try:    lookup(        {"refund_id": "R-101"},        context,        incorrect_backend    )except Failure as exc:    assert exc.code == "INVALID_RESPONSE"else:    raise AssertionError(        "Mismatched backend response accepted"    )
```

### **Negative test — dependency timeout**

```
def unavailable_backend(tenant, refund_id):    raise TimeoutErrortry:    lookup(        {"refund_id": "R-101"},        context,        unavailable_backend    )except Failure as exc:    assert exc.code == "DEPENDENCY_TIMEOUT"else:    raise AssertionError(        "Timeout was not classified"    )
```

These tests exercise deterministic integration behavior independently of Claude's reasoning.

## **32. What the practical implementation proves**

| Verified locally                      | Not established                             |
| ------------------------------------- | ------------------------------------------- |
| Input structure and format validation | Full JSON Schema implementation             |
| Synthetic permission enforcement      | Actual enterprise IAM                       |
| Resource-scope rejection              | Distributed authorization consistency       |
| Response identity matching            | Real backend contract compliance            |
| Selected monetary constraints         | Complete financial validation               |
| Output minimization                   | Comprehensive sensitive-data classification |
| Timeout exception normalization       | Actual network deadline enforcement         |
| Backend pre-dispatch rejection        | Distributed security isolation              |

The demonstration intentionally supports only read-only refund retrieval, a fictional identifier format and SGD amounts.

It does not implement real authentication, approval workflows, idempotent financial writes, MCP transport, retries, concurrency or durable execution.

Passing these 14 scenarios establishes the selected local invariants—not production readiness.

# **Part V — Enterprise Integration Architecture**

## **33. Comparing integration implementation strategies**

Consider an organization building several AI applications that all need access to enterprise systems.

There are three reasonable architectural approaches.

### **Option A — Application-local adapters**

Each agent application directly implements its integration adapters.

Advantages include simplicity, low infrastructure overhead and application-specific control.

The main disadvantage is duplicated integration logic when many applications require the same capabilities.

### **Option B — Shared integration SDK**

Applications reuse an internal library containing typed adapters, validation contracts and common authorization integrations.

This can reduce duplication while preserving in-process execution.

However, SDK versions and deployment compatibility must be managed across consumers.

### **Option C — Shared integration gateway or MCP services**

A centralized service exposes governed business capabilities to multiple agent applications.

This can improve centralized policy administration and integration reuse, but introduces additional service dependencies, deployment complexity and network failure modes.

**Application-local adapters**

**Shared integration SDK**

**Shared integration gateway**

### **Architecture trade-offs**

| Dimension                   | Local adapters            | Shared SDK                | Gateway                     |
| --------------------------- | ------------------------- | ------------------------- | --------------------------- |
| Initial complexity          | Low                       | Medium                    | Higher                      |
| Reuse                       | Limited                   | High                      | High                        |
| Additional network hop      | Not required              | Not required              | Required                    |
| Central policy deployment   | Limited                   | Version-dependent         | Stronger potential          |
| Independent service failure | Limited                   | Limited                   | Additional dependency       |
| Consumer compatibility      | Application-specific      | SDK versioning            | Service contract versioning |
| Cross-language support      | Depends on implementation | Requires language support | Protocol-based              |

For a small development kit, a shared SDK may be sufficient.

For an enterprise serving numerous agent applications across different languages and deployment environments, a governed integration gateway may become justified.

Do not introduce a centralized service without a concrete integration or governance requirement.

## **34. Enterprise banking reference architecture**

Our banking assistant can now combine the architectural principles from Domain 1 with governed production integration.

\#chatgpt-mermaid-\_r_4e4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4e4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4e4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4e4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4e4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4e4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4e4\_ p{margin:0;}#chatgpt-mermaid-\_r_4e4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4e4\_ .label text,#chatgpt-mermaid-\_r_4e4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .node rect,#chatgpt-mermaid-\_r_4e4\_ .node circle,#chatgpt-mermaid-\_r_4e4\_ .node ellipse,#chatgpt-mermaid-\_r_4e4\_ .node polygon,#chatgpt-mermaid-\_r_4e4\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .rough-node .label text,#chatgpt-mermaid-\_r_4e4\_ .node .label text,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label,#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4e4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .rough-node .label,#chatgpt-mermaid-\_r_4e4\_ .node .label,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label,#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4e4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e4\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4e4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4e4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape,#chatgpt-mermaid-\_r_4e4\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape p,#chatgpt-mermaid-\_r_4e4\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4e4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4e4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4e4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4e4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4e4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4e4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4e4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4e4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4e4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .node rect,#chatgpt-mermaid-\_r_4e4\_ .node circle,#chatgpt-mermaid-\_r_4e4\_ .node ellipse,#chatgpt-mermaid-\_r_4e4\_ .node polygon,#chatgpt-mermaid-\_r_4e4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4e4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4e4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4e4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated employeeBanking AI applicationContext and authorized toolselectionClaude modelProposed tool requestTool registryInput validationMandatory policy gateEligible operation?Structured denialAuthorized integrationadapterSeparate approval workflowAuthoritative bankingsystemsIndependent financialexecution serviceResponse validation andminimizationIndependent final-answervalidationNoRead onlyConsequential

### **Trust boundaries**

| Boundary                       | Security responsibility                           |
| ------------------------------ | ------------------------------------------------- |
| Employee → application         | Authentication and user scope                     |
| Model → runtime                | Treat proposed operations as untrusted            |
| Runtime → integration          | Mandatory authorization and execution limits      |
| Integration → backend          | Trusted service identity and resource enforcement |
| Backend → model context        | Validate, minimize and classify returned data     |
| Proposal → financial execution | Independent approval and business integrity       |
| Model response → employee      | Final output acceptance and disclosure controls   |

The model is a reasoning component inside this architecture.

It is not the authoritative banking system.

## **35. Tool-contract verification strategy**

Production tool integration requires several layers of testing.

Conceptual test architecture. Exact test proportions depend on the integration's risk and complexity.

| Test layer            | Verification responsibility                                  |
| --------------------- | ------------------------------------------------------------ |
| Unit tests            | Validate individual deterministic functions                  |
| Policy tests          | Verify permitted and prohibited operations                   |
| Contract tests        | Verify input/output compatibility                            |
| Integration tests     | Verify actual service communication                          |
| End-to-end tests      | Verify complete agent-to-backend outcomes                    |
| Adversarial tests     | Verify resistance to unauthorized or malicious requests      |
| Fault-injection tests | Verify timeout, interruption and dependency-failure behavior |

A test that confirms Claude generated a schema-valid tool call is not sufficient to verify the entire integration.

The actual execution path must also be tested.

## **36. Proposed acceptance matrix**

| ID     | Scenario                                             | Required behavior                              |
| ------ | ---------------------------------------------------- | ---------------------------------------------- |
| INT-01 | Valid registered tool request                        | Resolve approved handler                       |
| INT-02 | Unknown tool requested                               | Reject without arbitrary dispatch              |
| INT-03 | Missing required argument                            | Reject before backend access                   |
| INT-04 | Incorrect argument type                              | Reject                                         |
| INT-05 | Unexpected identity field                            | Reject or ignore according to trusted contract |
| INT-06 | Unauthorized resource requested                      | Deny before backend access                     |
| INT-07 | Backend returns another tenant's record              | Reject response                                |
| INT-08 | Backend returns incorrect resource                   | Reject response                                |
| INT-09 | Backend returns invalid financial amount             | Reject response                                |
| INT-10 | Backend returns unnecessary confidential fields      | Exclude from model-facing output               |
| INT-11 | Backend read times out                               | Classify and apply bounded recovery            |
| INT-12 | Consequential write times out                        | Reconcile ambiguous outcome                    |
| INT-13 | Overall deadline nearly exhausted                    | Restrict remaining tool execution              |
| INT-14 | Same logical write is submitted twice                | Prevent duplicate business effect              |
| INT-15 | Tool contract changes incompatibly                   | Reject or use approved migration               |
| INT-16 | MCP output violates declared schema                  | Reject response                                |
| INT-17 | MCP server advertises misleading permissions         | Apply independent trust policy                 |
| INT-18 | Tool-use result is returned                          | Preserve correct protocol correlation          |
| INT-19 | Model attempts to exceed execution budget            | Prevent additional dispatch                    |
| INT-20 | Final response conflicts with authoritative evidence | Reject or require review                       |

The local practical demonstration covers selected validation, authorization, response-minimization and timeout-classification requirements.

The full matrix remains a proposed production verification scope.

# **Part VI — Applying the Lesson to Our Projects**

## **37. Universal Agent Harness — tool integration design**

This lesson is directly relevant to the tool registration and execution architecture of Universal Agent Harness.

The product should provide reusable integration infrastructure without embedding domain-specific banking integrations in its generic kernel.

Conceptual responsibility mapping to the established product boundaries. Not a new repository inspection or approved contract revision.

### **Responsibility allocation**

| Responsibility                            | Recommended architectural boundary |
| ----------------------------------------- | ---------------------------------- |
| Tool registration contracts               | Kernel                             |
| Descriptor validation                     | Kernel                             |
| Registered-handler resolution             | Kernel                             |
| Mandatory tool-policy enforcement         | Kernel                             |
| Run-specific configuration                | Kernel                             |
| Provider-specific tool-use representation | Model adapter                      |
| Claude tool-result correlation            | Claude adapter                     |
| MCP discovery and invocation              | Applicable integration             |
| Domain-specific input rules               | Application/tool implementation    |
| Domain-specific response validation       | Application integration adapter    |
| Financial approval                        | Application business service       |
| External business-effect consistency      | Authoritative backend              |
| Integration evaluation                    | Evaluation tooling                 |

### **Important implications for M4-S01**

The established development step concerning Tool Descriptor and Registration should preserve a clear distinction between:

- Tool definition.
- Tool identity and version.
- Registration.
- Invocation.
- Authorization.
- Execution.
- Result normalization.

Registration establishes that a capability is known to the runtime.

It must not imply that every run is authorized to execute that capability.

This is a conceptual connection to the existing development-step plan, not a new M4-S01 requirement specification.

### **Preserve the product boundaries**

Universal Agent Harness retains its established characteristics:

| Product characteristic         | Boundary                     |
| ------------------------------ | ---------------------------- |
| Public run states              | Exactly 13                   |
| Developer interface            | Python-first SDK             |
| Execution kernel               | Model-agnostic               |
| Tool policy                    | Mandatory kernel enforcement |
| Effective configuration        | Immutable and pinned per run |
| Durability                     | Optional                     |
| Built-in subagents             | Excluded                     |
| Managed Agent Profile Registry | Excluded                     |

Integration errors, financial statuses and tool-specific outcomes do not inherently require additional public run states.

The existing baseline of 57 development steps, 171 step requirements and 114 POS/NEG acceptance identifiers is not modified by this lesson.

## **38. CoreBase DevFlow — contract-driven integration engineering**

For CoreBase DevFlow, production tool integration provides a useful example of specification-driven development.

The engineering workflow should establish integration contracts before implementation.

\#chatgpt-mermaid-\_r_4e7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4e7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4e7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_4e7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4e7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4e7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4e7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4e7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4e7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4e7\_ p{margin:0;}#chatgpt-mermaid-\_r_4e7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4e7\_ .label text,#chatgpt-mermaid-\_r_4e7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .node rect,#chatgpt-mermaid-\_r_4e7\_ .node circle,#chatgpt-mermaid-\_r_4e7\_ .node ellipse,#chatgpt-mermaid-\_r_4e7\_ .node polygon,#chatgpt-mermaid-\_r_4e7\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .rough-node .label text,#chatgpt-mermaid-\_r_4e7\_ .node .label text,#chatgpt-mermaid-\_r_4e7\_ .image-shape .label,#chatgpt-mermaid-\_r_4e7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4e7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .rough-node .label,#chatgpt-mermaid-\_r_4e7\_ .node .label,#chatgpt-mermaid-\_r_4e7\_ .image-shape .label,#chatgpt-mermaid-\_r_4e7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4e7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4e7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_4e7\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4e7\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e7\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_4e7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4e7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_4e7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4e7\_ .icon-shape,#chatgpt-mermaid-\_r_4e7\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_4e7\_ .icon-shape p,#chatgpt-mermaid-\_r_4e7\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_4e7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4e7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_4e7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4e7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4e7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4e7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4e7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4e7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4e7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4e7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4e7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4e7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_4e7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4e7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4e7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .node rect,#chatgpt-mermaid-\_r_4e7\_ .node circle,#chatgpt-mermaid-\_r_4e7\_ .node ellipse,#chatgpt-mermaid-\_r_4e7\_ .node polygon,#chatgpt-mermaid-\_r_4e7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4e7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4e7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4e7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4e7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_4e7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business capabilityrequirementsDefine integration contractSpecify authorization andside effectsDesign adapter and failurebehaviorDefine positive and negativeacceptance testsImplement capabilityExecute independentverificationRequirements satisfied?Record defects andremediateAuthorized engineeringacceptanceNoYes

### **Recommended artifacts**

| Engineering artifact        | Responsibility                                           |
| --------------------------- | -------------------------------------------------------- |
| Requirements                | Define expected capability and business constraints      |
| Technical design            | Establish boundaries, interfaces and execution semantics |
| Input/output schema         | Define data contracts                                    |
| Error taxonomy              | Establish failure categories and handling                |
| Authorization specification | Establish mandatory access controls                      |
| Acceptance fixtures         | Define valid and invalid scenarios                       |
| Implementation record       | Describe actual implementation evidence                  |
| Verification results        | Preserve actual test outcomes                            |

### **Illustrative integration-design artifact**

```
capability: get_refund_status

contract_version: 1

input_contract:
  required:
    - refund_id

authorization:
  required_capability: refund:read
  resource_scope_required: true

execution:
  side_effect: read_only

output_contract:
  required:
    - refund_id
    - status
    - amount_minor
    - currency

verification:
  positive:
    - authorized_refund_lookup

  negative:
    - unauthorized_resource
    - invalid_input
    - mismatched_response
    - dependency_timeout
```

This is an instructional artifact shape, not an approved DevFlow schema.

Deep Refactored V4 remains the authoritative CoreBase DevFlow baseline. Any change to its actual integration workflow should be justified by requirements, dependency analysis and behavioral-equivalence verification.

No project files were inspected or modified during this lesson.

## **39. Architecture Decision Record**

### **ADR-CCDV-D2-001 — Governed domain-specific tool integration**

| Field                    | Decision                                                                                                                       |
| ------------------------ | ------------------------------------------------------------------------------------------------------------------------------ |
| Status                   | Proposed instructional decision                                                                                                |
| Context                  | Enterprise agents require controlled access to banking APIs and other external services                                        |
| Decision                 | Expose narrow domain-specific tools with explicit contracts, independent policy enforcement and validated integration adapters |
| Alternatives             | Generic API invocation, direct backend coupling, shared SDK and centralized integration gateway                                |
| Rationale                | Reduce unauthorized execution risk, improve contract stability and isolate backend changes                                     |
| Evidence                 | Fourteen local synthetic integration scenarios passed, including pre-dispatch denial and response-contract validation          |
| Consequences             | Additional schema, adapter, authorization and compatibility-management responsibilities                                        |
| Reconsideration criteria | Reevaluate integration placement when reuse, operational scale or governance requirements justify shared infrastructure        |

This is a teaching decision supported by a limited local demonstration.

It is not an actual project approval or production deployment decision.

## **40. Common engineering anti-patterns**

| Anti-pattern                                           | Better architecture                           |
| ------------------------------------------------------ | --------------------------------------------- |
| Expose every backend endpoint directly to Claude       | Define coherent business capabilities         |
| Use ambiguous tool names and descriptions              | Provide precise operational semantics         |
| Assume strict tool use establishes authorization       | Enforce independent resource permissions      |
| Allow model-generated tenant or administrator identity | Attach trusted execution context              |
| Resolve arbitrary tool names into Python functions     | Use controlled registration and dispatch      |
| Return raw backend responses                           | Validate and minimize output                  |
| Treat HTTP 200 as complete business success            | Verify business state and response invariants |
| Expose raw exception messages                          | Return structured sanitized errors            |
| Retry every failure automatically                      | Classify failures and operation semantics     |
| Assume timeout means no external effect occurred       | Reconcile ambiguous outcomes                  |
| Generate a new business identity for every attempt     | Preserve logical operation identity           |
| Assume read-only tools have no security risk           | Enforce privacy and resource restrictions     |
| Change tool schemas without compatibility review       | Version and validate contracts                |
| Treat MCP annotations as security enforcement          | Independently establish tool trust            |
| Use model turns as the only execution budget           | Enforce aggregate tool and resource limits    |
| Evaluate only successful invocations                   | Test prohibited and failure scenarios         |
| Embed domain integrations in a generic harness kernel  | Preserve application and runtime boundaries   |

## **41. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                                | Correct engineering reasoning                               |
| ------------------------------------------------------------ | ----------------------------------------------------------- |
| Claude generates incorrectly typed tool arguments            | Use appropriate schema design and strict tool use           |
| Tool arguments satisfy JSON Schema but target another tenant | Apply independent resource authorization                    |
| Model supplies an administrator role in arguments            | Establish identity from trusted infrastructure              |
| Backend returns a successful response for the wrong record   | Validate response identity                                  |
| Backend returns sensitive fields unnecessary for the task    | Apply output minimization                                   |
| Generic API tool exposes excessive functionality             | Prefer narrowly scoped capabilities                         |
| Several applications duplicate integration logic             | Evaluate shared SDK or gateway                              |
| Backend API changes but business capability remains stable   | Use an integration adapter                                  |
| Tool returns an unstructured exception                       | Normalize into a safe error contract                        |
| Read-only tool times out                                     | Consider bounded recovery                                   |
| Financial execution times out                                | Reconcile the authoritative outcome                         |
| Multiple retries create new operation IDs                    | Preserve the same logical business identity                 |
| Tool handler is registered                                   | Still require invocation authorization                      |
| New tool contract introduces a mandatory input               | Evaluate breaking compatibility                             |
| Claude generates several tool requests in one turn           | Enforce aggregate tool-call budgets                         |
| Tool results are returned to Claude                          | Preserve original tool-use correlation                      |
| MCP server provides `outputSchema`                           | Validate successful structured results                      |
| MCP tool advertises itself as read-only                      | Establish trust independently                               |
| Agent reaches `end_turn`                                     | Verify final business acceptance                            |
| Local integration tests pass                                 | Still verify real service, identity and deployment behavior |

### **High-value distinctions**

| Do not confuse                               | Correct distinction                                                        |
| -------------------------------------------- | -------------------------------------------------------------------------- |
| Tool schema and business contract            | Structural validity versus full operational semantics                      |
| Authentication and authorization             | Identity versus permission                                                 |
| Registration and authorization               | Known capability versus permitted invocation                               |
| Tool description and enforcement             | Model guidance versus runtime security                                     |
| Backend success and business success         | Successful integration versus completed business outcome                   |
| Timeout and failure                          | Missing confirmation versus established unsuccessful operation             |
| Tool-use ID and operation ID                 | Protocol correlation versus business consistency                           |
| MCP and agent harness                        | Integration protocol versus governed execution infrastructure              |
| Structured output and structured tool result | Model-generated schema-constrained data versus server-produced result data |
| Unit test success and production readiness   | Local invariant verification versus complete system assurance              |

## **42. Official technical references**

| Reference                                                                                                                                 | Learning purpose                                |
| ----------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------- |
| [Claude tool use overview](https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview?utm_source=chatgpt.com)                 | Tool integration fundamentals                   |
| [Define tools](https://platform.claude.com/docs/en/agents-and-tools/tool-use/define-tools?utm_source=chatgpt.com)                         | Tool schemas, descriptions and examples         |
| [Strict tool use](https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use?utm_source=chatgpt.com)                   | Schema-constrained tool arguments               |
| [Handle tool calls](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls?utm_source=chatgpt.com)               | Tool execution and result correlation           |
| [Tool-use troubleshooting](https://platform.claude.com/docs/en/agents-and-tools/tool-use/troubleshooting-tool-use?utm_source=chatgpt.com) | Common integration failures                     |
| [MCP tools specification — 2025-11-25](https://modelcontextprotocol.io/specification/2025-11-25/server/tools?utm_source=chatgpt.com)      | Tool discovery, invocation and result contracts |
| [JSON Schema](https://json-schema.org/?utm_source=chatgpt.com)                                                                            | Structured data validation                      |

The Claude strict tool-use and tool-result interfaces, together with the specified MCP tool contracts, were checked against official documentation for this lesson.

The banking contracts, error taxonomy, architecture diagrams and project mappings are instructional designs. The 14 local Python scenarios were actually executed; live Claude, MCP and enterprise integrations remain unverified.

## **43. Lesson summary**

**Tool contract**

Define precise business capabilities and their expected inputs and outputs.

**Registration**

Resolve approved capabilities through controlled descriptors and handlers.

**Input validation**

Verify structural and semantic correctness before execution.

**Trusted execution context**

Obtain identity and permissions independently of model arguments.

**Mandatory policy gate**

Enforce resource authorization and operation eligibility.

**Integration adapter**

Isolate model-facing contracts from backend-specific protocols.

**Output validation**

Verify response identity, business invariants and necessary data.

**Error classification**

Distinguish correctable, transient, prohibited and ambiguous outcomes.

**Version compatibility**

Preserve stable contract semantics as integrations evolve.

**MCP interoperability**

Standardize discovery and invocation without weakening security.

**Independent verification**

Test both permitted behavior and prohibited failure paths.

### **Final professional developer decision rule**

**Define capability → Establish typed contracts → Register approved handler → Resolve trusted identity → Validate input → Enforce policy → Apply execution limits → Invoke integration adapter → Validate backend response → Minimize returned data → Normalize errors → Record execution evidence → Independently verify business outcomes.**

The most important principles to retain are:

**Schema validity ≠ business validity.**

**Tool registration ≠ authorization.**

**Tool discovery ≠ trust.**

**Successful retrieval ≠ successful financial operation.**

**MCP interoperability ≠ security enforcement.**

**Model-generated execution requests must always remain inside independently governed integration boundaries.**

## **CCDV-P learning progress**

**Overall curriculum**

# **11/54 · 20.4%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

6/6 completed

**Domain 2 — Production Integration**

1/7 · 14.3%

2.1 — Production Tool Integration and Contract Design

2.2 — Timeouts, Retries, Circuit Breakers and Recovery

2.3 — Rate Limits, Token Throughput, Queues and Backpressure

2.4 — Batch Pipelines, Tenant Quotas and Capacity Planning

2.5 — Remote MCP, Authentication and Tool Contract Versioning

2.6 — Model/Prompt Migration, Platform Parity and Progressive Delivery

2.7 — Production RAG, Agentic Search and Grounding Diagnostics

Progress represents instructional walkthroughs. Lesson 2.1 uses the revised title from our previous lesson; API failure classification and safe fallback will continue into Lesson 2.2.

**Lesson 2.1 complete.**

**Next: Lesson 2.2 — Timeouts, Retries, Circuit Breakers and Recovery.**

We will cover transient versus permanent failures, timeout propagation, exponential backoff, jitter, retry amplification, circuit-breaker states, bulkhead isolation, safe fallback, ambiguous outcomes and fault-injection testing of resilient Claude integrations.
