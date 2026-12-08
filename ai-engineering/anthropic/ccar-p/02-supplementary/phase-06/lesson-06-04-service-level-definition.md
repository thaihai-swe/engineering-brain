---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# ServiceLevelDefinition

Educational proposed specification; no approval or implementation claimed.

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

