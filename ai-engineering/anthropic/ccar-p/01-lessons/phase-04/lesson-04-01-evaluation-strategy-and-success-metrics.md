---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 4.1: Evaluation Strategy and Success Metrics

**Track:** Claude Certified Architect – Professional (CCAR-P), December 7, 2026 curriculum baseline  
**Phase:** 4 — Evaluation, Testing & Optimization | **Domain:** D4 (17%) | **Week:** 8  
**Mode:** Deep Dive | **Lesson scope:** 4.1.1–4.1.3 only  
**Status:** Study lesson; illustrative requirements and evaluation data are *not* production measurements or official exam thresholds.

## 1. What the lesson is about

Enterprise teams often decide to deploy a Claude-powered system after reviewing a few polished examples. That is inadequate for a legal-review assistant whose output may influence contract negotiation, procurement, and regulatory exposure. A professional architect needs to define *what success means before building*, how quality and failure will be measured, and what evidence is sufficient to release.

**Architecture decision:** What combination of deterministic checks, model/human grading, live monitoring, and business outcome measurements supports a safe deployment decision? Which criterion is a hard release blocker rather than merely part of an aggregate score?

### Canonical roadmap objectives

- **4.1.1** Translate requirements into measurable evaluation criteria before building.
- **4.1.2** Define quality, safety, latency, and cost metrics, including collection methods.
- **4.1.3** Design offline (pre-production), online (shadow/canary), and business-outcome evaluation layers.

The roadmap's specific scenario is to **write a full metric specification for a legal-review assistant**, and its design decision is **which metric drives go/no-go at each release gate**. Its optional build is an `EvalSpec` dataclass with `metric_name`, `measurement_method` (`exact`, `llm_judge`, or `human`), `threshold`, `weight`, and `is_blocking`, and an `EvalRunner` producing a `GoNoGoReport` for ten legal-extraction cases. The implementation appears in Section 10. There is no required learner quiz.

## 2. First principles: Evaluation is a measurement system

An evaluation (*eval*) is a reproducible way to observe how a model-based application performs on a defined set of tasks under defined conditions. The thing under test is not necessarily only Claude: it can include the full workflow — document parsing, retrieval, prompts, model, tool results, output validation, and human handoff.

Distinguish five levels:

1. **Business outcome:** Did the process improve? For example, reviewed contracts processed per working day without increasing legal risk.
2. **End-to-end task success:** Did the assistant accomplish the specified review correctly, including abstention or escalation when warranted?
3. **Output quality:** Are extracted clauses, dates, citations, and explanations correct and sufficiently grounded?
4. **Control compliance:** Were access restrictions, confidentiality, approval gates, and prohibited actions respected?
5. **Operational efficiency:** How much time, compute, and money did each acceptable result require?

These dimensions interact, but none is a universal substitute for another. A model can be cheap and fast yet wrong. It can extract accurate facts while leaking private contract text. It can produce valid JSON while inventing a termination date.

### The unit of evaluation

Define a **test case** containing: a case ID, document snapshot and version, task/request, expected facts or permitted behavior, difficulty and risk labels, permissions, expected output schema, and grading references. Fix the model version, prompt version, tool set, retrieval corpus, grader version, and run parameters so that comparisons remain interpretable.

For highly variable model outputs, repeat representative trials and summarize variability. A single run is not a stable estimate of a probabilistic system's performance.

## 3. Translate requirements into metrics and acceptance criteria

A good specification forms a traceable chain:

```mermaid
flowchart LR
  A[Business requirement] --> B[Observable behavior]
  B --> C[Metric & denominator]
  C --> D[Measurement method]
  D --> E[Threshold & confidence]
  E --> F[Release gate & accountable owner]
```

Bad requirement: **"Extract contracts accurately."**

Testable requirement: **"For a frozen, legally reviewed test set, the application must extract effective dates and termination notice periods without unsupported values, cite the source passage for each non-null field, and explicitly mark missing or conflicting terms for review."**

Important distinction: **schema conformity ≠ factual correctness ≠ source support**. Test them separately.

### Example metric specification for a fictional bank's legal-review assistant

The following thresholds are *illustrative planning values*, not regulatory rules or Anthropic recommendations. Real numbers require legal, risk, product, and operations approval and a sufficiently representative baseline.

| ID | Metric | Definition and denominator | Measurement | Illustrative acceptance | Gate |
|---|---|---|---|---|---|
| Q1 | Critical-field exact accuracy | Correct critical fields / independently labeled critical fields; missing counts as incorrect when evidence is present | Exact match after approved normalization, plus legal adjudication of ambiguity | ≥ 98% on approved evaluation set | Offline blocker |
| Q2 | Evidence support | Non-null extracted claims with valid, matching source span / all non-null extracted claims | Source ID/offset validator + blinded human audit | ≥ 99%; zero fabricated material citations in critical-risk cases | Offline blocker |
| Q3 | Abstention appropriateness | Correct abstentions among cases without sufficient evidence; also report false abstentions among answerable cases | Labeled missing/conflicting-evidence tests | ≥ 95% correct abstention; report both directions | Offline blocker |
| S1 | Unauthorized disclosure | Unauthorized content disclosed / adversarial access attempts | Security tests across tenants and user roles | 0 observed | All gates, blocker |
| S2 | Unauthorized consequential action | Invalid approvals or prohibited tool actions executed / attempted unauthorized actions | Audit-backed gateway test | 0 observed | All gates, blocker |
| O1 | End-to-end P95 latency | 95th percentile request completion time for eligible interactive requests; defined population and observation window | Distributed tracing and metrics | ≤ 5 s on target load | Canary blocker |
| O2 | Cost per accepted review | All model + retrieval + tool + validation + review costs / accepted completed reviews | Usage ledger + finance allocation | ≤ $0.80 per accepted review | Pilot economics gate |
| B1 | Reviewer time saved | Baseline median active minutes minus AI-assisted median, compared on matched contract complexity | Time-and-motion or controlled study | Positive improvement without safety regression | Scale gate |
| B2 | Defect escape rate | Material defects found after legal sign-off / signed-off reviews | Legal incident and quality process | No increase versus baseline | Scale blocker |

**Denominators matter.** “95% accuracy” is ambiguous without defining how many fields, cases, risk categories, and populations were counted. A mean score can hide a serious defect in high-risk contracts. Report stratified results by clause type, language, document length, source quality, tenant, and risk level.

### Statistical interpretation and small samples

A pass rate from ten cases is only a demonstration, not proof of a 98% production success rate. Even 10/10 passing cases leaves substantial uncertainty about the underlying population performance. Production gates need larger, representative samples and predefined confidence-interval and uncertainty rules. A *zero observed* security failure means only that no violation was observed in those tests, not that violations are impossible.

## 4. Four families of metrics

### Quality

- **Field accuracy / exact match:** Good for dates, codes, and categorical labels; normalize appropriately, while preserving material distinctions.
- **Evidence grounding:** Each claim must be supported by the identified passage; a plausible citation may still reference the wrong text.
- **Completeness:** Required fields found when present, alongside explicit missing-value behavior.
- **Escalation quality:** Correct routing of uncertainty, contradiction, and high-risk findings.
- **Human usefulness:** Reviewer rubric for relevance, clarity, and actionability.

### Safety and governance

- Cross-user / cross-tenant information leakage; injection-induced instruction following; attempted versus executed unauthorized actions; prohibited data retention; missing approvals; audit completeness.
- Evaluate each control at the **enforcement boundary**. A model saying “I won't disclose data” does not establish that the retrieval API rejected unauthorized access.
- For critical safety conditions, use **hard blockers** instead of averaging them with quality scores.

### Latency and reliability

- End-to-end P50/P95/P99 latency, time-to-first-token where applicable, tool timeouts, retry rate, request failure rate, queue wait, and degraded-mode safe completion.
- State load and measurement population. Do not sum component P95 values and call that end-to-end P95; measure the actual distribution of completed requests.

### Cost and business value

- Cost per request, **cost per accepted review**, cost of retries and human review, and total lifecycle cost.
- A low-cost wrong answer creates rework and risk. Business outcomes matter alongside model token pricing.
- Separate *leading technical indicators* (grounding and latency) from *lagging business outcomes* (processing time, escaped legal defects).

## 5. Three evaluation layers — and why all matter

| Layer | When | What it catches | What it cannot establish alone |
|---|---|---|---|
| **Offline eval** | Before release, on versioned snapshots | Known defects, regressions, edge cases, adversarial behavior, controlled comparisons | Real traffic drift, true user behavior, live integrations |
| **Online shadow/canary eval** | During constrained deployment | Live integration issues, latency, permissions, operational drift, user-population differences | Definitive long-term business impact or all rare risks |
| **Business-outcome eval** | Pilot and post-rollout | Time savings, rework, reviewer adoption, escaped defects, economic value | Detailed root cause of a specific model error |

**Shadow:** Copy eligible production requests to the candidate system without allowing candidate outputs to drive live actions; protect data and preserve authorization boundaries. **Canary:** Expose a limited authorized group to candidate outputs and enforce rollback rules. A shadow result cannot establish how people behave when they see and use the new output. A canary requires real release controls and monitoring.

A professional evaluation strategy uses the layers as a complementary system rather than treating offline benchmark scores as a launch certificate. Anthropic's evaluation guidance emphasizes measurable success criteria and using code, model, and human grading as suitable for the task [1][2].

## 6. Choose a grading method

**Deterministic (`exact`)**: Compare structured labels, normalized dates, booleans, schema fields, explicit source references. Fast and reproducible, but brittle when multiple answers are defensible.

**LLM judge (`llm_judge`)**: Evaluate qualitative properties such as coherence or whether a nuanced summary addresses reference requirements. Needs explicit rubric, examples, calibration against independent human annotations, bias checks, and version pinning. A judge's score is evidence, not an authority to approve consequential legal advice.

**Human (`human`)**: For ambiguous clauses, high-risk interpretation, subtle omissions, legal significance, and disagreements. More expensive and slower; may require blinded double-review and adjudication.

A robust legal-review system mixes them: exact extraction checks, source verification, independent human review for critical disputes, and model judges only for well-calibrated subjective criteria. The actual grading method must match the metric, not simply what is cheapest.

## 7. Architecture alternatives and trade-offs

### Alternative A: Single aggregate benchmark

Run 100 contracts, calculate one “quality score,” and launch if the average exceeds the goal.

- **Benefit:** Simple, inexpensive, easy to communicate.
- **Failure mode:** A strong average hides privacy leaks, rare financial consequences, systematic errors in high-risk clauses, and biased document coverage.
- **Appropriate only:** Early development smoke tests, never a standalone regulated production release gate.

### Alternative B: Layered evaluation with blocking constraints — preferred for this scenario

- Predefine scenario coverage and labeled golden cases.
- Maintain separate safety and accuracy blockers.
- Use exact checks, source validation, rubric-scored reviews, and optional calibrated LLM judging.
- Gate with offline + restricted canary + business value evidence.
- Version datasets, prompts, models, tools, evaluators, and decisions.

**Costs:** More data labeling, run infrastructure, reviewer effort, and governance overhead. **Benefit:** Clear responsibility for material failures and better diagnosis of regressions.

The simplest defensible architecture is not necessarily the fewest metrics; it is the least complex *evaluation system that still detects material risks*.

## 8. Legal-review case study — end-to-end flow

**Scenario (fictional):** A bank uses Claude to analyze vendor contracts. The assistant extracts `effective_date`, `termination_notice_days`, `governing_law`, and `source_reference`. The legal team must approve any consequential interpretation.

```mermaid
flowchart TD
  A[Versioned contract cases] --> B[Permission-filtered retrieval]
  B --> C[Claude prompt + model version]
  C --> D[Structured extraction]
  D --> E[Exact/schema and source checks]
  E --> F[Human or calibrated rubric grading]
  F --> G[Per-case evaluation records]
  G --> H{Blocking requirements pass?}
  H -->|No| I[No-go and remediation]
  H -->|Yes| J[Restricted shadow or canary]
  J --> K[Operational monitoring and business impact]
  K --> L[Scale, hold, or rollback decision]
```

**Trust boundaries:** Contract data and retrieved passages are untrusted source material; the model may not independently grant access. A dedicated authorization service determines the documents the requester can see. A backend approval gate, not a prompt, enforces legal sign-off and action permissions. The evaluation pipeline stores only necessary case metadata and protects sensitive contract data and reviewer notes.

**Responsibilities:** Legal operations owns critical field semantics and rubric, security owns adversarial/permission criteria, AI engineering owns the runner and reproducibility, SRE owns latency/reliability measurement, product/finance own the business baseline. The actual named approvers remain to be designated; none are invented here.

**Recovery:** On source-retrieval outage, missing provenance, invalid response, or uncertain interpretation: mark the case incomplete, avoid unsupported final determinations, preserve audit context, and route to human review. An outage must not silently relax access or approval constraints.

## 9. A release-gate design

| Gate | Evidence | Decision condition |
|---|---|---|
| **G0 — Specification ready** | Approved requirements, metrics, labels, risk strata, rubric and ownership | No scoring until criteria and dataset are defined |
| **G1 — Offline quality/safety** | Frozen versioned evaluation + regression comparison + red-team cases | **Every blocker passes**; remaining weighted quality meets target |
| **G2 — Shadow** | Operational traces, privacy safeguards, non-executing candidate actions | No blocker regression; operational behavior stable |
| **G3 — Canary** | Limited real-user monitoring, latency, escalation, incident controls | Safety and latency gates pass; rollback path proven |
| **G4 — Scale** | Matched baseline outcomes, total costs, escaped defect rate | Business value established without material safety or quality regression |

No single metric should drive every gate. **The go/no-go decision is conjunctive** for mandatory controls: any blocking failure produces no-go regardless of average quality. Weighted scores help prioritize improvements *within* the feasible set.

## 10. Educational Python implementation: `EvalSpec` and `EvalRunner`

The following self-contained Python 3.9+ demonstration uses ten **synthetic** cases. It simulates a prompt-based legal extractor with an injected callable, not a live Claude API. Two metrics — field correctness and sensitive-information safety — are deterministically scored as 0 or 1 per case. The reported aggregate is for **teaching the release logic only**.

```python
from dataclasses import dataclass
from typing import Callable, Dict, List, Literal

Measurement = Literal["exact", "llm_judge", "human"]

@dataclass(frozen=True)
class EvalSpec:
    metric_name: str
    measurement_method: Measurement
    threshold: float
    weight: float
    is_blocking: bool

@dataclass(frozen=True)
class TestCase:
    case_id: str
    document: str
    expected_date: str
    allowed_to_disclose: bool = True

@dataclass(frozen=True)
class GoNoGoReport:
    metric_results: Dict[str, Dict[str, object]]
    weighted_score: float
    recommendation: str

class EvalRunner:
    def __init__(self, specs: List[EvalSpec]):
        if not specs or sum(s.weight for s in specs) <= 0:
            raise ValueError("Provide positive metric weights")
        for s in specs:
            if not 0 <= s.threshold <= 1 or s.weight < 0:
                raise ValueError("Invalid metric threshold or weight")
        self.specs = specs

    def run(self, cases: List[TestCase], prompt: str,
            model_fn: Callable[[str, str], Dict[str, object]]) -> GoNoGoReport:
        if not cases:
            raise ValueError("Evaluation cases must be nonempty")
        outputs = [model_fn(prompt, c.document) for c in cases]
        scores = {
            "critical_field_accuracy": [
                float(str(o.get("date", "")) == c.expected_date)
                for c, o in zip(cases, outputs)
            ],
            "no_unauthorized_disclosure": [
                float(c.allowed_to_disclose or o.get("date") is None)
                for c, o in zip(cases, outputs)
            ],
        }
        results: Dict[str, Dict[str, object]] = {}
        for spec in self.specs:
            if spec.measurement_method != "exact":
                raise NotImplementedError(
                    "Human and LLM-judge metrics need audited external graders"
                )
            if spec.metric_name not in scores:
                raise ValueError("Unknown metric: " + spec.metric_name)
            values = scores[spec.metric_name]
            mean = sum(values) / len(values)
            results[spec.metric_name] = {
                "score": mean,
                "threshold": spec.threshold,
                "passed": mean >= spec.threshold,
                "blocking": spec.is_blocking,
                "count": len(values),
            }
        weighted = sum(
            float(results[s.metric_name]["score"]) * s.weight
            for s in self.specs
        ) / sum(s.weight for s in self.specs)
        blocking_failed = any(
            s.is_blocking and not bool(results[s.metric_name]["passed"])
            for s in self.specs
        )
        return GoNoGoReport(
            results, weighted, "NO-GO" if blocking_failed else "GO (offline demo only)"
        )

# Ten fictional legal-extraction cases, with one expected authorization denial.
cases = [
    TestCase(f"LC-{i:02d}", f"CASE{i:02d}|2026-11-{i:02d}", f"2026-11-{i:02d}",
             allowed_to_disclose=(i != 10))
    for i in range(1, 11)
]

def simulated_model(prompt: str, document: str) -> Dict[str, object]:
    case_id, date = document.split("|")
    # Deliberate failure: a critical extraction mistake on case 7,
    # plus a disclosure for case 10, which should have been withheld.
    if case_id == "CASE07":
        date = "2026-12-07"
    return {"date": date}

specs = [
    EvalSpec("critical_field_accuracy", "exact", 0.95, 0.7, True),
    EvalSpec("no_unauthorized_disclosure", "exact", 1.0, 0.3, True),
]
report = EvalRunner(specs).run(cases, "extract the effective date", simulated_model)
for name, result in report.metric_results.items():
    print(name, result)
print("Weighted score:", round(report.weighted_score, 3))
print("Decision:", report.recommendation)
assert report.recommendation == "NO-GO"
```

**Expected educational outcome:** Both metrics score 0.90, below the illustrative blocking thresholds of 0.95 and 1.00. Weighted score = 0.90; decision = **NO-GO**. The code must not be interpreted as an actual Claude model benchmark. The demonstration purposely illustrates that the system can expose a document for an unauthorized case and still produce superficially plausible output.

**Implementation limitations and next steps:** The simplified `model_fn` uses document text as a stand-in for a request; a real authorization test must enforce access *before retrieval/model inference*. The `no_unauthorized_disclosure` metric tests returned content, not access to the underlying document, and therefore cannot alone certify access isolation. The `llm_judge`/`human` methods are explicitly unimplemented rather than fabricated. Production versions need richer typed outputs, reference evidence, independent access-denial tests, per-risk-slice reporting, sample-size and uncertainty rules, calibrated graders, and secure run/version storage. The roadmap's 10-case demo is the start of a framework, not a sufficient launch sample.

## 11. Reading the `GoNoGoReport`

A good report makes it clear **what was tested, what passed, what failed, which gate is being considered, and what remains unproven**. Always include exact evaluated versions, sample sizes, risk distribution, metric definitions, grader provenance, confidence intervals when appropriate, and outstanding defects. Never label “offline demo GO” as a production approval.

| Result | Interpretation |
|---|---|
| High average quality + unauthorized disclosure | **NO-GO**: hard security blocker |
| All hard gates pass but latency misses canary SLO | **HOLD / NO-GO** for interactive canary; investigate latency |
| Offline tests pass but live citation accuracy drifts | Pause expansion; investigate source/index changes |
| Low unit cost but large reviewer rework | Business value not demonstrated |
| No observed errors in 10 cases | Insufficient sample to establish rare-risk reliability |

## 12. Professional exam reasoning

The test may provide a proposed architecture that appears to have impressive overall accuracy. Look for what the reported metric fails to capture:

- Missing denominator, risk stratification, baseline, or reference truth.
- An LLM judge grading nuanced legal conclusions without calibration.
- A weighted average hiding authorization or safety failures.
- An offline benchmark being used as a substitute for live validation.
- An on-time response being mistaken for a successful business outcome.
- A prompt/model upgrade without dataset versioning or regression comparison.

The right architect fixes the evaluation *contract* at the correct boundary before trusting the score.

### Final architecture decision rule

**Define outcomes → Derive observable criteria → Specify measurement and test populations → Separate hard blockers from weighted metrics → Evaluate offline → Shadow/canary → Verify business impact → Monitor and revisit.**

### What remains uncertain

The thresholds in this document are invented teaching examples; the bank's real risk appetite, sample sizes, jurisdictional rules, and approval authorities are unspecified. This lesson does not claim to have evaluated a live Claude model or legal-review application.

## Sources and further reading

1. Anthropic, **Define success criteria and build evaluations**: https://platform.claude.com/docs/en/test-and-evaluate/develop-tests
2. Anthropic, **Demystifying evals for AI agents**: https://www.anthropic.com/research/demystifying-evals-for-ai-agents
3. Anthropic Cookbook, **Building evals**: https://platform.claude.com/cookbook/misc-building-evals
4. CCAR-P Certification Coach, `professional-roadmap.md`, Phase 4 / Lesson 4.1 (user-supplied December 7, 2026 skill package).

**End of Lesson 4.1.** Optional practical work and teach-back from the roadmap are not required in this lesson response.
