---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 1.4: Workflow and Task Decomposition

**Curriculum:** Phase 1, Week 2 — Solution Design & Architecture  
**Study mode:** Deep Dive | **Blueprint baseline:** CCAR-P v1.1, effective December 7, 2026  
**Primary skill objective mapping:** D1.1 (Task Delegation Between Claude and Humans), D1.2 (End-to-End Architecture Evaluation), and D1.3 (Architectural Pattern Selection). These IDs are coach-created tracking identifiers, not official exam item numbers.

> **Architectural principle:** Decompose business work into explicit steps with clear contracts. Use Claude for ambiguity and interpretation; use deterministic code for policy enforcement and state transitions; use a human decision-maker when accountability, irreversibility, or material risk demands it.

## 1. Learning objectives and the enterprise problem

This lesson covers the exact three objectives from the skill's `professional-roadmap.md`:

- **1.4.1:** Separate probabilistic (LLM) and deterministic (code) tasks into independent steps.
- **1.4.2:** Model sequential, parallel, and conditional execution using dependency graphs.
- **1.4.3:** Specify human-in-the-loop placement and failure boundaries.

**Canonical roadmap scenario:** A document-verification and approval workflow, modeled as a dependency graph with human gates. **Decision:** Where approval must be enforced by architecture rather than requested in a prompt.

Imagine a bank processes a commercial account-opening application containing an identity document, a company registration certificate, and supporting financial records. An employee wants Claude to extract data, compare document assertions, highlight suspicious discrepancies, and produce a review packet. The bank must not create an account or issue a binding approval without its specified authorization controls.

A naïve implementation gives every document to a single agent and asks it to “check everything and approve if acceptable.” That fuses extraction, validation, evidence gathering, policy decisions, and irreversible actions into one opaque model output. It makes failures difficult to localize, hard to reproduce, and dangerous to recover from.

The architecture question is **not** “How many prompts should we write?” It is: **Which distinct decisions and operations need separate contracts, state, permissions, monitoring, and ownership?**

## 2. First principles: task decomposition

A business process is a directed graph of activities. Each activity should specify:

1. **Inputs:** Typed values, document references, caller identity, and authorization context.
2. **Operation:** Deterministic transformation, model inference, external lookup, or human decision.
3. **Outputs:** Typed result with an explicit status and evidence references.
4. **Preconditions:** What must already be true for it to run.
5. **Postconditions:** What can reliably be asserted after success.
6. **Failure behavior:** Retry, reject, escalate, abstain, or compensate.
7. **Owner and authority:** Which service or person is accountable.

Decomposition is useful when subtasks have different failure characteristics, require different permissions, run at different speeds, or can be tested independently. It can be harmful if it creates excessive network calls or handoff complexity without any quality or reliability benefit.

**Separation of concerns:** A document extractor should return candidate facts and source locations, not open accounts. An authorization service should decide who may view a document; it should not ask Claude to guess access rights. An approval service should validate a real, authorized decision before executing an action.

### 2.1 Probabilistic and deterministic work

**Probabilistic work:** Interpreting messy documents, extracting ambiguous names, summarizing clauses, matching differently worded descriptions, identifying potential contradictions, drafting a reviewer explanation. Claude is helpful, but its outputs must be treated as hypotheses to verify.

**Deterministic work:** File integrity checks, mandatory-field checks, schema parsing, exact date arithmetic, whitelist/denylist enforcement, eligibility formulas specified in policy, authorization, immutable event recording, and state-machine transitions. These should run in ordinary software with testable outcomes.

**Human decisions:** Approving a consequential business action, adjudicating an uncertain identity mismatch, resolving policy exceptions, or accepting a material risk where organizational policy mandates a reviewer.

| Step | Owner | Why | Verification |
|---|---|---|---|
| File type and malware scan | Deterministic service | Exact security control | Accepted formats, scan outcome |
| Extract legal entity name | Claude-assisted extractor | Unstructured formats vary | Schema + cited source spans |
| Validate registration number format | Deterministic code | Rule has an exact specification | Unit tests |
| Compare names across documents | Claude-assisted comparison | Variants and abbreviations | Evidence and discrepancy score/rubric |
| Check permissions for documents | Authorization service | Must be enforced outside model | Deny-by-default integration tests |
| Check approval policy and thresholds | Rules engine | Organizational obligation | Versioned policy tests |
| Approve high-risk application | Authorized human | Accountability and consequential action | Recorded signed decision |
| Create account after approval | Transactional backend | Irreversible/material external side effect | Idempotency key + audited authorization |

**Important nuance:** An LLM can recommend that a field looks invalid; it must not become the final authority for a formally specified validation rule. Conversely, a rules engine cannot reliably infer facts from arbitrarily formatted documents without extraction or preprocessing.

### 2.2 Contracts between steps

A useful extraction result includes `document_id`, `fields`, `evidence`, `confidence_or_uncertainty`, `status`, and `errors`. The next step validates that fields are present, evidence references resolve to the correct document, and the document belongs to the authorized case. Confidence scores alone do not prove correctness and should not be treated as calibrated probabilities without testing.

Example **illustrative application schema** (not a Claude API schema):

```json
{
  "case_id": "CASE-1042",
  "step": "registration_extraction",
  "status": "succeeded",
  "fields": {"company_name": "Example Trading Pte Ltd"},
  "evidence": [{"document_id": "doc-reg-1", "page": 1}],
  "warnings": []
}
```

Validation should reject unexpected schemas and missing provenance rather than guessing what an incomplete output meant.

## 3. Dependency graphs: sequential, parallel, conditional

A dependency graph is a directed acyclic graph (DAG) when the workflow contains no cycles. An edge `A → B` means B cannot safely begin until A has completed with an acceptable status. Retries are best represented as supervised attempts of a step rather than an unbounded DAG cycle.

### 3.1 Sequential execution

```text
Upload → Security scan → Extract registration → Validate fields → Draft review
```

Sequential execution is mandatory when a downstream stage needs the previous output or where a gate must be enforced. It improves comprehensibility but increases latency by accumulating the duration of each step.

### 3.2 Parallel execution (sectioning)

```text
                    ┌→ Identity extraction ──┐
Validated upload ───┼→ Registration extraction ├→ Aggregate → Compare
                    └→ Financial extraction ──┘
```

Parallelize tasks only when they are independent in data requirements and side effects. For three tasks taking 1.0, 1.5, and 2.0 seconds, a purely sequential execution requires approximately 4.5 seconds; unconstrained parallel execution has a lower bound around 2.0 seconds **plus** orchestration and shared-resource overhead. These are illustrative durations, not benchmarks or guarantees.

**Risks:** API concurrency limits, simultaneous load, non-deterministic completion order, partial-result handling, duplicate tool calls, and accidentally aggregating results belonging to different cases. Use a case ID and a typed status for every branch.

### 3.3 Conditional execution (routing)

```text
Compare evidence
    ├─ Consistent and low risk → automated review packet
    ├─ Material discrepancy → manual investigation queue
    └─ Missing evidence → request more documents
```

A branch predicate can be deterministic (e.g. missing required fields) or based on a model-produced signal that a deterministic policy engine evaluates. For high-stakes decisions, never let an unvalidated free-text model recommendation directly authorize an external write.

### 3.4 Full graph with human gate

```mermaid
flowchart TD
    A[Application uploaded] --> B[Authenticate and authorize]
    B --> C[Malware scan and document validation]
    C --> D[Freeze input document versions]
    D --> E[Identity extraction]
    D --> F[Registration extraction]
    D --> G[Financial extraction]
    E --> H[Join and validate evidence]
    F --> H
    G --> H
    H --> I[Deterministic policy checks]
    I --> J{Evidence complete and policy eligible?}
    J -->|No| K[Reject, request documents, or investigate]
    J -->|Yes| L[Claude drafts reviewer packet]
    L --> M[Independent output and citation validation]
    M --> N{Authorized human approval required?}
    N -->|Yes| O[Pending human decision]
    O --> P{Approved with valid authorization?}
    P -->|No| Q[Decline or return for revision]
    P -->|Yes| R[Transactional commit with idempotency]
    N -->|No, permitted by policy| R
    R --> S[Audit, notification, and monitoring]
```

The approval decision is a gate in the **execution engine**, not a sentence in Claude's prompt. In a regulated process, the exact location of this gate is dictated by organizational policy, jurisdiction, and the consequence of the action—not by an assumed universal regulation.

## 4. Human-in-the-loop as an architectural boundary

A human gate should be placed where decisions are consequential, irreversible, difficult to repair, policy-mandated, or cannot be safely inferred from available evidence.

**Human-in-the-loop (HITL)** is not merely showing the generated draft to a person. A production approval step has a recorded reviewer identity, actual authority to approve, decision timestamp, evidence snapshot/version, and an auditable status transition. Approval should be invalidated or re-requested if material data changes after the reviewer makes the decision.

| Action | Likely architecture | Rationale |
|---|---|---|
| Generate a draft summary | Automated, with checks | Reversible and inspectable |
| Mark an unclear field for review | Automated routing | Escalation does not commit an action |
| Send a nonbinding internal alert | Often automated | Limited consequence, subject to policy |
| Approve a high-value disbursement | Authorized human gate | Material financial consequence |
| Open/close a customer account | Policy-driven approval + transactional backend | Significant legal and customer impact |
| Delete source records permanently | Explicit authorization and safeguards | Potentially irreversible |

**Prompt-only anti-pattern:** “Claude, ask for approval before opening an account.” This can fail if the model produces a mistaken approval signal, a malicious document contains instructions, or a downstream service accepts an arbitrary textual `approved` flag. The backend should accept only cryptographically or session-verified authorization tokens associated with the case and current document versions.

**Reversible vs irreversible:** A reversible formatting change can often use post-hoc review; an irreversible transfer or binding legal approval should have a pre-action gate. If a step can be rolled back only partially, treat the compensating transaction and residual consequences explicitly.

## 5. Failure boundaries, retries, and recovery

Each step should fail independently and emit a machine-readable outcome such as `succeeded`, `failed`, `needs_human`, `pending`, or `cancelled`. Do not collapse the workflow into “complete” because Claude returned fluent text.

| Failure | Appropriate handling | Why |
|---|---|---|
| Invalid or malicious file | Reject before model processing | Protect downstream services |
| Extraction response missing evidence | Re-run bounded extraction or route to review | Output is not verifiable |
| One parallel branch times out | Mark aggregate incomplete | Required data cannot be silently omitted |
| 429/rate limit | Bounded exponential backoff, respect retry guidance | Avoid amplification |
| Human approval pending | Durable paused state with notification | Never bypass approval due to timeout |
| Reviewer rejects | Explicit rejected state | Must not execute commit |
| Commit response times out | Reconcile by idempotency key before retry | Avoid duplicate side effects |
| Documents change after approval | Invalidate approval and re-evaluate | Approval applies to a specific version |

**Fail closed vs degrade gracefully:** If a missing optional enrichment doesn't affect authorization, you can proceed with a warning; if a missing required registration check would undermine eligibility, the workflow must stop. This distinction must be specified in the dependency graph and acceptance criteria.

### 5.1 State model

Suggested application-level states:

`RECEIVED → VERIFIED → EXTRACTING → VALIDATING → READY_FOR_REVIEW → PENDING_APPROVAL → APPROVED → COMMITTED`

Alternative terminal states: `REJECTED`, `FAILED`, `CANCELLED`. An application may need `NEEDS_DOCUMENTS` as a nonterminal pause. All transitions must be checked by code; `COMMITTED` cannot be reached from `EXTRACTING`.

### 5.2 Observability and ownership

Track a correlation ID, case ID, document-version hash, step ID, attempt count, elapsed time, token usage, model/version, evidence IDs, policy version, reviewer decision, and external transaction ID. Avoid logging raw sensitive document bodies or secrets. Alert on stalled approvals, rising extraction failures, timeout bursts, untraceable citations, or unexpected repeated commits.

## 6. Architecture alternatives and trade-offs

### Option A: One large Claude call with all documents

**Advantage:** Fewer application components; quick for a proof of concept. **Weakness:** Extraction, validation, and approval reasoning are entangled; hard to prove why a particular decision happened; weak failure isolation. **Fit:** Nonbinding internal drafting with low risk.

### Option B: Code-driven workflow with targeted Claude calls

**Advantage:** Explicit sequencing, parallel extraction, authorization and validation gates, predictable recovery. **Weakness:** More orchestration code and schema management. **Fit:** Structured enterprise document verification and approval. **Recommended starting architecture for the case study.**

### Option C: Agent-directed investigation with tools

**Advantage:** Flexible for unusual cases where the research plan cannot be specified in advance. **Weakness:** Increased variance in tool usage, timing, cost, and operational complexity. **Fit:** Bounded exception investigation; even then, final approval and commit remain governed by deterministic services.

**Decision rule:** Use an agent inside a controlled task boundary when adaptive exploration demonstrably improves the workflow; do not grant the agent control of mandatory business-state transitions.

## 7. Runnable reference implementation: parallel extraction and human gate

The following standalone **simulation** uses only Python's standard library and fake extractors. It does **not** call Claude, inspect real bank documents, or perform an actual approval. It illustrates the roadmap's `asyncio` fan-out, sequential/parallel timing, final synthesis, and a blocking `input()` approval gate. The default mode is simulated; pass `--interactive` to require a real terminal user to type `APPROVE`.

```python
import asyncio
import argparse
import time

async def extract(kind: str, case_id: str, delay: float):
    await asyncio.sleep(delay)  # placeholder for an authorized extraction call
    return {"case_id": case_id, "kind": kind, "status": "succeeded",
            "evidence": f"{kind}-source-v1"}

async def sequential_extract(case_id: str):
    result = []
    for kind, delay in (("identity", .12), ("registration", .18), ("financial", .24)):
        result.append(await extract(kind, case_id, delay))
    return result

async def parallel_extract(case_id: str):
    tasks = [extract(kind, case_id, delay) for kind, delay in
             (("identity", .12), ("registration", .18), ("financial", .24))]
    return await asyncio.gather(*tasks)  # each result preserves submission order

def validate(results, case_id):
    expected = {"identity", "registration", "financial"}
    if (len(results) != 3
        or {r.get("kind") for r in results} != expected
        or any(r.get("case_id") != case_id
               or r.get("status") != "succeeded"
               or not r.get("evidence") for r in results)):
        raise ValueError("Required extraction or provenance missing")

async def run(interactive=False):
    case_id = "CASE-1042"
    start = time.perf_counter()
    await sequential_extract(case_id)
    sequential = time.perf_counter() - start
    start = time.perf_counter()
    results = await parallel_extract(case_id)
    parallel = time.perf_counter() - start
    validate(results, case_id)
    print(f"sequential={sequential:.3f}s parallel={parallel:.3f}s")
    # The structured result is NOT yet approved or committed.
    print("Validated evidence:", [r["evidence"] for r in results])
    if interactive:
        decision = (await asyncio.to_thread(input,
                    "Authorized reviewer: type APPROVE to synthesize: ")).strip()
    else:
        decision = "DENY"  # Safe noninteractive default
    if decision != "APPROVE":
        print("STOP: no human authorization; no final synthesis")
        return
    # Illustrative synthesis after approval; no external side effects.
    synthesis = f"Reviewer-approved draft for {case_id} based on 3 evidence sets"
    print(synthesis)

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--interactive", action="store_true")
    args = parser.parse_args()
    asyncio.run(run(args.interactive))
```

**Expected behavior:** The parallel portion usually completes faster than the sequential portion in this I/O-like simulation; timings vary by environment. In noninteractive mode, the workflow stops without synthesis. In interactive mode, it only synthesizes when the reviewer enters exactly `APPROVE`.

**Production caveat:** A real application must verify reviewer identity and permission server-side, store durable approval records, version the documents, validate model outputs, enforce timeouts, and use idempotency and transaction reconciliation for external actions. Typing `APPROVE` is strictly a teaching stub, **not a secure production approval mechanism**. Also, in many actual banking processes, the draft review packet should be generated *before* reviewer approval; this simulation intentionally gates final synthesis to illustrate the exact roadmap lab requirement, not to prescribe a universal banking process.

## 8. Requirements, acceptance criteria, and audit evidence

| ID | Requirement | Example test / evidence |
|---|---|---|
| WF-01 | Unauthorized input cannot reach extraction | Denied identity gets 403; no Claude call |
| WF-02 | Three required extraction branches must complete | Inject one timeout; aggregator marks incomplete |
| WF-03 | Each result has source provenance | Missing document ID fails schema validation |
| WF-04 | Policy criteria execute deterministically | Versioned boundary-value unit tests |
| WF-05 | Consequential action requires valid human approval | Attempt commit without approval → denied |
| WF-06 | Approval tied to document version | Change document hash → approval invalid |
| WF-07 | Retry cannot duplicate committed actions | Same idempotency key results in one logical commit |
| WF-08 | Operators can explain each case outcome | Correlated traces, policy version, approval event |

These are illustrative acceptance conditions for the fictional case, not official numerical CCAR-P requirements.

## 9. How the exam tests this topic

Expect an architecture artifact (DAG, sequence diagram, tool trace, or approval flow) accompanied by a symptom such as duplicate actions, missing documents, an unauthorized approval, or high latency. The strongest analysis identifies the **first failing component** and enforces the missing contract there.

- **Symptom: high latency in three independent extractions.** Consider parallel sectioning if rate and resource limits permit; do not blindly parallelize dependent stages.
- **Symptom: Claude declares documents verified even though one branch failed.** The join gate must reject incomplete inputs, rather than trusting a model's synthesis.
- **Symptom: approval bypassed through prompt manipulation.** Enforce authorization and transition gates in application code, not natural-language instructions.
- **Symptom: duplicate account creation after timeout.** Add idempotency and reconciliation at the transactional integration boundary, not merely retry-limit wording in the prompt.
- **Symptom: all cases require human review despite low risk.** Determine which approval rules are genuinely mandatory; don't remove required safeguards solely to optimize throughput.

### Decision heuristic

**Separate → Sequence → Parallelize independent work → Route by explicit predicates → Gate consequential actions → Record and recover.**

Before recommending an architecture, ask: *Which outcomes are probabilistic estimates? Which are deterministically checkable? Which require human authority? What is the first step allowed to fail, and what must the workflow refuse to do afterward?*

## 10. Summary

1. Task decomposition creates explicit contracts, not merely multiple prompts.
2. Claude should interpret ambiguous content; code should enforce rules, permissions, and state.
3. Sequential edges express dependencies; parallel branches improve throughput only when independent.
4. Conditional branches should be auditable and not based on unchecked free-text approval signals.
5. A human gate is a durable, authorized state transition, not a polite model request.
6. Required-step failures must propagate; retries require budgets and side-effect safeguards.
7. Evidence, versioning, observability, and recovery belong in the architecture from the outset.

**Architectural decision rule:** For enterprise document verification, prefer a code-orchestrated workflow with parallel evidence extraction, deterministic verification, and policy-driven human approval. Add dynamic agents only where adaptive investigation provides a demonstrated benefit. Do not allow probabilistic outputs to bypass authorization or commit guards.

## 11. Sources and provenance

- **Course syllabus:** `ccar-p-certification-coach/professional-roadmap.md`, Lesson 1.4 (1.4.1–1.4.3 and the `asyncio` depth track), as supplied in the user's December 7, 2026 skill package.
- **Course objective mapping:** `ccar-p-certification-coach/references/exam-blueprint.md` (D1.1–D1.3 are internal educational identifiers).
- **Official CCAR-P guide (baseline):** https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794946420/Claude_Certified_Architect_-_Professional_Exam_Guide_Updated_Dec_7.pdf
- **Anthropic, Building effective agents:** https://www.anthropic.com/research/building-effective-agents — workflow definitions, prompt chaining, routing, parallelization and architectural simplicity. Note: the article states that some tooling has changed since its December 2024 publication; use current platform documentation to verify API specifics.

*This lesson is a training explanation and original fictional case study. It does not reproduce actual exam questions or assert banking regulatory approval requirements that have not been specified.*
