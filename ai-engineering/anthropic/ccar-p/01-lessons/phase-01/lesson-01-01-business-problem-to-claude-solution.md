---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 1.1: Business Problem to Claude Solution

**Track:** Claude Certified Architect – Professional (CCAR-P)  
**Curriculum:** Phase 1 — Solution Design & Architecture · Week 1  
**Exam baseline:** Guide v1.1, effective December 7, 2026  
**Teaching mode:** Deep Dive · one lesson · no mandatory knowledge checks

> **Lesson thesis:** Start with an observable business outcome and binding constraints, not a desire to deploy an agent. Delegate bounded language tasks to Claude where probabilistic interpretation adds measurable value; keep policies, authorization, side effects, and accountability in enforceable systems and appropriate human roles.

## 1. Learning objectives and exam alignment

The canonical `professional-roadmap.md` gives three components:

- **1.1.1** Business outcomes and AI suitability — recognize where deterministic software wins.
- **1.1.2** Functional and non-functional requirements (NFRs) — trace each material requirement to acceptance criteria.
- **1.1.3** Scope constraints, exclusions, and stakeholder-approved boundaries.

It also proposes a **customer-support automation discovery** scenario and classification across **rules engine, single-shot LLM, workflow, single agent, and multi-agent**. The roadmap includes optional reading, Python building, and teach-back work; those are *not* prerequisites for this lesson.

**Relevant exam objectives (coach-generated crosswalk, not official task IDs):** D1.1 (task delegation between humans and Claude), D1.2 (end-to-end architecture evaluation), D1.3 (architectural pattern selection), and D1.5 (value-based architectural decisions). Adjacent objectives: D4.2 (derive evaluations from business processes), D5.4 (human checkpoints), and D6.1 (unsupportable requirements and SLAs). The December guide assigns **18%** of the scored exam blueprint to Domain 1; this is the domain weight, not the weight of this lesson.

## 2. Begin with business discovery, not technology

An executive says: *“We need an AI agent to automate 80% of customer support.”* This is a solution proposal disguised as a requirement. An architect should unpack it:

1. **Current process:** What request categories arrive? What systems and staff handle them? Where do handoffs and failures occur?
2. **Baseline:** Contact volume, resolution time, cost per case, error/reopen rates, staff burden, complaints, and regulatory incidents.
3. **Desired outcome:** Reduce time to an accurate answer, cut manual case triage, improve consistency, or extend service coverage. These outcomes differ.
4. **Constraints:** Customer permissions, available evidence, human approval, irreversible effects, quality/latency/cost ceilings, language coverage, data boundaries, and retention.
5. **Success definition:** What *measurable* change makes the project worthwhile, and what must never regress?

A useful discovery statement follows: **For [user], when [trigger], reduce [business friction] by [observable outcome], while respecting [hard constraints], measured using [baseline and acceptance evidence].**

Example: “For contact-center staff answering published product-policy questions, reduce median research time from a measured baseline while preserving citation accuracy, access isolation, and mandatory human review for account-specific decisions.” Do not claim the baseline is known until measured.

### Value, feasibility, and risk are different dimensions

- **Value:** Will the change matter to customers, staff, or the business?
- **Technical feasibility:** Does the system have sufficiently current, authorized knowledge and a suitable integration path?
- **Operational feasibility:** Can the team evaluate, observe, escalate, and support it?
- **Risk acceptability:** Is residual risk within an explicit stakeholder-approved tolerance?

An impressive prototype can satisfy technical feasibility but fail risk acceptability or business value.

## 3. Decide whether Claude is appropriate

Claude is useful for language-heavy, ambiguous, variable, or judgment-support tasks: interpreting natural-language requests, summarizing long records, drafting grounded responses, extracting fields from heterogeneous documents, and helping an operator navigate information. It is **not** a replacement for a deterministic policy engine or a database transaction system.

| Task characteristic | Prefer | Why |
|---|---|---|
| Exact, stable rules and arithmetic | Deterministic code / rules engine | Repeatable, testable outcomes with no model uncertainty |
| Open-ended interpretation or writing, one bounded step | Single-shot Claude call (optionally with retrieved context) | Limited orchestration overhead |
| Known multistep process with checkpoints | Workflow | Explicit sequencing, validations, and predictable approval gates |
| Unknown steps requiring tool-choice and adaptation | Bounded single agent | Flexibility when the path cannot be fully specified |
| Truly independent specialist investigations with measurable gains from parallelism | Multi-agent system | Separation may help, but costs and coordination grow |

These are **selection tendencies, not rigid categories**. A workflow may contain a single model call; a single agent may call deterministic services. A deterministic rules engine is often the *control plane* around Claude rather than an alternative to the whole application.

**Decision heuristic:** Determine whether the task requires probabilistic interpretation; if yes, determine whether the steps are known; if unknown, ask whether model-directed tool selection is necessary; introduce multiple agents only after evidence that decomposition materially improves results.

### Five request classifications

1. **“Calculate an overdraft fee from a published table and balance.” → Rules engine.** Exact policy and arithmetic; Claude may explain the result but must not invent the fee.
2. **“Rewrite this approved reply in plain English.” → Single-shot Claude.** A bounded transformation with a human-review option.
3. **“Classify inquiry → retrieve approved policy → draft → validate citations → queue for agent review.” → Workflow.** Fixed, enforceable sequence.
4. **“Investigate an unusual complaint by selecting among approved read-only case-history tools until sufficient evidence is found.” → Single agent.** Unknown investigative path, bounded tool permissions and budgets.
5. **“Compare several independently researched jurisdictional policy interpretations and reconcile contradictions.” → Potential multi-agent.** Use only if parallel specialist work demonstrably beats one well-designed workflow/agent, and legal review remains in place.

**Why more LLM calls do not automatically improve quality:** A two-model chain can propagate an incorrect extracted fact from the first model to the second, increasing latency, cost, and failure surface. A deterministic validation step plus one well-grounded model call may be better.

Anthropic's *Building effective agents* distinguishes predefined **workflows** from model-directed **agents**, and advises starting with the simplest effective design. The article dates from 2024 and notes that tooling has since evolved; use its general selection principles, not as an authoritative inventory of current deployment products.

## 4. Requirements: from prose to testable contracts

### 4.1 Functional requirements (FR)

Functional requirements say **what** the product must do. Use behaviorally specific, testable wording:

- FR-01: Authenticate the employee and use their server-verified role/entitlements for every request.
- FR-02: Route informational questions separately from account-changing requests.
- FR-03: Retrieve current documents permitted for that employee and the case context.
- FR-04: Generate an answer draft with supporting source identifiers, or explicitly abstain when evidence is insufficient.
- FR-05: Enqueue drafts involving complaints or sensitive account decisions for human review before any external communication.
- FR-06: Capture review corrections and structured outcome feedback for evaluation, subject to data-retention policy.

**Functional anti-pattern:** “The AI should know the right answer.” This hides source freshness, evidence thresholds, authorization, and failure handling.

### 4.2 Non-functional requirements (NFR)

NFRs specify **how well**, **how safely**, and **under what operating limits**:

| NFR | Example *proposed* acceptance criterion | Evidence |
|---|---|---|
| Quality | ≥95% correctly grounded on a representative, adjudicated test set | Versioned evaluation results |
| Unsupported claims | ≤1% unsupported material claims in a stratified sample | Human-calibrated groundedness rubric |
| Latency | P95 ≤6 s for standard read-only responses under agreed load | Load-test traces |
| Authorization | Zero successful cross-entitlement retrievals across defined adversarial tests | Security test cases and retrieval logs |
| Availability | Monthly service target 99.9%, subject to dependency and maintenance terms | Service-level dashboard and incident history |
| Cost | Average variable inference cost ≤$0.06 per eligible inquiry at defined traffic mix | Token/tool usage and cost records |
| Recovery | Timeout causes safe failure or retry without duplicate outbound actions | Fault-injection and idempotency tests |

**All thresholds are hypothetical examples for teaching**, not official exam requirements, production measurements, or promised SLAs. Actual targets need stakeholder approval and pilot data. Averages do not guarantee tails; a 99.9% application target may be impossible if a critical dependency has a lower contractual availability.

### 4.3 Traceability matrix

| Business outcome | Requirement | Acceptance evidence | Failure response | Accountable role (illustrative) |
|---|---|---|---|---|
| Reduce employee research time | FR-03 | Time-to-answer study + approved retrieval dataset | Show retrieval unavailable and escalate | Service owner |
| Keep wrong policies out of answers | FR-04 + quality NFR | Groundedness/citation evaluation | Abstain or send to reviewer | Knowledge owner |
| Protect restricted records | FR-01/03 + auth NFR | Cross-tenant/role negative tests | Deny access, alert on suspicious patterns | Security owner |
| Prevent unauthorized actions | FR-05 | Tests for all write/action paths | Require human sign-off | Operations risk owner |

This matrix is the handoff bridge from **business intent → behavior → controls → proof**. If a requirement has no verification method, it is not yet ready for acceptance.

## 5. Scope, exclusions, and authority

Make the project's first release boundary explicit:

**In scope:** Internal employee assistant; approved policy and FAQ content; employee authentication; document entitlements; draft-only responses; source links; abstention; audit metadata; human escalation.

**Out of scope for initial release:** Direct customer-facing autonomous messages; changing account details; approving refunds; moving money; legal/credit decisions; accessing documents outside the employee's permission boundary; continuously crawling arbitrary web sources.

**Assumptions to validate:** Content owners will publish current procedures; the identity system exposes usable entitlements; the bank permits the chosen deployment/data-processing path; humans can handle escalations within target staffing capacity.

**Decision rights:** Product sponsors approve value and release scope; security/privacy teams establish binding controls; domain owners adjudicate policy content; engineering owns implementation and reliability; designated operators approve sensitive customer-facing decisions. These are illustrative roles, not claimed assignments at an actual bank.

**Human/Claude split:** Claude can classify, summarize, retrieve through approved interfaces, and draft. Deterministic services enforce entitlements and compute rules. Humans approve high-stakes or irreversible actions and own residual business accountability. A prompt saying “never bypass access controls” is not a substitute for an authorization gate.

## 6. Worked case: customer-support automation discovery

### Fictional project brief

“HarborBank” (fictional) receives 40,000 employee-assisted inquiries per month. Executives want faster support without autonomous financial actions. The knowledge base comprises internal policy documents; some content has departmental restrictions. No actual performance measurements have yet been collected.

### Business-problem reframing

Instead of “automate 80%,” propose: **Enable staff to draft grounded, authorized answers to standard policy inquiries, while preserving mandatory escalation for sensitive cases; establish baseline and pilot evidence before setting the automation target.**

### Proposed candidate designs

**A. Deterministic FAQ/rules service**

`Employee -> Identity -> Known-intent router -> approved FAQ / rules -> response`

- **Best when:** Stable questions with exact approved answers dominate.
- **Strengths:** Low variability, cheap, fast, straightforward policy audit.
- **Weaknesses:** Poor handling of novel wording, unstructured cases, and nuanced source synthesis.
- **Controls:** Strong access filters, versioned content, change approval.

**B. Controlled retrieval + Claude drafting workflow (recommended pilot)**

```text
Employee
   |
[Identity / verified entitlements]
   |
[Intent + risk routing] -----------------> [Sensitive case -> human queue]
   |
[Permission-filtered retrieval]
   |
[Claude grounded draft]
   |
[Citation / policy / format checks]
   |                             \
   |                              -> [Abstain or escalate on failure]
   v
[Employee review and delivery]
   |
[Audit events and evaluation feedback]
```

- **Best when:** Requests vary linguistically but follow a known controlled process.
- **Strengths:** Bounded model responsibility, enforceable checkpoints, measurable traces, easier incident reconstruction.
- **Weaknesses:** Retrieval freshness and poor source quality can undermine output; limited flexibility for novel investigations.
- **Controls:** Auth before retrieval, injection-resistant separation of retrieved data and instructions, no write tools, source validation, human review.

**C. Tool-using investigative agent**

`Employee -> policy/auth gate -> Claude chooses approved read-only tools -> bounded tool loop -> evidence synthesis -> human review`

- **Best when:** Resolution depends on unpredictable investigative steps across multiple systems.
- **Strengths:** Adaptability and tool choice for exceptional cases.
- **Weaknesses:** More variable time/cost, harder-to-debug tool loops, higher prompt-injection and permission risk.
- **Controls:** Tool allowlists, per-user delegated identity where appropriate, turn/time/cost ceilings, structured tool results, traceability, termination, escalation.

**Pilot decision:** Start with candidate B for ordinary support questions, retain deterministic computation in A where policy is exact, and leave C out of phase one until the evaluation proves a need for adaptive investigation. This is a context-specific decision, not an assertion that agents are generally inferior.

### Architecture risks and safeguards

| Risk | Architectural safeguard | Verification |
|---|---|---|
| Restricted policy leaked | Server-side entitlement filtering before model context construction | Negative authorization tests |
| Stale policy applied | Versioned source ownership and freshness/expiry metadata | Stale-document test set |
| Unsupported answer | Citation/evidence validation and calibrated abstention | Groundedness and abstention evaluation |
| Prompt injection in retrieved text | Treat retrieval as untrusted data; avoid tool authority based on retrieved instructions | Adversarial document suite |
| Reviewer overload | Escalation volume budget and staffed queue | Pilot queue metrics |
| Hidden service failure | Correlation IDs, traces, error taxonomies, operational alerting | Fault injection |
| Duplicate business effect | Keep actions out of phase one; later require idempotency and approvals | Replay/timeout tests |

### First pilot evaluation plan

1. Construct a representative, permission-aware dataset stratified by question category, complexity, source freshness, language, and access level.
2. Establish baseline human-only accuracy and research time with consistent methodology.
3. Evaluate candidate B against fixed quality and authorization gates; compare latency and total cost with candidate A.
4. Run adversarial prompt-injection and entitlement-crossing tests.
5. Pilot with employee review and collect corrections, abstentions, response time, and escalation load.
6. Revisit architecture only after evidence shows which constraint actually binds; do not assume model complexity is the remedy.

## 7. A lightweight architecture-decision record (ADR)

**Title:** Initial support-assistant solution pattern  
**Status:** Proposed; pending product/security/data-owner approval  
**Context:** Variable policy questions, restricted sources, no autonomous account actions, unknown baseline.  
**Options:** (A) deterministic FAQ, (B) bounded retrieval-and-draft workflow, (C) investigative agent.  
**Proposed decision:** B for ordinary employee-assist cases; A for exact rules; defer C.  
**Reasoning:** Best initial balance of answer flexibility, permission enforcement, predictable workflow, evaluability, and limited operational complexity.  
**Consequences:** Requires quality-managed knowledge corpus, entitlement enforcement, reviewer capacity, and measurable abstention behavior.  
**Revisit when:** Error analysis shows a material group of legitimate cases requires adaptive tool selection and bounded agents improve outcomes inside risk/cost/SLA constraints.  
**Approval status:** No actual approvals have been obtained; this is an illustrative ADR.

## 8. Exam-scenario reasoning

A professional exam vignette might say:

- The sponsor requests “fully autonomous service” but the policy owner forbids model-directed account changes.
- A deterministic fee calculation already exists.
- Policy wording varies by request, but the approval path is fixed.
- Restricted documents must never enter an unauthorized user's model context.
- The team has no production quality baseline.

**Key clues:** “Exact calculation” favors code; “fixed approval path” favors workflow; “restricted documents” require server-side entitlement enforcement; “no baseline” means outcome and SLA claims are not proven; “autonomous” is a stakeholder aspiration, not permission to take actions. An attractive distractor is to deploy multiple agents to “maximize intelligence,” overlooking additional cost, control-flow uncertainty, and the binding governance requirements.

**First-failure analysis:** Follow the architecture from identity → authorized retrieval → context composition → model response → action/approval → monitoring. Locate the first component that violates the stated constraint. Correct that boundary instead of treating every issue as a prompting problem.

## 9. Architect's takeaway

1. Translate requests into **business outcome + baseline + hard constraints + acceptance evidence**.
2. Separate **probabilistic language tasks** from **deterministic rules and side effects**.
3. Select **rules, one call, workflow, agent, multi-agent** by task structure and evidence — not fashion.
4. Enforce identity, permissions, and approvals **outside the model**.
5. Define first-release exclusions, ownership, and safe fallback states.
6. Record the proposed architecture, reasons, residual risks, and conditions for revisiting it.

**One-sentence decision rule:** Choose the simplest system that can satisfy measurable business goals and non-negotiable controls, and add model autonomy only when the task genuinely needs it and evidence supports the trade-off.

## 10. Optional extension from the canonical roadmap (not required)

The original roadmap optionally proposes:

- **Read:** Anthropic, *Building effective agents*, section “When (and when not) to use agents”; derive a two-sentence suitability rule for each of the five architecture classes.
- **Build:** A Python `classify_request(description: str) -> Literal["rules", "single_shot", "workflow", "single_agent", "multi_agent"]` prototype, using Claude to propose classification and explaining the decision, tried against ten original business requests. **Architectural caution:** a model-based classification is advisory; use explicit, separately enforced rules for high-stakes authorization and side-effect policy.
- **Teach back:** Explain using a concrete counterexample why more model calls do not necessarily raise accuracy.

No quiz, assessment, or implementation has been performed as part of this lesson.

## 11. Sources and provenance

**Package-derived lesson scope:** `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md`, Lesson 1.1; `SKILL.md`, Deep Dive workflow; `references/exam-blueprint.md`, December 2026 objective crosswalk.

**Official / external reading:**

1. Claude Certified Architect – Professional, *Exam Guide v1.1*, effective December 7, 2026: https://cc.sj-cdn.net/instructor/6nizmqk8tpzpfjvt6qmmav7rh/public/1794946420/Claude_Certified_Architect_-_Professional_Exam_Guide_Updated_Dec_7.pdf
2. Anthropic, *Building effective agents* (published December 19, 2024; page notes tooling evolution): https://www.anthropic.com/research/building-effective-agents

**Provenance note:** HarborBank, volumes, thresholds, candidate architectures, example roles, acceptance tests, and ADR above are educational illustrations; they are not asserted as official exam content or real bank data. Objective IDs such as D1.1 are study-skill labels, not official certification numbering.
