---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lab 03 — Model & Context Optimization

Phase 8 / Week 15 — CCAR-P integrated architecture practice. Based on the coach's canonical professional-roadmap.md (December 7, 2026 edition). Key deliverable: model-selection and context strategy. Depth extension: run ModelRouter + ContextAssembler and show real token/cost data. The local demonstration runs the earlier lesson classes, but actual Claude token usage and billed cost remain unverified. All banking examples and rates below are fictional teaching assumptions unless specifically labeled otherwise.

## 1. Business problem and architectural decision

The bank from Labs 01–02 processes 10,000 monthly inquiries. Its proposed goals are average handling time <=7 minutes, audited material correctness >=98%, P95 answer latency <=5 seconds, additional monthly operating expenditure <=$6,000, and no unauthorized data access or autonomous financial execution. These are proposals, not measured outcomes. Sending every request to the largest model with the whole repository, every tool schema and all conversation history is wasteful and can introduce irrelevant evidence. Select a sufficient model and authorized context under explicit budgets; evaluate whether business quality remains acceptable.

## 2. Four independent optimization levers

| Lever | Mechanism | Limitation |
|---|---|---|
| Model routing | Match task to approved capability tier | Small model may miss difficult exceptions |
| Context assembly | Select relevant and authorized evidence | Excessive trimming removes necessary facts |
| Prompt caching | Reuse stable input prefixes | Does not reduce logical context length or repair evidence |
| Output limits | Bound generation size | Too little output can omit material qualifications |

A context window is capacity, not a target. Cost is metered processing, not the same thing as capacity. Caching changes the price and processing of repeated prefixes, not the information they contain. Retrieval changes what information is supplied. Do not trade mandatory safety controls for lower cost.

## 3. Model-selection strategy

Use internal routing labels haiku, sonnet and opus, not literal API IDs. Map them to approved, pinned deployment model IDs after evaluation. Routine classification and simple extraction may use the fast tier; synthesis of policy evidence and moderate reasoning may use the balanced tier; complex contradictory evidence may justify a high-capability tier. High business risk also requires independent approval or human escalation, not simply a bigger model. If no approved model satisfies the task, fail safely. Model routing is different from workflow routing: the former chooses an inference engine, the latter chooses an execution path.

| Task | Candidate tier | Required control |
|---|---|---|
| Routine classification | Fast | Structured labels and unknown route |
| Refund-status lookup | Deterministic tool, no model if possible | Resource authorization |
| Policy explanation | Balanced or validated fast tier | Source support and current version |
| Conflicting policy interpretation | High-capability or human | Independent evidence review |
| Financial execution | Separate authorized workflow | Human authority, idempotency, reconciliation |

Route by task metadata, approved data processing surfaces, context capacity, quality measurements, remaining deadline, cost ceiling, and capabilities. A model-generated confidence number is not sufficient unless calibrated. A fallback must be approved and compatible. Repeated quality escalation adds the cost and latency of both calls. The earlier ModelRouter implements basic tier selection and approved candidate filtering, not measured latency admission control. Its latency argument must not be treated as an SLA guarantee.

## 4. Context assembly strategy

```mermaid
flowchart TD
 A[Authenticated request] --> B[Task and risk classification]
 B --> C[Approved model routing]
 B --> D[Authorized retrieval and trusted state]
 D --> E[Context assembler]
 C --> E
 E --> F{Mandatory evidence fits?}
 F -->|No| G[Escalate or select approved larger capacity]
 F -->|Yes| H[Claude request]
 H --> I[Independent validation]
 I --> J[Accept or human review]
 H --> K[Usage and evaluation telemetry]
```

Treat retrieved text as data, not instructions. Authorize before retrieval, and enforce external-processing restrictions before egress. Maintain a fixed priority: system and mandatory policies, current task and authoritative state, required evidence, relevant optional evidence, selected tools, then useful conversation history. Reserve output and reasoning headroom before allocating input. The earlier ContextAssembler assumes chunks already authorized and ranked; its word-count approximation is not an exact tokenizer. It preserves verified approval records but does not authenticate them. It also does not guarantee required evidence fits: the caller must verify coverage and refuse or escalate when mandatory evidence is absent. The current request must be protected from optional chunk crowding. Production should count the entire serialized request including system, tools, messages and framing.

### Worked context budget

Illustrative baseline: 6,000 instruction, 4,000 tool, 6,000 retrieval, 3,000 history and 1,000 task/state tokens (20,000 total). Candidate: 2,000 instruction, 500 tool, 2,500 evidence, 500 history, 1,000 task/state (6,500 total). Reduction 67.5%. These are hypothetical counts, separate from the executed word-count demonstration. Keep full effective business rules and provenance; do not cut mandatory content to reach the target. Use progressive tool discovery but authorize every operation independently. Summaries are derived records, never authoritative approval.

## 5. Caching and modularization

Place stable reusable instructions and stable eligible tool definitions in a predictable prefix. Put variable user and case context after the appropriate cache breakpoint. A stable prefix is necessary for reuse; a changed prefix, expiry, different model or incompatible configuration may prevent a hit. Verify current model-specific minimum lengths, TTLs, cache isolation and pricing in official documentation. Caches do not bypass privacy requirements. Avoid caching sensitive data without approved terms. Avoid loading unrelated skill instructions into a new task; use task-specific instruction modules with versioned artifact handoffs. Cache shared invariant instructions where supported, not stale policy information. Invalidate application-side retrieval caches when source versions or permissions change; recheck authorization before any use.

Calculate cost using disjoint usage categories: uncached input * base input rate + cache-write input * write rate + cache-read input * read rate + output * output rate, divided by one million, plus other applicable charges. Current pricing has model-specific cache-read multipliers, so do not universally assume 0.1x. With a hypothetical 6,000 token stable prefix, base input rate $3/M, five-minute write multiplier 1.25 and read multiplier 0.1, 100 requests in one eligible reuse window cost $0.2007 for the prefix versus $1.80 uncached. This excludes dynamic input, output and all other costs. If the prefix changes each time, caching may cost more than uncached input.

## 6. Executed local ModelRouter + ContextAssembler demonstration

The companion CCAR-P-Lab-03-demo.py embeds the original class definitions from Lessons 2.1 and 2.4, including two original context safety tests. Run with Python 3.9+ using `python CCAR-P-Lab-03-demo.py`. Standard library only. The synthetic workload uses 70 routine, 25 medium and 5 high complexity requests. Each class has the same text packet. The baseline supplies all evidence and irrelevant history; the optimized path uses a 1,200 word-unit budget, preserving trusted state and relevant evidence. The baseline and candidate each assume 300 output units. Fictional USD rates per million units: fast 1/5, balanced 3/15, high 5/25 for input/output respectively. These are fixed teaching parameters, not a current price quote.

| Tier | Cases | Baseline words/request | Candidate words/request | Baseline modeled USD | Optimized modeled USD |
|---|---:|---:|---:|---:|---:|
| Fast | 70 | 8960 | 960 | 3.6610 | 0.1722 |
| Balanced | 25 | 8960 | 960 | 1.3075 | 0.1845 |
| High | 5 | 8960 | 960 | 0.2615 | 0.0615 |
| Total | 100 | 8960 | 960 | 5.2300 | 0.4182 |

Observed local text units decrease by 89.29%; modeled cost proxy declines by 92.00%. These are actual word counts but not Claude tokens. Cost is a modeled proxy, not actual API charges. No answer generation or correctness evaluation was performed. Tests passed for preserved evidence and approval state, irrelevant text exclusion, forbidden release despite draft approval, refusal when no approved tier exists, and mandatory context overflow. The test repeats synthetic text, so results do not represent realistic retrieval performance. At 10,000 requests the arithmetic extrapolation is $523 versus $41.82 under the same proxy assumptions; it is not a budget forecast. No cache discount is included in the local comparison.

## 7. How to collect real token and cost data

Use an approved Claude API account and synthetic or approved data. Pin each candidate model and rate card. Construct identical task sets and compare a strong all-context baseline, routing only, context only, both, then caching. Use the Messages token counting endpoint before inference and record the actual response usage (input_tokens, output_tokens, cache_creation_input_tokens, cache_read_input_tokens where available). The count endpoint is an estimate; use reported usage and billing terms for cost reconciliation. Record model ID, configuration hash, case ID, latency, output grade, and escalation attempts. Never log credentials or raw sensitive prompts. Ensure no real financial actions are possible. Use a controlled repeated-prefix workload with cold and warm runs to evaluate cache behavior. Report per-case and per-accepted-outcome cost and P95 latency by task tier. Compare quality using independently verified reference labels. No actual API experiment was conducted for this lab; the real token/cost depth requirement remains open.

## 8. Alternatives and acceptance gates

| Design | Advantage | Risk |
|---|---|---|
| All tasks on largest model, all context | Simple routing | Cost, irrelevant information |
| Fast model for every task | Low unit cost | Complex-case failures |
| Risk-aware routing and bounded context | Targeted capability | Misrouting, omitted evidence |
| Add caching | Lower repeated-prefix processing costs | Misses, invalidation, sensitive-data concerns |

Recommended: establish a quality baseline first, then optimize context, route by verified task requirements, and add caching where repeatability is demonstrated. Hold independent approval, source freshness, egress and tenant restrictions fixed. Compare ordinary accuracy >=98% and critical failures separately; zero observed failures is not a guarantee. Require no prohibited access in negative tests, evidence completeness, appropriate abstention, <=5s P95 and <=$6,000 incremental operating cost under representative demand. These are fictional gates from the earlier lab. Evaluate the full task, including retries, human review and rework. Cost per accepted outcome = total inference and workflow costs / number of independently accepted outcomes. Investigate subgroup regressions before release.

## 9. ADR-003 — Approved model routing and context assembly

Status: Proposed. Context: excessive context and uniform model selection can increase cost without improving routine outcomes. Decision: use deterministic operations when sufficient, approved model tiers for language tasks, context priority and pre-egress gates, output validation, and measured caching. Alternatives: uniform high tier, uniform fast tier, selective routing with and without context optimization. Consequences: more configuration, router evaluation, context coverage tests and telemetry. Risks: misrouting, truncation, stale evidence, cache misses and hidden retry cost. Reconsider if the optimized design fails quality/safety gates or its complexity outweighs savings. Owners proposed: AI engineering for model/routing versions, data governance for evidence policy, security for authorization, operations for service metrics, business owner for acceptance. No actual approvals claimed.

## 10. Reflection — What I got wrong the first time

A bigger context is not more useful if evidence is irrelevant. A cheaper model can cost more per accepted outcome if retries and human rework increase. Caching is not compression. Word counts are not provider tokens. A draft approval is not permission to execute. A router cannot make prohibited external processing legitimate. The local simulation establishes selection behavior, not quality equivalence. Real model evaluation remains necessary before committing to savings.

## 11. Verbal defense example

Our bank should not pay for maximum reasoning and maximum context on every inquiry. We propose a workflow-first design that uses approved model tiers and sends only necessary, authorized information. Critical rules and authoritative state remain intact. Stable prompt prefixes can be cached when eligible. Local tests demonstrate context selection and routing, but actual token cost and quality must be measured through paired API trials. We will expand only after security, business accuracy, latency and economic gates pass.

## 12. Exam reasoning

- Large policy prompt repeated across requests: evaluate stable-prefix caching and modularization.
- Unnecessary tool definitions in every call: use approved progressive discovery.
- Routine extraction uses flagship model: evaluate a smaller model against requirements.
- Relevant policy missing after compression: restore required evidence; do not just upgrade the model.
- Summary claims payment approval: retrieve authoritative approval and enforce exact scope independently.
- Cache hits high but overall spend rises: examine output, attempts, dynamic input, workload and accepted outcomes.
- New model appears cheaper: compare actual quality, tokenization, latency, privacy and compatibility.

Decision rule: classify → authorize → select model → assemble mandatory and relevant context → count → cache eligible prefix → execute → validate → measure cost per accepted outcome → regression test.

## References

- Coach package: ccar-p-certification-coach-dec7-2026.zip, professional-roadmap.md, SKILL.md; previous Lesson 2.1 and Lesson 2.4 Markdown reference implementations.
- Anthropic token counting: https://platform.claude.com/docs/en/build-with-claude/token-counting
- Anthropic prompt caching: https://platform.claude.com/docs/en/build-with-claude/prompt-caching
- Anthropic pricing: https://platform.claude.com/docs/en/about-claude/pricing
- Anthropic model overview: https://platform.claude.com/docs/en/models/overview

Next lab: Lab 04 — Enterprise Tool & MCP Integration.
