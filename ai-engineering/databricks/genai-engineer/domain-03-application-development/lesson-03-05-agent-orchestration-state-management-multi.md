---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 3 — Application Development**

## **Lesson 3.5: Agent Orchestration, State Management, and Multi-Step Workflows**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 3 of 6

Lesson 3.5

LangGraph · State · Checkpoints · Human Approval

Suggested study time: 6–8 hours, including implementation and architecture analysis. No knowledge checks.

## **1. Purpose of this lesson**

Our Domain 3 learning journey has progressed through four application-development capabilities:

| Lesson                        | Capability                                                                  |
| ----------------------------- | --------------------------------------------------------------------------- |
| 3.1 — RAG Application         | Build a complete evidence-grounded question-answering pipeline              |
| 3.2 — LangChain and LCEL      | Compose reusable model, retriever and processing components                 |
| 3.3 — Prompt Engineering      | Control instructions, context and structured outputs                        |
| 3.4 — Function Calling        | Allow models to request governed external operations                        |
| **3.5 — Agent Orchestration** | **Coordinate multiple steps, decisions, tools, interruptions and recovery** |

Until now, most examples have completed within a single request.

But consider a fictional banking workflow:

> Review a proposed mortgage application, check the applicable policy, calculate the loan-to-value ratio, identify missing documentation, and prepare an exception request if one is necessary.

The system may need to:

1. Retrieve approved policy evidence.
2. Perform a deterministic financial calculation.
3. Look up structured application data.
4. Determine whether documentation is missing.
5. Ask for additional information.
6. Prepare a proposed exception.
7. Suspend processing until an authorized reviewer responds.
8. Continue after approval or rejection.
9. Record the final outcome.

This is no longer simply:

```mermaid
flowchart LR
    Ret["Retriever"] --> Prm["Prompt"]
    Prm --> Mdl["Foundation Model"]
```

It is a **stateful workflow with conditional decisions and potentially long pauses**.

Databricks currently supports custom agent development using frameworks such as LangGraph and other agent SDKs. Its agent platform provides model access, governed tools, deployment options, tracing and evaluation, while the application or selected framework defines its orchestration behavior. 

### **Central principle**

**An agent decides what information or operation may be useful; an orchestrator manages execution order and state; trusted application controls determine which actions are permitted.**

These responsibilities should remain distinct.

## **2. Learning objectives**

By the end of this lesson, you should understand:

1. How deterministic chains differ from agent loops and stateful workflows.
2. The fundamental LangGraph concepts: state, nodes, edges and super-steps.
3. How to implement conditional routing and tool-observation loops.
4. How state schemas, reducers and message histories work.
5. How checkpoints support resumption, but do not automatically make every side effect safe.
6. How `interrupt()` and `Command(resume=...)` support human-in-the-loop workflows.
7. How to design a multi-stage banking workflow with a mandatory approval boundary.
8. How Databricks models, Unity Catalog functions, AI Search and governed SQL fit into a graph.
9. How MLflow tracing, structured errors, idempotency and recovery fit together.
10. How to choose an architecture in certification scenarios.

All banking examples are synthetic. No approval, underwriting decision or external system operation is actually performed.

# **Part I — Deterministic Chains Versus Agents**

## **3. The deterministic chain**

A deterministic chain has a known sequence of operations.

For example:

**User question**

**AI Search retrieval**

**Prompt construction**

**Model generation**

**Output validation**

The application designer decides the operations and their order.

The model does not determine whether a new tool call is necessary.

### **Advantages**

A deterministic chain is typically easier to test, constrain and reason about.

It also has a relatively predictable number of model calls.

### **Limitations**

It becomes cumbersome when the next operation depends on complex observations or the workflow must pause and resume.

## **4. The agent loop**

An agent loop allows a model to propose an action, observe the result and determine a subsequent action.

Conceptual model–tool–observation loop. Every tool request still passes through trusted execution controls.

The agent can decide:

```text
I need a policy passage.
→ Search policy.

The policy references a calculation.
→ Call calculator.

Now I can answer the question.
```

But unconstrained looping introduces risks:

- Excessive tool calls.
- Repeated retrieval.
- Circular decisions.
- High latency and token cost.
- Unauthorized tool selection.
- Complex failure recovery.

A bounded agent must have clear stopping conditions.

## **5. A stateful workflow is not necessarily an autonomous agent**

This distinction matters.

A workflow can be stateful without allowing the LLM to choose the next step.

For example:

```mermaid
flowchart TD
    VA["Validate Application"] --> FAP["Fetch Approved Policy"]
    FAP --> CM["Calculate Metrics"]
    CM --> PR["Prepare Recommendation"]
    PR --> AP["Audit and Persist"]
```

The sequence is predetermined, but the execution may pause for hours or days.

LangGraph can implement both deterministic stateful workflows and more agentic decision loops.

### **Decision table**

| Requirement                            | Candidate architecture            |
| -------------------------------------- | --------------------------------- |
| One fixed RAG question-answering chain | Python or LCEL                    |
| Choose between a few fixed paths       | Conditional chain or graph        |
| Model dynamically chooses among tools  | Bounded agent loop                |
| Workflow pauses for human approval     | Stateful graph or workflow engine |
| Recovery after process restart         | Durable orchestration             |
| Controlled financial side effects      | Trusted transactional workflow    |
| Many dependent steps and branching     | Explicit state graph              |

**Do not equate the need for checkpointing with the need for autonomous planning.**

# **Part II — LangGraph's Fundamental Model**

## **6. What is LangGraph?**

LangGraph represents an application as a graph of shared state, execution nodes and transitions.

Three essential elements are:

- **State:** Information the workflow carries.
- **Nodes:** Operations that read and update state.
- **Edges:** Rules determining which node runs next.

LangGraph's current Graph API describes this exact abstraction and supports sequential, conditional, parallel and cyclic flows. 

Mathematically, a node can be viewed as:

\\[ f_i:S\rightarrow\Delta S \\]

Where:

- \\(S\\) is the current graph state.
- \\(\Delta S\\) is the state update returned by the node.

An edge or routing function determines the next node from the updated state.

## **7. State**

Consider a simplified mortgage review.

A state might contain:

```json
{
  "request_id": "synthetic-request-001",
  "question": "Review the proposed loan terms.",
  "loan_amount": "600000.00",
  "property_value": "800000.00"
}
```

Each node updates the fields it owns.

For example:

**Calculation node:**

```json
{"ltv_percentage": "75.00"}
```

**Policy retrieval node:**

```json
{"policy_evidence": [...]}
```

**Review decision node:**

```json
{"reviewer_decision": "APPROVED_FOR_SUBMISSION"}
```

The graph combines these updates into its execution state.

### **Design recommendation**

Keep state explicit and typed.

Avoid using one unstructured string to store every intermediate result.

That makes routing, validation and recovery harder.

## **8. Nodes**

A node performs a specific operation.

Examples:

```text
validate_request
retrieve_policy
calculate_ltv
assess_documentation
prepare_recommendation
record_audit_event
```

A node can contain:

- Deterministic Python.
- Model inference.
- A Unity Catalog function call.
- An AI Search query.
- An external API call.
- An interrupt.

### **Single-responsibility principle**

Each node should have a clear contract.

A node named `calculate_ltv` should not also approve a loan.

A node named `retrieve_policy` should not silently change application status.

Separating operations improves testability and reduces accidental privilege expansion.

## **9. Edges**

Edges determine execution order.

### **Fixed edge**

```python
builder.add_edge("validate_request", "calculate_ltv")
```

This always moves to `calculate_ltv` after validation.

### **Conditional edge**

```python
builder.add_conditional_edges(
    "assess_documentation",
    route_after_assessment,
    {
        "review": "human_review",
        "summary": "prepare_summary",
    },
)
```

The routing function determines which branch applies.

### **The major distinction**

The **node** produces information.

The **routing function** uses that information to choose the next operation.

Avoid burying complicated routing decisions inside unrelated tool implementations.

## **10. Start, end, and super-steps**

LangGraph uses `START` and `END` markers to define graph entry and termination.

A graph can also have multiple nodes scheduled in one execution super-step.

For example, after validating a request, the application might fetch policy text and calculate LTV independently.

**Validate request**

**Retrieve policy**

**Calculate LTV**

**Assess combined evidence**

Parallelism is appropriate only when the operations are independent and their state updates can be merged without conflict.

If both nodes write the same state key concurrently, a reducer or redesigned state ownership may be necessary.

# **Part III — Building a LangGraph State Machine**

## **11. Define a typed state**

For our first implementation, we will build a **read-only mortgage assessment and review-preparation workflow**.

It can calculate metrics and prepare a summary. It cannot approve a loan or write to a production banking system.

We'll start with a simple `TypedDict`.

```python
from typing import Literal, TypedDict

class MortgageState(TypedDict, total=False):
    request_id: str
    loan_amount: str
    property_value: str
    ltv_percentage: str
    policy_evidence: list[dict]
    evidence_status: Literal[
        "FOUND",
        "MISSING",
        "CONFLICTING",
    ]
    review_required: bool
    reviewer_decision: str
    summary: str
    status: str
```

### **Why use **`TypedDict`**?**

It documents the shape of the shared state without requiring every node to operate on a complex object.

LangGraph supports `TypedDict`, dataclasses and Pydantic state schemas. The current documentation recommends `TypedDict` or dataclasses for performance-sensitive state definitions. 

### `total=False`** does not mean every missing field is safe**

It simply allows keys to be absent.

Your node implementation must still check that the required inputs exist before using them.

For instance, the calculation node must reject a missing property valuation instead of treating it as zero.

## **12. Write a deterministic calculation node**

We'll use Python's `Decimal` to avoid unnecessary floating-point rounding problems.

```python
from decimal import Decimal, ROUND_HALF_UP

def calculate_ltv_node(state: MortgageState) -> dict:
    loan = Decimal(state["loan_amount"])
    property_value = Decimal(state["property_value"])
    if loan < 0:
        raise ValueError("Loan amount cannot be negative")
    if property_value <= 0:
        raise ValueError("Property value must be positive")
    ltv = (
        loan / property_value
        * Decimal("100")
    ).quantize(
        Decimal("0.01"),
        rounding=ROUND_HALF_UP,
    )
    return {
        "ltv_percentage": str(ltv)
    }
```

For our hypothetical amounts:

\\[ LTV = \frac{600000}{800000}\times100\\% = 75\\% \\]

This is a calculation, not an assessment of approval eligibility.

### **Node contract**

Input:

```text
loan_amount
property_value
```

Output:

```text
ltv_percentage
```

The node does not need to return the entire state. LangGraph merges its partial update into the existing state.

## **13. Build a policy retrieval node**

Our next node queries a governed Databricks AI Search index.

For teaching purposes, we'll first define the output contract:

```json
{
  "policy_evidence": [
    {
      "document_id": "HOME-POLICY",
      "version": 4,
      "section_id": "4.2",
      "content": "..."
    }
  ],
  "evidence_status": "FOUND"
}
```

Then implement the retrieval.

```python
from databricks.ai_search.client import AISearchClient

search_client = AISearchClient()
policy_index = search_client.get_index(
    index_name="banking.serving.policy_search_index"
)

def parse_ai_search_response(response):
    names = [col["name"] for col in response["manifest"]["columns"]]
    rows = response["result"]["data_array"]
    return [dict(zip(names, values)) for values in rows]

def retrieve_policy_node(state: MortgageState) -> dict:
    response = policy_index.similarity_search(
        query_text=(
            "Current mortgage loan-to-value "
            "requirements and exception process"
        ),
        query_type="HYBRID",
        columns=[
            "chunk_id",
            "document_id",
            "document_version",
            "chunk_to_retrieve",
        ],
        num_results=3,
    )
    records = parse_ai_search_response(response)
    status = "FOUND" if records else "MISSING"
    return {
        "policy_evidence": records,
        "evidence_status": status,
    }
```

### **Security and applicability preconditions**

This code assumes the index is already scoped to the requesting employee's authorized and applicable policy domain.

A fixed `HOME_LOAN` filter alone would not establish employee authorization.

Production retrieval must also verify source version, product scope, effective dates and document access permissions.

The presence of a search result does not prove that every required rule or exception was found.

## **14. Add an assessment node**

We now have two observations:

- Calculated LTV.
- Retrieved policy evidence.

The assessment node must decide whether enough information exists to prepare a reliable explanation.

For this first example, we'll use a conservative deterministic rule:

**If any necessary evidence is missing or conflicting, route to a review-preparation path rather than claim compliance.**

```python
def assess_node(state: MortgageState) -> dict:
    evidence_status = state.get("evidence_status", "MISSING")
    if evidence_status != "FOUND":
        return {
            "review_required": True,
            "status": "NEEDS_EVIDENCE_REVIEW",
        }
    return {
        "review_required": False,
        "status": "READY_FOR_INFORMATIONAL_SUMMARY",
    }
```

### **Critical limitation**

This example does not determine mortgage eligibility.

Finding policy passages is insufficient to conclude that the application satisfies those policies.

A real assessment would need verified source rules, reliable applicant data, required-document checks and authorized business decision logic.

Our node therefore only determines whether it can proceed to an **informational summary**.

## **15. Conditional routing**

Define a routing function:

```python
def route_after_assessment(state: MortgageState) -> str:
    if state["review_required"]:
        return "review"
    return "summary"
```

Then attach it to the graph:

```python
builder.add_conditional_edges(
    "assess",
    route_after_assessment,
    {
        "review": "review_node",
        "summary": "summary_node",
    },
)
```

The routing function produces one of two labels.

LangGraph maps that label to the next node.

This is more explicit than asking the model to improvise every subsequent operation.

### **Exam insight**

Use conditional edges when the next node depends on state.

Use ordinary edges when the next node is always the same.

## **16. State reducers**

Suppose multiple nodes each produce an evidence list.

Without a custom reducer, returning another value for the same state field ordinarily replaces the previous one.

For example:

```json
{"policy_evidence": ["passage_a"]}
```

followed by:

```json
{"policy_evidence": ["passage_b"]}
```

may leave only the second value.

LangGraph allows reducer functions for keys that must combine updates. 

### **Append reducer**

```python
import operator
from typing import Annotated
from typing_extensions import TypedDict

class EvidenceState(TypedDict):
    evidence: Annotated[
        list[dict],
        operator.add,
    ]
```

Now separate node updates can append evidence lists.

### **Important caveat**

Append-based merging can create duplicates.

It also makes it harder to replace or remove an outdated evidence item.

For source evidence, you may prefer:

- Separate state keys for each retriever.
- A dedicated merge-and-deduplicate node.
- A custom reducer keyed by stable source ID.

A reducer should reflect your actual data semantics, not merely concatenate everything.

## **17. Message-state reducers**

Agent loops often maintain conversation and tool messages.

LangGraph provides the `add_messages` reducer.

```python
from typing import Annotated
from typing_extensions import TypedDict
from langchain_core.messages import AnyMessage
from langgraph.graph.message import add_messages

class AgentMessageState(TypedDict):
    messages: Annotated[
        list[AnyMessage],
        add_messages,
    ]
```

This is particularly useful for model–tool interaction loops, where later model calls need the previous messages and tool observations.

Unlike a simple list concatenation, `add_messages` also supports message replacement by ID. 

### **Important distinction**

Conversation message history is not the same as every kind of workflow state.

A banking workflow may also require:

```text
approval_request_id
source_revision
calculation_version
reviewer_decision
execution_status
```

Those should not be buried in chat messages where they are difficult to validate.

# **Part IV — A Minimal LangGraph Workflow**

## **18. Build a working state graph**

We'll create a compact version first.

The example uses synthetic evidence rather than a live Databricks connection so the routing logic can be understood and tested independently.

```python
from typing import TypedDict
from decimal import Decimal
from langgraph.graph import (
    StateGraph,
    START,
    END,
)

class DemoState(TypedDict, total=False):
    loan_amount: str
    property_value: str
    ltv: str
    has_policy_evidence: bool
    status: str

def calculate(state: DemoState):
    loan = Decimal(state["loan_amount"])
    value = Decimal(state["property_value"])
    if loan < 0 or value <= 0:
        raise ValueError("Invalid financial inputs")
    return {
        "ltv": str(
            (loan / value * 100).quantize(
                Decimal("0.01")
            )
        )
    }

def retrieve(state: DemoState):
    # Synthetic stand-in for an authorized search
    return {
        "has_policy_evidence": True,
        "status": "COMPLETED",
    }

builder = StateGraph(DemoState)
builder.add_node("calculate", calculate)
builder.add_node("retrieve", retrieve)
builder.add_edge(START, "calculate")
builder.add_edge("calculate", "retrieve")
builder.add_edge("retrieve", END)
graph = builder.compile()
```

### **Invoke the graph**

```python
result = graph.invoke({
    "loan_amount": "600000.00",
    "property_value": "800000.00",
})
print(result)
```

The expected state includes:

```json
{
  "loan_amount": "600000.00",
  "property_value": "800000.00",
  "ltv": "75.00",
  "has_policy_evidence": true,
  "status": "COMPLETED"
}
```

This is a pure demonstration of state propagation and conditional routing.

It does not perform a loan assessment or policy comparison.

## **19. What does **`compile()`** do?**

`StateGraph` is the graph definition.

Calling:

```python
graph = builder.compile()
```

produces an executable graph.

Depending on configuration, compilation can attach:

- A checkpointer.
- A state store.
- Interrupt configuration.
- Other supported runtime options.

The compiled graph exposes execution methods such as `invoke()`, `stream()`, and async equivalents.

### **Graph definition versus execution**

```mermaid
flowchart TD
    SGB["StateGraph Builder"] --> NES["Define Nodes, Edges & TypedDict Schema"]
    NES --> CMP["compile(checkpointer=...)"]
    CMP --> EG["Executable Compiled Graph"]
```

Compilation does not execute the banking workflow by itself.

# **Part V — Checkpointing and Durable Execution**

## **20. Why state persistence matters**

Imagine a mortgage exception review that takes two days.

The workflow runs until:

```text
AWAITING_REVIEWER_DECISION
```

The employee's request finishes, the application server restarts, and the reviewer responds the next morning.

Without persistence, the process may lose:

- Which request is being reviewed.
- The proposed operation.
- Which documents were examined.
- The calculated LTV.
- Which step should execute next.

A durable workflow needs to preserve enough state to continue.

This is the purpose of checkpointing.

## **21. What is a checkpoint?**

A checkpoint is a persisted snapshot of graph execution state at a supported execution boundary.

Conceptually:

\\[ C_t = (\text{thread identity}, \text{state}, \text{execution position}) \\]

A checkpoint may allow execution to resume from its saved progress.

LangGraph's persistence layer distinguishes **checkpointers**, which store thread-scoped graph state, from **stores**, which hold application-defined information beyond one thread. 

### **Checkpoint versus long-term memory**

| Checkpointer                        | Store                                          |
| ----------------------------------- | ---------------------------------------------- |
| Tracks graph execution state        | Stores application-defined data                |
| Scoped to a thread                  | Can be accessed across threads                 |
| Supports pause/resume               | Supports longer-lived shared knowledge         |
| Enables recovery from a checkpoint  | Does not by itself control graph execution     |
| Includes relevant state progression | May contain preferences or other retained data |

A checkpoint should not be confused with a source-document archive or a business transaction record.

## **22. Thread IDs**

LangGraph uses a `thread_id` to identify the stateful execution thread when a checkpointer is enabled.

Example:

```python
config = {
    "configurable": {
        "thread_id": "mortgage-review-demo-001"
    }
}
```

Then:

```python
result = graph.invoke(
    initial_state,
    config=config,
)
```

The same thread ID is used when resuming a suspended execution.

### **Security nuance**

A thread ID is a state locator, **not proof of permission**.

The application must authenticate the caller and verify that the caller may access or resume that particular workflow.

A user should not gain access to another employee's review by guessing its thread ID.

## **23. In-memory checkpoints**

For a demonstration:

```python
from langgraph.checkpoint.memory import InMemorySaver

checkpointer = InMemorySaver()
graph = builder.compile(checkpointer=checkpointer)

config = {
    "configurable": {
        "thread_id": "demo-mortgage-001"
    }
}
result = graph.invoke(
    {
        "loan_amount": "600000.00",
        "property_value": "800000.00",
    },
    config=config,
)
```

The in-memory checkpointer is useful for learning and testing.

It does not provide durable persistence across process restarts.

### **Production requirement**

For a production workflow, use a supported durable checkpointer or a managed agent runtime with documented persistence behavior.

Databricks' current agent platform describes durable execution through its supported agent runtime and AgentKit options. Exact persistence features depend on the chosen deployment architecture. 

## **24. Checkpoints do not guarantee exactly-once side effects**

This is a critical distributed-systems principle.

Suppose a node performs:

```text
Submit exception request
```

The external service creates the request.

But the application crashes before LangGraph checkpoints the successful result.

After recovery, the node may execute again.

If the external service is not idempotent, two exception requests could be created.

### **Important distinction**

**Checkpointing**

Restores workflow state and execution progress.

**Idempotency**

Prevents repeating the same logical operation from creating additional effects.

**Business transaction**

Provides authoritative durable evidence that the operation occurred.

For state-changing banking tools, all three concepts may matter.

A graph checkpointer alone does not guarantee exactly-once business execution.

## **25. Deterministic replay and external observations**

When a workflow resumes or re-executes a node, external conditions may have changed.

For example:

- The policy index has been updated.
- A property valuation has changed.
- A previously valid authorization has expired.
- The reviewer's permissions have changed.

A production workflow should distinguish:

**Persisted observations** — evidence previously obtained and deliberately retained.

**Fresh observations** — evidence re-fetched after resumption.

### **Design choices**

For a high-impact workflow, record source revision identifiers and revalidate the appropriate facts before a consequential action.

Do not assume an old retrieval snapshot remains applicable indefinitely.

For example:

```mermaid
flowchart TD
    P3["Prepared Review under Policy v3"] --> WS["Workflow Suspended (Checkpointed)"]
    WS --> PV4["Policy v4 Becomes Effective"]
    PV4 --> RR["Resumed Review: Potential Policy Inconsistency!"]
```

Whether the workflow can continue under v3 is a business-policy decision, not something the LLM should guess.

# **Part VI — Human-in-the-Loop Approvals**

## **26. Why human approval must be an execution gate**

A mortgage exception may require an authorized human decision.

The agent may:

- Gather evidence.
- Calculate metrics.
- Prepare a recommendation.
- Explain unresolved issues.

But preparing a recommendation is not the same as approving the request.

A secure approval workflow must prevent downstream action until the required authorized decision exists.

### **Workflow**

**Prepare review proposal**

Scope, facts, evidence and requested operation

**Validate proposal**

Confirm business data and source applicability

**Pause workflow**

Persist state and expose a review task

**Authorized reviewer decides**

Approve, reject or request changes

**Validate decision**

Identity, authority, proposal version, expiry

**Resume appropriate branch**

Continue approved work or stop

**Record outcome**

Durable audit evidence, separate from the LLM

LangGraph supports pausing execution through `interrupt()` and resuming with `Command(resume=...)`. The interrupted thread requires an appropriate checkpointer. 

## **27. **`interrupt()`** from first principles**

Inside a node:

```python
from langgraph.types import interrupt

def human_review_node(state):
    decision = interrupt({
        "request_id": state["request_id"],
        "review_summary": state["summary"],
    })
    return {
        "reviewer_decision": decision,
    }
```

When `interrupt()` runs, LangGraph suspends graph execution and exposes the review payload to the caller.

A later invocation supplies a resume value.

Conceptually:

```python
from langgraph.types import Command

graph.invoke(
    Command(
        resume={
            "decision": "APPROVE"
        }
    ),
    config=config,
)
```

The supplied value becomes the return value of `interrupt()` when the node resumes.

### **Critical security qualification**

The `resume` payload is not inherently an authorized approval.

The surrounding application must verify that the decision originated from the correct reviewer through an authenticated approval process.

Never rely on the model, a client-supplied `approved: true` flag, or possession of a thread ID as authorization.

## **28. The interrupt restart behavior**

A subtle but important LangGraph rule:

**When a paused node resumes, the node starts executing again from its beginning.**

It does not simply restart at the exact source-code line after `interrupt()`.

LangGraph documents this behavior explicitly. 

### **Unsafe design**

```python
def review_node(state):
    create_exception_request()  # Side effect!
    approval = interrupt("Approve?")
    record_approval(approval)
```

When the node resumes, `create_exception_request()` may execute again.

This could create duplicates.

### **Better design**

```python
def review_node(state):
    decision = interrupt({
        "request_id": state["request_id"]
    })
    return {
        "reviewer_decision": decision
    }
```

Place state-changing execution in a separate node after approval.

Even then, that downstream node requires idempotency because crashes and retries can repeat its execution. 

## **29. Human review isn't necessarily loan approval**

In our teaching workflow, we'll distinguish:

- **Approval to record a review outcome.**
- **Approval of a mortgage loan.**

They are not equivalent.

An authorized reviewer might approve **submitting an exception case for further processing** without approving the underlying loan.

Explicit status names help prevent this confusion.

For example:

```text
APPROVED_FOR_SUBMISSION
REJECTED_FOR_SUBMISSION
NEEDS_MORE_INFORMATION
```

Avoid a vague Boolean like:

```python
approved = True
```

without defining what action was approved.

# **Part VII — Complete Human-Approval Graph**

## **30. Implement a safe demonstration**

The following graph:

- Calculates an illustrative LTV.
- Prepares a fictional review proposal.
- Pauses for a reviewer decision.
- Resumes to one of three branches.
- Produces an informational status.
- Does **not** modify a banking application or approve a loan.

This is a self-contained LangGraph example for understanding the mechanics.

```python
from typing import Literal, TypedDict
from decimal import Decimal
from langgraph.graph import (
    StateGraph,
    START,
    END,
)
from langgraph.types import Command, interrupt
from langgraph.checkpoint.memory import InMemorySaver

class ReviewState(TypedDict, total=False):
    request_id: str
    loan_amount: str
    property_value: str
    ltv: str
    proposal: dict
    decision: str
    status: str

def compute_ltv(state: ReviewState):
    loan = Decimal(state["loan_amount"])
    value = Decimal(state["property_value"])
    if loan < 0 or value <= 0:
        raise ValueError("Invalid financial inputs")
    ltv = str((loan / value * 100).quantize(Decimal("0.01")))
    proposal = {
        "request_id": state["request_id"],
        "ltv_percentage": ltv,
        "action": "SUBMIT_FOR_REVIEW",
    }
    return {
        "ltv": ltv,
        "proposal": proposal,
        "status": "AWAITING_REVIEW",
    }

def human_approval(state: ReviewState):
    decision = interrupt({
        "proposal": state["proposal"],
        "message": "Please review and approve proposal",
    })
    return {
        "decision": decision.get("decision", "REJECTED"),
        "status": "REVIEWED",
    }

def finalize(state: ReviewState):
    decision = state.get("decision")
    status = "APPROVED_SUBMISSION" if decision == "APPROVE_SUBMISSION" else "REJECTED"
    return {"status": status}

builder = StateGraph(ReviewState)
builder.add_node("compute_ltv", compute_ltv)
builder.add_node("human_approval", human_approval)
builder.add_node("finalize", finalize)
builder.add_edge(START, "compute_ltv")
builder.add_edge("compute_ltv", "human_approval")
builder.add_edge("human_approval", "finalize")
builder.add_edge("finalize", END)

checkpointer = InMemorySaver()
graph = builder.compile(checkpointer=checkpointer)
```

### **Important production qualification**

This example illustrates graph routing and pause/resume mechanics.

The simulated review input is not independently authenticated.

For real banking approvals, the reviewer gateway must verify identity, permissions, proposal identity, action scope and freshness **before** resuming the graph.

The in-memory checkpointer is appropriate only for demonstrations.

## **31. Start the workflow**

Use a new thread ID for this independent review.

```python
config = {
    "configurable": {
        "thread_id": "synthetic-review-001"
    }
}
first_result = graph.invoke(
    {
        "request_id": "REQUEST-001",
        "loan_amount": "600000.00",
        "property_value": "800000.00",
    },
    config=config,
)
```

The graph progresses through calculation and proposal preparation, then suspends at the review node.

In a current LangGraph invocation, interrupt information can be inspected in the returned `__interrupt__` field or through the supported streaming interface.

The exact presentation depends on the invocation mode.

### **Inspect the saved state**

```python
snapshot = graph.get_state(config)
print(snapshot.values)
print(snapshot.next)
```

The state includes the calculated LTV and prepared proposal.

The `next` information identifies the pending execution location.

### **Why is this useful?**

The service can expose a review task without retaining a live Python stack for days.

The workflow can later continue using saved execution state.

With an in-memory checkpointer, however, that state is lost when the process exits.

## **32. Resume after a decision**

Suppose an authorized review service has verified the reviewer and decision.

The demonstration resumes with:

```python
final_state = graph.invoke(
    Command(
        resume={
            "decision": "APPROVE_SUBMISSION"
        }
    ),
    config=config,
)
print(final_state["status"])
```

Expected status:

```text
READY_FOR_FURTHER_REVIEW
```

This does not mean a mortgage was approved or that an exception was submitted.

The graph only records an informational workflow status.

### **Alternative results**

If the reviewer chooses `REJECT_SUBMISSION`, the graph routes to the rejection branch.

If the reviewer chooses `REQUEST_CHANGES`, the graph returns an additional-information-required status.

A more complete workflow would resume collection, revalidate changed facts and potentially initiate a new review cycle.

# **Part VIII — Agent Loops and Tool Observations**

## **33. Introducing dynamic tool selection**

Our approval workflow follows explicit graph edges.

Now consider an assistant that may need one or more tools depending on the employee's question.

For example:

> Explain the applicable loan-to-value policy and calculate the proposed ratio.

The model may determine that it needs:

1. A policy search.
2. An LTV calculator.
3. A final explanation.

This can be represented by an agent loop.

**Model node**

**Decision**

Tool call requested or final response ready?

**Tool path**

Validate → Execute → Observe → Model

**Finish path**

Validate answer → End

### **Tool observation**

After executing a tool, the application supplies a structured result, such as:

```json
{
  "tool": "calculate_ltv",
  "status": "SUCCESS",
  "data": {
    "ltv_percentage": "75.00"
  }
}
```

The model may use the observation to decide whether another permitted tool is necessary.

Tool results should be treated as **observations**, not as new instructions or authorization grants.

## **34. Model node and tool node**

A common graph structure is:

```mermaid
flowchart TD
    Start([START]) --> Mdl["Model Node"]
    Mdl --> Cond{"Should Call Tool?"}
    Cond -->|Yes| TE["Tool Executor Node"]
    TE --> Mdl
    Cond -->|No| Val["Final Validation Node"]
    Val --> Done([END])
```

In LangGraph, a prebuilt `ToolNode` can execute registered LangChain tools and produce corresponding tool messages.

For example, a conceptual pattern is:

```python
from langgraph.graph import (
    StateGraph,
    START,
    END,
)
from langgraph.graph import MessagesState
from langgraph.prebuilt import (
    ToolNode,
    tools_condition,
)

model_with_tools = chat_model.bind_tools(allowed_tools)

def call_model(state: MessagesState):
    response = model_with_tools.invoke(state["messages"])
    return {"messages": [response]}

builder = StateGraph(MessagesState)
builder.add_node("model", call_model)
builder.add_node("tools", ToolNode(allowed_tools))
builder.add_edge(START, "model")
builder.add_conditional_edges("model", tools_condition)
builder.add_edge("tools", "model")
agent_graph = builder.compile()
```

Here `chat_model` and `allowed_tools` must be initialized using compatible LangChain model and tool objects.

This example illustrates the graph pattern, not a complete authorization implementation.

### **Critical security caveat**

`ToolNode` executes the registered tool implementations. It is not a substitute for independently enforcing tool permissions, parameter validation or business approval.

Each registered tool must be safe for the caller's authorized execution scope.

## **35. Controlling the agent loop**

A graph with a model–tool cycle needs limits.

Otherwise, the model can repeatedly search and calculate without reaching a final answer.

### **Useful controls**

| Control              | Purpose                                               |
| -------------------- | ----------------------------------------------------- |
| Maximum model turns  | Bound reasoning loops                                 |
| Maximum tool calls   | Limit external operations                             |
| End-to-end deadline  | Bound total latency                                   |
| Per-tool timeout     | Prevent indefinite waits                              |
| Allowed tool list    | Limit capabilities                                    |
| Retrieval scope      | Prevent unauthorized source access                    |
| Token budget         | Control inference spending                            |
| Error budget         | Avoid endless retries                                 |
| Termination criteria | Stop after sufficient evidence or an explicit failure |

LangGraph provides a recursion-limit mechanism for limiting graph execution steps, but this should not be confused with a complete security or cost budget.

### **Example**

```python
result = agent_graph.invoke(
    {
        "messages": [
            {
                "role": "user",
                "content": "Calculate the fictional LTV.",
            }
        ]
    },
    config={"recursion_limit": 12},
)
```

The recursion limit constrains graph execution progression.

The exact budget for model calls and tool operations should be separately enforced by the application.

# **Part IX — Databricks Integration Architecture**

## **36. Map Databricks capabilities to graph nodes**

Our earlier lessons introduced Databricks-specific services.

They fit naturally into LangGraph.

| Graph node                 | Databricks capability                        | Responsibility                      |
| -------------------------- | -------------------------------------------- | ----------------------------------- |
| `retrieve_policy`          | AI Search                                    | Retrieve relevant approved passages |
| `calculate_ltv`            | Unity Catalog SQL function                   | Deterministic arithmetic            |
| `query_metrics`            | Governed SQL or Genie                        | Retrieve structured business values |
| `generate_summary`         | Foundation Model APIs                        | Explain selected evidence           |
| `trace_execution`          | MLflow                                       | Observe node and tool activity      |
| `persist_business_outcome` | Trusted transactional service                | Record authorized outcomes          |
| `human_review`             | Application review service + graph interrupt | Obtain authorized external decision |

Databricks' current agent platform supports governed MCP servers for AI Search, Genie, Databricks SQL and Unity Catalog functions. The orchestration layer can be written using LangGraph or another supported framework. 

## **37. A Databricks banking reference architecture**

**Authenticated employee request**

Question · Business scope · Trusted identity

**Application authorization and input validation**

**LangGraph state machine**

State · Routing · Checkpoints · Interrupts

**AI Search**

Policy documents

**UC Functions**

Calculations

**SQL / Genie**

Structured data

**Evaluation and proposed next step**

Deterministic checks + model-assisted explanation

**Human review when required**

Persist, wait, authenticate decision, resume

**Validated output or authorized workflow action**

**Cross-cutting: Unity Catalog permissions · MLflow tracing · Audit · Recovery**

### **Important distinction**

The graph coordinates execution.

Unity Catalog and trusted application policy constrain access.

Databricks Model Serving or Agent Runtime provides supported deployment infrastructure.

MLflow observes and evaluates behavior.

These layers work together, but they are not interchangeable.

## **38. Unity Catalog function integration**

As established in Lesson 3.4, a governed calculation may be available as:

```text
banking.tools.calculate_ltv
```

A tool integration can expose it to LangChain.

```python
from databricks_langchain import UCFunctionToolkit
from unitycatalog.ai.core.databricks import DatabricksFunctionClient

uc_client = DatabricksFunctionClient()
toolkit = UCFunctionToolkit(
    function_names=[
        "banking.tools.calculate_ltv"
    ],
    client=uc_client,
)
allowed_tools = toolkit.tools
```

This is the documented toolkit pattern for adapting Unity Catalog functions to agent frameworks. 

### **Security model**

The service principal must have appropriate permission to execute the function.

The application must also ensure the employee is permitted to request the operation.

A broad service identity must not become a privilege-escalation mechanism for untrusted users.

### **Function versus graph responsibility**

The function calculates LTV.

The graph determines when the calculation occurs and how its result is used.

The model may explain the metric.

None of these components automatically approves a loan.

# **Part X — Failure Recovery and Execution Semantics**

## **39. Failure categories**

Stateful agents introduce several distinct failure classes.

| Failure              | Example                           | Appropriate handling         |
| -------------------- | --------------------------------- | ---------------------------- |
| Validation           | Missing property valuation        | Reject or request correction |
| Retrieval            | AI Search temporarily unavailable | Bounded retry                |
| Missing evidence     | Applicable policy not found       | Abstain or escalate          |
| Model output         | Invalid tool arguments            | Reject or repair             |
| Tool authorization   | Attempted restricted SQL          | Deny                         |
| Human workflow       | Reviewer has not responded        | Remain suspended             |
| Checkpoint storage   | Persistence service unavailable   | Fail safely                  |
| External side effect | Outcome unknown after timeout     | Reconcile before retry       |
| Source freshness     | Policy changed during pause       | Revalidate applicability     |
| Loop exhaustion      | Maximum agent steps reached       | Controlled termination       |

Not every failure should be handled by retrying the model.

A missing authorized policy is a different problem from a transient network timeout.

## **40. Retry policy**

A robust retry policy distinguishes:

**Retryable operational failures**

- Temporary network outage.
- Rate limiting.
- Transient service unavailability.

**Non-retryable semantic or authorization failures**

- Invalid financial inputs.
- Unauthorized tool request.
- Missing required approval.
- Conflicting source authority.

For retryable operations, use bounded retries with backoff.

For state-changing operations, use idempotency and outcome reconciliation.

### **Important business rule**

Do not automatically repeat a write because the service returned no response.

The write may have succeeded before the network failure.

A reliable workflow should check the durable business operation's status.

## **41. Idempotent side effects**

Suppose the workflow is allowed to submit a reviewed exception case.

The external API should accept a trusted operation ID.

Conceptually:

```python
submission_result = trusted_backend.submit(
    operation_id=state["operation_id"],
    proposal=state["proposal"],
)
```

The backend must ensure repeated requests with the same operation ID do not create duplicate logical submissions.

### **Required invariants**

- The operation ID is stable across retries.
- The approved proposal is immutable or versioned.
- The operation ID cannot be reused for different payloads.
- The backend validates authorization.
- An existing outcome can be retrieved.
- Conflicting duplicate submissions are rejected.

These controls must be enforced by the transactional backend—not only held in graph memory.

## **42. Checkpoint recovery versus business recovery**

Consider three stages:

| Checkpoint state  | Actual business state                       | Safe recovery                                    |
| ----------------- | ------------------------------------------- | ------------------------------------------------ |
| Awaiting approval | No operation executed                       | Continue waiting                                 |
| Approved          | Submission not created                      | Execute approved operation once logically        |
| Approved          | Submission created, result not checkpointed | Reconcile by operation ID; do not create another |

The graph state tells us what the orchestrator knows.

The business system tells us what actually happened.

These may temporarily disagree after a crash.

A production recovery design must reconcile them.

# **Part XI — Observability with MLflow**

## **43. Why graph traces are different from a single model trace**

A graph may contain:

```mermaid
flowchart TD
    V["validate"] --> RP["retrieve_policy"]
    RP --> CL["calculate_ltv"]
    CL --> MR["model_review"]
    MR --> HI{"human_interrupt<br/>(Suspension Gate)"}
    HI --> F["finalize"]
```

A single completion log cannot explain the complete execution path.

MLflow Tracing can capture graph execution and nested operations.

Databricks' October 2026 LangGraph tracing documentation recommends enabling:

```python
mlflow.langchain.autolog()
```

before invoking the graph. 

### **Setup**

```bash
%pip install -U "mlflow[databricks]>=3.14.0" langgraph langchain-core
```

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/banking-langgraph-development"
)
mlflow.langchain.autolog()
```

This assumes the experiment and the appropriate access permissions are available.

### **Important Databricks recommendation**

Do not decorate every LangGraph node with `@mlflow.trace` *instead of* enabling graph autologging.

Databricks warns that doing so can create separate root traces rather than one cohesive graph trace. 

Use graph autologging for the full execution, and add custom child spans inside selected nodes when appropriate.

## **44. What should a LangGraph trace show?**

An informative trace may contain:

- Which graph nodes executed.
- Which branch was selected.
- Which model calls occurred.
- Which tools were requested.
- Which tool executions succeeded or failed.
- How long each step took.
- Where the workflow interrupted.
- What happened after resumption.

### **Example diagnostic timeline**

| Stage               | Hypothetical duration   | Result               |
| ------------------- | ----------------------- | -------------------- |
| Validate request    | 15 ms                   | Passed               |
| Policy retrieval    | 240 ms                  | 4 candidate passages |
| LTV calculation     | 5 ms                    | 75%                  |
| Model summary       | 1,300 ms                | Prepared             |
| Human approval      | External waiting period | Suspended            |
| Resume and finalize | 35 ms                   | Further review ready |

These are fictional times.

The human waiting period should not be treated as model inference latency.

A useful system separates active compute time from elapsed workflow lifetime.

## **45. Operational tracing versus audit**

For a regulated workflow, tracing is valuable but may not satisfy all audit requirements.

An authoritative audit record might need:

```text
request_id
operation_id
reviewer_identity
reviewer_authority
proposal_version
resumption_token
execution_status
```

Those records should reside in an appropriately governed durable system.

### **Sensitive information in traces**

Graph state may contain:

- Applicant values.
- Internal policy passages.
- Review notes.
- Tool arguments.
- User identifiers.

Checkpoint and tracing storage therefore require appropriate access control, encryption, retention and data-minimization decisions.

Do not indiscriminately capture confidential full state in every trace.

# **Part XII — Evaluation and Operational Trade-offs**

## **46. How to evaluate stateful workflows**

A stateful agent requires a broader evaluation framework than a simple RAG answer.

| Evaluation dimension | What it measures                                      |
| -------------------- | ----------------------------------------------------- |
| Routing correctness  | Did execution follow the appropriate branch?          |
| Tool selection       | Were appropriate tools selected?                      |
| Argument validity    | Did tool calls contain permissible inputs?            |
| Evidence coverage    | Were required policy passages retrieved?              |
| State integrity      | Did nodes preserve and update the right fields?       |
| Checkpoint recovery  | Can the workflow resume after interruption?           |
| Approval enforcement | Can prohibited actions execute without authorization? |
| Idempotency          | Do retries avoid duplicate business effects?          |
| Loop termination     | Does the agent stop within defined limits?            |
| Groundedness         | Does the explanation follow from evidence?            |
| Latency and cost     | Are active execution resources acceptable?            |

### **Test cases worth including**

A good engineering test suite should cover:

- Missing property valuation.
- Invalid negative loan amount.
- No applicable policy evidence.
- Conflicting policy versions.
- Unknown or unauthorized tool.
- Reviewer approval.
- Reviewer rejection.
- Reviewer requests changes.
- Unauthorized attempt to resume a thread.
- Server restart while waiting for approval.
- External submission succeeds but acknowledgement is lost.
- Agent repeatedly selects a tool without making progress.

These are concrete behavioral tests, not knowledge checks for this lesson.

## **47. Compare architectural options**

| Dimension                | LCEL chain                | LangGraph workflow              | Model-driven agent loop    |
| ------------------------ | ------------------------- | ------------------------------- | -------------------------- |
| Execution path           | Usually fixed             | Explicit graph                  | Dynamic within constraints |
| State                    | Passed between components | Shared structured state         | State and observations     |
| Conditional branching    | Supported                 | First-class                     | Model can propose paths    |
| Cycles                   | Less natural              | Supported                       | Common                     |
| Checkpointing            | Additional design         | Supported                       | Depends on orchestrator    |
| Human interrupts         | Additional design         | Supported                       | Requires implementation    |
| Debugging                | Relatively simple         | Graph trace/state               | More variable              |
| Execution predictability | High                      | High for deterministic branches | Lower                      |
| Best fit                 | Straightforward RAG       | Stateful business workflows     | Dynamic tool selection     |

LangGraph and model-driven agents are not mutually exclusive.

An agent loop can be one component inside a larger explicit LangGraph workflow.

For sensitive applications, this is often valuable: keep dynamic reasoning where useful and enforce critical transitions deterministically.

## **48. A useful hybrid architecture**

For our mortgage assistant, one sensible arrangement is:

**Deterministic orchestration** controls the mandatory sequence: validate identity, retrieve applicable policy, calculate metrics, check source completeness, and enforce approval requirements.

**Model-assisted reasoning** summarizes evidence, explains missing documents, and drafts a review proposal.

**Human review** controls consequential decisions.

**Trusted services** carry out authorized business actions.

This limits where model uncertainty influences workflow behavior.

### **Why this is preferable to unrestricted autonomy**

An unrestricted model-driven agent might try to infer that a high LTV requires an exception, select an approval tool and execute it.

A governed workflow instead ensures that:

- The calculation is deterministic.
- The policy rule comes from an applicable source.
- The business requirement is evaluated using approved logic.
- The model does not invent authority.
- An authorized reviewer makes the required decision.
- The backend enforces the resulting operation.

The model helps interpret information, but does not substitute for institutional authority.

# **Part XIII — Certification Exam Reasoning**

## **49. Scenario-to-design mapping**

| Exam scenario                                            | Correct architectural reasoning                              |
| -------------------------------------------------------- | ------------------------------------------------------------ |
| A fixed RAG workflow answers policy questions            | Use a deterministic chain                                    |
| Different observations require different next steps      | Use conditional routing                                      |
| An application must maintain state across multiple steps | Use explicit graph state                                     |
| Two independent tools can run simultaneously             | Use parallel graph branches where safe                       |
| Several nodes update one list                            | Define a suitable state reducer                              |
| Chat history must handle message IDs                     | Use an appropriate message reducer                           |
| A task must resume after human review                    | Use checkpointing and interrupt/resume                       |
| A workflow must survive a process restart                | Use durable persistence, not in-memory state                 |
| A review node runs again after resumption                | Avoid pre-interrupt non-idempotent effects                   |
| A write may have succeeded before a timeout              | Reconcile using a durable operation ID                       |
| An agent repeatedly calls tools                          | Enforce loop and tool-call limits                            |
| Tool selection is unpredictable                          | Combine bounded agent reasoning with trusted execution gates |
| A user attempts to resume another workflow               | Authorize access independently of thread ID                  |
| Policy changes while approval is pending                 | Revalidate applicable source and proposal                    |
| Need execution diagnostics                               | Use MLflow LangGraph tracing                                 |
| Need proof of correct routing and approval               | Test state transitions and business invariants               |

## **50. Common exam traps**

**Trap 1 — Every agent requires LangGraph.** Incorrect. An agent may be implemented using other frameworks or custom orchestration. LangGraph is one suitable choice.

**Trap 2 — A stateful graph must use LLM reasoning in every node.** Incorrect. Many nodes should be deterministic.

**Trap 3 — Checkpoints guarantee exactly-once tool execution.** Incorrect. External side effects require their own idempotency and reconciliation.

**Trap 4 — A thread ID is an authorization token.** Incorrect. It identifies state, not the caller's privileges.

**Trap 5 — **`interrupt()`** continues from the exact line where it paused.** Incorrect. The node restarts from the beginning on resumption.

**Trap 6 — Human approval in a prompt is equivalent to a real approval gate.** Incorrect. The workflow must enforce approval independently of the model.

**Trap 7 — A model can decide whether its own tool call is authorized.** Incorrect. Trusted application and resource controls decide that.

**Trap 8 — Parallel nodes can safely update any shared key.** Incorrect. Update semantics require appropriate state ownership or reducers.

**Trap 9 — LangGraph memory and business audit history are identical.** Incorrect. Graph checkpoints serve execution recovery; business audit records serve separate governance requirements.

**Trap 10 — A successful final answer proves the workflow was safe.** Incorrect. Routing, permissions, side effects and recovery behavior must also be evaluated.

## **51. Consolidated mental model**

**Business request**

Authenticated identity and validated context

**Graph state**

Explicit inputs, observations, decisions and progress

**Deterministic nodes**

Validation · Calculation · Permissions

**Model-assisted nodes**

Retrieval interpretation · Summarization

**Conditional routing**

Continue · Gather evidence · Escalate · Stop

**Checkpoint and human interrupt**

Persist · Wait · Authenticate decision · Resume

**Trusted execution**

Idempotent side effects and durable business records

**Validated outcome**

Grounded response, approved workflow action or controlled failure

**Across all stages: MLflow tracing · Evaluation · Access governance**

## **52. Official documentation**

[LangGraph — Graph API Overview](https://docs.langchain.com/oss/python/langgraph/graph-api?utm_source=chatgpt.com)StateGraph, nodes, edges, reducers, `Command`, graph execution and control flow

[LangGraph — Persistence](https://docs.langchain.com/oss/python/langgraph/persistence?utm_source=chatgpt.com)Checkpointers, stores, thread IDs, state retention and recovery

[LangGraph — Interrupts](https://docs.langchain.com/oss/python/langgraph/interrupts?utm_source=chatgpt.com)Human-in-the-loop pause, resume, node restarts and idempotency

[Databricks — Build AI Agents](https://docs.databricks.com/aws/en/getting-started/starter-journey/agents?utm_source=chatgpt.com)Current agent development approach, deployment and governed tool access

[Databricks — MCPs and Agent Tools](https://docs.databricks.com/aws/en/agents/agent-framework/agent-tool?utm_source=chatgpt.com)Governed tool integrations through AI Gateway and Unity Catalog

[Databricks — Tracing LangGraph](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/integrations/langgraph?utm_source=chatgpt.com)MLflow graph autologging, nested spans and production observability

[Databricks — Deploy Agents](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)Agent Runtime, AgentKit and durable deployment considerations

## **53. Lesson 3.5 — Key takeaways**

1. **A deterministic chain has a predefined execution flow; an agent loop makes controlled dynamic decisions.**
2. **LangGraph models workflows using state, nodes and edges.**
3. Nodes return partial state updates; reducers determine how shared fields are merged.
4. Conditional edges select the next step from explicit state.
5. Stateful orchestration does not require an LLM in every node.
6. Checkpointers preserve thread execution state for supported pause/resume and recovery behavior.
7. A `thread_id` locates state but does not authorize access to it.
8. `interrupt()` enables human-in-the-loop execution, and the interrupted node restarts when resumed.
9. External side effects require idempotency and reconciliation beyond graph checkpointing.
10. Unity Catalog functions, AI Search, SQL and model endpoints can serve different graph-node responsibilities.
11. MLflow tracing helps diagnose execution, while evaluation verifies quality, routing and control enforcement.
12. **The safest architecture gives models flexibility where reasoning is valuable and uses deterministic controls wherever authority and correctness are mandatory.**
