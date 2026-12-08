---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lesson 1.3 — Multi-Agent Orchestration

**Track:** Claude Certified Architect – Professional (CCAR-P)  
**Phase:** 1 — Solution Design & Architecture  
**Blueprint:** December 7, 2026 edition; Domain 1 (18%), especially skill-side objectives D1.3 and D1.4  
**Mode:** Deep Dive | No required assessment

> **Architectural principle:** A coordinator can delegate reasoning, but it cannot delegate accountability. Every subtask needs a bounded mandate, enforceable tool scope, explicit result state, and a well-defined failure path.

## Learning objectives

The canonical `professional-roadmap.md` defines precisely three sublessons:

- **1.3.1 Coordinator, worker, and specialist agents:** role boundaries and minimal context.
- **1.3.2 Task delegation, state handoff, and typed result contracts.**
- **1.3.3 Bounded autonomy, recovery signals, and graceful termination.**

The roadmap's scenario is a **multi-agent financial research assistant**; its architecture decision is when to collapse a multi-agent design into a simpler workflow. The optional depth task extends the Lesson 1.2 orchestrator and proves that a failed subtask never silently yields a successful aggregate. These lesson IDs are course numbers, while **D1.3/D1.4** are *coach tracking identifiers*, not official exam question numbers.

## 1. Business problem before agent roles

A bank's internal investment-research team prepares briefings from market disclosures, approved internal research, and policy documents. Analysts need a sourced summary of an issuer's financial position, credit risks, and relevant internal restrictions. The content is dynamic; different issuers require different investigation paths. However, the bank does **not** authorize the system to place trades, contact clients, or publish research without review.

A possible design uses three specialist research agents under a coordinator. But the word *agent* is not a requirement. Architecture must first establish:

| Dimension | Proposed requirement (illustrative, not exam threshold) |
|---|---|
| Outcome | Produce an analyst-reviewable, source-linked briefing |
| Sources | Licensed market data and authorized internal documents |
| Quality | Every material claim traceable to permitted sources |
| Separation | Internal research entitlement enforced per requester |
| Control | No trading, portfolio mutations, publication, or external messaging |
| Failure | Incomplete research must be labeled incomplete, not “finished” |
| Cost/latency | Defined per-report budgets and deadline, with measurable SLOs |
| Owner | Research product owner approves publication; platform team operates runtime |

A fixed retrieval-and-summarization workflow may satisfy all of this. A multi-agent architecture is justified only if decomposition improves the measured quality or coverage of otherwise unpredictable investigations enough to offset more model calls, handoffs, latency variability, and security complexity.

## 2. First principles: workflow, coordinator, worker, specialist

An **LLM workflow** has predetermined control flow: application code routes steps, invokes tools, and decides when tasks are complete. An **agent** dynamically decides parts of its own process through model-generated planning/tool selection within host-enforced limits. An **orchestrator-workers pattern** sits between these: a coordinator determines subtasks from the request, delegates them to worker executions, and synthesizes their findings. Anthropic describes this pattern in [Building effective agents](https://www.anthropic.com/research/building-effective-agents).

Roles:

- **Coordinator:** understands the user mandate, selects work units, assigns constrained scopes, monitors status, resolves omissions/conflicts, and produces an aggregate only after completion rules are met. The coordinator should not have broad operational permissions simply because it can direct workers.
- **Worker:** a single execution of a bounded task, such as checking a financial statement. It may be a fixed function, a model call, or an agent loop.
- **Specialist agent:** a worker with a focused domain, prompt/context, permitted tools, and a structured output contract; e.g., financial-statement analyst, credit-risk researcher, or policy checker.
- **Deterministic supervisor/runtime:** outside the model, enforces budget, timeouts, authorization, tool policy, state transitions, and aggregation eligibility.

**Important distinction:** A specialist can be an agent without being independent of enterprise policy. Nor does every specialist require its own model; deterministic validation and retrieval remain ordinary code.

### Logical architecture

```text
 Analyst (authenticated, entitled)
              |
              v
 API / request policy / request-scoped identity
              |
              v
 +---------------------------------------------+
 | Deterministic orchestration supervisor      |
 | - global budget, deadline, correlation ID   |
 | - allowed specialists / tool policies       |
 | - task state, retry policy, aggregate gate   |
 +-------------------+-------------------------+
                     |
              Coordinator
                     |
         plan, delegate, reconcile
             /       |       \
            v        v        v
   Financials     Credit     Policy
   specialist     specialist specialist
   read-only      read-only  scoped internal
   market data    evidence   policy retrieval
            \       |       /
             v      v      v
       Typed results + source evidence
                     |
           Validate completeness
                     |
          Draft with caveats OR
           fail / human escalation
                     |
          Human research review
```

The supervisor and coordinator are conceptually distinct. Claude may recommend which task to run; the supervisor must verify each recommendation before invoking tools. A prompt saying “do not trade” does not replace a runtime denial of trading permissions.

## 3. Sublesson 1.3.1 — Boundaries and minimal context

**Why separate contexts?** Deep specialists can focus on a smaller, relevant set of evidence and instructions. This can reduce distraction and lower context overhead for the coordinator: a specialist returns a compact, evidence-linked finding instead of sending back its entire internal conversation. In Anthropic's multi-agent research discussion, subagents work on separate research aspects and return compressed results to a lead agent ([source](https://www.anthropic.com/research/multi-agent-research-system)).

**Context allocation:**

| Context | Coordinator gets | Specialist gets |
|---|---|---|
| Goal | User's full authorized outcome | Narrow task-specific objective |
| Access | Entitlement metadata, not secrets | Only scoped retrieval credentials/tools |
| Evidence | Source-indexed conclusions | Documents needed for its question |
| History | Task status and short rationale | Its own task-local reasoning history |
| Output | Typed summary, citations, uncertainty | Contract defining acceptable fields |

Do **not** simply clone the full user session, all connected tools, and every internal source into each agent. That multiplies attack surface, information exposure, and tokens. The coordinator should not receive credentials or unauthorized retrieved records as a side effect of delegation.

### When specialists are worthwhile

- Different strands of work are substantially independent.
- They use different source permissions, tools, or expertise.
- Their results can be checked and synthesized against a defined contract.
- A parallel or delegated design materially improves coverage/latency/quality.

### When over-decomposition fails

1. **Duplication:** Specialists research the same question because assignments are vague.
2. **Fragmentation:** Each produces a locally plausible result, but none owns an essential cross-cutting dependency.
3. **Reintegration failure:** The coordinator merges contradictory or incomplete outputs as if all were verified.

These are architecture-level failure patterns synthesized from Anthropic's research and the roadmap; they are not claimed to be an official enumerated exam list.

## 4. Sublesson 1.3.2 — Delegation, handoff, typed contracts

A **handoff** is a transfer of a constrained task and its required state, not necessarily a free-form conversation. Define a schema before introducing parallelism.

### Task contract

```json
{
  "task_id": "issuer-482-credit",
  "request_id": "briefing-482",
  "specialist": "credit-risk",
  "objective": "Identify disclosed refinancing and liquidity risks",
  "allowed_source_classes": ["licensed-filings", "approved-research"],
  "allowed_tools": ["search_disclosures", "read_disclosure"],
  "max_turns": 6,
  "deadline_seconds": 25,
  "required_evidence_count": 2
}
```

Fields are illustrative application contracts, **not** official Claude API fields. In production, verify source grants against the requester; do not trust client-supplied `allowed_tools`. `max_turns` bounds one dimension of effort but does not replace cost, duration, concurrency, or tool-rate limits.

### Result contract

```json
{
  "task_id": "issuer-482-credit",
  "status": "completed",
  "findings": ["Refinancing exposure identified"],
  "evidence": [
    {"source_id":"filing-2026-q3", "claim_id":"refinance-01"}
  ],
  "uncertainties": ["No subsequent covenant amendment in available data"],
  "turns_used": 4,
  "error_code": null
}
```

Recommended statuses are `pending`, `running`, `completed`, `failed`, `timed_out`, `budget_exceeded`, `cancelled`, and `needs_review` (your application's statuses, **not** Claude public run states). Each result requires a task ID, status, and machine-checkable evidence references. A fluent-looking text answer must never be treated as a successful result merely because a model generated it.

### Handoff invariants

1. **Identity preservation:** Task IDs and request correlation IDs match the issued task.
2. **Scope enforcement:** A worker cannot expand its source or tool permissions.
3. **Schema validation:** Required fields, types, lengths, and allowed status values are checked in code.
4. **Provenance:** Each material assertion carries a resolvable, authorized evidence reference.
5. **Status integrity:** A failed, timed-out, or incomplete task cannot be normalized to `completed` during synthesis.
6. **Conflict visibility:** Contradictory findings are retained and escalated rather than silently flattened.
7. **Idempotency:** Repeating a task must not duplicate external side effects; here, workers are strictly read-only.

If the credit specialist fails while financials and policy specialists succeed, the coordinator must either label the briefing **partial**, request permitted recovery, or fail the overall task according to policy. It must not say “all checks passed.”

## 5. Sublesson 1.3.3 — Bounded autonomy and recovery

Autonomy is useful only within enforceable boundaries. Place limits in execution code and infrastructure, not exclusively in model instructions.

| Boundary | Example enforcement | Why it matters |
|---|---|---|
| Tool capability | Allowlist read-only search/read tools | Prevent unwanted actions |
| Data authority | Requester-scoped authorization at data service | Prevent cross-tenant leakage |
| Turns | Supervisor checks `turns_used` against `max_turns` | Stop runaway planning |
| Deadline | Per-worker and end-to-end timeouts | Contain stalled jobs |
| Spend | Global and task-level token/currency ceilings | Limit excessive costs |
| Concurrency | Worker pool semaphore | Protect dependent services |
| Side effects | None for research; approvals for irreversible actions | Reduce blast radius |
| Termination | Explicit final state and cancellation propagation | Avoid zombie execution |
| Recovery | Policy-governed retry with bounded attempts | Prevent endless retry cycles |

### Failure recovery policy

- **Transient tool outage:** retry a bounded number of times with exponential backoff and jitter, only for safe/idempotent operations.
- **Bad task decomposition:** coordinator may re-plan with a small remaining budget, but must retain the original failed task in the audit trail.
- **Timeout or turn exhaustion:** terminate or cancel the specialist; mark its result incomplete. Optional human escalation.
- **Malformed result:** reject during schema validation; optionally allow one repair attempt within the original budget.
- **Conflicting evidence:** return disagreement and source citations; require human adjudication for consequential conclusions.
- **Unauthorized tool request:** deny before execution, log the policy decision, and consider terminating that worker.

**Graceful termination** means the system reaches an explicit stable terminal outcome, releases resources, logs what finished or failed, and gives the user an honest account of missing work. It does not mean generating a polished answer regardless of the outcome.

Claude API tool-use loops expose stop reasons such as `tool_use` versus terminal answer states; the application must handle these carefully. A stopped model response is not the same as a verified, completed business task. See [tool use mechanics](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works).

## 6. End-to-end example: financial research briefing

**Request:** “Prepare a research briefing on Issuer Z, highlighting liquidity, credit, and any internal trading restrictions.” Fictional firm, no investment advice.

**Plan:**

1. Supervisor authenticates analyst, resolves permitted datasets, assigns request ID, sets budget.
2. Coordinator returns typed proposed tasks: financial statements, credit risk, and internal policy screening.
3. Supervisor validates tools and entitlements; issues independent read-only tasks.
4. Specialists retrieve evidence. They return summaries, source IDs, uncertainty, and explicit statuses.
5. Supervisor rejects malformed responses and checks required task completeness.
6. Coordinator synthesizes *only from validated results*, with any contradictions highlighted.
7. Deterministic final policy gates the report; human analyst approves use and publication.

**Trust boundaries:** analyst→gateway (authentication); coordinator→worker (delegation policy); worker→retrieval service (source-level authorization); tool content→model (untrusted evidence/prompt injection risk); model output→aggregation (schema/provenance checks); draft→human (approval and accountability).

**Failure case:** The credit specialist exhausts its turn budget while trying to resolve inconsistent debt disclosures. The worker returns `budget_exceeded`. Since credit analysis is required, the supervisor must report the briefing as incomplete/blocked; financials and internal-policy sections can be retained as provisional evidence but not released as a complete briefing.

### Acceptance evidence, not invented results

| Claim to prove | Example test |
|---|---|
| Delegation scope | Specialist cannot call an unapproved tool |
| Entitlement isolation | Cross-department documents remain inaccessible |
| No false aggregate success | Required failed worker causes aggregate failure |
| Bounded autonomy | Worker over turn limit reports `budget_exceeded` |
| Truthful synthesis | Missing sources appear as uncertainty/incomplete status |
| Auditability | Every task and source links to request ID |
| Cost | Recorded tokens and tool invocations remain within budget |
| Recovery | Timeout paths release resources and end in terminal state |

These are suggested validation criteria; no benchmark measurements are claimed.

## 7. Design alternatives and when to collapse the agents

| Pattern | Best conditions | Costs and failure risks |
|---|---|---|
| Single direct Claude call | Small, bounded, supplied context | Low control complexity; context may be insufficient |
| Deterministic workflow | Known research sections and fixed sources | Predictable, easy to audit; can miss unforeseen subtasks |
| Single tool-using agent | Investigation varies but is manageable in one context | Adaptive, fewer handoffs; loop risk and context growth |
| Coordinator + specialists | Independent, variable work strands with measurable upside | More calls, duplication, handoff failures, coordinator bottleneck |

**Collapse to a simpler workflow when:**

- Subtasks can be fully enumerated in advance.
- Specialist outputs are highly dependent and serial anyway.
- Handoff overhead exceeds benefits.
- The team cannot verify specialist evidence or recovery states.
- Privilege isolation can be achieved more safely with fixed services.
- Evaluation shows no quality improvement relative to the simpler baseline.

A multi-agent diagram is not evidence that multi-agent architecture is warranted. Evaluate against a simpler baseline on the same task set, comparing quality, groundedness, cost, latency, and incident/operational complexity.

## 8. Runnable Python reference: fail-closed aggregation

This standard-library demonstration **does not call Claude**; it implements the application-side invariants a Claude-powered coordinator must respect. The real integration would substitute specialist runners that call the Claude API or Agent SDK while preserving the contract and enforcement boundaries.

```python
from dataclasses import dataclass
from enum import Enum
from typing import Callable, Dict, List

class Status(str, Enum):
    COMPLETED = "completed"
    FAILED = "failed"
    BUDGET_EXCEEDED = "budget_exceeded"

@dataclass(frozen=True)
class Task:
    id: str
    max_turns: int
    required: bool = True

@dataclass(frozen=True)
class Result:
    task_id: str
    status: Status
    turns_used: int
    finding: str = ""
    evidence_ids: tuple = ()


def run_worker(task: Task, worker: Callable[[Task], Result]) -> Result:
    try:
        result = worker(task)
    except Exception:
        return Result(task.id, Status.FAILED, 0)
    if result.task_id != task.id or result.turns_used < 0:
        return Result(task.id, Status.FAILED, 0)
    if result.turns_used > task.max_turns:
        return Result(task.id, Status.BUDGET_EXCEEDED, result.turns_used)
    if result.status == Status.COMPLETED and not result.evidence_ids:
        return Result(task.id, Status.FAILED, result.turns_used)
    return result


def aggregate(tasks: List[Task], results: List[Result]) -> Dict[str, object]:
    by_id = {r.task_id: r for r in results}
    if len(by_id) != len(results):
        return {"status": "failed", "reason": "duplicate task result"}
    missing_or_failed = [
        t.id for t in tasks
        if t.required and (
            t.id not in by_id or by_id[t.id].status != Status.COMPLETED
        )
    ]
    if missing_or_failed:
        return {"status": "incomplete", "failed_required": missing_or_failed}
    return {
        "status": "completed",
        "findings": [r.finding for r in results if r.status == Status.COMPLETED],
    }


def test_no_false_success():
    tasks = [Task("financials", 5), Task("credit", 5)]
    results = [
        Result("financials", Status.COMPLETED, 2, "Cash reviewed", ("src-1",)),
        run_worker(tasks[1], lambda t: Result(t.id, Status.COMPLETED, 7, "", ("src-2",))),
    ]
    assert results[1].status == Status.BUDGET_EXCEEDED
    assert aggregate(tasks, results)["status"] == "incomplete"


if __name__ == "__main__":
    test_no_false_success()
    print("Test passed: failed required specialist cannot become aggregate success")
```

**Scope limitations:** This example enforces only selected invariants. A production design must also implement timeout/cancellation, allowlisted tools, source authorization, spend accounting, schema validation, retries, telemetry, and human approval. Never treat the Python example as a full secure agent runtime.

## 9. How this appears in CCAR-P architecture scenarios

A professional exam-style artifact might show an orchestrator with several specialist agents. The diagram may look sophisticated, yet the first failure occurs at a particular interface:

- **Coordinator forwards full customer history** to an unnecessary specialist → context and data minimization failure.
- **Specialist receives broad write-capable MCP tools** for a read-only task → least-privilege failure.
- **Worker times out; coordinator produces a success response** → aggregation and termination failure.
- **Two specialists return conflicting source claims; synthesis silently chooses one** → provenance and review failure.
- **Fixed, predictable tasks are delegated through nested dynamic agents** → avoidable complexity and cost.

Look for the **first architectural boundary** that fails the stated requirement, not the most impressive component or a generic prompt refinement. Key phrases include *auditability, unpredictable subtasks, least privilege, source custody, partial failure, human approval, cost ceiling,* and *time budget*.

## 10. Architectural decision record — illustrative

**ADR-013: Bounded coordinator–specialist research**

- **Context:** Research tasks vary by issuer, but reporting requires independent financial, credit, and policy evidence. Reports must be authorized and reviewed by humans.
- **Decision:** Pilot a supervisor-enforced coordinator with three read-only specialists and typed results. Gate publication on successful required tasks and human review.
- **Alternatives:** Fixed retrieval workflow; one tool-using Claude agent; unrestricted multi-agent swarm.
- **Rationale:** Separation may improve coverage and provide isolated context/permissions; gains are unproven until evaluated.
- **Consequences:** Additional model calls, tracing and reconciliation complexity, specialist concurrency controls, and incomplete-result handling.
- **Validation:** Compare against fixed workflow using the same sanctioned test set and cost/quality/latency rubric.
- **Rollback:** Return to the deterministic workflow if the pilot fails to demonstrate benefit or if reliability/security gates are unmet.
- **Status:** Illustrative proposal, not an approved organizational decision.

## 11. Summary and decision rule

- The **coordinator** decomposes and synthesizes; **workers** execute scoped tasks; **specialists** provide focused reasoning or tools; the **supervisor** enforces policy and lifecycle.
- Limit each specialist to the least context, source access, tools, turns, time, and spend needed.
- Use typed handoffs, evidence references, and explicit status transitions.
- A failed required task cannot become an overall success; graceful termination must disclose incompleteness.
- Multi-agent is justified only by measured improvement over simpler workflows or a single agent.

> **CCAR-P decision heuristic:** When task decomposition is variable and independent, consider coordinator-workers—but require deterministic authorization, bounded execution, verifiable handoffs, and a fail-closed aggregate. If subtasks are predictable or coordination cannot be governed, simplify the architecture.

## Sources and provenance

**Curriculum source:** `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md`, Lesson 1.3; `SKILL.md`; `references/exam-blueprint.md` (skill-side D1.3/D1.4). The banking use case, contracts, ADR, Python example, and proposed thresholds are original illustrative teaching material.

**Official technical reading:**

1. [Anthropic — Building effective agents](https://www.anthropic.com/research/building-effective-agents): orchestrator-workers, parallelization, complexity trade-offs.
2. [Anthropic — How we built our multi-agent research system](https://www.anthropic.com/research/multi-agent-research-system): coordinator-specialist research, context isolation, coordination failures.
3. [Claude Platform — How tool use works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works): API tool-loop and stop-reason handling.

**Optional depth-track activities from the roadmap (not required):** extend Lesson 1.2's orchestrator with specialist budgets and a no-false-success test; explain bounded autonomy to a junior engineer. These are suggestions, **not completed user work or a required knowledge check**.
