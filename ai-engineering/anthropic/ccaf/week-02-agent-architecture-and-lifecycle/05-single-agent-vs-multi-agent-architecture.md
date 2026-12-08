---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Single-Agent vs Multi-Agent Architecture

**CLAUDE ARCHITECT · WEEK 2 · MODULE 5**  
*Delegation · Coordination · Context Isolation · Parallel Execution*

---

In Module 4, we studied how an agent creates plans, selects actions, and revises its approach based on evidence.

Now we ask a fundamental architectural question:

> **Should one agent perform the entire task, or should it delegate parts of the work to multiple specialized agents?**

This decision impacts context budgeting, orchestration complexity, operating cost, latency, permissions, fault isolation, and reconciliation.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> A multi-agent system is a **coordination architecture**, not automatically a smarter version of a single agent. Use multiple agents when meaningful independence, specialization, or context isolation creates enough value to justify the coordination overhead.

Anthropic's research on multi-agent architectures found that parallel sub-agents are especially valuable for complex, independently explorable problems. However, multi-agent systems use significantly more tokens and introduce coordination latency; always begin with a single agent or workflow before adding multi-agent complexity.

## Learning Objectives

By the end of this module, you should understand:

1. What constitutes a single-agent versus a multi-agent system.
2. Why multiple model calls do not automatically create a multi-agent system.
3. Coordinator–worker, hierarchical, and peer-to-peer (blackboard) architectures.
4. Delegation, task decomposition, and context isolation.
5. Parallel execution and dependency synchronization (fan-out / fan-in).
6. Aggregating, validating, and reconciling conflicting worker outputs.
7. Budget boundaries, fault containment, and security scoping across workers.
8. Complete Python implementations of single-call, parallel, and multi-agent systems.
9. Recognizing when multi-agent architecture is counterproductive.

---

# Part 1 — Single Agent vs Multi-Agent

## 1.1 Single-Agent Architecture

In a single-agent system, one agent receives a goal and repeatedly executes an observe-decide-act loop.

```mermaid
flowchart TD
    User["User Goal"] --> Agent["Single Agent<br/><i>(Unified Reasoning Loop & Evolving Context)</i>"]
    Agent <--> ToolA["Tool A: Database Docs"]
    Agent <--> ToolB["Tool B: Security Specs"]
    Agent <--> ToolC["Tool C: Deployment Config"]
    Agent --> Output["Final Unified Output"]

```

A single agent can perform diverse tasks sequentially. It does not become inferior simply because it works alone. For many bounded tasks, a single agent is easier to trace, debug, and budget.

## 1.2 Multi-Agent Architecture (Coordinator–Worker)

A multi-agent system separates execution into multiple independent agent contexts working toward a shared goal:

```mermaid
flowchart TD
    User["User Goal"] --> Coord["Coordinator / Lead Agent<br/><i>Decompose · Delegate · Synthesize</i>"]
    Coord --> Dec{"Task Delegation"}

    Dec --> WA["Worker A (Database Specialist)<br/><i>Dedicated context & tools</i>"]
    Dec --> WB["Worker B (Security Specialist)<br/><i>Dedicated context & tools</i>"]
    Dec --> WC["Worker C (Reliability Specialist)<br/><i>Dedicated context & tools</i>"]

    WA --> RA["Database Findings"]
    WB --> RB["Security Findings"]
    WC --> RC["Reliability Findings"]

    RA & RB & RC --> Agg["Aggregator & Synthesis Verifier"]
    Agg --> Final["Consolidated Architecture Report"]

```

Each worker operates within its own bounded context window and toolset, producing a focused summary back to the coordinator.

## 1.3 What Makes a Worker an Agent?

| Architecture | Description | Multi-Agent? |
| :--- | :--- | :---: |
| **Iterative Single Agent** | One Claude loop making 10 tool calls sequentially | No |
| **Parallel LLM Prompts** | Application triggers 3 one-shot LLM calls in parallel | No (Parallel Workflow) |
| **Delegated Multi-Agent** | Coordinator dispatches goals to independent agentic tool loops | **Yes** |

---

# Part 2 — Why Use Multiple Agents?

```mermaid
flowchart LR
    subgraph Motive1["1. Independent Exploration"]
        M1["Parallelize disjoint research domains"]
    end
    subgraph Motive2["2. Capability Specialization"]
        M2["Scope tools & prompts per domain"]
    end
    subgraph Motive3["3. Context Isolation"]
        M3["Prevent context window bloat & pollution"]
    end

```

## 2.1 Context Isolation & Information Distillation

In large investigations, reading dozens of documents in a single context window triggers context rot and exhausts capacity. Multi-agent designs isolate noise:

```mermaid
flowchart TD
    subgraph Workers["Independent Worker Contexts (Detailed Exploration)"]
        direction LR
        W1["Database Worker<br/>(Reads 15k tokens of SQL schemas)"]
        W2["Security Worker<br/>(Reads 20k tokens of IAM policies)"]
        W3["Reliability Worker<br/>(Reads 18k tokens of error logs)"]
    end

    subgraph CoordinatorContext["Coordinator Context (Clean Synthesis)"]
        direction TB
        C1["Synthesizes three 500-token summaries into final report"]
    end

    W1 -->|"500 token summary + citations"| C1
    W2 -->|"500 token summary + citations"| C1
    W3 -->|"500 token summary + citations"| C1

```

---

# Part 3 — Core Multi-Agent Coordination Topologies

## 3.1 Centralized Coordinator–Worker

The coordinator breaks down the task, selects specialists, dispatches sub-tasks, and merges findings. Specialists do not communicate directly with each other.

## 3.2 Peer-to-Peer / Blackboard Architecture

Agents communicate asynchronously through a shared durable state store (blackboard):

```mermaid
flowchart TD
    subgraph Specialists["Autonomous Specialist Agents"]
        direction LR
        A1["Code Review Agent"]
        A2["Database Agent"]
        A3["Security Agent"]
    end

    subgraph State["Shared Blackboard / State Store"]
        BB[("Durable Coordination Blackboard<br/><i>Task claims · Findings · Evidence pointers</i>")]
    end

    A1 <--> BB
    A2 <--> BB
    A3 <--> BB

```

---

# Part 4 — Parallel Execution & Fan-Out / Fan-In

```mermaid
flowchart TD
    Start["1. User Request"] --> FanOut{"2. Fan-Out Tasks"}
    
    FanOut --> T1["Task 1: Database Audit"]
    FanOut --> T2["Task 2: Security Review"]
    FanOut --> T3["Task 3: Reliability Review"]
    
    T1 --> R1["Worker 1 Results"]
    T2 --> R2["Worker 2 Results"]
    T3 --> R3["Worker 3 Results"]
    
    R1 & R2 & R3 --> FanIn["3. Fan-In & Cross-Domain Verification<br/><i>Detect contradictory findings & merge</i>"]
    FanIn --> Final["4. Deliver Final Analysis"]

```

---

# Part 5 — Python Implementation: Comparative Architectures

Let's implement three approaches to the same architectural review task:

## 5.1 Baseline: Single-Call Review

```python
import os
import anthropic

MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

DOCUMENTS = {
    "database": "PostgreSQL: pool_size=20, acquire_timeout=5s.",
    "security": "Auth: JWT bearer tokens, 15m expiration. No MFA on internal endpoints.",
    "reliability": "Replicas: 4 application instances. Database max sockets = 100.",
}

def single_call_review() -> str:
    client = anthropic.Anthropic()
    context = "\n\n".join(f"[{k.upper()}]: {v}" for k, v in DOCUMENTS.items())

    response = client.messages.create(
        model=MODEL,
        max_tokens=2048,
        system="You are an enterprise architect. Identify cross-cutting system risks.",
        messages=[{"role": "user", "content": f"Review this architecture:\n\n{context}"}],
    )
    return response.content[0].text

```

## 5.2 Parallel Specialists (Async LLM Workflow)

```python
import asyncio
import anthropic

SPECIALISTS = {
    "database": "You are a database architect. Analyze connection management and query risks.",
    "security": "You are a cybersecurity specialist. Analyze authentication and network exposure.",
    "reliability": "You are an SRE. Analyze redundancy, scaling limits, and failure modes.",
}

async def review_domain(client: anthropic.AsyncAnthropic, domain: str, text: str) -> str:
    resp = await client.messages.create(
        model=MODEL,
        max_tokens=1024,
        system=SPECIALISTS[domain],
        messages=[{"role": "user", "content": f"Analyze this domain specification:\n\n{text}"}],
    )
    return f"### {domain.upper()} FINDINGS\n{resp.content[0].text}"

async def parallel_specialist_review() -> str:
    client = anthropic.AsyncAnthropic()
    tasks = [review_domain(client, domain, DOCUMENTS[domain]) for domain in DOCUMENTS]
    findings = await asyncio.gather(*tasks)

    # Coordinator synthesis
    synthesis = await client.messages.create(
        model=MODEL,
        max_tokens=2048,
        system="You are the lead architect. Synthesize specialist findings into an executive report.",
        messages=[{"role": "user", "content": "\n\n".join(findings)}],
    )
    return synthesis.content[0].text

```

## 5.3 Full Multi-Agent System (Coordinator + Agentic Tool-Using Workers)

```python
import asyncio
from dataclasses import dataclass
import json
import anthropic

@dataclass(frozen=True)
class DelegatedTask:
    task_id: str
    domain: str
    instructions: str
    allowed_doc: str

TOOLS = [
    {
        "name": "read_doc",
        "description": "Read document for analysis.",
        "input_schema": {
            "type": "object",
            "properties": {"doc_id": {"type": "string"}},
            "required": ["doc_id"],
        },
    }
]

async def run_worker(client: anthropic.AsyncAnthropic, task: DelegatedTask) -> str:
    """Independent agent tool-use loop with its own context."""
    messages = [{"role": "user", "content": task.instructions}]

    for _ in range(4):  # Bounded to 4 turns per worker
        resp = await client.messages.create(
            model=MODEL,
            max_tokens=1024,
            system=f"You are a specialized {task.domain} agent. Gather evidence and report findings.",
            messages=messages,
            tools=TOOLS,
        )

        if resp.stop_reason == "end_turn":
            return resp.content[0].text

        elif resp.stop_reason == "tool_use":
            messages.append({"role": "assistant", "content": resp.content})
            results = []
            for b in resp.content:
                if b.type == "tool_use":
                    doc = DOCUMENTS.get(b.input.get("doc_id", ""), "Not found")
                    results.append({"type": "tool_result", "tool_use_id": b.id, "content": doc})
            messages.append({"role": "user", "content": results})

    return "Worker reached turn limit without concluding."

async def run_multi_agent_system() -> str:
    client = anthropic.AsyncAnthropic()
    tasks = [
        DelegatedTask("t1", "Database", "Read 'database' and evaluate pool capacity.", "database"),
        DelegatedTask("t2", "Security", "Read 'security' and identify auth vulnerabilities.", "security"),
        DelegatedTask("t3", "Reliability", "Read 'reliability' and calculate socket saturation.", "reliability"),
    ]

    # Parallel agent execution
    worker_results = await asyncio.gather(*(run_worker(client, t) for t in tasks))

    # Lead synthesis
    synth = await client.messages.create(
        model=MODEL,
        max_tokens=2048,
        system="Lead Architect: Synthesize worker findings into a unified risk roadmap.",
        messages=[{"role": "user", "content": "\n\n".join(worker_results)}],
    )
    return synth.content[0].text

if __name__ == "__main__":
    report = asyncio.run(run_multi_agent_system())
    print("Multi-Agent Final Synthesis:\n", report)

```

---

# Part 6 — Production Multi-Agent Architecture

```mermaid
flowchart TD
    Coord["Coordinator Engine<br/><i>Task decomposition & scheduling</i>"] --> Store[("Durable Task Queue / Store<br/><i>PostgreSQL / Redis</i>")]
    Store --> W1["Worker Instance A (Database)"]
    Store --> W2["Worker Instance B (Security)"]
    Store --> W3["Worker Instance C (SRE)"]

    W1 --> ResStore[("Result & Artifact Store<br/><i>Structured findings, citations & token metrics</i>")]
    W2 --> ResStore
    W3 --> ResStore

    ResStore --> Agg["Aggregator & Verification Stage<br/><i>Conflict detection & cross-validation</i>"]
    Agg --> Outcome["Final Verified Outcome"]

```

---

# Part 7 — Architectural Trade-offs & When NOT to Use Multi-Agent

| Factor | Single Agent | Multi-Agent System |
| :--- | :--- | :--- |
| **Orchestration Complexity** | Low (single loop) | High (queues, retries, fan-out/in) |
| **Token Consumption & Cost** | Baseline | **3x–10x higher** (redundant prompts & context) |
| **End-to-End Latency** | Sequential turns | Faster wall-clock for parallel work; higher total CPU |
| **Context Quality** | High context rot risk for huge tasks | Clean, isolated contexts per specialist |
| **Debugging & Observability** | Easy single-trace inspection | Complex distributed tracing required |
| **Failure Surface** | Single point of failure | Partial worker failures require reconciliation |

> [!WARNING]
> **Anti-Pattern Warning:**  
> Do not use multiple agents for tightly coupled sequential reasoning. If Task B depends entirely on the detailed output of Task A, running two agents adds serialization overhead and token waste without benefit. Use a single agent or a structured prompt chain instead.

---

# Module 5 — Knowledge Consolidation

## Ten Principles to Retain

1. **Multi-agent is a coordination architecture:** It is not inherently smarter than a single agent.
2. **Context isolation is the primary superpower:** Keep specialized contexts clean and focused.
3. **Multiple calls $\neq$ Multiple agents:** Parallel one-shot prompts are workflows, not agents.
4. **Independent tasks justify parallelization:** Fan-out works when problems can be investigated in isolation.
5. **Decouple workers from coordinators:** Workers return distilled findings and evidence pointers.
6. **Enforce tool permissions per specialist:** The database agent should not hold credentials to deployment tools.
7. **Reconcile conflicting findings deterministically:** Build aggregator stages that detect contradictions.
8. **Budget tokens and costs per worker:** Prevent one runaway sub-agent from draining system quotas.
9. **Durable task queues enable scale:** Production multi-agent systems rely on databases or message brokers.
10. **Start with a single agent:** Add multi-agent complexity only when context limits or parallelization demand it.

## Official Documentation References

- [Anthropic — Building Effective Agents](https://www.anthropic.com/engineering/building-effective-agents)
- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Prompt Engineering & Sub-agents](https://platform.claude.com/docs/en/build-with-claude/prompt-engineering)
- [Managing Context Across Agents](https://platform.claude.com/docs/en/agents-and-tools/tool-use/manage-tool-context)
