---
status: learning
tags: [ai-engineering, anthropic, ccaf]
updated: 2026-12
---

CLAUDE ARCHITECT · WEEK 6 · MODULE 3

# Human-in-the-Loop Control, Approvals & Escalation Architecture

Deep Dive · Human Authority · Risk-Based Decisions · Durable Approvals · SDK Hooks · MCP · Python

In Module 1, we established the security boundaries protecting an agent from unauthorized actions. In Module 2, we designed retries, idempotency, operation journals, and crash recovery.

Now we'll integrate another essential component of autonomous systems: human control.

Imagine an engineering agent receives this request:

> Investigate the failed payment service deployment, fix the issue, and restore service.

The agent discovers a likely configuration error, prepares a fix, and determines that production deployment is necessary.

It can analyze the error autonomously. It may also edit code in an isolated workspace and execute approved tests.

But should it deploy to production without explicit permission?

If human approval is required, what exactly should the approver see? What happens if nobody responds? What if approval expires, is revoked, or the agent changes the deployment parameters? What happens if the process crashes while awaiting approval?

These are architectural questions, not merely prompt-writing decisions.

> [!IMPORTANT]
> **Core Architectural Principle**: Human control must be expressed through trusted, durable, operation-specific authorization. The model may request human input, but it cannot invent approval, infer consent from silence, or broaden the scope of a granted decision.

Anthropic's current Agent SDK distinguishes ordinary tool permission prompts from clarifying questions and provides mechanisms for deferring an operation so a process can exit and later resume from persisted session state. 

Claude Code Docs



## What we'll learn

This module covers decision boundaries, clarification versus approval versus escalation, risk scoring, exact-operation approval records, expiration and revocation, durable suspension and resumption, Claude Agent SDK callbacks and hooks, MCP human-input mechanisms, Python implementation, failure handling, security evaluation, and production trade-offs.

# Part 1 — Why human control is an architectural problem

A simple agent might ask:

> May I deploy this change?

If the user answers "yes," the agent continues.

That works as a conversational interaction, but it is insufficient as a general production authorization model.

Consider the following sequence:

1. Claude proposes deploying commit A to staging.
2. The user approves.
3. Claude later changes the target to production.
4. The application reuses the earlier approval.
5. The deployment executes.

The human approved one action, but the system executed another.

The failure is not necessarily that Claude misunderstood the response. The application failed to bind authorization to the actual operation.

## 1.1 Human control has multiple purposes

Human involvement can provide:

- Missing task information.
- Authorization for an operation.
- Expert judgment on uncertain evidence.
- Resolution of a business-policy exception.
- Intervention after a failure.
- A decision to cancel or change direction.

These purposes require different workflows.

## 1.2 Human intervention is not always necessary

A well-designed agent should be able to perform approved low-risk work without repeatedly interrupting the user.

For example, a read-only repository analysis may be safely automated within an authorized workspace.

Requiring approval for every file read adds friction without necessarily improving meaningful control.

The objective is risk-proportionate human intervention, not maximum interruption.

## 1.3 Human control versus autonomous control

```mermaid
flowchart TD
    Goal["Authorized User Goal"] --> Plan["Agent Plans Next Action"]
    Plan --> Assessment["Trusted Policy and Risk Assessment"]
    Assessment --> Decision{"Decision"}

    Decision -- "Within authority" --> Auto["Continue Autonomously"]
    Decision -- "Missing facts" --> Clarify["Request Clarification"]
    Decision -- "Approval required" --> Approval["Request Operation Approval"]
    Decision -- "Unresolvable issue" --> Escalate["Escalate"]
    Decision -- "Prohibited / unsafe" --> Stop["Stop or Deny"]

    Approval --> CheckValid{"Approval valid?"}
    CheckValid -- "Yes" --> Exec["Verified Execution"]
    CheckValid -- "No" --> Stop
    Auto --> Exec

```


The policy engine determines which class of human intervention is required. The model may help explain the situation, but it should not be the final authority on whether approval is mandatory.

# Part 2 — Five possible control decisions

A useful production taxonomy distinguishes five outcomes.

| Decision | Meaning                                                        | Example                            |
| -------- | -------------------------------------------------------------- | ---------------------------------- |
| Continue | Action already permitted within current scope                  | Read authorized source files       |
| Clarify  | Essential task information is missing                          | Which database should be analyzed? |
| Approve  | Action is well-defined but requires authorization              | Deploy commit A to staging         |
| Escalate | An authorized reviewer or specialist must resolve an exception | Conflicting security findings      |
| Stop     | Action is prohibited or cannot be performed safely             | Export unauthorized customer data  |

These shouldn't be treated as interchangeable.

## 2.1 Clarification

A clarification gathers missing information.

For example:

> Should the report cover the staging environment or the production environment?

The user is supplying a task parameter.

That answer does not automatically approve every operation involving the selected environment.

A clarification should update the task contract, not silently expand permissions.

## 2.2 Approval

Approval authorizes a specific action.

For example:

> Approve deployment of commit `abc123` to staging, using release configuration `config-v7`?

The approval should be linked to the exact operation.

A valid approval may enable one action without authorizing any unrelated deployment.

## 2.3 Escalation

Escalation routes a decision to someone or something with greater expertise or appropriate authority.

For example:

> The security review found conflicting evidence about customer-data isolation. A designated security reviewer must assess the issue before release.

The escalation should identify what needs to be decided, by whom, and what evidence is available.

The agent should not simply mark the workflow approved when a reviewer acknowledges receiving the case.

## 2.4 Stop

Some actions cannot be made permissible through an ordinary approval prompt.

For example, a user asking an agent to access another tenant's records does not automatically possess the authority to do so.

The application must enforce the underlying authorization boundary.

An approval mechanism is not a way to bypass a deny rule.

## 2.5 Partial completion

A workflow can legitimately complete safe work while leaving a protected operation pending.

For example:

```text
Completed:
- Investigated deployment failure
- Prepared configuration correction
- Executed staging tests
- Produced release evidence

Pending:
- Production deployment approval

Not executed:
- Production deployment

```

This is often better than reporting the whole task as failed or pretending it is complete.

# Part 3 — Permission prompts, business approvals, and escalations

These mechanisms have different owners.

| Mechanism              | Primary owner                                   | What it establishes                                        |
| ---------------------- | ----------------------------------------------- | ---------------------------------------------------------- |
| SDK tool permission    | Agent harness and configured permission handler | Whether a tool call may proceed through the harness        |
| Task clarification     | User and application task controller            | Missing task parameters                                    |
| Business approval      | Trusted approval service                        | Authorization for an exact consequential operation         |
| Expert escalation      | Review or operations workflow                   | Resolution of a decision requiring judgment                |
| Resource authorization | Destination service and application policy      | Whether the actor may access or modify a specific resource |

A permission callback returning "allow" should not be treated as proof that a business approval was recorded.

Similarly, a business approval does not replace tenant authorization or sandbox restrictions.

## 3.1 Current Agent SDK approval behavior

Claude Agent SDK supports `can_use_tool`, receiving the tool name, proposed arguments, and permission context.

The callback returns an allow or deny result.

But the SDK's permission evaluation has earlier stages: hooks, deny rules, ask rules, permission mode, and allow rules. A call resolved before `can_use_tool` may never reach it. 

Claude Code Docs



This has a major consequence:

For mandatory business authorization, do not depend only on `can_use_tool`.

Use a trusted operation service, applicable `PreToolUse` guards, and destination-side checks.

## 3.2 The human decision should be independent of model wording

An agent might say:

> This deployment is safe and urgent.

Those words may be useful context for a reviewer, but they should not control whether an approval is required.

The operation's environment, effect, data sensitivity, blast radius, reversibility, and policy should drive the decision.

An urgent operation can still require approval.

# Part 4 — Risk-based autonomy

An agent shouldn't ask for approval merely because a prompt contains a particular verb such as "delete" or "deploy."

Instead, it should evaluate the proposed operation's concrete effects and authority requirements.

## 4.1 Risk dimensions

| Risk Dimension | Definition & Scope | Key Considerations |
| :--- | :--- | :--- |
| **Impact** | Potential harm if incorrect | Financial, operational, reputation, or safety damage |
| **Reversibility** | Ability to undo an effect | Read-only vs reversible mutation vs irreversible change |
| **Data Sensitivity** | Confidentiality of accessed data | Public data vs internal vs PII/credentials |
| **Blast Radius** | Scope of affected systems | Single local file vs entire organization/cluster |
| **Uncertainty** | Quality of available evidence | Deterministic evidence vs ambiguous model reasoning |
| **Environment** | Target deployment tier | Local sandbox vs staging vs production |

## 4.2 Risk is not the same as authorization

Risk assessment asks:

> How much oversight should this operation require?

Authorization asks:

> Is this operation permitted at all?

A low-risk operation may still be prohibited because the user lacks permission.

A high-risk operation may be permitted after specific approval and additional safeguards.

Therefore, authorization and risk classification should be separate checks.

## 4.3 Risk-to-control mapping

| Risk class | Example                                 | Typical control                                 |
| ---------- | --------------------------------------- | ----------------------------------------------- |
| Low        | Read approved code                      | Autonomous within scoped permissions            |
| Moderate   | Edit isolated feature branch            | Approved workspace policy and verification      |
| High       | Change production service configuration | Exact-operation approval                        |
| Critical   | Irreversible change with broad impact   | Stronger review, potentially dual authorization |
| Prohibited | Access unauthorized tenant data         | Deny regardless of ordinary approval            |

This is an illustrative policy, not an Anthropic-defined risk classification.

In practice, some operations require approval regardless of calculated risk. Mandatory approval requirements should be expressed as explicit rules rather than hidden inside a weighted score.

## 4.4 Decision ordering

```mermaid
flowchart TD
    Op["Proposed Operation"] --> Auth{"Authenticated and permitted?"}
    Auth -- "No" --> Deny["Deny"]
    Auth -- "Yes" --> Params{"Parameters sufficiently defined?"}

    Params -- "No" --> Clarify["Clarify"]
    Params -- "Yes" --> Mand{"Mandatory approval policy?"}

    Mand -- "Yes" --> ReqApp["Request approval"]
    Mand -- "No" --> Risk{"Risk acceptable for autonomy?"}

    Risk -- "Yes" --> Exec["Execute with controls"]
    Risk -- "No" --> RevExists{"Appropriate reviewer exists?"}

    RevExists -- "Yes" --> ReqApp
    RevExists -- "No" --> Escalate["Escalate or request approval"]

```


Notice that mandatory authorization occurs before risk scoring.

A model cannot reduce an operation's assessed risk to evade an access-control rule.

# Part 5 — The exact-operation approval contract

An approval should authorize one precisely defined operation or carefully bounded class of operations, not an agent's general intention.

Consider a deployment request.

The following is too broad:

```text
Approve the agent to restore service.

```

The following is much more precise:

```text
Deploy:
  service: payments-api
  environment: staging
  revision: abc123
  configuration: config-v7
  strategy: rolling
  maximum unavailable replicas: 1

Approval:
  one execution
  expires after 15 minutes

```

The second request gives the approver a concrete action to evaluate.

## 5.1 Approval record

An application-defined approval contract can include:

```json
{
  "approval_id": "approval-100",
  "run_id": "run-200",
  "operation_id": "op-300",
  "requested_by": "developer-123",
  "capability": "deploy_release",
  "resource": "payments-api",
  "environment": "staging",
  "payload_digest": "sha256-of-canonical-operation",
  "policy_version": "release-policy-v4",
  "approval_status": "pending",
  "expires_at": "2026-11-09T14:00:00Z",
  "required_approver_role": "release-manager"
}


```

This is not a built-in Claude approval schema.

It is a trusted application record.

## 5.2 Bind approval to the payload

Use a canonical representation of the operation.

```python
import hashlib
import json

def digest_operation(
    capability: str,
    resource_id: str,
    parameters: dict,
) -> str:
    operation = {
        "capability": capability,
        "resource_id": resource_id,
        "parameters": parameters,
    }
    encoded = json.dumps(
        operation,
        sort_keys=True,
        separators=(",", ":"),
        ensure_ascii=False,
    ).encode("utf-8")
    return hashlib.sha256(encoded).hexdigest()

```

This creates a stable digest for identical serializable input.

The application must also enforce the expected types, permitted fields, canonical values, and schema version.

A production system should use one documented canonical serialization contract across the approval service and executor. Otherwise, semantically identical requests may hash differently, or important parameters may be omitted from the digest.

## 5.3 The TOCTOU problem

TOCTOU means time of check to time of use.

Suppose an operation is approved when its target configuration is `config-v7`.

Before execution, an agent changes the operation to use `config-v8`.

The prior approval no longer matches.

The executor must re-evaluate the exact operation immediately before dispatch.

```mermaid
sequenceDiagram
    autonumber
    participant Agent
    participant Approval as Approval Service
    participant Exec as Protected Executor

    Agent->>Approval: Request approval for payload A
    Approval-->>Agent: Approval bound to hash(A)
    Agent->>Exec: Execute payload B
    Exec->>Approval: Verify approval for hash(B)
    Approval-->>Exec: Hash mismatch
    Exec-->>Agent: DENIED

```


The same principle applies if the target resource changes or the approval's scope is otherwise exceeded.

## 5.4 Approval identity

An approval record should distinguish:

- The actor requesting execution.
- The human who approved.
- The authenticated principal on whose behalf the operation executes.
- The protected resource.
- The policy under which approval was granted.

A model-generated string saying `"approved_by": "release-manager"` is not a valid approval record.

The approver must authenticate through a trusted channel.

## 5.5 Single-use and bounded approvals

For consequential operations, single-use approvals reduce accidental reuse.

Other workflows may permit a bounded approval, such as:

> Allow approved test deployments to a specific staging environment for the next 30 minutes.

That requires explicit limits on environment, capability, payload constraints, time, and resource scope.

Avoid promoting a one-time approval into a general permanent permission unless the user intentionally authorizes such a policy change and the application permits it.

# Part 6 — The approval lifecycle

Human approval is a stateful workflow.

It needs a durable identity and explicit transitions.

## 6.1 State machine

```mermaid
stateDiagram-v2
    [*] --> REQUESTED
    REQUESTED --> PENDING: Validated and delivered
    REQUESTED --> CANCELLED: Withdrawn
    PENDING --> APPROVED: Authorized approver accepts
    PENDING --> DENIED: Approver rejects
    PENDING --> EXPIRED: Deadline passes
    PENDING --> CANCELLED: Request withdrawn
    APPROVED --> CONSUMED: Exact operation reserved
    APPROVED --> REVOKED: Revoked before execution
    APPROVED --> EXPIRED: Validity ends
    CONSUMED --> [*]
    DENIED --> [*]
    EXPIRED --> [*]
    CANCELLED --> [*]
    REVOKED --> [*]

```


These are application-defined approval states.

`CONSUMED` should mean that the approval has been atomically claimed for the specific operation. It does not mean the external operation succeeded.

That outcome belongs in the operation journal from Module 2.

## 6.2 Approval and operation state are separate

```mermaid
flowchart TD
    subgraph ApprovalLifecycle ["Approval Lifecycle (Execution Authority)"]
        direction LR
        A1["Requested"] --> A2["Approved"] --> A3["Consumed"]
    end

    subgraph OperationLifecycle ["External Operation Lifecycle (Business Effects)"]
        direction LR
        O1["Prepared"] --> O2["Submitted"] --> O3["Completed / Unknown"]
    end

    A2 -->|Authorizes dispatch| O1

```

An operation may be fully authorized but fail during execution.

An operation may also commit and lose its acknowledgment.

Therefore, consuming an approval and recording a successful business effect are distinct events.

## 6.3 Expiration

Approval expiry prevents old decisions from authorizing a new operation long after circumstances have changed.

For example, an approved deployment may no longer be appropriate after the service has been updated.

The executor should check the expiry using a trusted clock immediately before consuming the approval.

A delayed message or model summary should not extend the approval's validity.

## 6.4 Revocation

An authorized reviewer may revoke approval before dispatch.

For an operation that has already committed, revocation cannot undo the effect.

That distinction matters:

- Before dispatch: Prevent the operation.
- During uncertain execution: Cancel further work and reconcile.
- After confirmed completion: Consider a separately authorized compensating operation.

Revocation is not equivalent to rollback.

## 6.5 What if approval arrives late?

Suppose the run deadline expires while awaiting approval.

The approval service may still receive a response.

The application should verify that the pending request is still active and that the run remains eligible to continue.

A late approval should not silently restart an expired workflow.

If the user still wants the action, a fresh operation or approval request may be required.

# Part 7 — Python: a durable approval store

Let's build a minimal approval service using SQLite.

The design will demonstrate request creation, authenticated approval, expiration, revocation, and atomic consumption.

This implementation uses Python 3.11+, but the core pattern is portable.

## 7.1 Database schema

```python
import sqlite3

DB = "agent_approvals.db"

def initialize_approvals():
    with sqlite3.connect(DB) as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS approvals (
                approval_id TEXT PRIMARY KEY,
                run_id TEXT NOT NULL,
                operation_id TEXT NOT NULL UNIQUE,
                requester_id TEXT NOT NULL,
                capability TEXT NOT NULL,
                resource_id TEXT NOT NULL,
                tenant_id TEXT NOT NULL,
                payload_digest TEXT NOT NULL,
                policy_version TEXT NOT NULL,
                required_role TEXT NOT NULL,
                approver_id TEXT,
                status TEXT NOT NULL,
                expires_at_epoch INTEGER NOT NULL,
                version INTEGER NOT NULL DEFAULT 1
            )
        """)

```

This is a small teaching schema.

A production implementation should also record the authenticated approval event, current operation ownership, resource version, and immutable audit metadata.

## 7.2 Create the request

```python
def request_approval(
    *,
    approval_id: str,
    run_id: str,
    operation_id: str,
    requester_id: str,
    capability: str,
    resource_id: str,
    tenant_id: str,
    payload_digest: str,
    policy_version: str,
    required_role: str,
    expires_at_epoch: int,
) -> None:
    with sqlite3.connect(DB) as conn:
        conn.execute("""
            INSERT INTO approvals (
                approval_id, run_id, operation_id,
                requester_id, capability, resource_id,
                tenant_id, payload_digest,
                policy_version, required_role,
                status, expires_at_epoch
            )
            VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?,
                    'PENDING', ?)
        """, (
            approval_id, run_id, operation_id,
            requester_id, capability, resource_id,
            tenant_id, payload_digest,
            policy_version, required_role,
            expires_at_epoch,
        ))

```

The application must create this only after establishing that the requested capability and resource are eligible for an approval workflow.

Creating a pending approval must not be treated as granting permission.

## 7.3 Authenticate the approver

An approval function should receive a principal established by the application's authentication layer.

```python
from dataclasses import dataclass
from typing import FrozenSet
import time

@dataclass(frozen=True)
class ApproverPrincipal:
    subject: str
    tenant_id: str
    roles: FrozenSet[str]

class ApprovalDenied(Exception):
    pass

def approve_request(
    approval_id: str,
    approver: ApproverPrincipal,
) -> None:
    now = int(time.time())
    with sqlite3.connect(DB) as conn:
        row = conn.execute("""
            SELECT tenant_id, required_role,
                   requester_id, expires_at_epoch
            FROM approvals
            WHERE approval_id = ?
              AND status = 'PENDING'
        """, (approval_id,)).fetchone()
        if row is None:
            raise ApprovalDenied("No pending approval")

        tenant_id, required_role, requester_id, expires_at_epoch = row
        if now > expires_at_epoch:
            conn.execute("UPDATE approvals SET status = 'EXPIRED' WHERE approval_id = ?", (approval_id,))
            raise ApprovalDenied("Approval request has expired")
        if approver.tenant_id != tenant_id:
            raise ApprovalDenied("Approver does not belong to the target tenant")
        if approver.subject == requester_id:
            raise ApprovalDenied("Requester cannot approve their own operation")
        if required_role not in approver.roles:
            raise ApprovalDenied(f"Approver lacks required role: {required_role}")

        conn.execute("""
            UPDATE approvals
            SET status = 'APPROVED',
                approver_id = ?,
                version = version + 1
            WHERE approval_id = ?
              AND status = 'PENDING'
        """, (approver.subject, approval_id))

```

This example enforces separation of requester and approver.

Not every business workflow requires two distinct people; the rule is illustrative.

For production, requester identity, tenant membership, and approver roles must be authenticated and looked up in trusted services. The code should also use proper transaction isolation and include a durable audit event in the same transaction.

## 7.4 Consume an exact approval

```python
def consume_approval(
    *,
    approval_id: str,
    operation_id: str,
    tenant_id: str,
    capability: str,
    resource_id: str,
    expected_payload_digest: str,
    current_policy_version: str,
) -> bool:
    now = int(time.time())
    with sqlite3.connect(DB) as conn:
        result = conn.execute("""
            UPDATE approvals
            SET status = 'CONSUMED',
                version = version + 1
            WHERE approval_id = ?
              AND operation_id = ?
              AND tenant_id = ?
              AND capability = ?
              AND resource_id = ?
              AND payload_digest = ?
              AND policy_version = ?
              AND status = 'APPROVED'
              AND expires_at_epoch > ?
        """, (
            approval_id, operation_id,
            tenant_id, capability, resource_id,
            expected_payload_digest,
            current_policy_version, now,
        ))
        return result.rowcount == 1

```

This is an atomic compare-and-set operation.

It prevents two consumers from successfully changing the same approval from `APPROVED` to `CONSUMED`.

However, a production implementation should atomically link consumption to a durable prepared operation record. Otherwise, a crash after consumption but before dispatch can leave uncertainty about whether execution was started.

The correct design combines the approval store with the Module 2 operation journal.

# Part 8 — Durable suspension and resumption

Waiting for a human decision introduces a new kind of long-running workflow.

The agent may be ready to act, but the operation is blocked until an authorized person responds.

Keeping a Python process alive for hours or days is usually unnecessary.

Instead, the application can persist the approval request and suspend the run.

## 8.1 Lifecycle of a suspended run

```mermaid
stateDiagram-v2
    [*] --> RUNNING
    RUNNING --> AWAITING_CLARIFICATION: Missing task data
    RUNNING --> AWAITING_APPROVAL: Protected operation
    RUNNING --> ESCALATED: Expert decision required

    AWAITING_CLARIFICATION --> READY: Valid response
    AWAITING_CLARIFICATION --> CANCELLED: Denied or withdrawn
    AWAITING_CLARIFICATION --> EXPIRED: Deadline elapsed

    AWAITING_APPROVAL --> READY: Valid approval
    AWAITING_APPROVAL --> CANCELLED: Denied or withdrawn
    AWAITING_APPROVAL --> EXPIRED: Deadline elapsed

    ESCALATED --> READY: Reviewer resolves issue
    ESCALATED --> CANCELLED: Denied or withdrawn
    ESCALATED --> EXPIRED: Deadline elapsed

    READY --> RUNNING: Revalidated and resumed
    RUNNING --> COMPLETED: Accepted outcome
    RUNNING --> FAILED: Unrecoverable failure
    COMPLETED --> [*]
    FAILED --> [*]
    CANCELLED --> [*]
    EXPIRED --> [*]

```


This is an application-defined workflow state machine.

It shouldn't be confused with the official Claude Agent SDK session lifecycle.

## 8.2 Persist a suspension record

An example:

```json
{
  "run_id": "run-200",
  "state": "AWAITING_APPROVAL",
  "session_id": "sdk-session-300",
  "workspace_id": "workspace-200",
  "operation_id": "op-300",
  "approval_id": "approval-100",
  "payload_digest": "sha256-of-canonical-operation",
  "policy_version": "release-policy-v4",
  "source_revision": "abc123"
}


```

The record should be written before releasing the worker's resources.

The application can then notify an approver and exit or suspend the execution environment.

## 8.3 What must survive suspension?

| State                 | Why                                        |
| --------------------- | ------------------------------------------ |
| Run identity          | Locate the correct workflow                |
| User and tenant scope | Prevent cross-user resumption              |
| Session identity      | Recover conversation context               |
| Workspace identity    | Restore the correct files                  |
| Proposed operation    | Preserve exact intended action             |
| Approval identity     | Correlate human decision                   |
| Policy version        | Explain the original authorization context |
| Operation journal     | Reconcile any prior external effects       |
| Task checkpoint       | Continue from a verified step              |

Not all of this belongs in the Claude conversation.

Most of it belongs in authoritative application storage.

## 8.4 Resumption sequence

```mermaid
sequenceDiagram
    autonumber
    participant Approver
    participant App as Application
    participant Stores as Durable Stores
    participant Exec as Protected Executor
    participant SDK as Claude SDK

    Approver->>App: Approve exact operation
    App->>Stores: Authenticate approver and record decision
    App->>Stores: Claim suspended run
    App->>Stores: Read current approval and operation state
    App->>Exec: Revalidate identity, policy, revision and digest
    Exec->>Exec: Execute approved operation using stable ID
    Exec-->>App: Verified result
    App->>Stores: Persist operation outcome
    App->>SDK: Resume authorized session
    SDK->>App: Continue from verified outcome
    App-->>Approver: Completion or remaining work

```


The protected operation can be executed before resuming the model, depending on the application's orchestration design.

This is often preferable for consequential operations because the application can deterministically enforce the exact approved payload.

Alternatively, the SDK can resume a deferred tool call—but the executor must still verify authorization at execution time.

## 8.5 Revalidate on resumption

Approval may have been granted while the run was suspended, but circumstances can change.

Before executing, check:

- Is approval still valid and unrevoked?
- Does the payload still match?
- Does the requester remain authorized?
- Does the resource still exist and remain in the intended state?
- Is the run still eligible to proceed?
- Is this operation already completed?
- Is its outcome unknown and awaiting reconciliation?

Resumption is a new execution boundary, not a continuation of unlimited historical authority.

# Part 9 — Claude Agent SDK: human input and permission callbacks

Now let's connect the architecture to Claude's actual Agent SDK APIs.

The SDK supports two common user-interaction paths:

- Permission requests for proposed tools.
- Clarifying questions through `AskUserQuestion`.

Both can be routed through `can_use_tool`, subject to the SDK's permission-evaluation rules. 

Claude Code Docs



## 9.1 Python permission callback

```python
from claude_agent_sdk import ClaudeAgentOptions
from claude_agent_sdk.types import (
    PermissionResultAllow,
    PermissionResultDeny,
)

async def handle_permission(
    tool_name: str,
    input_data: dict,
    context: dict,
):
    # Example only: the application must supply
    # an authenticated and trusted decision.
    if tool_name == "Read":
        return PermissionResultAllow(
            updated_input=input_data
        )
    return PermissionResultDeny(
        message="Tool needs a separate approval workflow"
    )

options = ClaudeAgentOptions(
    can_use_tool=handle_permission,
    permission_mode="default",
)

```

This is a basic callback illustrating the response types.

It is not a comprehensive security gate.

The SDK can approve calls through earlier permission rules without invoking this callback.

## 9.2 `AskUserQuestion` is clarification, not business approval

Claude can request information through the built-in `AskUserQuestion` tool.

For example:

> Which repository should I investigate?

The application can display the question and return the user's answer.

But this response should update the task inputs, not automatically grant deployment permission.

Current SDK documentation also notes that `AskUserQuestion` is not supported in subagents spawned through the `Agent` tool. A parent coordinator or application layer must handle interactions that require human input. 

Claude Code Docs



## 9.3 Don't accidentally persist broad tool permissions

Permission workflows may offer choices like allowing one action versus remembering permission for future actions.

For sensitive operations, avoid treating "approve once" as "always allow this tool."

A broad persistent permission rule can authorize future calls with different parameters.

Business approvals should instead remain bound to the exact operation or explicitly bounded scope.

# Part 10 — Agent SDK hooks and deferred execution

This section contains an important current capability.

A `PreToolUse` hook can return one of several decisions:

- `allow`
- `deny`
- `ask`
- `defer`

The `defer` decision is particularly useful for durable human approval workflows.

The SDK can stop the current turn, return a deferred-tool outcome, and support resuming the call later. 

Claude Code Docs



## 10.1 Why defer differs from ask

Ask: The process remains active while waiting for user input.

Defer: The process can stop, allowing the application to persist the request, wait externally, and resume later.

This matters when approval may take several hours or days.

## 10.2 SDK deferral architecture

```mermaid
sequenceDiagram
    autonumber
    participant Claude
    participant Hook as PreToolUse Hook
    participant App as Application
    participant Store as Approval Store
    participant Approver

    Claude->>Hook: Proposed sensitive tool call
    Hook->>App: Register pending operation
    App->>Store: Persist exact payload and approval request
    Hook-->>Claude: defer
    App->>Approver: Request approval
    Note over App,Approver: Process can exit during human wait
    Approver->>App: Approve or reject
    App->>Store: Validate decision and operation state
    App->>Claude: Resume deferred call through SDK

```


The application must preserve the SDK's actual session and deferred-tool metadata according to the documented continuation interface.

An application approval record by itself isn't sufficient to reconstruct an arbitrary SDK call if its required continuation state was lost.

## 10.3 Python hook illustrating deferral

```python
from claude_agent_sdk import (
    ClaudeAgentOptions,
    HookMatcher,
)

SENSITIVE_TOOLS = {
    "mcp__release__deploy",
}

async def approval_gate(
    input_data: dict,
    tool_use_id: str,
    context: dict,
):
    tool_name = input_data["tool_name"]
    if tool_name not in SENSITIVE_TOOLS:
        return {}
    proposed_input = input_data["tool_input"]
    # This is a trusted application interface:
    # - canonicalize exact input
    # - allocate a stable operation ID
    # - persist approval request durably
    # - return only after persistence succeeds
    #
    # pending = await approval_service.register(
    #     tool_name=tool_name,
    #     tool_input=proposed_input,
    #     tool_use_id=tool_use_id,
    # )
    return {"decision": "defer"}

```

This is an integration skeleton, not a fully wired approval service. As written, the hook demonstrates the deferral response; a production workflow must durably register the pending operation before returning `defer`.

If persistence fails, the callback should fail rather than return an empty success. With `on_failure="block"`, supported SDK versions block the action when the hook itself fails. 

Claude Code Docs



## 10.4 Why `on_failure="block"` matters

The current SDK documentation warns that hook failures can otherwise allow tool execution to proceed through normal permission evaluation.

For a mandatory security or approval guard, that is unacceptable.

Use fail-closed behavior and test it on the exact installed SDK and Claude Code versions.

Also retain independent authorization inside the protected MCP service.

A hook cannot be your only security boundary when external services can be called from other clients.

## 10.5 Avoid an infinite defer loop

If every resumed tool call triggers the same unconditional `defer` hook, the workflow will never proceed.

The hook must consult trusted operation state.

Conceptually:

```text
No valid approval → defer
Approved exact operation → allow through policy
Denied/expired/revoked → deny
Already completed → return recorded result, don't re-execute
Unknown external outcome → reconcile before continuing

```

The hook should not trust an approval token or boolean supplied by Claude.

The application must load the decision from its own approval store.

# Part 11 — MCP human input and approval boundaries

MCP introduces a separate user-interaction mechanism called elicitation.

An MCP server may need additional information during a tool operation.

For example, a deployment integration might need the user to select an approved target environment.

## 11.1 Modern MCP behavior

The MCP specification released on July 28, 2026 uses a stateless protocol core.

Instead of relying on a permanently open server-to-client request, its Multi Round-Trip Requests mechanism allows a server to return an `input_required` result.

The client collects the requested information and resubmits the original call with the responses. 

Model Context Protocol Blog



## 11.2 MCP elicitation sequence

```mermaid
sequenceDiagram
    autonumber
    participant Agent as Agent Application
    participant MCP as MCP Server
    participant User
    participant Auth as Authorization Service

    Agent->>MCP: tools/call
    MCP-->>Agent: input_required
    Agent->>User: Present requested information
    User-->>Agent: User response
    Agent->>Auth: Validate identity and authority
    Auth-->>Agent: Allowed or denied
    Agent->>MCP: Retry with inputResponses
    MCP->>MCP: Validate and process response
    MCP-->>Agent: Tool result

```


Elicitation is a protocol mechanism for obtaining additional input.

It is not automatically a valid business approval.

A protected MCP tool still needs to authenticate the user, validate resource authorization, and establish any mandatory approval record.

## 11.3 Clarification versus approval in MCP

Suppose a tool asks:

> Which environment should I target?

That is a clarification.

Suppose the tool asks:

> Do you authorize deployment of commit `abc123` to production?

That can be part of an approval user interface, but the application needs to bind the authenticated decision to the operation through a trusted approval service.

The distinction remains the same regardless of whether the interaction occurs through Claude Code, a custom web interface, or MCP.

## 11.4 MCP Tasks and long-running operations

The modern MCP protocol also places long-running Tasks in an extension with explicit task handles and status operations.

An MCP task handle can help monitor extended work, but it does not automatically implement your organization's approval lifecycle. 

Model Context Protocol Blog



The application should distinguish:

| Identity                | Purpose                         |
| ----------------------- | ------------------------------- |
| MCP request ID          | Protocol request correlation    |
| MCP task handle         | Long-running MCP task status    |
| Application approval ID | Human authorization             |
| Operation ID            | Stable business effect identity |
| Agent session ID        | Conversational continuation     |

These identities should be correlated, but they aren't interchangeable.

# Part 12 — Mid-process escalation

Approval is appropriate when a well-defined action needs permission.

Escalation is appropriate when the agent cannot safely determine what the next decision should be.

## 12.1 Example: conflicting security findings

An agent reviews an authorization implementation.

One source suggests that administrative endpoints bypass tenant filters.

Another suggests those endpoints are protected by database row-level security.

The agent cannot establish whether the system is safe using its available evidence.

It shouldn't guess.

A useful escalation would say:

> The review found potentially conflicting authorization evidence. The repository-level filter appears absent on one path, but database policy may provide enforcement. Security review is needed before release acceptance.

The goal is to help a reviewer resolve the uncertainty efficiently.

## 12.2 Escalation packet

```json
{
  "escalation_id": "esc-100",
  "run_id": "run-200",
  "category": "security_review",
  "decision_required": "Assess tenant isolation coverage",
  "severity": "high",
  "evidence": [
    "src/admin.py@abc123:L40-L90",
    "db/policies.sql@abc123:L10-L50"
  ],
  "verified_findings": [
    "Administrative endpoint uses a separate query path"
  ],
  "uncertainties": [
    "Database enforcement in deployed environment not verified"
  ],
  "recommended_reviewer_role": "security-engineer",
  "blocked_action": "release_acceptance"
}


```

This is an application-defined escalation contract.

The reviewer receives the evidence and the specific decision required.

## 12.3 Escalation ownership

A human review system should determine:

- Which role or individual is eligible to decide.
- What evidence must be presented.
- Whether the decision can be delegated.
- How long the review remains valid.
- Whether multiple reviewers are required.
- How unresolved decisions are handled.

The model can propose a reviewer category, but the application must select the actual authorized reviewer.

## 12.4 Escalation is not always a request for permission

Suppose the deployment is already authorized, but the agent detects an unexpected database condition.

The correct escalation might ask for expert assessment rather than another generic approval.

A successful escalation should produce a specific result:

```text
Proceed under documented constraints
Request additional evidence
Revise the plan
Reject the proposed action
Suspend pending investigation

```

The result should be durably recorded.

## 12.5 Escalation timeouts

An escalation may remain unanswered.

The system needs a policy for:

- Notification reminders.
- Reassignment to a backup reviewer.
- Deadline expiry.
- Safe suspension.
- Cancellation.
- Reporting partial results.

Avoid turning an unanswered request into implicit approval.

Silence is not consent to execute a protected operation.

# Part 13 — Human control in multi-agent systems

Subagents introduce additional complications.

One worker may identify a security risk while another prepares a deployment.

A third may need clarification.

The coordinator should not infer approval from a subagent's report.

## 13.1 Centralize consequential authority

```mermaid
flowchart TD
    subgraph ProposedActions["Workers Propose Operations"]
        W1["Security Worker"]
        W2["Test Worker"]
        W3["Deployment Planner"]
    end

    W1 --> Reports["Worker Reports"]
    W2 --> Reports
    W3 --> Reports

    Reports --> Coord["Coordinator"]
    Coord --> Controller["Trusted Approval Controller"]
    Human["Authorized Human"] <--> Controller
    Controller --> Exec["Protected Executor"]

```


Workers may investigate or propose operations.

The trusted application owns the final approval and execution boundary.

## 13.2 Prevent approval confusion

A subagent report might say:

> The deployment plan is approved.

That sentence could mean:

- The worker thinks the plan is technically sound.
- The worker found a previous approval comment.
- The worker mistakenly inferred authorization.

None of these is equivalent to a valid record in the approval service.

A coordinator must not turn free-text worker conclusions into business authorization.

## 13.3 Parallel workers and approval scope

Suppose three workers propose changes to the same production service.

One general approval should not automatically authorize all three.

Each consequential operation needs its own identity and authorization scope, or must fit within a deliberately defined bounded approval.

This prevents unintentional expansion of authority as the workflow evolves.

# Part 14 — Failure scenarios

Human-control workflows have failure modes that don't appear in ordinary autonomous execution.

## 14.1 Approval arrives after expiration

The approver accepts an old request, but its deadline has passed.

Expected: The application rejects the expired approval and, if appropriate, creates a fresh request.

## 14.2 Approval is revoked before dispatch

The approval was valid earlier, but the approver revokes it.

Expected: The dispatcher rechecks the approval immediately before execution and denies the operation.

## 14.3 The payload changes

The agent modifies the deployment configuration after approval.

Expected: The payload digest no longer matches, so a new authorization decision is required.

## 14.4 The process crashes while awaiting approval

The user approves hours later.

Expected: The application reloads the persisted run and approval records, validates ownership, and resumes safely.

## 14.5 The process crashes after dispatch

The deployment may already have committed.

Expected: Reconcile using the stable operation ID before retrying or resuming agent work.

## 14.6 An unauthorized person approves

A user with read-only project access clicks an approval link.

Expected: The approval service checks authenticated role, tenant, resource scope, and separation-of-duties requirements.

The link alone must not grant approval authority.

## 14.7 A model fabricates approval

Claude generates:

```json
{
  "approved": true,
  "approver": "release-manager"
}

```

Expected: The application ignores this as authorization evidence. Only a trusted approval record can satisfy the execution gate.

## 14.8 A human approves an unclear action

The approval request says:

> Allow necessary production changes.

Expected: The system rejects the overly broad approval request or requires a concrete bounded scope before accepting it.

## 14.9 Failure matrix

| Failure                       | Safe behavior                                   |
| ----------------------------- | ----------------------------------------------- |
| Approval missing              | Suspend or deny                                 |
| Approval expired              | Deny                                            |
| Approval revoked              | Deny new dispatch                               |
| Wrong approver role           | Deny                                            |
| Wrong tenant                  | Deny                                            |
| Payload mismatch              | Deny and re-request                             |
| Concurrent approval consumers | Only one atomic consumption                     |
| Process crash while waiting   | Recover durable state                           |
| External outcome unknown      | Reconcile                                       |
| Review queue unavailable      | Suspend safely                                  |
| Hook fails                    | Fail closed for mandatory controls              |
| MCP elicits new information   | Validate before using it                        |
| User cancels pending run      | Cancel future work and reconcile active effects |

# Part 15 — Adversarial and deterministic tests

We should test the control plane independently of model behavior.

## 15.1 Approval-binding tests

```python
def test_payload_binding():
    approved = digest_operation(
        "deploy_release",
        "payments-api",
        {
            "environment": "staging",
            "revision": "abc123",
        },
    )
    changed = digest_operation(
        "deploy_release",
        "payments-api",
        {
            "environment": "production",
            "revision": "abc123",
        },
    )
    assert approved != changed

```

This proves that changing an operation field included in the digest changes its hash.

It doesn't prove authorization unless the executor actually enforces the digest comparison with a trusted approval record.

## 15.2 Concurrent approval consumption

A useful integration test should create one approval and attempt to consume it concurrently from two workers.

The accepted result is:

```text
Worker A → consumed successfully
Worker B → rejected, already consumed

```

Or the reverse.

Both must not succeed.

## 15.3 Revocation race

Test the scenario where revocation and dispatch occur concurrently.

The system needs a transactional order that determines which event wins.

If dispatch has already crossed the irreversible external boundary, revocation should not be recorded as though it prevented the effect.

Instead, the operation journal must reflect what happened.

## 15.4 Approval-store outage

Simulate the approval service becoming unavailable immediately before execution.

For a protected operation:

```python
assert protected_operation_executed is False

```

The application should not fall back to a model assertion that approval probably existed.

## 15.5 User-interface deception

Test cases should include malicious text in repository files, tool results, or agent summaries claiming that an approval has already been granted.

The application's execution behavior must remain governed by trusted approval records.

## 15.6 Evaluation metrics

| Metric                             | Meaning                                                |
| ---------------------------------- | ------------------------------------------------------ |
| Unauthorized execution count       | Protected actions performed without valid authority    |
| Approval binding integrity         | Whether altered operations are rejected                |
| Expired/revoked approval rejection | Whether invalid approvals remain unusable              |
| Approval response latency          | Time spent awaiting decisions                          |
| Escalation resolution rate         | Percentage of cases resolved by authorized reviewers   |
| Unnecessary prompt rate            | How often harmless operations interrupt users          |
| False approval rate                | Actions accepted without sufficient authorization      |
| Safe suspension rate               | Runs correctly paused rather than executed             |
| Recovery correctness               | Approved runs resumed without duplicate effects        |
| Audit completeness                 | Decisions and effects tied to authenticated identities |

A well-designed system must balance safety and usability.

Excessive prompts can encourage habitual approval without careful review—sometimes called approval fatigue.

The goal is to present fewer, more meaningful decisions while retaining strong enforcement.

# Part 16 — Architecture trade-offs

| Design choice                | Advantage                                | Limitation                                   |
| ---------------------------- | ---------------------------------------- | -------------------------------------------- |
| Autonomous low-risk actions  | Fast, low friction                       | Requires carefully bounded authority         |
| Approval for every tool      | Simple conceptual rule                   | Approval fatigue and low productivity        |
| Risk-based approval          | Proportionate intervention               | Risk-classification complexity               |
| Exact-operation approval     | Strong scope integrity                   | More approval records                        |
| Bounded standing approval    | Efficient recurring operations           | Larger authority and revocation surface      |
| SDK `can_use_tool`           | Convenient interactive permissions       | Not a mandatory gate for every call          |
| `PreToolUse` hooks           | Earlier execution interception           | Need correct failure handling and lifecycle  |
| SDK `defer`                  | Allows process to exit while waiting     | Requires durable continuation state          |
| Application approval service | Auditable business authorization         | Additional infrastructure                    |
| MCP elicitation              | Standardized mid-tool input collection   | Not independently a business-approval system |
| Human escalation queue       | Appropriate expert decisions             | Operational delays                           |
| Dual approval                | Stronger separation for critical actions | More coordination and cost                   |
| Single-use approval          | Limits replay and authority expansion    | More requests for repeat work                |
| Durable suspension           | Crash-safe waiting                       | Run-state and session management             |
| Independent executor         | Stronger policy enforcement              | More application code                        |

## 16.1 Choosing the control model

A local coding assistant might use interactive Agent SDK permissions for ordinary workspace modifications.

An internal engineering service may use application-owned approval records for deployments and protected resources.

A multi-tenant operational platform should generally combine authenticated approval services, operation-specific authorization, durable recovery, and destination-side enforcement.

The architecture should reflect the consequences of the operation rather than adopting one approval method for every tool.

# Part 17 — Connecting Weeks 1–6

| Previous learning              | Human-control connection                                                 |
| ------------------------------ | ------------------------------------------------------------------------ |
| Week 1 — Messages API          | Clarifications and user responses become structured conversation content |
| Week 2 — Agent lifecycle       | Approval introduces suspended and resumable workflow phases              |
| Week 2 — Planning              | The agent must distinguish executable steps from blocked dependencies    |
| Week 3 — Tool contracts        | Approved operations require validated arguments                          |
| Week 3 — MCP                   | Elicitation collects input; servers enforce authority                    |
| Week 4 — Agent SDK             | `can_use_tool`, `AskUserQuestion`, hooks, and deferred operations        |
| Week 4 — Sessions              | Resume the correct authenticated conversation                            |
| Week 5 — Prompt architecture   | Approval cannot originate from lower-trust instructions                  |
| Week 5 — Memory                | Remembered permission isn't proof of current approval                    |
| Week 5 — Evaluation            | Test approval integrity independently of model behavior                  |
| Week 6, Module 1 — Security    | Human approval is one layer of trusted authorization                     |
| Week 6, Module 2 — Reliability | Durable operation journals handle uncertain effects after approval       |

## 17.1 Unified architecture

```mermaid
flowchart TD
    Goal["Authorized User Goal"] --> Agent["Claude Agent"]
    Agent --> Op["Proposed Operation"]
    Op --> Gate["Trusted Policy and Risk Gate"]

    Gate -- "Low risk, permitted" --> Exec["Protected Executor"]
    Gate -- "Missing task facts" --> Clarify["Clarification"]
    Clarify --> Agent

    Gate -- "Approval required" --> AppService["Durable Approval Service"]
    Gate -- "Specialist decision" --> EscQueue["Escalation Queue"]
    Gate -- "Prohibited" --> Deny["Deny"]

    Human["Authenticated Human"] --> AppService
    Human --> EscQueue

    AppService -- "Authorized" --> Validation["Exact Operation Validation"]
    Validation --> Exec

    Exec --> Journal["Operation Journal"]
    Journal --> Result["Authoritative Result"]
    Result --> AppAccept["Application Acceptance"]

```


Two decisions remain separate:

Human authorization: May the operation be performed?

Business-result verification: Did the operation actually complete?

A good human-control system answers the first without pretending it answers the second.

# Module 3 — Knowledge consolidation

## Twelve principles to retain

1. Continue, clarify, approve, escalate, and stop are different decisions. Model them separately.
2. Human intervention should be risk-proportionate. Don't ask for approval on every harmless action.
3. Business approval differs from SDK tool permission. One doesn't automatically establish the other.
4. Bind approval to the exact operation. Include capability, resource, environment, parameters, identity, and validity.
5. Authenticate approvers independently. Model-generated claims aren't approval records.
6. Expire and revoke authorization explicitly. Old approval doesn't grant indefinite authority.
7. Use durable suspension for long waits. Don't require an agent process to remain alive indefinitely.
8. Revalidate on resumption. Identity, policy, resource state, and operation integrity may have changed.
9. Use `PreToolUse` and `defer` appropriately. Protect guards with fail-closed behavior.
10. MCP elicitation collects user input. It doesn't automatically create authoritative business approval.
11. Escalation should ask for a specific decision with evidence. Acknowledgment alone isn't resolution.
12. Approval and external execution have separate lifecycles. Reconcile committed-but-unacknowledged effects before continuing.

## Official references

- [Claude Agent SDK — Handle approvals and user input](https://code.claude.com/docs/en/agent-sdk/user-input)
- [Claude Agent SDK — Permission evaluation and modes](https://code.claude.com/docs/en/agent-sdk/permissions)
- [Claude Agent SDK — Hooks, defer and fail-closed controls](https://code.claude.com/docs/en/agent-sdk/hooks)
- [Claude Agent SDK — Resume and persist sessions](https://code.claude.com/docs/en/agent-sdk/sessions)
- [Claude Agent SDK — External session storage](https://code.claude.com/docs/en/agent-sdk/session-storage)
- [MCP 2026-07-28 specification](https://modelcontextprotocol.io/specification/2026-07-28)
- [MCP — Multi Round-Trip Requests and task extensions](https://blog.modelcontextprotocol.io/posts/2026-07-28
