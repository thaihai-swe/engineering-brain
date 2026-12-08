---
status: learning
tags: [roadmaps, enterprise-engineering]
updated: 2026-12
---

# Phase 08 — AI Engineering & Agentic Systems Roadmap

[Master roadmap](README.md) | Status: **Planned — guide authoring and labs pending**

## Objective and prerequisites

Safe, evaluable AI capabilities integrated with enterprise systems.

Prerequisites: 02, 04, 06, 07. Phase numbers indicate recommended dependencies, not mandatory sequential completion.

## Decision guide sequence

Each row is one future or existing decision guide. The evidence column is an implementation target, not an executed result.

| # | Decision guide | Decision scope | Practical evidence | Status |
|---|---|---|---|---|
| 08.01 | AI Engineering Fundamentals | Model capabilities, limitations and task suitability | Define measurable AI use cases and non-AI alternatives | Planned |
| 08.02 | LLM Application Architecture | Model gateway, prompts, context and structured outputs | Build a bounded document assistant | Planned |
| 08.03 | Prompt & Context Engineering | Instruction hierarchy, context budgets and templates | Evaluate prompt changes on fixed examples | Planned |
| 08.04 | Retrieval-Augmented Generation | Chunking, embeddings, retrieval and citations | Measure retrieval and grounded answer quality | Planned |
| 08.05 | Knowledge & Memory Architecture | Source authority, retention, scope and provenance | Test memory isolation and deletion workflows | Planned |
| 08.06 | Tool Calling & Structured Workflows | Schemas, validation, authorization and failure contracts | Implement a read-only tool with validated arguments | Planned |
| 08.07 | Agent Architecture & Orchestration | Planning, state machines, bounded execution and delegation | Build a constrained multi-step workflow | Planned |
| 08.08 | Human-in-the-loop & Approval | Approval gates, escalation and irreversible actions | Prove unauthorized writes are rejected | Planned |
| 08.09 | Agent Security & Prompt Injection Defense | Untrusted content, least privilege and exfiltration prevention | Test malicious retrieved text in a sandbox | Planned |
| 08.10 | AI Evaluation & Testing | Golden datasets, rubrics, regression and adversarial tests | Compare versions using repeatable evaluation | Planned |
| 08.11 | Model Selection & Cost Engineering | Quality, latency, tokens, routing and budgets | Benchmark model candidates against a task suite | Planned |
| 08.12 | AI Observability & Reliability | Traceability, tool errors, fallback and monitoring | Diagnose a failed agent run without leaking secrets | Planned |
| 08.13 | AI Data Governance & Privacy | Consent, minimization, retention and residency | Document data paths and access boundaries | Planned |
| 08.14 | AI Deployment & Lifecycle Management | Version prompts, models, tools, evaluation and rollback | Canary a model configuration and revert safely | Planned |
| 08.15 | Responsible AI & Risk Governance | Risk tiers, limitations, oversight and accountability | Create risk register and release criteria | Planned |
| 08.16 | Enterprise AI & Agentic Reference Architecture | AI gateway, retrieval, tools, policy and human oversight | Deliver an auditable assistant for banking engineering | Planned |

## Learning milestones

- **M1 — Foundations (guides 01–06):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M2 — Implementation (guides 07–12):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.
- **M3 — Production integration (guides 13–16):** author/review guides, complete practical evidence for these topics, record decisions and unresolved risks.

## Capstone

**Auditable engineering assistant with read-only tools and human approval.** Reuse synthetic banking data and contracts from earlier phases where appropriate. Document component ownership, assumptions, failure modes, tests, and deployment/recovery instructions. Never use real customer data or credentials in laboratories.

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

- https://platform.openai.com/docs/
- https://learn.microsoft.com/en-us/azure/ai-services/
- https://www.nist.gov/itl/ai-risk-management-framework

These are starting points for research, not an exhaustive or version-verified bibliography. Verify specific APIs, support and licensing when authoring each guide.
