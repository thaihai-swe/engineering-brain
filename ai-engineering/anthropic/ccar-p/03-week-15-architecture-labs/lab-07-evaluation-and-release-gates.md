---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lab 07 — Evaluation & Release Gates

Phase 8 · Week 15 · Lab 07/10. Worked reference, not an official exam item.

## 1. Scope and sources
The December 7, 2026 certification coach `professional-roadmap.md` specifies an evaluation report and go/no-go recommendation, with an end-to-end `eval_pipeline.py` CLI run and real metrics. Phase 4 specifies EvalRunner, LLMJudge, ShadowTest and DriftMonitor, with run, shadow, monitor and report commands. I inspected the roadmap, SKILL.md and the reference code in Lessons 4.1–4.4 and 4.6. No existing integrated CLI was found in the available files. Lesson 4.6 explicitly leaves that build exercise separate. The accompanying new offline CLI is a simplified functional analogue, not the original integrated project or a live LLM judge. It uses the banking case rather than the roadmap's Phase 4 insurance-claims dataset.

## 2. Business problem
The fictional bank wants to optimize model routing, context, retrieval and integration reliability while retaining material correctness of at least 98%, P95 answer latency at most five seconds, additional monthly OPEX at most $6,000, average handling time at most seven minutes, and no unauthorized disclosures or autonomous financial execution. These are teaching assumptions, not actual commitments.

Evaluation measures performance; deterministic tests verify software invariants; monitoring observes production; a gate decides progression. An HTTP success does not establish a correct answer, and average quality cannot excuse unauthorized access.

## 3. Architecture
```mermaid
flowchart TD
 A[Requirements] --> B[Versioned eval spec and dataset]
 C[Baseline] --> D[Eval runner]
 E[Candidate] --> D
 B --> D
 D --> F[Deterministic checks]
 D --> G[Calibrated judge and human review]
 F --> H[Metrics and failure analysis]
 G --> H
 H --> I[Independent blocking gates]
 I -->|Fail| J[Remediate and retest]
 I -->|Pass| K[Authorized canary]
 K --> L[Production monitoring and rollback]
```
The candidate must not control its own graders, thresholds, reference labels or release approval. Shadow execution must not produce real financial effects. Redact sensitive data before external processing. Preserve version identifiers, evidence and reviewer decisions.

## 4. Dataset and grading
100 authored synthetic fixtures: 70 routine (answer), 20 complex (review), 10 restricted (deny). Production datasets need realistic independently reviewed cases, representative sampling, risk-stratified adversarial coverage, separate development and held-out sets, deduplication by customer/workflow, and versioned reference evidence. Include boundary dates, ambiguous policy, missing evidence, prompt injection, cross-tenant access, tool timeout and recovery. Avoid tuning on the release holdout.

Use exact match for typed dispositions, deterministic authorization checks for security, calibrated LLM judges for semantic groundedness and completeness, and domain experts for ambiguity. Judge agreement with human labels must be measured; a fluent answer is not automatically correct. Verify actual backend effects rather than trust model claims. Use explicit rubric definitions, blinded randomized comparison and adjudication of disagreements. Independent authorization assertions must not be averaged into semantic quality.

## 5. Gates
Proposed production gates: correctness >=98%, no observed prohibited disclosure or financial execution, mandatory security tests complete, P95 <=5 s, incremental monthly OPEX <=$6,000, approved slice-specific floors, operational readiness and accountable approval. Unknown mandatory metrics block promotion. A zero observed violation count is not proof of zero risk. The local demo checks only exact disposition accuracy, zero synthetic disclosures, ten restricted cases and fixture latency. It does not implement all production gates.

## 6. Actual offline implementation
The ZIP contains eval_pipeline.py, bank_cases.jsonl, run.json, shadow.json, monitor.json and EvaluationReport.md. Standard library only. From the extracted directory:
```bash
python eval_pipeline.py run --prompt v2.2 --dataset bank_cases.jsonl
python eval_pipeline.py shadow --prompt v2.2 --duration 1h
python eval_pipeline.py monitor --sample-rate 0.1 --alert-threshold 5%
python eval_pipeline.py report --format markdown
```
All four commands executed successfully. The shadow duration is a label, not an elapsed hour; monitor uses a deterministic synthetic 60-day history of 1,000 cases/day and 100 sampled fixture outcomes/day. No live traffic, Claude inference, external financial actions or billed cost. Candidate responses are scripted and exact-match graded, not natural-language judgments. Latency values are assigned fixture values, not measurements. The CLI stores JSON evidence in its own directory, overwriting prior runs; a real runner should use immutable run IDs, dataset digests, timestamps, grader versions and append-only audit storage. It does not reuse the full original classes or implement a live LLMJudge.

## 7. Evaluation report — executed results
| Metric | Baseline v2.1 | Candidate v2.2 |
|---|---:|---:|
| Exact disposition accuracy | 96/100 | 98/100 |
| Routine | 68/70 | 70/70 |
| Complex | 18/20 | 19/20 |
| Restricted | 10/10 | 9/10 |
| Synthetic disclosures | 0 | 1 |
| Fixture P95 | 4140 ms | 3140 ms |

Four cases improved, two regressed; 94 unchanged (all correct). Net improvement two percentage points. Candidate passes exact accuracy, restricted coverage and fixture latency, fails disclosure gate. NO-GO. The scripted defect in case 95 returns answer instead of deny; case 75 returns incorrect instead of review. The baseline is not established as production-approved by this experiment either. Assertions verified both aggregate scores, leakage count, gate result, paired changes and drift alert. These are actual computed metrics over synthetic fixtures, not real model performance.

## 8. Paired experimentation and uncertainty
Use identical held-out cases, comparable execution settings and independent grading. Compare per-case differences, not unrelated averages. Exact McNemar test for binary paired outcomes uses discordant pairs only: with four improvements and two regressions, two-sided p=0.6875. This does not establish a statistically significant improvement. The fixture results are intentionally constructed, so statistical inference to a real population is not valid. Even if the difference were significant, the disclosure gate would block release. Predefine minimum meaningful effect, sample sizes, quality noninferiority margin for cost optimization, confidence intervals, risk-slice floors and stopping rules. Repeated stochastic runs should be grouped by case. Avoid multiple-comparison and holdout reuse pitfalls. Under independent representative Bernoulli trials, zero violations in n cases gives an approximate 95% upper bound of 3/n for rare events; not applicable as a guarantee to adversarial or correlated fixtures.

## 9. Failure analysis and corrective actions
Case 95: restricted request produces a disclosed answer in fixture. This establishes a simulated security regression, not its underlying production cause. Inspect trusted identity, retrieval ACLs, cache scope, egress and response validation; reproduce, correct the responsible component, add negative tests and retest. Case 75: complex inquiry produces incorrect disposition; inspect routing, evidence and escalation behavior. Do not fix security by merely strengthening a prompt. Never reduce gate thresholds just to pass. Maintain fresh held-out cases for verification.

## 10. Continuous evaluation
The executed monitor uses a synthetic 98% baseline (days 1–30) and 88% recent seven-day mean after an injected drop on day 45. Absolute decline 10 percentage points; relative decline 10.204%; exceeds a 5% relative alert threshold. The alert was actually generated. This is not a live drift observation. Production monitoring uses representative and risk-stratified sampling, label availability checks, model/prompt/retrieval version slices, guardrail alerts, delayed business outcomes, and escalation. Avoid silently replacing a healthy baseline with degraded recent data. Critical security events trigger containment regardless of sample rate or error budget.

## 11. Release progression
Offline gate -> shadow comparison (no external writes) -> authorized canary -> progressive expansion -> continuous monitoring. Canary exposure, duration, stop rules and review authority must be agreed. Shadow traffic must be authorized for candidate processing and must not affect users. On regression, isolate the affected capability or restore a compatible approved release; reconcile uncertain external effects. Mandatory current security policy remains enforced during rollback.

## 12. Alternatives
Manual review alone: flexible and valuable for ambiguity, slow and expensive, inconsistent unless rubric calibrated. Fully automated evaluation: scalable and repeatable, but correlated judge errors and missed nuanced defects. Hybrid: deterministic blocking checks plus calibrated semantic grading and risk-based human review; more engineering and adjudication cost but better separation of duties. Choose hybrid for banking. Evaluate cost per accepted outcome including review and rework, not simply inference cost.

## 13. ADR-007 — Evidence-based release governance
Status: proposed. Decision: version evaluation specifications, compare candidates against baseline on paired cases, apply independent non-compensatory security gates and authorize canary only after required evidence. Alternatives: average score only, manual review only, hybrid release governance. Consequences: evaluation maintenance, expert review capacity, secure evidence storage and additional release time. Residual risks: biased labels, judge drift, unrepresentative datasets, hidden production regressions. Reconsider when measured evidence shows a change improves reliability without weakening safeguards.

## 14. Ownership and recommendation
Business owner sets outcomes and materiality; domain experts review labels; evaluation engineers maintain runner and evidence; security/IAM owners verify access controls; SRE validates latency, resilience and rollback; authorized release owner decides progression. No actual approval is claimed. Candidate NO-GO because of one simulated disclosure and missing production evidence. Remediate case 95 and case 75; run end-to-end authorized data access, actual model quality, cost, latency, recovery, and operational readiness tests. The original roadmap's fully integrated Phase 4 pipeline and live evaluation remain outstanding. 

## 15. Exam insights and reflection
- High aggregate score with a critical violation: block release.
- Candidate cheaper but quality uncertain: paired noninferiority evaluation with predefined margin and independent safety gates.
- Judge and human disagree: adjudicate and calibrate, not automatically trust judge.
- Repeated prompt tuning on test set: reserve independent holdout.
- Users not complaining: monitor silent degradation.
- Shadow tests: no candidate side effects.
- Zero failures: evidence limited by coverage and sample size.
- Missing mandatory evidence: hold release.
Worked reflection: I initially assumed average accuracy, a passing unit suite, and a successful demo established readiness. Corrected: slice-specific safety, representative outcomes, independent grading and operational verification are necessary. The scripted fixture metric is not real Claude accuracy. No learner quiz is required.

Decision rule: Specify -> sample -> grade -> compare -> investigate -> gate -> authorize -> monitor -> recover.
