---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 4 — Lesson 4.11: Production Serving, Databricks Apps, and Enterprise Integrations**

Deep Dive · Supplemental Lesson · 2026

**Certification:** Databricks Certified Generative AI Engineer Associate\
**Domain:** 4 — Assembling and Deploying Applications (22% of the exam weighting in our curriculum)\
**Prerequisite:** Lesson 4.10 — Persistent Agent Memory, State, and Production Recovery\
**Learning mode:** Deep Dive — first principles, architecture, Databricks implementation, fictional banking examples, security, performance, operational trade-offs, and exam reasoning. No knowledge checks.

## **1. Learning objectives**

Our previous lessons established the building blocks of the Enterprise Banking Knowledge Assistant:

- An agent with MLflow tracing and lifecycle management.
- AI Search for retrieving approved banking policies.
- Genie for governed analytical queries.
- MCP for accessing tools and operational systems.
- Sessions, memory, and durable workflow recovery.
- Prompt and model registries with controlled releases.

Now we will integrate everything into a production application.

The central engineering question is:

**How do we securely deploy, expose, scale, monitor, and operate the Enterprise Banking Knowledge Assistant for real employees?**

This lesson covers serving architecture, Foundation Model APIs, Databricks Apps, Agent Runtime, OAuth identity, batch inference through SQL, enterprise messaging integration, capacity planning, deployment pipelines, incident response, and certification decisions.

# **Part I — First principles of production serving**

## **2. What does it mean to serve an AI application?**

During development, an engineer might invoke an agent from a notebook:

```python
result = banking_agent.invoke("What is the current fraud escalation policy?")
```

This proves that the code can execute under the notebook's environment and identity.

It does not prove that the application is ready for other employees.

A production system additionally needs:

- A stable network endpoint.
- Authentication and authorization.
- Scalable compute resources.
- Reliable access to models, data, and tools.
- Request isolation and session management.
- Timeouts, retries, and recovery.
- Logging and operational monitoring.
- Controlled deployment and rollback.

The distinction is:

\\[ \text{Working agent}\neq\text{Production service} \\]

A production service must remain reliable across different users, concurrent requests, deployment events, and dependency failures.

## **3. Model serving versus agent serving versus application hosting**

These are three separate architectural responsibilities.

| Layer               | Primary purpose                                    | Databricks capability                 |
| ------------------- | -------------------------------------------------- | ------------------------------------- |
| Model serving       | Execute ML or foundation-model inference           | Model Serving / Foundation Model APIs |
| Agent serving       | Execute orchestration, tools, state, and workflows | AgentKit agent server                 |
| Application hosting | Host an API or user-facing application             | Databricks Apps / Agent Runtime       |

A banking agent can invoke several model endpoints during one request.

For example, the agent may use one model for intent classification, an embedding model for search, and another model for final answer generation.

The agent itself is therefore not synonymous with any one model endpoint.

### **3.1 The current Databricks deployment direction**

Databricks' current documentation recommends the **Agent Bricks CLI, **`DurableAgentServer`**, and Agent Runtime on Databricks Apps** for new custom agents.

Earlier architectures based on MLflow agent deployment to Model Serving remain relevant to existing systems, but are designated legacy paths for agent hosting.

The current AgentKit invocation API uses `/api/invocations`; older agent servers may expose `/responses`. These protocols should not be confused. 

## **4. Complete Enterprise Banking Knowledge Assistant architecture**

Meridian Bank — production reference architecture

Logical architecture. Data paths and identities may vary by request; agent state, model inference, and authorized tools remain separate managed responsibilities.

### **4.1 Request walkthrough**

An employee asks:

> "Under the current dispute policy, what approval threshold applies, and how many October cases exceeded it?"

The request passes through several services.

1. The employee authenticates.
2. The agent receives the request and establishes the trusted identity.
3. AI Search retrieves the applicable policy.
4. The policy threshold is validated.
5. Genie queries the authorized analytical data.
6. A foundation model synthesizes the evidence.
7. The agent validates citations and numerical provenance.
8. The response is returned, with operational trace metadata.

This is an application transaction involving several services, not simply one model-inference call.

# **Part II — Foundation Model APIs**

## **5. What are Foundation Model APIs?**

Databricks Foundation Model APIs provide hosted access to supported foundation models through model-serving interfaces.

Applications can use these models for text generation, reasoning, embeddings, and other supported inference tasks.

Databricks currently distinguishes several capacity and service options:

- Standard pay-per-token
- Priority pay-per-token
- On-demand provisioned throughput
- Reserved provisioned throughput

The appropriate option depends on workload, latency requirements, throughput consistency, and cost. 

## **6. Pay-per-token versus provisioned throughput**

| Dimension               | Pay-per-token                          | Provisioned throughput                        |
| ----------------------- | -------------------------------------- | --------------------------------------------- |
| Capacity                | Shared managed service                 | Allocated serving capacity                    |
| Primary billing concept | Model usage                            | Provisioned capacity terms                    |
| Initial setup           | Relatively simple                      | Additional capacity configuration             |
| Variable traffic        | Convenient                             | Requires capacity planning                    |
| Consistent throughput   | Subject to service tier and quotas     | Better fit for explicit capacity requirements |
| Ideal initial use       | Experimentation and variable workloads | Sustained production workloads                |

### **6.1 Standard pay-per-token**

This can be an efficient starting point for a prototype or variable-demand service.

However, the application must account for rate limits and performance variability.

### **6.2 Priority pay-per-token**

Priority mode is intended for production scenarios that need a higher-priority service experience without committing to provisioned capacity.

It should be evaluated against the bank's traffic profile and required service level rather than assumed equivalent to dedicated throughput.

### **6.3 Provisioned throughput**

Provisioned capacity is attractive when Meridian needs predictable inference capacity for sustained employee traffic.

It introduces capacity-planning responsibilities and may produce poor economics if significantly overprovisioned.

### **6.4 Reserved provisioned throughput**

Reserved throughput can be appropriate for stable demand over a committed period.

Databricks also documents fallback configurations for certain reserved-capacity arrangements; fallback routing and charges must be explicitly configured and verified rather than assumed to happen automatically. 

## **7. Serving decision example**

Suppose Meridian expects:

- 1,000 employees
- 25,000 questions per workday
- Bursty demand around morning reporting periods
- High importance for predictable latency

The team should measure actual traffic rather than dividing daily requests by 24 hours and assuming uniform arrival rates.

A useful comparison:

| Workload                              | Initial capacity strategy                         |
| ------------------------------------- | ------------------------------------------------- |
| Development sandbox                   | Pay-per-token                                     |
| Small internal pilot                  | Pay-per-token or Priority                         |
| Business-critical interactive service | Benchmark Priority against provisioned throughput |
| Sustained high-volume inference       | Evaluate provisioned capacity                     |
| Predictable long-term baseline        | Consider reserved provisioned throughput          |
| Offline document processing           | Consider batch-optimized AI Functions             |

**Certification principle:** Serving options are selected based on workload and service requirements, not on model accuracy alone.

## **8. Rate limits and capacity**

Model-serving limits can include:

- Requests per hour
- Input tokens per minute
- Output tokens per minute
- Concurrent operations or provisioned-capacity constraints

These limits vary by model and service mode. Databricks publishes model-specific quotas for pay-per-token and recommends provisioned throughput when consistent capacity is required. 

Suppose our banking agent receives 12 user requests per second.

Each request makes:

- One classification model call
- One final generation model call
- An average of 0.3 additional reasoning calls

Expected model calls per second:

\\[ 12(1+1+0.3)=27.6 \\]

This estimate excludes embedding inference, retries, judge calls, and background workloads.

The model service therefore sees considerably more traffic than the employee-facing API.

### **8.1 Tokens matter as much as requests**

Suppose each generation call uses:

- 5,000 input tokens
- 700 output tokens

At 12 calls per second:

\\[ ITPM=12\times5{,}000\times60=3.6\text{ million} \\]

\\[ OTPM=12\times700\times60=504{,}000 \\]

These are illustrative token-throughput requirements.

A service might remain below its request limit while exceeding its input-token quota.

That is why production sizing must consider both request count and token distribution.

# **Part III — Databricks Apps and Agent Runtime**

## **9. What is Databricks Apps?**

Databricks Apps provides managed serverless hosting for applications that interact with the Databricks platform.

An application can provide:

- A browser-based user interface.
- A backend HTTP API.
- An internal business application.
- An agent server.
- A lightweight integration service.

Databricks Apps integrates with platform resources including SQL warehouses, Model Serving, Lakebase, jobs, and MLflow experiments. 

### **9.1 Agent Runtime**

Agent Runtime runs a compatible agent server on Databricks Apps.

The layers are:

```mermaid
flowchart TD
    A["Databricks Apps infrastructure"] --> B["Agent Runtime"]
    B --> C["AgentKit DurableAgentServer"]
    C --> D["Banking agent implementation"]
    D --> E["Databricks models, data, and tools"]
```

The `DurableAgentServer` provides invocation, streaming, background execution, and recovery facilities.

The agent implementation defines the actual banking behavior.

### **9.2 Why distinguish runtime and application logic?**

Suppose a fraud policy has changed.

The team should update and evaluate the agent or its configured policy retrieval behavior.

It should not need to rewrite the HTTP-serving implementation.

Likewise, changing the host's scaling configuration should not require redesigning business authorization rules.

This separation improves maintainability and testing.

## **10. Creating a deployable banking agent**

The current Agent Bricks quickstart uses Python 3.11 or later, recommends Python 3.12, and requires the Databricks CLI and `uv`.

A typical setup is:

```bash
# Install the Agent Bricks CLI
uv tool install databricks-agentbricks

# Authenticate to the workspace
databricks auth login \
  --host https://YOUR-WORKSPACE-HOST \
  --profile meridian-dev

agentbricks login --profile meridian-dev

# Scaffold a LangGraph agent
agentbricks init \
  --framework langgraph \
  meridian-banking-agent

cd meridian-banking-agent

# Run locally
agentbricks dev
```

The generated project includes the agent implementation, server configuration, and `agent.toml` resource definitions.

The local development command exposes a compatible agent API. 

### **10.1 The project structure**

A reasonable conceptual project layout is:

```text
meridian-banking-agent/
├── agent.toml
├── app.yaml
├── pyproject.toml
├── src/
│   ├── agent.py
│   ├── policy_retrieval.py
│   ├── genie_adapter.py
│   ├── case_tools.py
│   └── authorization.py
└── tests/
    ├── test_routing.py
    ├── test_retrieval.py
    ├── test_authorization.py
    └── test_recovery.py
```

This is an illustrative organization, not a claim that the CLI generates these exact filenames.

### **10.2 What belongs in **`agent.toml`**?**

The Agent Bricks CLI uses `agent.toml` as its declarative configuration for supported Databricks-managed resources.

It can describe tool bindings, sessions, memory, tracing, and other supported dependencies.

The generated configuration should be treated as the schema authority for the installed CLI version.

We should not invent TOML fields for resource types that have not been validated against the actual CLI.

### **10.3 Resource dependencies**

For Meridian, we need to configure access to:

| Resource                  | Purpose                                  |
| ------------------------- | ---------------------------------------- |
| Foundation model endpoint | Generate policy answers                  |
| AI Search index           | Retrieve approved policy passages        |
| Genie Agent               | Query structured banking metrics         |
| MCP service               | Access protected business tools          |
| Session Store             | Preserve multi-turn conversations        |
| Memory Store              | Recall approved preferences              |
| MLflow experiment         | Trace and evaluate execution             |
| Case API connection       | Access live authorized operational state |

Each dependency must be configured and granted appropriate permissions.

Databricks Apps resources help avoid hard-coded resource IDs and unnecessary manual credential handling. 

## **11. Testing the agent locally**

The current AgentKit invocation API accepts a generated invocation ID and the request's input.

A basic local test:

```bash
curl -X POST \
  http://localhost:8000/api/invocations \
  -H "Content-Type: application/json" \
  -d '{
    "id": "'$(uuidgen)'",
    "session_id": "'$(uuidgen)'",
    "input": [
      {
        "role": "user",
        "content": "Explain the current dispute policy."
      }
    ]
  }' 
```

Each new invocation should receive a new ID.

For follow-up messages in the same conversation, reuse the session ID but generate a new invocation ID.

### **11.1 Invocation identity versus session identity**

| Identifier    | Meaning                              |
| ------------- | ------------------------------------ |
| Invocation ID | One agent execution                  |
| Session ID    | One ongoing conversation             |
| Actor ID      | Owner of a session or memory         |
| Workflow ID   | Application-defined business process |
| Trace ID      | Observability correlation            |

These identifiers solve different problems.

A session ID should not be used as the idempotency key for every operation in the session.

### **11.2 Durable invocation endpoints**

For `DurableAgentServer`, the documented endpoints include:

| API                                                 | Responsibility                |
| --------------------------------------------------- | ----------------------------- |
| `POST /api/invocations`                             | Start an invocation           |
| `GET /api/invocations/{id}`                         | Retrieve status and result    |
| `GET /api/invocations/{id}/events?after={event-id}` | Resume stored event streaming |

The invocation ID supports deduplication of repeated invocation requests, but does not by itself guarantee exactly-once side effects against an external banking API. 

## **12. Deploying the application**

Once the development environment and release checks are complete:

```bash
agentbricks deploy
```

The CLI deploys the agent using its project configuration.

For our hypothetical name, the deployed app is named:

`agent-bricks-meridian-banking-agent`

We can then invoke it through the CLI:

```bash
agentbricks endpoint invoke \
  agent-bricks-meridian-banking-agent \
  --path /api/invocations \
  --json '{
    "id": "'$(uuidgen)'",
    "session_id": "'$(uuidgen)'",
    "input": [
      {
        "role": "user",
        "content": "What is the escalation policy?"
      }
    ]
  }' 
```

The CLI example uses the current documented deployment and invocation workflow. 

### **12.1 Deployment is not production approval**

The deployment command can establish that the application was deployed.

It does not automatically prove that:

- Citation requirements are satisfied.
- The correct policies are indexed.
- User-level authorization works.
- Sensitive tools are properly restricted.
- Latency is acceptable at production concurrency.
- Rollback and recovery are correct.

Those must be established through testing and operational controls.

# **Part IV — Enterprise identity and authorization**

## **13. Two identities in Databricks Apps**

A Databricks App can use two complementary authorization models.

**App authorization**

The application accesses resources as its assigned service principal.

**User authorization**

The application accesses supported resources on behalf of the authenticated employee.

Both may coexist within the same application. 

### **13.1 Banking example**

Suppose an employee asks:

> "What is the status of customer dispute CASE-4821?"

The application needs to determine whether that particular employee may access the case.

A service principal with unrestricted case access would be dangerous if the agent simply forwarded every request.

A safer design uses supported user authorization or a trusted backend authorization mechanism to enforce the employee's case-level permissions.

### **13.2 Identity decision table**

| Operation                              | Identity pattern                                     |
| -------------------------------------- | ---------------------------------------------------- |
| Read shared application configuration  | Scoped application identity                          |
| Write application monitoring records   | Scoped application identity                          |
| Query employee-specific protected data | User authorization where supported                   |
| Read shared approved policy documents  | App or user identity, based on access model          |
| Create a case escalation draft         | Trusted user authorization and business-level checks |
| Scheduled nightly batch classification | Dedicated workload identity                          |

The important requirement is that the effective identity matches the intended permission model.

### **13.3 OAuth**

Databricks Apps uses OAuth 2.0.

Relevant flows include:

- User-to-machine (U2M) authorization.
- Machine-to-machine (M2M) authorization.
- Supported federation and delegated authorization patterns.

Databricks Apps endpoints require appropriate OAuth authentication; personal access tokens are not supported as a substitute for the Apps API OAuth mechanism. 

## **14. The confused-deputy risk**

Imagine the banking agent has access to all employee case records through a broad service principal.

A junior analyst asks for executive banking cases.

The agent forwards the request using the broad identity.

The backend returns protected records.

This is a confused-deputy failure: the application uses authority greater than the original caller should possess.

### **14.1 Safe authorization sequence**

```mermaid
flowchart TD
    A["Employee signs in"] --> B["Trusted identity established"]
    B --> C["Application resolves permissions"]
    C --> D["Model proposes read-only case lookup"]
    D --> E["Runtime tool policy validates request"]
    E --> F["Backend checks specific case entitlement"]
    F --> G["Only authorized fields returned"]
    G --> H["LLM produces limited response"]
```

A prompt saying "only return authorized data" cannot replace the backend's access check.

### **14.2 Least privilege**

For Meridian, the assistant should expose only the capabilities required for its banking workflows.

For example:

- `search_approved_policy`
- `read_authorized_case`
- `query_approved_dispute_metrics`
- `create_escalation_draft`

Do not expose unrestricted account modification or payment approval tools merely because those operations exist in a backend API.

# **Part V — SQL and batch inference**

## **15. Interactive inference versus batch inference**

The banking assistant has two different workloads.

**Interactive workload**

An employee asks a question and expects a response within a few seconds.

**Batch workload**

The bank needs to classify, summarize, or enrich thousands of approved records, with results delivered through a scheduled data pipeline.

These are different execution patterns.

| Dimension         | Interactive inference           | Batch inference                                   |
| ----------------- | ------------------------------- | ------------------------------------------------- |
| Input             | Individual request              | Dataset                                           |
| Primary objective | Low user-visible latency        | Efficient throughput                              |
| Interface         | Agent API / Model Serving       | SQL, Spark, AI Functions                          |
| State             | May require sessions            | Often row-oriented                                |
| Failure handling  | Request-specific                | Retries and partial-result management             |
| Example           | Answer employee policy question | Categorize 100,000 synthetic dispute descriptions |

A full agent with tools and memory is not automatically the best solution for batch record classification.

For a simple record transformation, a dedicated AI Function may be more appropriate.

## **16. Databricks **`ai_query()`

`ai_query()` allows SQL workloads to invoke supported model-serving endpoints.

Databricks recommends considering task-specific AI Functions first when one matches the task, and using `ai_query()` for more control over model, prompt, or output format.

The current documentation specifies supported SQL/DBR environments and recommends Databricks Runtime 18.2 or later for access to the latest functionality. 

### **16.1 Banking classification example**

Suppose Meridian has a synthetic table containing dispute descriptions.

```sql
CREATE TABLE IF NOT EXISTS meridian_dev.disputes.synthetic_cases (
    case_id STRING,
    description STRING
);
```

We want to classify each case into a broad category.

```sql
SELECT
    case_id,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify this fictional banking dispute ',
            'as CARD, TRANSFER, or OTHER. ',
            'Return only the category: ',
            description
        )
    ) AS predicted_category
FROM meridian_dev.disputes.synthetic_cases;
```

This example uses a model identifier documented for supported Databricks-hosted inference; verify model availability and the required compute configuration in the actual workspace.

This is a classification pipeline, not a replacement for a controlled banking decision.

### **16.2 Persisting reviewed outputs**

An engineering workflow could write preliminary predictions into a separate results table.

```sql
CREATE OR REPLACE TABLE meridian_dev.disputes.synthetic_case_predictions AS
SELECT
    case_id,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify as CARD, TRANSFER, ',
            'or OTHER. Return only the label. ',
            description
        )
    ) AS predicted_category
FROM meridian_dev.disputes.synthetic_cases;
```

In production, avoid blindly replacing approved output tables. Use versioned runs and a controlled write strategy.

The resulting labels should be validated before entering a regulated downstream process.

### **16.3 Structured output**

If multiple fields are required, supported `ai_query()` configurations can request structured output.

Conceptually, the target schema might be:

```text
category STRING
priority STRING
needs_review BOOLEAN
```

Structured responses simplify downstream SQL processing, but schema compliance does not prove classification correctness.

### **16.4 Production batch pipeline**

```mermaid
flowchart TD
    A["Approved source table"] --> B["Data-quality validation"]
    B --> C["Batch inference using ai_query()"]
    C --> D["Parse and validate model outputs"]
    D --> E["Quarantine invalid results"]
    E --> F["Governed result table"]
    F --> G["Human/business review where required"]
    G --> H["Downstream analytical application"]
```

For high-volume workloads, use models and AI Function configurations optimized for batch processing rather than assuming an interactive endpoint always gives optimal throughput.

Databricks currently notes that AI Functions can manage their own scaling for batch workloads, even when a supported provisioned-throughput model is referenced. 

### **16.5 Important limitation**

The `ai_query()` guidance for legacy Model Serving agents does not imply that an AgentKit `DurableAgentServer` deployed through Databricks Apps can be called through `ai_query()` in the same way.

For a new Agent Runtime application, use its supported invocation API. 

This difference is important for certification and production integration design.

# **Part VI — Slack, Microsoft Teams, and enterprise channels**

## **17. Why enterprise channel integration is not only a UI concern**

Employees may prefer using a familiar collaboration tool rather than opening a separate banking assistant website.

Meridian wants to expose the same agent through:

- An internal web portal
- Slack
- Microsoft Teams
- An approved internal API

The challenge is preserving the same identity, security, and business behavior across channels.

### **17.1 Channel architecture**

Multi-channel banking assistant

Web portal

Slack

Teams

**Channel adapters**

Identity mapping · normalization · output formatting

**Trusted authorization and session boundary**

**Meridian Agent Runtime**

Shared policy, retrieval, tools and orchestration

A channel adapter should not independently reimplement sensitive banking rules.

Its responsibility is to translate channel-specific requests into a consistent, authenticated application contract.

## **18. Databricks-provided collaboration integrations**

Databricks currently provides managed MCP integrations for external services, including:

- `system.ai.slack`
- `system.ai.microsoft_365`

The Microsoft 365 integration includes supported access to Teams, SharePoint, OneDrive, Outlook, and related Microsoft Graph capabilities.

These are useful when the **agent needs to access those systems as tools**. They are not automatically the same thing as publishing a custom banking-agent chatbot into every Slack or Teams conversation. 

### **18.1 Inbound versus outbound integration**

**Inbound integration**

An employee messages a bot in Teams, and that message reaches our banking agent.

**Outbound integration**

Our agent invokes a Teams or Slack tool to retrieve information or send an authorized message.

These are different data flows.

Databricks also provides dedicated Genie app integration patterns for Slack and Teams. Their existence does not mean they are a drop-in interface for every custom AgentKit application. 

### **18.2 A custom Teams bot**

A custom banking agent exposed through Teams may need:

1. An approved Teams application or bot registration.
2. A channel-specific webhook or message handler.
3. Verification of the request's origin.
4. Trusted employee identity mapping.
5. OAuth integration with the Databricks application.
6. Conversion of messages into AgentKit invocations.
7. Response formatting and channel restrictions.
8. Audit logging and error handling.

The exact mechanism depends on the organization's Microsoft configuration and the supported integration architecture.

### **18.3 Sensitive-data handling**

For example, an agent might be allowed to answer:

> "What is the general fraud escalation process?"

in a shared Teams channel.

But it should not return confidential customer case details merely because someone asks in that channel.

Channel membership is not automatically sufficient authorization for individual banking records.

A channel-aware policy may permit generic answers while requiring a protected individual workflow for sensitive information.

# **Part VII — Performance and scalability**

## **19. Understanding the end-to-end request path**

Suppose a banking request includes:

- Agent startup and routing
- Policy search
- Genie query
- Final model response
- Validation

An approximate sequential latency model is:

\\[ L\_{\text{total}}= L\_{\text{routing}} + L\_{\text{search}} + L\_{\text{Genie}} + L\_{\text{generation}} + L\_{\text{validation}} + L\_{\text{overhead}} \\]

For independent parallel branches, the contribution is closer to the longest critical path than the sum of both branch durations.

### **19.1 Fictional latency example**

| Operation                    | Duration     |
| ---------------------------- | ------------ |
| Authentication and routing   | 120 ms       |
| AI Search                    | 80 ms        |
| Genie analytics              | 1,900 ms     |
| Final generation             | 1,450 ms     |
| Validation                   | 100 ms       |
| Network/application overhead | 150 ms       |
| **Sequential total**         | **3,800 ms** |

These are illustrative numbers, not measurements.

If policy retrieval and Genie analytics are independent, they could execute concurrently.

However, if Genie needs a threshold extracted from the policy, parallel execution could produce incorrect results.

**Correct dependency ordering matters more than minimizing latency at all costs.**

## **20. Interactive capacity planning**

The banking team should model:

- Requests per second and burst rates
- Average and tail input tokens
- Average output tokens
- Number of model calls per request
- AI Search queries per request
- Genie query concurrency
- Tool latency
- Retry behavior
- Session and memory store load
- Expected simultaneous users

A simple workload estimator:

**Illustrative production workload calculator**

User requests per second

10

Model calls per request

2

Input tokens per model call

4,000

Output tokens per model call

600

Mean request duration (seconds)

3

Model calls/sec

# **20**

Input tokens/min

## **4,800,000**

Output tokens/min

## **720,000**

Average in-flight requests

# **30**

Steady-state estimates using simplified workload assumptions and Little's Law for in-flight requests. Actual model limits, bursts, request mixing, and endpoint behavior need testing.

## **21. Reliability across dependencies**

Suppose one request requires four sequential services, each with 99% independent availability.

The illustrative probability of all four succeeding is:

\\[ P=0.99^4\approx96.06\\% \\]

This simplified model shows that adding dependencies can reduce overall success probability.

Real availability may be better or worse because failures are correlated, some operations can be parallel, and fallback paths exist.

### **21.1 Safe fallback hierarchy**

For the banking assistant:

| Failure                           | Preferred behavior                               |
| --------------------------------- | ------------------------------------------------ |
| Optional reranker unavailable     | Use evaluated retrieval fallback if permitted    |
| AI Search unavailable             | State that the current policy cannot be verified |
| Genie unavailable                 | Do not invent requested counts                   |
| Case API unavailable              | Do not fabricate operational status              |
| Foundation model throttled        | Bounded retry or approved alternate endpoint     |
| Session store unavailable         | Avoid unsafe multi-turn assumptions              |
| Authorization service unavailable | Fail closed for protected operations             |
| Memory store unavailable          | Continue without optional preferences where safe |

Not every failure should trigger a different model or tool automatically.

A fallback is valid only if it preserves the required security and semantic guarantees.

# **Part VIII — CI/CD, operations, and production monitoring**

## **22. Release pipeline for the banking assistant**

Building on Lesson 4.9, the final production system must promote an evaluated combination of code, models, prompts, retrieval configurations, tool contracts, and permissions.

Production deployment workflow

1. **Source control and review**

   Agent code, dependency specifications, prompt references, and infrastructure configuration are reviewed.
2. **Automated tests**

   Validate tool contracts, authorization, schema handling, state recovery, and application behavior.
3. **MLflow evaluation**

   Evaluate groundedness, correctness, citation support, tool selection, and critical banking cases.
4. **Build and staging deployment**

   Deploy the exact candidate configuration into a controlled environment.
5. **Performance and security validation**

   Test concurrency, throughput, quotas, data access, and recovery.
6. **Approved production promotion**

   Promote the pinned release and verify effective runtime resources.
7. **Canary monitoring and rollback readiness**

   Monitor sampled requests, operational errors, and quality regressions.

### **22.1 Versioned release manifest**

A project-owned manifest might record:

```yaml
release:
  id: meridian-agent-2.3.0
  code_revision: "<git-commit>"
  artifact_digest: "<verified-digest>"

runtime:
  platform: agent-runtime
  server: durable-agent-server

prompt:
  registry_name: meridian_prod.agents.policy_answer
  version: 4

model:
  endpoint: approved-banking-llm
  revision: "<verified-if-supported>"

retrieval:
  index: meridian_prod.knowledge.policy_index_v8
  strategy: hybrid
  reranking: enabled

tools:
  contract_version: banking-tools-v3

evaluation:
  dataset: banking-golden-v7
  mlflow_run: "<evaluation-run-id>"

release_status: candidate
```

This is an illustrative application manifest, not native `agent.toml` syntax or an actual approved release.

### **22.2 What requires manual approval?**

Databricks can automate many operational and evaluation steps.

However, the bank must establish its own governance for decisions such as:

- Whether a new model meets licensing and privacy requirements.
- Whether a sensitive new tool is approved.
- Whether the quality regression risk is acceptable.
- Whether a policy change permits production release.
- Whether an exception to an operational requirement is justified.

The platform does not invent organizational approval authority.

## **23. Production monitoring architecture**

We must monitor four dimensions.

| Dimension          | Relevant signals                                                |
| ------------------ | --------------------------------------------------------------- |
| Application health | Availability, request errors, exceptions                        |
| Performance        | p50/p95/p99 latency, throughput, throttling                     |
| Agent quality      | Groundedness, citation support, tool accuracy, abstention       |
| Governance         | Authorization denials, tool changes, sensitive-access incidents |

### **23.1 MLflow traces**

A typical production trace might contain:

```text
Root: banking_request
├── Authenticate / authorize
├── Resolve session
├── Route request
├── AI Search retrieval
├── Genie analysis
├── Tool validation
├── Foundation model inference
├── Validate citations
└── Return response
```

The trace should include release identifiers and selected dependency versions.

Sensitive input and output fields must be redacted or minimized according to the bank's observability policy.

### **23.2 Service-level objectives**

Meridian could establish the following fictional targets:

| SLO                             | Proposed target                    |
| ------------------------------- | ---------------------------------- |
| Successful authorized requests  | ≥ 99.5%                            |
| p95 response latency            | ≤ 5 seconds                        |
| Citation support                | ≥ 96%                              |
| Groundedness                    | ≥ 95%                              |
| Critical authorization failures | Zero observed in critical tests    |
| Stale-policy incidents          | Zero observed in release tests     |
| Safe workflow recovery          | ≥ 99% in controlled recovery tests |

These are example objectives, not official Databricks guarantees.

### **23.3 Alert design**

The alert system should distinguish operational outages from behavioral deterioration.

For example:

**Operational alert**

A model endpoint returns sustained rate-limit errors.

**Quality alert**

The application responds successfully, but citation-support scores decline.

**Security alert**

An employee attempts to access a case outside their permitted scope.

Each requires a different investigation and response.

## **24. Cost and financial governance**

A production AI application incurs more than LLM inference cost.

An illustrative total cost model is:

\\[ C\_{\text{total}}= C\_{\text{models}} + C\_{\text{search}} + C\_{\text{Genie/SQL}} + C\_{\text{tools}} + C\_{\text{runtime}} + C\_{\text{state}} + C\_{\text{observability}} \\]

Cost optimization should investigate the entire request path.

Potential opportunities include:

- Reduce unnecessary model calls.
- Avoid redundant retrieval.
- Select less expensive models for simple tasks.
- Reuse validated stable prompt prefixes where caching is supported.
- Limit context to relevant evidence.
- Batch suitable offline operations.
- Tune provisioned capacity to measured demand.
- Reduce retries caused by avoidable tool failures.
- Sample costly semantic production evaluations appropriately.

The objective should be **cost per successful, policy-compliant task**, not simply the cheapest model call.

# **Part IX — Complete banking deployment case study**

## **25. Scenario: Launching Meridian's employee assistant**

Meridian wants to launch a banking assistant used by fraud operations, card disputes, and compliance teams.

The system must support:

- Policy Q&A with citations.
- Authorized case-status lookup.
- Genie analytical questions.
- Multi-turn conversations.
- Escalation draft creation.
- Web access and an approved Teams integration.
- Full production monitoring.

### **Phase A — Assemble components**

The engineering team prepares:

| Component             | Selected design                             |
| --------------------- | ------------------------------------------- |
| Application           | Databricks Apps                             |
| Agent runtime         | Agent Runtime                               |
| Agent server          | `DurableAgentServer`                        |
| Generation            | Approved Foundation Model API               |
| Retrieval             | AI Search with Delta Sync                   |
| Analytics             | Governed Genie Agent                        |
| Tools                 | Approved MCP or backend functions           |
| Sessions              | Agent Sessions                              |
| Long-term preferences | Agent Memory where justified                |
| Evaluation            | MLflow experiments and scorers              |
| Governance            | Unity Catalog and application authorization |

### **Phase B — Configure identity**

The application uses a scoped service principal for shared operational dependencies.

Employee-sensitive queries use appropriate user authorization or a trusted per-user backend authorization mechanism.

No customer-specific permissions are inferred solely from text supplied to the LLM.

### **Phase C — Validate before launch**

The team verifies that:

- The correct policy version is retrieved.
- Unauthorized case access is denied.
- The Genie Agent uses approved metrics.
- Tool calls satisfy schemas.
- Escalation drafts cannot be duplicated through retries.
- Session and memory isolation are effective.
- The application meets its performance objectives.
- Every released component matches the approved manifest.

### **Phase D — Deploy and expose**

The approved application is deployed through the Agent Bricks workflow.

The browser application communicates with the Agent Runtime API.

An approved enterprise-channel adapter can also invoke the agent under a correctly mapped and authenticated identity.

### **Phase E — Production incident**

Suppose employee requests begin failing during a high-traffic reporting window.

The monitoring dashboard shows:

- Elevated model rate-limit errors.
- Increased p95 latency.
- No substantial change in retrieval accuracy.
- No observed unauthorized tool invocations.

The investigation suggests inference-capacity pressure rather than a retrieval-quality regression.

The team should review:

1. Input and output token usage.
2. Requests per second and burst levels.
3. Model quota or provisioned capacity.
4. Retry amplification.
5. Whether optional reasoning calls can be reduced.
6. Whether an approved capacity or routing change is necessary.

Re-embedding the entire policy corpus would not address this incident.

### **Phase F — Recovery**

If the approved operational remediation changes serving capacity or model routing, the team records the change and validates it against the application SLOs.

If a candidate release causes a behavioral regression, the previous compatible application configuration should remain available for controlled rollback.

# **Part X — Certification exam reasoning**

## **26. Choosing the right Databricks mechanism**

| Scenario                                            | Preferred reasoning                                     |
| --------------------------------------------------- | ------------------------------------------------------- |
| Need to host a new custom stateful agent            | Agent Bricks, AgentKit, Agent Runtime                   |
| Need an application UI or custom HTTP backend       | Databricks Apps                                         |
| Need hosted foundation-model inference              | Foundation Model APIs                                   |
| Need dedicated sustained inference capacity         | Provisioned throughput                                  |
| Need flexible usage-based inference                 | Pay-per-token or Priority, as appropriate               |
| Need to invoke a supported model over many SQL rows | AI Functions, including `ai_query()`                    |
| Need to run an AgentKit agent                       | `/api/invocations`                                      |
| Need conversation continuity                        | Agent Sessions                                          |
| Need durable cross-conversation preferences         | Agent Memory                                            |
| Need to recover an interrupted workflow             | Durable execution and idempotent operations             |
| Need row-specific permissions                       | User-scoped access and authoritative enforcement        |
| Need to access a protected banking API              | Narrow, authorized tool interface                       |
| Need a shared employee web application              | Databricks Apps                                         |
| Need a custom Teams or Slack chatbot                | Channel integration plus agent API and identity mapping |
| Need to diagnose incorrect answers                  | MLflow traces and evaluation                            |
| Need to diagnose throttling                         | Model-serving quotas, tokens, capacity, and traffic     |
| Need to manage production release changes           | Pinned release manifest, CI/CD gates, monitoring        |

## **27. Common certification traps**

**Trap 1 — "Model Serving and Agent Runtime are interchangeable."**

Incorrect. Model Serving performs model inference, while Agent Runtime hosts agent orchestration and its server.

**Trap 2 — "Provisioned throughput always costs less."**

Incorrect. Economic efficiency depends on traffic volume, burst patterns, utilization, and pricing.

**Trap 3 — "Deploying an agent automatically authorizes every downstream resource."**

Incorrect. Resource grants and applicable underlying permissions must be correctly configured.

**Trap 4 — "An application service principal automatically enforces every employee's permissions."**

Incorrect. App authorization and user authorization have different identities.

**Trap 5 — "Batch inference should always call the full conversational agent."**

Incorrect. Row-oriented AI Functions may be simpler and more efficient.

**Trap 6 — "**`ai_query()`** invokes any Agent Runtime agent."**

Incorrect. Its documented inference path is through supported model-serving endpoints. AgentKit applications use their invocation API.

**Trap 7 — "A Slack or Teams integration automatically inherits bank authorization."**

Incorrect. Identity mapping, permission enforcement, and channel-specific disclosure controls remain necessary.

**Trap 8 — "Successful HTTP responses mean the AI system is working correctly."**

Incorrect. Semantic quality, groundedness, and correct tool behavior require additional evaluation.

**Trap 9 — "Low average latency guarantees a good user experience."**

Incorrect. Tail latency, request bursts, and long-running tools matter.

**Trap 10 — "A failed external write can always be safely retried."**

Incorrect. State-changing banking operations require idempotency and outcome reconciliation.

## **28. Final Domain 4 architecture synthesis**

Our five supplemental Domain 4 lessons now form one coherent deployment architecture.

| Lesson                               | Central engineering concern                           |
| ------------------------------------ | ----------------------------------------------------- |
| 4.7 — AI Search                      | Reliable, fresh, governed retrieval                   |
| 4.8 — MCP                            | Secure, standardized tool integration                 |
| 4.9 — Registry and Release Lifecycle | Reproducible versions and safe promotion              |
| 4.10 — Agent Memory and Recovery     | Stateful continuity and durable operations            |
| 4.11 — Production Serving            | Hosting, capacity, identity, channels, and monitoring |

The completed conceptual flow is:

```mermaid
flowchart TD
    A["Employee / enterprise application"] --> B["Authentication & authorization"]
    B --> C["Databricks Apps + Agent Runtime"]
    C --> D["AgentKit DurableAgentServer"]
    D --> E["Banking agent orchestration"]
    E --> F["AI Search"]
    E --> G["Genie"]
    E --> H["MCP tools"]
    E --> I["Agent state"]
    F --> J["Foundation Model APIs"]
    G --> J
    H --> J
    I --> J
    J --> K["Validated response or escalation"]
```

## **29. Official documentation**

- [Deploy agents on Databricks](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)
- [Agent Bricks CLI quickstart](https://docs.databricks.com/aws/en/agents/quickstart?utm_source=chatgpt.com)
- [Query deployed agents](https://docs.databricks.com/aws/en/agents/query-llms?utm_source=chatgpt.com)
- [Databricks Apps](https://docs.databricks.com/aws/en/dev-tools/databricks-apps?utm_source=chatgpt.com)
- [Databricks Apps authorization](https://docs.databricks.com/aws/en/dev-tools/databricks-apps/auth?utm_source=chatgpt.com)
- [Foundation Model APIs](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis?utm_source=chatgpt.com)
- [Using ai_query](https://docs.databricks.com/aws/en/large-language-models/ai-query?utm_source=chatgpt.com)
- [Databricks-provided MCP integrations](https://docs.databricks.com/aws/en/agents/mcp-tools/built-in-mcp-services?utm_source=chatgpt.com)
