---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Executive decision brief — Banking customer-service assistant
Status: proposed educational scenario; no authorization recorded.

**Decision requested:** Endorse workflow-first architecture as a direction for remediation and controlled offline validation. Do not authorize the current candidate for live use.

## Situation
Illustrative baseline: 10,000 monthly inquiries, 10 minutes of active handling per inquiry, $36/hour loaded labor. Target 7 minutes, material correctness >=98%, P95 answer latency <=5s and incremental monthly OPEX <=$6,000. Financial execution remains separately authorized.

## Complication
Manual work consumes capacity; unrestricted autonomy introduces confidentiality, correctness and financial risks. Lab 07 computed 96% baseline and 98% candidate exact disposition accuracy on synthetic fixtures, with one candidate disclosure. Lab 08 executed 19 tests (16 ordinary passes, 3 expected failures): unknown citations, classifier timeout handling and sensitive citation fields. Neither demonstrates real production performance.

## Question
How can the bank improve productivity without sacrificing confidentiality, financial authority or reliable service?

## Answer
Use workflow-first, permission-aware RAG, selective evaluated models, scoped read-only tools, bounded reliability controls and independent validation. Escalate exceptions to employees. Defer bounded investigation agents until incremental value is evidenced. At full eligible use, 500 hours/month could be freed; $18,000 gross labor-equivalent value less $6,000 OPEX = $12,000 modeled monthly net benefit. Not cash savings; implementation costs, adoption, review and rework need validation.

**NO-GO for current candidate.** Request remediation and comparative offline validation only; live pilot requires separate authorization after security, evaluation, operational and privacy gates pass. No actual stakeholder approval or named owner is asserted.
# ADR-009 — Workflow-first architecture and conditional rollout
Status: Proposed. Decision authority: to be assigned by organization.

Context: Labs 01–08 establish a fictional banking assistant requiring correctness, confidentiality and human financial authority. Lab 07 synthetic evaluation revealed one disclosure; Lab 08 reproduced three guardrail gaps.

Decision: Endorse workflow-first bounded RAG as the proposed target, with independently enforced retrieval and tool permissions, approved model routing, evidence validation, human escalation, bounded retries and protected telemetry. Financial execution is separate. Hold current candidate from production. Allow only separately authorized remediation and offline verification.

Alternatives: conventional search (simplest baseline); fixed AI-assisted workflow (recommended candidate); risk-routed hybrid (defer pending evidence of complex-case benefit); unrestricted autonomous financial agent (excluded by mandatory constraint).

Consequences: predictable execution and reduced autonomy; additional IAM, retrieval, evaluation, audit and operational maintenance; complex cases may need human investigation.

Residual risks: unauthorized information flow, stale ACLs, unsupported citations, classifier failures, sensitive metadata, human-review overload, dependency failures. Forecast risk ratings are not verified effectiveness.

Evidence required: independently reviewed labels and held-out cases, live correctness and latency, actual cost, adversarial tests, entitlement/cache/egress verification, recovery drills, review capacity and approved processing arrangements.

Reconsider if conventional search achieves comparable outcomes at lower total cost, or bounded agents demonstrate incremental complex-case benefit under mandatory constraints. Review following material change or incident. No approval recorded.
# Phased rollout — Proposed
Adapted from Lesson 6.3 cohorts and durations; no actual dates or approvals. The stricter Lab 01 banking targets apply before live exposure; this intentionally differs from the lower early-stage quality floors of the original teaching example.

| Stage | Users | Planning duration | Exit evidence |
|---|---:|---|---|
| Offline remediation | 0 | TBD | Fix disclosure root cause and three reproduced gaps; independent security and quality regression, approved processing, actual latency/cost evidence, recovery rehearsal |
| Internal alpha | 5 | 2 weeks | Controlled read-only scope; validated controls, usability, reviewer capacity, no critical violations, measured quality and latency |
| Limited pilot | 50 | 4 weeks | Representative outcomes, adoption and feedback, review capacity, no critical violations, sustained quality and latency |
| Regional rollout | 1,000 | 4 weeks | Representative load, subgroup evaluation, recovery drills, measured cost and handling time |
| Full production | TBD | Ongoing | Accountable authorization, continuing evaluation and all service targets |

Every live phase requires mandatory security coverage, zero observed critical violations, independently assessed material correctness >=98%, P95 <=5s under applicable workload, approved scope and demonstrated containment. Sample sizes and uncertainty must be justified; no observed failures does not prove safety. Operating-cost ceiling $6,000/month incremental and 7-minute handling-time target assessed with representative usage and realistic projected/full-scale costs before expansion. If evidence is inadequate, hold. Time elapsed is not approval. Proposed roles: business owner, security/privacy, service owner, engineering, operations and release authority; actual assignments pending.

Rollback: freeze expansion, disable affected capability server-side, preserve minimized evidence, route users to approved manual process, reconcile external effects, investigate exposure, remediate, retest and authorize restoration. Do not assume rollback undoes disclosure. Never restore a known unsafe baseline. Critical failure triggers immediate containment; noncritical breaches follow approved windows. Feedback loop: capture trace-linked feedback, adjudicate labels, prioritize defects, regression-test and review gate evidence.
# Five-minute verbal brief — rehearsal script
Target timings are illustrative; no recording or timed delivery performed.

## 0:00–0:45 — Decision
We seek endorsement of a workflow-first assistant and permission to conduct remediation and controlled offline validation. We are not requesting production release. The bank wants to reduce employee handling time while maintaining customer confidentiality and financial authority.

## 0:45–1:30 — Value
Our planning baseline is ten thousand monthly cases at ten minutes each. Reducing active staff effort to seven minutes could free five hundred hours a month at full adoption. At thirty-six dollars per hour this is eighteen thousand dollars of labor-equivalent value; subtract six thousand dollars incremental operating cost and the modeled net is twelve thousand. This is not measured cash savings. We need to validate workload, adoption, review overhead and implementation cost.

## 1:30–2:30 — Architecture
Routine tasks follow application-defined workflows. Claude interprets authorized evidence and drafts recommendations. Retrieval is restricted by current permissions. A separate tool policy gateway enforces approved read-only capabilities. Model routing and context selection target cost efficiency. Bounded retries, safe degradation and audit support operational reliability. Financial decisions and execution remain in the existing authorized process. Conventional search remains a viable baseline; dynamic investigation is deferred until evidence demonstrates value.

## 2:30–3:30 — Evidence and risks
Our offline synthetic evaluation scored the candidate at ninety-eight percent versus ninety-six percent for the baseline, but identified one simulated unauthorized disclosure. Local guardrail testing produced sixteen ordinary passes and three expected failures: unknown citations, classifier timeout handling and sensitive data in citation metadata. These are real local test findings, not live Claude metrics. No model quality, actual cost, real identity integration or production security claims are established. The current candidate is no-go.

## 3:30–4:30 — Delivery
First investigate and fix the disclosure path and guardrail defects. Verify through independent adversarial and regression tests and collect representative live evaluation evidence in an approved nonproduction setting. Only then seek separate authorization for five-user alpha, fifty-user pilot and one-thousand-user regional rollout. Each phase requires evidence, review capacity, recovery readiness and explicit authorization; elapsed time is not a release gate. Critical violations trigger containment and manual fallback.

## 4:30–5:00 — Ask
Endorse the proposed direction, assign accountable roles, confirm business targets and authorize scoped remediation and offline validation. Defer live access until the evidence supports it. If the simpler baseline delivers equivalent business outcomes at lower cost, choose it. The objective is safe measurable service improvement, not maximum AI autonomy.

## Replay critique guide
Check whether the decision is clear in the opening and close; numbers are labeled forecasts or fixture results; critical failures are prominent; alternatives are fair; risk owners and release gates are explicit; timing fits five minutes. This is a script-level critique checklist, not a review of a recording.
# Architecture review record — simulation
No meeting, recording, approval or actual owner assignment occurred.

| Decision | Proposed disposition | Rationale |
|---|---|---|
| Architecture direction | Endorse for validation | Workflow-first meets known scope with less complexity |
| Current release | NO-GO | Synthetic disclosure regression; three reproduced gaps; missing live evidence |
| Remediation and offline validation | Request authorization | Requires approved resources and data handling |
| Live alpha or pilot | Deferred | Mandatory evidence and accountable approval outstanding |
| Autonomous financial execution | Excluded | Violates stated business constraint |

Open actions (roles proposed; owners and dates TBD): investigate disclosure (security/data engineering); fix citation and classifier gaps (application engineering); verify regression/held-out data (evaluation); confirm OPEX and benefits (finance/business); verify containment and support readiness (SRE); confirm processing policy (privacy/security); record accountable release decision (release owner).

---
# Study guide and architecture review walkthrough

## Roadmap and learning objectives
The original December 7 professional roadmap specifies Lab 09 Stakeholder Architecture Review: executive briefing + ADR + phased rollout; deliver a live five-minute verbal brief, record it and critique the replay. This worked example provides written artifacts and rehearsal script, not a live recording. It applies Lessons 1.5, 1.6 and 6.1–6.5, plus Labs 01–08.

## First principles
Architecture review is a decision process, not a diagram presentation. Separate architectural endorsement, funding authorization, pilot approval, and production promotion. Each needs appropriate evidence and authority. Explain the same facts at executive (outcomes and risk), architecture (components and tradeoffs), and engineering (contracts and verification) levels. SCQA organizes the decision brief: situation, complication, question, answer. Never change facts to suit an audience.

## Stakeholder concerns and proposed authority
Sponsor: value and funding. Business owner: policy correctness and customer outcomes. Architect: suitability and alternatives. Security/privacy: mandatory controls, data handling and residual risk. Finance: total cost and measured benefits. Operations: containment, monitoring and recovery. Employees: usability, review effort, contestability. Release authority: exact version and scope promotion. Roles are proposed, not actual assignments. Security cannot be overruled by a weighted score or schedule pressure.

## Reference architecture
```mermaid
flowchart TD
 U[Employee] --> I[Trusted identity]
 I --> W[Workflow router]
 W --> R[Permission-aware retrieval]
 W --> T[Scoped read-only gateway]
 R --> E[Context and egress checks]
 T --> E
 E --> M[Approved model]
 M --> V[Evidence and output validation]
 V -->|Supported| A[Employee guidance]
 V -->|Uncertain| H[Human review]
 H --> F[Separate authorized financial workflow]
 I --> O[Protected telemetry]
 V --> O
```
Independent authorization, bounded deadlines and retries, and audit apply at appropriate boundaries. Model-generated recommendations do not confer financial authority.

## Evidence synthesis
Lab 01: fictional targets. Lab 02: local mock workflow and agent benchmark, not live inference. Lab 03: word counts and cost proxies, not billed model usage. Lab 04: 12 local gateway tests, not protocol or model testing. Lab 05: 12 local lexical retrieval tests, not vector-store isolation assurance. Lab 06: 16 local reliability tests, not infrastructure chaos testing. Lab 07: 98% candidate vs 96% baseline exact disposition accuracy; one simulated disclosure; 3.14s vs 4.14s fixture P95. Lab 08: 16 ordinary passes and 3 expected failures. No production approval follows from these results. Expected failures expose gaps, not satisfied requirements. Distinguish forecast, measured local behavior, synthetic result, and unverified production claims.

## Business economics and alternatives
Capacity freed = monthly eligible cases × effective adoption × net minutes saved / 60. Gross labor-equivalent value = capacity × loaded hourly cost. Net value = gross less incremental OPEX. Full adoption yields 500 hours and $12,000 monthly modeled net; 60% adoption yields 300 hours and $4,800 net. Break-even adoption = 6000/18000 = one third under fixed assumptions. With an added illustrative $60,000 initial investment, simple capacity-value payback at 60% adoption is 12.5 months; not cash-flow payback. Validate adoption, review effort, rework, training, costs and representative outcomes. No financial benefit may offset mandatory control failure. Conventional search is a credible baseline, bounded workflow is proposed, hybrid is deferred, unrestricted financial execution excluded. Lesson 6.2's hybrid comparison is refined by later workflow-first findings.

## Gate design and remediation
Hold production. Investigate the disclosure path rather than assume its root cause. Remediate unknown citation membership, classifier failure contract and sensitive metadata validation. Test both previously failing and fresh held-out cases. Establish independent security, semantic quality, latency, cost, approved processing and operational evidence. Set minimum sample sizes, confidence and risk slices before evaluation. Shadow traffic must be approved and side-effect-free; no live exposure until authorization. Do not change thresholds post hoc. A scope-reduced pilot needs its own assessment. If critical failure occurs, contain immediately; restrict affected capability, route to manual, preserve evidence, reconcile external effects, and require restoration authorization. Rollback cannot undo disclosure.

## Simulated board questions and defensible answers
| Question | Answer |
|---|---|
| Why not use an agent for everything? | Predictable routine tasks do not require open-ended autonomy; evaluate incremental complex-case benefit separately. |
| Why block a 98% candidate? | That is fixture disposition accuracy, not live correctness, and one disclosure violates an independent gate. |
| Can we approve a small pilot today? | No; reduced population does not remove mandatory controls. Offline remediation is the requested decision. |
| What is ROI? | Modeled labor-equivalent value, not verified savings. Validate adoption, full costs, quality and rework. |
| Who owns failures? | Proposed service, security, business and operations roles need actual accountable assignment. |
| Can we roll back to baseline? | Only to a compatible verified-safe configuration; otherwise disable and use manual fallback. |
| When will it launch? | Planning cohorts have illustrative durations; actual dates depend on evidence and authorization. |

## Acceptance and decision record
Board should distinguish endorsement of direction from launch approval. Record exact scope, release/model/prompt/retrieval/tool versions, evidence, assumptions, outstanding gaps, dissent, decision authority, conditions and review trigger. No fabricated signatures. Remediation is prioritized by risk and dependencies, not invented dates. The current case remains NO-GO. See separate ReviewRecord.md in the kit.

## Worked reflection and exam reasoning
Initial misconception: stakeholder review is selling a technical solution. Correction: enable informed decisions, including rejection. High accuracy does not override safety. Cost estimates are not measured value. A pilot is not an exception to mandatory controls. A timeline is not approval. A technical ADR is not a release signature. Tailor level of detail while preserving evidence. If business wants autonomous execution despite a prohibition, redesign scope or escalate to authorized governance; do not silently waive requirements. If cost and quality conflict, compare alternatives within mandatory constraints. If the board lacks evidence, request scoped validation rather than deployment. If stakeholder priorities change, revisit ADR and requirements, then reevaluate. Final rule: discover → explain value → compare alternatives → disclose evidence and uncertainty → document risk → request specific decision → gate rollout → monitor and revisit.

## Source basis and limitations
Original professional-roadmap.md in ccar-p-certification-coach-dec7-2026.zip; Lesson 6.2 ExecutiveBrief.md; Lesson 6.3 RolloutPlan.md; Lab 07 generated EvaluationReport.md; Lab 08 RedTeamResults.txt; earlier lab scenario as presented in this conversation. No external research required for this fictional worked review. No live stakeholder meeting, recording, replay critique, new tests or production evidence claimed. The written rehearsal checklist is not completion of the live depth extension.
