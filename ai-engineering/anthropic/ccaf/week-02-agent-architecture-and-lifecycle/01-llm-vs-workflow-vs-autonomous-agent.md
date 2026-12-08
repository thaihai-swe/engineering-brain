---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# LLM vs Workflow vs Autonomous Agent

**CLAUDE ARCHITECT · WEEK 2 · MODULE 1**  
*Agent Architecture · Control Flow · Autonomy · Python*

---

In Week 1, we learned how to integrate Claude into an application using the Messages API, manage context and state, process structured outputs, and enforce security boundaries.

Now we enter **Agent Architecture**.

The foundational question is no longer simply *how* to call Claude. It is:

> **Who determines what the system should do next — your application code or the model?**

That question establishes the difference between an LLM-powered application, a predefined workflow, and an autonomous agent.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> Agent autonomy is about **who controls the sequence of decisions and actions**, not merely whether the application calls an LLM or uses tools.

Anthropic's research guide *Building Effective Agents* makes this distinction explicitly: workflows follow predefined orchestration paths, while agents dynamically direct their own processes and tool usage. Always start with the simplest architecture that meets the task's needs.

## Learning Objectives

By the end of this module, you should understand:

1. What distinguishes an LLM call, an augmented LLM, a workflow, and an agent.
2. Why tool use alone does not make a system autonomous.
3. How deterministic control flow differs from model-directed control flow.
4. How to reason across the two dimensions of agent autonomy (flexibility vs authority).
5. When to choose single calls, workflows, or autonomous agents.
6. How to implement each architecture in Python with Claude.
7. How bounded autonomy, policy gates, budgets, and human approvals work.
8. How all six Week 1 modules support agent architecture.

---

# Part 1 — The Foundational Distinction

## 1.1 A Model is Not an Agent

A large language model is a computational component that processes input context and generates output.

### Architecture A — Single LLM Call

```mermaid
flowchart LR
    User["User Request"] --> Claude["Claude Model<br/><i>(Single Inference)</i>"] --> Resp["Generated Response"]

```

Example:
> Summarize this architecture document in five paragraphs.

The application supplies the document and instructions. Claude generates the summary in a single turn. No dynamic tool selection or ongoing decision loop is necessary. Model intelligence and system autonomy are completely separate dimensions.

## 1.2 What is an Augmented LLM?

An augmented LLM is a model equipped with supporting capabilities:
- Retrieval-augmented generation (RAG) over documents.
- Access to fixed tools or external APIs.
- Conversation session memory supplied by an application.
- Structured-output constraints and validators.

### Architecture B — Retrieval-Augmented LLM

```mermaid
flowchart TD
    User["User Question"] --> Retrieval["Document Retrieval<br/><i>(Vector DB / BM25)</i>"]
    Retrieval --> Claude["Claude Model + Retrieved Evidence"]
    Claude --> Resp["Grounded Response"]

```

Even though this application retrieves documents, it still follows a fixed sequence:
1. Retrieve documents.
2. Send evidence to Claude.
3. Validate the answer.
4. Return the result.

The model does not decide which processing stage happens next. Therefore, this is an **augmented LLM**, not an autonomous agent.

---

# Part 2 — What is a Workflow?

A workflow is an application that coordinates a set of **predefined processing steps**. Those steps may include deterministic code, LLM calls, tool invocations, conditional branches, and human review.

The defining characteristic: **the application specifies the control flow.**

## 2.1 Example: Invoice-Processing Workflow

```mermaid
flowchart TD
    A["1. Receive Invoice"] --> B["2. Extract Fields with Claude"]
    B --> C["3. Validate Extracted Amounts (Code)"]
    C --> D["4. Compare Against Purchase Order (DB)"]
    D --> E["5. Evaluate Approval Requirements"]
    E --> F{"Approval Decision"}
    F -->|"Compliant"| G["Approve & Pay"]
    F -->|"Discrepancy"| H["Request Human Review"]

```

Claude helps interpret the invoice text, but Claude does not decide whether the organization should skip validation or bypass approval rules. Those stages are hard-coded into the application.

## 2.2 Deterministic Orchestration ≠ Deterministic Model Output

$$\text{Deterministic Orchestration} \neq \text{Deterministic Model Output}$$

Even when the execution pipeline is strictly deterministic:
```python
extract_invoice()
validate_invoice()
check_purchase_order()
request_approval()

```
The output of `extract_invoice()` is probabilistic. The application compensates through validation, explicit branches, retries, and authoritative database checks.

## 2.3 Conditional Workflows

A predefined workflow does not have to be a straight line:

```mermaid
flowchart TD
    Val["Validate Extracted Invoice"] --> Cond{"Amount > Approval Threshold?"}
    Cond -- Yes --> Req["Route to Manager Approval Workflow"]
    Cond -- No --> Cont["Continue Automated Payment"]

```

Both branches are defined in advance. The application evaluates the condition and routes accordingly.

## 2.4 Common Workflow Patterns

Anthropic identifies five core patterns for LLM orchestration:

```mermaid
flowchart TD
    subgraph P1["1. Prompt Chaining"]
        direction LR
        C1["LLM Step 1"] --> C2["LLM Step 2"] --> C3["LLM Step 3"]
    end

    subgraph P2["2. Routing"]
        direction TB
        R_In["Input"] --> R_Classifier{"LLM Router"}
        R_Classifier --> R_A["Specialized Flow A"]
        R_Classifier --> R_B["Specialized Flow B"]
    end

    subgraph P3["3. Parallelization"]
        direction TB
        P_In["Task"] --> P_W1["Worker 1"] & P_W2["Worker 2"] & P_W3["Worker 3"]
        P_W1 & P_W2 & P_W3 --> P_Agg["Aggregator"]
    end

```

| Pattern | Control Structure | Suitable Use Case |
| :--- | :--- | :--- |
| **Prompt Chaining** | Fixed sequential LLM steps | Writing, editing, then verifying |
| **Routing** | Classifier selects predefined paths | Triage and specialized domain handling |
| **Parallelization** | Concurrent independent subtasks | Section-by-section document analysis |
| **Orchestrator–Workers** | Central coordinator delegates subtasks | Complex analysis with variable breakdown |
| **Evaluator–Optimizer** | Iterative generate-critique-refine loop | Code generation and refinement |

---

# Part 3 — What Makes a System an Agent?

An agent is a system where **the model dynamically influences the sequence of actions** taken toward a goal.

Instead of writing every step into code, the developer provides Claude with a goal and a set of tools. Claude iteratively chooses which tools to call based on the outcome of previous steps.

## 3.1 The Agent Execution Loop

```mermaid
flowchart TD
    Goal["User Goal"] --> Dec["Claude Evaluates Context & Decides Next Action"]
    Dec --> Check{"Action Requested?<br/><code>stop_reason == 'tool_use'</code>"}
    Check -- Yes --> Gate["Mandatory Tool Policy Gate<br/><i>(Validate & Authorize)</i>"]
    Gate --> Exec["Execute Authorized Tool"]
    Exec --> Feed["Append tool_result to Messages"]
    Feed --> Dec
    Check -- No (end_turn) --> Valid["Validate Final Result"]
    Valid --> Done["Complete or Escalate"]

```

The fundamental agent cycle is:

$$\text{Observe} \longrightarrow \text{Decide} \longrightarrow \text{Act} \longrightarrow \text{Observe}$$

## 3.2 Autonomy ≠ Unlimited Authority

An agent can have high autonomy in planning while having strictly restricted permissions:

```mermaid
flowchart LR
    subgraph HighFlexibility["Permitted Autonomous Actions"]
        direction TB
        A1["Search repository files"]
        A2["Read code modules"]
        A3["Trace call trees"]
        A4["Propose refactoring patches"]
    end

    subgraph StrictlyProhibited["Restricted Actions (Hard Policy Boundary)"]
        direction TB
        B1["Delete production files"]
        B2["Push directly to main branch"]
        B3["Access customer credentials"]
        B4["Deploy without human sign-off"]
    end

```

> [!IMPORTANT]
> **Planning Flexibility vs Execution Authority:**  
> Decision autonomy is not execution authority. You can grant an agent vast investigative freedom while keeping an iron-clad policy gate around consequential side effects.

---

# Part 4 — Comparing the Three Paradigms

```mermaid
flowchart LR
    subgraph SingleCall["1. Single Call"]
        direction TB
        SC_In["Input"] --> SC_M["Claude"] --> SC_Out["Output"]
    end

    subgraph Workflow["2. Predefined Workflow"]
        direction TB
        WF_1["Extract"] --> WF_M1["Claude"] --> WF_2["Rule Check"] --> WF_M2["Claude Summary"]
    end

    subgraph Agent["3. Autonomous Agent"]
        direction TB
        AG_Goal["Goal"] --> AG_Loop["Dynamic Loop<br/>(Decide ⇄ Act)"] --> AG_Done["Goal Achieved"]
    end

```

| Dimension | Single LLM Call | Predefined Workflow | Autonomous Agent |
| :--- | :--- | :--- | :--- |
| **Primary Controller** | Application | Application-defined flow | Model within runtime bounds |
| **Next Step Selection** | None (one-shot) | Predetermined branches | Dynamically chosen by model |
| **Number of Model Calls** | Exactly 1 | 1 or more (fixed structure) | Variable (iterative loop) |
| **Tool Usage** | None or fixed upfront | Scheduled by code | Dynamically selected by Claude |
| **Predictability** | High | High structural determinism | Variable exploration path |
| **Cost & Latency** | Lowest | Predictable | Variable (grows with turns) |
| **Best Suited For** | Bounded transformations | Standard business processes | Open-ended investigation & problem solving |

---

# Part 5 — The Two Dimensions of Autonomy

Autonomy is not binary. It exists along two orthogonal axes: **Decision Flexibility** and **Execution Authority**.

```mermaid
flowchart TD
    subgraph Quadrants["Autonomy & Risk Quadrants"]
        direction TB
        Q1["<b>High Flexibility / Low Authority</b><br/><i>Read-Only Research Agent</i><br/>Explores codebase, searches documents. Low operational risk."]
        Q2["<b>High Flexibility / High Authority</b><br/><i>Fully Autonomous DevOps Agent</i><br/>Explores issues AND applies production changes. High risk; requires human-in-the-loop."]
        Q3["<b>Low Flexibility / Low Authority</b><br/><i>Basic Summarizer / Classifier</i><br/>Processes single prompt. Minimal risk."]
        Q4["<b>Low Flexibility / High Authority</b><br/><i>Automated Payment Workflow</i><br/>Strict deterministic steps, but commits money. High financial risk."]
    end

```

> [!TIP]
> A read-only research agent with high decision autonomy often carries **less operational risk** than a deterministic workflow that has the authority to transfer funds.

---

# Part 6 — Python Implementations: From Single Call to Agent

## 6.1 Pattern 1: Single LLM Call

```python
import os
import anthropic

client = anthropic.Anthropic()
MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

def review_code_single_call(code: str) -> str:
    response = client.messages.create(
        model=MODEL,
        max_tokens=2048,
        system=(
            "You are a senior Python architect. "
            "Identify specific reliability risks. "
            "Do not invent behavior not supported by the code."
        ),
        messages=[
            {
                "role": "user",
                "content": f"Review this code:\n\n{code}",
            }
        ],
    )
    if response.stop_reason != "end_turn":
        raise RuntimeError(f"Incomplete response: {response.stop_reason}")

    return "\n".join(
        block.text for block in response.content if block.type == "text"
    )

```

## 6.2 Pattern 2: Predefined Workflow (Prompt Chaining)

```python
import os
import anthropic

client = anthropic.Anthropic()
MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

def ask_claude(system_prompt: str, user_content: str) -> str:
    response = client.messages.create(
        model=MODEL,
        max_tokens=2048,
        system=system_prompt,
        messages=[{"role": "user", "content": user_content}],
    )
    if response.stop_reason != "end_turn":
        raise RuntimeError(f"Unexpected stop: {response.stop_reason}")
    return "\n".join(
        block.text for block in response.content if block.type == "text"
    )

def review_workflow(code: str) -> str:
    # Stage 1: Technical Analysis
    findings = ask_claude(
        system_prompt="You are a Python reliability reviewer. Identify bugs and reliability risks.",
        user_content=f"Code to analyze:\n\n{code}"
    )

    # Stage 2: Synthesis & Prioritization
    report = ask_claude(
        system_prompt="You are an engineering manager. Convert findings into an executive report.",
        user_content=f"Raw technical findings:\n\n{findings}"
    )

    return report

```

The sequence is strictly hardcoded: Stage 1 $\to$ Stage 2. The model cannot choose to read other files or alter the sequence.

## 6.3 Pattern 3: Bounded Autonomous Agent

Now let's build an agent that can dynamically inspect documents before answering:

```python
import json
import os
from typing import Any, Dict, List
import anthropic

client = anthropic.Anthropic()
MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

# 1. Define Tool Catalog
TOOLS = [
    {
        "name": "list_documents",
        "description": "List available architecture documents and their identifiers.",
        "input_schema": {
            "type": "object",
            "properties": {},
            "additionalProperties": False,
        },
    },
    {
        "name": "read_document",
        "description": "Read an architecture document by its ID.",
        "input_schema": {
            "type": "object",
            "properties": {
                "document_id": {"type": "string"}
            },
            "required": ["document_id"],
            "additionalProperties": False,
        },
    },
]

# Simulated Authoritative Document Store
DOCUMENTS = {
    "db-design": "Database Design: Uses a connection pool with maximum size of 20.",
    "reliability": "Reliability Standards: Acquisition timeout is 5 seconds. Max 3 retries.",
    "deployment": "Deployment: The service runs across 4 container replicas.",
}

# 2. Tool Policy & Execution Dispatcher
def execute_tool(name: str, arguments: Dict[str, Any]) -> Any:
    if name == "list_documents":
        return sorted(DOCUMENTS.keys())
    elif name == "read_document":
        doc_id = arguments.get("document_id")
        if doc_id not in DOCUMENTS:
            return f"Error: Document '{doc_id}' not found."
        return DOCUMENTS[doc_id]
    raise ValueError(f"Unauthorized or unknown tool: {name}")

# 3. Bounded Agent Execution Loop
def run_document_agent(user_request: str, max_turns: int = 8) -> str:
    messages: List[Dict[str, Any]] = [
        {"role": "user", "content": user_request}
    ]

    for turn in range(max_turns):
        response = client.messages.create(
            model=MODEL,
            max_tokens=2048,
            system=(
                "You are an architecture analyst. Use available tools to gather evidence "
                "before forming a conclusion. Clearly cite observations."
            ),
            messages=messages,
            tools=TOOLS,
            tool_choice={"type": "auto"}
        )

        # Condition A: Model has finished and provided an answer
        if response.stop_reason == "end_turn":
            return "\n".join(
                block.text for block in response.content if block.type == "text"
            )

        # Condition B: Model requests tool execution
        elif response.stop_reason == "tool_use":
            # Append assistant message (contains tool_use blocks)
            messages.append({"role": "assistant", "content": response.content})

            tool_results = []
            for block in response.content:
                if block.type == "tool_use":
                    result = execute_tool(block.name, block.input)
                    tool_results.append({
                        "type": "tool_result",
                        "tool_use_id": block.id,
                        "content": json.dumps(result) if not isinstance(result, str) else result
                    })

            # Append user message (contains tool_result blocks)
            messages.append({"role": "user", "content": tool_results})

        else:
            raise RuntimeError(f"Unexpected stop reason: {response.stop_reason}")

    raise TimeoutError("Agent exceeded maximum allowed turns without reaching conclusion.")

# Demonstration
if __name__ == "__main__":
    query = "What is the total potential connection load on our database across all replicas?"
    print(run_document_agent(query))

```

---

# Part 7 — Hybrid Architecture: The Enterprise Pattern

In production, the most robust pattern is an **agent embedded within a deterministic workflow**:

```mermaid
flowchart TD
    A1["1. Deterministic Intake & Authentication"] --> A2["2. Bounded Investigation Agent"]

    subgraph AgentLoop["Exploratory Phase (Bounded Agent)"]
        direction TB
        L1["Search Evidence"] --> L2["Read Documents"] --> L3["Synthesize Findings"]
        L1 -.-> L3
    end

    A2 --> AgentLoop
    AgentLoop --> A3["3. Independent Verification Gate"]
    A3 --> A4["4. Human-in-the-Loop Approval"]
    A4 --> A5["5. Authorized Execution & Durable Audit Log"]

```

This gives the system exploratory flexibility where evidence is variable, while guaranteeing strict corporate governance over consequential actions.

---

# Part 8 — Architecture Economics & Resource Budgets

Every iteration in an agent loop incurs token latency and cost:

$$C_{\text{run}} = \sum_{i=1}^{N} C_{\text{model},i} + \sum_{j=1}^{M} C_{\text{tool},j} + C_{\text{infrastructure}}$$

## 8.1 Defensive Agent Limits

```python
from dataclasses import dataclass
from decimal import Decimal

@dataclass(frozen=True)
class AgentLimits:
    max_model_calls: int = 12
    max_tool_calls: int = 24
    max_input_tokens: int = 150_000
    max_output_tokens: int = 24_000
    max_duration_seconds: int = 180
    max_cost_usd: Decimal = Decimal("1.50")

```

---

# Part 9 — Connecting All Six Week 1 Modules

An agent runtime is the integration point for everything learned in Week 1:

```mermaid
flowchart TD
    User["User Goal & Authenticated Principal"] --> Runtime["Agent Runtime Engine"]

    subgraph CoreRuntime["Runtime Subsystems"]
        Sess["Session Manager<br/><i>(Week 1, Mod 5)</i>"]
        Ctx["Context Builder & Compaction<br/><i>(Week 1, Mods 2–3)</i>"]
        Loop["Execution Loop & Lifecycle<br/><i>(Week 1, Mod 4)</i>"]
        Gate["Tool Policy Gate<br/><i>(Week 1, Mod 6)</i>"]
    end

    Runtime --> Sess
    Runtime --> Ctx
    Runtime --> Loop
    Runtime --> Gate

    Loop <-->|"Messages API (Mod 1)"| Claude["Claude Model"]
    Gate <-->|"Execute Authorized Actions"| Tools["Authorized Tools & External APIs"]

```

| Week 1 Module | Role in Agent Runtime |
| :--- | :--- |
| **1. Claude API** | Dispatches HTTP requests and retrieves typed message blocks |
| **2. Message Structure** | Handles `tool_use`, `tool_result`, and preserves multi-turn protocol history |
| **3. Context & Tokens** | Enforces context budgets and optimizes prompts via caching |
| **4. Stop Reasons** | Evaluates control signals (`end_turn`, `tool_use`, `max_tokens`) |
| **5. Stateful Systems** | Persists session runs, enforces concurrency locks, and logs idempotency keys |
| **6. Reliability & Security** | Enforces mandatory tool policy gates and validates outputs |

---

# Module 1 — Knowledge Consolidation

## Ten Principles to Retain

1. **An LLM is a component, not an agent:** Intelligence is not autonomy.
2. **Augmentation is not autonomy:** RAG and tools in a fixed sequence remain a workflow.
3. **Workflows define control flow:** Predictable business steps belong in application code.
4. **Agents direct their action sequence:** Claude chooses next actions based on observations.
5. **Autonomy is two-dimensional:** Separate decision flexibility from execution authority.
6. **Autonomy must be bounded:** Enforce hard constraints on calls, tokens, time, and tools.
7. **The tool loop is the core engine:** Decide $\to$ Act $\to$ Observe $\to$ Repeat.
8. **Hybrid design is the production standard:** Place flexible agents inside controlled workflows.
9. **Prefer simplicity:** Do not use an agent when a single call or workflow is sufficient.
10. **The runtime owns completion:** Model `end_turn` is not proof of business task success.

## Recommended Official Reading

- [Anthropic — Building Effective Agents](https://www.anthropic.com/engineering/building-effective-agents)
- [Common Agent Architecture Patterns](https://claude.com/resources/guides/building-effective-ai-agents/common-architecture-patterns)
- [Building a Tool-Using Agent](https://platform.claude.com/docs/en/agents-and-tools/tool-use/build-a-tool-using-agent)
- [Tool-Use Architecture & Best Practices](https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview)
- [Anthropic Python SDK Tool Runner](https://platform.claude.com/docs/en/agents-and-tools/tool-use/tool-runner)
