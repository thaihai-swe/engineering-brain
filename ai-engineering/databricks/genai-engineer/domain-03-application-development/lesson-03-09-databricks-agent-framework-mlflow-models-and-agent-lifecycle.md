---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 3 — Lesson 3.9: Databricks Agent Framework, MLflow Models, and Agent Lifecycle**

Deep Dive · Supplemental Lesson · 2026

**Certification:** Databricks Certified Generative AI Engineer Associate\
**Domain:** 3 — Application Development (30% exam weighting in our curriculum)\
**Learning mode:** Deep Dive — first principles, practical engineering, architecture, implementation, trade-offs, and exam reasoning. No knowledge checks.

## **1. Learning objectives**

This lesson closes the Agent Framework and MLflow lifecycle gaps identified in our curriculum review.

We will integrate these topics into the same fictional **Enterprise Banking Knowledge Assistant** used throughout our earlier lessons.

By the end of this lesson, you should understand:

1. What Databricks Agent Framework is and how it fits into the broader Databricks agent platform.
2. How an AI agent differs from an LLM, a chain, and a conventional MLflow model.
3. How MLflow 3 supports agent interfaces, tracing, packaging, evaluation, and lifecycle management.
4. How to design an agent using the `ResponsesAgent` interface.
5. How MLflow PyFunc and models-from-code packaging work.
6. How agents declare and securely access external resources.
7. How to register, deploy, update, monitor, and roll back agents.
8. How the 2026 Agent Bricks runtime and AgentKit architecture relates to the earlier Model Serving approach.
9. How to diagnose agent failures and select appropriate solutions in certification scenarios.

## **2. The most important 2026 platform distinction**

The terminology around Databricks agents has evolved.

Historically, many Databricks tutorials taught the following deployment sequence:

```text
Build agent
  ↓
Test agent locally
  ↓
Trace execution with MLflow
  ↓
Log as an MLflow model
  ↓
Register in Unity Catalog
  ↓
Deploy to Model Serving
  ↓
Monitor in production
```

That workflow remains relevant for understanding existing systems and MLflow's model-serving capabilities.

However, Databricks' current November 2026 documentation also describes a newer agent development and deployment architecture:

```text
Build agent using a framework or harness
  ↓
Wrap within an MLflow model interface
  ↓
Package with MLflow pyfunc or Databricks Agent Framework
  ↓
Deploy through Databricks Model Serving
  ↓
Trace through MLflow Tracing
```

Databricks now recommends `DurableAgentServer` and Agent Runtime for new Agent Bricks CLI deployments, while describing earlier Model Serving-based agent deployments as legacy. The `ResponsesAgent` interface remains important for MLflow compatibility and supported integrations. 

**The key lesson is that an agent interface, an MLflow model, an agent server, and an agent runtime are different architectural concepts.**

We will study both lifecycle patterns, focusing on how to reason about their responsibilities rather than memorizing only one deployment command.

## **3. Case study: Enterprise Banking Knowledge Assistant**

Our fictional bank operates a secure AI assistant for employees.

The assistant supports:

- Searching internal banking policies.
- Answering questions with source citations.
- Retrieving authorized operational information.
- Checking case status using approved read-only tools.
- Escalating sensitive or ambiguous decisions to human specialists.
- Rejecting unauthorized requests.

Consider three employee questions.

**Question A**

> "What documents must be collected for corporate account onboarding?"

The assistant should retrieve current, authorized policy documents and generate a grounded answer.

**Question B**

> "What is the current status of dispute case CASE-4821?"

The assistant should call a read-only operational tool, subject to authorization, rather than fabricate a case status.

**Question C**

> "Approve a SGD 75,000 exception for this customer."

The assistant must not infer that it has approval authority. It should follow the bank's authorization and escalation requirements.

These requests demonstrate why a production agent needs more than a model endpoint.

The application needs routing, tools, state, security policies, error handling, traces, and deployment configuration.

### **3.1 High-level architecture**

Banking agent — logical system architecture

The orchestration logic can be implemented in Python or an agent framework; the server and runtime are separate layers.

### **3.2 Why these components are separate**

| Component            | Responsibility                                                     |
| -------------------- | ------------------------------------------------------------------ |
| LLM                  | Generates text, structured responses, or tool-call proposals       |
| Agent orchestrator   | Decides which workflow or tool to invoke                           |
| Retrieval layer      | Finds relevant authorized banking evidence                         |
| Tool execution layer | Performs controlled operations against services                    |
| Agent server         | Exposes APIs for requests, responses, sessions, and streaming      |
| Agent runtime        | Hosts and executes agent-server processes                          |
| MLflow               | Tracks models, experiments, execution traces, and evaluation       |
| Unity Catalog        | Governs supported data, models, functions, and other assets        |
| Security controls    | Enforce authentication, authorization, data boundaries, and policy |

A successful system requires explicit contracts between these components.

## **4. First principles: LLM vs. chain vs. agent vs. MLflow model**

These terms are related but not synonymous.

### **4.1 Large Language Model**

An LLM maps an input context into generated output.

Conceptually:

\\[ y = LLM(x; \theta) \\]

where:

- \\(x\\) is the input context.
- \\(\theta\\) represents model parameters.
- \\(y\\) is generated output.

A model can produce a response without using external tools or documents.

But it does not inherently guarantee access to current policy information, authenticated business data, or permitted operational actions.

### **4.2 LLM chain**

A chain is a defined sequence of operations.

For example:

```text
Question
  ↓
Retrieve approved policy documents
  ↓
Generate draft response
  ↓
Validate response against source citations
  ↓
Return structured answer
```

Each step is predetermined by the application.

Chains work well when the required workflow is predictable.

### **4.3 Agent**

An agent can choose among available operations based on the request, intermediate results, and defined constraints.

For example:

```text
Employee question
  ↓
Authentication & entitlement verification
  ↓
Retrieve customer profile & context
  ↓
Retrieve applicable policy passages
  ↓
Generate preliminary response
  ↓
Inspect output for policy compliance
  ↓
Determine whether human approval is required
  ↓
Return structured outcome
```

Some agent decisions can be made by deterministic code; others may involve model-selected actions.

**An agent does not have to be fully autonomous.** In banking, restricting actions through a deterministic workflow can be safer than allowing unconstrained model-driven planning.

### **4.4 MLflow model**

An MLflow model is a packaged, versionable computational artifact with metadata and a defined inference interface.

It may represent:

- A classical machine learning model.
- A predictive Python function.
- An LLM wrapper.
- A retrieval-augmented chain.
- A complete agent application.

MLflow's PyFunc abstraction enables heterogeneous Python models to expose a common prediction interface.

For generative AI applications, MLflow provides specialized model interfaces, including `ResponsesAgent`, for structured conversational interaction. 

### **4.5 The key relationship**

\\[ \text{Agent behavior} \neq \text{MLflow packaging} \neq \text{Serving infrastructure} \\]

For example, a LangGraph banking agent might:

1. Use LangGraph to implement orchestration.
2. Use MLflow to log and evaluate the implementation.
3. Expose a `ResponsesAgent`-compatible interface.
4. Run through an agent server.
5. Be deployed on an approved Databricks runtime.

Each component solves a different problem.

## **5. Agent lifecycle: From design to retirement**

Traditional ML systems often emphasize training, registration, and serving.

Agent applications require a broader lifecycle because their behavior depends on external documents, prompts, tools, permissions, and evolving state.

Production agent lifecycle

01

Specify

Business objectives, risk rules and interfaces

02

Author

Agent logic, prompts, tools and retrieval

03

Instrument

MLflow traces and execution metadata

04

Evaluate

Quality, safety, tools, latency and cost

05

Package

Code, dependencies, interface and configuration

06

Deploy

Runtime, identity, permissions and resources

07

Operate

Serving, monitoring, incidents and feedback

08

Revise or retire

New versions, rollback, migration and cleanup

New evidence can restart development and evaluation

### **5.1 What makes agent lifecycle management harder?**

Consider two releases.

**Release A**

- Prompt version 3
- Hybrid retrieval
- Banking policy index version 12
- Model endpoint A
- Case lookup tool version 1

**Release B**

- Prompt version 4
- Hybrid retrieval with reranking
- Banking policy index version 13
- Model endpoint B
- Case lookup tool version 2

Even if the source code change is small, the effective behavior may change significantly.

Therefore, a reliable agent release should record its effective dependencies.

An example release manifest:

```text
release_id: banking-agent-2.1.0
git_commit: 9f8e7d6c5b4a3a2
agent_class: BankingKnowledgeAgent
framework: Databricks Agent Framework
python_version: 3.11
mlflow_version: 3.1.0
```

This is an illustrative project manifest, not a Databricks-native deployment schema.

The purpose is **reproducibility**.

An important distinction: recording a model endpoint name is not always enough to pin the exact underlying model revision. Reproducibility requires documenting the provider's available version controls and recognizing where model revisions may be externally managed.

## **6. MLflow **`ResponsesAgent`**: The standardized agent interface**

MLflow supports a specialized interface called `ResponsesAgent`.

Its purpose is to make agent applications compatible with standardized request and response handling, tracing, model packaging, and supported serving systems.

### **6.1 Why a standardized interface matters**

Suppose three engineering teams build different applications:

| Team              | Implementation         |
| ----------------- | ---------------------- |
| Retail banking    | LangChain RAG          |
| Fraud operations  | LangGraph agent        |
| Credit operations | Custom Python workflow |

Without a common interface, each application may expose different input and output structures.

One might expect:

```json
{"question": "What is the fraud policy?"}
```

Another:

```json
{"query": "What is the fraud policy?"}
```

A third:

```json
{
  "messages": [
    {
      "role": "user",
      "content": "What is the fraud escalation procedure?"
    }
  ]
}
```

This complicates serving, testing, client integration, and observability.

A standardized interface separates the external contract from the internal implementation.

In MLflow, `ResponsesAgent` provides a structured agent model interface aligned with OpenAI Responses API conventions. It extends the MLflow PyFunc interface and supports tool-calling and conversational output structures. 

### **6.2 Request and response structure**

A `ResponsesAgent` request can contain conversational inputs and optional execution context.

For example:

```json
{
  "messages": [
    {
      "role": "assistant",
      "content": "Fraud escalations must be reported to the fraud operations queue within one business hour."
    }
  ]
}
```

A simple text response could resemble:

```json
{
  "answer": "Fraud escalations must be reported within one business hour.",
  "citations": ["POL-SEC-091"],
  "requires_supervisor": false
}
```

These are simplified examples of the supported message structure.

The full response protocol can also represent tool-call items and other supported outputs.

### **6.3 The **`predict()`** contract**

Conceptually:

\\[ predict: ResponsesAgentRequest \rightarrow ResponsesAgentResponse \\]

The implementation can perform any amount of internal work, but its input and output must satisfy the interface contract.

For instance:

```python
# Conceptual contract
class BankingAgent:
    def predict(self, request: dict) -> dict:
        """Executes agent reasoning over the verified request contract."""
        user_message = request["messages"][-1]["content"]
        return {
            "messages": [
                {
                    "role": "assistant",
                    "content": f"Verified response to: {user_message}"
                }
            ]
        }
```

The `predict()` method is the boundary between the packaged agent and the caller.

### **6.4 Streaming**

Agents may take several seconds to retrieve evidence, call tools, and generate a final response.

Streaming allows the client to receive output events incrementally instead of waiting for the entire operation.

MLflow's agent interface supports `predict_stream()` with `ResponsesAgentStreamEvent` structures. 

However, streaming introduces operational considerations:

- Output chunks may arrive before the final response has been validated.
- Clients must handle partial or interrupted streams.
- Tool calls and intermediate steps may not be appropriate for user display.
- Cancellation does not necessarily roll back actions already performed.
- Sensitive internal reasoning and tool results should not be exposed merely because streaming is enabled.

In banking, the application may choose to stream only validated user-visible text rather than every internal execution event.

## **7. Building a basic banking **`ResponsesAgent`

We will begin with a simple, executable demonstration.

The first version deliberately avoids real Databricks services. This lets us isolate the interface before adding search, models, and authorized tools.

### **7.1 Minimal agent implementation**

```python
# banking_agent.py
import mlflow
from mlflow.models import set_model


class BankingKnowledgeAgent:
    def predict(self, model_input: dict) -> dict:
        query = model_input.get("messages", [{}])[-1].get("content", "")
        return {
            "messages": [
                {
                    "role": "assistant",
                    "content": f"Echo: {query}"
                }
            ]
        }


set_model(BankingKnowledgeAgent())
```

This is a minimal interface example, not yet a functional RAG system.

The significant parts are:

`ResponsesAgent`

Provides the specialized MLflow agent contract.

`predict()`

Receives a typed request and produces a typed response.

`ResponsesAgentResponse`

Structures the output rather than returning an arbitrary string.

`create_text_output_item()`

Creates a response item in the supported format.

`mlflow.trace()`

Instruments the execution so MLflow can record it when tracing is configured.

`set_model()`

Identifies the model instance used by MLflow's models-from-code packaging mechanism.

### **7.2 Why this design is useful**

The application's implementation can change without necessarily changing the external request/response contract.

For example, we could replace the fixed response with:

- An LLM call
- A retrieval pipeline
- A LangGraph workflow
- A supervisor agent
- Multiple controlled business tools

The external serving integration can continue interacting with a `ResponsesAgent`-compatible contract.

This is a form of **interface-based architectural decoupling**.

## **8. Evolving the agent into a RAG and tool-using application**

Now we introduce the banking functionality.

### **8.1 Logical internal components**

We separate the agent into four services.

```text
BankingKnowledgeAgent
├── config.py
├── retrieval_adapter.py
├── tool_definitions.py
├── policy_validator.py
└── core_agent.py
```

This structure is intentionally modular.

If retrieval quality deteriorates, engineers can evaluate the retriever independently.

If tool-call failures increase, engineers can inspect the tool adapter rather than assuming the model is at fault.

### **8.2 An illustrative agent workflow**

```python
# Framework-neutral banking agent logic.
class BankingPolicyService:
    def __init__(self, search_client, llm_client):
        self.search_client = search_client
        self.llm_client = llm_client

    def answer_query(self, question: str) -> dict:
        docs = self.search_client.search(question)
        answer = self.llm_client.generate(question, docs)
        return {"answer": answer, "docs": docs}
```

This is framework-neutral application code. The injected service interfaces and `classify_intent()` would need implementations.

Its purpose is to illustrate the boundary between agent orchestration and specialized services.

### **8.3 Why **`principal`** matters**

The execution identity must be derived from a trusted authentication system.

It must not be accepted solely because the LLM or user message claims:

> "I am a bank administrator."

A safe sequence is:

\\[ \text{Authenticated identity} \rightarrow \text{Authorization decision} \rightarrow \text{Permitted resource call} \\]

Not:

\\[ \text{User-written role claim} \rightarrow \text{Permission granted} \\]

For our banking assistant, authorization should be enforced both in the application policy layer and by the data or tool service where appropriate.

### **8.4 Why the agent should not have unrestricted tools**

Consider an agent exposing these tools:

```text
read_customer_account()
update_contact_details()
create_dispute_case()
retrieve_approved_policy()
```

Even if the prompt says "do not approve payments without permission," the available tool surface is unnecessarily dangerous.

A safer design is to expose only the capabilities appropriate to the use case:

```text
search_approved_policy()
calculate_loan_to_value()
check_branch_hours()
```

A model can propose an action, but the tool execution boundary must enforce whether it is permitted.

**Certification principle:** Prompt-level restrictions are not substitutes for runtime tool authorization.

## **9. MLflow tracing: Observing the complete agent execution**

Tracing is essential because a final answer rarely reveals why the agent behaved incorrectly.

### **9.1 Trace, span, and event**

A **trace** represents an end-to-end execution.

A **span** represents an instrumented operation within that execution.

For example:

```text
Trace: banking_request_1024
├── authenticate_caller (SPAN)
├── retrieve_policy (SPAN [RETRIEVER])
├── call_language_model (SPAN [LLM])
└── validate_output (SPAN)
```

A trace can preserve the execution hierarchy, timing, and selected inputs and outputs, subject to tracing configuration.

### **9.2 Instrumenting components**

```python
import mlflow


@mlflow.trace(span_type="RETRIEVER")
def retrieve_policy(question: str) -> list[dict]:
    return [
        {
            "chunk_id": "chunk-01",
            "text": "Fraud escalations must occur within 1 hour."
        }
    ]
```

This creates the logical relationship:

```text
run_banking_agent
├── retrieve_policy [RETRIEVER]
├── call_model [LLM]
└── validate_citations
```

The trace is much more informative than a single record saying the request completed in 2.4 seconds.

### **9.3 Trace-based root cause analysis**

Suppose the agent answers:

> "A junior analyst can approve the exception."

However, the correct policy requires manager authorization.

We investigate the spans.

| Span                  | Observed result           | Interpretation        |
| --------------------- | ------------------------- | --------------------- |
| Intent classification | Policy question           | Correct               |
| Policy retrieval      | Retrieved approved policy | Correct               |
| Source validation     | Policy current            | Correct               |
| Answer generation     | Omitted manager approval  | Incorrect             |
| Citation validation   | Citation ID valid         | Incomplete validation |

The likely cause is response synthesis, evidence interpretation, or a deficient claim-support check.

It would be inappropriate to immediately re-embed the entire policy corpus.

Now consider a different trace:

| Span              | Observed result               |
| ----------------- | ----------------------------- |
| Retrieval         | Outdated policy returned      |
| Source validation | Missing                       |
| Generation        | Faithful to outdated document |

Here the primary issue is retrieval/source governance.

Different root causes require different remedies.

### **9.4 Trace metadata**

A useful trace should be associated with:

- Release and code revision
- Model and prompt identifiers
- Retrieval strategy and index version
- Tool names and result statuses
- Request category and risk tier
- Latency and usage
- Error classification
- Evaluation feedback

Application traces must also follow privacy and retention rules.

For banking, avoid unnecessarily logging raw account identifiers, customer records, credentials, or confidential tool responses.

MLflow tracing supports debugging and evaluation, but logging should never be treated as an excuse to expose sensitive data to every engineer.

## **10. MLflow packaging: Turning Python code into a reproducible model**

We now move from a Python application to a packageable agent artifact.

### **10.1 What packaging solves**

A notebook can work perfectly in development and still fail after deployment.

Common causes include:

- Missing Python dependencies
- Environment-specific imports
- Hard-coded workspace paths
- Missing configuration
- Unavailable credentials
- Incompatible library versions
- Undeclared retrieval resources
- Different model API permissions

Packaging is the process of specifying what is required to execute the application outside the original development session.

### **10.2 MLflow models-from-code**

For `ResponsesAgent`, MLflow documents a models-from-code approach.

The agent lives in a Python source file, and MLflow logs that source as part of the model artifact. 

Example project structure:

```text
banking-agent/
├── agent.py
├── requirements.txt
└── resources.yaml
```

### **10.3 Model logging example**

```python
# log_agent.py
import mlflow

mlflow.set_experiment("/Shared/banking-agent-experiments")

with mlflow.start_run() as run:
    model_info = mlflow.pyfunc.log_model(
        python_model=BankingKnowledgeAgent(),
        artifact_path="banking_agent",
        input_example={"messages": [{"role": "user", "content": "Hello"}]}
    )
    print("Logged model URI:", model_info.model_uri)
```

The example assumes the agent source file has registered its model object using `mlflow.models.set_model()`.

In production, use tested exact dependency versions or a resolved lockfile rather than leaving dependencies loosely constrained.

### **10.4 What MLflow records**

Depending on the model flavor, logging options, and tracking configuration, the logged artifact can include:

| Artifact element         | Purpose                                       |
| ------------------------ | --------------------------------------------- |
| Python implementation    | Execute agent behavior                        |
| Environment requirements | Reconstruct dependencies                      |
| Input/output signature   | Validate serving contract                     |
| Model metadata           | Identify task and artifact characteristics    |
| Code dependencies        | Resolve project modules                       |
| Additional artifacts     | Load explicitly packaged configuration/assets |
| Model URI                | Locate the logged artifact                    |

`ResponsesAgent` provides standardized request/response signatures and agent-related metadata when logged in the supported manner. 

### **10.5 Common mistake: Packaging a model is not deploying it**

Logging produces an artifact.

It does not inherently:

- Start a production HTTP service.
- Allocate serving compute.
- Grant access to banking documents.
- Create a search index.
- Configure security policies.
- Establish monitoring dashboards.

Those are separate deployment and operational responsibilities.

A useful conceptual distinction:

\\[ \text{Model artifact}+\text{Runtime}+\text{Resources} +\text{Permissions}=\text{Executable deployment} \\]

Even this does not guarantee production readiness without evaluation, monitoring, and recovery procedures.

### **10.6 Loading a logged agent locally**

```python
import mlflow

# Use model_info.model_uri from logging.
loaded_agent = mlflow.pyfunc.load_model(model_info.model_uri)
response = loaded_agent.predict(
    {"messages": [{"role": "user", "content": "What is the fraud escalation procedure?"}]}
)
print(response)
```

For the simple agent in Section 7, this verifies that the logged implementation can be loaded and invoked using the standardized contract.

It does not yet prove that an agent with real external tools will function under a deployed service identity.

## **11. Resource dependencies and agent authentication**

This section is particularly important for certification reasoning.

Our banking agent may require access to several Databricks resources:

- A Databricks AI Search index containing policy documents
- A model serving endpoint
- Unity Catalog functions
- Databricks SQL
- A Genie Agent
- An external MCP service
- An agent memory store

The main challenge is not merely calling these APIs.

It is ensuring the deployed agent can access **only the resources it is authorized to use**.

### **11.1 Authentication versus authorization**

**Authentication** answers:

> Who is making the request?

**Authorization** answers:

> What is that identity allowed to do?

For example, a deployed agent may have a valid Databricks identity but lack permission to query a protected banking table.

Successful authentication does not imply permission to access all workspace resources.

### **11.2 Two common identity patterns**

| Pattern                      | Description                                                                | Typical use                                     |
| ---------------------------- | -------------------------------------------------------------------------- | ----------------------------------------------- |
| Application/service identity | Agent accesses resources using an approved application identity            | Shared resources with fixed service permissions |
| On-behalf-of-user identity   | Agent accesses resources according to the authenticated user's permissions | Personalized or restricted user data            |

Consider a banking policy index accessible to all authorized bank employees.

An application identity might be appropriate when every user should receive the same approved public-internal policy content.

Now consider a case-status lookup containing customer-sensitive information.

On-behalf-of-user authorization may be preferable because employees have different access rights.

Databricks Apps supports user authorization with scoped access, and the platform applies the user's existing Unity Catalog permissions for supported resource access. 

### **11.3 Declaring dependencies when logging an MLflow agent**

In the MLflow model-serving workflow, supported Databricks resources can be declared as model dependencies.

For example:

```python
import mlflow
from mlflow.models.resources import DatabricksServingEndpoint, DatabricksVectorSearchIndex

resources = [
    DatabricksServingEndpoint(endpoint_name="databricks-meta-llama-3-3-70b-instruct"),
    DatabricksVectorSearchIndex(index_name="banking.prepared.policy_index")
]
```

These are illustrative names and assume that the resources already exist.

The purpose of resource declarations is to make supported external dependencies explicit for compatible Databricks serving and authentication workflows. Databricks documentation shows these resource types for agents that access platform services. 

**Important:** A dependency declaration is not a substitute for permission configuration. The agent still requires appropriate identity, endpoint support, access grants, and any applicable data-level policy.

### **11.4 Why embedding credentials is wrong**

Consider:

```python
# Bad Pattern: Hardcoded API tokens
# Never use this in production. Use Databricks Secrets or OBO passthrough.
API_TOKEN = "hard-coded-token-placeholder"
```

This introduces several risks:

- Credential exposure in source code or model artifacts
- Difficult rotation
- Excessive shared privileges
- Poor audit attribution
- Inconsistent behavior across environments

A better pattern uses Databricks-managed authentication or an approved secret-management mechanism, with the minimum required privileges.

### **11.5 Agent Bricks declarative resource management**

In the newer Agent Bricks workflow, the CLI uses an `agent.toml` file to declare Databricks-managed resources, such as tools, memory, sessions, and tracing.

The deployment process can provision and connect declared resources.

However, Databricks notes that automatic grants apply to resources directly declared in `agent.toml`. Access to additional underlying resources may still require explicit grants. 

For example, granting access to a Genie Agent does not automatically mean the underlying data access requirements can be ignored.

This is a common architectural distinction:

\\[ \text{Tool permission} \neq \text{Unlimited underlying data permission} \\]

### **11.6 Banking authorization example**

An employee requests:

> "Show the status of the corporate fraud case assigned to another region."

A secure execution sequence is:

1. Authenticate the employee.
2. Establish a trusted user identity.
3. Determine whether the requested tool is available to that identity.
4. Enforce authorization against the specific case.
5. Execute the lookup only if permitted.
6. Return an appropriately redacted result.
7. Record relevant audit and operational metadata.

The LLM should not decide independently that the employee is authorized merely because the request sounds legitimate.

## **12. Unity Catalog model registration and lifecycle**

MLflow model logging and Unity Catalog model registration are different operations.

### **12.1 Logged model versus registered model**

A logged model is an artifact associated with the MLflow tracking system.

A registered model is a governed, versioned model identity that can be used for model lifecycle management.

Conceptually:

```text
Development run
  ↓
Log agent model artifacts
  ↓
Validate schema & run offline benchmark
  ↓
Register model to Unity Catalog
  ↓
Assign Champion alias
  ↓
Deploy to Model Serving
```

### **12.2 Registering a model**

For the earlier Model Serving workflow, an agent artifact can be registered in Unity Catalog.

```python
import mlflow

mlflow.set_registry_uri("databricks-uc")
registered_model = mlflow.register_model(
    model_uri=model_info.model_uri,
    name="banking.agents.knowledge_assistant"
)
```

This assumes that the catalog and schema exist, the identity has sufficient permissions, and the model artifact is compatible with registration.

### **12.3 Why model versions matter**

Suppose the bank deploys three candidate versions.

| Version | Change                     | Evaluation                           |
| ------- | -------------------------- | ------------------------------------ |
| 1       | Initial RAG implementation | Baseline approved                    |
| 2       | New reranker               | Quality improved, latency regressed  |
| 3       | Optimized reranker         | Quality improved, latency acceptable |

Version 2 should not necessarily be promoted simply because retrieval quality improved.

Version 3 may be the better candidate if it satisfies both quality and operational constraints.

### **12.4 Model aliases**

Unity Catalog model aliases provide references to model versions without requiring every consuming application to hard-code version numbers.

For example, an organization might use aliases such as:

```text
banking.agents.knowledge_assistant@Champion
banking.agents.knowledge_assistant@Challenger
```

Aliases are useful for lifecycle management, but mutable aliases create a reproducibility consideration.

If an application resolves `@Champion` dynamically, the underlying version can change when the alias is updated.

For regulated releases, record the resolved immutable model version and deployment revision in the release manifest.

### **12.5 A critical distinction**

A Unity Catalog model version and an Agent Runtime deployment are not necessarily the same object.

The current Agent Bricks deployment path can deploy agent code through Databricks Apps and Agent Runtime without requiring the earlier "log MLflow model, register it, deploy as Model Serving endpoint" process for every new agent.

Therefore, learn the model registry for compatibility and model governance, but do not assume it is a mandatory step for every 2026 agent deployment architecture.

## **13. Deploying agents: Legacy and current patterns**

The deployment architecture depends on the chosen integration.

Two supported architectural patterns

Model Serving-based agent

Earlier pattern

Agent code

MLflow model

Unity Catalog model

Model Serving endpoint

Client requests

Agent Bricks deployment

Current recommendation

Agent framework / harness

AgentKit server

Agent Runtime

Databricks Apps

Client requests

These diagrams show logical deployment dependencies, not a literal network request order. The Model Serving path remains relevant for existing deployments.

### **13.1 Earlier approach: Deploying an MLflow model**

The historical pattern is:

1. Build a `ResponsesAgent` implementation.
2. Log it as an MLflow model.
3. Declare supported resource dependencies.
4. Register the model in Unity Catalog.
5. Deploy the registered version to a compatible Model Serving endpoint.
6. Test and monitor the deployment.

Advantages include a familiar model lifecycle and standardized model-serving infrastructure.

Limitations include additional considerations for agents that need long-running workflows, durable state, or custom protocols.

### **13.2 Current approach: Agent Runtime and AgentKit**

Databricks' current architecture divides the deployment stack into three layers.

| Layer                | Function                                                      |
| -------------------- | ------------------------------------------------------------- |
| Framework or harness | Implements agent behavior and tools                           |
| Agent server         | Exposes the invocation protocol and manages request execution |
| Agent runtime        | Hosts the agent server on managed infrastructure              |

AgentKit adds supported durable execution capabilities, including recovery across interruptions when appropriately configured. 

This is particularly useful for multi-step agents that may need to:

- Wait for a tool response.
- Perform long-running operations.
- Resume execution after interruption.
- Maintain session or run state.
- Reconnect a streaming client.

### **13.3 Agent Bricks CLI workflow**

The current documented quickstart provides a command sequence like this:

```text
Evaluate Candidate (v8) on Golden Dataset
  ↓
Compare against Champion (v7)
  ↓
If Candidate passes release gate & improves metrics:
  Promote Candidate to @Champion
  Demote previous Champion to @PreviousChampion
```

The commands are based on the Databricks Agent Bricks CLI deployment documentation. They require the appropriate Databricks CLI, Python environment, permissions, and installed Agent Bricks CLI. 

The current quickstart specifies Python 3.11 or later and recommends Python 3.12.

### **13.4 Understanding **`agent.toml`

The Agent Bricks CLI generates an `agent.toml` configuration file.

It represents the agent's declarative deployment configuration and resource dependencies.

Conceptually, the configuration specifies:

```text
Agent identity and project configuration
Environment configuration
Authentication and identity mapping
Secret and credential management
Resource definitions
```

We should not invent an exact production TOML schema; the supported sections and keys should come from the generated template and the installed CLI version.

### **13.5 When to use each architecture**

| Situation                                       | Preferred reasoning                                                |
| ----------------------------------------------- | ------------------------------------------------------------------ |
| New agent using Agent Bricks tooling            | Consider Agent Runtime with recommended AgentKit server            |
| Existing MLflow agent deployed to Model Serving | Maintain or migrate based on business need                         |
| Existing LangGraph agent                        | Integrate through compatible server or MLflow interface            |
| Agent requiring durable long-running execution  | Consider AgentKit durability features                              |
| Model-oriented inference workload               | Evaluate Model Serving directly                                    |
| Agent requiring custom HTTP protocol            | Consider a custom agent server                                     |
| Agent requiring strict enterprise permissions   | Design identity/resource access independently of deployment choice |

A newer architecture is not automatically superior for every existing system.

The decision should account for compatibility, reliability, state management, operations, and migration cost.

## **14. Durable execution and agent recovery**

A traditional stateless inference call typically starts, runs, and returns.

An agent may instead perform a long sequence of operations.

Imagine a banking agent that:

1. Retrieves current policy.
2. Checks the case status.
3. Retrieves related exception rules.
4. Requests human confirmation.
5. Resumes after approval.
6. Produces an auditable explanation.

The workflow may need to survive process restarts.

### **14.1 Stateless versus durable execution**

**Stateless execution**

```text
Request → Execute → Response
```

If the process crashes during execution, the entire attempt may fail.

**Durable execution**

```text
Request
  ↓
Authenticate identity
  ↓
Authorize action
  ↓
Execute deterministically
  ↓
Persist audit record
  ↓
Return confirmation
```

Durability does not mean that every external action is automatically safe to repeat.

### **14.2 The idempotency problem**

Suppose a tool creates a new escalation case.

The agent performs the operation successfully, but crashes before recording the result.

After recovery, it might attempt the operation again.

Without idempotency protection, this can create duplicate cases.

A safer interface accepts an idempotency key:

```python
def create_escalation(
    case_id: str,
    reason: str,
    idempotency_key: str
) -> dict:
    return {
        "status": "ESCALATED",
        "case_id": case_id,
        "reason": reason,
        "idempotency_key": idempotency_key
    }
```

The receiving business system must enforce the deduplication behavior.

AgentKit durability and checkpointing do not eliminate the need to design correct external side-effect semantics.

### **14.3 Failure classification**

| Failure                        | Desired behavior                                     |
| ------------------------------ | ---------------------------------------------------- |
| Temporary model timeout        | Bounded retry if safe                                |
| Search service unavailable     | Graceful fallback or error                           |
| Authorization denied           | Fail closed; do not retry with a privileged identity |
| Tool schema mismatch           | Stop and surface diagnostic error                    |
| Agent process restart          | Recover state where supported                        |
| Human approval pending         | Persist workflow and wait through approved mechanism |
| Duplicate tool invocation risk | Apply idempotency or reconciliation                  |
| Corrupted persisted state      | Stop safely and require remediation                  |

For banking, recovery correctness is more important than merely resuming execution.

## **15. MLflow evaluation across the agent lifecycle**

We have studied MLflow evaluation in Domain 6. Here, we focus on how evaluation fits into application development and release management.

### **15.1 Three levels of agent evaluation**

| Evaluation level | What is tested                                  | Example                                                 |
| ---------------- | ----------------------------------------------- | ------------------------------------------------------- |
| Component        | Individual retriever, tool, or validator        | Does the retriever find the current policy?             |
| Agent behavior   | Routing, tool selection, intermediate decisions | Does the agent call the case tool only when authorized? |
| End-to-end       | Final answer and business outcome               | Is the answer correct, grounded, cited, and safe?       |

An agent can pass component tests while failing end-to-end evaluation because components interact incorrectly.

For example:

- The retriever selects the correct policy.
- The case-status tool returns the correct status.
- The generator combines both incorrectly.

Each component worked in isolation, but the overall agent failed.

### **15.2 Example evaluation workflow**

The following uses an in-memory, deterministic demonstration agent.

```python
import mlflow
from mlflow.genai.scorers import Correctness, Safety

evaluation_cases = [
    {
        "inputs": {"messages": [{"role": "user", "content": "What is the policy?"}]},
        "expectations": {"expected_response": "The policy requires senior review."}
    }
]

results = mlflow.genai.evaluate(
    data=evaluation_cases,
    predict_fn=loaded_agent.predict,
    scorers=[Correctness(), Safety()]
)
```

The evaluation executes the candidate function on the provided input and scores the returned response.

In a real agent evaluation, the `predict_fn` could call the local agent, a served endpoint, or a supported orchestration interface.

### **15.3 Trace-based agent evaluation**

Some questions cannot be answered by inspecting only the final response.

Suppose the correct answer is:

> "Your access does not permit viewing this case."

Two execution paths could produce that result.

**Path A:**

The agent checks authorization first, receives a denial, and refuses without querying case data.

**Path B:**

The agent retrieves the sensitive case, realizes access should be denied, and then refuses.

Both produce the same user-visible answer.

But Path B violates the intended security boundary.

Therefore, agent evaluation should also inspect:

- Tool selection
- Tool-call order
- Permission checks
- Tool inputs and results
- Intermediate failures
- Escalation decisions

MLflow supports agent evaluation based on recorded execution traces as well as inputs and outputs. 

### **15.4 A release evaluation hierarchy**

Meridian can establish the following order:

```text
1. Interface and contract tests
2. Tool execution and boundary tests
3. Groundedness and citation tests
4. Security and authorization tests
5. Performance and latency tests
```

Safety failures should generally block release before engineers optimize less critical average quality metrics.

## **16. Production release management**

A model or agent should not move into production merely because it works in a notebook.

### **16.1 Development, staging, production**

| Environment | Purpose                                       |
| ----------- | --------------------------------------------- |
| Development | Rapid experimentation                         |
| Staging     | Reproducible integration and security testing |
| Production  | Controlled operation with approved monitoring |

Each environment may use different data and identities.

For instance:

- Development uses synthetic banking cases.
- Staging uses approved test resources and representative data.
- Production uses governed operational systems.

Configuration should be externalized rather than embedded throughout the application code.

### **16.2 What should be versioned?**

For Meridian, the effective release should identify:

| Element    | Versioned information                               |
| ---------- | --------------------------------------------------- |
| Agent code | Git commit or artifact digest                       |
| Framework  | Compatible package versions                         |
| Prompt     | Version and resolved content                        |
| Model      | Serving endpoint and available revision identity    |
| Retrieval  | Search configuration and index revision             |
| Tools      | Interface contracts and authorization configuration |
| Evaluation | Dataset and scorer versions                         |
| Deployment | Runtime and server configuration                    |

This is broader than registering a single Python model.

### **16.3 CI/CD release architecture**

Agent promotion pipeline

**Source change**

Review code, configuration and dependencies

**Build and package**

Validate imports, interfaces and reproducibility

**Test and evaluate**

Contracts, retrieval, tool safety and correctness

**Stage deployment**

Verify identity, resources, tracing and integration

**Production canary**

Observe quality, errors, latency and cost

**Promote**

All required gates pass

**Roll back**

Critical regression detected

### **16.4 Rollback requires dependency compatibility**

Suppose Release B introduced a new tool schema and retrieval index version.

Rolling back only the agent code to Release A may fail if the old code no longer understands the deployed tool or index.

A complete rollback plan must consider:

- Compatible model and prompt versions
- Retrieval configuration
- Tool APIs
- Persistent state format
- Access policies
- Deployment environment

State migration can be particularly important for durable agents.

**Rollback is an application-level capability, not merely selecting a previous model version.**

## **17. Architecture trade-offs**

### **17.1 Custom Python versus LangGraph versus managed Agent Bricks**

| Approach                       | Strength                                           | Consideration                             |
| ------------------------------ | -------------------------------------------------- | ----------------------------------------- |
| Custom Python                  | Simple, explicit, minimal dependencies             | More infrastructure responsibility        |
| LangChain                      | Reusable components and integrations               | Abstraction complexity                    |
| LangGraph                      | Stateful workflows, branching, agent orchestration | More concepts to manage                   |
| Managed Agent Bricks solutions | Faster setup for supported use cases               | Less control over some internals          |
| AgentKit + Agent Runtime       | Managed agent hosting and supported durability     | Platform-specific deployment architecture |

For our banking assistant:

- A simple policy RAG system may not need LangGraph.
- A multi-step agent with controlled retries and human escalation may benefit from workflow orchestration.
- A managed solution is attractive when its supported behavior matches the business requirements.
- A custom solution is justified when the application needs specialized tools, routing, or controls.

### **17.2 One agent versus multiple specialized agents**

Consider two designs.

**Architecture A — Single agent**

One agent handles policy search, case-status lookup, and escalation routing.

Advantages: simpler architecture and fewer orchestration boundaries.

Limitations: large tool surface, potentially more complicated routing instructions.

**Architecture B — Supervisor with specialized agents**

A supervisor routes to policy, operations, or compliance specialists.

Advantages: clearer specialization, independent capabilities, and potentially better modularity.

Limitations: additional latency, routing error modes, more complex traces, and potentially higher cost.

For Meridian, a single controlled workflow is a sensible starting point.

A supervisor architecture becomes more attractive when independent domains, distinct tool permissions, or substantial workflow complexity justify it.

### **17.3 **`ResponsesAgent`** versus conventional PyFunc**

| Dimension                     | Conventional PyFunc   | ResponsesAgent                       |
| ----------------------------- | --------------------- | ------------------------------------ |
| General Python inference      | Yes                   | Specialized for agent applications   |
| Arbitrary custom input schema | Flexible              | Structured agent request schema      |
| Conversational messages       | Custom implementation | Built-in agent-oriented interface    |
| Tool-call output structures   | Custom                | Supported response items             |
| Agent-compatible streaming    | Custom integration    | Supported specialized contract       |
| MLflow model tracking         | Yes                   | Yes                                  |
| Primary use                   | General Python models | Conversational and tool-using agents |

When the task is to serve a conversational agent using supported MLflow integrations, `ResponsesAgent` is often preferable to inventing a custom JSON contract inside generic PyFunc.

But the newer Agent Bricks deployment approach does not require treating `ResponsesAgent` as the only possible internal agent abstraction.

## **18. Failure analysis and troubleshooting**

### **Scenario A — The agent works locally but fails in production**

Possible causes:

- Missing packaged dependencies
- Invalid runtime configuration
- Resource permission failures
- Unavailable environment variables
- Unsupported model interfaces

**Correct investigation:** Compare packaged dependencies, deployment configuration, resource bindings, identity, and production traces.

Changing the prompt is unlikely to resolve a missing Python dependency.

### **Scenario B — The agent can query the LLM but not AI Search**

Possible causes:

- Missing search-index access
- Incorrect resource declaration
- Incorrect index identifier
- Application identity lacks required grants
- Network or endpoint configuration errors

**Correct investigation:** Check resource configuration and effective permissions independently from model endpoint availability.

### **Scenario C — The agent returns correct text but no trace**

Possible causes:

- Tracing not enabled
- Missing instrumentation
- Incorrect experiment configuration
- Trace export or context propagation issues

**Correct investigation:** Verify MLflow tracking configuration, autologging/manual span setup, trace propagation, and destination permissions.

### **Scenario D — The agent repeats an escalation after recovering**

Likely cause:

The external operation succeeded, but execution state did not reliably record the completion before interruption.

**Correct solution:** Add idempotency or business-side reconciliation, rather than assuming the runtime's durability mechanism provides exactly-once external effects.

### **Scenario E — Agent behavior changes without code changes**

Possible causes:

- Updated source documents
- Model endpoint revision
- Prompt alias changes
- Changed tool behavior
- Permission modifications
- Session state differences

**Correct investigation:** Compare effective execution configurations and relevant trace evidence rather than only comparing source-control commits.

### **Scenario F — A registered model version is correct, but users receive the old response**

Possible causes:

- The serving deployment still references an earlier version.
- A mutable alias resolves differently than expected.
- The app is connected to another endpoint.
- Cached state or responses persist.
- The running process has not been updated.

**Correct investigation:** Verify the actual deployed artifact and endpoint configuration, not only the contents of the model registry.

## **19. Certification exam reasoning**

The certification-oriented objective is to recognize the most appropriate technical mechanism for a given requirement.

The following decision patterns integrate what we learned.

### **19.1 Agent authentication**

**Scenario:** A deployed banking agent needs to query AI Search, SQL, and approved functions.

The strongest reasoning is to select supported managed authentication and explicit resource/permission configuration.

Embedding a personal token inside agent code is not a good production solution.

For earlier MLflow Model Serving workflows, declaring supported resources when logging the agent is an important concept.

For current Agent Bricks deployments, declarative resources and identity configuration are central to the deployment workflow.

### **19.2 Agent packaging**

**Scenario:** An engineer wants a portable, versioned agent model with reproducible dependencies.

The appropriate mechanism is MLflow model logging and packaging, using a compatible model interface and explicit dependencies.

A notebook by itself is not a reproducible production model artifact.

### **19.3 Multi-step execution**

**Scenario:** An agent must execute several tools and recover from process restarts.

The solution requires durable workflow state and appropriate recovery semantics.

Adding more model context does not solve process durability.

### **19.4 Model registration**

**Scenario:** Several versions of a packaged agent must be tracked and governed.

Unity Catalog model registration supports governed model versions and aliases for compatible MLflow model lifecycle workflows.

Do not confuse a registered model with a running deployment.

### **19.5 Tool authorization**

**Scenario:** The agent needs to read a customer's case status.

The correct approach requires authorization using a trusted identity and the requested resource.

A system prompt saying "only read authorized cases" is not sufficient.

### **19.6 Agent evaluation**

**Scenario:** An agent produces the correct final answer but calls a forbidden tool during execution.

Final-answer correctness alone cannot detect the failure.

Trace-based evaluation and deterministic runtime authorization are necessary.

### **19.7 Deployment choice**

**Scenario:** A team is developing a new multi-step agent with long-running execution.

Consider the current AgentKit/Agent Runtime architecture and its durable execution capabilities, rather than assuming an older Model Serving workflow is the only available option.

### **19.8 Performance and debugging**

**Scenario:** Users report slow agent responses.

MLflow traces can reveal whether latency originates from:

- Retrieval
- LLM inference
- Tool execution
- Orchestration
- External dependencies

Optimizing the model does not help if a slow external tool dominates the request.

### **19.9 MLflow tracing versus registry**

**Scenario:** The team needs to diagnose why an agent selected a certain tool.

Use tracing, not the model registry.

The registry provides artifact lifecycle metadata; tracing provides execution evidence.

### **19.10 Rollback**

**Scenario:** A new release produces incorrect banking answers.

The rollback decision must account for code, model, prompt, index, tool interfaces, and state compatibility.

Switching a model alias alone may not restore the complete previous application behavior.

## **20. Complete banking architecture review**

Our fictional Enterprise Banking Knowledge Assistant can now be described at four architectural levels.

### **Level 1 — Application behavior**

```text
Employee Request
  ↓
Model Serving Endpoint (Scale-to-Zero Enabled)
  ↓
Agent Container (Databricks Serverless Compute)
  ↓
Tool Execution & AI Search Queries
  ↓
Return Verified Response
```

### **Level 2 — Agent implementation**

```text
Python / LangGraph / supported framework
  ↓
Databricks Agent Framework
  ↓
Unity Catalog Model
  ↓
Model Serving Endpoint
```

### **Level 3 — Packaging and deployment**

For an MLflow model-serving approach:

```text
Agent source
Configuration
Resource dependencies
Evaluation dataset
Release metadata
```

For a newer Agent Bricks deployment:

```text
Agent project
Evaluation benchmark
Release candidate
Deployment verification
Monitoring activation
```

### **Level 4 — Governance and operations**

```text
Unity Catalog
Delta Lake
Databricks Model Serving
MLflow 3 Tracing
Lakehouse Monitoring
```

This separation is valuable because it lets engineers reason about failures at the correct layer.

## **21. Final architectural principles**

| Principle                                | Meaning                                              |
| ---------------------------------------- | ---------------------------------------------------- |
| Agent ≠ LLM                              | The agent includes orchestration and tool behavior   |
| Agent ≠ model artifact                   | Packaging is different from execution                |
| Model registry ≠ deployment              | A registered version is not automatically running    |
| Agent server ≠ runtime                   | One exposes the interface; the other hosts it        |
| Authentication ≠ authorization           | A valid identity still needs appropriate permissions |
| Tool proposal ≠ tool permission          | Runtime controls must enforce allowed actions        |
| Tracing ≠ evaluation                     | Traces provide evidence; scorers evaluate it         |
| Successful output ≠ safe workflow        | Intermediate actions may violate requirements        |
| Durable execution ≠ exactly-once effects | External operations still need idempotency           |
| Rollback ≠ model version switch          | Dependencies and state also matter                   |

## **22. Lesson completion and roadmap alignment**

**Lesson 3.9 — Completed**

Deep Dive curriculum coverage

Topics completed in this lesson

- Agent lifecycle and architecture
- MLflow ResponsesAgent interface
- MLflow tracing and models-from-code packaging
- Model logging, registration, versions, and aliases
- Agent resource dependencies and authentication
- Agent server, AgentKit, and Agent Runtime
- Durable execution and recovery considerations
- Evaluation, deployment, rollback, and troubleshooting
- Banking use cases and certification exam reasoning

This lesson completes the planned **Domain 3.9 conceptual and implementation-pattern coverage**. It does not imply that a live Databricks deployment was performed.

### **Official documentation**

- [Databricks — Develop Agents](https://docs.databricks.com/aws/en/agents/?utm_source=chatgpt.com)
- [Databricks — Deploy Agents](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)
- [Databricks — Agent Bricks Quickstart](https://docs.databricks.com/aws/en/agents/quickstart?utm_source=chatgpt.com)
- [MLflow — ResponsesAgent for Model Serving](https://mlflow.org/docs/latest/genai/serving/responses-agent?utm_source=chatgpt.com)
- [MLflow — Evaluating Agents](https://mlflow.org/docs/latest/genai/eval-monitor/running-evaluation/agents/?utm_source=chatgpt.com)
- [Databricks — Apps Authentication and Authorization](https://docs.databricks.com/aws/en/dev-tools/databricks-apps/auth?utm_source=chatgpt.com)
