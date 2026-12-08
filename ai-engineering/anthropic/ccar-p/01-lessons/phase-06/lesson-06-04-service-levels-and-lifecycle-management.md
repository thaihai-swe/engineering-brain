---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 6.4 — Service Levels and Lifecycle Management

CCAR-P | Phase 6, Week 13 | Deep Dive | Curriculum baseline: v1.1 effective December 7, 2026

## 1. Scope and objectives

The canonical professional-roadmap.md in ccar-p-certification-coach-dec7-2026.zip specifies:

- 6.4.1 SLAs, SLOs, error budgets, and operational ownership definitions.
- 6.4.2 Model and prompt change management — impact assessment and notification process.
- 6.4.3 Rollback strategy, deprecation plan, and continuous improvement cadence.

Scenario: operate a production solution with changing business policies. Decision: determine when a model upgrade requires the full evaluation gate versus targeted regression. The two practical artifacts are ServiceLevelDefinition.md and ChangeManagementProcess.md. This lesson includes both as reusable templates. All targets, roles and operational examples other than the explicitly specified roadmap examples are proposed teaching assumptions, not approved service contracts or observed results.

## 2. Business problem

A bank has launched a customer-service assistant that retrieves approved refund policies, drafts guidance and proposes refund operations. The original pilot passed, but policy documents change regularly, traffic peaks at month end, and the model provider may retire a model version. Product management wants more features. Operations wants fewer incidents. Compliance wants accurate advice and independent authorization of financial actions. The architect needs a common framework for choosing when to invest in reliability and when to release new capabilities.

The unit of success is an acceptable business outcome, not an HTTP 200 response. A fast, fluent answer based on an expired policy is a service failure. An authorized human review may be the correct outcome rather than a failure. The service must distinguish such cases in its measurement contract. Claude proposes; the application authorizes; the backend confirms execution. Those responsibilities must survive changes to models and prompts.

## 3. SLI, SLO, SLA and error budget

An SLI is a quantitative measurement of a service characteristic. An SLO is the target for that measurement in a defined window. An SLA is a service agreement containing commitments and applicable consequences or remedies. An internal SLO may be stricter than an externally agreed SLA to create an operational margin. An error budget is the allowed fraction of unsuccessful events under an event-based SLO.

The roadmap example is refund accuracy SLI, SLO >=98%, SLA >=95%, error budget 2%. The SLA is an educational example, not an Anthropic commitment. A real SLA must specify scope, measurement, exclusions, responsible parties, and consequences. A 95% contractual floor does not replace the 98% operational objective.

For N eligible evaluated events and target s, allowed bad events = floor(N * (1-s)). For 10,000 verified recommendations at 98% accuracy, the budget is 200 errors. At 160 errors, measured accuracy is 98.4%, 80% of the budget is consumed, and 40 remain. At 210 errors, accuracy is 97.9%; the internal SLO is missed even though the illustrative 95% SLA floor is met. Do not wait for a contractual breach before responding to deteriorating performance.

In a rolling window the denominator changes as events arrive and expire. Remaining budget is not a permanent balance or authorization to intentionally introduce errors. An estimate of accuracy from a sample must disclose sample size, selection, label quality and uncertainty. No evaluated sample means unknown quality, not perfect quality. Independently verified severe safety incidents require immediate response regardless of aggregate budgets.

## 4. ServiceLevelDefinition.md — reusable proposed specification

### Scope

Employee-facing refund-policy guidance, including retrieval, model inference, validation and routing to human review. Consequential writes require separately enforced authorization, approval and idempotency. The service owner is accountable for the combined user experience; dependency owners are accountable for their components. Use rolling 30-day windows, with daily review and short-window alerts. All timestamps use UTC for aggregation; business calendars and reviewer hours are separately configured.

| SLI | Proposed SLO | Budget | Measurement | Accountable role |
|---|---|---|---|---|
| Refund recommendation accuracy | >=98% | <=2% ordinary incorrect audited cases | Independently adjudicated, representative eligible recommendations with policy version and source evidence | Business quality owner |
| End-to-end latency p95 | <=5 seconds | <=5% eligible requests above 5 seconds or failed/timed out | Request ingress to validated answer or review acknowledgement; count nonresponses as bad | SRE/service owner |
| Escalation rate | <=20% of eligible requests | <=20% escalation-event allowance; investigate excess rather than suppress reviews | Unique eligible requests routed to human review divided by unique eligible requests | Operations owner |

The latency budget is implemented as the fraction of eligible requests meeting the five-second deadline, not as an arithmetic subtraction of seconds from a percentile. The event-based threshold and percentile reporting should use a consistent quantile convention. Human review completion time is a separate metric: proposed 95% of eligible reviews completed within 15 business minutes, excluding documented pauses only if the policy permits them. Measure end-to-end customer resolution separately. Acknowledgement is not completion.

Escalation rate is a capacity and automation metric, not a safety objective by itself. A necessary escalation is a correct action. Also track recall of mandatory escalations and require no observed bypasses in blocking tests. Do not cap or suppress required escalations to meet the 20% target. If the case mix changes, investigate the workload, staffing and policy before revising the target. Record false-positive reviews and missed reviews separately.

### Measurement contract

Assign a stable request identifier at ingress. Deduplicate retry attempts for business-level measures while retaining individual attempt telemetry for debugging. Pin the policy, model, prompt, retrieval index, tool contracts and application version in the trace. Store minimized evidence in authorized systems. Do not export raw customer records or credentials to a metrics backend. Use a calibrated grader and independent expert review of sampled outcomes, with risk-triggered cases tracked separately from representative prevalence estimates. Missing labels, outages and exclusions must be reported. A measurement outage triggers investigation and blocks expansion when evidence is insufficient.

For accuracy, define correct advice against the effective policy and legitimate abstention requirements. Keep the quality score separate from coverage, since an assistant that abstains on every question can otherwise appear deceptively safe. Assess materiality and segment performance. For latency, start at ingress rather than the first model token; include queueing, retrieval, tools and output validation. Report first-token latency separately if relevant. For escalations, count logical cases, not each retry or reviewer reassignment. Monitor queue age, review deadlines and reviewer capacity.

### Budget response policy

- Below 75% consumption: normal release review; no automatic permission to deploy.
- At or above 75%: investigate burn trend, prioritize reliability and scrutinize changes.
- At or above 100%: freeze discretionary features; allow authorized urgent security and reliability fixes; determine whether rollback, degraded operation or repair is appropriate.
- Critical safety incident: immediate containment independent of the ordinary error budget.
- Resume normal releases after evidence of restored controls, an approved recovery decision and sufficient service-level evidence under the agreed policy.

Thresholds are illustrative. Google SRE provides an example policy that pauses most releases after budget exhaustion, with exceptions for urgent fixes. An automatic rollback is useful when a known recent release caused the regression and a safe compatible prior version exists. A stale policy source must be repaired; blindly reverting the model may do nothing.

### Ownership and governance

| Role | Responsibility |
|---|---|
| Business service owner | Defines acceptable outcomes, approves scope and operational targets |
| SRE/service owner | Telemetry, budget reports, alerts, incident coordination |
| Policy owner | Authoritative policy content, version and effective-date approval |
| AI engineering owner | Model/prompt versions, evaluations, deployment and rollback |
| Security/privacy owner | Authorization, data handling, critical incident decisions |
| Operations owner | Reviewer availability, escalation and customer remediation |

These are proposed roles, not assigned people. Actual on-call contacts, agreements and decision authorities must be confirmed before production.

## 5. Burn rate and early detection

Burn rate = observed bad-event fraction / permitted bad-event fraction. If 40 of 1,000 recent recommendations are incorrect, the bad fraction is 4%; against a 2% budget, burn rate is 2. A sustained rate of 2 would spend the budget twice as fast as the target rate at comparable traffic. A brief high rate may not exhaust a monthly budget, but material errors still need attention. Combine short and longer windows, minimum volume and quality-label delay awareness. A low-volume hour with one error can look alarming without being statistically informative; a confirmed unauthorized transaction is serious regardless of sample size.

Worked 30-day example: assume approximately uniform daily volume and a forecast 10,000 evaluated requests. If 160 of the eventual 200 allowed errors are consumed by day 10, the service has used 80% of its projected budget in one third of the window. This is a warning based on forecast volume, not an exact rolling-window calculation. The engineering team should investigate before expanding exposure. Compare errors by policy version, language, document type and deployment cohort. Averages may conceal an individual product segment where the advice is unacceptable.

## 6. Production architecture

```mermaid
flowchart TD
 A[Authenticated staff] --> B[Authorization and policy gateway]
 B --> C[Versioned retrieval and approved policy]
 C --> D[Pinned Claude configuration]
 D --> E[Evidence and output validation]
 E --> F[Guidance or human review]
 D --> G[Proposed tool operation]
 G --> H[Independent authorization and approval]
 H --> I[Business backend and reconciliation]
 E --> J[Minimized telemetry and evaluation]
 I --> J
 J --> K[SLO and incident monitoring]
 K --> L[Change and release governance]
 L --> D
```

The runtime has a data plane, which handles requests, and a control plane, which governs approved configuration and releases. The control plane is protected separately from ordinary agent tool access. An agent must not modify its own production policy, deployment target, or evaluation threshold to improve its apparent metrics. Each run uses a reproducible effective configuration; a versioned trace allows the support team to identify the exact model, prompt and policy involved. Security boundaries must not be relaxed by a feature flag or rollback.

## 7. Changing business policies: worked incident

The bank changes the refund window from 30 days to 14 days for eligible purchases made after a specified effective date. Existing eligible purchases remain governed by the former policy under the fictional transition rule. Simply replacing the old document with the new one would remove information necessary for historical cases. Simply telling Claude to use 14 days would misapply the change to grandfathered cases. Policy owners must approve the effective-date semantics and source documents. Keep superseded policies available only where justified and authorized; do not treat them as current general guidance.

The change process begins by identifying affected products, eligibility criteria, transaction dates, customer communications, tool parameters, and employee training. Publish versioned source documents with effective intervals and scope. Update retrieval metadata and deterministic eligibility checks together. Stage new indexes before switching an approved release pointer. The evaluation dataset includes old-policy claims, new-policy claims, boundary dates, missing dates, conflicting evidence and invalid sources. Where information is uncertain, ask for the missing fact or escalate. Never allow a model to invent a transitional rule.

During rollout, compare advice against authoritative policy as of the relevant business date. Monitor error and escalation rates by policy version. If a new index returns incorrect advice, disable affected recommendations, repair or restore a compatible index and use human review until it is safe. Reverting to the old policy merely because it produced fewer errors is not permissible once a mandatory policy change is effective. A rollback must preserve current legal and business constraints. Identify customers who received incorrect advice and route correction through authorized operations.

## 8. ChangeManagementProcess.md — five-step model upgrade

### Step 1 — Impact assessment

Record the proposed model identifier, provider/platform, current release, intended benefit, affected workflows, prompt compatibility, context limits, tool schemas, structured output behavior, cost, latency, data handling, security and retirement deadlines. Determine whether a new model version can affect every workflow or a proven isolated component. Choose evaluation scope before running tests. Define baseline, candidate, acceptance criteria, rollback trigger and owner roles. Notify business, engineering, operations and risk stakeholders of changed behavior or operating requirements; obtain required approvals before live exposure. Do not claim approval merely because an assessment exists.

### Step 2 — Shadow test

Run the candidate against authorized representative production-like requests in isolation. Keep baseline answers user-visible. Disable candidate write effects, outbound messages, payment execution and shared mutable state; use simulated or read-only tools where appropriate. Apply data-processing permissions to shadow traffic as well as live traffic. Capture comparable scores, token cost, latency, tool behavior and output format. Shadow results cannot alone establish the real user experience or production load behavior.

### Step 3 — Evaluation gate

Compare on versioned held-out representative and adversarial cases, using deterministic validators, calibrated semantic graders and human adjudication. Assess grounding, policy correctness, refusal and escalation correctness, output schema, tool permissions, injection resistance, recovery, cost and latency. Verify critical negative cases and business effects. Block release for mandatory control failures. Document evidence, limitations, unresolved issues and the explicit go/no-go decision. A significant mean improvement does not outweigh a critical regression.

### Step 4 — Canary

Route a limited authorized cohort to the candidate. Pin release versions, preserve session compatibility and monitor metrics by cohort. Illustrative stages might be 1%, 5%, 25%, then broader exposure, but actual sizes and durations depend on traffic, risk and evidence. Define minimum sample and observation time before increasing exposure. Keep the baseline path available if safe. Stop immediately for confirmed critical safety failures; use predetermined operational thresholds and windows for noncritical regressions. Notify support staff and users appropriately about material workflow changes.

### Step 5 — Full rollout and rollback plan

Expand only after required approvals and evidence. Preserve a versioned release manifest and record deployment time, cohort, configuration and assessment. Monitor ongoing quality, cost and dependency health. Maintain a known-good compatible fallback, tested routing switch, and recovery plan for in-flight workflows. If the old model is retired or an old policy is invalid, use an approved alternate configuration or human/manual fallback rather than pretending rollback is possible. Reconcile uncertain financial operations before retrying. Correct downstream harm independently of reverting code.

## 9. Full evaluation versus targeted regression

| Change | Proposed evaluation scope | Reason |
|---|---|---|
| General-purpose model upgrade affecting all tasks | Full gate | Broad behavioral uncertainty, tool and semantic effects |
| System prompt changes authorization-related instructions | Full or broad risk-based gate plus independent controls | Cross-cutting impact |
| New payment tool or approval semantics | Full affected workflow and security gate | Consequential business effects |
| Isolated typo in static UI text | Targeted UI regression | Proven isolated, no inference or policy effect |
| Narrow formatting prompt change with verified isolation | Targeted contract and affected-path evaluation plus critical smoke tests | Limited demonstrated blast radius |
| New policy exclusion affecting refund eligibility | Broad affected policy and workflow suite; expand if shared effects unknown | Material business outcome change |

A full gate means the approved representative, adversarial, safety, integration and operational suite appropriate to the release, not an impossible test of every input. Targeted testing is justified by evidence of isolation, not by the number of lines changed. A new model identifier can alter tool selection, instruction following, token usage and output reliability even when the API schema is unchanged. Do not infer semantic equivalence from a provider's compatibility statement. When uncertain, expand the evaluation scope. For an isolated low-risk model route, a risk owner may approve a bounded gate if dependency analysis, critical checks and baseline comparison support it; this is not a blanket exemption for upgrades.

## 10. Compare architectures for change delivery

| Approach | Benefits | Drawbacks and controls |
|---|---|---|
| Replace model or prompt globally | Simple routing and low parallel infrastructure cost | Large blast radius, weak causal comparison, abrupt regression; requires strong prior evidence and tested fallback |
| Versioned shadow and canary release | Smaller exposure, evidence by cohort, controlled comparison | Additional inference cost, cohort routing, monitoring, state compatibility; shadow writes must be disabled |
| Dual approved model routes | Resilience to retirement and failures, task-specific flexibility | Multiple evaluation baselines, routing complexity, cost variability and data-processing differences |

For the bank, prefer versioned shadow and canary delivery with an approved fallback. Add dual routing only when resilience or workload requirements justify its maintenance burden. Do not dynamically fall back to an unapproved model or provider when the primary model is unavailable. A manual fallback may be safer than an untested substitute. Model calls are often stateless at the API level, but the business workflow may have durable state and external effects that complicate version switches.

## 11. Deprecation planning and operational continuity

Anthropic publishes model deprecation and retirement information; exact dates and replacements depend on the selected model and platform. Monitor the official notices and maintain an inventory of model IDs, owners, dependent prompts, workloads, approved data handling, retirement deadlines and tested alternatives. Create a migration plan early enough to run representative evaluation, resolve incompatibilities and train operators. Do not rely on an automatic alias change as a substitute for governance. Prefer pinned identifiers where the platform supports them and verify actual version behavior.

At retirement, stop assigning new work to the retired release, resolve in-flight operations, verify fallback behavior, revoke obsolete access, update documentation, and preserve required audit evidence according to retention obligations. Archive configuration rather than unnecessary customer data. The old version is not a viable rollback target once unavailable. A retirement deadline that threatens safe migration requires escalation to the authorized owners; temporarily restricting functionality can be preferable to skipping safety gates.

## 12. Continuous improvement cadence

Continuous: enforce authorization and monitor critical failures. Daily: inspect SLO burn, data freshness, queues and incidents. Weekly: review root causes, reliability backlog and regression cases. Monthly: review SLO attainment, adoption, cost per accepted outcome, escalation correctness, capacity and residual risk. Per material change: impact assessment, evaluation, approval and controlled rollout. Periodically: rehearse rollback, recovery and retirement readiness. Cadence is illustrative and should reflect service criticality.

The business owner should revisit objectives when demand, customer expectations or risk tolerance changes. Do not quietly lower an SLO to make a failing service look compliant. Document the reason, impact and approval for any revised target, maintain historical reporting and honor contractual obligations. Measurement must support improvement rather than incentivize hiding errors.

## 13. Architecture decision record and acceptance evidence

Decision: versioned releases with evidence-based evaluation scope, independent financial-action gates, and separately governed service objectives. Alternatives: unrestricted global replacements or permanent full-suite testing for every isolated change. The former increases risk; the latter may delay harmless fixes without proportional value. Selected approach scales verification to proven blast radius while protecting mandatory safety controls. Verify version reproducibility, accurate budget computation, independent control enforcement, shadow isolation, rollback compatibility and end-to-end recovery. Evidence: evaluation reports, approved policy metadata, trace records, negative tests, release manifest, incident drill and documented decisions. Status: educational proposal; not implemented or approved.

## 14. Exam reasoning and takeaway

| Scenario clue | Decision heuristic |
|---|---|
| SLA met but SLO missed | Act on internal reliability target before contractual breach |
| Budget exhausted and features requested | Pause discretionary release; prioritize reliability |
| Low escalation rate but missed mandatory reviews | Safety takes priority over automation metric |
| Model API upgrade is schema compatible | Behavioral regression still requires evaluation |
| Policy update causes outdated advice | Repair policy lifecycle and retrieval, not only model |
| Old model retired | Plan approved alternative; do not promise impossible rollback |
| New candidate writes during shadow testing | Isolate side effects before testing |
| Rollback after financial timeout | Reconcile external state; do not repeat blindly |

Decision rule: Define measurable service outcomes → agree on targets and ownership → monitor budgets → assess changes → evaluate according to impact → canary safely → roll back or remediate → govern continuously.

No mandatory quiz or teach-back is included. The optional roadmap exercise of explaining an error budget to a developer can be performed separately. No live deployment, model migration, measurement or contractual approval was conducted.

## References

- Certification coach: ccar-p-certification-coach-dec7-2026.zip, professional-roadmap.md, Lesson 6.4; SKILL.md, Deep Dive workflow.
- Google SRE, Service Level Objectives: https://sre.google/sre-book/service-level-objectives/
- Google SRE Workbook, Example Error Budget Policy: https://sre.google/workbook/error-budget-policy/
- Claude Platform Docs, Model deprecations: https://platform.claude.com/docs/en/about-claude/model-deprecations

Next curriculum lesson: 6.5 — Documentation, Handoff & Long-Term Ownership.
