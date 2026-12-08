---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Phased rollout — Proposed
Adapted from Lesson 6.3 cohorts and durations; no actual dates or approvals. The stricter Lab 01 banking targets apply before live exposure; this intentionally differs from the lower early-stage quality floors of the original teaching example.

| Stage | Users | Planning duration | Exit evidence |
|---|---:|---|---|
| Offline remediation | 0 | TBD | Fix disclosure root cause and three reproduced gaps; independent security and quality regression, approved processing, actual latency/cost evidence, recovery rehearsal |
| Internal alpha | 5 | 2 weeks | Controlled read-only scope; validated controls, usability, reviewer capacity, no critical violations, measured quality and latency |
| Limited pilot | 50 | 4 weeks | Representative outcomes, adoption and feedback, review capacity, no critical violations, sustained quality and latency |
| Regional rollout | 1,000 | 4 weeks | Representative load, subgroup evaluation, recovery drills, measured cost and handling time |
| Full production | TBD | Ongoing | Accountable authorization, continuing evaluation and all service targets |

Every live phase requires mandatory security coverage, zero observed critical violations, independently assessed material correctness >=98%, P95 <=5s under applicable workload, approved scope and demonstrated containment. Sample sizes and uncertainty must be justified; no observed failures does not prove safety. Operating-cost ceiling $6,000/month incremental and 7-minute handling-time target assessed with representative usage and realistic projected/full-scale costs before expansion. If evidence is inadequate, hold. Time elapsed is not approval. Proposed roles: business owner, security/privacy, service owner, engineering, operations and release authority; actual assignments pending.

Rollback: freeze expansion, disable affected capability server-side, preserve minimized evidence, route users to approved manual process, reconcile external effects, investigate exposure, remediate, retest and authorize restoration. Do not assume rollback undoes disclosure. Never restore a known unsafe baseline. Critical failure triggers immediate containment; noncritical breaches follow approved windows. Feedback loop: capture trace-linked feedback, adjudicate labels, prioritize defects, regression-test and review gate evidence.
