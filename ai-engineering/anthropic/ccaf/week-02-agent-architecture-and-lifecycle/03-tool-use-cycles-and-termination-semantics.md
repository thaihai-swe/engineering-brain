---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Tool-Use Cycles & Termination Semantics

**CLAUDE ARCHITECT · WEEK 2 · MODULE 3**  
*Protocol Contracts · Tool Dispatch · Lifecycle Correctness*

---

In Module 2, we built an agent execution loop that repeatedly calls Claude, dispatches tools, and returns observations.

Now we'll examine the protocol guarantees required to make that loop robust. A loop may appear to work during a simple demonstration yet fail when Claude requests multiple tools, generates incomplete JSON, encounters a permission denial, or stops for reasons other than normal completion.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> Tool use is a structured request–response protocol. The runtime must maintain its invariants across every iteration, including errors, skipped operations, and recovery.

## Learning Objectives

By the end of this module, you should understand:

1. The complete client-side tool-use protocol cycle.
2. Structural versus semantic correctness of tool arguments.
3. Protocol invariants that preserve message history.
4. Tool-call identifiers and strict result correlation.
5. Multiple tool calls, dependency ordering, and concurrency.
6. Streaming partial JSON and the accumulation rule.
7. Terminal, nonterminal, and suspended outcomes.
8. Protocol error handling with `is_error: true`.
9. Complete Python implementation of a defensive, verified tool dispatcher.
10. Automated verification and unit testing for agent loops.

---

# Part 1 — The Tool-Use Cycle as a Protocol

A protocol defines how participating components exchange structured information and what rules those exchanges must follow.

For Claude tool use, the participants are:
- **Claude:** Generates structured requests (`tool_use`) for advertised tools.
- **Application Backend:** Validates, authorizes, executes, and returns observations (`tool_result`).

```mermaid
flowchart TD
    subgraph Turn1["1. Model Turn"]
        direction TB
        M_In["Application sends user prompt + tool schemas"] --> M_Call["Claude generates response"]
        M_Call --> M_Out["stop_reason: 'tool_use'<br/>content: [tool_use(id, name, input)]"]
    end

    subgraph Turn2["2. Application Execution Turn"]
        direction TB
        App_Val["Validate schema & check caller authorization"] --> App_Exec["Execute authorized tool"]
        App_Exec --> App_Res["Format observation into tool_result(tool_use_id, content)"]
    end

    subgraph Turn3["3. Feedback Turn"]
        direction TB
        F_In["Application sends updated messages (assistant + tool_result)"] --> F_Call["Claude synthesizes answer or requests next tool"]
    end

    Turn1 --> Turn2 --> Turn3

```

## 1.1 Complete Protocol Sequence Diagram

```mermaid
sequenceDiagram
    autonumber
    actor User as User
    participant Runtime as Agent Runtime
    participant Claude as Claude Messages API
    participant Gate as Policy Gate
    participant Handler as Tool Implementation

    User->>Runtime: 1. "Investigate system reliability"
    Runtime->>Runtime: 2. Build authorized context & session
    Runtime->>Claude: 3. POST /v1/messages (messages + tool schemas)
    Claude-->>Runtime: 4. assistant(tool_use), stop_reason: "tool_use"
    Runtime->>Runtime: 5. Persist complete assistant response (blocks preserved)
    Runtime->>Gate: 6. Validate tool parameters & check permissions
    
    alt Tool Authorized
        Gate-->>Runtime: 7. Policy Decision: Allowed
        Runtime->>Handler: 8. Execute authorized tool
        Handler-->>Runtime: 9. Operation Result
        Runtime->>Runtime: 10. Construct tool_result block
    else Tool Denied / Invalid
        Gate-->>Runtime: 7. Policy Decision: Denied / Schema Error
        Runtime->>Runtime: 8. Construct tool_result block (is_error: true)
    end
    
    Runtime->>Claude: 11. POST /v1/messages (history + assistant + tool_result)
    Claude-->>Runtime: 12. assistant(text), stop_reason: "end_turn"
    Runtime->>Runtime: 13. Validate final business outcome
    Runtime-->>User: 14. Return finalized answer

```

---

# Part 2 — Protocol Invariants

An **invariant** is a condition that must remain strictly true throughout execution:

| Invariant | Meaning | Violation Consequence |
| :--- | :--- | :--- |
| **Tool-Use Identity** | Every `tool_use` block has a unique `id` | Result cannot be correlated |
| **Result Correlation** | Every `tool_result` references its corresponding `tool_use_id` | API rejects request with HTTP 400 |
| **Complete Batch Accounting** | Every requested tool receives a result, even if skipped or denied | Incomplete turn; API rejection |
| **Immediate Continuation** | Tool results must follow the assistant message immediately | Protocol violation |
| **Content Ordering** | `tool_result` blocks appear first in the following `user` message | API schema error |
| **Request Preservation** | Assistant `tool_use` blocks must be preserved intact | Protocol broken; context lost |
| **No Premature Execution** | Never execute tools from partial streamed JSON chunks | Syntax errors / corrupted actions |
| **Authorization Before Dispatch** | Every tool passes through trusted policy check | Security breach |
| **Explicit Termination** | Stop reasons other than `end_turn` require explicit handling | Silent incomplete results |

## 2.1 Valid vs Invalid Message Sequences

```mermaid
flowchart TD
    subgraph Valid["Valid Message Order"]
        direction TB
        V1["Message N: assistant (tool_use id='toolu_1')"]
        V2["Message N+1: user (tool_result tool_use_id='toolu_1')"]
        V1 --> V2
    end

    subgraph Invalid["Invalid: Interleaving Unrelated User Text"]
        direction TB
        I1["Message N: assistant (tool_use id='toolu_1')"]
        I2["Message N+1: user ('Wait, answer this first!')"]
        I3["Message N+2: user (tool_result tool_use_id='toolu_1')"]
        I1 --> I2 --> I3
        style Invalid fill:#fee2e2,stroke:#ef4444
    end

```

> [!CAUTION]
> If a human or system interrupts an agent during an active tool cycle, do not inject user text directly between `tool_use` and its corresponding `tool_result`. Either complete the pending tool results with error/canceled status, or abandon the run safely.

---

# Part 3 — Streaming Partial JSON & The Accumulation Rule

During SSE streaming, tool arguments arrive in fragmented deltas:

```mermaid
sequenceDiagram
    autonumber
    participant Claude as Claude Stream
    participant Runtime as Agent Runtime
    participant Gate as Policy & Validation Gate
    participant Tool as Tool Implementation

    Claude-->>Runtime: event: content_block_start (type: "tool_use", id: "toolu_01", name: "read_doc")
    Claude-->>Runtime: event: content_block_delta (input_json_delta: '{"doc')
    Runtime->>Runtime: Accumulate buffer (DO NOT EXECUTE)
    Claude-->>Runtime: event: content_block_delta (input_json_delta: 'ument_id": "db-cfg"}')
    Runtime->>Runtime: Accumulate buffer (DO NOT EXECUTE)
    Claude-->>Runtime: event: content_block_stop
    Claude-->>Runtime: event: message_delta (stop_reason: "tool_use")
    Claude-->>Runtime: event: message_stop
    
    Note over Runtime: Stream Complete: Full JSON available
    Runtime->>Gate: Parse JSON & validate against schema
    Gate-->>Runtime: Valid & Authorized
    Runtime->>Tool: Execute read_doc(document_id="db-cfg")

```

---

# Part 4 — Handling Tool Errors with `is_error: true`

A tool failure (file not found, database timeout, or permission denied) is a normal event in agent execution. **Do not crash your agent loop.** Instead, inform Claude via the protocol:

```json
{
  "type": "tool_result",
  "tool_use_id": "toolu_example_01",
  "content": "Permission Denied: Caller lacks read access to 'confidential_payroll.pdf'",
  "is_error": true
}

```

This allows Claude to understand the operational feedback, acknowledge the limitation, try an alternative allowed path, or explain why the task cannot proceed.

---

# Part 5 — Defensive Python Tool Dispatcher & Loop

Here is a complete, production-grade Python implementation demonstrating batch validation, ID correlation, permission boundaries, error handling, and unit test verification:

```python
import json
import os
from dataclasses import dataclass
from enum import Enum
from typing import Any, Callable, Dict, List, Optional
import anthropic
import jsonschema

MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

# 1. Authoritative Document Database
DOCUMENTS = {
    "database": "PostgreSQL 15 pool_size=20, acquire_timeout=5000ms.",
    "cache": "Redis 7 cluster with 3 shards. Read-through caching.",
    "policy": "Confidential Security Policy: restricted to admin group.",
}

# 2. Security Principal
@dataclass(frozen=True)
class Principal:
    user_id: str
    allowed_documents: frozenset[str]

# 3. Tool Catalog Specifications
@dataclass(frozen=True)
class ToolSpec:
    name: str
    description: str
    schema: Dict[str, Any]
    handler: Callable[..., Any]

CATALOG: Dict[str, ToolSpec] = {
    "read_document": ToolSpec(
        name="read_document",
        description="Read an authorized architecture document by its ID.",
        schema={
            "type": "object",
            "properties": {"document_id": {"type": "string"}},
            "required": ["document_id"],
            "additionalProperties": False,
        },
        handler=lambda document_id: DOCUMENTS[document_id],
    ),
    "list_documents": ToolSpec(
        name="list_documents",
        description="List all available documents.",
        schema={"type": "object", "properties": {}, "additionalProperties": False},
        handler=lambda: sorted(DOCUMENTS.keys()),
    ),
}

# 4. Defensive Batch Processor with Protocol Invariants
def process_tool_batch(
    tool_uses: List[Any],
    principal: Principal,
    remaining_budget: int,
) -> List[Dict[str, Any]]:
    """
    Executes a batch of tool requests, ensuring:
    - 1:1 mapping between tool_use and tool_result.
    - Id correlation.
    - Graceful error containment via is_error: true.
    """
    results = []

    for block in tool_uses:
        # Check budget limit
        if len(results) >= remaining_budget:
            results.append({
                "type": "tool_result",
                "tool_use_id": block.id,
                "content": "Execution budget exceeded; operation skipped.",
                "is_error": True,
            })
            continue

        spec = CATALOG.get(block.name)
        if spec is None:
            results.append({
                "type": "tool_result",
                "tool_use_id": block.id,
                "content": f"Unknown tool: '{block.name}'.",
                "is_error": True,
            })
            continue

        # Schema Validation
        try:
            jsonschema.validate(instance=block.input, schema=spec.schema)
        except jsonschema.ValidationError as ve:
            results.append({
                "type": "tool_result",
                "tool_use_id": block.id,
                "content": f"Invalid arguments: {ve.message}",
                "is_error": True,
            })
            continue

        # Authorization Policy Check
        if block.name == "read_document":
            doc_id = block.input.get("document_id")
            if doc_id not in principal.allowed_documents:
                results.append({
                    "type": "tool_result",
                    "tool_use_id": block.id,
                    "content": f"Access denied to document '{doc_id}'.",
                    "is_error": True,
                })
                continue

        # Execution
        try:
            res_data = spec.handler(**block.input)
            content_str = json.dumps(res_data) if not isinstance(res_data, str) else res_data
            results.append({
                "type": "tool_result",
                "tool_use_id": block.id,
                "content": content_str,
                "is_error": False,
            })
        except Exception as e:
            results.append({
                "type": "tool_result",
                "tool_use_id": block.id,
                "content": f"Execution error: {str(e)}",
                "is_error": True,
            })

    return results

def verify_tool_batch_integrity(tool_uses: List[Any], tool_results: List[Dict[str, Any]]):
    """Asserts that protocol invariants are strictly satisfied."""
    req_ids = [b.id for b in tool_uses]
    res_ids = [r["tool_use_id"] for r in tool_results]
    if req_ids != res_ids:
        raise ValueError(f"Protocol violation: tool IDs do not match! Req: {req_ids}, Res: {res_ids}")

# 5. Agent Orchestrator
class RunStatus(str, Enum):
    COMPLETED = "completed"
    LIMIT_EXCEEDED = "limit_exceeded"
    FAILED = "failed"

@dataclass
class AgentOutcome:
    status: RunStatus
    final_text: str
    turns: int

def run_tool_agent(goal: str, principal: Principal, max_turns: int = 6) -> AgentOutcome:
    client = anthropic.Anthropic()
    messages: List[Dict[str, Any]] = [{"role": "user", "content": goal}]

    tools_api = [
        {"name": s.name, "description": s.description, "input_schema": s.schema}
        for s in CATALOG.values()
    ]

    for turn in range(max_turns):
        response = client.messages.create(
            model=MODEL,
            max_tokens=2048,
            messages=messages,
            tools=tools_api,
        )

        if response.stop_reason == "end_turn":
            text = "\n".join(b.text for b in response.content if b.type == "text")
            return AgentOutcome(RunStatus.COMPLETED, text, turn + 1)

        elif response.stop_reason == "tool_use":
            messages.append({"role": "assistant", "content": response.content})

            tool_uses = [b for b in response.content if b.type == "tool_use"]
            results = process_tool_batch(tool_uses, principal, remaining_budget=5)
            verify_tool_batch_integrity(tool_uses, results)

            messages.append({"role": "user", "content": results})
        else:
            return AgentOutcome(RunStatus.FAILED, f"Stopped: {response.stop_reason}", turn + 1)

    return AgentOutcome(RunStatus.LIMIT_EXCEEDED, "Turn limit reached", max_turns)

```

---

# Part 6 — Unit Testing Agent Protocol Invariants

Testing agents is essential to prevent regressions in security and protocol conformance:

```python
from types import SimpleNamespace

def fake_tool(tool_id: str, name: str, doc_id: str):
    return SimpleNamespace(id=tool_id, name=name, input={"document_id": doc_id})

def test_unauthorized_document():
    principal = Principal(user_id="alice", allowed_documents=frozenset({"database"}))
    call = fake_tool("call-1", "read_document", "policy")  # Not permitted!

    results = process_tool_batch([call], principal, remaining_budget=5)
    assert len(results) == 1
    assert results[0]["tool_use_id"] == "call-1"
    assert results[0]["is_error"] is True
    assert "Access denied" in results[0]["content"]

def test_batch_integrity():
    principal = Principal(user_id="alice", allowed_documents=frozenset({"database"}))
    call_a = fake_tool("call-a", "read_document", "database")
    call_b = fake_tool("call-b", "read_document", "policy")

    results = process_tool_batch([call_a, call_b], principal, remaining_budget=5)
    verify_tool_batch_integrity([call_a, call_b], results)
    assert results[0]["is_error"] is False
    assert results[1]["is_error"] is True

if __name__ == "__main__":
    test_unauthorized_document()
    test_batch_integrity()
    print("All unit tests passed successfully!")

```

---

# Module 3 — Knowledge Consolidation

## Ten Principles to Retain

1. **Tool use is an explicit protocol:** Both Claude and the application must satisfy invariant rules.
2. **Every tool request requires an exact matching result:** Missing tool IDs trigger API 400 errors.
3. **Never execute from streamed partial chunks:** Accumulate full JSON before parsing or executing.
4. **Use `is_error: true` for tool failures:** Inform the model gracefully rather than crashing.
5. **Enforce authorization at dispatch time:** Model input parameters are untrusted.
6. **Preserve full assistant message blocks:** Keep `tool_use` and thinking tokens intact in message history.
7. **Immediate message sequence:** Tool results must follow directly after the assistant's request.
8. **Pre-execution budget enforcement:** Reject excess tool calls before dispatching them.
9. **Verify batch integrity:** Check that returned results match requested IDs in 1:1 order.
10. **Test protocol compliance deterministically:** Unit-test policy gates with mock tool blocks.

## Official Documentation References

- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Handling Tool Calls & Errors](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [Tool Choice & Parallel Configuration](https://platform.claude.com/docs/en/agents-and-tools/tool-use/parallel-tool-use)
- [Messages API Protocol Reference](https://platform.claude.com/docs/en/api/messages/create)
