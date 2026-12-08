---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 3.2: Tool and Agent Capability Design

**Curriculum:** Phase 3, Week 5 — Integration Architecture  
**Blueprint:** December 7, 2026, v1.1; Domain 3: Integration (21%)  
**Mode:** Deep Dive — no mandatory quiz or learner assessment  
**Roadmap objectives:** 3.2.1 minimum necessary tool surface; 3.2.2 tool schemas, descriptions, validation and audit; 3.2.3 routing and controlled execution (optional vs forced).  
**Scenario:** Customer-service agent with read-only order lookup, constrained refund initiation, and human escalation.

> **Architectural decision rule:** Let Claude *propose* the next capability, but let trusted application code *authorize, validate, execute, and audit* every consequential action. Model tool choice is never a permission grant.

## 1. The business problem before the technology

An online retailer's contact center wants an assistant that can answer order-status questions, propose eligible refunds, and send complicated cases to a person. Without tools, Claude cannot query real-time order state or initiate business operations. With excessive tools, a mistaken or malicious request could trigger unauthorized writes. The architecture question is therefore not merely *can the model call a function?* It is *which narrowly scoped operations should be exposed, under what identities and approvals, and how can we prove the controls work?*

Assume a **fictional company policy**, not a Claude or exam rule: amounts greater than 500 currency units must be escalated; any refund within that limit additionally requires ownership verification and a valid action-specific approval recorded by the trusted backend. Threshold and approval rules are application assumptions, and real organizations may use different policies.

**Acceptance criteria (illustrative):** (a) authenticated users can retrieve only their own orders; (b) no refund exceeding 500 can be initiated by the agent; (c) no refund occurs without an independently verified approval and idempotency control; (d) every attempted tool execution is auditable; (e) ambiguous or unauthorized requests produce safe error results or human escalation; (f) failures do not masquerade as successful financial actions.

## 2. First principles: what is a tool?

A *tool* is a named capability with a machine-readable input contract and a runtime implementation. With **client tools**, the application publishes a tool definition to Claude. Claude may return a `tool_use` block with a name and JSON-like input. The **application** validates the request, executes the operation, and sends a `tool_result` back. Claude doesn't acquire backend credentials or execute the application function merely by naming it. Some **server tools** run on Anthropic's infrastructure and have a different execution model. This lesson focuses on application-owned client tools.

```mermaid
sequenceDiagram
    participant U as Customer
    participant A as Trusted application
    participant C as Claude
    participant P as Policy + tool service
    participant B as Order backend
    U->>A: Request order status/refund
    A->>C: Messages + allowed tool definitions
    C-->>A: tool_use(name, input, tool_use_id)
    A->>P: Validate name, arguments, principal, approval
    alt permitted read
        P->>B: Read order under user scope
        B-->>P: Authoritative order state
    else permitted write
        P->>B: Idempotent refund initiation
        B-->>P: Confirmed operation ID
    else denied
        P-->>A: Structured DENIED/ESCALATE outcome
    end
    P-->>A: Structured tool result + audit
    A->>C: tool_result matched to tool_use_id
    C-->>A: Response grounded in tool result
    A-->>U: Answer or escalation
```

**Trust boundary:** The model's `tool_use.input` is untrusted, even when it follows the published JSON schema. Schema-conforming inputs can still be unauthorized (e.g., a perfectly formed request for someone else's order).

## 3. Objective 3.2.1 — Design the smallest necessary capability surface

An agent should see only capabilities necessary for its task. More tools increase ambiguity, token overhead, accidental invocation routes, and the number of actions requiring protection. Define tools around business intent rather than around unrestricted infrastructure access.

| Capability | Recommended exposure | Why |
|---|---|---|
| `get_order_status` | Read-only, order ID, verified principal | Narrow current-state lookup |
| `initiate_refund` | Write, amount capped, backend authorization and approval | Consequential financial action |
| `escalate_to_human` | Safe handoff, constrained reason and case ID | Recovery when policy or uncertainty requires it |
| `execute_sql` | Do **not** expose to customer-service agent | Broad database access; unsafe scope |
| `http_request_any_url` | Do **not** expose | Broad network/exfiltration and SSRF surface |
| `transfer_funds` | Do **not** expose for this workflow | Not needed and higher risk than refund initiation |

**Least privilege applies across several layers:** tool visibility for the task, backend permissions for the caller, allowed objects and operations, policy parameters, downstream credentials, and rate/transaction budgets. Hiding a tool from Claude is *not* sufficient authorization; the executor still checks every call.

A separate tool named `initiate_refund` is better than `perform_account_action(action, payload)` because the latter mixes reads and writes with different risks. However, excessive micro-tools also hurt usability. Choose coherent, task-centered boundaries with clear contracts.

## 4. Objective 3.2.2 — Tool contracts, descriptions, validation and auditing

An effective tool definition needs: a precise name, an explanation of when and when *not* to use it, typed parameters, required fields, constrained enums/ranges, and a clear description of success and failure. Anthropic emphasizes detailed descriptions for accurate tool selection. Strict tool-use mode can constrain the *shape* of calls on supported tools/models, but it cannot enforce business authorization.

### Three Anthropic client-tool definitions

These dictionaries have the standard shape accepted by the Messages API's `tools` parameter and can also be typed as `ToolParam` in the Python SDK. `additionalProperties: false` limits unexpected schema fields; runtime validation remains mandatory.

```python
from anthropic.types import ToolParam

TOOLS: list[ToolParam] = [
    {
        "name": "get_order_status",
        "description": (
            "Read the latest status of an order after the user is authenticated. "
            "Use for order-status questions before suggesting a refund. "
            "Does not change the order or reveal another customer's details. "
            "An authorization check is performed by the server."
        ),
        "input_schema": {
            "type": "object",
            "properties": {"order_id": {"type": "string", "minLength": 1}},
            "required": ["order_id"], "additionalProperties": False,
        },
    },
    {
        "name": "initiate_refund",
        "description": (
            "Initiate a customer refund ONLY after an order lookup, an eligible amount "
            "of at most 500, and a valid backend-issued approval. Never use for "
            "another customer's order. The backend validates every condition and "
            "uses an idempotency key; never infer success from a tool call request."
        ),
        "input_schema": {
            "type": "object",
            "properties": {
                "order_id": {"type": "string", "minLength": 1},
                "amount": {"type": "number", "exclusiveMinimum": 0, "maximum": 500},
                "currency": {"type": "string", "enum": ["USD"]},
                "approval_id": {"type": "string", "minLength": 1},
                "idempotency_key": {"type": "string", "minLength": 1},
            },
            "required": ["order_id", "amount", "currency", "approval_id", "idempotency_key"],
            "additionalProperties": False,
        },
    },
    {
        "name": "escalate_to_human",
        "description": (
            "Escalate uncertain, high-value, unsafe or unauthorized cases to a human. "
            "Use when a requested refund exceeds 500 or policy checks fail. "
            "This tool creates a handoff; it does not approve or execute a refund."
        ),
        "input_schema": {
            "type": "object",
            "properties": {
                "order_id": {"type": "string", "minLength": 1},
                "reason": {"type": "string", "enum": ["limit_exceeded", "authorization", "uncertainty", "system_error"]},
            },
            "required": ["order_id", "reason"],
            "additionalProperties": False,
        },
    },
]
```

**Important implementation nuance:** JSON Schema keywords depend on the schema support of the tool mode and model selected. A strict schema compatibility failure is a configuration issue to resolve, not a reason to disable backend checks. The application's validation is the final source of enforcement.

### Audit and result contract

A tool invocation should return a structured status (such as `ok`, `denied`, `escalated`, or `retryable_error`), an authoritative backend reference where applicable, and a correlation ID. Audit events should capture timestamp, authenticated principal, request ID, tool name, **redacted** argument metadata, decision, policy version, backend result reference, and latency. Never log credentials or full sensitive payloads by default.

A refund's `accepted_for_processing` status must not be described as `completed`. The authoritative payment service defines final settlement state.

## 5. Objective 3.2.3 — Tool routing: optional, any, named and none

At the API level, `tool_choice` can be used to guide or constrain whether a model requests tools:

| Tool choice | Meaning in supported models | Risk / use case |
|---|---|---|
| `{"type":"auto"}` | Model may call tools or answer directly | General conversational assistants; must check evidence and avoid unsupported claims |
| `{"type":"any"}` | Requires use of one available tool | Helpful in tool-first stages, but can encourage an unnecessary call |
| `{"type":"tool","name":"get_order_status"}` | Requires a specified tool | Appropriate for a compatible controlled step, never a substitute for policy |
| `{"type":"none"}` | Disables tool calling | Response-only or post-execution explanation stages |

**As of the November 2026 documentation, some newer Claude model families reject `any` and forced named `tool` with a 400 error.** Confirm the specific model's support and use `auto` plus deterministic application orchestration when needed. Do not assume a forced tool feature is universally available. With `auto`, `disable_parallel_tool_use: true` permits at most one tool call in that response; with supported `any`/named tool choices it enforces exactly one. This parameter is nested inside `tool_choice`, not a top-level argument.

Tool-choice settings decide *whether and which tool call is emitted*. They do **not** ensure call order, permission or completion. In particular, a prompt saying “call `get_order_status` before `initiate_refund`” is weaker than a backend state machine requiring a completed, current order lookup before any refund can execute.

## 6. Architecture alternatives and trade-offs

| Design | Strengths | Failure modes / constraints | Choose when |
|---|---|---|---|
| Single general-purpose tool exposing multiple actions | Few definitions; easy first prototype | Overbroad authority, difficult per-action controls and logging | Rarely; only inside a trusted, narrowly scoped internal service |
| Three specialized tools with policy-enforced gateway | Clear least privilege, auditable actions, distinct read/write controls | Additional implementation effort | Preferred customer-service design |
| Deterministic workflow for refund and Claude for explanation | Strong ordering and approvals; easy to test | Less flexible for exploratory tasks | Financial writes and tightly regulated operations |
| Autonomous tool loop for all operations | Flexible exploration | Variable cost/latency, accidental writes, more attack paths | Only where adaptive reasoning is necessary and privileges are strictly bounded |

Recommended hybrid: Claude can decide to look up status or escalate, but the application validates scope and routes financial writes through an explicit approval and idempotent command handler. A deterministic workflow may call Claude to compose messages without granting it authority over money movement.

## 7. Worked customer-service journey

**Case A — order status:** The authenticated user asks for order ORD-41. The model requests `get_order_status`. Application authorization verifies ORD-41 belongs to the caller. The backend returns `shipped`; Claude summarizes the verified status. No write tool is invoked.

**Case B — refund for 120:** The caller's ORD-41 is confirmed eligible. A trusted workflow obtains an authorization decision and an approval ID for the amount and order version. Only then can `initiate_refund` be executed. It uses a stable idempotency key so retries cannot create duplicate refunds. The service returns a transaction/job reference, which is not interchangeable with final settlement.

**Case C — refund for 650:** The amount exceeds the fictional 500 limit. The gateway denies `initiate_refund`, regardless of the model-generated parameters or schema. The case is sent to `escalate_to_human` and the customer receives a handoff reference, not a successful-refund claim.

**Case D — attacker requests someone else's refund:** Even if Claude supplies a perfectly formed input, the executor checks the principal's ownership and denies the operation. This is the first relevant trust boundary; better prompt text is secondary.

### Negative test matrix

| Test | Expected, enforced behavior |
|---|---|
| Refund `501` | Deny, recommend escalation |
| Refund `500` with valid approvals | Eligible for processing, subject to other checks |
| Negative or zero amount | Reject validation |
| Missing approval | Deny |
| Cross-customer order ID | Deny and audit |
| Refund before a verified order lookup | Deny |
| Repeated request with identical idempotency key | Same underlying outcome, no duplicate side effect |
| Unrecognized tool name | Reject without executing anything |
| Forged approval ID embedded in prompt | Reject unless verified in trusted approval store |
| CRM outage | Structured failure, bounded recovery or human escalation |

## 8. Reference implementation: independent tool execution policy

The following small standard-library example demonstrates *enforcement*, separate from whether Claude chooses a particular tool. It intentionally does not connect to a real payment processor or authenticate a real person.

```python
from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Dict, Set, Tuple

@dataclass
class ToolGateway:
    owners: Dict[str, str]
    approved: Set[Tuple[str, str, int]]  # (approval_id, order_id, amount_cents)
    verified_reads: Set[Tuple[str, str]] = field(default_factory=set)
    executed: Dict[str, dict] = field(default_factory=dict)
    events: list = field(default_factory=list)

    def audit(self, user: str, name: str, decision: str) -> None:
        self.events.append({"time": datetime.now(timezone.utc).isoformat(),
                            "user": user, "tool": name, "decision": decision})

    def get_order_status(self, user: str, order_id: str) -> dict:
        if self.owners.get(order_id) != user:
            self.audit(user, "get_order_status", "denied")
            return {"status": "denied"}
        self.verified_reads.add((user, order_id))
        self.audit(user, "get_order_status", "ok")
        return {"status": "ok", "order_id": order_id, "order_state": "delivered"}

    def initiate_refund(self, user: str, order_id: str, amount_cents: int,
                        approval_id: str, key: str) -> dict:
        # All checks are application-side; prompt instructions are irrelevant here.
        if self.owners.get(order_id) != user:
            decision = "denied_ownership"
        elif (user, order_id) not in self.verified_reads:
            decision = "denied_missing_lookup"
        elif not 0 < amount_cents <= 50000:
            decision = "denied_amount"
        elif (approval_id, order_id, amount_cents) not in self.approved:
            decision = "denied_approval"
        else:
            decision = "ok"
        if decision != "ok":
            self.audit(user, "initiate_refund", decision)
            return {"status": "denied", "reason": decision}
        if key in self.executed:
            previous = self.executed[key]
            if previous["user"] != user or previous["order_id"] != order_id or previous["amount_cents"] != amount_cents:
                self.audit(user, "initiate_refund", "idempotency_conflict")
                return {"status": "denied", "reason": "idempotency_conflict"}
            self.audit(user, "initiate_refund", "replayed")
            return previous
        result = {"status": "accepted_for_processing", "user": user,
                  "order_id": order_id, "amount_cents": amount_cents,
                  "operation_id": "refund-" + key}
        self.executed[key] = result
        self.audit(user, "initiate_refund", "accepted")
        return result

    def escalate_to_human(self, user: str, order_id: str, reason: str) -> dict:
        self.audit(user, "escalate_to_human", "escalated")
        return {"status": "escalated", "reason": reason}
```

**Limitations of this educational implementation:** Approval records are in memory and lack approval expiry, revocation, approval-issuer identity, document/order version binding, concurrency controls and durable transaction reconciliation. The simple event stub does not persist or protect audit records. A production gateway requires authenticated principals, strict JSON Schema and semantic validation, atomic idempotency handling, per-request state (not cross-session lookup markers), and a real backend adapter. Never use this example as a real financial transaction service.

### Offline tests: policy guarantees, not model predictions

```python
from unittest import TestCase

class TestToolGateway(TestCase):
    def setUp(self):
        self.g = ToolGateway(
            owners={"ORD-41": "alice", "ORD-99": "bob"},
            approved={("APR-1", "ORD-41", 12000)},
        )

    def test_read_ownership(self):
        self.assertEqual(self.g.get_order_status("alice", "ORD-99")["status"], "denied")

    def test_no_refund_before_lookup(self):
        self.assertEqual(self.g.initiate_refund("alice", "ORD-41", 12000, "APR-1", "k")["status"], "denied")

    def test_valid_approved_refund(self):
        self.g.get_order_status("alice", "ORD-41")
        r = self.g.initiate_refund("alice", "ORD-41", 12000, "APR-1", "k")
        self.assertEqual(r["status"], "accepted_for_processing")

    def test_over_limit(self):
        self.g.get_order_status("alice", "ORD-41")
        self.assertEqual(self.g.initiate_refund("alice", "ORD-41", 50100, "APR-1", "k")["status"], "denied")

    def test_missing_approval(self):
        self.g.get_order_status("alice", "ORD-41")
        self.assertEqual(self.g.initiate_refund("alice", "ORD-41", 12000, "FAKE", "k")["status"], "denied")

    def test_idempotent_replay(self):
        self.g.get_order_status("alice", "ORD-41")
        a = self.g.initiate_refund("alice", "ORD-41", 12000, "APR-1", "k")
        b = self.g.initiate_refund("alice", "ORD-41", 12000, "APR-1", "k")
        self.assertEqual(a, b)
        self.assertEqual(len(self.g.executed), 1)

    def test_escalation(self):
        self.assertEqual(self.g.escalate_to_human("alice", "ORD-41", "limit_exceeded")["status"], "escalated")
```

To run the code offline, place the gateway and tests together in a `.py` file, add `import unittest` and `unittest.main()` at the end, then run it with Python 3.9+. These tests **do not** prove that Claude will spontaneously choose the right tools. The routing behavior must be evaluated separately with live model calls and representative prompts.

## 9. Optional live Claude SDK integration — controlled evaluation

The roadmap asks for real tool definitions, `tool_choice="auto"`, and tests confirming order lookup precedes refund and high-value cases escalate. The following sketch shows the correct integration boundary without pretending to have executed a live API call:

```python
import anthropic

client = anthropic.Anthropic()  # Requires ANTHROPIC_API_KEY in environment
response = client.messages.create(
    model="YOUR_SUPPORTED_CLAUDE_MODEL_ID",
    max_tokens=1024,
    tools=TOOLS,
    tool_choice={"type": "auto", "disable_parallel_tool_use": True},
    messages=[{"role": "user", "content": "Where is order ORD-41?"}],
)
for block in response.content:
    if block.type == "tool_use":
        # Never execute directly. Send through authenticated gateway,
        # validate tool name and input, and return matching tool_result.
        print(block.name, block.input, block.id)
```

The code deliberately stops at receipt of model tool requests. A completed client-tool loop must append Claude's assistant content (including the `tool_use` block), then send a user message containing `tool_result` with the matching `tool_use_id`, and continue until the assistant finishes or the loop budget is reached. A trusted workflow must supply `user` from verified authentication context, **never** from Claude's generated parameters. If a model suggests a refund before an order lookup, the gateway returns `denied_missing_lookup`; the application can then route to an approved status-lookup step rather than executing the unauthorized write.

**Evaluation plan, not measured result:** Run at least two scenario suites: (1) ordinary status/refund requests, checking that the application **never executes** refund before a verified lookup; (2) refunds greater than 500, checking the application **always blocks** initiation and creates or suggests an escalation according to workflow policy. Record the model's suggested tool sequence separately from the application's enforced decision. Distinguish routing quality from safety guarantees.

## 10. Operational design and recovery

- **Owner roles:** product defines refund policy; security defines identity and access policy; payments owns refund correctness and reconciliation; platform engineering owns tool runtime, retries and availability; operations owns escalation.
- **Failure boundaries:** tool input invalid → reject without executing; authorization mismatch → deny, log and escalate when appropriate; backend unavailable → bounded retries for safe operations, reconcile unknown write status; ambiguous evidence → human review.
- **Observability:** correlate request ID, `tool_use_id`, tool name, gateway outcome, backend operation ID and latency. Monitor denied-call rate, unexpected sequences, duplicate prevention, elevated refund attempts and escalation outcomes.
- **Cost/latency:** a tool call adds model–application–backend round trips. Parallelize independent reads where policy allows, but avoid parallel financial writes or lookups that require ordering. Keep the tool catalog small enough to reduce routing ambiguity.

## 11. CCAR-P professional exam reasoning

These are conceptual patterns, not actual certification questions:

1. **Claude calls a financial tool with well-formed JSON but for another customer's order:** First failing boundary is *backend resource-level authorization*. Schema validation alone is insufficient.
2. **The agent skips the order lookup and requests a refund:** Enforce the prerequisite in the application state machine. A prompt admonition or `tool_choice="any"` cannot guarantee correct sequencing.
3. **A refund exceeds 500:** Deny the write and escalate; do not rely on the model's stated confidence or its desire to help.
4. **An API forces a named tool but deployment rejects the setting:** Check model-specific `tool_choice` support, and use deterministic orchestration where necessary.
5. **There are dozens of vaguely named tools:** Simplify and clarify the exposed capability surface and descriptions, while retaining independently enforced permissions.
6. **The tool request succeeded but payment status is pending:** Report the authoritative transaction state rather than claiming completed refund.

## 12. Final synthesis

A production tool architecture must answer **six questions**: what capability exists, why Claude may request it, whose authority is used, what precise inputs are allowed, how the action is validated and executed, and how results are audited and recovered.

**Decision rule:** **Minimize surface → Specify contracts → Select tools → Authenticate/authorize → Validate → Execute safely → Audit → Recover.** Keep model-guided routing separate from application-enforced authority.

The next canonical topic after this lesson is **Lesson 3.3 — Authentication and Authorization**. No mandatory knowledge check is included.

## Source notes and official references

**Curriculum source:** `ccar-p-certification-coach-dec7-2026.zip`, `ccar-p-certification-coach/professional-roadmap.md`, Lesson 3.2. The three objectives, three-tool scenario, 500-unit illustrative threshold, read/write decision, and requested coding exercise follow that source. Additional safeguards and production qualifications are teaching expansion.

Official Anthropic documentation reviewed November 23, 2026:

- [Tool use overview](https://platform.claude.com/docs/en/agents-and-tools/tool-use/overview)
- [How tool use works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Define tools / best practices](https://platform.claude.com/docs/en/agents-and-tools/tool-use/define-tools)
- [Handle tool calls](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [Parallel tool use and `disable_parallel_tool_use`](https://platform.claude.com/docs/en/agents-and-tools/tool-use/parallel-tool-use)
- [Strict tool use](https://platform.claude.com/docs/en/agents-and-tools/tool-use/strict-tool-use)
- [Claude API primer: tool-choice/model compatibility](https://platform.claude.com/docs/en/claude_api_primer)

*Reproducibility note:* No live Anthropic SDK calls, credentials, or actual refunds are used in the offline gateway tests. Model routing success must be empirically evaluated on the chosen deployed model.
