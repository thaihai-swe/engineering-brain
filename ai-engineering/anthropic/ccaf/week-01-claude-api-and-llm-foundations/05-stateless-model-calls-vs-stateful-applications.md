---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

# Stateless Model Calls vs Stateful Applications

**CLAUDE ARCHITECT · WEEK 1 · MODULE 5**  
*Session Architecture · Persistence · Concurrency · Recovery*

---

In Module 4, we learned that Claude's generation lifecycle and your application's execution lifecycle are different things.

Now we address one of the central architectural questions in AI engineering:

> If the model itself does not maintain durable state, how do you build an AI application that remembers conversations, manages workflows, executes tools safely, and recovers from crashes?

The answer is to treat Claude as an inference component inside a stateful software system, rather than mistaking the model for the system itself.

> [!IMPORTANT]
> **Core Architectural Principle:**  
> Claude generates responses conditioned solely on the context provided to it. Your application owns the authoritative state, persistence, consistency, and lifecycle of the entire workflow.

## Learning Objectives

By the end of this module, you should understand:

1. The distinction between stateless model calls and stateful applications.
2. The six categories of state: conversation, session, execution, business, long-term memory, and operational state.
3. How to reliably persist and reconstruct Claude message histories.
4. Relational data modeling for sessions, messages, and runs.
5. Why concurrent requests create correctness problems (lost updates, race conditions).
6. How optimistic concurrency control and session serialization work.
7. Designing idempotent requests and side-effecting tool executions.
8. Crash recovery without duplicating external operations.
9. End-to-end implementation with Python and SQLite.

---

# Part 1 — What Does Stateless Actually Mean?

## 1.1 A Stateless Model Call

Consider this request:

```python
response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=1024,
    messages=[{"role": "user", "content": "My project uses Python."}],
)

```

Now consider a subsequent independent request:

```python
response = client.messages.create(
    model="claude-sonnet-5-5",
    max_tokens=1024,
    messages=[{"role": "user", "content": "Which language does my project use?"}],
)

```

In the standard Messages API, Claude is not automatically given the first request. The model will not know the answer.

Stateless does not mean Claude cannot process multi-turn conversations. It means that the API endpoint retains no conversational memory between independent HTTP requests unless explicitly provided.

## 1.2 Stateless Inference Surrounded by Stateful Architecture

```mermaid
flowchart TD
    User["User / Client Request"] --> App["Stateful Application Backend<br/><i>Session management · History retrieval · Tool policy · Workflow state</i>"]
    App <--> DB[("Persistent Store (DB)<br/><i>Sessions · Messages · Runs · Operations</i>")]
    App -->|"Assembled Context (Prompt + History)"| Claude["Claude Messages API<br/><i>Stateless Inference</i>"]
    Claude -->|"Assistant Response & Stop Reason"| App
    App -->|"Processed & Validated Outcome"| User

```

- **The Application** provides continuity, coordination, and business policies.
- **The Database** retains authoritative historical records.
- **The Model** provides language understanding, reasoning, and generation over supplied context.

---

# Part 2 — The Six Categories of State

A common architectural mistake is lumping all persistent data under the vague term "memory." Software engineering requires precise separation of concerns:

| State Category | Purpose | Example |
| :--- | :--- | :--- |
| **Conversation State** | Preserves raw interaction history | Ordered list of `user` and `assistant` message blocks |
| **Session State** | Identifies and scopes the active interaction container | `session_id`, `owner_id`, `version`, `created_at` |
| **Execution State** | Tracks active workflow progress | `running`, `waiting_for_tool`, `completed`, `failed` |
| **Business State** | Authoritative domain data | Account balances, committed invoices, order status |
| **Long-Term Memory** | Distilled knowledge across sessions | User preferences, company policies, domain entity facts |
| **Operational State** | Observability, auditability, and metrics | Request IDs, latencies, token consumption, error traces |

```mermaid
flowchart TD
    Session["Session: sess_123<br/><i>(Session State)</i>"]
    History["Conversation History<br/><i>(Conversation State)</i>"]
    Run["Run: run_456<br/><i>(Execution State)</i>"]
    Tool["execute_transfer()<br/><i>(Business State)</i>"]
    Logs["Trace: span_789<br/><i>(Operational State)</i>"]

    Session --> History
    Session --> Run
    Run --> Tool
    Run -.-> Logs

```

> [!WARNING]
> **Model Text ≠ Business Truth:**  
> If Claude says *"Your order has been canceled,"* this is a conversational statement, not business truth. The order is canceled only when your backend database transaction commits.

---

# Part 3 — State Hierarchy & Identifiers

To prevent ambiguity, separate your system's identifiers:

| Identifier | Scope | Purpose |
| :--- | :--- | :--- |
| `session_id` | Multi-turn conversation container | Groups a coherent user chat history |
| `run_id` | Single execution workflow | Groups one or more model calls and tool executions |
| `message_id` | Single stored message | Uniquely references a stored protocol message |
| `operation_id` | Single tool execution | Identifies an external side effect |
| `idempotency_key`| Client request deduplication | Prevents duplicate execution on client network retries |

```mermaid
flowchart TD
    subgraph SessionScope["Session: sess_101"]
        direction TB
        R1["Run 1: Direct Prompt & Reply"]
        R2["Run 2: Multi-step Tool Cycle"]
        
        R1 --> M1["Model Call 1"]
        R2 --> M2["Model Call 2 (tool_use)"]
        M2 --> Op1["Tool Operation: get_balance()"]
        Op1 --> M3["Model Call 3 (end_turn)"]
    end

```

---

# Part 4 — Reconstructing Conversation History

```mermaid
sequenceDiagram
    autonumber
    actor User as User
    participant App as Application Backend
    participant DB as Durable Database
    participant Claude as Claude Messages API

    Note over User,Claude: Turn 1
    User->>App: "My application uses PostgreSQL."
    App->>DB: INSERT INTO messages (pos 1, 'user', text)
    App->>Claude: POST /v1/messages [Turn 1 User]
    Claude-->>App: "Understood." (stop_reason: "end_turn")
    App->>DB: INSERT INTO messages (pos 2, 'assistant', text)
    App-->>User: "Understood."

    Note over User,Claude: Turn 2 (Stateless History Reconstructed)
    User->>App: "Which database did I mention earlier?"
    App->>DB: SELECT * FROM messages WHERE session_id=? ORDER BY pos
    DB-->>App: [pos 1: User, pos 2: Assistant]
    App->>DB: INSERT INTO messages (pos 3, 'user', text)
    App->>Claude: POST /v1/messages [pos 1, pos 2, pos 3]
    Claude-->>App: "You mentioned PostgreSQL."
    App->>DB: INSERT INTO messages (pos 4, 'assistant', text)
    App-->>User: "You mentioned PostgreSQL."

```

---

# Part 5 — Relational Data Modeling

```mermaid
erDiagram
    SESSIONS ||--o{ MESSAGES : contains
    SESSIONS ||--o{ RUNS : tracks

    SESSIONS {
        text session_id PK
        text owner_id
        int version
        text status
        text active_run_id
    }

    MESSAGES {
        text message_id PK
        text session_id FK
        int position
        text role
        text content_json
    }

    RUNS {
        text run_id PK
        text session_id FK
        text request_key
        text status
        int base_version
        text user_content_json
        text result_json
    }

```

### Relational Schema (SQLite / PostgreSQL)

```sql
CREATE TABLE sessions (
    session_id TEXT PRIMARY KEY,
    owner_id TEXT NOT NULL,
    version INTEGER NOT NULL DEFAULT 0,
    status TEXT NOT NULL DEFAULT 'active',
    active_run_id TEXT
);

CREATE TABLE messages (
    message_id TEXT PRIMARY KEY,
    session_id TEXT NOT NULL,
    position INTEGER NOT NULL,
    role TEXT NOT NULL,
    content_json TEXT NOT NULL,
    UNIQUE(session_id, position),
    FOREIGN KEY (session_id) REFERENCES sessions(session_id)
);

CREATE TABLE runs (
    run_id TEXT PRIMARY KEY,
    session_id TEXT NOT NULL,
    request_key TEXT NOT NULL,
    status TEXT NOT NULL,
    base_version INTEGER NOT NULL,
    user_content_json TEXT NOT NULL,
    result_json TEXT,
    UNIQUE(session_id, request_key),
    FOREIGN KEY (session_id) REFERENCES sessions(session_id)
);

```

---

# Part 6 — Concurrency Control & The Lost-Update Problem

When two browser tabs or workers submit messages to the same session simultaneously:

```mermaid
sequenceDiagram
    autonumber
    actor WorkerA as Worker A
    actor WorkerB as Worker B
    participant DB as Shared Database (Session v5)

    WorkerA->>DB: Read session history (version=5)
    WorkerB->>DB: Read session history (version=5)

    WorkerA->>WorkerA: Calls Claude with prompt A
    WorkerB->>WorkerB: Calls Claude with prompt B

    WorkerA->>DB: UPDATE sessions SET version=6 WHERE version=5 (SUCCESS)
    WorkerB->>DB: UPDATE sessions SET version=6 WHERE version=5 (CONFLICT - 0 rows affected)
    Note over WorkerB,DB: Optimistic Concurrency Control rejects Worker B's stale write!

```

## 6.1 Concurrency Strategies

| Strategy | Mechanism | Best Used When |
| :--- | :--- | :--- |
| **Optimistic Concurrency Control (OCC)** | Version counter checking on commit | Low contention; parallel turns are rare |
| **Session Serialization (Pessimistic Lock)** | `active_run_id` mutex locks the session | Interactive chat; strict sequential ordering required |
| **Conversation Branching** | Fork message tree into child paths | Creative workflows; exploring multiple code alternatives |

---

# Part 7 — Complete Python & SQLite Implementation

Here is a fully runnable, thread-safe session management service featuring durable storage, optimistic locking, idempotent reservations, and atomic multi-turn commits:

```python
import json
import sqlite3
import uuid
from contextlib import contextmanager
from typing import Any, Dict, List, Optional
import anthropic

DB_PATH = "claude_sessions.db"
MODEL = "claude-sonnet-5-5"

@contextmanager
def transaction():
    conn = sqlite3.connect(DB_PATH, timeout=30.0, isolation_level=None)
    conn.execute("PRAGMA foreign_keys = ON")
    conn.execute("PRAGMA busy_timeout = 30000")
    try:
        conn.execute("BEGIN IMMEDIATE")
        yield conn
        conn.commit()
    except Exception:
        conn.rollback()
        raise
    finally:
        conn.close()

def initialize_database():
    with transaction() as conn:
        conn.executescript("""
            CREATE TABLE IF NOT EXISTS sessions (
                session_id TEXT PRIMARY KEY,
                owner_id TEXT NOT NULL,
                version INTEGER NOT NULL DEFAULT 0,
                status TEXT NOT NULL DEFAULT 'active',
                active_run_id TEXT
            );

            CREATE TABLE IF NOT EXISTS messages (
                message_id TEXT PRIMARY KEY,
                session_id TEXT NOT NULL,
                position INTEGER NOT NULL,
                role TEXT NOT NULL,
                content_json TEXT NOT NULL,
                UNIQUE(session_id, position),
                FOREIGN KEY (session_id) REFERENCES sessions(session_id)
            );

            CREATE TABLE IF NOT EXISTS runs (
                run_id TEXT PRIMARY KEY,
                session_id TEXT NOT NULL,
                request_key TEXT NOT NULL,
                status TEXT NOT NULL,
                base_version INTEGER NOT NULL,
                user_content_json TEXT NOT NULL,
                result_json TEXT,
                UNIQUE(session_id, request_key),
                FOREIGN KEY (session_id) REFERENCES sessions(session_id)
            );
        """)

def create_session(owner_id: str) -> str:
    session_id = f"sess_{uuid.uuid4().hex[:12]}"
    with transaction() as conn:
        conn.execute(
            "INSERT INTO sessions (session_id, owner_id) VALUES (?, ?)",
            (session_id, owner_id)
        )
    return session_id

def reserve_run(session_id: str, owner_id: str, request_key: str, user_text: str) -> Dict[str, Any]:
    with transaction() as conn:
        # 1. Idempotency check
        existing = conn.execute(
            "SELECT run_id, status, user_content_json, result_json FROM runs WHERE session_id = ? AND request_key = ?",
            (session_id, request_key)
        ).fetchone()

        if existing:
            run_id, status, stored_user, result = existing
            if json.loads(stored_user) != user_text:
                raise ValueError("Idempotency key reused for different input!")
            return {
                "run_id": run_id,
                "status": status,
                "result": json.loads(result) if result else None,
                "new": False,
            }

        # 2. Session verification & Lock
        session = conn.execute(
            "SELECT owner_id, version, status, active_run_id FROM sessions WHERE session_id = ?",
            (session_id,)
        ).fetchone()

        if not session:
            raise ValueError(f"Session {session_id} not found")

        s_owner, version, s_status, active_run = session
        if s_owner != owner_id:
            raise PermissionError("Access denied to session")
        if s_status != "active":
            raise ValueError(f"Session is {s_status}")
        if active_run is not None:
            raise RuntimeError(f"Session is currently locked by active run {active_run}")

        new_run_id = f"run_{uuid.uuid4().hex[:12]}"

        # Lock session
        conn.execute(
            "UPDATE sessions SET active_run_id = ? WHERE session_id = ?",
            (new_run_id, session_id)
        )

        # Create run record
        conn.execute(
            """INSERT INTO runs (run_id, session_id, request_key, status, base_version, user_content_json)
               VALUES (?, ?, ?, 'running', ?, ?)""",
            (new_run_id, session_id, request_key, version, json.dumps(user_text))
        )

        return {"run_id": new_run_id, "status": "running", "result": None, "new": True}

def load_history(session_id: str, owner_id: str) -> List[Dict[str, Any]]:
    with sqlite3.connect(DB_PATH) as conn:
        permitted = conn.execute(
            "SELECT 1 FROM sessions WHERE session_id = ? AND owner_id = ?",
            (session_id, owner_id)
        ).fetchone()
        if not permitted:
            raise PermissionError("Session access denied")

        rows = conn.execute(
            "SELECT role, content_json FROM messages WHERE session_id = ? ORDER BY position ASC",
            (session_id,)
        ).fetchall()

    return [{"role": role, "content": json.loads(content_json)} for role, content_json in rows]

def commit_run(session_id: str, run_id: str, user_text: str, assistant_content: List[Any]):
    with transaction() as conn:
        row = conn.execute(
            """SELECT r.base_version, r.status, s.version, s.active_run_id
               FROM runs r JOIN sessions s ON s.session_id = r.session_id
               WHERE r.run_id = ? AND r.session_id = ?""",
            (run_id, session_id)
        ).fetchone()

        if not row:
            raise ValueError("Run not found")

        base_version, r_status, s_version, active_run = row
        if r_status != "running" or active_run != run_id or base_version != s_version:
            raise RuntimeError("Optimistic concurrency violation: session state changed")

        # Determine next positions
        pos_row = conn.execute(
            "SELECT COALESCE(MAX(position), 0) FROM messages WHERE session_id = ?",
            (session_id,)
        ).fetchone()
        next_pos = pos_row[0] + 1

        # Insert user message
        conn.execute(
            "INSERT INTO messages (message_id, session_id, position, role, content_json) VALUES (?, ?, ?, ?, ?)",
            (f"msg_{uuid.uuid4().hex[:12]}", session_id, next_pos, "user", json.dumps(user_text))
        )

        # Insert assistant message
        conn.execute(
            "INSERT INTO messages (message_id, session_id, position, role, content_json) VALUES (?, ?, ?, ?, ?)",
            (f"msg_{uuid.uuid4().hex[:12]}", session_id, next_pos + 1, "assistant", json.dumps(assistant_content))
        )

        # Update run status
        conn.execute(
            "UPDATE runs SET status = 'completed', result_json = ? WHERE run_id = ?",
            (json.dumps(assistant_content), run_id)
        )

        # Increment session version and release lock
        conn.execute(
            "UPDATE sessions SET version = version + 1, active_run_id = NULL WHERE session_id = ?",
            (session_id,)
        )

# Application Service Orchestrator
class StatefulChatService:
    def __init__(self):
        self.client = anthropic.Anthropic()

    def reply(self, session_id: str, owner_id: str, request_key: str, user_text: str) -> str:
        # Step 1: Reserve run idempotently
        reservation = reserve_run(session_id, owner_id, request_key, user_text)
        if not reservation["new"]:
            if reservation["status"] == "completed":
                # Idempotent response replay
                return reservation["result"][0]["text"]
            raise RuntimeError("Request in progress or in failed state")

        run_id = reservation["run_id"]

        try:
            # Step 2: Load committed message history
            history = load_history(session_id, owner_id)
            messages = history + [{"role": "user", "content": user_text}]

            # Step 3: Stateless Claude API invocation
            response = self.client.messages.create(
                model=MODEL,
                max_tokens=2048,
                messages=messages
            )

            if response.stop_reason != "end_turn":
                raise RuntimeError(f"Unfinished stop reason: {response.stop_reason}")

            serialized_content = [
                {"type": "text", "text": b.text} for b in response.content if b.type == "text"
            ]

            # Step 4: Atomically commit to persistent store
            commit_run(session_id, run_id, user_text, serialized_content)
            return serialized_content[0]["text"]

        except Exception as e:
            # Release lock on failure
            with transaction() as conn:
                conn.execute("UPDATE sessions SET active_run_id = NULL WHERE session_id = ?", (session_id,))
                conn.execute("UPDATE runs SET status = 'failed' WHERE run_id = ?", (run_id,))
            raise e

# Example Demonstration
if __name__ == "__main__":
    initialize_database()
    service = StatefulChatService()
    owner = "developer_alice"
    sess = create_session(owner)

    print("Session created:", sess)
    ans1 = service.reply(sess, owner, "turn-1", "My project uses PostgreSQL.")
    print("Claude:", ans1)

    ans2 = service.reply(sess, owner, "turn-2", "Which database did I choose?")
    print("Claude:", ans2)

```

---

# Part 8 — Recovery & Idempotency for Tool Execution

## 8.1 Safe Side-Effect Execution Pattern

An operation is idempotent if:

$$f(f(x)) = f(x)$$

When an agent executes tools that modify external state (payments, database records, emails), timeouts must not trigger naive retries:

```mermaid
flowchart TD
    Step1["1. Create Durable Operation Identity<br/>(Generate operation_id & idempotency_key)"] --> Step2["2. Validate Caller Authorization & Parameters"]
    Step2 --> Step3["3. Check Status in Local Operation Ledger<br/>(Deduplicate if already submitted)"]
    Step3 --> Step4["4. Dispatch External Call with Idempotency Key"]
    Step4 --> Check{"Outcome Confirmed?"}
    Check -- Yes --> Step5["5. Commit Success State & Return Result"]
    Check -- No / Timeout --> Step6["6. Mark State 'uncertain' & Trigger Reconciliation"]
    Step6 --> Reconcile["Reconcile External Service via operation_id"]

```

## 8.2 Recovery Decision Table

| Durable Evidence | Safe Recovery Action |
| :--- | :--- |
| Run created, no external work started | Reacquire lock and start execution |
| Model request may have been sent | Re-query model only under idempotent request policy |
| Complete model response durably saved | Continue to tool execution step |
| Tool requested but not started | Validate authorization and dispatch |
| Tool dispatch timed out / unknown | **Reconcile with external service; do not blindly retry** |
| Tool confirmed complete | Reuse stored tool result; proceed to next model turn |
| Final turn committed | Return existing saved result to caller |

---

# Part 9 — Complete Production Reference Architecture

```mermaid
flowchart TD
    Client["User Client / Browser"] -->|"1. Request (idempotency_key)"| API["API / Ingress Gateway"]
    API -->|"2. Authenticated Session"| Runtime["Agent Runtime & Session Manager"]

    subgraph Core["Stateful Application Core"]
        Runtime <--> SessionDB[("Session & Run Store<br/>SQLite / PostgreSQL")]
        Runtime --> Context["Context Builder<br/>Compaction & History Assembly"]
        Runtime --> Gate["Tool Policy Gate<br/>Permissions & Approval"]
    end

    Context -->|"Constructed Messages"| Adapter["Claude API Adapter"]
    Adapter <--> Claude["Claude Messages API<br/>Stateless Model Inference"]

    Gate -->|"Authorized Operations"| ExtServices["External Systems<br/>Databases · Microservices · Third-party APIs"]

```

---

# Module 5 — Knowledge Consolidation

## Nine Principles to Retain

1. **Stateless inference ≠ Stateless application:** Your backend owns application continuity.
2. **State requires separation of concerns:** Differentiate session, conversation, execution, and business state.
3. **Model text is not business truth:** An order is canceled when the database commits, not when Claude says so.
4. **Optimistic concurrency protects consistency:** Never allow blind concurrent overwrites to history.
5. **Keep model calls outside database transactions:** Long-running model calls should not hold locks.
6. **Request idempotency ≠ Tool idempotency:** External side effects require distinct idempotency tokens.
7. **Timeouts require reconciliation:** Never assume a timeout implies an operation failed.
8. **Threads are temporary transport helpers:** Provider threads expire; retain authoritative durable history.
9. **Design for failure recovery:** Build state machines that handle partial completions safely.

## Official Documentation References

- [Working with Multi-Turn Messages](https://platform.claude.com/docs/en/build-with-claude/working-with-messages)
- [Message Threads (Beta)](https://platform.claude.com/docs/en/build-with-claude/message-threads)
- [Tool Use Protocols](https://platform.claude.com/docs/en/agents-and-tools/tool-use/how-tool-use-works)
- [Handling Tool Calls](https://platform.claude.com/docs/en/agents-and-tools/tool-use/handle-tool-calls)
- [API Error Codes & Retries](https://platform.claude.com/docs/en/api/errors)
