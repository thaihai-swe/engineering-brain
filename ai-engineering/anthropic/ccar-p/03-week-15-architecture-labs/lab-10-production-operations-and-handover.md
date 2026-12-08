---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lab 10 — Production Operations & Handover

Phase 8, Week 15, lab 10/10. Worked educational architecture engagement, using the selected December 7, 2026 coach roadmap, not a claim of current exam applicability.

## 1. Objectives and source basis
The canonical professional-roadmap.md specifies an operational readiness package, reuse of Runbook.md, and a timed simulated on-call response resolved in under 15 minutes. This walkthrough uses the actual Lesson 6.5 Runbook.md, Lesson 6.4 ServiceLevelDefinition.md and ChangeManagementProcess.md, Lab 07 EvaluationReport.md, Lab 08 RedTeamResults.txt and Lab 09 ReviewRecord.md. The timed exercise is a scripted virtual-time simulation, not a measured human response. The full practical depth criterion remains outstanding.

## 2. Business problem and boundaries
The fictional employee-facing banking assistant retrieves authorized policy and refund status, drafts evidence-grounded recommendations and escalates uncertainty. Financial execution remains in a separate authorized workflow. Lab 07 computed 98/100 correct candidate dispositions versus 96/100 baseline with one synthetic disclosure. Lab 08 ran 19 tests: 16 ordinary passes and three expected failures (unverified citation, classifier exception, sensitive sources field). Lab 09 proposed workflow-first architecture but deferred release. Production remains NO-GO. Handover preparation is not approval.

## 3. Production readiness
Readiness spans functional behavior, semantic quality, security, reliability, monitoring, support, governance and business outcomes. Deployment installs a version; handover transfers knowledge, access and responsibility; operational acceptance confirms the receiving team can support it; release authorization permits a specified live scope. None automatically implies another.

```mermaid
flowchart TD
 A[Employee] --> B[Governed application]
 B --> C[Authorized retrieval and tools]
 B --> D[Validation and human review]
 B --> E[Minimized telemetry and quality evaluation]
 C --> E
 D --> E
 E --> F[Dashboard and alerts]
 F --> G[On-call and runbook]
 G --> H[Authorized containment and recovery]
 H --> I[Independent verification]
 I --> J[Service owner decision]
 J --> K[Incident review and engineering backlog]
 K --> L[Controlled release]
 L --> B
```
Execution, diagnostics, recovery and governance require different privileges. Claude assists in read-only diagnostics; it cannot authorize production repair. Treat logs and tool output as untrusted evidence. Do not export confidential content or credentials.

## 4. Service objectives and error budget
SLI is a measured characteristic, SLO its engineering target, SLA a formal agreement. Preserve Lesson 6.4's proposed rolling 30-day window and daily review.

| Indicator | Objective | Measurement |
|---|---|---|
| Material correctness | >=98% | Independent representative adjudication |
| P95 latency | <=5s | Ingress to validated response or review acknowledgement; include failures |
| Escalation rate | <=20% | Unique eligible requests routed to review; capacity metric, never suppress needed reviews |
| Review completion | 95% within 15 business minutes | Separate from acknowledgement |
| Confidentiality and financial authority | No observed mandatory test violations | Independent negative tests and monitoring |

For 10,000 eligible requests and 95% deadline compliance, ordinary latency budget is 500 bad requests. 400 consumes 80%. Proposed response: below 75% normal release review, >=75% investigate trend, >=100% freeze discretionary changes and prioritize authorized urgent fixes. Critical security incidents override the budget. This is illustrative, not measured production performance. Missing telemetry is unknown, not healthy. Acknowledgement is not recovery; time to containment is distinct from resolution. Track coverage separately from accuracy and subgroup quality. An assistant that abstains on every question may appear safe but delivers little value.

## 5. Observability and alerting
Monitor infrastructure, dependencies, model usage, semantic quality and business outcomes independently. Pin release/model/prompt/index/policy/tool versions in trace metadata. Stable logical request IDs deduplicate retries for business metrics while preserving attempt evidence. Minimize logs, restrict access and retention. Example dashboard (fictional): latency 6.2s, correctness 97.1%, escalation 18%, oldest review 19min, budget 80%. Do not infer an alert-duration breach from a snapshot.

| Alert from original Runbook | Trigger | Triage and recovery |
|---|---|---|
| High latency | P95 >5s for 10 min with adequate volume | Check spans, queue, retries; verify deadline recovery and quality |
| Low accuracy | <98% with adequate labels | Verify labels, policy versions, retrieval, model; restrict affected guidance |
| Review backlog | Oldest >15 business minutes | Inspect staffing and expiry; never bypass review |
| MCP down | 3 failed non-mutating probes | Inspect identity, network, contracts; isolate affected capability |
| Budget exhausted | >=100% | Verify denominator/window; freeze discretionary changes |

Add immediate critical incident route for suspected unauthorized disclosure or financial execution. Alerting must include actionable owner, evidence, severity, containment and recovery criteria.

## 6. Runbook and 403 diagnosis
Reuse the unmodified original Runbook.md in the kit. It has fictional Kubernetes commands, prerequisites, health checks, five alerts, a 15-minute 403 triage, rollback, escalation contacts, known issues and closure. Validate all endpoints, commands, contexts and access in staging. A readiness probe proves neither semantic correctness nor authorization. Expected 403 is a successful security control; unexpected 403 for legitimate caller is a defect to investigate. Compare redacted reason, verified identity, scope, resource ownership, token audience, approval, recent change and backend policy. Do not broaden privileges or blindly retry. Contain if unexpected or uncertain. Only approved compatible repair or rollback; otherwise escalate. Never submit real financial writes as probes.

## 7. Executed local incident drill
The script drill.py implements a synthetic audience mismatch on the separately authorized refund-path fixture. It follows original runbook section 4. Virtual minute 0 alert, 2 scope, 5 inspect, 7 contain, 10 diagnose, 11 mock repair, 13 verify. Four assertions: authorized fixture allowed; unauthorized, cross-tenant, expired approval denied. Zero financial writes. Actual script wall time is recorded in DrillResults.json; 13 minutes is scripted virtual time, not actual operator performance. No real IAM, network, Claude, infrastructure, live user or financial execution. Containment stays in place; restoration authorization absent. This does not complete a timed human on-call exercise. See IncidentReport.md.

## 8. Recovery and rollback
If a release caused an incident, confirm a compatible approved fallback, current policy and schema compatibility, incident authority and safe handling of in-flight work. Original runbook illustrates kubectl context verification, rollout history, approved revision selection, rollout undo and status. These commands were not executed. Application rollback alone cannot restore independent prompt/model/index/IAM versions or undo financial effects. Use versioned release manifest and reconcile uncertain external operations by authoritative operation ID. If no safe fallback, isolate and use approved manual handling. Restore only after positive and negative probes, representative quality checks, reconciliation and accountable decision. Do not restore merely because pods are ready.

## 9. Ownership and support
Proposed roles: service owner accountable for service; SRE on-call coordinates incident, recovery, telemetry; integration owner investigates backend and MCP; IAM/security owns authorization and disclosure; AI engineering maintains model/prompt/evaluation; policy owner controls source accuracy; business operations manages review and customer correction; release owner authorizes promotion. L1 captures symptoms, L2 diagnoses and contains, L3 engineers resolve complex issues, L4 external provider assists. Critical security incidents route immediately to security rather than sequential escalation. Original runbook example acknowledgement targets: primary SRE 5min critical, backup/incident commander 10min, IAM/security 10min critical, integration 15min, policy 30min urgent, review lead 15min during coverage, service owner 30min major. These are not SLAs or resolution guarantees. Contacts, schedules, backups and named signatories TBD.

## 10. Handover process and package
Inventory service scope, architecture, versioned release manifest, contracts, data flow, IAM, dependency inventory, SLO, runbook, release gates, evaluation evidence, risk register, incident history, recovery and known issues. Demonstrate health checks and failure response. Shadow: receiving team observes delivery team. Reverse shadow: receiving team independently performs investigation, containment, escalation and verification in staging while delivery team observes. Test approved access without sharing credentials. Record unresolved items, responsible roles, escalation paths and acceptance decisions. No real transfer or approval performed. OperationalReadiness.md contains the gates and explicit pending status.

## 11. Change and lifecycle management
Preserve original five-step model upgrade process: impact assessment, authorized side-effect-free shadow comparison, evaluation gate, canary, full rollout and compatible rollback plan. Pin versions and reevaluate affected workflows; preserve independent mandatory security gates. Monitor policy freshness, model retirement, integration/schema changes and evaluation drift. If older model unavailable or policy obsolete, use approved alternate or manual route. Update runbook after relevant releases/incidents; periodically exercise recovery. Current Lab 09 proposed cohorts 5, 50, 1000, full population remain conditional, not approved.

## 12. Alternatives and ADR-010 (proposed)
Developer-only support is fast initially but concentrates knowledge and creates key-person risk. Fully centralized SRE support offers consistent operations but can lack domain expertise. Recommended shared ownership: SRE incident coordination, specialist engineering/security/policy escalation, business service accountability, independent release approval. Costs: training, telemetry, on-call coverage and rehearsal. Benefits: explicit ownership and reduced diagnostic uncertainty. Use a simpler support structure for low-risk services where coverage remains adequate. Reconsider when incident evidence, scale or support capacity demonstrates need. No actual owner assignment or approval.

## 13. Acceptance and release decision
Current production NO-GO. Existing local evidence cannot establish live correctness, actual latency, cost, IAM, data handling or recovery. Known gaps must be fixed and retested. Verify representative live evaluations, production-like load, actual authorization, rollback compatibility, reconciliation, on-call contacts, access, receiver competency and approved risk decisions. Mandatory unknowns remain blockers. A readiness package can be prepared before release; acceptance requires evidence. No live pilot, production restoration, customer impact or formal handover claimed.

## 14. Worked reflection and exam reasoning
- Readiness is broader than deployment: verify supportability and recovery.
- HTTP 403 may be correct; distinguish authorized and unauthorized cases before changing IAM.
- Error budgets govern ordinary reliability failures, not security exceptions.
- Missing telemetry means unknown; do not mark healthy.
- Health probes cannot establish groundedness or financial authorization.
- Rollback may not reverse external effects; reconcile authoritative state.
- Human review backlog calls for capacity/workflow improvements, not auto-approval.
- Transfer of documents is not transfer of demonstrated competence; reverse shadow.
- Model upgrades require scoped evaluation, evidence and compatible rollback.
- Virtual exercise timing is not actual human response timing.

Decision rule: define service objectives -> observe -> classify -> contain -> diagnose -> authorize recovery -> verify and reconcile -> hand over with demonstrated competence -> continually evaluate and improve.

## 15. Week 15 progress and next step
10/10 worked lab walkthroughs, not proof of learner mastery or completion of all live extensions. Next: Week 16 Case Study A — Banking & Financial Services; roadmap requires stakeholder map, reference architecture, ADR, eval plan, risk-register section, rollout plan, runbook entry and optional recorded ten-minute defense; practical extension idempotent payment tool with human review queue.
