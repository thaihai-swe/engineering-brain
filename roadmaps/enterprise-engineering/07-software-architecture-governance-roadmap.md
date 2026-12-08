---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 07 — Software Architecture & Governance Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Decision quality, evolvability and evidence-based enterprise governance.

Prerequisites: 01–06 (iterative use throughout). Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 07.01 | Architecture Fundamentals & Quality Attributes | Trade-offs, constraints and quality attribute scenarios | Write measurable scenarios for banking services | Planned |
| 07.02 | Requirements & Architecture Traceability | Functional and nonfunctional requirements, verification | Map requirements to design and test evidence | Planned |
| 07.03 | Architecture Styles & System Decomposition | Monoliths, services, event-driven and layered systems | Evaluate competing decompositions | Planned |
| 07.04 | Domain & Context Mapping | Bounded contexts, relationships and ownership | Create a context map and integration contracts | Planned |
| 07.05 | Architecture Decision Records | Context, options, consequences and review triggers | Record a reversible architecture decision | Planned |
| 07.06 | Architecture Documentation & Views | C4-style context, containers, components and deployment | Document a consistent architecture model | Planned |
| 07.07 | Architecture Evaluation & Trade-off Analysis | Risk, sensitivity points and scenario-driven reviews | Evaluate latency, security and availability trade-offs | Planned |
| 07.08 | Integration & Data Governance | Data contracts, lineage, residency and stewardship | Trace a financial record from origin to report | Planned |
| 07.09 | Evolutionary Architecture | Fitness functions, modularity and dependency enforcement | Automate a boundary and compatibility check | Planned |
| 07.10 | Enterprise Standards & Exceptions | Guardrails, risk acceptance and expiry | Design a controlled exception workflow | Planned |
| 07.11 | Technology Portfolio & Lifecycle | Selection, upgrades, deprecation and technical debt | Build a lifecycle and exit plan | Planned |
| 07.12 | Architecture Risk & Compliance Evidence | Controls, evidence, accountable owners and assurance | Map controls to tests without claiming certification | Planned |
| 07.13 | Architecture Change Impact Analysis | Dependencies, blast radius and migration sequencing | Assess a payment contract change | Planned |
| 07.14 | Architecture Review & Release Governance | Review gates, sign-off and production evidence | Run a mock architecture review board | Planned |
| 07.15 | Enterprise Architecture Reference Guide | Integrated business, application, data and technology views | Deliver a governed reference architecture | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–05):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 06–10):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 11–15):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Governed enterprise banking architecture portfolio.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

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

- https://learn.microsoft.com/en-us/azure/architecture/
- https://learn.microsoft.com/en-us/azure/well-architected/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
