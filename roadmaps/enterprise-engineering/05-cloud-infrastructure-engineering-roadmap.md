---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 05 — Cloud & Infrastructure Engineering Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Reproducible, secure infrastructure and cloud deployment.

Prerequisites: 02, 04 (security foundations recommended). Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 05.01 | Cloud Architecture Fundamentals | IaaS, PaaS, SaaS, shared responsibility and regions | Select a deployment model using cost and risk evidence | Planned |
| 05.02 | Cloud Landing Zones & Governance | Accounts, subscriptions, policy and resource hierarchy | Design isolated dev/test/prod environments | Planned |
| 05.03 | Infrastructure as Code | Terraform or Bicep, state, modules and drift | Plan, deploy and destroy a sandbox reproducibly | Planned |
| 05.04 | Cloud Networking | VPC/VNet, routing, DNS, private endpoints and firewalls | Verify private connectivity and denied routes | Planned |
| 05.05 | Cloud Identity & IAM | Workload identity, roles and least privilege | Deploy using narrowly scoped identity | Planned |
| 05.06 | Compute Architecture | VMs, app platforms, serverless and scaling | Compare hosting options for a payment API | Planned |
| 05.07 | Container Engineering | Images, multi-stage builds, runtime and registries | Build and scan a reproducible container | Planned |
| 05.08 | Kubernetes Fundamentals | Pods, deployments, services, probes and resources | Roll out a healthy service and test recovery | Planned |
| 05.09 | Kubernetes Production Architecture | Ingress, policies, autoscaling and disruption budgets | Exercise a controlled rollout and node drain | Planned |
| 05.10 | Cloud Data Platforms | Managed SQL, storage, caching and queues | Deploy private managed data dependencies | Planned |
| 05.11 | Cloud Resilience & Multi-region | Zones, regions, recovery and fencing | Perform a nonproduction recovery drill | Planned |
| 05.12 | Cloud Observability | Platform metrics, logs, traces and cost telemetry | Correlate infrastructure and application latency | Planned |
| 05.13 | Cloud Cost & Capacity Engineering | Budgets, utilization, rightsizing and unit economics | Estimate and measure cost per transaction | Planned |
| 05.14 | Infrastructure CI/CD & Change Control | Plans, approvals, promotion and rollback | Test a reviewed infrastructure change pipeline | Planned |
| 05.15 | Cloud Reference Architecture | Network, identity, compute, data and recovery | Deliver an IaC-based banking deployment | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–05):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 06–10):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 11–15):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Reproducible private cloud banking environment.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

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

- https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/
- https://learn.microsoft.com/en-us/azure/well-architected/
- https://kubernetes.io/docs/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
