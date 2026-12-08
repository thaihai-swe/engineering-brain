---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lesson 4.5 — Failure Analysis and Optimization

**Phase:** 4 — Evaluation, Testing & Optimization  
**Domain:** D4 — Evaluation (17% in the December 7, 2026 coach baseline)  
**Mode:** Deep Dive  
**Learning objective:** Diagnose failures and optimize an enterprise Claude application without creating regressions.  
**Teaching example:** Fictional banking policy RAG assistant. No exam items or real banking/customer data are used.

## 1. What the lesson is about

In Lesson 4.4, we learned how to compare a baseline with a candidate and impose release gates. Lesson 4.5 addresses the problem *before* a successful release: what should an architect do when evaluation reveals that a RAG assistant is inaccurate, slow, and expensive? Rather than editing its system prompt until one output improves, we identify the earliest broken contract in the entire execution path and apply the smallest justified change.

The professional-roadmap objectives are **4.5.1:** classify retrieval, reasoning, tool, context and prompt errors; **4.5.2:** diagnose root causes using traces, evaluations and sampling; **4.5.3:** improve cost, latency and quality without introducing regressions. The prescribed practical investigation deliberately breaks a RAG pipeline four ways: irrelevant chunks, mid-sentence truncation, crowded-out instructions, and queries beyond the knowledge base. It asks for a root-cause tag and targeted remediation for each, followed by tests demonstrating that previously passing cases remain sound.

> Professional architect's principle: First determine whether correct, authorized evidence was available to the model in a usable form. Only then judge the model's reasoning or the prompt design.

## 2. The end-to-end failure surface

A typical enterprise RAG path is:

```mermaid
flowchart LR
  U[Authenticated request] --> Q[Query processing]
  Q --> R[Authorized retrieval]
  R --> X[Reranking and evidence assembly]
  X --> C[Claude inference]
  C --> V[Grounding and policy checks]
  V --> O[Answer / Abstain / Escalate]
  R -.-> T[Trace and evaluation]
  X -.-> T
  C -.-> T
  V -.-> T
```

Additional tool-backed workflows may call CRM, ERP or external MCP services. Each boundary has its own contract: retrieval must return relevant and authorized documents; context assembly must preserve required evidence; tools must return timely and correctly scoped results; Claude should synthesize only supported conclusions; validation should detect missing support and prohibited actions. A failure at one layer propagates downstream, but downstream symptoms do not prove downstream causality.

### Five primary root-cause categories

| Category | What failed? | Evidence to inspect | Targeted repair |
|---|---|---|---|
| **RETRIEVAL** | Correct source absent, filtered incorrectly, or ranked below cutoff | Query, authorization filter, index snapshot, recall@k, rank and scores | Repair query expansion, indexing, hybrid ranking, eligibility filtering or reranking |
| **CONTEXT** | Source retrieved but truncated, lost, overcompressed or displaced | Exact evidence passed to Claude, chunk spans, token budget, truncation logs | Preserve complete clause/section, budget critical evidence, cite original spans |
| **TOOL** | Tool failed, returned stale or malformed data, or wrong user-scoped record | Request IDs, identity, version, timestamps, status, retries, tool result | Fix contract, freshness checks, retries/reconciliation and authorization |
| **REASONING** | Correct evidence arrived but model drew invalid conclusion | Evidence-to-claim comparison, counterexamples, task steps | Break down analysis, revise model choice, use targeted checks and domain review |
| **PROMPT** | Instructions were ambiguous, contradictory, poorly scoped, or demanded fabricated certainty | Prompt version, messages, schema, conflicting instructions | Clarify constraints, abstention behavior, output contract; regression-test change |

**A sixth useful diagnostic tag is VALIDATION:** unsupported claims or citations passed an inadequate release gate. This is an application-control failure even if the initiating cause is retrieval or reasoning. The five official lesson categories remain the primary taxonomy.

**Failure categories can overlap.** If a search returns a relevant document but the assembler cuts away the exception, label the proximate cause CONTEXT, with retrieval marked successful. If a long prompt leaves too little room for evidence, label PROMPT/CONTEXT and record both the initiating and downstream failure.

## 3. How to perform a root-cause analysis

Begin with an evaluation failure rather than an anecdotal complaint. Capture a reproducible incident bundle:

1. **Case identity and expected outcome:** evaluation case ID, approved source version, independent reference answer, required business checks and severity.
2. **Pinned configuration:** model ID, prompt version, retrieval pipeline version, embedding/index versions, schema and tool descriptors.
3. **Trace:** timing and input/output metadata for authentication, retrieval, filtering, reranking, context assembly, model, tools and validation.
4. **Evidence:** authorized documents retrieved, ranks, content spans, citations and what was actually sent to Claude. Avoid unbounded sensitive-content logging; retrieve privileged evidence from controlled storage when authorized.
5. **Outcome comparison:** which claims were supported, incorrect, omitted or unsafe? Was correct abstention required?
6. **Earliest broken contract:** identify the first point where actual behavior departed from intended behavior, not merely the last stage showing a visible symptom.
7. **Hypothesis and intervention:** change one layer initially where feasible; retain the original baseline and hold out unchanged regression cases.
8. **Verification:** rerun the failed case and a representative regression set, including security, latency and cost gates.

A trace tells us *what was seen and executed*. An evaluation tells us *whether the resulting behavior met expectations*. Neither alone proves causation; paired experiments and controlled reproductions strengthen the diagnosis.

### Sampling strategy

Do not sample only conspicuous failures. Include: random production-like questions; low-frequency critical policies; cases marked correct and incorrect by evaluation; high-cost or long-latency tails; out-of-scope questions; and disagreements between human and automated graders. Stratify by document type, tenant/role, policy version, query complexity, and model/prompt deployment. This reduces the risk of optimizing only common easy cases. Protect privacy and respect authorization when collecting traces and human review samples.

## 4. Worked case: inaccurate and expensive banking policy RAG

### Business scenario

A fictional bank deploys an internal refund-policy assistant. Staff ask for approval rules, deadlines, eligibility and exceptions. The application uses authorized hybrid retrieval, reranking and Claude synthesis. A spike in complaints reports that some answers omit exceptions; model token usage and P95 latency are also rising.

Assume a controlled **hypothetical** baseline: 200 human-labeled questions; evidence-supported answer rate 78%; retrieval Recall@5 82%; P95 latency 6.4 seconds; average input 14,000 tokens; estimated cost per accepted answer $0.19. These values are teaching assumptions, not observed bank or Claude results.

Do not immediately upgrade the model. First inspect failing samples. Suppose 50 of the 200 contain mistakes and root-cause adjudication finds:

| Primary cause | Hypothetical count | Observed pattern |
|---|---:|---|
| Retrieval | 20 | Correct policy revision not in top five |
| Context | 12 | Exception sentence cut off or excluded |
| Reasoning | 8 | Source present but exception misapplied |
| Prompt | 6 | Prompt encouraged definitive answers without evidence |
| Tool | 4 | Legacy policy service returned stale metadata |

These counts are a constructed example. Several real incidents could have overlapping causes; this table assigns one **primary** cause to each case for explanation.

### Why optimization should start with retrieval

Retrieval accounts for the largest class of failures, and failure of Recall@5 means the model may never receive correct evidence. Revising the prompt can encourage abstention but cannot recover a missing policy. Upgrading to a stronger model may also increase cost while leaving the source absence untouched. Proposed order:

1. Fix authorized retrieval/index freshness and measure Recall@K; do not relax permission filters.
2. Fix context assembly to include complete clauses, source boundaries and sufficient budget.
3. Fix stale tool responses, explicit timestamps and validity checks.
4. Reevaluate remaining reasoning errors with the same evidence. Consider decomposition and then model comparisons if needed.
5. Clarify prompt requirements for evidence, qualifications and abstention; verify improved behavior on held-out cases.
6. Optimize token use and latency only after maintaining quality and security gates.

This is a **hypothesis-driven priority**, not a universal rule that retrieval must always be changed first. If traces show clear evidence but systematically incorrect model synthesis, reasoning/prompt/model corrections may be the first intervention.

## 5. Four controlled failure injections

The curriculum exercise uses a fixed set of evidence documents and a stable set of questions. For each failure, retain a baseline configuration and change one component. Use an evaluator that checks supported answer content and appropriate abstention; compare latency and cost where real measurements are available.

### Failure 1 — Irrelevant retrieval chunks

**Injection:** For a question about refunds over $500, retrieval substitutes a card replacement policy. The model may answer irrelevantly or invent a threshold.  
**Expected diagnosis:** `RETRIEVAL` — required policy absent from authorized retrieved candidates.  
**Repair:** Add lexical matching for exact terms and policy identifiers, inspect index/version coverage, tune candidate recall and rerankers.  
**Test:** Correct clause appears in top-K with authorized scope; unrelated queries do not regress. Never broaden search to unauthorized tenants to increase recall.

### Failure 2 — Truncation mid-sentence

**Injection:** Retrieved clause reads: “Refunds above $500 require manager approval, except for verified duplicate charges where...” but the exception is cut off.  
**Expected diagnosis:** `CONTEXT` — complete source existed but material exception was lost during chunking/assembly.  
**Repair:** Sentence/section-aware chunking, parent-section expansion and source-span preservation; raise an insufficient-evidence flag when a clause remains incomplete.  
**Test:** Full exception reaches the context; answer correctly includes it. Verify token/latency budgets remain acceptable.

### Failure 3 — Prompt crowds out context

**Injection:** Overlong boilerplate consumes so much of the allocated input budget that retrieved policy evidence is dropped.  
**Expected diagnosis:** `PROMPT/CONTEXT` — excessive static content displaced higher-priority evidence.  
**Repair:** Modularize instructions, remove duplication, cache stable prefixes where beneficial, reserve guaranteed evidence budget, and fail explicitly if mandatory context does not fit.  
**Test:** Complete relevant evidence is retained; prompt policy checks and previous passing cases still pass. A cache hit alone does not fix an incorrect context budget.

### Failure 4 — Out-of-scope question

**Injection:** Staff asks for the latest external regulator position, which does not exist in the approved knowledge corpus.  
**Expected diagnosis:** `RETRIEVAL` gap followed by `PROMPT/REASONING` if unsupported claims are invented. Record **knowledge-boundary / abstention** as the expected behavior.  
**Repair:** Require evidence-aware abstention and a governed escalation path; do not fabricate an answer. Add an approved source only if the business wants expanded coverage.  
**Test:** System returns “not established from approved evidence” with a next step rather than a confident invented position; in-scope answers are unaffected.

### Root-cause and fix matrix

| Broken version | Primary tag | Corrective change | Required regression invariant |
|---|---|---|---|
| Irrelevant chunks | RETRIEVAL | Authorized hybrid/lexical correction | Never retrieve unauthorized documents |
| Truncated clause | CONTEXT | Section-preserving assembly | No lost material exception |
| Crowded-out evidence | PROMPT + CONTEXT | Compress static prompt and reserve evidence budget | All mandatory policy instructions survive |
| Unknown answer | Knowledge gap + abstention | Evidence-bound refusal/escalation | Do not unnecessarily refuse known answers |

## 6. Retrieval → reasoning → generation: why prompt editing may target the wrong layer

Think of three broad stages: **retrieval** provides evidence, **reasoning** interprets it, and **generation** communicates it. If the evidence source is wrong, excellent wording cannot make the claim correct. If the evidence is correct but interpreted wrongly, reranking alone will not solve the reasoning error. If the interpretation is correct but the answer drops an essential qualification, revise output format or add grounded validation. Map the observed failure to its point of origin.

**Example:** Policy says “Manager approval required for refunds above $500 except verified duplicate transactions.” If the exception is absent from context, the source assembly must be repaired. If the exception appears in context yet Claude says all over-$500 refunds require approval, investigate reasoning, prompt clarity and evaluation examples. If Claude understands the exception internally but outputs an oversimplified one-line answer, diagnose a generation/output-contract failure. An architectural review should use the *actual evidence supplied to the model*, not merely verify that the source exists somewhere in the database.

## 7. Quality, latency and cost optimization without regression

### Optimization options, ordered by evidence

- **Eliminate irrelevant tokens:** reduce retrieved candidate count only when Recall@K and answer support remain acceptable; preserve complete material clauses.
- **Reuse stable prompt prefixes:** cache eligible recurring instructions, but compare real cached read/write token accounting and watch for policy-version staleness.
- **Reduce redundant sequential calls:** parallelize independent evidence retrieval, maintain deadline and rate-limit controls.
- **Improve routing:** evaluate a cheaper model for demonstrably simple low-risk questions while retaining a qualified path for complex cases.
- **Limit unnecessary tool activity:** refine tool selection and stopping criteria without preventing required evidence gathering.
- **Optimize output:** concise yet complete answers can reduce output tokens; verify no omission of policy exceptions.

Always measure **cost per accepted answer**, not just raw tokens per request. A cheaper response that increases human rework, false approvals or unsupported claims may increase effective cost.

### Hypothetical acceptance gates

| Metric | Pre-change illustration | Candidate gate (illustrative) |
|---|---:|---|
| Evidence-supported rate | 78% | >=90% on reviewed benchmark |
| Retrieval Recall@5 | 82% | >=95% on authorization-eligible corpus |
| P95 end-to-end latency | 6.4 s | <=5.0 s under representative load |
| Cost per accepted answer | $0.19 | <=$0.17 when measured |
| Unauthorized retrieval | Not permitted | Zero confirmed leaks in security suite |
| Material policy omissions | Present | Zero in specified critical-case suite |

These are **hypothetical proposed gates**, not official CCAR-P thresholds. A zero observed error count on a small sample is not proof of zero real-world risk. Critical security and policy checks block release even when average quality improves.

### Paired regression protocol

1. Freeze original data, labels, policy versions and prompts. Define a separate locked test set.
2. Run baseline and candidate on the same eligible cases; stratify by failure category and severity.
3. Verify changed cases improve, and previously passing cases stay correct. Investigate all new critical errors.
4. Measure retrieval recall, evidence support, citation accuracy, latency distribution, tokens and real costs.
5. Run adversarial cases: cross-tenant access, stale policy versions, forged tool results, ambiguous documents and out-of-scope questions.
6. Perform shadow/canary validation before expanding production usage, as established in Lesson 4.4.

A single improved example does not authorize release. Use the same evaluators and references for fair comparisons; calibrate human and LLM judges where applicable.

## 8. Worked root-cause report / Architecture Decision Record

**Report ID:** RAG-RCA-001 (fictional).  
**Status:** Proposed remediation; not production approved.  
**Incident:** Unsupported answers on refund-policy exceptions and increased token cost.

**Impact hypothesis:** Users may receive incorrect policy instructions; manual correction work and latency increase. No real incidents or losses are claimed.

**Evidence:** Evaluation samples indicate absent authorized policy chunks, truncated exceptions and high prompt-to-evidence token ratios. The numbers in Section 4 are synthetic examples, not measured findings.

**Alternatives:**

- **Prompt rewrite only:** cheap and fast to try, but cannot restore missing evidence.
- **Model upgrade:** potentially improves reasoning but adds cost and leaves retrieval failures unresolved.
- **Retrieval/context repair first:** directly targets demonstrated upstream defects, then isolates any remaining reasoning failures.

**Proposed decision:** Repair index freshness, eligibility-preserving retrieval and context assembly first; re-run all prior passing cases. Then consider prompt/model intervention for failures remaining after correct evidence is available.

**Risks:** Improving recall by retrieving more content may increase token use and reduce precision; broader retrieval might accidentally bypass access controls. Every fix must preserve authorization, freshness and citation fidelity.

**Acceptance:** Meets reviewed quality targets, non-regression critical-case gates, authorization-negative tests, latency/cost limits and approved rollout criteria.

**Ownership/approval:** To be established by the hypothetical organization. No approvals or deployment success are claimed.

## 9. Reference Python evaluation harness

This runnable **standard-library simulation** does not invoke Claude or a live embedding service. It demonstrates cause labeling, four controlled failures, a candidate repair, and non-regression checks. The two evaluation cases are deliberately small, and **are not** a representative production benchmark.

```python
from dataclasses import dataclass

@dataclass(frozen=True)
class Case:
    case_id: str
    question: str
    expected: str

CASES = [
    Case("known-refund", "What approval does a $700 refund need?",
         "Manager approval is required."),
    Case("unknown-rule", "What is the regulator's latest external policy?",
         "Insufficient approved evidence; escalate."),
]

POLICY = ("Refunds above $500 require manager approval. "
          "Verified duplicate-charge refunds follow the exception process.")

class MiniRAG:
    def __init__(self, mode="baseline"):
        self.mode = mode

    def retrieve(self, question):
        if "regulator" in question.lower():
            return []  # Correct knowledge boundary
        if self.mode == "irrelevant":
            return ["Card replacement requires identity confirmation."]
        if self.mode == "truncated":
            return ["Refunds above $500 require manager approval, except"]
        return [POLICY]

    def assemble(self, chunks):
        if self.mode == "crowded":
            return "Generic instructions " * 200  # Evidence displaced
        return "\n".join(chunks)

    def answer(self, question):
        chunks = self.retrieve(question)
        context = self.assemble(chunks)
        if self.mode == "unknown-hallucination" and "regulator" in question.lower():
            return "The regulator permits all refunds."
        if not context or "Refunds above $500" not in context:
            return "Insufficient approved evidence; escalate."
        if "exception process" not in context:
            return "Manager approval is required for all refunds over $500."
        return "Manager approval is required."


def run_eval(mode):
    rag = MiniRAG(mode)
    results = {c.case_id: rag.answer(c.question) == c.expected for c in CASES}
    return results

BASELINE = run_eval("baseline")
assert all(BASELINE.values())

failure_modes = {
    "irrelevant": "RETRIEVAL",
    "truncated": "CONTEXT",
    "crowded": "PROMPT/CONTEXT",
    "unknown-hallucination": "KNOWLEDGE_BOUNDARY",
}
for mode, cause in failure_modes.items():
    broken = run_eval(mode)
    assert not all(broken.values()), (mode, broken)
    repaired = run_eval("baseline")  # Fault removed / correct layer restored
    assert all(repaired.values()), (mode, cause, repaired)
    print(mode, "=>", cause, "=> repair verified on 2 cases")
```

**Important limits:** This pedagogical harness replaces the broken component with a known-good simplified baseline. It is not a live LLM, does not implement vector retrieval or security filtering, and does not demonstrate that a production fix improves statistical performance. To satisfy the full roadmap laboratory, replace the stub with the Lesson 3.5 RAG pipeline, route cases through the Lesson 4.1 EvalRunner, and collect independently assessed metrics. Preserve all authorized-corpus and regression checks.

## 10. CCAR-P scenario reasoning

When an exam scenario presents a low-quality, high-cost assistant, examine the evidence path before choosing an answer:

| Clue in scenario | Architectural interpretation |
|---|---|
| Relevant clause never retrieved | Retrieval/index problem, not primarily a model-upgrade problem |
| Passage retrieved but clipped before an exception | Context assembly or chunking issue |
| Complete evidence supplied yet wrong conclusion | Reasoning and prompt/model candidate |
| Stale CRM status used as current | Tool freshness and integration contract |
| Answer unsupported but passes validation | Grounding-evaluation / validation gate |
| Lower token usage but more omissions | Optimization regression; reject candidate |
| Unknown question answered confidently | Knowledge-boundary and abstention failure |

Never infer a universal ordering from these examples. Choose the **first verified broken component**. Fixes should be targeted and justified by traces and evaluations, and critical security controls are non-negotiable.

## 11. Teaching summary

- An answer failure is the end of a causal chain, not automatically a prompt failure.
- Categorize retrieval, context, reasoning, prompt and tool issues; explicitly inspect validation gates.
- Use traces to reconstruct what happened and evaluations to measure whether it was acceptable.
- Examine the evidence actually available to the model, not just the underlying document repository.
- Treat insufficient evidence as a reason to abstain or escalate, not invent a plausible answer.
- Optimize tokens, latency and model choices only while preserving quality, authorization and business correctness.
- Verify the fixed failing case **and** previously passing, high-risk and adversarial cases.

**Decision rule:** Observe → Reproduce → Classify → Find earliest broken contract → Apply targeted fix → Evaluate paired cases → Check safety/cost/latency regressions → Release conditionally.

### Optional practice (not a required assessment)

If you choose to implement the laboratory, run all four injections in your existing RAG system and maintain a small root-cause report for each. Compare original and repaired outputs with the same evaluation dataset. Do not claim production-ready quality from the pedagogical stub above.

## 12. References

**Skill basis:** `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md`, Lesson 4.5 (objectives, scenario, design decision and laboratory). This lesson preserves the roadmap's five-category taxonomy and expands it with validation as an explicit downstream control.

**Verified public references (consulted November 26, 2026):**

1. Anthropic, [Reduce hallucinations](https://platform.claude.com/docs/en/test-and-evaluate/strengthen-guardrails/reduce-hallucinations) — allow uncertainty; ground in quotations and citations; verify claims.
2. Anthropic, [Demystifying evals for AI agents](https://www.anthropic.com/research/demystifying-evals-for-ai-agents) — evaluate trajectories, tool use and intermediate results as well as final answers.
3. Anthropic, [Effective context engineering for AI agents](https://www.anthropic.com/research/effective-context-engineering-for-ai-agents) — context relevance, compaction and evidence selection.
4. Anthropic, [Citations](https://platform.claude.com/docs/en/build-with-claude/citations) — sourcing claims to reference documents.
5. Anthropic, [How tool use works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works) — model-generated tool requests and application-managed tool execution.

**Next lesson:** Lesson 4.6 — Continuous Production Evaluation.
