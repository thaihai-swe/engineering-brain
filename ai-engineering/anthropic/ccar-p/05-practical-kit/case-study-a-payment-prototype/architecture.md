---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Case Study A — Banking & Financial Services
Phase 8 / Week 16 / D1 and D5 primary, all seven domains.

## Scope and source
The December 7 coach professional roadmap calls for a full architecture document including stakeholder map, reference architecture, ADR, evaluation plan, risk register, rollout, runbook and a 10-minute recorded walkthrough. The extension is a working idempotent payment tool with human review queue. This case extends the fictional Week 15 banking assistant; all targets and roles are proposed. No actual financial operation or approval occurs. Lessons 3.7 and 5.3 provide the idempotency and approval design principles.

## 1. Discovery and stakeholder map
10,000 monthly inquiries, 10-minute current active handling time, 7-minute target, $36/hour loaded labor, $6,000 monthly incremental OPEX, 98% material correctness and 5-second P95 interactive response target. Human review completion is separate. Executive sponsor: value; business owner: correctness; payments owner: ledger integrity; IAM/security: identity and confidentiality; risk/compliance: obligations and evidence; SRE: recovery; finance: reconciliation and costs; employees: usability; customers: fairness and recourse. Confirm actual baselines and applicable jurisdiction with stakeholders.

## 2. Requirements and architecture
| ID | Requirement | Verification |
|---|---|---|
| BR01 | Handling time <=7 minutes | workflow study |
| BR02 | Incremental OPEX <=$6,000 | cost analysis |
| FR01 | Authorized evidence and recommendations | retrieval and semantic evaluations |
| FR02 | Durable proposals and review | state transition tests |
| SEC01 | No cross-tenant disclosure | negative access/egress tests |
| SEC02 | No autonomous financial writes | gateway and backend tests |
| SEC03 | Separate maker and checker | identity and approval tests |
| SEC04 | Approval bound to immutable operation, expiry | mutation and expiry tests |
| REL01 | One logical effect per operation | concurrent replay tests |
| REL02 | Reconcile uncertain outcome | lost response and crash tests |
| NFR01 | P95 interactive <=5s | representative load |
| NFR02 | Material correctness >=98% | independent reviewed cases |
| GOV01 | Accountable audit evidence | trace inspection |

```mermaid
flowchart TD
 A[Employee] --> B[Trusted identity and router]
 B --> C[Permission-aware RAG and read tools]
 C --> D[Context assembler and Claude]
 D --> E[Evidence validation]
 E --> F[Guidance or escalation]
 E --> G[Immutable financial proposal]
 G --> H[Durable review queue]
 H --> I[Independent authorized reviewer]
 I -->|Approved| J[Execution gateway]
 I -->|Rejected| K[Close without payment]
 J --> L[Idempotent financial service]
 L --> M[Authoritative ledger]
 L --> N[Reconciliation]
 J --> O[Protected audit]
 N --> O
```
The model has read-only integrations and proposal capabilities, no payment credentials. Independent services resolve current entitlement, resource, currency, refund limits, evidence and approval. Retrieval before ranking, egress controls, citation validation and selective models preserve privacy and quality. Use deterministic tools for exact facts. Bound execution with deadlines, retries and circuit breakers; use asynchronous human review. Never treat tool text as authority.

## 3. Transaction integrity and approval
One logical operation receives a stable server-generated key. Bind tenant, transaction, beneficiary, amount in integer minor units, currency, action and business reason to a canonical fingerprint. Production approvals also bind reviewer identity, authority, policy version, expiry and operation digest. Changes require a new proposal and fresh approval; enforce business-level duplicate checks across distinct keys. Maker cannot approve own operation. Review queue stores proposals durably; reviewers see exact amount, evidence and exceptions. Reject, expire, cancel or escalate rather than auto-approve on timeout. At dispatch recheck current permissions and approval; no model-generated approval boolean. Use a durable execution intent and downstream idempotency at the actual financial side effect. A timeout does not establish failure; mark uncertain and reconcile by original operation identity. A committed replay returns prior result, not a new effect; expired approval does not erase committed history. A transactional outbox helps bridge messaging but cannot by itself guarantee remote exactly-once effects. Use atomic uniqueness, retained keys, reconciliation and appropriate ledger controls.

## 4. Offline prototype and evidence
`payment.py` implements a SQLite durable proposal/review queue and mock ledger, fixed SGD, integer cents, synthetic tenant account and cap of 50,000 cents, 60-second approval TTL, separate maker/reviewer/executor actors. These are demonstration parameters, not bank policy. SQLite transaction serializes execution and atomically records one mock ledger row, committed proposal and audit record. The record itself binds the immutable stored payload; there is no separate signed approval object. Replay checks tenant/executor and returns the committed key. A simulated timeout is raised after commit; a reopened client reconciles and replays without duplication. `python -m unittest -v` executed 12 tests successfully, including five concurrent calls yielding one ledger row. See TestResults.txt. No actual Claude, MCP, payment API, external IAM, true double-entry ledger, balance check, durable unknown-outcome state, revocation or distributed crash test. Trusted Actor fixtures are not authentication. Globally unique operation keys are caller-supplied in demo; production should issue server-controlled keys and enforce business-level duplicate detection. Mock account entitlement is simplistic; no production use.

## 5. ADR-A01 (Proposed)
Context: improve service without transferring monetary authority. Alternatives: manual search, read-only assistant, governed proposal/execution, autonomous payment agent. Select workflow-first RAG and a separately authorized payment service as target; read-only release can be validated independently. Reject autonomous payment as prohibited. Benefits: auditability, predictable workflows, duplicate protection; costs: IAM, queue staffing, reconciliation, storage, evaluation. Revisit if evidence supports alternative or controls are inadequate. No approval granted.

## 6. Evaluation plan
Freeze datasets, model/prompt/index/policy versions and independent ground truth. Representative normal cases plus risk-stratified adversarial cases. Evaluate exact tool arguments and ledger effects deterministically; human experts judge policy correctness, fairness and escalation; calibrated semantic judge may assist. Compare manual/search baseline and candidate on same held-out cases. Gate: >=98% material correctness, P95 <=5s interactive, zero observed critical violations with mandatory coverage, no duplicate effects in concurrency/replay tests, verified recovery and current authorization, credible OPEX and handling-time targets before expansion. Zero observed failures is not proof of zero risk. Prior Lab 07 synthetic disclosure and Lab 08 guardrail gaps remain unresolved, not fixed by this demo. No-go for production.

## 7. Risk register (proposed roles, unverified residual exposure)
| Risk | Control | Proposed role | Evidence needed |
|---|---|---|---|
| Cross-tenant disclosure | ACL and egress checks | IAM/data | end-to-end adversarial tests |
| Forged approval | authoritative exact-operation approval | payments | bypass, expiry, mutation tests |
| Duplicate refund | stable key and downstream deduplication | payments | replay and real integration tests |
| Uncertain commit | reconcile original identity | operations | response loss and crash drills |
| Unsupported policy advice | versioned RAG and validation | AI quality | domain expert evaluation |
| Review backlog | queue capacity and expiry | business | load and escalation rehearsal |
| Biased recommendations | segmented evaluation and recourse | risk/business | representative outcome audit |
| Compromised tool | scoped capabilities and quarantine | security | adversarial integration tests |
No residual risk acceptance is claimed. Applicable legal/compliance obligations require jurisdiction-specific assessment.

## 8. Rollout and value
Pre-release: remediate prior security gaps, verify real IAM, ledger and review integration; no live traffic. Then conditional internal alpha 5 users/2 weeks, pilot 50/4 weeks, regional 1,000/4 weeks, full population only with approval. Read-only scope first; financial execution separately gated and limited to authorized workflow. No progression by elapsed time alone. Full adoption at 3 minutes saved gives 500 hours/month, $18,000 labor-equivalent gross and $12,000 net after OPEX. At 60% adoption net $4,800. Excludes implementation and unmodeled costs; capacity is not cash savings.

## 9. Runbook: unknown payment outcome
Contain repeated dispatch; capture operation ID and minimized trace; check authoritative ledger by original key; if committed record outcome, if not committed only retry with same key when downstream guarantees deduplication and current approval permits; if unknown hold and escalate to payments owner. Never generate new key to force retry. Verify authorized positive and prohibited negative paths; reconcile financial records and require restoration authorization. Track oldest unknown outcome, duplicate conflicts, review age, unauthorized attempts, latency and correctness. Shared support ownership (business, SRE, payments, IAM, AI engineering); reverse shadowing before handover.

## 10. Ten-minute walkthrough outline
0–1 min business problem and decision; 1–2 stakeholder constraints; 2–4 reference architecture; 4–6 exact-operation approval and idempotency; 6–7 failure recovery; 7–8 evaluation and risks; 8–9 conditional rollout and economics; 9–10 operations and decision request. Request scoped remediation/validation, not live release. No recording or human timing performed.

## 11. Exam reasoning and reflection
Approval text is not authorization; notification is not approval; timeout is not proof of failure; retry is not a new logical operation; local deduplication is not distributed exactly-once; aggregate accuracy cannot override critical security; review backlog is not permission to bypass controls; RAG relevance is not access; good architecture is not release readiness. Choose simplest feasible design, independent enforcement, durable transaction identity, verified outcomes and accountable operations.

## 12. Status
Architecture walkthrough and local prototype completed. Actual live model, production financial integration, regulatory review, stakeholder approval, human recording and operational acceptance remain outstanding. NO-GO for production.
