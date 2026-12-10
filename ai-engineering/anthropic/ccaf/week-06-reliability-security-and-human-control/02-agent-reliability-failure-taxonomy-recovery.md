---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 6 · MODULE 2

# Agent Reliability, Failure Taxonomy & Recovery Engineering

Deep Dive · Retries · Timeouts · Idempotency · Durable Operations · Reconciliation · Python

In Module 1, we established how to secure an agent through trusted identity, least-privilege capabilities, mandatory tool authorization, sandboxing, and human approval.

Now we face a different challenge:

What happens when an authorized operation fails—or appears to fail—after the agent has already started executing it?

Imagine a customer-support agent instructed to create a ticket for a reported incident.

The agent invokes an authorized MCP tool:

```python
create_ticket(
    customer="C-100",
    subject="Invoice discrepancy"
)

```

The ticketing system creates ticket `T-4201`.

But immediately afterward, the network connection breaks.

The agent receives a timeout instead of the ticket ID.

Should it retry?

If it blindly calls `create_ticket` again, it might create a duplicate ticket. If it assumes success, it might falsely report that the ticket was created.

The correct answer is neither automatic repetition nor guesswork.

The application must determine what happened.

> [!IMPORTANT]
> **Core Architectural Principle**: An agent can recover its conversation without recovering the truth about external operations. Reliable execution requires classified failures, bounded retries, stable operation identities, durable state, and reconciliation against authoritative systems.

This module develops that architecture from first principles.

## Learning objectives

We'll cover:

1. Reliability guarantees and failure classification.
2. Model, tool, MCP, infrastructure, and business failures.
3. Failure propagation across agent lifecycle boundaries.
4. Safe retries, exponential backoff, and jitter.
5. Timeouts, deadlines, and resource budgets.
6. Idempotency and uncertain external effects.
7. Durable operation journals and execution state.
8. Reconciliation and safe crash recovery.
9. Circuit breakers, rate limiting, and backpressure.
10. Python implementations and fault-injection tests.
11. Production trade-offs and connections to Weeks 1–6.

No quizzes or exam questions.

# Part 1 — What does reliability mean for an agent?

A traditional API might perform one operation and return its result.

An agent can perform a sequence of model calls, tool invocations, retrievals, delegated tasks, and external operations.

That creates multiple points of failure.

## 1.1 An agent execution is a distributed workflow

```mermaid
flowchart TD
    REQ["User Request"] --> RC["Application Run Controller"]
    RC --> CLAUDE["Claude Model"]
    CLAUDE --> PROP["Tool Proposal"]
    PROP --> GATE{"Authorization Gate"}
    GATE -- Allow --> EXEC["Tool Executor"]
    EXEC --> MCP["MCP Server / Adapter"]
    MCP --> BIZ["External Business System"]
    BIZ --> RESP["Tool Result / Final Response"]
    RESP --> VAL["Acceptance Validator"]
    VAL --> RC

```

Any connection or component can fail independently.

The model provider may time out. The MCP server may become unavailable. A database may commit a transaction but lose the response. The worker process may crash. A session transcript may become inaccessible.

Even if every component is individually reliable, the overall workflow can still be interrupted.

## 1.2 Four separate properties

| Property        | Meaning                                                  |
| --------------- | -------------------------------------------------------- |
| Availability    | The system can accept and make progress on work          |
| Fault tolerance | A component failure doesn't necessarily destroy the task |
| Recoverability  | Interrupted work can be resumed or safely concluded      |
| Correctness     | The accepted result reflects verified external reality   |

A service could be highly available yet produce duplicate business transactions.

An agent could recover its conversation and still misreport an operation's outcome.

Reliability requires more than uptime.

## 1.3 Reliability is not automatic retrying

Consider three failed operations:

- Reading a document.
- Creating a support ticket.
- Transferring funds.

A retry may be appropriate for the first.

For the second, it depends on whether the ticketing service supports idempotency or lookup by a stable operation ID.

For the third, retrying without authoritative reconciliation is especially dangerous.

Retry safety depends on the operation's semantics, not merely the error message.

# Part 2 — A useful failure taxonomy

We should classify failures by the boundary where they occurred.

| Failure Domain | Primary Failure Modes | Operational Impact |
| :--- | :--- | :--- |
| **Model and Provider** | Rate limits, overload, truncation, refusal, API errors | Turn cannot complete; requires retry or fallback |
| **Tool and Integration** | Timeouts, malformed arguments, unavailable MCP servers | Capability execution blocked; partial result returned |
| **Execution Environment** | Process crashes, sandbox failures, resource exhaustion | Worker interrupted; requires crash recovery |
| **State and Persistence** | Lost transcripts, stale checkpoints, concurrent updates | Context loss or split-brain execution |
| **Business Operations** | Committed-but-unacknowledged actions, duplicates, conflicts | Ambiguous side effects; requires reconciliation |
| **Policy and Verification** | Authorization denial, missing approval, failed acceptance | Boundary violation prevented or completion rejected |

## 2.1 Model and API failures

Current Claude API errors include:

| HTTP status | Common meaning                          | Typical handling                     |
| ----------- | --------------------------------------- | ------------------------------------ |
| `400`       | Invalid request or certain spend limits | Fix request or configuration         |
| `401`       | Invalid or expired credentials          | Reauthenticate or repair credentials |
| `413`       | Request too large                       | Reduce input                         |
| `429`       | Rate limit or spend-cap condition       | Classify before retrying             |
| `500`       | Unexpected API error                    | Bounded retry                        |
| `504`       | Server timeout                          | Bounded retry where safe             |
| `529`       | Temporary overload                      | Backoff and retry if budget permits  |

The Anthropic Python SDK automatically retries certain transient errors twice by default, including connection failures, rate limits, and server errors. This behavior is configurable using `max_retries`. 



Claude Platform Docs+1



However, not every `429` represents a transient rate limit. A workspace or organization spend cap may continue rejecting requests until the limit resets or is increased.

The application must avoid repeated calls that cannot succeed. 



Claude Platform Docs



## 2.2 Model stop reasons are not API failures

Claude may return HTTP 200 with:

- `end_turn`
- `tool_use`
- `pause_turn`
- `max_tokens`
- `model_context_window_exceeded`
- `refusal`
- `stop_sequence`

These describe generation control flow.

For example, `max_tokens` means generation was cut off. `tool_use` means the model is requesting an operation, not that the operation has completed.

A successful HTTP response is therefore not proof of task completion. 



Claude Platform Docs



## 2.3 Tool and MCP failures

Tool failures include:

- Input validation failures.
- Permission denial.
- Network or dependency timeouts.
- Rate limiting.
- Resource not found.
- Business-rule conflicts.
- Partial output or malformed results.
- Unknown external operation outcome.

These must be classified more precisely than `"tool_failed"`.

A tool response saying a document was not found is different from the MCP server being unreachable.

## 2.4 Application and infrastructure failures

A worker may terminate because of memory pressure, process failure, node shutdown, or a lost storage connection.

Unlike an ordinary tool error, a process crash can prevent the application from recording its latest progress.

That is why important state must be durably persisted before consequential execution and again after the authoritative outcome becomes known.

## 2.5 Policy failures are not transient failures

If a tool is denied because the user lacks permission, automatic retrying is inappropriate.

The model should receive an accurate denial and continue within the allowed scope, or report that the task requires additional authorization.

Never automatically widen permissions to make a failed action succeed.

This connects directly to Week 6, Module 1.

# Part 3 — The hardest failure: unknown outcome

Let's examine what happens when the application sends an external request.

## 3.1 Four possible states

```mermaid
flowchart TD
    APP["Application Sends Operation"] --> STATE{"What happened to request?"}

    STATE -->|Network drop before arrival| S1["1. Not received by destination<br/><i>(No external effect)</i>"]
    STATE -->|Rejected by remote policy/validation| S2["2. Received and rejected<br/><i>(No external effect)</i>"]
    STATE -->|Processed normally| S3["3. Committed and acknowledged<br/><i>(Known success)</i>"]
    STATE -->|Committed, but timeout/crash before ack| S4["4. Committed but response lost<br/><i>(Outcome unknown to caller)</i>"]

    S1 --> NO_EFF["No External Effect"]
    S2 --> NO_EFF
    S3 --> SUCC["Known Success"]
    S4 --> UNK["Outcome Unknown to Caller"]

```

The fourth case is particularly dangerous.

The destination may have committed successfully while the caller has no proof.

## 3.2 A timeout doesn't prove failure

```mermaid
sequenceDiagram
    autonumber
    participant App as Agent Application
    participant Net as Network
    participant Svc as Ticket Service
    participant DB as Ticket Database

    App->>Net: create_ticket(operation_id=op-100)
    Net->>Svc: Deliver request
    Svc->>DB: Insert ticket record
    DB-->>Svc: Committed T-4201
    Svc-->>Net: Send response
    Note over Net: Response lost / dropped connection
    Net--xApp: Timeout
    Note over App,DB: The ticket exists, but the caller doesn't know

```

From the application's perspective, the outcome is unknown.

That is not synonymous with failure.

## 3.3 Three-valued execution knowledge

For consequential operations, distinguish:

| Outcome                     | Meaning                                          |
| --------------------------- | ------------------------------------------------ |
| Confirmed success           | Authoritative evidence establishes completion    |
| Confirmed failure/no effect | Authoritative evidence establishes no commit     |
| Unknown                     | Available evidence doesn't establish the outcome |

This is more useful than a boolean `success=False`.

A boolean often collapses "rejected before execution" and "committed but acknowledgment lost" into the same value.

## 3.4 The correct recovery principle

When the outcome is unknown:

1. Preserve the stable operation ID.
2. Query the authoritative destination or operation ledger.
3. Determine whether the effect committed.
4. Retry only when the destination guarantees an equivalent repeat will not duplicate the effect.
5. Otherwise suspend and escalate.

Do not ask the model to decide whether the operation probably succeeded.

That is a distributed-systems question requiring authoritative evidence.

# Part 4 — Retries, exponential backoff and jitter

Retries are useful when failures are temporary and the operation can be repeated safely.

But retry behavior needs limits.

## 4.1 Why immediate retries are dangerous

Suppose 500 agents encounter a provider outage.

If every agent retries immediately, the recovering provider receives another burst of 500 requests.

The retries can amplify the original overload.

Exponential backoff spreads retries over increasing intervals.

## 4.2 The backoff equation

A common exponential-backoff schedule is:

$$ d_n=\min(d_{\max},d_{\text{base}}\cdot 2^{n-1}) $$

Where:

- $d_n$ is the delay before retry $n$.
- $d_{\text{base}}$ is the initial delay.
- $d_{\max}$ is the delay cap.

An example with a two-second base and a 16-second cap:

| Attempt ($n$) | Base Calculation ($d_{\text{base}} \cdot 2^{n-1}$) | Capped Delay ($d_{\max}=16\text{s}$) |
| :---: | :---: | :---: |
| 1 | $2.0\text{s} \times 2^0 = 2.0\text{s}$ | 2.0s |
| 2 | $2.0\text{s} \times 2^1 = 4.0\text{s}$ | 4.0s |
| 3 | $2.0\text{s} \times 2^2 = 8.0\text{s}$ | 8.0s |
| 4 | $2.0\text{s} \times 2^3 = 16.0\text{s}$ | 16.0s (Capped) |
| 5 | $2.0\text{s} \times 2^4 = 32.0\text{s}$ | 16.0s (Capped) |

The cap prevents unbounded growth.

But many clients following identical schedules can still retry at the same time.

## 4.3 Add jitter

Full jitter chooses a random delay between zero and the capped exponential delay:

$$ d_n^{\text{jitter}} \sim U(0,\min(d_{\max},d_{\text{base}}\cdot 2^{n-1})) $$

This distributes concurrent retries.

A simple implementation:

```python
import random


def backoff_delay(
    retry_number: int,
    base_seconds: float = 1.0,
    cap_seconds: float = 30.0,
) -> float:
    ceiling = min(
        cap_seconds,
        base_seconds * 2 ** (retry_number - 1),
    )
    return random.uniform(0.0, ceiling)

```

## 4.4 Honor provider retry instructions

The Claude API may return a `retry-after` header for rate limits. When present, do not retry before that interval.

A spend-cap error may have no `retry-after` and will not improve through short-term retries.

The current SDK automatically handles some of these cases; avoid layering a large application retry loop on top of SDK retries without accounting for both. 



Claude Platform Docs



## 4.5 Retry policy by failure type

| Failure                              | Retry?                | Important qualification                                        |
| ------------------------------------ | --------------------- | -------------------------------------------------------------- |
| Temporary network connection failure | Usually               | Safe for a model read; external effects require reconciliation |
| Claude API `500` or `529`            | Usually               | Bounded attempts, deadline and budget                          |
| Transient `429`                      | After indicated delay | Check whether it is actually a spend cap                       |
| API `400` malformed request          | No                    | Fix request                                                    |
| Authentication `401`                 | Not blindly           | Repair credential                                              |
| Tool authorization denied            | No                    | Requires changed authorization                                 |
| Read-only tool timeout               | Usually               | Recheck freshness and request identity                         |
| Ticket-creation timeout              | Only with safeguards  | Stable idempotency or reconciliation                           |
| Payment or deployment timeout        | Never blindly         | Authoritative outcome check first                              |

## 4.6 Retry amplification

Imagine the application retries a model request three times.

Each model request triggers a tool that retries three times.

That can cause as many as nine downstream attempts.

If another infrastructure layer also retries, amplification becomes even larger.

This is why retry ownership matters.

A practical design assigns one responsible layer for each retry class and exposes the resulting attempt count to the application.

# Part 5 — Python: bounded retry policy

We'll build a retry wrapper for a read-only operation.

The example uses standard Python async primitives, so the algorithm is independent of Claude or MCP.

## 5.1 Define transient errors

```python
import asyncio
import random
import time


class TransientDependencyError(Exception):
    def __init__(self, message, retry_after=None):
        super().__init__(message)
        self.retry_after = retry_after


class PermanentDependencyError(Exception):
    pass


class DeadlineExceeded(Exception):
    pass

```

## 5.2 Implement retries with an absolute deadline

```python
async def retry_read(
    operation,
    *,
    deadline_monotonic: float,
    max_attempts: int = 4,
    base_seconds: float = 0.5,
    cap_seconds: float = 8.0,
):
    for attempt in range(1, max_attempts + 1):
        remaining = deadline_monotonic - time.monotonic()
        if remaining <= 0:
            raise DeadlineExceeded("No execution time remaining")
        try:
            return await asyncio.wait_for(
                operation(),
                timeout=remaining,
            )
        except PermanentDependencyError:
            raise
        except TransientDependencyError as exc:
            if attempt == max_attempts:
                raise
            ceiling = min(
                cap_seconds,
                base_seconds * 2 ** (attempt - 1),
            )
            delay = random.uniform(0, ceiling)
            await asyncio.sleep(delay)

```

This wrapper is intentionally restricted to read-only, retry-safe operations.

It doesn't catch every exception and retry indiscriminately.

A cancellation, authorization denial, or programming bug should not automatically become another attempt.

## 5.3 Absolute deadlines versus per-attempt timeouts

An operation may have:

- A five-minute total run deadline.
- A 30-second model-call timeout.
- A ten-second tool timeout.
- A maximum of three retries.

The application must enforce the remaining time, rather than resetting the entire deadline for each retry.

Otherwise, three retries can consume far more time than the user or workflow allowed.

## 5.4 The cancellation limitation

`asyncio.wait_for` cancels the awaited coroutine on timeout.

But that doesn't prove a remote service stopped working.

For an external write, the server may continue processing and commit after the client has timed out.

Therefore, coroutine cancellation is not business-operation rollback.

# Part 6 — Timeout budgets and deadline propagation

A long-running agent has several clocks.

## 6.1 The timeout hierarchy

```mermaid
flowchart TD
    Run["Application Run<br/>(Overall task deadline)"] --> Phase["Agent Phase<br/>(Investigation or implementation budget)"]
    Phase --> Model["Model Request<br/>(Provider request deadline)"]
    Phase --> Tool["Tool Invocation<br/>(External operation deadline)"]

```

Illustrative proportions, not recommended durations.

Every child operation should receive a deadline compatible with the parent run's remaining budget.

## 6.2 Why timeout composition matters

Suppose:

- Run deadline: 300 seconds.
- Tool timeout: 120 seconds.
- Retry count: 4.

If each retry gets a fresh 120-second timeout, the operation could require up to 480 seconds plus backoff.

The run's intended deadline has effectively been ignored.

Use one absolute deadline and derive shorter per-attempt budgets from it.

## 6.3 Timeouts differ from budgets

| Control           | Limits                                |
| ----------------- | ------------------------------------- |
| Deadline          | Elapsed wall-clock time               |
| Maximum turns     | Model interaction count               |
| Token budget      | Model processing or generation volume |
| Cost budget       | Estimated financial spend             |
| Concurrency limit | Simultaneous work                     |
| Resource quota    | CPU, memory, network or storage       |

These are complementary.

An agent can remain under its token budget while hanging on a network call.

It can remain under a wall-clock deadline while initiating too many concurrent subagents.

Production systems need independent controls.

## 6.4 Deadline propagation across services

For an MCP request, the caller can calculate the remaining time and apply an appropriate client timeout.

If the destination supports an explicit deadline or cancellation contract, propagate it.

However, don't assume that every MCP server interprets client cancellation as proof an operation has not committed.

The 2026-07-28 MCP specification uses a stateless request/response core, but application-level operations may still require explicit persistent handles and status reconciliation. 



Model Context Protocol Blog



# Part 7 — Idempotency: safe repetition of an operation

Idempotency is a central concept in reliable distributed systems.

An operation is idempotent when repeating it has the same intended externally observable effect as executing it once.

For example, setting a configuration value to `enabled=true` may be idempotent if repeated requests don't introduce additional effects.

Creating a new ticket without an idempotency key usually isn't.

## 7.1 The basic difference

```mermaid
flowchart TD
    subgraph WithoutIdempotency ["Without Idempotency (Unsafe)"]
        direction TB
        R1["Request 1"] --> T1["Ticket T-4201"]
        Retry1["Retry"] --> T2["Ticket T-4202"]
        Note1["Two effects from one intended action"]
    end

    subgraph WithIdempotency ["With Idempotency (Safe)"]
        direction TB
        R2["Request 1 (Key K)"] --> T3["Ticket T-4201"]
        Retry2["Retry (Key K)"] --> T3
        Note2["One logical effect, repeatable result"]
    end

```

The second behavior requires support from the destination service or a trusted transactional adapter.

Simply attaching a key to a request does not automatically make the operation idempotent.

## 7.2 Stable operation IDs

A useful operation record contains:

```json
{
  "run_id": "run-100",
  "operation_id": "op-200",
  "capability": "create_ticket",
  "payload_digest": "sha256-of-canonical-payload",
  "idempotency_key": "tenant-A:op-200"
}

```

The trusted application allocates the operation ID before the first attempt.

Subsequent retries reuse the same key and the same canonical payload.

A different payload with the same key must be rejected as a conflict.

## 7.3 Three forms of repetition

| Repetition                          | Desired handling                                  |
| ----------------------------------- | ------------------------------------------------- |
| Same key, same payload              | Return the original outcome or safely continue it |
| Same key, different payload         | Reject                                            |
| Different key, same business intent | Requires domain-specific duplicate detection      |

The last case is important.

If the agent generates a brand-new operation ID after a timeout, an idempotent service may treat it as a genuinely new operation.

Stable identity must survive retries, process crashes, and session resumption.

## 7.4 Exactly-once execution versus exactly-once effect

A distributed system cannot generally guarantee that a remote operation is physically executed only once across every failure scenario without appropriate coordination.

What we can often build is effectively once behavior:

- The same logical operation has one stable identity.
- The destination deduplicates attempts.
- Repeated requests return the same logical outcome.
- The application reconciles uncertain outcomes.

This is a stronger and more useful goal than claiming all transport requests happen exactly once.

## 7.5 Transactional deduplication

A destination can create the business record and record the idempotency key in the same database transaction.

This is preferable to:

```text
Check key
→ Create ticket
→ Record key separately

```

If the process crashes between the last two actions, the next attempt might create a duplicate.

The write and deduplication record need an appropriate atomic boundary.

# Part 8 — Durable operation journals

Now let's design the record that survives crashes.

A durable operation journal tracks important transitions around external actions.

It should not be confused with a full replay log of every model token or every read-only file inspection.

## 8.1 The operation lifecycle

```mermaid
stateDiagram-v2
    [*] --> PREPARED: Operation recorded & locked
    PREPARED --> SUBMITTED: Dispatch started
    PREPARED --> CANCELLED: Cancel before dispatch
    
    SUBMITTED --> COMPLETED: Confirmed committed
    SUBMITTED --> REJECTED: Confirmed no effect
    SUBMITTED --> OUTCOME_UNKNOWN: Timeout or crash

    OUTCOME_UNKNOWN --> RECONCILING: Begin status lookup
    RECONCILING --> COMPLETED: Commit verified
    RECONCILING --> REJECTED: No effect verified
    RECONCILING --> SUSPENDED: Still uncertain (Manual intervention)

    COMPLETED --> [*]
    REJECTED --> [*]
    CANCELLED --> [*]
    SUSPENDED --> [*]

```

This is an application-defined operation state machine, not Claude's official agent lifecycle.

Its purpose is to represent what the application knows about one consequential external effect.

## 8.2 Why PREPARED must be durable

Before sending the external request, persist:

- Operation identity.
- Authenticated principal or trusted actor reference.
- Capability.
- Exact payload digest.
- Idempotency key.
- Authorization and approval references.
- Intended destination.
- Initial state.

If the process crashes before dispatch, the recovery worker can determine that a prepared operation exists.

If dispatch may have begun, it can reconcile using the stable key.

## 8.3 State transitions and evidence

| Transition            | Required evidence                                        |
| --------------------- | -------------------------------------------------------- |
| Created → Prepared    | Validated request and policy                             |
| Prepared → Submitted  | Trusted dispatcher initiated operation                   |
| Submitted → Completed | Authoritative destination result                         |
| Submitted → Rejected  | Confirmed rejection without effect                       |
| Submitted → Unknown   | Lost response or uncertain execution                     |
| Unknown → Completed   | Reconciliation confirms commit                           |
| Unknown → Rejected    | Reconciliation confirms no effect                        |
| Unknown → Suspended   | Automatic reconciliation cannot safely establish outcome |

Avoid setting `COMPLETED` merely because Claude says the operation was successful.

The trusted executor or authoritative destination must establish that fact.

## 8.4 Event journal versus current-state table

A useful architecture can store both:

Current state: Efficient lookup of the operation's latest status.

Transition events: Audit trail explaining how the state changed.

These can be maintained in one transactional database.

A full event-sourcing system is not required for every agent application.

For many workloads, a durable operation table plus a compact transition journal is sufficient.

# Part 9 — Python: a minimal durable operation store

We'll implement a simplified SQLite-backed journal.

It will provide atomic operation preparation, durable status changes, and an event history.

This is a teaching implementation, not a complete production transaction processor.

## 9.1 Database schema

```python
import sqlite3

DB_PATH = "agent_operations.db"


def initialize_database():
    with sqlite3.connect(DB_PATH) as db:
        db.execute("""
            CREATE TABLE IF NOT EXISTS operations (
                operation_id TEXT PRIMARY KEY,
                tenant_id TEXT NOT NULL,
                capability TEXT NOT NULL,
                payload_digest TEXT NOT NULL,
                idempotency_key TEXT NOT NULL UNIQUE,
                status TEXT NOT NULL,
                external_id TEXT,
                version INTEGER NOT NULL DEFAULT 1
            )
        """)
        db.execute("""
            CREATE TABLE IF NOT EXISTS operation_events (
                event_id INTEGER PRIMARY KEY AUTOINCREMENT,
                operation_id TEXT NOT NULL,
                old_status TEXT,
                new_status TEXT NOT NULL,
                reason TEXT NOT NULL,
                recorded_at TEXT NOT NULL
                    DEFAULT CURRENT_TIMESTAMP
            )
        """)

```

For production, use appropriate database locking, resource-ownership checks, retention controls, and a transactional outbox or equivalent dispatch coordinator where necessary.

## 9.2 Prepare an operation

```python
def prepare_operation(
    operation_id: str,
    tenant_id: str,
    capability: str,
    payload_digest: str,
):
    key = f"{tenant_id}:{operation_id}"
    with sqlite3.connect(DB_PATH) as db:
        db.execute("""
            INSERT INTO operations (
                operation_id,
                tenant_id,
                capability,
                payload_digest,
                idempotency_key,
                status
            )
            VALUES (?, ?, ?, ?, ?, 'PREPARED')
        """, (
            operation_id,
            tenant_id,
            capability,
            payload_digest,
            key,
        ))
        db.execute("""
            INSERT INTO operation_events (
                operation_id, old_status,
                new_status, reason
            )
            VALUES (?, NULL, 'PREPARED',
                    'Operation accepted for dispatch')
        """, (operation_id,))

```

The transaction commits both the operation record and the initial event.

If preparation fails, the external request should not be dispatched.

A production implementation must verify authorization and approvals before calling this function.

## 9.3 Transition using compare-and-set

```python
class InvalidTransition(Exception):
    pass


def transition_operation(
    operation_id: str,
    expected_status: str,
    next_status: str,
    reason: str,
    external_id=None,
):
    with sqlite3.connect(DB_PATH) as db:
        result = db.execute("""
            UPDATE operations
            SET status = ?,
                external_id = COALESCE(?, external_id),
                version = version + 1
            WHERE operation_id = ?
              AND status = ?
        """, (
            next_status,
            external_id,
            operation_id,
            expected_status,
        ))
        if result.rowcount != 1:
            raise InvalidTransition(
                "Operation state changed unexpectedly"
            )
        db.execute("""
            INSERT INTO operation_events (
                operation_id,
                old_status,
                new_status,
                reason
            )
            VALUES (?, ?, ?, ?)
        """, (
            operation_id,
            expected_status,
            next_status,
            reason,
        ))

```

Because the update and event insertion occur in one SQLite transaction, they commit together.

The function only checks the expected current state; it does not yet enforce the allowed transition graph. Add a transition matrix for production.

## 9.4 Why compare-and-set matters

Two workers may try to recover the same operation simultaneously.

Without concurrency control, both could believe they own the next transition.

With the expected-state condition, only one worker can successfully change that state from a given value.

However, this database check alone does not prevent both workers from submitting a remote operation if they dispatch outside the database transaction.

Production systems also need a dispatch claim/lease and destination idempotency.

A database lock is not a distributed transaction with the external service.

# Part 10 — Reconciliation: resolving uncertain effects

Reconciliation checks the authoritative destination to determine the outcome of an operation.

It is different from asking Claude to try again.

## 10.1 A reconciliation sequence

```mermaid
sequenceDiagram
    autonumber
    participant Worker as Recovery Worker
    participant Journal as Operation Journal
    participant Service as External Service
    participant Run as Agent Run

    Worker->>Journal: Find OUTCOME_UNKNOWN operations
    Journal-->>Worker: operation_id, key, payload digest
    Worker->>Service: Lookup operation by stable key
    alt Committed
        Service-->>Worker: Completed with external ID (e.g. T-4201)
        Worker->>Journal: Mark COMPLETED
        Worker->>Run: Resume with verified result
    else Confirmed not applied
        Service-->>Worker: Definitive no-effect result
        Worker->>Journal: Mark REJECTED or safely resubmit
    else Still indeterminate
        Service-->>Worker: Unknown / unavailable
        Worker->>Journal: Keep OUTCOME_UNKNOWN or suspend for review
    end

```

The meaning of "not found" depends on the destination's consistency guarantees.

For an eventually consistent system, a temporary lookup miss does not prove the original request failed.

## 10.2 Three reconciliation strategies

| Strategy                      | When useful                                   | Requirement                               |
| ----------------------------- | --------------------------------------------- | ----------------------------------------- |
| Lookup by operation ID        | Destination supports operation-status queries | Stable external handle                    |
| Lookup by idempotency key     | Destination stores request identity           | Durable deduplication                     |
| Business-state reconciliation | No operation-status endpoint exists           | Reliable domain-specific state inspection |

For example, a ticketing service may let you search tickets by an immutable external request ID.

If it supports neither lookup nor idempotency, safe automatic recovery may be impossible.

In that case, suspend and request human review.

## 10.3 Python: reconciliation adapter

```python
from enum import Enum


class RemoteStatus(str, Enum):
    COMPLETED = "completed"
    NOT_APPLIED = "not_applied"
    UNKNOWN = "unknown"


async def reconcile_operation(
    *,
    operation_id: str,
    idempotency_key: str,
    destination,
):
    result = await destination.lookup_by_key(idempotency_key)
    if result.status == RemoteStatus.COMPLETED:
        transition_operation(
            operation_id,
            "OUTCOME_UNKNOWN",
            "COMPLETED",
            "Authoritative commit verified",
            external_id=result.external_id,
        )
        return RemoteStatus.COMPLETED
    if result.status == RemoteStatus.NOT_APPLIED:
        transition_operation(
            operation_id,
            "OUTCOME_UNKNOWN",
            "REJECTED",
            "Authoritative no-effect result",
        )
        return RemoteStatus.NOT_APPLIED
    return RemoteStatus.UNKNOWN

```

This assumes a trusted destination adapter with an authoritative status API and uses the previously defined journal.

The adapter should not classify a temporary `404` as `NOT_APPLIED` unless the service contract guarantees that interpretation.

## 10.4 Compensation is different from rollback

Suppose a ticket was created but later determined to be unnecessary.

The system might close the ticket.

That is a compensating action, not proof the original creation never happened.

For a deployed release, compensation might mean a rollback deployment.

For an email, compensation might mean sending a correction, because the original email cannot be unsent.

These are domain-specific business operations with their own authorization and audit requirements.

# Part 11 — Circuit breakers and backpressure

Retries aren't enough when a dependency is persistently unhealthy.

A circuit breaker prevents a failing service from receiving endless requests.

## 11.1 Circuit-breaker states

```mermaid
stateDiagram-v2
    [*] --> CLOSED: Normal operations permitted
    
    CLOSED --> OPEN: Failure threshold exceeded
    OPEN --> HALF_OPEN: Cooldown elapsed
    
    HALF_OPEN --> CLOSED: Probe succeeds
    HALF_OPEN --> OPEN: Probe fails

```

Closed: Normal calls are permitted.

Open: Calls are rejected quickly without contacting the unhealthy dependency.

Half-open: Limited probe calls test whether the service has recovered.

## 11.2 Why this matters for agents

An agent may repeatedly try a tool when it encounters errors.

If the dependency is down, the model could consume many turns, tokens, and tool attempts without making useful progress.

A circuit breaker converts repeated low-level failures into a clear application signal:

```text
Ticket service temporarily unavailable.
Further attempts are paused.

```

The model can then report partial completion or switch to an authorized alternative.

It should not silently route the request through an unapproved service.

## 11.3 Circuit breakers aren't permission systems

An open circuit means the service is unhealthy or unavailable.

A denied operation means the caller lacks authority.

These are different conditions and should produce different events.

## 11.4 Backpressure and bulkheads

In addition to circuit breakers, use:

- Concurrency limits: Bound simultaneous model or tool requests.
- Queue admission: Reject or defer new work when capacity is exhausted.
- Per-tenant quotas: Prevent one customer from monopolizing resources.
- Bulkheads: Separate resource pools for different services or workloads.
- Deadline-aware scheduling: Avoid starting work that cannot complete within the remaining time.

For example, a long-running repository analysis shouldn't consume every worker available for urgent customer-support actions.

## 11.5 A small circuit-breaker implementation

```python
import time
from dataclasses import dataclass


class CircuitOpen(Exception):
    pass


@dataclass
class CircuitBreaker:
    failure_threshold: int = 3
    reset_seconds: float = 20.0
    failures: int = 0
    opened_at: float | None = None
    probe_in_flight: bool = False

    def allow_request(self) -> None:
        if self.opened_at is None:
            return
        if (
            time.monotonic() - self.opened_at
            < self.reset_seconds
        ):
            raise CircuitOpen("Dependency unavailable")
        if self.probe_in_flight:
            raise CircuitOpen("Probe already in flight")
        self.probe_in_flight = True

    def record_success(self) -> None:
        self.failures = 0
        self.opened_at = None
        self.probe_in_flight = False

    def record_failure(self) -> None:
        self.failures += 1
        self.probe_in_flight = False
        if self.failures >= self.failure_threshold:
            self.opened_at = time.monotonic()

```

This is a single-process teaching example.

In production, the breaker must account for concurrency, shared service health, and instance restarts. Use synchronization if multiple coroutines or threads access the same breaker.

Also, a half-open probe for a consequential write must itself be safe and authorized. Prefer a health check or read-only probe.

# Part 12 — Crash recovery: the full lifecycle

Let's combine everything into one recovery architecture.

## 12.1 Example scenario

An agent is asked to:

> Create a support ticket, attach the diagnostic summary, and notify the support team.

The first operation creates a ticket.

The second adds an attachment.

The third sends a notification.

These operations have dependencies and external effects.

## 12.2 Task graph

```mermaid
flowchart TD
    subgraph TaskGraph["Dependency-Aware Execution Graph"]
        OP1["Step 1: Create Ticket<br/><i>(Operation op-100)</i>"]
        OP2["Step 2: Attach Diagnostic Summary<br/><i>(Operation op-101)</i>"]
        OP3["Step 3: Notify Support Team<br/><i>(Operation op-102)</i>"]

        OP1 -->|Ticket ID required| OP2 -->|Attachment confirmed| OP3
    end

    JOURNAL[("Operation Journal & State Store")]
    OP1 -. Checkpoint .-> JOURNAL
    OP2 -. Checkpoint .-> JOURNAL
    OP3 -. Checkpoint .-> JOURNAL

```

If the process crashes after creating the ticket, the recovery worker should not create another one.

It should find the original ticket, verify its state, and continue with the attachment.

## 12.3 Full recovery sequence

```mermaid
sequenceDiagram
    autonumber
    actor User
    participant RC as Run Controller
    participant Claude as Claude Model
    participant Journal as Durable Journal
    participant Svc as Ticket Service
    participant Rec as Recovery Worker

    User->>RC: Create incident support workflow
    RC->>Journal: Persist run and operation plan
    RC->>Claude: Analyze incident
    Claude-->>RC: Proposed ticket content
    RC->>RC: Authorize exact operation
    RC->>Journal: PREPARED(op-100)
    RC->>Journal: SUBMITTED(op-100)
    RC->>Svc: Create ticket with idempotency key op-100
    Svc->>Svc: Commit ticket T-4201
    Note over RC: Worker crashes before receiving response
    Rec->>Journal: Recovery worker loads incomplete run
    Journal-->>Rec: Found SUBMITTED(op-100)
    Rec->>Svc: Query status for idempotency key op-100
    Svc-->>Rec: Return committed ticket T-4201
    Rec->>Journal: Mark COMPLETED(T-4201)
    Rec->>RC: Resume next step (Attach summary)

```

The recovery worker can resume the agent conversation after reconciling the business operation.

This prevents the model from independently deciding whether the original ticket creation succeeded.

## 12.4 Conversation recovery versus business recovery

| Recovery domain       | Mechanism                                                    |
| --------------------- | ------------------------------------------------------------ |
| Conversation context  | SDK session resumption or reconstructed Messages API history |
| Working files         | Isolated workspace, Git revision, snapshots                  |
| Generated artifacts   | Durable artifact store                                       |
| Progress              | Run checkpoint and task graph                                |
| External side effects | Operation journal and authoritative reconciliation           |
| Permissions           | Revalidation against current trusted policy                  |

An SDK session ID cannot prove that an external operation completed.

And an operation journal cannot reconstruct every conversational detail unless those are separately persisted.

## 12.5 The recovery ordering

For consequential operations:

Authenticate → reclaim run ownership → restore workspace → reconcile external effects → revalidate policy → resume agent execution.

The order matters.

Resuming the model before reconciling an uncertain external write risks duplicate execution.

# Part 13 — Worker ownership, leases and fencing

There is another subtle recovery problem.

Suppose Worker A is executing a long operation.

Its heartbeat stops, so the scheduler assumes it crashed.

Worker B takes over the run.

But Worker A was only temporarily paused and starts working again.

Now two workers may execute the same workflow concurrently.

## 13.1 The split-brain scenario

```mermaid
sequenceDiagram
    autonumber
    participant Sched as Scheduler
    participant WA as Worker A (Old Lease)
    participant WB as Worker B (New Lease)
    participant Store as Operation Store

    Sched->>WA: Assign run-100, lease generation 7
    Note over WA: Long GC pause / network partition
    Note over Sched: Lease expires for Worker A
    Sched->>WB: Assign run-100, generation 8
    WB->>Store: Valid generation-8 update (Committed)
    Note over WA: Worker A resumes execution
    WA->>Store: Attempt old-generation update (gen 7)
    Store--xWA: Rejected: stale generation (Fencing enforced)

```

Without fencing, both workers might produce conflicting changes.

## 13.2 Fencing tokens

A fencing token is a monotonically increasing generation number assigned to the current owner.

The storage layer rejects updates from older generations.

For example:

```sql
UPDATE runs
SET status = ?,
    version = version + 1
WHERE run_id = ?
  AND lease_generation = ?;

```

Worker A holds generation 7.

Worker B holds generation 8.

After takeover, Worker A's updates fail.

This prevents stale workers from committing authoritative application-state transitions.

## 13.3 Fencing has a boundary

If Worker A already sent an external request, rejecting its later database write doesn't undo that request.

For strong guarantees, the external service should also support stable operation IDs, idempotency, or fencing where appropriate.

This is another reason durable operation identity is necessary even with a sophisticated scheduler.

# Part 14 — Python: fault-injection tests

A reliable system should be tested at the precise failure boundary that causes uncertainty.

Merely testing that an API returns `500` is insufficient.

We also need to simulate a remote commit followed by response loss.

## 14.1 Fake destination with idempotency

```python
from dataclasses import dataclass


class LostResponse(Exception):
    pass


@dataclass(frozen=True)
class TicketResult:
    ticket_id: str
    status: str = "completed"


class FakeTicketService:
    def __init__(self):
        self.results = {}
        self.payloads = {}
        self.next_number = 100
        self.lose_next_response = False

    async def create_ticket(
        self,
        idempotency_key: str,
        payload: dict,
    ):
        if idempotency_key in self.results:
            if self.payloads[idempotency_key] != payload:
                raise ValueError(
                    "Idempotency key reused with changed payload"
                )
            return self.results[idempotency_key]
        self.next_number += 1
        result = TicketResult(ticket_id=f"T-{self.next_number}")
        self.results[idempotency_key] = result
        self.payloads[idempotency_key] = payload
        if self.lose_next_response:
            self.lose_next_response = False
            raise LostResponse("Connection reset after commit")
        return result

    async def lookup_by_key(self, idempotency_key: str):
        return self.results.get(idempotency_key)

```

This fake service stores the idempotency result before simulating response loss.

That reproduces the hardest recovery case.

## 14.2 Test the lost-response scenario

```python
import asyncio


async def test_commit_then_response_loss():
    service = FakeTicketService()
    service.lose_next_response = True
    key = "tenant-A:op-100"
    payload = {"subject": "Invoice discrepancy"}
    try:
        await service.create_ticket(key, payload)
    except LostResponse:
        pass
    # The caller saw failure, but the ticket exists.
    original = await service.lookup_by_key(key)
    assert original is not None
    # Same key and same payload return one result.
    repeated = await service.create_ticket(key, payload)
    assert repeated.ticket_id == original.ticket_id
    assert len(service.results) == 1


asyncio.run(test_commit_then_response_loss())

```

This tests a stronger property than merely checking that the client catches a timeout.

The desired result is one logical ticket, despite multiple attempts.

## 14.3 Additional fault-injection cases

| Injection point                                         | Expected result                                   |
| ------------------------------------------------------- | ------------------------------------------------- |
| Crash before PREPARED commit                            | No dispatch; safe restart                         |
| Crash after PREPARED but before dispatch                | Recover pending operation                         |
| Crash after dispatch but before response                | Reconcile using stable key                        |
| Crash after response but before local completion commit | Recover destination result                        |
| Duplicate recovery workers                              | Fencing and idempotency prevent duplicate effects |
| Authorization revoked during suspension                 | Reauthorize before continuing                     |
| Rate limit during reconciliation                        | Backoff within deadline                           |
| Destination unavailable for extended period             | Suspend with unknown outcome                      |
| Payload changes between retries                         | Reject idempotency conflict                       |
| Circuit opens                                           | Block new calls and preserve pending state        |
| Model repeats completed tool request                    | Reuse journal outcome; don't repeat effect        |

## 14.4 Test the policy boundary too

A recovered agent may propose an action that was previously permitted.

But authorization can change between sessions.

If a user's permission is revoked during downtime, the recovered run must not execute additional privileged operations using only its old conversation history.

Recovery does not grandfather unlimited authority.

Use the original approved operation identity when reconciling existing effects, while applying current policy and approval requirements to any new actions.

# Part 15 — Reliability evaluation and operational metrics

A reliability architecture needs measurable service objectives.

## 15.1 Core metrics

| Metric                      | What it measures                           |
| --------------------------- | ------------------------------------------ |
| Accepted run rate           | Tasks completed and independently verified |
| Run failure rate            | Tasks terminated unsuccessfully            |
| Recovery success rate       | Interrupted runs recovered correctly       |
| Unknown-outcome duration    | Time until uncertain effects are resolved  |
| Duplicate-effect count      | Business actions unintentionally repeated  |
| Retry amplification         | Downstream attempts per logical operation  |
| p95/p99 run duration        | Tail latency                               |
| Dependency timeout rate     | Integration stability                      |
| Circuit-open duration       | Dependency unavailability                  |
| Journal inconsistency count | Persistence integrity                      |
| Stale-worker rejection rate | Fencing effectiveness                      |
| Cost per accepted run       | End-to-end economic efficiency             |

The distinction between run completion and accepted completion is essential.

A model can return an answer even when a required operation failed.

## 15.2 Reliability acceptance criteria

For a consequential tool integration, useful acceptance requirements include:

- No duplicate business effect for a repeated operation ID.
- Unknown outcomes remain explicitly unknown until reconciled.
- No write occurs without current authorization.
- Crashes at every operation boundary are recoverable or safely suspended.
- An expired worker cannot commit authoritative state.
- Retries obey deadlines, rate limits, and cost budgets.
- Audit records correlate operation IDs and external transaction IDs.

## 15.3 Cost of recovery

Retries increase cost.

But avoiding retries entirely may reduce availability.

A practical optimization objective is:

$$
\begin{aligned}
\text{Minimize} \quad & \text{Total Cost} \\
\text{Subject to} \quad & \text{Correctness, Safety, Latency, and Recovery Requirements}
\end{aligned}
$$

It's often worth spending more on an authoritative status lookup if doing so prevents a duplicate deployment, payment, or customer notification.

## 15.4 A reliability maturity model

Level 1 — Bounded execution

Classify errors, check model stop reasons, apply timeouts, and retry known-safe operations.

Level 2 — Reliable integrations

Add idempotency keys, destination status queries, correlation IDs, circuit breakers, and backpressure.

Level 3 — Durable workflows

Persist operation state, task checkpoints, ownership leases, and reconciliation records.

Level 4 — Fault-tolerant autonomous execution

Add fencing, cross-worker recovery, automated reconciliation, chaos testing, and verified business acceptance.

These are illustrative engineering maturity levels, not official Anthropic certification levels.

# Part 16 — Architecture trade-offs

| Decision                      | Advantage                               | Cost or risk                                 |
| ----------------------------- | --------------------------------------- | -------------------------------------------- |
| SDK-managed transient retries | Convenient, built-in                    | Less visibility into each underlying attempt |
| Application retries           | Control over total budgets              | Duplicate retry layers                       |
| Exponential backoff           | Reduces overload amplification          | Increased latency                            |
| Jitter                        | Spreads concurrent retries              | Less predictable schedule                    |
| Short timeouts                | Faster detection                        | More uncertain in-flight operations          |
| Long timeouts                 | Fewer premature failures                | Resource occupation and slow recovery        |
| Idempotency keys              | Reduce duplicate effects                | Requires destination support                 |
| Operation journal             | Durable execution evidence              | Storage and transition complexity            |
| Reconciliation                | Resolves uncertain outcomes             | Requires authoritative lookup                |
| Circuit breaker               | Protects unhealthy dependencies         | May temporarily deny recoverable calls       |
| Per-run lease                 | Coordinates worker ownership            | Lease and heartbeat infrastructure           |
| Fencing token                 | Blocks stale state writers              | Doesn't undo already-dispatched effects      |
| Full event replay             | Reconstructs detailed execution history | Complexity and unsafe effect replay          |
| Durable checkpoints           | Efficient restart                       | Checkpoint consistency requirements          |
| Human reconciliation          | Handles unsupported cases safely        | Additional operational delay                 |

## 16.1 Should an agent runtime implement replay?

Not necessarily.

An ordinary conversation transcript, an operation journal, and a deterministic event-replay engine are different capabilities.

For many applications, it is enough to preserve:

- Current run state.
- Relevant checkpoints.
- Operation IDs.
- Idempotency keys.
- Authoritative outcomes.
- The evidence required to resume.

A full event-replay subsystem is valuable only when you have a concrete audit, debugging, or deterministic-reconstruction requirement that justifies its complexity.

Replaying tool calls is especially dangerous when they produce external side effects.

For a Python-first model-agnostic kernel, keeping durable execution as an optional capability is a reasonable architectural choice: the kernel can enforce run identity and tool policy while a persistence extension manages journals and recovery. 

# Part 17 — Connecting Weeks 1–6

This module connects directly to the security architecture we developed in Module 1 and the agent execution model from earlier weeks.

| Earlier learning             | Reliability connection                                            |
| ---------------------------- | ----------------------------------------------------------------- |
| Week 1 — Messages API        | Distinguish stop reasons from provider errors                     |
| Week 1 — Streaming           | A stream can fail after the initial HTTP response                 |
| Week 2 — Agent lifecycle     | Execution may be interrupted between any two steps                |
| Week 2 — Planning            | Explicit task dependencies support partial recovery               |
| Week 3 — MCP                 | Integration errors require clear tool-result semantics            |
| Week 3 — Tool security       | Authorization must be revalidated before protected actions        |
| Week 4 — Agent SDK sessions  | Conversation continuation is separate from business recovery      |
| Week 4 — Subagents           | Parallel work requires ownership and concurrency limits           |
| Week 5 — Context engineering | Recovery must preserve relevant evidence and constraints          |
| Week 5 — Memory              | Historical summaries aren't authoritative operation records       |
| Week 5 — Evaluation          | Fault injection establishes actual recovery guarantees            |
| Week 6, Module 1 — Security  | Retried and recovered actions still require trusted authorization |

## 17.1 The unified architecture

```mermaid
flowchart TD
    GOAL["Authorized User Goal"] --> RC["Run Controller"]
    RC --> MODEL["Task / Context / Model Execution"]
    MODEL --> PROP["Proposed Tool Operation"]
    PROP --> AUTH{"Trusted Authorization Gate"}
    
    AUTH -- Authorized --> JOUR[("Durable Operation Journal<br/><i>(PREPARED status)</i>")]
    JOUR --> EXEC["External Executor"]
    EXEC --> BIZ["Business Service / API"]
    
    BIZ --> RECV{"Result received normally?"}
    
    RECV -- Yes --> COMMIT["Verify & Commit Outcome in Journal"]
    RECV -- No --> UNK["Mark OUTCOME_UNKNOWN"]
    
    UNK --> RECON["Reconciliation Worker"]
    RECON -. Status probe .-> BIZ
    RECON --> COMMIT
    
    COMMIT --> VAL["Independent Task Acceptance Validator"]
    VAL --> RESP["Final Response to User"]

```

There are two important loops in this design.

The agent loop determines what work to do next.

The recovery loop determines what has actually happened and whether another operation is safe.

The second loop must not depend on the model guessing.

# Module 2 — Knowledge consolidation

## Twelve architectural principles to retain

1. Classify failures before handling them. Provider, tool, infrastructure, policy, and business failures require different responses.
2. A timeout doesn't prove failure. The destination may have committed before the response was lost.
3. Separate unknown outcomes from confirmed failures. Don't collapse both into a boolean.
4. Retry only when safe. Use bounded attempts, backoff, jitter, and remaining deadlines.
5. Understand SDK retry behavior. Avoid multiplying retries across application, SDK, and tool layers.
6. Use stable operation IDs and idempotency keys. Retry the same logical operation, not a newly invented one.
7. Persist state before consequential dispatch. A crash should not erase operation identity.
8. Reconcile uncertain effects against authoritative systems. Model history isn't proof of external success.
9. Use circuit breakers and backpressure. Protect failing dependencies and bounded execution capacity.
10. Recover business state before resuming model action. Prevent duplicate or conflicting operations.
11. Fence stale workers. A previous execution owner must not overwrite a newer owner's state.
12. Test crash boundaries deliberately. Reliable recovery must be demonstrated with fault injection and verified outcomes.

## Official references

- [Claude API — Error handling and typed exceptions](https://platform.claude.com/docs/en/api/errors)
- [Claude API — Rate limits, Retry-After and spend caps](https://platform.claude.com/docs/en/api/rate-limits)
- [Claude — Stop reasons and continuation](https://platform.claude.com/docs/en/build-with-claude/handling-stop-reasons)
- [Claude Python SDK — Retries and error handling](https://platform.claude.com/docs/en/api/sdks/python)
- [Agent SDK — Session continuation and resumption](https://code.claude.com/docs/en/agent-sdk/sessions)
- [Agent SDK — External session persistence](https://code.claude.com/docs/en/agent-sdk/session-storage)
- [MCP 2026-07-28 — Stateless requests and task extensions](https://blog.modelcontextprotocol.io/posts/2026-07-28
