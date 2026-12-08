---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P Certification Coach — Lesson 3.7: Integration Reliability and Recovery

**Phase:** 3 — Enterprise Integration | **Week:** 7 | **Domain:** 3 — Integration (21%, December 7, 2026 roadmap) | **Mode:** Deep Dive  
**Status:** Teaching material delivered. No learner assessment or production benchmark performed.  
**Curriculum authority:** `professional-roadmap.md`, Lesson 3.7, from `ccar-p-certification-coach-dec7-2026.zip`.

> **Architecture principle:** Treat model-generated tool calls as requests, not proof of execution. Reliability means preserving correct business outcomes when dependencies time out, retry, partially commit, or become unavailable.

## Learning objectives and exam alignment

1. **3.7.1:** Apply timeouts, retries with bounded exponential backoff, and circuit breakers.
2. **3.7.2:** Preserve durable state, enforce idempotency, and reconcile ambiguous outcomes across retries.
3. **3.7.3:** Design degraded-mode operation and human escalation triggers.

The lesson develops integration architecture judgment under Domain 3, with strong connections to authorization and risk/governance. It is **not** a claim about exact official exam questions.

**Roadmap scenario:** An ERP outage occurs during bank order/refund processing. Design the degraded path.  
**Roadmap decision:** Choose fail-open versus fail-closed by integration point, explaining governance implications.  
**Roadmap build:** Implement `initiate_refund` with UUID idempotency keys; five concurrent calls using one key produce one effect.

---

## 1. Business problem: the dangerous ambiguity of a timeout

A banking customer-service assistant uses Claude to investigate refunds. It retrieves an order, checks policy, drafts an action, and—after independent authorization—asks a payment/ERP service to initiate a refund. The ERP becomes unavailable just as the payment request is sent.

The customer asks: **“Was my refund submitted?”** The application has received a timeout. A timeout proves only that the caller did not obtain a complete response by the deadline. It does **not** prove whether the ERP received, rejected, committed, or partially processed the operation.

An unsafe implementation retries by creating a new refund request. If the first operation committed but its acknowledgement was lost, the second request can create a duplicate. A different unsafe implementation tells the customer “Refund complete” based solely on Claude's proposed action.

The real business requirements are: protect customer money; preserve authorization; prevent duplicate side effects; provide truthful job status; continue useful read-only service where safe; and recover without losing provenance.

### Three failure outcomes that look similar at the UI

| Backend state | Caller observes | Required handling |
|---|---|---|
| Nothing committed | Timeout | Retry only with safe semantics and remaining budget |
| Refund committed, response lost | Timeout | Reconcile using original operation ID/idempotency key; do not create a second action |
| ERP unavailable, execution uncertain | Timeout | Mark `UNKNOWN`, suspend further writes pending reconciliation and/or human review |

A strong architect explicitly models *uncertainty* rather than collapsing it into success or failure.

## 2. Reliability vocabulary from first principles

- **Availability**: whether a capability is usable at a point in time or over an agreed measurement window.
- **Reliability**: consistent fulfillment of the defined behavior; for a refund, an incorrect duplicate is a reliability failure even if the API returns HTTP 200.
- **Resilience**: ability to continue safely, degrade, and recover when dependencies fail.
- **Timeout**: upper bound on waiting for an operation; it is not a cancellation guarantee for the remote side.
- **Retry**: reattempt after failure or uncertain response; safe only when semantics and budget permit it.
- **Idempotency**: repeated execution of an operation has the same business effect as one execution for the same logical request.
- **Circuit breaker**: stop sending requests to a failing dependency for a period, then cautiously probe recovery.
- **Durability**: workflow state survives process restarts, crashes, and failover.
- **Reconciliation**: compare local intent/outcome with authoritative downstream records to resolve discrepancies.
- **Compensation**: a separate business reversal of a committed effect, *not* the same as transaction rollback.

Be precise about delivery claims. Many queues and workflows exhibit **at-least-once delivery**; duplicate delivery is normal. Idempotent consumers can produce one *logical business effect* for duplicate requests, but an end-to-end exactly-once guarantee requires a clearly specified boundary and strong transactional assumptions. AWS specifically distinguishes idempotency from broad, unqualified exactly-once claims (see sources).

## 3. Failure taxonomy and error-specific policies

| Failure | Possible meaning | Default response for read | Default response for financial write |
|---|---|---|---|
| Bad request / schema failure | Invalid parameters | Fix request; no blind retry | Reject and audit |
| Authentication or authorization denied | Access not granted | Stop; investigate identity/policy | Fail closed; never retry around access control |
| Rate limit | Temporary capacity issue or exhausted plan/spend cap | Inspect reason and backoff where appropriate | Do not bypass policy; preserve operation identity |
| Service unavailable / overload | Transient platform or downstream fault | Bounded backoff, breaker | Reconcile first if commit state uncertain |
| Network/read timeout | Response not received | Repeat eligible read | `UNKNOWN` until key-based reconciliation |
| Data conflict / version mismatch | Concurrent update | Refresh state and reassess | Require revalidation; no unconditional replay |
| Validation/grounding failure | Model answer untrustworthy | Abstain or escalate | Never execute action based on invalid inference |

**Version-sensitive note:** Anthropic documents separate API error categories including rate limits and overload. Check the active endpoint, account limits, SDK behavior, and any `retry-after` guidance. Retry only when the cause is recoverable. Treat model infrastructure errors separately from ERP-side business transaction uncertainty.

## 4. Timeouts, retry budgets and exponential backoff

### Timeouts are layered

A single request may include gateway → identity → retrieval → Claude → authorization gateway → ERP. Each segment needs a timeout, but the whole operation also needs an **absolute deadline**. Without a shared deadline, nested retries can exceed the user's expected response window.

For an illustrative interactive read with an 8-second total deadline:

| Segment | Budget |
|---|---:|
| Gateway and identity | 0.5s |
| Retrieval | 1.0s |
| Claude | 4.0s |
| Validation | 0.5s |
| Integration and operational headroom | 2.0s |

These are planning allocations, not measured P95s or Anthropic guarantees. The end-to-end P95 must be measured; component percentiles do not simply add.

### Bounded exponential backoff and jitter

An illustrative formula for delay before retry `n` is:

```text
base_delay(n) = min(max_delay, initial_delay * 2^(n-1))
actual_delay(n) = random_uniform(0, base_delay(n))
```

For `initial_delay=0.2s`, `max_delay=2s`, the backoff caps are 0.2, 0.4, 0.8, 1.6, 2.0 seconds. Random jitter reduces synchronized retry storms.

**Stop retrying when:** maximum attempts reached; absolute deadline expired; breaker open; request is unauthorized; failure is non-retryable; or a write's state is uncertain and the downstream service lacks an idempotent/reconciliation contract.

**Retry amplification:** Three layers each making three attempts can result in as many as 27 calls to a failing dependency for one user operation. Put retries at a deliberately chosen layer and budget them across the request. AWS Well-Architected recommends limiting retry attempts and avoiding compounding retries.

## 5. Circuit breakers, bulkheads, and admission control

A circuit breaker protects the system during persistent dependency failures:

```mermaid
stateDiagram-v2
    [*] --> Closed
    Closed --> Open: Failure threshold reached
    Open --> HalfOpen: Cooldown elapsed
    HalfOpen --> Closed: Health probe succeeds
    HalfOpen --> Open: Probe fails
```

- **Closed**: normal traffic flows, with failures monitored.
- **Open**: short-circuit requests and return a defined degraded response or queue eligible work.
- **Half-open**: permit a limited recovery probe before reopening normal traffic.

A breaker is not an authorization gate. It should not accidentally open a route to a less-protected backend. Use a **bulkhead** (separate worker pools/limits) so an ERP outage does not exhaust the resources needed for customer login, read-only help, or human escalation. Use bounded queues, explicit overload errors, deadlines, and admission control to avoid unbounded backlog.

### Compare two plausible recovery designs

| Design | Upside | Risk | When justified |
|---|---|---|---|
| **A. Synchronous call + blind retries** | Low initial complexity | Duplicates and deadline inflation | Only for safe idempotent reads; not financial writes |
| **B. Durable command + idempotent worker + reconciliation** | Crash tolerance; visible state; controlled recovery | Storage, queue, reconciliation complexity | Consequential financial writes and uncertain remote outcomes |

For refund initiation, choose **B**, assuming the bank can enforce idempotency at the true side-effect boundary and has an authoritative refund-status lookup. A local queue alone does not guarantee the remote payment was not duplicated.

## 6. Durable workflow and idempotency contract

The application should persist a command before dispatching it. An illustrative state machine:

```mermaid
stateDiagram-v2
    [*] --> Requested
    Requested --> Authorized: Verify user, scope, policy, approval
    Requested --> Rejected: Denied
    Authorized --> Pending: Persist command with key
    Pending --> Dispatched: Worker sends command
    Dispatched --> Completed: Confirmed ERP outcome
    Dispatched --> Unknown: Timeout or ambiguous acknowledgment
    Unknown --> Completed: Reconciliation confirms commit
    Unknown --> Pending: Reconciliation confirms no commit, retry eligible
    Unknown --> ManualReview: Cannot establish outcome
    Pending --> Failed: Terminal business rejection
    Completed --> [*]
    Failed --> [*]
    Rejected --> [*]
    ManualReview --> [*]
```

### Required idempotency contract

A robust refund command has:

```json
{
  "tenant_id": "tenant-A",
  "order_id": "order-123",
  "amount_minor": 12500,
  "currency": "USD",
  "idempotency_key": "d3dfe929-9c4d-428a-ab19-5a6b5e344f71",
  "approval_reference": "APPROVAL-77",
  "request_fingerprint": "sha256-of-canonical-business-payload"
}
```

The idempotency key identifies **one logical business operation**, not one network attempt. Generate it once and reuse it on every retry. Scope it by tenant/operation type; store a canonical payload fingerprint; reject the same key with different business parameters. Retain keys for a documented retention window at least as long as your retry/replay risk. Use a unique constraint or atomic compare-and-set on persistent storage. A successful replay should return the original logical result or its current authoritative state, rather than execute again.

**Critical issue: check-then-act race.** “We can check whether the refund already exists, then create it” is not safe under concurrency: two workers can both observe absence and both submit. The check and claim must be atomic. Also, a local database constraint does not by itself protect an external payment API if the process crashes after the remote commit but before saving success. The downstream API must support end-to-end key deduplication, or the bank needs authoritative reconciliation and carefully governed write suspension.

### The transactional outbox alternative

When command state and event publication span separate systems, write business state and an outbox record in one database transaction. A publisher delivers the outbox entry at least once. A consumer deduplicates by operation ID. This reduces lost dispatches, but it does not remove the need for idempotency at the payment side effect.

## 7. Worked incident: ERP outage during order processing

**Context:** Customer-service staff approved a $125 refund against Order 123. The assistant uses Claude to draft an action; an independent gateway validates amount, customer ownership and approval. The ERP is degraded.

**Normal path:** authenticated user → policy check → authorized command persisted → queue → payment/ERP worker → confirmed result → customer-visible status and audit.

**Incident sequence:**

1. A worker sends refund command with operation key `K`.
2. ERP fails to acknowledge before timeout. Worker marks command `UNKNOWN`, not `FAILED` or `COMPLETED`.
3. Breaker opens after a defined failure threshold, preventing a retry storm.
4. The system continues read-only policy answers and order status **only when the underlying sources are authorized and sufficiently fresh**.
5. The user sees **“Refund confirmation pending; do not resubmit”**, not a false success claim.
6. Reconciler queries ERP by `K` / provider reference when service recovers.
7. If ERP confirms refund, state becomes `COMPLETED`; if it confirms no side effect and permits safe retry, the same `K` may be retried; if ambiguous, escalate to a human operations queue.
8. SRE and finance operations verify no duplicates, recover backlog, and close the incident after reconciliation.

**Never claim:** a Claude message, queued job, network acknowledgement, or timeout equals a confirmed refund.

### Degraded-mode capability matrix

| Capability | ERP outage decision | Rationale |
|---|---|---|
| Explain general refund policy from approved snapshot | **Conditionally available** | Read-only; provenance/freshness must be explicit |
| Show verified historic order status | **Conditionally available** | Avoid presenting stale data as current |
| Initiate new financial refund | **Fail closed or durable pending command** | Cannot silently create unverified financial effects |
| Automatically repeat unknown refund | **Fail closed** | Duplicate risk until reconciliation |
| Escalate to human | **Remain available via independent path** | Essential operational fallback |
| Report refund complete | **Fail closed** | Requires authoritative proof |

A “fail-open” choice is acceptable only when the resulting exposure is explicitly bounded (e.g., serving clearly labeled static policy content) and is not a bypass of identity, authorization or financial controls.

## 8. Practical build: concurrent idempotency demonstration

Below is the self-contained standard-library Python 3.9+ code. It simulates atomic idempotency enforcement with a process-local `Lock` and dictionary. **This is educational, not a durable, distributed, financial-grade implementation**. In production use database uniqueness/transactions plus downstream idempotency or reconciliation.

```python
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from threading import Lock
from uuid import UUID, uuid4

@dataclass(frozen=True)
class RefundRequest:
    tenant: str
    order_id: str
    amount_minor: int
    currency: str
    idempotency_key: str

class IdempotencyConflict(Exception):
    pass

class RefundService:
    """IN-MEMORY DEMO ONLY: lock and dict replace atomic durable DB operations."""
    def __init__(self):
        self._lock = Lock()
        self._records = {}
        self.ledger = []

    def initiate_refund(self, req: RefundRequest):
        UUID(req.idempotency_key)
        if req.amount_minor <= 0:
            raise ValueError("amount must be positive")
        key = (req.tenant, req.idempotency_key)
        fingerprint = (req.order_id, req.amount_minor, req.currency)
        with self._lock:
            existing = self._records.get(key)
            if existing:
                old_fingerprint, result = existing
                if old_fingerprint != fingerprint:
                    raise IdempotencyConflict("same key with different payload")
                return result
            result = {"refund_id": f"RF-{len(self.ledger)+1:04d}",
                      "status": "submitted"}
            self.ledger.append((req.tenant, req.order_id, req.amount_minor))
            self._records[key] = (fingerprint, result)
            return result

if __name__ == "__main__":
    svc = RefundService()
    req = RefundRequest("tenant-A", "order-123", 12500, "USD", str(uuid4()))
    with ThreadPoolExecutor(max_workers=5) as pool:
        results = list(pool.map(svc.initiate_refund, [req] * 5))
    assert len(svc.ledger) == 1
    assert all(result == results[0] for result in results)
    try:
        svc.initiate_refund(RefundRequest(req.tenant, req.order_id,
                                          13000, "USD", req.idempotency_key))
    except IdempotencyConflict:
        pass
    else:
        raise AssertionError("Conflicting payload was not rejected")
    print("PASS: 5 concurrent calls → 1 effect; same result; conflict rejected")
```

**Verified locally:** The reference ran successfully with **five concurrent submissions, exactly one in-memory ledger side effect, identical responses for duplicates**, and rejection of a changed amount under the same key. This does **not** prove correctness across processes, crashes, databases, message queues, or external payment services.

### Suggested negative and chaos cases (design, not executed results)

| Test | Injected condition | Required invariant |
|---|---|---|
| C1 | Five concurrent calls, same key | One logical write |
| C2 | Same key, different amount | Conflict; no second write |
| C3 | Network timeout after remote commit | Reconcile; no new key |
| C4 | Worker crashes between remote commit and local acknowledgement | Replay recovers original outcome |
| C5 | Authorization revoked before worker starts | Policy-defined reauthorization check |
| C6 | ERP breaker open | No uncontrolled dispatches |
| C7 | Queue contains duplicated messages | Idempotent consumer behavior |
| C8 | Stale policy snapshot | Block consequential action, label informational responses |
| C9 | Human escalation system unavailable | Explicit alternative incident process |
| C10 | Incomplete reconciliation | No false `COMPLETED` state |

## 9. Monitoring, SLOs, and ownership

A production design must instrument the **business outcome**, not merely the model-call status:

| Metric | Why it matters |
|---|---|
| Confirmed duplicate-refund count | Business harm detection; target should be zero under defined scope |
| `UNKNOWN` commands older than threshold | Stuck reconciliations |
| ERP error rate, timeout and breaker-open duration | Dependency health |
| Retry rate and attempts per command | Retry storm detection |
| Queue age and pending-command backlog | Recovery capacity |
| Time to verified refund status | Customer outcome |
| Failed/unauthorized actions | Policy enforcement |
| Manual escalations and resolution time | Degraded-mode operability |

**Ownership:** Integration engineers implement resilient clients; platform/SRE owns incident detection and capacity; payment/finance operations owns authoritative reconciliation; security/governance approves exception policy; the product owner sets customer communication and service objectives. Assign concrete owner names and runbook contacts in the real project, not in this hypothetical lesson.

Sample release gates (illustrative, must be negotiated): zero duplicates in all executed chaos tests; no unauthorized writes during ERP outage; every pending command traceable to original key; recovery backlog drain within the approved SLO; unknown results never shown as confirmed success; failover practice reviewed by operations.

## 10. Architecture Decision Record — ADR-007

**Title:** Durable, idempotent refund execution under ERP disruption  
**Status:** Proposed (fictional)  
**Context:** Claude-assisted customer service can request approved refunds; ERP calls can time out after potential commit.  
**Decision:** Persist authorized refund commands with immutable operation IDs; execute via bounded workers with downstream idempotency; classify ambiguous outcomes as `UNKNOWN`; reconcile before retry; reserve human escalation for unresolved cases.  
**Alternatives:** (A) synchronous blind retries — rejected due to duplicate risk; (B) disable all service during outages — safe for writes but excessive impact on eligible read-only service; (C) durable command + reconciliation — proposed.  
**Consequences:** Added queue, transaction, monitoring, and operations complexity; improved outcome visibility and recovery.  
**Evidence needed:** Concurrency/chaos test results, ERP idempotency contract, reconciliation integration tests, security review, incident exercise and load measurements.  
**Revisit triggers:** ERP contract changes, refund workflow scope expands, reconciliation SLA misses, material changes in legal or risk requirements.

## 11. CCAR-P examination reasoning

Exam-style architecture scenarios often reward the **first boundary that actually guarantees the business invariant**:

| Scenario clue | Strong architectural reasoning |
|---|---|
| API times out after tool request | Do not infer commit failure; identify unknown outcome and reconcile |
| Retries create duplicate refunds | Enforce stable key and deduplication at side-effect boundary |
| Five callers pass an “already exists?” check | Race condition; require atomic claim/unique constraint |
| Long-running ERP outage causes cascading timeouts | Circuit breaker, bulkhead, deadlines, degraded read paths |
| Backend permission error triggers fallback to admin credential | Fail closed; never bypass authorization |
| Agent reports refund success from its own plan | Verify authoritative backend completion |
| Queue publishes events more than once | Assume at-least-once; idempotent consumer/outbox approach |
| Need better availability | Degrade noncritical services without relaxing critical controls |

**Decision rule:** **Classify failure → Enforce deadline → Retry only safe operations → Break cascading failures → Persist intent → Deduplicate at the side effect → Reconcile uncertainty → Escalate and audit.**

### Important uncertainties

The exact refund semantics, API error codes, retry windows, idempotency retention and financial approval requirements depend on the actual ERP/payment provider and jurisdiction. Do not present the simulation as proof of real financial safety. Any claim of exactly-once processing must specify its transactional boundary and assumptions.

## References and further reading

- **CCAR-P Certification Coach**, December 7, 2026 edition, `professional-roadmap.md`, Lesson 3.7 (source for objectives, scenario and lab).
- **Anthropic — Prompting best practices**, including preference for reversible actions: https://docs.anthropic.com/en/docs/build-with-claude/prompt-engineering/prompt-templates-and-variables
- **Anthropic — API errors:** https://docs.anthropic.com/en/api/errors
- **AWS Well-Architected — Make mutating operations idempotent:** https://docs.aws.amazon.com/wellarchitected/latest/framework/rel04-bp04.html
- **AWS Well-Architected — Control and limit retry calls:** https://docs.aws.amazon.com/wellarchitected/latest/framework/rel05-bp03.html
- **AWS Durable Execution SDK — Idempotency and retries:** https://docs.aws.amazon.com/durable-execution/patterns/best-practices/idempotency/

---

**End of Lesson 3.7.** This document contains only one lesson. Optional roadmap exercises and teach-back activities have not been assigned or marked complete.
