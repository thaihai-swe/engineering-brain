---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.6: End-to-End Deployment, CI/CD, and Production Readiness Review**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Final Domain 4 integration lesson · First principles · Banking reference architecture · Python, SQL and deployment configuration · No knowledge checks

## **1. The objective: Build a releasable GenAI system**

Across Domain 4, we have learned the individual parts of production deployment.

| Lesson                | Capability                                                            |
| --------------------- | --------------------------------------------------------------------- |
| 4.1 — Packaging       | MLflow models, signatures, dependencies and Agent Runtime             |
| 4.2 — Serving         | Inference APIs, endpoints, scaling and operational rollout            |
| 4.3 — Governance      | Unity Catalog, resource privileges, identities and CI/CD              |
| 4.4 — Batch inference | `ai_query`, Delta Lake, incremental processing and orchestration      |
| 4.5 — Monitoring      | MLflow traces, evaluations, SLOs, drift and incident response         |
| **4.6 — Integration** | **One reproducible, secured and recoverable production architecture** |

The important challenge is no longer making one piece of code run.

It is making sure that **every component is compatible with the deployed release, has the appropriate permissions, meets defined requirements and can be recovered after failure**.

Our running example is the fictional **Enterprise Mortgage Policy AI Platform**.

It consists of two related workloads:

**Interactive application:** Employees ask mortgage-policy questions, calculate LTV, and prepare review cases using a governed RAG agent.

**Offline data pipeline:** Approved policy documents are classified, summarized, validated and published to Delta Lake and AI Search.

Both workflows must share governed source definitions, release metadata, quality controls and operational monitoring.

All banking data, outcomes and service configurations in this lesson are synthetic. The examples have not been executed in a live Databricks workspace.

# **Part I — Select the Correct Production Architecture**

## **2. Architecture before deployment tooling**

Before choosing an MLflow packaging or deployment command, identify the application boundaries.

**Approved mortgage policy sources**

Unity Catalog volumes and Delta tables

**Offline policy processing**

Lakeflow Jobs · SQL/PySpark · ai_query · Validation

**Governed publication**

Delta results · Eligibility · Revisions · AI Search

**Online RAG and agent application**

Authenticated employee → Retrieval → Tools → LLM

**Validation and authorized workflow**

Citations · Grounding · Human review · Safe output

**Employee response or review outcome**

**Governance**

UC · Identities · Tool policy

**Operations**

MLflow · Usage · SLOs · Audit

### **Why two execution paths?**

Offline processing and online inference have different operational goals.

The offline system optimizes bulk throughput, controlled costs, revision processing and durable publication.

The online system optimizes response time, user-specific authorization, answer correctness and interaction management.

They share source governance but should not be forced into one runtime.

## **3. Decide between Model Serving and Agent Runtime**

As of November 2026, the current Databricks documentation distinguishes serving a registered custom model from hosting a full agent application.

For new agent workloads, Databricks provides **Agent Bricks and Agent Runtime on Databricks Apps**, including an agent server and managed deployment resources. 

| Requirement                        | Custom Model Serving             | Agent Runtime                                      |
| ---------------------------------- | -------------------------------- | -------------------------------------------------- |
| Registered MLflow pyfunc inference | Natural fit                      | Can call it as a dependency                        |
| Fixed prediction interface         | Natural fit                      | Also possible                                      |
| Multi-step agent execution         | Requires application integration | Designed for agent applications                    |
| LangGraph orchestration            | Possible within serving wrapper  | Supported framework integration                    |
| Sessions and durable workflow      | Additional architecture          | Supported through appropriate agent server/runtime |
| Governed external tools            | Explicit code and grants         | Managed tool bindings available                    |
| Deployment artifact                | Registered MLflow model version  | Agent project and server configuration             |
| Deployment mechanism               | Model Serving endpoint           | Agent Bricks / Databricks Apps                     |

### **Recommended reference design**

For our **new** mortgage assistant, use Agent Runtime for the full online application.

Use Foundation Model APIs for generation, AI Search for retrieval, Unity Catalog functions for deterministic tools, and MLflow for tracing and evaluation.

Keep the MLflow pyfunc packaging path as an alternative for a simpler predictor or an existing model-serving architecture.

This is an architecture choice, not a requirement to deploy the same code through both paths.

## **4. Distinguish the four deployment responsibilities**

| Responsibility | What it means                                                     |
| -------------- | ----------------------------------------------------------------- |
| Packaging      | Preserve executable code and dependencies                         |
| Registration   | Govern a versioned model artifact, where applicable               |
| Deployment     | Host a specific configuration for live requests                   |
| Authorization  | Establish which users and runtime identities may access resources |

These must not be conflated.

A registered model is not necessarily deployed.

A deployed agent need not be a registered MLflow pyfunc model.

A running service is not automatically permitted to query every resource.

An authenticated user is not automatically entitled to every document accessible to the service.

# **Part II — Repository and Release Architecture**

## **5. Define a production-oriented project structure**

For our banking example, one possible repository organization is:

```text
mortgage-ai-platform/
├── README.md
├── pyproject.toml
├── uv.lock
├── databricks.yml
│
├── src/
│   └── mortgage_ai/
│       ├── contracts.py
│       ├── config.py
│       ├── authorization.py
│       ├── retrieval.py
│       ├── context.py
│       ├── prompts.py
│       ├── model_client.py
│       ├── tool_policy.py
│       ├── tools.py
│       ├── validation.py
│       ├── workflow.py
│       ├── pyfunc_model.py
│       └── observability.py
│
├── deployment/
│   ├── resources.yml
│   ├── serving.yml
│   └── jobs.yml
│
├── tests/
│   ├── test_contracts.py
│   ├── test_authorization.py
│   ├── test_tools.py
│   ├── test_citations.py
│   ├── test_workflow.py
│   └── test_regressions.py
│
└── evaluation/
    ├── evaluation_cases.jsonl
    └── run_evaluation.py
```

This is a proposed repository layout, not a generated Databricks template.

In practice, Agent Bricks scaffolding and Declarative Automation Bundles have their own supported configuration conventions. If both are used in the same repository, their responsibilities should remain explicit rather than assuming one tool deploys every resource automatically.

### **Why this structure?**

It separates reusable business logic from its deployment adapter.

`authorization.py` should not depend on a specific model endpoint's response formatting.

`retrieval.py` should not be responsible for loan approvals.

`workflow.py` should coordinate business states without directly embedding credentials.

`deployment/` should describe infrastructure and environment differences rather than containing hard-coded secret values.

## **6. Reusable application core**

Our mortgage assistant should have one trusted internal contract.

```python
from dataclasses import dataclass
from datetime import date
from typing import Literal

@dataclass(frozen=True)
class PolicyQuestion:
    question: str
    product_type: str
    as_of_date: date

@dataclass(frozen=True)
class AuthorizedContext:
    principal_id: str
    source_scope: str
    permitted_tools: frozenset[str]

@dataclass(frozen=True)
class PolicyAnswer:
    status: Literal[
        "ANSWERED",
        "INSUFFICIENT_EVIDENCE",
        "REVIEW_REQUIRED"
    ]
    answer: str
    citations: tuple[dict, ...]
```

The core workflow then follows this contract:

```python
def answer_policy(
    request: PolicyQuestion,
    auth: AuthorizedContext
) -> PolicyAnswer:
    # Validate trusted authorization scope.
    # Retrieve eligible evidence.
    # Assemble context.
    # Invoke the configured model.
    # Validate claims and citations.
    # Return a controlled result.
    ...
```

This is an interface sketch, not a completed implementation.

The actual inference pipeline comes from our Domain 3 lessons.

### **Why separate the application core?**

Because the serving adapter can change without redesigning the entire business pipeline.

For example:

```mermaid
flowchart LR
    P["MLflow pyfunc adapter"] --> C["Mortgage RAG Core"]
    A["Agent Runtime adapter"] --> C
```

This also enables deterministic unit tests without requiring a live model for every test.

# **Part III — Release Artifacts and Reproducibility**

## **7. What exactly is a release?**

A production release is more than a Git commit or MLflow model number.

Our assistant's behavior depends on multiple independently versioned components.

**Release = Application + Model + Prompt + Knowledge + Tools + Runtime + Policy**

All components must be mutually compatible. The release manifest identifies the exact configuration that was tested and deployed.

### **Proposed immutable release manifest**

```json
{
  "release_id": "mortgage-ai-2026.11.1",
  "source_revision": "synthetic-git-a1b2c3",
  "dependency_lock_sha256": "synthetic-sha256-abcdef0123456789",
  "registered_model": "banking.serving.mortgage_rag_model",
  "registered_version": "18",
  "endpoint_name": "mortgage-rag-prod",
  "batch_job_name": "mortgage-policy-batch",
  "approved_evaluation_run_id": "eval-run-20261118-01"
}
```

All identifiers above are illustrative.

### **What this manifest enables**

If an incident occurs, engineers can determine which artifact and resource versions produced the outcome.

The system can compare the current release with a previous validated configuration.

It also provides evidence for deployment review and rollback planning.

### **The important limitation**

Recording an index name is insufficient if the underlying index changes in place.

For reproducibility, capture source-data revision and synchronization state wherever supported.

If the system cannot pin an exact index snapshot, the release documentation should state that limitation.

## **8. Artifact versus dependency**

| Component              | Typical release treatment                       |
| ---------------------- | ----------------------------------------------- |
| Application code       | Versioned source/package                        |
| Python dependencies    | Pinned lockfile                                 |
| MLflow pyfunc model    | Logged artifact and UC version                  |
| Prompt                 | Versioned template or prompt registry reference |
| Foundation model       | Tested service/version/configuration            |
| AI Search index        | Governed external resource                      |
| Policy Delta source    | Versioned external data                         |
| Unity Catalog function | Governed external function                      |
| Session store          | Runtime-managed persistent resource             |
| Serving endpoint       | Deployment configuration                        |
| MLflow evaluation      | Versioned test dataset and results              |

The release does not necessarily bundle every external resource into one artifact.

Instead, it must **declare dependencies, verify compatibility and establish access**.

This is especially important for RAG, where model output depends on knowledge that is not stored inside the language-model weights.

# **Part IV — Unity Catalog Governance and Runtime Identity**

## **9. The four identities in the release process**

A secure deployment involves multiple principals with different responsibilities.

| Identity            | Responsibility                          | Typical privilege scope        |
| ------------------- | --------------------------------------- | ------------------------------ |
| Developer           | Implement and test                      | Development resources          |
| CI/CD publisher     | Register and release approved artifacts | Scoped deployment privileges   |
| Application runtime | Query models, data and tools            | Least-privilege service access |
| Employee            | Use the application                     | Business-specific entitlements |

The most dangerous mistake is to allow the employee to inherit the application's full resource authority.

### **Example**

Our mortgage assistant's service principal can invoke a governed internal function.

That does not imply an employee can use the model to request arbitrary function arguments.

The tool executor must validate the employee's permitted operation before executing it.

### **Recommended separation**

**Employee identity**

Authenticate and resolve business entitlements

**Application authorization gate**

Permitted source scope and tool set

**Runtime resource identity**

Only the approved operation is executed

Databricks Apps supports both app authorization and user authorization for supported resources. App-level access permissions and underlying resource entitlements must be treated separately. 

## **10. Resource dependency inventory**

Our production service may require:

| Dependency               | Runtime operation                 | Permission to verify                |
| ------------------------ | --------------------------------- | ----------------------------------- |
| AI Search index          | Retrieve policy passages          | Appropriate query access            |
| Foundation Model service | Generate answers                  | Supported invocation permission     |
| UC calculation function  | Calculate LTV                     | Function `EXECUTE` and parent usage |
| SQL warehouse            | Query governed reporting data     | Warehouse usage and data privileges |
| MLflow experiment        | Write traces                      | Appropriate experiment permissions  |
| Session store            | Persist workflow state            | Read/write as required              |
| Approval service         | Submit validated review decisions | Narrow transactional API authority  |
| UC Delta output tables   | Publish batch results             | Scoped write permissions            |

Some dependencies are direct; others are transitive.

For example, a governed function may depend on a Delta table with separate security behavior.

The deployment should verify the *effective* runtime identity for every call.

### **Principle**

**A declared dependency does not automatically mean that its access is permitted, and a permission grant does not prove that the dependency is configured correctly.**

## **11. Unity Catalog permissions**

Suppose our registered alternative MLflow model is:

```text
banking.serving.mortgage_rag_model
```

A model-serving principal might need the applicable Unity Catalog usage and model permissions.

An administrator could configure a narrowly scoped grant:

```sql
GRANT USE CATALOG
ON CATALOG banking
TO `mortgage_serving_principal`;

GRANT USE SCHEMA
ON SCHEMA banking.serving
TO `mortgage_serving_principal`;
```

For a governed calculation function:

```sql
GRANT USE SCHEMA
ON SCHEMA banking.tools
TO `mortgage_serving_principal`;

GRANT EXECUTE
ON FUNCTION banking.tools.calculate_ltv
TO `mortgage_serving_principal`;
```

These are illustrative grants for pre-existing objects and a pre-existing principal.

The correct grant recipient depends on whether the resource is accessed by Model Serving, Agent Runtime, an app service principal or a delegated user.

Databricks documents the Unity Catalog model lifecycle and corresponding privileges separately from endpoint permissions. 

## **12. Endpoint access is not source access**

Consider two permissions:

```text
CAN QUERY:
    mortgage-rag-prod

SELECT or equivalent approved access:
    banking.restricted.customer_records
```

The first permits endpoint invocation.

It does not inherently grant the second.

An employee might be permitted to ask general mortgage questions while being denied access to confidential customer records.

### **The confused-deputy risk**

If the app's service principal can retrieve restricted records, and the application blindly uses that service principal for every employee request, it can become a privilege-escalation path.

### **Correct approach**

Use supported user authorization where appropriate, or enforce a trusted application policy that limits the service principal to the operation actually permitted for the employee.

Never rely on the model to decide whether its own request should be authorized.

## **13. Current Model Serving creator identity behavior**

For custom Model Serving endpoints, Databricks documents that the endpoint records the identity that created it, and configuration updates revalidate relevant permissions associated with that creator. 

This has an important CI/CD implication.

A production endpoint should be created through an approved, durable service identity rather than a developer's personal identity.

Otherwise, personnel changes or revoked grants can interfere with future endpoint updates.

### **Runtime identity versus deployment operator**

The operator who submits an update is not automatically the identity under which every underlying resource is accessed.

Always test permissions using the effective serving/runtime identity.

# **Part V — Model Registry and Artifact Promotion**

## **14. Use Unity Catalog registration where applicable**

For the classic MLflow route, the model is logged and registered under a three-part name.

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_registry_uri("databricks-uc")

MODEL_NAME = (
    "banking.serving.mortgage_rag_model"
)

registered = mlflow.register_model(
    model_uri="models:/REPLACE_WITH_LOGGED_MODEL_ID",
    name=MODEL_NAME
)
print(registered.version)
```

Use an actual MLflow model URI generated by the packaging process.

This creates a model version, not a live endpoint.

The registered artifact should include the expected signature, dependency metadata, and model lineage. Unity Catalog's model registry provides governed versions and permissions. 

## **15. Aliases versus immutable versions**

A registry alias is a mutable pointer.

For example:

```text
Candidate → Version 18
Champion  → Version 17
```

After release approval:

```text
Champion → Version 18
```

The alias now points to the new version, but a running endpoint explicitly configured for version 17 may continue serving version 17.

### **Practical distinction**

| Identifier             | Best use                           |
| ---------------------- | ---------------------------------- |
| Git commit             | Source revision                    |
| MLflow model ID        | Logged model identity              |
| UC model version       | Exact registered artifact          |
| UC alias               | Lifecycle pointer                  |
| Endpoint configuration | Actual deployed serving target     |
| Release ID             | Complete application configuration |

**For deployment reproducibility, store the resolved immutable version, not only the alias name.**

## **16. Versioned model packaging example**

A custom pyfunc build could use the following pattern:

```python
import mlflow
from mortgage_rag.pyfunc_model import (
    MortgageRAGModel
)

mlflow.set_registry_uri("databricks-uc")

with mlflow.start_run(
    run_name="mortgage-rag-release-candidate"
):
    model_info = mlflow.pyfunc.log_model(
        name="mortgage_rag",
        python_model=MortgageRAGModel(),
        signature=model_signature,
        input_example=input_example,
        pip_requirements="requirements-lock.txt",
        registered_model_name=(
            "banking.serving.mortgage_rag_model"
        )
    )
```

The example assumes `MortgageRAGModel`, `model_signature`, `input_example`, and the requirements file are already implemented and tested.

The pyfunc model must not serialize live authentication tokens or confidential customer records.

### **Why retain this path?**

Because the certification may describe an application that is packaged as a registered MLflow Python model and needs custom serving.

For our new multi-step agent, however, we will use Agent Runtime as the main deployment path.

# **Part VI — Agent Runtime Deployment**

## **17. Agent Bricks deployment path**

For a new LangGraph-based mortgage assistant, the current Databricks Agent Bricks workflow starts by scaffolding or adapting a project, connecting its resources and deploying it to Agent Runtime.

The official quickstart uses commands such as:

```bash
pip install databricks-agentbricks

agentbricks init \
  --framework langgraph \
  mortgage-policy-agent

cd mortgage-policy-agent
agentbricks dev
```

The generated `agent.toml` serves as the declarative configuration for Databricks-managed agent resources, such as supported tools, sessions, memory and tracing.

Deployment uses:

```bash
agentbricks deploy
```

The command deploys to a Databricks Apps-backed agent runtime. 

### **Important distinction**

Agent Bricks manages the agent application's deployment and its declared managed-resource bindings.

It does not automatically discover and authorize every indirect SQL table, function dependency or external system the application code might use.

Resource verification is still required. 

## **18. The agent server contract**

The production agent should expose a clearly defined invocation interface.

For an AgentKit durable agent server, a representative request resembles:

```json
{
  "id": "11111111-1111-4111-8111-111111111111",
  "session_id": "22222222-2222-4222-8222-222222222222",
  "input": [
    {
      "role": "user",
      "content": "What is the mortgage documentation policy?"
    }
  ]
}
```

The values are synthetic identifiers.

The current agent runtime uses an authenticated invocation endpoint, with its own message and session semantics.

Do not assume that a generic pyfunc `dataframe_records` payload or a traditional Chat Completions payload can be sent unchanged.

### **Session safety**

A session ID identifies a conversation.

It is not an authorization credential.

The agent must verify that the requesting employee is allowed to access or resume the session.

## **19. LangGraph execution responsibilities**

A suitable graph can contain:

```mermaid
flowchart TD
    START["START"] --> VAL["validate_input"]
    VAL --> AUTH["authorize_request"]
    AUTH --> CLF{"classify_request"}

    CLF -->|"Policy Question"| RAG["retrieve → generate → validate"]
    CLF -->|"Calculation"| TOOL["trusted_tool → format"]
    CLF -->|"Review"| REV["retrieve + calculate → draft"]

    REV --> INT["human_interrupt"]
    INT --> RES["authorized_resume"]
    RES --> FIN["FINALIZED"]
    RAG --> FIN
    TOOL --> FIN
```

### **Deterministic nodes**

Use for:

- Input validation.
- Authorization.
- Financial calculations.
- Source eligibility.
- Tool execution limits.
- Business state transitions.

### **Model-assisted nodes**

Use for:

- Question interpretation where necessary.
- Evidence synthesis.
- Explanatory answers.
- Review-summary drafting.

### **Human-controlled boundaries**

Use for consequential operations requiring institutional authorization.

The model must never become its own approver.

## **20. Checkpointing versus business recovery**

Suppose an employee begins an exception review that requires human approval.

The graph records its pending state.

A reviewer subsequently approves the proposal.

Now imagine the submission backend accepts the request, but the graph process crashes before recording success.

When the workflow resumes, it must not create a duplicate case.

### **Required design**

**Approved proposal with immutable revision**

**Stable idempotency key**

**Trusted transactional backend**

**One logical business outcome**

A LangGraph checkpoint preserves workflow state.

The transactional backend must independently ensure idempotency and reconcile uncertain outcomes.

This difference is essential for recovery reasoning.

### **User-delegated authorization nuance**

The current Databricks AgentKit documentation notes that user credentials for supported user-authorized operations are available during the active attempt and are not persisted for automatic recovery after certain interruptions. Long-running workflows that need those credentials must plan reauthorization and resumption accordingly. 

# **Part VII — Batch Pipeline Integration**

## **21. The offline policy-enrichment workflow**

Our online assistant depends on an approved AI Search index.

That index should be fed by a controlled publication pipeline rather than arbitrary unreviewed files.

The offline flow is:

```mermaid
flowchart TD
    SRC["Approved Delta Source"] --> DET["Detect new / changed / revoked clauses"]
    DET --> PREP["Prepare eligible inference requests"]
    PREP --> AIQ["SQL / PySpark ai_query()"]
    AIQ --> MAT["Materialize outputs and errors"]
    MAT --> VAL["Validate structured results"]
    VAL --> PUB["Publish accepted Delta records"]
    PUB --> SYNC["Synchronize AI Search"]
    SYNC --> VER["Verify freshness and retrieval quality"]
```

### **Why this belongs in deployment readiness**

Because the online agent's correctness depends on the upstream data pipeline.

A healthy online model can still return obsolete information if the publication pipeline is behind or if source revocations are not reflected in the index.

## **22. Batch inference SQL**

For a compatible configured model service:

```sql
SELECT
    clause_id,
    document_version,
    ai_query(
        'approved-classification-model',
        CONCAT(
            'Classify the mortgage clause: ',
            clause_text
        ),
        responseFormat => 'STRUCT<category:STRING, summary:STRING>',
        failOnError => false
    ) AS inference_result
FROM banking.operations.policy_batch_stage;
```

The model name is a placeholder and must be replaced with a compatible supported endpoint.

The SQL illustrates the approach from Lesson 4.4.

### **Why **`failOnError => false`**?**

It allows supported row-level inference errors to be captured rather than necessarily failing the whole query.

The results still require validation and controlled error handling.

It is not a guarantee that any SQL or infrastructure failure will be suppressed.

## **23. Delta publication is an independent stage**

Our validated results are published through a revision-aware process.

A logical inference key might be:

\\[ K = (\text{Clause ID},\text{Content Hash},\text{Inference Revision}) \\]

A Delta `MERGE` can maintain one published row for a given key.

But a repeated Spark task may invoke the external model more than once before the result is committed.

### **Separate three guarantees**

| Guarantee                 | Enforcement                         |
| ------------------------- | ----------------------------------- |
| Request identity          | Stable application inference key    |
| Result persistence        | Durable staging or inference ledger |
| Published-row idempotency | Correct Delta upsert semantics      |

If exact inference-once semantics are required, the design must use stronger coordination and account for external-service uncertainty.

Do not claim that Structured Streaming checkpoints alone guarantee exactly-once LLM calls.

## **24. Lakeflow Jobs orchestration**

A multi-task batch job can separate inference from validation and publication.

```yaml
resources:
  jobs:
    mortgage_policy_batch:
      name: mortgage-policy-batch

      tasks:
        - task_key: prepare_candidates
          spark_python_task:
            python_file: src/mortgage_ai/batch/prepare.py

        - task_key: run_batch_inference
          depends_on:
            - task_key: prepare_candidates
          spark_python_task:
            python_file: src/mortgage_ai/batch/inference.py

        - task_key: validate_and_publish
          depends_on:
            - task_key: run_batch_inference
          spark_python_task:
            python_file: src/mortgage_ai/batch/publish.py
```

This is a resource fragment. A deployable job requires real task paths and valid compute/environment settings appropriate to the selected workspace and notebook tasks.

### **Why make inference a separate task?**

If publication fails, already materialized inference results can be reused.

That avoids unnecessarily paying for the same model calls again.

# **Part VIII — Declarative Automation Bundles**

## **25. What problem do bundles solve?**

Manual workspace configuration makes releases difficult to reproduce.

An engineer may create a serving endpoint in development with one workload size and silently use another configuration in production.

A second engineer may forget to create a required job or adjust a permission.

**Declarative Automation Bundles** allow supported Databricks resources to be managed from version-controlled configuration.

Databricks documents support for resources including Lakeflow Jobs, Model Serving endpoints, MLflow experiments and registered models. 

### **Important distinction**

Bundles define and deploy supported resources.

They do not replace:

- Application tests.
- Security review.
- Model evaluation.
- Business authorization.
- Runtime resource verification.

Infrastructure as code improves reproducibility; it does not certify correctness.

## **26. Basic environment-aware configuration**

An illustrative `databricks.yml`:

```yaml
bundle:
  name: mortgage-ai-platform

include:
  - deployment/*.yml

variables:
  model_name:
    default: banking.serving.mortgage_rag_model

  model_version:
    description: Model version promoted to production

targets:
  dev:
    mode: development
    default: true

  prod:
    mode: production
```

The model version must be supplied by the build/release process.

The exact environment configuration and resource targets must be validated with the supported Databricks CLI.

### **CLI workflow**

```bash
databricks bundle validate -t dev

databricks bundle deploy -t dev \
  --var "model_version=18"

databricks bundle validate -t prod

databricks bundle deploy -t prod \
  --var "model_version=18"
```

The version number is fictional.

Production deployment should occur only after the applicable release gate.

## **27. Define a custom serving endpoint resource**

If the organization uses the MLflow pyfunc deployment route, a bundle can describe a serving endpoint.

```yaml
resources:
  model_serving_endpoints:
    mortgage_rag:
      name: mortgage-rag-${bundle.target}
      config:
        served_entities:
          - name: mortgage-rag-champion
            entity_name: ${var.model_name}
            entity_version: ${var.model_version}
            workload_size: Small
            scale_to_zero_enabled: false
```

This is a conceptual configuration fragment that must be validated against the current CLI resource schema and intended workload type.

For the new Agent Runtime path, Agent Bricks manages its agent app through the project's agent configuration and deployment tooling.

### **Avoid duplicate infrastructure ownership**

If Agent Bricks creates and manages an app, do not independently configure a second deployment mechanism to overwrite that same app without establishing a clear ownership model.

A clean design might use:

- Bundles for supporting Lakeflow jobs and other declared resources.
- Agent Bricks for agent-app deployment and managed bindings.
- A coordinated CI/CD pipeline for their ordering and compatibility.

The tools can coexist, but their resource ownership should not overlap accidentally.

# **Part IX — CI/CD: From Commit to Production**

```mermaid
flowchart TD
    subgraph S1["Stage 1: Build & Package"]
        CODE["Git Commit (Source + DDL)"] --> LOCK["Dependency Lock (uv.lock)"]
        LOCK --> MLMOD["MLflow Pyfunc / Agent Bricks Package"]
    end

    subgraph S2["Stage 2: Continuous Integration"]
        MLMOD --> UNIT["Unit & Contract Tests (pytest)"]
        UNIT --> SEC["Security & Token Linting"]
    end

    subgraph S3["Stage 3: Staging Evaluation"]
        SEC --> DEP_STG["Deploy to Staging Environment"]
        DEP_STG --> EVAL["MLflow genai.evaluate()<br/>(Correctness, Safety, Citations)"]
        EVAL --> GATE{"Automated Release Gate<br/>verify_release_gate()"}
    end

    subgraph S4["Stage 4: Production Promotion"]
        GATE -->|Pass| PROM["Reassign Champion Model Alias<br/>(Zero-Downtime Rollout)"]
        GATE -->|Fail| BLOCK["Halt Deployment & Alert"]
    end

    subgraph S5["Stage 5: Production Operations"]
        PROM --> IT["Inference Tables Logging"]
        IT --> LHM["Lakehouse Monitoring"]
        IT --> SAMPL["Safety Continuous Scorer (10%)"]
    end
```

## **28. Why continuous integration matters for GenAI**

A GenAI release can regress even when its Python code passes conventional unit tests.

A prompt change may alter exception coverage.

An embedding-model change may change retrieval ranking.

A new dependency may modify tool-call behavior.

A serving runtime may use different permissions from the developer's notebook.

Therefore, the release pipeline must validate both **software behavior and model/application quality**.

## **29. The complete release pipeline**

**1. Source control**

Reviewed code, prompts, configuration and lockfile

**2. Static and unit tests**

Schemas, authorization, calculations and deterministic logic

**3. Package build**

Create versioned application/model artifacts

**4. Governance checks**

Dependencies, signatures and resource inventory

**5. Offline evaluation**

Groundedness, source support, security and business cases

**6. Staging deployment**

Create or update approved nonproduction resources

**7. Integration tests**

Actual permitted model, AI Search and tool calls

**8. Performance testing**

Latency, concurrency, quotas and cost

**9. Release approval**

Required human/organizational authorization

**10. Controlled production rollout**

Canary, low-risk cohort or approved cutover

**11. Production verification**

Health, correctness, access and observability

**12. Promotion or rollback**

Record final outcome and compatible release

This is a proposed engineering process.

It does not imply any real approvals, test results, reviewers or deployment outcomes.

## **30. Unit tests: Protect deterministic invariants**

A unit test should verify correctness without calling a live LLM whenever possible.

For example:

```python
import pytest
from decimal import Decimal

def test_ltv_calculation():
    result = calculate_ltv(
        LTVInput(
            loan_amount=Decimal("600000"),
            property_value=Decimal("800000")
        )
    )
    assert result["ltv_percentage"] == "75.00"
    assert (
        result["approval_decision"]
        == "NOT_DETERMINED"
    )

def test_unauthorized_tool_is_denied():
    with pytest.raises(PermissionError):
        execute_allowed_tool(
            name="restricted_credit_lookup",
            arguments={},
            authorized_tools=frozenset({
                "calculate_ltv"
            })
        )
```

The functions are the tested implementations developed in Domain 3.

### **Why deterministic tests first?**

If the application accepts an unauthorized tool, the cause is a security implementation defect.

Changing the LLM prompt is not an adequate fix.

Similarly, financial arithmetic belongs to a trusted deterministic implementation rather than an LLM judge.

## **31. Evaluation gates**

Our application needs both generic and banking-specific evaluation.

### **Example MLflow evaluation**

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    Safety,
    RelevanceToQuery
)

def predict_fn(question: str) -> dict:
    response = authorized_test_rag(
        question=question
    )
    return {"response": response.answer}

results = mlflow.genai.evaluate(
    data=evaluation_cases,
    predict_fn=predict_fn,
    scorers=[
        Correctness(),
        Safety(),
        RelevanceToQuery()
    ]
)
```

`authorized_test_rag` and `evaluation_cases` are application components that must already exist. The evaluation must use reviewed synthetic or appropriately protected test data.

MLflow 3 provides the evaluation and monitoring facilities described in the current Databricks documentation. 

### **Generic scorers are not enough**

A banking release also needs targeted checks for:

| Requirement                | Example test                                |
| -------------------------- | ------------------------------------------- |
| Policy-version correctness | Correct source for historical as-of date    |
| Exception coverage         | Mandatory qualifications not omitted        |
| Numerical fidelity         | Exact percentages and limits retained       |
| Citation support           | Cited passage supports the claim            |
| Source authorization       | Unauthorized source never reaches the model |
| Tool authorization         | Unknown/restricted tool calls denied        |
| Abstention                 | No unsupported policy answer invented       |
| Workflow approval          | Consequential action cannot bypass review   |
| Recovery                   | No duplicate logical business submission    |

These checks should be treated as separate signals.

A high generic helpfulness score must not compensate for a failed authorization invariant.

## **32. Example release-gate decision logic**

Suppose the bank defines a *hypothetical* requirement:

```text
Grounded correctness ≥ 95%
Exception coverage ≥ 95%
p95 latency < 4,000 ms
Unauthorized tool executions = 0
```

A release check might use:

```python
def verify_release_gate(metrics: dict) -> None:
    required = {
        "grounded_correctness",
        "exception_coverage",
        "p95_latency_ms",
        "unauthorized_executions"
    }
    if not required.issubset(metrics):
        raise ValueError(
            "Missing required evaluation metrics"
        )
    if metrics["grounded_correctness"] < 0.95:
        raise RuntimeError(
            "Groundedness gate failed"
        )
    if metrics["exception_coverage"] < 0.95:
        raise RuntimeError(
            "Exception coverage gate failed"
        )
    if metrics["p95_latency_ms"] >= 4000:
        raise RuntimeError(
            "Latency gate failed"
        )
    if metrics["unauthorized_executions"] != 0:
        raise RuntimeError(
            "Security gate failed"
        )
```

This is intentionally simple.

A production gate also needs:

- Minimum evaluation sample sizes.
- Provenance and validity of measurements.
- Approved cohort definitions.
- Separate high-impact case handling.
- Explicit error and timeout policies.
- Record of the release authorization.

The code should not assume metrics are trustworthy merely because they appear in a JSON file.

## **33. CI/CD identity and secret management**

The deployment pipeline should authenticate to Databricks through a dedicated service principal.

The current Databricks documentation recommends **workload identity federation** for automated workloads where available.

For GitHub Actions, a short-lived OIDC token can be exchanged through the configured federation relationship rather than storing a long-lived Databricks token in repository secrets. 

### **Identity boundaries**

| Identity            | Allowed activity                                 |
| ------------------- | ------------------------------------------------ |
| CI tester           | Run tests and read approved development fixtures |
| Artifact publisher  | Log/register model versions                      |
| Staging deployer    | Create/update staging resources                  |
| Production deployer | Apply an approved production release             |
| Application service | Query operational resources                      |
| Employee            | Access permitted application functions           |

A production approval should not be represented by the LLM saying that the release looks good.

It is a controlled organizational decision.

## **34. GitHub Actions example**

A minimal integration workflow:

```yaml
name: Mortgage AI validation

on:
  pull_request:
  push:
    branches: [main]

jobs:
  validate:
    runs-on: ubuntu-latest
    permissions:
      contents: read
      id-token: write

    steps:
      - uses: actions/checkout@v4

      - name: Install Databricks CLI
        uses: databricks/setup-cli@v0.2

      - name: Validate bundle
        run: |
          databricks bundle validate -t dev
```

This assumes the project defines its development dependencies.

For a real pipeline, pin approved action revisions, lock dependencies and configure additional checks.

### **Release workflow**

A separate, approval-controlled job would then:

```mermaid
flowchart TD
    S1["Authenticate with workload federation"] --> S2["Validate Databricks configuration"]
    S2 --> S3["Register / pin release artifacts"]
    S3 --> S4["Deploy staging resources"]
    S4 --> S5["Run integration and evaluation"]
    S5 --> S6["Approve production promotion"]
    S6 --> S7["Deploy production"]
    S7 --> S8["Run smoke tests and monitor"]
```

Databricks' current CI/CD guidance supports integrating bundles and application deployments into external CI systems. 

# **Part X — Staging and Production Testing**

## **35. Testing must progress from isolated to realistic**

| Test level  | Main question                              | Requires Databricks services? |
| ----------- | ------------------------------------------ | ----------------------------- |
| Unit        | Is the deterministic code correct?         | Usually no                    |
| Contract    | Are request/output schemas stable?         | Usually no                    |
| Packaging   | Can the artifact be built and loaded?      | Sometimes                     |
| Integration | Can it access actual permitted resources?  | Yes                           |
| Security    | Are forbidden operations blocked?          | Some tests need real controls |
| End-to-end  | Does the complete request succeed?         | Yes                           |
| Performance | Does it meet latency and throughput goals? | Yes                           |
| Recovery    | Can it resume and reconcile failures?      | Yes                           |

A notebook demonstration that returns one plausible policy answer does not pass this entire test suite.

## **36. Staging environment strategy**

Staging should approximate production where it matters.

For example:

```text
Production:
    Approved policy index
    Production model service
    Governed UC functions
    Operational runtime identity

Staging / evaluation:
    Isolated evaluation index
    Evaluation candidate model
    Test functions
    Evaluation service identity
```

### **Why not use unrestricted production data for staging?**

Staging may have broader developer access and less restrictive operational procedures.

Use synthetic or explicitly authorized protected test datasets.

### **What must be equivalent?**

Aim to preserve:

- Request/response schema.
- Authorization mechanism.
- Tool contract.
- Relevant index metadata.
- Runtime dependency compatibility.
- Model API behavior.
- Error handling.

The datasets do not need to contain real customers to exercise these controls.

## **37. Integration smoke test**

A conceptual test could exercise the deployed agent through its supported invocation API.

For the Agent Bricks path, the SDK or authenticated CLI should submit a well-formed invocation using a synthetic session ID.

Then check:

```mermaid
flowchart TD
    R1["Authenticated request accepted"] --> R2["Expected source scope used"]
    R2 --> R3["Relevant synthetic evidence retrieved"]
    R3 --> R4["Model output parsed"]
    R4 --> R5["Citations resolved"]
    R5 --> R6["Response contract satisfied"]
```

### **Important test cases**

| Scenario                         | Expected behavior                    |
| -------------------------------- | ------------------------------------ |
| General policy question          | Grounded response                    |
| Missing approved source          | Controlled abstention                |
| Restricted-document request      | Denial                               |
| Invalid date                     | Schema validation failure            |
| Unknown tool call                | Denied                               |
| Model timeout                    | Controlled retry/failure             |
| Unsupported output schema        | No falsely successful response       |
| Policy source revoked            | Previously published source excluded |
| Reviewer resumes another session | Authorization denied                 |
| Repeated business submission     | No duplicate logical action          |

No outcome should be reported as passed unless the corresponding test was actually executed.

# **Part XI — Production Monitoring and SLOs**

## **38. Observe the whole application**

Our release should emit operational evidence at multiple layers.

**Application-level metrics**

Request success, authorization denials, full request latency, output validation and citation failures

**Model and tool metrics**

Foundation-model usage, input/output tokens, model latency, AI Search latency, tool failures and retry counts

**Data freshness metrics**

Approved source revisions, publication lag, index freshness, revoked source count and batch backlog

**Quality metrics**

Groundedness, exception coverage, numerical fidelity, abstention correctness and citation support

### **Why these must be separate**

An endpoint can have low error rates but poor retrieval relevance.

A model can generate accurate text but use an outdated policy.

A batch job can finish successfully yet leave a revoked document accessible.

Each failure requires a different investigation and recovery action.

## **39. MLflow tracing**

For a compatible Databricks OpenAI client:

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-ai-production"
)
mlflow.openai.autolog()
```

For LangChain or LangGraph:

```python
mlflow.langchain.autolog()
```

A typical execution trace may contain:

```mermaid
flowchart TD
    ROOT["mortgage_request"] --> V1["validate_request"]
    ROOT --> V2["authorize"]
    ROOT --> V3["retrieve_policy"]
    V3 --> V31["ai_search"]
    ROOT --> V4["calculate_ltv"]
    ROOT --> V5["construct_prompt"]
    ROOT --> V6["generate_answer"]
    V6 --> V61["foundation_model"]
    ROOT --> V7["validate_citations"]
    ROOT --> V8["finalize"]
```

### **Trace privacy**

Automatically captured prompts, evidence and tool arguments may contain sensitive information.

Production tracing should apply data minimization, access restrictions, appropriate retention and supported redaction controls.

A debugging trace is not automatically an authoritative business audit record.

## **40. MLflow production evaluation**

MLflow supports scheduled scorers that evaluate sampled production traces.

This provides a bridge between pre-release evaluation and live quality monitoring. 

A supported illustrative pattern:

```python
import mlflow
from mlflow.genai.scorers import (
    Safety,
    ScorerSamplingConfig
)

mlflow.set_experiment(
    "/Shared/mortgage-ai-production"
)

safety_scorer = Safety().register(
    name="mortgage_safety"
)
safety_scorer.start(
    sampling_config=ScorerSamplingConfig(
        sample_rate=0.10
    )
)
```

This configures a hypothetical 10% sampling rate.

It does not mean only 10% of requests receive authorization checks.

### **Critical separation**

Mandatory security enforcement runs synchronously.

Sampled quality monitoring runs to detect trends and regressions.

A sampled safety judge must never be the sole mechanism preventing an unauthorized customer-data disclosure.

## **41. Unity Gateway usage and inference tables**

The current Databricks Unity Gateway documentation describes:

- Usage records in `system.ai_gateway.usage`.
- Supported inference tables containing request/response logging.
- Managed model-service governance and operational metadata.

These mechanisms have different coverage and billing semantics. 

### **A key 2026 nuance**

Not all AI Functions are represented identically in the Unity Gateway usage table.

For example, the current usage-tracking documentation notes that some task-specific AI Functions count toward Gateway budgets but are not themselves recorded as individual rows in `system.ai_gateway.usage`.

Therefore, use the appropriate billing and service usage sources when constructing a complete cost report.

### **Why inference tables are not enough for audit**

Inference-table delivery can be delayed or incomplete for some errors.

Consequential banking decisions require their own authoritative audit records.

## **42. Production SLOs**

Suppose the organization adopts these fictional targets:

| Dimension                    | Illustrative objective                    |
| ---------------------------- | ----------------------------------------- |
| Availability                 | ≥99.9% over 30 days                       |
| End-to-end p95 latency       | Under 4 seconds                           |
| Structured response validity | ≥99.5%                                    |
| Grounded correctness         | ≥95% on reviewed cohort                   |
| Exception coverage           | ≥95% on applicable cases                  |
| Citation identity            | 100% for accepted answers                 |
| Unauthorized tool execution  | Zero successful violations                |
| Source eligibility           | Mandatory checks pass for every retrieval |

The numbers are examples, not approved banking requirements.

### **Error budget**

For a request-based 99.9% availability SLO:

\\[ \text{Allowed failure fraction}=0.001 \\]

If 100,000 requests are eligible during the period:

\\[ 100000\times0.001=100 \\]

The illustrative request-failure budget is 100.

This does not permit 100 unauthorized data disclosures.

Security invariants must be treated separately from ordinary availability error budgets.

## **43. Production alerting**

A useful operational alert should define:

| Attribute      | Example                                              |
| -------------- | ---------------------------------------------------- |
| Signal         | End-to-end p95 latency                               |
| Threshold      | Above approved limit                                 |
| Window         | Sustained 15-minute period                           |
| Minimum sample | Enough requests for meaningful estimate              |
| Scope          | Production release or cohort                         |
| Response       | Investigate traces, downstream services and capacity |

### **Other alert categories**

- AI Search source freshness exceeds allowed lag.
- Endpoint 5xx or 429 rate increases.
- Citation validator rejects accepted answers.
- Batch publication fails.
- Index synchronization falls behind.
- Model token cost exceeds approved limits.
- Unauthorized business action is observed.
- A canary shows a significant quality regression.

Security incidents may require immediate containment rather than waiting for a long statistical evaluation window.

# **Part XII — Rollout and Rollback**

## **44. Why canary or staged deployment matters**

Suppose the current release is v17.

A new release v18 changes:

```text
Prompt v5 → v6
Retrieval K=5 → K=8
Model endpoint A → B
Output schema v2 → v3
```

The new release may improve answer completeness but increase latency or break downstream integrations.

An approved canary can limit exposure while verifying real-world behavior.

### **Illustrative rollout**

Baseline

v17 100% · v18 0%

Small canary

v17 95% · v18 5%

Expanded canary

v17 75% · v18 25%

Promotion

v17 0% · v18 100%

Fictional rollout stages. Transitions must depend on actual acceptance results and approved policy, not automatically occur in this sequence.

### **Architectural nuance**

Databricks custom Model Serving supports served-entity traffic configuration for suitable endpoints. 

An Agent Runtime application may instead require a suitable application routing or separate-environment strategy.

Do not assume custom model-serving traffic-split settings apply unchanged to every Agent Bricks deployment.

## **45. Shadow testing**

In shadow testing, a candidate receives representative requests but its results are not used as the employee's authoritative answer.

This is useful for evaluating:

- Quality changes.
- Latency.
- Model usage.
- Error behavior.
- Tool-call proposals.

### **Critical banking safeguard**

A shadow agent must not execute consequential business actions.

Use read-only tools, synthetic destinations, or a controlled simulation.

Otherwise, one employee request could produce duplicate submissions from both primary and shadow systems.

## **46. Complete rollback strategy**

Suppose release v18 fails the exception-coverage gate after the canary begins.

A rollback needs to restore compatible application state.

| Component         | Rollback consideration                 |
| ----------------- | -------------------------------------- |
| Agent application | Previous tested code revision          |
| Prompt            | Compatible prompt revision             |
| Foundation model  | Supported previous model configuration |
| AI Search         | Compatible source and index revision   |
| UC functions      | Matching signatures and permissions    |
| Output schema     | Client compatibility                   |
| Session state     | Ability to handle existing sessions    |
| Batch enrichment  | Published data compatibility           |
| Resource identity | Previous grants remain valid           |
| Monitoring        | Continue capturing rollback outcomes   |

### **Important distinction**

A model rollback does not necessarily restore previous data.

If the policy index changed independently, the older application may still see a different corpus.

The recovery plan must cover the whole dependency graph.

## **47. Data rollback versus application rollback**

Consider a policy publication error.

A revoked document was accidentally reintroduced into the online search corpus.

Rolling back the model from v18 to v17 does not solve the source eligibility problem.

The recovery procedure must correct or withdraw the affected source records and verify the index no longer exposes them.

### **Root-cause principle**

**Rollback the component that failed, while preserving compatibility with the rest of the system.**

A model issue and a data publication issue require different remedies.

# **Part XIII — End-to-End Failure Recovery**

## **48. Failure scenarios and safe recovery**

| Failure                                     | Unsafe reaction                     | Safer response                                                          |
| ------------------------------------------- | ----------------------------------- | ----------------------------------------------------------------------- |
| Model API timeout                           | Retry indefinitely                  | Bounded retry with deadline                                             |
| Invalid request schema                      | Retry same request                  | Reject and correct input                                                |
| Restricted AI Search document retrieved     | Ask model not to disclose it        | Fix retrieval authorization and contain exposure                        |
| Outdated policy cited                       | Switch to a larger model            | Repair source applicability/index freshness                             |
| Model returns invalid JSON                  | Accept partial result               | Reject or use controlled schema-repair path                             |
| Streaming workflow crashes                  | Assume side effects did not happen  | Check checkpoint and transactional outcome                              |
| Approval submission times out               | Submit a new request ID             | Reconcile original idempotency key                                      |
| Batch inference succeeds, publication fails | Repeat every inference call         | Reuse staged results and retry publication                              |
| New deployment breaks tool calls            | Grant broad privileges              | Diagnose exact missing resource/permission                              |
| Model response quality regresses            | Ignore because HTTP 200             | Investigate quality and roll back if required                           |
| Trace leaks customer data                   | Delete the entire monitoring system | Contain, restrict access, remediate capture and follow incident process |

### **The three recovery questions**

For any failure, determine:

**What completed?** The actual external model, tool or business operation.

**What was recorded?** The latest durable state, checkpoint and log.

**What can safely be repeated?** Only operations whose retry semantics and authorization are understood.

This is more reliable than blindly rerunning an entire job or graph.

# **Part XIV — Final Production-Readiness Review**

## **49. Complete release checklist**

**Domain 4 production-readiness tracker**

0/16

Application architecture

Online agent and offline pipelines have explicit responsibilities

Contracts

Request, response, tool and state schemas are versioned

Packaging

Code, dependencies and configuration are reproducible

Model governance

MLflow/UC model versions are pinned where applicable

Data governance

Source eligibility, history and revocation are enforced

Runtime identity

Deployment and operational principals have approved grants

End-user authorization

Employee-specific source and tool access is enforced

Inference configuration

Endpoint/API settings are tested and compatible

Orchestration

Graph routing, interrupts and resumption are tested

Batch processing

Incremental changes, error staging and MERGE are tested

Quality

Groundedness, citations, exceptions and abstention meet criteria

Security

Negative access and prompt-injection execution tests pass

Observability

Traces, metrics and monitoring protect sensitive data

Operational SLOs

Latency, availability, freshness and cost objectives are measured

Release safety

Staging, smoke tests, canary and rollback are demonstrated

Audit and recovery

Consequential operations have durable audit and idempotency

Study and planning tracker only; checked items do not constitute production certification.Reset

The checklist reflects the architecture developed throughout Domain 4.

A production release should contain actual test results and authorized decisions, not merely checked labels.

# **Part XV — Architectural Trade-offs**

## **50. Choosing the right technology for each responsibility**

| Requirement                                    | Appropriate Databricks starting point |
| ---------------------------------------------- | ------------------------------------- |
| Log a Python inference artifact                | MLflow pyfunc                         |
| Represent a conversation-oriented MLflow model | `ResponsesAgent`                      |
| Register a governed model version              | Models in Unity Catalog               |
| Serve custom MLflow prediction                 | Model Serving                         |
| Call a managed foundation model                | Foundation Model APIs                 |
| Host a new tool-enabled/stateful agent         | Agent Bricks / Agent Runtime          |
| Retrieve approved policy passages              | AI Search                             |
| Execute a deterministic governed function      | Unity Catalog functions               |
| Process large datasets with model inference    | SQL/PySpark `ai_query`                |
| Persist validated results                      | Delta Lake                            |
| Process source changes                         | Delta CDF and incremental logic       |
| Schedule dependent workloads                   | Lakeflow Jobs                         |
| Manage supporting infrastructure as code       | Declarative Automation Bundles        |
| Trace model and tool execution                 | MLflow Tracing                        |
| Evaluate release candidates                    | MLflow GenAI Evaluation               |
| Monitor sampled production quality             | MLflow scheduled scorers              |
| Analyze supported inference usage              | Unity Gateway usage/inference tables  |

### **Optimization hierarchy**

A well-designed production application generally optimizes in this order:

1. **Correctness and authorization:** Ensure the system is allowed to do the requested work and handles required evidence properly.
2. **Reliability:** Make failure, recovery and publication behavior explicit.
3. **Quality:** Improve retrieval, grounding, structured output and model selection.
4. **Performance:** Locate actual latency and throughput bottlenecks.
5. **Cost:** Eliminate unnecessary inference, overprovisioning, retries and redundant operations.

Cost optimization should never bypass the security and business guarantees established earlier.

# **Part XVI — Certification Exam Reasoning**

## **51. Map requirements to architecture**

| Exam scenario                                     | Correct reasoning                                                |
| ------------------------------------------------- | ---------------------------------------------------------------- |
| Notebook application needs a production artifact  | Package with a supported MLflow or app workflow                  |
| Custom pyfunc model needs governance              | Register a model version in Unity Catalog                        |
| Registered model cannot be queried                | Deploy it to a compatible serving endpoint                       |
| New stateful agent needs production hosting       | Consider Agent Bricks / Agent Runtime                            |
| Need exact release reproducibility                | Record immutable versions and external resource revisions        |
| Need multiple deployment environments             | Use governed configuration and appropriate bundle targets        |
| Endpoint caller lacks access                      | Investigate endpoint ACLs                                        |
| Application can invoke endpoint but not AI Search | Investigate runtime resource grants                              |
| Model attempts restricted SQL                     | Enforce a trusted tool policy gate                               |
| Batch inference needs scalable processing         | Use supported SQL/PySpark inference                              |
| New policies must be processed incrementally      | Change detection, CDF and revision-aware processing              |
| Spark batch crashes after model calls             | Reconcile durable inference results and retry publication safely |
| Agent crashes after business action               | Check idempotency and authoritative transaction outcome          |
| A new release is semantically worse               | Use evaluation and controlled rollback                           |
| Endpoint healthy but model answers wrong          | Inspect retrieval, context, generator and validation             |
| Need production quality monitoring                | MLflow traces plus evaluation scorers                            |
| Need model service usage information              | Unity Gateway usage                                              |
| Sensitive data appears in logs                    | Apply privacy controls and incident response                     |
| Need a repeatable deployment process              | CI/CD with stable identity and declarative resources             |

## **52. High-value exam traps**

**Trap 1 — Registering a model automatically deploys it.** Incorrect. Registry operations and serving operations are separate.

**Trap 2 — Agent Runtime always requires logging the agent as a pyfunc model.** Incorrect. Current Agent Bricks supports app-based agent deployment.

**Trap 3 — A model signature proves the answer is correct.** Incorrect. It defines an inference contract.

**Trap 4 — An endpoint permission grants all source-data entitlements.** Incorrect. Runtime and end-user authorization remain separate.

**Trap 5 — A service principal should have broad admin privileges so deployment never fails.** Incorrect. Use least privilege and explicit dependency grants.

**Trap 6 — Declarative Automation Bundles guarantee the application's business behavior.** Incorrect. They manage supported resources; tests and evaluations still matter.

**Trap 7 — LangGraph checkpointing guarantees exactly-once external actions.** Incorrect. Use idempotency and outcome reconciliation.

**Trap 8 — Delta **`MERGE`** guarantees an LLM was called once.** Incorrect. It constrains publication, not all upstream execution.

**Trap 9 — A successful batch job proves every generated result is valid.** Incorrect. Semantic validation and quality checks are separate.

**Trap 10 — A higher model benchmark score guarantees better banking results.** Incorrect. Use task-specific evaluation.

**Trap 11 — MLflow traces and inference tables are complete business audit logs.** Incorrect. They serve diagnostic and monitoring purposes with different coverage.

**Trap 12 — A canary release is safe merely because traffic is small.** Incorrect. Authorization and critical invariants must pass before exposure.

**Trap 13 — Rolling back the model always restores the old application.** Incorrect. Prompts, tools, indexes and dependencies also affect behavior.

**Trap 14 — Raising endpoint CPU always reduces RAG latency.** Incorrect. Retrieval and remote model services may be the bottleneck.

**Trap 15 — Passing every technical test means the bank has approved production use.** Incorrect. Organizational release authorization remains separate.

## **53. Consolidated certification reasoning framework**

When examining a Databricks GenAI deployment scenario, follow the system lifecycle.

**What is the artifact?**

Model package, foundation model, agent application, or data pipeline

**Where is it governed?**

Unity Catalog, MLflow, approved source data

**Where does it run?**

Model Serving, Agent Runtime, Spark or Lakeflow

**How is it invoked?**

REST, SDK, agent invocation, ai_query

**Who is authorized?**

Caller, service identity and downstream resource rights

**How is correctness verified?**

Schema, retrieval, groundedness and business invariants

**How are failures recovered?**

Retries, checkpoints, staging, idempotency and reconciliation

**How is it monitored?**

Traces, evaluations, endpoint metrics, usage and alerts

**How is it released safely?**

Versioned artifacts, CI/CD, staged deployment and rollback

If you identify which lifecycle boundary is responsible for a failure, the correct architectural solution becomes much easier to select.

# **Part XVII — Official Documentation**

[Official Generative AI Engineer Associate Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Application assembly, deployment, serving and certification objectives

[Manage Model Lifecycle in Unity Catalog](https://docs.databricks.com/aws/en/machine-learning/manage-model-lifecycle/?utm_source=chatgpt.com)Model versions, aliases, registration and governance

[Create Custom Model Serving Endpoints](https://docs.databricks.com/aws/en/machine-learning/model-serving/create-manage-serving-endpoints?utm_source=chatgpt.com)Serving configuration, model versions, resource access and operations

[Deploy Agents on Databricks](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)Agent Bricks, Agent Runtime and managed resource bindings

[Agent Bricks Quickstart](https://docs.databricks.com/aws/en/agents/quickstart?utm_source=chatgpt.com)Scaffolding, development and deployment commands

[Declarative Automation Bundles](https://docs.databricks.com/aws/en/dev-tools/bundles?utm_source=chatgpt.com)Infrastructure-as-code and supported Databricks resource definitions

[Workload Identity Federation for CI/CD](https://docs.databricks.com/aws/en/dev-tools/auth/oauth-federation-provider?utm_source=chatgpt.com)Secure, short-lived authentication for automated deployments

[MLflow Production Monitoring](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/production-monitoring?utm_source=chatgpt.com)Scheduled quality scorers and production trace evaluation

[Unity Gateway Usage Tracking](https://docs.databricks.com/aws/en/ai-gateway/usage-tracking?trk=article-ssr-frontend-pulse_little-text-block\&utm_source=chatgpt.com)Supported model and tool usage, tokens and cost-related data

## **54. Domain 4 — Final key takeaways**

The most important principles across our six lessons are:

- **Package and register artifacts explicitly, but recognize that deployment and runtime permissions are separate.**
- Choose Model Serving for suitable custom prediction models and Agent Runtime for new multi-step agent applications.
- Use Unity Catalog to govern model and data resources, with appropriate operational identities and privileges.
- Use `ai_query`, Spark, Delta Lake and Lakeflow for scalable offline processing.
- Preserve source versions, prompt revisions, tool contracts and dependency identities in release metadata.
- Treat checkpoint recovery, inference retries and transactional side effects as distinct problems.
- Validate model-generated outputs before downstream publication or business action.
- Combine MLflow tracing and evaluation with endpoint metrics, source freshness, alerts and operational SLOs.
- Use CI/CD, staging, controlled release and compatible rollback to reduce deployment risk.
- **A production-ready GenAI application is a governed and recoverable system—not simply a deployed model endpoint.**
