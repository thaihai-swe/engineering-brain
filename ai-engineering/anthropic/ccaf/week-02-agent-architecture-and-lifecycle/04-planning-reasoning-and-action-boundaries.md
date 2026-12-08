---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Planning, Reasoning & Action Boundaries

**CLAUDE ARCHITECT · WEEK 2 · MODULE 4**  
*Planning Architecture · Decision Making · Policy Enforcement · Python*

---

In Module 1, we learned the difference between LLM applications, workflows, and autonomous agents. In Module 2, we implemented the execution loop, and in Module 3, we studied protocol invariants and tool dispatch semantics.

Now we examine how an agent decides **what to do next**.

An agent can have a robust execution loop and still fail if it pursues irrelevant paths, loops endlessly, follows stale assumptions, or attempts operations outside its authority. The execution loop provides the mechanism for taking actions; planning and reasoning determine how that mechanism is used toward a goal.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> A model-generated plan represents **proposed intent, not permission to execute**. The agent runtime must independently validate plans, actions, evidence, and completion.

## Learning Objectives

By the end of this module, you should understand:

1. The critical boundaries separating reasoning, planning, decision-making, and execution.
2. Trade-offs between reactive execution, planning-first, and dynamic replanning.
3. Modeling plans as structured Directed Acyclic Graphs (DAGs).
4. How an agent selects its next action based on context and dependency readiness.
5. Evaluating evidence and managing plan drift.
6. Enforcing tool permissions, approval boundaries, and action budgets.
7. End-to-end Python implementation of a structured planning agent.

---

# Part 1 — Reasoning, Planning, Decision-Making, and Acting

These four concepts describe distinct architectural layers:

| Concept | Core Question | Architectural Responsibility |
| :--- | :--- | :--- |
| **Reasoning** | What can be deduced from current facts? | Model inference over supplied context |
| **Planning** | What sequence of actions will achieve the goal? | Generating structured dependency steps |
| **Decision-Making** | Which specific action should execute now? | Selecting the next eligible ready step |
| **Execution** | How is the selected action safely carried out? | Application policy gate and tool dispatcher |

```mermaid
flowchart TD
    Goal["Goal & Context"] --> Reason["1. Reasoning<br/><i>Synthesize observations & constraints</i>"]
    Reason --> Plan["2. Planning<br/><i>Generate structured steps (DAG)</i>"]
    Plan --> Decide["3. Decision-Making<br/><i>Select next eligible ready step</i>"]
    Decide --> Gate["4. Policy & Authorization Gate<br/><i>Validate arguments & enforce permissions</i>"]
    Gate --> Exec["5. Tool Execution<br/><i>Perform authorized operation</i>"]
    Exec --> Obs["6. Observation & Evaluation<br/><i>Evaluate evidence & progress</i>"]
    Obs --> Check{"Goal Achieved or Plan Invalidated?"}
    Check -- "Revise Plan" --> Reason
    Check -- "Next Step" --> Decide
    Check -- "Completed" --> Done["Validate & Finalize Goal"]

```

> [!NOTE]
> Internal reasoning tokens (extended thinking) can inform a plan, but they are not execution state. A plan must exist as a structured data artifact if the application needs to inspect, approve, persist, or resume it.

---

# Part 2 — Reactive vs Planning-First vs Adaptive

```mermaid
flowchart TD
    subgraph Reactive["1. Reactive Execution"]
        direction TB
        R1["Observe Context"] --> R2["Choose Immediate Action"]
        R2 --> R3["Execute & Observe Result"]
        R3 --> R1
    end

    subgraph PlanningFirst["2. Planning-First Execution"]
        direction TB
        P1["Generate Plan (Steps 1..N)"] --> P2["Validate DAG Structure"]
        P2 --> P3["Execute Step by Step"]
        P3 --> P4["Final Verification"]
    end

    subgraph Adaptive["3. Adaptive Planning (Enterprise Pattern)"]
        direction TB
        A1["Formulate Initial Plan"] --> A2["Execute Step & Gather Evidence"]
        A2 --> A3{"Material Discovery / Drift?"}
        A3 -- Yes --> A4["Replanning & Re-validation"]
        A4 --> A2
        A3 -- No --> A5["Advance to Next Step"]
    end

```

| Dimension | Reactive Agent | Planning-First Agent | Adaptive Planning |
| :--- | :--- | :--- | :--- |
| **Adaptability** | Highest; immediate response to observations | Rigid; assumes initial plan remains valid | Balanced; dynamically updates plan |
| **Token Overhead** | Minimal upfront cost | One-time upfront planning tokens | Moderate; updates plan only on drift |
| **Complex Dependencies**| Prone to wandering and local optima | Strong alignment across multi-stage work | Excellent alignment with feedback |
| **Best Suited For** | Exploration, triage, ad-hoc search | Predictable migrations, pipelines | Engineering tasks, root cause analysis |

---

# Part 3 — Modeling Plans as Structured Data

A robust runtime does not treat plans as free-form Markdown bullet points. A plan is a structured Directed Acyclic Graph (DAG) with explicit dependency validation:

```mermaid
flowchart LR
    S1["Step 1: Inspect db-config<br/><i>(deps: none)</i>"] --> S2["Step 2: Inspect deployment replicas<br/><i>(deps: none)</i>"]
    S1 & S2 --> S3["Step 3: Analyze connection capacity<br/><i>(deps: S1, S2)</i>"]
    S3 --> S4["Step 4: Formulate recommendation<br/><i>(deps: S3)</i>"]

```

```json
{
  "goal": "Analyze database connection capacity risks",
  "steps": [
    {
      "id": "S1",
      "tool_name": "read_document",
      "arguments": {"document_id": "db-config"},
      "dependencies": []
    },
    {
      "id": "S2",
      "tool_name": "read_document",
      "arguments": {"document_id": "deployment"},
      "dependencies": []
    },
    {
      "id": "S3",
      "tool_name": "synthesize_analysis",
      "arguments": {"inputs": ["S1", "S2"]},
      "dependencies": ["S1", "S2"]
    }
  ]
}

```

---

# Part 4 — End-to-End Planning Architecture Flow

```mermaid
flowchart TD
    Start["User Goal & Auth Identity"] --> GenPlan["Generate Candidate Structured Plan"]
    GenPlan --> ValStruct["Validate Structural Invariants (DAG Cycles, Valid IDs)"]
    ValStruct --> ValSem["Validate Semantic Boundaries (Allowed tools, known docs)"]
    
    ValSem --> NextStep["Select Next Eligible Ready Step (Dependencies Met)"]
    NextStep --> Gate["Mandatory Tool Policy Gate"]
    Gate --> Exec["Execute Authorized Tool Operation"]
    Exec --> Record["Record Observation in Execution Ledger"]
    
    Record --> Eval{"Material Change / Discovery?"}
    Eval -- "Yes (Plan Invalidated)" --> Replan["Propose Plan Revision & Revalidate"]
    Replan --> NextStep
    Eval -- "No" --> CheckDone{"All Steps Completed?"}
    CheckDone -- "No" --> NextStep
    CheckDone -- "Yes" --> Verify["Synthesize & Validate Final Answer"]
    Verify --> Done["Complete Run"]

```

---

# Part 5 — Complete Python Planning Agent Implementation

Here is a fully runnable Python implementation featuring structured plan representation, DAG cycle detection, dependency resolution, execution limits, and plan revision:

```python
from dataclasses import dataclass, field
import json
import os
from typing import Any, Dict, List, Optional, Set
import anthropic

MODEL = os.environ.get("CLAUDE_MODEL", "claude-sonnet-5-5")

# 1. Authoritative Domain Data
DOCUMENTS = {
    "db-config": "PostgreSQL connection pool max_connections=20. Acquire timeout=5s.",
    "deployment": "4 container replicas deployed in cluster.",
    "network-policy": "Database security group permits max 100 concurrent ingress sockets.",
}

# 2. Plan Data Model & DAG Validation
@dataclass(frozen=True)
class PlanStep:
    id: str
    tool_name: str
    arguments: Dict[str, Any]
    dependencies: List[str] = field(default_factory=list)

@dataclass
class Plan:
    goal: str
    steps: List[PlanStep]

def validate_plan_dag(plan: Plan) -> None:
    """Validates uniqueness of IDs and ensures no circular dependencies exist."""
    step_ids = {s.id for s in plan.steps}
    if len(step_ids) != len(plan.steps):
        raise ValueError("Duplicate step IDs in plan!")

    # Check dependencies exist
    for step in plan.steps:
        for dep in step.dependencies:
            if dep not in step_ids:
                raise ValueError(f"Step '{step.id}' depends on non-existent step '{dep}'")

    # Cycle detection via topological sort
    in_degree = {s.id: len(s.dependencies) for s in plan.steps}
    adj: Dict[str, List[str]] = {s.id: [] for s in plan.steps}
    for step in plan.steps:
        for dep in step.dependencies:
            adj[dep].append(step.id)

    queue = [sid for sid, deg in in_degree.items() if deg == 0]
    visited = 0
    while queue:
        curr = queue.pop(0)
        visited += 1
        for neighbor in adj[curr]:
            in_degree[neighbor] -= 1
            if in_degree[neighbor] == 0:
                queue.append(neighbor)

    if visited != len(plan.steps):
        raise ValueError("Circular dependency detected in plan DAG!")

# 3. Security Principal & Tool Dispatcher
@dataclass(frozen=True)
class Principal:
    user_id: str
    allowed_documents: frozenset[str]

def execute_plan_step(step: PlanStep, principal: Principal) -> Any:
    if step.tool_name == "read_document":
        doc_id = step.arguments.get("document_id")
        if doc_id not in principal.allowed_documents:
            raise PermissionError(f"Access denied to '{doc_id}'")
        if doc_id not in DOCUMENTS:
            raise KeyError(f"Document '{doc_id}' does not exist.")
        return DOCUMENTS[doc_id]
    raise ValueError(f"Unknown tool: '{step.tool_name}'")

# 4. Step Readiness Selector
def get_ready_steps(plan: Plan, completed_step_ids: Set[str]) -> List[PlanStep]:
    """Returns steps whose dependencies are all satisfied and have not been executed."""
    ready = []
    for step in plan.steps:
        if step.id not in completed_step_ids:
            if all(dep in completed_step_ids for dep in step.dependencies):
                ready.append(step)
    return ready

# 5. Planning Agent Engine
def run_planning_agent(goal: str, principal: Principal) -> str:
    client = anthropic.Anthropic()

    # Generate Structured Plan using Claude
    planner_prompt = f"""Generate a structured execution plan to achieve this goal:
Goal: {goal}
Available documents: {sorted(DOCUMENTS.keys())}

Return valid JSON conforming to this schema:
{{
  "goal": "{goal}",
  "steps": [
    {{
      "id": "S1",
      "tool_name": "read_document",
      "arguments": {{"document_id": "name"}},
      "dependencies": []
    }}
  ]
}}"""

    resp = client.messages.create(
        model=MODEL,
        max_tokens=1024,
        messages=[{"role": "user", "content": planner_prompt}],
    )

    plan_raw = json.loads(resp.content[0].text)
    plan = Plan(
        goal=plan_raw["goal"],
        steps=[PlanStep(**s) for s in plan_raw["steps"]],
    )

    # Validate DAG Structure before executing anything
    validate_plan_dag(plan)

    observations: Dict[str, Any] = {}
    completed_steps: Set[str] = set()

    # Execute DAG steps
    while len(completed_steps) < len(plan.steps):
        ready = get_ready_steps(plan, completed_steps)
        if not ready:
            raise RuntimeError("Deadlock in plan execution: no steps ready to run!")

        # Execute ready steps
        for step in ready:
            obs = execute_plan_step(step, principal)
            observations[step.id] = obs
            completed_steps.add(step.id)

    # Synthesize Final Findings
    synth_prompt = f"""Goal: {goal}
Executed Observations:
{json.dumps(observations, indent=2)}

Provide the final synthesis and answer."""

    final_resp = client.messages.create(
        model=MODEL,
        max_tokens=1024,
        messages=[{"role": "user", "content": synth_prompt}],
    )
    return final_resp.content[0].text

# Demonstration
if __name__ == "__main__":
    p = Principal(
        user_id="alice",
        allowed_documents=frozenset({"db-config", "deployment", "network-policy"}),
    )
    answer = run_planning_agent("Assess connection socket risk between replicas and PostgreSQL.", p)
    print("Final Analysis:\n", answer)

```

---

# Part 6 — Action Boundaries & Plan Drift

## 6.1 What Causes Plan Drift?

1. **Initial Ignorance:** The planner assumed a local database existed, but observations reveal an external managed proxy.
2. **Missing Dependencies:** A referenced resource does not exist.
3. **Cascading Discoveries:** Document A cites Document B, which was not known at planning time.
4. **Context Saturation:** As intermediate outputs accumulate, early plan steps become obsolete.

## 6.2 Managing Plan Revisions

When an observation fundamentally alters the task:
1. **Preserve Completed Evidence:** Do not discard observations from already executed steps.
2. **Re-evaluate Unfinished Steps:** Remove redundant steps and append newly discovered dependencies.
3. **Re-validate the Revised DAG:** Run DAG cycle and schema checks on the updated plan before continuing.
4. **Enforce Budget Integrity:** A revision does not reset the run's tool or token budgets.

---

# Module 4 — Knowledge Consolidation

## Ten Principles to Retain

1. **Reasoning $\neq$ Planning $\neq$ Execution:** Separate deduction from step generation and authorization.
2. **Plans are hypotheses:** A plan is a working model of the task, subject to revision as evidence arrives.
3. **Model plans are not policy:** A step saying "Deploy to production" cannot bypass permissions.
4. **Model plans as structured DAGs:** Enforce step IDs, explicit dependencies, and cycle validation.
5. **Decouple generation from execution:** Validate plan structure and permissions before dispatching actions.
6. **Adaptive replanning handles discovery:** Update remaining steps while preserving confirmed observations.
7. **Detect deadlocks in plans:** Ensure ready steps are strictly computable via topological resolution.
8. **Plan drift requires budget bounds:** Revisions must respect overall run limits and timeout deadlines.
9. **Keep private reasoning out of persistent state:** Store explicit JSON plans, not ephemeral thinking tokens.
10. **The runtime validates final completion:** Assert that the completed observations fully answer the user's goal.

## Official Documentation References

- [Anthropic — Building Effective Agents](https://www.anthropic.com/engineering/building-effective-agents)
- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Managing Tool-Related Context](https://platform.claude.com/docs/en/agents-and-tools/tool-use/manage-tool-context)
- [Prompt Engineering for Complex Workflows](https://platform.claude.com/docs/en/build-with-claude/prompt-engineering)
