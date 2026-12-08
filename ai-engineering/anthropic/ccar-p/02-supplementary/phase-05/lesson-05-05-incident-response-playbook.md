---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# IncidentResponsePlaybook.md — Claude-Assisted Customer Service

**Status:** Educational reference; not approved for a live organization.  
**Scenario:** Fictional banking employee-support assistant providing AI-assisted refund guidance.  
**Owner assignment:** Assign actual named people and tested on-call routing before production.  
**Related lesson:** `CCAR-P-Lesson-5.5-Responsible-AI-and-Risk-Operations.md`.

## 1. Incident classification matrix

| Severity | Definition/example | Containment |
|---|---|---|
| SEV-1 Critical | Confirmed unauthorized financial operation; broad confidential-data disclosure; severe widespread harm | Immediate incident command, revoke affected tool capabilities, isolate/shutdown unsafe functionality, preserve evidence |
| SEV-2 High | Wrong refund advice delivered to multiple customers with material potential harm | Disable affected advice/auto-send feature, scope population, human correction workflow, risk/compliance escalation |
| SEV-3 Moderate | Wrong material advice detected before delivery; isolated bounded defect | Quarantine case, fix and add regression, monitor related traffic |
| SEV-4 Low | Minor cosmetic wording error without material impact | Quality backlog with trend monitoring |

Severity must be reassessed as evidence emerges; these are sample classifications, not official regulated thresholds.

## 2. Detection and alert routing

| Source | Alert route | Evidence |
|---|---|---|
| Employee flag or customer complaint | Operations queue and AI on-call; escalate based on materiality | Case identifier, communication status, source version |
| Grounding/freshness anomaly | Retrieval owner, AI on-call | Policy index, effective date, trace ID |
| Tool authorization failure or suspicious write | Security/platform on-call | Authorization record, operation ID, backend audit |
| Privacy disclosure | Security + Privacy + Legal/Compliance | Minimized incident record and controlled evidence |
| Fairness/accessibility disparity | Responsible AI/accessibility lead | Reviewed sample and uncertainty estimates |

No generic inbox substitutes for verified on-call contacts, alternates, and escalation tests.

## 3. Triage: incorrect refund advice

1. **Record:** Open an incident, identify reporter/time, preserve trace ID and any actually sent advice. Establish whether the advice was draft, transmitted, acted upon, or associated with committed financial changes.
2. **Assign provisional severity:** Start from plausible customer impact; do not wait for statistical significance.
3. **Contain:** Disable auto-send or affected refund-advice capability. If payments may be affected, independently deny unsafe tools and reconcile outstanding work.
4. **Establish authority:** Retrieve signed/approved policy effective for the customer's event date. Compare exact clause and exceptions against the advice.
5. **Scope:** Search logs/trace metadata for policy version, prompt/model revision, product, language, and affected customer cases using privacy-aware queries.
6. **Route decisions:** Business owner coordinates correction, operations handles affected cases, incident commander records decisions, and legal/compliance evaluates any notification obligations.
7. **Fix root cause:** Identify earliest broken contract: ingestion, metadata, retrieval, context assembly, prompt, model, validation, employee action, or tool gate.
8. **Verify recovery:** Add incident replay to locked regression suite; run privacy, fairness, authorization and performance checks; approve guarded canary before re-enabling.
9. **Close only after:** Customer remediation status is verified, root cause and follow-up control owners are recorded, and residual risks are accepted by authorized roles.

## 4. Rollback, disable and shutdown

- **Prompt rollback:** Restore last approved, pinned prompt only when prompt change is implicated; run regression tests.
- **Index rollback/repair:** Rebuild or revert policy index after confirming authoritative effective-dated sources. Do not restore known obsolete content.
- **Feature-flag disable:** Disable refund advice or auto-send; route to validated human manual workflow.
- **Tool permission shutdown:** Revoke payment/refund capability at independent authorization gateway; verify in-flight commands and reconcile outcomes.
- **Full shutdown:** Required if impact scope is unknown and no narrower containment is proven safe; maintain verified alternate support path.

**Never** equate “Claude instructed not to do it” with revocation of capability. Rollback cannot reverse customer communications or committed financial transactions.

## 5. Blameless post-incident review template

- Incident ID / severity / commander / detection and containment timestamps:
- Impacted users and segments / confirmed vs suspected impact:
- Timeline, including source/model/prompt/tool versions:
- What was wrong and authoritative policy evidence:
- What controls detected, missed, or contained the issue:
- Five whys (system contributors, not personal blame):
  1. Why did affected outcome occur?
  2. Why did the preceding control fail?
  3. Why was that control absent or ineffective?
  4. Why did verification not catch the gap?
  5. What governance or ownership process permitted it?
- Immediate correction and customer remediation evidence:
- Corrective/preventive actions, **actual assigned** owners and agreed due dates:
- New evaluation cases / evidence of tests run:
- Residual risk, approval and communication record:
- Follow-up review date and closure criteria:

## 6. Monthly responsible AI measurement

| Measure | Example denominator | Required companion analysis |
|---|---|---|
| Refusal rate | Eligible assistant requests | Refusal correctness and task mix |
| Escalation rate | Eligible handled cases | Appropriateness, severity and work queue |
| User complaint rate | Completed interactions | Complaint accessibility and substantiation |
| Bias/fairness samples | Cases in each lawfully assessed segment | Sample size, error severity, confidence intervals, legitimate case differences |
| Evidence-support error rate | Adjudicated material claims | Policy version and tool-source breakdown |
| Accessibility completion | Audited end-to-end tasks | Keyboard, assistive technology, alternate channel |
| Incident time to contain | Incidents with known detection and containment timestamps | Compare by severity |
| Remediation closure | Confirmed affected cases | Verified correction, not only notice sent |

Publish summaries with access controls and appropriate aggregation. Do not invent numerical targets without the bank's risk approval.

## 7. Re-enablement checklist

- [ ] Authoritative policy/source corrected and versioned.
- [ ] Material claims tested against effective-dated source evidence.
- [ ] Incident-specific regression tests added and passed.
- [ ] Tool permissions and approval rules verified.
- [ ] Privacy, fairness, and accessibility risks reviewed.
- [ ] Impacted customer cases assessed; remediation underway or completed under authorized oversight.
- [ ] Named decision-maker signs risk acceptance and guarded restart.
- [ ] Monitoring and escalation routing validated.
- [ ] Incident evidence and review stored in approved location.

**References:** NIST AI RMF (https://www.nist.gov/itl/ai-risk-management-framework); NIST MANAGE (https://airc.nist.gov/airmf-resources/playbook/manage/); Anthropic model system cards (https://www.anthropic.com/system-cards); OWASP Excessive Agency (https://genai.owasp.org/llm2026/llm032026-excessive-agency/).
