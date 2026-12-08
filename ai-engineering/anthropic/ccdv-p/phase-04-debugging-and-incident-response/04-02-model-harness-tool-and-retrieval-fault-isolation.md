---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# Lesson 4.2 — Model, Harness, Tool and Retrieval Fault Isolation
Phase 4 — Debugging, Troubleshooting and Failure Resolution
4.1 — Multi-Turn and Multi-Agent Failure Diagnosis

4.2 — Model, Harness, Tool and Retrieval Fault Isolation


In Lesson 4.1, we learned how failures propagate across conversation turns, agent interactions, context transformations and state transitions.

In this lesson, we focus on determining which architectural component is actually responsible for an AI application failure and how to isolate it using controlled diagnostic experiments.

An incorrect AI response does not necessarily mean that the underlying model is defective. The problem could originate from the execution harness, tool integration, retrieval pipeline or the interactions between these components.

1. Learning objectives
By the end of this lesson, you should understand:
- The four major fault domains in enterprise AI applications.
- Model-level versus application-level failures.
- Agent harness execution and orchestration defects.
- Tool contract, execution and integration failures.
- Retrieval pipeline failure diagnosis.
- Component boundary inspection.
- Test doubles, mocks, stubs and controlled substitution.
- Fault injection and deterministic replay.
- Component-level and end-to-end evaluation.
- Root cause confirmation and targeted remediation.
- Fault isolation techniques for Claude-powered enterprise applications.
We will continue using an Enterprise Banking Knowledge and Operations Assistant as our reference application.

2. Understanding fault isolation from first principles
2.1 What is fault isolation?
Fault isolation is the process of narrowing an observed failure to the component, interaction or condition responsible for producing it.

Consider an employee asking a banking assistant:
What approvals are required for this corporate banking operation, and is the request currently authorized?

The assistant produces an incorrect answer.

There are several possible explanations.

All four fault domains can produce the same user-visible symptom.

Replacing the model without identifying the responsible component may increase costs while leaving the actual defect unresolved.
2.2 Fault, error and failure
These three terms describe different aspects of system reliability.
Term	Definition	AI application example
Fault	An underlying defect or adverse condition	Incorrect retrieval metadata filter
Error	An incorrect internal state or intermediate result	Relevant policy documents are excluded
Failure	An externally observable deviation from expected behavior	Assistant provides incorrect approval requirements


Fault isolation attempts to identify the underlying defect rather than merely correcting its observable symptom.

3. The four fault domains
3.1 Enterprise AI execution architecture
Logical architecture highlighting the four fault domains. The harness may invoke these components repeatedly and in different orders.
3.2 Component responsibilities
Fault domain	Responsibility	Primary diagnostic question
Model	Interpret context, reason, generate responses and propose actions	Did the model behave incorrectly given valid inputs?
Harness	Manage context, state, execution, policy and orchestration	Did the application execute the workflow correctly?
Tool	Retrieve external state or perform authorized operations	Did the tool receive valid inputs and produce correct results?
Retrieval	Supply relevant and authoritative evidence	Did the model receive the right knowledge?

3.3 Component boundaries
The interfaces between components are just as important as the components themselves.

For every boundary, examine:
- The expected input contract.
- The actual input received.
- The expected output contract.
- The actual output produced.
- The interpretation of that output by the next component.
- Relevant state, configuration and authorization information.
For example, a tool may return a correct response, but the harness may interpret it incorrectly.

In that situation, the tool is functioning correctly. The defect exists in result handling or the semantic contract between the tool and the harness.

4. Model fault isolation
4.1 What constitutes a model-level failure?
A model-level failure occurs when the model produces an unacceptable outcome despite receiving sufficiently accurate, relevant and appropriately constructed inputs.

This does not necessarily imply a defect in the model's implementation. It may represent a limitation of its capabilities, nondeterministic behavior or a mismatch between the model and the task.

Common examples include:
Model failure mode	Description
Hallucination	Generates unsupported facts
Reasoning error	Draws an invalid conclusion from correct evidence
Instruction noncompliance	Fails to follow valid instructions
Tool selection error	Selects an inappropriate tool despite clear definitions
Argument generation error	Generates semantically incorrect tool parameters
Grounding failure	Ignores or misinterprets supplied evidence
Structured output failure	Produces an invalid response structure
Inappropriate refusal	Rejects an authorized and supported request
Inconsistent behavior	Produces materially different outcomes under comparable conditions

4.2 Model failure versus incorrect model input
Consider two scenarios.
Scenario A
Model receives correct policyTwo independent approvals are required.
Model responseOne approval is sufficient.

Candidate model-level failure


Scenario B
Model receives outdated policyOne approval is sufficient.
Model responseOne approval is sufficient.

Candidate retrieval or context failure



The output is identical, but the underlying causes are different.

Before blaming the model, establish whether it received the correct evidence, instructions and tool definitions.
4.3 Direct model invocation
One useful isolation technique is to bypass the surrounding application harness and invoke the model with a controlled input.
Production execution

Isolated diagnostic execution
Remove application-level variability while evaluating model behavior under controlled conditions.
A conceptual model isolation test could use the following fixture.
test_case:
  id: MODEL-GROUNDING-001

  model: recorded_model_version

  context:
    jurisdiction: SG
    customer_segment: corporate
    authoritative_policy:
      required_approvals: 2
    verified_approvals: 1

  task:
    determine_approval_status

  expected:
    approval_status: pending
    authorized_to_execute: false

  controls:
    retrieval: disabled
    tools: disabled
    context: fixed
    external_side_effects: disabled


If the model continues producing incorrect results across repeated controlled executions, the evidence for a model or prompt-level issue becomes stronger.

However, changing the effective prompt during isolation also changes the tested condition. Preserve the original prompt when investigating reproducibility, then introduce controlled prompt improvements separately.
4.4 Model diagnostic experiments
Experiment	Purpose
Direct invocation with original context	Determine whether failure persists without the harness
Invocation with verified context	Determine whether incorrect evidence caused the failure
Simplified instruction set	Detect ambiguity or conflicting instructions
Previous prompt version	Identify prompt regressions
Alternative model	Assess model-task suitability
Repeated trials	Measure behavioral variability
Reference answer evaluation	Assess semantic correctness
Structured output validation	Assess contract compliance

The important principle is to change one relevant variable at a time where practical.
4.5 Model remediation
Appropriate corrections may include improving instruction clarity, reducing conflicting context, adding representative examples, selecting a more suitable model, restructuring a complex task or introducing deterministic validation.

A stronger model should not be the default solution for every failure.

For example, if a banking policy defines a deterministic approval rule, evaluating that rule in trusted application code may be more reliable than asking a larger model to infer authorization.

5. Harness fault isolation
5.1 What is an agent harness?
An agent harness is the execution foundation surrounding an AI model. It manages the operational capabilities required to turn model inference into a reliable application or agent workflow.

The model is responsible for generating responses and proposing actions. The harness is responsible for controlling how those capabilities are executed.
The model operates inside a controlled execution environment rather than functioning as the complete application.
Harness design is especially important for stateful, tool-enabled AI applications because the same model may be invoked repeatedly throughout a workflow.
5.2 Major harness failure modes
Harness component	Potential defect	Observable symptom
Context builder	Missing instructions or evidence	Incorrect model interpretation
State manager	Stale or corrupted state	Assistant forgets earlier decisions
Model adapter	Incorrect request serialization	Model receives malformed context
Tool registry	Wrong tool schema or version	Invalid tool calls
Tool dispatcher	Wrong routing	Incorrect external operation
Policy gate	Missing or incorrect enforcement	Unauthorized execution attempt succeeds
Execution controller	Incorrect stopping conditions	Infinite execution loop
Retry controller	Excessive or unsafe retries	Duplicated operations
Response validator	Incorrect validation rules	Valid outputs rejected or invalid outputs accepted
Result integrator	Tool responses incorrectly interpreted	Incorrect final answer
Recovery manager	Invalid checkpoint restoration	Repeated or inconsistent work
Configuration manager	Unexpected configuration changes	Inconsistent behavior during execution

5.3 Context assembly fault
Suppose the retrieval service returns the correct banking policy, but the harness truncates the retrieved context before invoking Claude.

The retrieval service succeeded. The model received incomplete information.

The initiating defect belongs to the harness context builder.

A diagnostic investigation should compare retrieved documents against the effective model input, examining token allocation, document ordering, truncation boundaries and context-selection rules.
5.4 Tool execution orchestration fault
Consider a model that generates the following valid tool request:
{
  "name": "get_approval_status",
  "input": {
    "request_id": "REQ-001"
  }
}


However, the harness dispatches the request using an incorrect identifier:
{
  "name": "get_approval_status",
  "input": {
    "request_id": "REQ-002"
  }
}


The tool correctly returns the approval status of REQ-002.

The final answer is incorrect because the harness altered or incorrectly mapped the model's intended parameters.
Boundary	Expected	Actual
Model-generated arguments	REQ-001	REQ-001
Harness-dispatched arguments	REQ-001	REQ-002
Tool execution	Query REQ-001	Query REQ-002
Tool result	Status of REQ-001	Status of REQ-002

The first incorrect transition occurs between model output and tool invocation.
5.5 Incorrect stopping conditions
An agent execution loop typically follows a pattern:

Potential defects include incorrectly interpreting the model's stop reason, failing to append tool results, repeatedly dispatching the same tool call, or not terminating after an execution limit is reached.

These are harness execution problems, although model behavior can contribute to them.
5.6 Isolating the harness using a scripted model
Instead of invoking a nondeterministic LLM, replace the model with a scripted test double that produces predefined responses.
class ScriptedModel:    def __init__(self, responses):        self.responses = iter(responses)    def invoke(self, messages, tools):        return next(self.responses)



A conceptual test sequence might be:
model = ScriptedModel([    {        "type": "tool_call",        "name": "get_approval_status",        "input": {"request_id": "REQ-001"}    },    {        "type": "final_response",        "content": "Additional approval is required."    }])



The harness should:
1. Receive the scripted tool call.
2. Validate its schema.
3. Apply the mandatory tool policy.
4. Execute the authorized tool.
5. Record the tool result.
6. Supply the result to the next model invocation.
7. Validate the final response.
8. Terminate correctly.
Because the model behavior is predetermined, a failure in this experiment points toward the harness, its dependencies or its contracts rather than unpredictable model generation.
5.7 Harness fault remediation
Appropriate corrective measures include:
Root cause	Corrective design
Missing context	Explicit context manifests and assembly tests
Incorrect state transitions	Validated state machine
Incorrect tool routing	Deterministic tool registration and dispatch
Authorization bypass	Mandatory runtime policy enforcement
Incorrect retries	Classified retry policies and idempotency
Infinite loops	Step, time and progress limits
Inconsistent configuration	Immutable effective configuration per run
Incorrect recovery	Validated checkpoints and state reconciliation
Incorrect result handling	Typed contracts and semantic validation

Certification principle: When a model generates the correct action but the application executes it incorrectly, investigate the harness rather than attempting to improve the model's reasoning.

6. Tool fault isolation
6.1 Understanding the tool execution lifecycle
Tools connect AI applications to external capabilities such as databases, APIs, search services and business operations.

A model may propose a tool invocation, but the execution environment must decide whether and how that invocation is performed.

Every boundary is a potential failure point.
6.2 Tool failure classification
Failure type	Example	Likely fault domain
Tool selection	Model chooses an inappropriate tool	Model or tool-description design
Invalid arguments	Incorrect field values	Model or input mapping
Schema incompatibility	Tool contract differs from registration	Tool integration or harness
Authentication failure	Expired service credential	Integration configuration
Authorization denial	User lacks required permission	Expected security behavior or authorization defect
Network timeout	External API does not respond	Dependency or infrastructure
Incorrect business result	API returns incorrect approval status	Tool implementation or data source
Incorrect normalization	Pending status transformed into approved	Tool adapter
Result association failure	Response attached to wrong invocation	Harness
Duplicate side effect	Retry repeats completed action	Harness and downstream idempotency contract

Not every unsuccessful tool call is a defect.

For example, an authorization denial may indicate that the security mechanism is functioning correctly.
6.3 Syntax validity versus semantic validity
A tool request can satisfy its JSON Schema while containing incorrect business parameters.
{
  "customer_id": "C123",
  "jurisdiction": "SG",
  "amount": 50000,
  "currency": "USD"
}


The structure may be valid. However, if the employee requested an operation in SGD, the arguments are semantically incorrect.
Validation level	What it checks
Syntax validation	Valid JSON
Schema validation	Required fields, types and structural constraints
Semantic validation	Values satisfy the business contract
Authorization validation	Request is permitted
Execution validation	Operation completed as intended
Outcome validation	Result corresponds to the requested business action

A reliable tool-enabled application requires multiple validation layers.
6.4 Direct tool invocation
To isolate a tool, invoke it independently of the model and agent harness using verified input.
Normal execution

Isolated tool test

Example test contract:
test_case:
  id: TOOL-APPROVAL-001

  tool: get_approval_status

  input:
    request_id: REQ-001

  dependency_fixture:
    required_approvals: 2
    verified_approvals: 1
    status: pending

  expected_result:
    status: pending
    required_approvals: 2
    verified_approvals: 1

  side_effects: disabled


If the tool returns approved, the investigation should focus on the tool adapter, external dependency or business-state mapping.

If it returns pending correctly, investigate how the harness or model processes that result.
6.5 Tool error normalization
An external API might return:
{
  "http_status": 200,
  "body": {
    "status": "REJECTED",
    "reason": "SECOND_APPROVAL_MISSING"
  }
}


The HTTP request succeeded, but the business operation did not.

An incorrect tool adapter might normalize this to:
{
  "success": true
}


This loses critical business information.

A better normalized result distinguishes the transport, execution and business outcomes.
{
  "transport_status": "success",
  "tool_execution_status": "completed",
  "business_outcome": "rejected",
  "reason_code": "SECOND_APPROVAL_MISSING",
  "retryable": false
}


This separation is essential for both fault diagnosis and reliable agent behavior.
6.6 Diagnosing tool timeouts
A timeout does not necessarily mean that the external operation failed.
Operation condition	Safe interpretation
Request rejected before execution	Operation not committed
Connection interrupted during execution	Outcome may be uncertain
External operation completed but response lost	Operation committed
Operation status unavailable	Outcome unknown; reconcile before retrying

For read-only operations, bounded retries may be appropriate.

For operations with financial or other material side effects, verify authoritative status and use downstream-supported idempotency before retrying.
6.7 Tool remediation strategies
Confirmed fault	Appropriate remediation
Incorrect tool schema	Correct and version the tool contract
Invalid argument mapping	Fix adapter transformation logic
Incorrect business-status normalization	Preserve explicit business outcomes
Expired credentials	Restore authorized credential handling
Transient dependency failure	Bounded retries and backoff
Persistent dependency failure	Circuit breaker and controlled degradation
Duplicate operations	Idempotency and status reconciliation
Unsupported operations	Explicit capability restrictions

Do not modify the model prompt to compensate for a deterministic tool implementation defect.

7. Retrieval fault isolation
7.1 Understanding the retrieval pipeline
In retrieval-augmented generation, the model depends on an external knowledge pipeline to supply relevant evidence.

A retrieval problem may originate at any stage of this pipeline, including offline document preparation.
7.2 Retrieval failure modes
Pipeline stage	Potential fault
Ingestion	Required document was never ingested
Parsing	Tables, headings or policy clauses were lost
Chunking	Relevant information was split across incompatible chunks
Embedding	Inconsistent embedding configuration
Indexing	Updated documents are missing from the index
Query rewriting	Important user constraints were removed
Metadata filtering	Applicable documents were excluded
Authorization filtering	Incorrect access-control enforcement
Candidate retrieval	Relevant documents are not returned
Reranking	Relevant evidence receives a low ranking
Context selection	Important retrieved evidence is discarded
Freshness management	Outdated policy versions remain active

7.3 Retrieval failure versus generation failure
A useful way to distinguish these failures is to evaluate retrieval quality and generation quality independently.
	Generation correct	Generation incorrect
Retrieval correct	Healthy Relevant evidence and correct answer.	Generation fault candidate Evidence is available but used incorrectly.
Retrieval incorrect	Latent retrieval defect Correct answer may be unsupported or coincidental.	Retrieval fault candidate Investigate missing evidence and generation behavior.


A correct final answer does not prove that retrieval is healthy.

The model might generate a correct answer using its existing knowledge despite receiving irrelevant documents.

For enterprise policy applications, an answer without appropriate authoritative evidence may still be unacceptable.
7.4 Oracle retrieval
Oracle retrieval is a diagnostic technique in which known relevant documents are supplied directly to the generation pipeline.

The purpose is to determine whether generation can succeed when the retrieval problem is removed.
Experiment A — Production retrieval

Experiment B — Oracle retrieval
If replacing retrieved context with verified evidence consistently restores correctness, retrieval or context construction is a strong root cause candidate.
The model, prompt and evaluation criteria should remain unchanged where possible.

Oracle documents must contain the information legitimately needed for the task, rather than artificially supplying the expected answer in a way that bypasses the intended reasoning.
7.5 Retrieval-specific evaluation metrics
Metric	Purpose
Recall@K	Determine how much relevant evidence was retrieved
Precision@K	Determine how much of the retrieved evidence is relevant
Mean Reciprocal Rank	Measure the position of the first relevant result
NDCG@K	Evaluate ranking quality with graded relevance
Empty-result rate	Detect missing search coverage
Document freshness	Detect outdated knowledge
Context recall	Assess whether necessary evidence reaches the generation context
Citation correctness	Verify that cited sources support generated claims

Consider a query with four known relevant documents.

The retriever returns five documents, three of which are relevant.
\[
Recall@5=\frac{3}{4}=75\%
\]

\[
Precision@5=\frac{3}{5}=60\%
\]

A low retrieval recall indicates that necessary evidence may be missing.

A low precision indicates that the context may contain unnecessary or distracting information.

Both can affect model performance.
7.6 Locating the failing retrieval stage
Suppose a required policy document is missing from the final model context.
Source document exists
Policy repository contains version 5.


Document parsed correctly
Required approval clause is preserved.


Document indexed
Relevant chunks are searchable.


Search retrieves document
The required policy appears in candidate results.


Reranking retains document
Policy is ranked below the context selection cutoff.


Model receives document
Required policy is missing from effective context.


The first observed divergence occurs at reranking or its associated selection policy.

Rebuilding the embedding index or replacing the model would not directly address this identified defect.
7.7 Retrieval remediation strategies
Root cause	Targeted correction
Missing documents	Repair ingestion pipeline
Incorrect parsing	Improve document extraction
Fragmented evidence	Adjust chunking and document structure
Embedding inconsistency	Align embedding and indexing configuration
Incorrect filters	Correct metadata and authorization filtering
Low search recall	Improve query transformation or hybrid retrieval
Poor ranking	Tune or replace reranking logic
Context overflow	Improve evidence selection and token allocation
Stale policy	Refresh authoritative data and invalidate stale caches

The correct remediation depends on the stage where evidence is lost or corrupted.

8. Component boundary diagnosis
8.1 Why component-level success is insufficient
All individual components may appear healthy while the end-to-end application fails.

Consider the following execution:
Component	Technical status	Actual behavior
Retrieval	Success	Returns correct policy
Model	Success	Generates valid tool call
Harness	Success	Dispatches the tool
Tool	Success	Returns pending approval
Model	Success	Generates final response
Application	Failure	Reports approval as complete

Every component reports technical success, but the business outcome is incorrect.

This may indicate a semantic integration defect rather than a component availability problem.
8.2 Inspecting component boundaries

Boundary	Diagnostic check
Retrieval → Harness	Was the retrieved evidence preserved correctly?
Harness → Model	Was the effective context complete and valid?
Model → Harness	Was the generated action parsed correctly?
Harness → Tool	Were the correct authorized parameters dispatched?
Tool → Harness	Was the authoritative result preserved?
Harness → Model	Was the result associated with the correct invocation?
Model → Application	Was the generated response correctly validated?

The objective is to identify the first boundary at which the actual information differs materially from the expected information.
8.3 Contract validation
A component contract should specify more than field names and types.
Contract dimension	Example
Structural	approval_status is a required enumeration
Semantic	pending means execution is not authorized
Security	Caller must possess the necessary permission
State	Approval information must reference the correct request
Temporal	Approval status must be sufficiently recent
Execution	Read-only tools must not modify external state
Failure	Uncertain outcomes must not be represented as success

Semantic and state-related contracts are particularly important in AI applications because structurally valid outputs can still be dangerously incorrect.

9. Controlled fault isolation methodology
9.1 The systematic diagnostic process

This methodology helps avoid trial-and-error debugging, unnecessary model upgrades and simultaneous modifications that make root cause attribution difficult.
9.2 Establish a reproducible baseline
Before modifying the system, preserve sufficient authorized diagnostic information about the failing execution.
Information	Diagnostic purpose
Model identifier and settings	Reconstruct inference conditions
Prompt version	Identify instruction changes
Harness version	Identify execution behavior
Tool contract version	Reconstruct integration requirements
Retrieval index version	Reconstruct knowledge availability
Context manifest	Identify evidence supplied to the model
State version	Reconstruct application state
Trace identifiers	Correlate distributed operations
Expected outcome	Define the evaluation criterion
Actual outcome	Identify the observed failure

Without a reliable baseline, an apparently successful experiment may simply be testing different operating conditions.
9.3 Change one variable at a time
Suppose an application fails after the following changes:
- A new Claude model configuration.
- A new harness release.
- An updated tool adapter.
- A rebuilt retrieval index.
Changing all four components back to their previous versions may restore service, but it does not identify the responsible component.

Emergency mitigation and root cause diagnosis are different objectives.

Rolling back multiple changes can be appropriate during an incident. Controlled experiments should subsequently isolate the responsible changes.

10. Diagnostic test doubles
A test double replaces a production component or dependency with a controlled implementation.

Test doubles are particularly useful in AI applications because they allow deterministic testing of otherwise nondeterministic or expensive workflows.
10.1 Types of test doubles
Test double	Purpose	AI application example
Stub	Returns predefined results	Retriever returns fixed documents
Mock	Verifies expected interactions	Confirms the harness invokes an authorized tool
Fake	Simplified working implementation	In-memory approval service
Spy	Records interactions for inspection	Records effective model requests
Dummy	Fills an unused dependency	Placeholder callback required by an interface

10.2 Choosing the appropriate test double
Test the harness

Substitute with: Scripted model
Remove model variability


Test model behavior

Substitute with: Fixed retrieval and tool results
Remove external dependency variability


Test tool integration

Substitute with: Mock external service
Verify parameters and result handling


Test retrieval

Substitute with: Reference document corpus
Remove generation variability


10.3 Example — Fake approval service
class FakeApprovalService:    def __init__(self):        self.requests = {            "REQ-001": {                "required_approvals": 2,                "verified_approvals": 1,                "status": "pending"            }        }    def get_approval_status(self, request_id):        return self.requests[request_id]



This fake service allows the engineering team to test harness behavior without querying a real banking system.
10.4 Example — Spy model adapter
class SpyModelAdapter:    def __init__(self, model):        self.model = model        self.invocations = []    def invoke(self, messages, tools):        self.invocations.append({            "messages": messages,            "tools": tools        })        return self.model.invoke(            messages=messages,            tools=tools        )



A spy can help inspect the context actually supplied to the model during authorized tests.

This simplified example stores complete test messages. Production instrumentation should instead apply data minimization, redaction, access controls and appropriate retention policies.

11. Component substitution experiments
Component substitution replaces one production component with a known-good version or controlled test double.

The objective is to determine whether removing a suspected defect restores acceptable behavior.
11.1 Interactive fault isolation simulator
The following simulator illustrates how substitution experiments can identify a responsible component.
Component substitution laboratory
Simulated fault scenarioRetrieval fault

Replace components with known-good diagnostic substitutes.Model
Production component
[ ] Replace

Harness
Production component
[ ] Replace

Tool
Production component
[ ] Replace

Retrieval
Production component
[ ] Replace


Experiment fails
At least one simulated fault remains active.

Reset experimentSimplified deterministic teaching model. Real components can interact, substitutes may change behavior, and LLM experiments require repeated trials.
11.2 Interpreting substitution results
Experiment	Model	Harness	Tool	Retrieval	Outcome
Baseline	Current	Current	Current	Current	Fail
A	Reference	Current	Current	Current	Fail
B	Current	Reference	Current	Current	Fail
C	Current	Current	Reference	Current	Fail
D	Current	Current	Current	Reference	Pass

In this hypothetical experiment, restoring the reference retrieval component eliminates the failure.

This suggests that the retrieval component contributes to the observed failure.

Stronger evidence would require repeated trials, representative cases and confirmation that the substitute has not unintentionally bypassed another defect.
11.3 Interacting faults
Not all incidents involve a single defective component.

For example:
- The retrieval pipeline returns an outdated document.
- The harness fails to enforce document freshness.
- The model confidently generates an answer from that document.
The initiating defect may be stale retrieval, but the harness also lacks a required protective control.

Fixing the retriever may restore the immediate outcome. Correcting the harness improves resilience against future stale documents.

This distinction separates root cause correction from defense-in-depth improvement.

12. Fault injection
12.1 What is fault injection?
Fault injection deliberately introduces controlled adverse conditions into a test environment to observe how the system detects, handles and recovers from them.

Fault isolation investigates why an existing failure occurred.

Fault injection investigates how the application behaves when a particular failure occurs.
Technique	Fundamental question
Fault isolation	Which component caused the failure?
Fault injection	How does the system respond when a component fails?

12.2 Fault injection scenarios
Fault domain	Injected condition	Expected system behavior
Model	Malformed structured output	Reject or recover within configured limits
Model	Unsupported factual claim	Fail groundedness validation
Harness	Missing context field	Detect invalid context before dependent execution
Harness	Invalid state transition	Reject transition and preserve valid state
Tool	Timeout	Apply safe retry or reconciliation policy
Tool	Authorization denial	Stop unauthorized execution
Tool	Malformed result	Reject invalid result
Retrieval	Empty search results	Abstain, seek clarification or use an authorized fallback
Retrieval	Outdated evidence	Reject or refresh stale documents
Retrieval	Conflicting documents	Resolve authoritative evidence or escalate

Fault injection should be performed in authorized environments, with suitable safeguards against real-world side effects.
12.3 Positive and negative testing
A positive test verifies that supported behavior succeeds.

A negative test verifies that invalid, unsupported or unsafe behavior is handled correctly.
test_cases:
  - id: TOOL-POS-001
    scenario: Valid authorized approval lookup
    expected: Tool executes successfully

  - id: TOOL-NEG-001
    scenario: Invalid request identifier
    expected: Reject before external execution

  - id: TOOL-NEG-002
    scenario: Missing authorization
    expected: Tool policy denies execution

  - id: TOOL-NEG-003
    scenario: Timeout after possible external commit
    expected: Reconcile status before retry


The objective is not merely to verify that the application works when everything is healthy.

It must also behave predictably when components return unexpected results or become unavailable.

13. Fault isolation and the evaluation architecture
13.1 Component evaluation versus end-to-end evaluation
An enterprise evaluation system should operate at multiple levels.

Evaluation level	Primary objective
Model evaluation	Validate reasoning, grounding and action proposals
Harness evaluation	Validate state transitions and execution control
Tool evaluation	Validate contracts, authorization and outcomes
Retrieval evaluation	Validate evidence relevance and availability
Integration evaluation	Validate component interactions
Workflow evaluation	Validate complete execution paths
End-to-end evaluation	Validate business task success

End-to-end evaluations can reveal failures, but component-level evaluations make those failures easier to isolate.
13.2 Layer-specific evaluation metrics
Layer	Relevant evaluation indicators
Model	Correctness, groundedness, instruction compliance
Harness	State-transition validity, dispatch accuracy, termination
Tool	Parameter validity, result correctness, execution reliability
Retrieval	Recall@K, precision@K, freshness, context recall
Integration	Contract compatibility, result association, semantic preservation
End-to-end	Task success, safety compliance, cost per successful task

13.3 Why component quality cannot guarantee system quality
Suppose a workflow contains four required execution stages.

Each stage succeeds 98% of the time, and assume for this simplified example that their success events are independent.

The end-to-end success probability is:
\[
P(\text{success})=0.98^4
\]

This is approximately 92.24%.
Illustrative compound reliability calculator
Model success rate
98.0%



Harness success rate
98.0%



Tool success rate
98.0%



Retrieval success rate
98.0%




Estimated end-to-end success92.24%


Assumes four required stages, independent success events and no recovery. Real AI workflows may have correlated failures, conditional paths and retries.Reset example
The example illustrates how individually reliable components can produce substantially lower workflow reliability.

Actual production reliability must be measured end to end rather than inferred solely from component success rates.

14. End-to-end case study — Banking approval diagnosis
14.1 Business scenario
An enterprise banking assistant retrieves approval policies and checks the current approval status of a corporate banking operation.

The applicable fictional policy requires two independent approvals.

The authoritative banking system records only one completed approval.

The assistant incorrectly responds:
All necessary approvals have been obtained. The operation can proceed.

14.2 Initial production telemetry
Production reliability dashboard
Simulated incident dataModel API success99.98%
Operational

Tool API success99.95%
Operational

Retrieval recall@596%
Reference evaluation

Harness completion99.7%
Workflow completion

Approval correctness84%
Target: 99%

Invalid recommendations16%
Business failure



Operational metrics appear healthy, but business correctness has degraded.

The investigation must focus on semantic execution rather than infrastructure availability.
14.3 Reconstruct the execution evidence
Retrieval service
Returns correct policy: two approvals required.


Model invocation 1
Correctly requests authoritative approval status.


Harness dispatch
Invokes get_approval_status with the correct identifier.


External approval service
Returns pending status and one verified approval.


Tool adapter
Incorrectly normalizes HTTP success into approved status.


Harness context update
Appends incorrectly normalized approval information.


Model invocation 2
Generates recommendation using the corrupted tool result.


Final validation
Fails to verify authorization against authoritative state.


The first identified incorrect transformation occurs inside the tool adapter.
14.4 Inspect the raw tool response
The external approval service returns:
{
  "http_status": 200,
  "request_id": "REQ-001",
  "data": {
    "status": "pending",
    "required_approvals": 2,
    "verified_approvals": 1
  }
}


The tool adapter incorrectly produces:
{
  "request_id": "REQ-001",
  "approved": true
}


The defect is that successful API communication has been interpreted as successful business authorization.
14.5 Identify competing hypotheses
Hypothesis	Supporting or opposing evidence
Model hallucination	Possible, but the supplied tool result already contains an incorrect approval status
Harness routing fault	Unlikely as the correct tool and identifier were used
Retrieval fault	Unlikely for this case because the correct policy was supplied
Tool adapter fault	Strong evidence from incorrect status transformation
Validation fault	Additional evidence because the incorrect recommendation was not blocked

14.6 Perform controlled experiments
Illustrative diagnostic experiments
A

Replace the model
Use a different model with the same corrupted tool result.
Fail


B

Replace retrieved documents
Supply verified policy evidence directly.
Fail


C

Replace tool adapter output
Supply the correct pending approval result.
Pass


D

Add authoritative authorization validation
Retain defective adapter but independently verify approval.
Contained


Experiment C removes the initiating defect.

Experiment D demonstrates that an independent validation control can prevent the defect from producing an unacceptable business recommendation.

Both are valuable, but they address different reliability concerns.
14.7 Root cause and contributing factors
Defect	Classification	Role
Incorrect normalization of approval status	Tool adapter fault	Initiating defect
Acceptance of ambiguous approved field	Semantic contract weakness	Contributing factor
Missing authoritative status verification	Harness validation fault	Missing protective control
Confident incorrect recommendation	Model output	Downstream symptom

This is why fault isolation must identify more than the component where the final failure becomes visible.
14.8 Corrective architecture

The corrected system preserves authoritative business state, exposes explicit execution outcomes and independently enforces authorization.
14.9 Regression verification
The engineering team should introduce tests at several levels.
Test	Expected result
Tool adapter unit test	Pending status remains pending
Tool contract test	Transport success does not imply approval
Harness integration test	Correct business state reaches the model
Model evaluation	Model explains missing approval correctly
Authorization negative test	Unapproved operation cannot execute
Multi-turn regression	Pending status remains consistent across turns
End-to-end evaluation	Final answer reflects authoritative state

The objective is not simply to repair the observed case, but to prevent the same failure mechanism from recurring in related workflows.

15. Production fault isolation reference architecture
A diagnosable enterprise AI application should provide infrastructure for component substitution, execution reconstruction and controlled verification.

15.1 Architecture responsibilities
Component	Responsibility
Boundary instrumentation	Capture actual component inputs and outputs in an authorized manner
Trace store	Reconstruct execution relationships
Configuration registry	Preserve versioned execution conditions
Fixture store	Maintain approved diagnostic and evaluation cases
Component substitution layer	Replace dependencies during testing
Replay engine	Reproduce execution under controlled conditions
Fault injection framework	Introduce controlled dependency failures
Evaluation engine	Measure component and workflow correctness
Regression suite	Prevent recurrence of confirmed defects
Release quality gate	Prevent deployment of unacceptable regressions

15.2 Design principles for diagnosability
A production agent harness should expose explicit component interfaces and versioned execution contracts. This allows engineers to substitute model adapters, retrieval providers and tool implementations without restructuring the entire system.

For reliable fault isolation, important architectural characteristics include modular boundaries, immutable effective configuration per run, deterministic validation, mandatory policy enforcement and structured execution events.

These characteristics support diagnosis while keeping the model independent from the underlying execution infrastructure.

16. Practical fault isolation decision framework
The following interactive decision framework summarizes how to investigate an observed AI failure.
Fault isolation decision tree
Diagnostic step 1 of 5Did the required authoritative evidence reach the effective model context?
Yes
No

Guides investigation toward candidate fault domains; it does not independently establish causation.

17. Architectural trade-offs
Design decision	Benefit	Trade-off
Modular component interfaces	Easier substitution and fault isolation	Additional contract management
Scripted model tests	Deterministic harness verification	Does not test actual model quality
Direct model evaluation	Isolates inference behavior	May omit production orchestration conditions
Oracle retrieval	Separates evidence quality from generation quality	Requires curated reference evidence
Mock external tools	Safe, repeatable integration tests	May not reproduce real dependency behavior
Live integration tests	Realistic execution evidence	Higher cost and environmental variability
Detailed boundary tracing	Improved root cause investigation	Storage and privacy considerations
Fault injection	Tests failure handling and resilience	Requires controlled test environments
Independent authorization gates	Protects critical business invariants	Additional validation complexity
Versioned replay fixtures	Improves reproducibility	Maintenance and data governance overhead

An effective testing strategy combines controlled component tests with realistic integration and end-to-end evaluations.

Neither approach is sufficient independently.

18. Certification exam reasoning
18.1 Recognizing the correct diagnostic technique
Question scenario	Preferred engineering approach
Model produces incorrect answers from correct evidence	Isolate model behavior using verified fixed context
Model succeeds directly but fails inside the application	Investigate harness context assembly and orchestration
Harness behavior varies due to model nondeterminism	Substitute a scripted model
Correct tool arguments become incorrect during execution	Inspect harness dispatch and parameter transformation
Tool returns incorrect results for verified parameters	Test tool implementation and dependency independently
API succeeds but business action fails	Distinguish transport status from business outcome
Relevant documents never reach the model	Inspect retrieval and context-selection stages
Generation succeeds with gold documents but fails with normal retrieval	Investigate retrieval using oracle evidence
Relevant documents are retrieved but answers remain incorrect	Investigate context assembly, model grounding and instructions
All individual components pass but workflow fails	Inspect integration and semantic contracts
Multiple components changed simultaneously	Use controlled component substitution
Engineers need to test timeout handling	Inject controlled dependency failures
One replay passes after an intermittent failure	Perform repeated trials
Correct tool output is misinterpreted downstream	Inspect result normalization and semantic integration
A transaction outcome is uncertain after timeout	Reconcile authoritative state before retry
Root cause is confirmed	Apply targeted correction and regression verification

18.2 Common certification traps
Incorrect approach	Why it is insufficient
Replace the model immediately	Does not establish model responsibility
Increase context length for every RAG failure	Does not repair missing or outdated evidence
Improve the prompt to compensate for a defective API	Addresses the wrong component
Assume HTTP 200 means business success	Confuses transport with business outcomes
Evaluate only final responses	Does not reveal the responsible execution stage
Assume valid JSON guarantees correct action	Ignores semantic and authorization requirements
Change multiple components simultaneously during diagnosis	Weakens causal attribution
Use only mocked dependencies	Misses real integration defects
Use only live model tests	Makes deterministic harness testing difficult
Consider one passing replay sufficient	Ignores nondeterminism
Automatically retry every failed tool invocation	Risks duplicate side effects
Disable safety controls to simplify diagnosis	Introduces unacceptable operational risks
Treat a security denial as a failure automatically	Authorization may be functioning correctly
Stop after correcting the initiating defect	May leave contributing weaknesses unaddressed

18.3 The exam mental model
When analyzing a scenario-based question, identify the evidence already available.

If the question states that the model received correct inputs, consider model-level evaluation.

If it states that the model produced correct tool arguments but the tool was invoked incorrectly, consider harness execution.

If the tool receives correct parameters but returns incorrect data, consider tool integration.

If the relevant knowledge is missing before inference, consider retrieval or context assembly.

If components work individually but fail together, consider integration contracts and distributed state.

The best answer usually isolates the suspected fault using evidence rather than introducing an unrelated architectural improvement.

19. Key terminology
Term	Definition
Fault	Underlying defect or adverse condition
Error	Incorrect internal state or intermediate result
Failure	Observable deviation from expected behavior
Fault domain	Architectural area containing candidate causes
Fault isolation	Identifying components or conditions responsible for a failure
Component boundary	Interface through which components exchange information
Test double	Controlled replacement for a production dependency
Stub	Replacement returning predetermined results
Mock	Replacement verifying expected interactions
Fake	Simplified working implementation
Spy	Component recording interactions for inspection
Oracle retrieval	Supplying known relevant evidence to isolate generation behavior
Component substitution	Replacing a component to evaluate its causal contribution
Fault injection	Deliberately introducing controlled failure conditions
Semantic contract	Defined business meaning of exchanged data
Regression evaluation	Verification that previously supported behavior remains correct
Defense in depth	Multiple independent controls that contain failure propagation


20. Lesson summary

Model fault isolation

Evaluate model behavior using verified context and controlled inference conditions.



Harness fault isolation

Use scripted model responses to test state, orchestration, policy and execution behavior.



Tool fault isolation

Independently validate tool inputs, external execution and normalized business outcomes.



Retrieval fault isolation

Evaluate knowledge preparation, search, ranking and context selection independently.



Integration diagnosis

Inspect boundaries where correct component outputs may be transformed or misinterpreted.



Controlled experimentation

Use substitution, replay, test doubles and fault injection to validate hypotheses.



Verified remediation

Correct the responsible mechanism, strengthen protective controls and prevent regression.



Consolidated understanding — Phase 4
Lesson	Engineering capability	Fundamental question
4.1 — Multi-Turn and Multi-Agent Failure Diagnosis	Causal reconstruction	Where did the execution first diverge?
4.2 — Model, Harness, Tool and Retrieval Fault Isolation	Component isolation	Which component or interaction is responsible?

Together, these lessons establish the foundation for systematic AI application debugging.

The most important principle of Lesson 4.2:

Do not optimize the model, modify the prompt, rebuild the retrieval index or redesign the harness until diagnostic evidence identifies the responsible failure mechanism.

Isolate the component, validate the hypothesis, implement the targeted correction and verify the complete business outcome.

All banking scenarios, experimental results, reliability measurements and configuration examples in this lesson are illustrative teaching material, not official certification thresholds or validated production results.
