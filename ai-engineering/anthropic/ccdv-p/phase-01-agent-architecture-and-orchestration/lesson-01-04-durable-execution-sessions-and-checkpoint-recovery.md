---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 1.4 — Durable Execution, Sessions and Checkpoint Recovery**

**CCDV-P · Domain 1 — Advanced Agent Architecture and Orchestration · Lesson 8/54**

**Core principle:** A reliable agent must be able to recover its execution after an interruption without losing essential progress, violating authorization boundaries, repeating consequential operations or incorrectly reporting completion.

An agent's conversation history is not sufficient to guarantee durable execution. Production reliability requires explicit execution state, persistent records, checkpoint boundaries, stable operation identities and well-defined recovery semantics.

In Lesson 1.2, we studied supervisor–worker orchestration. In Lesson 1.3, we studied scoped delegation, context isolation and human approval. We will now examine how those executions survive process crashes, network failures, service restarts and prolonged waiting periods.

## **1. Lesson objectives**

| Competency                         | Engineering outcome                                                 |
| ---------------------------------- | ------------------------------------------------------------------- |
| Ephemeral versus durable execution | Select appropriate persistence guarantees                           |
| Sessions and runs                  | Distinguish conversation continuity from execution lifecycle        |
| Execution state                    | Represent progress independently of model context                   |
| Checkpointing                      | Persist recoverable execution boundaries                            |
| Event sourcing                     | Reconstruct execution state from recorded events                    |
| Deterministic replay               | Recover without unnecessarily repeating nondeterministic operations |
| Idempotency                        | Prevent duplicate external business effects                         |
| Crash recovery                     | Resume interrupted execution safely                                 |
| Human approval recovery            | Persist and resume suspended operations                             |
| Configuration compatibility        | Maintain consistent execution semantics across deployments          |
| Distributed recovery               | Prevent concurrent workers from claiming the same execution         |
| Verification                       | Test recovery invariants using fault injection                      |

Our primary example is a banking dispute assistant that investigates customer records, prepares a refund proposal, awaits independent human approval and hands approved operations to a separate financial execution service.

## **2. The fundamental problem with ephemeral agents**

Consider a complex banking agent performing the following sequence.

If all execution information exists only in Python variables, restarting the service destroys the application's knowledge of its progress.

The application may not know which tools completed, whether the proposal was submitted, whether a reviewer approved it, or whether a financial operation has already occurred.

Restarting the entire agent is not always safe.

It may duplicate model calls, repeat expensive retrieval operations, produce conflicting recommendations or submit duplicate business operations.

This is the problem durable execution addresses.

## **3. Ephemeral versus durable execution**

| Dimension                 | Ephemeral execution                 | Durable execution                         |
| ------------------------- | ----------------------------------- | ----------------------------------------- |
| State storage             | Primarily process memory            | Persistent execution store                |
| Process restart           | Execution progress may be lost      | Recoverable from committed state          |
| Human waiting             | Difficult across long interruptions | Persisted suspension and continuation     |
| Model responses           | May need regeneration               | Can reuse recorded responses              |
| External operations       | Risk of accidental repetition       | Stable identity and reconciliation        |
| Implementation complexity | Lower                               | Higher                                    |
| Storage requirements      | Limited                             | Persistent records and retention policies |
| Typical workload          | Short, low-risk requests            | Long-running or consequential workflows   |

### **When ephemeral execution is sufficient**

A short document classification request may be safely repeated if interrupted, provided its cost and latency remain acceptable and it has no consequential side effects.

### **When durable execution becomes important**

Durability is particularly valuable for long-running research agents, multi-stage enterprise investigations, coding agents operating across sessions, approval workflows and operations involving external business state.

Durability does not mean an execution can never fail. It means the application has sufficient persistent information and defined recovery behavior to handle relevant failures.

**Durability is a requirement-driven architectural decision, not a mandatory feature for every model invocation.**

## **4. Sessions, runs, tasks, attempts and operations**

One of the most important foundations of durable agent engineering is distinguishing different execution identities.

These concepts are often incorrectly treated as interchangeable.

| Entity             | Responsibility                                | Example identifier     |
| ------------------ | --------------------------------------------- | ---------------------- |
| Session            | Maintains interaction continuity              | `session-001`          |
| Run                | Represents one bounded execution objective    | `run-101`              |
| Task               | Represents a unit of work within a run        | `task-policy-01`       |
| Attempt            | Represents one execution attempt              | `attempt-02`           |
| Checkpoint         | Represents a committed recovery boundary      | `checkpoint-05`        |
| Event              | Records a particular occurrence               | `event-008`            |
| Business operation | Identifies a logical external business effect | `refund-operation-101` |

These are our conceptual application contracts, not necessarily the terminology used identically by every Claude product.

Suppose Task T1 attempts to execute refund operation O1 and encounters a timeout.

Attempt 2 should retain the same logical business operation identity where it represents a retry of O1.

Creating a new operation identifier merely because a new attempt started can defeat deduplication.

## **5. Understanding the four kinds of agent state**

A production agent does not have just one kind of state.

| State category     | Contains                                               | Recovery responsibility                         |
| ------------------ | ------------------------------------------------------ | ----------------------------------------------- |
| Conversation state | Messages, tool requests and model responses            | Reconstruct relevant model context              |
| Execution state    | Progress, pending tasks, budgets and decisions         | Resume the correct execution stage              |
| Environment state  | Files, generated artifacts and workspace configuration | Restore or locate necessary execution resources |
| Business state     | Payments, tickets, approvals and authoritative records | Query and reconcile authoritative systems       |

### **Example: A coding agent**

A coding agent may remember that it implemented a refund-validation function. But if the modified files were stored only on a temporary filesystem that was destroyed, conversation continuity does not restore the implementation.

Similarly, restoring the files does not establish whether the changes passed their acceptance tests.

### **Example: A banking agent**

Restoring the message in which Claude requested a refund does not tell you whether the financial backend committed that refund.

The authoritative financial system must establish that outcome.

**Conversation state, execution state, environment state and business state require different recovery guarantees.**

## **6. Checkpointing — first principles**

A checkpoint is a committed representation of sufficient execution information to resume work from a defined boundary.

It may be implemented as a state snapshot, a reference to durable events, or a combination of both.

Consider this simplified workflow:

\#chatgpt-mermaid-\_r_23k\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_23k\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_23k\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_23k\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_23k\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_23k\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_23k\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_23k\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_23k\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_23k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_23k\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_23k\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_23k\_ p{margin:0;}#chatgpt-mermaid-\_r_23k\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_23k\_ .label text,#chatgpt-mermaid-\_r_23k\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .node rect,#chatgpt-mermaid-\_r_23k\_ .node circle,#chatgpt-mermaid-\_r_23k\_ .node ellipse,#chatgpt-mermaid-\_r_23k\_ .node polygon,#chatgpt-mermaid-\_r_23k\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .rough-node .label text,#chatgpt-mermaid-\_r_23k\_ .node .label text,#chatgpt-mermaid-\_r_23k\_ .image-shape .label,#chatgpt-mermaid-\_r_23k\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_23k\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .rough-node .label,#chatgpt-mermaid-\_r_23k\_ .node .label,#chatgpt-mermaid-\_r_23k\_ .image-shape .label,#chatgpt-mermaid-\_r_23k\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_23k\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_23k\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_23k\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_23k\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_23k\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_23k\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_23k\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_23k\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_23k\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_23k\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_23k\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_23k\_ .icon-shape,#chatgpt-mermaid-\_r_23k\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_23k\_ .icon-shape p,#chatgpt-mermaid-\_r_23k\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_23k\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_23k\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_23k\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_23k\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_23k\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_23k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_23k\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_23k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_23k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_23k\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_23k\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_23k\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_23k\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_23k\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_23k\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_23k\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .node rect,#chatgpt-mermaid-\_r_23k\_ .node circle,#chatgpt-mermaid-\_r_23k\_ .node ellipse,#chatgpt-mermaid-\_r_23k\_ .node polygon,#chatgpt-mermaid-\_r_23k\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_23k\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_23k\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_23k\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_23k\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_23k\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start runRetrieve transactionCheckpoint 1Retrieve policyCheckpoint 2Generate proposalCheckpoint 3Await approvalCheckpoint 4Execute authorized operationRecord authoritativeoutcome

If the process crashes after Checkpoint 2 but before Checkpoint 3, recovery can reuse the committed transaction and policy information, subject to current authorization and freshness requirements.

It does not necessarily need to repeat the entire investigation.

### **What makes a checkpoint valid?**

| Requirement  | Explanation                                                       |
| ------------ | ----------------------------------------------------------------- |
| Committed    | Successfully persisted before being relied upon                   |
| Consistent   | Represents a coherent execution boundary                          |
| Identifiable | Associated with a run and revision                                |
| Sufficient   | Contains or references the information necessary for continuation |
| Compatible   | Can be interpreted by the recovering runtime                      |
| Authorized   | Protected against unauthorized access and modification            |

A checkpoint is not simply a log message saying that a step completed.

If the result exists only in memory, the application may be unable to recover it even though the log contains the word "completed."

## **7. Choosing checkpoint boundaries**

Checkpoint placement should reflect the cost, risk and recoverability of each operation.

| Boundary                      | Why checkpoint there?                                  |
| ----------------------------- | ------------------------------------------------------ |
| Run creation                  | Preserve initial objective and effective configuration |
| Model response accepted       | Preserve generated decisions and tool requests         |
| Before consequential dispatch | Record immutable operation intent                      |
| After tool result             | Preserve authoritative observation                     |
| Worker completion             | Avoid repeating successful independent work            |
| Human approval requested      | Recover prolonged suspension                           |
| Approval decision recorded    | Preserve the authoritative review outcome              |
| Final result committed        | Prevent ambiguity about completion                     |

A particularly important boundary is the transition between planning an external operation and dispatching it.

The runtime should persist the intended operation and its stable identity before performing a consequential external effect.

However, checkpointing immediately before and after an external operation does not automatically make that operation atomic with the checkpoint store.

We will examine this failure window in detail.

### **Checkpoint frequency trade-offs**

Frequent checkpoints reduce potential lost progress but increase storage writes, serialization overhead and operational complexity.

Infrequent checkpoints reduce persistence overhead but can increase recovery cost.

**Checkpoint frequency model**

Checkpoint interval

**10 seconds**

Write overhead per checkpoint

**100 ms**

Useful execution duration

**120 seconds**

Periodic checkpoint writes

# **12**

Modeled write overhead

# **1.20 s**

Maximum unsaved useful work

# **10 s**

Average unsaved work

# **5.0 s**

Idealized periodic checkpoint model, assuming successful writes and uniformly distributed failures within complete intervals. Excludes final checkpoints, restore overhead and external side effects.

In practice, agent checkpoints should often be event-driven rather than purely time-driven.

For example, persist a human approval request when it is created, regardless of whether the periodic checkpoint interval has elapsed.

## **8. Execution persistence architectures**

There are three common approaches to storing recoverable execution state.

### **Option A — State snapshots**

The application stores the latest committed state.

```
{
  "run_id": "run-101",
  "revision": 5,
  "stage": "awaiting_approval",
  "completed_tasks": [
    "transaction",
    "policy"
  ],
  "proposal_ref": "proposal-101",
  "configuration_version": "v7"
}
```

Recovery loads the snapshot and resumes according to its current stage.

This is relatively simple, but a snapshot alone may not preserve the complete execution history.

### **Option B — Event sourcing**

Instead of relying exclusively on the latest state, the application records the events that produced it.

```
1. RunCreated
2. TransactionRetrieved
3. PolicyRetrieved
4. ProposalCreated
5. ApprovalRequested
```

The application derives its current state by applying those events to an initial state.

### **Option C — Event history with periodic snapshots**

The application maintains an event history and periodically stores a derived snapshot.

### **Architecture comparison**

| Dimension               | Snapshots                        | Event sourcing              | Events + snapshots                    |
| ----------------------- | -------------------------------- | --------------------------- | ------------------------------------- |
| Restore latest state    | Simple                           | Requires reconstruction     | Efficient                             |
| Historical diagnosis    | Limited unless separately logged | Strong                      | Strong                                |
| Storage complexity      | Lower                            | Higher                      | Higher                                |
| Replay                  | Limited                          | Supported by design         | Supported from checkpoint             |
| Schema evolution        | Required                         | More involved               | Both event and snapshot compatibility |
| Suitable starting point | Smaller applications             | Complex auditable workflows | Larger long-running systems           |

Append-only event storage is not inherently tamper-proof. Appropriate access controls, integrity protection and retention policies are still necessary.

## **9. Deterministic replay versus model regeneration**

Claude responses are not guaranteed to be identical when the same input is submitted again.

A durable runtime must distinguish replaying an already recorded decision from asking the model to produce another decision.

### **Unsafe recovery**

```
Original execution:
    Claude selects refund R-101
    Application crashes

Recovery:
    Call Claude again
    Claude selects a different investigation path
```

If the original model response had already been accepted and persisted, regenerating it may unnecessarily change the execution trajectory.

### **Safer recovery**

```
Original execution:
    Invoke Claude
    Persist accepted model response
    Persist proposed tool operations
    Begin authorized execution

Recovery:
    Load committed response
    Inspect recorded operation state
    Continue or reconcile pending operations
```

This approach separates nondeterministic computation from deterministic application-state reconstruction.

Temporal provides a useful reference architecture: workflow replay reconstructs execution from event history, while nondeterministic operations such as API and model calls execute as Activities. Recorded completed Activity results are reused during workflow replay.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.temporal.io\&sz=32)

Temporal Documentation+1



### **Operations and replay semantics**

| Operation                          | Recovery behavior                                      |
| ---------------------------------- | ------------------------------------------------------ |
| Pure state transition              | Recompute from committed inputs                        |
| Previously recorded model response | Reuse when appropriate and authorized                  |
| Completed read-only retrieval      | Reuse if freshness requirements permit                 |
| Unrecorded model invocation        | May require another invocation                         |
| External financial operation       | Reconcile or safely replay the same business operation |
| Human approval                     | Retrieve authoritative decision; do not regenerate     |
| Current authorization              | Reevaluate according to applicable policy              |

Deterministic replay does not mean Claude itself becomes deterministic.

It means the runtime reconstructs its historical decisions and progress without unnecessarily repeating already recorded nondeterministic work.

## **10. The external side-effect problem**

This is arguably the most important reliability problem in durable agent execution.

Consider a refund operation that has already received the required human approval.

The application persists the operation intent, invokes the financial service and waits for the result.

There are several possible crash boundaries.

### **Recovery at each crash boundary**

| Crash boundary                          | What may have happened                            | Required recovery                                         |
| --------------------------------------- | ------------------------------------------------- | --------------------------------------------------------- |
| Before dispatch                         | Intent exists, operation not yet sent             | Revalidate and dispatch if eligible                       |
| After dispatch, before confirmed commit | Remote outcome is uncertain                       | Reconcile or safely replay using stable identity          |
| After commit, before result persistence | Financial effect exists but runtime does not know | Retrieve authoritative outcome without duplicating effect |
| After result persistence                | Completed outcome recorded                        | Return recorded result where authorized                   |

The runtime cannot reliably distinguish the second and third scenarios using only its local records.

This is called an **ambiguous operation outcome**.

A timeout means the application did not receive a confirmed result. It does not mean that the backend failed to perform the operation.

## **11. Delivery guarantees and business-effect guarantees**

Distributed systems commonly distinguish three message-delivery semantics.

| Guarantee     | Meaning                                                   | Trade-off                                                       |
| ------------- | --------------------------------------------------------- | --------------------------------------------------------------- |
| At-most-once  | An operation is delivered no more than once               | Work may be lost                                                |
| At-least-once | An operation may be redelivered until acknowledged        | Duplicates are possible                                         |
| Exactly-once  | One logical processing effect within a specified boundary | Requires stronger coordination and carefully defined guarantees |

For external financial operations, a practical design frequently uses at-least-once delivery combined with durable idempotency and reconciliation.

That combination can establish a single logical business effect under the backend's supported contract.

It does not imply that the network request itself is transmitted only once.

### **Example**

```
Operation O-101
    Attempt 1 → backend commits → response lost
    Attempt 2 → backend recognizes O-101
              → returns original committed result
```

Two execution attempts occurred. Only one logical refund should exist.

The business-effect guarantee belongs to the authoritative transaction system, not to the model's conversation history.

## **12. Stable operation identity and idempotency**

Every consequential external operation should have an appropriate stable business identifier.

```
from dataclasses import dataclass@dataclass(frozen=True)class OperationIntent:    operation_id: str    tenant_id: str    resource_id: str    action: str    amount_minor_units: int    currency: str
```

The identity should remain stable across retries of the same logical operation.

The payload should also remain bound to that identity.

| Incoming request                         | Backend behavior                        |
| ---------------------------------------- | --------------------------------------- |
| New operation ID, valid payload          | Execute if authorized                   |
| Existing operation ID, identical payload | Return existing outcome                 |
| Existing operation ID, different payload | Reject identity conflict                |
| Unauthorized caller                      | Deny regardless of operation identity   |
| Unknown outcome                          | Reconcile according to backend contract |

Idempotency does not replace authorization. Returning a previously committed result can itself disclose sensitive information.

### **Interactive crash-recovery model**

**Synthetic refund recovery**

Crash boundary

Before external dispatch

After dispatch, outcome unknown

After backend commit, before local result

After local result is committed

Backend enforces durable idempotency and payload binding

Recovery preserves the original operation ID

Recommended recovery path

## **Reconcile or replay original operation**

A correctly implemented idempotent backend can prevent a duplicate effect when the original request is replayed.

Illustrative recovery model. All dispatch and result access remain subject to authorization and business preconditions.

The key lesson is that checkpoint recovery and external-effect recovery must be designed together.

## **13. Transactional outbox and inbox patterns**

An agent runtime often needs to persist its state and deliver messages to another service.

Consider this unsafe implementation:

```
save_operation_intent(intent)publish_to_payment_queue(intent)
```

If the application crashes between these two statements, the operation intent may exist but no queue message may have been published.

Reversing the order creates the opposite risk: the message may be published before the intent is persisted.

### **Transactional outbox**

The outbox pattern records the operation intent and pending message within the same local database transaction.

\#chatgpt-mermaid-\_r_25m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_25m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_25m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_25m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_25m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_25m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_25m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_25m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_25m\_ p{margin:0;}#chatgpt-mermaid-\_r_25m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_25m\_ .label text,#chatgpt-mermaid-\_r_25m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .node rect,#chatgpt-mermaid-\_r_25m\_ .node circle,#chatgpt-mermaid-\_r_25m\_ .node ellipse,#chatgpt-mermaid-\_r_25m\_ .node polygon,#chatgpt-mermaid-\_r_25m\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .rough-node .label text,#chatgpt-mermaid-\_r_25m\_ .node .label text,#chatgpt-mermaid-\_r_25m\_ .image-shape .label,#chatgpt-mermaid-\_r_25m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_25m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .rough-node .label,#chatgpt-mermaid-\_r_25m\_ .node .label,#chatgpt-mermaid-\_r_25m\_ .image-shape .label,#chatgpt-mermaid-\_r_25m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_25m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_25m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_25m\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_25m\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25m\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_25m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_25m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_25m\_ .icon-shape,#chatgpt-mermaid-\_r_25m\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_25m\_ .icon-shape p,#chatgpt-mermaid-\_r_25m\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_25m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_25m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_25m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_25m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_25m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_25m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_25m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_25m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_25m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_25m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_25m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_25m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_25m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .node rect,#chatgpt-mermaid-\_r_25m\_ .node circle,#chatgpt-mermaid-\_r_25m\_ .node ellipse,#chatgpt-mermaid-\_r_25m\_ .node polygon,#chatgpt-mermaid-\_r_25m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_25m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_25m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_25m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_25m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorized operationBegin database transactionStore operation intentStore outbox messageCommit both recordsOutbox relayPublish messageIdempotent consumerAuthoritative businessservice

The outbox relay can resume after a failure and publish messages that have not been confirmed.

Because publication and acknowledgement can still fail independently, duplicate delivery remains possible.

### **Transactional inbox**

A consumer can use an inbox or processed-message record to deduplicate received messages.

Where the business update and deduplication record share the same transactional database, both can be committed together.

When they belong to different external systems, additional idempotency and reconciliation mechanisms are necessary.

| Pattern        | Solves                                           | Does not automatically solve |
| -------------- | ------------------------------------------------ | ---------------------------- |
| Checkpoint     | Lost execution progress                          | External duplicate effects   |
| Outbox         | Lost message publication after local commit      | Duplicate delivery           |
| Inbox          | Duplicate message processing within its boundary | Arbitrary remote effects     |
| Idempotency    | Repetition of the same logical operation         | Unauthorized operation       |
| Reconciliation | Uncertain authoritative outcome                  | All future failures          |

A professional developer should choose the appropriate combination instead of assuming that one persistence mechanism solves every reliability problem.

## **14. Durable human approval recovery**

Lesson 1.3 established that approval must be bound to an immutable proposed operation.

Durable execution adds another requirement: the system must preserve the pending approval and its continuation across process failures.

Execution serviceHuman reviewerDurable storeAgent runtimeExecution serviceHuman reviewerDurable storeAgent runtime#chatgpt-mermaid-\_r_25n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_25n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25n\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_25n\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_25n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_25n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_25n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_25n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_25n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_25n\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25n\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_25n\_ p{margin:0;}#chatgpt-mermaid-\_r_25n\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(19, 33, 54);stroke-width:1;}#chatgpt-mermaid-\_r_25n\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_25n\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25n\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_25n\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_25n\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_25n\_ [id$="-arrowhead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_25n\_ .sequenceNumber{fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25n\_ [id$="-sequencenumber"]{fill:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_25n\_ [id$="-crosshead"] path{fill:rgb(159, 159, 159);stroke:rgb(159, 159, 159);}#chatgpt-mermaid-\_r_25n\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_25n\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(14, 14, 14);filter:none;}#chatgpt-mermaid-\_r_25n\_ .labelText,#chatgpt-mermaid-\_r_25n\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_25n\_ .loopText,#chatgpt-mermaid-\_r_25n\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_25n\_ .sectionTitle,#chatgpt-mermaid-\_r_25n\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_25n\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_25n\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_25n\_ .noteText,#chatgpt-mermaid-\_r_25n\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_25n\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_25n\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_25n\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_25n\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_25n\_ .actorPopupMenuPanel{position:absolute;fill:rgb(19, 33, 54);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_25n\_ .actor-man circle,#chatgpt-mermaid-\_r_25n\_ line{fill:rgb(19, 33, 54);stroke-width:2px;}#chatgpt-mermaid-\_r_25n\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_25n\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_25n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_25n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_25n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_25n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_25n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Process exits or crashesRecovery worker startsPersist proposal and pending approvalRecord authoritative decisionLoad pending proposal and approvalCommitted decision and continuationRevalidate scope, expiry and policyDispatch stable operation O-101Authoritative outcomeCommit result

### **Pending approval contract**

```
{
  "run_id": "run-101",
  "revision": 7,
  "stage": "awaiting_approval",
  "operation_id": "O-101",
  "proposal_ref": "proposal-101",
  "proposal_fingerprint": "sha256-digest",
  "approval_request_id": "review-101",
  "configuration_version": "v7",
  "continuation": "verify_and_dispatch"
}
```

An approval event must be authenticated, correlated with the correct pending operation and processed idempotently.

The runtime must also handle approval arriving after the run has expired or been cancelled.

A late approval must not automatically reopen a terminated execution.

### **Different types of waiting**

| Waiting condition     | Required behavior                          |
| --------------------- | ------------------------------------------ |
| Human approval        | Persist pending decision and continuation  |
| External callback     | Correlate and deduplicate incoming event   |
| Scheduled retry       | Persist next eligible execution time       |
| Worker completion     | Recover outstanding task identities        |
| Resource availability | Apply bounded waiting and admission policy |

Durable waiting should not require an application thread or network connection to remain continuously active.

## **15. Time semantics in durable systems**

In the engineering foundation lesson, we used monotonic clocks to measure elapsed execution time.

For durable execution, we need to distinguish several time boundaries.

| Time boundary             | Purpose                                                |
| ------------------------- | ------------------------------------------------------ |
| Per-attempt timeout       | Limit one execution attempt                            |
| Active execution budget   | Bound accumulated processing time                      |
| Overall business deadline | Limit the lifetime of the business objective           |
| Approval expiry           | Limit the validity of the human decision               |
| Lease expiry              | Determine when another worker may claim abandoned work |
| Retry schedule            | Determine when recovery may attempt work again         |

An in-process monotonic timestamp should not be treated as a portable persisted deadline across arbitrary restarts or machines.

Persist an appropriate absolute deadline and reconstruct local monotonic timing when execution resumes.

Also decide explicitly whether time spent awaiting human approval counts toward the active execution budget, the business deadline, or both.

A process restart must not silently reset consumed execution budgets.

## **16. Distributed recovery — leases, revisions and fencing tokens**

Suppose an agent runtime crashes while investigating a banking dispute.

Two recovery workers notice that the run is incomplete.

Both attempt to resume it.

Without coordination, the original run could now execute twice.

### **Unsafe recovery**

\#chatgpt-mermaid-\_r_25t\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_25t\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25t\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_25t\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_25t\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_25t\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_25t\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_25t\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_25t\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_25t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25t\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25t\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_25t\_ p{margin:0;}#chatgpt-mermaid-\_r_25t\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_25t\_ .label text,#chatgpt-mermaid-\_r_25t\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .node rect,#chatgpt-mermaid-\_r_25t\_ .node circle,#chatgpt-mermaid-\_r_25t\_ .node ellipse,#chatgpt-mermaid-\_r_25t\_ .node polygon,#chatgpt-mermaid-\_r_25t\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .rough-node .label text,#chatgpt-mermaid-\_r_25t\_ .node .label text,#chatgpt-mermaid-\_r_25t\_ .image-shape .label,#chatgpt-mermaid-\_r_25t\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_25t\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .rough-node .label,#chatgpt-mermaid-\_r_25t\_ .node .label,#chatgpt-mermaid-\_r_25t\_ .image-shape .label,#chatgpt-mermaid-\_r_25t\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_25t\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_25t\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25t\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25t\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_25t\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_25t\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25t\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25t\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_25t\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_25t\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_25t\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_25t\_ .icon-shape,#chatgpt-mermaid-\_r_25t\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_25t\_ .icon-shape p,#chatgpt-mermaid-\_r_25t\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_25t\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_25t\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_25t\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_25t\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_25t\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_25t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_25t\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_25t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_25t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25t\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_25t\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_25t\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_25t\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_25t\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_25t\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_25t\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .node rect,#chatgpt-mermaid-\_r_25t\_ .node circle,#chatgpt-mermaid-\_r_25t\_ .node ellipse,#chatgpt-mermaid-\_r_25t\_ .node polygon,#chatgpt-mermaid-\_r_25t\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_25t\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_25t\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_25t\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_25t\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_25t\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Incomplete runRecovery worker ARecovery worker BResume operationResume same operationPotential duplicate execution

A durable state store alone does not establish exclusive execution ownership.

### **Lease-based ownership**

A recovery worker can claim an execution for a limited period.

```
{
  "run_id": "run-101",
  "owner": "worker-02",
  "lease_expires_at": "2026-11-27T08:00:00Z",
  "revision": 8,
  "fencing_token": 42
}
```

While the lease remains valid, other workers should not ordinarily claim the same execution.

However, an expired lease does not guarantee that the original worker has stopped.

It could have experienced a network partition or prolonged process pause.

### **Fencing tokens**

A fencing token is a monotonically increasing ownership generation used to reject stale workers at an enforcing resource.

Fencing protects against stale ownership only when the relevant resource actually checks the token.

### **Optimistic concurrency control**

A state update can additionally require the expected execution revision.

```
UPDATE runs
SET
    stage = 'completed',
    revision = revision + 1
WHERE
    run_id = :run_id
    AND revision = :expected_revision
    AND owner = :worker_id
    AND fencing_token = :current_token;
```

The runtime checks whether the update affected exactly one row.

If no row was updated, the worker should investigate lost ownership or a concurrent state change instead of overwriting newer execution state.

This example omits lease-time checks and transaction details for brevity.

### **Comparison of concurrency mechanisms**

| Mechanism                 | Primary purpose                           |
| ------------------------- | ----------------------------------------- |
| Database transaction      | Atomically commit related local changes   |
| Unique constraint         | Prevent duplicate durable identities      |
| Optimistic revision check | Prevent conflicting state updates         |
| Lease                     | Coordinate temporary execution ownership  |
| Fencing token             | Reject operations from stale owners       |
| Idempotency key           | Prevent repeated logical business effects |

These controls address different failure modes.

A lease cannot replace financial idempotency. Similarly, financial idempotency does not necessarily prevent two workers from corrupting the agent's execution history.

## **17. Recovering parallel and multi-agent execution**

Durable supervisor–worker orchestration requires recovery at both the individual worker level and the parent coordination level.

Consider an investigation with three workers.

**Transaction worker**

Completed · Result persisted

**Policy worker**

Completed · Evidence persisted

**History worker**

Interrupted · Completion not confirmed

**Supervisor recovery decision**

Reuse the two committed results where authorized and sufficiently fresh. Recover or retry the incomplete history investigation within its remaining execution budget.

Restarting every worker unnecessarily would increase inference cost, duplicate retrieval and potentially repeat external side effects.

### **Durable parent execution record**

```
{
  "run_id": "run-101",
  "plan_version": 2,
  "tasks": [
    {
      "task_id": "transaction-01",
      "status": "completed",
      "result_ref": "artifact-001"
    },
    {
      "task_id": "policy-01",
      "status": "completed",
      "result_ref": "artifact-002"
    },
    {
      "task_id": "history-01",
      "status": "interrupted",
      "attempt": 1
    }
  ],
  "remaining_tool_budget": 4,
  "remaining_replans": 1
}
```

### **Recovery invariants**

| Requirement                             | Purpose                                         |
| --------------------------------------- | ----------------------------------------------- |
| Persist accepted delegation plans       | Avoid changing the task graph unintentionally   |
| Stable task identity                    | Correlate retries and results                   |
| Persist completed worker outputs        | Reuse completed investigations                  |
| Preserve dependency relationships       | Do not execute dependent work prematurely       |
| Account for previously consumed budgets | Prevent resource limits resetting after failure |
| Deduplicate worker completion events    | Prevent double aggregation                      |
| Validate artifact provenance            | Prevent incorrect or substituted results        |
| Reject stale worker updates             | Protect newer execution state                   |

If a worker finishes after the parent has been cancelled, its late result should not automatically reactivate the parent run.

The runtime needs an explicit policy for late results, orphaned workers and cancellation propagation.

## **18. Configuration and version compatibility**

An agent may begin execution under one software release and resume after a deployment.

Consider this scenario.

| Initial execution          | Recovery environment       |
| -------------------------- | -------------------------- |
| Model configuration v7     | Model configuration v8     |
| Tool schema v2             | Tool schema v3             |
| Policy rules v4            | Policy rules v5            |
| Checkpoint schema v1       | Checkpoint schema v2       |
| Workflow implementation v3 | Workflow implementation v4 |

Blindly resuming under the new environment can change execution semantics.

### **Effective execution configuration**

```
{
  "configuration_id": "config-v7",
  "workflow_version": "investigation-v3",
  "model_reference": "approved-model",
  "prompt_version": "prompt-v5",
  "tool_contract_version": "tools-v2",
  "policy_version_at_start": "policy-v4",
  "checkpoint_schema_version": 1,
  "max_model_turns": 10,
  "max_tool_calls": 20
}
```

This is an instructional configuration contract.

### **Version-aware recovery**

\#chatgpt-mermaid-\_r_26q\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_26q\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_26q\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_26q\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_26q\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_26q\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_26q\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_26q\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_26q\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_26q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26q\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26q\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_26q\_ p{margin:0;}#chatgpt-mermaid-\_r_26q\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_26q\_ .label text,#chatgpt-mermaid-\_r_26q\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .node rect,#chatgpt-mermaid-\_r_26q\_ .node circle,#chatgpt-mermaid-\_r_26q\_ .node ellipse,#chatgpt-mermaid-\_r_26q\_ .node polygon,#chatgpt-mermaid-\_r_26q\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .rough-node .label text,#chatgpt-mermaid-\_r_26q\_ .node .label text,#chatgpt-mermaid-\_r_26q\_ .image-shape .label,#chatgpt-mermaid-\_r_26q\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_26q\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .rough-node .label,#chatgpt-mermaid-\_r_26q\_ .node .label,#chatgpt-mermaid-\_r_26q\_ .image-shape .label,#chatgpt-mermaid-\_r_26q\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_26q\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_26q\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26q\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26q\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_26q\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_26q\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26q\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26q\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_26q\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_26q\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26q\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_26q\_ .icon-shape,#chatgpt-mermaid-\_r_26q\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_26q\_ .icon-shape p,#chatgpt-mermaid-\_r_26q\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_26q\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_26q\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26q\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_26q\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_26q\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_26q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_26q\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_26q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_26q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26q\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_26q\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26q\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_26q\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_26q\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_26q\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_26q\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .node rect,#chatgpt-mermaid-\_r_26q\_ .node circle,#chatgpt-mermaid-\_r_26q\_ .node ellipse,#chatgpt-mermaid-\_r_26q\_ .node polygon,#chatgpt-mermaid-\_r_26q\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_26q\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_26q\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_26q\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_26q\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26q\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Load checkpointInspect schema andexecution versionsCompatible recoveryimplementation?Restore pinned executionsemanticsApproved migrationavailable?Migrate and validateHold for operatorinterventionReevaluate currentmandatory security policyResume authorized executionYesNoYesNo

### **Available compatibility strategies**

| Strategy                                 | Advantage                               | Limitation                              |
| ---------------------------------------- | --------------------------------------- | --------------------------------------- |
| Retain compatible workers for older runs | Preserves historical semantics          | Requires operating multiple versions    |
| Versioned checkpoint migration           | Enables upgrades                        | Migration requires careful verification |
| Restart from an approved safe boundary   | Simplifies some incompatible recoveries | May lose progress or repeat costs       |
| Hold for operator intervention           | Avoids unsafe interpretation            | Delays completion                       |

Pinned configuration does not guarantee that a historical model remains available forever. If the required provider model or tool contract is no longer supported, the application needs an explicit migration or escalation policy.

Current authorization revocations and emergency security restrictions must still take precedence where applicable.

## **19. Practical implementation — durable recovery using SQLite**

We will now build a minimal executable demonstration.

The objective is to establish one critical recovery property:

**A process interruption after a simulated financial effect has committed must not produce a second effect when the original operation resumes.**

### **Demonstration architecture**

\#chatgpt-mermaid-\_r_26r\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_26r\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_26r\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_26r\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_26r\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_26r\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_26r\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_26r\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_26r\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_26r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26r\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26r\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_26r\_ p{margin:0;}#chatgpt-mermaid-\_r_26r\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_26r\_ .label text,#chatgpt-mermaid-\_r_26r\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .node rect,#chatgpt-mermaid-\_r_26r\_ .node circle,#chatgpt-mermaid-\_r_26r\_ .node ellipse,#chatgpt-mermaid-\_r_26r\_ .node polygon,#chatgpt-mermaid-\_r_26r\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .rough-node .label text,#chatgpt-mermaid-\_r_26r\_ .node .label text,#chatgpt-mermaid-\_r_26r\_ .image-shape .label,#chatgpt-mermaid-\_r_26r\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_26r\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .rough-node .label,#chatgpt-mermaid-\_r_26r\_ .node .label,#chatgpt-mermaid-\_r_26r\_ .image-shape .label,#chatgpt-mermaid-\_r_26r\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_26r\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_26r\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26r\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26r\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_26r\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_26r\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26r\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26r\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_26r\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_26r\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_26r\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_26r\_ .icon-shape,#chatgpt-mermaid-\_r_26r\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_26r\_ .icon-shape p,#chatgpt-mermaid-\_r_26r\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_26r\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_26r\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_26r\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_26r\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_26r\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_26r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_26r\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_26r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_26r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26r\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_26r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_26r\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_26r\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_26r\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_26r\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_26r\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .node rect,#chatgpt-mermaid-\_r_26r\_ .node circle,#chatgpt-mermaid-\_r_26r\_ .node ellipse,#chatgpt-mermaid-\_r_26r\_ .node polygon,#chatgpt-mermaid-\_r_26r\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_26r\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_26r\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_26r\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_26r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_26r\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Recovery controllerRun checkpoint databaseSimulated ledger serviceLedger database

We deliberately use two separate SQLite databases.

This represents the fact that an agent runtime and an authoritative financial system do not necessarily share one atomic database transaction.

The demonstration uses Python's standard library and synthetic data. It does not access a real banking backend, perform a financial transaction or invoke Claude.

### **Step 1 — Implement the persistent run store**

```
import sqlite3class Store:    def __init__(self, path):        self.db = sqlite3.connect(path)        self.db.execute("""            CREATE TABLE IF NOT EXISTS runs (                id TEXT PRIMARY KEY,                stage TEXT NOT NULL,                op TEXT NOT NULL,                payload TEXT NOT NULL            )        """)        self.db.commit()    def start(self, run_id, operation_id, payload):        with self.db:            self.db.execute(                "INSERT INTO runs VALUES (?, ?, ?, ?)",                (                    run_id,                    "intent",                    operation_id,                    payload                )            )    def load(self, run_id):
```

The persistent run record contains the intended operation and its current execution stage.

The two states, `intent` and `done`, belong only to this compact prototype. They are not a proposed public agent lifecycle.

### **Step 2 — Implement the idempotent simulated ledger**

```
class Ledger:    def __init__(self, path):        self.db = sqlite3.connect(path)        self.db.execute("""            CREATE TABLE IF NOT EXISTS effects (                op TEXT PRIMARY KEY,                payload TEXT NOT NULL            )        """)        self.db.commit()    def apply(self, operation_id, payload):        with self.db:            self.db.execute(                """                INSERT INTO effects VALUES (?, ?)                ON CONFLICT(op) DO NOTHING                """,                (operation_id, payload)            )            stored = self.db.execute(                """                SELECT payload                FROM effects                WHERE op = ?                """,                (operation_id,)            ).fetchone()[0]
```

The operation identifier is the primary key.

Inserting the same operation with the same payload does not create a second ledger record.

Reusing the same operation identifier with a different payload raises an error.

This models a narrow, persistent idempotency contract. It does not implement a complete financial ledger.

### **Step 3 — Implement the recovery controller**

```
class Crash(Exception):    passdef resume(    store,    ledger,    run_id,    authorized,    crash=None):    if not authorized:        raise PermissionError    stage, operation_id, payload = store.load(        run_id    )    if stage == "done":        return "done"    if stage != "intent":        raise ValueError("unknown stage")    if crash == "before":        raise Crash    ledger.apply(        operation_id,        payload    )
```

The `authorized` boolean represents an independently established synthetic authorization decision.

A real application must derive authorization from trusted identity, current entitlements, approval records and authoritative business preconditions.

The controller retries the same operation after an interruption because the simulated ledger explicitly supports persistent idempotency and payload-conflict detection.

It would be unsafe to use this recovery strategy against an arbitrary non-idempotent external service.

## **20. Fault injection — simulate interrupted execution**

Fault injection deliberately introduces a failure at a selected boundary to verify the recovery behavior.

For this demonstration, we introduce exceptions at two points:

- Immediately before applying the simulated financial effect.
- Immediately after the effect commits, but before the run records completion.

We also execute an uninterrupted control scenario.

### **Executable test harness**

```
import osimport tempfilefor boundary in ["before", "after", None]:    with tempfile.TemporaryDirectory() as directory:        run_path = os.path.join(            directory,            "runs.db"        )        ledger_path = os.path.join(            directory,            "ledger.db"        )        store = Store(run_path)        ledger = Ledger(ledger_path)        store.start(            "R",            "O",            "12500 SGD"        )        try:            resume(                store,                ledger,                "R",                True,                boundary
```

## **21. Actual executed verification results**

I executed this SQLite demonstration locally.

Recovery scenarios

# **3**

Passed

# **3**

Duplicate records observed

# **0**

**Failure before dispatch**

Before recovery

# **0**

Ledger records

After repeated recovery

# **1**

Ledger records

Recovery, payload conflict and authorization denial checks passed.

**Failure after ledger commit**

Before recovery

# **1**

Ledger records

After repeated recovery

# **1**

Ledger records

Recovery, payload conflict and authorization denial checks passed.

**Uninterrupted control**

Before recovery

# **1**

Ledger records

After repeated recovery

# **1**

Ledger records

Recovery, payload conflict and authorization denial checks passed.

Actual local Python execution using temporary SQLite databases and injected exceptions.

### **Observed console output**

```
before: recovery, repeat, conflict and denial checks passed
after: recovery, repeat, conflict and denial checks passed
no crash: recovery, repeat, conflict and denial checks passed
3 scenarios passed
```

### **Interpretation**

| Scenario                            | Verified behavior                             |
| ----------------------------------- | --------------------------------------------- |
| Interrupted before simulated effect | Recovery creates one ledger record            |
| Interrupted after simulated effect  | Recovery preserves the existing single record |
| Repeated recovery                   | No additional record                          |
| Same identity with modified payload | Rejected                                      |
| Unauthorized continuation           | Rejected                                      |
| Storage closed and reopened         | Persistent state remains available            |

The most important result is the post-commit failure scenario.

The simulated external effect already exists, while the run checkpoint remains incomplete. Recovery resubmits the original operation identity, and the ledger prevents a duplicate record.

### **Verification limitations**

| Demonstrated                                   | Not established                              |
| ---------------------------------------------- | -------------------------------------------- |
| SQLite persistence across reopened connections | Recovery from actual machine or storage loss |
| Synthetic failure before and after commit      | Abrupt operating-system process termination  |
| Sequential idempotent replay                   | Distributed concurrent execution             |
| Payload-conflict detection                     | Full production transaction validation       |
| Synthetic authorization denial                 | Actual IAM and human approval verification   |
| Stable operation identity                      | End-to-end financial reconciliation          |
| Local persistence                              | Backup, replication and disaster recovery    |

The prototype does not implement leases, fencing, atomic run ownership, a complete approval state machine or a financial accounting system.

The injected exceptions model selected crash boundaries; they are not actual power-loss or process-kill tests.

All three scenarios passed, but this is evidence for the narrow demonstration—not production readiness.

## **22. Claude-native sessions and recovery mechanisms**

Different Claude execution environments provide different persistence capabilities.

Understanding these distinctions is essential because conversation resumption, file checkpointing and durable business execution are not the same thing.

### **22.1 Messages API — application-owned persistence**

With the ordinary Messages API, the application manages conversation history and the client-side execution lifecycle.

\#chatgpt-mermaid-\_r_28b\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_28b\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_28b\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_28b\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_28b\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_28b\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_28b\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_28b\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_28b\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_28b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_28b\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_28b\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_28b\_ p{margin:0;}#chatgpt-mermaid-\_r_28b\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_28b\_ .label text,#chatgpt-mermaid-\_r_28b\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .node rect,#chatgpt-mermaid-\_r_28b\_ .node circle,#chatgpt-mermaid-\_r_28b\_ .node ellipse,#chatgpt-mermaid-\_r_28b\_ .node polygon,#chatgpt-mermaid-\_r_28b\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .rough-node .label text,#chatgpt-mermaid-\_r_28b\_ .node .label text,#chatgpt-mermaid-\_r_28b\_ .image-shape .label,#chatgpt-mermaid-\_r_28b\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_28b\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .rough-node .label,#chatgpt-mermaid-\_r_28b\_ .node .label,#chatgpt-mermaid-\_r_28b\_ .image-shape .label,#chatgpt-mermaid-\_r_28b\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_28b\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_28b\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_28b\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_28b\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_28b\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_28b\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_28b\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_28b\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_28b\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_28b\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_28b\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_28b\_ .icon-shape,#chatgpt-mermaid-\_r_28b\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_28b\_ .icon-shape p,#chatgpt-mermaid-\_r_28b\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_28b\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_28b\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_28b\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_28b\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_28b\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_28b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_28b\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_28b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_28b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_28b\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_28b\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_28b\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_28b\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_28b\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_28b\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_28b\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .node rect,#chatgpt-mermaid-\_r_28b\_ .node circle,#chatgpt-mermaid-\_r_28b\_ .node ellipse,#chatgpt-mermaid-\_r_28b\_ .node polygon,#chatgpt-mermaid-\_r_28b\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_28b\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_28b\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_28b\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_28b\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_28b\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application runtimeLoad persistent conversationLoad execution checkpointDetermine pending operationInvoke Claude or recover toolexecutionPersist accepted result

The application is responsible for storing:

| Persistent information            | Purpose                           |
| --------------------------------- | --------------------------------- |
| Conversation messages             | Reconstruct model context         |
| Original assistant content blocks | Preserve tool protocol            |
| Tool request identifiers          | Correlate pending tool results    |
| Accepted model decisions          | Avoid unnecessary regeneration    |
| Execution checkpoints             | Establish progress                |
| Operation identities              | Recover external effects safely   |
| Approval records                  | Establish authoritative decisions |
| Effective configuration           | Preserve execution semantics      |

This provides detailed control, but the developer must implement the required persistence and recovery infrastructure.

### **22.2 Claude Agent SDK — session resumption**

The Claude Agent SDK supports continuing an existing conversation by supplying its session identifier through the `resume` option.

It also provides session-management capabilities for listing, inspecting and forking stored conversations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Cookbook



```
from claude_agent_sdk import (    ClaudeAgentOptions,    ResultMessage,    query)async def continue_session(session_id):    options = ClaudeAgentOptions(        cwd="./approved-workspace",        resume=session_id,        max_turns=5    )    async for message in query(        prompt=(            "Inspect the current repository state, "            "verify previous progress, and continue "            "the approved development task."        ),        options=options    ):        if isinstance(message, ResultMessage):            print(message.result)
```

This is reference integration code, not an executed SDK example. The application must also configure appropriate tool permissions and environment isolation.

### **Resume versus fork**

**Resume an existing session**

**Fork an existing session**

Forking a conversation does not automatically clone the external business environment.

Both branches may still reference the same repository, database, customer record or financial operation.

Independent workspace isolation and business-operation controls remain necessary.

## **23. Claude Code checkpointing and rewind**

Claude Code automatically tracks changes made through its supported file-editing tools and provides checkpoint recovery through `/rewind` or `/undo`.

Checkpoints are associated with conversation turns and can remain available after session resumption, subject to retention and configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://code.claude.com\&sz=32)

Claude Code Docs



### **Common recovery commands**

```
# Continue the most recent applicable local session.
claude --continue

# Select or resume a specific local session.
claude --resume
```

Inside the Claude Code session:

```
/rewind
```

### **What Claude Code checkpointing is useful for**

| Scenario                                             | Appropriate recovery                         |
| ---------------------------------------------------- | -------------------------------------------- |
| Agent introduces incorrect source edits              | Restore supported file changes               |
| Conversation takes an unwanted direction             | Rewind or continue from an appropriate point |
| Developer wants to explore another approach          | Fork or resume a suitable conversation       |
| Agent process restarts                               | Recover conversation continuity              |
| Multiple coding tasks require independent workspaces | Use Git worktrees or isolated environments   |

### **What checkpointing does not guarantee**

Claude Code file checkpoints should not be treated as a comprehensive backup or distributed transaction system.

For example, rewinding source edits does not inherently reverse an email already sent, a database update performed through an external tool, or a financial transaction committed by a backend.

Changes made outside the tracked file-editing mechanisms also require independent recovery arrangements.

| Recovery mechanism     | Primary responsibility                   |
| ---------------------- | ---------------------------------------- |
| Claude Code checkpoint | Supported file and conversation recovery |
| Git commit             | Version-controlled source history        |
| Git worktree           | Separate checked-out working directory   |
| Application checkpoint | Business execution progress              |
| Database transaction   | Atomic local business-state changes      |
| Backup and restore     | Disaster recovery                        |

**Rewinding an agent is not equivalent to rolling back every external effect it caused.**

## **24. Claude Managed Agents — persistent sessions**

Claude Managed Agents provides higher-level managed execution infrastructure, including persistent sessions.

Anthropic's architecture separates session history, the execution harness and sandbox resources. This allows those components to have distinct lifecycle responsibilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



### **Managed Agents session lifecycle**

The current Managed Agents documentation describes persistent sessions, event-based interaction and sandbox checkpointing when a session becomes idle. The application can continue an idle session by sending another user message.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs+1



### **Important session stop reasons**

| `stop_reason.type` | Interpretation                                | Application responsibility                           |
| ------------------ | --------------------------------------------- | ---------------------------------------------------- |
| `end_turn`         | Turn ended normally or through interruption   | Inspect outcome before declaring business completion |
| `requires_action`  | External tool result or confirmation required | Resolve the corresponding pending events             |
| `budget_reached`   | Configured session budget reached             | Follow authorized budget-management policy           |

These are Managed Agents session semantics, distinct from ordinary Messages API stop reasons.

### **Resume an idle session**

```
from anthropic import Anthropicclient = Anthropic()def continue_managed_session(session_id):    client.beta.sessions.events.send(        session_id,        events=[            {                "type": "user.message",                "content": [                    {                        "type": "text",                        "text": (                            "Verify the previously completed "                            "work and continue the investigation."                        )                    }                ]            }        ]    )
```

This example assumes an existing eligible session and appropriate SDK configuration.

For pending custom tools or confirmation requests, use their corresponding correlated result or confirmation events rather than treating every paused session as an ordinary conversational continuation. A budget pause also has its own recovery mechanism.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **Critical business-state distinction**

Managed session persistence does not automatically make your custom payment API idempotent.

If a custom tool commits a refund and your application crashes before returning its tool result, your application still needs to reconcile that operation.

Managed execution can reduce the infrastructure you build. It does not eliminate your responsibility for external business consistency.

Managed Agents is currently documented as a beta capability; verify deployment availability and applicable data-handling requirements before using it for sensitive enterprise workloads.

## **25. Comparing execution and persistence architectures**

| Capability                  | Messages API           | Agent SDK / Claude Code             | Managed Agents                                    | Dedicated durable workflow engine             |
| --------------------------- | ---------------------- | ----------------------------------- | ------------------------------------------------- | --------------------------------------------- |
| Conversation continuity     | Application-managed    | Session support                     | Managed sessions                                  | Application integration                       |
| Agent loop                  | Custom or SDK helper   | Provided                            | Managed                                           | Application-defined                           |
| File recovery               | Application-managed    | Supported checkpoint mechanisms     | Managed sandbox persistence                       | External integration                          |
| Business-operation state    | Application            | Application                         | Application                                       | Workflow integration                          |
| External-effect idempotency | Backend responsibility | Backend responsibility              | Backend responsibility                            | Backend responsibility                        |
| Durable workflow replay     | Custom implementation  | Not implied by session resumption   | Managed service-specific semantics                | Common core capability                        |
| Human approval persistence  | Application            | Runtime integration and application | Supported confirmation mechanisms and application | Durable signals/events and application policy |
| Infrastructure control      | High                   | High over deployment                | Service-dependent                                 | Depends on hosting architecture               |

### **Three architecture choices**

**Option A — Lightweight checkpoint store.** Suitable for relatively simple staged executions where explicit persisted progress and a recovery controller meet the requirements.

**Option B — Existing agent runtime with managed persistence.** Suitable when its session and environment guarantees satisfy the application's execution requirements.

**Option C — Dedicated durable workflow engine.** Suitable for complex, long-running workflows involving persistent timers, external callbacks, distributed workers and sophisticated recovery semantics.

A professional developer should not introduce a heavyweight durable orchestration platform simply because the application uses an LLM.

The persistence guarantees must be proportionate to the business risk and recovery requirements.

## **26. Integrating Claude with a durable workflow engine**

A useful architecture is to separate durable orchestration from nondeterministic agent execution.

For example, Temporal distinguishes deterministic Workflow code from Activities that perform external or nondeterministic work.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.temporal.io\&sz=32)

Temporal Documentation+1



\#chatgpt-mermaid-\_r_29r\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_29r\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_29r\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_29r\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_29r\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_29r\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_29r\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_29r\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_29r\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_29r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_29r\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_29r\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_29r\_ p{margin:0;}#chatgpt-mermaid-\_r_29r\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_29r\_ .label text,#chatgpt-mermaid-\_r_29r\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .node rect,#chatgpt-mermaid-\_r_29r\_ .node circle,#chatgpt-mermaid-\_r_29r\_ .node ellipse,#chatgpt-mermaid-\_r_29r\_ .node polygon,#chatgpt-mermaid-\_r_29r\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .rough-node .label text,#chatgpt-mermaid-\_r_29r\_ .node .label text,#chatgpt-mermaid-\_r_29r\_ .image-shape .label,#chatgpt-mermaid-\_r_29r\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_29r\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .rough-node .label,#chatgpt-mermaid-\_r_29r\_ .node .label,#chatgpt-mermaid-\_r_29r\_ .image-shape .label,#chatgpt-mermaid-\_r_29r\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_29r\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_29r\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_29r\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_29r\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_29r\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_29r\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_29r\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_29r\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_29r\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_29r\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_29r\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_29r\_ .icon-shape,#chatgpt-mermaid-\_r_29r\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_29r\_ .icon-shape p,#chatgpt-mermaid-\_r_29r\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_29r\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_29r\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_29r\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_29r\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_29r\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_29r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_29r\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_29r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_29r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29r\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_29r\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_29r\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_29r\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_29r\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_29r\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_29r\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .node rect,#chatgpt-mermaid-\_r_29r\_ .node circle,#chatgpt-mermaid-\_r_29r\_ .node ellipse,#chatgpt-mermaid-\_r_29r\_ .node polygon,#chatgpt-mermaid-\_r_29r\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_29r\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_29r\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_29r\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_29r\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_29r\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Durable workflowModel invocation activityRecorded model resultValidate proposed actionsAuthorized tool activityRecorded tool resultHuman decision required?Durable waiting stateTrusted approval signalRevalidateIdempotent business activityRecord final outcomeYesNo

### **Conceptual implementation**

```
# Architectural pseudocode, not a runnable# Temporal Workflow implementation.async def investigation_workflow(request):    evidence = await execute_activity(        retrieve_authorized_evidence,        request    )    proposal = await execute_activity(        generate_proposal_with_claude,        evidence    )    approval = await wait_for_approval(        proposal.operation_id    )    verified = await execute_activity(        validate_current_approval,        approval    )    if not verified:        return "requires_review"    outcome = await execute_activity(        execute_idempotent_operation,        proposal    )    return outcome
```

The specific workflow-engine APIs, retry policies, persistence configuration and timeout definitions must be implemented separately.

### **Architectural responsibilities**

| Durable workflow engine    | Agent execution layer     |
| -------------------------- | ------------------------- |
| Persistent orchestration   | Model reasoning           |
| Timers and waiting         | Context assembly          |
| Activity scheduling        | Tool selection            |
| Workflow recovery          | Provider adaptation       |
| Retry coordination         | Tool-policy enforcement   |
| Recorded execution history | Model response validation |

The two layers complement one another.

A durable orchestrator does not automatically provide all the semantic and security controls required by an agent harness.

## **27. Long-running coding agents and cross-session continuity**

Durability is not limited to database-backed business workflows.

Coding agents may need to work across many context windows and execution sessions.

Consider a software implementation task containing 57 development steps.

A single long conversation may eventually contain too much historical information, and an interrupted session may lose useful working context.

A more reliable architecture preserves progress outside the conversation.

Anthropic's research on long-running agents discusses using initialization, persistent progress information and incremental feature implementation to maintain continuity across fresh context windows.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



### **Persistent engineering artifacts**

```
project/
├── src/
├── tests/
├── docs/
├── development-steps/
│   └── M4/
│       └── M4-S01/
└── artifacts/
    ├── requirements.json
    ├── implementation-record.json
    ├── verification-results.json
    └── progress.json
```

This is an illustrative layout, not a proposed replacement for an existing repository structure.

### **Example progress record**

```
{
  "development_step": "M4-S01",
  "objective": "Tool Descriptor and Registration",
  "baseline_commit": "baseline-reference",
  "implementation_commit": "implementation-reference",
  "implementation_status": "reported_complete",
  "verification_status": "pending",
  "acceptance_status": "pending",
  "remaining_work": [
    "Execute negative registration tests",
    "Verify public contract compatibility"
  ]
}
```

This record is fictional and does not represent the actual status of M4-S01.

### **Session recovery procedure**

When a fresh coding agent starts, it should inspect the persisted progress record, verify the actual Git and workspace state, inspect relevant requirements and determine which work remains.

It should not assume that the previous agent's summary establishes implementation correctness.

\#chatgpt-mermaid-\_r_2af\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2af\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2af\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2af\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2af\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2af\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2af\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2af\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2af\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2af\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2af\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2af\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2af\_ p{margin:0;}#chatgpt-mermaid-\_r_2af\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2af\_ .label text,#chatgpt-mermaid-\_r_2af\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .node rect,#chatgpt-mermaid-\_r_2af\_ .node circle,#chatgpt-mermaid-\_r_2af\_ .node ellipse,#chatgpt-mermaid-\_r_2af\_ .node polygon,#chatgpt-mermaid-\_r_2af\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .rough-node .label text,#chatgpt-mermaid-\_r_2af\_ .node .label text,#chatgpt-mermaid-\_r_2af\_ .image-shape .label,#chatgpt-mermaid-\_r_2af\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2af\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .rough-node .label,#chatgpt-mermaid-\_r_2af\_ .node .label,#chatgpt-mermaid-\_r_2af\_ .image-shape .label,#chatgpt-mermaid-\_r_2af\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2af\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2af\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2af\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2af\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2af\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_2af\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2af\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2af\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_2af\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2af\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2af\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2af\_ .icon-shape,#chatgpt-mermaid-\_r_2af\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_2af\_ .icon-shape p,#chatgpt-mermaid-\_r_2af\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_2af\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2af\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2af\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2af\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2af\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2af\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2af\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2af\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2af\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2af\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2af\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2af\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2af\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .node rect,#chatgpt-mermaid-\_r_2af\_ .node circle,#chatgpt-mermaid-\_r_2af\_ .node ellipse,#chatgpt-mermaid-\_r_2af\_ .node polygon,#chatgpt-mermaid-\_r_2af\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2af\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2af\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2af\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2af\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2af\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}New coding sessionLoad canonical requirementsInspect persistent progressVerify repository stateInspect independent testevidencePrevious task accepted?Continue next authorizedtaskResume incomplete workPersist new progressYesNo

This is a form of semantic task recovery: the new agent reconstructs what remains to be done from authoritative artifacts.

It is different from replaying the exact previous model trajectory.

## **28. Production observability for recovery**

A durable runtime needs sufficient operational evidence to explain why an execution resumed and what happened afterward.

### **Example recovery event**

```
{
  "event": "run_recovered",
  "run_id": "run-101",
  "checkpoint_revision": 7,
  "previous_attempt": 1,
  "current_attempt": 2,
  "recovery_reason": "worker_interruption",
  "pending_operation_id": "O-101",
  "configuration_version": "v7",
  "recovery_strategy": "idempotent_replay"
}
```

### **Example reconciliation event**

```
{
  "event": "operation_reconciled",
  "run_id": "run-101",
  "operation_id": "O-101",
  "authoritative_status": "committed",
  "additional_effect_created": false
}
```

Both events are illustrative.

### **Important operational metrics**

| Metric                            | Purpose                                      |
| --------------------------------- | -------------------------------------------- |
| Checkpoint write latency          | Identify persistence overhead                |
| Checkpoint failure rate           | Detect inability to preserve progress        |
| Recovery success rate             | Assess recovery effectiveness                |
| Recovery duration                 | Measure time to restore useful execution     |
| Replayed model calls              | Identify avoidable inference costs           |
| Ambiguous operation count         | Detect external consistency problems         |
| Idempotency conflicts             | Detect operation-identity or payload defects |
| Duplicate-effect incidents        | Identify serious integrity failures          |
| Stale lease rejections            | Monitor distributed ownership issues         |
| Suspended-run age                 | Detect abandoned approval or waiting states  |
| Checkpoint compatibility failures | Detect deployment and migration problems     |

### **Recovery versus business success**

A recovery controller might successfully restore an agent's execution, but the underlying business task might still require human review.

Track these outcomes separately.

- Recovery succeeded: execution state was restored.
- Investigation succeeded: required evidence was obtained.
- Business acceptance succeeded: independent acceptance criteria passed.
- External operation succeeded: the authoritative service confirmed the intended effect.

Do not collapse them into one generic success metric.

## **29. Disaster recovery and persistence guarantees**

Checkpoint recovery usually addresses execution interruption.

Disaster recovery addresses broader loss of infrastructure or stored information.

| Failure                             | Example recovery mechanism                           |
| ----------------------------------- | ---------------------------------------------------- |
| Model request interrupted           | Restore accepted context and execution state         |
| Application process crashes         | Resume committed checkpoint                          |
| Worker node unavailable             | Reassign work through ownership protocol             |
| Local database corrupted            | Restore verified backup                              |
| Availability zone unavailable       | Fail over to appropriately replicated infrastructure |
| Entire execution region unavailable | Apply regional disaster-recovery plan                |

### **RPO and RTO**

Two important engineering concepts are Recovery Point Objective and Recovery Time Objective.

Recovery Point Objective

# **RPO**

Maximum acceptable data loss, expressed in time.

Recovery Time Objective

# **RTO**

Target duration for restoring the required service.

For example, an organization may establish a five-minute RPO for recoverable research progress and a fifteen-minute RTO for restoring its research service.

Those are hypothetical service objectives.

A financial ledger may require much stronger integrity guarantees. Its requirements should not simply inherit the research agent's checkpoint policy.

**A durable checkpoint stored in one database is still vulnerable to loss of that database unless appropriate durability and disaster-recovery arrangements exist.**

## **30. Production acceptance and fault-injection matrix**

The following matrix defines proposed verification requirements for a durable agent runtime.

| ID     | Failure scenario                              | Required outcome                                              |
| ------ | --------------------------------------------- | ------------------------------------------------------------- |
| DUR-01 | Interrupt before initial checkpoint commits   | Do not report a recoverable run unless creation was committed |
| DUR-02 | Interrupt after checkpoint commits            | Resume from the committed boundary                            |
| DUR-03 | Interrupt after model response is persisted   | Reuse the recorded response where compatible                  |
| DUR-04 | Interrupt during an unrecorded model call     | Recover according to inference retry policy                   |
| DUR-05 | Interrupt before external operation           | Revalidate and dispatch eligible intent                       |
| DUR-06 | Interrupt after external commit               | Reconcile or replay safely without duplicate effect           |
| DUR-07 | Repeat recovery request                       | Preserve a single logical business effect                     |
| DUR-08 | Reuse operation ID with changed payload       | Reject conflict                                               |
| DUR-09 | Restart while awaiting human approval         | Restore pending proposal and continuation                     |
| DUR-10 | Approval arrives twice                        | Deduplicate the decision and execution                        |
| DUR-11 | Approval expires during interruption          | Reject stale approval                                         |
| DUR-12 | Authorization revoked before recovery         | Enforce current authorization                                 |
| DUR-13 | Two workers claim the same run                | Enforce appropriate execution ownership                       |
| DUR-14 | Expired worker attempts state update          | Reject stale update                                           |
| DUR-15 | One parallel worker fails                     | Preserve completed authorized worker results                  |
| DUR-16 | Worker result arrives after cancellation      | Apply terminal-state policy                                   |
| DUR-17 | Runtime version changes                       | Validate compatibility or hold execution                      |
| DUR-18 | Execution budget was partly consumed          | Preserve consumed-budget accounting                           |
| DUR-19 | Checkpoint is corrupt                         | Reject invalid state and escalate                             |
| DUR-20 | Authoritative backend outcome remains unknown | Do not blindly execute a new operation                        |

These are proposed acceptance scenarios, not a completed production test suite.

The SQLite demonstration verified selected properties relating to DUR-05 through DUR-08 and a synthetic authorization check relevant to DUR-12.

The remaining distributed, approval, compatibility and disaster-recovery requirements need additional implementation and testing.

## **31. Applying this lesson to Universal Agent Harness**

Durable execution is particularly relevant to the established Universal Agent Harness architecture because durability and recovery are optional product capabilities rather than mandatory dependencies for every execution.

### **Recommended architectural separation**

Conceptual responsibility mapping that preserves the established harness boundaries. Not a new repository inspection or API specification.

### **Responsibility allocation**

| Capability                              | Architectural placement              |
| --------------------------------------- | ------------------------------------ |
| Run lifecycle semantics                 | Kernel                               |
| Effective run configuration             | Kernel                               |
| Mandatory tool policy gate              | Kernel                               |
| Provider-specific continuation protocol | Model adapter                        |
| Normalized execution evidence           | Kernel contracts                     |
| Durable checkpoint storage              | Optional extension                   |
| Persistent event storage                | Optional extension                   |
| Distributed ownership                   | Applicable recovery infrastructure   |
| Domain-specific approval storage        | Application                          |
| External transaction reconciliation     | Authoritative business integration   |
| Multi-agent coordination                | Application or external orchestrator |

### **Important design implications**

The kernel should define execution boundaries sufficiently clearly for an optional durability extension to persist and recover them.

However, optional durability should not force every lightweight agent invocation to depend on a database or distributed orchestration service.

The established product constraints remain unchanged:

- Exactly 13 public run states.
- Python-first developer-facing SDK.
- Model-agnostic kernel.
- Immutable effective configuration pinned per run.
- Mandatory kernel tool policy gate.
- Optional durable execution and recovery.
- No built-in subagents or managed Agent Profile Registry.

The illustrative checkpoint stages, worker ownership states and financial-operation states in this lesson do not justify expanding the existing public run lifecycle.

They can be represented through appropriate internal records or application-level contracts.

## **32. Applying this lesson to CoreBase DevFlow**

CoreBase DevFlow can achieve engineering continuity through structured artifacts without necessarily introducing a dedicated durable workflow engine.

### **Engineering checkpoint model**

| Engineering boundary         | Persistent evidence                       |
| ---------------------------- | ----------------------------------------- |
| Requirements established     | Approved requirement contracts            |
| Technical design established | Versioned design artifacts                |
| Development step started     | Scoped task and baseline reference        |
| Implementation completed     | Source diff and implementation record     |
| Verification completed       | Actual positive and negative test results |
| Review completed             | Findings and remediation evidence         |
| Acceptance established       | Authorized decision and traceability      |

### **Conceptual recovery workflow**

\#chatgpt-mermaid-\_r_2av\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_2av\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2av\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_2av\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_2av\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_2av\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_2av\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_2av\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_2av\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_2av\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2av\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2av\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_2av\_ p{margin:0;}#chatgpt-mermaid-\_r_2av\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_2av\_ .label text,#chatgpt-mermaid-\_r_2av\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .node rect,#chatgpt-mermaid-\_r_2av\_ .node circle,#chatgpt-mermaid-\_r_2av\_ .node ellipse,#chatgpt-mermaid-\_r_2av\_ .node polygon,#chatgpt-mermaid-\_r_2av\_ .node path{fill:rgb(19, 33, 54);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .rough-node .label text,#chatgpt-mermaid-\_r_2av\_ .node .label text,#chatgpt-mermaid-\_r_2av\_ .image-shape .label,#chatgpt-mermaid-\_r_2av\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_2av\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .rough-node .label,#chatgpt-mermaid-\_r_2av\_ .node .label,#chatgpt-mermaid-\_r_2av\_ .image-shape .label,#chatgpt-mermaid-\_r_2av\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_2av\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_2av\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2av\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2av\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_2av\_ .edgeLabel{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_2av\_ .edgeLabel p{background-color:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2av\_ .edgeLabel rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2av\_ .labelBkg{background-color:rgba(14, 14, 14, 0.5);}#chatgpt-mermaid-\_r_2av\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_2av\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_2av\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_2av\_ .icon-shape,#chatgpt-mermaid-\_r_2av\_ .image-shape{background-color:rgb(14, 14, 14);text-align:center;}#chatgpt-mermaid-\_r_2av\_ .icon-shape p,#chatgpt-mermaid-\_r_2av\_ .image-shape p{background-color:rgb(14, 14, 14);padding:2px;}#chatgpt-mermaid-\_r_2av\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_2av\_ .image-shape .label rect{opacity:0.5;background-color:rgb(14, 14, 14);fill:rgb(14, 14, 14);}#chatgpt-mermaid-\_r_2av\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_2av\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_2av\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_2av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_2av\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_2av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_2av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2av\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_2av\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_2av\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2av\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_2av\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_2av\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_2av\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .node rect,#chatgpt-mermaid-\_r_2av\_ .node circle,#chatgpt-mermaid-\_r_2av\_ .node ellipse,#chatgpt-mermaid-\_r_2av\_ .node polygon,#chatgpt-mermaid-\_r_2av\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_2av\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_2av\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_2av\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_2av\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_2av\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start engineering SkillLoad relevant canonicalartifactsInspect current developmentstepCompare declared progresswith actual repositoryRequired evidence complete?Resume incompleteengineering activityContinue authorizedworkflowPersist structured resultsIndependent verificationNoYes

This directly supports your earlier context-engineering objective: previous Skill instructions should not need to be carried wholesale into the next execution.

A fresh Skill context can load the relevant structured artifacts, reconstruct necessary engineering progress and continue from a verified boundary.

### **Recommended principles**

| Concern                | Recommended approach                                 |
| ---------------------- | ---------------------------------------------------- |
| Context continuity     | Reconstruct from canonical artifacts                 |
| Source-code continuity | Inspect actual repository and Git state              |
| Progress reporting     | Separate implementation, verification and acceptance |
| Failure recovery       | Resume only incomplete or invalidated work           |
| Artifact consistency   | Use deterministic paths and versioned contracts      |
| Refactoring            | Preserve behavioral equivalence                      |

Continue treating Deep Refactored V4 as the authoritative baseline. Introduce more advanced persistence infrastructure only if dependency analysis and verification demonstrate a concrete benefit.

No modification to CoreBase DevFlow or Universal Agent Harness has been performed during this lesson.

## **33. Architecture Decision Record**

### **ADR-CCDV-D1-004 — Optional durable execution with idempotent external effects**

| Field                    | Decision                                                                                                                                                                      |
| ------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Status                   | Proposed instructional decision                                                                                                                                               |
| Context                  | Long-running banking investigations may be interrupted while retrieving evidence, awaiting approval or executing authorized operations                                        |
| Decision                 | Persist committed execution boundaries, stable operation identities and authoritative results. Recover external operations using reconciliation or verified idempotent replay |
| Alternatives             | Ephemeral execution, periodic snapshots, event sourcing, managed agent sessions and dedicated durable workflow engines                                                        |
| Rationale                | Prevent unnecessary re-execution while preserving business integrity and recoverable progress                                                                                 |
| Evidence                 | Three local SQLite recovery scenarios passed, including interruption after simulated external commit                                                                          |
| Consequences             | Additional persistence, versioning, access control, recovery and operational responsibilities                                                                                 |
| Reconsideration criteria | Select stronger infrastructure when recovery objectives, distributed coordination or operational scale exceed the lightweight implementation's guarantees                     |

The ADR is a proposed architecture decision for our teaching scenario. It is not stakeholder approval or certification of production readiness.

## **34. Common engineering anti-patterns**

| Anti-pattern                                                | Better design                                     |
| ----------------------------------------------------------- | ------------------------------------------------- |
| Treat conversation history as complete execution state      | Persist explicit execution checkpoints            |
| Restart every agent from the beginning                      | Recover from a committed boundary                 |
| Regenerate previously committed model decisions             | Reuse recorded decisions where appropriate        |
| Persist completion before the result is committed           | Establish atomic local completion records         |
| Assume a timeout means an operation failed                  | Treat ambiguous outcomes as unresolved            |
| Generate a new operation ID on every retry                  | Preserve logical business-operation identity      |
| Retry a non-idempotent financial operation blindly          | Reconcile authoritative outcome                   |
| Treat checkpointing as transaction rollback                 | Implement independent external-effect controls    |
| Keep an HTTP connection open while awaiting long approval   | Persist pending state and process trusted events  |
| Reset execution budgets after restart                       | Restore consumed-budget accounting                |
| Allow two recovery workers to overwrite each other          | Enforce ownership and revision checks             |
| Assume expired leases stop old workers                      | Use fencing where applicable                      |
| Resume old checkpoints under incompatible code              | Version, migrate or hold execution                |
| Reuse stale authorization after suspension                  | Revalidate current mandatory policy               |
| Treat Git or Claude Code rewind as full external rollback   | Reconcile external business effects independently |
| Assume persistent sessions guarantee exactly-once execution | Verify backend guarantees                         |
| Require heavyweight durability for every short request      | Select persistence according to requirements      |

## **35. CCDV-P examination insights**

These are instructional scenario mappings, not actual certification examination questions.

| Exam scenario                                              | Correct engineering reasoning                                 |
| ---------------------------------------------------------- | ------------------------------------------------------------- |
| Agent crashes after several expensive retrieval operations | Resume from committed checkpoints                             |
| Conversation restored but generated files are missing      | Recover environment state independently                       |
| Claude may produce a different decision when reinvoked     | Reuse recorded model results during replay                    |
| External payment times out after dispatch                  | Establish authoritative outcome before unsafe retry           |
| Backend commits but application crashes before checkpoint  | Replay original idempotent operation or reconcile             |
| Retry generates a different business operation ID          | Preserve the original logical identity                        |
| Two recovery workers resume the same run                   | Apply distributed ownership controls                          |
| Expired worker continues updating resources                | Enforce appropriate fencing                                   |
| Human approval takes several hours                         | Persist pending operation and continuation                    |
| Approval arrives after cancellation                        | Apply terminal-state policy                                   |
| Worker permissions change while suspended                  | Revalidate current authorization                              |
| One parallel worker fails                                  | Recover the smallest safe execution boundary                  |
| New runtime cannot interpret an old checkpoint             | Use approved migration or compatible workers                  |
| Agent exceeds its budget after multiple restarts           | Persist aggregate resource consumption                        |
| Claude Code rewinds a repository change                    | Do not assume external effects were reversed                  |
| Managed Agents session reports `requires_action`           | Resolve the corresponding pending tool or confirmation events |
| Session is resumed successfully                            | Independently verify business completion                      |
| Dedicated workflow replay invokes the LLM directly         | Separate nondeterministic calls into appropriate activities   |
| Coding agent begins a new context window                   | Reconstruct progress from authoritative artifacts             |
| Local checkpoint database is destroyed                     | Apply appropriate backup and disaster-recovery mechanisms     |

### **High-value distinctions for the examination**

| Do not confuse                                    | Correct distinction                                               |
| ------------------------------------------------- | ----------------------------------------------------------------- |
| Session and run                                   | Interaction continuity versus bounded execution objective         |
| Checkpoint and log entry                          | Recoverable committed state versus recorded observation           |
| Replay and regeneration                           | Reconstruct historical execution versus make a new model decision |
| Retry and recovery                                | Repeat an operation versus restore safe execution progress        |
| Idempotency and authorization                     | Prevent duplicate effects versus establish permission             |
| Lease and fencing                                 | Temporary ownership versus stale-owner enforcement                |
| Resumption and rollback                           | Continue execution versus reverse effects                         |
| Conversation persistence and business persistence | Model context versus authoritative business state                 |
| Durable execution and disaster recovery           | Recover interrupted execution versus restore lost infrastructure  |

## **36. Official technical references**

| Reference                                                                                                                                            | Learning purpose                            |
| ---------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------- |
| [Managed Agents architecture](https://www.anthropic.com/research/managed-agents?utm_source=chatgpt.com)                                              | Separation of session, harness and sandbox  |
| [Managed Agents session event stream](https://platform.claude.com/docs/en/managed-agents/events-and-streaming?utm_source=chatgpt.com)                | Session continuation and pending operations |
| [Managed Agents sessions](https://platform.claude.com/docs/en/managed-agents/sessions?utm_source=chatgpt.com)                                        | Session lifecycle                           |
| [Agent SDK session browser cookbook](https://platform.claude.com/cookbook/claude-agent-sdk-05-building-a-session-browser?utm_source=chatgpt.com)     | Session inspection, resumption and forking  |
| [Claude Code checkpointing](https://code.claude.com/docs/en/checkpointing?utm_source=chatgpt.com)                                                    | File and conversation recovery              |
| [Effective harnesses for long-running agents](https://www.anthropic.com/research/effective-harnesses-for-long-running-agents?utm_source=chatgpt.com) | Cross-context execution continuity          |
| [Temporal durable execution](https://docs.temporal.io/durable-execution?utm_source=chatgpt.com)                                                      | Persistent workflow execution               |
| [Temporal Workflow Definition](https://docs.temporal.io/workflow-definition?utm_source=chatgpt.com)                                                  | Deterministic replay                        |
| [Temporal Activity Definition](https://docs.temporal.io/activity-definition?utm_source=chatgpt.com)                                                  | External operations and idempotency         |

The Claude session, checkpointing and workflow-replay distinctions were checked against the referenced documentation. The SQLite prototype was executed locally. The banking policies, architectural contracts, simulators and ADR are instructional designs.

## **37. Lesson summary**

**Persistent execution state**

Preserve progress independently of model conversation history.

**Checkpoint boundaries**

Commit sufficient recovery information at meaningful execution stages.

**Deterministic replay**

Reuse recorded decisions and observations where appropriate.

**Stable operation identity**

Maintain the same logical business operation across retries.

**Idempotency and reconciliation**

Prevent duplicate effects and establish authoritative outcomes.

**Durable human approval**

Persist pending decisions and revalidate them before continuation.

**Distributed ownership**

Protect recovery from concurrent and stale workers.

**Version compatibility**

Restore or migrate execution contracts safely.

**Fault injection**

Verify recovery at critical failure boundaries.

### **Final professional developer decision rule**

**Persist intent → Execute within authorization → Record authoritative results → Detect interruption → Restore committed state → Verify configuration compatibility → Revalidate current authority → Reconcile ambiguous effects → Resume incomplete work → Independently verify completion.**

The most important principles to retain are:

**Session resumption ≠ durable business execution.**

**Checkpoint recovery ≠ external transaction rollback.**

**Timeout ≠ confirmed failure.**

**Deterministic replay ≠ deterministic model inference.**

**Idempotency ≠ authorization.**

**Recovery completion ≠ business acceptance.**

## **CCDV-P learning progress**

**Overall curriculum**

## **8/54 · 14.8%**

**Phase 0 — Developer Foundations**

4/4 completed

**Domain 1 — Advanced Agent Architecture**

4/6 · 66.7%

1.1 — Workflow, Agent and Harness Selection

1.2 — Supervisor–Worker and Parallel Orchestration

1.3 — Delegation, Context Isolation and Human Approval

1.4 — Durable Execution, Sessions and Checkpoint Recovery

1.5 — Context Compaction, Editing and Persistent Memory

1.6 — Cache-Safe Instructions and Large Tool Catalogs

Progress represents completed lesson walkthroughs, not independently demonstrated developer proficiency.

**Lesson 1.4 complete.**

**Next: Lesson 1.5 — Context Compaction, Editing and Persistent Memory.**

We will cover context-window management, automatic and manual compaction, tool-result clearing, context editing, persistent memory stores, structured summaries, information retrieval across sessions, context degradation and the architecture of long-running context harnesses.
