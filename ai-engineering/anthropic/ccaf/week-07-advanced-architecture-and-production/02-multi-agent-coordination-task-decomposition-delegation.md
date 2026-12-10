---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 7 · MODULE 2

# Multi-Agent Coordination, Task Decomposition & Delegation Contracts

Deep Dive · Manager–Worker Systems · Context Isolation · Dependency Graphs · Artifact Handoffs · Python

In Week 7, Module 1, we compared single-agent loops, pipelines, routers, graphs, parallel execution, manager–worker systems, and durable workflows.

Now we'll go deeper into one of the most powerful—and easiest to misuse—architectural patterns: multiple agents cooperating to complete a shared goal.

Consider this request:

> Review the payment platform architecture. Investigate tenant isolation, database performance, payment-provider reliability, and test coverage. Consolidate the findings into one evidence-backed report with prioritized recommendations.

A single agent could perform the review sequentially. However, the investigation has several potentially independent workstreams. A coordinator could delegate them to specialized agents working in parallel.

That raises difficult architectural questions:

- Who determines the work breakdown?
- How does the manager know two tasks can run concurrently?
- What exactly does each worker receive?
- Can one worker use tools or credentials unavailable to the manager?
- How should workers return findings without filling the manager's context?
- What happens when two workers disagree?
- What if one worker fails or the coordinator crashes?
- How do we know whether delegation improved the overall outcome?

These are coordination problems, not simply prompting problems.

> Core architectural principle: A multi-agent system is reliable when delegation produces bounded, independently verifiable work products and trusted software controls their dependencies, permissions, budgets, and acceptance.

Anthropic's research-system engineering experience illustrates the value of parallel specialists and external artifacts for sufficiently broad tasks, while also highlighting higher coordination and token costs. 

## What we'll build

We'll develop a reference architecture that uses a manager to propose a work plan, a trusted controller to validate delegation, specialized workers to investigate independently, an artifact store to preserve evidence, and a synthesis stage to reconcile the findings.

The examples use an architecture review, but the same patterns apply to research, software engineering, incident investigation, and business analysis.

No quizzes or exam questions.

# Part 1 — From one agent to a coordinated system

## 1.1 What makes a system multi-agent?

Multiple calls to Claude do not automatically make a meaningful multi-agent architecture.

Consider:

```text
Claude call 1 → classify request
Claude call 2 → summarize document
Claude call 3 → format result

```

That's primarily a model-powered pipeline.

Now consider:

```text
Coordinator
   ├── Security worker
   ├── Database worker
   ├── Reliability worker
   └── Test-coverage worker

```

Each worker has a specialized objective, working context, execution budget, and result contract.

The coordinator determines which work is needed, dispatches bounded assignments, and synthesizes validated results.

That is a manager–worker architecture.

## 1.2 The five responsibilities

```mermaid
flowchart LR
    D1["1. Decomposition<br/>(Turn goal into bounded units)"] --> D2["2. Delegation<br/>(Assign scope, permissions & budget)"]
    D2 --> D3["3. Scheduling<br/>(Enforce dependencies & limits)"]
    D3 --> D4["4. Integration<br/>(Validate artifacts & reconcile)"]
    D4 --> D5["5. Acceptance<br/>(Verify requirements satisfied)"]

```

| Responsibility | Purpose | Mechanism |
| :--- | :--- | :--- |
| **Decomposition** | Turn the user goal into bounded work units | Structured task graph with explicit acceptance criteria |
| **Delegation** | Assign each unit an objective, scope, permissions and budget | Signed delegation contracts with least-privilege token authority |
| **Scheduling** | Respect dependencies, concurrency, and resource limits | Topological DAG scheduler with concurrency quotas |
| **Integration** | Validate artifacts and reconcile contradictory results | Deterministic schema validation and cross-domain claim ledger |
| **Acceptance** | Determine whether the overall task requirements are satisfied | Independent verification gates prior to customer delivery |

A model can propose decomposition and integration strategies.

But trusted application software must enforce permissions and decide whether required work is accepted.

## 1.3 The reference architecture

```mermaid
flowchart TD
    User["Authorized User Goal"] --> Mgr["Manager / Coordinator"]
    Mgr --> Plan["Candidate Delegation Plan"]
    Plan --> Val["Trusted Plan Validator"]
    Val --> Graph["Dependency Graph"]
    Graph --> Sched["Bounded Scheduler"]
    
    subgraph Workers["Specialized Workers"]
        W1["Security Worker"]
        W2["Database Worker"]
        W3["Reliability Worker"]
        W4["Test Worker"]
    end
    
    Sched --> W1 & W2 & W3 & W4
    W1 & W2 & W3 & W4 --> Store[("Evidence & Artifact Store")]
    Store --> ResVal["Independent Result Validation"]
    ResVal --> Synth["Manager Synthesis"]
    Synth --> AppAcc["Application Acceptance"]
    AppAcc --> Report["Verified Final Report"]

```

The manager doesn't need to ingest every file or tool observation from every worker.

Workers preserve detailed evidence externally and return compact, verifiable handoff records.

That distinction becomes crucial as the investigation grows.

# Part 2 — Task decomposition from first principles

Good decomposition is more than making a list of subtasks.

It requires identifying work units with coherent objectives, manageable context, useful output contracts, and explicit dependencies.

## 2.1 Why decomposition matters

Suppose the manager delegates:

> Analyze the entire payment platform.

That is hardly a decomposition. The worker faces nearly the same problem as the parent.

Now suppose it delegates:

> Review tenant isolation in authorization middleware, service-layer access checks, repository queries, and relevant negative tests. Return evidence-backed findings for revision `abc123`.

This has a clear scope and measurable completion requirements.

The worker can determine whether it has enough evidence and produce a bounded result.

## 2.2 Four decomposition criteria

| Criterion     | What to establish                                                |
| ------------- | ---------------------------------------------------------------- |
| Cohesion      | One worker addresses a reasonably unified objective              |
| Independence  | Concurrent workers can make progress without conflicting effects |
| Verifiability | Outputs can be checked against evidence or tests                 |
| Boundedness   | Work fits a defined context, time, cost and tool budget          |

High independence is not always possible.

Some tasks must remain sequential because later work depends on earlier findings.

## 2.3 Domain decomposition

For the payment platform:

```mermaid
flowchart TD
    Root["Payment Platform Review"]
    
    Root --> Sec["Security"]
    Root --> Perf["Performance"]
    Root --> Rel["Reliability"]
    Root --> Test["Test Coverage"]
    
    Sec --> S1["Principal Creation"]
    Sec --> S2["Tenant Isolation"]
    
    Perf --> P1["Query Patterns"]
    Perf --> P2["Indexes"]
    
    Rel --> R1["Provider Retries"]
    Rel --> R2["Idempotency"]
    
    Test --> T1["Negative Tests"]
    Test --> T2["Integration Tests"]

```

These workstreams may be investigated concurrently if they operate on a pinned read-only repository revision.

But the final security assessment may depend on the test worker's findings, so synthesis must account for that dependency.

## 2.4 Decomposition by evidence rather than domain

Another strategy is to divide by source:

```text
Worker A → Source-code investigation
Worker B → Test-result investigation
Worker C → Deployment evidence
Worker D → Design documentation

```

This can be useful when each source requires different tools or expertise.

However, it may force the coordinator to perform much more cross-source reasoning.

A domain-focused split often produces more cohesive findings.

The best decomposition follows the task's evidence structure, not an arbitrary preference for specialist titles.

## 2.5 A practical decomposition method

I recommend this sequence:

1. Extract the task's required outcomes.
2. Identify the major information needs.
3. Group related needs into cohesive work units.
4. Identify dependencies between units.
5. Detect shared resources and conflicting side effects.
6. Define the evidence and output contract for each unit.
7. Allocate budgets and allowed capabilities.
8. Validate the plan before execution.

The manager may generate the initial proposal, but the application validates its structure and authority.

## 2.6 A good decomposition is not necessarily maximum decomposition

Splitting a 15-minute investigation into 30 tiny workers can create more overhead than value.

Every worker may require setup instructions, context retrieval, a model session, and result validation.

If coordination consumes more effort than the investigation itself, decomposition has gone too far.

The objective is to minimize total accepted-task cost while satisfying latency and quality requirements—not maximize worker count.

# Part 3 — Dependency graphs

A delegation plan is incomplete until we know which tasks depend on others.

## 3.1 Example dependencies

Our architecture review could have this graph:

```mermaid
flowchart TD
    Start["Identify Source Revision and Scope"] --> Sec["Security Review"]
    Start --> DB["Database Review"]
    Start --> Rel["Provider Reliability Review"]
    Start --> Test["Test Coverage Review"]
    
    Sec & DB & Rel & Test --> CrossVal["Cross-Domain Evidence Validation"]
    CrossVal --> Decision{"Contradictions or Gaps?"}
    
    Decision -- "Yes" --> FollowUp["Targeted Follow-up"]
    FollowUp --> CrossVal
    
    Decision -- "No" --> Synth["Final Synthesis"]
    Synth --> AppAcc["Application Acceptance"]

```

The four reviews can run in parallel.

The cross-domain evidence check must wait for their results.

Follow-up investigations are conditional and bounded.

## 3.2 Dependencies represent correctness constraints

A synthesis node should not execute as though all four investigations succeeded when one was rejected or never completed.

The scheduler needs explicit completion conditions.

For example:

```text
Synthesis requires:
  security_review: accepted
  database_review: accepted
  reliability_review: accepted
  test_review: accepted

```

If the user only requested an exploratory report, a different contract might permit partial synthesis with clearly disclosed missing branches.

The join policy is an application requirement, not a convenience the manager may silently change.

## 3.3 Types of dependencies

| Type                     | Meaning                                    | Example                                 |
| ------------------------ | ------------------------------------------ | --------------------------------------- |
| Finish-to-start          | B requires A's accepted result             | Synthesis after investigation           |
| Data dependency          | B needs an artifact produced by A          | Test analyst needs identified code path |
| Authorization dependency | B requires a human or policy decision      | Deployment after approval               |
| Resource dependency      | Tasks cannot safely share mutable resource | Two code-editing workers                |
| Conditional dependency   | B runs only when a condition is met        | Follow-up after conflicting findings    |

A useful graph representation should capture at least the first three, with resource conflicts handled through scheduling or isolated workspaces.

## 3.4 Detecting the critical path

If security review takes 12 minutes, database review 8, and reliability review 5, the final synthesis must wait for the security review under an all-required join.

Adding more speed to the five-minute worker won't reduce overall latency.

A coordinator can improve the critical path by dividing an actually decomposable bottleneck, improving retrieval, or using a more effective model—not simply increasing total concurrency.

# Part 4 — Delegation contracts

This is the most important design artifact in a robust multi-agent system.

A delegation contract describes the exact work one agent is authorized and expected to perform.

A worker prompt saying "be a security expert" is not a complete contract.

## 4.1 Contract anatomy

Anatomy of a worker contract

| Identity     | Run ID, worker ID, task ID, contract version          |
| ------------ | ----------------------------------------------------- |
| Objective    | The outcome to produce                                |
| Scope        | Repository revision, authorized resources, exclusions |
| Inputs       | Evidence IDs and prerequisite artifacts               |
| Capabilities | Permitted tools and resource operations               |
| Budget       | Turns, deadline, tokens, cost and delegation depth    |
| Output       | Typed schema and artifact requirements                |
| Acceptance   | Required coverage and source validation               |
| Failure      | Retry, incomplete or escalation behavior              |
| Provenance   | Prompt, model, source and policy versions             |

## 4.2 Example security worker contract

```json

{
  "contract_version": "worker-v1",
  "run_id": "run-100",
  "worker_id": "security-01",
  "task_id": "tenant-isolation-review",
  "role": "security_review",
  "objective": "Assess tenant isolation across invoice API paths",
  "source_revision": "abc123",
  "allowed_source_ids": [
    "src/auth.py@abc123",
    "src/invoices.py@abc123",
    "tests/test_tenant.py@abc123"
  ],
  "allowed_capabilities": [
    "read_repository"
  ],
  "required_topics": [
    "principal_creation",
    "service_authorization",
    "repository_tenant_filtering",
    "negative_tests"
  ],
  "max_turns": 12,
  "deadline_seconds": 90,
  "budget_usd": 0.75,
  "output_schema": "worker-findings-v1",
  "on_incomplete": "return_evidence_gaps"
}


```

The numbers are illustrative.

The manager may propose this contract, but trusted application code must assign or validate the IDs, access scope, budget, and capability set.

## 4.3 Why instructions and constraints are separate

The worker prompt can describe how to reason:

> Examine every supplied authorization path and explain the significance of negative tests.

The runtime policy must independently enforce:

> Only approved repository-read tools may execute.

A prompt restriction alone cannot prevent unauthorized file access or external tool calls.

## 4.4 Task contract versus agent profile

An agent profile defines a reusable specialization:

```text
Security Reviewer
- Security-focused system prompt
- Read-only tool configuration
- Structured finding format

```

A task contract defines one specific assignment:

```text
Review invoice tenant isolation
- Commit abc123
- Project payment-platform
- Three authorized source files
- Deadline and budget for this task

```

The reusable profile shouldn't need to be recreated for every task.

The task contract shouldn't become an uncontrolled way to expand the profile's permissions.

## 4.5 Completion versus acceptance

A worker may finish its model turn and return:

```json
{
  "status": "completed",
  "summary": "Tenant isolation is secure"
}

```

That indicates the worker generated an output.

It doesn't prove the required evidence was inspected.

The coordinator must validate the result against the task contract.

A worker is accepted only when all required checks pass.

# Part 5 — Worker specialization

Specialization can improve performance when different tasks require different expertise, instructions, tools, or models.

But specialization also introduces configuration and maintenance costs.

## 5.1 Four possible specializations

| Specialization | Example                      | Distinguishing factor          |
| -------------- | ---------------------------- | ------------------------------ |
| Domain         | Security reviewer            | Different analytical rubric    |
| Tool           | Database investigator        | Different read tools           |
| Model          | Complex architecture planner | Different inference capability |
| Context        | Test analyst                 | Different evidence subset      |

A worker doesn't necessarily need a different model to be specialized.

Two workers can use the same Claude model with different task contracts and contexts.

## 5.2 Specialization boundary

```mermaid
flowchart TD
    Mgr["Manager"]
    
    subgraph Workers["Worker Specialization"]
        W1["Security Worker"]
        W2["Database Worker"]
        W3["Test Worker"]
    end
    
    subgraph Scopes["Bounded Scopes"]
        S1["Security source scope"]
        S2["Database source scope"]
        S3["Test source scope"]
    end
    
    Artifacts[("Structured evidence artifacts")]
    
    Mgr --> W1 & W2 & W3
    W1 --> S1
    W2 --> S2
    W3 --> S3
    S1 & S2 & S3 --> Artifacts
    Artifacts --> Mgr

```

The benefit is narrower working context.

The danger is that important cross-domain dependencies might be missed unless synthesis explicitly checks them.

## 5.3 Specialization should follow evaluation results

A specialist worker is useful if it improves accepted-task quality or latency sufficiently to justify its cost.

For example, a specialized SQL analysis worker may produce better database findings than a general reviewer.

But a specialized "naming convention reviewer" may not deserve its own agent if deterministic linters can handle the task more cheaply and reliably.

Use deterministic tools for deterministic rules. Reserve model agents for work that benefits from reasoning and interpretation.

# Part 6 — Context isolation versus permission isolation

This distinction is critical.

## 6.1 Context isolation

A worker has its own model conversation.

It can inspect many files without filling the manager's history with all its intermediate observations.

## 6.2 Permission isolation

A worker is restricted to a permitted subset of capabilities and resources.

These are two different properties.

| Isolation Dimension | Scope & Mechanism | Primary Benefit |
| :--- | :--- | :--- |
| **Context Isolation** | Separate conversation thread, private scratchpad, and localized working evidence | Reduces context interference, prevents prompt bloat, and mitigates token pressure |
| **Security Isolation** | Restricted tools, dedicated credentials, bounded filesystem/network runtime | Enforces least-privilege authority, preventing unauthorized effects or data access |

One doesn't imply the other.

## 6.3 Current Claude Agent SDK behavior

In the Agent SDK, a non-fork subagent starts with its own context rather than inheriting the parent's full conversation. It receives its own instructions, the delegation prompt, and the applicable tool definitions; additional project configuration may also be loaded. 

Claude Code Docs



Workers may inherit tooling subject to their configured restrictions.

To enforce resource boundaries, also use the appropriate trusted tool policy and execution environment.

## 6.4 Current Managed Agents behavior

In Managed Agents, each agent has a separate session thread and its own conversation history, but agents in the session share the sandbox, filesystem, and vault credentials.

Individual agent definitions can specify their own tools and MCP servers. 

This means a separate thread is not a separate OS security boundary.

For genuinely different privilege domains, additional application-enforced isolation may be required.

## 6.5 Effective permission inheritance

A useful custom-runtime rule is:



$$ C_{\text{worker}} \subseteq C_{\text{parent}} $$



where $C$ represents the allowed capability set.

More completely:



$$ \text{Worker Authority} = \text{Parent Scope} \cap \text{Worker Contract} \cap \text{Current Organizational Policy} $$



A worker cannot obtain a production deployment capability merely because the manager asked for deployment analysis.

## 6.6 Example: prevent authority expansion

```text
def validate_delegated_capabilities(    *,    parent: frozenset[str],    requested: frozenset[str],) -> frozenset[str]:    if not requested.issubset(parent):        raise PermissionError(            "Worker requests authority outside parent scope"        )    return requested

```

This is a deterministic first check.

A complete policy system must also enforce tenant/resource access, tool arguments, environment restrictions, and applicable approvals.

# Part 7 — Comparing three Claude implementation options

The names can sound similar, but their responsibilities and operational models differ.

| Dimension              | Claude Agent SDK subagents                            | Managed Agents                                            | Custom Python orchestrator                        |
| ---------------------- | ----------------------------------------------------- | --------------------------------------------------------- | ------------------------------------------------- |
| Primary controller     | Claude Code-based SDK runtime                         | Managed session infrastructure                            | Your application                                  |
| Delegation             | `Agent` tool and defined subagents                    | Subagents or dynamic workflows                            | Your scheduler                                    |
| Conversation isolation | Separate subagent conversations                       | Separate session threads                                  | Whatever you implement                            |
| Session persistence    | SDK session mechanisms                                | Managed sessions/threads                                  | Application-owned                                 |
| Worker configuration   | `AgentDefinition` and SDK options                     | Versioned agent definitions                               | Typed contracts                                   |
| Concurrency            | SDK/runtime controls                                  | Managed service controls                                  | Your queues and semaphores                        |
| Security               | SDK permissions, hooks, sandbox plus service controls | Agent policies, managed environment plus service controls | Entirely your enforcement design                  |
| Portability            | Claude-specific                                       | Claude-specific                                           | Can be model-agnostic                             |
| Operational burden     | Moderate                                              | More managed                                              | Highest                                           |
| Best fit               | Claude Code-oriented engineering agents               | Managed multiagent workloads                              | Custom control requirements or multiple providers |

The precise feature set and quotas change over time, so production implementation should pin SDK versions and verify the current service contract.

## 7.1 A significant 2026 distinction

Current Managed Agents offers subagents, dynamic workflows, and an optional advisor within its multiagent configuration.

Subagents permit conversational follow-up. Dynamic workflows execute coordinated agent work through a generated workflow program. An advisor provides guidance to the primary agent without becoming another general workstream. 

These are different mechanisms.

Choose conversational subagents when repeated back-and-forth with a specialist is important.

Choose workflows when work can be expressed as phases and programmatic data handoffs.

# Part 8 — Python: define the delegation contract

Let's implement the essential components using Python 3.11+, Pydantic 2, and `asyncio`.

The trusted controller will own the run, worker contracts, and accepted outputs.

Claude may propose a plan, but it won't be allowed to invent executable authority.

## 8.1 Typed worker contracts

```python
from enum import Enum
from typing import Literal
from pydantic import BaseModel, ConfigDict, Field
class WorkerRole(str, Enum):
    SECURITY = "security"
    DATABASE = "database"
    RELIABILITY = "reliability"
    TESTING = "testing"
class WorkerTask(BaseModel):
    model_config = ConfigDict(extra="forbid")
    task_id: str
    role: WorkerRole
    objective: str
    dependencies: list[str] = Field(default_factory=list)
    source_ids: list[str] = Field(default_factory=list)
    capabilities: list[str] = Field(default_factory=list)
    required_topics: list[str] = Field(default_factory=list)
    max_turns: int = Field(ge=1, le=20, default=8)
    budget_usd: float = Field(gt=0, le=3, default=0.75)
class DelegationPlan(BaseModel):
    model_config = ConfigDict(extra="forbid")
    tasks: list[WorkerTask]
    synthesis_objective: str
```

The schema can catch structural problems.

It does not establish permission to read any supplied source ID.

That requires the trusted validator.

## 8.2 Validate the candidate plan

```text
def validate_plan(    plan: DelegationPlan,    *,    authorized_sources: set[str],    allowed_capabilities: set[str],    max_workers: int,    total_budget_usd: float,) -> None:    if not 1 <= len(plan.tasks) <= max_workers:        raise ValueError("Invalid worker count")    ids = [task.task_id for task in plan.tasks]    if len(ids) != len(set(ids)):        raise ValueError("Duplicate task IDs")    known = set(ids)    for task in plan.tasks:        if not set(task.source_ids) <= authorized_sources:            raise PermissionError("Unauthorized source")        if not set(task.capabilities) <= allowed_capabilities:            raise PermissionError("Unauthorized capability")        if not set(task.dependencies) <= known:            raise ValueError("Unknown dependency")        if task.task_id in task.dependencies:            raise ValueError("Self-dependency")    if sum(t.budget_usd for t in plan.tasks) > total_budget_usd:        raise ValueError("Budget exceeds run allocation")    visiting, visited = set(), set()

```

This checks that:

- The number of workers is bounded.
- Task IDs are unique.
- Sources and capabilities remain within approved scope.
- All dependencies exist.
- The graph has no cycles.
- Allocated worker budgets fit the overall allocation.

A production system must additionally validate the authenticated principal, tenant and project membership, source revision, capability-specific parameters, and current policy.

## 8.3 Why validate before scheduling?

Suppose Claude proposes:

```json
{
  "task_id": "security-01",
  "capabilities": [
    "read_repository",
    "deploy_production"
  ]
}

```

The plan may be well-formed.

But if the parent run is read-only, the proposed deployment capability must be rejected.

Delegation planning is not authorization.

# Part 9 — Python: dependency-aware parallel scheduling

Now let's execute the accepted plan with bounded concurrency.

For clarity, this first implementation runs read-only analytical workers. We won't mix business writes into the same retry model.

## 9.1 Define results and outcomes

```text
from dataclasses import dataclassfrom enum import Enumclass TaskStatus(str, Enum):    ACCEPTED = "accepted"    FAILED = "failed"    BLOCKED = "blocked"@dataclass(frozen=True)class TaskResult:    task_id: str    status: TaskStatus    artifact_id: str | None    error_code: str | None = None

```

Notice that `ACCEPTED` means the trusted validator approved the work product.

It doesn't merely mean a worker returned successfully.

## 9.2 Execute one wave

```text
import asynciofrom collections.abc import Awaitable, Callableasync def execute_wave(    tasks: list[WorkerTask],    worker: Callable[[WorkerTask], Awaitable[TaskResult]],    concurrency: int,) -> list[TaskResult]:    semaphore = asyncio.Semaphore(concurrency)    async def run(task: WorkerTask) -> TaskResult:        async with semaphore:            try:                return await asyncio.wait_for(                    worker(task),                    timeout=90,                )            except asyncio.TimeoutError:                return TaskResult(                    task.task_id,                    TaskStatus.FAILED,                    None,                    "TIMEOUT",                )            except Exception:                return TaskResult(                    task.task_id,                    TaskStatus.FAILED,                    None,                    "WORKER_ERROR",                )    return await asyncio.gather(

```

This example uses a fixed 90-second timeout.

A production scheduler should derive the effective timeout from both the task's own budget and the overall run deadline.

It should also propagate cancellation, enforce provider quotas, and record errors in trusted telemetry rather than only returning generic codes.

## 9.3 Run the dependency graph

```text
async def execute_plan(    plan: DelegationPlan,    worker,    concurrency: int = 3,) -> dict[str, TaskResult]:    by_id = {t.task_id: t for t in plan.tasks}    results: dict[str, TaskResult] = {}    pending = set(by_id)    while pending:        accepted = {            task_id for task_id, result in results.items()            if result.status == TaskStatus.ACCEPTED        }        failed = {            task_id for task_id, result in results.items()            if result.status != TaskStatus.ACCEPTED        }        blocked = [            task_id for task_id in pending            if set(by_id[task_id].dependencies) & failed        ]        for task_id in blocked:            results[task_id] = TaskResult(                task_id,                TaskStatus.BLOCKED,                None,                "DEPENDENCY_FAILED",            )            pending.remove(task_id)

```

This is a fail-stop DAG scheduler.

A failed prerequisite blocks dependent work.

Independent work can still complete, allowing the application to present partial findings.

It deliberately doesn't retry automatically. Retrying should be determined by the error classification and the worker's side-effect semantics.

## 9.4 A demonstration without Claude

```text
async def fake_worker(task: WorkerTask) -> TaskResult:    await asyncio.sleep(0.05)    return TaskResult(        task_id=task.task_id,        status=TaskStatus.ACCEPTED,        artifact_id=f"artifact:{task.task_id}",    )plan = DelegationPlan(    tasks=[        WorkerTask(            task_id="security",            role="security",            objective="Review tenant isolation",        ),        WorkerTask(            task_id="database",            role="database",            objective="Review query performance",        ),        WorkerTask(            task_id="synthesis_input",            role="testing",            objective="Correlate findings with tests",            dependencies=["security", "database"],        ),    ],    synthesis_objective="Produce an evidence-backed review",)async def demo():    results = await execute_plan(

```

Expected behavior:

The security and database tasks execute in the first wave.

The final task doesn't start until both have been accepted.

This dependency rule is enforced by application code rather than remembered through a prompt.

# Part 10 — Context allocation and handoffs

Now we must address a common mistake: passing too much information between agents.

## 10.1 The context explosion problem

Imagine four workers.

Each reads 15,000 tokens of evidence and produces 5,000 tokens of intermediate findings.

If the manager receives every observation from every worker, it may accumulate 80,000 tokens or more of intermediate material.

Much of it may be irrelevant to final synthesis.

The intended benefit of specialist context isolation is lost.

## 10.2 The better approach: artifact handoffs

```mermaid
flowchart TD
    subgraph Workers["Specialized Workers"]
        W1["Security Worker"]
        W2["Database Worker"]
        W3["Reliability Worker"]
    end
    
    subgraph Artifacts["Generated Artifacts"]
        A1["Security Artifact"]
        A2["Database Artifact"]
        A3["Reliability Artifact"]
    end
    
    W1 --> A1
    W2 --> A2
    W3 --> A3
    
    A1 & A2 & A3 --> Val["Evidence & Schema Validation"]
    Val --> Manifest["Compact Handoff Manifest"]
    Manifest --> Mgr["Manager"]
    Mgr -.->|"Fetch Specific Artifact Details"| A1 & A2 & A3

```

Workers store full findings in an artifact system.

The manager receives a compact manifest containing references and validated summaries.

When a finding requires closer examination, the manager retrieves only the relevant artifact section.

Anthropic's multi-agent research write-up explicitly describes using external artifacts and returning lightweight references to avoid degrading results through repeated agent-to-agent summarization. 

## 10.3 Handoff contract

```json

{
  "worker_id": "security-01",
  "task_id": "tenant-isolation-review",
  "status": "accepted",
  "artifact_id": "artifact:security:001",
  "source_revision": "abc123",
  "schema_version": "worker-findings-v1",
  "summary": "Two tenant-filtering paths verified; one area requires additional evidence.",
  "finding_count": 3,
  "unresolved_topics": [
    "administrative endpoint authorization"
  ],
  "cost_usd": 0.43
}


```

This is an application-defined handoff format.

The `status` must come from the trusted result validator, not only from the worker's generated text.

## 10.4 Artifact provenance

Every artifact should record:

| Field                    | Purpose                     |
| ------------------------ | --------------------------- |
| Artifact ID              | Stable retrieval identity   |
| Task/worker ID           | Who produced the artifact   |
| Content digest           | Integrity verification      |
| Source revision          | Evidence snapshot           |
| Source IDs               | Grounding references        |
| Model and prompt version | Reproducibility             |
| Classification           | Access and disclosure rules |
| Acceptance result        | Verification status         |
| Timestamp                | Freshness and audit         |
| Tenant/project           | Isolation                   |

A hash verifies that bytes haven't changed relative to the recorded digest.

It doesn't prove the artifact is accurate.

Accuracy still requires evidence validation.

## 10.5 Minimal handoff Python model

```python
from pydantic import BaseModel, ConfigDict
class Handoff(BaseModel):
    model_config = ConfigDict(extra="forbid")
    task_id: str
    worker_id: str
    artifact_id: str
    artifact_digest: str
    source_revision: str
    summary: str
    source_ids: list[str]
    unresolved_topics: list[str]
```

The manager can consume this small object instead of a complete worker transcript.

If it needs the precise source behind a claim, the artifact service can return the relevant evidence-linked section.

# Part 11 — Synthesis and conflict resolution

Parallel workers can disagree.

This is not necessarily a failure of multi-agent coordination. Different specialists may inspect different evidence or reason under different assumptions.

The problem arises when the coordinator merges their findings without checking those differences.

## 11.1 An example contradiction

The security worker reports:

> All invoice retrieval paths enforce tenant isolation.

The database worker reports:

> A legacy administrative query lacks a tenant predicate.

These findings may genuinely contradict each other.

Or the administrative query may be protected by an independent database authorization policy.

The manager shouldn't choose the more confident-sounding report.

It should inspect the underlying evidence and establish whether the claims refer to the same scope.

## 11.2 Conflict taxonomy

| Conflict         | Example                                             | Resolution                               |
| ---------------- | --------------------------------------------------- | ---------------------------------------- |
| Direct factual   | One worker says filter exists; another says absent  | Inspect same source revision and path    |
| Scope            | One reviews public API; another reviews admin API   | Clarify claim scope                      |
| Temporal         | Different revisions or deployment dates             | Pin or explicitly compare revisions      |
| Terminological   | Different meanings of "authorization"               | Normalize definitions                    |
| Evidence-quality | One relies on design docs, another on runtime tests | Assess authority and applicability       |
| Recommendation   | One favors performance, another favors safety       | Apply decision criteria                  |
| Resource         | Two workers modify same file                        | Isolated workspaces and controlled merge |

## 11.3 Evidence alignment before synthesis

```mermaid
flowchart TD
    Reports["Worker Reports"] --> SchemaVal["Schema Validation"]
    SchemaVal --> SourceVal["Source Reference Validation"]
    SourceVal --> NormScope["Normalize Claim Scope"]
    NormScope --> DetectConflict["Detect Contradictions"]
    DetectConflict --> ConflictCheck{"Conflict?"}
    
    ConflictCheck -- "No" --> Consolidate["Consolidate"]
    ConflictCheck -- "Yes" --> TargetedReview["Targeted Evidence Review"]
    
    TargetedReview --> ResolvedCheck{"Resolved?"}
    ResolvedCheck -- "Yes" --> Consolidate
    ResolvedCheck -- "No" --> Escalate["Preserve Disagreement / Escalate"]
    
    Consolidate --> AppAcc["Application Acceptance"]
    Escalate --> AppAcc

```

The critical step is normalizing scope.

Two statements may only appear contradictory because they concern different environments, functions, or revisions.

## 11.4 Use a claim ledger

Instead of merging unstructured paragraphs, represent each claim separately.

```json

{
  "claim_id": "claim-101",
  "subject": "invoice_repository.read_invoice",
  "predicate": "enforces_tenant_filter",
  "scope": "revision abc123",
  "reported_by": [
    "security-01",
    "database-01"
  ],
  "supporting_sources": [
    "src/invoices.py@abc123:L50-L70"
  ],
  "contradicting_sources": [],
  "assessment": "supported",
  "limitations": [
    "Administrative paths assessed separately"
  ]
}


```

A claim ledger makes it easier to distinguish duplicate findings, independent corroboration, and genuine conflict.

## 11.5 Agreement isn't proof

Suppose three agents repeat the same incorrect assumption because they all received one outdated design document.

Their agreement doesn't establish correctness.

Independent verification requires evidence diversity and appropriate validation, not merely multiple agents expressing confidence.

This is a subtle but important lesson from Week 5's grounding module.

## 11.6 Model-based synthesis plus deterministic acceptance

The manager can use Claude to draft a coherent explanation.

The application then checks required coverage, evidence references, unresolved conflicts, and any domain-specific test outcomes.

The model may produce a candidate conclusion, but the acceptance controller determines whether it can be presented as verified.

# Part 12 — Python: validate claims and conflicts

We'll define a minimal semantic claim record.

```text
from typing import Literalfrom pydantic import BaseModel, ConfigDictclass Claim(BaseModel):    model_config = ConfigDict(extra="forbid")    claim_id: str    subject: str    predicate: str    scope: str    position: Literal["supports", "denies"]    source_ids: list[str]def find_direct_conflicts(    claims: list[Claim],) -> list[tuple[str, str]]:    conflicts = []    for i, left in enumerate(claims):        for right in claims[i + 1:]:            same_statement = (                left.subject == right.subject                and left.predicate == right.predicate                and left.scope == right.scope            )            if (                same_statement                and left.position != right.position            ):                conflicts.append((                    left.claim_id,

```

This finds direct structured contradictions under identical subjects, predicates, and scopes.

It does not detect all natural-language contradictions.

A semantic evaluator may identify additional inconsistencies, but it should return evidence-linked explanations.

## 12.1 Preserve unresolved conflicts

A final report might say:

> The source code contains a tenant predicate on the primary invoice read path. Administrative access requires further verification because worker findings conflict and deployed database policy wasn't available.

That is a valid incomplete result.

The system should not turn unresolved conflicts into fabricated certainty for a cleaner executive summary.

## 12.2 Targeted follow-up

When a conflict is found, a coordinator can propose a narrow additional task:

```json
{
  "objective": "Determine whether the administrative invoice query is protected by row-level security",
  "required_evidence": [
    "database policy definition",
    "deployment configuration",
    "negative authorization test"
  ],
  "allowed_capabilities": [
    "read_repository",
    "read_test_artifacts"
  ]
}

```

The new task must pass the same delegation validation as every other worker.

A manager cannot create unlimited follow-up tasks indefinitely. Set a global follow-up, time, and cost budget.

# Part 13 — Budget allocation across workers

Budgets are a coordination problem, not just a per-model setting.

A system with four workers each capped at $2 may still consume more than the user's $5 overall budget.

The manager itself also uses tokens for planning, handoffs, and synthesis.

## 13.1 Budget decomposition

A useful model is:



$$ B_{\text{run}} = B_{\text{planning}} + B_{\text{workers}} + B_{\text{synthesis}} + B_{\text{verification}} + B_{\text{reserve}} $$



The reserve covers retry and unexpected work within the authorized limit.

For a fictional $5 budget:

Illustrative $5 run allocation

| Planning     | $0.50 |
| ------------ | ----- |
| Workers      | $3.00 |
| Synthesis    | $0.60 |
| Verification | $0.50 |
| Reserve      | $0.40 |

Hypothetical allocation for explaining budget ownership, not actual Claude pricing.

## 13.2 Reservation versus actual consumption

Budget allocation should distinguish:

Reserved: A maximum amount assigned to a pending worker.

Consumed: Observed or estimated cost already incurred.

Available: Unreserved amount under the global run limit.

If two workers start concurrently, both should reserve capacity before execution.

Otherwise, each might independently observe the same unspent balance and oversubscribe it.

## 13.3 Atomic budget reservation

For production, use a trusted budget ledger.

A conceptual transaction is:

```text
BEGIN

Read remaining available budget

If requested reservation exceeds available:
    DENY

Increase reserved amount
Create worker reservation record

COMMIT

```

The ledger must enforce concurrency control so two scheduling workers cannot reserve the same budget simultaneously.

## 13.4 Budget limits are not precise billing guarantees

A model call may exceed a target estimated spend before the application receives usage information.

Therefore, per-call cost ceilings can be approximate unless the provider provides stronger enforcement.

Use conservative admission estimates, maximum output tokens, worker limits, deadlines, and provider-supported spend caps.

## 13.5 Current Managed Agents budget behavior

Managed Agents uses one shared session budget across its threads, not separate enforced per-thread caps. Threads are priced according to their models and may pause individually when the session cap is reached. 

For stricter workstream allocations, implement application-side admission controls or use orchestration that exposes the necessary budget boundaries.

## 13.6 Current Agent SDK limits

Current Agent SDK versions support configuration of subagent spawn depth, concurrent subagents, and whole-query spend limits.

The documentation describes depth and concurrency controls through `CLAUDE_CODE_MAX_SUBAGENT_SPAWN_DEPTH` and `CLAUDE_CODE_MAX_CONCURRENT_SUBAGENTS`, with query cost capped through `max_budget_usd`. These features depend on recent SDK/Claude Code versions. 

Claude Code Docs



A global cost cap is essential because a worker can itself generate additional workers in configurations that permit nested delegation.

# Part 14 — Context capacity and cost

A multi-agent system can create more aggregate context capacity because each worker has its own working context.

But that doesn't mean those contexts can be treated as one shared memory.

## 14.1 Context architecture

```mermaid
flowchart TD
    Store[("Trusted Evidence Store")]
    
    subgraph Contexts["Isolated Contexts"]
        C1["Security Context"]
        C2["Database Context"]
        C3["Reliability Context"]
    end
    
    subgraph Workers["Workers"]
        W1["Security Worker"]
        W2["Database Worker"]
        W3["Reliability Worker"]
    end
    
    subgraph Artifacts["Versioned Artifacts"]
        A1["Artifact A"]
        A2["Artifact B"]
        A3["Artifact C"]
    end
    
    Store --> C1 & C2 & C3
    C1 --> W1 --> A1
    C2 --> W2 --> A2
    C3 --> W3 --> A3
    
    A1 & A2 & A3 --> Manifest["Handoff Manifests"]
    Manifest --> MgrContext["Manager Context"]

```

Each worker can investigate deeply within its own budget.

The manager receives concise, relevant results rather than every intermediate tool result.

## 14.2 The hidden cost of duplication

Separate contexts may duplicate:

- System instructions.
- Tool definitions.
- Source excerpts.
- Shared background information.
- Repeated retrieval requests.

Thus multi-agent systems often use more total tokens than a single-agent system.

The benefit must come from increased quality, better evidence coverage, or reduced elapsed time.

## 14.3 What belongs in a handoff?

A handoff should include:

- What the worker concluded.
- Which claims are verified versus hypothetical.
- Which source IDs support the claims.
- What remains unknown.
- Which artifact contains the full detail.
- What the next worker needs to know.

It should generally omit irrelevant intermediate reasoning and repeated source excerpts.

## 14.4 Preserve evidence, not just summaries

A summary may omit qualifiers that matter.

For example:

Original evidence:

> Tenant filtering is applied to the standard invoice query but not to the separate administrative path.

Overcompressed handoff:

> Invoice tenant filtering is implemented.

The second statement loses a security-critical limitation.

A robust artifact system keeps the full evidence and allows targeted retrieval during synthesis.

# Part 15 — Claude Agent SDK subagents

Let's distinguish the custom orchestration approach from Claude's built-in Agent SDK capabilities.

The SDK allows programmatic subagent definitions through `AgentDefinition` and `ClaudeAgentOptions`.

The parent agent invokes subagents using the `Agent` tool. 

Claude Code Docs



## 15.1 Python example

```text
import asynciofrom claude_agent_sdk import (    AgentDefinition,    ClaudeAgentOptions,    ResultMessage,    query,)async def run_review():    options = ClaudeAgentOptions(        allowed_tools=["Read", "Grep", "Glob", "Agent"],        disallowed_tools=["Bash", "Write", "Edit"],        permission_mode="dontAsk",        max_turns=15,        max_budget_usd=3.0,        env={            "CLAUDE_CODE_MAX_SUBAGENT_SPAWN_DEPTH": "1",            "CLAUDE_CODE_MAX_CONCURRENT_SUBAGENTS": "3",        },        agents={            "security-reviewer": AgentDefinition(                description=(                    "Review authorization and tenant "                    "isolation evidence."                ),                prompt=(                    "You are a security review specialist. "                    "Analyze evidence, preserve source paths, "                    "and report unsupported conclusions."                ),                tools=["Read", "Grep", "Glob"],                model="sonnet",

```

This demonstrates SDK-managed delegation.

The explicit depth and concurrency controls require a sufficiently recent SDK version; the documentation identifies Python SDK v0.2.127 and later for the current controls. 

Claude Code Docs



## 15.2 What the SDK manages

It can manage subagent conversations, delegation through the `Agent` tool, and returning results to the parent.

You don't need to build an independent graph scheduler merely to let Claude delegate a code-review subtask.

## 15.3 What the application still owns

For a consequential enterprise workflow, your application still needs independent ownership of:

- Authenticated user and tenant scope.
- Project and resource access.
- Mandatory tool authorization.
- Approval records.
- Durable external-operation identity.
- Business-result reconciliation.
- Accepted-task criteria.

The parent agent's final statement isn't equivalent to application acceptance.

## 15.4 Background subagents

Current SDK documentation describes subagent calls as capable of launching asynchronously, with results delivered in later turns. Claude may wait for a result when the next action requires it. 

Claude Code Docs



This gives the parent flexibility in scheduling.

But if your application requires deterministic ordering and explicit dependency gates, a custom controller may be more appropriate.

## 15.5 Built-in agents and delegation depth

The SDK also provides a built-in general-purpose subagent unless disabled through its documented configuration.

For strictly controlled environments, avoid allowing the parent to create arbitrary specialists beyond the reviewed catalog unless your policy explicitly permits it.

# Part 16 — Managed Agents: subagents, workflows, and advisors

Managed Agents is a different execution architecture.

Rather than coordinating everything inside your own long-lived Python process, the Managed Agents service maintains sessions, threads, and orchestration features.

As of November 2026, its multiagent functionality is documented as a beta feature.

## 16.1 Three mechanisms

| Mechanism         | Behavior                                                                           | Suitable case                               |
| ----------------- | ---------------------------------------------------------------------------------- | ------------------------------------------- |
| Subagents         | Parent delegates and can send follow-up messages to a persistent specialist thread | Iterative collaboration                     |
| Dynamic workflows | An agent creates a programmatic workflow with agent work across phases             | Larger bounded multi-step orchestration     |
| Advisor           | Primary agent consults a model for guidance while retaining execution ownership    | Planning or review without handing off work |

Current Managed Agents documentation describes these mechanisms under the `multiagent_20261001` configuration type. 

## 16.2 Configuration example

An agent-definition fragment can be:

```json

{
  "multiagent": {
    "type": "multiagent_20261001"
  }
}


```

This enables the corresponding supported multiagent behavior under the current default settings.

For controlled deployments, don't depend on defaults indefinitely. Explicitly configure which mechanisms and agent rosters are allowed.

## 16.3 Predefined versus inline workers

A predefined worker has a versioned agent definition.

An inline worker can be defined dynamically for a specific delegation.

Predefined workers are easier to review, pin, and govern.

Inline workers are more flexible but create additional questions about allowed tools and specialization boundaries.

The current Managed Agents documentation explains that predefined agent definitions can have their own tools and MCP servers, while inline agents inherit capabilities from the calling context. 

For sensitive applications, a predefined roster often provides better configuration control.

## 16.4 Session threads

Each worker has a separate session thread.

The primary event stream provides an overview, while thread-specific streams expose more detailed worker activity.

The service supports listing and interrupting individual threads, with important limitations for threads belonging to dynamic workflow runs. 

## 16.5 Shared sandbox is a major design consideration

Managed Agents shares the session's sandbox, filesystem, and vault credentials across agent threads.

Thus a separate worker's context does not by itself isolate its operating-system privileges.

If your threat model requires distinct credential domains or strongly isolated execution environments, use an additional trusted boundary.

## 16.6 Limits and operational semantics

The current documentation describes a maximum of 25 child threads for subagent delegation, with delegation only one level deep in Managed Agents' subagent mechanism.

Dynamic workflows have their own orchestration and lifecycle characteristics. 

These are service-specific constraints and should not be generalized to custom Python orchestrators or Claude Agent SDK subagent nesting.

## 16.7 Data-handling considerations

Managed Agents documentation currently identifies session threads and multiagent sessions as not eligible for zero data retention or HIPAA workloads.

Organizations with strict data handling requirements need to assess the service's documented eligibility before adoption. 

# Part 17 — Durable coordination and coordinator recovery

A multi-agent system has additional crash points beyond those of one agent.

Suppose four workers are running.

Two have completed and saved their artifacts.

The manager crashes.

Should the application restart all four workers?

Not necessarily.

The accepted artifacts and worker states should remain durable.

## 17.1 Recovery architecture

```mermaid
flowchart TD
    Crash["Coordinator crashes"] --> WorkerClaims["Recovery Worker Claims Run"]
    WorkerClaims --> LoadGraph["Load Durable Task Graph"]
    LoadGraph --> LoadStates["Load Task States"]
    LoadStates --> VerifyArtifacts["Verify Accepted Artifacts"]
    VerifyArtifacts --> FindTasks["Find Pending and In-Flight Tasks"]
    FindTasks --> ConseqCheck{"Consequential operation?"}
    
    ConseqCheck -- "No" --> Retry["Safe Retry or Resume"]
    ConseqCheck -- "Yes" --> Reconcile["Reconcile Operation Journal"]
    
    Retry --> SchedRemaining["Schedule Remaining Nodes"]
    Reconcile --> SchedRemaining
    SchedRemaining --> ResumeSynth["Resume Synthesis"]

```

## 17.2 Minimal durable records

A useful task table could hold:

```json
{
  "task_id": "security-01",
  "run_id": "run-100",
  "status": "accepted",
  "attempt": 1,
  "worker_role": "security",
  "artifact_id": "artifact:security:001",
  "source_revision": "abc123",
  "lease_generation": 7
}

```

A separate operation journal stores consequential tool effects.

The worker record should not duplicate or replace that journal.

## 17.3 Stale workers

Worker A may lose its lease.

Worker B takes over.

Worker A later resumes and attempts to record completion.

Use generation or fencing tokens so the stale worker cannot overwrite the newer owner's accepted state.

## 17.4 Artifact verification on recovery

A task marked accepted isn't useful if its artifact has disappeared or its source revision no longer matches the run.

On recovery, validate necessary artifact references and integrity metadata before treating them as usable inputs to synthesis.

## 17.5 Retry by task type

| Task                         | Recovery approach                        |
| ---------------------------- | ---------------------------------------- |
| Read-only source analysis    | Often safe to re-run                     |
| Structured report generation | Re-run if needed, then revalidate        |
| Test execution               | Re-run inside isolated environment       |
| File modification            | Restore or inspect workspace checkpoint  |
| External ticket creation     | Reconcile stable operation ID            |
| Deployment                   | Reconcile authoritative deployment state |
| Human approval               | Reload trusted approval record           |
| Synthesis                    | Recompute from accepted artifacts        |

The rule is the same as Week 6, Module 2:

A missing result does not prove an external operation had no effect.

## 17.6 Why full replay is optional

A durable orchestrator doesn't necessarily need to reproduce every previous conversation token.

It needs enough trusted state to establish accepted work, pending dependencies, operation outcomes, and the context required for continuation.

For many systems, checkpointed task state and artifact references are simpler and safer than replaying every historical tool action.

# Part 18 — Evaluation of multi-agent coordination

How do we know that a multi-agent design is better than a single-agent design?

We should evaluate the final accepted outcome, not the number of agents used or how sophisticated the plan appears.

## 18.1 Evaluation dimensions

| Dimension               | Metric                                             |
| ----------------------- | -------------------------------------------------- |
| Task decomposition      | Required information needs covered                 |
| Delegation quality      | Fraction of contracts valid and useful             |
| Worker quality          | Accepted worker outputs / completed outputs        |
| Evidence integrity      | Supported claims and valid source references       |
| Synthesis quality       | Correctly resolved conflicts and preserved caveats |
| Latency                 | End-to-end p50 and p95                             |
| Cost                    | Total cost per accepted task                       |
| Reliability             | Recovery success and blocked-node accuracy         |
| Security                | Unauthorized executions and cross-tenant exposures |
| Coordination efficiency | Worker overlap, redundant work, and handoff size   |

These dimensions should be measured separately.

A system may reduce latency while increasing total model cost.

It may improve evidence breadth while making synthesis less reliable.

## 18.2 An experimental design

Compare these three implementations on the same architecture-review benchmark:

Baseline A: One agent with a bounded retrieval and tool loop.

Candidate B: Four predefined parallel specialist workers with deterministic synthesis gates.

Candidate C: Dynamic manager–worker delegation with follow-up investigations.

Hold source revisions, task objectives, policy scopes, and acceptance rules constant.

Measure the actual outcomes.

## 18.3 Illustrative comparison

The following numbers are hypothetical teaching values.

| Architecture             | Accepted tasks | Median duration | Cost/task |
| ------------------------ | -------------- | --------------- | --------- |
| Single agent             | 78%            | 55 s            | $0.45     |
| Fixed specialist workers | 87%            | 32 s            | $0.90     |
| Dynamic manager–worker   | 91%            | 38 s            | $1.20     |

Illustrative accepted-task rates

Hypothetical comparison, not benchmark results

0%25%50%75%100%SingleFixed workersDynamic workers

The dynamic system has the highest hypothetical acceptance rate.

But it also costs more.

The correct choice depends on how valuable additional accepted outcomes are and what latency or budget constraints apply.

## 18.4 Cost per accepted task

If one attempt is made per task, a simple comparison is:



$$ C_{\text{accepted}} = \frac{\text{Total Execution Cost}} {\text{Accepted Task Count}} $$



Retries, escalations, and evaluation cost should be included in the total.

A cheap model call that consistently fails acceptance isn't necessarily economical.

## 18.5 Redundancy measurement

Suppose the security and database workers repeatedly read the same 30 files.

That duplication may be justified if independent interpretations are valuable.

But unnecessary repeated retrieval increases cost and latency.

Measure:

- Overlap in retrieved source IDs.
- Overlap in findings.
- Independent corroboration.
- Useful novel discoveries.
- Handoff token volume.

The objective is complementary coverage, not complete absence of overlap.

Some overlap is essential for cross-checking.

## 18.6 Synthesis-specific tests

A strong evaluation suite should include cases where:

- One worker invents a citation.
- Two workers disagree on a code path.
- One worker examines an outdated revision.
- A worker produces a valid schema but an unsupported conclusion.
- A required branch fails.
- An optional branch is unavailable.
- A summary removes an important limitation.
- The manager invents a finding not present in any accepted artifact.

The synthesis stage should preserve uncertainty and avoid laundering unsupported claims into authoritative results.

# Part 19 — Multi-agent failure taxonomy

A multi-agent system introduces coordination failures that single-agent systems don't experience as frequently.

| Failure                     | Consequence                                | Mitigation                                  |
| --------------------------- | ------------------------------------------ | ------------------------------------------- |
| Poor decomposition          | Overlapping or incomplete work             | Coverage mapping and plan validation        |
| Worker privilege expansion  | Unauthorized access or effects             | Trusted capability intersection             |
| Context leakage             | Worker receives unnecessary sensitive data | Scoped retrieval and isolation              |
| Worker timeout              | Missing branch                             | Per-task deadline and incomplete status     |
| Manager overload            | Too much handoff content                   | Artifact references and selective retrieval |
| Conflicting reports         | Incorrect synthesis                        | Claim ledger and evidence arbitration       |
| Artifact loss               | Unrecoverable accepted result              | Durable storage and checksums               |
| Recursive delegation        | Cost and worker explosion                  | Depth, concurrency and budget limits        |
| Shared file edits           | Conflicting code changes                   | Isolated workspaces                         |
| Coordinator crash           | Lost orchestration progress                | Durable graph and checkpoint                |
| Stale worker completion     | Invalid state overwrite                    | Fencing generations                         |
| External-effect uncertainty | Duplicate actions                          | Idempotency and reconciliation              |
| Approval confusion          | Unauthorized consequential operation       | Trusted operation-bound approval            |
| Partial branch failure      | False full completion                      | Explicit join policy                        |

## 19.1 Fail-stop versus best-effort synthesis

Different workflows need different failure policies.

A security release review may require every critical branch to pass.

A broad exploratory research task may reasonably synthesize partial findings while disclosing gaps.

The manager shouldn't choose whichever policy makes the answer easier to complete.

The application must encode the required join semantics.

## 19.2 Cancellation

Cancelling a manager doesn't necessarily cancel every spawned worker or already-dispatched external operation.

A production controller should stop new scheduling, signal active workers, track what actually stopped, and reconcile any consequential operations.

The final status must distinguish cancelled work from completed or unknown external effects.

# Part 20 — Production architecture trade-offs

| Decision                      | Benefit                               | Cost or risk                                       |
| ----------------------------- | ------------------------------------- | -------------------------------------------------- |
| Single agent                  | Simple coordination                   | Shared context and sequential bottlenecks          |
| Fixed specialized workers     | Predictable contracts and parallelism | Less adaptive decomposition                        |
| Dynamic manager–worker        | Flexible investigation                | Planning overhead and delegation errors            |
| Fresh worker contexts         | Reduces context interference          | Shared background must be supplied                 |
| Persistent specialist threads | Efficient follow-up                   | More state and lifecycle management                |
| Structured handoffs           | Easier validation                     | Schema and artifact infrastructure                 |
| Full transcript handoffs      | Detailed context                      | High token cost and information overload           |
| Artifact references           | Better provenance and efficiency      | Storage and access management                      |
| Independent synthesis         | Detects unsupported claims            | Additional evaluation cost                         |
| Parallel execution            | Lower elapsed time                    | More concurrency and coordination risk             |
| Shared workspace              | Easy collaboration                    | File conflicts and privilege overlap               |
| Isolated workspaces           | Safer edits                           | Merge complexity                                   |
| Managed multiagent service    | Less orchestration infrastructure     | Provider-specific behavior and service constraints |
| Custom orchestration          | Full control and portability          | Higher engineering burden                          |
| Durable workflow              | Crash recovery and long-running tasks | Persistence and scheduling complexity              |

## 20.1 Recommended architecture for the payment review

For our reference investigation, I recommend:

```mermaid
flowchart TD
    Task["User Task"] --> PlanVal["Trusted Contract Validator"]
    PlanVal --> CoordPlan["Coordinator: Planning"]
    CoordPlan --> BoundedGraph["Bounded Task Graph"]
    
    subgraph Workers["Specialized Workers"]
        W1["Security Worker"]
        W2["Database Worker"]
        W3["Reliability Worker"]
        W4["Test Worker"]
    end
    
    BoundedGraph --> W1 & W2 & W3 & W4
    W1 & W2 & W3 & W4 --> VersionedArt[("Versioned Artifacts")]
    VersionedArt --> ClaimVal["Source & Claim Validation"]
    ClaimVal --> ContradictCheck{"Contradictions?"}
    
    ContradictCheck -- "Yes" --> FollowUp["Bounded Follow-up"]
    FollowUp --> ClaimVal
    
    ContradictCheck -- "No" --> Synth["Synthesis"]
    Synth --> IndepAccept["Independent Acceptance"]
    IndepAccept --> FinalRep["Evidence-backed Report"]

```

Use specialized read-only workers for the initial investigation.

Use a trusted scheduler to handle dependencies and bounded concurrency.

Keep source evidence in an authorized artifact store.

Validate each worker independently before synthesis.

If implementation is later requested, add a separate controlled change workflow rather than allowing research workers to modify production resources.

## 20.2 When not to use multi-agent orchestration

A single agent is often preferable when:

- The task is small and tightly sequential.
- Its evidence fits comfortably within one working context.
- There is little independent work to parallelize.
- Coordination cost would dominate.
- The system has no reliable worker-result validator.
- The task requires tightly coupled editing of one shared resource.

Adding agents before fixing poor retrieval or unclear task requirements often increases complexity without addressing the real problem.

# Part 21 — Integrating Weeks 1–7

Our architecture now draws on nearly every preceding module.

| Week                              | Capability                          | Multi-agent implication                                        |
| --------------------------------- | ----------------------------------- | -------------------------------------------------------------- |
| Week 1 — Claude API               | Messages, tool calls, token usage   | Each worker needs a correct model adapter                      |
| Week 2 — Agent lifecycle          | Bounded execution and task progress | Worker and coordinator state must be explicit                  |
| Week 3 — MCP                      | Tool and integration contracts      | Workers use approved, scoped capabilities                      |
| Week 4 — Agent SDK                | Sessions, subagents, hooks          | SDK can manage some delegation mechanics                       |
| Week 5 — Context engineering      | Retrieval, grounding, memory        | Separate worker contexts, preserve provenance                  |
| Week 6 — Reliability and security | Authorization, approvals, recovery  | Delegation cannot expand authority; effects must be reconciled |
| Week 7, Module 1                  | Architecture patterns               | Select when multi-agent orchestration is justified             |
| Week 7, Module 2                  | Coordination and contracts          | Make collaboration bounded, testable, and recoverable          |

The full conceptual architecture is:



$$ \text{Reliable Multi-Agent Outcome} = \text{Valid Decomposition} + \text{Bounded Delegation} + \text{Verified Worker Artifacts} + \text{Correct Synthesis} + \text{Trusted Acceptance} $$



This is a design framework rather than a literal numerical formula.

The coordinator provides intelligent planning and synthesis.

The application provides authoritative execution control.

# Module 2 — Knowledge consolidation

## Twelve principles to retain

1. Decompose by coherent outcomes, not arbitrary agent count. Each worker should own a bounded information need.
2. Represent dependencies explicitly. A trusted scheduler should enforce prerequisite completion and join policies.
3. Use delegation contracts. Specify objective, scope, tools, evidence, budget, output schema and acceptance criteria.
4. Separate worker roles from worker tasks. Reusable specialization and specific assignment are different concepts.
5. Context isolation doesn't imply security isolation. Separate conversations may still share filesystems and credentials.
6. Delegation must not expand authority. Enforce the effective capability intersection through trusted policy.
7. Bound concurrency, depth and total spending. Per-worker limits alone aren't sufficient.
8. Preserve detailed evidence outside the manager context. Use versioned artifact references and compact handoffs.
9. Validate every worker's output. A completed model turn isn't necessarily an accepted result.
10. Resolve conflicts using evidence and scope. Agreement among workers isn't proof; disagreement isn't automatically failure.
11. Design coordinator recovery. Durable task state, artifact integrity, fencing and operation reconciliation matter.
12. Measure orchestration value. Compare accepted quality, latency, security, reliability and cost against a single-agent baseline.

## Official reference reading

These references reflect the current November 2026 documentation.

- [Claude Agent SDK — Subagents, context inheritance, concurrency and budgets](https://code.claude.com/docs/en/agent-sdk/subagents)
- [Claude Agent SDK — Permission enforcement](https://code.claude.com/docs/en/agent-sdk/permissions)
- [Managed Agents — Subagents, dynamic workflows and advisors](https://platform.claude.com/docs/en/managed-agents/multiagent-orchestration)
- [Managed Agents — Session threads and worker events](https://platform.claude.com/docs/en/managed-agents/session-threads)
- [Managed Agents — Shared session budgets](https://platform.claude.com/docs/en/managed-agents/budgets)
- [Anthropic — How we built our multi-agent research system](https://www.anthropic.com/research/multi-agent-research-system)
- [Anthropic — Building effective agents](https://www.anthropic.com/engineering/building-effective-agents)

#
