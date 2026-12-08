---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# CCAR-P — Lesson 3.1: Enterprise Integration Architecture

**Curriculum:** Phase 3 — Integration; Week 5  
**Exam domain:** D3 — Integration (21% in the skill's December 7, 2026 blueprint)  
**Mode:** Deep Dive | **No knowledge checks**  
**Source basis:** `ccar-p-certification-coach-dec7-2026.zip`, `professional-roadmap.md`, Lesson 3.1. Anthropic API-specific behavior is checked against official documentation (links at end). Examples, acceptance thresholds, and case-study organizations are fictional.

## 1. Learning objectives and scope

- **3.1.1 — Map systems, APIs, and data boundaries.** Produce a practical integration inventory identifying owners, systems of record, security classification, permissions, and data flows.
- **3.1.2 — Synchronous versus asynchronous integration.** Decide which steps belong on a request/response path and which should be queued and resumed through durable state.
- **3.1.3 — Integration contracts.** Specify request/response schemas, errors, timeouts, service-level obligations, ownership, and recovery semantics.

**Roadmap scenario:** Integrate Claude with CRM, ERP, and ticketing systems, then choose between an asynchronous queue and a synchronous call for a time-sensitive customer workflow. **Roadmap depth exercise:** Design an `IntegrationClient` with timeout, exponential backoff + jitter, circuit breaker, and structured errors; test timeout, 429, 500 and 403 cases. A complete runnable teaching implementation appears in §10.

The architectural goal is not to make Claude 'connect to everything.' It is to create a governable interface between an untrusted probabilistic reasoning component and enterprise systems that own authoritative customer, financial, and operational state.

## 2. Business problem before technology

A fictional bank wants to reduce customer-service handling time. A staff member asks: **“Why has customer C-1842's refund not been completed, and can we update the support ticket?”**

The answer requires multiple data domains: the **CRM** owns customer identity and case relationship, the **ERP/payment ledger** owns transaction and refund status, the **ticketing platform** owns support workflow, and **Claude** interprets the evidence and drafts a useful explanation. A successful response must not confuse a draft with a committed update. It must not permit an agent to choose arbitrary customer IDs or issue a refund outside approved business rules.

A reasonable **example** of business acceptance criteria might be: 95% of eligible cases receive an evidence-backed explanation; p95 under 6 seconds for read-only inquiries; 100% of write operations have verifiable identity, authorization, correlation and audit; failed writes never appear as successful; and long-running updates can be tracked to completion. These are proposed targets, not measured outcomes or certified exam thresholds.

Questions to answer **before** choosing a protocol: Who is the system of record? What is the business effect? Is the operation read-only, reversible, or financial? What response time does the user actually need? Can it complete independently of the browser connection? What happens if a downstream dependency is unavailable? Who is allowed to retry or reconcile?

## 3. Integration inventory: six dimensions

A real integration inventory should capture at least: endpoint and purpose; identity and authorization; data classification; operation semantics; performance and availability expectations; failure and operational ownership.

| System | System-of-record responsibility | Sample read | Sample write | Classification and authorization | Failure owner |
|---|---|---|---|---|---|
| CRM | Customer relationship, linked cases | `GET /customers/{id}` | Update customer contact metadata | PII; user-specific field-level access | CRM service team |
| ERP / payments | Refund ledger and settlement status | `GET /refunds/{id}` | `POST /refunds` (controlled) | High-risk financial data; approved payment role | Payments operations |
| Ticketing | Support case lifecycle | `GET /tickets/{id}` | `PATCH /tickets/{id}` | Customer case data; agent/case permissions | Support platform team |
| Claude API | Generates interpretations and requested tool calls | Messages request/response | No direct authority to mutate bank records | Authorized, minimized prompt context | AI application/platform team |
| Orchestrator | Task state, evidence, policy gate | Read case state | Create durable work item | Scoped service identity plus end-user context | Application owner |
| Queue + worker | Durable deferred execution | Receive job | Execute approved operation | Signed task, least-privilege worker, deduplication | Integration platform team |

**Critical:** “Read-only for Claude” does not mean the application cannot eventually perform a write. It means no model-generated text or tool argument bypasses an application-enforced authorization and business-approval gate. The bank, not Claude, chooses whether to invoke the ticket-writing API.

### Example integration map

```mermaid
flowchart TD
    U[Bank employee / portal] --> G[Gateway: authenticate + request ID]
    G --> O[Application orchestrator]
    O --> P[Policy & resource authorization]
    P --> CRM[CRM read adapter]
    P --> ERP[ERP read adapter]
    P --> TKT[Ticket read adapter]
    CRM --> E[Normalized evidence store]
    ERP --> E
    TKT --> E
    E --> C[Claude: interpret + draft]
    C --> V[Schema + provenance + business validation]
    V --> Q{Write requested and approved?}
    Q -->|No| R[Return evidence-backed response]
    Q -->|Yes| J[Durable queue / outbox]
    J --> W[Authorized write worker]
    W --> TKT
    W --> A[Audit + reconciliation]
    A --> S[Job status / notification]
```

**Trust boundaries:** (1) external user to bank gateway; (2) application to CRM/ERP/ticketing; (3) retrieved business data to Claude (treat data as untrusted input); (4) model-generated proposal to controlled action; (5) queue to privileged worker. Every boundary needs explicit identity, authorization, data minimization, logging, and error behavior.

## 4. Synchronous versus asynchronous integration

### Synchronous request/response

Caller waits for a result in the same user interaction. A bounded `GET` for current ticket status may be a good synchronous candidate if it has a known latency budget and a safe fallback. Sync design is convenient when the user needs immediate information and the downstream dependency is reasonably fast.

**Example path:** portal → gateway → orchestrator → CRM/ERP reads (possibly parallel) → Claude → validation → user response. Its latency is the sum of sequential stages and the longest branch in parallel portions, plus networking and contention. Do not treat a model's individual latency as equivalent to the full workflow's latency.

**Main risks:** long tail latency, thread/connection exhaustion, cascading timeouts, and ambiguous outcomes when the caller disconnects. Set a *total deadline* and allocate budgets to subcalls (for example, gateway 0.2 s, reads 1.5 s, Claude 3 s, validation 0.5 s, headroom 0.8 s; purely illustrative). Do not start a subcall that cannot fit the remaining budget.

### Asynchronous queue/worker

Caller submits an operation and receives an acknowledgment or job ID; a worker completes the operation later. This is suitable for durable writes, approvals, long-running investigation, burst absorption, and systems that are temporarily unavailable.

**Example path:** portal → validated command → transactionally persisted job/outbox → response `202 Accepted` + job ID → worker consumes → authorization freshness check → ticket update → outcome and audit → status query/notification.

**Main risks:** eventual consistency, duplicate delivery, out-of-order events, stale approvals, and delayed failure visibility. Build idempotency and deduplication, version checks, dead-letter processing, retry limits, and a status model. A queue alone does not make a side effect exactly once.

| Constraint | Synchronous usually fits | Asynchronous usually fits |
|---|---|---|
| Result needed now | Yes, bounded read | No, stateful submission |
| Operation irreversible or financial | Only with explicit checks and short guaranteed path | Often safer when durable approval and reconciliation required |
| Work longer than frontend timeout | Poor fit | Good fit |
| Downstream availability fluctuates | Fast fallback needed | Buffer plus controlled retries |
| Immediate consistency | Easier to show if completed | Requires job status and read-after-write semantics |
| Bursty volume | Can overload dependencies | Queue absorbs bursts, but capacity must be planned |
| Audit and replay | Possible but more coupled | Durable command/event records help, with deduplication |

### Decision for the time-sensitive support workflow

The employee needs **an explanation immediately**, but the ticket update need not block that explanation. Choose a **hybrid** design: synchronous authorized reads plus Claude synthesis; asynchronous ticket update after explicit authorization. Show “update pending” until the ticketing backend confirms completion. Do not say “ticket updated” just because a job was accepted. If an external SLA demands immediate confirmation, either provide a validated synchronous write with an appropriate timeout and idempotency key, or renegotiate the SLA—do not fabricate success.

## 5. Integration contracts: more than JSON shape

A useful contract documents *meaning and guarantees*, not just field names.

### Example: read refund status

```json
{
  "operation": "get_refund_status",
  "customer_id": "C-1842",
  "refund_id": "R-991",
  "request_id": "req-e9b7",
  "case_id": "CASE-414"
}
```

**Contract obligations:** validate customer/refund relationship using server-side identity, not a model-supplied claim; return status, server timestamp, source system, permitted evidence fields, and trace identifiers; mask restricted fields; define not-found versus forbidden without leaking record existence. `customer_id` is a lookup parameter, **not proof of authority**.

### Example: deferred ticket update (illustrative application API)

```http
POST /case-updates
Idempotency-Key: CASE-414-approved-note-v3
Content-Type: application/json
```

```json
{
  "case_id": "CASE-414",
  "expected_ticket_version": 7,
  "approval_reference": "APR-452",
  "proposed_note": "Refund pending settlement review; customer callback required.",
  "source_references": ["CRM:case/414:v7", "ERP:refund/R-991:v4"]
}
```

Possible **application-defined** response:

```json
{"job_id":"job-514","status":"accepted","status_url":"/jobs/job-514"}
```

**Semantics:** `202` means accepted for processing, not completed. The worker rechecks approval scope, expiration, authorization, and expected version before writing. If the ticket has changed from version 7, return a conflict outcome and route to reconciliation rather than overwriting data. The job state machine might be `accepted → running → completed | failed | needs_review`, with bounded retry transitions. State labels are design examples, not Claude API statuses.

### Contract checklist

- Schema/field types and version; required fields; size limits.
- Authn/authz mapping: end-user, service identity, resource-level rights, policy version.
- Request ID, causality/correlation ID, idempotency key; propagate across all calls.
- Timeouts, deadline budget, retry/backoff policy; permitted retry verbs.
- Error taxonomy and whether outcome is known, unknown, or definitely failed.
- Consistency model, pagination/rate limits, ownership, deployment region, retention, audit.
- Service-level objectives (p95/p99, availability, error-budget), monitoring signals and escalation.

## 6. HTTP and Claude API failure classification

The **current official Claude API error guidance** lists the codes below. The decision matrix is a *recommended application policy*, not a blanket guarantee that all retries are safe. If using the Anthropic SDK, account for its own retries to avoid multiplying attempts. The docs say SDKs retry transient issues twice by default, honoring `retry-after` when present: configure `max_retries` as appropriate when wrapping calls. See links at end.

| Condition | Typical interpretation | Correct decision |
|---|---|---|
| Client `TimeoutError` | Network/transport timeout; processing outcome may be unknown | Retry only if operation is safe/idempotent; reconcile writes |
| HTTP **400** | Invalid request or configured spend limit | Do not blindly retry; inspect type/message and correct config |
| HTTP **401** | Authentication failure | Stop, refresh/repair credential through approved process |
| HTTP **402** | Billing issue | Stop, escalate to billing/operations |
| HTTP **403** | Permission error | **Do not retry**; investigate authorization |
| HTTP **404** | Not found | Validate identifiers/access; no blind retry |
| HTTP **409** | Conflicting resource state | Re-read, reconcile; only retry after state conflict resolved |
| HTTP **413** | Request too large | Shrink/split request within supported semantics |
| HTTP **429**, rate-limit | Throttling or ramp limit | Use `retry-after` if present, jitter, bounded retries, admission control |
| HTTP **429**, spend cap | Usage/spend exhausted; may lack `retry-after` | **Do not retry** until capacity or spending authority restored |
| HTTP **500/502/503** | Transient upstream/server failure (exact meanings vary) | Bounded retry for safe operation; otherwise reconcile |
| HTTP **504** | Timeout during processing | Consider streaming for lengthy generation; assess outcome ambiguity |
| HTTP **529** | Claude API overload | Backoff, circuit breaker, optional approved fallback |

**Nuance:** Anthropic documents that workspace-configured spend limits can also yield `400`; a tier spend-cap `429` can lack `retry-after` and persist. Therefore `429 → always retry` is incorrect. Requests may also fail mid-stream *after HTTP 200*; handle stream error events and incomplete outputs without reporting successful completion.

## 7. Timeouts, retries, jitter and circuit breakers

### Retries

Retries handle *intermittent* faults. For retry attempt index `i` beginning at zero, an illustrative delay is:

`delay = min(max_backoff, base_delay × 2^i) × random_jitter`, additionally respecting `retry-after` where relevant.

A randomized delay helps clients avoid simultaneous retry storms. Bound **attempt count** and **total deadline**, not just the wait between attempts. Retry only safe reads, or writes protected by idempotency tokens and reconciliation. An HTTP timeout after `POST /refunds` does **not** prove a refund failed; sending another unprotected POST can duplicate money movement.

### Circuit breakers

A circuit breaker prevents repeated requests to a dependency that is likely unhealthy:

```mermaid
stateDiagram-v2
  [*] --> CLOSED
  CLOSED --> OPEN: failure threshold exceeded
  OPEN --> HALF_OPEN: cooldown elapsed
  HALF_OPEN --> CLOSED: probe succeeds
  HALF_OPEN --> OPEN: probe fails
```

- **Closed:** calls allowed; relevant transient failures counted.
- **Open:** calls fail fast; return controlled degraded response or queue task.
- **Half-open:** allow limited probe traffic; close after a successful recovery policy, reopen on failure.

A production circuit breaker normally uses rolling time windows, concurrent probe limits, a monotonic clock, per-dependency health metrics, and observability. The minimal code below demonstrates semantics, not a complete production breaker.

**Why a breaker if we already have retries?** Retries attempt to recover a single call. Breakers prevent all callers from repeatedly hammering a dependency during sustained failure. If an ERP API is down and 1,000 customer sessions each retry three times, retries create more load precisely when the ERP is least capable of handling it. The breaker limits the blast radius; the queue and user-facing status provide graceful degradation.

## 8. Reliability patterns beyond retries

**Bulkhead:** separate concurrency pools for CRM, ERP, and ticketing so a stalled ERP does not exhaust all threads. **Rate limiting/admission control:** respect API RPM and token-per-minute capacity before sending calls. Anthropic documents request and token-rate limits and a token-bucket approach; burstiness can trigger 429 even below average quotas. **Outbox:** atomically record a command alongside the application's durable state, then publish it reliably. **Dead-letter queue:** quarantine repeatedly failing jobs for investigation. **Reconciliation:** independently verify whether a ticket/refund write happened after an ambiguous result. **Compensation:** business-specific corrective action; never assume financial changes can be trivially rolled back. **Graceful degradation:** permit read-only answers if ticket writes are unavailable, and visibly identify incompleteness.

Avoid exponential retry multiplication across gateway, orchestrator, SDK, and worker. Choose one accountable retry layer per operation, or explicitly cap the total retry budget across all layers.

## 9. A complete request lifecycle

For a sample support inquiry:

1. Gateway authenticates employee, creates trace ID and request deadline.
2. Application enforces that the employee may view case `CASE-414`; derives allowed resource IDs server-side.
3. CRM/ERP/ticket reads happen in parallel where dependencies permit. Each adapter normalizes results and carries source/version metadata.
4. If a required source is unavailable, application either returns an incomplete answer with explicit limitation or escalates; it never invents a refund state.
5. Claude receives minimized, authorized, source-tagged evidence and drafts a response and optionally a *proposed* ticket note.
6. Application validates schema and factual claims; the policy engine decides whether a write proposal is permitted and approved.
7. If permitted, queue an idempotent update with an approval reference and expected ticket version. Respond with pending status.
8. Worker authorizes again, handles transient faults with bounded retries, commits once, and updates job state. Reconcile ambiguity.
9. Observability correlates user request → tool invocations → Claude request → queue job → backend updates. Audit logging minimizes sensitive data.
10. If the worker cannot complete safely, it produces `failed` or `needs_review` with clear operations ownership.

### Illustrative acceptance criteria

| Concern | Test | Acceptance logic |
|---|---|---|
| Cross-customer isolation | Employee A queries customer B | Zero unauthorized records exposed |
| Synchronous performance | Representative load | Proposed p95 under 6 s (requires real measurement) |
| Queue durability | Kill worker after job acceptance | Job survives and resumes/reconciles |
| Duplicate submissions | Send same idempotency key twice | At most one externally committed business effect |
| 403 from CRM | Inject forbidden response | No retry, no data disclosure, correct escalation |
| 429 rate limit | Inject `retry-after` | Bounded deferred retry, respects budget |
| 429 spend cap | Inject spend-cap reason | No retry loop |
| 500/timeout | Inject transient failure | Retry only safe calls, or reconcile writes |
| Circuit breaker | Sustained dependency outage | Calls fail fast; controlled recovery probe |
| End-to-end trace | Sample case across systems | Correlation ID and result statuses present |

These are **test specifications**, not claims that a production bank or Claude service has passed them.

## 10. Runnable Python reference implementation

The following standard-library example models a **synchronous adapter** with structured results, bounded backoff, configurable timeout metadata, a breaker, and injected transport failures. It deliberately does **not** make live HTTP calls. A production transport must enforce the configured timeout and total deadline. Use the provider SDK's typed exceptions and avoid duplicate retry layers when integrating the real Claude API.

```python
from dataclasses import dataclass
from enum import Enum
from typing import Callable, Optional
import random

class CircuitState(str, Enum):
    CLOSED = 'closed'
    OPEN = 'open'
    HALF_OPEN = 'half_open'

@dataclass(frozen=True)
class Result:
    ok: bool
    value: Optional[dict] = None
    code: str = 'OK'
    retryable: bool = False
    attempts: int = 0

class ServiceHTTPError(Exception):
    def __init__(self, status: int, reason: str = '', retry_after: Optional[float] = None):
        super().__init__(str(status))
        self.status, self.reason, self.retry_after = status, reason, retry_after

class CircuitBreaker:
    def __init__(self, threshold=2, cooldown=10.0, clock=lambda: 0.0):
        self.threshold, self.cooldown, self.clock = threshold, cooldown, clock
        self.state = CircuitState.CLOSED
        self.failures = 0
        self.opened_at = -1.0

    def allow(self):
        if self.state == CircuitState.OPEN:
            if self.clock() - self.opened_at < self.cooldown:
                return False
            self.state = CircuitState.HALF_OPEN
        return True

    def success(self):
        self.state, self.failures = CircuitState.CLOSED, 0

    def failure(self):
        self.failures += 1
        if self.state == CircuitState.HALF_OPEN or self.failures >= self.threshold:
            self.state, self.opened_at = CircuitState.OPEN, self.clock()

class IntegrationClient:
    def __init__(self, request: Callable[[], dict], *, timeout: float=2.0,
                 max_retries: int=1, breaker: Optional[CircuitBreaker]=None,
                 sleep: Callable[[float], None]=lambda _: None,
                 rng: Callable[[], float]=lambda: 0.5):
        self.request = request
        self.timeout, self.max_retries = timeout, max_retries
        self.breaker = breaker or CircuitBreaker()
        self.sleep, self.rng = sleep, rng

    def execute(self, *, idempotent: bool=True) -> Result:
        if not self.breaker.allow():
            return Result(False, code='CIRCUIT_OPEN')
        for idx in range(self.max_retries + 1):
            try:
                # Production transport MUST enforce self.timeout; injected request mock is synchronous.
                value = self.request()
                self.breaker.success()
                return Result(True, value=value, attempts=idx + 1)
            except TimeoutError:
                code, transient, retry_after = 'TIMEOUT', True, None
            except ServiceHTTPError as exc:
                code, retry_after = f'HTTP_{exc.status}', exc.retry_after
                transient = exc.status in (429, 500, 502, 503, 504, 529)
                if exc.status == 429 and exc.reason == 'spend_cap':
                    transient = False
                    code = 'SPEND_CAP'
            can_retry = transient and idempotent and idx < self.max_retries
            if not can_retry:
                # Only transient service/connection faults contribute to circuit health.
                if transient:
                    self.breaker.failure()
                return Result(False, code=code, retryable=transient and idempotent,
                              attempts=idx + 1)
            delay = min(10.0, 0.5 * (2 ** idx)) * (0.5 + self.rng())
            if retry_after is not None:
                delay = max(delay, retry_after)
            self.sleep(delay)
        raise AssertionError('unreachable')
```

**Unit tests:** the following were run locally against the teaching implementation; ten tests passed. The simulation checks the logic, not live network behavior, production security, or SLA achievement.

```python
import unittest
from integration_demo import *

def sequence(*items):
    it=iter(items)
    def req():
        item=next(it)
        if isinstance(item, Exception): raise item
        return item
    return req
class Tests(unittest.TestCase):
    def test_success(self):
        self.assertTrue(IntegrationClient(sequence({'ok':1})).execute().ok)
    def test_timeout_retry(self):
        r=IntegrationClient(sequence(TimeoutError(), {'ok':1})).execute()
        self.assertTrue(r.ok); self.assertEqual(r.attempts,2)
    def test_429_retry(self):
        sleeps=[]
        r=IntegrationClient(sequence(ServiceHTTPError(429,retry_after=3), {'ok':1}),sleep=sleeps.append).execute()
        self.assertTrue(r.ok); self.assertGreaterEqual(sleeps[0],3)
    def test_500_retry(self):
        self.assertTrue(IntegrationClient(sequence(ServiceHTTPError(500), {'ok':1})).execute().ok)
    def test_403_no_retry(self):
        self.assertEqual(IntegrationClient(sequence(ServiceHTTPError(403)),max_retries=2).execute().attempts,1)
    def test_spend_cap_no_retry(self):
        self.assertEqual(IntegrationClient(sequence(ServiceHTTPError(429,'spend_cap'))).execute().code,'SPEND_CAP')
    def test_nonidempotent_no_retry(self):
        self.assertEqual(IntegrationClient(sequence(TimeoutError())).execute(idempotent=False).attempts,1)
    def test_circuit_open_and_half_open(self):
        now=[0]
        b=CircuitBreaker(threshold=2,cooldown=10,clock=lambda:now[0])
        r=IntegrationClient(sequence(ServiceHTTPError(500), ServiceHTTPError(500), {'ok':1}),max_retries=0,breaker=b)
        self.assertEqual(r.execute().code,'HTTP_500');self.assertEqual(r.execute().code,'HTTP_500')
        self.assertEqual(r.execute().code,'CIRCUIT_OPEN')
        now[0]=11
        self.assertTrue(r.execute().ok)
        self.assertEqual(b.state,CircuitState.CLOSED)
    def test_half_open_failure_reopens(self):
        now=[0]
        b=CircuitBreaker(threshold=1,cooldown=10,clock=lambda:now[0]); b.failure()
        now[0]=11; self.assertTrue(b.allow());b.failure()
        self.assertEqual(b.state,CircuitState.OPEN)
    def test_validation_failure_not_breaker(self):
        b=CircuitBreaker(threshold=1)
        r=IntegrationClient(sequence(ServiceHTTPError(403)), breaker=b).execute()
        self.assertEqual(b.state,CircuitState.CLOSED)
if __name__=='__main__':unittest.main()
```

**Important production improvements:** replace the injected `request()` with an HTTP/SDK transport that actually enforces deadlines; use `time.monotonic()` rather than the illustrative constant-time clock; make breaker counters thread-/process-safe (or centrally coordinated if required); bound half-open probes; implement structured telemetry; sanitize logs; distinguish SDK exception types including streaming failures and spend-limit details; and implement persistent idempotency and audit state. This reference intentionally limits scope so the failure branches can be understood and tested.

## 11. Compare two plausible enterprise designs

### Design A: Synchronous point-to-point orchestration

**Approach:** application calls CRM then ERP then ticketing, invokes Claude and optionally writes immediately.

**Strengths:** fewer components, simple direct debugging for small, read-only workloads; immediate confirmation when each operation succeeds.

**Risks:** dependency failures accumulate latency; a failed or timed-out write may be ambiguous; each agent-adjacent integration may grow its own brittle retry/credential logic; backpressure can spread across systems.

**Use when:** bounded read operations with modest scale and well-defined latency/SLO, plus no durable multi-stage workflow requirement.

### Design B: Shared integration adapters + hybrid sync/async orchestrator

**Approach:** authenticated reads use governed adapters synchronously; approved state changes become durable work items, with worker policy checks, idempotency, audit and reconciliation.

**Strengths:** clearer trust boundaries; isolation of system-specific APIs; bounded response times; durable outcomes for slow writes; controlled rate/circuit policy.

**Risks:** queue and state-management overhead; eventual consistency; operational requirements for outbox, dedup, incident response, and observability; possible central-platform bottlenecks.

**Use when:** customer workflows mix quick evidence gathering with risky or slow updates. **Recommended for the fictional case**, conditioned on evaluation and governance reviews; this is not a blanket requirement to queue every integration.

## 12. CCAR-P exam reasoning: the signals that matter

- **“Must answer immediately”** suggests synchronous *read/result* paths—unless the underlying task cannot meet the deadline, in which case an accepted job/status response may be more honest.
- **“Long-running” / “must survive client disconnect”** suggests asynchronous durable execution.
- **“429s despite average traffic below quota”** suggests burst/admission control, not merely increasing average limits.
- **“403 after tool call”** suggests permission problems, not retryable load.
- **“Duplicate refund after timeout”** suggests missing idempotency and reconciliation.
- **“Service outage gets worse with retries”** suggests retry amplification, absent circuit breakers and bulkheads.
- **“Model says success but ticket not updated”** suggests conflating proposal/acceptance with committed backend state.
- **“Shared service credentials leak across customers”** suggests broken resource-level authorization/identity propagation.
- **“Need exactly once”** demands a precise scope: at-least-once delivery with idempotent consumer and business reconciliation is more realistic than assuming the transport guarantees exactly-once external side effects.

### Decision rule

**Inventory → Classify the operation → Select sync/async boundary → Specify contracts → Enforce identity and idempotency → Bound retries and concurrency → Record authoritative outcome → Monitor and reconcile.**

The strongest design does not maximize the number of integrations Claude can call. It minimizes the set of capabilities each task needs and provides a verifiable safe path from request to outcome.

## 13. Boundaries, uncertainties, and official sources

This lesson follows the skill's named Lesson 3.1 objectives and case study. The CRM/ERP/ticketing APIs, banking identifiers, numerical acceptance criteria, diagram and code are invented for learning and **not** Anthropic API contracts. Official API status and retry descriptions can change; deployment-specific provider versions and SDK behavior should always be verified.

- Claude Platform Docs, **API errors**: https://platform.claude.com/docs/en/api/errors
- Claude Platform Docs, **Rate limits**: https://platform.claude.com/docs/en/api/rate-limits
- Claude Platform Docs, **Python SDK / retries**: https://github.com/anthropics/anthropic-sdk-python
- Original certification coach source: `ccar-p-certification-coach-dec7-2026.zip` → `professional-roadmap.md` → Lesson 3.1.

**Lesson 3.1 teaching complete.** No exam question or knowledge check is included. Next in the roadmap: **Lesson 3.2 — Tool and Agent Capability Design**.
