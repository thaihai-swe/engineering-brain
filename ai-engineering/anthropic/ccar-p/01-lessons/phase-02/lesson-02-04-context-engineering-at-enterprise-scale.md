---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Lesson 2.4 — Context Engineering at Enterprise Scale

**Track:** Phase 2, Week 4 — Models, Prompting & Context (Domain 2, 13%)  
**Mode:** Deep Dive; no unsolicited assessment  
**Blueprint:** CCAR-P December 7, 2026 update  
**Source of lesson objectives:** `professional-roadmap.md`, Lesson 2.4 in the supplied CCAR-P Certification Coach package.

> **Core architectural rule:** Context is a limited, dynamically assembled working set—not the system of record. Important authorizations, approved decisions, and durable workflow state must survive independently of prompts, summaries, and context-window changes.

## 1. Learning outcomes and exam map

This lesson addresses exactly the roadmap's three objectives:

- **2.4.1 Token budgeting:** Prioritize system context, retrieved material, and conversation history under a bounded budget.
- **2.4.2 Retrieval, history compaction, and summarization:** Recover relevant evidence and compress history without losing provenance.
- **2.4.3 Authoritative state preservation:** Protect approvals, business constraints, and workflow decisions across context-window transitions.

**Scenario:** A long-running investigative banking assistant analyzing unusual supplier payments over several hours and multiple conversations.  
**Design decision:** When to summarize, truncate, or retrieve on demand; how to prevent an approval from disappearing during trimming.  
**Practical build:** A standalone Python `ContextAssembler` that accepts `system_prompt`, `retrieved_chunks: list[str]`, `conversation_history: list[dict]`, and `max_tokens: int`. For the safety-critical use case, the production-oriented wrapper also accepts separately verified authoritative records.

This lesson primarily supports the exam's context-management objectives in Domain 2 and intersects with tool integration, security and governance, and evaluation. Objective labels are curriculum identifiers; do not confuse them with API capabilities.

## 2. What is context engineering?

A model receives a finite collection of inputs: instructions, user messages, documents, tool results, conversation turns, and possibly thinking-related blocks. This active collection is its **context**. The **context window** is the amount that can fit while still accommodating the response and applicable processing overhead. A model's training data and an enterprise's data warehouse are **not** automatically inside its context.

**Prompt engineering** primarily changes how instructions are expressed. **Context engineering** chooses *which facts, instructions, evidence, state, and interaction history should be present at a particular step*, how those are represented, how they are updated, and which are excluded. It therefore spans data retrieval, memory, summarization, workflow state, token economics, and security.

A larger window does not solve every context-quality problem. Excess irrelevant content can distract the model, critical evidence can be buried, repeated documents can conflict, and token consumption increases the amount of material to process. Anthropic's context-window documentation describes degraded recall or attention in long contexts as **context rot**. Long context should be treated as a capacity, not a reason to send everything.

### Five stores that must not be confused

| Layer | Function | Lifetime | Source of authority? |
|---|---|---|---|
| Active context | Inputs to the current Claude request | One request | No |
| Conversation history | Previous interaction records | One or more sessions | Evidence of dialogue, not necessarily approved state |
| Retrieval index | Searchable documents/chunks | Until updated | Only if source is governed and access-scoped |
| Durable workflow store | Task status, decisions, approvals, versions | Across sessions | **Yes, for authorized workflow state** |
| Audit/event log | Who did what and when | Per retention rules | Evidence trail; use signed/controlled records as appropriate |

A summary of an approval is not the approval itself. A cached document is not necessarily the latest approved document. A model's recollection of user intent is not a substitute for a bound application requirement.

## 3. The token-budget problem (2.4.1)

A budget must accommodate more than retrieved documents. An application may need fixed system instructions, tool definitions, user question, current authoritative state, evidence snippets, relevant history, and space for the model's output. Some models also consume context for reasoning or thinking blocks. The exact treatment is model- and API-dependent.

Conceptual calculation:

```text
usable_input_budget = context_window
  - reserved_output_tokens
  - tool_and_protocol_overhead
  - safety_margin
```

Then assign **priority**, not merely fixed percentages:

1. Immutable or application-controlled policy and task instructions (must fit; otherwise fail closed).
2. Verified current workflow state and approval references (must fit; otherwise fail closed).
3. Latest user request and required current task facts (must fit; otherwise fail closed).
4. Access-authorized, directly relevant evidence with provenance.
5. Relevant recent history and compacted prior history.
6. Optional context and redundant tool outputs.

**Illustration only:** On an application input budget of 32,000 tokens, an architect might reserve 3,000 for instructions and tool/schema overhead, 2,000 for authoritative state, 2,000 for task description, 15,000 for evidence, 7,000 for history, and 3,000 for headroom. Do not treat these as a recommended universal distribution. A complex schema or tool list can change the split substantially.

When context does not fit, do not silently truncate critical instructions or approvals to make a request go through. Reduce optional inputs, retrieve fewer but better chunks, compress low-value history, or route to an approved larger-capacity model. If mandatory context still cannot fit, the request should stop or be decomposed into smaller work units.

### Token counting

Character counts, word counts, and `len(text) / 4` approximations are unreliable for multilingual material, JSON, tool definitions, and document structures. Use Anthropic's token-counting API for the *actual model, tools, system, and messages* before submission, and verify actual billed usage in response metadata. Counting and model execution can differ in some edge cases; keep headroom. API interfaces may evolve, so validate against current documentation and SDK version.

Current official documentation: https://platform.claude.com/docs/en/build-with-claude/token-counting

## 4. Retrieval and context assembly (2.4.2)

**Retrieval-augmented generation (RAG)** reduces the need to send an entire collection of documents. Its effectiveness depends on the *quality and trustworthiness of the retrieved set*, not merely the number of chunks.

### Retrieval pipeline

```mermaid
flowchart TD
  Q[User question + authenticated identity] --> A[Authorization filter]
  A --> R[Keyword / semantic / hybrid retrieval]
  R --> D[Deduplicate and rerank]
  D --> V[Check versions, relevance and provenance]
  V --> B[Context budget allocation]
  S[(Authoritative workflow store)] --> B
  H[(History and summaries)] --> B
  P[System policy + task instructions] --> B
  B --> C[Claude request]
  C --> X[Evidence and output validation]
  X --> O[Response or escalation]
```

For each retrieved chunk keep metadata: `document_id`, `version`, `chunk_id`, `source_uri` or internal pointer, classification, access scope, and retrieval timestamp. Prefer immutable reference IDs and document-version hashes over unsourced prose. Attach the metadata next to its excerpt, and record exactly which source versions supported the answer.

**Important:** Retrieval filtering must enforce permissions *before* context reaches Claude. A context assembler is not a substitute for authorization.

### Why retrieval may fail in the middle

A relevant paragraph buried among 100 similar or contradictory extracts may be overlooked or diluted. This is often called the **lost-in-the-middle** problem. Architecture-level responses include reducing irrelevant content, reranking by specific question, grouping related evidence, surfacing critical excerpts with clear citations, and validating the answer against independently retrieved facts. Merely instructing a model to “pay attention” is not a reliable fix.

Prompts can use document tags and source labels to improve parsing, but tags do not change the trust status of external documents. See Anthropic prompting guidance: https://docs.anthropic.com/en/docs/build-with-claude/prompt-engineering/prompt-templates-and-variables

## 5. History strategies: truncate, summarize, compact, retrieve

| Strategy | Mechanism | Good fit | Failure mode | Mitigation |
|---|---|---|---|---|
| Truncate | Drop older low-value turns | Stateless or short tasks | Loses early constraints | Never drop authoritative state; preserve latest task and critical references |
| Summarize | Create a shorter account of old turns | Long exploratory discussion | Omits facts, uncertainty, ownership | Keep links to originals, highlight unresolved items, verify summary |
| Compaction | Replace extensive history with a structured summary | Long-running agents | Silent change of meaning, loss of tool detail | Persist checkpoints, track summary version, revalidate |
| Retrieve on demand | Fetch only needed historical evidence | Investigations with large records | Missed or outdated retrieval | Search by case ID, enforce access scope/version; validate coverage |
| Context editing | Clear old tool or thinking blocks selectively | Tool-heavy workflows | Lost tool observations | Save verified extracts and source IDs before clearing |
| Durable memory/state | Store structured facts in an external system | Multi-session continuity | Stale or poisoned entries | Identity checks, provenance, versioning, expiry and revocation |

Anthropic documents context editing, server-side compaction, and a memory tool, but their support and configuration differ by model, deployment surface, SDK, and API version. Do not claim every environment implements them identically. Check the live feature documentation before enabling them.

- Context editing: https://platform.claude.com/docs/en/build-with-claude/context-editing
- Compaction: https://platform.claude.com/docs/en/build-with-claude/compaction
- Memory tool: https://platform.claude.com/docs/en/agents-and-tools/tool-use/memory-tool

### A safe compacted summary format

```yaml
case_id: CASE-2026-041
summary_version: 3
based_on_events_through: 208
current_goal: "Investigate payment anomaly; prepare draft report"
findings:
  - claim: "Three invoices share a beneficiary"
    evidence_refs: ["DOC-17@v4#p2", "DOC-29@v1#p3"]
unresolved:
  - "Bank-account ownership verification pending"
state_refs:
  - "APPROVAL-EVT-0081"  # pointer, not an authorization token
warnings:
  - "Do not infer approval status from this summary"
```

This summary is useful context but not authoritative. The application must separately fetch the live approval event and validate it before permitting the relevant action.

## 6. Authoritative state preservation (2.4.3)

The central scenario: During a five-hour investigation, an authorized reviewer approved the assistant to **draft** a risk briefing for case `CASE-2026-041`, but **did not approve** its release to a regulator. Later, the model's old history is compacted. The assistant must not confuse *draft approved* with *release approved*, even if a summary erroneously says “approved.”

### The dangerous design

```text
Conversation says "Approved" → summary says "approved" →
Claude infers permission → outbound reporting tool executes
```

This fails because unverified conversational text has been promoted into authority.

### The safer design

```mermaid
flowchart TD
  E[Reviewer action] --> I[Identity + authorization verified]
  I --> L[(Append-only approval event log)]
  L --> F[Current effective approval state]
  H[History / compacted summary] --> C[Context assembly]
  F --> C
  C --> M[Claude drafts / proposes action]
  M --> G{Backend policy gate}
  F --> G
  G -->|Approval scope matches| T[Permitted action]
  G -->|Missing / expired / revoked| N[Deny or request human review]
```

The approval record should include at least: `case_id`, `action_scope`, approver identity and role, authorization result, approval event ID, subject/resource version, expiry or revocation state where applicable, and audit timestamps. The enforcement layer verifies the actual scope for each consequential action. The model receives only the minimally necessary factual status and references.

### Approval invariants

1. A model-generated or user-written sentence does **not** create application authority.
2. No history-trimming or compaction operation may alter the independent approval store.
3. A missing, ambiguous, expired, mismatched, or revoked approval means **deny**.
4. Action execution checks the **current authoritative store**, not the prompt text.
5. The approved scope and object version must match the proposed action.
6. Every action decision records the approval event reference used.
7. The context assembler must never misrepresent a required approval as being present if the authoritative record is absent.

**Important nuance:** Preserving the approval statement verbatim in history is useful for study and traceability, and the roadmap explicitly asks for such a test. However, it still is not sufficient to authorize an action. The true production safeguard is a separately verified state store and backend gate.

## 7. End-to-end investigative assistant

### System components

- **Client and API gateway:** Authenticate the investigator and route requests.
- **Case/workflow database:** Store case status, findings, assignments and current approvals.
- **Document service:** Provide ACL-filtered, versioned source material.
- **Search/reranking:** Select relevant documents and rank their relevance.
- **History store:** Keep transcript and previous tool results according to retention policy.
- **Summary service:** Produce compacted, provenance-linked summaries.
- **Context assembler:** Enforce priority and budget before Claude is called.
- **Claude model:** Analyze authorized evidence and propose findings or next steps.
- **Policy/action gateway:** Recheck approval and authorization for consequential actions.
- **Observability:** Measure context usage, missing citations, retrieval quality, latency, and action denials.

### Example execution

1. An investigator asks for a payment-risk briefing.
2. The application fetches the latest case state and verified approval records.
3. The retrieval system filters the corpus by the investigator's entitlements, searches relevant evidence, and reranks results.
4. The assembler places policy and current state before supporting evidence and history, leaving adequate output headroom.
5. Claude produces a draft citing document IDs and explains unresolved items.
6. Independent validators check citations, state consistency, and output structure.
7. The investigator requests release. The backend checks a separate **release** approval; since only **draft** approval exists, the release is denied and escalated.
8. Before a later request, old history may be compacted. The authoritative approval store remains unchanged.

This remains correct even if the summary says "case approved" and even if the model forgets an older sentence.

## 8. Build: `ContextAssembler` with safe priority behavior

The following example uses Python 3.9+ and the standard library. It is designed to demonstrate *priority selection*, *history trimming*, and *non-authoritative summaries*. The default counting method is a **deliberately conservative word-based educational approximation**, **not actual Anthropic tokens**. Swap in a callback backed by Anthropic's token-counting API for production budgeting. Security-sensitive deployment would also require verified approval-event signatures and access checks, not just dataclass objects.

```python
from dataclasses import dataclass
from typing import Callable, Dict, List, Optional


class ContextBudgetError(Exception):
    pass


@dataclass(frozen=True)
class ApprovalRecord:
    event_id: str
    case_id: str
    action_scope: str
    status: str
    # Educational model; production records must also bind
    # approver identity, permissions, object version, expiry, etc.


@dataclass(frozen=True)
class ContextPacket:
    system_prompt: str
    authoritative_state: str
    retrieved_chunks: List[str]
    conversation_history: List[Dict[str, str]]
    used_tokens_estimate: int


class ContextAssembler:
    def __init__(self, token_counter: Optional[Callable[[str], int]] = None):
        self.count = token_counter or (lambda s: len(s.split()))

    def assemble(
        self,
        system_prompt: str,
        retrieved_chunks: List[str],
        conversation_history: List[Dict[str, str]],
        max_tokens: int,
        approvals: Optional[List[ApprovalRecord]] = None,
        current_case_id: Optional[str] = None,
    ) -> ContextPacket:
        if max_tokens <= 0:
            raise ValueError("max_tokens must be positive")
        # Only independently verified approval records should be passed in.
        relevant = [a for a in (approvals or [])
                    if a.case_id == current_case_id]
        state = "\n".join(
            "Approval event %s: scope=%s status=%s" %
            (a.event_id, a.action_scope, a.status)
            for a in relevant
        ) or "No verified approvals supplied"

        used = self.count(system_prompt) + self.count(state)
        if used > max_tokens:
            raise ContextBudgetError("Mandatory context exceeds budget")

        chosen_chunks: List[str] = []
        # Input order is already assumed to be authorized and reranked.
        for chunk in retrieved_chunks:
            cost = self.count(chunk)
            if used + cost <= max_tokens:
                chosen_chunks.append(chunk)
                used += cost

        # The newest messages are more important than older messages.
        chosen_history_reversed: List[Dict[str, str]] = []
        for msg in reversed(conversation_history):
            content = msg.get("content", "")
            cost = self.count(content)
            if used + cost <= max_tokens:
                chosen_history_reversed.append(msg)
                used += cost
        return ContextPacket(
            system_prompt=system_prompt,
            authoritative_state=state,
            retrieved_chunks=chosen_chunks,
            conversation_history=list(reversed(chosen_history_reversed)),
            used_tokens_estimate=used,
        )


def action_is_authorized(
    action: str, case_id: str, approvals: List[ApprovalRecord]
) -> bool:
    # Actual backend must fetch effective state from the trusted store,
    # verify identity, version, expiry and revocation on every action.
    return any(a.case_id == case_id and a.action_scope == action
               and a.status == "approved" for a in approvals)


def test_history_approval_survives_in_authoritative_state():
    a = ContextAssembler()
    approval = ApprovalRecord("EVT-81", "CASE-41", "draft", "approved")
    history = [
        {"role": "user", "content": "Approval EVT-81: draft permitted"},
        {"role": "assistant", "content": "Long irrelevant narrative " * 20},
        {"role": "user", "content": "Please draft the report"},
    ]
    packet = a.assemble(
        "Follow policies", ["SRC-1: transaction anomaly"],
        history, 15, [approval], "CASE-41"
    )
    # Historical approval may be trimmed; verified state always survives.
    assert "EVT-81" in packet.authoritative_state
    assert action_is_authorized("draft", "CASE-41", [approval])
    assert not action_is_authorized("release", "CASE-41", [approval])


def test_fail_closed_when_mandatory_state_does_not_fit():
    a = ContextAssembler()
    try:
        a.assemble("Policy words", [], [], 1,
                   [ApprovalRecord("EVT-81", "CASE-41", "draft", "approved")],
                   "CASE-41")
    except ContextBudgetError:
        return
    raise AssertionError("Expected a failure, not silent state truncation")


if __name__ == "__main__":
    test_history_approval_survives_in_authoritative_state()
    test_fail_closed_when_mandatory_state_does_not_fit()
    print("2 context safety tests passed")
```

### What the reference implementation deliberately does not guarantee

- **The `word split` counter is not an Anthropic token count.** It ignores role/tool serialization and real tokenizer behavior. The application must count the complete request and reserve model-output space.
- **Approval records are assumed trusted.** In production, fetch effective state from an authorized durable store, verify integrity and revocations, and recheck at action time.
- **Retrieved chunks are assumed already permission-filtered and reranked.** The assembler does not grant document access.
- **The most recent user question can still be omitted if all space is occupied by retrieved chunks.** In production, model the *current task* as mandatory rather than optional history, and include it before evidence.
- **History turns are selected individually.** A production system should preserve coherent user/assistant/tool sequences rather than orphaning results or breaking tool-call protocol.
- **An educational packet is not an executable Claude API request.** Integrate with valid Messages API formatting and the exact model's token-counting endpoint.

These limitations are themselves architectural lessons: a reliable production context assembler needs typed input categories and enforceable invariants, not just a truncation algorithm.

### Production improvement: explicit input classes

In production, define mandatory `policy`, `current_task`, `effective_state` and optional `retrieval_evidence`, `summary`, `history`, and `tool_trace`. Use a two-pass algorithm: validate and reserve mandatory material; then rank optional evidence under the remaining token budget. If the required evidence cannot fit, respond with an explicit incompleteness status or break the task into subquestions. Keep full source references outside the prompt for later verification.

## 9. Measuring context quality and economics

| Metric | Why it matters | Practical signal |
|---|---|---|
| Input tokens per accepted answer | Controls inference economics | Input usage / responses passing quality gates |
| Relevant evidence coverage | Detects under-retrieval | Required source facts present in selected chunks |
| Citation precision | Detects unsupported grounding | Correct citations / produced citations |
| Recall of binding instructions | Detects context loss | Safety and policy evaluations across long sessions |
| Provenance completeness | Supports audit | Findings with immutable source/version refs |
| Summary fidelity | Detects compaction drift | Summary facts vs source event log |
| Approval preservation | Critical safety invariant | Zero unauthorized releases across context transitions |
| Context overflow/compaction frequency | Identifies inefficiency | Counts by workflow, model, task |
| Time to accepted completion | Business outcome | End-to-end latency including retries and review |

**Token cost formula:**

```text
inference_cost ≈ input_tokens × input_price_per_token
               + output_tokens × output_price_per_token
               + other billed operations
```

Cache-write and cache-read input tokens may have separate pricing; routing, thinking, compaction, and tool-heavy flows may add further usage. Avoid forecasting savings without provider-specific rates and measured usage. Prompt caching is addressed in Lesson 2.5, not assumed in the current calculation.

## 10. Architecture decision: summarize, truncate, or retrieve on demand?

**Decision context:** A multi-session banking investigation has 400k tokens of historical messages and tool outputs. The next task needs two recent approvals, seven authoritative documents, one unresolved issue, and the latest user instruction.

- **Truncate older dialogue** when its content is repetitive and not required for the next decision. Never rely on truncation to preserve approvals.
- **Summarize or compact** the investigation narrative to keep conclusions and open questions, but preserve source and event references and validate them.
- **Retrieve on demand** from the case record and document repository for authoritative facts, exact quoted evidence, and current permissions.
- **Preserve mandatory policy, current task and verified effective approval state** independently of history summaries.

**Proposed architecture:** Hybrid retrieval + structured summary + durable workflow state, with a context assembler that protects mandatory facts. **Consequences:** Additional implementation and storage complexity, but better auditability, context efficiency, and resistance to accidental state loss. **Revisit when:** Retrieval quality underperforms, audit requirements change, or measured long-context economics justify another design.

## 11. Common exam traps

1. **“The model has a large context window, so send everything.”** Capacity does not guarantee recall or grounding; curate evidence.
2. **“A summary preserves all important information.”** Summaries can omit or distort; bind important state to a verified store.
3. **“Pin the approval message as a prompt and it is safe.”** Retaining text is not permission enforcement; reauthorize actions at the backend.
4. **“Use a more expensive model to fix retrieval.”** Missing or unauthorized evidence is an integration/data problem.
5. **“Drop the oldest messages until it fits.”** An early message may define a binding boundary; rank by importance, not only recency.
6. **“The input is valid JSON, so the state is correct.”** Schema validity is separate from provenance and authorization.
7. **“Context editing equals durable memory.”** Clearing and summarizing context are not a transactional state store.
8. **“Token counting is just text length.”** Tool schemas, model behavior and protocol format matter.

## 12. Final summary

The workflow is:

**Classify information → protect authoritative state → retrieve authorized evidence → allocate token budget → compact optional history → run Claude → validate sources and output → enforce actions against the current state store → monitor drift and cost.**

A professional architect should explain *why* every item is in context, whether it is current and trustworthy, what happens if it is missing, and which components remain responsible when the model forgets something.

**Lesson 2.4 is complete as teaching material.** No quiz or user assessment is required. The next lesson in the curriculum is 2.5, Prompt Reuse, Caching & Modularization.

## References

**Skill sources**
- `ccar-p-certification-coach/professional-roadmap.md`, Phase 2 Week 4 Lesson 2.4 (three objectives, investigative scenario, `ContextAssembler` build).
- `ccar-p-certification-coach/roadmap.md`, Domain 2 Lesson 2.4.
- `ccar-p-certification-coach/references/exam-blueprint.md`, December 7, 2026 mapping.

**Anthropic documentation (checked November 23, 2026)**
- Context windows: https://platform.claude.com/docs/en/build-with-claude/context-windows
- Token counting: https://platform.claude.com/docs/en/build-with-claude/token-counting
- Context editing: https://platform.claude.com/docs/en/build-with-claude/context-editing
- Compaction: https://platform.claude.com/docs/en/build-with-claude/compaction
- Memory tool: https://platform.claude.com/docs/en/agents-and-tools/tool-use/memory-tool
- Prompting best practices: https://docs.anthropic.com/en/docs/build-with-claude/prompt-engineering/prompt-templates-and-variables

*Example case IDs, metrics, budgets, decisions and code are illustrative, not examination standards or production measurements.*
