# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.2: Model Serving Endpoints, Inference APIs, and Deployment Operations**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 4

Lesson 4.2

Model Serving · Inference · Operations

Deep Dive · First principles · Python, REST, architecture and banking applications · No knowledge checks

## **1. Why this lesson matters**

In Lesson 4.1, we learned to package a Databricks generative AI application using MLflow, define its model signature, register a version in Unity Catalog, and distinguish Model Serving from the newer Agent Runtime.

The next engineering problem is different:

**How do we operate the packaged application as an authenticated, scalable, observable service that other systems can call reliably?**

A model may work correctly in a notebook but fail in production because:

- Its endpoint isn't ready.
- The request format is incorrect.
- The serving identity lacks permission to query AI Search.
- Traffic exceeds the available capacity.
- The model's output is truncated.
- An updated version changes the response schema.
- The new deployment is unhealthy.
- Monitoring cannot distinguish inference latency from queuing.

These are **deployment and inference-operation problems**, not necessarily model-quality problems.

Our running example remains the fictional *Enterprise Mortgage Policy Assistant*. We will serve the read-only RAG predictor from Lesson 4.1, compare it with direct Foundation Model API inference, and design a safe rollout for a new model version.

All examples are instructional. No Databricks endpoint was created, queried, benchmarked, or modified during this lesson.

# **Part I — Model Serving from First Principles**

## **2. What does it mean to serve a model?**

A model in a notebook is invoked directly by the notebook's Python process.

A served model is accessed through a stable application interface, usually an authenticated HTTP endpoint.

**Banking application / API client**

Validated request · Authentication

**Databricks serving endpoint**

Routing · Capacity · Access control · Health

**Served entity / runtime**

Packaged prediction logic or foundation model

**Prediction response**

Data · Status · Metadata · Errors

A serving endpoint adds several operational capabilities around model execution:

- A stable network address.
- Request authentication and endpoint permissions.
- Serving configurations and model versions.
- Managed compute.
- Capacity and scaling management.
- Usage, latency and error measurements.
- Configuration updates and traffic routing.

Databricks Model Serving provides REST APIs, SDK access and support for custom models and foundation-model workloads.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



## **3. Endpoint versus served entity versus registered model**

These three terms are easily confused.

| Concept          | Meaning                                                                    | Banking example                      |
| ---------------- | -------------------------------------------------------------------------- | ------------------------------------ |
| Registered model | Governed model artifact and its versions                                   | `banking.serving.mortgage_rag_model` |
| Served entity    | A particular model/version or serving target configured behind an endpoint | `mortgage-rag-v2`                    |
| Serving endpoint | Addressable service that routes inference requests                         | `mortgage-rag-prod`                  |

An endpoint may serve one model version or, in supported configurations, multiple served entities with a traffic split.

The model registry records what an artifact *is*.

The endpoint configuration records what is *deployed and receiving traffic*.

### **Versioning example**

```
Unity Catalog model
banking.serving.mortgage_rag_model
    ├── Version 1
    ├── Version 2
    └── Version 3

Production endpoint
mortgage-rag-prod
    ├── mortgage-rag-v2
    └── mortgage-rag-v3
```

The endpoint may direct most requests to version 2 while testing version 3 on a small portion of traffic.

This allows a controlled rollout without immediately replacing the entire production workload.

## **4. Three major ways to serve the application**

**A. Pre-provisioned Foundation Model APIs**

Invoke a supported model service without packaging your own model artifact or creating a custom model-serving endpoint.

Best for calling an existing LLM to generate or embed content.

**B. Custom Model Serving**

Serve an MLflow-packaged model, such as our `BankingRAGModel`, under a managed online endpoint.

Best for custom Python inference or models registered in Unity Catalog.

**C. Agent Runtime on Databricks Apps**

Host an entire agent server with retrieval, tools, state and application execution.

Best for new, multi-step agent applications using current Agent Bricks architecture.

Databricks currently recommends Agent Runtime for new agent applications, while Model Serving remains the relevant service for custom MLflow models and supported foundation-model endpoints.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **The architectural mistake to avoid**

These options do not all expose identical request contracts.

A custom pyfunc model may accept `dataframe_records`.

A foundation model may accept chat messages.

An AgentKit server may accept session-based agent invocations.

The client must use the correct contract for the service.

# **Part II — Foundation Model APIs versus Custom Model Serving**

## **5. Foundation Model APIs**

Databricks Foundation Model APIs provide access to supported models, including Databricks-hosted and externally integrated model families.

The broad capacity choices are:

| Serving choice         | How capacity is obtained                      | Typical use                                            |
| ---------------------- | --------------------------------------------- | ------------------------------------------------------ |
| Standard pay-per-token | Shared, usage-based                           | Development and flexible demand                        |
| Priority pay-per-token | Higher admission priority on supported models | Latency-sensitive workloads without dedicated capacity |
| Provisioned throughput | Allocated model inference capacity            | Sustained or capacity-sensitive workloads              |

Databricks documents Priority requests with `service_tier="priority"` for supported model services. Provisioned throughput is the option for dedicated serving capacity and associated performance commitments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+2



### **Important distinctions**

**Priority does not mean dedicated capacity.** It changes admission priority relative to standard best-effort traffic, subject to the provider's service behavior.

**Provisioned throughput is not automatically cheaper.** Its economics depend on utilization, traffic shape, and capacity pricing.

**A supported pre-provisioned model does not require logging your own MLflow model first.**

## **6. A foundation-model inference request**

For our banking RAG application, the retrieved policy passages can be sent to a compatible chat-model service.

```
import osfrom databricks_openai import DatabricksOpenAIclient = DatabricksOpenAI()response = client.chat.completions.create(    model=os.environ["DATABRICKS_CHAT_MODEL"],    messages=[        {            "role": "system",            "content": (                "You are a read-only banking policy "                "assistant. Answer using provided "                "evidence only."            )        },        {            "role": "user",            "content": (                "Evidence:\n"                "[E1] Fictional policy: income "                "documents are required.\n\n"                "Question: What documentation "                "is required?"            )        }    ],    max_tokens=500)print(response.choices[0].message.content)
```

This illustrates a model service that supports the Chat Completions API.

Selected models may instead require or support other interfaces, such as Responses-style or provider-specific APIs. Parameters and response shapes should be verified for the exact model.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **What this call does not do**

It does not automatically retrieve approved policy documents.

It does not establish employee authorization.

It does not validate whether generated claims are supported.

Those remain responsibilities of the surrounding RAG application.

## **7. Custom Model Serving**

The alternative is to deploy our MLflow `BankingRAGModel` from Lesson 4.1.

That model already encapsulates:

```
Input validation
→ Authorized AI Search retrieval
→ Context assembly
→ Foundation Model API
→ Structured-output validation
→ Citation resolution
```

The client sends a business request to the custom serving endpoint.

The endpoint runs that application logic.

### **Compare both invocation patterns**

| Dimension           | Direct foundation-model call    | Custom RAG model endpoint                       |
| ------------------- | ------------------------------- | ----------------------------------------------- |
| Client supplies     | Prompt/messages                 | Business question and context fields            |
| Retrieval           | Client/app must implement       | Can be inside model wrapper                     |
| Business validation | Client/app responsibility       | Can be in packaged application                  |
| Model governance    | Model-service access            | Custom endpoint plus underlying resource access |
| Output format       | Model/API-specific              | Packaged model contract                         |
| Versioning          | Model service and prompt config | MLflow model version plus dependencies          |

Neither is universally better.

For a simple web application, it may be preferable to host the RAG logic in an application server that calls Foundation Model APIs directly.

For an established MLflow pyfunc deployment, custom Model Serving can provide a governed online inference interface.

# **Part III — Authentication and Authorization**

## **8. Authentication before inference**

A serving endpoint is a protected service.

A client must authenticate using a supported Databricks authentication mechanism, such as OAuth credentials or an appropriate access token.

The runtime also enforces endpoint permissions.

For serving endpoint access, Databricks documents ACL levels including `CAN QUERY` and `CAN MANAGE`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Two identities**

Our banking application has two relevant security identities.

**Caller:** The employee or client service invoking the endpoint.

**Runtime:** The service identity running the packaged model and accessing AI Search or Foundation Model APIs.

They are not automatically identical.

A `CAN QUERY` grant means a principal may invoke an endpoint. It does not necessarily mean that principal should be allowed to retrieve every source accessible to the endpoint's runtime identity.

### **Banking security invariant**

Before retrieving documents:

\\[ \operatorname{CanRead}(u,d) = \text{true} \\]

must be established by trusted controls for the user \\(u\\) and document \\(d\\), or by the explicitly defined application access model.

A high-privilege endpoint must not become a workaround for a user's missing source permissions.

## **9. Safe credential management**

Avoid embedding credentials in:

- Source code.
- MLflow input examples.
- Model signatures.
- Prompt templates.
- Notebook outputs.
- Traces.
- Git repositories.

Use the supported Databricks service identity, OAuth workflow, secret management, or runtime resource binding appropriate to the deployment.

Databricks documents explicit resource-access configuration for custom serving endpoints.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Endpoint permission example**

A permissions administrator can grant a user or group `CAN QUERY` through the Serving UI, CLI or Permissions API.

Conceptually:

```
Endpoint: mortgage-rag-prod
Caller role: CAN QUERY
Administration role: CAN MANAGE
```

The application should reserve `CAN MANAGE` for operational administrators who truly need to change serving configuration.

# **Part IV — Creating and Configuring a Custom Serving Endpoint**

## **10. Deployment prerequisites**

From Lesson 4.1, assume we registered:

```
banking.serving.mortgage_rag_model
```

and verified that model version `2` contains a complete, tested MLflow pyfunc implementation.

Before creating a serving endpoint, verify:

- The registered model version exists.
- Its MLflow environment and code dependencies are correct.
- The serving identity can invoke the underlying Foundation Model API.
- It can query the permitted AI Search index.
- The deployment identity has endpoint-creation permissions.
- The expected request and response schemas are documented.

The following code is a deployment example. It will provision a billable resource if executed in an authorized workspace.

## **11. Create the endpoint using the Python SDK**

```
from databricks.sdk import WorkspaceClientfrom databricks.sdk.service.serving import (    EndpointCoreConfigInput,    ServedEntityInput)w = WorkspaceClient()MODEL_NAME = "banking.serving.mortgage_rag_model"ENDPOINT_NAME = "mortgage-rag-prod"endpoint = w.serving_endpoints.create_and_wait(    name=ENDPOINT_NAME,    config=EndpointCoreConfigInput(        served_entities=[            ServedEntityInput(                name="mortgage-rag-v2",                entity_name=MODEL_NAME,                entity_version="2",                workload_size="Small",                scale_to_zero_enabled=False            )        ]    ))
```

The SDK's endpoint creation pattern, including `EndpointCoreConfigInput`, `ServedEntityInput`, model version, workload size and scale-to-zero setting, is documented by Databricks.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Understand every setting**

| Field                    | Purpose                                   |
| ------------------------ | ----------------------------------------- |
| `name` at endpoint level | Stable addressable endpoint               |
| `served_entities`        | Models/versions deployed behind endpoint  |
| Served entity `name`     | Identifier for this deployed model target |
| `entity_name`            | Registered Unity Catalog model            |
| `entity_version`         | Specific model version                    |
| `workload_size`          | Serving resource sizing                   |
| `scale_to_zero_enabled`  | Whether idle capacity may shut down       |

The example doesn't explicitly specify a workload type. It relies on the compatible default for this custom model-serving configuration.

For a GPU-hosted neural network, workload type selection becomes a separate important requirement.

### **Why disable scale to zero?**

For latency-sensitive production endpoints, Databricks cautions that scaling to zero can introduce cold-start delays and does not guarantee immediate serving capacity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



A development endpoint used occasionally may benefit from scale to zero for cost savings.

A customer-facing application with strict responsiveness requirements may need warm capacity.

## **12. Create the endpoint using REST**

The management API is different from the inference API.

Creating a serving endpoint uses:

```
POST /api/2.0/serving-endpoints
```

Example:

```

curl -X POST \
  "${DATABRICKS_HOST}/api/2.0/serving-endpoints" \
  -H "Authorization: Bearer ${DATABRICKS_TOKEN}" \
  -H "Content-Type: application/json" \
  -d '{
    "name": "mortgage-rag-prod",
    "config": {
      "served_entities": [
        {
          "name": "mortgage-rag-v2",
          "entity_name": "banking.serving.mortgage_rag_model",
          "entity_version": "2",
          "workload_size": "Small",
          "scale_to_zero_enabled": false
        }
      ]
    }
  }'

```

`DATABRICKS_HOST` and `DATABRICKS_TOKEN` represent credentials supplied securely by the execution environment.

The REST creation request returns management information. The endpoint may require provisioning before it is ready to accept inference traffic.

### **Management API versus inference API**

| Action                            | HTTP interface                                 |
| --------------------------------- | ---------------------------------------------- |
| Create endpoint                   | `POST /api/2.0/serving-endpoints`              |
| Get endpoint status/configuration | `GET /api/2.0/serving-endpoints/{name}`        |
| Update endpoint configuration     | `PUT /api/2.0/serving-endpoints/{name}/config` |
| Query custom model                | `POST /serving-endpoints/{name}/invocations`   |

These are different operations with different permissions and request schemas.

## **13. Readiness and configuration updates**

Databricks exposes endpoint readiness states including `Ready`, `Not ready (Updating)`, `Not ready (Stopped)` and update-failed variants.

An endpoint can also be ready to serve the old configuration while its latest update has failed.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Check status**

```
endpoint = w.serving_endpoints.get(    name="mortgage-rag-prod")print(endpoint.state)
```

Do not assume that completion of a create/update HTTP request means the new model is already receiving traffic.

### **Operational lifecycle**

**Configuration submitted**

Databricks accepts the management request

**Provisioning or updating**

Build runtime, install dependencies, allocate capacity

**Readiness established**

Serving configuration becomes available

**Smoke tests**

Verify inputs, outputs, authorization and dependencies

**Production routing**

Admit the intended traffic

**Monitoring**

Track errors, performance, quality and capacity

### **Why endpoint readiness alone is insufficient**

A custom model may load and report healthy while failing at runtime because its AI Search permissions are missing.

Therefore, an operational release needs both:

1. Infrastructure readiness.
2. Application-level functional readiness.

# **Part V — Inference APIs and Payload Contracts**

## **14. Query a custom pyfunc endpoint**

Recall the MLflow pyfunc schema from Lesson 4.1.

The model accepts:

```
question: string
product_type: string
as_of_date: string
```

The REST inference API accepts a supported DataFrame scoring representation.

### **REST request**

```

curl -X POST \
  "${DATABRICKS_HOST}/serving-endpoints/mortgage-rag-prod/invocations" \
  -H "Authorization: Bearer ${DATABRICKS_TOKEN}" \
  -H "Content-Type: application/json" \
  -d '{
    "dataframe_records": [
      {
        "question": "What income documents are required?",
        "product_type": "HOME_LOAN",
        "as_of_date": "2026-11-18"
      }
    ]
  }'

```

This is a custom-model scoring payload, not a chat-message payload.

Databricks documents the `dataframe_records`, `dataframe_split` and other scoring formats for compatible custom model flavors.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Representative output**

A pyfunc implementation might return a prediction containing:

```

{
  "predictions": [
    {
      "status": "ANSWERED",
      "answer": "The applicable fictional policy requires specified income documentation.",
      "citations_json": "[{\"chunk_id\":\"HL-V4-C01\",\"document_id\":\"HOME-POLICY\",\"document_version\":4,\"section_id\":\"4.2\"}]"
    }
  ]
}

```

This response is illustrative. Actual output must match the logged model signature and the serialization behavior of the serving flavor.

## **15. Invoke with the Databricks Python SDK**

```
from databricks.sdk import WorkspaceClientw = WorkspaceClient()result = w.serving_endpoints.query(    name="mortgage-rag-prod",    dataframe_records=[        {            "question": (                "What income documents "                "are required?"            ),            "product_type": "HOME_LOAN",            "as_of_date": "2026-11-18"        }    ])print(result)
```

The Python SDK is particularly useful for Databricks notebooks, deployment tests and backend services already using Databricks credentials.

### **Important input contract**

If you use `dataframe_records`, every record must conform to the model signature.

Do not send:

```
{
  "messages": [
    {"role": "user", "content": "Hello"}
  ]
}
```

to a pyfunc model expecting DataFrame columns.

The endpoint won't automatically convert chat messages into tabular fields.

## **16. Invoke with the MLflow Deployments SDK**

An alternative is MLflow's deployment client:

```
from mlflow.deployments import get_deploy_clientdeploy_client = get_deploy_client(    "databricks")response = deploy_client.predict(    endpoint="mortgage-rag-prod",    inputs={        "dataframe_records": [            {                "question": (                    "What income documents "                    "are required?"                ),                "product_type": "HOME_LOAN",                "as_of_date": "2026-11-18"            }        ]    })print(response)
```

This is useful when a project already relies on MLflow deployment abstractions.

The REST API, Databricks SDK and MLflow Deployments SDK are different client interfaces to the underlying serving capability.

Choosing among them is mostly an integration-design decision.

## **17. Direct Foundation Model REST calls**

A supported Chat Completions endpoint uses a message-oriented request.

For example:

```

curl -X POST \
  "${DATABRICKS_HOST}/serving-endpoints/${CHAT_MODEL_ENDPOINT}/invocations" \
  -H "Authorization: Bearer ${DATABRICKS_TOKEN}" \
  -H "Content-Type: application/json" \
  -d '{
    "messages": [
      {
        "role": "system",
        "content": "Answer only from supplied evidence."
      },
      {
        "role": "user",
        "content": "Explain retrieval-augmented generation."
      }
    ],
    "max_tokens": 300
  }'

```

Databricks documents this general model invocation interface for compatible chat models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Different API, different response**

The model may return:

```
choices[0].message.content
```

and usage metadata.

A custom RAG pyfunc endpoint may instead return:

```
predictions[0].answer
```

A robust client must not assume these formats are interchangeable.

# **Part VI — Online versus Batch Inference**

## **18. Online inference**

Online inference processes a request as it arrives.

Examples:

- An employee asks a mortgage policy question.
- A banking portal needs an immediate eligibility explanation.
- A web interface requires interactive text generation.

The primary goals include:

- Low response latency.
- Adequate concurrency.
- Predictable error handling.
- Appropriate request authentication.
- Real-time or sufficiently fresh data.

Online inference is usually measured in terms of individual request latency, p95, request throughput and availability.

## **19. Batch inference**

Batch inference processes many records as a workload rather than through individual user interactions.

Examples:

- Generate standardized summaries for a daily document batch.
- Classify thousands of fictional policy clauses.
- Extract fields from a large archive of documents.
- Evaluate multiple model versions on a frozen question dataset.

Databricks supports calling compatible model serving endpoints from SQL using `ai_query`, allowing inference within data processing workflows.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **SQL inference pattern**

```

SELECT
    case_id,
    ai_query(
        'configured-summary-model',
        CONCAT(
            'Summarize this synthetic policy clause: ',
            policy_clause
        )
    ) AS summary
FROM banking.evaluation.synthetic_policy_cases;

```

This is a pattern, not a runnable query without the required table and configured compatible model service.

### **Online versus batch**

| Attribute          | Online                       | Batch                               |
| ------------------ | ---------------------------- | ----------------------------------- |
| Trigger            | Individual live request      | Scheduled or bulk dataset           |
| Goal               | Responsive interaction       | Throughput and aggregate efficiency |
| Failure handling   | Per-request error            | Retry/reprocess failed records      |
| User experience    | Often streaming or immediate | Result table or artifact            |
| Capacity profile   | Bursts and concurrency       | Large controlled workload           |
| Typical evaluation | p50/p95, availability        | Throughput, completion, cost/record |

### **Important distinction**

Submitting thousands of `.query()` calls in a Python loop is not necessarily an efficient batch-inference design.

For large datasets, use an appropriate batch execution mechanism with concurrency, quotas, retry handling and cost controls.

# **Part VII — Scaling and Concurrency**

## **20. What limits throughput?**

A request to our banking RAG service has several dependent operations:

\\[ T\_{\text{request}} \approx T\_{\text{authentication}} + T\_{\text{retrieval}} + T\_{\text{generation}} + T\_{\text{validation}} \\]

If the application makes one AI Search call and one LLM call sequentially, scaling the wrapper may not remove a bottleneck in either external service.

### **Two different bottlenecks**

**Serving-runtime bottleneck:** Insufficient CPU workers or available concurrency for application requests.

**Downstream-service bottleneck:** AI Search, Foundation Model API quotas, or tool service capacity is saturated.

You must measure both before deciding what to scale.

### **Example**

Suppose a request spends approximately:

- 30 ms validating input.
- 250 ms searching AI Search.
- 1,800 ms generating.
- 20 ms validating output.

Increasing the custom pyfunc endpoint's CPU size may have little effect if most latency comes from remote model generation.

## **21. Requests per second and concurrency**

A useful approximation comes from Little's Law:

\\[ L = \lambda W \\]

Where:

- \\(L\\) = average requests in progress.
- \\(\lambda\\) = throughput in requests per second.
- \\(W\\) = average elapsed request duration in seconds.

If an application receives 20 requests per second and average latency is 2 seconds:

\\[ L = 20 \times 2 = 40 \\]

This suggests approximately 40 concurrent requests in flight under steady-state assumptions.

It is not a precise provisioned-concurrency recommendation.

Real systems need headroom for bursts, variability, queuing and failures.

### **Concurrency and saturation**

If the arrival rate exceeds sustainable processing capacity, queues grow.

That may cause:

- Higher time to first token.
- Higher p95 latency.
- Timeout errors.
- HTTP 429 rate-limit responses.
- Increased retry traffic.

More clients do not automatically create more backend capacity.

## **22. Interactive concurrency estimator**

**Illustrative requests-in-flight planner**

Incoming requests per second

65

Average request latency (seconds)

2.0

Illustrative headroom

40%

Average in-flight requests

# **130**

Illustrative planning capacity

# **182**

A conceptual Little's Law estimate, not a Databricks configuration recommendation. Model and AI Search quotas, variable latency, worker behavior, request bursts and downstream limits must be measured separately.

## **23. Databricks serving optimization features**

Databricks documents several performance optimization capabilities for custom serving endpoints, including route optimization, autoscaling and provisioned concurrency.

Route optimization can improve the network path for high-throughput inference and has service-specific availability and configuration constraints.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Which option solves which problem?**

| Symptom                              | Candidate investigation                   |
| ------------------------------------ | ----------------------------------------- |
| Endpoint CPU saturated               | Workload sizing and replica capacity      |
| High request queuing                 | Provisioned concurrency and autoscaling   |
| High network/infrastructure overhead | Route optimization where supported        |
| AI Search is slow                    | Query/index configuration                 |
| LLM generation is slow               | Model choice, tier and output length      |
| Cold-start delays                    | Scale-to-zero and warm capacity           |
| Frequent 429 responses               | Quotas, throttling and client concurrency |
| High spend at low utilization        | Capacity-sizing and serving strategy      |

The current Foundation Model API quota documentation distinguishes input tokens per minute, output tokens per minute, requests per second and requests per hour. These limits can vary by workspace and model.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why token rate limits matter**

Two applications each make 10 requests per second.

Application A averages 500 input tokens.

Application B averages 15,000 input tokens.

Their request rates are equal, but their input-token demand is very different.

Therefore, QPS alone is insufficient for LLM capacity planning.

# **Part VIII — Streaming and Response Handling**

## **24. Why streaming matters for interactive applications**

A non-streaming request waits for the complete model response before returning it.

A streaming request can deliver output fragments incrementally.

### **Non-streaming**

```
Retrieve
   ↓
Generate entire response
   ↓
Validate
   ↓
Return complete answer
```

### **Streaming**

```
Retrieve
   ↓
Generate token fragments
   ↓
Send incremental output
   ↓
Complete generation
   ↓
Finalize response
```

Streaming can improve perceived responsiveness, particularly when the model generates a longer answer.

It does not guarantee lower total generation time.

## **25. Foundation Model API streaming**

For a compatible Databricks Chat Completions model:

```
from databricks_openai import DatabricksOpenAIimport osclient = DatabricksOpenAI()stream = client.chat.completions.create(    model=os.environ["DATABRICKS_CHAT_MODEL"],    messages=[        {            "role": "user",            "content": (                "Explain the purpose of a "                "read-only RAG assistant."            )        }    ],    max_tokens=500,    stream=True)for event in stream:    if not event.choices:        continue    delta = event.choices[0].delta    content = getattr(delta, "content", None)    if isinstance(content, str):        print(content, end="", flush=True)
```

Different model APIs may expose different event structures. This code applies to compatible Chat Completions streaming, not all Responses or provider-specific streaming interfaces.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Time to first token versus total latency**

Define:

\\[ TTFT = t\_{\text{first token}}-t\_{\text{request start}} \\]

And:

\\[ T\_{\text{complete}} = t\_{\text{last response}}-t\_{\text{request start}} \\]

A system may have acceptable TTFT but poor total completion latency because it generates many tokens slowly.

Both measurements matter.

## **26. Streaming and structured banking answers**

Consider the model starting to stream:

```
The applicant is eligible...
```

Then, later in the response, qualifying that statement:

```
...subject to documentation and formal approval.
```

If the interface displays the first fragment as a complete decision, the user may misunderstand the result.

For our banking application, the safer pattern is:

1. Stream neutral progress states if useful.
2. Generate the structured answer.
3. Validate the completed response.
4. Resolve citations.
5. Release the accepted answer.

If provisional streaming is required, the UI and backend must distinguish provisional text from the final validated result.

### **Why not stream every custom pyfunc response?**

A standard DataFrame-oriented `predict()` returns a completed prediction.

It does not automatically expose the same event-streaming behavior as a chat-model or agent server.

If streaming is an important requirement, choose a serving interface and application design that explicitly support it.

# **Part IX — Rate Limits, Retries, and Resilience**

## **27. Four important error classes**

| Category                  | Example                         | Correct response                           |
| ------------------------- | ------------------------------- | ------------------------------------------ |
| Client error              | Invalid request schema          | Fix input; do not retry unchanged          |
| Authorization error       | Missing endpoint permission     | Deny and correct privileges                |
| Transient service error   | Temporary 5xx or capacity issue | Bounded retry where safe                   |
| Capacity/rate-limit error | HTTP 429                        | Apply backoff, throttle or resize capacity |

A fifth category is especially important for GenAI:

**Application-semantic failure:** The model returns an answer, but it fails groundedness or policy validation.

That should not automatically be classified as a network error.

## **28. Bounded retries**

For read-only inference, a client may retry certain transient errors.

Example with a generic request wrapper:

```
import randomimport timedef retry_read_only_call(    fn,    *,    max_attempts=3):    for attempt in range(max_attempts):        try:            return fn()        except (            TimeoutError,            ConnectionError        ):            if attempt == max_attempts - 1:                raise            backoff = min(                2 ** attempt,                8            )            jitter = random.uniform(                0,                0.25            )            time.sleep(backoff + jitter)
```

This demonstrates bounded exponential backoff with jitter.

It is not a complete Databricks SDK retry adapter. Actual SDK exceptions, retry-after headers, endpoint deadlines and built-in retries need to be considered.

### **Retry only appropriate failures**

Do not retry:

- Authorization denials.
- Invalid schemas.
- Missing mandatory policy evidence.
- Disallowed tool calls.
- Deterministic business validation failures.

For state-changing requests, retries require durable idempotency and reconciliation.

## **29. Why 429 responses need careful diagnosis**

HTTP 429 generally indicates a rate or capacity constraint, but the limiting resource may differ.

Potential causes include:

- Workspace-level model-token quotas.
- Requests-per-second limits.
- Endpoint concurrency limits.
- Excessive client parallelism.
- Downstream service limits.

A model request with a very large prompt may exhaust input-token quota even if total request count is modest.

### **Client-side control**

A production application should enforce:

```
Maximum concurrent requests
Maximum tokens/request
Maximum retries
Maximum overall deadline
Maximum tool calls
```

If the application is overloaded, it may need to reject or queue new work rather than continuing to dispatch requests without bounds.

### **Token-based planning**

An approximate input-token demand is:

\\[ ITPM \approx N\_{\text{requests/min}} \times \overline{T}\_{\text{input/request}} \\]

Output-token demand is modeled similarly.

These estimates must be adjusted for actual usage, traffic bursts and model-specific accounting.

# **Part X — Monitoring and Observability**

## **30. Three levels of observability**

Our banking application needs operational visibility at three levels.

**Infrastructure**

Endpoint readiness, CPU, memory, replicas, request rate, queueing and failures

**Application execution**

AI Search latency, model invocation, context assembly, validation, tool usage and MLflow spans

**Business and response quality**

Groundedness, correct policy version, citation support, exception coverage, abstention and security violations

A healthy endpoint does not necessarily produce correct policy answers.

Likewise, correct answers in a small offline evaluation do not guarantee the endpoint can handle production traffic.

## **31. Databricks endpoint monitoring**

Databricks currently provides several observability mechanisms for custom Model Serving:

| Mechanism          | Information                                                    |
| ------------------ | -------------------------------------------------------------- |
| Serving UI metrics | Request rate, latency, errors, infrastructure health           |
| Service logs       | Application output and runtime errors                          |
| Build logs         | Dependency/environment initialization                          |
| OpenTelemetry      | Supported persistent metrics, logs and traces in Unity Catalog |
| Inference tables   | Supported request/response payload logging                     |
| MLflow tracing     | Model, tool and application execution spans                    |

Databricks documents the scopes and retention characteristics of these mechanisms, including short-lived UI metrics and longer-term telemetry options.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Security warning**

Inference tables and traces may contain:

- Employee questions.
- Retrieved internal policies.
- Customer information.
- Tool arguments.
- Model responses.

These records require appropriate data classification, permissions, redaction and retention.

Do not enable full payload logging for real banking traffic without reviewing those implications.

## **32. Metrics to monitor**

| Metric                       | Interpretation                              |
| ---------------------------- | ------------------------------------------- |
| Request throughput           | How much work is arriving                   |
| p50 latency                  | Typical request latency                     |
| p95 latency                  | Tail latency experienced by slower requests |
| Error rate                   | Operational failures                        |
| HTTP 429 rate                | Capacity or quota pressure                  |
| Inference duration           | Time spent inside model execution           |
| Queueing delay               | Time waiting for available capacity         |
| Time to first token          | Responsiveness of streamed generation       |
| Input/output tokens          | Model consumption                           |
| Cost per valid answer        | Effective application economics             |
| Groundedness failures        | Unsupported claims                          |
| Citation validation failures | Incorrect evidence mapping                  |
| Unauthorized access attempts | Security events                             |

### **Why inference duration and total latency differ**

The total request may include:

\\[ T\_{\text{total}} = T\_{\text{network}} + T\_{\text{queue}} + T\_{\text{model}} + T\_{\text{other}} \\]

Databricks distinguishes model-inference latency from broader round-trip latency in its serving metrics.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



If queueing dominates, changing model prompts may not solve the main problem.

## **33. MLflow tracing**

For the RAG application, enable tracing appropriate to the integration used.

```
import mlflowmlflow.set_tracking_uri("databricks")mlflow.set_experiment(    "/Shared/mortgage-rag-serving")# Enable only the integrations used.mlflow.openai.autolog()
```

If the application uses LangChain or LangGraph:

```
mlflow.langchain.autolog()
```

MLflow can help identify how long retrieval, model generation and other application stages take.

### **Example trace**

```
mortgage_policy_request
├── validate_request       14 ms
├── authorize              22 ms
├── ai_search             245 ms
├── assemble_context       18 ms
├── foundation_model     1780 ms
└── validate_output        31 ms
```

All timings are hypothetical.

The trace records the path taken. It does not prove the answer was grounded.

# **Part XI — Safe Rollout and Rollback**

## **34. Why not replace a production version immediately?**

Suppose `mortgage_rag_model` version 2 is running successfully.

Version 3 contains:

- A new model endpoint.
- A revised prompt.
- A new context-selection policy.
- Updated dependencies.

Even if version 3 performs better in offline evaluation, it may introduce production regressions.

Examples:

- Invalid response schema.
- Increased p95 latency.
- Missing exception coverage.
- Unexpected resource permission failures.
- Changes in cost.

A controlled release reduces exposure while the new version is verified.

## **35. Blue/green and canary deployment**

**Blue/green** maintains separate old and new deployment environments and redirects traffic after verification.

**Canary** initially exposes a new version to a small portion of eligible traffic.

Databricks supports multiple served model versions behind a custom endpoint with a configurable traffic split.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example canary rollout**

Illustrative rollout stages

Stage A

v2 100% · v3 0%

Stage B

v2 95% · v3 5%

Stage C

v2 75% · v3 25%

Stage D

v2 0% · v3 100%

Existing version 2

Candidate version 3

Hypothetical release stages, not an operational recommendation to move automatically through these percentages.

### **A banking-specific canary concern**

Randomly routing employee requests between versions is not always appropriate.

Different versions may behave differently on high-impact policy questions.

A safer rollout may begin with:

- Synthetic traffic.
- Internal test accounts.
- A defined low-risk employee cohort.
- Shadow evaluation that does not release candidate answers.
- Explicitly approved canary traffic.

The traffic strategy must respect data sensitivity and business risk.

## **36. Traffic configuration example**

For a custom Model Serving endpoint with both versions deployed, Databricks supports a `traffic_config` containing routes with `served_model_name` and `traffic_percentage`.

Illustrative REST configuration:

```

{
  "served_entities": [
    {
      "name": "mortgage-rag-v2",
      "entity_name": "banking.serving.mortgage_rag_model",
      "entity_version": "2",
      "workload_size": "Small",
      "scale_to_zero_enabled": false
    },
    {
      "name": "mortgage-rag-v3",
      "entity_name": "banking.serving.mortgage_rag_model",
      "entity_version": "3",
      "workload_size": "Small",
      "scale_to_zero_enabled": false
    }
  ],
  "traffic_config": {
    "routes": [
      {
        "served_model_name": "mortgage-rag-v2",
        "traffic_percentage": 95
      },
      {
        "served_model_name": "mortgage-rag-v3",
        "traffic_percentage": 5
      }
    ]
  }
}

```

This is a configuration body for the serving endpoint update API, not a complete request envelope.

Updates generally use:

```
PUT /api/2.0/serving-endpoints/{name}/config
```

and must be managed by an authorized principal.

Before applying a configuration, validate that both versions are compatible with the endpoint's request/response contract and available resources.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **37. Rollback**

Suppose version 3 causes citation-validation failures.

A rollback might direct all traffic to version 2.

However, **traffic rollback is only sufficient if version 2's dependencies are still compatible**.

Consider:

```
Version 2 expects:
  policy chunk schema v2

Version 3 migration changed:
  policy chunk schema v3
```

If the shared index no longer exposes fields required by version 2, simply routing traffic back may not restore functionality.

### **Rollback must consider**

- Model artifact version.
- Prompt revision.
- Index/schema compatibility.
- Foundation Model endpoint.
- Unity Catalog function signatures.
- Dependencies.
- Runtime configuration.
- Authentication and permissions.

### **Rollback invariant**

A release candidate should have a tested restoration path for the complete serving configuration, not just the model version.

# **Part XII — Production Banking Deployment Walkthrough**

## **38. End-to-end deployment scenario**

Our fictional organization wants to deploy the mortgage-policy assistant to internal employees.

The requirements are:

- Answer authorized mortgage-policy questions.
- Preserve policy versions, numeric details and exceptions.
- Return validated citations.
- Use a compatible Foundation Model API.
- Meet a hypothetical p95 latency target of four seconds.
- Prevent unauthorized access to restricted documents.
- Support controlled rollback.
- Track operational and quality metrics.

### **Recommended deployment sequence**

1

**Verify model package**

Check source code, dependencies, signatures and input examples

2

**Confirm resource access**

Test AI Search and model invocation using the actual runtime identity

3

**Create staging endpoint**

Deploy an immutable, tested model version

4

**Perform integration tests**

Validate retrieval, citations, failures and authorization

5

**Load-test**

Measure p95 latency, throughput, errors and quota pressure

6

**Enable safe observability**

Configure health metrics, traces and permitted logging

7

**Select release strategy**

Direct cutover, low-risk canary or blue/green

8

**Monitor candidate**

Inspect regressions, latency, cost and security events

9

**Promote or roll back**

Advance only when acceptance criteria pass

10

**Record release identity**

Capture model, prompt, index, dependency and endpoint versions

A successful endpoint creation is only one milestone in this process.

## **39. Deployment acceptance tests**

| Test                                 | Expected result                                   |
| ------------------------------------ | ------------------------------------------------- |
| Endpoint status                      | Correct deployed configuration is ready           |
| Valid synthetic policy question      | Grounded answer with valid citations              |
| No applicable source                 | Controlled abstention                             |
| Unauthorized employee request        | Denial before restricted content enters the model |
| Historical policy question           | Correct applicable version, where supported       |
| Invalid request schema               | Validation error                                  |
| Unavailable AI Search service        | Controlled operational failure                    |
| Model response truncated             | No accepted incomplete answer                     |
| Citation ID unknown                  | Rejected or safely repaired                       |
| High concurrent load                 | Within measured capacity objectives               |
| Service principal missing permission | Denial rather than privilege escalation           |
| Candidate model version regression   | Detectable through evaluation/monitoring          |
| Rollback                             | Compatible previous version serves correctly      |

### **A failure that should block release**

Suppose the new model's groundedness score improves, but it occasionally retrieves a restricted customer record for a general employee.

That is not an acceptable trade-off.

Confidentiality violations belong to mandatory security gates, not optional quality metrics.

## **40. An operational SLO example**

An SLO is a measurable service-level objective.

For illustration, a banking team could define:

| Measure                        | Hypothetical objective                                |
| ------------------------------ | ----------------------------------------------------- |
| Availability                   | At least 99.9% over an agreed period                  |
| p95 latency                    | Under 4 seconds                                       |
| Valid structured response rate | At least 99.5%                                        |
| Unauthorized source disclosure | Zero observed violations; mandatory enforcement tests |
| Required-citation resolution   | 100% for accepted answers                             |
| Policy-version applicability   | 100% on reviewed release tests                        |

These are proposed teaching targets, not actual Databricks service guarantees or an approved bank's requirements.

### **Service metrics versus application metrics**

An endpoint can meet its availability target while producing unsupported answers.

Therefore, infrastructure SLOs and application-quality SLOs must be tracked separately.

# **Part XIII — Architectural Trade-offs**

## **41. Deployment decision matrix**

| Requirement                                   | Preferred starting point                |
| --------------------------------------------- | --------------------------------------- |
| Call an existing Databricks-hosted chat model | Foundation Model APIs                   |
| Need variable-use model inference             | Standard or Priority pay-per-token      |
| Require dedicated model capacity              | Provisioned throughput                  |
| Serve an MLflow-packaged Python predictor     | Custom Model Serving                    |
| Serve a stateful, tool-enabled agent          | Agent Runtime                           |
| Invoke a deployed model from Python           | Databricks SDK or compatible client     |
| Integrate a custom model with another system  | REST scoring API                        |
| Perform inference across a dataset            | Suitable SQL/batch inference approach   |
| Improve high-volume custom-serving routing    | Evaluate route optimization             |
| Reduce development endpoint idle cost         | Consider scale to zero                  |
| Meet tight production latency objectives      | Maintain appropriate warm capacity      |
| Deploy a new model safely                     | Staging, canary or blue/green           |
| Diagnose serving failures                     | Endpoint health, logs and MLflow traces |

### **Four decisions that should not be confused**

**Model choice:** Which model provides the required capability?

**Serving choice:** Which infrastructure should execute it?

**Invocation choice:** Which API contract should the client use?

**Release choice:** How should changes reach production safely?

A scenario may require reasoning across all four.

# **Part XIV — Certification Exam Reasoning**

## **42. How to approach deployment questions**

The certification often presents symptoms or requirements rather than simply asking for an API name.

Use the following reasoning sequence.

### **A. Identify the artifact**

Is the request about:

- A registered MLflow model?
- A foundation model?
- A whole agent application?
- A dataset requiring batch inference?

### **B. Identify the execution interface**

Does the caller need:

- DataFrame scoring?
- Chat Completions?
- Responses-style messages?
- Agent session invocations?
- SQL-based batch inference?

### **C. Identify the operational requirement**

Is the priority:

- Latency?
- Throughput?
- Cost?
- Access control?
- Streaming?
- Monitoring?
- Release safety?

### **D. Select the smallest appropriate solution**

Avoid recommending dedicated model capacity for a low-traffic experiment merely because provisioned throughput exists.

Avoid recommending a generic pyfunc endpoint when the scenario specifically requires a stateful, durable agent runtime.

## **43. Scenario-to-answer patterns**

| Exam scenario                                               | Correct reasoning                                       |
| ----------------------------------------------------------- | ------------------------------------------------------- |
| Model is registered but cannot be queried online            | Deploy it to a serving endpoint                         |
| Need an endpoint for an MLflow custom model                 | Custom Model Serving                                    |
| Need a supported existing LLM without deploying its weights | Foundation Model APIs                                   |
| Interactive model request uses the wrong payload            | Match the endpoint's inference contract                 |
| Need to query a model from a notebook                       | Databricks SDK or compatible client                     |
| Need batch inference over Delta rows                        | Consider SQL `ai_query` or suitable batch processing    |
| Traffic spikes cause 429 responses                          | Inspect quotas, concurrency and downstream capacity     |
| Endpoint idle cost is high in development                   | Evaluate scale to zero                                  |
| First request after idle is slow                            | Investigate cold starts                                 |
| Latency dominated by remote LLM                             | Optimize model and prompt before increasing wrapper CPU |
| Need higher model availability without dedicated capacity   | Evaluate supported Priority tier                        |
| Need allocated model capacity                               | Provisioned throughput                                  |
| A candidate model is ready for limited production exposure  | Canary or blue/green                                    |
| Serving endpoint is ready but RAG requests fail             | Investigate external resource permissions               |
| A new version causes regressions                            | Roll back a tested compatible configuration             |
| Need to understand latency and errors                       | Endpoint metrics, telemetry and MLflow traces           |

## **44. Common exam traps**

**Trap 1 — A registered model is automatically online.** Incorrect. Registration and deployment are separate stages.

**Trap 2 — A foundation-model endpoint and a custom pyfunc endpoint have identical request formats.** Incorrect. The former may use chat messages; the latter uses its packaged scoring contract.

**Trap 3 — Endpoint readiness guarantees downstream services are accessible.** Incorrect. AI Search and Foundation Model API dependencies can still fail.

**Trap 4 — Scale to zero is always optimal for production.** Incorrect. Cold-start delays and capacity availability can undermine latency requirements.

**Trap 5 — Increasing custom-serving CPU always fixes RAG latency.** Incorrect. Remote inference or retrieval may dominate.

**Trap 6 — A higher QPS quota guarantees enough token capacity.** Incorrect. Input/output token quotas are separate constraints.

**Trap 7 — Streaming always reduces total inference time.** Incorrect. Its primary benefit is earlier incremental delivery.

**Trap 8 — An HTTP 200 response guarantees a useful answer.** Incorrect. The application must inspect response status, content and validation results.

**Trap 9 — Any error should trigger a retry.** Incorrect. Authorization and schema failures generally require correction, not repetition.

**Trap 10 — A canary rollout guarantees source compatibility.** Incorrect. Model and index versions must remain compatible.

**Trap 11 — Endpoint permissions automatically enforce document-level authorization for every employee.** Incorrect. Application/source access remains a separate requirement.

**Trap 12 — Production monitoring is equivalent to offline evaluation.** Incorrect. Monitoring tracks real serving behavior; evaluation measures expected quality against defined cases.

# **Part XV — Final Architecture Mental Model**

## **45. From registered artifact to reliable online service**

**Model or agent artifact**

MLflow package, foundation model, or agent project

**Serving selection**

Custom Model Serving, Foundation Model API, or Agent Runtime

**Runtime configuration**

Model version, serving capacity, dependencies and scaling

**Authorization**

Caller access, runtime identity and external resource permissions

**Inference interface**

Correct REST/SDK request and response contract

**Execution**

Retrieval, generation, tools and postprocessing

**Validation**

Schema, groundedness, citations and applicable business rules

**Observability**

Metrics, logs, MLflow tracing and permitted inference logging

**Release management**

Staged deployment, canary, monitoring and rollback

The main lesson is that an online endpoint is only the execution surface.

A dependable production application also requires correct packaging, compatible requests, properly scoped resource permissions, adequate capacity, meaningful monitoring and a reversible release process.

## **46. Official documentation**

[Create Custom Model Serving Endpoints](https://docs.databricks.com/aws/en/machine-learning/model-serving/create-manage-serving-endpoints?utm_source=chatgpt.com)Endpoint creation, served entities, workload sizing and configuration updates

[Query Custom Model Serving Endpoints](https://docs.databricks.com/aws/en/machine-learning/model-serving/score-custom-model-endpoints?utm_source=chatgpt.com)REST, MLflow Deployments SDK and scoring payload formats

[Foundation Model APIs](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/?utm_source=chatgpt.com)Standard usage, provisioned throughput and inference choices

[Priority Pay-per-Token](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/priority-mode?utm_source=chatgpt.com)Priority model inference and capacity trade-offs

[Foundation Model API Limits and Quotas](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/limits?utm_source=chatgpt.com)Token quotas, request limits and model-serving resource constraints

[Monitor Model Quality and Endpoint Health](https://docs.databricks.com/aws/en/machine-learning/model-serving/monitor-diagnose-endpoints?utm_source=chatgpt.com)Metrics, logs, inference tables and telemetry

[Optimize Serving Endpoints for Production](https://docs.databricks.com/aws/en/machine-learning/model-serving/production-optimization?utm_source=chatgpt.com)Scaling, route optimization, concurrency and load testing

[Deploy Agents on Databricks](https://docs.databricks.com/aws/en/agents/deploy?utm_source=chatgpt.com)Current Agent Bricks and Agent Runtime deployment architecture

## **47. Lesson 4.2 — Key takeaways**

1. **Serving endpoints expose managed, authenticated inference services.**
2. Registered models, served entities and endpoints are distinct concepts.
3. Foundation Model APIs, custom Model Serving and Agent Runtime serve different needs.
4. REST, Python SDK and MLflow deployment clients must use the appropriate request schema.
5. Online inference prioritizes responsive requests; batch inference prioritizes bulk processing efficiency.
6. Scaling must account for both the application runtime and downstream model/search services.
7. QPS, concurrency and token quotas are different capacity constraints.
8. Streaming improves incremental response delivery but does not guarantee lower total latency.
9. Authentication, endpoint permissions and end-user source authorization must be handled separately.
10. Production observability requires infrastructure metrics, application traces and quality evaluation.
11. A canary or blue/green rollout reduces deployment exposure but does not replace compatibility tests.
12. **Rollback should restore a complete, tested configuration rather than only changing the model version.**
