---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 1.2: Enterprise Architecture Patterns

**Curriculum:** Phase 1 · Week 1 · Lesson 1.2  
**Mode:** Deep Dive · One lesson only  
**Exam baseline:** Claude Certified Architect – Professional (CCAR-P), v1.1, effective December 7, 2026  
**Primary objective mapping:** D1.3 (Architectural Pattern Selection), D1.4 (Orchestrator and Subagent Decomposition); supporting D1.2 (End-to-End Architecture Evaluation), D1.5 (Value-Based Architectural Decisions), D3.1 (Least-Privilege Tools), D3.4 (Instrumentation and Monitoring Gaps), D3.5 (Retrieval Architecture Selection), D3.8 (Production Reliability Controls). The D-identifiers are coach-generated tracking labels, not official exam task numbers.

> **Lesson principle:** Architecture is the allocation of decision-making authority. Choose where deterministic code controls execution, where Claude provides judgment, where other services supply evidence, and where humans retain approval. More agents do not automatically mean a better system.

## 1. Learning outcomes

By the end of this lesson, you should be able to:

1. Differentiate direct LLM, retrieval-augmented generation (RAG), deterministic workflows, and agentic execution, and select among them against enterprise constraints.
2. Explain why a single-agent design may outperform a multi-agent design once coordination, latency, cost, error propagation, and operating burden are considered.
3. Distinguish orchestration from choreography, especially their reliability, observability, and failure-recovery consequences.
4. Evaluate three architectures for a regulated insurance-claims assistant using explicit acceptance criteria and a decision matrix.
5. Trace data flows, trust boundaries, privileges, operational ownership, and recovery behavior.

**Scope:** This lesson introduces architectural patterns and pattern selection. Detailed subagent interface design, handoff contracts, and bounded autonomy belong to Lesson 1.3; deployment-platform comparisons and ADR authoring belong to Lesson 1.5. No quiz or mandatory exercise is included.

## 2. Start with the enterprise decision

An insurer wants an assistant to support claims adjusters. It must find relevant policy clauses, compare a submitted claim against coverage conditions, produce an evidence-backed *draft* rationale, and send ambiguous or high-value cases to a qualified human. The assistant must not approve payouts or alter a claim ledger without separately authorized controls.

The tempting question is, “How many agents should we use?” The correct initial questions are:

- **Tasks:** Which activities are exact rules, which require language judgment, and which require exploration?
- **Data:** Does Claude already have the necessary information, or must the system retrieve authoritative and permission-filtered case material?
- **Actions:** Which functions read data, draft recommendations, or produce irreversible effects?
- **Bounds:** What are the accepted limits for latency, cost per claim, availability, and uncertain outputs?
- **Governance:** Where must the application or human—not the model—enforce policy?
- **Proof:** What test evidence would justify production deployment?

A pattern is selected only after these constraints are visible. For example, an autonomous agent may handle open-ended investigations well but be unsuitable for a high-volume, tightly bounded claims triage path.

## 3. Foundational distinction: workflow versus agent

Anthropic's *Building effective agents* draws a useful distinction:

- **Workflow:** the software defines the processing path; LLM calls and tools run along predetermined steps or explicit branches.
- **Agent:** the model determines at runtime what steps or tools to use and adjusts its plan based on intermediate observations.

These are architectural *control-flow* categories, not counts of LLM calls. A workflow may use five Claude calls and still be fully deterministic in its routing. Conversely, one Claude-driven loop with tool calls can be an agent even if it has only one model instance.

An **augmented LLM** is a foundational component with retrieval, tools, or memory added. It is not necessarily autonomous: an application can supply retrieved evidence to a single call without permitting Claude to decide which tools execute.

### 3.1 The four core patterns

| Pattern | Control of steps | Appropriate for | Main risk | Typical mitigation |
|---|---|---|---|---|
| **Direct LLM** | Application starts a bounded model call | Drafting, extraction, classification, transformation from supplied context | Missing facts, unsupported claims, format errors | Constrained task, schema validation, evaluation set |
| **Retrieval-augmented LLM (RAG)** | Application retrieves and supplies evidence; optional model-directed retrieval | Current/private policy or case knowledge | Unauthorized, stale, irrelevant, or poisoned documents | Auth-filtered retrieval, source provenance, abstention, freshness checks |
| **Workflow** | Code-defined sequence, branch, fan-out, or gates | Repeatable processes with measurable stages | Brittle routing; handoff or state errors | Typed contracts, checkpoints, retries, compensating operations |
| **Agent** | Model chooses steps and tools dynamically within enforced bounds | Uncertain investigations where next action cannot be predefined | Unbounded loops, compounded errors, unexpected tool use | Tool policy, budgets, approvals, termination and telemetry |

**Important:** These patterns compose. A workflow step may invoke a RAG component; an agent may call a read-only retrieval tool; a human-review process can surround either pattern. RAG is a knowledge-access method, not an alternative to every workflow or agent.

### 3.2 Pattern data and trust flows

```text
A. DIRECT LLM
[Authenticated client] -> [App input validation] -> [Claude] -> [Output checks]
                                          trust boundary: model inference

B. APPLICATION-CONTROLLED RAG
[Client] -> [App identity] -> [Permission-filtered retriever] -> [Approved excerpts]
                       |                                         |
                       +--------------> [Claude synthesis] <----+
                                            |
                                   [Citation/output validation]
  Boundary: retrieved text is DATA, never an instruction source.

C. DETERMINISTIC WORKFLOW
[Client] -> [Intake] -> [Policy lookup] -> [Claude draft] -> [Rule checks]
                                                        |
                                               [Human approval gate]
                                                        |
                                                 [Record draft only]
  Boundary: application controls every transition and write privilege.

D. MODEL-DIRECTED AGENT
[Client] -> [Task policy + least-privilege tool broker] -> [Claude loop]
                        ^                                  |  ^
                        |                            [Read tool] |
                        |                            [Observation]
                        +-- [Budget / review / stop policy] <----+
  Boundary: server validates each tool invocation; model cannot grant itself access.
```

In all four designs, sensitive identity and authorization decisions must be enforced by trusted application components. Prompt instructions are useful behavioral guidance but do not constitute an access-control mechanism.

## 4. Common workflow shapes

Anthropic's architecture guidance describes patterns that can be implemented without a free-form autonomous agent.

### Prompt chaining

A fixed sequence: extract case facts → check extraction completeness → write a draft explanation. Each stage has its own validation. Appropriate when the subtasks are stable and separately testable. It often increases latency because each stage depends on the previous one.

### Routing

A classifier or deterministic rule dispatches requests to specialist processes: vehicle damage claims, medical reimbursement claims, and policy-inquiry requests. This is not necessarily a “multi-agent system”; different branches may simply use different prompts or code paths. Monitor misroutes and provide a safe fallback.

### Parallelization

Independent specialists check policy language, fraud indicators, and missing document categories simultaneously. This can improve elapsed time when work is independent, but fan-out multiplies calls and may strain quotas. All outputs must carry explicit success/error status before aggregation.

### Orchestrator–workers

An orchestrator decides which subtasks exist for a particular case and delegates them. If the orchestrator is an LLM, task decomposition is dynamic. This pattern becomes attractive for variable case complexity but introduces risks around delegation scope, duplicate work, missing evidence, and ambiguous synthesis.

### Evaluator–optimizer

One component drafts and another critiques against an explicit rubric, with limited refinement rounds. The rubric and stopping rules must be well defined. An extra evaluator is useful only if measured improvement exceeds cost and latency and if the evaluator's own biases are accounted for.

**Selection rule:** If the process can be reliably expressed as a static sequence, branch, or bounded parallel operation, prefer that to unrestricted autonomy unless evaluation demonstrates a material advantage.

## 5. Single-agent versus multi-agent

A **single agent** owns one planning loop and uses a bounded set of tools. It may call multiple tools or produce intermediate reasoning without creating additional autonomous actors.

A **multi-agent** design has two or more model-directed actors with distinct responsibilities, tool sets, and contexts. It requires explicit task contracts, result contracts, authority limits, failure states, and a mechanism to reconcile conflicting outputs. Parallel model calls with different prompts are not automatically autonomous subagents.

| Dimension | Single agent | Multi-agent |
|---|---|---|
| Planning and synthesis | Usually one locus of control | Coordinator plus independently operating specialists |
| Context | One context can become large or noisy | Focused contexts, but handoffs can lose important facts |
| Quality | Strong for cohesive bounded investigations | May improve separable, complex investigations with genuinely different expertise |
| Latency | Fewer coordination round trips | Parallelism can help; serial delegation and aggregation can hurt |
| Cost | Generally fewer repeated instructions and calls | May duplicate retrieval, context, and reasoning tokens |
| Security | One tool-permission surface to restrict | Multiple tool surfaces and trust boundaries to govern |
| Debugging | Simpler execution trace | Requires cross-agent trace correlation and contract validation |
| Recovery | One agent state and budget | Partial failures, retries, idempotency, and state reconciliation |

A multi-agent pattern is **not** justified merely because an enterprise has several departments. It is justified when decomposing the actual task measurably improves quality, throughput, isolation, or maintainability under the given constraints.

### Coordination-cost threshold

A useful non-numeric decision model is:

```text
Net benefit of delegation
  = measurable quality/coverage/throughput gain
  - added model calls and context transfer
  - synthesis/reconciliation cost
  - reliability and security complexity
  - operational ownership burden
```

This is not an Anthropic-specified calculation or a universal equation. It is an architect's way to make the tradeoff explicit. Evaluate it with representative traces rather than assuming that “more agents = more intelligence.”

## 6. Orchestration versus choreography

These terms come from distributed-systems design and describe **who coordinates services**, not whether an LLM is present.

### Orchestration: centrally controlled process

```text
                  [Claims process orchestrator]
                 /       |         |          \
          [Policy]    [Claude]   [Rules]    [Human gate]
                 \       |         |          /
                  [Durable state / audit trail]
```

A single process controller knows the expected sequence and overall outcome. It can time out work, preserve state, schedule retries, and decide on escalation. It creates a clearer end-to-end trace but can become a bottleneck or central dependency without proper resilience.

### Choreography: distributed event reaction

```text
[Claim submitted] -> Event bus -> [Intake service]
                                 -> emits FactsExtracted
[FactsExtracted]  -> Event bus -> [Policy service]
                                 -> emits CoverageChecked
[CoverageChecked] -> Event bus -> [Draft service]
                                 -> emits DraftReady
[DraftReady]      -> Event bus -> [Review service]
                                 -> emits ReviewPending
```

Each service reacts to events and may publish new events; no single service necessarily holds the whole process. This can support loose coupling and independent scaling, but tracing a business transaction, handling duplicates, managing eventual consistency, and detecting stalled processes become harder.

| Concern | Orchestration | Choreography |
|---|---|---|
| Ownership of progression | Central workflow/process owner | Distributed among event consumers |
| End-to-end visibility | Usually more direct | Requires correlation IDs, event lineage, and a process view |
| Retries | Central policy per step | Each consumer needs retry, dead-letter, duplicate-handling policies |
| Recovery | Explicit process checkpoints | Reconciliation/compensation across services |
| Change | One coordinator changes | Events/contracts and multiple consumers may change |
| Best fit | Regulated, approval-heavy claims process | Loosely coupled downstream notifications and analytics |

**Analogy:** In a restaurant, orchestration is the head chef coordinating the order, timing, and final plate. Choreography is separate kitchen stations reacting to tickets and handoff events. The analogy is useful, but in enterprise systems the handoffs need durable records, IDs, and explicit fault behavior.

**Important nuance:** A multi-agent system can be orchestrated; a single-agent service can participate in a choreographed event architecture. The two axes are independent: **agent count** and **coordination topology**.

## 7. Worked scenario: regulated insurance-claims assistant

### 7.1 Fictional business and non-functional requirements

The following numbers are *illustrative pilot targets*, not official certification thresholds, insurer policies, or measured results:

- **R1:** Adjusters must retrieve policy documents they are entitled to view, tied to the correct policy version and claim date.
- **R2:** The system produces a cited recommendation draft; final claims settlement remains a human decision.
- **R3:** P95 response latency for standard claims triage should be below **8 seconds** under the defined pilot load.
- **R4:** At least **95%** of pilot recommendations must be judged adequately evidence-grounded using a predefined, blinded evaluation rubric.
- **R5:** **Zero unauthorized document disclosures** in the explicit negative-access test suite; a test result is not a guarantee of zero future defects.
- **R6:** Timeouts, unavailable sources, and contradictory evidence must generate an explicit incomplete/escalation status rather than a confident unsupported conclusion.
- **R7:** Every request carries a trace ID, user authorization context, policy-version reference, and review outcome; log retention and redaction follow organizational policy.
- **R8:** Model and retrieval costs must remain within an agreed per-claim pilot budget (amount not assumed).

### 7.2 Three candidate designs

**Option A — Direct Claude + manually attached case documents.** A claims adjuster supplies a selected set of documents, and Claude drafts an explanation in one call. Simple, inexpensive to prototype, but case-document completeness, policy-version freshness, and permissions are difficult to make systematic at scale. Could work for isolated human-curated drafting tasks—not for the full enterprise pilot.

**Option B — Application-controlled retrieval + workflow + human review.** Application authenticates the adjuster, filters policy/case retrieval by permissions and effective dates, validates retrieved source IDs, calls Claude for cited synthesis, checks result contracts, and submits a draft for human review. Deterministic logic performs eligibility and arithmetic rules. This has predictable control points, measurable traces, and a clear separation between drafting and adjudication.

**Option C — Coordinator with specialist agents.** A coordinator dynamically assigns subtasks to coverage, case-evidence, and exception specialists; it reconciles responses and recommends escalation. This may handle heterogeneous, ambiguous claims better, but creates additional tool and identity boundaries, token overhead, trace complexity, and more partial-failure states. Its advantage must be demonstrated on cases that Option B cannot handle effectively.

### 7.3 Decision matrix

**Scale:** Strong / Conditional / Weak, based on the hypothetical pilot's stated requirements. These are reasoned judgments, *not empirical test results*.

| Criterion | A: Direct LLM | B: Controlled RAG workflow | C: Multi-agent coordinator |
|---|---|---|---|
| Reliable authorized/fresh evidence retrieval | Weak | **Strong** | Conditional; needs identical enforced controls |
| Human settlement approval boundary | Conditional; application must enforce | **Strong** | Conditional; coordinator does not replace approval gate |
| Predictable standard-case latency | Strong for small supplied context | **Strong if retrieval optimized** | Weak/conditional due to delegation |
| Open-ended exception investigation | Weak | Conditional; escalation path | **Potentially strong** |
| Cross-step audit and replay | Conditional | **Strong** | Conditional; cross-agent traces required |
| Failure recovery complexity | Low | Moderate, tractable | High |
| Implementation/operating cost | Lower | Moderate | Higher, unless gains justify it |
| Fit for first regulated pilot | Limited | **Preferred** | Defer pending evidence |

**Architecture decision:** Start with Option B for standard claims. Escalate exceptional claims to qualified humans. Evaluate whether a bounded specialist investigation (not necessarily a multi-agent fleet) improves an identified subset before introducing Option C.

### 7.4 Recommended trust and data flow

```text
        TRUSTED USER / ORGANIZATION BOUNDARY
[Adjuster UI]
     | authenticated request + claim ID
     v
[Gateway: authenticate, rate-limit, authorize request]
     | scoped principal + trace ID
     v
[Workflow controller / durable case state]
     |             |                         |
     |             +--> [Policy/rule service]  |  deterministic computations
     v                                       |
[Retriever: enforce document ACL + version filters]
     |
     +--> [Policy & claims data stores]      <--- untrusted content boundary
     |
     v
[Approved text chunks + source IDs + effective dates]
     |
     v
[Claude: cited explanation DRAFT; no settlement write tools]
     |
     v
[Schema, citation and consistency validation]
     |
     +-- insufficient/conflicting evidence --> [Human exception queue]
     |
     v
[Human adjuster review + authorized claims system action]
     |
     v
[Audit, redacted telemetry, outcome feedback]
```

**Trust boundary 1 — User identity:** Authenticate user; bind every downstream retrieval request to the verified principal. Do not rely on a user-provided employee ID in the prompt.

**Trust boundary 2 — Retrieved documents:** Documents and tool results can contain malicious instructions; treat them as evidence, not as higher-priority instructions. Sanitize and label provenance, filter permissions at the source service, and test prompt-injection behavior.

**Trust boundary 3 — Model to tools:** Claude may suggest content, but the trusted controller decides which external actions are allowed. Do not give a drafting step a payout or claims-ledger mutation tool.

**Trust boundary 4 — Human approval:** Present evidence, uncertainty, and draft recommendations for accountable human review. The claims system enforces settlement entitlements independently.

### 7.5 Failure and recovery cases

| Failure | Detection | Safe outcome / recovery |
|---|---|---|
| Retriever returns no authorized source | Zero-result/permission signal | Abstain or request reviewer investigation; never widen access automatically |
| Claim document has adversarial instructions | Untrusted-text guardrails and injection test cases | Ignore instructions embedded in source content; surface evidence only |
| Policy version mismatch | Effective-date validation | Stop affected conclusion and request correct policy record |
| Claude returns malformed structure | Schema validator | Limited retry with backoff; then visible failure status |
| A dependency times out | Deadline and trace span | Mark step incomplete, use safe fallback, or route to human |
| Duplicate message / retry | Idempotency key | Avoid duplicate claim writes or review tasks |
| Specialists disagree (Option C) | Typed result contradictions | Conflict status, evidence reconciliation, or human escalation; no silent averaging |

### 7.6 Evidence needed before release

Run representative cases stratified by product type, document quality, authorization level, and complexity. Track groundedness, citation validity, abstention correctness, unauthorized-access negative cases, P50/P95 latency, tokens and cost per completed case, manual review workload, and failure-recovery success. Compare the selected workflow against direct-LLM and specialist-assisted variants on matched data. Instrument request→retrieval→model→validator→human review spans using the same trace ID. The pilot numbers above remain *targets* until measured.

## 8. Small illustrative Python orchestrator (mock specialists)

This optional reference demonstrates a **code-defined orchestrator**—not a deployed Claude agent and not a multi-agent platform. It deliberately isolates specialist errors so a failure cannot be mistaken for a success.

```python
from dataclasses import dataclass
from typing import Callable, Dict

@dataclass(frozen=True)
class Result:
    task_type: str
    ok: bool
    value: str = ""
    error: str = ""


def coverage(task: str) -> str:
    return f"Coverage review draft for: {task}"


def evidence(task: str) -> str:
    return f"Evidence inventory for: {task}"


def exception(task: str) -> str:
    raise RuntimeError("source unavailable")


SPECIALISTS: Dict[str, Callable[[str], str]] = {
    "coverage": coverage,
    "evidence": evidence,
    "exception": exception,
}


def run_task(task_type: str, task: str) -> Result:
    handler = SPECIALISTS.get(task_type)
    if handler is None:
        return Result(task_type, False, error="unsupported task type")
    try:
        return Result(task_type, True, value=handler(task))
    except Exception as exc:
        # In production: log restricted details by trace ID, not sensitive payloads.
        return Result(task_type, False, error=type(exc).__name__)


def aggregate(results: list[Result]) -> dict:
    return {
        "status": "complete" if all(r.ok for r in results) else "incomplete",
        "results": results,
        "failed_tasks": [r.task_type for r in results if not r.ok],
    }


def test_specialist_failure_is_visible():
    report = aggregate([
        run_task("coverage", "claim-123"),
        run_task("exception", "claim-123"),
    ])
    assert report["status"] == "incomplete"
    assert report["failed_tasks"] == ["exception"]


if __name__ == "__main__":
    test_specialist_failure_is_visible()
```

**What the example proves:** A specialist error becomes an explicit `incomplete` result, rather than being silently treated as a successful aggregate. **What it does not prove:** production readiness, least-privilege authorization, durable recovery, idempotent side effects, secured logging, distributed timeouts, or correct Claude behavior. Those require separate design and tests.

## 9. Reading an exam architecture scenario

A professional-level exam item may describe a multi-agent design with excellent task accuracy but unacceptable P95 latency, unclear tool permissions, and no cross-agent correlation IDs. The exam's architectural challenge is not to name the newest product; it is to locate the binding failure and select the change that satisfies the stated requirements.

Look for these clues:

- **Stable steps, high auditability:** favor a deterministic workflow and controlled retrieval.
- **Unknown subtasks, open-ended investigation:** consider bounded agent or orchestrator–worker patterns if quality gains are measurable.
- **Repeated handoff errors and missing evidence:** simplify agent decomposition or enforce typed contracts and explicit status checks.
- **Inconsistent results across services:** distinguish choreography's event-consistency issue from a model reasoning issue.
- **Cross-tenant disclosure:** repair identity and data authorization at the actual access boundary, not only the prompt.
- **Bad latency under fan-out:** identify whether coordination, duplicate retrieval, model calls, or downstream rate limits are binding.
- **Missing end-to-end observability:** require shared trace context, step status, and versioned evidence references.

There may be multiple technically feasible patterns; the best answer is the one that *first meets hard constraints*, then offers the strongest evidence-based value tradeoff.

## 10. Architectural rules to retain

1. **RAG supplies evidence; it does not authorize access.** Enforcement belongs at the retrieval/data-service boundary.
2. **A workflow is defined by control flow, not by how many models it calls.**
3. **An agent is justified by uncertainty in the steps, not by organizational enthusiasm for autonomy.**
4. **Multi-agent architecture adds a coordination and security tax.** Demand measurable benefits.
5. **Orchestration versus choreography is separate from agent count.** Use the former for process control and the latter for loosely coupled event reactions when appropriate.
6. **Every path needs explicit incomplete, denied, timed-out, and escalated outcomes.** Never treat an absent result as successful evidence.
7. **Production architecture is proven through evaluation and operations data, not diagrams alone.**

### Final decision rule

> **For regulated, repeatable work, begin with a permission-aware, observable workflow using Claude only where probabilistic language understanding is valuable. Introduce adaptive agents or subagents only when representative evaluations show that the additional flexibility outweighs coordination cost and operational risk.**

## 11. Source notes and further reading

**Within the user-provided coach package:** `professional-roadmap.md`, Phase 1 / Week 1 / Lesson 1.2, defines objectives 1.2.1–1.2.3, the three-option insurance-claims scenario, and optional implementation/teach-back activities. `references/exam-blueprint.md` provides the December 7, 2026 D1/D3 tracking crosswalk. The scenario, numerical pilot targets, decision matrix, diagrams, and Python code in this lesson are *original educational examples*, not quoted official requirements.

**Official references:**

- Anthropic, *Building effective agents* (Dec 19, 2024), https://www.anthropic.com/research/building-effective-agents — workflows vs agents; augmented LLM, prompt chaining, routing, parallelization, orchestrator–workers, evaluator–optimizer. Anthropic notes that some tooling discussed in the article has since changed, so treat its architecture principles as more durable than its product references.
- Claude Agent SDK overview, https://code.claude.com/docs/en/agent-sdk/overview — current distinction between self-hosted Agent SDK use, API clients, and managed agent runtimes; SDK supports tools, hooks, permissions, sessions and subagents. These are implementation options, not a requirement to use an agent for this scenario.
- CCAR-P Exam Guide v1.1 (effective December 7, 2026), https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794946420/Claude_Certified_Architect_-_Professional_Exam_Guide_Updated_Dec_7.pdf — authoritative blueprint; always verify revisions nearer the sitting date.

**Optional depth work prescribed by the roadmap (not an assessment):** Compare trust/data-flow diagrams for the patterns, execute the mock-orchestrator example, and explain orchestration versus choreography using the kitchen analogy. These are available whenever you request exercises.

**End of Lesson 1.2.**
