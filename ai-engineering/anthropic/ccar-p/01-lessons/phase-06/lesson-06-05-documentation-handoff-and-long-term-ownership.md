---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lesson 6.5 — Documentation, Handoff & Long-Term Ownership

Phase 6, Week 13 — Stakeholder Communication & Lifecycle Management (7%), based on the coach's v1.1 curriculum effective December 7, 2026. This is a Deep Dive educational lesson; not an official exam item or a production handover approval.

## 1. Objectives and business problem

The canonical professional-roadmap.md defines 6.5.1 solution architecture documents, ADRs and design decision library; 6.5.2 runbooks, escalation paths, support tiers and incident ownership; and 6.5.3 knowledge transfer plan, training materials and customer enablement. The scenario is handing an enterprise Claude deployment to operations. The design decision is what an on-call engineer needs at 3 AM. The practical artifact is a complete Runbook.md. Its full example is included in the appendix and delivered separately. The curriculum's timed exercise and teach-back are optional, not mandatory assessments.

Consider a banking employee assistant that retrieves refund policy, prepares advice and proposes controlled financial operations. The original developers leave the project. The next team must preserve correctness, access control, recovery and evaluation discipline without depending on a single expert. The business problem is continuity of service and accountability, not producing more documentation. A technically working service without an owner, recovery procedure or current design rationale is not operationally ready.

## 2. Documentation architecture

| Artifact | Purpose | Audience | Maintenance trigger |
|---|---|---|---|
| Requirements | Define scope and acceptance | Business and engineering | Approved requirement change |
| Solution architecture | Components, flows, trust boundaries | Architects and operations | Topology or boundary change |
| Technical design | Contracts, error semantics, state | Engineers | Contract or implementation change |
| ADR library | Context, alternatives, decision, consequences | Future maintainers | Material design decision |
| Service level definition | SLI/SLO, budget and measurement | Service owner and SRE | Agreed service objective change |
| Runbook | Actionable known-incident procedure | On-call | Incident or operational change |
| Incident playbook | Coordination, severity, communications | Incident commander | Incident process change |
| Training and handover | Transfer responsibility and practical knowledge | Operators and users | Release or role change |

Documentation is an architectural control because it preserves the constraints under which a system was designed. But written controls are not a substitute for runtime enforcement. A runbook warning not to bypass authorization must be backed by IAM and independent policy enforcement. Use one authoritative location for each contract and link to it rather than duplicating unstable values. Version documentation with release configuration and provide searchable access from alerts. Do not put secrets, customer records or unredacted traces in documentation.

## 3. Solution architecture and decision library

A useful architecture document includes business context and scope, system context diagram, components and ownership, deployment and data-flow views, trust boundaries, identity and authorization, versioned dependencies, failure states, recovery, performance requirements and verification references. It distinguishes facts about deployed behavior from proposals. An ADR answers why, rather than merely describing how. Preserve superseded ADRs and link successors; never silently rewrite history.

Example ADR-007 (proposed): independent refund authorization. Context: Claude may propose a financial action but cannot establish permission. Alternatives: prompt-only instructions, direct financial API, independent policy gateway. Decision: gateway checks authenticated identity, resource scope, approval digest and financial limit before dispatch. Consequences: extra latency, implementation and maintenance cost; stronger security boundaries and auditable decisions. Revisit when authorization or financial policy changes. Verification: negative authorization fixtures and reconciliation tests. This rationale prevents an operator from treating a 403 as a reason to bypass the gateway.

## 4. Runbook versus playbook

A runbook describes a repeatable operation or known symptom, with entry criteria, precise steps, expected outputs, stop conditions, escalation, verification and rollback. A playbook coordinates broader incidents where diagnosis may be uncertain: severity, incident command, communications, containment, investigation and recovery. A runbook can be referenced by a playbook. Neither can enumerate all future failures. Unknown conditions must escalate rather than force an unsafe procedure.

Five qualities of a good runbook (a synthesis of PagerDuty and Google SRE guidance): actionable, discoverable, safe, verified and maintained. Actionable means an operator knows the exact context, command and healthy result. Discoverable means the page is linked from the alert and accessible even if the application is down. Safe means read-only first, narrow privileges, explicit approval and stop conditions. Verified means an unfamiliar engineer rehearses the procedure. Maintained means accountable ownership and updates after releases and incidents. A runbook readable only by its author is not a reliable handoff.

## 5. Enterprise architecture and trust boundaries

```mermaid
flowchart TD
 A[Employee] --> B[API and IAM]
 B --> C[Orchestrator]
 C --> D[Claude]
 C --> E[Authorized retrieval]
 C --> F[Independent tool gateway]
 F --> G[Human approval]
 F --> H[MCP and banking backend]
 C --> I[Minimized telemetry]
 F --> I
 I --> J[Alerts and evaluation]
 J --> K[On-call and runbook]
 K --> L[Accountable service owners]
```

The application must allow selective containment: disable refund initiation without unnecessarily blocking safe policy search. External model, retrieval, authorization, review queue and MCP integration each have different failure semantics. An API health response does not prove evidence quality or authorization correctness. Independent negative tests and quality evaluation remain necessary. Each trace should identify effective versions and logical operation IDs; raw sensitive content is not required for routine metrics. An uncertain external financial write must be reconciled against the authoritative backend rather than blindly retried.

## 6. Alerts and operational response

The roadmap requires high latency, low accuracy, human queue backlog, MCP server down and budget exhausted. Proposed thresholds build on Lesson 6.4: P95 <=5 seconds, accuracy >=98%, review target 15 business minutes, and freeze discretionary releases at 100% ordinary reliability budget consumption. Three failed non-mutating MCP probes and ten minutes of elevated latency are additional teaching assumptions. Use minimum volume and label availability to avoid misleading alerts. The appendix contains the exact illustrative commands, expected outputs, alert definitions and escalation routes.

A good alert indicates a user or business symptom, scope, urgency, recent versions and a runbook link. Avoid paging on every expected authorization denial: distinguish normal security enforcement from a surge of unexpected denials affecting legitimate requests. Group related alerts to reduce fatigue. Critical unauthorized access or financial actions trigger immediate containment regardless of aggregate accuracy or remaining budget. A queue deadline breach never grants approval.

## 7. Worked incident: refund tool returns HTTP 403

At 03:00 an operator receives an alert for refund authorization failures. HTTP 403 means the receiving service refused the request, not necessarily that the service is broken. An expected denial is a successful security outcome. Unexpected denials may result from changed IAM binding, wrong audience, expired approval, wrong tenant scope or incompatible MCP configuration. Inspect authoritative policy reason and trace before remediation.

0–2 minutes: acknowledge and identify scope, release and logical case IDs. 2–5: inspect redacted authorization traces. 5–8: classify expected versus unexpected denial; restrict the affected write capability if uncertain. 8–11: compare approved identity configuration and recent changes with IAM/integration owners. 11–15: apply only authorized repair or compatible rollback; otherwise escalate with evidence. Verify both permitted and prohibited cases using non-production fixtures, then reconcile any dispatched operations. Never grant broad admin rights, disable policy controls, reuse expired approvals or replay uncertain refunds. Safe containment is preferable to forcing restoration inside a time target. The 15-minute roadmap exercise has not been conducted; this is a proposed rehearsal plan.

## 8. Support tiers and incident ownership

| Tier | Responsibility | Example |
|---|---|---|
| L1 service desk | User support, known issues, collect safe context | Explain manual fallback |
| L2 operations/SRE | Monitoring, diagnosis, approved recovery | Isolate unhealthy MCP capability |
| L3 engineering | Complex defects, code and integration repair | Fix tool-contract mismatch |
| L4 external vendor | Provider-specific service issues | Escalate model endpoint outage |

The internal service owner retains accountability even when a vendor owns a dependency. The incident commander coordinates major incidents; the technical lead investigates; the communications role provides authorized updates; the business owner manages downstream remediation. Security owns security decisions within delegated authority, not ordinary customer communications. Define primary and backup paging routes, acknowledgement targets, escalation triggers and handover between shifts. Acknowledgement, containment, restoration and final resolution are distinct. Never invent actual names or contacts; the runbook uses placeholders that must be replaced before production.

## 9. Knowledge transfer and customer enablement

A handoff is a transfer of capability and responsibility, not a document upload. Begin with an architecture walkthrough explaining data classification, model and prompt versions, tool authorization, approvals, recovery and evaluation. Follow with paired operations, shadow on-call (receiving team observes), reverse shadow (receiving team leads while original team observes), then independent staging rehearsal. Verify that the receiving engineer can find the runbook, inspect safe traces, identify an expected denial, contain a dependency failure and escalate correctly. Record gaps and remediation rather than asserting readiness.

Training differs by audience. Frontline users need task scope, citations, limitations, correct handling of uncertain results, review status and reporting of bad advice. Operations needs alert definitions, read-only probes, safe commands and rollback. Engineering needs deployment manifests, test suites, contract schemas, ADRs and release procedures. Business policy owners need source update and effective-date procedures. Security needs evidence of authorization, data-handling and incident escalation. Provide accessible materials and a support channel. Teach users that a generated recommendation is not an executed or approved refund; show how to request human review and dispute an incorrect result. Training attendance alone is not competence; assess successful task completion or observed rehearsal rather than attendance only.

## 10. Operational handover package

| Deliverable | Proposed receiving owner | Acceptance evidence |
|---|---|---|
| Architecture and ADR library | Engineering lead | Can explain dependencies and prohibited shortcuts |
| Versioned release manifest | Release owner | Can identify current and compatible fallback |
| Runbook and incident playbook | SRE lead | Unfamiliar operator completes safe rehearsal |
| SLI/SLO and error budgets | Service owner | Metrics, windows and alert routes verified |
| Evaluation and regression suite | AI quality owner | Can reproduce baseline and run critical negatives |
| Access and escalation roster | Security and operations | Least privilege, primary and backup paging verified |
| Review queue and policy process | Business operations | Review coverage, expiry and reconciliation verified |
| User guides and training | Enablement lead | Representative users complete intended workflow |

Include open risks, support limitations, known defects, planned deprecations, maintenance backlog, data retention duties and ownership of unresolved incidents. Confirm acceptance by authorized roles; a signed checklist without demonstrated capability is weak evidence. Proposed acceptance criteria: no unresolved critical security issue; reproducible health checks; verified negative authorization fixtures; compatible rollback rehearsal; reachable primary and backup owners; successful safe 403 triage within the teaching target or documented justified escalation. No such real tests or approvals have been completed here.

## 11. Architectural alternatives

Expert-only support is cheap initially but creates a key-person dependency, poor incident response and knowledge loss. A structured manual runbook adds documentation and rehearsal effort, but gives operators a safe, auditable path. Guarded automation can reduce toil and response time for stable repetitive tasks such as read-only probes, with additional implementation and maintenance cost. Automate only well-understood steps with least privilege, bounded retries, dry-run capability, verification, human approval for consequential actions and a safe stop condition. An AI-generated remediation suggestion is untrusted until checked against the approved runbook. Prefer manual supervised remediation for ambiguous financial or identity incidents. Begin with documented, rehearsed operations and automate proven repetitive steps; do not create a privileged self-healing agent to compensate for missing operational knowledge.

## 12. Long-term ownership and change cadence

Every service needs accountable business, engineering, operational, security and policy roles. Assign document owners and link updates to the release gate. Each material model, prompt, policy, schema or permission change must update affected documentation and tests. Review contacts and readiness periodically; conduct incident rehearsals; capture lessons from postmortems without blame. Daily: inspect incidents and queue health. Weekly: triage recurring issues and regression gaps. Monthly: review SLO, budget, adoption, quality and runbook freshness. Per release: verify compatibility and update instructions. Retire obsolete procedures with explicit replacement links. Keep historical versions for audit while prominently marking the current approved procedure. Avoid stale duplicate commands in multiple documents.

## 13. Exam insights and decision rule

If a developer leaves and nobody can troubleshoot, transfer operational ownership through documented, rehearsed handoff. If a runbook says only 'check logs', add command, context, expected result, branching and escalation. If a tool returns 403, distinguish expected denial from a broken integration and preserve controls. If vendor outage occurs, retain internal incident ownership. If rollback restores an obsolete policy or retired model, use a compatible approved fallback instead. If a document exists but an unfamiliar operator cannot use it, verify operational readiness with rehearsal. If every alert requires the original architect, improve runbook quality and support routing. If training focuses only on prompts, include safe workflow, escalation, limitations and decision ownership.

Decision rule: Document intent -> define operations -> assign owners -> rehearse handoff -> verify safe recovery -> enable users -> maintain continuously. A good runbook enables someone unfamiliar with the application to diagnose and contain a known incident safely, or escalate with the right evidence. It does not guarantee resolution of every incident.

## 14. Sources and scope

Canonical source: ccar-p-certification-coach-dec7-2026.zip, professional-roadmap.md, Lesson 6.5, and SKILL.md. External reference guidance: Google SRE, Being On-Call (https://sre.google/sre-book/being-on-call/); Accelerating SREs to On-Call (https://sre.google/sre-book/accelerating-sre-on-call/); PagerDuty, What Is a Runbook? (https://www.pagerduty.com/resources/automation/learn/what-is-a-runbook/). The five qualities are an educational synthesis rather than a verbatim source list. Banking architecture, commands, thresholds and roles are proposed examples, not verified deployment details. No actual stakeholder approval, live incident resolution, or rehearsal is claimed. The next canonical lesson is 7.1 — Claude Development Environment and Team Standards. The Phase 6 real project remains optional and separate.

## Appendix — Complete operational runbook

# Runbook — Customer-service agent

Educational operational specification, not a deployed service. Commands assume a fictional Kubernetes deployment and illustrative health endpoints. Validate names, permissions, scripts, contacts and rollback compatibility in staging before operational use. No live incident or timed exercise has been executed.

## 1. Overview and prerequisites

```
Employee -> API -> Orchestrator -> Claude
                       |----> Authorized retrieval
                       |----> Policy gateway -> Approval -> MCP -> Banking backend
                       |----> Validation -> Response
                       +----> Redacted telemetry -> Alerts -> On-call
```

The gateway is the security boundary. Claude proposes, not authorizes. Read-only functions may remain available while financial writes are contained. Use approved incident access, a recorded ticket, read-only diagnostics first, and the current on-call roster. Never paste secrets or customer records into tickets. All example times are relative to acknowledgement; use UTC in incident records.

## 2. Health checks and expected output

Example commands (not executed). The namespace and deployment names are assumed. Verify the current context against the approved incident environment before any command. Read-only access is sufficient for initial checks.

```sh
kubectl config current-context
kubectl auth can-i get deployments -n customer-service
kubectl -n customer-service get deployments,pods
kubectl -n customer-service rollout status deployment/agent-api --timeout=60s
kubectl -n customer-service logs deployment/agent-api --since=15m --tail=100
```

Expected: approved context, `yes`, desired replicas ready, successful rollout, structured redacted logs. Do not export raw logs to an unapproved system. If authorized, port-forward in a separate terminal:

```sh
kubectl -n customer-service port-forward svc/agent-api 18080:8080
```

```sh
curl -fsS --max-time 5 http://127.0.0.1:18080/health/ready
curl -fsS --max-time 5 http://127.0.0.1:18080/health/dependencies
```

Illustrative expected results: `{"ready":true}` and `{"model":"ok","retrieval":"ok","mcp":"ok","authorization":"ok","review_queue":"ok"}`. These endpoints must be implemented, authenticated as appropriate, and expose no sensitive data. A dependency probe must not perform financial writes. Readiness does not prove correctness; check current policy/index versions, representative audited results and negative authorization probes separately. Missing telemetry is unknown, not healthy.

## 3. Five alerts and triage

Thresholds are proposed, linked to Lesson 6.4 service-level definitions. A critical privacy or authorization incident overrides ordinary thresholds. Record alert time, scope, release, trace IDs, action, responsible role and verification evidence.

| Alert | Example trigger | Triage and containment | Recovery evidence / escalation |
|---|---|---|---|
| High latency | P95 >5s for 10 minutes with adequate volume | Check end-to-end spans, provider errors, queue time and retries. Bound retries; isolate unhealthy dependency. | Deadline compliance returns; no quality or safety regressions. Page SRE and dependency owner. |
| Low accuracy | Audited accuracy <98% with adequate representative labels | Verify grader and source version; compare retrieval, context, tools and candidate release. Disable affected advice or route to review. | Policy owner verifies corrected cases and regression suite; monitor subgroup quality. |
| Human queue backlog | Oldest pending review >15 business minutes | Inspect queue age, reviewer availability, deduplicated pending cases and expiry. Escalate staffing; preserve approval requirement. | Queue age recovers, no expired approvals executed. Operations owner. |
| MCP server down | Three consecutive failed non-mutating probes | Check network, identity, endpoint health and tool schema compatibility. Isolate affected capabilities; keep authorized read-only functions if independent. | Approved read probe succeeds, forbidden probe denied; reconcile pending writes. Integration owner. |
| Budget exhausted | Ordinary reliability error budget >=100% | Confirm SLI denominator and time window; freeze discretionary releases; investigate burn and correlate recent changes. | Approved corrective release and verified service recovery. Service owner/SRE. |

If financial outcome is unknown, do not assume failure. Reconcile by logical operation ID with authoritative backend. Use incident commander for widespread harm. Never suppress necessary review to meet an escalation target.

## 4. Refund tool HTTP 403 — 15-minute triage

0–2 min: acknowledge; identify affected tenants/capability, release and trace IDs. Distinguish isolated expected denial from a widespread change in authorized cases. 2–5 min: inspect redacted policy reason, verified identity, action, resource scope and approval state. 5–8 min: if expected denial, preserve it and communicate appropriate next steps; if unexpected or uncertain, restrict affected write path through approved incident control. 8–11 min: compare approved IAM binding, token audience/scope, MCP configuration and recent changes; consult identity owner. Never expose tokens or elevate broad privileges. 11–15 min: perform only preapproved repair or compatible rollback, otherwise escalate with evidence. Test in a safe fixture: authorized request allowed, unauthorized and cross-tenant requests denied, expired approval denied. Do not submit a live refund as a health test. Reconcile any dispatched operations before restoration. Record whether resolution or containment was achieved. Actual resolution within 15 minutes is not guaranteed or tested.

## 5. Rollback procedure — example Kubernetes deployment

Prerequisites: incident authorization, known causal release, compatible approved target, current mandatory policy and schema compatibility, and safe handling of in-flight operations. Restrict affected writes through the approved control plane first. The following illustrative procedure rolls back only the application deployment; it is not a complete multi-component release rollback. If configuration, model, index or tool versions changed independently, use the approved compatible release manifest instead. If previous model is retired, use approved fallback or manual path.

```sh
kubectl config current-context
kubectl -n customer-service rollout history deployment/agent-api
kubectl -n customer-service rollout history deployment/agent-api --revision=7
```

Revision 7 is an example only. Verify that this exact revision is the approved compatible fallback before continuing. Authorized incident operator only:

```sh
kubectl -n customer-service rollout undo deployment/agent-api --to-revision=7
kubectl -n customer-service rollout status deployment/agent-api --timeout=180s
kubectl -n customer-service get deployment agent-api
```

Expected: successful rollout and desired replicas ready. If status fails, stop and escalate rather than repeatedly undo. Verify manifest versions, readiness, read-only test, negative authorization tests, policy fixtures and quality signals. Reconcile outstanding transactions. Restore writes only after independent authorization and explicit incident-owner decision. A rollback cannot reverse committed financial effects or advice already delivered.

## 6. Escalation contacts and SLA

Role-based placeholders: replace with actual approved roster links and tested channels before handoff. Example acknowledgement targets, not contractual commitments.

| Role / routing destination | Proposed acknowledgement | Responsibility |
|---|---|---|
| Primary SRE on-call | 5 min critical | Initial diagnosis and containment |
| Backup SRE / incident commander | 10 min or primary unavailable | Coordinate major incident |
| IAM/security on-call | 10 min critical | Unexpected authorization failures, disclosure |
| MCP/integration on-call | 15 min | Backend/tool failure and reconciliation |
| Claims/refund policy owner | 30 min urgent | Verify policy interpretation and affected advice |
| Operations/review lead | 15 min during review coverage | Reviewer capacity, customer correction |
| Service owner | 30 min major | Recovery decision and communications |

Use the approved paging system's escalation policy; no real contact details are supplied. If an owner is unavailable, escalate to backup and keep risky operations disabled. Customer communications require authorized channels. Acknowledgement is not resolution.

## 7. Known issues and workarounds

| Symptom | Safe workaround | Prohibited shortcut |
|---|---|---|
| Provider timeout | Bounded retry for safe reads; fallback or abstain | Replay uncertain writes |
| Stale retrieval | Disable affected policy answers; approved manual source | Invent policy or restore obsolete rules |
| Missing approval | Queue or escalate | Auto-approve after timeout |
| MCP unavailable | Isolate tool; route to manual workflow | Direct privileged backend call |
| Invalid output | Reject/repair within bounded attempts | Return unvalidated financial claims |
| Missing evaluation labels | Mark measurement incomplete and investigate | Treat absent errors as zero |

## 8. Incident closure and maintenance

Record root cause, affected business outcomes, containment, remediation, version changes, regression evidence, customer correction needs, residual risks and authorized restoration. Hold blameless review for material incidents. Update runbook after each relevant release or incident; exercise periodically with an unfamiliar engineer. The owner must verify contacts, command validity and read-only probes. Track time to safe containment, time to recovery, escalation correctness and unauthorized actions. No approvals or rehearsal results are claimed.
