# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.1: Packaging and Serving Databricks GenAI Applications**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 4

Lesson 4.1

MLflow · Unity Catalog · Agent Runtime

Deep Dive · First principles through deployment architecture · No knowledge checks

## **1. From a working RAG notebook to a deployable application**

In Domain 3, we developed our fictional **Enterprise Mortgage Policy Assistant**. It can retrieve governed policies through Databricks AI Search, assemble evidence, invoke a foundation model, validate structured outputs, and use controlled tools or LangGraph workflows when needed.

But successful notebook execution is not the same as a deployed application.

A notebook may depend on an interactive user's credentials, installed packages, session state, locally defined functions, or implicit workspace configuration.

A deployed service needs these dependencies to be explicit and reproducible.

This lesson addresses the transition:

**Working Python application**

RAG logic, prompts, retrieval, models and tools

**Explicit serving contract**

Request schema, response schema, error behavior

**Portable package**

Source code, dependencies, configuration and artifacts

**Governed registration or application build**

MLflow model in Unity Catalog, or Agent Bricks application

**Provisioned deployment**

Model Serving endpoint, or Agent Runtime on Databricks Apps

**Resource authorization**

AI Search, model endpoint, UC functions, secrets and tracing

**Verified online service**

Invoke, test, observe, monitor and roll back

The core architectural principle is:

**Packaging defines what code and dependencies constitute the application. Registration identifies a governed version. Deployment provides a running service. Authorization determines which resources that service may use.**

These are separate operations.

## **2. Three deployment concepts you must distinguish**

| Concept                  | Purpose                                               | Databricks example                                    |
| ------------------------ | ----------------------------------------------------- | ----------------------------------------------------- |
| **MLflow model package** | Version Python/model code with an inference interface | `mlflow.pyfunc.log_model()`                           |
| **Model registry**       | Govern model versions and lifecycle                   | `banking.serving.mortgage_rag_model` in Unity Catalog |
| **Serving runtime**      | Execute requests against a deployed application       | Model Serving or Agent Runtime                        |

A model registered in Unity Catalog is not automatically running.

A serving endpoint can invoke a registered version, but the underlying code must still be able to access its external dependencies.

Conversely, an application deployed through Agent Bricks can be packaged and deployed as an application without first following the classic MLflow model-registry deployment workflow.

### **Current platform distinction**

As of November 2026, Databricks recommends **Agent Bricks with Agent Runtime on Databricks Apps for new agent applications**. It continues to support custom MLflow models on Model Serving, while earlier agent-specific Model Serving workflows are documented as a legacy deployment path.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+2



This distinction matters in the certification: the best deployment option depends on whether you're serving a model, a Python inference wrapper, or a stateful, tool-enabled agent.

# **Part I — Choose the Right Packaging Interface**

## **3. MLflow&#x20;**`pyfunc`**&#x20;from first principles**

MLflow's Python-function interface, called **pyfunc**, provides a common inference contract for custom Python logic.

Conceptually:

\\[ \operatorname{predict}(\text{input data}) \rightarrow \text{prediction output} \\]

An MLflow pyfunc model can contain:

- A preprocessing function.
- An ML model or remote inference call.
- A postprocessing function.
- Custom Python logic.
- Dependencies and packaged artifacts.

It does not need to represent a locally trained neural network.

For example, a pyfunc implementation can wrap our policy-answering pipeline:

```
Request
   ↓
Validate input
   ↓
Retrieve indexed evidence
   ↓
Call foundation model
   ↓
Validate answer
   ↓
Return structured data
```

Databricks documents this as a valid way to serve custom Python preprocessing and postprocessing alongside inference.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **4.&#x20;**`PythonModel`**&#x20;versus&#x20;**`ResponsesAgent`

Both belong to the MLflow Python-model ecosystem, but they expose different contracts.

| Dimension                 | `mlflow.pyfunc.PythonModel`                      | `mlflow.pyfunc.ResponsesAgent`                         |
| ------------------------- | ------------------------------------------------ | ------------------------------------------------------ |
| Primary interface         | Generic `predict`                                | Conversation-oriented agent `predict`                  |
| Typical inputs            | DataFrame, structured data, accepted model input | OpenAI Responses-style conversation requests           |
| Typical output            | Prediction or application-defined structure      | Structured Responses-style items                       |
| Best fit                  | Custom inference, preprocessing, transformations | Multi-turn assistants, tool use, conversational agents |
| Model signature           | Explicit or inferred where supported             | Agent request/response schemas handled by interface    |
| Streaming                 | Requires appropriate implementation/interface    | Agent streaming interface supported                    |
| Historical deployment fit | Custom Model Serving                             | Earlier MLflow-based agent-serving workflows           |

MLflow describes `ResponsesAgent` as an extension of the pyfunc interface designed for conversational applications with tool calling, multi-turn behavior, orchestration and Responses API compatibility.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://mlflow.org\&sz=32)

MLflow AI Platform+1



### **The key nuance**

`ResponsesAgent` is still useful knowledge for MLflow agent packaging and existing deployments.

But for a **new Databricks agent service**, the recommended Agent Bricks deployment path uses an agent server and runtime rather than requiring every agent to be logged as a pyfunc model first.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



We'll learn both approaches, but we will not confuse them.

## **5. The two reference deployment paths**

Path A — MLflow model

PythonModel / pyfunc

MLflow model artifact

Unity Catalog model version

Model Serving endpoint

Path B — New agent app

Python / LangGraph agent

Agent server + project config

Agent Bricks deployment

Agent Runtime on Apps

Two supported architectural patterns, serving different needs. The paths need not be implemented together for one application.

For our banking assistant, we'll first implement the MLflow packaging route because it teaches model artifacts, signatures, examples, dependencies and Unity Catalog registration.

Then we'll adapt the same application logic to the newer Agent Bricks route.

# **Part II — Packaging a RAG Application with MLflow PyFunc**

## **6. First decide what the serving interface accepts**

Our banking RAG core has this conceptual Python contract:

```
answer_policy_question(    question="What evidence is required?",    product_type="HOME_LOAN",    as_of_date="2026-11-18",)
```

A generic MLflow pyfunc model commonly receives tabular or structured inputs, including pandas DataFrames.

For a simple serving interface, choose:

| Input column   | Type            | Meaning                        |
| -------------- | --------------- | ------------------------------ |
| `question`     | String          | Employee's information request |
| `product_type` | String          | Validated product category     |
| `as_of_date`   | ISO date string | Requested applicability date   |

And return:

| Output column    | Type                                   |
| ---------------- | -------------------------------------- |
| `status`         | String                                 |
| `answer`         | String                                 |
| `citations_json` | String containing serialized citations |

We use a JSON string for citations here to keep the initial DataFrame contract straightforward.

For a conversational interface with nested message content, tool calls and streaming, `ResponsesAgent` is generally a more natural representation than this tabular contract.

### **Important authorization limitation**

Neither schema contains an editable `is_admin` or `allowed_resources` field.

The serving runtime must establish the authenticated principal independently, and the core must resolve permitted data sources using trusted credentials and entitlements.

## **7. Build the Python model wrapper**

Let's separate the reusable application core from the MLflow-specific adapter.

```
banking_app/
├── banking_core.py
├── banking_model.py
├── log_model.py
└── requirements.txt
```

The core implements retrieval, model inference and validation, using the functions developed in Domain 3.

The adapter defines the pyfunc input/output behavior.

### `banking_model.py`

```
import jsonimport pandas as pdimport mlflowfrom datetime import datefrom pydantic import BaseModel, ConfigDictfrom typing import Literalclass RowRequest(BaseModel):    model_config = ConfigDict(extra="forbid")    question: str    product_type: Literal["HOME_LOAN"]    as_of_date: dateclass BankingRAGModel(mlflow.pyfunc.PythonModel):    def load_context(self, context):        # Imported at load time so runtime dependencies        # are initialized in the serving process.        from banking_core import BankingRAGService        self.service = BankingRAGService.from_environment()    def predict(self, context, model_input):        output = []        for record in model_input.to_dict(            orient="records"        ):            request = RowRequest.model_validate(                record            )
```

This adapter is complete as an MLflow wrapper, but it requires the `BankingRAGService` implementation from our application core. It is not a standalone deployed bank service.

### **Why use&#x20;**`load_context()`**?**

In a traditional pyfunc deployment, `load_context()` initializes objects needed by the model, such as:

- SDK clients.
- Tokenizers.
- Static configuration.
- Model artifacts.
- Retrieval-service adapters.

The `predict()` method processes inference requests.

Initializing clients once, rather than for every row, generally reduces repeated setup overhead.

Databricks' custom Python-serving documentation explicitly separates initialization from per-request prediction.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **A production improvement**

The example loops through DataFrame rows for clarity.

For a high-throughput application, distinguish actual batched inference from repeated online calls. Each row may trigger AI Search and model inference separately.

Batching semantics should be designed and benchmarked rather than assumed.

## **8. What belongs in&#x20;**`banking_core.py`**?**

Our core should have clear internal interfaces.

```
class BankingRAGService:    @classmethod    def from_environment(cls):        # Initialize approved configuration,        # Databricks clients and authorization.        # Implementation is environment-specific.        raise NotImplementedError    def answer(self, request: dict) -> dict:        """        Returns:        {          "status": "ANSWERED",          "answer": "...",          "citations": [...]        }        """        raise NotImplementedError
```

This explicitly defines the seam between packaging and business implementation.

In the actual project, replace these placeholders with the tested Domain 3 pipeline:

```
Validated request
→ Trusted authorization
→ Applicable AI Search evidence
→ Token-aware context
→ Foundation Model API
→ Structured output
→ Groundedness/citation validation
→ Response
```

The key design objective is that **the core RAG implementation should not depend on whether it is hosted by Model Serving or Agent Runtime**.

That separation makes deployment migration considerably easier.

# **Part III — Model Signatures and Input Examples**

## **9. What is an MLflow model signature?**

A model signature describes the expected inputs and outputs of the packaged model.

Conceptually:

\\[ \operatorname{Signature} = (\operatorname{InputSchema}, \operatorname{OutputSchema}) \\]

It provides an inference contract that MLflow and compatible serving systems can inspect and validate.

For example:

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

A model signature is different from a Pydantic business contract.

The MLflow signature checks compatible interface structure and types.

Pydantic can additionally enforce domain constraints, such as allowing only `HOME_LOAN` or requiring a valid date.

### **Why signatures matter in Unity Catalog**

Databricks requires signatures for new Unity Catalog ML model versions. Input examples can also be used to infer signatures.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **10. Define the input and output example**

```
import pandas as pdinput_example = pd.DataFrame([{    "question": (        "What documents are required "        "for self-employed applicants?"    ),    "product_type": "HOME_LOAN",    "as_of_date": "2026-11-18"}])# Contract-only output, not a real model prediction.output_example = pd.DataFrame([{    "status": "INSUFFICIENT_EVIDENCE",    "answer": "No applicable evidence provided.",    "citations_json": "[]"}])
```

The output example represents only the expected structure.

It does **not** claim that the example question is actually unanswerable.

### **Why use examples?**

They help with:

- Model-signature inference.
- Documentation.
- Local interface tests.
- Serving payload preparation.
- Detecting accidental schema changes.

A good input example should be synthetic and valid.

Do not include real customer records or secret values merely to demonstrate an API contract.

## **11. Infer a signature without calling the production model**

```
from mlflow.models import infer_signaturesignature = infer_signature(    model_input=input_example,    model_output=output_example)print(signature)
```

This infers the structure from the provided examples.

Because we supplied an explicit output example, signature inference does not need to invoke the remote LLM.

### **When manual signatures are useful**

A manual schema can be valuable when:

- The production output is expensive to generate.
- Inputs contain optional fields.
- Nested structures need explicit typing.
- Automatic inference guesses an undesirable type.
- The contract must remain stable independently of sample values.

For our basic example, inference from synthetic DataFrames is sufficient.

### **Contract-versus-business rule reminder**

An MLflow signature with `as_of_date: string` cannot establish that the value represents a valid date or that a requested historical policy is accessible.

The application must enforce those conditions separately.

# **Part IV — Dependencies and Reproducible Model Artifacts**

## **12. What must be packaged?**

A deployable pyfunc model may require:

- MLflow runtime dependencies.
- Python libraries.
- Application source code.
- Prompt templates.
- Static configuration.
- Optional local artifacts.
- References to external services.

It should not package unrestricted credentials or entire confidential knowledge bases into the model artifact.

### **Example&#x20;**`requirements.txt`

```

mlflow
pandas
pydantic>=2
databricks-sdk
databricks-ai-search
databricks-openai
langchain-core

```

This is a **development dependency outline**, not a locked production environment.

For production, resolve and pin compatible versions, including transitive dependencies where appropriate.

### **Critical Databricks pyfunc detail**

Databricks warns that some Databricks Runtime ML environments include `mlflow-skinny` by default, whereas custom Model Serving requires the full `mlflow` package.

When logging a pyfunc model from such an environment, explicitly include a compatible pinned full `mlflow` version in `pip_requirements`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



For example:

```
mlflow==<validated-version>
```

The placeholder must be replaced with a tested version.

## **13. Code dependencies versus external service dependencies**

These are different.

| Dependency                | Packaging approach                                |
| ------------------------- | ------------------------------------------------- |
| `pydantic`                | Python dependency                                 |
| `databricks-ai-search`    | Python dependency                                 |
| `banking_core.py`         | Code path or source package                       |
| Prompt template           | Packaged versioned artifact or registry reference |
| AI Search index           | External governed resource                        |
| Chat model endpoint       | External service                                  |
| Unity Catalog function    | External governed object                          |
| Employee identity service | External authentication/authorization integration |

An MLflow artifact can carry code and configuration.

It cannot make an AI Search index magically available in another workspace.

Similarly, including `databricks-ai-search` in `requirements.txt` does not grant query access to an index.

## **14. Code-based model logging**

MLflow supports a code-based logging approach where the serving model is defined in a source file.

The current MLflow ecosystem recommends this pattern for certain agent implementations because it can avoid problems with serializing live clients or complex objects.

For our simple `PythonModel`, we'll keep the object-based example readable.

A more complex LangGraph or ResponsesAgent package should favor a tested code-based approach when supported.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://mlflow.org\&sz=32)

MLflow AI Platform+1



### **Important packaging rule**

Avoid constructing or serializing authenticated Databricks clients during model registration.

Initialize them when the serving application loads in its runtime environment.

Credentials are runtime configuration, not training artifacts.

# **Part V — Log and Register the Model**

## **15. Log the pyfunc package with MLflow**

Assume we have completed and tested `BankingRAGService`.

In our registration notebook or build process:

```
import mlflowfrom banking_model import BankingRAGModelmlflow.set_tracking_uri("databricks")mlflow.set_registry_uri("databricks-uc")mlflow.set_experiment(    "/Shared/mortgage-rag-packaging")MODEL_NAME = (    "banking.serving.mortgage_rag_model")with mlflow.start_run(    run_name="mortgage-rag-release-candidate"):    logged_model = mlflow.pyfunc.log_model(        name="mortgage_rag",        python_model=BankingRAGModel(),        signature=signature,        input_example=input_example,        code_paths=[            "banking_model.py",            "banking_core.py"        ],        pip_requirements="requirements.txt",        registered_model_name=MODEL_NAME    )
```

For this to be an executable release build:

- Both source files must exist and be importable.
- `BankingRAGService` must be implemented.
- The requirements file must contain pinned compatible dependencies, including the full `mlflow` package.
- The build identity must have the necessary Unity Catalog permissions.
- The model must pass its environment and signature validation.
- If MLflow invokes the example during logging, any external services used by the core must be accessible to the testing environment.

### **Two things happen**

**Logging** creates an MLflow model artifact and associated metadata.

**Registration**, through `registered_model_name`, creates or updates the corresponding registered model version in Unity Catalog.

It does not automatically deploy that version into a running online endpoint.

## **16. Unity Catalog model registration**

Unity Catalog identifies registered models using:

```
catalog.schema.model
```

For our example:

```
banking.serving.mortgage_rag_model
```

The registered model has versions.

Conceptually:

```
mortgage_rag_model
├── Version 1
├── Version 2
└── Version 3
```

Versions allow teams to track releases, compare metadata and select which artifact to serve.

### **Required privileges**

Databricks documents the following principal requirements:

| Operation                             | Relevant permissions                                          |
| ------------------------------------- | ------------------------------------------------------------- |
| Create a registered model             | `USE CATALOG`, `USE SCHEMA`, `CREATE MODEL`                   |
| Create a version in an existing model | Owner or `CREATE MODEL VERSION`, plus parent usage privileges |
| Load a model                          | Appropriate Unity Catalog model permissions                   |
| Deploy a model                        | Appropriate model and serving permissions                     |

The exact permission set also depends on the underlying compute and workspace configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Registry aliases**

A model alias can identify a chosen version.

For example:

```
models:/banking.serving.mortgage_rag_model@Champion
```

An alias may be updated to point to another version.

However, for reproducible production deployment, record the **resolved immutable model version** used by the serving endpoint.

An alias is a useful lifecycle pointer, not the same thing as immutable artifact identity.

## **17. Load the registered model for testing**

A registered model can be loaded using MLflow:

```
loaded = mlflow.pyfunc.load_model(    "models:/banking.serving.mortgage_rag_model/1")
```

Then invoke:

```
output = loaded.predict(input_example)print(output)
```

Version `1` is illustrative. Use the actual version returned by registration.

### **What should we verify?**

- The model artifact loads.
- Python imports resolve.
- Runtime clients initialize correctly.
- The input signature is accepted.
- The requested index/model resources are accessible.
- The output conforms to the expected contract.
- Invalid data is rejected.
- Errors are reported with the correct classification.

Loading a model successfully does not establish that its external service calls work.

# **Part VI — Serve the Registered Model**

## **18. Databricks Model Serving**

Databricks Model Serving exposes a registered custom model through a managed online endpoint.

The deployment references a specific registered model version.

**Unity Catalog registered model**

**Serving configuration**

Model version · Workload sizing · Environment · Scaling

**Managed inference endpoint**

Authenticated prediction API

### **Create the endpoint**

The Databricks Python SDK provides an interface like this:

```
from databricks.sdk import WorkspaceClientfrom databricks.sdk.service.serving import (    EndpointCoreConfigInput,    ServedEntityInput,    ServingModelWorkloadType)workspace = WorkspaceClient()endpoint = workspace.serving_endpoints.create_and_wait(    name="mortgage-rag-pyfunc",    config=EndpointCoreConfigInput(        served_entities=[            ServedEntityInput(                entity_name=MODEL_NAME,                entity_version="1",                workload_type=ServingModelWorkloadType(                    "CPU"                ),                workload_size="Small",                scale_to_zero_enabled=False            )        ]    ))
```

This follows the Databricks SDK endpoint configuration pattern. `entity_version`, workload size and compute type must be selected for the actual registered artifact and supported workspace configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Why CPU for this example?**

Our pyfunc wrapper primarily orchestrates remote AI Search and foundation-model calls.

It does not locally run a large foundation model.

A CPU workload may therefore be suitable for initial testing.

But actual capacity should be selected from measured memory, concurrency, startup and latency requirements.

## **19. Invoke the pyfunc serving endpoint**

Generic pyfunc endpoints use a DataFrame-oriented scoring payload.

A representative request is:

```

{
  "dataframe_records": [
    {
      "question": "What documentation is required for self-employed applicants?",
      "product_type": "HOME_LOAN",
      "as_of_date": "2026-11-18"
    }
  ]
}

```

With a Databricks SDK client:

```
from databricks.sdk import WorkspaceClientw = WorkspaceClient()result = w.serving_endpoints.query(    name="mortgage-rag-pyfunc",    dataframe_records=[        {            "question": (                "What documentation is required?"            ),            "product_type": "HOME_LOAN",            "as_of_date": "2026-11-18"        }    ])print(result)
```

The endpoint must be deployed and ready before this request can succeed.

### **Contract-specific payloads**

Different serving flavors can require different request formats.

A pyfunc scoring request is not automatically interchangeable with an OpenAI Responses request or an Agent Bricks invocation.

That distinction is especially important when migrating agents.

## **20. Preprocessing and postprocessing in serving**

A useful mental model is:

\\[ \operatorname{Response} = \operatorname{Postprocess} \left( \operatorname{Generate} \left( \operatorname{Preprocess}(\operatorname{Request}) \right) \right) \\]

For our RAG service:

### **Preprocessing**

- Parse and validate the request.
- Resolve business scope and permissions.
- Retrieve permitted source evidence.
- Deduplicate and budget context.
- Construct the model messages.

### **Model inference**

- Call the selected Foundation Model API.
- Use compatible parameters.
- Receive the model response.

### **Postprocessing**

- Parse structured output.
- Validate citation identities.
- Check business invariants.
- Apply disclosure restrictions.
- Return the documented response format.

### **Important distinction**

Some preprocessing and postprocessing steps are deterministic.

Others, such as semantic groundedness scoring, may rely on evaluators or additional models.

Do not treat every check as equally reliable or equally costly.

# **Part VII — ResponsesAgent Packaging**

## **21. Why&#x20;**`ResponsesAgent`**&#x20;exists**

A generic pyfunc model handles tabular predictions well.

But conversational agents may produce:

- Assistant messages.
- Tool calls.
- Tool results.
- Multiple output items.
- Conversation history.
- Streamed events.
- Structured custom outputs.

The MLflow `ResponsesAgent` interface provides a standardized way to represent these elements, compatible with OpenAI Responses-style messages and MLflow tooling.

### **Request structure**

A representative request:

```

{
  "input": [
    {
      "role": "user",
      "content": "Explain the approved mortgage documentation policy."
    }
  ]
}

```

The request contains message items instead of DataFrame rows.

### **Response structure**

A representative response:

```

{
  "output": [
    {
      "type": "message",
      "role": "assistant",
      "content": [
        {
          "type": "output_text",
          "text": "The approved policy states..."
        }
      ]
    }
  ]
}

```

This is a simplified conceptual example. MLflow also supports item IDs, annotations and other fields.

## **22. Implement a minimal ResponsesAgent wrapper**

For a code-based MLflow agent, the class implements `predict(request)`.

```
import mlflowfrom mlflow.pyfunc import ResponsesAgentfrom mlflow.types.responses import (    ResponsesAgentRequest,    ResponsesAgentResponse)class MortgageResponsesAgent(ResponsesAgent):    def predict(        self,        request: ResponsesAgentRequest    ) -> ResponsesAgentResponse:        # Teaching example: adapt the request to a        # separately implemented, authorized core.        answer_text = (            "This is a synthetic demonstration "            "of the ResponsesAgent output contract."        )        return ResponsesAgentResponse(            output=[                self.create_text_output_item(                    text=answer_text,                    id="message_001"                )            ]        )
```

The example returns a fixed synthetic response so the interface can be understood without making a model call.

A real implementation would:

- Extract supported user messages.
- Resolve trusted identity and resource scope.
- Invoke the tested RAG or LangGraph core.
- Convert its output to response items.
- Preserve evidence/citation metadata.
- Handle errors and streaming appropriately.

### **Important limitation**

This class is not a production banking agent.

It demonstrates the `ResponsesAgent` interface only.

It should not be mistaken for a full retrieval implementation simply because it returns a valid response object.

## **23. Log ResponsesAgent with model-from-code**

For more complex agent implementations, MLflow recommends defining the model in a source file and logging that file.

A typical `agent.py` ends with:

```
from mlflow.models import set_modelset_model(MortgageResponsesAgent())
```

Then log it:

```
import mlflowwith mlflow.start_run():    agent_info = mlflow.pyfunc.log_model(        name="mortgage_agent",        python_model="agent.py",        pip_requirements="requirements.txt"    )print(agent_info.model_uri)
```

MLflow documents this approach for `ResponsesAgent`, with automatically provided request/response signatures and a default input example when one is not supplied.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://mlflow.org\&sz=32)

MLflow AI Platform



### **Why not manually infer the signature?**

The `ResponsesAgent` flavor already defines a standardized request/response contract.

For an ordinary `PythonModel`, explicit or inferred signatures are important.

For `ResponsesAgent`, use the interface's built-in schema support rather than attempting to force it into a simplistic two-column DataFrame signature.

## **24. Streaming ResponsesAgent results**

`ResponsesAgent` supports a `predict_stream()` interface that produces streaming events.

Conceptually:

```
def predict_stream(self, request):    yield ...
```

Streaming events can represent incremental text and completed output items.

### **Banking-specific concern**

For a strict policy assistant, displaying provisional text before schema and groundedness checks can be risky.

A production interface may:

- Buffer generated content until final validation.
- Stream clearly labeled provisional text.
- Stream safe progress events while withholding the final substantive answer.

The correct policy depends on how the result will be used and the consequences of displaying an unvalidated claim.

### **Recommended architectural distinction**

Use `ResponsesAgent` when you need compatibility with MLflow's conversation-oriented agent interface.

For a new durable agent on Databricks Apps, follow the current Agent Bricks server and invocation contract.

**Do not assume a ResponsesAgent&#x20;**`/responses`**&#x20;endpoint and an Agent Bricks&#x20;**`/api/invocations`**&#x20;endpoint accept identical payloads.**

# **Part VIII — Agent Bricks and Current Agent Runtime**

## **25. The three runtime layers**

Databricks describes a deployed agent as three cooperating layers.

| Layer                 | Responsibility                                            | Example                          |
| --------------------- | --------------------------------------------------------- | -------------------------------- |
| **Framework/harness** | Implements model reasoning, retrieval, tools, and state   | LangGraph                        |
| **Agent server**      | Exposes requests, manages runs, events, and interruptions | AgentKit `DurableAgentServer`    |
| **Agent runtime**     | Hosts the server with managed identity and compute        | Agent Runtime on Databricks Apps |

This is the current Agent Bricks architectural model.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Where MLflow fits**

MLflow is still valuable for tracing, evaluation, artifact tracking, and, where appropriate, model registration.

But a new Agent Bricks application does not need to be expressed as a registered pyfunc model solely to run.

That is the major distinction from older model-serving-centered agent tutorials.

## **26. Scaffold a LangGraph agent**

The Agent Bricks CLI currently documents Python 3.11+ for scaffolded projects, with Python 3.12 recommended. It also uses `uv` for its project workflow.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Install and initialize**

```

pip install databricks-agentbricks

databricks auth login \
  --host "https://YOUR-WORKSPACE-URL" \
  --profile my-workspace

agentbricks login --profile my-workspace

agentbricks init \
  --framework langgraph \
  mortgage-policy-agent

cd mortgage-policy-agent

```

The generated project includes a framework implementation, server integration, configuration files, and local development commands.

### **Local development**

```
agentbricks dev
```

This serves the agent locally, using the configured Databricks model connection.

According to the current CLI documentation, the development server is available at `http://localhost:8000`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **27. Local invocation**

AgentKit's current invocation endpoint is:

```
POST /api/invocations
```

A representative request is:

```

curl -X POST \
  http://localhost:8000/api/invocations \
  -H "Content-Type: application/json" \
  -d '{
    "id": "11111111-1111-4111-8111-111111111111",
    "session_id": "22222222-2222-4222-8222-222222222222",
    "input": [
      {
        "role": "user",
        "content": "What is the mortgage documentation policy?"
      }
    ]
  }'

```

The UUIDs are synthetic.

In a real application:

- Generate a new request ID for each invocation.
- Reuse the session ID when continuing the same authorized conversation.
- Verify authenticated ownership of the session.
- Avoid treating a known session ID as proof of access.

### **ResponsesAgent versus AgentKit API**

| Interface                                | Common request shape                                           |
| ---------------------------------------- | -------------------------------------------------------------- |
| Generic pyfunc                           | `dataframe_records` or another supported model input           |
| ResponsesAgent / Responses-style service | `input` message items with the relevant Responses API contract |
| AgentKit `DurableAgentServer`            | Invocation envelope with `id`, `session_id`, and `input`       |

Databricks explicitly distinguishes AgentKit's `/api/invocations` API from legacy MLflow AgentServer and other agent server interfaces.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **28. Declare managed resources**

Agent Bricks uses `agent.toml` to describe managed resources and bindings.

These can include:

- Tool connections.
- Unity Catalog functions.
- MCP services.
- Session stores.
- Memory stores.
- MLflow tracing configuration.

The CLI can provision and bind supported resources during deployment.

### **Important distinction**

`agent.toml` is not merely a documentation file.

It informs Agent Bricks which managed resources and tool bindings to prepare.

However, it does not automatically detect every indirect dependency inside arbitrary application code.

For example, a Unity Catalog function may access a table not separately declared as an agent resource.

That access must still satisfy the applicable permission model.

### **Example tool binding workflow**

Agent Bricks provides commands such as:

```
agentbricks tools add mcp \
  catalog.schema.service_name
```

The command registers a supported existing MCP service binding.

The actual service must exist in the workspace, and the application must be authorized to use it.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **29. Deploy the agent**

Once the agent logic, resource configuration, and tests are complete:

```
agentbricks deploy
```

The CLI deploys the project according to the settings in `agent.toml`.

For a project named `mortgage-policy-agent`, the generated deployment name follows the current `agent-bricks-<project>` naming convention.

The exact deployment output depends on the project configuration.

### **Verify the deployment**

The documented CLI includes an authenticated invocation command:

```

agentbricks endpoint invoke \
  agent-bricks-mortgage-policy-agent \
  --path /api/invocations \
  --json '{
    "id": "33333333-3333-4333-8333-333333333333",
    "session_id": "44444444-4444-4444-8444-444444444444",
    "input": [
      {
        "role": "user",
        "content": "Explain the mortgage policy."
      }
    ]
  }'

```

This is a command example, not an actual deployed endpoint.

The command requires a successfully deployed project and a configured authenticated Databricks profile.

## **30. Durable execution and checkpointing**

For stateful workflows from Lesson 3.5, AgentKit's current recommended `DurableAgentServer` can use a Runtime Store and framework-specific recovery handling.

The LangGraph template is designed to resume using saved graph execution state; other supported frameworks may use different recovery mechanisms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why this matters**

An agent that pauses for a human review cannot depend on a live notebook or in-memory Python process.

It needs durable state and a defined resumption strategy.

But:

**Durable graph state is not a guarantee that an external business write executes exactly once.**

State-changing operations still require:

- Stable operation identities.
- Transactional idempotency.
- Authorization at execution.
- Outcome reconciliation.
- Audit records.

A durable server helps manage the workflow lifecycle; the business backend remains authoritative for its transactions.

# **Part IX — Permissions and Resource Dependencies**

## **31. Deployment permissions versus runtime permissions**

These must be separated.

### **Deployment identity**

The person or service that runs deployment may need permission to:

- Create or manage Databricks Apps.
- Create or bind managed stores.
- Create or edit MLflow experiments.
- Assign appropriate grants to the application service principal.
- Access configuration and deployment resources.

### **Runtime identity**

The deployed application's service identity may need permission to:

- Query the approved AI Search index.
- Invoke the model service.
- Execute approved Unity Catalog functions.
- Read relevant configuration.
- Write authorized MLflow traces.
- Access managed session stores where needed.

It should not inherit every administrative privilege used by the deploying identity.

Databricks documents that Agent Bricks can grant access for directly declared resources, while indirect resource dependencies may require additional explicit grants.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **32. Resource dependency matrix**

| Dependency                 | Needed by              | Failure if missing                            |
| -------------------------- | ---------------------- | --------------------------------------------- |
| AI Search index            | Retriever              | Authorization or query failure                |
| Foundation Model endpoint  | Generator              | Inference unavailable                         |
| UC function                | Tool executor          | Function invocation denied                    |
| UC source tables           | Function/query backend | Missing underlying access where required      |
| Session store              | Stateful agent         | Cannot resume or persist session              |
| MLflow experiment          | Tracing                | Trace logging failure                         |
| Application secrets/config | Runtime initialization | Missing credentials or endpoint configuration |
| Authorized user context    | Security layer         | Must deny or fail safely                      |

### **A subtle exam distinction**

Packaging an application with all Python dependencies does not mean it can access all Databricks resources.

Package availability and resource authorization are independent.

## **33. Handle secrets correctly**

Do not package credentials in:

```
requirements.txt
model code
input_example.json
MLflow model artifacts
prompt templates
```

Use the supported Databricks authentication mechanism and secrets/resource bindings for the selected runtime.

For Model Serving, Databricks documents configuring serving-resource access and environment variables, including secret references where supported.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



For Agent Runtime, use the corresponding application identity and declared resource bindings.

### **Avoid service-principal privilege escalation**

A service principal may have more access than the employee invoking the assistant.

The application must enforce the employee's actual permitted data scope.

A deployed service should never interpret a client-supplied `"role": "admin"` field as an authorization decision.

# **Part X — Test the Package Before Deployment**

## **34. Four levels of deployment testing**

**Level 1 — Unit tests**

Verify request validation, context selection, citation resolution, and tool argument checks without network services.

**Level 2 — Packaging tests**

Confirm the MLflow artifact or application build contains the correct code, dependencies, signatures, and configuration.

**Level 3 — Integration tests**

Verify access to AI Search, the foundation model, Unity Catalog functions, and tracing using permitted synthetic test data.

**Level 4 — Deployment acceptance**

Exercise the real serving API and verify correctness, authorization, latency, error handling, rollback and monitoring.

A model package that loads successfully has passed only part of the process.

## **35. Example unit tests**

```
import pytestdef test_invalid_product_is_rejected():    with pytest.raises(Exception):        BankingRequest(            question="What is the policy?",            product_type="UNKNOWN_PRODUCT",            as_of_date="2026-11-18"        )def test_empty_question_is_rejected():    with pytest.raises(Exception):        BankingRequest(            question="",            product_type="HOME_LOAN",            as_of_date="2026-11-18"        )def test_unknown_citation_is_rejected():    generated = GeneratedAnswer(        status="ANSWERED",        answer="Synthetic answer",        evidence_ids=["E99"]    )    with pytest.raises(ValueError):        finalize_answer(            generated,            evidence_map={}        )
```

These tests exercise deterministic contracts.

They do not require a live LLM.

### **Why test without the model?**

Because a deterministic validation bug should be diagnosed independently of model variability.

The model cannot fix an incorrectly implemented authorization function or citation validator.

## **36. MLflow model validation**

For a logged pyfunc model, MLflow supports validating a model artifact in a suitable execution environment before serving it.

Databricks recommends verifying that custom pyfunc models can be served before creating the online endpoint.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



At minimum, validate:

- Environment creation.
- Dependency installation.
- Model loading.
- Input example.
- Output signature.
- External service calls.
- Error behavior.

### **Common packaging failures**

| Symptom                               | Likely cause                               |
| ------------------------------------- | ------------------------------------------ |
| `ModuleNotFoundError`                 | Source file/package missing from artifact  |
| Model loads locally, fails in serving | Different runtime environment              |
| `pip` dependency conflict             | Incompatible unpinned packages             |
| Missing configuration                 | Runtime variable not provided              |
| AI Search access denied               | Missing resource permissions               |
| Model inference denied                | Service identity lacks access              |
| Signature mismatch                    | Payload differs from logged contract       |
| High cold-start latency               | Heavy initialization                       |
| Missing citations                     | Source metadata lost during transformation |

## **37. Deployment smoke tests**

An online smoke test should verify more than a successful HTTP response.

For example:

| Request                         | Expected result                         |
| ------------------------------- | --------------------------------------- |
| Valid synthetic policy question | Authorized grounded answer              |
| Unanswerable question           | Appropriate abstention                  |
| Missing required request field  | Validation failure                      |
| Unsupported product             | Rejection                               |
| Unauthorized source request     | Denial before restricted retrieval      |
| Model endpoint unavailable      | Controlled service error                |
| Invalid model output            | No falsely successful answer            |
| Repeated call                   | No unintended state changes             |
| Historical query                | Applicable source version, if supported |
| Citation                        | Resolves to a permitted source          |

If a security control fails, the service must not substitute a plausible generated answer for a proper denial.

# **Part XI — Deployment Trade-offs and Optimization**

## **38. Model Serving versus Agent Runtime**

| Dimension           | MLflow pyfunc on Model Serving       | Agent Bricks / Agent Runtime                      |
| ------------------- | ------------------------------------ | ------------------------------------------------- |
| Primary use         | Custom model or Python inference     | Complete agent application                        |
| Packaging           | MLflow model artifact                | Application project and agent server              |
| Registry            | Typically UC registered model        | Not inherently dependent on model registration    |
| Request interface   | Model flavor/scoring contract        | Agent invocation contract                         |
| Stateful workflows  | Additional design required           | Supported through compatible agent server/runtime |
| Tools and memory    | Manually integrated                  | Managed bindings available                        |
| Deployment approach | Serve a registered model version     | `agentbricks deploy`                              |
| Evaluation          | MLflow                               | MLflow                                            |
| Best fit            | Structured, self-contained inference | RAG agents, tools, multi-step workflows           |

For our fictional banking system, a simple read-only RAG predictor could be served through pyfunc.

However, because the broader application includes LangGraph, tools, human review and potentially durable sessions, **Agent Runtime is the better architectural starting point for a new deployment**, subject to the institution's requirements.

The existing Model Serving route remains relevant to the exam and to applications already using it.

## **39. Runtime performance is an end-to-end property**

Model latency is only one part of request latency.

\\[ T\_{\text{request}} \approx T\_{\text{validation}} + T\_{\text{retrieval}} + T\_{\text{context}} + T\_{\text{model}} + T\_{\text{postprocessing}} \\]

For tool-enabled agents, add tool execution and repeated model turns.

### **Illustrative latency budget**

| Operation         | Hypothetical time |
| ----------------- | ----------------- |
| Authorization     | 35 ms             |
| AI Search         | 250 ms            |
| Context assembly  | 25 ms             |
| Foundation model  | 1,700 ms          |
| Output validation | 90 ms             |
| **Nominal total** | **2,100 ms**      |

These are teaching values, not measured Databricks latencies.

The complete request's p95 latency must be measured from real request distributions. Adding individual component p95 values does not generally give the overall p95.

### **Optimization opportunities**

For an application wrapping external model services, the biggest wins may come from:

- Reusing clients.
- Reducing unnecessary retrieved context.
- Avoiding repeated model calls.
- Selecting a suitable model.
- Eliminating unnecessary agent loops.
- Bounding tool execution.
- Properly sizing serving resources.

A larger serving CPU does not necessarily make a remotely hosted LLM generate tokens faster.

## **40. Model and agent lifecycle**

Production release management should include:

```
Code revision
     +
Prompt revision
     +
Model configuration
     +
Retrieval/index revision
     +
Dependency lock
     +
Serving configuration
     ↓
Evaluated release candidate
     ↓
Staged deployment
     ↓
Acceptance tests
     ↓
Production release
     ↓
Monitoring and rollback
```

A deployment should record these identifiers so that a bad response can be traced to the configuration that produced it.

### **Model registry aliases versus deployment versions**

A model alias can identify a preferred version in the registry.

A deployment references an actual serving configuration.

A safe rollback must restore a **compatible complete configuration**, including:

- Application/model artifact.
- Prompt revision.
- Source index and embeddings.
- Tool schemas.
- Dependency versions.
- Runtime settings.

Rolling back only the model may not repair a schema or retrieval incompatibility.

# **Part XII — Production Readiness**

## **41. Release-gate matrix**

| Gate            | Verification                                          |
| --------------- | ----------------------------------------------------- |
| Input contract  | Required fields, types and domain values validated    |
| Output contract | Expected schema and error states returned             |
| Packaging       | Source code and dependencies reproducible             |
| Signature       | Model signature matches actual payloads               |
| Registration    | Correct governed model version created, if applicable |
| Identity        | Serving identity and end-user context established     |
| Resources       | Index, model and tool permissions verified            |
| Retrieval       | Applicable, authorized evidence returned              |
| Grounding       | Claims supported by cited sources                     |
| Tool execution  | Allowlist, arguments and privileges enforced          |
| Human review    | Required approvals enforced in runtime                |
| Durable state   | Resumption and recovery tested where required         |
| Observability   | Traces protected and available                        |
| Performance     | p95 latency and throughput measured                   |
| Cost            | Usage and spend within agreed constraints             |
| Rollback        | Previous compatible deployment recoverable            |

A successful deployment command proves the service was deployed, not that all these requirements were satisfied.

For a banking application, high-impact security and authorization failures are release-blocking conditions.

# **Part XIII — Certification Exam Reasoning**

## **42. Scenario-to-solution mapping**

| Exam scenario                                                    | Correct reasoning                                              |
| ---------------------------------------------------------------- | -------------------------------------------------------------- |
| Need to deploy arbitrary Python preprocessing and postprocessing | Use MLflow pyfunc                                              |
| Need to define input/output types                                | Model signature                                                |
| Need a sample payload for testing/inference                      | Input example                                                  |
| Need to deploy a registered model                                | Register in Unity Catalog, configure serving endpoint          |
| Need to preserve code dependencies                               | Package source and compatible Python dependencies              |
| Model works in notebook but fails after deployment               | Inspect environment, packaged code and runtime permissions     |
| New tool-enabled, stateful agent                                 | Consider Agent Bricks / Agent Runtime                          |
| Need conversation messages and tool-call outputs                 | Responses-style interface or current agent invocation contract |
| Need durable agent continuation                                  | Supported durable agent server and state store                 |
| Model is registered but not callable online                      | Deploy and verify serving                                      |
| Model lacks access to AI Search                                  | Configure resource permissions                                 |
| Want to call a model remotely                                    | Invoke Model Serving/Foundation Model API                      |
| Want to call a complete deployed agent                           | Use its agent-server invocation API                            |
| Need to compare behavior before and after deployment             | MLflow evaluation and tracing                                  |
| Need to diagnose high online latency                             | Inspect retrieval, model, tool and runtime timings             |
| Need rollback                                                    | Restore a tested, compatible application configuration         |

## **43. Common exam traps**

**Trap 1 — Logging a model automatically deploys it.** Incorrect. Model logging/registration and serving are separate.

**Trap 2 — A registered model includes all external resources.** Incorrect. Indexes, endpoints, functions and credentials remain external dependencies.

**Trap 3 — A model signature guarantees factual accuracy.** Incorrect. It describes the inference interface, not the quality of answers.

**Trap 4 — A valid input example proves the system works in production.** Incorrect. It is an interface sample, not a comprehensive integration test.

**Trap 5 — Every Databricks agent must be deployed as an MLflow pyfunc model.** Incorrect. Current Agent Bricks supports application-oriented deployment.

**Trap 6 —&#x20;**`ResponsesAgent`**&#x20;and&#x20;**`DurableAgentServer`**&#x20;are interchangeable.** Incorrect. One is an MLflow agent model interface; the other is an agent-serving runtime component with a different execution contract.

**Trap 7 — Python package installation grants access to Databricks resources.** Incorrect. Credentials and privileges must be configured independently.

**Trap 8 — An endpoint that returns HTTP 200 has answered correctly.** Incorrect. Inspect application status, returned content and validation results.

**Trap 9 — A larger serving workload automatically fixes slow external model inference.** Incorrect. First locate the actual bottleneck.

**Trap 10 — Checkpointing guarantees exactly-once banking transactions.** Incorrect. Business side effects require transactional idempotency and reconciliation.

**Trap 11 — Service identity equals end-user authorization.** Incorrect. The application must enforce the appropriate user-specific access model.

**Trap 12 — New agent deployments and classic custom-model deployment follow identical lifecycles.** Incorrect. Choose the supported deployment path for the application type.

# **Part XIV — The Complete Deployment Mental Model**

**1. Define**

Application purpose, serving interface and allowed outcomes

**2. Implement**

Reusable RAG core, tools, state and validators

**3. Package**

Source, dependencies, prompts and configuration

**4. Specify contracts**

Signature or agent request/response schema

**5. Select deployment path**

MLflow model serving or Agent Runtime

**6. Govern**

Model registry and/or managed agent resources

**7. Authorize**

Service identity, user scope, source and tool access

**8. Test**

Unit, packaging, integration and online acceptance

**9. Deploy**

Versioned endpoint or agent application

**10. Observe**

MLflow traces, operational metrics and errors

**11. Evaluate**

Grounding, citations, latency, security and cost

**12. Operate**

Monitor, recover, upgrade and roll back

This is the foundation for the rest of Domain 4.

The examination may describe the same underlying application at different points in its lifecycle. The correct solution depends on whether the requirement concerns **packaging, governance, deployment, invocation, authorization, or operation**.

## **44. Official documentation**

[Deploy Python Code with Model Serving](https://docs.databricks.com/aws/en/machine-learning/model-serving/deploy-custom-python-code?utm_source=chatgpt.com)MLflow pyfunc, initialization, preprocessing, postprocessing and dependencies

[Manage Model Lifecycle in Unity Catalog](https://docs.databricks.com/aws/en/machine-learning/manage-model-lifecycle?utm_source=chatgpt.com)Model registration, signatures, privileges and versions

[MLflow ResponsesAgent](https://mlflow.org/docs/latest/genai/flavors/responses-agent-intro?utm_source=chatgpt.com)Agent request/response schema, streaming and model-from-code packaging

[Create Custom Model Serving Endpoints](https://docs.databricks.com/aws/en/machine-learning/model-serving/create-manage-serving-endpoints?utm_source=chatgpt.com)Serving registered model versions and configuring compute

[Deploy Agents on Databricks](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)Framework, agent server and Agent Runtime architecture

[Agent Bricks Quickstart](https://docs.databricks.com/aws/en/agents/quickstart?utm_source=chatgpt.com)Scaffolding, local invocation, deployment and smoke tests

[Configure Model Serving Resource Access](https://docs.databricks.com/aws/en/machine-learning/model-serving/store-env-variable-model-serving?utm_source=chatgpt.com)Serving identities, environment configuration and secrets

## **45. Lesson 4.1 — Key takeaways**

1. **Notebook code, MLflow packages, registry models and deployed services are different artifacts and lifecycle stages.**
2. `PythonModel` and pyfunc provide a generic serving interface for custom Python inference.
3. `ResponsesAgent` provides a conversation-oriented MLflow model contract.
4. Model signatures define input/output types, not semantic correctness.
5. Input examples document the contract and support inference testing.
6. Code dependencies and external Databricks resources must be managed separately.
7. Unity Catalog provides governed model registration and versioning.
8. Model Serving can serve registered custom MLflow models.
9. Agent Bricks and Agent Runtime are the current recommended route for new agent applications.
10. AgentKit's durable invocation contract differs from generic pyfunc and Responses-style interfaces.
11. Deployment identity, runtime identity and end-user authorization require separate consideration.
12. A production release needs packaging, security, quality, performance and rollback verification.
