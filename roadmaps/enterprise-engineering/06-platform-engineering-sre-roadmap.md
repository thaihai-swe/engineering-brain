---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 06 — Platform Engineering & SRE Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Reliable delivery, operational excellence and developer enablement.

Prerequisites: 02, 03, 05. Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 06.01 | Platform Engineering Fundamentals | Internal developer platforms, product thinking and golden paths | Define developer personas and platform outcomes | Planned |
| 06.02 | Developer Experience & Service Catalog | Ownership, templates and onboarding | Register and scaffold a sample service | Planned |
| 06.03 | CI/CD & Release Engineering | Immutable artifacts, promotion and approvals | Build a repeatable release pipeline | Planned |
| 06.04 | GitOps & Configuration Management | Desired state, reconciliation and drift | Reconcile a sandbox deployment from Git | Planned |
| 06.05 | Progressive Delivery | Canary, blue-green, feature flags and rollback | Abort a canary on synthetic SLO breach | Planned |
| 06.06 | SRE Fundamentals & SLOs | SLIs, objectives, error budgets and burn rates | Define request-based SLOs and alerts | Planned |
| 06.07 | Observability Platform Engineering | Metrics, logs, traces, cardinality and retention | Deploy correlated telemetry with redaction | Planned |
| 06.08 | Incident Management & On-call | Severity, roles, escalation and communication | Conduct a timed incident tabletop | Planned |
| 06.09 | Reliability & Chaos Engineering | Failure hypotheses, blast radius and abort criteria | Inject approved sandbox dependency faults | Planned |
| 06.10 | Capacity & Performance Engineering | Load testing, saturation and forecasting | Find a safe workload envelope | Planned |
| 06.11 | Operational Automation & Toil | Runbooks, automation safety and manual overrides | Automate a reversible operational task | Planned |
| 06.12 | Backup & Continuity Operations | Recovery drills, dependency maps and reconciliation | Measure end-to-end restore readiness | Planned |
| 06.13 | Platform Security & Supply Chain | Artifact trust, policy gates and tenancy | Reject an unapproved artifact in CI | Planned |
| 06.14 | Platform Cost & Service Ownership | Cost allocation, chargeback and ownership | Produce per-service cost and ownership reports | Planned |
| 06.15 | Platform & SRE Reference Architecture | Self-service, reliability and governance | Deliver a golden path with tested incident runbooks | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–05):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 06–10):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 11–15):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Self-service service delivery platform and SLO dashboard.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

## Exit criteria

- [ ] Every guide authored and technically reviewed against relevant official documentation.
- [ ] Practical examples executed in isolated environments; results captured, not inferred.
- [ ] Positive, negative, failure and security tests pass where applicable.
- [ ] Capstone demonstrates the stated phase objective and business invariants.
- [ ] ADRs record alternatives, consequences and review triggers.
- [ ] Production readiness gaps and residual risks are explicitly documented.

## Guide authoring standard

Follow the shared [12-section standard](README.md#guide-authoring-standard). Keep technology versions, assumptions, source links and validation limitations explicit.

## Official starting references

- https://learn.microsoft.com/en-us/devops/
- https://sre.google/books/
- https://opentelemetry.io/docs/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
