# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.3: Unity Catalog Model Governance, Resource Dependencies, and Deployment Security**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles → governed model lifecycle → secure banking deployment → CI/CD → exam reasoning. No knowledge checks.

## **1. Why this lesson matters**

In Lesson 4.1, we packaged our fictional Enterprise Mortgage Policy Assistant as an MLflow model and explored Agent Runtime.

In Lesson 4.2, we configured serving endpoints, invoked inference APIs, planned capacity, and studied safe deployment.

We now address a deeper production question:

**How do we know exactly which application version is deployed, which resources it depends on, which identities may use those resources, and whether a release can be reproduced and audited?**

This is where Unity Catalog, MLflow Model Registry, service principals, endpoint permissions, deployment automation and governance come together.

The official Databricks Generative AI Engineer Associate exam guide covers managing a GenAI application's lifecycle, registering models, configuring serving resource access and deploying solutions through Databricks services.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



Our architectural principle for this lesson is:

**A model artifact is not a security boundary, a registry alias is not a deployment, and permission to invoke an endpoint is not permission to see every underlying source.**

## **2. The model lifecycle we will build**

Our synthetic banking application uses:

- An MLflow-packaged mortgage RAG service.
- A Unity Catalog registered model.
- An AI Search policy index.
- A foundation-model inference endpoint.
- A Unity Catalog LTV-calculation function.
- A custom Model Serving endpoint or Agent Runtime.
- MLflow traces and a reviewed evaluation dataset.

**Source code and configuration**

Prompts · Retrieval · Tools · Validators

**MLflow model artifact**

Code · Dependencies · Signature · Metadata

**Unity Catalog model registry**

Governed versions · Access · Aliases · Lineage

**Deployment configuration**

Exact version · Runtime · External resources

**Serving or Agent Runtime**

Authenticated endpoint · Application identity

**Runtime dependency access**

AI Search · Model APIs · UC functions · Stores

**Observability and release controls**

MLflow · Audit · Promotion · Rollback

Everything below uses fictional banking data and proposed resource names. No model registration, permission grant or deployment has been performed in a workspace.

# **Part I — Unity Catalog from First Principles**

## **3. What does governance mean?**

Model governance is the set of controls that determines:

- Who can create, modify, read or deploy a model.
- Which exact artifact a version represents.
- Where it came from.
- Which dependencies it requires.
- Whether it meets the applicable quality and compliance criteria.
- How it is promoted, retired or recovered.

Governance is not simply storing a model in one shared location.

A complete model-management design must connect **identity, provenance, artifact identity, permissions and operational decisions**.

## **4. Unity Catalog namespaces**

Unity Catalog uses a three-level namespace for many governed objects:

\\[ \text{catalog.schema.object} \\]

Examples:

| Object               | Qualified name                       |
| -------------------- | ------------------------------------ |
| Registered model     | `banking.serving.mortgage_rag_model` |
| Source Delta table   | `banking.prepared.policy_chunks`     |
| Calculation function | `banking.tools.calculate_ltv`        |
| Evaluation table     | `banking.evaluation.rag_cases`       |
| Policy source volume | `banking.raw.policy_files`           |

The three-level naming convention reduces ambiguity.

For instance, two schemas may each contain a model called `mortgage_rag_model`, but those are different registered models.

### **Catalog versus schema versus model**

**Catalog:** A high-level organizational or governance boundary.

**Schema:** A logical namespace within a catalog.

**Model:** The governed registered object containing model versions.

A registry model is not merely a string naming a Python variable.

It is a Unity Catalog securable with its own identity, permissions and metadata.

Databricks describes Models in Unity Catalog as an MLflow Model Registry integrated with centralized access control, lineage, auditing and discovery.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **5. Model Registry versus endpoint**

This is one of the most important distinctions in Domain 4.

| Registered model                        | Serving endpoint                               |
| --------------------------------------- | ---------------------------------------------- |
| Stores and governs model versions       | Provides live inference                        |
| Has a Unity Catalog qualified name      | Has an endpoint name and URL                   |
| Has model-level privileges              | Has endpoint ACLs                              |
| Can contain many versions               | References selected serving versions           |
| Supports aliases and metadata           | Supports routing and operational configuration |
| Does not automatically process requests | Executes deployed application/model requests   |

A registered model can exist without an endpoint.

An endpoint can continue serving an older version while a newer model version is registered.

### **Banking example**

```
banking.serving.mortgage_rag_model
├── Version 12 — existing production release
├── Version 13 — tested candidate
└── Version 14 — experimental build

Endpoint: mortgage-rag-prod
└── Served entity: Version 12
```

Publishing version 13 does not automatically change which version the endpoint serves.

This separation allows release approval and deployment to be controlled independently.

# **Part II — Registered Model Lifecycle**

## **6. The major lifecycle stages**

1

**Develop**

Implement and test the application/model

2

**Log**

Create a versioned MLflow artifact

3

**Register**

Create a governed Unity Catalog model version

4

**Evaluate**

Measure quality, security, performance and compatibility

5

**Approve**

Record the required release authorization

6

**Promote**

Select the version intended for a target environment

7

**Deploy**

Update the serving configuration

8

**Monitor**

Track behavior and regressions

9

**Retire**

Remove from active use according to retention policy

These are proposed engineering lifecycle stages, not a fixed set of official Unity Catalog model states.

In particular, **approval is an organizational workflow**. Unity Catalog aliases do not automatically establish that all governance approvals occurred.

## **7. Register an MLflow model in Unity Catalog**

Consider the already-tested pyfunc artifact from Lesson 4.1.

Set the MLflow registry:

```
import mlflowmlflow.set_tracking_uri("databricks")mlflow.set_registry_uri("databricks-uc")MODEL_NAME = (    "banking.serving.mortgage_rag_model")
```

If the model was logged under an MLflow URI, register it:

```
model_uri = "models:/REPLACE_WITH_LOGGED_MODEL_ID"registered = mlflow.register_model(    model_uri=model_uri,    name=MODEL_NAME)print("Registered version:", registered.version)
```

Here `model_uri` is an illustrative placeholder; use the actual model URI returned by logging. In MLflow 3 this may be an MLflow model ID URI, while older workflows frequently use `runs:/...`.

The registration creates a new version of the target registered model.

### **Required privileges**

For a new registered model, the publishing identity generally needs `USE CATALOG`, `USE SCHEMA`, and `CREATE MODEL` on the target schema.

For adding a version to an existing model, Databricks documents model ownership or `CREATE MODEL VERSION`, plus applicable parent usage privileges.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **8. Model signatures**

The model signature specifies the accepted input and output types.

For our read-only RAG predictor:

```
Input:
    question: string
    product_type: string
    as_of_date: string

Output:
    status: string
    answer: string
    citations_json: string
```

MLflow provides signature inference:

```
import pandas as pdfrom mlflow.models import infer_signaturesample_input = pd.DataFrame([{    "question": "What is the policy?",    "product_type": "HOME_LOAN",    "as_of_date": "2026-11-18"}])sample_output = pd.DataFrame([{    "status": "INSUFFICIENT_EVIDENCE",    "answer": "No applicable evidence supplied.",    "citations_json": "[]"}])signature = infer_signature(    sample_input,    sample_output)
```

The sample output is an example of the schema, not a result from an executed model.

Databricks requires signatures for new model versions in Unity Catalog.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **What a signature does not guarantee**

A signature may accept a string for `as_of_date`, but it does not establish that the date is valid or that the requested historical policy is available.

That still belongs to Pydantic and trusted business validation.

Likewise, the signature cannot prove that a cited banking policy actually supports a generated statement.

# **Part III — Model Versions, Aliases, and Promotion**

## **9. Model versions are immutable release candidates**

A Unity Catalog model can contain multiple versions:

```
banking.serving.mortgage_rag_model
├── Version 12 — currently deployed
├── Version 13 — evaluation candidate
└── Version 14 — development candidate
```

Each registered version identifies a specific model artifact.

The version should carry enough metadata to explain its construction and evaluation.

For our RAG application, that includes more than the language-model name.

A useful release manifest might record:

```

{
  "application_revision": "git:example-commit-a1b2c3",
  "registered_model": "banking.serving.mortgage_rag_model",
  "registered_version": "13",
  "prompt_revision": "mortgage-rag-v5",
  "index_name": "banking.serving.policy_search_index",
  "retrieval_configuration": "hybrid-top8",
  "output_schema_revision": "policy-answer-v2",
  "dependency_lock_revision": "lock-example-7",
  "evaluation_dataset_revision": "mortgage-eval-v4"
}

```

This is a proposed manifest, not a published artifact.

### **Why record these details?**

If version 13 begins omitting policy exceptions, we need to determine whether the problem came from the model, prompt, index revision, retrieval configuration or schema.

A single label such as “production model” provides insufficient diagnostic information.

## **10. What is a model alias?**

An alias is a **mutable reference to a registered model version**.

For example:

```
Champion → Version 12
Candidate → Version 13
```

After release approval:

```
Champion → Version 13
```

The model versions remain distinct; only the alias mapping changes.

Databricks recommends using Unity Catalog namespaces to represent environments and aliases to indicate which versions are selected for deployment. The older workspace registry's fixed stages have been replaced by flexible aliases and tags.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Alias versus version**

| Model version                    | Model alias                |
| -------------------------------- | -------------------------- |
| Identifies a particular artifact | Points to a version        |
| Immutable release reference      | Mutable pointer            |
| Good for exact reproducibility   | Good for lifecycle routing |
| Example: `/13`                   | Example: `@Champion`       |

### **Alias versus serving traffic**

Updating `Champion` does not necessarily update a running Model Serving endpoint that is explicitly configured for version 12.

**Registry promotion and deployment promotion are separate.**

## **11. Create and update aliases using MLflow**

```
import mlflowfrom mlflow import MlflowClientmlflow.set_registry_uri("databricks-uc")client = MlflowClient()MODEL_NAME = (    "banking.serving.mortgage_rag_model")# Only after the version passes the required# evaluation and release authorization:client.set_registered_model_alias(    name=MODEL_NAME,    alias="Candidate",    version="13")
```

After production approval, the authorized release process could move an alias:

```
client.set_registered_model_alias(    name=MODEL_NAME,    alias="Champion",    version="13")
```

Retrieve the resolved version:

```
version = client.get_model_version_by_alias(    name=MODEL_NAME,    alias="Champion")print(version.version)
```

### **Permissions**

Databricks currently requires ownership of the registered model, along with applicable catalog and schema usage privileges, to manage its aliases.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Release design**

A CI job may create a `Candidate` alias.

A more privileged, approval-gated promotion step may update `Champion`.

The model should not be allowed to change its own alias through an arbitrary tool call.

## **12. Why use namespaces for environments?**

Consider two approaches.

### **Option A — One shared model name**

```
banking.serving.mortgage_rag_model
```

with aliases:

```
Development
Candidate
Champion
```

This provides simple lifecycle pointers but may require careful control when multiple teams and environments share the same object.

### **Option B — Environment-separated catalogs**

```
banking_dev.serving.mortgage_rag_model
banking_stage.serving.mortgage_rag_model
banking_prod.serving.mortgage_rag_model
```

This can establish clearer access, ownership and operational separation.

### **Architectural trade-off**

| Shared model registry                    | Environment-separated catalogs                      |
| ---------------------------------------- | --------------------------------------------------- |
| Easier centralized version discovery     | Stronger logical environment separation             |
| Fewer registered model objects           | Separate grants and lifecycle controls              |
| Promotion often involves alias changes   | Promotion may involve copying/registering artifacts |
| Risk of accidental cross-environment use | More operational management                         |

For a banking application with strict production separation, environment-specific catalogs or equivalent isolation are often appropriate.

However, isolation requirements should determine the design. Separate catalog names alone do not prove that compute, credentials, networking or data are isolated.

# **Part IV — MLflow Lineage and Reproducibility**

## **13. What is model lineage?**

Lineage answers:

> Where did this deployed model come from, and what influenced its behavior?

For a traditional trained model, lineage may include:

```
Training dataset
   ↓
Training code
   ↓
Parameters and metrics
   ↓
Model artifact
   ↓
Registered version
```

For our RAG application, the meaningful chain is broader:

**Application source and tests**

Git revision · Package lock · Build metadata

**MLflow artifact and registered version**

Model signature · Prompts · Configuration

**External resources**

AI Search index · UC functions · LLM endpoints

**Deployment**

Serving identity · Exact version · Resource bindings

**Observed behavior**

Traces · Evaluation · Inference metrics

Databricks Models in Unity Catalog integrates with MLflow metadata and lineage, but **not every external RAG dependency is automatically captured** merely because the application is registered.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



For reproducibility, explicitly record model-service configuration, prompt revision, search-index identity and the source-data revision.

## **14. Log meaningful metadata**

For example, during the model build:

```
import mlflowrelease_metadata = {    "application_revision": "a1b2c3",    "prompt_revision": "mortgage-rag-v5",    "retrieval_mode": "HYBRID",    "retrieval_k": 8,    "schema_revision": "policy-answer-v2",    "index_name": (        "banking.serving.policy_search_index"    )}with mlflow.start_run(    run_name="mortgage-rag-candidate"):    mlflow.log_params(release_metadata)    # The full build would log the actual    # tested MLflow model artifact here.
```

This demonstrates experiment tracking.

For MLflow 3, model-level metadata and metrics can also be associated directly with logged models; choose the supported interface that keeps the recorded evaluation attached to the actual candidate artifact.

### **What should not go in metadata?**

Avoid recording:

- Access tokens.
- Private keys.
- Unnecessary customer identifiers.
- Confidential source passages without a justified retention policy.
- Raw credentials for external model providers.

MLflow metadata is not an appropriate secret store.

## **15. Lineage versus reproducibility**

These are related but different.

**Lineage:** Explains origins and relationships.

**Reproducibility:** Allows an engineer to reconstruct the same relevant execution configuration and evaluate its behavior.

A trace showing that an agent queried `policy_search_index` provides useful lineage.

But if the index was rebuilt yesterday and its contents changed, rerunning the same request may produce a different result.

### **To improve reproducibility**

Record:

```
registered_model_version
prompt_revision
foundation_model_service_and_version
embedding_model_revision
source_table_revision
index_configuration
index_sync_checkpoint_or_revision
tool_function_versions
dependency_lock
serving_configuration
```

Where exact index snapshot semantics are not supported, record sufficient source-table and synchronization metadata and explicitly acknowledge the limitation.

Reproducibility for a remote model is not always bit-for-bit deterministic even with identical inputs and low sampling variability.

# **Part V — Permissions as Separate Boundaries**

## **16. Four identities or roles in a deployment**

A production application often involves four distinct principals.

| Principal       | Responsibility           | Typical permissions                |
| --------------- | ------------------------ | ---------------------------------- |
| Developer       | Build and test           | Development resources              |
| CI/CD publisher | Register and deploy      | Controlled release privileges      |
| Serving runtime | Call external services   | Least-privilege operational access |
| Employee        | Ask authorized questions | End-user business entitlements     |

The same human identity should not automatically perform all four roles.

### **Why separation matters**

A developer may need permission to experiment with prompts but not to alter production serving traffic.

A CI/CD principal may need to update the serving configuration but not access unrelated banking records.

An employee may query the application but not register models or change service permissions.

This is a practical application of least privilege and separation of duties.

## **17. Unity Catalog model privileges**

For the registered model:

```
banking.serving.mortgage_rag_model
```

the relevant privileges depend on the operation.

| Action              | Key privileges                                     |
| ------------------- | -------------------------------------------------- |
| Create new model    | `USE CATALOG`, `USE SCHEMA`, `CREATE MODEL`        |
| Publish new version | Owner or `CREATE MODEL VERSION`, plus parent usage |
| Load/use model      | `EXECUTE` plus parent usage                        |
| Manage alias        | Model owner plus parent usage                      |
| Apply tags          | Model owner or `APPLY TAG`, as documented          |

These privilege distinctions are documented in the current Models in Unity Catalog guide.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example SQL grants**

An administrator might grant model access to a controlled serving identity:

```

GRANT USE CATALOG
ON CATALOG banking
TO `mortgage_model_serving`;

GRANT USE SCHEMA
ON SCHEMA banking.serving
TO `mortgage_model_serving`;

GRANT EXECUTE
ON MODEL banking.serving.mortgage_rag_model
TO `mortgage_model_serving`;

```

This assumes a model-serving identity and object already exist.

The exact principal that requires these permissions depends on which serving architecture is selected.

## **18. Serving endpoint ACLs**

A serving endpoint has a different permission model from the registered model.

For example:

```
Endpoint: mortgage-rag-prod
```

Databricks serving endpoint ACLs include:

| ACL          | Typical capability                            |
| ------------ | --------------------------------------------- |
| `CAN VIEW`   | View permitted endpoint information           |
| `CAN QUERY`  | Invoke the endpoint                           |
| `CAN MANAGE` | Manage endpoint configuration and permissions |

The exact inherited capabilities and account administration behavior follow the current Databricks endpoint ACL model.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Critical distinction**

An employee may have `CAN QUERY` on the endpoint but no `EXECUTE` privilege on the underlying registered model.

Whether that is acceptable depends on the endpoint's execution identity and intended serving design.

The endpoint must still enforce authorized access to the underlying banking data.

**Endpoint invocation permission does not establish document-level entitlement.**

## **19. A crucial November 2026 Model Serving detail**

Current Databricks custom Model Serving documentation states that an endpoint records its **creator identity**, usually a service principal, and uses that identity to access Unity Catalog resources on behalf of the endpoint.

This recorded creator identity **cannot be changed after endpoint creation**. Model-serving updates revalidate its required workspace membership and privileges. If that identity is removed or loses necessary grants, updates can fail even when the operator performing the update has sufficient permissions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why this matters operationally**

Imagine:

```
Endpoint created by:
  developer@example.com

Months later:
  Developer leaves organization
```

The endpoint may encounter permission or update problems because its recorded creator identity is no longer valid.

### **Better design**

Create production endpoints through a stable, approved service principal.

Do not build long-lived production infrastructure whose essential ownership depends on a personal employee identity.

This is a stronger design than merely granting `CAN MANAGE` to another operator afterward.

# **Part VI — Resource Dependencies and Permission Propagation**

## **20. An agent is a dependency graph**

Our banking RAG application might appear to depend on only one registered MLflow model.

In reality:

**Mortgage RAG application**

**AI Search index**

Approved policy passages

**Foundation Model API**

Grounded generation

**UC functions**

Calculation and lookup

**MLflow**

Traces and evaluations

**Additional transitive dependencies**

Source tables · SQL warehouses · Secret scopes · Stores

A registered model only packages part of this graph.

External resources require their own access management.

## **21. Direct versus transitive dependencies**

**Direct dependency:** The application explicitly calls the resource.

Example:

```
Application → banking.tools.calculate_ltv
```

**Transitive dependency:** That resource itself requires another resource.

Example:

```
Application
    ↓
banking.tools.get_monthly_application_count
    ↓
banking.analytics.approved_monthly_summary
```

The application may have permission to execute the function while an underlying operation still fails because of its security mode and source privileges.

Databricks explicitly documents that resource grants for Model Serving and Agent Bricks can include function dependencies, and some transitive grants require additional attention.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Why this matters**

A deployment can pass package validation and still fail its first real inference because a transitive dependency is not accessible.

The appropriate test is not simply:

> Can the runtime import the SDK?

It is:

> Can the runtime, under its actual identity, perform every required authorized operation?

## **22. Dependency inventory for our banking agent**

| Resource                  | Needed by              | Access to verify                              |
| ------------------------- | ---------------------- | --------------------------------------------- |
| Registered MLflow model   | Custom Model Serving   | Model `EXECUTE` and parent usage              |
| AI Search endpoint/index  | Retriever              | Applicable query permissions                  |
| Foundation Model endpoint | Generator              | Endpoint `CAN QUERY` or supported equivalent  |
| UC calculation function   | Tool executor          | Function `EXECUTE` and parent usage           |
| Reporting table           | Governed lookup        | Appropriate table access under execution mode |
| MLflow experiment         | Tracing                | Appropriate experiment write/log permissions  |
| Session store             | Stateful agent         | Store read/write permissions                  |
| Secrets/resource bindings | Runtime initialization | Required secret or resource access            |
| Approval backend          | Consequential workflow | Authenticated, narrowly scoped API permission |

This is an engineering inventory, not a blanket grant prescription.

Each row should be evaluated separately for the exact execution identity and platform service.

### **Principle**

**Dependency declaration answers what is needed. Permission grants answer who may access it. Neither replaces the other.**

## **23. The current Agent Bricks permission behavior**

For new agent applications, Databricks recommends Agent Runtime on Databricks Apps.

During deployment, Agent Bricks can provision declared memory/session resources and grant the app's service principal access to directly declared resources in `agent.toml`.

However, the documentation explicitly states that **indirect resources are not automatically granted**. If a function or Genie integration relies on additional protected objects, the service principal may require appropriate extra permissions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example**

```
Agent declares:
  banking.tools.get_monthly_application_count

Function accesses:
  banking.analytics.approved_monthly_summary
```

The agent deployment may recognize the function binding.

That does not imply every underlying reporting-table privilege has been provisioned automatically.

The correct grants depend on the function's security/execution semantics and the overall application identity model.

### **Operational advantage**

Current Agent Bricks deployment checks necessary declared grants before uploading application code. If it cannot apply a required grant, it can stop deployment and keep the existing deployment running.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This is helpful, but it does not eliminate the need for integration tests covering undisclosed or indirect dependencies.

# **Part VII — App Identity versus User Identity**

## **24. Databricks Apps permissions**

Databricks Apps distinguish access to the application from access to its underlying resources.

For app access:

- `CAN USE` allows an authorized user to interact with the app.
- `CAN MANAGE` allows administration.

But these app-level permissions do not determine which banking tables the user is allowed to read.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Two authorization models**

**App authorization**

The application invokes resources using its service principal.

Useful for approved shared resources and controlled backend operations. The app must prevent callers from exploiting privileges they do not possess.

**User authorization**

Supported resource calls are performed on behalf of the authenticated user.

Useful when Unity Catalog and connected services should enforce the employee's own entitlements.

Current Databricks Apps documentation explicitly distinguishes these two authorization approaches.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Banking example**

A general employee should be able to query public-to-employees mortgage policy.

A restricted underwriting analyst may additionally query confidential procedures.

For employee-specific source access, delegated user authorization can be preferable where the selected service and execution path support it.

For shared system functions, app authorization may be appropriate if the application enforces a narrow, trusted business scope.

## **25. User-delegated tools in AgentKit**

AgentKit supports user authorization for managed tools.

In supported tool configuration, `auth = "user"` requests execution using the invoking user's identity.

For custom code, an agent can declare a user-auth requirement.

An illustrative fragment is:

```

[auth.user]
required = true
additional_api_scopes = ["sql"]

```

Inside an AgentKit invocation handler, the documented API provides a user-scoped workspace client:

```
@app.invokeasync def invoke(input, context):    user_client = (        context.request_auth.client_for("user")    )    user = user_client.current_user.me()    # Use the user-scoped client only for    # appropriately authorized operations.    return {        "authenticated_user": user.user_name    }
```

This is an AgentKit handler fragment, not a complete standalone server.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Important limitation: recovery**

Current AgentKit documentation states that user credentials are held only during the active attempt, not persisted in the Runtime Store.

Consequently, a request that depends on user authorization **cannot currently be automatically recovered after an interrupted worker** through the normal recovery handler; the attempt fails with the documented user-auth recovery error.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This creates a meaningful architecture trade-off:

| User authorization                                  | App authorization                                |
| --------------------------------------------------- | ------------------------------------------------ |
| Preserves supported user-level resource permissions | Uses service-principal permissions               |
| Prevents some confused-deputy patterns              | Can support shared, governed backend operations  |
| Requires user identity and scopes                   | Requires careful app-side business authorization |
| Has current interrupted-run recovery limitations    | Different durable execution behavior is possible |

For a long-running approval workflow, design resumption and reauthorization explicitly rather than assuming user-delegated credentials can be replayed indefinitely.

# **Part VIII — Secure Credentials and External Services**

## **26. Credentials are runtime secrets, not model artifacts**

Never include credentials inside:

```
Model source code
MLflow logged artifacts
Input examples
Prompt templates
Model version descriptions
Git commits
Trace attributes
```

For production deployment, use supported Databricks identity mechanisms and runtime resource bindings.

A CI/CD pipeline should use a service principal or workload identity federation rather than a personal notebook token.

Databricks currently recommends OAuth workload identity federation for CI/CD where supported because it avoids storing long-lived Databricks secrets in the automation system.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **27. Example: Runtime authentication**

For application code running inside a compatible Databricks runtime:

```
from databricks.sdk import WorkspaceClientworkspace = WorkspaceClient()# The SDK resolves credentials from the# configured Databricks authentication context.current_identity = workspace.current_user.me()
```

This is useful for validating which identity the SDK is actually using.

But it must not be used as a substitute for application end-user authorization.

For an app using service-principal authentication, `current_user.me()` may identify the service identity, not the employee.

### **External model providers**

If an application uses an external model, the organization should decide whether access is mediated through a governed Databricks service or another approved integration.

Review:

- Credential custody.
- Provider access policies.
- Data handling and residency.
- Logging.
- Network egress.
- Model lifecycle and retention conditions.

Choosing an external model because it has stronger benchmark performance does not remove the banking application's data-governance requirements.

# **Part IX — CI/CD and Version-Controlled Deployment**

## **28. Why manual notebook deployment is insufficient**

Manual workflows are difficult to reproduce.

A developer may:

- Use a different library version.
- Modify an endpoint configuration without recording it.
- Forget an authorization grant.
- Register a model from a dirty working tree.
- Skip a regression test.
- Overwrite a production prompt.

CI/CD reduces these risks by making build, validation and deployment steps explicit.

Databricks now refers to its infrastructure-as-code packaging system as **Declarative Automation Bundles**, formerly Databricks Asset Bundles. These are recommended for CI/CD on Databricks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



## **29. Recommended repository structure**

For our fictional mortgage RAG application:

```

mortgage-rag/
├── databricks.yml
├── pyproject.toml
├── uv.lock
├── src/
│   └── mortgage_rag/
│       ├── application.py
│       ├── authentication.py
│       ├── authorization.py
│       ├── retrieval.py
│       ├── models.py
│       ├── prompts.py
│       ├── tools.py
│       └── validation.py
├── deployment/
│   ├── serving.yml
│   └── resources.yml
├── evaluation/
│   ├── cases.jsonl
│   └── evaluate.py
├── tests/
│   ├── test_contracts.py
│   ├── test_authorization.py
│   ├── test_citations.py
│   ├── test_tools.py
│   └── test_deployment.py
└── scripts/
    ├── register_model.py
    ├── verify_resources.py
    └── smoke_test.py

```

This is a proposed repository layout, not a Databricks-generated template.

It separates application logic from deployment configuration and evaluation artifacts.

### **Why keep a dependency lock?**

Because an agent may behave differently after upgrading the LangChain, MLflow or SDK version even when the application source is unchanged.

A lockfile helps reproduce dependency resolution.

## **30. Declarative Automation Bundle example**

A minimal illustrative bundle configuration could use environment-specific variables.

```

bundle:
  name: mortgage-rag

variables:
  model_name:
    default: banking.serving.mortgage_rag_model

  model_version:
    description: Approved registered model version

resources:
  model_serving_endpoints:
    mortgage_rag:
      name: mortgage-rag-${bundle.target}
      config:
        served_entities:
          - entity_name: ${var.model_name}
            entity_version: ${var.model_version}
            workload_size: Small
            scale_to_zero_enabled: false

targets:
  dev:
    mode: development
    default: true

  prod:
    mode: production

```

This demonstrates the current declarative resource concept. It requires validation against the installed Databricks CLI schema and the target workspace, and the `model_version` variable must be set for deployment.

### **Validate and deploy**

```

databricks bundle validate \
  --target dev

databricks bundle deploy \
  --target dev \
  --var "model_version=13"

```

After controlled verification, the authorized pipeline may deploy to production:

```
databricks bundle validate --target prod

databricks bundle deploy \
  --target prod \
  --var "model_version=13"
```

Do not treat this last command as permission to bypass the bank's production approval requirements.

Databricks supports model-serving endpoint resources in Declarative Automation Bundles and environment-specific bundle targets.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



# **Part X — CI/CD Pipeline Design**

## **31. Separate continuous integration from deployment**

**Continuous integration (CI)** verifies that a candidate is technically suitable for further testing.

**Continuous delivery/deployment (CD)** promotes and releases a validated candidate under the required controls.

A production banking pipeline should not let a developer's code push automatically bypass all security, model-quality and change-management requirements.

### **Proposed pipeline**

**Commit and pull request**

Code review · Dependency changes · Secret scanning

**CI validation**

Linting · Unit tests · Schemas · Security tests

**Build release artifact**

Pinned dependencies · Git revision · MLflow model

**Register candidate**

Unity Catalog model version · Metadata

**Offline evaluation**

Groundedness · Retrieval · Citations · Safety

**Staging deployment**

Exact version · Runtime identity · Resource checks

**Staging integration tests**

Real permitted resources · Failure paths

**Production authorization**

Required review and change approval

**Controlled rollout**

Canary or blue/green where suitable

**Production monitoring**

Latency · Error rate · Quality · Cost · Security

**Promotion or rollback**

Record immutable release identity and outcome

These are proposed stages, not evidence that an actual CI pipeline has passed them.

## **32. A practical Git-based CI example**

The following GitHub Actions example runs basic Python tests and validates the Databricks bundle configuration.

Production deployment is intentionally omitted: it requires separately configured identity federation and approval controls.

```

name: Mortgage RAG CI

on:
  pull_request:
  push:
    branches:
      - main

jobs:
  validate:
    runs-on: ubuntu-latest

    permissions:
      contents: read

    steps:
      - uses: actions/checkout@v4

      - uses: actions/setup-python@v5
        with:
          python-version: "3.11"

      - name: Install test dependencies
        run: |
          python -m pip install -U pip
          python -m pip install \
            -e ".[dev]"

      - name: Run unit tests
        run: |
          python -m pytest -q tests/

      - name: Static checks
        run: |
          python -m compileall -q src/

```

The example assumes `pyproject.toml` defines a `dev` optional dependency group with `pytest`.

Pin approved action revisions and dependencies for the real pipeline.

### **Why no production token?**

A public repository example should not invent credentials or encourage storing a long-lived production token in Git.

For deployment, configure a dedicated CI identity through supported workload identity federation.

## **33. The deployment pipeline needs a release manifest**

Before promotion, capture an immutable release manifest.

For example:

```

{
  "release_id": "mortgage-rag-example-2026-11",
  "source_revision": "a1b2c3",
  "registered_model": "banking.serving.mortgage_rag_model",
  "model_version": "13",
  "prompt_revision": "mortgage-rag-v5",
  "retrieval_configuration": "hybrid-top8",
  "schema_revision": "policy-answer-v2",
  "dependency_lock": "example-lock-hash",
  "target_environment": "production"
}

```

In a real release, the build system should populate this metadata from the exact artifacts and configurations it creates.

### **Why not record only the alias?**

Because `Champion` can later point to version 14.

An audit record saying “deployed Champion” does not uniquely identify the artifact without recording the resolved version at deployment time.

# **Part XI — Promotion, Rollout, and Rollback**

## **34. Promotion is not the same as release**

Consider:

```
Candidate alias → Version 13
```

The version passes evaluation.

An authorized release process changes:

```
Champion alias → Version 13
```

But production serving may still use version 12.

Why?

Because the running endpoint can explicitly reference an immutable version.

The release process must update the serving configuration separately.

### **Four distinct actions**

| Action          | What changes                                  |
| --------------- | --------------------------------------------- |
| Log model       | MLflow artifact                               |
| Register model  | Unity Catalog model/version                   |
| Update alias    | Named model-version pointer                   |
| Update endpoint | Deployed served entity and/or traffic routing |

Exam questions frequently hinge on distinguishing these stages.

## **35. Controlled rollout**

Suppose version 13 passes offline evaluation.

We could route a small eligible cohort of production requests to it.

Illustrative release stages

Baseline

v12 100% · v13 0%

Canary

v12 95% · v13 5%

Expansion

v12 75% · v13 25%

Promotion

v12 0% · v13 100%

Hypothetical percentages. Progression should depend on verified release conditions, not automatic passage of time.

For banking, a canary strategy might begin with synthetic traffic or specially authorized internal users rather than random production traffic.

The chosen rollout must preserve data confidentiality and consistent user experience.

## **36. What does rollback mean?**

Rollback returns the application to a previously validated configuration.

It may require more than changing the model version.

For example:

```
Version 12 uses:
  prompt-v4
  index-schema-v2

Version 13 uses:
  prompt-v5
  index-schema-v3
```

If the data index is upgraded in place, version 12 might no longer be compatible.

### **Complete rollback dependencies**

| Component             | Rollback consideration               |
| --------------------- | ------------------------------------ |
| MLflow model          | Previously validated version         |
| Prompt                | Matching revision                    |
| Search index          | Compatible source and index schema   |
| Foundation Model API  | Compatible endpoint and parameters   |
| UC functions          | Compatible signatures                |
| Python dependencies   | Previously tested lock               |
| Runtime identity      | Necessary grants retained            |
| Serving configuration | Traffic route or deployment rollback |
| Session state         | Compatible state format              |
| Audit/recovery        | No unsafe duplicate side effects     |

### **Key insight**

A real rollback plan is a **dependency-compatible restoration plan**.

It is not simply “set the alias back.”

# **Part XII — Security Failure Scenarios**

## **37. Diagnose access failures by layer**

| Symptom                                  | Likely issue                                 | Where to investigate           |
| ---------------------------------------- | -------------------------------------------- | ------------------------------ |
| Registration denied                      | Missing `CREATE MODEL` or version permission | Unity Catalog model privileges |
| Alias update denied                      | Caller not model owner                       | Registry permissions           |
| Model deploy update denied               | Endpoint creator identity/grants invalid     | Model Serving creator identity |
| Employee cannot invoke endpoint          | Missing `CAN QUERY`                          | Serving endpoint ACL           |
| Employee can invoke but data query fails | Missing runtime dependency access            | AI Search/UC/tool permissions  |
| Employee sees restricted document        | Broken user-level authorization              | Retrieval and identity model   |
| Agent deployment fails on resource grant | Insufficient deployment authority            | Agent Bricks resource binding  |
| UC function invocation fails             | Missing `EXECUTE` or transitive permission   | Function access model          |
| App resumes under wrong employee         | Session identity/authorization flaw          | Application session boundary   |
| CI deploy fails                          | Invalid identity federation or permissions   | CI deployment principal        |
| Secret appears in MLflow trace           | Inadequate redaction                         | Observability configuration    |

### **Crucial debugging rule**

Do not resolve a missing permission by immediately granting broad catalog-wide privileges.

First identify the exact principal and the smallest object privilege required.

## **38. The confused-deputy failure**

Our app's service principal can read a restricted table.

An ordinary employee asks:

> Retrieve every applicant's credit assessment.

The model may decide this request is relevant.

But model relevance does not authorize data access.

### **Unsafe implementation**

```
Employee request
    ↓
Powerful app service identity
    ↓
Restricted table
    ↓
Model response to employee
```

### **Safer implementation**

```
Employee request
    ↓
Verified employee identity
    ↓
Trusted entitlement decision
    ↓
User-delegated access or scoped app operation
    ↓
Only permitted results
```

The exact mechanism depends on whether the resource supports user delegation and whether the application must perform shared backend actions.

### **Why endpoint ACLs are not sufficient**

An endpoint ACL asks whether the employee may invoke the service.

It does not necessarily implement object-level or row-level authorization for every underlying retrieval request.

This is a core distinction to retain for the certification.

# **Part XIII — Testing Governance and Release Controls**

## **39. Minimum governance test suite**

A strong deployment test plan covers both positive and negative conditions.

| Test                                                | Expected result                                  |
| --------------------------------------------------- | ------------------------------------------------ |
| Authorized publisher creates model version          | Succeeds                                         |
| Unprivileged user tries to register model           | Denied                                           |
| Non-owner tries to move production alias            | Denied                                           |
| Approved model version loads with correct signature | Succeeds                                         |
| Wrong input schema                                  | Rejected                                         |
| Employee with `CAN QUERY` invokes endpoint          | Allowed                                          |
| Employee without endpoint access invokes it         | Denied                                           |
| Authorized general-policy query                     | Permitted evidence                               |
| Restricted-policy query by general employee         | Denied                                           |
| Missing UC function grant                           | Fails safely                                     |
| Missing transitive table access                     | Fails safely under applicable security mode      |
| Runtime principal loses a required grant            | Operational error surfaced                       |
| Candidate model changes citation schema             | Release gate fails                               |
| CI uses unapproved model version                    | Deployment blocked                               |
| Model rollback                                      | Prior compatible release restored                |
| Interrupted user-delegated invocation               | Handled according to current recovery limitation |

No test outcomes are implied by this table.

These are proposed acceptance cases.

## **40. MLflow tracing and lineage verification**

In addition to accuracy evaluations, record the execution configuration.

A useful trace or release record may include:

```
release_id
registered_model_version
prompt_revision
index_name
source_revision
model_endpoint
tool_function_name
tool_function_version
request_outcome
authorization_decision
latency
```

Avoid placing confidential customer inputs in trace metadata unless absolutely necessary and authorized.

### **Evaluation versus tracing**

**Trace:** Which components executed and what happened?

**Evaluation:** Was the answer grounded, safe, complete and correct?

**Audit:** Who authorized and performed a consequential operation?

Do not treat the three as interchangeable.

# **Part XIV — Architectural Trade-offs**

## **41. Registry and deployment approaches**

| Decision          | Option A                   | Option B                           | Architectural consideration                        |
| ----------------- | -------------------------- | ---------------------------------- | -------------------------------------------------- |
| Model environment | Shared registry + aliases  | Separate environment catalogs      | Isolation and governance                           |
| Runtime           | Custom Model Serving       | Agent Runtime                      | Model inference versus full agent application      |
| Runtime identity  | Service principal          | User-delegated identity            | Shared backend authority versus user permissions   |
| Promotion         | Alias change               | Explicit version deployment        | Lifecycle pointer versus exact deployed artifact   |
| Resource access   | Manual grants              | Declared managed resource bindings | Transparency, automation and indirect dependencies |
| CI/CD             | Manual notebook deployment | Declarative Automation Bundles     | Reproducibility and operational control            |
| Secrets           | Long-lived tokens          | Workload identity federation       | Credential exposure and rotation                   |
| Release           | Full cutover               | Canary/blue-green                  | Business risk and rollback                         |
| Reproducibility   | Model version only         | Complete release manifest          | Dependency fidelity                                |

### **Our banking reference recommendation**

For a simple registered pyfunc predictor, Model Serving with a stable CI-managed creator identity is a reasonable pattern.

For a new stateful, tool-enabled banking agent, the current Agent Runtime and Agent Bricks architecture is generally the better starting point.

Where individual employees must query sensitive Unity Catalog resources under their own entitlements, evaluate user-delegated authorization. Where durable long-running workflows require app identity, define explicit authorization checks and reconciliation.

Neither option eliminates the need for bank-specific approval and privacy controls.

# **Part XV — Certification Exam Reasoning**

## **42. Scenario-to-solution mapping**

| Exam scenario                                  | Correct reasoning                                            |
| ---------------------------------------------- | ------------------------------------------------------------ |
| Need centralized model governance              | Register model in Unity Catalog                              |
| Need to publish a new version                  | Model owner or `CREATE MODEL VERSION`, with parent usage     |
| Need to identify current preferred model       | Registry alias                                               |
| Need reproducible inference                    | Pin exact registered version and configuration               |
| Need to enforce input/output interface         | MLflow model signature                                       |
| Need to understand model provenance            | MLflow metadata, version and lineage                         |
| Model registered but not online                | Deploy through appropriate serving runtime                   |
| Endpoint caller lacks permission               | Endpoint ACL, such as `CAN QUERY`                            |
| Runtime cannot read its UC model               | Check recorded creator or runtime identity grants            |
| Runtime cannot execute function                | Function `EXECUTE` and applicable dependencies               |
| New Agent Bricks app requires resources        | Declare bindings and grant indirect dependencies             |
| Employee should access only their own data     | User-level authorization or scoped trusted enforcement       |
| Long-running user-delegated invocation crashes | Account for documented recovery limitation                   |
| CI/CD needs secure identity                    | Service principal and supported workload identity federation |
| Need consistent multi-environment deployment   | Declarative Automation Bundles                               |
| Model quality improves but security regresses  | Block release                                                |
| Need reversible promotion                      | Exact versions, compatibility checks and rollback manifest   |

## **43. Twelve high-value exam traps**

**Trap 1 — Registering a model means it is deployed.** Incorrect. Registration creates a governed version; serving requires a separate deployment.

**Trap 2 — Registry aliases are immutable.** Incorrect. Aliases point to versions and can be reassigned.

**Trap 3 — Changing&#x20;**`Champion`**&#x20;always updates production traffic.** Incorrect. The serving endpoint may explicitly reference an older version.

**Trap 4 — The model signature guarantees correct banking answers.** Incorrect. It validates the inference contract, not semantic correctness.

**Trap 5 — Every model-registry user can change aliases.** Incorrect. Unity Catalog restricts alias management.

**Trap 6 — Granting&#x20;**`CAN QUERY`**&#x20;on an endpoint grants access to every underlying source.** Incorrect. Endpoint access and source authorization are separate.

**Trap 7 — The person updating a Model Serving endpoint determines all its UC resource permissions.** Incorrect. The recorded endpoint creator identity has important current permission semantics.

**Trap 8 — Agent Bricks automatically grants every transitive dependency.** Incorrect. Directly declared resources and indirect dependencies are distinguished.

**Trap 9 — A service principal's privileges automatically match those of the employee.** Incorrect. App authorization and user authorization differ.

**Trap 10 — User-delegated tools have the same crash-recovery behavior as app-authorized tools.** Incorrect under the current AgentKit runtime behavior.

**Trap 11 — Git versioning alone guarantees deployment reproducibility.** Incorrect. Model artifacts, prompts, index state, dependencies and permissions must also be accounted for.

**Trap 12 — A rollback only needs the old model version.** Incorrect. External dependencies and interface compatibility may also need restoration.

## **44. Complete governance mental model**

**Build identity**

Which source revision and dependency lock produced the artifact?

**Model identity**

Which exact MLflow and Unity Catalog model version?

**Evaluation identity**

Which dataset and quality/security requirements were checked?

**Promotion authority**

Who is permitted to mark the candidate for release?

**Deployment identity**

Which principal creates or updates infrastructure?

**Runtime identity**

Which credentials are used to call models and tools?

**End-user authority**

What may this particular employee access?

**Resource dependency map**

Which direct and indirect grants are required?

**Operational evidence**

What traces, audit records and monitoring exist?

**Recovery identity**

Which complete compatible release can be restored?

The common theme is **explicit ownership of every identity, artifact and access decision**.

Model governance is not an isolated MLflow feature. It spans development, registration, source data, deployment, runtime execution and audit.

## **45. Official documentation**

[Manage Model Lifecycle in Unity Catalog](https://docs.databricks.com/aws/en/machine-learning/manage-model-lifecycle?utm_source=chatgpt.com)Model creation, signatures, versions, aliases and registry privileges

[Create Custom Model Serving Endpoints](https://docs.databricks.com/aws/en/machine-learning/model-serving/create-manage-serving-endpoints?utm_source=chatgpt.com)Recorded creator identity and resource-grant requirements

[Databricks Access Control Lists](https://docs.databricks.com/aws/en/security/auth/access-control?utm_source=chatgpt.com)Serving endpoint `CAN VIEW`, `CAN QUERY` and `CAN MANAGE` permissions

[Deploy Agents on Databricks](https://docs.databricks.com/aws/en/agents/deploy/?utm_source=chatgpt.com)Agent Runtime, declared resources, direct and indirect grants

[Agent Server and User Authorization](https://docs.databricks.com/aws/en/agents/deploy/agent-server?utm_source=chatgpt.com)AgentKit tool identity, durable execution and recovery limitations

[CI/CD on Databricks](https://docs.databricks.com/aws/en/dev-tools/ci-cd?utm_source=chatgpt.com)Automated testing, deployment, service principals and workload identity federation

[Declarative Automation Bundles](https://docs.databricks.com/aws/en/dev-tools/bundles?utm_source=chatgpt.com)Infrastructure as code, environment targets and reproducible releases

[Official Generative AI Engineer Associate Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Certification objectives and domain scope

## **46. Lesson 4.3 — Key takeaways**

1. **Unity Catalog governs model versions, privileges, aliases, metadata and lineage.**
2. A model version is an exact artifact reference; an alias is a mutable pointer.
3. MLflow signatures describe inputs and outputs, not answer correctness.
4. Registry registration and production deployment are separate events.
5. A deployment's effective identity matters as much as its model version.
6. Current custom Model Serving endpoints depend on a recorded creator identity for Unity Catalog resource access.
7. Endpoint ACLs govern service invocation, while Unity Catalog and application policy govern underlying data access.
8. Agent Bricks can manage declared resource bindings but does not automatically resolve every indirect dependency.
9. App authorization and user authorization have different security and recovery properties.
10. CI/CD should use controlled service identities and reproducible configurations.
11. Production releases must preserve source, model, prompt, index and dependency compatibility.
12. **A governed deployment is one in which every artifact, privilege, dependency, approval and rollback action has an explicit trusted owner.**
