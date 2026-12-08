---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# ChangeManagementProcess

Educational proposed specification; no approval or implementation claimed.

## 8. ChangeManagementProcess.md — five-step model upgrade

### Step 1 — Impact assessment

Record the proposed model identifier, provider/platform, current release, intended benefit, affected workflows, prompt compatibility, context limits, tool schemas, structured output behavior, cost, latency, data handling, security and retirement deadlines. Determine whether a new model version can affect every workflow or a proven isolated component. Choose evaluation scope before running tests. Define baseline, candidate, acceptance criteria, rollback trigger and owner roles. Notify business, engineering, operations and risk stakeholders of changed behavior or operating requirements; obtain required approvals before live exposure. Do not claim approval merely because an assessment exists.

### Step 2 — Shadow test

Run the candidate against authorized representative production-like requests in isolation. Keep baseline answers user-visible. Disable candidate write effects, outbound messages, payment execution and shared mutable state; use simulated or read-only tools where appropriate. Apply data-processing permissions to shadow traffic as well as live traffic. Capture comparable scores, token cost, latency, tool behavior and output format. Shadow results cannot alone establish the real user experience or production load behavior.

### Step 3 — Evaluation gate

Compare on versioned held-out representative and adversarial cases, using deterministic validators, calibrated semantic graders and human adjudication. Assess grounding, policy correctness, refusal and escalation correctness, output schema, tool permissions, injection resistance, recovery, cost and latency. Verify critical negative cases and business effects. Block release for mandatory control failures. Document evidence, limitations, unresolved issues and the explicit go/no-go decision. A significant mean improvement does not outweigh a critical regression.

### Step 4 — Canary

Route a limited authorized cohort to the candidate. Pin release versions, preserve session compatibility and monitor metrics by cohort. Illustrative stages might be 1%, 5%, 25%, then broader exposure, but actual sizes and durations depend on traffic, risk and evidence. Define minimum sample and observation time before increasing exposure. Keep the baseline path available if safe. Stop immediately for confirmed critical safety failures; use predetermined operational thresholds and windows for noncritical regressions. Notify support staff and users appropriately about material workflow changes.

### Step 5 — Full rollout and rollback plan

Expand only after required approvals and evidence. Preserve a versioned release manifest and record deployment time, cohort, configuration and assessment. Monitor ongoing quality, cost and dependency health. Maintain a known-good compatible fallback, tested routing switch, and recovery plan for in-flight workflows. If the old model is retired or an old policy is invalid, use an approved alternate configuration or human/manual fallback rather than pretending rollback is possible. Reconcile uncertain financial operations before retrying. Correct downstream harm independently of reverting code.

