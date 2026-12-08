---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 1.5: Architecture Tradeoffs and Decision Records

**Certification:** Claude Certified Architect – Professional (CCAR-P)  
**Blueprint:** v1.1, effective December 7, 2026  
**Curriculum:** Phase 1 / Week 2 / Lesson 1.5  
**Mode:** Deep Dive — no required quizzes or knowledge checks  
**Status:** Teaching material, not an official Anthropic examination item

## Learning objectives and scope

The installed certification coach's `professional-roadmap.md` specifies:

- **1.5.1:** Quality, latency, cost, and reliability trade-offs, using explicit constraint weighting.
- **1.5.2:** Build versus buy versus managed platform (notably Amazon Bedrock and Google Vertex AI), including total cost of ownership (TCO).
- **1.5.3:** Architecture Decision Records (ADRs): format, evidence, and alternatives.
- **Scenario:** Choose a Claude deployment architecture for a regulated enterprise and document that choice.
- **Design defense:** Explain the chosen deployment against the challenge, “Why not managed?”

This lesson primarily develops Domain 1 architectural judgment, with natural connections to integration, governance, operations, and evaluation. Exam mapping should not be interpreted as an official prediction of a particular question.

## 1. Architecture is constrained optimization, not technology preference

A solution architect does not ask, “Which platform is the best?” before understanding the operational and regulatory constraints. The useful question is: **Which feasible architecture produces the best measured business outcome under the constraints that cannot be violated?**

Examples of **hard gates**: a required inference location, approved data processing arrangements, authorization and audit controls, access to a required model feature, and an obligatory human approval boundary. A hard gate is not a trade-off. If a candidate cannot meet it, exclude the candidate, regardless of its weighted score.

Examples of **soft objectives**: answer quality above a floor, lower p95 latency, lower total cost, faster delivery, model portability, operational simplicity. These can be compared only after feasibility gates have been passed.

A repeatable selection procedure:

1. Define business outcomes and critical use cases.
2. Document regulatory and security *requirements* without presuming which platform satisfies them.
3. Define measurable quality, latency, availability, throughput, and cost targets.
4. Build a feasible candidate shortlist; collect platform-specific evidence.
5. Apply a weighted decision matrix to the feasible candidates.
6. Perform sensitivity analysis, including adverse traffic and vendor changes.
7. Record decision, rejected alternatives, evidence gaps, consequences, triggers for revisiting, and owners *only when known*.

### Hard gates before scoring

| Gate | Evidence to request | Why it matters |
|---|---|---|
| Inference geography | Exact model, endpoint, regional processing guarantees, routing mode | A cloud region label alone may not tell you where inference occurs. |
| Data handling | Data-use terms, retention controls, training commitments, logging, subprocessors | “No training” and “no retention” are not identical. |
| Regulatory eligibility | Applicable agreements, assurance reports, legal/compliance review | A general certification is not the same as approval for your workload. |
| Model and feature availability | Model ID, tool features, context/window limits, quotas, regional support | Names and features can vary by surface and region. |
| Identity/security | IAM/identity mapping, encryption, private networking, audit export | Security must be enforceable outside the prompt. |
| Recovery | Timeout, retry, idempotency, fallback, incident ownership | Production failures affect user outcomes. |

## 2. Quality, latency, cost, reliability: the four-dimensional trade-off

### Quality

Quality is use-case-specific, not merely a model benchmark. For a customer-support assistant, measure grounded factual accuracy, cited-evidence correctness, abstention behavior, harmful or policy-disallowed actions, and human-review burden. A platform may support the same model family but differ in quotas, feature rollout, and integration behavior. Measure the actual end-to-end system, not only standalone model quality.

### Latency

End-to-end latency includes authentication, retrieval, model queueing, token generation, tool calls, validation, and external systems. The p95 latency target is usually more meaningful than mean latency for customer-facing experiences. Parallel calls can reduce critical path time but raise concurrency, token usage, rate-limit pressure, and aggregate costs. A regionally constrained deployment may have different latency and capacity characteristics than global routing.

### Cost

The unit price per token is only one cost component. Include model input/output usage, prompt caching where supported, batch/offline processing, retried calls, retrieval infrastructure, event queues, logging, monitoring, platform charges, networking/egress, engineering maintenance, compliance audits, support, vendor management, and eventual migration. Do not assume that the same Claude model costs the same on every surface.

### Reliability

Reliability requires a defined SLO and a recovery strategy: retry only safe operations; reconcile timed-out external writes with idempotency keys; manage quotas, overload, dependency outages, model version changes, incident procedures, and degraded-mode behavior. Availability guarantees must be checked by product, contract, geography, and endpoint.

### A fictional trade-off matrix

Assume two candidates have **already passed all hard gates**. Higher normalized scores are better, from 1 to 5. The values below are deliberately invented *for teaching only*, not platform benchmarks or measured results.

| Criterion | Weight | Candidate A: direct first-party API | Candidate B: cloud-managed deployment |
|---|---:|---:|---:|
| Quality and feature fit | 0.30 | 5 | 4 |
| p95 latency | 0.20 | 4 | 3 |
| TCO | 0.20 | 4 | 3 |
| Reliability/operations | 0.20 | 3 | 5 |
| Delivery fit | 0.10 | 4 | 5 |
| **Weighted score** | **1.00** | **4.10** | **3.90** |

Calculation: `sum(weight × score)`. The 0.20 score difference is fragile: small shifts in weights or ratings can reverse the outcome. A decision memo should include why the weights were selected, the method behind each score, and sensitivity ranges; scores without data do not prove superiority.

**Useful sensitivity test:** Increase reliability weight or stress the incident-response assumptions, then recalculate. If the winner changes easily, plan a proof-of-concept rather than claiming certainty.

## 3. Build vs buy vs managed: what is actually being compared?

“Build” versus “buy” is too blunt for Claude deployments. Distinguish the layers:

- **Application/workflow:** Almost always custom to the organization's process, permission model, and outcome definitions.
- **Model inference surface:** Anthropic first-party API, Amazon Bedrock, Google Cloud's Vertex AI partner-model serving, and other eligible offerings.
- **Enterprise controls:** Cloud IAM, private networking, policy services, logging, data controls, secrets, observability, and billing.
- **Agent runtime:** Self-managed application/orchestration versus provider-managed agent services where available and appropriate.

Buying managed inference does **not** buy a complete safe, compliant business workflow. The organization still owns domain authorization, data minimization, evaluation, approval semantics, incident response, and overall accountability.

### First-party Claude API

Potential advantages: direct Anthropic developer surface and features, straightforward starting experience, and alignment with first-party documentation. Potential constraints: how the enterprise integrates billing/IAM/networking and residency controls, and whether each required service or feature is available under its commercial terms. Anthropic documents geography-specific data residency options; the first-party API is global by default, so **do not presume strict regional inference automatically**.

### Amazon Bedrock

Potential advantages: integration with AWS IAM, AWS account governance, and existing cloud controls. Important qualification: Bedrock has **in-region**, **geographic cross-region**, and **global cross-region** inference options with different processing-boundary implications. Global profiles should not be represented as strictly regional. Verify the exact Claude model, specific AWS Region, inference mode, capacity, and any feature differences. **Anthropic-operated Claude Platform on AWS is a distinct offering from AWS-operated Amazon Bedrock**; they must not be merged into one row without qualification.

### Google Cloud Vertex AI partner models

Potential advantages: integration with Google Cloud projects/IAM and adjacent data/ML services. Important qualification: model and endpoint availability, regional or multi-region routing, compliance scope, pricing, and API support must be verified for the exact model and location. Google has described US/EU multi-region Claude endpoints; that does not prove availability in every country or geography.

### Comparison checklist — research fields, not blanket promises

| Dimension | Direct Claude API | Amazon Bedrock | Google Cloud Vertex AI |
|---|---|---|---|
| Who operates serving | Anthropic | AWS-operated Bedrock inference | Google Cloud partner model serving |
| Identity & billing | Anthropic account/workspaces and associated integrations | AWS account/IAM/billing | GCP project/IAM/billing |
| Inference location | Check configured first-party residency offering | Check exact region + in-region/geo/global profile | Check exact regional or multi-region endpoint |
| Model versions | Anthropic catalog | Bedrock regional/model catalog | Vertex AI publisher-model catalog |
| Pricing | Anthropic price schedule, including optional geography premium | AWS Bedrock pricing / applicable throughput | Google Cloud Vertex AI pricing |
| Compliance | Check service terms, assurance documentation, workload-specific review | Check service- and region-specific scope | Check service- and region-specific scope |
| Operations | App owner still owns workflow reliability | App owner still owns workflow reliability | App owner still owns workflow reliability |

**Do not claim any platform is inherently HIPAA, MAS, GDPR, or other regulation compliant.** A regulatory outcome requires workload-specific controls, agreements, and review. Certifications and contractual programs are evidence inputs, not universal authorization.

## 4. Total cost of ownership (TCO)

A practical 12-month TCO model:

```
TCO = inference + platform_services + networking
    + engineering_build + engineering_maintenance
    + security_and_compliance + monitoring_and_incidents
    + support_and_procurement + migration_and_exit
```

For a fictional support pilot, compare annual *illustrative* planning estimates, not vendor quotations:

| Annual cost component (fictional USD) | Direct | Managed cloud |
|---|---:|---:|
| Inference | 90,000 | 105,000 |
| Cloud/network/observability | 25,000 | 22,000 |
| Engineering integration + operations | 120,000 | 75,000 |
| Security/compliance/vendor review | 35,000 | 25,000 |
| Migration/exit reserve | 15,000 | 20,000 |
| **Illustrative annual TCO** | **285,000** | **247,000** |

This example shows why the service with lower model charges can still have higher TCO. The estimates are fictional and cannot justify a real purchase. Real analysis must price actual token distributions, cached/uncached input, output length, failed calls, traffic peaks, regional routing, staffing, and contracts.

**Break-even intuition:** If the managed platform saves $55k annually in engineering/security effort but adds $15k in model/exit costs, its net benefit is $40k in this simplified scenario. Validate the dependency assumptions and account for risk, not only averages.

## 5. Architecture Decision Records: a durable decision, not a sales pitch

An ADR records *why* the architecture was chosen at a point in time. It protects future maintainers from losing constraints and trade-offs. It does not substitute for a complete detailed design or a regulatory sign-off.

Recommended fields:

1. **ID / title / status / date:** Proposed, accepted, superseded, etc. Never claim approval that has not occurred.
2. **Context:** Business problem, alternatives, constraints, current-state systems, assumptions.
3. **Decision drivers:** Hard gates, weighted priorities, relevant evidence.
4. **Decision:** What is proposed, with deployment and runtime boundaries.
5. **Alternatives considered:** Fair comparison; explain rejection or deferral.
6. **Consequences:** Positive, negative, and neutral costs and operating duties.
7. **Risks and mitigations:** Failure modes, controls, residual risks.
8. **Validation plan:** Tests, proof-of-concept, acceptance thresholds, owners if actually assigned.
9. **Revisit triggers:** New model feature, change in geography, rising costs, new regulation, unacceptable SLO.
10. **Evidence links:** Documentation and measured PoC results; separate known facts from estimates.

### Example ADR — Regulated bank knowledge assistant

**ADR-001: Proposed inference deployment for employee policy assistant**  
**Status:** Proposed — not approved  
**Context:** A fictional bank operates core workloads on AWS, needs restrictive document access, has a regional processing requirement still awaiting legal interpretation, and aims to deliver grounded summaries to authenticated employees. No autonomous payments or account changes are permitted.

**Decision drivers:** (1) pass agreed processing-location rules; (2) preserve IAM and data access boundaries; (3) demonstrate answer quality; (4) meet p95 latency and availability targets; (5) minimize 12-month TCO.

**Proposed decision:** Pilot Claude through **Amazon Bedrock using an explicitly selected eligible in-region configuration**, subject to confirmation that the target model, required inference Region, service agreements, feature set, and operational quotas meet the bank's requirements. Retrieval remains in the bank's authorized document service. A deterministic orchestrator handles authentication, access filters, structured responses, evidence checking, and human escalation. No irreversible write tools are exposed to Claude.

**Alternatives:**

- *Direct Anthropic Claude API*: potentially simpler access to some first-party capabilities. Deferred pending data processing, geography, enterprise integration, and comparable TCO evidence.
- *Claude on Vertex AI*: credible if the bank uses GCP; lower initial infrastructure fit in this fictional AWS-centric organization. Do not reject based on imagined performance differences.
- *Self-hosted open model*: potentially greater infrastructure control, but adds hosting/model-operations load and requires separate quality, safety, licensing, and economic analysis. Not equivalent to self-hosting Claude model weights.
- *Anthropic-operated Claude Platform on AWS*: separately assess if offered for the required geography and contract. It is not interchangeable with Bedrock.

**Consequences:** Existing AWS account patterns may simplify some security and accounting workflows; provider-specific adapters and service dependencies can increase switching cost. Bedrock routing modes and model availability must be rechecked during upgrades. Responsibility for access controls, evidence, evaluation, and approvals stays with the bank.

**Risks/mitigations:**

- Wrong inference profile → use allowlisted model/region/profile identifiers; block global routing if it violates the confirmed rule.
- Quota/throttling → load-test, backoff with jitter, capacity planning, degraded-mode response.
- Ungrounded answers → source-bound evaluation, abstention rules, human exception handling.
- Unauthorized retrieval → application-side tenant/user authorization, adversarial access tests.
- Model behavior drift → pinned model versions where possible, golden-set regression tests, rollback plan.
- Incomplete audit evidence → structured decision/event logs with sensitive-data minimization.

**Acceptance evidence before approval:** Legal/security review of the exact processing configuration, successful authorization isolation tests, representative quality evaluation, load/SLO test, failure-injection drill, cost simulation, incident runbook, and explicit operational ownership. **No approvals or measurements are asserted here.**

**Revisit triggers:** compliance change, model/feature availability change, unexpected geographic routing, >20% planning-cost variance, or failed agreed quality/SLO gates. The 20% threshold is a fictional illustrative governance choice.

### Defend the decision: “Why not managed?”

In this example, the proposed choice **is managed inference** through Bedrock, but not fully managed business logic. A good response is:

> We are using managed inference for model serving and our established AWS governance integration, while retaining application-level control of retrieval permissions, workflow state, and approval gates. Managed inference reduces some infrastructure responsibilities; it does not eliminate our accountability for domain security, evaluation, and operational evidence. We will reject this choice if exact geography, model, feature, or SLO evidence does not satisfy the gates.

If an interviewer instead argues for **first-party API rather than managed cloud**, acknowledge possible first-party feature and developer-experience benefits, but require comparable evidence of legal processing boundaries, quality, latency, cost, and operations before switching. A professional ADR describes a contingent choice, not a permanent winner.

## 6. Architecture sketch and responsibility boundary

```mermaid
flowchart TD
    U[Authenticated employee] --> G[Bank API gateway]
    G --> A[Application authorization and workflow]
    A --> R[Permission-filtered retrieval]
    R --> A
    A --> M[Claude via chosen model-serving surface]
    M --> A
    A --> V[Source and policy validation]
    V --> H{Human escalation needed?}
    H -->|Yes| Q[Authorized reviewer]
    H -->|No| O[Response to employee]
    Q --> O
    A --> T[Traces and audit events]
    V --> T
```

The cloud provider operates its model-serving boundary; the application owner enforces identity, retrieval permissions, evidence acceptance, and downstream business actions. The exact request/data processing pathway must be validated rather than inferred from this conceptual diagram.

## 7. Reusable Python ADR dataclass (standard library)

The roadmap's optional coding activity asks for the six core fields `title`, `status`, `context`, `decision`, `consequences`, and `alternatives_considered`. The following example uses no Claude credentials and is not a regulatory compliance validator.

```python
from dataclasses import dataclass, asdict
from typing import List
import json

@dataclass(frozen=True)
class ArchitectureDecisionRecord:
    title: str
    status: str
    context: str
    decision: str
    consequences: List[str]
    alternatives_considered: List[str]

    def to_json(self) -> str:
        return json.dumps(asdict(self), indent=2, ensure_ascii=False)

adr = ArchitectureDecisionRecord(
    title="HIPAA-regulated application: direct Claude API vs Bedrock",
    status="Proposed — pending security/legal review",
    context=("Fictional US healthcare application handles PHI; "
             "required agreements and service scope not yet verified."),
    decision=("Evaluate Bedrock with an eligible approved inference profile "
              "as the leading pilot candidate; do not deploy PHI until "
              "agreements, controls, and feature support are confirmed."),
    consequences=[
        "Potential integration with existing AWS IAM and operations.",
        "Must validate geography, service eligibility, audit, and contract scope.",
        "Application still owns authorization, evaluation, and logging controls."
    ],
    alternatives_considered=[
        "Direct first-party Claude API — assess contracts, residency, integration, TCO.",
        "Vertex AI — assess eligibility and GCP operational fit."
    ],
)

print(adr.to_json())
```

**HIPAA note:** Whether a particular service is suitable for PHI depends on the current covered-service scope, appropriate business associate agreements (where applicable), organization controls, and professional legal/compliance review. The example does not assert that any service is automatically authorized for PHI.

### How to improve the dataclass for production documentation

Add immutable ADR ID, creation date, revision history, links to decision evidence, assumptions, measured test results, approvers only after actual authorization, and supersedes/superseded-by references. Keep approval state separate from authoring state to avoid an AI-generated document being mistaken for signed policy.

## 8. Common examination traps

1. **Scoring a noncompliant candidate highly.** Hard gates disqualify before scoring.
2. **Choosing lowest token price.** Use end-to-end TCO and cost distribution.
3. **Equating cloud platform residency with data residency.** Check exact inference routes and endpoint configurations.
4. **Assuming a certification equals workload compliance.** Validate contracts, control responsibilities, and geography.
5. **Confusing Bedrock with Claude Platform on AWS.** Operating and feature characteristics differ.
6. **Treating an ADR as a one-time justification.** Maintain revisit triggers, evidence, and lifecycle updates.
7. **Inventing data.** Mark scores, capacity assumptions, and costs as estimated until verified.
8. **Assuming managed inference delegates business accountability.** It does not.
9. **Ignoring model version rollout.** Feature and region parity must be explicitly checked.
10. **Using weights to conceal risk.** Thresholds, uncertainty, and sensitivity must be visible.

## 9. Professional architect's decision heuristic

**Gate → Measure → Compare → Stress-test → Record → Validate → Revisit.**

First remove options that violate requirements. Compare feasible candidates against weighted outcomes using evidence. Challenge uncertain assumptions. Publish a *proposed* ADR with alternatives and consequences. Approve only after designated decision-makers review sufficient evidence. Revisit when the environment changes.

## 10. Key takeaways

- No platform is “best” without a stated workload, geography, regulatory context, and business objective.
- Hard constraints outrank soft weighted scores.
- Quality, latency, cost, and reliability are measured system properties, not marketing labels.
- Bedrock, Vertex AI, direct Anthropic API, and Anthropic-operated Claude Platform on AWS are distinct deployment options.
- Managed inference reduces some infrastructure burden but does not solve domain authorization, business rules, or evaluation.
- TCO includes engineering, compliance, operations, and exit costs.
- An ADR makes assumptions, alternatives, evidence gaps, risks, and revision triggers explicit.

### Optional depth activities from the roadmap (not assigned or scored)

- Compare current official platform documentation on inference geography, pricing, regional models, and contracts.
- Extend the dataclass with approval and evidence metadata.
- Recalculate the illustrative decision matrix under different reliability weights.
- Explain why a managed provider can cost more in tokens but less overall, or the reverse.

## References and provenance

**Skill source:** `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md` → Lesson 1.5. This supplies the lesson objectives and exercise framing; example financial numbers and ADR scenarios are expressly fictional.

**Official product references (checked November 22, 2026):**

- Anthropic Claude API pricing: https://platform.claude.com/docs/en/about-claude/pricing
- Anthropic data residency: https://platform.claude.com/docs/en/manage-claude/data-residency
- Anthropic-operated Claude Platform on AWS: https://platform.claude.com/docs/en/build-with-claude/claude-platform-on-aws
- Amazon Bedrock regional model availability: https://docs.aws.amazon.com/bedrock/latest/userguide/models-region-compatibility.html
- Amazon Bedrock cross-region inference: https://docs.aws.amazon.com/bedrock/latest/userguide/cross-region-inference.html
- Google Cloud Claude on Vertex AI (partner models): https://cloud.google.com/vertex-ai/generative-ai/docs/partner-models/use-claude
- Google Cloud Claude multi-region endpoints: https://cloud.google.com/blog/products/ai-machine-learning/multi-region-endpoints-for-claude-available-on-vertex-ai

**Source discipline:** Official documentation describes available configuration options; suitability for any regulated deployment must be validated with exact product, geography, model, contracts, and account-specific evidence. No real platform benchmarking or regulatory approval has been performed for this teaching lesson.
