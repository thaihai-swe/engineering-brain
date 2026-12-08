---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# CCDV-P — Claude Certified Developer Professional Learning Roadmap

I recommend building our CCDV-P learning program around **production engineering, implementation, debugging, and agent fleet operations**, rather than repeating the solution architecture curriculum we developed for CCAR-P.

Anthropic's new CCDV-P exam guide, version 1.0, is effective November 2026. It emphasizes operating Claude-powered applications, agents and workflows reliably at production scale, including supervision of coding-agent fleets. [Official exam guide](https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794947325/Claude_Certified_Developer-Professional_Exam_Guide.pdf)

## 1. CCAR-P versus CCDV-P

| Dimension | CCAR-P | CCDV-P |
|---|---|---|
| Primary role | Solution architect | Senior AI / software engineer |
| Main responsibility | Design and justify solutions | Implement, operate and optimize solutions |
| Agent architecture | Architecture selection | Runtime implementation and orchestration |
| Integration | Integration design | Production-grade integration code |
| Security | Risk and control architecture | Runtime security enforcement |
| Evaluation | Evaluation strategy | Automated evaluation infrastructure |
| Reliability | Recovery design | Debugging and incident resolution |
| Claude Code | Team enablement | Parallel coding-agent fleet management |
| Main deliverables | Architecture documents and ADRs | Working software, tests, traces and operational evidence |

Our previous CCAR-P lessons and labs provide a substantial conceptual foundation. For CCDV-P, we should revisit those concepts at the implementation level and devote more time to topics that were not deeply covered before.

## 2. Official examination blueprint

| Domain | Content domain | Weight | Official skills | Proposed lessons |
|---|---|---:|---:|---:|
| D1 | Advanced Agent Architecture and Orchestration | 17% | 4 | 6 |
| D2 | Production Integration, Reliability, and Knowledge Grounding | 20% | 4 | 7 |
| D3 | Observability and Production Monitoring | 12% | 3 | 4 |
| D4 | Advanced Debugging and Incident Response | 10% | 2 | 3 |
| D5 | Evaluation Engineering and Quality Assurance | 12% | 3 | 5 |
| D6 | Cost and Latency Optimization at Scale | 8% | 2 | 4 |
| D7 | Runtime Guardrails and Production Security | 11% | 3 | 5 |
| D8 | Agent Fleet Operations for Software Delivery | 10% | 4 | 6 |
| **Total** | | **100%** | **25** | **40** |

Source: [Official CCDV-P exam guide, v1.0, sections 4–6](https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794947325/Claude_Certified_Developer-Professional_Exam_Guide.pdf).

| Exam parameter | Official specification |
|---|---|
| Questions | 70 (60 scored, 10 unscored) |
| Duration | 120 minutes |
| Format | Scenario-based single- and multiple-response questions |
| Passing score | 720 on a 100–1,000 scaled range, not a raw 72% |
| Fee | US$175 before applicable discounts |
| Validity | 12 months |
| Prerequisite | No required prior certification; CCDV-F is recommended preparation |

The proposed curriculum below is our own learning plan, not an official Anthropic course. Verify registration eligibility and current policies through Partner Academy before booking.

## 3. Learning program structure

| Stage | Scope | Units |
|---|---|---:|
| Phase 0 | Developer foundations bridge | 4 |
| Phases 1–8 | Eight professional domains | 40 |
| Phase 9 | Integrated engineering labs | 8 |
| Phase 10 | Production capstones | 2 |
| **Total** | **Planned learning units** | **54** |

```mermaid
flowchart TD
    F[Foundation bridge] --> A[Agent runtime and orchestration]
    A --> B[Integration and retrieval]
    B --> C[Observability]
    C --> D[Debugging and incident response]
    D --> E[Evaluation engineering]
    E --> G[Cost and latency]
    G --> H[Runtime security]
    H --> I[Coding agent fleets]
    I --> J[Integrated labs and capstones]
    J --> K[Exam review]
```

Security and evaluation are introduced from the first implementation, then expanded in their dedicated domains. The diagram shows study order, not a recommendation to defer safeguards until late in development.

## 4. Phase 0 — Developer foundations bridge

We will treat prior CCAR-P knowledge as familiarity, not proof of developer proficiency.

| Lesson | Topic | Practical focus |
|---|---|---|
| F0.1 | Python SDK and Messages API | Message lifecycle, structured output, streaming, usage and stop reasons |
| F0.2 | Tool use and agent execution | Tool contracts, tool results, execution loops, Agent SDK and Managed Agents boundaries |
| F0.3 | Claude Code and MCP fundamentals | Settings, CLAUDE.md, Skills, hooks, permissions and client/server basics |
| F0.4 | Engineering baseline | Async Python, HTTP, Git, pytest, CI, fixtures and secret handling |

These four bridge lessons refresh assumed knowledge. They are not a claim of exhaustive CCDV-F blueprint coverage.

## 5. Phase 1 — Advanced Agent Architecture and Orchestration (17%)

Goal: implement agent execution that remains bounded, recoverable and understandable over long-running tasks.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 1.1 | Workflow, Agent and Harness Selection | Architecture selection |
| 1.2 | Supervisor–Worker and Parallel Orchestration | Multi-agent orchestration |
| 1.3 | Delegation, Context Isolation and Human Approval | Multi-agent orchestration |
| 1.4 | Durable Execution, Sessions and Checkpoint Recovery | Durable execution |
| 1.5 | Context Compaction, Editing and Persistent Memory | Context and memory |
| 1.6 | Cache-Safe Instructions and Large Tool Catalogs | Context and memory |

**Engineering artifact:** a bounded agent runtime with typed handoffs, resumable checkpoints and independent approval enforcement. Compare fixed workflows against agentic alternatives using measured workload evidence. Test worker failure, cancellation, restart, model-version compatibility and isolation.

## 6. Phase 2 — Production Integration, Reliability, and Knowledge Grounding (20%)

Goal: operate Claude integrations at scale without confusing different failure classes or compromising evidence quality.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 2.1 | API Failure Classification and Safe Fallback | Reliability engineering |
| 2.2 | Timeouts, Retries, Circuit Breakers and Recovery | Reliability engineering |
| 2.3 | Rate Limits, Token Throughput, Queues and Backpressure | Scale and throughput |
| 2.4 | Batch Pipelines, Tenant Quotas and Capacity Planning | Scale and throughput |
| 2.5 | Remote MCP, Authentication and Tool Contract Versioning | MCP and change management |
| 2.6 | Model/Prompt Migration, Platform Parity and Progressive Delivery | MCP and change management |
| 2.7 | Production RAG, Agentic Search and Grounding Diagnostics | Retrieval and grounding |

**Engineering artifact:** a resilient integration gateway with separate rate-limit, refusal and truncation paths; tenant-aware scheduling; versioned tools; and a retrieval pipeline with chunking, embeddings, hybrid ranking, citations and uncertainty handling. Validate first-party and cloud-platform capabilities against current documentation rather than assuming feature parity.

## 7. Phase 3 — Observability and Production Monitoring (12%)

Goal: make model, harness, tool and retrieval behavior observable without unnecessarily retaining confidential content.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 3.1 | Distributed Agent and Tool Tracing | Telemetry and instrumentation |
| 3.2 | Token, Cache, Cost and Privacy-Aware Telemetry | Telemetry and instrumentation |
| 3.3 | SLIs, SLOs, Drift Detection and Alert Design | Monitoring and alerting |
| 3.4 | Sampling, Aggregation and Failure-Cohort Analysis | Trace analysis |

**Engineering artifact:** an instrumented runtime with correlated spans, structured events, content-capture controls and a quality/cost dashboard. Measure systemic failures by release, task, tenant and dependency while avoiding uncontrolled logging of prompts or sensitive reasoning content.

## 8. Phase 4 — Advanced Debugging and Incident Response (10%)

Goal: isolate failures using evidence rather than changing prompts or models speculatively.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 4.1 | Multi-Turn and Multi-Agent Failure Diagnosis | Complex failure diagnosis |
| 4.2 | Model, Harness, Tool and Retrieval Fault Isolation | Complex failure diagnosis |
| 4.3 | Incident Triage, Mitigation, Rollback and Learning Loops | Incident response |

**Engineering artifact:** a reproducible diagnostic harness and incident replay suite. Investigate nondeterminism, refusal handling, malformed tool results and grounding defects. Convert confirmed incidents into regression fixtures, monitoring improvements and postmortem actions.

## 9. Phase 5 — Evaluation Engineering and Quality Assurance (12%)

Goal: build trustworthy automated evaluation infrastructure that can block unsafe releases.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 5.1 | Golden Datasets, Coverage and Regression Suites | Evaluation system design |
| 5.2 | Deterministic, Retrieval and Agent Outcome Evaluation | Evaluation system design |
| 5.3 | LLM Judge Calibration, Bias and Rater Agreement | LLM-as-judge |
| 5.4 | CI/CD Evaluation Gates and Suite Maintenance | Evaluation system design |
| 5.5 | Online Evaluation, A/B Experiments and Feedback | Online quality measurement |

**Engineering artifact:** an evaluation CLI and CI gate with held-out datasets, task-specific metrics, calibrated semantic grading and regression reporting. Include position bias, judge-version drift, dataset contamination and saturation checks. Withhold merge or release gating authority until the evaluator is sufficiently validated.

## 10. Phase 6 — Cost and Latency Optimization at Scale (8%)

Goal: minimize total cost per acceptable outcome while satisfying quality, safety and latency constraints.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 6.1 | Fleet Cost Modeling, Forecasts and Tenant Budgets | Cost architecture |
| 6.2 | Model Routing, Cascades and Batch Economics | Cost architecture |
| 6.3 | Prompt Cache Strategy and Cache Diagnostics | Cost architecture |
| 6.4 | TTFT, End-to-End Latency and Parallel Execution | Latency engineering |

**Engineering artifact:** a benchmark and budget service reporting real usage when available, cache creation/read behavior, time to first token (TTFT), total latency and cost per accepted outcome. Evaluate streaming, cache checkpoints and effort tuning without assuming every optimization preserves quality.

## 11. Phase 7 — Runtime Guardrails and Production Security (11%)

Goal: keep the application safe even when the model follows malicious instructions or produces invalid actions.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 7.1 | Layered Guardrails, PII Redaction and Refusal Handling | Runtime guardrails |
| 7.2 | Deterministic Tool Gates, Hooks, Sandboxes and Approval | Runtime guardrails |
| 7.3 | Prompt Injection, Tool/Memory Poisoning and Data Egress | Threat defense |
| 7.4 | Adversarial Testing, Secure MCP and Guardrail Calibration | Threat defense |
| 7.5 | Workload Identity, Federation, Secrets and Audit | Identity, secrets and audit |

**Engineering artifact:** a policy gateway, isolated execution environment and synthetic adversarial test suite. Include false-positive/false-negative analysis, authorized-recipient restrictions and resource-level access control. Use OWASP and NIST guidance as engineering references, not automatic compliance claims.

## 12. Phase 8 — Agent Fleet Operations for Software Delivery (10%)

Goal: supervise multiple coding agents without sacrificing engineering quality, security or human accountability.

| Lesson | Topic | Official skill area (short label) |
|---|---|---|
| 8.1 | Task Decomposition and Parallel Coding Agents | Parallel engineering orchestration |
| 8.2 | Git Worktree Isolation, Merge Strategy and Fleet Telemetry | Parallel engineering orchestration |
| 8.3 | Independent Verification and AI Code Review Calibration | Verification and code review |
| 8.4 | Headless, Goal-Driven and Scheduled Agent Runs | Unattended operations |
| 8.5 | Event-Driven CI Agents, Checkpoints and Escalation | Unattended operations |
| 8.6 | Enterprise Claude Code Configuration and Shared Skills Governance | Organization-wide configuration |

**Engineering artifact:** a coding-agent fleet sandbox with isolated worktrees, bounded task execution, protected merge gates, event-driven jobs and governed shared configuration. Cover managed policies, MCP allowlists, gateway routing and telemetry. Test conflicting changes, worker failures, review backlog and unsafe merge attempts.

## 13. Phase 9 — Eight integrated engineering labs

The labs integrate the domain lessons into reproducible engineering deliverables. They are worked demonstrations, not mandatory quizzes.

| Lab | Title | Required evidence |
|---|---|---|
| L01 | Durable Multi-Agent Runtime | Restart recovery, isolation and approval tests |
| L02 | Resilient Multi-Tenant Claude Gateway | Failure classification, quota isolation and load results |
| L03 | Production Observability Stack | Correlated traces, dashboard and cohort diagnosis |
| L04 | Incident Investigation and Recovery | Reproduced fault, verified mitigation and regression test |
| L05 | Automated Evaluation and CI Gate | Golden dataset, calibrated judge and blocked bad candidate |
| L06 | Cost and Latency Benchmark | Paired quality, token, cache and latency measurements |
| L07 | Runtime Security and Red Team | Negative authorization and synthetic exfiltration tests |
| L08 | Parallel Coding-Agent Fleet | Worktree isolation, controlled merges and independent review |

Each lab should include source code, automated tests, execution instructions, observed results, limitations and the associated blueprint mapping.

## 14. Phase 10 — Two production capstones

### Capstone A — Production Banking AI Assistant

Build a governed, multi-tenant assistant with permission-aware retrieval, a human-review queue, safe mock financial operations, fault recovery, telemetry, evaluation gates and usage budgets. Reuse the Week 15/16 banking design where appropriate; do not merely reproduce its documentation.

**Completion evidence:** end-to-end tests, authorization and idempotency checks, quality comparison, incident replay, cost/latency report and deployment runbook.

### Capstone B — Enterprise Coding-Agent Fleet

Build an engineering delivery workflow in which agents receive scoped tasks, work in isolated Git worktrees, execute independent verification and submit changes through controlled review and merge gates. Add unattended CI incident triage and organization-level configuration governance.

**Completion evidence:** reproducible parallel runs, merge conflict recovery, reviewer calibration, fleet telemetry, policy enforcement and a documented human escalation path.

The first capstone demonstrates operating AI applications; the second demonstrates operating AI agents that build software. Both are intentionally included because CCDV-P covers both responsibilities.

## 15. Proposed 16-week study schedule

| Week | Focus |
|---|---|
| 1 | Foundation bridge |
| 2–3 | D1 — Agent orchestration + L01 |
| 4–5 | D2 — Production integration + L02 |
| 6 | D3 — Observability + L03 |
| 7 | D4 — Debugging + L04 |
| 8–9 | D5 — Evaluation + L05 |
| 10 | D6 — Optimization + L06 |
| 11–12 | D7 — Security + L07 |
| 13–14 | D8 — Agent fleet operations + L08 |
| 15 | Capstone A |
| 16 | Capstone B and blueprint review |

This is a suggested sequence, not a fixed deadline. Adjust the pace according to actual implementation and review effort.

## 16. Teaching and artifact standards

Every lesson will cover the objective, first principles, architecture, implementation walkthrough, positive and negative tests, operational trade-offs, enterprise scenario, exam reasoning and limitations. Exactly one lesson per response, with no mandatory knowledge checks or quizzes.

Each lesson will have a complete Markdown offline edition using the same canonical text as the chat response: identical headings, explanations, tables, code, results and caveats. Visual-only elements will be represented in Markdown/Mermaid with their underlying information preserved. Code artifacts will be separate when useful.

Local mocks, actual execution, real model usage and production verification must be clearly distinguished. Never invent results or present simulated metrics as actual API performance. Live experiments require the appropriate environment, credentials and authorization.

## 17. Official resources and next step

Use the [official exam guide](https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794947325/Claude_Certified_Developer-Professional_Exam_Guide.pdf), [Claude API documentation](https://platform.claude.com/docs), [Claude Code documentation](https://code.claude.com/docs), [MCP specification](https://modelcontextprotocol.io/specification), and [Pearson certification program](https://www.pearsonvue.com/us/en/anthropic.html) as primary references. Verify feature availability and versions when each lesson is prepared.

**Recommended starting point: F0.1 — Python SDK and Messages API.** Then proceed through all eight domains in order. The roadmap maps all 25 official skill areas to 40 proposed professional lessons, with four bridge lessons, eight labs and two capstones. This is a curriculum coverage plan, not proof of exam readiness or a guarantee of certification success.
