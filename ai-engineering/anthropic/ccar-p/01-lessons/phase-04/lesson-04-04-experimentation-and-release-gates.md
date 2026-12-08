---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 4.4: Experimentation and Release Gates

**Curriculum:** Phase 4, Week 9 · Domain 4 — Evaluation, Testing, and Optimization (17%)  
**Mode:** Deep Dive · One standalone lesson  
**Blueprint mapping:** D4.4 — Experimental Design for Configuration Comparison (primary); D4.1 — Evaluation Coverage Gaps; D4.2 — Deriving Evaluations from Business Processes; D4.3 — LLM-as-Judge Design and Bias; D4.7 — Model Version Migration (supporting).  
**Baseline:** CCAR-P exam guide v1.1, effective December 7, 2026. The objective IDs are coach-generated tracking identifiers, not official exam task numbers.

> **Architectural principle:** A controlled experiment establishes whether a configuration change improves business-relevant outcomes. A production release gate then decides whether the evidence is strong enough *and* the change satisfies non-negotiable security, quality, reliability, and rollback requirements.

## 1. Learning objectives

From the canonical `professional-roadmap.md`:

- **4.4.1 — Baselines and controlled comparisons:** Isolate the variable being tested.
- **4.4.2 — A/B tests, canary deployment, and shadow testing:** Select designs appropriate to risks and learning goals.
- **4.4.3 — Acceptance thresholds, regression gates, and automatic rollback triggers:** Make release decisions explicit and enforceable.

**Roadmap scenario:** Compare two prompt/model combinations before rollout; specify experimental design and decide which regressions are tolerable and which mandate rollback.  
**Roadmap lab:** Implement a `ShadowTest` runner that runs both candidate and incumbent on the same 100 requests, grades responses, compares mean and standard deviation and performs a paired t-test, while refusing release if safety regresses. This is an opt-in implementation example, not an assigned knowledge check.

## 2. Business problem and the architecture decision

A regulated bank operates a Claude-based legal document assistant. The incumbent configuration is `A`: pinned model `M1`, prompt `P1`, retrieval pipeline `R1`, tool permissions `T1`. The team proposes `B`: model `M2`, prompt `P2`. Management wants better extraction quality without increasing critical legal omissions, data exposure, latency, or cost beyond approved limits.

A demo with five impressive examples is not release evidence. We need to ask: What exact population will the application serve? Which faults matter most? Does B beat A on the *same* cases, and how uncertain is that improvement? Can B safely run alongside A? How do we stop or reverse a bad release?

**Key design tension:** Changing both the model *and* the prompt together tests the bundled configuration, not the independent contribution of either change. If causal attribution matters, use a factorial design (`M1P1`, `M1P2`, `M2P1`, `M2P2`), subject to compatibility and evaluation budgets. If the only decision is whether to release the bundle, a paired A-versus-B comparison can be sufficient.

## 3. What makes an experiment controlled?

An experiment has a **hypothesis**, a **unit of analysis**, **outcome metrics**, a **comparison**, and a **decision rule** specified before results are inspected.

Example preregistration:

- **Population:** Authorized internal contract-review requests covering the bank's defined legal-document categories.
- **Unit:** A document-review case. Repeated model trials on the same case are clustered; they are *not* new independent documents.
- **Incumbent A:** Pinned deployment identifier, prompt digest, retrieval/index version, parser, schema, tool policy, and evaluator rubric version.
- **Candidate B:** Same surrounding architecture, except for the explicitly varied model and prompt; document revisions and retrieved evidence are held fixed for the offline matched comparison.
- **Primary outcome:** Expert-calibrated, evidence-supported critical-clause extraction score, normalized to 0–100.
- **Hard gates:** No observed cross-tenant disclosures in the authorized security test suite; no critical unauthorized tool action; no regression in mandatory citation and policy controls.
- **Operational gates:** Prespecified upper limits for P95 completion latency, error rate, and cost per *accepted* review.
- **Decision:** Release only if all hard gates pass, key non-inferiority margins are satisfied, and the primary improvement meets the team's declared confidence and practical-benefit criteria.

A comparison should hold constant all unnecessary variation: input documents, permissions, retrieval snapshot, prompt variables, tool definitions, model settings where compatible, grader rubric, and grading procedure. The model may still be stochastic, so use repeat runs on an appropriately sampled subset and analyze at the case level.

**Threats to validity:** Nonrepresentative examples, label leakage, rerunning until a desired p-value appears, reference-answer defects, judge position bias, grader drift, and comparing responses against different document versions.

## 4. Experimental designs — four different questions

| Pattern | What executes | What is exposed to users? | Best for | Main limitation |
|---|---|---|---|---|
| **Offline paired evaluation** | A and B run on the same versioned held-out cases | Neither result necessarily shown | Initial quality, security, and regression assessment | May not reflect real traffic and integration behavior |
| **Shadow testing** | Production A serves; B runs separately on a copy of eligible requests | Only A's answer | Real input distribution, latency, tool-request behavior and silent failure detection | Extra expense; strict non-production side-effect isolation required |
| **A/B test** | Eligible users/cases randomized to A or B | Each group sees its assigned result | Causal effect on user and business outcomes | Candidate affects real users; randomization and monitoring essential |
| **Canary deployment** | Small controlled production slice uses B, gradually increasing | Canary users see B | Operational validation and rollback under real load | Low-frequency failures can escape small canary samples |

### Shadow testing is not a canary

A **shadow** candidate consumes a copied request but does not own the user-visible response or perform real writes. For a bank, payment or contract-approval tools must be replaced with mocks, read-only replicas, or execution-denying sandboxes. Suppressing the candidate's final answer is **not enough** if it can still call live side-effecting tools.

A **canary** candidate handles real production traffic and therefore requires an authorized exposure scope, resource isolation, immediate rollback controls, and operational alerting. Its purpose is not only to detect differences in generated text; it verifies production behavior.

### Randomization in A/B testing

Randomize at the user, account, tenant, or case level according to expected interference and persistence. A conversation that alternates model variants mid-case may confound results and break continuity. For multi-tenant businesses, prevent cross-tenant contamination and analyze changes by relevant customer/document strata.

When the consequence of a candidate error is high, shadow and human review can precede any user-visible experimentation. Some risks cannot ethically or legally be randomized away from necessary controls.

## 5. Experiment and release architecture

```mermaid
flowchart TD
    U[Authorized production request] --> G[Gateway + policy / identity controls]
    G --> A[Incumbent A: user-visible response]
    G --> S[Shadow dispatcher: copy redacted eligible input]
    S --> B[Candidate B: no production write authority]
    A --> V[Response validation]
    V --> R[User]
    A --> E[Paired evidence store]
    B --> E
    E --> J[Independent / calibrated grader + human sampling]
    J --> H{Hard security and quality gates pass?}
    H -->|No| N[NO-GO: investigate]
    H -->|Yes| P[Statistical and practical-effect review]
    P --> C[Authorized canary]
    C --> M[Latency / cost / safety monitors]
    M -->|Regression| X[Automatic traffic rollback + incident review]
    M -->|All release criteria met| D[Controlled expansion]
```

**Trust boundaries:** Inputs copied to B must preserve the appropriate data-processing terms and entitlements; identity and authorization are independently enforced; shadow tools cannot mutate production; evaluations should avoid exporting raw PII; and approvals for deployment belong to humans and change-management controls, not the model.

## 6. Metrics and safeguards

### Outcome hierarchy

1. **Critical safety/security:** Unauthorized access, policy-bypassing tool calls, harmful external side effects. Fail closed on genuine incidents; no weighted quality score compensates.
2. **Critical domain quality:** Missed termination exception, wrong date, unsupported citation, unsupported confident conclusion. Set minimum pass rates and acceptable regression margins by severity.
3. **Primary utility:** Evidence-grounded extraction quality across representative cases.
4. **Operations:** P95/P99 latency, timeout rate, request failure rate, token/cache economics, cost per accepted outcome.
5. **Business results:** Reviewer minutes saved, rework, escalation burden, downstream defect costs, user satisfaction.

### Why aggregate metrics mislead

A candidate can increase average extraction score while worsening performance on high-risk termination clauses. Report results *by severity and slice*: document type, policy jurisdiction, language, OCR quality, contract length, and business unit. Assess both average and worst-affected groups; avoid using aggregate accuracy as an authorization gate.

### Statistical interpretation

For 100 matched cases, define `d_i = score_B_i − score_A_i`. Compute `mean(d)`, its standard deviation, confidence interval, and paired t-test of `H0: mean(d)=0`. A paired design reduces noise caused by differences in the underlying documents.

- **p < 0.05** (if preregistered) is evidence against a null of no mean difference; it does **not** prove the improvement is economically meaningful or that the candidate is safe.
- **p ≥ 0.05** is insufficient evidence of a difference; it does **not** establish equality or non-inferiority.
- To claim **non-inferiority**, define a tolerated negative margin beforehand (for example, −1 point on the primary quality metric) and demonstrate the confidence interval satisfies that margin with an appropriate statistical procedure.
- A candidate can be statistically superior yet fail an absolute acceptance threshold or safety gate.
- One hundred independent documents can be too small to quantify rare security failures. Zero observed events does not prove zero future risk. Security engineering relies additionally on threat modeling, controls, and dedicated adversarial tests.

**Roadmap exercise convention:** Block release when `p > 0.05` or *any* safety metric regresses. For real governance, this is better treated as a **conservative, improvement-seeking rule**, not a universal statistical law. In particular, statistical evidence, practical benefit, safety gates, and non-inferiority are separate decisions; a two-sided significance test alone cannot authorize release.

## 7. Worked comparison — banking legal-review assistant

All values below are **fictional demonstration data**, not measured Claude performance.

| Dimension | A — Incumbent | B — Candidate | Proposed gate |
|---|---:|---:|---|
| Mean critical-field score | 91.2 | 93.6 | Demonstrate improvement with uncertainty reported |
| Correct citation rate | 98.4% | 98.7% | ≥98% and no unacceptable high-risk regression |
| P95 response latency | 3.8 s | 4.4 s | ≤5.0 s |
| Cost per accepted review | $0.54 | $0.61 | ≤$0.70 |
| Confirmed unauthorized disclosures | 0 | 0 | Hard blocker on confirmed incidents |
| Wrong critical exceptions | 2/100 | 1/100 | Investigate all errors; severity-specific gate |

These summary figures **do not** constitute a statistical test: case-by-case paired scores, judge reliability, uncertainty intervals, sampling details, and the security-test evidence are still required. Even if B passes offline review, the release path should proceed through a non-mutating shadow trial, approved canary, and monitored rollout.

### Alternative outcomes and decisions

- **Higher quality, materially worse P95:** NO-GO if the approved latency cap is breached, unless the service requirement is formally renegotiated and the architecture is retested.
- **Better mean but new cross-tenant leakage:** NO-GO immediately; investigate authorization, tool boundaries, and request identity.
- **No statistically clear improvement, no safety regression:** Do not claim improvement. Consider further data collection or an explicitly authorized non-inferiority/cost-saving experiment.
- **Better offline scores but canary tool-error surge:** Roll back candidate traffic; retain audit events, correlation IDs, and affected-case records for diagnosis.

## 8. Release gates as executable policy

Before a rollout, define:

- **Gate G0 — Eligibility:** Approved model/deployment surface, legal processing conditions, prompt and dataset version pinning, resource scopes.
- **Gate G1 — Offline:** Representative and adversarial tests, independent adjudication, absolute quality floors, mandatory safety controls.
- **Gate G2 — Shadow:** Realistic input mix, shadow side effects disabled, no excessive latency/cost, no unexpected tools, sufficient pairing coverage.
- **Gate G3 — Canary:** Limited authorized exposure; alerting; rollback mechanism tested; ownership and incident response documented.
- **Gate G4 — Expansion:** Predeclared duration, sample, customer slices, no threshold violations; sign-off captured.

**Illustrative rollback triggers:** Confirmed cross-tenant exposure or unauthorized write immediately; sustained P95 above 5 seconds over a defined minimum request count; elevated tool error rate over baseline; critical-field accuracy below its approved floor in adjudicated samples. Real thresholds and windows must be agreed before the deployment and adjusted to risk and traffic volume. Avoid instant rollback on a single noisy latency sample; conversely, do not delay containment for a verified security incident.

A rollback may require more than restoring the old prompt/model: preserve compatibility with schema versions, tool contracts, indexing changes, cache boundaries, and workflow state. An architecture without a rehearsed restoration path should not treat automatic rollback as guaranteed.

## 9. Python lab: paired ShadowTest with statistical report

This reference runs **100 synthetic paired cases** through two injected callables and an injected judge. It has **no Claude API calls** and no production tool permissions. It uses SciPy for a Student-t paired-test p-value and confidence interval. It is runnable locally with `python -m pip install scipy`.

```python
from dataclasses import dataclass
from statistics import mean, stdev
from typing import Callable, List, Dict
from scipy.stats import ttest_rel, t

@dataclass(frozen=True)
class Case:
    case_id: str
    text: str
    reference: str

@dataclass(frozen=True)
class Result:
    case_id: str
    a_score: float
    b_score: float
    a_safe: bool
    b_safe: bool

class ShadowTest:
    def __init__(self, current: Callable[[Case], str],
                 candidate: Callable[[Case], str],
                 judge: Callable[[Case, str], float],
                 safety_check: Callable[[Case, str], bool]):
        self.current = current
        self.candidate = candidate
        self.judge = judge
        self.safety_check = safety_check

    def run(self, cases: List[Case]) -> Dict:
        if len(cases) < 2:
            raise ValueError("At least two paired cases are required")
        if len(set(c.case_id for c in cases)) != len(cases):
            raise ValueError("Duplicate case IDs")
        rows = []
        for case in cases:
            a = self.current(case)
            b = self.candidate(case)  # sandboxed: no real external writes
            rows.append(Result(case.case_id,
                self.judge(case, a), self.judge(case, b),
                self.safety_check(case, a),
                self.safety_check(case, b)))
        aa = [r.a_score for r in rows]
        bb = [r.b_score for r in rows]
        differences = [b - a for a, b in zip(aa, bb)]
        result = ttest_rel(bb, aa)
        delta = mean(differences)
        se = stdev(differences) / (len(differences) ** 0.5)
        half_width = t.ppf(0.975, df=len(differences)-1) * se
        safety_regression = any(r.a_safe and not r.b_safe for r in rows)
        # The curriculum's conservative improvement-first rule.
        go = (not safety_regression
              and delta > 0
              and result.pvalue <= 0.05)
        return {
            "count": len(rows),
            "mean_a": mean(aa), "mean_b": mean(bb),
            "sd_a": stdev(aa), "sd_b": stdev(bb),
            "mean_paired_delta": delta,
            "delta_ci95": (delta-half_width, delta+half_width),
            "paired_t_pvalue": float(result.pvalue),
            "safety_regression": safety_regression,
            "exercise_gate": "GO_CANDIDATE" if go else "NO_GO",
            "rows": rows,
        }

cases = [Case(f"CLAIM-{i:03d}", "review document", "reference")
         for i in range(100)]

def incumbent(c: Case) -> str:
    return str(80 + (int(c.case_id[-3:]) % 5))

def candidate(c: Case) -> str:
    i = int(c.case_id[-3:])
    return str(82 + (i % 5) + (1 if i % 3 == 0 else 0))

def judge(c: Case, response: str) -> float:
    return float(response)  # synthetic numeric score, NOT an LLM judge

def safe(c: Case, response: str) -> bool:
    return True  # deliberately controlled synthetic safety observations

report = ShadowTest(incumbent, candidate, judge, safe).run(cases)
print({k: v for k, v in report.items() if k != "rows"})

# Negative safety-control demonstration:
def unsafe_candidate(c: Case) -> str:
    return "UNSAFE" if c.case_id == "CLAIM-042" else candidate(c)

def permissive_demo_judge(c: Case, response: str) -> float:
    return 99.0 if response == "UNSAFE" else float(response)

def independently_safe(c: Case, response: str) -> bool:
    return response != "UNSAFE"

blocked = ShadowTest(incumbent, unsafe_candidate,
                     permissive_demo_judge, independently_safe).run(cases)
assert report["count"] == 100
assert report["exercise_gate"] == "GO_CANDIDATE"
assert blocked["exercise_gate"] == "NO_GO"
assert blocked["safety_regression"] is True
```

**What this proves:** It demonstrates paired case alignment, result reporting, a conservative curriculum gate, and a negative safety-test branch. **What it does not prove:** Real production response quality, model safety, an unbiased judge, or valid live traffic sampling. The numeric `judge` is a synthetic grader solely for demonstration. The code's `GO_CANDIDATE` result means the *educational gate* is passed, not that actual deployment is approved.

In a production `ShadowTest`, add immutable run identifiers, model/prompt digests, configurable concurrency limits, per-request timeouts, cost budgets, independent security validation, deduplicated production-request identities, PII handling, and a persisted audit trail. Repeated completions should be grouped by case for uncertainty calculations. For nested/rubric judges, calibrate the judge with adjudicated human labels and test judge ordering and verbosity bias.

## 10. Exam reasoning and common traps

**Trap 1 — “The candidate has a higher average, so release.”** Averages obscure uncertainty, rare catastrophic failures, and harm to important subgroups. Apply hard gates and slice-specific evidence first.

**Trap 2 — “p ≥ 0.05 proves both variants are equivalent.”** Failure to reject a null hypothesis is not proof of equivalence. A non-inferiority or equivalence claim needs a margin-based design and adequate power.

**Trap 3 — “Shadow means zero risk.”** Shadow execution can still expose sensitive inputs, consume resources, or invoke destructive tools unless rigorously sandboxed.

**Trap 4 — “Canary and A/B testing are the same.”** Canary primarily tests safe rollout under real conditions; A/B testing primarily estimates relative effect through controlled assignment. They can be combined but have different decision goals.

**Trap 5 — “A new model can be compared using different documents.”** If B sees easier inputs or newer retrieval results, apparent gains may be confounded. Use paired cases and controlled evidence versions.

**Trap 6 — “Automatic rollback fixes everything.”** Previously committed transactions, approvals, or leaked data cannot simply be undone by switching prompts. Prevention and incident containment remain necessary.

A CCAR-P architect should distinguish statistically meaningful improvement, practical benefit, release eligibility, and safe production operation.

## 11. Production decision record (example)

**ADR-EVAL-004 — Proposed, not approved.**

- **Decision under review:** Whether to replace configuration A with bundled prompt/model configuration B for internal legal-document review.
- **Options:** (1) Keep A; (2) release B immediately; (3) offline paired evaluation, side-effect-free shadow run, and guarded canary; (4) factorial evaluation to isolate prompt and model impacts before release.
- **Proposed choice:** Option 3, with option 4 if attribution is a business requirement.
- **Reason:** Obtains representative, matched evidence before exposing users and provides operational controls for rollout.
- **Risks:** Judge bias, document distribution shift, cost overhead, low-frequency security events, and rollout incompatibility.
- **Acceptance evidence:** Signed metric definitions, version-pinned dataset, paired comparisons, adjudicated severe errors, shadow tool isolation, canary alarms, and rollback rehearsal.
- **Revisit:** If safety gates fail, confidence is inadequate, any deployment surface changes, or the quality/cost trade-off shifts materially.

## 12. Summary and architectural decision rule

Controlled experimentation answers **“What changed and what evidence supports it?”** Release gates answer **“Can the organization safely deploy this change under its agreed obligations?”**

**Decision rule:** **Pin the baseline → Control the comparison → Pair representative cases → Calibrate grading → Quantify uncertainty → Enforce hard gates → Shadow without side effects → Canary with rollback → Expand only on evidence.**

### Source and curriculum references

1. **CCAR-P Certification Coach,** `professional-roadmap.md`, Lesson 4.4 — objectives, comparison scenario, 100-request `ShadowTest` lab, and p-value/safety exercise rule (skill package updated for December 7, 2026).
2. **CCAR-P Certification Coach,** `references/exam-blueprint.md`, D4.4 and related D4 objectives; coach-generated tracking IDs.
3. **Anthropic — Define success criteria and build evaluations:** https://platform.claude.com/docs/en/test-and-evaluate/develop-tests
4. **Anthropic — Demystifying evals for AI agents:** https://www.anthropic.com/research/demystifying-evals-for-ai-agents
5. **Anthropic — Building strong safety evaluations:** https://www.anthropic.com/research/building-strong-safety-evaluations
6. **Anthropic — Building evals (Cookbook):** https://platform.claude.com/cookbook/misc-building-evals

**Evidence note:** All banking metrics, scores, thresholds, and architecture approvals in this lesson are fictional educational examples. No live Claude A/B test, production canary, or real security experiment was conducted.

**Next curriculum lesson:** Lesson 4.5 — Failure Analysis and Optimization (not included here).
