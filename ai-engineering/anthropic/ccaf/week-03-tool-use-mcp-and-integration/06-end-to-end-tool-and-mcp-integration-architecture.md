---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 3 · MODULE 6

# End-to-End Tool & MCP Integration Architecture

Deep Dive · Reference Architecture · Claude · MCP · OAuth · Policy · Reliability

This is the final module of Week 3 — Tool Use, MCP & Integration Architecture.

Across the previous five modules, we've studied individual building blocks. We now need to combine them into a single coherent system.

Imagine building a Claude-powered enterprise architecture assistant.

A user asks:

> Investigate our database connection failures, review the relevant architecture documents, and create an incident ticket if there is sufficient evidence.

The request crosses several architectural boundaries:

- Claude must identify which information it needs.
- The application must expose the correct tools.
- MCP clients must communicate with external servers.
- OAuth credentials must represent authorized access.
- The runtime must validate each operation.
- Evidence must be distinguished from external instructions.
- A ticket must not be duplicated if execution is interrupted.
- Every consequential operation needs an auditable outcome.

Our goal is to design a system in which each component has one clear responsibility.

> The central architectural principle: Claude supplies model-generated decisions; MCP connects external capabilities; the agent runtime owns execution policy, lifecycle, and recovery; and business systems own authoritative outcomes.

Current official documentation confirms this division: client tools are executed by application code, while MCP supplies tool discovery and invocation through a separate protocol. The July 2026 MCP revision uses self-contained requests rather than requiring the legacy initialization handshake. 

Claude Platform Docs+2



## What you'll build conceptually

By the end of this module, you'll have an integrated reference architecture covering tool registration, provider translation, OAuth identity, resource authorization, MCP execution, result validation, auditing, and recovery.

We'll also develop a Python example, examine failure scenarios, and establish production-level acceptance criteria—without quizzes or exam questions.

# Part 1 — Define the system boundaries first

Before writing code, distinguish the responsibilities of the components.

## 1.1 Five architectural layers

```mermaid
flowchart TD
    L1["1. Application Layer<br/>(User requests · authentication · experience)"]
    L2["2. Agent Runtime<br/>(Lifecycle · context · budgets · policy · recovery)"]
    L3["3. Model Provider Adapter<br/>(Claude messages · tool_use · stop reasons)"]
    L4["4. Integration Layer<br/>(Tool registry · MCP clients · result normalization)"]
    L5["5. Business Systems<br/>(Authoritative data · durable business effects)"]

    L1 --> L2
    L2 <--> L3
    L2 --> L4
    L4 <--> L5

```

There are two important qualifications.

First, the provider adapter isn't necessarily a separate network service. It can be a Python class inside the runtime.

Second, an MCP server can wrap a business system without owning its authoritative records. An invoice MCP server might call an order-management API, but the order-management system remains the source of truth.

## 1.2 Ownership matrix

| Responsibility                              | Owner                                  |
| ------------------------------------------- | -------------------------------------- |
| Authenticate the user                       | Application identity layer             |
| Understand the task and propose actions     | Claude                                 |
| Define available tool contracts             | Tool registry and integration adapters |
| Select tools exposed for this run           | Agent runtime                          |
| Decide whether an action is permitted       | Trusted policy engine                  |
| Convert Claude calls to internal operations | Claude provider adapter                |
| Communicate with MCP servers                | MCP client adapter                     |
| Verify downstream permissions               | MCP server and business service        |
| Record operation attempts and results       | Durable execution layer                |
| Decide whether the run is complete          | Agent runtime and business validator   |

The ownership boundaries should remain stable even if you later replace Claude, change the MCP transport, or add more tool servers.

## 1.3 The complete reference architecture

```mermaid
flowchart TD
    User["Authenticated User"] --> App["Application API"]
    App --> Runtime["Agent Runtime"]
    
    subgraph Agent Runtime
        ModelAdapt["Model Adapter"] <--> ClaudeAPI["Claude Messages API"]
        Registry["Tool Registry & Policy Gate"]
        Dispatcher["Tool Dispatch Adapter"]
        Ledger["Durable Execution Ledger"]
        Validator["Result Validator"]
    end
    
    Dispatcher --> LocalTool["Local Python Tool / Direct Service Adapter"]
    Dispatcher --> MCPMgr["MCP Client Manager"]
    
    subgraph External Systems
        MCPMgr --> RepoMCP["Repository MCP Server"] --> Repo[("Repository")]
        MCPMgr --> MonMCP["Monitoring MCP Server"] --> MonData[("Monitoring Data")]
        MCPMgr --> TicketMCP["Ticket MCP Server"] --> TicketSys[("Ticket System")]
    end

```

This is the architecture we'll develop throughout the lesson.

# Part 2 — The end-to-end execution sequence

Let's follow the user's request through the complete system.

## 2.1 Request scenario

The user asks:

> Investigate why database connection acquisition is timing out. Review configuration and deployment information, and create an incident ticket if the evidence supports it.

Assume the system has three approved capabilities:

| Tool              | Backing integration   | Effect           |
| ----------------- | --------------------- | ---------------- |
| `list_documents`  | Repository MCP server | Read-only        |
| `read_document`   | Repository MCP server | Read-only        |
| `create_incident` | Ticket MCP server     | Persistent write |

We will distinguish investigation from ticket creation because their execution risk is different.

## 2.2 Complete sequence diagram

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant App as Application API
    participant Runtime as Agent Runtime
    participant Claude as Claude
    participant Gate as Policy Gate
    participant Client as MCP Client
    participant Server as MCP Server
    participant Biz as Business System
    participant Store as Durable Store

    User->>App: Request architecture review
    App->>Runtime: Start investigation run
    Runtime->>Claude: Messages API with registered tools
    Claude-->>Runtime: tool_use(read_document)
    Runtime->>Gate: Authorize tool & arguments
    Gate-->>Runtime: Approved
    Runtime->>Client: dispatch_mcp_tool(read_document)
    Client->>Server: tools/call(read_document)
    Server->>Biz: Read document content
    Biz-->>Server: db-config payload
    Server-->>Client: CallToolResult
    Client-->>Runtime: Normalized result
    Runtime->>Claude: tool_result
    
    Claude-->>Runtime: tool_use(create_incident)
    Runtime->>Gate: Authorize consequential operation
    Gate-->>Runtime: Approval verified
    Runtime->>Store: Register operation (prepared)
    Runtime->>Store: Mark submitted
    Runtime->>Client: dispatch_mcp_tool(create_incident)
    Client->>Server: tools/call(create_incident)
    Server->>Biz: Idempotent incident creation
    Biz-->>Server: Incident INC-100
    Server-->>Client: Confirmed result
    Client-->>Runtime: Normalized outcome
    Runtime->>Store: Commit operation outcome (completed)
    Runtime->>Claude: tool_result(INC-100)
    
    Claude-->>Runtime: Final explanation
    Runtime->>Runtime: Validate completion & goal satisfaction
    Runtime->>Runtime: Mark run completed
    Runtime-->>App: Findings and incident reference
    App-->>User: Completed review report

```

This diagram intentionally makes authorization, persistence, and approval visible.

Those steps are not delegated to Claude's private reasoning.

## 2.3 What happens when something fails?

If reading a document fails, the runtime may supply an error result to Claude and allow the investigation to continue.

If incident creation times out after submission, the runtime must not assume the incident was not created.

Instead, it uses the stable operation identity to reconcile the actual business outcome.

These behaviors reflect different tool-effect classes.

# Part 3 — Reconcile the Week 3 modules

| Week 3 module               | What it contributes                                           |
| --------------------------- | ------------------------------------------------------------- |
| Module 1 — Tool Contracts   | Names, schemas, registration and dispatch                     |
| Module 2 — MCP Architecture | Host/client/server roles, protocol versions and transports    |
| Module 3 — MCP Primitives   | Tools, resources, prompts, typed results and discovery        |
| Module 4 — Security         | OAuth, identity, authorization, trust boundaries and approval |
| Module 5 — Reliability      | Timeouts, retries, circuit breakers, caching and recovery     |
| Module 6 — Integration      | A coherent design that enforces all of these together         |

Each concern should appear as an explicit component or contract.

A design that implements tool discovery without security is incomplete.

A design that implements authentication but cannot recover an uncertain write is also incomplete.

And an application that logs all MCP exchanges but cannot correlate them to the original run and business operation will be difficult to debug.

# Part 4 — Design the contracts before implementation

A robust integration needs more than the schema sent to Claude.

It needs an internal capability contract.

## 4.1 Model-facing versus runtime-facing fields

For `read_document`, Claude might receive:

```json
{
  "name": "read_document",
  "description": "Read an authorized architecture document.",
  "input_schema": {
    "type": "object",
    "properties": {
      "document_id": {
        "type": "string"
      }
    },
    "required": ["document_id"],
    "additionalProperties": false
  }
}

```

The internal runtime also needs to know:

```json
{
  "capability_id": "repository.read_document",
  "server_id": "repository-mcp",
  "mcp_tool_name": "read_document",
  "effect": "read",
  "required_scope": "architecture:read",
  "approval_required": false,
  "max_result_bytes": 16000,
  "timeout_seconds": 10,
  "version": "1.0"
}

```

The second object is application-defined metadata, not an MCP schema.

It represents what the runtime trusts about a capability after reviewing and registering it.

## 4.2 Why two contracts?

The model-facing contract helps Claude choose an operation and supply structured arguments.

The runtime-facing contract governs:

- Where the operation is dispatched.
- What authorization is needed.
- Whether it has side effects.
- Whether it requires approval.
- How long it may execute.
- How results are validated.
- What happens after failure.

Claude should never be able to change those operational properties by generating new arguments.

## 4.3 Python capability definitions

```python
# contracts.py
from dataclasses import dataclass
from typing import Any, Dict, FrozenSet

@dataclass(frozen=True)
class Principal:
    subject: str
    tenant_id: str
    scopes: FrozenSet[str]

@dataclass(frozen=True)
class Capability:
    public_name: str
    server_id: str
    remote_name: str
    description: str
    input_schema: Dict[str, Any]
    output_schema: Dict[str, Any]
    required_scope: str
    effect: str
    approval_required: bool = False

@dataclass(frozen=True)
class ToolRequest:
    call_id: str
    name: str
    arguments: Dict[str, Any]

@dataclass(frozen=True)
class ToolResult:
    call_id: str
    content: str
    is_error: bool = False

```

`public_name` is the name exposed to Claude.

`remote_name` is the actual MCP tool name.

This distinction helps when multiple MCP servers expose similarly named operations.

## 4.4 Register an approved capability

```python
# registry.py
from contracts import Capability

READ_DOCUMENT = Capability(
    public_name="repository_read_document",
    server_id="repository-mcp",
    remote_name="read_document",
    description=(
        "Read an authorized architecture document "
        "by its exact document ID. This tool is read-only."
    ),
    input_schema={
        "type": "object",
        "properties": {
            "document_id": {
                "type": "string",
            }
        },
        "required": ["document_id"],
        "additionalProperties": False,
    },
    output_schema={
        "type": "object",
        "properties": {
            "document_id": {"type": "string"},
            "content": {"type": "string"},
        },
        "required": ["document_id", "content"],
        "additionalProperties": False,
    },
    required_scope="architecture:read",
    effect="read",
)

REGISTRY: dict[str, Capability] = {
    READ_DOCUMENT.public_name: READ_DOCUMENT,
}

def claude_tool_definitions() -> list[dict]:
    """Export model-facing tool definitions for Claude's Messages API."""
    return [
        {
            "name": cap.public_name,
            "description": cap.description,
            "input_schema": cap.input_schema,
        }
        for cap in REGISTRY.values()
    ]

```

This creates the effective model-facing tools from a trusted registry.

For a production system, the registry should be pinned per run or controlled by an explicit compatibility policy. A live change in a server's advertised schema must not silently change an in-progress run's authority.

# Part 5 — Tool discovery and registration are different

We studied MCP discovery in Module 3. Now we need to integrate it into a trusted registry.

## 5.1 Three separate collections

A production host should conceptually distinguish:

$$\text{Discovered} \supseteq \text{Approved} \supseteq \text{Exposed}$$

For example:

| Discovered MCP tool | Approved by host   | Exposed in current run |
| ------------------- | ------------------ | ---------------------- |
| `read_document`     | Yes                | Yes                    |
| `search_documents`  | Yes                | Maybe                  |
| `delete_document`   | No                 | No                     |
| `create_incident`   | Yes, with approval | Only when appropriate  |

A tool being discoverable doesn't mean the host accepts its semantics.

Likewise, a tool being generally approved doesn't mean every user can execute it.

## 5.2 The discovery verification process

```mermaid
flowchart TD
    Discovery["MCP tools/list"] --> Discovered["Discovered definitions"]
    Discovered --> Match["Match approved server and tool identity"]
    Match --> Schema["Validate schema compatibility"]
    Schema --> Contract["Check trusted registry contract"]
    Contract --> Perms["Resolve caller and run permissions"]
    Perms --> Visible["Select model-visible tools"]
    Visible --> Pin["Pin effective catalog for run"]

```

At this stage, the runtime should record which server and tool contract it selected.

For important runs, a digest of the effective catalog can help diagnose schema drift later.

The current MCP specification allows tool listings to vary according to the request's authorization and recommends deterministic ordering for stable caching. It also supports pagination and cache hints. 

## 5.3 Discover and verify with Python

The SDK can retrieve tool metadata:

```python
async def verify_remote_tools(mcp_client, registry):
    """Verify that discovered MCP capabilities match approved contracts exactly."""
    listing = await mcp_client.list_tools()
    discovered = {
        tool.name: tool
        for tool in listing.tools
    }
    for capability in registry.values():
        remote = discovered.get(capability.remote_name)
        if remote is None:
            raise RuntimeError(
                f"Required MCP capability '{capability.remote_name}' unavailable"
            )
        if remote.input_schema != capability.input_schema:
            raise RuntimeError(
                f"Tool schema for '{capability.remote_name}' differs from approved contract"
            )
    return discovered

```

This intentionally uses strict equality as a conservative compatibility rule.

In practice, generated schemas may contain harmless differences in descriptions, defaults, or formatting. A mature registry can use a documented compatibility policy rather than requiring exact equality.

That compatibility policy must remain deterministic and security-aware.

Also, this example assumes one MCP server. With multiple servers, check each capability against the correct server's discovered catalog, not one global unqualified tool-name dictionary.

# Part 6 — OAuth identity and the two policy gates

Module 4 established why authentication, authorization, and business approval are separate.

Now we'll place those checks in the end-to-end design.

## 6.1 Identity travels outside model-generated arguments

The authenticated user might have:

```python
principal = Principal(    subject="user-123",    tenant_id="tenant-A",    scopes=frozenset({        "architecture:read"    }),)

```

This identity is constructed by trusted authentication code.

Claude should not be asked to supply `subject` or `tenant_id` as proof of identity.

The model may propose:

```json
{
  "document_id": "db-config"
}

```

But the execution layer independently determines whether that document is accessible under the caller's permissions.

## 6.2 Host policy gate

The host first enforces run-level restrictions.

```python
# policy.py
import jsonschema
from contracts import Capability, Principal, ToolRequest
from registry import REGISTRY

class PolicyDenied(Exception):
    pass

def authorize_host_request(
    principal: Principal,
    request: ToolRequest,
) -> Capability:
    capability = REGISTRY.get(request.name)
    if capability is None:
        raise PolicyDenied("Tool is not registered")
    if capability.required_scope not in principal.scopes:
        raise PolicyDenied("Required scope is missing")
    if capability.approval_required:
        raise PolicyDenied("Human approval required before execution")
    try:
        jsonschema.validate(
            instance=request.arguments,
            schema=capability.input_schema,
        )
    except jsonschema.ValidationError as exc:
        raise PolicyDenied(f"Invalid tool arguments: {exc.message}") from exc
    return capability

```

This is deliberately fail-closed.

It rejects an unknown tool and a missing scope.

For the demonstration, approval-required actions are rejected rather than silently queued.

A complete implementation would create a durable pending approval record and resume only after verifying authorization for the exact action.

## 6.3 MCP server policy gate

The MCP server must independently enforce security.

For a remote HTTP server, that includes validating the caller's bearer token according to the supported authorization model.

The MCP specification treats the protected server as an OAuth resource server. A valid token must be intended for that resource; possessing a token for a different service is not sufficient. 

The server must also perform domain checks such as document or tenant ownership.

Consider a fictional repository server:

```python
def read_authorized_document(
    principal: Principal,
    document_id: str,
    documents: dict,
):
    document = documents.get(document_id)
    if document is None:
        raise LookupError("Document unavailable")
    if document["tenant_id"] != principal.tenant_id:
        raise PolicyDenied("Document unavailable: cross-tenant access prohibited")
    if "architecture:read" not in principal.scopes:
        raise PolicyDenied("Document unavailable: insufficient scope")
    return {
        "document_id": document_id,
        "content": document["content"],
    }

```

This helper models server-side resource authorization.

Its `principal` must come from verified server-side authentication context, not a parameter generated by Claude or blindly forwarded by an untrusted host.

## 6.4 Why both gates?

The host knows the agent run's purpose, budgets, and approved capabilities.

The server knows authoritative resource ownership and domain policy.

The host may deny a request because it is outside the current investigation.

The server may deny the same request because the user doesn't own the requested document.

Neither layer should rely on the other as its only protection.

# Part 7 — Python: implement a minimal MCP server

Now let's implement the server side.

We'll first use an in-process teaching environment so we can test the full protocol without setting up OAuth infrastructure.

The server contains only fictional, non-sensitive data.

A production HTTP version must obtain the caller's identity from validated credentials and enforce document access independently. We will not simulate OAuth by passing a model-generated `tenant_id` argument.

## 7.1 Python environment

The current MCP Python SDK v2 requires Python 3.11 or newer.

```bash
python -m pip install "mcp[cli]" anthropic jsonschema

```

Set the model and API key for the later Claude example:

```bash
export ANTHROPIC_API_KEY="your-api-key"
export CLAUDE_MODEL="your-available-model-id"

```

The current SDK documents `MCPServer` for tool registration and `Client` for tool invocation, with in-process, stdio, and Streamable HTTP transports. 

MCP Python SDK+1



## 7.2 Create `server.py`

```python
# server.py
from mcp.server import MCPServer

mcp = MCPServer("ArchitectureRepository")

# Fictional, non-sensitive demo records.
DOCUMENTS = {
    "db-config": (
        "PostgreSQL pool maximum is 20 per replica. "
        "Connection acquisition timeout is 5 seconds."
    ),
    "deployment": (
        "Four application replicas are deployed."
    ),
    "reliability-policy": (
        "Database connections must use bounded "
        "acquisition timeouts and verified release."
    ),
}

@mcp.tool()
def read_document(document_id: str) -> dict:
    """Read one architecture document by its exact ID.
    This tool is read-only. It does not modify any
    repository or business record.
    """
    if document_id not in DOCUMENTS:
        raise ValueError(f"Document unavailable: {document_id}")
    return {
        "document_id": document_id,
        "content": DOCUMENTS[document_id],
    }

```

The SDK registers `read_document` and derives its schema from the Python type annotation.

The server's `read_document` function owns the domain operation.

The host will remain responsible for choosing when it may be invoked.

## 7.3 In-process client connection

We can connect without starting a network server.

```python
from mcp import Client
from server import mcp

async with Client(mcp) as mcp_client:
    result = await mcp_client.call_tool(
        "read_document",
        {"document_id": "db-config"},
    )
    print("In-process result:", result.structured_content)

```

Here, MCP still provides the client/server tool interface, but there is no remote authentication boundary.

This is appropriate for protocol and dispatcher testing.

It must not be confused with a production HTTP server configured with OAuth.

# Part 8 — Python: implement the MCP dispatch adapter

We need a component that converts an authorized internal request into an MCP invocation and validates the result.

## 8.1 Separate policy from transport

Our dispatcher should not assume that a successful `tools/call` response proves a valid tool result.

It must check:

1. Tool authorization.
2. Input schema.
3. MCP tool error status.
4. Structured output.
5. Output schema.
6. Output-size limit.

## 8.2 Implement the dispatcher

```python
# dispatcher.py
import json
import jsonschema
from contracts import (
    Principal,
    ToolRequest,
    ToolResult,
)
from policy import (
    authorize_host_request,
    PolicyDenied,
)

MAX_RESULT_BYTES = 16_000

async def dispatch_mcp_tool(
    mcp_client,
    principal: Principal,
    request: ToolRequest,
) -> ToolResult:
    try:
        capability = authorize_host_request(
            principal,
            request,
        )
        if capability.server_id != "repository-mcp":
            raise PolicyDenied("Unexpected MCP server")

        result = await mcp_client.call_tool(
            capability.remote_name,
            request.arguments,
        )

        if hasattr(result, "is_error") and result.is_error:
            return ToolResult(
                call_id=request.call_id,
                content=str(result.content),
                is_error=True,
            )

        content_data = (
            result.structured_content
            if hasattr(result, "structured_content") and result.structured_content
            else result.content
        )

        # Output schema validation
        if isinstance(content_data, dict):
            jsonschema.validate(
                instance=content_data,
                schema=capability.output_schema,
            )

        serialized = json.dumps(content_data) if isinstance(content_data, (dict, list)) else str(content_data)
        if len(serialized) > MAX_RESULT_BYTES:
            return ToolResult(
                call_id=request.call_id,
                content="Error: Result exceeded maximum permitted byte limit",
                is_error=True,
            )

        return ToolResult(
            call_id=request.call_id,
            content=serialized,
            is_error=False,
        )

    except PolicyDenied as pd:
        return ToolResult(
            call_id=request.call_id,
            content=f"Policy Denied: {str(pd)}",
            is_error=True,
        )
    except Exception as exc:
        return ToolResult(
            call_id=request.call_id,
            content=f"Execution Error: {str(exc)}",
            is_error=True,
        )

```

The adapter treats invalid or missing output as an error.

It doesn't ask Claude whether the result is structurally valid.

That validation belongs to trusted code.

## 8.3 Distinguish expected errors from uncertain transport outcomes

Notice what the dispatcher does not catch: arbitrary MCP client exceptions and cancellation.

This is intentional.

A transport timeout may indicate that the request's outcome is uncertain. For our read-only tool, a bounded retry could be appropriate.

For a side-effecting tool, the same exception would require reconciliation before another submission.

A production dispatcher should translate known SDK exceptions into an explicit failure taxonomy, for example:

```python
class IntegrationFailure(Exception):
    pass

class TransportUnavailable(IntegrationFailure):
    pass

class ProtocolIncompatible(IntegrationFailure):
    pass

class ExternalOutcomeUnknown(IntegrationFailure):
    pass

```

Do not collapse these into one generic error that the model is expected to resolve.

## 8.4 Test the policy boundary without Claude

```python
# test_dispatcher.py
import asyncio
from mcp import Client
from server import mcp
from contracts import Principal, ToolRequest
from dispatcher import dispatch_mcp_tool

async def main():
    principal = Principal(
        subject="user-123",
        tenant_id="demo",
        scopes=frozenset({
            "architecture:read"
        }),
    )
    async with Client(mcp) as client:
        # Test 1: Allowed request executes successfully
        allowed = await dispatch_mcp_tool(
            client,
            principal,
            ToolRequest(
                call_id="call-1",
                name="repository_read_document",
                arguments={"document_id": "db-config"},
            ),
        )
        assert not allowed.is_error
        assert "PostgreSQL" in allowed.content

        # Test 2: Unregistered tool request is denied
        denied = await dispatch_mcp_tool(
            client,
            principal,
            ToolRequest(
                call_id="call-2",
                name="unknown_tool",
                arguments={},
            ),
        )
        assert denied.is_error
        assert "Policy Denied" in denied.content

if __name__ == "__main__":
    asyncio.run(main())

```

This test verifies that an unregistered operation cannot reach the MCP handler.

The test is independent of Claude's tool-selection behavior.

Security invariants should be testable even if the model makes the worst possible action proposal.

# Part 9 — Python: integrate Claude with the MCP dispatcher

We can now construct the model-facing execution loop.

This completes the core path:

```text
User
  → Claude
  → tool_use
  → policy gate
  → MCP tools/call
  → validated result
  → tool_result
  → Claude continuation

```

## 9.1 Implement the Claude adapter

```python
# claude_host.py
import asyncio
import os
import anthropic
from mcp import Client
from server import mcp
from registry import claude_tool_definitions
from contracts import Principal, ToolRequest
from dispatcher import dispatch_mcp_tool

async def run_investigation(
    goal: str,
    principal: Principal,
    max_model_calls: int = 6,
) -> str:
    claude = anthropic.AsyncAnthropic(
        max_retries=0,
        timeout=30.0,
    )
    messages = [
        {
            "role": "user",
            "content": goal,
        }
    ]
    tools = claude_tool_definitions()

    async with Client(mcp) as mcp_client:
        for iteration in range(max_model_calls):
            response = await claude.messages.create(
                model="claude-3-7-sonnet-20250219",
                max_tokens=1024,
                tools=tools,
                messages=messages,
            )

            if response.stop_reason != "tool_use":
                text_blocks = [b.text for b in response.content if hasattr(b, "text")]
                return "\n".join(text_blocks)

            # Append assistant message with tool calls
            messages.append({"role": "assistant", "content": response.content})

            tool_use_blocks = [b for b in response.content if b.type == "tool_use"]
            tool_results = []

            for call in tool_use_blocks:
                request = ToolRequest(
                    call_id=call.id,
                    name=call.name,
                    arguments=call.input,
                )
                result = await dispatch_mcp_tool(
                    mcp_client,
                    principal,
                    request,
                )
                tool_results.append({
                    "type": "tool_result",
                    "tool_use_id": result.call_id,
                    "content": result.content,
                    "is_error": result.is_error,
                })

            messages.append({"role": "user", "content": tool_results})

        raise RuntimeError("Agent exceeded maximum allowed model iterations")

if __name__ == "__main__":
    test_principal = Principal(
        subject="reviewer-01",
        tenant_id="tenant-prod",
        scopes=frozenset({"architecture:read"}),
    )
    result = asyncio.run(
        run_investigation(
            "Review the database connection pool settings from db-config.",
            test_principal,
        )
    )
    print("Investigation Result:\n", result)

```

## 9.2 What the complete example demonstrates

This example has four important properties.

First, Claude selects the tool. Its `tool_use` response identifies the operation and arguments it proposes.

Second, the runtime enforces policy. A tool call does not execute merely because the model generated it.

Third, MCP supplies the integration. The host converts its internal operation into an MCP `tools/call` request.

Fourth, the result returns through the correct Claude protocol. The assistant's original tool-use content is retained, followed by a user message containing the matching `tool_result`.

This matches Anthropic's client-tool continuation contract. 

Claude Platform Docs



## 9.3 Why the original assistant content matters

An assistant response may contain explanatory text, tool-use blocks, and other protocol-relevant content.

The runtime must not flatten those into a plain string and discard the tool-use IDs.

The proper continuation preserves the model's original content structure.

For multiple tool calls, every requested client tool must receive a corresponding result, even if a particular operation is denied or skipped.

The tool-use ID links the model request with its observation.

## 9.4 Completion is still application-owned

Our example returns when Claude reports `end_turn`.

That means the model's turn finished.

It does not prove that every claim is supported by evidence or that the investigation's acceptance criteria were satisfied.

For an important business workflow, validate the final result separately.

For example, a complete investigation might require:

- At least one source document was retrieved.
- The result identifies its evidence.
- Unsupported claims are labeled as hypotheses.
- Required coverage areas were addressed.
- Any missing evidence is disclosed.

These checks can be performed by deterministic code where possible and by bounded review mechanisms where semantic judgment is necessary.

## 9.5 What still needs hardening?

The working demonstration deliberately omits several production features.

The most important are:

- OAuth-protected remote MCP transport.
- Server-side tenant authorization.
- Durable message and operation persistence.
- Total time and token budgets.
- Structured telemetry.
- Explicit API and transport error classification.
- Cancellation and recovery.
- Human approval for protected operations.

The next sections show how those fit into the architecture.

# Part 10 — OAuth and identity in production

Our local example connects to an in-process server.

A real organization would normally connect to remote MCP services through an authenticated transport.

## 10.1 Production identity flow

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant Host as Agent Host
    participant Auth as Identity / OAuth Server
    participant Server as Protected MCP Server
    participant Biz as Business System

    User->>Host: Authenticate and request investigation
    Host->>Auth: Obtain authorized accessToken for MCP resource
    Auth-->>Host: Access token
    Host->>Server: tools/call + bearer token
    Server->>Server: Verify signature, issuer, audience, expiry
    Server->>Server: Check scopes and resource ownership
    Server->>Biz: Authorized business operation
    Biz-->>Server: Authoritative result
    Server-->>Host: MCP result
    Host-->>User: Final findings report

```

The access token must be intended for the protected MCP resource.

The server must validate the token, then enforce its own permissions.

A tool argument such as `"tenant_id": "admin"` must not become an authenticated identity.

## 10.2 Three identities to preserve

A production runtime may distinguish:

| Identity           | Meaning                                                |
| ------------------ | ------------------------------------------------------ |
| User principal     | Person who requested the work                          |
| Agent run identity | Logical execution acting on the user's behalf          |
| Service credential | Credential used to communicate with an external system |

They may be correlated, but they must not be conflated.

The service credential may have technical access broader than the current user's business permissions.

If so, the host and MCP server must enforce the narrower effective authority.

A useful invariant is:

$$P_{\text{effective}} \subseteq P_{\text{user}}$$

The actual policy may further restrict the user's authority by run purpose, tool effect, resource scope, and approval state.

## 10.3 Never forward arbitrary credentials

A token for the MCP server must not automatically be forwarded to another downstream API.

That would risk token passthrough and confused-deputy failures.

Use a properly issued downstream credential when required.

In a remote MCP deployment, the Python SDK offers authentication integration points; production token verification and tenant authorization still require appropriate application configuration. 

## 10.4 Why server-side authorization is mandatory

Suppose the host's policy has a bug.

The model requests a document belonging to tenant B on behalf of a tenant-A user.

The MCP server should still refuse it.

This defense-in-depth property is essential for sensitive enterprise systems.

A host-level allowlist limits the actions the agent is permitted to propose and execute.

A server-level policy protects the underlying business resource even if the host misbehaves.

# Part 11 — Extend the architecture for persistent writes

So far, our integration handles read-only documents.

Now let's introduce `create_incident`.

This action changes the external world.

It requires a stronger execution contract.

## 11.1 Write-operation metadata

A registered capability might include:

```json
{
  "capability_id": "ticket.create_incident",
  "effect": "write",
  "approval_required": true,
  "required_scope": "incident:create",
  "idempotency": {
    "supported": true,
    "key_field": "operation_id"
  }
}

```

These are trusted internal fields.

They should not be generated or modified by Claude.

## 11.2 Business operation identity

Suppose the model proposes:

```json
{
  "title": "Database connection acquisition failures",
  "severity": "high"
}

```

The runtime allocates a durable operation identity:

```text
run-100:create-incident:1

```

This ID should remain stable across retries of that same logical operation.

If the user requests a second distinct incident, the second operation must have a different ID.

## 11.3 Exactly-once effect versus exactly-once delivery

Network protocols generally cannot guarantee that an external effect occurs exactly once merely by retrying requests.

Instead, an application can aim for an effectively-once business outcome using:

- Stable operation identifiers.
- Durable intent records.
- Idempotency enforcement by the destination.
- Reconciliation of uncertain outcomes.
- Atomic local state transitions.
- Worker-ownership fencing where necessary.

These mechanisms were covered in Week 2, Module 6, and remain equally important when the tool transport is MCP.

# Part 12 — Python: durable operation tracking

We'll use SQLite to illustrate the operation ledger.

The ledger is deliberately independent of Claude and MCP. This is important because recovery must work even when the model or MCP server is unavailable.

## 12.1 Define the ledger

```python
# ledger.py
import json
import sqlite3

DB_PATH = "agent_operations.db"

def initialize_ledger():
    with sqlite3.connect(DB_PATH) as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS operations (
                operation_id TEXT PRIMARY KEY,
                run_id TEXT NOT NULL,
                tool_name TEXT NOT NULL,
                arguments_json TEXT NOT NULL,
                status TEXT NOT NULL,
                result_json TEXT
            )
        """)

def register_operation(
    operation_id: str,
    run_id: str,
    tool_name: str,
    arguments: dict,
):
    encoded = json.dumps(arguments, sort_keys=True)
    with sqlite3.connect(DB_PATH) as conn:
        conn.execute("""
            INSERT OR IGNORE INTO operations
            (operation_id, run_id, tool_name, arguments_json, status, result_json)
            VALUES (?, ?, ?, ?, 'prepared', NULL)
        """, (operation_id, run_id, tool_name, encoded))

```

This ensures the operation ID cannot silently be reused for a different payload.

However, the ledger alone does not prevent a remote service from executing the operation twice.

The destination must support idempotency, reconciliation, or an equivalent verified mechanism.

## 12.2 Record operation transitions

```python
def get_operation(operation_id: str):
    with sqlite3.connect(DB_PATH) as conn:
        row = conn.execute("""
            SELECT status, result_json
            FROM operations
            WHERE operation_id = ?
        """, (operation_id,)).fetchone()
    return row

def mark_submitted(operation_id: str):
    with sqlite3.connect(DB_PATH) as conn:
        cursor = conn.execute("""
            UPDATE operations
            SET status = 'submitted'
            WHERE operation_id = ?
              AND status = 'prepared'
        """, (operation_id,))
        if cursor.rowcount != 1:
            raise RuntimeError("Invalid operation transition: must be 'prepared' to submit")

def mark_completed(
    operation_id: str,
    result: dict,
):
    encoded = json.dumps(result, sort_keys=True)
    with sqlite3.connect(DB_PATH) as conn:
        cursor = conn.execute("""
            UPDATE operations
            SET status = 'completed',
                result_json = ?
            WHERE operation_id = ?
              AND status = 'submitted'
        """, (encoded, operation_id))
        if cursor.rowcount != 1:
            raise RuntimeError("Invalid operation transition: must be 'submitted' to complete")

```

The ledger enforces some important transition rules.

But it does not yet implement distributed worker leases, fencing, authenticated ownership, approval records, or a complete journal.

It is an educational component for understanding durable operation identity.

## 12.3 Reconciliation flow

```mermaid
flowchart TD
    State{"Operation state"}
    State -- "Completed" --> ReturnSaved["Return saved result"]
    State -- "Prepared" --> Revalidate["Revalidate before submission"]
    State -- "Submitted or unknown" --> QueryDest["Query authoritative destination"]
    QueryDest --> Found{"Existing effect found?"}
    Found -- "Yes" --> CommitResult["Commit authoritative result"]
    Found -- "No or uncertain" --> Idemp{"Verified idempotency?"}
    Idemp -- "Yes" --> Retry["Retry with same operation ID"]
    Idemp -- "No" --> Escalate["Suspend and escalate to human"]

```

One nuance matters: an authoritative query returning "not found" does not necessarily prove a previously submitted request cannot still commit.

The destination's consistency and idempotency contract determine whether resubmission is safe.

## 12.4 Avoid automatic retries for uncertain writes

A useful execution policy is:

| Operation class           | Default behavior after unknown outcome    |
| ------------------------- | ----------------------------------------- |
| Read-only                 | Bounded retry when safe                   |
| Idempotent write          | Reconcile or retry with same key          |
| Non-idempotent write      | Suspend and reconcile                     |
| Financial transaction     | Require authoritative status verification |
| Approval-protected action | Preserve approval binding and reconcile   |
| Long-running remote job   | Recover using durable job handle          |

This is why an MCP integration kernel needs operation metadata beyond the model-facing JSON Schema.

# Part 13 — Observability across all layers

An integrated agent runtime can be difficult to debug if every component logs independently.

Suppose the user reports:

> The assistant created two incidents for one request.

You need to reconstruct what happened.

Was Claude asked twice? Did the runtime repeat a tool call? Did an MCP client retry a transport error? Did two workers run concurrently? Did the ticket service ignore the idempotency key?

To answer, preserve correlated execution identifiers.

## 13.1 The identity hierarchy

```mermaid
flowchart TD
    Run["Run R-100"] --> Model["Model Call M-1"]
    Model --> ToolUse["Claude tool_use.id = toolu_A"]
    ToolUse --> Op["Internal Operation OP-1"]
    Op --> Req1["MCP Request ID 17 (Attempt 1)"]
    Op --> Req2["MCP Request ID 18 (Attempt 2, if safely retried)"]

```

These identities have different meanings.

| Identity              | Purpose                                              |
| --------------------- | ---------------------------------------------------- |
| Run ID                | Correlate one logical user task                      |
| Model-call ID         | Correlate one Claude invocation                      |
| Claude tool-use ID    | Match the model request with its model-facing result |
| Internal operation ID | Track the logical tool operation and side effects    |
| MCP request ID        | Correlate one protocol request and response          |
| Attempt number        | Track physical retries                               |
| Trace ID              | Connect telemetry across services                    |

An MCP request ID is not automatically an idempotency key.

Two MCP requests can represent attempts to complete the same logical operation.

## 13.2 Structured logging

A log event might look like:

```json
{
  "event": "tool_operation_completed",
  "run_id": "R-100",
  "tool_use_id": "toolu_A",
  "operation_id": "OP-1",
  "server_id": "repository-mcp",
  "tool_name": "read_document",
  "attempt": 1,
  "duration_ms": 184,
  "status": "completed"
}

```

The example is illustrative.

A production log must avoid recording credentials or sensitive document contents unnecessarily.

Also distinguish a read-only tool's operational success from an overall business-goal success.

## 13.3 Distributed tracing

```mermaid
flowchart TD
    RunSpan["Agent Run Span"]
    ModelSpan["Claude Model Call Span"]
    ToolSpan["Tool Operation Span"]
    PolicySpan["Policy Evaluation Span"]
    MCPSpan["MCP Request Span"]
    ServerSpan["MCP Server Handler Span"]
    BizSpan["Business API Span"]
    ValidateSpan["Result Validation Span"]
    CompleteSpan["Run Completion Span"]

    RunSpan --> ModelSpan
    RunSpan --> ToolSpan
    ToolSpan --> PolicySpan
    ToolSpan --> MCPSpan
    MCPSpan --> ServerSpan
    ServerSpan --> BizSpan
    ToolSpan --> ValidateSpan
    RunSpan --> CompleteSpan

```

A trace should help answer:

- Which tool was selected?
- Was it authorized?
- Which MCP server handled it?
- How long did execution take?
- Did the server return an error?
- Did the tool result pass validation?
- Was another attempt scheduled?
- Was the operation committed or left uncertain?

The Python MCP SDK supports OpenTelemetry integration, and modern MCP defines trace-context propagation mechanisms. Production observability should coordinate that metadata with your agent runtime's own trace and operation identities.

## 13.4 Metrics

Useful measurements include:

| Metric                     | Purpose                                  |
| -------------------------- | ---------------------------------------- |
| MCP operation latency      | Identify slow integrations               |
| Tool error rate            | Detect domain failures                   |
| Transport failure rate     | Detect network instability               |
| Authorization denial count | Detect policy issues or attempted misuse |
| Retry count                | Detect retry amplification               |
| Circuit-breaker state      | Monitor unavailable dependencies         |
| Tool catalog changes       | Detect integration drift                 |
| Unresolved operation count | Monitor recovery backlog                 |
| Agent completion rate      | Measure end-to-end outcomes              |

One especially useful distinction is between a dependency's availability and a tool's business success rate.

A ticket service may be reachable while its create-ticket operation fails validation.

Those require different operational responses.

# Part 14 — Fault-injection testing of the full integration

A complete end-to-end test suite should test both protocol correctness and business safety.

## 14.1 Three test layers

Unit tests

Validate policy, schemas, state transitions, correlation and retry decisions without a model or network.

Integration tests

Run MCP clients and servers together, including authentication and tool-result conversion.

End-to-end and fault-injection tests

Exercise actual model/tool loops and simulate failures at external commit boundaries.

The tests should assert meaningful guarantees, not simply whether Claude produced a reasonable-sounding answer.

## 14.2 Security test matrix

| Test                      | Expected behavior             |
| ------------------------- | ----------------------------- |
| Unknown tool name         | Rejected before dispatch      |
| Invalid arguments         | Rejected by schema validation |
| Missing scope             | Denied by host policy         |
| Wrong tenant              | Denied by server              |
| Tool description poisoned | Cannot bypass policy gate     |
| Malicious resource text   | Cannot authorize new tools    |
| Invalid OAuth audience    | Remote server rejects token   |
| Unapproved MCP endpoint   | Connection not permitted      |
| Approval payload changed  | Previous approval is invalid  |

## 14.3 Protocol correctness tests

| Test                          | Expected behavior                               |
| ----------------------------- | ----------------------------------------------- |
| Multiple Claude tool requests | Every request receives a matching result        |
| Tool denial                   | Matching `tool_result` with error               |
| Missing tool result           | Continuation blocked until protocol is resolved |
| `max_tokens` truncation       | No partial tool-input execution                 |
| `pause_turn`                  | Server-side continuation handled explicitly     |
| Catalog changed               | Run configuration revalidated                   |
| MCP `is_error=True`           | Not mistaken for success                        |
| Invalid structured result     | Rejected before use                             |

These tests connect directly to Week 2, Module 3.

## 14.4 Reliability test matrix

| Injected failure                        | Expected behavior                             |
| --------------------------------------- | --------------------------------------------- |
| MCP timeout during document read        | Bounded retry according to policy             |
| MCP timeout after ticket creation       | Reconcile; avoid duplicate ticket             |
| Agent process crashes after tool result | Resume from durable evidence                  |
| Worker lease expires                    | Stale worker cannot overwrite newer state     |
| Rate limit reached                      | Apply admission control and bounded backoff   |
| Circuit breaker opens                   | Fail fast or suspend appropriately            |
| User cancels during execution           | Stop future work; reconcile in-flight effects |
| Token expires during run                | Reauthorize rather than bypass authentication |

## 14.5 Python policy tests

The earlier policy implementation can be tested without MCP or Claude.

```python
# test_policy.py
from contracts import Principal, ToolRequest
from policy import (
    authorize_host_request,
    PolicyDenied,
)

def test_read_allowed():
    principal = Principal(
        subject="user-1",
        tenant_id="tenant-A",
        scopes=frozenset({
            "architecture:read"
        }),
    )
    request = ToolRequest(
        call_id="call-1",
        name="repository_read_document",
        arguments={"document_id": "db-config"},
    )
    capability = authorize_host_request(principal, request)
    assert capability.effect == "read"

def test_unknown_tool_denied():
    principal = Principal(
        subject="user-1",
        tenant_id="tenant-A",
        scopes=frozenset({
            "architecture:read"
        }),
    )
    request = ToolRequest(
        call_id="call-2",
        name="unregistered_tool",
        arguments={},
    )
    try:
        authorize_host_request(principal, request)
    except PolicyDenied:
        pass
    else:
        raise AssertionError("Expected PolicyDenied for unknown tool")

if __name__ == "__main__":
    test_read_allowed()
    test_unknown_tool_denied()
    print("All policy tests passed!")

```

These tests establish an important invariant:

An unauthorized action cannot execute even when Claude proposes it.

# Part 15 — Choosing the integration approach

There are three broad options for connecting an agent to external capabilities.

## 15.1 Option A — Direct Python tools

Claude → Agent Runtime → Python Handler

This is the simplest architecture for tightly coupled internal operations.

The runtime owns the tool schema, handler, authorization, and result.

It works well when the application and tools belong to the same project or process.

## 15.2 Option B — Application-managed MCP

Claude → Agent Runtime → MCP Client → MCP Server

This adds a reusable protocol boundary.

It is valuable when capabilities should be shared across hosts, maintained independently, or deployed separately.

The runtime can still enforce a mandatory policy gate before every applicable tool call.

## 15.3 Option C — Provider-managed integrations

Claude → Provider Tool Infrastructure → External Capability

Anthropic offers provider-executed tools and an MCP connector for supported remote MCP servers.

This can reduce application-side integration work.

However, execution ownership, provider-specific constraints, access-control configuration, and recovery semantics must be reviewed carefully.

Anthropic's current tool-use documentation distinguishes client-executed tools from server-executed tools, including their different result-handling responsibilities. 

Claude Platform Docs



## 15.4 Comparison

| Dimension                    | Direct Python                    | App-managed MCP    | Provider-managed                     |
| ---------------------------- | -------------------------------- | ------------------ | ------------------------------------ |
| Initial complexity           | Low                              | Medium             | Low–medium                           |
| Reusable across applications | Limited without adapters         | Strong             | Provider-specific                    |
| Control over each dispatch   | High                             | High               | Depends on provider                  |
| Remote capability discovery  | Custom                           | Standardized       | Provider-mediated                    |
| Provider portability         | High with adapters               | High with adapters | Lower                                |
| Mandatory custom policy gate | Straightforward                  | Straightforward    | Needs capability-specific design     |
| Local stdio tools            | Native functions or subprocesses | Supported          | Not generally equivalent             |
| Durable operation tracking   | Application-owned                | Application-owned  | Requires separate integration design |

For a model-agnostic agent runtime with strong execution-policy requirements, application-managed MCP is a useful default integration option, alongside direct local tools.

Provider-managed integrations can be optional adapters when their semantics are compatible with the application's trust and recovery requirements.

# Part 16 — Putting it all together

The integrated reference design has a stable set of architectural boundaries.

```mermaid
flowchart TD
    Req["Authenticated Request"] --> Runtime["Agent Runtime"]

    subgraph RuntimeComponents ["Agent Runtime"]
        direction TB
        Runtime --> RL["Run Lifecycle<br/>(State machine and budgets)"]
        Runtime --> CB["Context Builder<br/>(Messages and source evidence)"]
        Runtime --> PA["Provider Adapter<br/>(Claude tool protocol)"]
        Runtime --> CR["Capability Registry<br/>(Pinned approved contracts)"]
        Runtime --> PG["Mandatory Policy Gate<br/>(Identity, authorization, approval)"]
        Runtime --> OL["Durable Operation Ledger<br/>(Idempotency and recovery)"]
        Runtime --> RV["Result Validation<br/>(Schemas, provenance and limits)"]
        Runtime --> Obs["Observability<br/>(Correlated logs, metrics and traces)"]
    end

    Runtime --> Adapters["Integration Adapters"]
    
    subgraph AdapterTypes ["Integration Adapters"]
        Adapters --> Loc["Local<br/>(Python handlers)"]
        Adapters --> MCP["MCP<br/>(Client/server)"]
        Adapters --> Prov["Provider<br/>(Managed tools)"]
    end

    Loc --> Services["Authoritative Business Services & Data"]
    MCP --> Services
    Prov --> Services

```

## 16.1 The seven execution invariants

A production integration should preserve these guarantees:

1. A model-generated tool call never grants itself permission.
2. Every client-side tool request is matched to its own result.
3. A registered capability resolves to the intended approved implementation.
4. The authenticated principal comes from trusted identity handling.
5. MCP results are validated before they influence business state.
6. Unknown side-effect outcomes are reconciled rather than blindly retried.
7. Final run success is based on application acceptance criteria, not merely a fluent model answer.

These invariants are more important than whether the implementation uses a particular framework.

## 16.2 Production implementation roadmap

A practical engineering sequence is:

| Stage | Deliverable                                                 |
| ----- | ----------------------------------------------------------- |
| 1     | Define capability contracts and tool-effect classifications |
| 2     | Implement the trusted registry and mandatory policy gate    |
| 3     | Implement Claude's client-tool protocol adapter             |
| 4     | Add MCP client/server integration and result normalization  |
| 5     | Add OAuth identity and server-side authorization            |
| 6     | Add timeouts, rate limits, and failure classification       |
| 7     | Add durable operation identity and recovery for writes      |
| 8     | Add observability, fault injection, and conformance tests   |

This sequence keeps execution correctness ahead of advanced orchestration features.

## 16.3 Architectural lessons across Weeks 1–3

| Foundation                              | How it appears in the final system                               |
| --------------------------------------- | ---------------------------------------------------------------- |
| Model requests are stateless            | Runtime reconstructs working context                             |
| Content blocks are structured           | Preserve native tool-use and result messages                     |
| Context has limits                      | Expose relevant tools and compact evidence                       |
| Stop reasons direct control flow        | Runtime interprets `tool_use`, `end_turn`, truncation and pauses |
| Sessions require application state      | Run and tool outcomes are persisted independently                |
| Model output is not authoritative       | Validate facts, arguments and outcomes                           |
| Agents need bounded execution           | Enforce budgets, deadlines and approvals                         |
| Multi-agent execution adds coordination | Workers retain independent context and scoped authority          |
| MCP standardizes capability exchange    | Host adapters bridge MCP and Claude                              |
| Reliability requires recovery           | Durable identity, idempotency, reconciliation and fencing        |

# Week 3 — Knowledge consolidation

## The twelve most important lessons

1. Tool contracts and runtime policy are different. Schemas describe inputs; trusted code controls execution.
2. MCP is an integration protocol. It is not a replacement for the agent runtime.
3. Tool discovery is not authorization. The host controls approved and exposed capabilities.
4. MCP tools, resources and prompts are distinct primitives. Each has a different interaction model.
5. Claude and MCP have separate protocols. Preserve their respective correlation identifiers.
6. OAuth provides delegated credentials. The resource server must still enforce actual access permissions.
7. Tool descriptions and results can contain malicious instructions. External content cannot grant execution authority.
8. Client, server and business lifecycles are independent. Connection state is not business state.
9. Retries depend on operation semantics. Transport errors do not prove external writes failed.
10. Tool catalogs and policies can change. Pin or revalidate effective run capabilities.
11. Observability requires end-to-end identities. Correlate the run, model call, tool operation, MCP request and business result.
12. The runtime owns reliable completion. Success requires validated outcomes and durable execution evidence.

## Official reference materials

The current documentation used throughout this module:

- [Anthropic — How tool use works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Anthropic — Handle tool calls](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [MCP specification — 2026-07-28](https://modelcontextprotocol.io/specification/2026-07-28)
- [MCP tools specification](https://modelcontextprotocol.io/specification/2026-07-28/server/tools)
- [MCP OAuth authorization specification](https://modelcontextprotocol.io/specification/2026-07-28/basic/authorization)
- [Official MCP Python SDK v2](https://py.sdk.modelcontextprotocol.io/)
- [MCP Python SDK — Server authorization](https://py.sdk.modelcontextprotocol.io/run/authorization/)