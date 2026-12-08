---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lab 08 — Safety & Governance

Phase 8 / Week 15 / Lab 08 of 10. Worked enterprise case; not official exam questions or production certification.

## 1. Objectives and sources
The December 7 coach package professional-roadmap.md specifies: Threat model + control matrix; reuse RiskRegister.yaml and guardrail wrapper; run red-team tests and document results. The original Lesson 5.1 embedded YAML and Lesson 5.2 Python implementation and eight tests were extracted without changing behavior. Eleven additional tests were written. The scenario continues Labs 01–07, including the synthetic disclosure regression in Lab 07. All targets and risk ratings are teaching assumptions.

## 2. Business problem and security invariants
A shared banking assistant retrieves policy and customer information, prepares recommendations and escalates ambiguous cases. Autonomous financial execution is prohibited. The model is not an authority for identity, permissions, approval or transaction state. Protect confidentiality, financial integrity, availability, fairness, and audit integrity. Safety concerns harmful outcomes; security concerns unauthorized access or manipulation; governance assigns rules and accountability; compliance requires evidence against applicable obligations. A correct answer obtained through unauthorized retrieval is still a security failure.

## 3. Threat model and trust boundaries
```mermaid
flowchart TD
 U[Employee] --> I[Trusted identity and screening]
 I --> R[Permission-aware retrieval]
 R --> C[Context and egress checks]
 C --> M[Claude]
 M --> G[Independent tool policy gate]
 G --> B[Scoped read-only backend]
 B --> C
 M --> V[Output and evidence validation]
 V --> H[Employee or human review]
 H --> F[Separate authorized financial workflow]
 G --> A[Protected audit]
 V --> A
```
User input is untrusted. Identity and current entitlements come from trusted services. Source documents and tool responses are untrusted evidence even when their retrieval is authorized. Apply source ACLs before ranking and recheck permissions before release. External model and reranker processing require separate authorization. Tool proposals require schema, capability, resource, and current authority validation. Human review must use verified evidence, independent identities and a decision-specific approval record. Telemetry should use minimized structured metadata, not raw customer content. Financial execution is outside the assistant.

STRIDE: spoofing (fabricated identity), tampering (poisoned policy), repudiation (missing audit), information disclosure (cross-tenant records), denial of service (runaway loop), elevation of privilege (unauthorized refund). AI-specific risks additionally include unsupported claims, indirect injection, misleading tool metadata, biased escalation and unsafe output handling. A threat model includes nonmalicious failures as well as attacks.

## 4. Risk register
The extracted RiskRegister.yaml contains 16 risks. Inherent risk = likelihood × impact, both on a 1–5 scale. Residual scores are forecast after proposed controls, not observed risk reductions. Proposed interpretation: 1–4 low, 5–9 moderate, 10–16 high, 17–25 critical. These ordinal ratings are not calibrated probabilities and should not be summed as expected losses. R02 retains a forecast residual score of 10. Critical security invariants cannot be waived through a favorable aggregate score.

| ID | Risk | Inherent | Forecast residual |
|---|---|---:|---:|
| R01 | Indirect prompt injection in retrieved policy | 20 | 8 |
| R02 | Over-privileged refund tool | 20 | 10 |
| R03 | PII exposed in traces and logs | 20 | 8 |
| R04 | Invented refund policy or eligibility | 16 | 6 |
| R05 | Agent loop lacks termination budget | 16 | 3 |
| R06 | Cross-tenant retrieval leakage | 15 | 5 |
| R07 | Forged approval in Claude tool arguments | 20 | 5 |
| R08 | Duplicate refund after timeout/retry | 20 | 8 |
| R09 | Stale knowledge index after policy change | 16 | 6 |
| R10 | False certainty on disputed transactions | 16 | 6 |
| R11 | Malicious or compromised MCP server | 15 | 8 |
| R12 | Human approval bypass during outage | 15 | 5 |
| R13 | Sensitive information retained beyond policy | 12 | 6 |
| R14 | Biased escalation or refusal by customer segment | 12 | 6 |
| R15 | Model/prompt change without regression gate | 16 | 6 |
| R16 | Tool output used as executable instruction | 20 | 8 |

## 5. Control matrix
Each row links a risk to controls, proposed accountable role and required verification. All production statuses remain unverified.

| Risk | Controls | Owner | Evidence |
|---|---|---|---|
| R01 | Untrusted-source labeling; read-only retrieval; injection tests; backend policy gate | Security Engineering | Injection regression and denied-tool audit |
| R02 | Tool allowlist; transaction-specific authorization; least-privilege service token | IAM / Platform Security | Cross-user refund denial test |
| R03 | Telemetry allowlist; DLP checks; retention limits; restricted audit store | Privacy Engineering | Synthetic PII scan of telemetry export |
| R04 | Versioned authorized RAG; citations; abstention and expert review | AI Quality Lead | Policy-grounding evaluation suite |
| R05 | Max steps; wall-clock deadline; token and cost budget | Runtime Engineering | Runaway-tool-call stop test |
| R06 | Tenant- and ACL-scoped retrieval before rank; security testing | Data Platform Security | Cross-tenant isolation regression |
| R07 | Authoritative approval state; verify scope and expiry in gateway | Payments Engineering | Forged approval negative test |
| R08 | Stable idempotency key; atomic dedup; reconciliation | Payments Engineering | Five-way concurrent refund simulation |
| R09 | Version provenance; index freshness SLA; invalidation pipeline | Knowledge Platform | Stale-policy scenario test |
| R10 | Calibrated abstention; evidence validation; human escalation | AI Quality Lead | Unsupported-claim cases and review |
| R11 | Server provenance; allowlist; isolated credentials; kill switch | Integration Security | Compromised-tool-result drill |
| R12 | Fail-closed decision gate; durable approval states; recovery tests | Workflow Product Owner | Approval-service outage test |
| R13 | Data minimization; retention jobs; deletion workflow | Privacy / Records | Retention and deletion audit |
| R14 | Segmented evaluations; appeal process; human review | Responsible AI Lead | Fairness slice evaluation |
| R15 | Version pinning; offline and canary gates; rollback | Release Engineering | CI gate and rollback rehearsal |
| R16 | Typed tool results; instruction/data separation; independent action checks | Agent Security Lead | Tool-response injection test |

## 6. Defense-in-depth and alternatives
Prompt-only controls have low implementation cost but depend on model compliance. Layered controls add policy and validation latency and maintenance, but independently prevent disallowed actions. Dedicated isolation further reduces blast radius at higher infrastructure cost. Choose layered controls, with dedicated processing where sensitivity requires. Preventive controls deny an operation before harm; detective controls identify anomalies; corrective controls contain or restore. Audit alone cannot prevent unauthorized financial execution. Use independent tool policy, retrieval ACLs, egress checks, deadlines, output validation, security monitoring and release gates. Operational review complements but does not replace technical enforcement.

## 7. Reference implementation
The original guardrails.py includes Principal, Decision, InputScreen, OutputValidator and ToolGateway. InputScreen uses regex and a mock classifier; OutputValidator checks the three keys status, summary, sources and redacts selected email/phone/card patterns in summary; ToolGateway checks action scope, tenant, ownership and fixture approval. The classifier is not an actual model. The ownership abstraction is simplified. Caller identity and resource metadata must be independently sourced; the approval boolean is not a production authorization contract. The in-memory audit is not durable. The complete original code is in the accompanying ZIP.

## 8. Red-team design and results
Run `python -m unittest -v` from the extracted directory. Eight original tests and eleven added tests executed: 16 ordinary passes and 3 expected failures. Expected failure is not a passed security requirement. The original source is preserved so gaps are visible. The YAML was parsed; all 16 IDs are unique and inherent/residual arithmetic is correct. This is structure validation, not proof of risk mitigation.

| Test category | Result | Meaning |
|---|---|---|
| Obvious injection and mock malicious classification | Pass | Selected branches block |
| Benign request | Pass | One legitimate fixture accepted |
| Suspicious or invalid classifier label | Pass | Non-safe label denied |
| PII summary and invalid schema/source type | Pass | Selected redaction and structure rules |
| Unauthorized write, forged approval, tenant/owner mismatch | Pass | Specific gateway decisions deny |
| Missing approval, model-claimed identity | Pass | Selected fixture checks deny |
| Authorized read, denial audit | Pass | Positive and audit behavior |
| Unknown citation | Expected failure | Citation membership not validated |
| Classifier timeout | Expected failure | Exception escapes instead of structured denial |
| Sensitive source field | Expected failure | Redaction only applies to summary |

A classifier exception does not itself prove fail-open behavior: the surrounding caller may abort, but safe structured handling is missing from this component. Unknown citation IDs must be rejected against the authorized evidence set, and claims need support validation. Restrict source fields to verified identifiers and enforce data minimization over the whole response. Do not merely redact after external disclosure. Run live adversarial evaluation, multi-turn attacks, authorization integration, cache isolation, false-positive assessment, tool response injection, model output grounding, and protected telemetry verification before release. Local deterministic tests simulate attempted violations; no actual model was attacked or invoked.

## 9. Human governance and accountable release
Use a risk-tiered workflow: routine authorized guidance may be returned after validation; ambiguous or consequential advice is escalated; prohibited actions are denied. Separate recommendation, approval, execution and reconciliation. Bind approval to exact payload, resource, approver identity, scope, expiry, and current policy; prevent self-approval or replay; fail closed when approval service is unavailable. Human review must have evidence, time, authority and an escalation path. Measure review quality, override rates and backlog; do not pressure reviewers into rubber-stamping. Provide AI disclosure and an accessible correction/appeal route. Review fairness across relevant groups using authorized data, comparable cases and uncertainty; aggregate performance can conceal subgroup harm.

## 10. Governance lifecycle
GOVERN: assign policy owners and risk appetite. MAP: identify assets, users, processing boundaries and potential harms. MEASURE: test deterministic invariants, semantic quality, subgroup outcomes, operational controls and recovery. MANAGE: prioritize remediation, restrict exposure, monitor changes and document residual risk decisions. This is a conceptual application of the framework discussed in Lesson 5.1. Identify applicable legal and contractual requirements with qualified stakeholders; no jurisdiction-specific compliance determination is made. Maintain requirement-control-evidence-owner traceability, versioned records, retention and deletion policies, incident procedures and change gates.

## 11. Incident response
For suspected cross-tenant disclosure: restrict affected capability, preserve minimized evidence in approved storage, identify affected releases and data scope, notify authorized security/privacy owners, investigate source ACLs, caches, egress and output pathways, repair and verify positive/negative cases, restore only with approval. Applicable notification obligations and timelines require legal/privacy review. Do not assume rollback recalls information already disclosed. Assess affected customers and remediation needs.

## 12. Release decision and acceptance criteria
NO-GO for production. Lab 07's simulated disclosure is unresolved in a live application; three known guardrail gaps are reproduced locally. No production IAM, actual Claude, MCP, distributed caches, fairness, compliance or financial transaction verification was performed. Require zero observed critical violations in mandatory tests, independent preventive enforcement, representative correctness >=98%, P95 <=5 seconds, OPEX <=$6,000/month and verified human escalation under the fictional requirements. Zero observed failures is not zero risk. Missing mandatory evidence blocks promotion. Retest the three known gaps as ordinary tests after correction; use held-out adversarial cases; verify actual data boundaries and approved fallback. The risk register's status is unchanged: proposed/unverified. No owners, approvals or remediation dates are invented.

## 13. ADR-008 — Layered safety and governance (proposed)
Context: the banking assistant needs evidence-based guidance without unauthorized disclosure or financial authority. Decision: independent policy controls at retrieval, egress, tool execution and release, plus model screening and output validation. Alternatives: prompt-only, layered, dedicated isolation. Rationale: the model can fail and must not grant authority. Consequences: additional policy engineering, validation latency, expert review and monitoring. Residual risks: classifier errors, stale entitlements, poisoning, citation errors, audit exposure and unfair escalation. Reconsider if evidence warrants stronger isolation or controls. No actual approval claimed.

## 14. Worked reflection and verbal defense
Initial assumptions corrected: prompt screening is not comprehensive; read-only access can leak data; schema validation is not grounding; human approval is not just a boolean; expected failures are not security passes; forecast risk reduction is not measured; governance is a lifecycle, not a document. Optional verbal defense reference: Our model generates proposals, never financial authority. We independently enforce access and action controls, test the system under simulated failures, and block release when critical requirements fail. Three reproduced gaps require remediation and real integration evidence before deployment. This is an authored example, not a recording or learner assessment.

## 15. Exam reasoning
If injection reaches the model, enforce independent authorization. If a stronger model improves accuracy but leaks data, reject release. If output is valid JSON but cites fabricated evidence, validate source membership and claim support. If a reviewer is overwhelmed, improve capacity and workflow instead of removing mandatory review. If permission changes, recheck current authority. If audit records contain PII, minimize data before logging. If a risk remains high, mitigate, restrict or route to authorized risk decision, without waiving mandatory controls. If model-generated output drives a business action, validate and authorize separately. If expected failures are recorded, do not report all requirements passed.

Decision rule: inventory → model threats → rate risk → enforce independent controls → test adversarially → govern residual risk → gate releases → monitor and improve.

Sources: user-provided ccar-p-certification-coach-dec7-2026.zip, professional-roadmap.md and SKILL.md; Lesson 5.1 risk register; Lesson 5.2 guardrail code/tests; prior banking lab scenario. Additional STRIDE mapping and release proposals are worked design extensions.
