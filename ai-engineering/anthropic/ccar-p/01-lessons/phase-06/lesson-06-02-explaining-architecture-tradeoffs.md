---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 6.2 — Explaining Architecture Tradeoffs

Phase 6 — Stakeholder Communication & Lifecycle Management (D6 · 7%), Week 12. Deep Dive. Curriculum baseline: coach's v1.1 edition effective December 7, 2026. Educational material, not official exam questions.

## 1. Objectives and decision

- 6.2.1 Executive-friendly architecture narratives — no jargon, clear risk/value language.
- 6.2.2 Communicating quality, latency, cost and risk to non-technical audiences.
- 6.2.3 Presenting recommendations with alternatives, assumptions and open questions.

The canonical professional-roadmap.md specifies a five-minute executive defense of agentic versus deterministic architecture, an SCQA one-page brief for the customer-service agent, and the problem of communicating a recommendation the architect personally disagrees with after stakeholder input. This lesson supplies the brief and a rehearsal script; recording or performing the presentation is optional. No real stakeholder input, approval, pilot measurement or oral recording is claimed.

## 2. First principles: architecture communication is decision support

An architecture is a collection of decisions about how to satisfy requirements and constraints. An executive briefing is not a compressed implementation specification. It is a decision aid: the audience needs to understand what will improve, what could go wrong, what investment is required, what alternatives exist, and what is being requested today.

A business case defines expected outcomes and investment. A technical design specifies components and contracts. An architecture decision record (ADR) preserves the alternatives, rationale and consequences of a decision. An executive brief synthesizes these artifacts at the level needed for an accountable decision. They complement one another rather than replace one another.

Opening with “the agentic approach uses a coordinator-worker multi-agent pattern with async tool invocation” assumes the audience cares about the implementation before understanding the objective. A more useful opening is: “We recommend automating routine customer inquiries while retaining human approval for financial decisions, reducing manual workload without surrendering control over customer funds.” This states the outcome, recommended scope and control boundary. It does not guarantee a particular saving.

Translate technical mechanisms into consequences: retrieval-augmented generation means answers supported by approved documents; asynchronous invocation means independent tasks can proceed concurrently; idempotency means repeat requests do not create duplicate business effects when the required controls work; human-in-the-loop means consequential actions pause for independent approval. Do not turn these into absolute promises: an evidence-supported answer can still be wrong, concurrent operations can contend for resources, and an approval workflow can fail if identity and command binding are weak.

Distinguish fact, estimate, target, assumption, decision and open question. Facts require evidence. Estimates require a method and uncertainty. Targets are desired outcomes, not measured performance. Assumptions describe conditions under which an argument holds. Decisions require the appropriate authority. Open questions require resolution before the relevant commitment. Mixing these categories is a common cause of overpromising.

## 3. SCQA and the Pyramid Principle

Barbara Minto's Pyramid Principle organizes the main conclusion above the supporting arguments and their evidence. The Situation–Complication–Question framework helps identify the question the audience needs answered; the roadmap teaches SCQA by adding the answer explicitly.

- Situation: employees manually search policies, investigate cases and prepare responses.
- Complication: manual handling is slow, but uncontrolled automation could expose data or produce incorrect financial actions.
- Question: how can the bank improve productivity while maintaining control over its operations?
- Answer: evaluate a hybrid architecture, automating routine work using predefined procedures while allowing bounded AI investigation of complex cases and retaining approval for consequential actions.

The pyramid below the answer has three supporting arguments: business value, controlled risk, and feasible delivery. Under business value, show handling time, rework and cost per accepted outcome. Under risk, show permission boundaries, policy freshness, approval and recovery. Under delivery, show the staged evaluation plan, integration readiness and investment uncertainty. An argument should support the conclusion rather than merely list technologies.

For a busy executive, lead with the recommendation and the decision request, then use SCQA to establish context. For engineers, expand the supporting evidence into architecture diagrams and contracts. For regulators or internal assurance teams, emphasize scope, obligations, evidence and accountable decisions. The underlying facts must remain consistent across all versions.

## 4. Worked enterprise scenario

A fictional retail bank operates a customer-service desk. Routine work includes policy lookup and status questions; complex work includes contradictory records and unusual refund cases. Claude may prepare explanations or propose investigations. It must not independently approve refunds. All figures in the following sections are invented teaching assumptions, not actual bank results or Claude pricing.

The proposed workload is 10,000 cases monthly, 80% routine and 20% complex. The current mean active handling time is assumed to be 10 minutes per case. The illustrative loaded labor rate is $36 per hour. The existing workload therefore consumes approximately 1,666.7 staff hours per month, costing $60,000 in labor. This is a scenario baseline to validate, not an audited result.

The architect must compare designs against the same case population, definition of accepted outcome, and authority constraints. The comparison is invalid if one system handles only easy requests and the other handles every difficult case without adjustment. Quality must include unsupported claims, correct abstention and completed handoffs; a quick escalation is not the same as a correctly resolved case.

## 5. Architectural alternatives

### A. Predefined workflow

Application code defines the allowed sequence: authenticate, classify request, retrieve approved evidence, prepare response, validate, escalate as necessary. Claude may be used inside the workflow; predefined control flow does not imply every model output is deterministic. This design is appropriate for stable, repeated processes. Its benefits are constrained execution paths, simpler testing and more predictable operational budgets. Its drawback is limited flexibility when cases need unexpected investigation steps. Poorly designed rules can create excessive escalation and maintenance work.

### B. Bounded agentic architecture

Claude selects the next authorized investigation step based on intermediate results. The application supplies allowed read-only tools, maximum steps, deadlines and policy checks. The agent stops when evidence is sufficient, a budget is reached or a human is needed. This is suitable for open-ended investigations. It may improve complex-case resolution, but can produce variable latency, repeated tool calls, incorrect intermediate conclusions and higher verification effort. Agent autonomy does not grant business authority. A separate authorization gateway is mandatory for sensitive operations in this scenario.

### C. Hybrid architecture

A router sends routine cases to predefined workflows and complex cases to a bounded investigation path. Both paths share identity, source authorization, output validation and human-review requirements. This design aims to concentrate additional inference and orchestration cost where they are useful. Its extra risks include incorrect routing, duplicated policy logic and inconsistent fallback behavior. The router must be evaluated, uncertain cases must take an approved safe path, and common controls must not be bypassed by either branch.

```mermaid
flowchart TD
    A[Authenticated employee] --> B[Authorization and task routing]
    B -->|Routine| C[Predefined workflow]
    B -->|Complex and permitted| D[Bounded investigation]
    B -->|Uncertain or prohibited| E[Human review or deny]
    C --> F[Authorized evidence]
    D --> F
    F --> G[Response validation]
    G --> H[Staff guidance]
    G -->|Consequential proposal| I[Independent approval and authorization]
    I --> J[Execution and reconciliation]
```

In an implementation, retrieval and tool calls occur within the selected workflow, not just at the final stage of this conceptual diagram. Each call must be authorized. The model is not the authority for identity, permissions, approvals, or the final status of a transaction. The production architecture also needs data minimization, logging controls, incident handling and idempotency for consequential effects.

Anthropic's Building Effective Agents distinguishes workflows with predefined code paths from agents whose processes are dynamically directed by the model. It recommends simplicity and considering whether extra cost and latency are justified by better task performance. This is external technical guidance; the hybrid banking design is our scenario-specific synthesis.

## 6. Communicating quality, latency, cost and risk

| Dimension | Technical evidence | Executive interpretation |
|---|---|---|
| Quality | Groundedness, correct escalation, critical-error rate | Can employees rely on the guidance without unacceptable rework or harm? |
| Latency | P50/P95 API and end-to-end task times | Will customers and employees wait less? |
| Cost | Inference, tools, infrastructure, review, remediation | What does an accepted outcome cost? |
| Risk | Unauthorized action tests, privacy checks, incident scenarios | Can the bank prevent and contain harmful outcomes? |

Do not use a single aggregate score to disguise safety failures. A zero-observed-violation result on a small sample is not proof of zero future risk. Report sample sizes, severity, segments and evidence limitations. A successful API response is not equivalent to a correct business outcome. A latency percentile is a distribution statistic, not the duration of every request; API latency excludes staff verification and queueing unless those are measured explicitly.

For cost, include all incremental operating expenses and distinguish fixed costs from variable costs. Cost per accepted outcome divides the relevant total costs by accepted outcomes, not total API calls. A cheap model that causes rework can cost more overall. Include implementation, training, oversight, vendor management, security and exit costs in a full investment analysis. Do not present an illustrative inference charge as current vendor pricing.

## 7. Worked cost and benefit comparison

Use the following hypothetical inputs on the same 10,000-case monthly workload. Mean active staff time includes review and rework. Assume equivalent acceptable outcomes for this calculation only; that assumption must be tested before comparison is used for investment. The incremental monthly operating cost includes illustrative model, infrastructure and support expenses but not one-time implementation.

| Metric | Current | Predefined | Agentic | Hybrid |
|---|---:|---:|---:|---:|
| Mean staff minutes per case | 10 | 7 | 6 | 5.8 |
| Monthly labor cost | $60,000 | $42,000 | $36,000 | $34,800 |
| Incremental monthly operating cost | $0 | $3,000 | $9,000 | $5,000 |
| Modeled total monthly cost | $60,000 | $45,000 | $45,000 | $39,800 |
| Modeled monthly net benefit | $0 | $15,000 | $15,000 | $20,200 |

Hybrid labor time is 10,000 × 5.8 / 60 = 966.7 hours; modeled capacity freed is 700 hours. At $36 per hour this corresponds to $25,200 of labor-equivalent capacity, less $5,000 incremental cost = $20,200 modeled net benefit. Freed capacity is not necessarily cash savings: the bank may retain the same staff and use time for other work. Do not promise headcount reduction.

If hypothetical implementation costs $120,000, simple payback under the modeled benefit would be about 5.94 months after stable operation. This excludes ramp-up, financing, taxes and other omitted costs; it is not a discounted cash-flow analysis. If the monthly benefit were only $10,000, simple payback would be 12 months. If staff capacity cannot be redeployed into valuable work, the financial benefit may be much lower even if handling times improve.

A sensitivity analysis should vary case mix, time saved, review load, model usage and adoption. For the hybrid at the same cost assumptions, a 7-minute handling time produces $13,000 modeled monthly net benefit; a 9-minute time produces just $1,000. At approximately 9.17 minutes, the modeled labor-equivalent saving equals the $5,000 operating cost. This is why pilots should measure end-to-end time, not just model speed.

## 8. Recommendations, evidence and release constraints

Mandatory constraints filter options before any weighted scoring. In the scenario, no unauthorized financial actions, no unauthorized customer-data disclosure, and required human approval are non-negotiable controls. If a proposal fails these checks, lower cost cannot compensate. Among feasible options, stakeholders may weigh service quality, cost, complexity and implementation speed differently. Record the weights, scale anchors and evidence rather than presenting a subjective score as an objective fact.

The recommendation is to evaluate the hybrid design alongside the predefined workflow. The decision requested is approval of a controlled evaluation, not approval of full production. Proposed gates for the pilot: representative policy and investigation cases with at least 98% correct material guidance; no observed critical authorization or privacy violations in defined security tests; measured reduction of active staff handling time without increased material rework; defined operating-cost ceiling; and demonstrated fallback and rollback. The 98% example is a teaching threshold, not a certification or regulatory standard. Agree sample sizes, scoring and minimum subgroup coverage before testing. A failed critical gate blocks expansion even if quality averages are high.

Explicit assumptions: authoritative policy sources are available; identity and permissions can be enforced; case mix is approximately 80/20; employees will adopt the workflow; backend integrations support safe read operations; reviewers have capacity. Open questions: validate actual handling time and acceptance rates, confirm data-processing approval, estimate integration effort, define peak throughput, determine review service levels, and agree whether redeployed capacity creates financial value. Do not silently assume answers.

Suggested decision roles are the business sponsor for value and scope, finance for the investment assumptions, security/privacy for their delegated control decisions, operations for service readiness, and engineering for architecture evidence. These are proposed role categories, not appointed owners or actual approvals. In a real organization, verify delegated authority and risk acceptance processes.

## 9. Communicating a decision you disagree with

Suppose the architect favors a hybrid design, but stakeholder input indicates that the organization cannot operate or maintain the complex investigation path this year. An authorized sponsor chooses the simpler predefined workflow for the first release. This is a legitimate trade-off if all mandatory controls remain satisfied.

A professional response: “I originally recommended the hybrid option because it could support more complex investigations. Given the operating team's current capacity and the need for predictable support, the agreed first release is the predefined workflow. It will cover routine requests and escalate exceptions. We will revisit the investigation capability if pilot evidence shows that unresolved complex cases materially limit the business benefit.”

This wording distinguishes the original technical preference, new information, authorized decision, consequences and revisit condition. Avoid falsely claiming unanimous support, undermining the agreed decision, or hiding material uncertainty. Update the ADR, requirements traceability and stakeholder brief. Support implementation of the authorized feasible decision.

If the decision instead requires bypassing financial authorization or processing restricted data outside approved boundaries, do not present it as a normal preference compromise. Explain the violated requirement and consequence, offer compliant alternatives, and escalate through the applicable governance process. An executive preference is not a waiver of legal obligations or controls outside their delegated authority.

## 10. ExecutiveBrief.md — one-page example

The following brief is also provided as a separate Markdown artifact. Its figures are explicitly scenario estimates.

# Decision brief — Customer-service assistant

**Decision requested:** Authorize a controlled comparison of a predefined process and a hybrid AI-assisted process. Do not authorize autonomous financial decisions or full production rollout at this stage.

## Situation

Employees manually search policies and investigate customer inquiries. For planning purposes, assume 10,000 cases monthly, ten minutes of staff time per case and a loaded hourly labor cost of $36. These figures require validation.

## Complication

Manual handling consumes staff capacity. Full automation would add uncertainty, especially when customer records conflict or financial decisions are involved. Incorrect advice, confidential-data exposure and duplicate transactions could outweigh any productivity benefit.

## Question

How can we reduce routine work while preserving reliable service, customer confidentiality and control of financial decisions?

## Answer

Evaluate a hybrid approach: use predefined procedures for routine requests and limited AI-assisted investigation for complex cases. Require verified evidence, enforce employee access permissions, and retain human approval for consequential actions. The alternative is a predefined process for all cases, escalating unusual requests to employees. It is simpler to operate and remains a credible first release.

Under illustrative assumptions, the hybrid could free 700 staff hours monthly and yield $20,200 monthly labor-equivalent net benefit after $5,000 of additional operating costs. The simpler alternative yields $15,000 modeled net benefit. These are estimates, not validated savings; freed staff capacity is not automatically cash savings. Implementation cost, adoption and integration effort remain uncertain.

**Release conditions:** Demonstrate correct policy guidance on representative cases, prevent unauthorized access and actions in defined security tests, preserve human approval, verify operational recovery, and measure end-to-end handling time and total cost. Any critical control failure blocks expansion. Establish numerical thresholds and sampling plans with accountable stakeholders before testing.

**Open decisions:** Confirm the actual case mix, current handling time, approved data-processing arrangements, reviewer capacity and full implementation budget. If the hybrid fails to demonstrate sufficient additional value or cannot be operated safely, select the simpler alternative.

*Educational scenario only. No actual stakeholder approval, measured savings or production readiness is claimed.*

## 11. Five-minute verbal defense — optional rehearsal script

Use roughly one minute for each of the following sections; actual speaking time depends on pacing. This is an authored example, not a recording or observed performance.

**0:00–1:00 — Recommendation and problem.** We recommend evaluating a hybrid customer-service assistant, with a simpler predefined process as the comparison. Employees spend significant time searching and checking policies. We want to improve the speed of that work without changing who has authority to make financial decisions. Our objective is accepted, accurate customer-service outcomes rather than a greater number of automated messages. Today's request is authorization to evaluate, not to deploy at scale. The current workload and time figures are planning assumptions that we will validate with operations.

**1:00–2:00 — Alternatives.** A predefined process follows the same approved steps for routine cases. It is easier to support and provides predictable controls but may send unusual requests to employees. A more flexible AI investigation can adapt when information is missing or conflicting, at the cost of extra processing and less predictable behavior. The hybrid uses the flexible path only where the case justifies it. We will compare it with the simpler process under the same conditions. If the simpler design meets the business need, we should not pay for additional complexity.

**2:00–3:00 — Value and cost.** Our planning example assumes ten thousand monthly cases and ten minutes of staff effort per case. Reducing average staff effort to 5.8 minutes would free approximately seven hundred hours of capacity per month. At the illustrative labor rate, and after additional running costs, this represents a modeled twenty thousand two hundred dollars of monthly net benefit. This is not an audited saving and does not imply reducing staff. We must establish whether the freed capacity can be put to productive use and measure training, review, implementation and support costs. The simpler alternative may be preferable if the expected benefit of the hybrid is not realized.

**3:00–4:00 — Risks and controls.** The main risks are incorrect advice, improper access to customer data and unauthorized financial decisions. The AI will not decide who is entitled to see a record or whether a payment is allowed. The application enforces those rules independently. Important guidance must be supported by approved policies, uncertain cases go to people, and consequential actions require verified approval. The service can disable a problematic capability while preserving safe work. Before expansion we must test those controls, including failures of dependencies. A critical violation blocks rollout regardless of average accuracy.

**4:00–5:00 — Decision and caveats.** We ask for permission to conduct a limited evaluation of the alternatives, subject to confirming data-processing approval and establishing a budget. Operations and finance should validate the workload and value assumptions; security and the business owner should confirm the mandatory controls. We will measure accepted outcomes, handling time, review effort and operating costs with representative cases. If the hybrid demonstrates insufficient additional benefit, choose the simpler workflow. If neither meets the mandatory safeguards, do not expand either. The next decision should be based on documented results rather than on the promise of AI automation.

The roadmap suggests reviewing a recorded presentation for three qualities: business-language risk explanation, a credible alternative, and a clear recommendation with caveats. This lesson provides the script without imposing a rehearsal or knowledge check.

## 12. Exam reasoning and architecture decision record

| Scenario clue | Strong architectural reasoning |
|---|---|
| Executive asks why agents are needed | Explain business capability and compare simpler feasible alternatives |
| Lower API latency is reported as productivity gain | Measure end-to-end task completion, review and rework |
| High aggregate quality but failed security control | Treat mandatory control failures as blockers |
| Cost comparison excludes human review | Include total cost per accepted outcome |
| Sponsor chooses a feasible alternative to architect's preference | Explain new constraints, decision rationale and consequences fairly |
| Stakeholder asks to bypass mandatory authorization | Escalate and propose compliant alternatives |
| Forecast presented as achieved savings | Distinguish estimate, target and measured outcome |
| Executive asks for production approval before evidence exists | Request bounded evaluation with explicit gates |

ADR example: Status proposed; decision evaluate hybrid and predefined workflow; context mixed routine and complex cases with mandatory financial controls; alternatives predefined, bounded agentic and hybrid; rationale concentrate flexibility where justified while preserving consistent controls; consequences routing complexity and additional evaluation requirements; revisit if the simpler workflow meets target outcomes or hybrid operating burden exceeds its value. Evidence needed: paired representative evaluation, verified access and approval controls, cost measurement, operational recovery tests and authorized decision record. No real ADR approval is implied.

**Decision rule:** Start with the business outcome → identify the audience's decision → explain feasible alternatives → quantify value and uncertainty → disclose risk and controls → state recommendation and caveats → document agreement and revisit conditions.

## Sources and limitations

- Canonical user-supplied package: ccar-p-certification-coach-dec7-2026.zip, professional-roadmap.md, Lesson 6.2; SKILL.md, Deep Dive workflow. The roadmap determines lesson scope; examples, calculations and proposed gates are authored teaching material.
- Barbara Minto, official site: https://www.barbaraminto.com/ — Pyramid Principle and Situation–Complication–Question framework.
- Anthropic, Building Effective Agents: https://www.anthropic.com/research/building-effective-agents — workflows, agents, simplicity and tradeoffs.
- No real bank data, current API pricing, live Claude benchmark, recorded presentation, stakeholder sign-off or implementation tests are claimed. Next canonical lesson: 6.3 — Delivery Planning and Feedback Loops.
