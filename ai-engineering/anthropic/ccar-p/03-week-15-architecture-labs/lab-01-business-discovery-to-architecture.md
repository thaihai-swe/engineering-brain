---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Week 15, Lab 01: Business Discovery to Architecture

## Scope and source
Based on the certification coach `professional-roadmap.md`, Phase 8, Week 15. Required artifacts: requirements matrix and high-level architecture. Depth extension: ADR Studio CLI candidate generation and scoring. This is a worked fictional banking engagement, not an actual bank design approval. The coach uses the December 7, 2026 v1.1 blueprint, which is not yet effective on November 27. The objective identifiers below are the coach's tracking identifiers.

Primary objectives: D1.1 delegation, D1.2 end-to-end evaluation, D1.3 pattern selection, D1.5 value-based decisions, D1.6 deployment selection; D6.1 requirements and D6.2 ADRs. Supporting objectives: D3.1 least privilege, D3.2 authorization, D3.8 reliability, D4.2 business-derived evaluations, D5.1 guardrail placement, D5.4 human oversight, D5.5 compliance, D6.3 handoff.

## 1. Business problem
The fictional bank requests an autonomous agent to answer questions, investigate accounts, assess refund eligibility and process refunds. These are distinct capabilities. The actual job is to resolve customer inquiries accurately with less employee effort while preserving customer protection. The solution request is not the business requirement. Compare conventional search, bounded RAG and agentic orchestration only after discovering constraints.

## 2. Discovery findings and stakeholder map
All values and answers are scenario assumptions requiring confirmation in a real engagement.

| Stakeholder | Need | Decision authority / unresolved question |
|---|---|---|
| Service owner | Reduce handling time and avoid rework | Business scope and outcome targets |
| Frontline staff | Fast, cited policy guidance | Workflow usability feedback |
| Customers | Correct advice and recourse | Impacted parties, not technical approvers |
| Policy owner | Current eligibility and exceptions | Approve policy versions |
| Security owner | No unauthorized access or writes | Security control acceptance |
| Privacy owner | Purpose-limited processing | Approved data-processing arrangements |
| Finance | Sustainable operating cost | Investment and economic assumptions |
| Operations | Reliable recovery and review capacity | Support readiness |

Discovery assumptions: 10,000 monthly inquiries, 10 minutes average active staff time, $36 hourly loaded labor cost. Approximately 80% routine requests is a hypothesis, not measured evidence. Target 7 minutes or less average handling time, P95 answer latency 5 seconds or less, 98% audited material correctness, additional monthly operating cost at most $6,000. No autonomous financial execution in initial scope. External model processing is limited to approved policy text and approved minimized data; raw account identifiers and unapproved records remain inside the bank. Confirm contract terms and deployment surface before transmitting any data. Missing authorization, policy uncertainty and unavailable dependencies require safe fallback.

## 3. Requirements matrix
All requirements are proposed, not approved. Thresholds are illustrative.

| ID | Requirement | Priority | Component | Evidence |
|---|---|---|---|---|
| BR-01 | Reduce mean active handling time to <=7 min | Must | Employee workflow | Matched workflow study including rework |
| BR-02 | Incremental monthly OPEX <=$6,000 at assumed volume | Must | Routing and operations | Measured cost model including review overhead |
| FR-01 | Answer policy questions with authoritative sources | Must | Retrieval + synthesis | Held-out policy cases |
| FR-02 | Retrieve only authorized account status | Must | Read-only gateway | Resource-level positive and negative tests |
| FR-03 | Prepare refund recommendation, not execute refund | Must | Assessment workflow | Verify absence of write capability |
| FR-04 | Escalate missing or conflicting evidence | Must | Validator + queue | Ambiguity and missing evidence tests |
| FR-05 | Support complex bounded investigation | Should | Optional investigation route | Compare benefit against simpler route |
| SEC-01 | Verify tenant, identity and resource permissions before retrieval | Must | IAM and retrieval gateway | Cross-tenant and cross-role denial tests |
| SEC-02 | Block prohibited model egress | Must | Data classification and egress gateway | Synthetic restricted payload negative tests |
| SEC-03 | No autonomous financial writes | Must | Tool registry and backend IAM | Negative permission and bypass tests |
| SEC-04 | Treat source instructions as untrusted | Must | Capability restrictions + validation | Injection scenarios |
| NFR-01 | P95 interactive answer <=5 seconds under agreed load | Must | Runtime | Representative load test; failures counted separately |
| NFR-02 | >=98% audited material correctness | Must | Evaluation | Versioned dataset, calibrated graders, uncertainty |
| NFR-03 | Recover without unsafe retries | Must | Integration adapters | Dependency failure rehearsal |
| OPS-01 | Trace model, policy, tools and release versions | Must | Telemetry | Trace correlation with minimized fields |
| OPS-02 | Human escalation available with clear ownership | Must | Review queue | Queue and fallback rehearsal |

Requirements must link to verification and owner roles. Zero observed unauthorized operations does not prove zero future failures. Independent enforceable controls are required. Do not promise universal accuracy or guaranteed latency without defining workload and measurement windows.

## 4. Candidate architectures and feasibility screening
A: conventional search and fixed procedures. No model inference; source evidence remains visible. Strong predictability, low cost, limited synthesis and exception handling. Whether it satisfies BR-01 is unknown until tested.

B: bounded RAG workflow. Authenticate, classify, retrieve eligible sources, synthesize cited answer, validate, escalate. Read-only status lookup is a separate authorized capability. Model receives only approved minimized context. No financial write tool. Moderate complexity; retrieval quality and source freshness need measurement.

C: unrestricted autonomous agent. Model chooses tools including refund execution. Violates SEC-03 and potentially SEC-02; eliminate before weighted scoring. High flexibility does not compensate for failed mandatory requirements.

D: risk-routed hybrid. Routine cases use B, complex cases use bounded read-only investigation with explicit step, latency and cost budgets. Adds orchestration and operating complexity; defer until incremental value is demonstrated. Eligible only if it satisfies all mandatory constraints.

## 5. Weighted decision analysis
Feasibility screening comes first. A, B, D are conditional candidates, not verified passes. C is excluded. Higher scores are better on a 1–5 ordinal scale. Weights: business fit 30%, risk control 30%, cost 15%, latency 15%, simplicity 10%. Scores are transparent design judgments, not measured performance.

| Candidate | Fit | Risk | Cost | Latency | Simplicity | Weighted |
|---|---:|---:|---:|---:|---:|---:|
| A | 3 | 5 | 5 | 5 | 5 | 4.40 |
| B | 5 | 5 | 4 | 4 | 4 | 4.60 |
| D | 5 | 4 | 3 | 3 | 2 | 3.80 |

Formula: sum(weight * score). B is preferred for comparative POC, not production. A remains a credible baseline; if its business benefit matches B, prefer A. A 0.2 point difference is not statistical evidence. Test sensitivity: shifting 10 percentage points from fit to cost makes A score 4.60 and B 4.50. Thus decision depends on business priorities and evidence. Do not use this matrix to waive authorization constraints. The Phase 1 ADR Studio executable was not located; a standalone scoring demonstration is supplied below, not represented as the original tool.

## 6. High-level reference architecture

```mermaid
flowchart TD
 U[Employee] --> I[Identity and authorization]
 I --> R[Task and risk routing]
 R --> P[Permission-aware policy retrieval]
 R --> T[Read-only account status gateway]
 P --> E[Data minimization and egress policy]
 T --> E
 E --> C[Approved Claude deployment]
 C --> V[Evidence and output validation]
 V -->|Supported| A[Staff guidance]
 V -->|Uncertain| H[Human review]
 H --> F[Existing authorized financial workflow]
 I --> O[Minimized audit and telemetry]
 V --> O
```

The financial workflow is a separate human-operated system, not a callable model tool. Model proposals have no execution authority. Account status is retrieved using verified server identity and resource checks, not an identifier asserted by the model. The egress gate applies to user input, retrieval chunks, tool results and metadata before external processing. If account information is not approved for external processing, present it separately in the employee UI or route to manual review. Output redaction cannot undo unauthorized egress.

Trust boundaries: employee to application (identity), application to source (resource permission), bank to model provider (processing approval), model to application (untrusted generated output), human to financial workflow (existing approval and execution controls). Deployment decision remains conditional on approved region, data custody, vendor terms, feature support and operating model. No specific live model version, price, or provider compliance is asserted.

## 7. Context and integration design
Use a stable, concise system instruction describing role, evidence requirements and abstention. Retrieve only authorized, current policy sections; preserve source and effective date. Limit context by relevance and token budget. Use direct read-only adapters initially for a small fixed tool set; MCP is a candidate only if reusable interoperability justifies integration overhead. Each adapter uses independent scoped authorization. On timeout, retry reads within a deadline; do not create financial write retries because the model has no write capability. A dependency outage falls back to verified policy search or staff escalation; never fabricate status.

## 8. Evaluation and delivery plan
POC: compare A and B on the same representative tasks, including stale policy, ambiguous exceptions, missing evidence, injection, and cross-tenant attempts. Measure correctness with independent domain reviewers, citation support, end-to-end latency, active employee time, and cost per accepted outcome. Include workload segments and report uncertainty. Security gates are mandatory and separate from averages. Pilot: limited staff cohort, read-only scope, verified fallback, monitored review queue; expand only after agreed exit evidence. Production: versioned release configuration, service ownership, error budgets, incident runbooks, rollback and continuing evaluation. No pilot or release is claimed to have occurred.

## 9. Business value and sensitivity
Baseline labor-equivalent cost = 10,000 * 10/60 * 36 = $60,000/month. At 7 minutes per case across all cases, labor-equivalent benefit = 10,000 * 3/60 * 36 = $18,000/month; less $6,000 incremental OPEX = $12,000/month modeled net benefit. At 60% adoption, same per-assisted-case improvement yields $10,800 gross and $4,800 net. Break-even adoption at these assumptions is 1/3. Freed capacity is not automatically cash savings. Include implementation, ramp-up, review and rework costs before investment approval. If correctness decreases or review effort consumes the savings, the business case fails regardless of lower inference cost.

## 10. ADR-001 — Select bounded RAG for comparative proof of concept
Status: proposed. Context: improve service efficiency, protect customer data, retain human financial authority. Decision: compare conventional search against bounded RAG; exclude autonomous financial execution; defer complex agentic investigation. Alternatives: A conventional search, B bounded RAG, C unrestricted agent, D hybrid. Rationale: B has the highest illustrative weighted score among conditionally feasible candidates and supports cited explanations without write capability. Consequences: retrieval maintenance, evaluation, model processing approvals, human review capacity, additional latency and cost. Residual risks: stale policy, incomplete evidence, inference errors, egress classification mistakes and dependency outages. Revisit if baseline search meets business targets, RAG fails quality/cost targets, or approved complex-case needs justify additional bounded capability. Required evidence: comparative evaluation, egress and access-control tests, cost/load study, operational readiness and accountable approval.

## 11. Reflection — What I got wrong the first time (worked example)
An initial assumption was that the sponsor's phrase autonomous agent was itself a requirement. That conflated a proposed implementation with the desired outcome. Discovery separated four tasks and revealed the financial authorization restriction. The corrected approach limits the model to evidence retrieval and recommendation while leaving financial execution in a separately governed process. A second mistaken assumption was that a higher architecture score established readiness. The weighted matrix is only an explicit hypothesis: uncertainty in actual staff time and costs can change the ranking. The corrected decision authorizes only comparison, not deployment. A third assumption was that redacting output protects sensitive data. The actual boundary is before egress. These are authored example reflections, not a claim about the learner's personal experience.

## 12. Optional verbal defense (60 seconds)
Our objective is to reduce employee handling time without compromising customer protection. We compared conventional search, bounded RAG and more complex investigation. Unrestricted financial autonomy is excluded because it violates the bank's proposed scope. Bounded RAG is the preferred candidate for a controlled comparison, not an approved release. It retrieves authorized policy evidence, produces cited recommendations and escalates uncertainty. Financial execution stays in the existing authorized human workflow. We will measure material correctness, total handling time, operating cost and latency, with independent security gates. If conventional search achieves equivalent value, we will choose the simpler design. Production expansion depends on verified evidence and accountable approval.

## 13. Exam reasoning
When the request names a technology, identify the actual job first. Eliminate alternatives that fail binding constraints before optimization. Distinguish data access from transaction authority, and model accuracy from business value. Document assumptions, alternatives, residual risks and decision ownership. Choose the simplest feasible architecture supported by evidence. No practice questions or mandatory knowledge checks are included.

Source: supplied `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, `SKILL.md`, and `references/exam-blueprint.md`. This worked example adds fictional requirements, scoring and design details. No live Claude usage, stakeholder approval, production tests, or personal verbal defense is claimed.
