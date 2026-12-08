---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Agent Execution Loop & Orchestration

**CLAUDE ARCHITECT · WEEK 2 · MODULE 2**  
*Execution Lifecycle · Tool Dispatch · Reliability · Python*

---

In Week 2, Module 1, we established the difference between a single LLM call, a predefined workflow, and an autonomous agent.

Now we will examine the mechanism that makes an agent work: the **execution loop**.

An agent is not merely Claude with access to tools. It is a software system that repeatedly invokes a model, interprets decisions, executes authorized operations, observes results, and determines whether to continue.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> Claude decides what actions to propose. The agent runtime determines whether those actions are allowed, how they execute, how state changes, and when execution must stop.

## Learning Objectives

By the end of this module, you should understand:

1. The distinction between token generation, agent execution, and business workflows.
2. Every phase of an agent's execution lifecycle.
3. How tool-use messages create an explicit control handoff.
4. Planning-first versus reactive execution patterns.
5. Tool catalogs, schema validation, policy gates, and dispatching.
6. Sequential versus concurrent tool execution semantics.
7. Budget enforcement and multi-dimensional termination conditions.
8. Error propagation, cancellation, human approval gates, and recovery.
9. Designing a production Python agent runtime with clear ownership boundaries.

---

# Part 1 — What is an Agent Execution Loop?

## 1.1 The Fundamental Problem

Imagine a user asks:
> Investigate why our application occasionally exhausts its database connections.

The required information is scattered across configuration files, source code, deployment records, and application logs. The system cannot know all required steps in advance. It must acquire evidence iteratively:

1. Claude proposes reading the database configuration.
2. Application retrieves `db-config`.
3. Claude observes a small connection pool and requests the pool implementation code.
4. Application retrieves the code.
5. Claude notices missing connection close calls in exception handlers, and requests recent error logs.
6. Application returns the logs.
7. Claude synthesizes the diagnosis and presents a recommended fix.

## 1.2 The Three-Part Loop

At the abstract level:

$$\text{Observe} \longrightarrow \text{Decide} \longrightarrow \text{Act} \longrightarrow \text{Observe}$$

```mermaid
flowchart TD
    Prep["1. Prepare Context & Budgets<br/><i>Goal · Instructions · History · Tools</i>"] --> Invoke["2. Invoke Claude Messages API<br/><i>Generate answer or request action</i>"]
    Invoke --> Inspect{"3. Inspect Stop Reason"}

    Inspect -->|"stop_reason: tool_use"| Gate["4. Mandatory Tool Policy Gate<br/><i>Validate arguments & check authorization</i>"]
    Gate --> Exec["5. Dispatch & Execute Tool<br/><i>Record operational state & catch errors</i>"]
    Exec --> Feed["6. Append tool_result to Context"]
    Feed --> Prep

    Inspect -->|"stop_reason: end_turn"| Valid["4. Validate Final Result<br/><i>Completeness & semantic checks</i>"]
    Valid --> Commit["5. Commit Run State & Return to User"]

    Inspect -->|"max_tokens / error"| Handle["4. Handle Exception / Escalate"]

```

## 1.3 Distinguishing the Three Nesting Levels

| Level | What Repeats | Controlling Entity |
| :--- | :--- | :--- |
| **Token Generation Loop** | Predicting and emitting successive tokens | Model inference engine |
| **Agent Execution Loop** | Invoking Claude, validating and dispatching tools | Agent runtime engine |
| **Business Workflow Loop** | Coordinating runs, approvals, and domain transactions | Application orchestration |

```mermaid
flowchart TD
    subgraph WorkflowLevel["Business Workflow (e.g. Incident Response)"]
        direction TB
        W1["Intake & Triage"] --> W2["Agent Investigation Run"]
        W2 --> W3["Human Approval & Rollout"]
    end

    subgraph AgentLevel["Agent Run (Multi-Turn Loop)"]
        direction TB
        A1["Turn 1: Request db-config"] --> A2["Turn 2: Request app-logs"]
        A2 --> A3["Turn 3: Synthesize Diagnosis"]
    end

    subgraph ModelLevel["Model Call (Token Generation)"]
        direction TB
        M1["Token 1"] --> M2["Token 2"] --> M3["Token N (stop_reason)"]
    end

    W2 --> AgentLevel
    A1 --> ModelLevel

```

---

# Part 2 — Agent Run Lifecycle

A simple `while True` loop is insufficient for production. What happens when a user cancels? What if a tool requires human approval? What if the network drops?

## 2.1 State Machine Lifecycle

```mermaid
stateDiagram-v2
    [*] --> Created: User Goal Submitted
    Created --> Preparing: Assign Run ID & Budgets
    Preparing --> ModelRunning: Dispatch POST /v1/messages
    ModelRunning --> ToolPending: stop_reason = 'tool_use'
    
    ToolPending --> ToolRunning: Policy Gate Approved
    ToolPending --> Suspended: Approval Required (Human-in-the-Loop)
    Suspended --> ToolRunning: Human Approved
    Suspended --> Failed: Human Rejected
    
    ToolRunning --> Continuing: tool_result Appended
    Continuing --> ModelRunning: Next Turn
    
    ModelRunning --> Completed: stop_reason = 'end_turn' & Validated
    ModelRunning --> Truncated: stop_reason = 'max_tokens'
    
    ModelRunning --> Failed: Network / Unrecoverable Error
    ToolRunning --> Failed: Critical Dependency Failure
    
    Completed --> [*]
    Failed --> [*]
    Truncated --> [*]

```

## 2.2 Transition Rules

| Current Phase | Trigger | Next Phase | Enforced By |
| :--- | :--- | :--- | :--- |
| **Created** | Run registered & validated | **Preparing** | Runtime |
| **Preparing** | Context assembled within budget | **ModelRunning** | Runtime |
| **ModelRunning** | API returns `tool_use` | **ToolPending** | Runtime |
| **ToolPending** | Caller authorized & arguments valid | **ToolRunning** | Tool Policy Gate |
| **ToolPending** | Action marked requires approval | **Suspended** | Policy Gate |
| **ToolRunning** | Tool execution complete | **Continuing** | Tool Dispatcher |
| **Continuing** | `tool_result` appended to messages | **ModelRunning** | Runtime |
| **ModelRunning** | API returns `end_turn` | **Completed** | Output Validator |
| **Any Active** | Timeout / Cancel / Fatal Error | **Failed** | Runtime Watchdog |

---

# Part 3 — The Client-Side Tool Protocol

## 3.1 End-to-End Sequence Diagram

```mermaid
sequenceDiagram
    autonumber
    actor User as User
    participant Runtime as Agent Runtime
    participant Claude as Claude Messages API
    participant Gate as Policy Gate
    participant Tool as Tool Implementation

    User->>Runtime: "Investigate DB connection failures"
    Runtime->>Runtime: 1. Build context, initialize session & budgets
    Runtime->>Claude: 2. POST /v1/messages (messages + tool schemas)
    Claude-->>Runtime: 3. stop_reason: "tool_use"<br/>content: [tool_use(read_document, {"document_id": "db-config"})]
    
    Runtime->>Gate: 4. Evaluate tool request & caller authorization
    Gate-->>Runtime: 5. Decision: Authorized
    Runtime->>Tool: 6. Execute read_document("db-config")
    Tool-->>Runtime: 7. Return content: "max_connections=20, acquire_timeout=5s"
    
    Runtime->>Runtime: 8. Append tool_result block to messages
    Runtime->>Claude: 9. POST /v1/messages (history with tool_result)
    Claude-->>Runtime: 10. stop_reason: "end_turn"<br/>content: [text("Based on db-config, the pool size is 20...")]
    
    Runtime->>Runtime: 11. Validate final answer against business rules
    Runtime-->>User: 12. Deliver finalized investigation summary

```

> [!NOTE]
> Claude never directly executes Python code. The model emits a structured `tool_use` request; the application runtime validates, authorizes, and executes it.

---

# Part 4 — Orchestration & Tool Dispatch Architecture

```mermaid
flowchart TD
    Req["Claude 'tool_use' Block<br/>(name, id, input_json)"] --> Cat["Tool Catalog<br/><i>Registered Schemas & Metadata</i>"]
    Cat --> Gate["Mandatory Policy Gate<br/><i>Principal Identity · Permissions · Approvals</i>"]
    Gate -->|"Authorized"| Disp["Tool Dispatcher<br/><i>Local / Remote / Async Execution</i>"]
    Gate -->|"Denied"| Err["Tool Result (is_error: true)<br/><i>'Permission Denied'</i>"]
    Disp --> Res["Tool Result Formatting<br/><i>Sanitize · Bound Size · tool_result</i>"]
    Err --> Res
    Res --> Runtime["Append to Conversation History"]

```

### Responsibility Matrix

| Concern | Claude Role | Runtime Role |
| :--- | :--- | :--- |
| **Next Step Selection** | Proposes action | Validates against task boundaries |
| **Tool Selection** | Proposes registered tool name | Resolves verified handler from catalog |
| **Tool Parameters** | Emits JSON arguments | Validates strictly against JSON Schema |
| **Authorization** | None | Enforces tenant and resource permissions |
| **Side Effects** | None | Enforces idempotency and records state |
| **Budget Enforcement**| Consumes tokens and turns | Terminates loop when limits reached |
| **Completion Truth** | Generates `end_turn` | Verifies whether task was truly achieved |

---

# Part 5 — Building a Python Agent Runtime

Here is a complete, typed, robust Python agent runtime implementing explicit catalog registration, schema validation, authorization scoping, call budgets, timeouts, and error handling:

```python
import json
import os
import time
from dataclasses import dataclass, field
from typing import Any, Callable, Dict, List, Optional
import anthropic
import jsonschema

MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

# 1. Authoritative Data Store (Simulated)
DOCUMENTS = {
    "db-config": "PostgreSQL connection pool max_size=20. Connection acquisition timeout=5s.",
    "deployment": "Deployed across 4 container replicas behind an application load balancer.",
    "reliability-policy": "Acquisition timeout must be bounded. Transient errors require bounded exponential backoff.",
}

# 2. Tool Catalog & Registration
@dataclass(frozen=True)
class ToolSpec:
    name: str
    description: str
    schema: Dict[str, Any]
    handler: Callable[..., Any]

CATALOG: Dict[str, ToolSpec] = {
    "list_documents": ToolSpec(
        name="list_documents",
        description="List all available architecture documents.",
        schema={"type": "object", "properties": {}, "additionalProperties": False},
        handler=lambda: sorted(DOCUMENTS.keys()),
    ),
    "read_document": ToolSpec(
        name="read_document",
        description="Read an architecture document by its ID.",
        schema={
            "type": "object",
            "properties": {"document_id": {"type": "string"}},
            "required": ["document_id"],
            "additionalProperties": False,
        },
        handler=lambda document_id: DOCUMENTS[document_id],
    ),
}

# 3. Security Context & Policy Gate
@dataclass(frozen=True)
class ExecutionContext:
    principal_id: str
    allowed_documents: frozenset[str]

def dispatch_tool(context: ExecutionContext, name: str, arguments: Dict[str, Any]) -> Any:
    spec = CATALOG.get(name)
    if spec is None:
        raise PermissionError(f"Tool '{name}' is not registered.")

    # Schema validation
    jsonschema.validate(instance=arguments, schema=spec.schema)

    # Scoped authorization
    if name == "read_document":
        doc_id = arguments["document_id"]
        if doc_id not in context.allowed_documents:
            raise PermissionError(f"Access denied to document '{doc_id}'.")

    if name == "list_documents":
        # Only return documents this principal is allowed to view
        return sorted([d for d in DOCUMENTS if d in context.allowed_documents])

    return spec.handler(**arguments)

# 4. Resource Limits & Accounting
@dataclass(frozen=True)
class RunLimits:
    max_model_calls: int = 8
    max_tool_calls: int = 12
    max_duration_seconds: float = 60.0

@dataclass
class RunUsage:
    model_calls: int = 0
    tool_calls: int = 0
    input_tokens: int = 0
    output_tokens: int = 0

@dataclass
class RunResult:
    status: str
    answer: str
    usage: RunUsage
    reason: str

# 5. The Core Agent Orchestration Loop
def run_agent(
    goal: str,
    context: ExecutionContext,
    limits: RunLimits = RunLimits(),
) -> RunResult:
    client = anthropic.Anthropic(max_retries=0, timeout=30.0)
    messages: List[Dict[str, Any]] = [{"role": "user", "content": goal}]

    tools_api = [
        {
            "name": spec.name,
            "description": spec.description,
            "input_schema": spec.schema,
        }
        for spec in CATALOG.values()
    ]

    usage = RunUsage()
    start_time = time.time()

    while True:
        # Check limits before making next call
        elapsed = time.time() - start_time
        if elapsed > limits.max_duration_seconds:
            return RunResult("timeout", "", usage, f"Time limit of {limits.max_duration_seconds}s exceeded.")

        if usage.model_calls >= limits.max_model_calls:
            return RunResult("limit_exceeded", "", usage, "Model call limit reached.")

        usage.model_calls += 1
        response = client.messages.create(
            model=MODEL,
            max_tokens=2048,
            system=(
                "You are an architecture analyst. Gather evidence from documents before answering. "
                "Cite specific observations."
            ),
            messages=messages,
            tools=tools_api,
            tool_choice={"type": "auto"},
        )

        usage.input_tokens += response.usage.input_tokens
        usage.output_tokens += response.usage.output_tokens

        # Condition 1: Completed response
        if response.stop_reason == "end_turn":
            answer = "\n".join(b.text for b in response.content if b.type == "text")
            return RunResult("completed", answer, usage, "Finished naturally.")

        # Condition 2: Tool execution requested
        elif response.stop_reason == "tool_use":
            messages.append({"role": "assistant", "content": response.content})
            tool_results = []

            for block in response.content:
                if block.type == "tool_use":
                    if usage.tool_calls >= limits.max_tool_calls:
                        return RunResult("limit_exceeded", "", usage, "Tool call limit reached.")

                    usage.tool_calls += 1
                    try:
                        result_data = dispatch_tool(context, block.name, block.input)
                        result_content = (
                            json.dumps(result_data)
                            if not isinstance(result_data, str)
                            else result_data
                        )
                        is_error = False
                    except Exception as e:
                        result_content = f"Tool execution error: {str(e)}"
                        is_error = True

                    tool_results.append({
                        "type": "tool_result",
                        "tool_use_id": block.id,
                        "content": result_content,
                        "is_error": is_error,
                    })

            messages.append({"role": "user", "content": tool_results})

        else:
            return RunResult("aborted", "", usage, f"Unexpected stop reason: {response.stop_reason}")

# Demonstration
if __name__ == "__main__":
    ctx = ExecutionContext(
        principal_id="engineer_bob",
        allowed_documents=frozenset({"db-config", "deployment", "reliability-policy"}),
    )
    result = run_agent(
        "Analyze whether our database pool configuration poses a risk given our deployment replica count.",
        context=ctx,
    )
    print("Outcome:", result.status)
    print("Usage:", result.usage)
    print("Answer:\n", result.answer)

```

---

# Part 6 — Planning-First vs Reactive Execution

```mermaid
flowchart TD
    subgraph Reactive["Reactive Execution"]
        direction TB
        R1["Observe State"] --> R2["Choose Immediate Next Action"]
        R2 --> R3["Execute Action & Observe Feedback"]
        R3 --> R1
    end

    subgraph PlanningFirst["Planning-First Execution"]
        direction TB
        P1["Analyze Goal & Constraints"] --> P2["Generate Multi-Step Plan"]
        P2 --> P3["Execute Step 1"]
        P3 --> P4{"Assess Outcome: Plan Valid?"}
        P4 -- Yes --> P5["Execute Next Planned Step"]
        P4 -- No --> P6["Revise Plan (Re-planning)"]
    end

```

| Dimension | Reactive Agent | Planning-First Agent |
| :--- | :--- | :--- |
| **Adaptability** | High; immediately pivots on unexpected discoveries | Lower; must replan when assumptions break |
| **Token Cost** | Minimal planning overhead per step | Higher; plans occupy context |
| **Strategic Coherence**| Risk of myopic, wandering exploration | Strong alignment on complex multi-step goals |
| **Best Suited For** | Information retrieval, debugging, exploration | Structured migrations, code refactoring |

---

# Part 7 — Sequential vs Concurrent Tool Execution

Claude can return multiple `tool_use` blocks in a single response:

```mermaid
flowchart LR
    Claude["Claude: Requests Tool A & Tool B"] --> Check{"Are tools independent & read-only?"}

    Check -- Yes --> Par["Parallel Dispatch (asyncio.gather)"]
    Par --> R_A["Execute Read A"] & R_B["Execute Read B"]
    R_A & R_B --> Merge["Combine into single user message"]

    Check -- No (Writes/Dependencies) --> Seq["Sequential Dispatch"]
    Seq --> S1["Execute Step 1"] --> S2["Execute Step 2"]
    S2 --> Merge

```

## 7.1 Python Asynchronous Concurrency Pattern

```python
import asyncio

async def read_independent_documents(document_ids: list[str]) -> dict[str, str]:
    semaphore = asyncio.Semaphore(3)  # Maximum 3 concurrent reads

    async def fetch(doc_id: str) -> str:
        async with semaphore:
            # Simulated async I/O
            await asyncio.sleep(0.05)
            return DOCUMENTS.get(doc_id, "Not found")

    tasks = [fetch(doc_id) for doc_id in document_ids]
    results = await asyncio.gather(*tasks)
    return dict(zip(document_ids, results))

```

---

# Part 8 — Human-in-the-Loop (HITL) Approval Boundary

Protected actions (deployments, payments, data deletions) must not execute autonomously without human confirmation.

```mermaid
sequenceDiagram
    autonumber
    actor Approver as Human Approver
    participant Runtime as Agent Runtime
    participant Gate as Policy Gate
    participant Claude as Claude Model
    participant Ext as External System

    Claude->>Runtime: tool_use: deploy_release(env="prod", version="v2.1")
    Runtime->>Gate: Evaluate action against policy
    Gate-->>Runtime: Action requires human approval!
    
    Runtime->>Runtime: 1. Persist pending operation in DB (status: 'awaiting_approval')<br/>2. Suspend agent run
    Runtime->>Approver: Notify: "Agent requests permission to deploy v2.1 to prod"
    
    alt Approved
        Approver->>Runtime: Submit Approval (token, principal_id)
        Runtime->>Gate: Re-verify authorization and payload integrity
        Runtime->>Ext: Execute deploy_release()
        Ext-->>Runtime: Deployment Success (commit hash: abc123)
        Runtime->>Claude: Resume run with tool_result: "Deployed successfully"
    else Rejected
        Approver->>Runtime: Deny Approval ("Requires rollback plan")
        Runtime->>Claude: Resume run with tool_result (is_error: true, "Approval rejected")
    end

```

---

# Part 9 — Crash Recovery & Checkpointing

```mermaid
flowchart TD
    Crash["System Crash / Outage"] --> Restart["Recovery Worker Restarts Run"]
    Restart --> Inspect{"Inspect Durable Ledger Status"}

    Inspect -->|"Status: tool_requested"| R1["Re-verify policy & dispatch tool"]
    Inspect -->|"Status: awaiting_approval"| R2["Resume suspended wait state"]
    Inspect -->|"Status: tool_submitted (Uncertain)"| R3["Reconcile with external API via operation_id"]
    Inspect -->|"Status: tool_completed"| R4["Reuse saved result; advance to next turn"]

```

> [!CAUTION]
> **Reconciliation Rule:** Never re-execute a submitted external operation upon restart without reconciling its state first. A timeout does not mean the payment failed!

---

# Module 2 — Knowledge Consolidation

## Ten Principles to Retain

1. **The application owns the loop:** Claude suggests actions; code enforces boundaries.
2. **Three nesting loops:** Token generation $\subset$ Agent run $\subset$ Business workflow.
3. **Explicit state machines prevent orphaned tasks:** Track states cleanly (`Created`, `Running`, `Suspended`, etc.).
4. **Tool requests are untrusted proposals:** Validate against JSON Schema and verify caller permissions on every turn.
5. **Planning is guidance, not permission:** A model-generated plan cannot grant execution rights.
6. **Parallelism requires semantic independence:** Concurrency must be bounded and restricted to non-conflicting reads.
7. **Preflight budget enforcement:** Check token, call, and time budgets before dispatching work.
8. **Classify errors:** Distinguish invalid parameters from network drops and security denials.
9. **Human approval is a first-class state transition:** Suspend runs durably while waiting for human sign-off.
10. **A model `end_turn` is not business success:** Validate domain results outside the LLM.

## Official Documentation References

- [How Tool Use Works — Agent Loops](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Handling Tool Calls & Errors](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [Parallel Tool Use](https://platform.claude.com/docs/en/agents-and-tools/tool-use/parallel-tool-use)
- [Managing Tool-Related Context](https://platform.claude.com/docs/en/agents-and-tools/tool-use/manage-tool-context)
- [Building Effective Agents](https://www.anthropic.com/engineering/building-effective-agents)
