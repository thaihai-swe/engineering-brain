---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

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
