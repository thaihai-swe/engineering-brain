---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Tool Contracts, Schemas & Execution Boundaries

**CLAUDE ARCHITECT · WEEK 3 · MODULE 1**  
*Tool Registration · Validation · Authorization · MCP Foundations*

---

In Week 1, we learned how Claude communicates through structured messages, content blocks, and token budgets. In Week 2, we designed agent execution loops, tool dispatch, planning, multi-agent coordination, and durable recovery.

Now we enter **Week 3 — Tool Use, MCP & Integration Architecture**.

The foundational engineering challenge of tool integration is:

> **How can a probabilistic model interact with deterministic external software systems without becoming the authority over what those systems are permitted to do?**

The solution begins with carefully designed tool contracts, rigorous schema validation, and strict execution boundaries.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> A tool contract tells Claude what an operation can do and how to request it. A trusted execution layer determines whether, where, and how that operation actually runs.

## Learning Objectives

By the end of this module, you should understand:

1. What a tool is and why autonomous agents require formal tool contracts.
2. The lifecycle of tool discovery, registration, and dispatch.
3. Structuring tool names, descriptions, input schemas, and output contracts.
4. Client-executed tools versus server-executed tools.
5. How `tool_use` and `tool_result` cross an execution boundary.
6. The three layers of validation: structural, semantic, and authorization.
7. Implementing a production-grade tool registry and dispatcher in Python.
8. Tracking tool-result provenance, errors (`is_error: true`), and side effects.
9. Foundational architecture of the Model Context Protocol (MCP).
10. Translating between Claude native tool protocols and MCP JSON-RPC.

---

# Part 1 — What is a Tool?

## 1.1 The Model Boundary

Suppose a user asks:
> What is the current status of order ORD-100?

Claude understands the semantics of orders, shipments, and supply chains. But Claude cannot know the private, real-time status of `ORD-100` unless that information is retrieved from an authoritative system.

A tool is a callable operation exposed to an agent through a structured interface:

| Tool | Capability | Side-Effect Profile |
| :--- | :--- | :--- |
| `get_order_status` | Query order database | Read-only |
| `search_documents` | Semantic search over vector index | Read-only |
| `run_unit_tests` | Execute test suite in Docker sandbox | Ephemeral compute |
| `create_ticket` | Insert support ticket into Jira/Zendesk | Persistent state mutation |
| `send_notification`| Dispatch email or Slack message | External communication |
| `deploy_service` | Trigger Kubernetes deployment pipeline | Consequential production mutation |

## 1.2 Model-Facing Interface vs Actual Execution

```mermaid
flowchart TD
    Claude["Claude Model<br/><i>(Evaluates context & proposes tool_use)</i>"] --> Contract["Tool Contract<br/><i>(Name · Description · Input Schema)</i>"]
    Contract --> Gate["Trusted Policy Gate & Dispatcher<br/><i>(Validate · Authorize · Rate Limit)</i>"]
    Gate --> Backend["Authoritative External System<br/><i>(Database · Microservice · Third-party API)</i>"]
    Backend --> Result["Observation / Tool Result<br/><i>(Sanitized · Formatted · Provenance Linked)</i>"]
    Result --> Claude

```

> [!NOTE]
> The model does not execute code. It emits a structured JSON proposal (`tool_use`). The host application decides whether that operation is authorized, executes it, and feeds the observation back (`tool_result`).

---

# Part 2 — What is a Tool Contract?

A tool contract defines the mutual agreement between caller and execution system:
- **Identifier:** Unique operation name (`name`).
- **Semantic Purpose:** Clear instructions explaining when to use and when *not* to use the tool (`description`).
- **Input Contract:** Strict schema detailing accepted argument types, keys, and constraints (`input_schema`).
- **Output Contract:** Structured shape of the returned result or error payload.
- **Security Context:** Required user permissions, risk classification, and approval requirements.

## 2.1 Anatomy of a Claude Tool Definition

```json
{
  "name": "get_order_status",
  "description": "Retrieve current status of an order by its ID. Use when the user asks about existing shipments. Does not modify or cancel orders.",
  "strict": true,
  "input_schema": {
    "type": "object",
    "properties": {
      "order_id": {
        "type": "string",
        "description": "Exact order identifier, e.g. 'ORD-100'"
      }
    },
    "required": ["order_id"],
    "additionalProperties": false
  }
}

```

Anthropic supports `strict: true` for grammar-constrained generation. When enabled, the model is mathematically constrained to emit arguments that conform to the JSON Schema.

> [!WARNING]
> `strict: true` guarantees structural JSON conformance; it does **not** guarantee that the order exists, that the caller is authorized, or that the arguments are semantically valid.

## 2.2 Input Contracts vs Output Contracts

```mermaid
flowchart LR
    subgraph InContract["Input Contract (Model → Runtime)"]
        direction TB
        I1["Schema: { order_id: string }"]
        I2["Guaranteed via JSON Schema"]
    end

    subgraph OutContract["Output Contract (Runtime → Model)"]
        direction TB
        O1["Data: { order_id, status, updated_at, source }"]
        O2["Normalized by Application Handler"]
    end

    InContract --> Exec["Tool Execution Handler"] --> OutContract

```

---

# Part 3 — Client-Side Tools vs Server-Side Tools

Anthropic distinguishes between two fundamentally different execution patterns:

## 3.1 Client-Executed Tools

Your application code receives `tool_use`, runs the function in your environment, and returns `tool_result`:

```mermaid
sequenceDiagram
    autonumber
    actor App as Application
    participant Claude as Claude Model
    participant Tool as Local/Client Tool

    App->>Claude: POST /v1/messages (messages + tool schemas)
    Claude-->>App: stop_reason: "tool_use"<br/>content: [tool_use(name="get_order_status", input={...})]
    App->>App: Validate arguments & check permissions
    App->>Tool: Execute function locally
    Tool-->>App: Authoritative result
    App->>Claude: POST /v1/messages (history + tool_result)
    Claude-->>App: stop_reason: "end_turn"<br/>content: [text("The order ORD-100 has shipped.")]

```

## 3.2 Server-Executed Tools

Anthropic executes the tool directly on its infrastructure (such as Anthropic-managed Web Search or Code Execution Sandbox):

```mermaid
sequenceDiagram
    autonumber
    actor App as Application
    participant API as Claude API Server
    participant Sandbox as Server-Side Tool / Sandbox

    App->>API: POST /v1/messages (messages + server-tool enabled)
    API->>Sandbox: Execute operation inside Anthropic cloud
    Sandbox-->>API: Observation results
    API->>API: Autoregressive continuation
    API-->>App: Final response (with server_tool_use and output metadata)

```

```python
import os
import anthropic

client = anthropic.Anthropic()

# Server-side tool execution example (Web Search or Bash where supported)
response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=2048,
    messages=[
        {"role": "user", "content": "Search for the latest release notes of Python 3.13."}
    ],
)

```

---

# Part 4 — The Three Validation Layers

```mermaid
flowchart TD
    V1["1. Structural Validation<br/><i>Does the JSON match the schema types and required properties?</i>"] --> V2["2. Semantic Validation<br/><i>Do argument values exist and pass business range checks?</i>"]
    V2 --> V3["3. Authorization Validation<br/><i>Does the current principal possess permission to access this resource?</i>"]
    V3 --> Exec["Authorized Tool Execution"]

```

1. **Structural:** Validated automatically via JSON Schema (`strict: true` or `jsonschema.validate`).
2. **Semantic:** Checked by the tool handler (e.g. verifying that `transfer_amount > 0`).
3. **Authorization:** Enforced by the security policy gate (e.g. checking tenant ID and RBAC scopes).

---

# Part 5 — Python Implementation: Defensive Tool Registry

Here is a complete, production-grade tool contract registry and dispatcher featuring schema validation, tenant authorization, and error containment:

```python
from dataclasses import dataclass, field
import json
import os
from typing import Any, Callable, Dict, List, Optional
import anthropic
import jsonschema

MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

# 1. Authoritative Business Store
INVOICES = {
    "INV-100": {"id": "INV-100", "tenant_id": "tenant-alpha", "amount": 1250.00, "status": "approved"},
    "INV-200": {"id": "INV-200", "tenant_id": "tenant-beta", "amount": 8900.00, "status": "pending"},
}

# 2. Execution Context & Security Principal
@dataclass(frozen=True)
class SecurityContext:
    user_id: str
    tenant_id: str
    scopes: frozenset[str]

# 3. Tool Contract Definition
@dataclass(frozen=True)
class ToolContract:
    name: str
    description: str
    input_schema: Dict[str, Any]
    required_scope: str
    handler: Callable[[SecurityContext, Dict[str, Any]], Any]

def handle_get_invoice(ctx: SecurityContext, args: Dict[str, Any]) -> Dict[str, Any]:
    invoice_id = args["invoice_id"]
    if invoice_id not in INVOICES:
        raise KeyError(f"Invoice '{invoice_id}' not found.")

    invoice = INVOICES[invoice_id]
    # Tenant Isolation Boundary Check
    if invoice["tenant_id"] != ctx.tenant_id:
        raise PermissionError(f"Access denied: invoice belongs to another tenant.")

    return invoice

REGISTRY: Dict[str, ToolContract] = {
    "get_invoice": ToolContract(
        name="get_invoice",
        description="Retrieve invoice details by invoice ID. Access is strictly tenant-scoped.",
        input_schema={
            "type": "object",
            "properties": {"invoice_id": {"type": "string"}},
            "required": ["invoice_id"],
            "additionalProperties": False,
        },
        required_scope="invoices:read",
        handler=handle_get_invoice,
    )
}

# 4. Defensive Dispatcher
def dispatch_tool_call(ctx: SecurityContext, name: str, args: Dict[str, Any]) -> Dict[str, Any]:
    contract = REGISTRY.get(name)
    if not contract:
        raise ValueError(f"Unknown tool: '{name}'")

    # Layer 1: Structural Schema Validation
    jsonschema.validate(instance=args, schema=contract.input_schema)

    # Layer 2: Scope Authorization Check
    if contract.required_scope not in ctx.scopes:
        raise PermissionError(f"Principal lacks required scope '{contract.required_scope}'")

    # Layer 3: Execute Handler (includes Semantic & Tenant validation)
    return contract.handler(ctx, args)

# 5. Agent Orchestrator with Error Containment
def run_invoice_agent(user_query: str, ctx: SecurityContext) -> str:
    client = anthropic.Anthropic()
    messages: List[Dict[str, Any]] = [{"role": "user", "content": user_query}]

    tools_payload = [
        {
            "name": c.name,
            "description": c.description,
            "input_schema": c.input_schema,
        }
        for c in REGISTRY.values()
    ]

    for _ in range(5):
        resp = client.messages.create(
            model=MODEL,
            max_tokens=1024,
            messages=messages,
            tools=tools_payload,
        )

        if resp.stop_reason == "end_turn":
            return "\n".join(b.text for b in resp.content if b.type == "text")

        elif resp.stop_reason == "tool_use":
            messages.append({"role": "assistant", "content": resp.content})
            tool_results = []

            for block in resp.content:
                if block.type == "tool_use":
                    try:
                        result_data = dispatch_tool_call(ctx, block.name, block.input)
                        tool_results.append({
                            "type": "tool_result",
                            "tool_use_id": block.id,
                            "content": json.dumps(result_data),
                            "is_error": False,
                        })
                    except Exception as err:
                        tool_results.append({
                            "type": "tool_result",
                            "tool_use_id": block.id,
                            "content": f"Operation error: {str(err)}",
                            "is_error": True,
                        })

            messages.append({"role": "user", "content": tool_results})

    return "Agent exceeded maximum turns."

# Demonstration
if __name__ == "__main__":
    alice_ctx = SecurityContext(
        user_id="alice",
        tenant_id="tenant-alpha",
        scopes=frozenset({"invoices:read"}),
    )

    # 1. Successful query within tenant
    ans = run_invoice_agent("What is the amount of INV-100?", alice_ctx)
    print("Alice Query 1:\n", ans)

    # 2. Prevent cross-tenant data leak
    ans_denied = run_invoice_agent("What is the amount of INV-200?", alice_ctx)
    print("Alice Query 2 (Cross-Tenant):\n", ans_denied)

```

---

# Part 6 — Model Context Protocol (MCP) Foundations

The **Model Context Protocol (MCP)** is an open standard that decouples models from external integrations. Instead of hardcoding bespoke tool adapters for every database, API, and file system, applications connect to standardized MCP servers via JSON-RPC.

```mermaid
sequenceDiagram
    autonumber
    participant Claude as Claude Model
    participant Host as Agent Host Application
    participant Gate as Policy Gate
    participant Client as MCP Client
    participant Server as MCP Server (e.g. SQLite / GitHub)

    Claude->>Host: tool_use(id="toolu_1", name="get_invoice", input={...})
    Host->>Gate: Evaluate principal authorization & schema
    Gate-->>Host: Allow
    Host->>Client: Request tool execution
    Client->>Server: JSON-RPC: tools/call (name="get_invoice", arguments={...})
    Server-->>Client: JSON-RPC: result (content=[{type: "text", text: "..."}])
    Client-->>Host: Normalized tool observation
    Host->>Claude: tool_result(tool_use_id="toolu_1", content="...")
    Claude-->>Host: Final synthesized response

```

## 6.1 Claude Native Tool Call vs MCP JSON-RPC Mapping

| Claude Messages API Protocol | MCP Standard (JSON-RPC 2.0) |
| :--- | :--- |
| `tools` request parameter | `tools/list` RPC endpoint response |
| `name`, `description`, `input_schema` | Identical schema structure in `tools/list` |
| `tool_use(id, name, input)` | `tools/call` RPC request (`name`, `arguments`) |
| `tool_result(tool_use_id, content, is_error)` | `tools/call` RPC response (`content`, `isError`) |

---

# Module 1 — Knowledge Consolidation

## Ten Principles to Retain

1. **A tool is an interface contract:** Models propose calls; applications execute them.
2. **Descriptions drive tool selection:** Write unambiguous descriptions explaining exact usage and limitations.
3. **`strict: true` enforces structure, not truth:** Schema compliance is only layer 1 of validation.
4. **Enforce three validation layers:** Structural schema $\to$ Semantic business rules $\to$ Authorization scopes.
5. **Client tools vs Server tools:** Client tools execute in your runtime; server tools execute in Anthropic's sandbox.
6. **Error containment via `is_error: true`:** Inform the model gracefully when a tool fails rather than crashing.
7. **Cross-tenant boundaries belong in code:** Never trust a prompt or model parameter to isolate customer data.
8. **Output contracts ensure consistency:** Normalize tool result structures before returning them to Claude.
9. **MCP standardizes tool integration:** Connect to tools via standardized JSON-RPC protocols.
10. **The host application governs the policy gate:** MCP servers provide capabilities; host runtimes enforce security.

## Official Documentation References

- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Handling Tool Calls & Output Schemas](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [Model Context Protocol Specification](https://modelcontextprotocol.io)
- [Anthropic MCP Integration Architecture](https://platform.claude.com/docs/en/build-with-claude/mcp)
