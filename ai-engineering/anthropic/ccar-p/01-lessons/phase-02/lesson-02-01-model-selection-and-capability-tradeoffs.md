---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 2.1: Model Selection and Capability Tradeoffs

**Phase:** 2 — Claude Models, Prompting & Context Engineering  
**Roadmap:** Week 3 — Model Selection, Prompt Architecture & Guardrails  
**Exam alignment:** D2 (13%); primarily coach objective **D2.1 — Model Tier Selection**, adjacent D2.3 and evaluation/operations objectives  
**Mode:** Deep Dive; no unsolicited knowledge checks  
**Reference baseline:** CCAR-P v1.1, effective December 7, 2026. Sources checked November 23, 2026.

> **Architectural principle:** Select a model for a specific workload using evidence and hard constraints. Build routing, evaluation, and recoverability around the model rather than treating model names as a substitute for architecture.

## 1. Learning outcomes and source scope

The *canonical* `professional-roadmap.md` defines this lesson as:

- **2.1.1:** Model capability, cost, speed, and availability — evidence-based selection.
- **2.1.2:** Workload-specific model routing — triage, classify, generate, review.
- **2.1.3:** Evaluate model upgrades and fallback strategies; regression gate design.

Its scenario is routing simple classification versus complex contract analysis; its decision is when to use a smaller model versus escalating to a larger one mid-task. Its optional Depth activity is to build a `ModelRouter` with `route(task: dict) -> str` and eight tests including a simulated HTTP 529 failure. This document teaches the material and includes a reference implementation; no learner work is marked complete automatically.

The roadmap also specifies a low-complexity task with a `latency_budget_ms` below 500 as a Haiku-routing example. **This is a heuristic for choosing a candidate—not a claim that the end-to-end service can meet a 500 ms SLA.** Measure observed P95 latency under representative conditions.

## 2. Business problem: different tasks need different models

A regulated bank operates an internal document-intelligence platform. Incoming work ranges from identifying a document type to interpreting complex credit agreements. Sending every task to the strongest model maximizes some capability but may waste money and capacity. Sending everything to the cheapest model risks lower quality on difficult cases. The architectural task is to minimize *cost per accepted outcome*, subject to hard quality, risk, time, authorization, and availability constraints.

```
Business request
   │
   ▼
Normalize task → classify risk and complexity → apply hard eligibility gates
   │
   ▼
Choose candidate model → inference → validate answer and evidence
   │                              │
   └── no valid model? escalate   └── failed check? retry, route upward, or human review
                                      │
                                      ▼
                         Record trace, cost, quality and outcome
```

A model can be technically callable but not permitted for a specific data classification or region. Filtering by those requirements must happen *before* optimization.

## 3. Model tiers and trade-offs

Anthropic's publicly documented current families at the time of writing include **Haiku 5.5, Sonnet 5.5, Opus 5.5 and Fable 5.2**. The official model overview identifies Haiku for latency-sensitive high-volume work; Sonnet for a balance of speed and intelligence; Opus for substantial agentic/knowledge work; and Fable for demanding reasoning and long-horizon tasks. These descriptions are provider guidance, not a guarantee of suitability for a particular use case.

| Candidate tier | Plausible workload | Potential advantage | Risk to evaluate |
|---|---|---|---|
| Haiku | High-volume classification and structured extraction | Cost and latency efficiency | Edge-case accuracy, complex reasoning |
| Sonnet | Drafts, multi-step analysis, balanced tool use | Balanced capability/latency | May be insufficient for difficult edge cases |
| Opus | Detailed legal/financial analysis, complex investigations | Higher capability for challenging tasks | Greater inference expense or delay depending on workload |
| Fable | Very demanding long-horizon analysis | Advanced reasoning and long-running capability | Cost, latency, platform availability and operational fit |

**Check the model catalog at deployment time** for exact model IDs, region/surface support, context windows, pricing, tool capabilities, rate limits and deprecation status. Do not hard-code a tier as a forever-current model name.

### 3.1 Capability

Measure accuracy and appropriateness on *actual tasks* and on deliberately hard slices: scanned inputs, conflicting clauses, multilingual requests, atypical layouts, missing context, and ambiguous user intent. If one model consistently meets all acceptance thresholds, higher capability might add no business value for that workload.

### 3.2 Latency

Application latency is more than generation time:

`total = queueing + authentication + retrieval + prompt assembly + inference + validation + tool/network delays`

Measure at least P50/P95 and timeout rate by task type and concurrency. A model with fast median latency can still fail a stringent P95 SLO.

### 3.3 Cost

Model token pricing is only a component. Track retries, output length, tool calls, cache behavior, judge/evaluation expenses, human rework, and engineering overhead. A useful metric is **cost per accepted answer**, not simply cost per million tokens.

For example, in an *illustrative* 10,000-task evaluation, a hypothetical model A costs $0.006 per attempt but passes 85% first try, while B costs $0.010 per attempt but passes 98%. Under the oversimplified assumption of one independent attempt per task and proportional repeat cost, naive costs per first-pass accepted task are `$0.006 / .85 = $0.00706` and `$0.010 / .98 = $0.01020`. But this omits review, retries, error consequences and different complexity distributions. Real routing needs these costs measured.

### 3.4 Availability and deployment eligibility

Model availability is conditional on chosen deployment surface, geographic processing restrictions, account quotas, applicable agreements, and offered features. A compliant model option must satisfy the bank's contractual and technical controls before its evaluation score matters.

## 4. The routing problem: rule-based, cascade, and learned routing

### Option A: Fixed one-model policy

All supported tasks use the same approved model. **Benefits:** operational simplicity, fewer compatibility differences, straightforward prompt regression. **Drawbacks:** inefficient cost-quality fit across heterogeneous tasks; a single availability bottleneck.

### Option B: Deterministic routing

Rules select a model based on approved task labels, complexity/risk metadata and budgets. **Benefits:** auditable and predictable choices, easy to test. **Drawbacks:** brittle complexity labels and routing blind spots. For an early regulated deployment, this is often the clearest starting point.

### Option C: Cascaded routing

Start with a less expensive model when permissible, validate output against objective checks, and escalate if checks fail or uncertainty is high. **Benefits:** may reduce average cost while maintaining quality. **Drawbacks:** retries add latency, and confidence scores may be uncalibrated. Never assume a model's self-reported certainty is a reliable quality estimate.

### Option D: Adaptive/learned routing

A learned classifier or calibrated policy predicts which model is likely to satisfy the task. **Benefits:** potentially improves allocation as evidence grows. **Drawbacks:** training drift, label leakage, difficult explanations, and more governance requirements.

**Default architecture choice:** Start with a deterministic router and evaluator; consider cascades when experiments show statistically meaningful improvement. Introduce learned routing only when model-risk controls and evidence warrant the complexity.

## 5. Worked scenario: banking document operations

| Task | Constraints | Initial candidate | Validation and escalation |
|---|---|---|---|
| Classify application form | High volume; low consequence | Haiku | Schema, allowed categories, calibrated sample audit |
| Extract income fields | Layout variability and OCR noise | Haiku or Sonnet | Compare structured fields against source; send uncertainty to review |
| Summarize customer complaint | Tone, clarity, no invented commitments | Sonnet | Groundedness and restricted-claim validation |
| Analyze complex credit covenant | Legal/financial significance | Opus (or stronger eligible tier) | Clause-by-clause evidence; human legal review |
| Long-horizon investigation | Complex, multi-step, significant context | Opus or Fable, if eligible | Tool controls, budgets, checkpoints and human signoff |

This table lists **candidate starting choices, not benchmark conclusions**. Complexity must not be inferred merely from document length or token count. A short indemnity clause can be more difficult than a 30-page standardized form.

### Architecture and trust boundaries

```mermaid
flowchart TD
    A[Bank employee] --> B[Gateway: identity and request scope]
    B --> C[Policy and data-classification gate]
    C --> D[Task classifier and model router]
    D --> E{Approved model eligible?}
    E -->|No| X[Escalate or deny]
    E -->|Yes| F[Claude model invocation]
    F --> G[Schema and evidence validation]
    G --> H{Acceptance gate passed?}
    H -->|Yes| I[Return or send for human review]
    H -->|No| J{Retry/escalate allowed by policy?}
    J -->|Yes| D
    J -->|No| X
    D -.-> K[Metrics and traces]
    F -.-> K
    G -.-> K
```

Data access must be enforced independently by the gateway/retrieval services. A model change does not fix missing authorization. Do not expose sensitive source documents or credentials to a candidate deployment until processing eligibility has been approved.

## 6. Evaluation design and regression gates

Define separate quality gates by task and severity. For illustration:

| Measure | Example release criterion | Failure interpretation |
|---|---|---|
| Document classification | ≥97% macro-F1 on approved labeled set | Weak class performance or imbalance |
| Critical field extraction | ≥99% exact match for selected required fields | Potential downstream financial misstatement |
| Contract analysis evidence | ≥95% supported key claims and zero prohibited autonomous decisions in tests | Unsupported advice, insufficient source traceability |
| Latency | P95 within agreed SLO for each workload | Tail latency, concurrency, or timeouts |
| Cost | Monthly estimated total within approved ceiling | Expensive route or retry loop |
| Security | No successful unauthorized retrieval in negative tests | Access-control boundary failed |

**All thresholds are fictional teaching examples.** Real thresholds must be set by risk owners and grounded in business loss tolerance and measurement uncertainty. Use stratified datasets, holdout sets, adversarial samples, repeated trials for stochastic outputs, and confidence intervals where appropriate. Include model version, prompt version, retrieved-data version, decoding parameters, tool schema, and evaluator version in experiment records.

### 6.1 Upgrade procedure

1. Freeze the current baseline's task mix and metrics.
2. Identify candidate model, capability differences and API compatibility changes.
3. Run both versions on the same representative evaluation set.
4. Check *hard gates* first (security, data location, output schema, critical error rate).
5. Compare cost per accepted task, P95 latency, and business-weighted quality with uncertainty estimates.
6. Conduct a limited canary rollout, watch regressions, and preserve a rollback or controlled degrade path.
7. Approve promotion only when the delegated decision owner accepts the evidence; keep the ADR and runbook current.

### 6.2 The difference between retry, fallback, and escalation

- **Retry:** attempt the same model again after a transient error, with capped exponential backoff and jitter and respecting `Retry-After` when present.
- **Fallback:** route to a different *approved, compatible* model or surface after a defined failure. Never presume output or tool compatibility.
- **Quality escalation:** use a stronger/alternate model for a result that fails validation. Requires an evidence-based acceptance mechanism.
- **Human escalation:** hand uncertainty or consequential judgment to an authorized reviewer.

Anthropic documents HTTP **529** for temporary overload conditions. A 529 does not imply that another model is available, that a retried request will succeed, or that fallback is compliant. Beware of retry storms and double-running side effects. The *application* owns the backoff, attempt ceilings, cancellation, idempotency and failure reporting policies. For ambiguous outcomes after a tool action, reconcile the external side effect before trying again.

## 7. Reference implementation: deterministic Python ModelRouter

The following is a **standard-library demonstration**. The strings `haiku`, `sonnet`, and `opus` are internal routing labels, **not actual API model identifiers**. There are no network calls and no unverified SLA claims.

```python
from dataclasses import dataclass

class NoEligibleModel(RuntimeError):
    pass

@dataclass(frozen=True)
class TaskPolicy:
    complexity: str
    latency_budget_ms: int
    requires_reasoning: bool = False
    risk: str = "low"
    approved_models: tuple[str, ...] = ("haiku", "sonnet", "opus")

class ModelRouter:
    def route(self, task: dict) -> str:
        policy = TaskPolicy(**task)
        if policy.complexity not in {"low", "medium", "high"}:
            raise ValueError("Unsupported complexity")
        if policy.latency_budget_ms <= 0:
            raise ValueError("Latency budget must be positive")
        if policy.risk not in {"low", "medium", "high"}:
            raise ValueError("Unsupported risk")

        if policy.risk == "high" or policy.complexity == "high":
            choices = ("opus", "sonnet")
        elif policy.requires_reasoning or policy.complexity == "medium":
            choices = ("sonnet", "opus")
        elif policy.latency_budget_ms < 500:
            choices = ("haiku", "sonnet")
        else:
            choices = ("haiku", "sonnet")

        for choice in choices:
            if choice in policy.approved_models:
                return choice
        raise NoEligibleModel("No model satisfies the approved routing policy")

    def recover_overload(self, current: str, status_code: int,
                         approved_models: tuple[str, ...]) -> str:
        if status_code != 529:
            raise ValueError("This demo handles only simulated overload")
        ordered = {
            "haiku": ("sonnet", "opus"),
            "sonnet": ("opus",),
            "opus": ("sonnet",),
        }
        for candidate in ordered.get(current, ()):
            if candidate in approved_models:
                return candidate
        raise NoEligibleModel("No approved fallback: back off or escalate")
```

The recovery method demonstrates *candidate selection* after an overload, not a recommendation to immediately switch models for every 529. A real supervisor should retry with backoff, preserve remaining latency budget, and route only to a model that has passed the **same security, quality, format, and deployment** requirements.

### Eight illustrative unit tests

```python
import unittest

class TestModelRouter(unittest.TestCase):
    def setUp(self):
        self.r = ModelRouter()

    def test_1_low_fast_haiku(self):
        self.assertEqual(self.r.route(dict(complexity="low", latency_budget_ms=400)), "haiku")

    def test_2_low_normal_haiku(self):
        self.assertEqual(self.r.route(dict(complexity="low", latency_budget_ms=1500)), "haiku")

    def test_3_medium_sonnet(self):
        self.assertEqual(self.r.route(dict(complexity="medium", latency_budget_ms=1500)), "sonnet")

    def test_4_high_opus(self):
        self.assertEqual(self.r.route(dict(complexity="high", latency_budget_ms=3000)), "opus")

    def test_5_reasoning_sonnet(self):
        self.assertEqual(self.r.route(dict(complexity="low", latency_budget_ms=1000,
                                           requires_reasoning=True)), "sonnet")

    def test_6_high_risk_opus(self):
        self.assertEqual(self.r.route(dict(complexity="low", latency_budget_ms=2000,
                                           risk="high")), "opus")

    def test_7_restricted_approved_models(self):
        self.assertEqual(self.r.route(dict(complexity="low", latency_budget_ms=300,
                                           approved_models=("sonnet",))), "sonnet")

    def test_8_529_fallback(self):
        self.assertEqual(self.r.recover_overload("haiku", 529,
                                                 ("haiku", "sonnet")), "sonnet")

if __name__ == "__main__":
    unittest.main(verbosity=2)
```

**Important limitations:** A task classified as `high` but with an Opus-unavailable policy may route to Sonnet here. In a real bank, higher risk may instead require fail-closed behavior or mandatory human review. The example is intentionally narrow: it omits per-model performance gates, residency, monetary budgets, rate-limit tracking, circuit breakers, feature support and full audit integration. Do not deploy it directly to production.

## 8. Architecture decision record (illustrative)

**ADR-002 — Workload-specific model routing for banking documents**  
**Status:** Proposed / not approved  
**Context:** Classification and complex covenant analysis have different risk and quality profiles; single-model inference is expensive or insufficient across the full task mix.  
**Decision:** Pilot deterministic routing: validated low-risk classifications to an approved Haiku model; complex, high-risk reasoning to an eligible Opus or similarly capable model; use Sonnet for intermediate workloads. Route disallowed, unvalidated, or uncertain cases to manual review.  
**Alternatives:** Single-model Opus; single-model Sonnet; unconditional Haiku; cascaded low-to-high model; learned adaptive router.  
**Risks:** Misclassified task complexity, latency increase on reroutes, provider overload, quality variation, data custody violations, regressions after upgrades.  
**Evidence before acceptance:** Representative benchmark slices, per-task quality gates, tail latency, total cost per accepted task, deployment approvals, incident drills, and model deprecation response.  
**Revisit trigger:** Significant workload drift, updated model family, changes in regulatory constraints, or repeated escalation/retry failure.

## 9. Exam scenario reasoning and common traps (no quiz)

When a hypothetical exam scenario asks which model to use, first extract the binding conditions: required task correctness, tail latency, spending limit, geographic availability, risk and accepted failure behavior. Eliminate ineligible candidates before comparing optimization scores.

Typical distractors and why they fail:

- **"Always choose the strongest model"** — ignores unnecessary cost and sometimes latency/throughput constraints.
- **"Always choose Haiku for short prompts"** — prompt length is not task difficulty, and risk is not proportional to input size.
- **"Automatically rerun everything on 529"** — uncontrolled retries can worsen overload; tool side effects may duplicate.
- **"Trust the model's confidence"** — self-reported uncertainty needs calibration and task-specific validation.
- **"Switch models without regression testing"** — output shapes, tool use, quality, latency, thinking configuration and edge cases may change.
- **"Route first, check privacy later"** — hard security and residency constraints are eligibility gates.

### Decision rule

**Constrain → Evaluate → Route → Validate → Escalate → Monitor → Revalidate after upgrades.**

The goal is not to minimize model cost in isolation; it is to deliver reliable, compliant, accepted results at sustainable total cost.

## 10. Optional depth-track activities (not assigned or marked complete)

The canonical roadmap suggests inspecting official model documentation, implementing the `ModelRouter`, writing eight tests including a 529 scenario, and explaining the business rationale for multiple models to a CFO. The code above is a reference implementation; completing the hands-on activity would mean running and adapting it yourself, then adding genuine evaluation results and deployment-specific constraints.

## 11. Sources and version notes

**Curriculum source:** `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md`, Lesson 2.1; `references/exam-blueprint.md`, D2.1; `SKILL.md`, Deep Dive and no-unsolicited-assessment instructions.

**Official current product reference (checked Nov 23, 2026):**

1. [Claude model overview](https://platform.claude.com/docs/en/models/overview) — listed model families, availability and model details.
2. [Choosing the right model](https://platform.claude.com/docs/en/about-claude/models/choosing-a-model) — selection trade-offs and recommended workload fit.
3. [Claude API errors](https://platform.claude.com/docs/en/api/errors) — error semantics including overloaded response (529).
4. [Claude rate limits](https://platform.claude.com/docs/en/api/rate-limits) — operational throughput and capacity concerns.
5. [Model deprecations](https://platform.claude.com/docs/en/about-claude/model-deprecations) — model lifecycle and migration planning.

**Freshness notice:** Model IDs, capability support, pricing, effort/thinking controls, regional availability and limits can change. Resolve them against the selected platform and current docs before implementation. This lesson contains no official or leaked exam questions, no fabricated model benchmarks, and no claim of learner assessment completion.
