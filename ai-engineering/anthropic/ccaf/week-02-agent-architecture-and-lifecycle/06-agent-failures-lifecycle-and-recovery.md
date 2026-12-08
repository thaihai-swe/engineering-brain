---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Agent Failures, Lifecycle & Recovery

**CLAUDE ARCHITECT · WEEK 2 · MODULE 6**  
*State Machines · Durable Execution · Idempotency · Fault Tolerance*

---

In Week 2, we progressed from understanding what an agent is to designing its execution loop, tool protocol, planning system, and multi-agent coordination.

Now we reach one of the most important challenges in production agent engineering:

> **What happens when an agent fails halfway through its work?**

Imagine an agent investigating a production incident: it creates a support ticket, requests an approval, restarts a server, and begins writing a summary. Then the host machine crashes or times out.

When the service restarts, should it re-run the entire plan? Repeat the last tool? Ask Claude to guess what happened?

> [!IMPORTANT]
> **Core Architectural Principle:**  
> Recovery is not simply re-running an agent. Recovery is **reconstructing trusted execution state** and continuing only operations that are provably safe and idempotent.

## Learning Objectives

By the end of this module, you should understand:

1. Why agent execution failures differ from simple deterministic function retries.
2. The complete fault-tolerant agent lifecycle state machine.
3. Classifying failures: model outcomes, transport errors, tool errors, and state drift.
4. When retries are safe, dangerous, or require external reconciliation.
5. The role of idempotency keys in protecting external side effects.
6. Implementing durable checkpoints and operation journals in Python.
7. Recovering after crashes without creating duplicate side effects.
8. The difference between cancellation, termination, and compensating rollbacks.
9. Testing recovery through fault-injection unit tests.

---

# Part 1 — Why Agent Failures Are Different

## 1.1 The Side-Effect Problem

In a read-only script, a failure can simply trigger a rerun:
`def calculate_metrics(data): return summarize(data)`

In an agent, actions modify the outside world:

```mermaid
flowchart TD
    Step1["1. Investigate incident"] --> Step2["2. Create support ticket (External DB)"]
    Step2 --> Step3["3. Request manager approval"]
    Step3 --> Step4["4. Restart application server (Side Effect)"]
    Step4 --> Step5["5. Verify server health"]
    Step5 --> Step6["6. Synthesize incident report"]

```

If the agent crashes at Step 5 and the system blindly restarts from Step 1:
- A **duplicate support ticket** is created.
- The server is **restarted a second time**, causing downtime!

## 1.2 The Three Types of Progress

```mermaid
flowchart LR
    M["Model Progress<br/><i>Claude emitted a tool_use block</i>"]
    R["Runtime Progress<br/><i>Tool result saved in memory</i>"]
    B["Business Progress<br/><i>External API committed database mutation</i>"]

    M -.-> R -.-> B

```

During a network drop or crash, these three states become decoupled. The business system may have committed the mutation, while the runtime crashed before receiving confirmation.

## 1.3 Failure Points Across the Agent Lifecycle

```mermaid
flowchart TD
    Goal["Receive Goal"] --> Ctx["Build Context"]
    Ctx --> Call["Call Claude API"]
    
    Call -->|"Fail: 429/529 Overload"| HandleAPI["Retry with Backoff"]
    Call -->|"stop_reason: tool_use"| Auth["Authorize Tool"]
    
    Auth -->|"Denied"| Deny["is_error: true Result"]
    Auth -->|"Allowed"| Submit["Submit External Operation"]
    
    Submit -->|"Crash / Timeout"| Uncertain["State: UNCERTAIN<br/>(Reconciliation Required)"]
    Submit -->|"Success"| Rec["Record Observation in DB"]
    
    Rec --> Call
    Call -->|"stop_reason: end_turn"| Val["Validate Business Outcome"]
    Val --> Done["Commit Completed Run"]

    Uncertain --> RecCtrl["Recovery Controller<br/>Query External System by Idempotency Key"]

```

---

# Part 2 — Comprehensive Failure Taxonomy

| Failure Category | Concrete Example | Correct Handling Strategy |
| :--- | :--- | :--- |
| **Model Truncation** | `stop_reason == 'max_tokens'` | Incomplete JSON; retry generation with higher `max_tokens` |
| **Model Context Exceeded** | `model_context_window_exceeded` | Evict old messages or summarize history before continuing |
| **Model Refusal** | `stop_reason == 'refusal'` | Policy refusal; trigger fallback policy; do not blindly retry |
| **Transient Transport** | HTTP 429 (rate limit), 529 (overloaded) | Bounded exponential backoff honoring `Retry-After` headers |
| **Non-Transient HTTP** | HTTP 400 (malformed schema), 401 (auth) | Halt execution; surface error to operator |
| **Tool Parameter Error** | Schema validation failure | Return `is_error: true` tool_result; allow model to correct |
| **Tool Permission Denied**| Caller lacks document scope | Return `is_error: true` tool_result; log security event |
| **Tool Execution Timeout**| External payment API times out | **Mark status 'uncertain'; reconcile via idempotency key** |
| **Process Crash** | Worker node killed by OOM killer | Reconstruct state from durable journal; fence old worker |

---

# Part 3 — The Ambiguous Timeout Problem

The most dangerous failure in agent architecture is the **ambiguous timeout**:

```mermaid
sequenceDiagram
    autonumber
    participant Runtime as Agent Runtime
    participant Journal as Durable Operation Ledger
    participant Service as External Ticketing Service

    Note over Runtime,Service: Timeout does NOT prove failure!
    Runtime->>Journal: 1. Record operation op-100 as 'pending' (key: 'run-1:ticket-1')
    Runtime->>Service: 2. POST /tickets (idempotency_key: 'run-1:ticket-1')
    Service->>Service: 3. Commit Ticket T-100 to Database
    Service--xRuntime: 4. Network dropped! Connection times out.
    
    Runtime->>Journal: 5. Record status: 'uncertain' (DO NOT RETRY BLINDLY)
    
    Note over Runtime,Service: Reconciliation Phase
    Runtime->>Service: 6. GET /tickets?idempotency_key=run-1:ticket-1
    Service-->>Runtime: 7. Returns existing Ticket T-100
    Runtime->>Journal: 8. Mark operation 'completed' with ticket_id=T-100
    Runtime->>Runtime: 9. Safe to proceed to next turn!

```

---

# Part 4 — The Complete Fault-Tolerant State Machine

```mermaid
stateDiagram-v2
    [*] --> Created: Intake Task
    Created --> Ready: Context & Budget Locked
    Ready --> ModelRunning: POST /v1/messages
    
    ModelRunning --> ToolPending: stop_reason = 'tool_use'
    ToolPending --> ToolExecuting: Policy Passed & Idempotency Key Registered
    ToolPending --> Suspended: Awaiting Human Approval
    
    Suspended --> ToolExecuting: Approved
    Suspended --> Canceled: Rejected by Approver
    
    ToolExecuting --> ObservationRecorded: Tool Succeeded
    ToolExecuting --> Uncertain: Operation Timed Out / Network Drop
    
    Uncertain --> ToolExecuting: Reconciled & Retry Allowed
    Uncertain --> ObservationRecorded: Reconciled & Confirmed Done
    
    ObservationRecorded --> ModelRunning: Next Turn
    ModelRunning --> Completed: stop_reason = 'end_turn' & Validated
    
    ModelRunning --> Failed: Unrecoverable Error
    ToolExecuting --> Failed: Fatal Policy Breach
    
    Completed --> [*]
    Failed --> [*]
    Canceled --> [*]

```

---

# Part 5 — Python Implementation: Durable Ledger & Reconciliation

Here is a runnable implementation demonstrating durable operation tracking, crash simulation, idempotency enforcement, and safe reconciliation:

```python
import json
import sqlite3
import uuid
from contextlib import contextmanager
from dataclasses import dataclass
from enum import Enum
from typing import Any, Dict, Optional

RUNTIME_DB = "agent_runtime.db"
EXTERNAL_SERVICE_DB = "external_tickets.db"

@contextmanager
def db_transaction(db_name: str):
    conn = sqlite3.connect(db_name, timeout=30.0, isolation_level=None)
    conn.execute("PRAGMA foreign_keys = ON")
    try:
        conn.execute("BEGIN IMMEDIATE")
        yield conn
        conn.commit()
    except Exception:
        conn.rollback()
        raise
    finally:
        conn.close()

def initialize():
    with db_transaction(RUNTIME_DB) as conn:
        conn.executescript("""
            CREATE TABLE IF NOT EXISTS operations (
                operation_id TEXT PRIMARY KEY,
                run_id TEXT NOT NULL,
                tool_name TEXT NOT NULL,
                idempotency_key TEXT NOT NULL UNIQUE,
                status TEXT NOT NULL,
                payload_json TEXT NOT NULL,
                result_json TEXT
            );
        """)

    with db_transaction(EXTERNAL_SERVICE_DB) as conn:
        conn.executescript("""
            CREATE TABLE IF NOT EXISTS external_tickets (
                ticket_id TEXT PRIMARY KEY,
                idempotency_key TEXT NOT NULL UNIQUE,
                title TEXT NOT NULL
            );
        """)

# Simulated External Service with Native Idempotency
def external_ticket_service(idempotency_key: str, title: str) -> Dict[str, Any]:
    with db_transaction(EXTERNAL_SERVICE_DB) as conn:
        existing = conn.execute(
            "SELECT ticket_id, title FROM external_tickets WHERE idempotency_key = ?",
            (idempotency_key,)
        ).fetchone()

        if existing:
            return {"ticket_id": existing[0], "title": existing[1], "deduplicated": True}

        new_ticket_id = f"TICK-{uuid.uuid4().hex[:6].upper()}"
        conn.execute(
            "INSERT INTO external_tickets (ticket_id, idempotency_key, title) VALUES (?, ?, ?)",
            (new_ticket_id, idempotency_key, title)
        )
        return {"ticket_id": new_ticket_id, "title": title, "deduplicated": False}

# Recovery Engine & Dispatcher
class SimulatedCrashException(Exception):
    pass

def register_operation(run_id: str, op_id: str, key: str, tool_name: str, args: dict):
    with db_transaction(RUNTIME_DB) as conn:
        conn.execute(
            """INSERT INTO operations (operation_id, run_id, tool_name, idempotency_key, status, payload_json)
               VALUES (?, ?, ?, ?, 'pending', ?)""",
            (op_id, run_id, tool_name, key, json.dumps(args))
        )

def execute_with_crash_simulation(op_id: str, key: str, title: str, simulate_crash: bool = False):
    # Step 1: External service commits
    result = external_ticket_service(key, title)

    # Simulated crash right after external service commits!
    if simulate_crash:
        raise SimulatedCrashException("Simulated process crash after external commit!")

    # Step 2: Record success in runtime journal
    with db_transaction(RUNTIME_DB) as conn:
        conn.execute(
            "UPDATE operations SET status = 'completed', result_json = ? WHERE operation_id = ?",
            (json.dumps(result), op_id)
        )
    return result

def reconcile_uncertain_operation(op_id: str) -> Dict[str, Any]:
    """Reconciles an operation left in 'pending' or 'uncertain' state."""
    with sqlite3.connect(RUNTIME_DB) as conn:
        row = conn.execute(
            "SELECT idempotency_key, status, payload_json, result_json FROM operations WHERE operation_id = ?",
            (op_id,)
        ).fetchone()

    if not row:
        raise ValueError("Operation not found")

    key, status, payload_str, result_str = row
    if status == "completed":
        return json.loads(result_str)

    # Query external service using stable idempotency key
    with sqlite3.connect(EXTERNAL_SERVICE_DB) as conn:
        ext_row = conn.execute(
            "SELECT ticket_id, title FROM external_tickets WHERE idempotency_key = ?",
            (key,)
        ).fetchone()

    if ext_row:
        # Reconciled: operation succeeded on external service!
        reconciled_result = {"ticket_id": ext_row[0], "title": ext_row[1], "reconciled": True}
        with db_transaction(RUNTIME_DB) as conn:
            conn.execute(
                "UPDATE operations SET status = 'completed', result_json = ? WHERE operation_id = ?",
                (json.dumps(reconciled_result), op_id)
            )
        return reconciled_result
    else:
        # Reconciled: operation never reached external service; safe to re-dispatch
        payload = json.loads(payload_str)
        return execute_with_crash_simulation(op_id, key, payload["title"], simulate_crash=False)

# Unit Test Verifying Crash Recovery
def test_crash_and_safe_recovery():
    initialize()
    run_id = "run-001"
    op_id = "op-999"
    key = "run-001:ticket:prod-outage"
    title = "Production Database Degradation"

    # 1. Register intent
    register_operation(run_id, op_id, key, "create_ticket", {"title": title})

    # 2. Simulate execution with mid-flight crash
    try:
        execute_with_crash_simulation(op_id, key, title, simulate_crash=True)
    except SimulatedCrashException:
        print("[System Crash Occurred as Expected]")

    # 3. Verify status in runtime DB is still 'pending'
    with sqlite3.connect(RUNTIME_DB) as conn:
        status = conn.execute("SELECT status FROM operations WHERE operation_id = ?", (op_id,)).fetchone()[0]
        assert status == "pending"

    # 4. Perform Recovery & Reconciliation
    result = reconcile_uncertain_operation(op_id)
    print("Reconciled Result:", result)
    assert result["reconciled"] is True

    # 5. Assert only ONE ticket was created in the external database!
    with sqlite3.connect(EXTERNAL_SERVICE_DB) as conn:
        count = conn.execute("SELECT COUNT(*) FROM external_tickets WHERE idempotency_key = ?", (key,)).fetchone()[0]
        assert count == 1
        print("Verified: Exactly one external ticket exists (Zero duplication)!")

if __name__ == "__main__":
    test_crash_and_safe_recovery()

```

---

# Part 6 — Cancellation vs Rollback

| Dimension | Cancellation | Rollback |
| :--- | :--- | :--- |
| **Meaning** | Halting future execution immediately | Reverting previously committed changes |
| **External State**| Unchanged; committed side effects remain | Requires explicitly defined compensating actions |
| **In-Flight Calls**| Aborted via `asyncio` or network reset | Reconciled before compensation |
| **Example** | Stopping an agent during investigation | Deleting a ticket or triggering a refund API |

> [!WARNING]
> Canceling an agent does not undo side effects already committed to databases or third-party APIs. A robust system designs explicit compensating transactions (e.g. Sagas) for reversible tools.

---

# Module 6 — Knowledge Consolidation

## Ten Principles to Retain

1. **Agent recovery is distributed systems engineering:** Re-running code blindly duplicates side effects.
2. **Three levels of progress:** Model progress $\neq$ Runtime progress $\neq$ Business progress.
3. **Timeouts do not imply failure:** A timeout is an ambiguous state requiring reconciliation.
4. **Idempotency keys are mandatory for side effects:** Pass durable keys to external APIs.
5. **Durable journals prevent state amnesia:** Log intent before dispatching external operations.
6. **Classify errors before retrying:** Do not retry 400s or permission denials.
7. **Reconciliation precedes retry:** Verify external status using operation IDs upon recovery.
8. **Cancellation is not rollback:** Stopping an agent does not undo committed actions.
9. **Compensating transactions handle rollbacks:** Design explicit reverse operations for mutable actions.
10. **Test recovery via fault injection:** Verify crash resilience with simulated mid-flight failures.

## Official Documentation References

- [API Error Codes & Retry Guidance](https://platform.claude.com/docs/en/api/errors)
- [Handling Tool Calls & Errors](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [How Tool Use Works](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Building Effective Agents](https://www.anthropic.com/engineering/building-effective-agents)
