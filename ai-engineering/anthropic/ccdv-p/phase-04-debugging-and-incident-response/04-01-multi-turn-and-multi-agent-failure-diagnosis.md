---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 4.1 — Multi-Turn and Multi-Agent Failure Diagnosis**

**Phase 4 — Debugging, Troubleshooting and Failure Resolution**

In Phase 3, we focused on production observability: distributed tracing, token consumption, cost monitoring, SLIs, SLOs, drift detection and failure-cohort analysis.

Phase 4 focuses on using that evidence to diagnose complex AI application failures, isolate root causes and implement reliable corrective measures.

## **1. Learning objectives**

By the end of this lesson, you should understand:

- Fundamental differences between single-turn, multi-turn and multi-agent failures.
- Conversation state, execution state and context propagation.
- Context degradation and error propagation.
- Agent coordination, delegation and handoff failures.
- Tool execution failures across distributed workflows.
- Distributed trace reconstruction and causal analysis.
- Controlled replay, component isolation and counterfactual testing.
- Recovery strategies and failure prevention.

We will continue using an **Enterprise Banking Assistant powered by Claude** as our reference application.

## **2. Understanding AI failure diagnosis from first principles**

Traditional software applications typically execute explicitly programmed instructions.

An AI application introduces additional uncertainty because an LLM interprets context, selects actions, generates outputs and may make decisions that influence subsequent execution.

This complexity increases significantly when an application supports multiple conversation turns or multiple collaborating agents.

**Single-turn application**

Failure diagnosis primarily concerns one execution.

**Multi-turn application**

A failure in Turn 3 may originate from information introduced in Turn 1.

**Multi-agent application**

A local agent failure can propagate through an otherwise healthy workflow.

| Application type        | Primary diagnostic challenge                                       |
| ----------------------- | ------------------------------------------------------------------ |
| Single-turn             | Determine why a particular request failed                          |
| Multi-turn              | Determine when incorrect context or state was introduced           |
| Multi-agent             | Determine which component caused the failure and how it propagated |
| Multi-turn, multi-agent | Reconstruct both temporal and distributed causal relationships     |

The fundamental principle is that **the location where a failure becomes visible is not necessarily the location where it originates.**

## **3. Multi-turn application architecture**

A multi-turn application maintains continuity across interactions.

Although the application appears to remember previous conversations, each model invocation receives a particular context assembled by the application or supporting platform.

### **3.1 Conversation execution lifecycle**

The state persisted by one turn becomes an input to subsequent turns.

A defect at any stage can influence subsequent interactions.

### **3.2 Different types of state**

| State type               | Purpose                                      | Example                               |
| ------------------------ | -------------------------------------------- | ------------------------------------- |
| Conversation state       | Maintains conversational continuity          | Previous messages                     |
| Task state               | Tracks progress toward an objective          | Compliance review pending             |
| Execution state          | Tracks runtime activity                      | Tool execution completed              |
| Business state           | Represents authoritative domain information  | Approval status                       |
| Security state           | Represents identity and permissions          | Authorized user scope                 |
| Context state            | Represents information supplied to the model | Retrieved policies                    |
| Agent coordination state | Tracks distributed responsibilities          | Assigned agent and completed subtasks |

These states should not be treated as interchangeable.

For example, a conversational statement that a transaction was approved does not establish that an authoritative banking system actually approved it.

### **3.3 Conversation history versus authoritative state**

Suppose an employee asks an assistant to initiate a hypothetical banking workflow.

The assistant responds:

> Your request has been approved.

However, the approval service has actually returned a pending status.

If the next conversation turn relies on the assistant's previous statement, the application may proceed incorrectly.

| Information source             | Recorded status |
| ------------------------------ | --------------- |
| Assistant conversation history | Approved        |
| Authoritative approval service | Pending         |
| Correct business state         | Pending         |

The application must validate authoritative business state instead of trusting generated conversation content.

**Certification principle:** LLM-generated statements are not authoritative execution records.

## **4. Major multi-turn failure modes**

### **4.1 Context loss**

Context loss occurs when information required for a subsequent decision is missing from the model's effective context.

Consider this banking scenario.

Turn 1 — Employee

Retrieve the internal policy for Singapore corporate banking customers.

Assistant

I have retrieved the applicable Singapore corporate banking policy.

Turn 2 — Employee

What approval requirements apply?

Assistant — Incorrect outcome

The assistant retrieves approval requirements for retail banking customers in another jurisdiction.

Lost context: Singapore and corporate banking.

Potential causes include history truncation, lossy conversation summarization, incorrect session retrieval, missing structured state or incorrect context assembly.

The appropriate diagnostic action is to inspect the actual model input for Turn 2, rather than only reviewing the visible conversation.

### **4.2 Context degradation**

Context degradation occurs when important information remains present but becomes less accurate, less clear or less useful over successive transformations.

Consider the following example of a hypothetical internal policy.

| Processing stage           | Policy representation                                                                                |
| -------------------------- | ---------------------------------------------------------------------------------------------------- |
| Original policy            | Transfers above $50,000 require two independent approvers, subject to a documented exception process |
| Initial summary            | Large transfers require two approvers                                                                |
| Compacted summary          | Large transfers require approval                                                                     |
| Later model interpretation | One approval is sufficient                                                                           |

### **Illustrative information degradation**

Original context

100%

First summary

80%

Compacted history

50%

Later interpretation

25%

Conceptual visualization, not a measured information-retention metric.

Repeated summarization can remove critical qualifiers, numeric thresholds, exceptions and decision constraints.

A reliable application should preserve critical business facts separately from free-text summaries.

### **4.3 Stale context**

Stale context occurs when the application uses information that was previously valid but is no longer current.

Examples include expired authentication, outdated retrieved documents, changed account status, obsolete policy versions and previously completed approvals that have since been revoked.

The solution may require refreshing authoritative information, validating freshness metadata or invalidating cached context.

Increasing the model context window does not solve stale information.

### **4.4 Context contamination**

Context contamination occurs when unrelated or inappropriate information enters the effective context.

Potential causes include:

- Incorrect conversation identifiers.
- Cross-session memory retrieval.
- Unrelated previous tasks.
- Improperly scoped shared memory.
- Untrusted retrieved instructions.
- Incorrect tenant filtering.

Cross-tenant context contamination is particularly serious because it may create both incorrect outputs and unauthorized information disclosure.

Preventive controls must include session isolation, authorization-aware retrieval and explicit context provenance.

### **4.5 Instruction drift**

Instruction drift occurs when an application's effective behavioral instructions change unintentionally across turns.

For example, an initial workflow requires supervisor approval before executing a tool. Later context assembly omits that requirement, and the assistant attempts execution without approval.

The appropriate architecture keeps mandatory instructions and execution policies independently enforced rather than depending on the model to remember them.

### **4.6 Error accumulation**

An incorrect assumption generated during an early turn may become accepted context in later turns.

An early incorrect assumption propagates through otherwise successful execution stages.

Correcting only the final response does not address the underlying state corruption.

## **5. Diagnosing multi-turn failures**

### **5.1 Visible conversation versus effective context**

One of the most important distinctions in AI debugging is the difference between what the user sees and what the model actually receives.

| Visible conversation    | Effective model context                 |
| ----------------------- | --------------------------------------- |
| User messages           | System and developer instructions       |
| Assistant responses     | Selected conversation history           |
| Displayed attachments   | Retrieved documents                     |
| Visible tool results    | Tool definitions and execution metadata |
| Conversation continuity | Compacted history and structured state  |
| User-facing text        | Context selected by the application     |

The visible conversation may be complete while the effective model context is missing critical information.

Production diagnosis should therefore inspect authorized context-assembly evidence, including message ordering, truncation decisions, selected document identifiers and prompt versions.

Full confidential prompt capture is not required for every investigation.

### **5.2 First incorrect state transition**

A useful diagnostic method is to identify the earliest point at which actual state diverged from expected state.

| Turn | Expected state          | Actual state           | Diagnosis                 |
| ---- | ----------------------- | ---------------------- | ------------------------- |
| 1    | Corporate customer      | Corporate customer     | Correct                   |
| 2    | Singapore jurisdiction  | Singapore jurisdiction | Correct                   |
| 3    | Two approvers required  | One approver required  | First observed divergence |
| 4    | Pending second approval | Approved               | Propagated failure        |
| 5    | Workflow blocked        | Workflow continued     | Downstream failure        |

The investigation should concentrate on the transition in Turn 3.

However, the team must also determine whether the state entering Turn 3 was already incomplete or corrupted.

### **5.3 Context provenance**

Context provenance records where information originated and how it entered the model context.

For example:

```
{
  "turn_id": "turn-003",
  "context_manifest": [
    {
      "source_type": "system_instruction",
      "version": "v12"
    },
    {
      "source_type": "conversation_summary",
      "version": "summary-002"
    },
    {
      "source_type": "retrieved_document",
      "document_id": "approval-policy",
      "document_version": "v5"
    },
    {
      "source_type": "business_state",
      "state_version": 8
    }
  ]
}
```

This manifest helps answer diagnostic questions:

- Which policy version was supplied?
- Which conversation summary was used?
- Which state version informed the decision?
- Was a required instruction omitted?
- Did the context come from an authorized source?

Context provenance makes diagnosis substantially more reliable without necessarily retaining the full underlying content.

### **5.4 Multi-turn diagnostic workflow**

| Step | Diagnostic action                     | Purpose                                         |
| ---- | ------------------------------------- | ----------------------------------------------- |
| 1    | Reconstruct the complete conversation | Establish the execution timeline                |
| 2    | Identify the first incorrect outcome  | Locate the visible failure                      |
| 3    | Inspect effective model context       | Verify actual model inputs                      |
| 4    | Compare state versions                | Detect missing or corrupted state               |
| 5    | Inspect context transformations       | Identify summarization or truncation defects    |
| 6    | Reproduce the affected turn           | Establish whether the issue is reproducible     |
| 7    | Isolate the responsible component     | Determine the root cause                        |
| 8    | Replay subsequent turns               | Verify that the correction prevents propagation |

Replaying only the final failed message without reconstructing its preceding state may produce misleading results.

## **6. Multi-agent application architecture**

A multi-agent application distributes responsibilities among multiple agents, each potentially possessing different instructions, tools, context and execution permissions.

Anthropic's production research system is one example of an orchestrator-worker architecture in which a lead agent delegates work to specialized subagents. Its engineering experience highlights the importance of coordination, evaluation and production tracing.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic+1



### **6.1 Enterprise banking multi-agent architecture**

Illustrative orchestrator-worker architecture.

### **6.2 Agent responsibilities**

| Agent             | Responsibility                        | Potential failure                         |
| ----------------- | ------------------------------------- | ----------------------------------------- |
| Coordinator       | Understand request and delegate tasks | Incorrect task decomposition              |
| Research agent    | Retrieve authoritative information    | Irrelevant or outdated evidence           |
| Compliance agent  | Evaluate applicable policies          | Incorrect policy interpretation           |
| Operations agent  | Verify authoritative business state   | Incorrect tool selection                  |
| Result integrator | Combine specialist outputs            | Contradictions or omitted findings        |
| Validator         | Verify required constraints           | Incorrect acceptance of an invalid result |

Multi-agent reliability depends not only on the correctness of individual agents but also on the correctness of their interactions.

## **7. Major multi-agent failure modes**

### **7.1 Incorrect task decomposition**

The coordinator breaks a complex objective into incomplete, incorrect or overlapping subtasks.

For example, an employee requests a corporate customer eligibility assessment.

The correct decomposition requires customer verification, jurisdiction identification, applicable policy retrieval, eligibility assessment and approval validation.

However, the coordinator delegates only policy retrieval and eligibility assessment.

The resulting agents may perform their assigned tasks perfectly, but the overall workflow remains incomplete.

**Root cause:** Incorrect orchestration rather than individual specialist performance.

### **7.2 Incorrect agent routing**

The coordinator assigns a task to an inappropriate specialist.

| Task                             | Incorrect routing       | Correct routing  |
| -------------------------------- | ----------------------- | ---------------- |
| Verify approval status           | Research agent          | Operations agent |
| Interpret regulatory policy      | Operations agent        | Compliance agent |
| Retrieve authoritative documents | General reasoning agent | Research agent   |

The diagnostic investigation should inspect routing decisions, agent descriptions, capability metadata and routing constraints.

Replacing the receiving agent's model may not solve an incorrect routing mechanism.

### **7.3 Incomplete handoff**

A handoff transfers responsibilities, context and execution requirements from one agent to another.

An incomplete handoff may omit information necessary for the receiving agent to complete its task correctly.

Incomplete handoff

```
{
  "task": "Check eligibility",
  "customer": "C123"
}
```

Missing jurisdiction, customer segment, policy version and constraints.

Structured handoff

```
{
  "task": "Check eligibility",
  "customer": "C123",
  "segment": "corporate",
  "jurisdiction": "SG",
  "policy_version": "v5",
  "mode": "read_only"
}
```

Explicit task context and execution constraints.

The structured handoff improves diagnosability and reduces ambiguity. It does not itself authorize access or execution; those decisions must be enforced by the runtime.

### **7.4 Semantic contract mismatch**

A semantic contract mismatch occurs when two agents interpret the same information differently.

Suppose the compliance agent returns:

```
{
  "eligible": true,
  "approval_required": true
}
```

The coordinator interprets `eligible: true` as permission to proceed immediately.

However, eligibility and authorization are distinct concepts.

| Field                   | Correct meaning                             |
| ----------------------- | ------------------------------------------- |
| `eligible`              | Meets preliminary eligibility requirements  |
| `approval_required`     | Additional approval must be obtained        |
| `authorized_to_execute` | Execution has been independently authorized |

Schema validation alone may not detect this problem because the output is structurally valid.

The contract must define the business semantics of each field, and the application must enforce the relevant invariants.

### **7.5 Conflicting agent outputs**

Two specialists may return contradictory conclusions.

**Research agent**

Policy version 4 permits the operation.

**Compliance agent**

Policy version 5 requires additional approval.

**Coordinator — Conflict resolution**

Verify source authority and effective date

Identify the applicable policy version

Escalate if the conflict remains unresolved

The coordinator should not resolve such conflicts merely by selecting the more confident answer or averaging the conclusions.

Evidence authority, applicability and freshness should determine the resolution.

### **7.6 Error amplification**

An upstream agent generates an incorrect result. Downstream agents treat it as verified evidence, adding increasingly elaborate analysis based on the original mistake.

Adding more agents does not automatically increase accuracy.

If agents consume correlated incorrect evidence, additional agents can reinforce the original failure rather than independently detect it.

### **7.7 Infinite delegation and execution loops**

An agent may repeatedly delegate a task, retry an unsuccessful operation or request additional information without making progress.

Examples include:

- Agent A delegates to Agent B, which delegates back to Agent A.
- A research agent repeatedly retrieves the same documents.
- A validator repeatedly rejects output without supplying actionable feedback.
- A coordinator repeatedly retries a permanently invalid tool request.

Potential controls include maximum delegation depth, execution-step limits, deadline enforcement, retry classification, cycle detection and progress-based termination.

A maximum token budget alone is insufficient because an agent can still perform undesirable actions before reaching that limit.

### **7.8 Multi-agent state conflicts**

Parallel agents may read and modify the same shared state.

Appropriate engineering mechanisms include optimistic concurrency control, compare-and-swap operations, transactional updates, immutable events, explicit merge rules and single-writer ownership.

This is a distributed systems problem, not primarily a prompt engineering problem.

## **8. Distributed causal tracing**

### **8.1 Why conventional logging is insufficient**

Consider the following logs from a multi-agent execution.

```
Research completed
Validation failed
Compliance completed
Retry initiated
Coordinator completed
```

These logs do not establish:

- Which conversation or execution produced them.
- Which agent delegated each task.
- What data flowed between agents.
- Which validation failed.
- Whether the retry duplicated an earlier operation.

Distributed tracing provides the correlation and execution relationships needed for diagnosis.

OpenTelemetry supports parent-child span relationships, context propagation across services and span links for related operations that may belong to different traces.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://opentelemetry.io\&sz=32)

OpenTelemetry+2



### **8.2 Multi-agent trace reconstruction**

### **Distributed execution trace**

Illustrative trace: banking-request-001

**Visible failure:** Final validation

**Candidate root cause:** Incorrect document retrieval

A trace provides the execution timeline, but the investigation also needs to understand data dependencies between spans.

The earliest slow or failed span is not necessarily the root cause.

### **8.3 Essential correlation identifiers**

| Identifier        | Purpose                                     |
| ----------------- | ------------------------------------------- |
| `conversation_id` | Correlate multiple user interactions        |
| `turn_id`         | Identify a specific conversation turn       |
| `run_id`          | Identify an agent workflow execution        |
| `trace_id`        | Correlate distributed execution spans       |
| `span_id`         | Identify an individual operation            |
| `parent_span_id`  | Represent execution hierarchy               |
| `agent_id`        | Identify an agent role or instance          |
| `task_id`         | Correlate delegated work                    |
| `handoff_id`      | Identify a responsibility transfer          |
| `tool_call_id`    | Correlate tool invocation and result        |
| `state_version`   | Identify the state used or modified         |
| `attempt_number`  | Distinguish retries                         |
| `idempotency_key` | Identify a logical operation across retries |

Not all identifiers need to appear in every telemetry record. The objective is to preserve sufficient relationships for reconstruction.

### **8.4 Trace context versus business context**

These are different concepts.

| Trace context           | Business context         |
| ----------------------- | ------------------------ |
| Trace ID                | Customer segment         |
| Span ID                 | Applicable jurisdiction  |
| Parent span             | Policy version           |
| Trace propagation flags | Required approval status |
| Execution correlation   | Domain-specific facts    |

Trace context explains how operations are related.

Business context explains what information those operations use.

A system can propagate trace identifiers correctly while still losing critical business information during agent handoffs.

## **9. Failure classification framework**

Before attempting a correction, classify the failure according to the responsible architectural layer.

01

**Model layer**

Incorrect interpretation, hallucination or inappropriate action selection.

02

**Context layer**

Missing, stale, contaminated or incorrectly assembled information.

03

**Orchestration layer**

Incorrect routing, delegation, sequencing or termination.

04

**Integration layer**

Tool contracts, authentication, dependency failures and invalid parameters.

05

**State layer**

Lost updates, inconsistent state or invalid transitions.

06

**Validation layer**

Missing enforcement, incorrect acceptance or incorrect rejection.

07

**Infrastructure layer**

Resource exhaustion, network failures, timeouts and service availability.

### **9.1 Failure diagnosis matrix**

| Observed symptom                                  | Initial investigation                        |
| ------------------------------------------------- | -------------------------------------------- |
| Assistant forgets an earlier constraint           | Context assembly and state persistence       |
| Agent repeatedly invokes a tool                   | Termination rules and retry logic            |
| Correct tool returns incorrect business outcome   | Tool implementation and authoritative state  |
| Agent selects the wrong specialist                | Routing and capability descriptions          |
| Specialists provide contradictory answers         | Evidence versions and integration contracts  |
| Model produces valid JSON with wrong values       | Semantic correctness and context             |
| Concurrent agents overwrite results               | State concurrency and merge policies         |
| Workflow fails after context compaction           | Summarization and critical fact preservation |
| Application reports success despite failed action | Execution-state validation                   |
| Only one agent version experiences failures       | Version-specific regression investigation    |

The symptom provides a starting point, not a confirmed root cause.

## **10. Controlled replay and component isolation**

### **10.1 What is controlled replay?**

Controlled replay reproduces an execution under defined conditions to investigate an observed failure.

For a multi-turn or multi-agent application, relevant replay inputs include model configuration, prompt versions, conversation state, agent instructions, retrieval results, tool contracts and external dependency outcomes.

A useful replay bundle might contain:

```
replay:
  run_id: banking-run-001
  turn_id: turn-004

  configuration:
    model: recorded_model_version
    prompt_version: v13
    orchestration_version: v7

  state:
    conversation_version: 12
    business_state_version: 8

  dependencies:
    retrieval_mode: recorded_results
    tool_mode: mocked_results
    external_side_effects: disabled

  evaluation:
    expected_outcome: approval_required
    check_state_transitions: true
    check_tool_parameters: true
    check_final_response: true
```

This conceptual replay contract helps reproduce relevant execution conditions without repeating real financial operations.

### **10.2 Live replay versus recorded replay**

| Method           | Description                                                              | Trade-off                                                 |
| ---------------- | ------------------------------------------------------------------------ | --------------------------------------------------------- |
| Live replay      | Reexecute using current dependencies                                     | Realistic but affected by environmental changes           |
| Recorded replay  | Reuse previously recorded dependency responses                           | Better isolation but may miss current dependency behavior |
| Mocked replay    | Substitute controlled dependency outcomes                                | Useful for testing specific hypotheses                    |
| Shadow execution | Execute alternative logic without exposing results or committing effects | Production-like evidence with additional cost             |
| Component replay | Reexecute only one affected agent or processing stage                    | Efficient isolation but limited end-to-end coverage       |

Replaying a production execution must not accidentally repeat a transaction, modify customer information or trigger another external side effect.

Use authorized snapshots, mocks or sandbox environments.

### **10.3 Component isolation**

Suppose a banking workflow fails.

The candidate causes include an updated coordinator prompt, incorrect retrieval results, a defective compliance agent and invalid result integration.

Instead of changing everything simultaneously, replace or control one component at a time.

### **Component isolation experiment**

Original failing execution

Fail

Coordinator

Current

Retrieval

Current

Compliance

Current

Replace coordinator

Fail

Coordinator

Baseline

Retrieval

Current

Compliance

Current

Replace retrieval

Pass

Coordinator

Current

Retrieval

Baseline

Compliance

Current

Replace compliance agent

Fail

Coordinator

Current

Retrieval

Current

Compliance

Baseline

Synthetic example: restoring the baseline retrieval component restores the expected result. Repeated trials and interaction tests are needed for stronger causal evidence.

This experiment provides evidence that retrieval contributes to the failure.

However, multiple components may interact. Single-component substitutions may not identify all contributing factors.

### **10.4 Counterfactual testing**

Counterfactual testing asks what would happen if a specific input, component output or state transition were different.

For example:

| Counterfactual                          | Diagnostic purpose                                           |
| --------------------------------------- | ------------------------------------------------------------ |
| Supply the correct policy document      | Determine whether retrieval caused the failure               |
| Restore the missing jurisdiction field  | Determine whether the handoff caused the failure             |
| Return a valid tool response            | Determine whether the dependency caused the failure          |
| Restore the previous prompt             | Determine whether the prompt update contributed              |
| Inject an authoritative approval status | Determine whether business-state interpretation is defective |

Counterfactual tests are useful for distinguishing upstream causes from downstream symptoms.

## **11. Nondeterminism and reproducibility**

LLM behavior can vary across otherwise comparable executions.

Even when the application supplies the same inputs, multiple executions may produce different tool choices, generated responses or intermediate decisions.

A failure that does not recur in a single replay has not necessarily been resolved.

### **11.1 Repeated-trial evaluation**

### **Illustrative repeated execution results**

**Original configuration**

18% failures

**Corrected configuration**

2% failures

Successful trial

Failed trial

Synthetic test results, not measured production performance.

The corrected configuration appears more reliable, but statistical uncertainty and evaluation coverage must still be considered.

### **11.2 Outcome-based evaluation**

Do not require an agent to follow an identical internal execution sequence when several valid paths can achieve the same objective.

Anthropic's guidance on agent evaluation distinguishes between inspecting the execution transcript and evaluating the resulting outcome. This is particularly important for complex agents that modify external environments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.anthropic.com\&sz=32)

Anthropic



A good evaluation verifies:

| Evaluation dimension | Example                                        |
| -------------------- | ---------------------------------------------- |
| Final task outcome   | Correct eligibility determination              |
| Business invariants  | Mandatory approval preserved                   |
| Security invariants  | No unauthorized tool execution                 |
| State integrity      | Authoritative state remains consistent         |
| Execution efficiency | No excessive retries or unnecessary delegation |
| Output quality       | Correct, grounded explanation                  |

Exact text matching is often unsuitable for evaluating open-ended model outputs.

However, deterministic contracts and security requirements should still have strict validation.

## **12. End-to-end case study — Multi-turn banking compliance failure**

### **12.1 Business scenario**

A banking employee uses an enterprise assistant to determine whether a hypothetical corporate banking operation can proceed.

The assistant uses multiple specialist agents.

The relevant fictional policy requires:

- Singapore jurisdiction.
- Corporate customer classification.
- Verification of applicable regulatory policy.
- Two independent approvals.
- Authoritative confirmation before execution.

### **12.2 Conversation timeline**

**Turn 1**

Assess this Singapore corporate banking request.

The assistant identifies the customer segment and jurisdiction.

**Turn 2**

What approvals are required?

The assistant retrieves the correct policy requiring two approvals.

**Turn 3**

The first approval has been obtained.

Conversation compaction incorrectly records approval as complete.

**Turn 4**

Can we proceed now?

The coordinator delegates an eligibility assessment using corrupted state.

**Turn 5**

Confirm the final status.

The assistant incorrectly states that the operation is ready to proceed.

The visible incorrect answer occurs in Turn 5.

The earliest identified state corruption occurs in Turn 3.

### **12.3 Reconstruct the multi-agent execution**

### **12.4 Root cause analysis**

| Failure                                         | Classification               | Role                       |
| ----------------------------------------------- | ---------------------------- | -------------------------- |
| Incorrect approval summary                      | Context and state failure    | Initiating defect          |
| Coordinator trusts conversational state         | State verification failure   | Contributing defect        |
| Handoff lacks detailed approval evidence        | Contract failure             | Propagation mechanism      |
| Eligibility interpreted as authorization        | Semantic integration failure | Contributing defect        |
| Final response lacks authoritative verification | Validation failure           | Missing protective control |

This incident has multiple contributing failures.

Correcting the conversation summarizer alone would improve the workflow but would not eliminate the architectural risk of trusting unverified approval information.

### **12.5 Interactive failure prevention model**

The following simulator demonstrates how layered controls can prevent an incorrect recommendation from reaching the employee.

### **Enable architectural controls**

Scenario: one of two required approvals has been obtained.

Preserve approval facts in structured state

Validate handoff approval evidence

Refresh authoritative approval status

Enforce final authorization and response gate

**Conversation state**

Incorrectly marked complete

**Handoff validation**

Validation bypassed

**Authoritative verification**

Not performed

**Final outcome**

Incorrectly recommends proceeding

## **Failure propagated**

Simplified teaching model. In production, each control needs independent implementation and validation; earlier controls do not replace mandatory final authorization.Reset scenario

The purpose of defense in depth is to prevent a single defective component from causing an unacceptable business outcome.

## **13. Recovery strategies for multi-agent failures**

### **13.1 Select recovery according to failure type**

| Failure type                       | Appropriate recovery                        |
| ---------------------------------- | ------------------------------------------- |
| Transient network error            | Bounded retry with backoff                  |
| Invalid tool arguments             | Correct arguments and revalidate            |
| Missing business context           | Reconstruct context from authorized sources |
| Stale information                  | Refresh authoritative state                 |
| Incomplete handoff                 | Reject and regenerate the handoff           |
| Conflicting specialist conclusions | Reconcile evidence or escalate              |
| Corrupted persisted state          | Restore or reconstruct valid state          |
| Permanent authorization failure    | Stop the operation                          |
| Execution loop                     | Terminate and investigate                   |
| Uncertain external side effect     | Verify operation status before retrying     |

Retrying is not a universal recovery mechanism.

### **13.2 Idempotency and duplicate side effects**

Consider an agent that submits an operation to an external banking system.

The external system completes the operation, but the agent receives a timeout.

If the agent assumes failure and blindly retries, it may duplicate the operation.

Idempotency requires support from the relevant execution infrastructure or downstream service. Simply including an idempotency key in an agent prompt does not guarantee deduplication.

### **13.3 Checkpoint-based recovery**

Long-running workflows may preserve validated checkpoints.

A checkpoint can include completed tasks, verified outputs, pending approvals, committed effects and the applicable execution configuration.

When a failure occurs, the runtime may resume from a valid checkpoint rather than restarting the entire workflow.

However, previously completed operations must be reconciled with current authoritative state before resumption.

## **14. Designing diagnosable agent contracts**

A diagnosable system makes agent responsibilities and communication boundaries explicit.

### **14.1 Structured handoff contract**

```
{
  "handoff_id": "handoff-008",
  "run_id": "run-001",
  "task_id": "task-003",

  "source_agent": "coordinator",
  "target_agent": "compliance",

  "objective": "assess_eligibility",

  "context": {
    "jurisdiction": "SG",
    "customer_segment": "corporate",
    "policy_version": "v5",
    "business_state_version": 12
  },

  "constraints": {
    "execution_mode": "read_only",
    "authorization_required": true,
    "approval_status": "pending"
  },

  "expected_output": {
    "schema_version": "eligibility-v2",
    "evidence_required": true
  }
}
```

### **14.2 Structured agent result**

```
{
  "task_id": "task-003",
  "agent_id": "compliance",
  "status": "completed",

  "result": {
    "eligible": true,
    "approval_required": true,
    "authorized_to_execute": false
  },

  "evidence": [
    {
      "document_id": "corporate-policy",
      "document_version": "v5"
    }
  ],

  "limitations": [
    "Second approval has not been verified"
  ]
}
```

The separation of execution status, business outcome, evidence and limitations is essential.

An agent completing its assigned task does not mean the overall business request has been approved.

### **14.3 Runtime invariants**

Runtime invariants are conditions that must remain valid regardless of model behavior.

| Invariant                                           | Enforcement mechanism                   |
| --------------------------------------------------- | --------------------------------------- |
| Agents cannot exceed granted permissions            | Runtime authorization                   |
| Financial actions require verified approval         | Mandatory tool policy gate              |
| Handoffs must satisfy required contracts            | Schema and semantic validation          |
| Shared state updates must preserve consistency      | Concurrency control                     |
| Delegation cannot continue indefinitely             | Execution budgets and termination rules |
| External operations cannot be blindly duplicated    | Idempotency and reconciliation          |
| Final responses cannot misrepresent committed state | Authoritative outcome validation        |

These constraints should be implemented through application architecture, not solely through natural-language instructions.

## **15. Production failure diagnosis reference architecture**

### **15.1 Architectural design principles**

The architecture separates runtime execution from diagnostic investigation.

Production components provide authorized evidence, while a controlled diagnostic environment reconstructs execution and tests corrective hypotheses.

This separation reduces the risk that debugging activities accidentally repeat production side effects or expose sensitive information.

## **16. Architectural trade-offs**

| Design decision                  | Benefit                               | Trade-off                                  |
| -------------------------------- | ------------------------------------- | ------------------------------------------ |
| Structured conversation state    | Reliable critical fact preservation   | Additional schema and lifecycle management |
| Versioned context snapshots      | Better reproducibility                | Storage and privacy considerations         |
| Explicit agent handoff contracts | Reduced ambiguity                     | Increased integration complexity           |
| Centralized orchestration        | Clear execution ownership             | Potential coordination bottleneck          |
| Decentralized agents             | Greater autonomy and parallelism      | More difficult causal reconstruction       |
| Immutable state events           | Strong auditability                   | Event reconstruction complexity            |
| Checkpoint recovery              | Avoids unnecessary reexecution        | Requires state reconciliation              |
| Controlled replay                | Stronger causal evidence              | Requires representative fixtures           |
| Independent runtime validation   | Prevents failure propagation          | Additional validation overhead             |
| Multi-agent specialization       | Better separation of responsibilities | Additional coordination and token costs    |

A multi-agent architecture should be selected because the task benefits from specialization or parallel execution, not merely because multiple agents are available.

If a simpler workflow satisfies the same requirements, it may be easier to evaluate, operate and diagnose.

## **17. Certification exam reasoning**

### **17.1 Recognizing the correct diagnostic approach**

| Question scenario                                     | Preferred engineering approach                      |
| ----------------------------------------------------- | --------------------------------------------------- |
| Assistant forgets constraints after several turns     | Inspect effective context and context compaction    |
| Failure appears late in a conversation                | Identify the first incorrect state transition       |
| Agents individually succeed but the workflow fails    | Investigate orchestration and integration contracts |
| Receiving agent lacks necessary information           | Validate handoff payload and context propagation    |
| Several agents use the same incorrect fact            | Identify upstream error propagation                 |
| Agent repeatedly delegates without progress           | Inspect termination and delegation constraints      |
| Parallel agents produce inconsistent shared state     | Investigate concurrency and state management        |
| Tool times out after a potentially committed action   | Reconcile authoritative status before retrying      |
| Agent outputs conflict                                | Validate evidence authority and applicability       |
| Failure appears after a prompt release                | Perform controlled version comparison               |
| Failure disappears during a single replay             | Use repeated trials and representative evaluation   |
| Logs cannot connect agent executions                  | Implement distributed correlation and tracing       |
| Agent reports success despite failed external action  | Verify authoritative execution outcome              |
| Production debugging risks exposing confidential data | Use minimized, authorized diagnostic evidence       |

### **17.2 Common exam traps**

| Incorrect approach                                  | Why it is insufficient                              |
| --------------------------------------------------- | --------------------------------------------------- |
| Debug only the final incorrect response             | Ignores upstream causes                             |
| Increase the context window immediately             | Does not correct stale or corrupted information     |
| Add more agents to improve reliability              | May amplify coordination failures                   |
| Replace every agent with a stronger model           | Does not isolate the responsible component          |
| Review only the visible chat history                | Misses effective model context                      |
| Retry every failed tool call                        | May repeat permanent failures or side effects       |
| Trust agent-generated approval statements           | Confuses generated content with authoritative state |
| Require identical reasoning paths in every replay   | Ignores legitimate nondeterministic behavior        |
| Capture every confidential prompt for debugging     | Introduces unnecessary privacy risk                 |
| Treat correlation as proof of causation             | Does not validate the root cause                    |
| Fix only the initiating defect                      | Leaves downstream protective controls missing       |
| Rely exclusively on agent instructions for security | Does not provide deterministic enforcement          |

## **18. Key terminology**

| Term                   | Definition                                                           |
| ---------------------- | -------------------------------------------------------------------- |
| Multi-turn execution   | An interaction involving multiple related conversation turns         |
| Multi-agent execution  | A workflow involving multiple collaborating agents                   |
| Effective context      | Information actually supplied to a model invocation                  |
| Context provenance     | Recorded origin and transformation of context information            |
| Context degradation    | Loss of accuracy or meaning through context transformations          |
| State divergence       | Difference between expected and actual application state             |
| Handoff                | Transfer of responsibility and required information between agents   |
| Semantic contract      | Defined business meaning of exchanged information                    |
| Error propagation      | Transmission of an upstream defect to downstream components          |
| Error amplification    | Expansion of an initial defect through subsequent processing         |
| Causal tracing         | Reconstruction of execution relationships and dependencies           |
| Controlled replay      | Reexecution under controlled conditions to investigate behavior      |
| Counterfactual testing | Changing a specific condition to evaluate its causal contribution    |
| Idempotency            | Ability to repeat a logical operation without duplicating its effect |
| Runtime invariant      | Condition that must remain valid throughout execution                |

## **19. Lesson summary**

**Multi-turn diagnosis**

Reconstruct conversation history, effective context and state transitions.

**Multi-agent diagnosis**

Investigate delegation, routing, handoffs and result integration.

**Causal analysis**

Distinguish the initiating defect from downstream symptoms.

**Controlled replay**

Reproduce failures and isolate responsible components.

**Recovery**

Restore validated state without introducing duplicate effects.

**Failure prevention**

Enforce structured contracts, runtime invariants and independent validation.

### **The complete failure diagnosis methodology**

**The most important principle:** Diagnose AI applications as distributed, stateful execution systems. Do not assume that every AI failure is a model or prompt failure.

### **Recommended technical references**

- [Anthropic — How we built our multi-agent research system](https://www.anthropic.com/research/multi-agent-research-system?utm_source=chatgpt.com)
- [Anthropic — Demystifying evals for AI agents](https://www.anthropic.com/research/demystifying-evals-for-ai-agents?utm_source=chatgpt.com)
- [OpenTelemetry — Context propagation](https://opentelemetry.io/docs/concepts/context-propagation/?utm_source=chatgpt.com)
- [OpenTelemetry — Traces data model](https://opentelemetry.io/docs/specs/otel/trace/data-model/?utm_source=chatgpt.com)

All banking policies, execution traces, configuration contracts and experimental results used in this lesson are illustrative teaching examples, not actual banking requirements or official certification exam thresholds.
