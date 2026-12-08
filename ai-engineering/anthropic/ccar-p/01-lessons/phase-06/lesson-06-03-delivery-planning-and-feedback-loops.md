---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 6.3 — Delivery Planning and Feedback Loops

Phase 6 — Stakeholder Communication & Lifecycle Management (7% in the coach roadmap). Deep Dive, Week 12.

## 1. Scope and learning objectives

Source: `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, Lesson 6.3. Objectives: 6.3.1 Discovery → POC → pilot → production gate definitions and exit criteria; 6.3.2 Feedback collection mechanisms and change management approach; 6.3.3 Rollout sequencing, adoption measurement, and benefit realization tracking. Scenario: plan a claims-processing assistant with go/no-go gates. Design decision: extend a pilot versus proceed to production under pressure. Build deliverable: four-phase RolloutPlan.md. The roadmap's cohort sizes and durations are preserved; thresholds, financial values, roles and architecture below are educational proposals, not actual approvals or official exam requirements.

## 2. First principles: delivery as uncertainty reduction

Building the application and proving it is ready for use are different achievements. A prototype can answer a few selected questions correctly while failing on uncommon policy exceptions. A production rollout exposes real people and business records to these errors. Each stage should answer a distinct question with evidence. Discovery validates the problem and constraints. POC validates feasibility. Pilot validates controlled operational usefulness. Production validates sustainable service delivery. These stages overlap in iterative development but their authorization decisions remain distinct. Do not advance merely because a sprint or planned calendar period ended.

Compared with deterministic software, model-based systems introduce variability in content and tool selection. The model, prompts, indexes, external APIs, policies and user population can each change independently. Ordinary unit tests remain valuable but cannot fully validate semantic quality. Evaluation datasets, human judgment, production sampling and enforceable security constraints complement ordinary software testing. Even deterministic software can have nondeterministic failures; this is a difference in risk profile rather than an absolute division.

A milestone records progress. A gate is a decision supported by evidence. A deadline is a planning constraint, not authorization to waive a requirement. A feature flag limits exposure only if it is enforced in the backend and covers relevant direct access paths. A rollback plan is credible only if the previous configuration remains compatible and the recovery path has been exercised.

## 3. Delivery lifecycle and gate evidence

| Stage | Question | Evidence | Exit decision |
|---|---|---|---|
| Discovery | Is this the right problem? | Baseline task times, stakeholder map, constraints, business requirements, alternatives | Authorize feasibility work |
| POC | Can the proposed approach work? | Representative tasks, integration spike, security feasibility, comparison with simple baseline | Authorize controlled pilot |
| Pilot | Does the workflow improve real work safely? | Independent quality audits, negative security tests, adoption, review capacity, costs, feedback | Authorize limited expansion |
| Regional | Does it scale across populations? | Segmented evaluations, load testing, recovery drill, accessibility, operating cost | Authorize broader production |
| Production | Can the benefit and controls be sustained? | Continuous evaluation, incident records, benefits reviews, support ownership | Continue, restrict, remediate or retire |

Do not interpret POC accuracy as evidence of full production readiness. A demonstration may lack production access restrictions, traffic patterns, case complexity and support processes. Use synthetic or properly authorized data. Record the release configuration and exact evaluation dataset. Define gate owners before collecting results so decision rights are not improvised under pressure.

## 4. Claims-processing architecture

A fictional insurer wants to reduce employee time spent reviewing claim documents. Claude extracts facts, retrieves current policy clauses and drafts a recommendation with evidence. An authorized claims officer retains final authority. The application authenticates staff, filters retrieval by identity and case, validates generated claims, records reviewer decisions and sends only authorized commands to the existing payment workflow. Missing evidence routes to review rather than automatic rejection.

```mermaid
flowchart TD
 A[Claim request] --> B[Identity and scope gate]
 B --> C[Authorized evidence retrieval]
 C --> D[Claude assessment]
 D --> E[Evidence validation]
 E --> F[Human claims decision]
 F --> G[Authorized business workflow]
 F --> H[Correction feedback]
 G --> I[Outcome monitoring]
 H --> J[Evaluation and defect triage]
 I --> J
 J --> K[Versioned controlled change]
 K --> L[Regression evaluation and gate]
```

The feedback path is not a command channel. Employee comments and retrieved documents are untrusted content. A correction enters a reviewed backlog; it does not automatically modify a system prompt or approved policy. The application must keep the authoritative policy version separate from suggested improvements. The system should record whether a recommendation was drafted, reviewed, delivered or acted upon, because the remediation required differs at each stage.

## 5. Rollout sequencing and architecture alternatives

The roadmap calls for Phase 0 internal alpha (5 users, 2 weeks), Phase 1 limited pilot (50 users, 4 weeks), Phase 2 regional rollout (1,000 users, 4 weeks), Phase 3 full production. The ten weeks are planned exposure periods, not a promised delivery deadline. Discovery, POC and corrective work may add time. Full production population is deliberately unspecified.

A big-bang rollout exposes all eligible users at once. It reduces time spent managing multiple cohorts but creates a large blast radius and makes causal diagnosis harder. A phased rollout limits the number of affected cases, allows support processes to mature, and collects evidence before expansion. It requires routing, cohort management and careful treatment of cohort selection bias. Shadow testing is useful before live exposure: the candidate receives approved copies of requests but cannot perform real writes or send customer messages. Canary release exposes a small population to the live candidate and measures operational behavior. Neither replaces representative offline safety tests.

Select a hybrid phased approach. Preserve the manual workflow as a fallback; start with low-risk read-only assistance, add more complicated cases only when the relevant evidence supports doing so. Do not confuse increased user count with increased agent authority. A rollout to more users can retain exactly the same read-only capability. Expanding financial privileges is a separate material change requiring independent assessment.

## 6. Gate metrics and proposed criteria

| Metric | Alpha | Pilot | Regional/production |
|---|---|---|---|
| Audited material assessment accuracy | >=90% | >=95% | >=98% |
| Observed critical disclosure or approval bypass | 0 | 0 | 0 |
| P95 application response latency | <=10s | <=7s | <=5s |
| Review target | 30 min | 15 min | 15 min |
| Weekly adoption | qualitative | >=70% | >=80% |

These are hypothetical targets. Accuracy is the number of correct material assessments divided by independently reviewed eligible assessments. Define what counts as material before reviewing results. Correct abstention must be graded appropriately; a model that abstains on everything is not useful. Measure completion coverage as well as accuracy. P95 application response time excludes human review time, which needs its own measure. Human review target is staffed queue-to-decision time, with escalation after breach, not automatic approval. Adoption denominator is enabled eligible users; distinguish weekly activity from successful use.

Sample sizes need justification. As a starting proposal use 100 independent pilot cases and 400 regional cases plus adversarial controls; alpha may supplement low traffic with offline data. These numbers are not guarantees of statistical power. Review confidence intervals, representativeness and dependencies between cases. Do not silently remove failed or abandoned requests from the denominator. No observed disclosure is necessary but insufficient: verify tenant boundaries and egress controls explicitly. Escalate serious incidents immediately regardless of average scores.

## 7. Feedback architecture

Feedback can be explicit (flag an incorrect answer, select a reason, submit a correction), implicit (abandonment, rework, repeated searches), expert-reviewed (claim officer adjudication), operational (latency, failure, escalation), or business-level (complaints, resolution times, actual customer outcomes). These sources differ in reliability. A thumbs-up may reflect politeness or response style rather than accuracy. A thumbs-down may indicate a correct refusal. Employee edits may be mistaken. Use feedback to identify cases for review, not as unquestioned ground truth.

A feedback record should include an opaque case and trace identifier, release configuration, category, severity, observed outcome, evidence reference, review status and corrective-action reference. Avoid copying sensitive claim documents into analytics. Store restricted evidence separately with appropriate access and retention. Report feedback coverage and distinguish voluntary reports from representative sampling. Investigate missing feedback from less confident or less accessible user groups.

The closed loop is collect → triage → reproduce → adjudicate → classify → prioritize → change → evaluate → controlled release → monitor → report resolution. A confirmed incident becomes a regression fixture after appropriate sanitization. If a user claims a policy should change, send the request to the policy owner; do not let a model rewrite binding business rules. If the cause is stale retrieval, repair the source/index before changing the model. Version every material change and preserve the baseline.

## 8. Change management and adoption

Change management includes training, communication, access provisioning, support capacity, stakeholder engagement and feedback closure. Teach employees how to verify citations, recognize limitations, escalate uncertainty and use the manual fallback. Do not incentivize employees to accept AI recommendations without checking. Provide accessible interfaces and clear explanations of what the assistant can and cannot do.

Measure eligible users, enabled users, first successful task, repeat use, successful completion and sustained usage. An adoption funnel helps distinguish provisioning problems from usability and trust problems. For 50 eligible enabled pilot employees, 35 weekly active users corresponds to 70% adoption. If 28 of those users completed a useful assisted task, 56% of eligible employees achieved at least one successful task; activity alone would overstate adoption. Track eligible cases assisted, not just users logged in. Compare representative segments and interview non-users. Mandatory use may inflate activity without producing value.

Daily pilot triage reviews incidents and feedback. Weekly reviews examine quality, capacity and gate evidence. Monthly production reviews track benefits and residual risk. These cadences are illustrative and require organizational agreement. Communicate upcoming changes to affected users, train where necessary, and provide an accountable escalation contact. No real sign-offs are claimed.

## 9. Benefit realization

Business value is a change in outcomes, not an increase in model calls. Suppose baseline active employee handling time is 12 minutes and assisted handling time is 9 minutes, including review and rework. With 10,000 eligible cases per month and 60% assisted, capacity freed = 10,000 × 0.60 × 3 / 60 = 300 hours per month. At a hypothetical loaded cost of $40/hour, labor-equivalent value = $12,000. Subtract $5,000 incremental recurring expense for a modeled $7,000 monthly net benefit. These are assumptions, not actual savings. Freed time may be redeployed rather than converted into cash. Include implementation cost, training, support, inference, infrastructure, human escalation, incident remediation and opportunity cost in a full business case. Avoid double-counting capacity and cash benefits.

Compare like cases against a contemporaneous manual baseline. Account for case mix, staffing, seasonality and learning effects; randomized assignment may help where feasible and ethically appropriate. Track quality, customer complaints and escaped material defects alongside speed. If handling time decreases because officers stop verifying recommendations, the apparent benefit may hide increased downstream harm. If case resolution accelerates but rework rises, total cost per accepted outcome may increase. Benefit ownership belongs to the business, with finance validating financial assumptions and engineering supplying reliable measurements.

## 10. Design decision: extend the pilot or proceed?

Suppose the four-week pilot ends with 48/50 users active, 96% audited accuracy across 100 cases, 6-second P95 latency and no observed critical security failures. However, the regional launch requires 98% accuracy, and there is insufficient evidence for rare exclusions. Review queue capacity is also unverified. The sponsor asks to launch to 1,000 users immediately. The correct recommendation is HOLD/EXTEND rather than automatically proceeding. The pilot may satisfy its own 95% threshold but does not establish readiness for the regional exposure. Clarify which evidence is required at the transition and which can be collected safely during the next phase. Do not invent retrospective thresholds; establish gate criteria before the experiment. If the regional 98% is an exit criterion, not entry criterion, then it does not alone block entry; the missing risk evidence and review capacity may still justify a hold. A scope-limited expansion can be considered only if independently justified and approved.

A gate decision has three basic forms: GO with adequate evidence and all mandatory controls; HOLD with a bounded remediation and evidence plan; NO-GO/CONTAIN when unacceptable harm or failed controls require restriction. An extension needs a specific purpose, accountable roles, target evidence, a review date agreed by stakeholders, and a safe existing exposure. Do not extend indefinitely to chase an attractive score. If the approach cannot meet requirements economically, redesign or stop. Under pressure, document the business consequences of delay and of premature expansion. Sponsor authority cannot replace mandatory risk or compliance approvals.

## 11. Rollback and operational readiness

Before expanding, exercise the kill switch, safe fallback, previous release compatibility, reviewer queue, incident escalation and reconciliation. Disable affected capability immediately when a critical violation is confirmed or credible severe exposure requires containment. For noncritical regressions, predefine windows, minimum sample counts and thresholds. A feature flag must be checked by server-side authorization, not only hidden in a UI. Rollback must not replay completed payments or drop pending approvals. Preserve evidence and reconcile uncertain transactions. Repair customer harm separately from technical rollback. Recovery requires validated fixes, relevant regression tests and an authorized restoration decision.

## 12. Reading connection: Google Rules of ML

The roadmap calls for rules 1–20 of Google's Rules of Machine Learning. Selected transferable lessons: begin with the simplest viable solution, instrument metrics early, ensure reliable data and serving infrastructure, test independently, and evaluate launch decisions against broader objectives. These guidelines originated in ML engineering and require adaptation for API-based LLM systems: for example, model training pipeline rules may instead inform retrieval/index and evaluation versioning. A design-stage checklist cannot establish whether a real agent violates the rules without inspecting its implementation and operating evidence. Potential gaps to investigate in the example are absent baseline metrics, unverified fallback, unrepresentative evaluation and missing production instrumentation. Anthropic's effective-agents guidance and agent evaluation guidance reinforce incremental complexity and combining evaluation with feedback.

## 13. Architecture decision record

Decision: propose phased rollout with bounded claims assistance, mandatory human decisions and independent gates. Alternatives: immediate full deployment, manual-only service, shadow-only trial. Rationale: reduce exposure, validate usefulness, and maintain financial control. Consequences: additional cohort routing, monitoring, training, review and decision overhead. Assumptions: approved data use, qualified reviewers, reliable source policies, representative evaluation and fallback availability. Revisit if business benefits fail, security evidence is insufficient or simpler search meets the need. Status: proposed; no stakeholder approval or deployment claimed.

## 14. Exam insights and optional practical deliverable

High POC accuracy is not production readiness. Positive feedback is not correctness. A deadline is not a release gate. A significant improvement in average quality does not excuse critical failures. Adoption is not benefit realization. Pilot exit requires sufficient evidence for the authorized next scope. Shadow tests must prevent side effects. Extend a pilot when additional evidence is necessary and realistically obtainable, contain when harm is unacceptable, and stop if feasibility or value is disproven. The companion RolloutPlan contains the required four phases, cohort counts, planned durations, monitoring metrics, review targets, rollback triggers and sign-off roles. The optional teach-back is explaining why a big-bang launch increases blast radius, obscures diagnosis and overwhelms review/support capacity. No mandatory quiz.

Decision rule: discover → prove feasibility → define gates → limit exposure → collect feedback → measure outcomes → remediate → expand only with evidence → govern continuously.

## References

- Certification coach professional-roadmap.md, Lesson 6.3 (local source).
- Google, Rules of Machine Learning: https://developers.google.com/machine-learning/guides/rules-of-ml
- Anthropic, Building effective agents: https://www.anthropic.com/research/building-effective-agents
- Anthropic, Demystifying evals for AI agents: https://www.anthropic.com/research/demystifying-evals-for-ai-agents
- Google SRE, Reliable Product Launches: https://sre.google/sre-book/reliable-product-launches/

All scenario metrics, stakeholder roles and acceptance thresholds beyond the roadmap cohort sizes and planned durations are illustrative. No production test, real user study, actual approval or measured benefit is claimed.
