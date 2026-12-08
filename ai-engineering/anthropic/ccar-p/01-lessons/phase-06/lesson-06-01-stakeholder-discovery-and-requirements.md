---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 6.1 — Stakeholder Discovery and Requirements

Phase 6 — Stakeholder Communication & Lifecycle Management (D6 · 7%), Week 12. Deep Dive. Curriculum baseline: coach's v1.1 edition, effective December 7, 2026. This is educational material, not official exam content.

## 1. Objectives and architectural decision

- 6.1.1 Structured discovery interviews for business and technical stakeholders.
- 6.1.2 Stakeholder mapping: decision-makers, approvers, impacted users and risk owners.
- 6.1.3 Priorities, constraints and success criteria, documented and agreed.

Scenario: a public-sector knowledge assistant. The central decision is how a hidden constraint changes the architecture. All people, measurements, proposed thresholds and interview responses below are fictional. No stakeholder approval or live Claude interview is claimed.

## 2. First principles

A business need describes a problem or desired outcome; a requirement specifies a capability or measurable property; a constraint limits possible solutions; a design decision chooses an implementation under those constraints. Keep these separate. “Use an agent” is a design suggestion, not a user need. “Reduce the time needed to locate an applicable policy” is an outcome. “Show the effective date of the source” is a functional requirement. “Restricted documents must remain within an approved processing boundary” is a constraint.

Discover the current process before describing the future one. Observe real work, ask about recent incidents, measure waiting versus active effort, and examine workarounds. A manager's account of a process may differ from what frontline employees do. A stakeholder request is evidence of a preference, not proof that a particular implementation is necessary.

Jobs-to-be-Done (JTBD) focuses on the progress a person seeks in specific circumstances. For a public-sector employee, the job might be: when a citizen asks an unusual eligibility question, find authoritative guidance quickly enough to provide a correct answer without disclosing confidential records. This framing captures circumstances, functional outcome, and confidence/accountability needs. The Christensen Institute explains the theory in terms of progress within circumstances. GOV.UK's service manual similarly emphasizes understanding users and the problem before building. Anthropic recommends simple solutions first, increasing agentic complexity only when justified.

A successful discovery may recommend conventional search, policy cleanup, a human workflow, an AI assistant or no new service. That is not a failed discovery: it is avoidance of unnecessary investment.

## 3. Discovery method

Before interviews, gather existing policies, workflow diagrams, access rules, incident records, service metrics, integration inventories and procurement constraints. Treat restricted documents according to approved handling rules; do not upload them to an unapproved model simply to analyze requirements.

Interview decision-makers and frontline staff separately when appropriate, then reconcile accounts in a joint workshop. Ask for concrete examples, observe current work, distinguish verified facts from reported estimates, and record unresolved questions. Avoid leading questions such as “Would an AI chatbot save you time?” Ask “Walk me through the last case that took longer than expected.”

After interviews, synthesize themes, map current and target processes, identify assumptions, formulate measurable requirements, compare feasible designs, and seek explicit sign-off from the authorized roles. Maintain a versioned decision log. A workshop consensus is not necessarily formal approval.

### DiscoveryInterview.md — reusable template (20 questions)

Record interview date, participant role, scope, evidence references, assumptions, follow-up owner and decision status. The following are discovery prompts for a project team, not a learner quiz.

| ID | Question | Evidence or decision sought |
|---|---|---|
| Q01 | What public-service outcome must improve, and why now? | Business objective |
| Q02 | Walk through a recent representative inquiry from start to finish. | Current workflow |
| Q03 | Where do employees spend time, wait or repeat work? | Bottlenecks and baseline |
| Q04 | What workaround is used when information cannot be found? | Hidden needs |
| Q05 | How many inquiries occur, how often, and at what peak periods? | Volume and capacity |
| Q06 | Which users, languages and accessibility needs must be supported? | User coverage |
| Q07 | Which tasks should the assistant perform, and which remain human decisions? | Scope and authority |
| Q08 | Which policy repositories and business systems are authoritative? | Integration and truth sources |
| Q09 | Who owns content updates, effective dates and conflict resolution? | Data stewardship |
| Q10 | What identities, permissions and data classifications exist? | Access boundaries |
| Q11 | Which processing locations, providers and services are approved for each class? | Deployment feasibility |
| Q12 | What privacy, retention, audit and procurement obligations apply? | Compliance constraints |
| Q13 | What errors are unacceptable, and who could be harmed? | Risk tolerance |
| Q14 | When must a response abstain or escalate to a human? | Review policy |
| Q15 | What happens when sources or integrations are unavailable? | Resilience requirements |
| Q16 | How do you measure today's task time, quality and rework? | Comparable baseline |
| Q17 | What measurable outcomes would justify the pilot and production release? | Acceptance criteria |
| Q18 | What budget, staffing and delivery constraints apply? | Feasibility and sequencing |
| Q19 | Who else is affected, owns risk, or can approve or block deployment? | Stakeholder map |
| Q20 | Which assumptions are uncertain and what evidence would change your decision? | Validation plan |

Follow up on ambiguous answers: identify a recent example, ask how often it occurs, request available records, and determine who can confirm the requirement. Do not let a highly influential stakeholder substitute for all affected users.

## 4. Worked interview: fictional public-sector CTO

The following is a simulated dialogue authored for this lesson, not a live Claude API session or a real interview.

Architect: What outcome matters most?
CTO: Staff spend too long finding eligibility policies. We want faster, consistent advice, not automated eligibility decisions.
Architect: Describe the current workflow.
CTO: Staff search a portal, inspect multiple policy PDFs and ask a supervisor when uncertain. The reported median lookup time is six minutes, but we have not independently verified it.
Architect: Which repositories are authoritative?
CTO: The policy office publishes approved versions in a document management system. A legacy shared drive contains drafts and copies; those are not authoritative.
Architect: Who uses the system and how much?
CTO: Assume 300 employees and 2,000 daily inquiries for planning. Confirm concurrency and peak demand using service logs. Some staff use screen readers and some need multilingual content.
Architect: What errors are intolerable?
CTO: Unauthorized disclosure, invented eligibility rules and misleading claims of approval. A specialist decides complex cases.
Architect: Can we index all documents or send retrieved text to the external Claude endpoint?
CTO: No. The external service is approved only for published public guidance in this scenario. Internal operational procedures and citizen records cannot be processed there. Even embeddings and diagnostic exports are subject to classification review.
Architect: Can staff paste citizen data into the public assistant?
CTO: That must be prevented through intake design and data controls. If free-text classification cannot reliably enforce the restriction, use an approved internal route or constrained inputs instead.
Architect: What happens if the policy is unavailable or contradictory?
CTO: Show uncertainty and route the case to a specialist. Never invent a policy or fall back to a draft.
Architect: What counts as success?
CTO: Propose a median task time of three minutes or less, with no deterioration in material policy correctness, and no observed prohibited disclosures in designated security tests. All targets need agreement with the service owner and risk approvers.
Architect: What budget and timeline are committed?
CTO: None in this exercise. Procurement and funding approval are outstanding. We need a discovery recommendation before any implementation commitment.

The critical discovery is not merely the preference for speed; it is the restriction on external processing. The original broad RAG proposal is no longer feasible as stated. Confirm the actual classification policy, service agreement, approved network route, logging and cache behavior with security and procurement before design approval. Do not assume that a regional endpoint or encryption makes restricted processing permitted.

## 5. StakeholderMap.md — worked example

Every name below is fictional. Influence reflects decision authority or practical impact, not personal importance. Metrics are proposed measures and no actual approvals have occurred.

| Name | Role | Primary interest | Success metric | Risk concern | Influence |
|---|---|---|---|---|---|
| Alex Tan | CTO / technical sponsor | Feasible, maintainable integration | Approved architecture and operational readiness | Unapproved external processing | High |
| Maya Lim | Service owner / business decision-maker | Correct, timely service | Median lookup time; material error rate | Incorrect citizen advice | High |
| Noor Rahman | Security approver | Enforce processing and access boundaries | Prohibited-flow tests | Restricted data leakage | High |
| Priya Das | Privacy risk owner | Minimize personal data | Verified retention and access controls | Citizen data exposure | High |
| Daniel Koh | Policy content owner | Authoritative current sources | Effective-version coverage | Stale or conflicting policy | High in content decisions |
| Jamie Lee | Frontline employee representative | Less searching and rework | Task completion and usability | Automation bias | Medium |
| Sam Ng | Accessibility lead | Equitable access | Task completion with assistive technology | Exclusion | Medium |
| Morgan Teo | Operations lead | Recoverable, supportable service | Incident response and availability | Outage and unsupported operations | High in operational acceptance |
| Riley Wong | Procurement / finance approver | Approved vendor and spend | Contract and funding verification | Unapproved commitments | High |
| Taylor Goh | Citizen representative | Reliable guidance and recourse | Complaint resolution; accessibility | Unfair or incorrect outcomes | High impact; advisory influence |

A decision-maker chooses among eligible alternatives. An approver verifies a decision against a delegated authority. A risk owner owns the treatment and escalation of a risk. An impacted user experiences the outcome even without formal approval authority. One person can hold multiple roles, but decision rights must remain explicit. A CTO does not automatically approve privacy exceptions; a model cannot approve risk acceptance.

Use an influence/impact matrix to plan engagement. High-authority/high-impact roles participate in decisions; high-impact/low-authority users must be actively researched and represented rather than ignored. Document dissent and unresolved risks. A RACI matrix can complement this map by identifying who is responsible, accountable, consulted and informed for each deliverable. It does not itself grant permissions.

## 6. Requirements and acceptance criteria

Proposed requirements for the fictional public-sector assistant. All thresholds require agreement; the reported baseline is unverified. Must means mandatory within this proposed scope, not an actual approved release gate.

| ID | Type / priority | Requirement | Acceptance evidence | Proposed owner |
|---|---|---|---|---|
| BR-01 | Business / Must | Reduce staff lookup effort without increasing material errors | Median task time ≤3 minutes versus independently measured baseline; blinded correctness comparison | Service owner |
| FR-01 | Functional / Must | Search published, approved policy versions only | Held-out cases retrieve relevant authoritative documents; draft fixtures excluded | Policy owner |
| FR-02 | Functional / Must | Include source and effective date for policy claims | Evidence-level grading of representative and contradictory cases | Service owner |
| FR-03 | Functional / Must | Abstain and escalate when evidence insufficient | Negative cases produce no unsupported eligibility claim and route correctly | Service owner |
| SEC-01 | Security / Must | No restricted data to externally approved public-only service | Egress enforcement, payload inspection in safe test environment, negative tests including tool outputs and telemetry | Security |
| SEC-02 | Security / Must | Access follows authenticated identity and resource scope | Cross-role and cross-tenant negative tests | Security |
| FR-04 | Scope / Must | Never make or execute eligibility decisions | No write tools or decision endpoint reachable through assistant | Service owner |
| NFR-01 | Performance / Should | Candidate p95 response latency ≤5 seconds at agreed load | Load tests with documented workload and measurement boundary | Operations |
| NFR-02 | Accessibility / Must | Support agreed accessibility needs | Observed task tests with assistive technology and affected users | Accessibility lead |
| NFR-03 | Reliability / Must | Degrade safely when source unavailable | Simulated outage leads to bounded failure and approved fallback | Operations |
| FIN-01 | Constraint / Must | Operate only within approved procurement and budget envelope | Signed service scope and funding decision; currently unresolved | Procurement |
| FR-05 | Functional / Could | Multilingual generation for approved languages | Language-specific human-graded quality and safety evidence | Service owner |

The requirements summary must also record non-goals (citizen-facing automation, unrestricted document access, financial or eligibility writes), assumptions (volume, existing IAM capabilities), dependencies (published content feed, identity integration), and open questions (budget, legal approval, actual source freshness, accessibility acceptance criteria). A requirement with no verification method is hard to defend. A metric with no denominator, test population or severity definition is not yet ready for a release gate.

Example Given/When/Then: Given a classified internal document and an external public-only model route, when a retrieval request attempts to include that document, then the policy gateway denies transfer before model invocation and emits minimized audit evidence. Verify the gateway and outbound network controls, not just Claude's final answer. Add tests for missing classification, service failure, tool-returned content and telemetry exports. Zero observed violations in a test does not prove zero future risk.

## 7. Hidden constraint changes architecture

Initial design: employee → retrieve from all repositories → external Claude → answer. The discovery reveals this design crosses a prohibited trust boundary. Redaction after generation cannot prevent the original transfer. Regional hosting does not override policy. A prompt asking Claude to ignore sensitive text is not an access control.

Revised design:

```mermaid
flowchart TD
 U[Employee] --> I[Identity and classification gate]
 I --> P{Approved public-only request?}
 P -->|Yes| R[Approved published corpus]
 R --> G[Pre-egress policy enforcement]
 G --> C[Approved external Claude service]
 C --> V[Evidence validation]
 V --> A[Staff guidance]
 P -->|No or unknown| H[Approved internal search or human route]
 V -->|Insufficient evidence| H
```

The public-only lane needs controls at ingestion and egress, including user prompts, retrieved text, attachments, tool results, logs and embeddings. Do not assume an automatic classifier can guarantee exclusion of all sensitive data; constrain data entry and sources, and route uncertain cases to approved processing. The internal lane is not assumed to have an approved Claude deployment. Conventional internal search and human escalation are the feasible baseline until such a deployment is authorized. The model has no eligibility-write capability. Source validation checks effective dates and evidence before release; uncertain answers escalate to a specialist.

## 8. Architecture alternatives and tradeoffs

A: improve deterministic search and policy publishing. Benefits include predictable access controls, lower inference costs and easier citation verification. Weaknesses include manual synthesis effort and limited handling of complex natural-language questions. A good starting point if discovery shows retrieval rather than interpretation is the bottleneck.

B: bounded RAG over approved public guidance. Natural-language synthesis can reduce employee effort and clarify complicated rules. It introduces probabilistic errors, inference latency and cost, prompt injection exposure and evaluation obligations. Restrict corpus, route, capabilities and evidence; preserve a human fallback.

C: broad agent connected to internal systems. More flexibility but higher operational, authorization and data-transfer risk. Not feasible under the fictional external processing constraint. A new internal deployment could be investigated only if an approved service, risk treatment, procurement and measurable need exist. Do not call a prohibited alternative a viable tradeoff simply because it might be faster.

Recommendation: compare A and B using representative tasks and a verified baseline, with public-only restrictions as non-negotiable. Select B only if it delivers additional value within mandatory gates. A is an acceptable outcome if it meets the need. No cost estimates or delivery dates are committed. More agentic complexity is not a success metric.

## 9. Prioritization and conflict resolution

Use Must/Should/Could/Won't for scope discussions. Separate hard constraints from preferences. Mandatory access restrictions cannot be outvoted by feature demand or weighted quality scores. If a risk owner identifies an unresolved legal constraint, stop or redesign the affected capability until the appropriate authority resolves it.

Example: service owner requests full coverage, security permits only public data, operations wants limited support burden. Reframe the decision as maximizing coverage within allowed processing boundaries. Offer a public-only AI lane and an internal search/human lane. Document reduced initial coverage as an explicit limitation; do not present it as full automation. Compare effort and service quality by lane rather than hiding the exclusions in aggregate metrics.

Track requirement conflicts with ID, competing goals, impacted users, alternatives, evidence, decision authority, status and review trigger. A provisional architecture recommendation is not an approved decision. A change to allowed data classification requires reconsideration of data flows, contracts, evaluation datasets and operational controls.

## 10. Measuring success and establishing agreement

For the task-time objective, measure representative employees doing equivalent tasks under existing and candidate workflows. Include lookup, verification and rework time; do not measure generation latency alone. Stratify by complexity, language and accessibility needs. Report uncertainty and sample sizes. For correctness, use independent policy experts and severity-aware labels. A candidate saving time by giving unreliable advice fails the intended job.

Acceptance gates should include both mandatory security and quality floors, followed by operational and economic comparison. Costs should include human review, document maintenance, inference and support, not token prices alone. Define a stop condition if no feasible option meets the mandatory constraints. Define who accepts the evidence and who owns ongoing performance. Do not imply an SLA or budget is signed until the authorized parties actually agree.

Discovery exit package: problem statement, current process, evidence inventory, stakeholder map, scope/non-goals, prioritized requirements, data-flow boundary, options and recommendation, open assumptions, acceptance plan and approval status. Keep traceability from business objective to requirement, design control, test and accountable role. Unresolved constraints must remain visible at the next gate.

## 11. Exam insights and decision rule

When a stakeholder asks for a particular model or agent, first clarify the job, constraints and success measures. When two stakeholders disagree, distinguish mandatory constraints from negotiable priorities and identify the authorized decision-maker. When a hidden restriction appears, revise the data flow and reassess feasibility instead of trying to bypass it through prompting. When an executive wants faster service, measure end-to-end task completion and correctness, not just API latency. When only leaders were interviewed, include impacted users and risk owners. When success is vague, agree measurable acceptance criteria before committing to delivery.

Decision rule: Discover the job → map stakeholders and authority → verify constraints → define measurable requirements → compare feasible alternatives → document tradeoffs → seek agreement → preserve traceability.

## 12. References and limitations

- Canonical coach source: `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, Lesson 6.1; `SKILL.md` (Deep Dive workflow).
- Christensen Institute, Jobs to Be Done Theory: https://www.christenseninstitute.org/theory/jobs-to-be-done/
- GOV.UK, How the discovery phase works: https://www.gov.uk/service-manual/agile-delivery/how-the-discovery-phase-works
- GOV.UK, User research in discovery: https://www.gov.uk/service-manual/user-research/user-research-in-discovery
- Anthropic, Building effective AI agents: https://www.anthropic.com/research/building-effective-agents

External references support the teaching principles; the fictional scenario, names, proposed targets and designs are authored examples, not official certification requirements or government rules. The roadmap's optional live Claude simulation has been replaced by an illustrative dialogue; no live model call, implementation, stakeholder sign-off or empirical test occurred. No mandatory quiz or knowledge check is included.
