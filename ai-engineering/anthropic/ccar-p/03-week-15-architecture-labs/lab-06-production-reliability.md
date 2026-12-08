---
status: learning
tags: [ai-engineering, anthropic, ccar-p]
updated: 2026-12
---

# Lab 06 — Production Reliability

Phase 8, Week 15, Lab 06/10 — CCAR-P certification coach, v1.1 roadmap effective December 7, 2026.

## 1. Scope and objectives

Canonical roadmap: failure-mode analysis + recovery design; use the IntegrationClient circuit breaker and run chaos tests. Source: professional-roadmap.md in ccar-p-certification-coach-dec7-2026.zip. The original Lesson 3.1 IntegrationClient and its ten tests were recovered from the lesson Markdown; six additional deterministic fault-injection tests were executed. Lesson 3.7 supplies the conceptual idempotency and reconciliation design. This is a worked lab, not an official exam question or production certification.

## 2. Business scenario

The banking employee assistant from Labs 01–05 must retrieve authorized policy and refund information, generate grounded recommendations, and escalate uncertainty. Autonomous financial execution is prohibited. Fictional targets: 98% material correctness, five-second P95 response latency, $6,000 incremental monthly OPEX, 10,000 inquiries/month. Reliability includes correctness and confidentiality, not merely HTTP success. Availability measures access; resilience measures continued safe behavior under disruption; recoverability measures safe restoration; durability preserves committed state.

## 3. Failure-mode analysis

| Failure | Impact | Control | Safe recovery |
|---|---|---|---|
| Model timeout | delayed answer | deadline, bounded retry | approved fallback or abstain |
| Temporary rate limit | overload | backoff, jitter, admission control | honor retry guidance within deadline |
| Model outage | unavailable generation | breaker | approved equivalent or human support |
| Refund backend outage | missing refund status | bulkhead, breaker | policy-only assistance, no invented status |
| Vector outage | missing evidence | isolated retrieval | authorized lexical fallback if sufficient |
| IAM unavailable | unknown permissions | fail closed | restore authoritative identity |
| Schema drift | invalid result | contract validation | compatible adapter or rollback |
| Write timeout after commit | ambiguous outcome | durable idempotency | reconcile authoritative ledger |
| Worker crash | interrupted workflow | durable checkpoints | resume with reauthorization |
| Duplicate message | repeat processing | idempotent consumer | deduplicate |
| Unsupported generation | wrong advice | evidence validation | abstain or escalate |
| Review backlog | delayed decision | backpressure | increase approved capacity, never bypass review |

Critical failures include confidential disclosure and unauthorized payments. High severity includes uncertain financial effects and materially incorrect advice. Classification is illustrative and must be agreed with business and security owners.

## 4. Architecture

```mermaid
flowchart TD
 A[Authenticated employee] --> B[Admission control]
 B --> C[Workflow orchestrator]
 C --> D[Deadline and execution budget]
 D --> E[Independent authorization]
 E --> F[Integration gateway]
 F --> G[Policy client and breaker]
 F --> H[Refund client and breaker]
 F --> I[Model client and breaker]
 G --> J[Authorized policy store]
 H --> K[Refund backend]
 I --> L[Approved Claude endpoint]
 F --> M[Structured errors]
 M --> N[Safe fallback or human escalation]
 C --> O[Telemetry and evaluation]
 F --> O
```

Use dependency-specific health and resource pools. Bound queue size, concurrency and retries. Do not let an unavailable refund system consume all threads needed for policy search. The application determines business success, even if a dependency reports transport success.

## 5. Timeout and retry design

A per-attempt timeout limits a single call; a deadline limits the entire workflow, including queueing, retries, backoff, validation and output. Example planning allocation: ingress/auth 0.3 s, retrieval 1.0 s, model 2.5 s, validation 0.5 s, reserve 0.7 s. This totals five seconds and is illustrative, not a measured latency distribution. A five-second P95 objective is distinct from a hard per-request deadline. Parallel execution only when dependencies and authorization permit it.

Retry temporary timeouts and selected transient 429/5xx failures only when the operation is safe to replay and time remains. Respect Retry-After if it fits the remaining budget; otherwise defer or fail safely. Do not retry 403, malformed input, or a spending-cap rejection blindly. A 401 may justify an explicitly supported credential refresh, not arbitrary repeated requests. The original client's specific status mapping is an educational policy, not a universal API contract.

Exponential backoff spreads attempts over time; jitter reduces synchronization. With three layers each allowing two retries, one logical operation can produce up to 3^3 = 27 downstream attempts. Assign retry ownership and coordinate SDK retries. Example: 100 requests with two retries produce up to 300 calls, ignoring other layers. Monitor retry amplification.

## 6. Circuit breaker

Closed: requests permitted; failures counted. Open: fail fast without dispatch. Half-open: after cooldown, limited probes test recovery. Success closes; failure reopens. Separate dependency health from caller errors: a 403 does not normally indicate a failing dependency. Scope breakers to appropriate service/endpoint failure domains. Do not use one global breaker for unrelated services.

```mermaid
stateDiagram-v2
 [*] --> Closed
 Closed --> Open: failure threshold
 Open --> HalfOpen: cooldown elapsed
 HalfOpen --> Closed: successful probe
 HalfOpen --> Open: failed probe
```

The original teaching client counts terminal transient failures per logical execute call, not individual attempts. Its default clock is constant, default sleep is a no-op, timeout is metadata, and half-open probes are not concurrency-limited. Its retry delay does not enforce a total deadline; Retry-After can exceed its nominal backoff cap. A non-transient half-open failure also has no explicit state resolution. Preserve these limitations in interpreting the demo. Production needs monotonic clock, real transport deadlines, coordinated probe admission, thread safety, bounded delay, explicit probe outcome semantics, and validated telemetry.

## 7. Executed local fault injection

Run `python CCAR-P-Lab-06-demo.py`. The script retains the original ten tests and adds six. All 16 passed in a local unittest run (0.001 seconds reported). Tests use injected exceptions and a virtual clock, not actual network or provider calls.

| Added test | Observed result |
|---|---|
| Sustained outage across 20 logical calls | 4 backend attempts; 18 logical calls suppressed by open breaker |
| Independent dependency | policy client succeeds while refund breaker open |
| Failed recovery probe | reopens, blocks before cooldown, later successful probe closes |
| Retry budget | three attempts, recorded 0.5 and 1.0 second delay requests |
| Ambiguous write | one simulated ledger effect, timeout, no replay |
| Forbidden request | one attempt, breaker failure count unchanged |

Original tests cover success, timeout retry, 429 Retry-After, 500 retry, 403 no retry, spend cap, non-idempotent timeout, open/half-open recovery, failed probe, and validation failure not affecting breaker. The recorded delays are not actual slept time. The outage scenario would produce 40 attempts if all 20 calls exhausted two attempts without breaker; the tested breaker produces 4 (90% fewer under these assumptions). This is not a load test.

## 8. Recovery design and business state

A timeout means a response was not obtained; it does not establish whether an external operation occurred. The assistant has no financial write permission. The separately authorized payment workflow must maintain durable operation IDs, idempotency keys scoped to tenant/action, request fingerprints, and authoritative outcome records. A duplicate key with a changed payload must conflict. If a payment commits but the response disappears, classify outcome unknown, query authoritative status, reconcile, and only replay with the same key if the backend contract guarantees safe deduplication and authority remains valid. Do not create a new key or announce success based on a model assertion. Durable local records alone cannot guarantee exactly-once effects across a remote service boundary.

```mermaid
flowchart TD
 A[Authorized operation] --> B[Persist intent and stable key]
 B --> C[Dispatch]
 C --> D{Outcome known?}
 D -->|Confirmed| E[Record authoritative result]
 D -->|Unknown| F[Reconcile using original identity]
 F --> G{Authoritative result available?}
 G -->|Yes| E
 G -->|No| H[Hold and escalate]
```

For resumable workflows, checkpoint completed work and relevant versioned state, not model guesses. Reauthorize protected access and consequential actions before resumption. A checkpoint does not grant permission. Outbox/inbox patterns can coordinate durable messaging, but still require idempotent downstream handling.

## 9. Safe degradation and architecture alternatives

Synchronous direct calls are appropriate for short, predictable reads. Shared governed integration clients with per-dependency bulkheads improve failure isolation at moderate engineering cost. Durable asynchronous execution is appropriate for long-running workflows, but introduces queue latency, duplicate delivery, persistence, reconciliation and operational overhead. For the banking assistant choose bounded synchronous reads and independent human escalation; use durable async only where business workflow requires it. Policy-only mode during refund outage must clearly state refund status unavailable. An authorized lexical fallback must retain tenant/ACL, freshness and evidence quality. Never fall back to a prohibited model or unfiltered index. Fail closed when authorization cannot be established.

## 10. Observability and operations

Measure end-to-end P95, success by capability, timeout/rate-limit rate, retries per logical operation, breaker transitions, rejected dispatches, queue depth, unknown outcomes, reconciliation age and quality. Record correlation ID, dependency, release version, attempt, error code and decision without raw credentials or confidential content. Alert on sustained service impact and rapid SLO burn. Critical safety incidents override ordinary error budgets. SRE owns containment; integration engineering owns contract fixes; security/IAM owns authorization controls; business operations owns financial reconciliation and review queues. Roles are proposals, not actual assignments.

## 11. ADR-006 — Bounded reliability and safe recovery

Status: proposed. Context: cascading dependency failure risks latency and incorrect advice. Decision: dependency-specific breaker and bulkhead, single coordinated retry policy, hard deadlines, typed errors, approved degradation, durable reconciliation for authorized consequential workflows. Alternatives: unrestricted retries, fail immediately on all faults, global breaker, per-dependency reliability. Rationale: recover transient failures without amplifying persistent ones. Consequences: operational tuning, additional metrics, testing and state management. Residual risks: stale health, false breaker trips, retry storms across replicas, ambiguous remote outcomes. Reconsider when load and failure evidence changes.

## 12. Release gates

Local logic tests: 16/16 passed. Production gates not executed: real transport deadline enforcement, concurrency-safe half-open probes, replica coordination, real load and chaos tests, network partition and restart recovery, durable idempotency, authorization and data-egress verification, model answer correctness, five-second P95 and cost targets. NO-GO for production on current evidence. Test failure injection only in authorized controlled environments with abort criteria and bounded blast radius.

## 13. Reflection and exam insights

Retries are not always desirable; persistent failures call for isolation. A timeout is not proof of rollback. A circuit breaker does not replace bulkheads or timeouts. A healthy HTTP response does not establish semantic correctness. A 403 is not a reason to widen permissions. Idempotency is not authorization. A fallback must preserve the original security boundaries. Test recovery as well as failure. Local deterministic simulations do not prove live production resilience.

Decision rule: classify failure → enforce deadline → retry only safe transient operations → isolate sustained failure → degrade safely → reconcile uncertain effects → verify recovery → improve controls.

Optional verbal defense: explain why a per-dependency breaker protects unrelated capabilities, why a timeout after a financial commit requires reconciliation, and why local tests do not establish production readiness. No learner assessment required.
