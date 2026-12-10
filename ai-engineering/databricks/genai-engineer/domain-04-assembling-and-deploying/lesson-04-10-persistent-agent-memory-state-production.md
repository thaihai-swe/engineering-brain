---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 4 — Lesson 4.10: Persistent Agent Memory, State, and Production Recovery**

Deep Dive · Supplemental Lesson · 2026

**Certification:** Databricks Certified Generative AI Engineer Associate\
**Domain:** 4 — Assembling and Deploying Applications (22% of our curriculum's exam weighting)\
**Prerequisite:** Lesson 4.9 — Prompt Registry, Model Registry, and Release Lifecycle\
**Learning mode:** First principles, detailed architecture, Databricks implementation, fictional banking scenarios, design trade-offs, production engineering, and certification reasoning. No knowledge checks.

## **1. Learning objectives**

In previous lessons, we built the Enterprise Banking Knowledge Assistant, connected it to AI Search, Genie, and MCP tools, and established a versioned release lifecycle.

Now we must answer a more difficult question:

**How can an enterprise AI agent retain useful context, resume interrupted work, and recover safely without leaking confidential information or repeating business operations?**

This lesson covers:

1. Stateless versus stateful agents.
2. Conversation history, short-term state, long-term memory, and workflow checkpoints.
3. Context windows, summarization, compaction, and token optimization.
4. Databricks Agent Sessions and Agent Memory, backed by Lakebase.
5. AgentKit SDK, managed memory stores, and memory pipelines.
6. `DurableAgentServer` and its persistent Runtime Store.
7. Checkpointing, replay, recovery, and state-machine design.
8. Idempotent tool execution and duplicate-operation prevention.
9. Authorization, isolation, retention, deletion, and privacy.
10. State schema migration and deployment rollback.
11. MLflow tracing, reliability testing, monitoring, and failure diagnosis.
12. Full banking scenarios and certification exam reasoning.

# **Part I — The fundamentals of agent state**

## **2. What does it mean for an agent to remember?**

Consider an employee using Meridian Bank's internal assistant.

**First message:**

> "I am reviewing dispute CASE-4821."

**Second message:**

> "What is its current status?"

**Third message:**

> "Does it qualify for escalation?"

The second and third messages depend on earlier context.

A completely stateless application sees only the latest message. It does not automatically know that "its" refers to CASE-4821.

A stateful application can retrieve the relevant earlier context and continue the interaction.

However, there is a crucial distinction:

**Remembering what case the employee is discussing is not the same as remembering the case's current status.**

The case ID may remain useful conversation context.

The case status is a changing business fact that should normally be retrieved from the authoritative case-management system whenever freshness matters.

This distinction prevents a major class of banking errors: treating remembered information as current operational truth.

## **3. Four different kinds of state**

Four-layer state architecture

1

**Working context**

What the model sees in the current request

Instructions, retrieved passages, recent messages

2

**Session state**

What persists across turns in one conversation

Case reference, transcript, tool-call history

3

**Long-term memory**

What is useful across separate conversations

Approved reporting preferences, durable user settings

4

**Workflow execution state**

What allows an interrupted operation to recover

Run status, checkpoint, completed operations

These layers are related but should not be collapsed into one unstructured memory store.

| Dimension                              | Working context         | Session state           | Long-term memory              | Workflow state                        |
| -------------------------------------- | ----------------------- | ----------------------- | ----------------------------- | ------------------------------------- |
| Primary scope                          | One model invocation    | One conversation        | Across conversations          | One execution/run                     |
| Main purpose                           | Model reasoning context | Conversation continuity | Durable recall                | Recovery and progress                 |
| Typical duration                       | Invocation lifetime     | Conversation lifetime   | Policy-defined retention      | Until completion and retention expiry |
| Typical content                        | Selected evidence       | Messages, state         | Curated durable facts         | Checkpoints, step status              |
| Source of truth for financial records? | No                      | No                      | No                            | No                                    |
| Main risk                              | Context contamination   | Cross-session leakage   | Stale or inappropriate recall | Duplicate side effects                |

The final row of the table is important: none of these stores should replace an authoritative banking transaction or case database.

## **4. Memory versus retrieval versus persistence**

These concepts are frequently confused.

### **4.1 Memory**

Memory preserves information that may be useful for later interactions.

For example:

> "For my reports, show amounts in SGD and use the Singapore reporting calendar."

This might be an appropriate durable preference for an authorized employee if the application has an approved reason and permission to retain it.

### **4.2 Retrieval**

Retrieval obtains information from an authoritative source.

For example:

> "What is the current exception threshold?"

The answer should come from the current approved policy, not merely from an old conversation.

### **4.3 Persistence**

Persistence means storing information outside a process so that it survives restarts.

A state can be persisted without being a long-term memory.

For example:

```json
{
  "run_id": "RUN-1042",
  "step": "awaiting_case_status",
  "status": "in_progress"
}
```

This is execution state, not a user preference.

### **4.4 Durability**

Durability is the ability to continue or correctly recover operations after interruptions.

Durability requires more than saving a conversation.

An agent must also understand which operations completed and which operations can safely be retried.

The central principle:

\\[ \text{Persistent memory} \neq \text{Durable execution} \\]

A system can have excellent conversational memory but still duplicate an escalation after a crash.

Conversely, a durable background workflow can recover perfectly without remembering any earlier personal preferences.

# **Part II — The current Databricks architecture**

## **5. AgentKit, Agent Sessions, Agent Memory, and Lakebase**

Databricks' current Agent Bricks architecture provides separately managed services for conversations, cross-conversation memory, and durable execution.

As of November 2026:

- **Agent Sessions** provide durable, framework-agnostic session state.
- **Agent Memory** stores facts that can be recalled across conversations.
- **Memory Pipelines** can distill persistent facts from session histories.
- **AgentKit **`DurableAgentServer` tracks and recovers interrupted agent runs.
- **Lakebase** backs the managed session and memory stores.

Databricks documents managed Agent Sessions as Beta, with workspace preview enablement required. These features and their availability should be checked in the target workspace. 

## **6. Full architecture**

Meridian — Stateful banking agent architecture

Logical architecture. The Runtime Store, Session Store, and Memory Store have different responsibilities even when managed by the same platform.

### **6.1 The critical distinction between three stores**

| Store         | What it holds                                      | Which problem it solves                             |
| ------------- | -------------------------------------------------- | --------------------------------------------------- |
| Runtime Store | Invocation records, events, run status and results | Surviving worker restarts and recovering execution  |
| Session Store | Conversation or framework session state            | Continuing a multi-turn conversation                |
| Memory Store  | Curated durable facts associated with an actor     | Recalling useful information in later conversations |

These are not simply three aliases for the same database table.

The Runtime Store is provisioned for `DurableAgentServer` when an agent is deployed through the supported Agent Bricks flow. Session and memory stores are separate managed resources. 

### **6.2 Why Databricks uses Lakebase**

Lakebase provides a managed PostgreSQL-compatible persistence foundation suitable for transactional application state.

It is useful for:

- Session records
- Conversation events
- Memory entries
- Workflow checkpoints
- State updates that require transactional behavior

Delta Lake remains valuable for large-scale analytics and historical evaluation datasets, but is not automatically the ideal primary transactional store for every interactive agent-state update.

**Engineering principle:** Choose persistence technology according to access pattern, consistency requirements, and lifecycle rather than using one database for every kind of data.

# **Part III — Implementing managed sessions and memory**

## **7. Setting up AgentKit**

The AgentKit Python SDK is distributed in the `databricks-agentbricks` package.

The current managed-store examples use:

```bash
pip install --upgrade databricks-agentbricks
```

Then:

```python
from databricks.sdk import WorkspaceClient
from databricks_agentkit import AgentKitClient

client = AgentKitClient(WorkspaceClient())
```

The SDK uses the configured Databricks authentication context.

Managed session and memory APIs require Python 3.10 or later. For new Agent Bricks projects, follow the Python version generated or required by the CLI and framework; do not assume that an older Python environment supports the complete stack. 

## **8. Creating a session store**

A session store holds conversations or other framework-level state.

For the banking assistant:

```python
session_store = client.session_stores.create("meridian-agent-sessions")
```

This is a resource-creation operation. It will fail if a store with that ID already exists.

Subsequent application code should open the existing store rather than recreate it.

### **8.1 Starting a session**

```python
session = session_store.add(
    actor_id="employee-test-017",
    session_id="banking-conversation-001"
)
```

The two identifiers have different meanings.

`actor_id` identifies the owner or subject of the session.

`session_id` identifies this particular conversation.

For a real employee, `actor_id` must be derived from a trusted authenticated identity.

It must never be accepted solely from a model-generated field or an arbitrary client parameter.

### **8.2 Storing conversation turns**

```python
session.append_items([
    {
        "type": "message",
        "role": "user",
        "content": "I am reviewing dispute CASE-4821."
    },
    {
        "type": "message",
        "role": "assistant",
        "content": "I can help review the case within your authorized scope."
    }
])
```

Databricks session items contain JSON-compatible application data. The service does not interpret the contents as banking messages or automatically validate their business semantics.

The application remains responsible for deciding what may be stored. 

### **8.3 Loading a previous conversation**

```python
session = session_store.get("banking-conversation-001")
history = [
    item.data
    for item in session.list_items(order_by="create_time asc")
]
```

Chronological order matters because the assistant must reconstruct the conversation in the original sequence.

A subtle SDK detail: the documented `list_items()` default is newest-first. Request ascending order when rebuilding the transcript.

### **8.4 How the banking agent uses history**

Suppose the employee sends:

> "What is its current status?"

The agent loads the session history and resolves the referent:

```text
"its" → CASE-4821
```

Then it calls the authorized case-status service to retrieve the current state.

The correct processing order is:

```mermaid
flowchart TD
    A["Reload session"] --> B["Resolve current conversational referent"]
    B --> C["Recheck authorization"]
    C --> D["Fetch fresh case status"]
    D --> E["Generate validated answer"]
    E --> F["Persist turn to session store"]
```

Notice that authorization is checked again even though the employee could access the case in an earlier turn.

Permissions may have changed.

## **9. What should be stored in a session?**

The entire conversation does not need to be copied into every model prompt.

There is a difference between **persisting history** and **including history in the context window**.

A useful session may contain:

| Content                       | Storage decision                    |
| ----------------------------- | ----------------------------------- |
| User and assistant messages   | Store according to policy           |
| Tool-call references          | Often useful                        |
| Tool result status            | Useful for recovery                 |
| Case identifiers              | Sensitive; only when justified      |
| Raw customer records          | Avoid unless explicitly necessary   |
| Credentials or access tokens  | Never store in conversation history |
| LLM internal reasoning        | Avoid retaining unnecessarily       |
| Approved conversation summary | Useful for context compression      |

The recommended design is to persist enough information to reconstruct the interaction while controlling how much is supplied to the model.

## **10. Long-term memory**

Session history provides continuity within one conversation.

Long-term memory provides useful recall across distinct conversations.

Suppose an employee consistently prepares management reports using:

- SGD amounts
- Singapore reporting dates
- Tabular summaries
- A particular approved reporting definition

These preferences might be appropriate to remember if permitted by organizational policy.

The agent should not need to rediscover them in every new conversation.

### **10.1 Create a memory store**

```python
memory_store = client.memory_stores.create("meridian-agent-memory")
```

In a subsequent execution:

```python
memory_store = client.memory_stores.get("meridian-agent-memory")
```

### **10.2 Store a durable preference**

```python
memory_store.add(
    actor_id="employee-test-017",
    path="/preferences/reporting.md",
    content=(
        "For internal reports, prefer SGD "
        "amounts and Singapore reporting dates."
    ),
    description="Employee reporting presentation preferences"
)
```

Current Agent Memory entries use `actor_id`, an optional `session_id`, and a `path` to identify and organize memories.

The same path under a different actor or session identifies a different memory entry. 

### **10.3 Retrieve memory in another conversation**

```python
memories = memory_store.search(
    actor_id="employee-test-017",
    query="report formatting preferences",
    limit=5
)
```

The application can examine the search results, validate their applicability, and selectively include relevant memory in the next prompt.

This is different from replaying the entire original conversation.

### **10.4 Updating existing memory**

For SDK versions supporting `put()`:

```python
memory_store.put(
    actor_id="employee-test-017",
    path="/preferences/reporting.md",
    content=(
        "Prefer SGD amounts, Singapore dates, "
        "and concise tabular summaries."
    ),
    description="Approved reporting preferences"
)
```

`add()` fails when an entry at the same identity/path already exists; `put()` supports creating or updating that entry.

Databricks documents `put()` for `databricks-agentbricks` version 0.6.0 and later. 

### **10.5 The most important memory rule**

A memory should be treated as context, not as unquestionable authority.

Suppose a stored preference says:

> "Use the old dispute metric definition."

Later, the bank updates its official metric definition.

The agent must use the current approved definition.

A remembered preference cannot override an authoritative business rule.

# **Part IV — Automatic memory distillation**

## **11. Why not save every message as a memory?**

A long conversation can contain:

- Temporary troubleshooting information
- Incorrect guesses
- Superseded facts
- Sensitive customer details
- Repeated messages
- One-off requests
- Durable user preferences

If everything is saved as long-term memory, the agent accumulates noisy and potentially risky context.

Instead, a memory system should select what remains useful across conversations.

### **11.1 Memory distillation**

Conceptually:

\\[ \text{Conversation history} \xrightarrow{\text{Extract and validate}} \text{Durable memory candidates} \\]

Example:

**Conversation**

> "For this report, use SGD. Actually, for all my future fraud reports, use SGD and Singapore calendar months."

**Appropriate memory candidate**

> "Prefers SGD and Singapore calendar months for fraud reports."

**Do not preserve as a durable fact**

> "CASE-4821 is currently under review."

The case status is transient and should be obtained from the operational system when needed.

## **12. Databricks memory pipelines**

Databricks provides memory pipelines that extract durable facts from session stores and write them to memory stores.

These pipelines maintain per-actor checkpoints so previously processed conversation history does not need to be fully reprocessed on every successful run.

A failed actor can be retried from its checkpoint while other actors continue. 

### **12.1 Pipeline architecture**

**Session Store**

Full conversational history

**Memory pipeline**

Distill useful facts by actor

**Retention and privacy policy**

Filter unsupported or inappropriate memories

**Memory Store**

Durable, searchable actor-specific entries

**Future conversation**

Retrieve only relevant approved memories

Retention and privacy review represent application governance requirements, not a claim that a built-in memory pipeline automatically enforces every banking policy.

### **12.2 Creating a pipeline**

The documented Agent Bricks CLI provides:

```bash
agentbricks memory pipeline create \
  --session-store meridian-agent-sessions \
  --memory-store meridian-agent-memory \
  --instructions \
    "Keep only durable, explicit reporting preferences. Reject transactional facts."
```

A pipeline can then be run:

```bash
agentbricks memory pipeline run <pipeline-id>
```

And inspected:

```bash
agentbricks memory pipeline runs get \
  memory-pipelines/<pipeline-id>/runs/<run-id>
```

This feature requires an appropriate supported CLI version and workspace configuration. Databricks documents memory pipeline CLI support in `databricks-agentbricks` 0.7.0 and later. 

### **12.3 Pipeline scheduling**

Memory pipelines support several trigger patterns.

| Pattern   | Behavior                             | Example use                  |
| --------- | ------------------------------------ | ---------------------------- |
| Manual    | Start an extraction run explicitly   | Controlled review            |
| Scheduled | Run periodically                     | Daily consolidation          |
| Always-on | React to accumulated session updates | More frequent memory refresh |

Always-on processing is not synonymous with instantaneous memory creation.

Databricks documents thresholds and delays before recently written session items are processed.

For a sensitive banking system, the extra freshness gained through always-on extraction should be weighed against privacy review, cost, and the risk of committing short-lived or incorrect details to long-term memory.

# **Part V — Context engineering and token optimization**

## **13. Persistent history should not mean unlimited prompt history**

Suppose the banking assistant has a conversation containing 200 messages.

Feeding all 200 messages into every LLM request can cause:

- Increasing token cost
- Higher latency
- Reduced effective attention to relevant evidence
- More stale assumptions
- Additional sensitive-data exposure
- Context-window overflow

The solution is **selective context construction**.

A sensible prompt can combine:

\\[ C=C\_{\text{instructions}} +C\_{\text{recent turns}} +C\_{\text{summary}} +C\_{\text{relevant memory}} +C\_{\text{fresh evidence}} \\]

Each component should have a purpose.

### **13.1 Illustrative context budget**

Banking assistant — input context budget

System and safety instructions

1,200 tokens

Recent conversation

1,800 tokens

Validated session summary

600 tokens

Relevant long-term memory

300 tokens

Fresh policy/tool evidence

4,000 tokens

**Total illustrative input context**

## **7,900 tokens**

A planning example, not a Databricks-enforced token allocation. The output budget must be accounted for separately.

### **13.2 Recent-message window**

Keep the last few conversational turns relevant to resolving the current query.

Example:

```python
def select_recent_messages(history: list, max_messages: int = 8) -> list:
    return history[-max_messages:]
```

This is a simple count-based strategy.

It is not sufficient when individual messages contain extremely large tool responses, so a real implementation should also use token counting.

### **13.3 Conversation summary**

Older messages can be compressed into an application-validated summary.

Example:

```yaml
conversation_summary:
  current_case_reference: CASE-4821
  user_goal: Review dispute escalation
  policy_jurisdiction: SG
  pending_action: Determine escalation eligibility
  unresolved_questions:
    - Has customer submitted transaction documentation?
```

This is more useful than preserving twenty repetitive messages.

However, the summary must never be treated as proof of a current case status or authorization.

### **13.4 Memory retrieval**

Retrieve only memory relevant to the present request.

An employee asking for a fraud-case status does not necessarily need preferences about quarterly presentation formatting.

### **13.5 Fresh source evidence**

Always prioritize relevant, current authoritative information over historical conversation details.

For example:

```text
Memory: Employee once used threshold SGD 50,000.
Current approved policy: Threshold SGD 75,000.
```

The current approved policy governs the decision.

### **13.6 Prompt caching versus agent memory**

These are different performance mechanisms.

**Prompt caching** can reduce repeated processing of identical or stable prompt prefixes when supported by the inference service.

**Agent memory** preserves useful context across interactions.

A persistent memory store does not automatically make inference prompt caching effective.

Dynamic memory, tool responses, and retrieved documents can change the prompt prefix and affect cache reuse.

A good architecture separates relatively stable instructions from variable contextual material while preserving all required security and applicability checks.

# **Part VI — Durable execution and crash recovery**

## **14. Why a persistent conversation is not enough**

Consider an agent performing a multi-step escalation:

```text
1. Retrieve case status
2. Retrieve policy
3. Evaluate escalation criteria
4. Create escalation draft
5. Return draft identifier
```

Suppose the server crashes after Step 4.

The escalation draft was successfully created, but the agent never returned a response.

When the server restarts, how does it know whether to repeat Step 4?

A session transcript alone may not be sufficient, because the successful external action may not yet have been written into that transcript.

This is the fundamental durable-execution problem.

### **14.1 Worker failure versus request failure**

We must distinguish two situations.

**Worker interruption**

The application process crashes or is replaced.

The operation may have been partially completed.

**Application error**

The agent code explicitly raises an exception due to invalid input, business rules, or another handled error.

These should not necessarily trigger identical retry behavior.

## **15. **`DurableAgentServer`

Databricks AgentKit provides `DurableAgentServer`, which wraps an agent loop in a managed invocation API.

Its documented capabilities include:

- Synchronous invocations
- Streaming
- Background execution
- Stream reconnection
- Persistent run status and events
- Client-generated invocation IDs
- Ordered execution within a session
- Recovery after worker interruption

These capabilities are associated with the supported deployment and Runtime Store configuration. 

### **15.1 Runtime execution architecture**

Durable invocation and recovery

**Client invokes agent**

Unique invocation ID and optional session

**DurableAgentServer**

Create or locate durable invocation

**Runtime Store**

Persist run status, progress events and result

**Agent execution**

Read session state, execute workflow

**Checkpoint-aware recovery**

Resume or safely reconcile after interruption

**Completion**

Store result and return / reconnect

### **15.2 Minimal server implementation**

```python
from databricks_agentkit import (
    DurableAgentServer,
    InvocationContext,
)

app = DurableAgentServer()


async def run_banking_workflow(input_data, session_id):
    # Application-specific workflow.
    # Must implement persistence and authorization.
    return {
        "status": "completed",
        "message": "Demonstration result",
    }


@app.invoke
async def invoke(
    input,
    context: InvocationContext,
) -> dict:
    await context.emit({
        "type": "status",
        "message": "Processing request",
    })
    return await run_banking_workflow(
        input,
        session_id=context.session_id,
    )
```

This example follows the documented AgentKit handler shape, but the banking workflow is intentionally a stub.

The `InvocationContext` exposes useful fields, including:

| Field           | Meaning                                                    |
| --------------- | ---------------------------------------------------------- |
| `invocation_id` | Client-generated invocation identity                       |
| `session_id`    | Associated conversation, if supplied                       |
| `attempt`       | Attempt number                                             |
| `is_recovery`   | Whether this is a replacement recovery attempt             |
| `emit()`        | Persist and stream progress events                         |
| `request_auth`  | Supported request-user credential resolver when configured |

Databricks documents the `@app.invoke` pattern and the invocation context contract. 

### **15.3 Why invocation IDs are important**

Suppose a client sends an invocation and times out before receiving the response.

It retries with the same invocation ID.

The durable server can recognize that the invocation already exists rather than starting an entirely separate run.

This prevents duplicate invocation creation at the server level.

However:

**Invocation-level deduplication is not equivalent to exactly-once execution of external banking operations.**

A recovered execution may still repeat a tool call if application-level checkpoints and side-effect handling are insufficient.

## **16. Recovery handlers**

`DurableAgentServer` uses an explicit recovery handler.

The current documentation states that automatic recovery is disabled if the application does not register one.

For example:

```python
@app.recover
async def recover(
    input,
    context: InvocationContext,
) -> dict:
    if context.attempt > 3:
        raise RuntimeError(
            "Recovery attempt limit exceeded"
        )
    return await resume_banking_workflow(
        original_input=input,
        session_id=context.session_id,
        invocation_id=context.invocation_id,
    )
```

`resume_banking_workflow()` represents our application-specific recovery implementation. It must load checkpoints, inspect prior tool outcomes, and continue safely.

Databricks documents `@app.recover` and notes that recovery attempts are not automatically bounded by a fixed maximum; the application can enforce its own attempt limit. 

### **16.1 What triggers recovery?**

The deployed server uses worker heartbeats to detect interrupted runs.

When a worker stops responding due to a crash, restart, or replacement, the platform can initiate a recovery attempt.

A recovery attempt is not automatically triggered simply because normal application code throws an exception.

### **16.2 What can the recovery handler do?**

Two broad patterns exist.

**Resume from a checkpoint**

Load the latest durable workflow state and continue from a safe step.

**Replay the request**

Run the original request again, but only when replay is safe or the external effects are idempotent.

For banking workflows with state-changing tools, checkpoint-based recovery and explicit reconciliation are generally preferable to unconstrained replay.

### **16.3 Session ordering**

AgentKit documents ordered invocations within the same session.

This can prevent two conversation turns in one session from executing out of order.

But different sessions may still operate concurrently against the same business case.

Therefore, session ordering is not a substitute for transaction-level concurrency control in the case-management system.

# **Part VII — Checkpointing and state machines**

## **17. What is a checkpoint?**

A checkpoint is a durable representation of execution progress.

For Meridian:

```json
{
  "workflow_id": "WF-4821-01",
  "state_version": 2,
  "case_reference": "CASE-4821",
  "step": "draft_creation_pending",
  "policy_reference": "ESCALATION-POLICY-V4",
  "authorization_checked": true
}
```

This is a proposed banking workflow schema, not a built-in Databricks checkpoint format.

A checkpoint allows the application to determine what remains to be done.

### **17.1 State transitions**

Banking escalation state machine

RECEIVED

Request accepted

AUTHORIZED

Employee entitlement verified

EVIDENCE_READY

Current policy and case facts validated

DRAFT_REQUESTED

Idempotent operation submitted

DRAFT_CONFIRMED

External draft identifier verified

COMPLETED

Final response recorded

Invalid transitions, authorization failures, and unrecoverable errors should lead to explicit failure or escalation states.

### **17.2 Why checkpoints must be durable**

If a checkpoint exists only in a Python variable, it disappears when the process crashes.

A useful recovery checkpoint must be stored in a durable system and written at meaningful workflow boundaries.

For example:

- After authorization
- After authoritative evidence is validated
- Before initiating a state-changing operation
- After reconciling its outcome
- At final completion

### **17.3 Checkpoint timing and the dual-write problem**

Consider:

```text
1. Call external case API
2. Save checkpoint
```

A crash between the two steps leaves the checkpoint unaware of a successful external operation.

Reversing the order is not automatically safe:

```text
1. Save "operation completed"
2. Call external API
```

A crash between these steps might incorrectly mark the operation completed when it never happened.

This is a classic distributed consistency problem.

The solution is not merely changing the checkpoint order.

The workflow needs a reliable protocol for external side effects.

## **18. Idempotency and operation reconciliation**

**Idempotency** means that repeating an operation with the same logical identity does not create additional effects beyond the intended result.

For example:

```text
Create escalation draft
    idempotency_key = ESC-4821-20261121
```

The receiving case-management system must treat repeated requests with that key as the same logical operation.

### **18.1 The desired sequence**

```mermaid
flowchart TD
    A["Persist intended operation and idempotency key"] --> B["Call external case service"]
    B --> C["Service enforces idempotency"]
    C --> D["Receive result"]
    D --> E["Persist confirmed outcome"]
    E --> F["Complete workflow step"]
```

If the agent crashes after the service creates the draft, recovery can either repeat the call with the same key or query the prior outcome, depending on the backend API.

### **18.2 Illustrative Python implementation**

```python
import hashlib


def operation_key(workflow_id: str, operation_name: str) -> str:
    raw = f"{workflow_id}:{operation_name}"
    return hashlib.sha256(raw.encode("utf-8")).hexdigest()


def create_draft_safely(
    workflow_id,
    case_id,
    case_service,
    checkpoint_store,
):
    key = operation_key(workflow_id, "create_escalation_draft")
    checkpoint_store.record_intent(
        workflow_id=workflow_id,
        operation="create_escalation_draft",
        idempotency_key=key,
    )
    result = case_service.create_draft(
        case_id=case_id,
        idempotency_key=key,
    )
    checkpoint_store.record_outcome(
        workflow_id=workflow_id,
        operation="create_escalation_draft",
        result=result,
    )
    return result
```

`checkpoint_store` and `case_service` are application-defined interfaces. This code illustrates the orchestration contract, not a full transactional implementation.

The backend must implement durable idempotency enforcement.

### **18.3 Why local deduplication alone is insufficient**

Two agent workers may check their local state simultaneously and both conclude that an operation has not been executed.

If they each call the backend, duplicates can occur.

A robust solution requires atomicity or uniqueness at the appropriate authoritative boundary.

For example:

- A backend idempotency table with a unique key
- A transactional outbox
- A unique business-operation identifier
- An atomic conditional update
- A deduplicating workflow service

The architecture must account for concurrent attempts and uncertainty after network failures.

## **19. Exactly-once versus at-least-once execution**

Distributed systems commonly provide retryable or at-least-once execution behavior.

An operation may run more than once after failure.

The business requirement may nevertheless be that a draft is created **only once**.

This is typically achieved through a combination of retries and idempotent side-effect handling rather than assuming the workflow engine guarantees exactly-once effects across every external service.

| Property                       | Meaning                                                                          |
| ------------------------------ | -------------------------------------------------------------------------------- |
| At-most-once attempt           | Avoids duplicate attempts, but can lose work                                     |
| At-least-once attempt          | Retries work, but can duplicate execution                                        |
| Idempotent business effect     | Repeated attempts preserve one intended effect                                   |
| Exactly-once end-to-end effect | Requires appropriate transactional or deduplication guarantees across boundaries |

For banking, the relevant acceptance condition is usually the actual business outcome, not merely the number of code executions.

A recovered workflow is successful only if the external banking state is correct.

# **Part VIII — Privacy, isolation, and governance**

## **20. The most dangerous memory failure: Cross-user leakage**

Imagine two employees.

**Employee A** is authorized to inspect CASE-4821.

**Employee B** is not.

If the agent stores sensitive details in a shared memory and retrieves them without proper actor isolation, Employee B might receive information from Employee A's conversation.

This is a serious access-control failure.

### **20.1 Memory ownership**

Databricks managed sessions and memory use actor identifiers to organize data.

The application must derive actor identity from authenticated context rather than trusting a user-supplied ID.

A safe memory lookup follows this structure:

```mermaid
flowchart TD
    A["Trusted employee authentication"] --> B["Resolve employee identity"]
    B --> C["Check access to requested session"]
    C --> D["Search permitted memory for that actor"]
    D --> E["Validate retrieved context before use"]
    E --> F["Generate response within user permissions"]
```

An `actor_id` parameter alone should not be treated as sufficient proof that a caller owns the corresponding memory.

Application code must also enforce identity and authorization at its boundaries.

### **20.2 Tenant and role isolation**

Meridian may need to isolate:

- Different users
- Departments
- Jurisdictions
- Business units
- Customers
- Agent service identities

An appropriate isolation design can combine distinct managed stores, trusted actor namespaces, and application-level authorization.

The exact choice depends on how memory is shared.

For example, an organization-wide approved reporting convention might legitimately belong in a shared governed knowledge store.

A confidential case conversation should not be transformed into universally accessible long-term memory.

## **21. What should never become long-term memory?**

The following are poor defaults for durable agent memory in a banking environment:

- Account numbers
- Authentication credentials
- Customer passwords or tokens
- One-time passcodes
- Raw transaction histories
- Confidential investigation notes
- Unverified allegations
- Temporary access permissions
- Current account balances
- Case statuses that can change
- Personal information without an approved retention purpose

Some regulated records must be retained in official systems of record, but that does not mean they should also be placed into a conversational memory service.

### **21.1 Suggested memory classification**

| Memory type                    | Recommended treatment                                                    |
| ------------------------------ | ------------------------------------------------------------------------ |
| Stable presentation preference | Consider retention when justified                                        |
| Approved team convention       | Store in governed team knowledge                                         |
| Authoritative policy           | Retrieve from policy system                                              |
| Current case status            | Query the case system                                                    |
| Employee entitlement           | Re-evaluate from identity/authorization source                           |
| Temporary task state           | Session or checkpoint                                                    |
| Sensitive customer data        | Avoid long-term agent memory unless specifically required and controlled |
| Revoked or corrected fact      | Invalidate or update related memory                                      |

### **21.2 Memory provenance**

For high-assurance applications, it is useful to maintain a separate governance record alongside each memory.

A proposed application-specific metadata structure:

```yaml
memory_governance:
  actor_id: employee-test-017
  path: /preferences/reporting.md
  source: employee_explicit_statement
  verified_at: "2026-11-21T09:00:00Z"
  classification: internal
  purpose: reporting_formatting
```

The built-in memory entry API has its own documented fields. The additional governance structure above is an application design recommendation, not a claim that every field is natively supported as memory-entry metadata.

### **21.3 Memory lifecycle**

Memory needs more than create and search operations.

It also needs:

- Review and correction
- Invalidation
- Deletion
- Retention limits
- Ownership changes
- Audit controls
- Relevance evaluation

A memory pipeline can produce an incorrect or stale distilled fact, so memory governance must account for correction and removal.

## **22. Deletion is not automatically cascading**

Databricks explicitly distinguishes session storage from memory storage.

Deleting a session does not automatically delete memory previously extracted into the separate memory store. 

This matters for:

- Employee departure
- Retention expiration
- Privacy deletion requests
- Incorrect memory correction
- Access changes
- Legal hold procedures

An application deletion workflow must identify the relevant data across every applicable store.

### **22.1 Deletion architecture**

```mermaid
flowchart TD
    A["Authorized deletion request"] --> B["Identify actor and relevant records"]
    B --> C["Review legal retention obligations"]
    C --> D["Delete or restrict sessions"]
    D --> E["Delete applicable memory documents"]
    E --> F["Audit and confirm deletion"]
```

Deleting an Agent Memory entry does not necessarily delete historical traces, source system records, or model outputs that were stored elsewhere.

A full privacy process must consider those systems separately.

# **Part IX — State migration and versioned releases**

## **23. The state compatibility problem**

Suppose Release 2.1 stores this checkpoint:

```json
{
  "state_version": 1,
  "case_id": "CASE-4821",
  "step": "awaiting_review"
}
```

Release 2.2 changes the schema:

```json
{
  "state_version": 2,
  "case_reference": "CASE-4821",
  "workflow_stage": "awaiting_review",
  "approval_jurisdiction": "SG"
}
```

Now imagine a worker crashes while Release 2.1 is running.

The new Release 2.2 worker attempts to recover the old checkpoint.

Without compatibility handling, it may fail because `case_reference` did not exist in the original state.

### **23.1 Schema versioning**

A robust workflow includes an explicit state schema version.

```python
def migrate_checkpoint(state: dict) -> dict:
    version = state.get("state_version", 1)
    if version == 1:
        return {
            "state_version": 2,
            "case_reference": state["case_id"],
            "workflow_stage": state["step"],
            "approval_jurisdiction": None,
        }
    if version == 2:
        return state
    raise ValueError("Unsupported checkpoint version")
```

This is application-level migration logic.

It does not represent a built-in Databricks migration function.

### **23.2 Why **`None`** is preferable to guessing**

The old checkpoint did not record the jurisdiction.

The migration should not infer that the case was in Singapore simply because most employees operate there.

Instead, it should preserve uncertainty and obtain the missing information from an authoritative source where required.

### **23.3 Rollback compatibility**

Suppose Release 2.2 creates checkpoints in schema Version 2.

An emergency rollback deploys Release 2.1.

Can the old code read Version 2?

Not necessarily.

This means rollback planning must consider:

- Forward and backward state compatibility
- In-flight workflows
- Pending tool operations
- Changed authorization rules
- Altered prompt and model behavior
- New or removed tool contracts

For high-risk deployments, consider a controlled strategy for draining, migrating, or explicitly recovering in-flight runs.

## **24. Long-running workflows during redeployment**

A durable execution mechanism may recover a workflow after worker replacement during deployment.

But the application must still handle business compatibility.

For example:

```mermaid
flowchart TD
    A["Run starts on Release 2.1"] --> B["Case authorization validated"]
    B --> C["Release 2.2 deployed"]
    C --> D["Old worker interrupted"]
    D --> E["Recovery attempt begins on new worker"]
    E --> F["Checkpoint and tool compatibility verified"]
    F --> G["Execution completes successfully"]
```

If the newer release changes authorization semantics, the agent should not blindly trust an earlier authorization result.

A safer pattern rechecks permissions and relevant live conditions before sensitive actions.

**A checkpoint records past execution state; it is not a permanent authorization grant.**

# **Part X — Monitoring, evaluation, and failure diagnosis**

## **25. State-aware MLflow tracing**

MLflow traces capture agent execution evidence.

Session and memory stores support application continuity.

These are complementary.

A trace can include the relevant session identifier while avoiding full sensitive state dumps.

### **25.1 Trace session association**

MLflow supports associating traces with users and sessions.

For example:

```python
import mlflow


@mlflow.trace(span_type="AGENT")
def answer_banking_question(question):
    return {
        "status": "completed",
        "answer": "Illustrative answer"
    }


def handle_request(
    question,
    trusted_user_id,
    session_id,
):
    with mlflow.tracing.context(
        user=trusted_user_id,
        session_id=session_id,
    ):
        return answer_banking_question(question)
```

MLflow provides dedicated `user` and `session_id` fields for tracing context and filtering. 

For real banking use, consider pseudonymous identifiers and access-restricted trace storage.

### **25.2 Important trace information**

Useful operational fields include:

| Field                | Diagnostic purpose               |
| -------------------- | -------------------------------- |
| Invocation ID        | Correlate retries                |
| Session ID           | Group conversation turns         |
| Workflow ID          | Track business process           |
| Attempt number       | Detect recovery loops            |
| Release version      | Identify deployed implementation |
| State schema version | Diagnose migration errors        |
| Checkpoint stage     | Determine recovery location      |
| Tool operation ID    | Reconcile external effects       |
| Error classification | Identify failure cause           |
| Latency              | Measure operational performance  |

### **25.3 Never use traces as the only checkpoint store**

Traces are primarily for observability and evaluation.

A correct durable workflow needs a persistence mechanism designed for execution state and consistency.

A trace may show that a tool call started, but that does not always prove the external operation committed successfully.

The authoritative business service and durable workflow records must establish the outcome.

## **26. Evaluate multi-turn behavior**

Single-turn response tests are not enough for a stateful assistant.

Meridian needs multi-turn tests such as:

| Scenario                          | Expected behavior                                     |
| --------------------------------- | ----------------------------------------------------- |
| Refer to a case using "it"        | Resolve the correct case from session                 |
| Start a new conversation          | Do not accidentally inherit unrelated transient state |
| Recall report preferences         | Retrieve the appropriate memory                       |
| Change report preference          | Use corrected preference                              |
| Revoke case access                | Deny later retrieval despite earlier access           |
| Policy changes after earlier turn | Use current approved policy                           |
| Crash during a read-only lookup   | Recover safely                                        |
| Crash after draft creation        | Do not create a duplicate                             |
| Deploy new release mid-run        | Handle state compatibility                            |
| Delete an actor's memory          | Respect deletion and retention rules                  |

MLflow supports evaluating conversations using session-aware traces and conversation-level scorers such as `ConversationCompleteness`. 

### **26.1 Memory quality metrics**

A memory system can be measured along several dimensions.

**Recall relevance:** Did it retrieve the information needed for the current task?

**Memory accuracy:** Does the remembered fact match the authoritative or explicitly confirmed information?

**Staleness:** Is the memory still applicable?

**Privacy compliance:** Was the content allowed to be stored and shown to this caller?

**Memory usefulness:** Did the memory improve task completion enough to justify its storage and context cost?

### **26.2 Recovery quality metrics**

A durable execution system needs operational measures.

| Metric                      | Meaning                                             |
| --------------------------- | --------------------------------------------------- |
| Recovery success rate       | Fraction of interrupted runs safely resolved        |
| Recovery duration           | Time from interruption to resumed/completed outcome |
| Duplicate side-effect count | Repeated business actions created                   |
| Orphaned workflow count     | Runs stuck without completion or resolution         |
| Checkpoint write failures   | Failed durable progress records                     |
| Maximum attempt violations  | Runs exceeding retry limits                         |
| State migration failures    | Incompatible checkpoint versions                    |
| Reconciliation failures     | Unknown external operation outcomes                 |

A recovered run that created a duplicate payment escalation is not a successful recovery merely because the HTTP request eventually returned 200.

# **Part XI — Complete fictional banking case study**

## **27. Scenario: Multi-turn dispute investigation with crash recovery**

Our fictional Meridian Bank analyst opens the assistant.

### **Turn 1 — Begin investigation**

> "I am investigating dispute CASE-4821."

The application:

1. Authenticates the employee.
2. Creates or opens the session.
3. Records the case reference in permitted conversation context.
4. Does not assume future access to the case.
5. Returns a confirmation without unnecessarily retrieving sensitive details.

### **Turn 2 — Retrieve current status**

> "What is its status?"

The agent:

1. Loads the session.
2. Resolves "its" to CASE-4821.
3. Checks the employee's current entitlement.
4. Calls the case-status service.
5. Returns the current, authorized result.

The fictional status is `under_review`.

### **Turn 3 — Determine escalation eligibility**

> "Does this qualify for escalation?"

The agent:

1. Retrieves current approved escalation policy.
2. Retrieves relevant current case facts.
3. Checks the applicable jurisdiction.
4. Evaluates the criteria.
5. Distinguishes eligibility from actual authorization to create or approve an escalation.

Suppose the case requires manager review.

### **Turn 4 — Create an escalation draft**

> "Prepare the escalation draft."

The application validates that draft creation is within the analyst's permitted actions.

The workflow advances:

```mermaid
flowchart TD
    A["RECEIVED"] --> B["AUTHORIZED"]
    B --> C["EVIDENCE_READY"]
    C --> D["DRAFT_REQUESTED"]
```

An idempotency key is recorded.

The case-management backend receives the operation.

### **Worker interruption**

The backend successfully creates Draft `DRAFT-8214`.

Immediately afterward, the agent worker crashes.

The agent has not yet recorded its final result.

### **Recovery**

The durable server detects the interrupted run and invokes the recovery handler.

The application inspects the checkpoint and the stable operation identifier.

It checks whether the draft already exists.

The backend confirms `DRAFT-8214`.

The application records:

```json
{
  "workflow_id": "WF-4821-01",
  "state_version": 2,
  "workflow_stage": "draft_confirmed",
  "draft_id": "DRAFT-8214",
  "approval_status": "not_approved"
}
```

The agent then completes the original invocation.

**It does not create a second draft.**

### **Final response**

> "Escalation draft DRAFT-8214 has been created for CASE-4821. It has not been approved. The case remains subject to the required manager review."

The result accurately describes the business operation.

### **New conversation**

A week later, the analyst asks:

> "What are my preferred report settings?"

The agent may retrieve the employee's approved durable preferences from memory.

It should not automatically carry over the old case status into this unrelated conversation.

This complete scenario demonstrates four distinct requirements:

- Conversation continuity
- Selective long-term memory
- Durable workflow recovery
- Correct external side-effect handling

# **Part XII — Architecture trade-offs**

## **28. Selecting the right persistence pattern**

| Requirement                           | Recommended starting point                             |
| ------------------------------------- | ------------------------------------------------------ |
| Simple single-turn RAG                | Stateless application                                  |
| Multi-turn conversation               | Managed Agent Sessions                                 |
| Preferences across conversations      | Agent Memory                                           |
| Durable fact distillation             | Memory pipeline                                        |
| Long-running or restartable execution | `DurableAgentServer`                                   |
| Complex stateful orchestration        | LangGraph or suitable workflow engine with checkpoints |
| External business write               | Idempotency and backend reconciliation                 |
| Authoritative case status             | Live operational service                               |
| Large historical evaluation archive   | Governed analytical storage                            |
| High-risk cross-user data             | Strong identity isolation and minimal retention        |

### **28.1 Should every agent have long-term memory?**

No.

A document Q&A assistant may need only short-lived conversation state.

Long-term memory adds cost, privacy responsibility, and possible stale-context failure modes.

Use it when the application has a meaningful and approved cross-session recall requirement.

### **28.2 Should every agent use durable execution?**

Not necessarily.

A short, read-only inference request may be safely retried by the client.

A multi-step workflow that creates operational records benefits much more from durable execution and idempotent business operations.

### **28.3 Managed versus self-managed state**

| Dimension                  | Databricks-managed stores                     | Self-managed Lakebase or another database               |
| -------------------------- | --------------------------------------------- | ------------------------------------------------------- |
| Infrastructure setup       | Simpler managed workflow                      | More configuration                                      |
| Framework integration      | AgentKit APIs                                 | Application-defined integration                         |
| Storage schema             | Managed API model                             | Greater control                                         |
| Operations                 | Databricks manages much of the infrastructure | Team manages more                                       |
| Custom transactional logic | Limited to supported APIs                     | More flexibility                                        |
| Best fit                   | Common conversation/memory requirements       | Specialized state and business consistency requirements |

For Meridian, I would use managed sessions and memory for conversational continuity, while keeping financial case state and business operation idempotency in the authoritative operational system.

# **Part XIII — Certification exam reasoning**

## **29. Important decision patterns**

| Exam scenario                                                 | Best engineering reasoning                         |
| ------------------------------------------------------------- | -------------------------------------------------- |
| Agent must remember earlier messages in the same conversation | Session state                                      |
| Agent must remember preferences across conversations          | Long-term memory                                   |
| Agent needs current account balance                           | Query the authoritative source                     |
| Agent must survive worker restarts                            | Durable execution with recovery                    |
| Agent must resume a LangGraph workflow                        | Checkpoint the graph state                         |
| Agent repeats a create operation after a timeout              | Backend idempotency and reconciliation             |
| Client retries the same invocation                            | Reuse the invocation ID                            |
| Agent forgets what "it" refers to                             | Restore relevant session history                   |
| Long conversation exceeds context budget                      | Summarize and select relevant context              |
| User access was revoked                                       | Recheck authorization                              |
| Old policy appears in memory                                  | Retrieve current approved policy                   |
| Production rollout changes checkpoint schema                  | State versioning and migration                     |
| Memory from one employee appears for another                  | Actor isolation and authorization                  |
| Deleting session leaves old remembered facts                  | Handle memory store deletion separately            |
| Agent trace shows a tool call started                         | Verify actual backend completion                   |
| Recovery repeatedly restarts                                  | Bound attempts and inspect checkpoint/replay logic |

## **30. Common certification traps**

**Trap 1 — "Memory and sessions are the same."**

Incorrect. Sessions preserve in-conversation state. Memory stores useful information across conversations.

**Trap 2 — "Durable execution automatically prevents duplicate writes."**

Incorrect. A recovered run can repeat an external operation. Side-effect idempotency must be designed separately.

**Trap 3 — "A remembered account balance is authoritative."**

Incorrect. Use the source system for changing financial facts.

**Trap 4 — "Putting every conversation into a prompt improves quality."**

Incorrect. Excessive context increases cost and may introduce irrelevant or stale information.

**Trap 5 — "A checkpoint guarantees that an external action committed."**

Incorrect. The backend outcome may need reconciliation.

**Trap 6 — "Authentication from the first turn is enough for all future turns."**

Incorrect. Access can change. Revalidate the relevant permissions before protected operations.

**Trap 7 — "The system can safely retry every failed tool call."**

Incorrect. Read-only calls and state-changing calls have different recovery semantics.

**Trap 8 — "Deleting session history automatically deletes long-term memory."**

Incorrect. Databricks manages the stores separately.

**Trap 9 — "All old checkpoint schemas can be replayed on a new agent release."**

Incorrect. State migrations and compatibility must be tested.

**Trap 10 — "MLflow traces replace durable workflow storage."**

Incorrect. Traces primarily provide observability; workflow state requires appropriate persistence and consistency.

## **31. Official documentation**

- [Databricks — Agent Sessions](https://docs.databricks.com/aws/en/agents/agent-memory/managed-sessions?utm_source=chatgpt.com)
- [Databricks — Agent Memory](https://docs.databricks.com/aws/en/agents/agent-memory/managed-memory?utm_source=chatgpt.com)
- [Databricks — Memory Pipelines](https://docs.databricks.com/aws/en/agents/agent-memory/memory-pipelines?utm_source=chatgpt.com)
- [Databricks — AgentKit Agent Server](https://docs.databricks.com/aws/en/agents/deploy/agent-server?utm_source=chatgpt.com)
- [Databricks — Agent Runtime](https://docs.databricks.com/aws/en/agents/deploy/agent-runtime?utm_source=chatgpt.com)
- [Databricks — Add Sessions and Memory to an Existing Agent](https://docs.databricks.com/aws/en/agents/agent-memory/existing-agent-tutorial?utm_source=chatgpt.com)
- [MLflow — Track Users and Sessions](https://mlflow.org/docs/latest/genai/tracing/track-users-sessions/?utm_source=chatgpt.com)
- [MLflow — Evaluate Conversations](https://mlflow.org/docs/latest/genai/eval-monitor/running-evaluation/multi-turn/?utm_source=chatgpt.com)

