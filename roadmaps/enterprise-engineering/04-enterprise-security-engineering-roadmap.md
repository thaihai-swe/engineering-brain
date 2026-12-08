---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 04 — Enterprise Security Engineering Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Threat-driven protection across application, data and infrastructure.

Prerequisites: 02. Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 04.01 | Security Architecture & Threat Modeling | Trust boundaries, assets, abuse cases and threat modeling | Produce a banking data-flow threat model | Planned |
| 04.02 | Identity & Authentication | Identity lifecycle, MFA, federation and credential handling | Verify authentication flows in a sandbox | Planned |
| 04.03 | Authorization & Access Control | RBAC, ABAC, policy enforcement and least privilege | Test cross-tenant denial and maker-checker rules | Planned |
| 04.04 | OAuth 2.0 & OpenID Connect | Token flows, PKCE, audience, issuer and scopes | Test an authorized client and invalid token cases | Planned |
| 04.05 | API & Web Application Security | Input handling, injection prevention, CSRF, CORS and SSRF defense | Run authorized negative security tests | Planned |
| 04.06 | Cryptography & Key Management | Encryption, hashing, signatures, rotation and custody | Rotate a test key and restore dependent data | Planned |
| 04.07 | Secrets & Workload Identity | Vaults, managed identities and short-lived credentials | Remove static credentials from a deployment | Planned |
| 04.08 | Database & Data Security | RLS, masking, classification and encryption boundaries | Verify tenant and sensitive-column access | Planned |
| 04.09 | Zero Trust & Network Security | Segmentation, explicit verification and service identity | Test permitted and denied service paths | Planned |
| 04.10 | Secure Software Supply Chain | Dependency scanning, SBOM, provenance and artifact signing | Verify artifact integrity and dependency policy | Planned |
| 04.11 | Cloud & Container Security | IAM, workload isolation, images and runtime policy | Scan and harden a lab container | Planned |
| 04.12 | Privacy & Data Governance | Minimization, retention, residency and access evidence | Build a data inventory and retention workflow | Planned |
| 04.13 | Security Monitoring & Incident Response | Audit, detection, triage and containment | Run a synthetic credential compromise tabletop | Planned |
| 04.14 | Security Testing & Assurance | SAST, DAST, dependency and authorization testing | Build gated security regression tests | Planned |
| 04.15 | Enterprise Security Reference Architecture | Layered controls, residual risks and recovery | Deliver a threat-to-control evidence matrix | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–05):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 06–10):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 11–15):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Defense-in-depth banking security baseline.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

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

- https://learn.microsoft.com/en-us/security/
- https://owasp.org/

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
