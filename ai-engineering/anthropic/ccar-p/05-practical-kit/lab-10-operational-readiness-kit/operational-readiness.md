---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Operational readiness package — proposed, not accepted

Scope: employee-facing banking assistant, workflow-first, read-only authorized tools, separately governed financial execution. Candidate NO-GO. Operational handover preparation does not authorize live service.

| Gate | Evidence | Status |
|---|---|---|
| Architecture and scope | Labs 01–09; ADR-009 | Proposed |
| Material correctness >=98% | Live representative evaluation | Missing; synthetic disposition score is not sufficient |
| Confidentiality and financial authority | Independent end-to-end negative tests | Blocked: Lab 07 synthetic disclosure and Lab 08 three known reference gaps |
| P95 <=5s | Representative load test | Missing |
| Monthly OPEX <=$6,000 and handling <=7 min | Business and finance validation | Missing |
| SLO and alert definitions | ServiceLevelDefinition.md and Runbook.md | Proposed |
| Incident recovery | DrillResults.json | Mock fault resolved at virtual minute 13; human timing not verified |
| Operational access and contacts | Tested roster, approved identities | Missing |
| Compatible rollback and reconciliation | Staging rehearsal | Missing |
| Receiving-team competency | Reverse shadowing | Missing |
| Data handling and risk acceptance | Authorized decision records | Missing |
| Release and handover authorization | Named accountable signatories | Pending |

## Ownership (roles proposed only)
Service owner accountable for overall service; SRE for incident coordination, alerts and recovery; AI engineering for model/prompt/evaluation; IAM/security for authorization; data/policy owner for source versions and entitlements; integration owner for dependencies; business operations for reviewer capacity and customer remediation; release owner for promotion. Actual roster, coverage, backup and approvals TBD.

## Handover process
Inventory release manifest, component contracts, dependencies, access roles, known defects, evaluations and runbooks. Demonstrate health checks and incident containment in staging. Receiver performs reverse shadowing and explains escalation, rollback compatibility, uncertain effect reconciliation and evidence collection. Verify access without sharing credentials. Record open gaps and owners. Accept operational responsibility only through explicit authorized decision; production release remains a separate gate.

## Known release blockers
Lab 07 fixture: 98/100 exact dispositions, one simulated disclosure. Lab 08: 16 ordinary passes and three expected failures (unknown citation, classifier exception, sensitive source field). Live quality, security, load, cost and human rehearsal absent. Do not mark these closed. No production restore or approval simulated as real.
