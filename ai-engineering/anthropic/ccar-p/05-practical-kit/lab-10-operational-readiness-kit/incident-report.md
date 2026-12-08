---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Tabletop incident report — synthetic 403

Scenario derived from Lesson 6.5 Runbook section 4. Fictional separately authorized refund-path fixture (not an assistant write tool). Authorized synthetic request denied because audience binding differs from known approved fixture. No live users, financial transactions, tokens, or infrastructure.

| Virtual minute | Step |
|---:|---|
| 0 | Alert: authorized fixture returns 403 |
| 2 | Scope affected capability and release/trace |
| 5 | Compare expected denial and unexpected denial |
| 7 | Contain affected path |
| 10 | Confirm mock audience mismatch |
| 11 | Apply simulated compatible repair |
| 13 | Verify four probes and zero writes |

Results: authorized fixture allowed; unauthorized, cross-tenant and expired-approval fixtures denied. Mock fault resolved at virtual minute 13, not measured human resolution. Actual script runtime in DrillResults.json. Containment remains active; no live restoration authorization. Real service requires security/IAM owner involvement, verified configuration, approved change, representative probes and reconciliation. If repair unavailable by minute 15, maintain containment and escalate rather than broadening privileges.

Corrective action proposals: version IAM binding, test token audience and scope before release, rehearse with receiving on-call team, add regression cases and update runbook. No owners or dates assigned.
