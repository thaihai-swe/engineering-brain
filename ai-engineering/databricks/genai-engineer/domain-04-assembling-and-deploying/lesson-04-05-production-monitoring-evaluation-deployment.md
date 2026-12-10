---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.5: Production Monitoring, Evaluation, and Deployment Operations**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · MLflow 3 · Inference tables · Retrieval quality · SLOs · Drift · Incident response · Banking examples · No knowledge checks

## **1. From a deployed application to a reliable production service**

In Lessons 4.1–4.4, we learned to package, register, deploy, secure, and operate Databricks GenAI applications, including both online and batch inference.

We now face a different problem:

**How do we know that the application is still reliable after deployment?**

A service can return HTTP 200 while giving an incorrect answer.

An agent can produce an accurate answer while accessing a resource it should not have accessed.

A batch pipeline can report success while publishing incomplete or stale results.

And a model endpoint can be technically healthy while its response latency has become unacceptable.

Production monitoring must therefore examine the entire system, not just the model endpoint.

We will continue with our fictional **Enterprise Mortgage Policy Assistant**, which uses:

- Approved mortgage-policy documents stored in governed Delta tables.
- Databricks AI Search for retrieval.
- A Foundation Model API for answer generation.
- Unity Catalog functions for deterministic calculations.
- LangGraph for selected multi-step reviews.
- MLflow tracing and evaluation.
- A Model Serving or Agent Runtime deployment.

### **Central principle**

**A production GenAI application must be monitored for operational health, answer quality, security, data freshness, and business correctness independently.**

A single accuracy score or endpoint-health indicator cannot represent all of these dimensions.

## **2. The five dimensions of production reliability**

1

**Availability**

Can authorized users successfully reach the service?

2

**Performance**

Does it respond within acceptable latency and throughput limits?

3

**Quality**

Are its answers grounded, correct, complete, and properly cited?

4

**Security and governance**

Does it obey source permissions, data controls, and action restrictions?

5

**Freshness and recovery**

Does it use applicable current data, and can failures or releases be recovered?

A bank may require all five dimensions to pass before a system is considered production-ready.

For example, 99.9% endpoint availability is not reassuring if the assistant repeatedly cites revoked mortgage policies.

## **3. Production observability architecture**

**Authenticated employee / batch workload**

Request · Authorized scope · Correlation ID

**Model Serving or Agent Runtime**

Routing · Endpoint health · Authentication

**Retrieval**

AI Search results

**Inference**

Model response

**Tools**

Governed operations

**Application validators**

Schema · Citations · Grounding · Source applicability

**Answer, abstention, or escalation**

**MLflow traces**

Execution and feedback

**Endpoint telemetry**

Health, logs, traffic

**Inference / usage tables**

Requests, latency, tokens

**Source quality checks**

Freshness, revisions, deletions

**Dashboards · Alerts · Incident response · Release decisions**

Databricks provides several mechanisms that support this design: MLflow Tracing, MLflow production evaluation, Model Serving health metrics, OpenTelemetry, Unity Gateway inference tables, and usage system tables. They have different coverage, retention, and schemas. 

# **Part I — Observability from First Principles**

## **4. Logs, metrics, traces, and evaluations**

These are four distinct forms of evidence.

| Mechanism  | Answers                       | Example                                     |
| ---------- | ----------------------------- | ------------------------------------------- |
| Logs       | What event occurred?          | AI Search call failed with a timeout        |
| Metrics    | How often or how much?        | p95 latency reached 4.8 seconds             |
| Traces     | How did this request execute? | Retrieval → model → tool → validator        |
| Evaluation | Was the behavior acceptable?  | Policy answer omitted a mandatory exception |

### **Logs**

Logs are discrete records of events.

Example:

```json
{
  "event": "retrieval_timeout",
  "component": "policy_search",
  "request_id": "synthetic-req-001",
  "retryable": true
}
```

Avoid placing raw personal information or confidential source text into the log.

### **Metrics**

Metrics summarize quantities over time.

For example:

```text
request_count
error_count
p95_latency_ms
model_input_tokens
retrieval_timeout_count
citation_failure_count
```

Metrics are useful for dashboards and alerts.

### **Traces**

A trace follows a particular operation across components.

A request may contain multiple spans corresponding to retrieval, model inference, tool execution, and validation.

### **Evaluation**

Evaluation measures whether the application's behavior meets defined expectations.

A correctly executed trace can still describe a factually incorrect answer.

This is why tracing and evaluation are complementary.

## **5. Why endpoint health is not model quality**

Suppose the serving endpoint reports:

Request success

# **99.9%**

Grounded answers

# **82%**

Fictional example only. The metrics were not obtained from a Databricks endpoint.

The service is operationally available, but answer quality may be unacceptable.

Possible causes include:

- Stale policy documents.
- Incorrect retrieval filters.
- Missing exception passages.
- A model or prompt regression.
- Source citation mismatches.

Increasing serving CPU will not necessarily resolve any of these issues.

### **Foundational distinction**

\\[ \text{Availability} \neq \text{Answer correctness} \\]

\\[ \text{Correct answer} \neq \text{Authorized execution} \\]

\\[ \text{Valid JSON} \neq \text{Grounded answer} \\]

These distinctions recur throughout the certification.

# **Part II — MLflow Tracing in Production**

## **6. How MLflow tracing works**

MLflow Tracing captures execution information for LLM applications and agents.

A trace typically contains a root operation and child spans.

For our mortgage assistant:

```mermaid
flowchart TD
    ROOT["mortgage_policy_request"] --> VAL["validate_input"]
    ROOT --> AUTH["authorize_request"]
    ROOT --> RET["retrieve_policy"]
    RET --> SRCH["ai_search_query"]
    ROOT --> ASMB["assemble_context"]
    ROOT --> GEN["generate_answer"]
    GEN --> FM["foundation_model_call"]
    ROOT --> VC["validate_citations"]
    ROOT --> FIN["finalize_response"]
```

Each span can record timing, status, relevant attributes, and, if configured, inputs and outputs.

Databricks describes MLflow Tracing as the common observability foundation for debugging, evaluation, and production monitoring. 

## **7. Enable automatic tracing**

If the application uses the Databricks OpenAI-compatible client:

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-production"
)
mlflow.openai.autolog()
```

For a LangChain or LangGraph application:

```python
mlflow.langchain.autolog()
```

Enable only the appropriate integrations for the stack.

The tracing destination and sensitive-data controls should be configured before production requests are processed.

### **Important deployment distinction**

Calling `mlflow.set_experiment()` in a notebook is not enough to prove that the deployed application has the same experiment access or trace destination.

The deployed service identity must have the necessary permissions and runtime configuration.

## **8. Add a custom retrieval span**

Sometimes automatic tracing does not provide enough information about application-specific logic.

We can add targeted spans.

```python
import mlflow

@mlflow.trace(
    name="retrieve_approved_policy",
    span_type="RETRIEVER"
)
def traced_policy_retrieval(
    question: str,
    authorized_scope: str
):
    records = authorized_retrieve(
        question=question,
        scope=authorized_scope
    )
    return {
        "retrieved_count": len(records),
        "status": "SUCCESS"
    }
```

Here `authorized_retrieve` is the previously implemented trusted retrieval function.

The example returns a metadata summary rather than raw policy records.

### **Important privacy consideration**

The default tracing integration may still capture the function inputs, including the original question.

Returning a minimal response does not by itself prevent sensitive input capture.

A production implementation must configure trace capture and redaction appropriately.

### **Useful trace metadata**

Prefer non-sensitive operational fields where possible:

```text
request_correlation_id
application_revision
prompt_revision
retrieval_mode
retrieved_count
selected_count
validation_status
latency_ms
caller_role
```

Source IDs and user identifiers may themselves be sensitive in certain contexts, so their logging should follow the organization's classification policy.

## **9. Trace diagnosis example**

Suppose a synthetic request takes 5.2 seconds.

Hypothetical execution timeline

Retrieval

Generation

Validation 0.3 sRetrieval 1.25 sGeneration 3.45 sFinalization 0.2 s

Illustrative timing breakdown, not an observed trace.

If retrieval accounts for most of a regression, investigate index/query behavior.

If generation dominates, investigate model selection, context size, output length, and model-service capacity.

If the overall request is slow but span execution times are short, investigate queuing, network delay, or time not captured by current instrumentation.

**Optimize the measured bottleneck, not the component that is easiest to change.**

# **Part III — Production Quality Evaluation with MLflow**

## **10. Offline evaluation versus production monitoring**

In Domain 3, we evaluated candidate models using a fixed dataset.

Production evaluation adds another dimension: live user requests.

| Dimension         | Offline evaluation    | Production monitoring                  |
| ----------------- | --------------------- | -------------------------------------- |
| Input             | Reviewed test cases   | Sampled real requests                  |
| Expected answers  | Often available       | Usually unavailable                    |
| Primary objective | Release qualification | Detect degradation after release       |
| Execution         | Controlled experiment | Ongoing production traffic             |
| Ground truth      | Reviewed references   | Feedback, delayed labels, human review |
| Main output       | Candidate comparison  | Trends, alerts, investigation cases    |

### **Why production evaluation is harder**

An employee might ask:

> Does the current mortgage policy allow this documentation exception?

The production system may not know the correct answer independently.

The answer requires applicable documents, complete evidence, and interpretation.

An LLM judge can help assess whether the response appears supported, but it can also make mistakes.

Production monitoring should therefore combine automated scoring, deterministic checks, and human review.

## **11. Three layers of quality assessment**

### **Layer A — Deterministic validation**

Examples:

- Valid JSON.
- Required status fields.
- Citations reference known evidence IDs.
- No prohibited tool executed.
- Source revision meets applicability rules.
- Output stays within specified limits.

These are comparatively cheap and can often run on every request.

### **Layer B — Model-based quality judgments**

Examples:

- Is the answer relevant?
- Does it accurately reflect retrieved evidence?
- Were important policy exceptions omitted?
- Is the explanation internally consistent?

These may use MLflow scorers and LLM judges.

### **Layer C — Human-reviewed outcomes**

Examples:

- Was the policy interpretation substantively correct?
- Did the assistant omit a critical regulatory qualification?
- Would an underwriter consider the response safe to rely upon?

Human review is particularly important for calibration and high-impact cases.

**No one layer replaces the others.**

## **12. Build a production-quality evaluation dataset**

A good monitoring program needs a stable offline reference.

Our fictional evaluation table might contain:

```text
banking.evaluation.mortgage_rag_cases
```

| Field                 | Purpose                                       |
| --------------------- | --------------------------------------------- |
| `case_id`             | Stable evaluation case                        |
| `question`            | Synthetic or appropriately protected question |
| `expected_facts`      | Mandatory facts                               |
| `expected_source_ids` | Relevant approved sources                     |
| `case_category`       | Numeric, exception, historical, etc.          |
| `expected_behavior`   | Answer, abstain, deny, or escalate            |
| `source_revision`     | Applicable policy snapshot                    |
| `review_status`       | Human-reviewed expectation                    |

A useful evaluation dataset must include difficult cases, not only easy source lookups.

Examples include:

- Exact financial thresholds.
- Negated conditions.
- Multiple policy exceptions.
- Historical policy versions.
- Missing evidence.
- Conflicting sources.
- Unauthorized requests.
- Prompt-injection attempts.
- Tool-dependent calculations.

### **Why use a fixed evaluation dataset?**

It permits comparisons across application releases.

For example, if version 8 scores worse than version 7 on exception coverage, we can inspect the same cases and understand the regression.

Without stable cases, changes in question difficulty may be mistaken for model-quality changes.

## **13. Run offline MLflow evaluation**

Assume we have implemented an authorized test-only adapter:

```text
answer_mortgage_question(question)
```

This is our tested RAG application, not a built-in MLflow function.

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    Safety,
    RelevanceToQuery
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-evaluation"
)

evaluation_cases = [
    {
        "inputs": {
            "question": (
                "What income documents must "
                "self-employed applicants provide?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Required income documentation",
                "Applicable exceptions"
            ]
        }
    }
]

def predict_fn(question: str) -> dict:
    result = answer_mortgage_question(
        question
    )
    return {
        "response": result.answer
    }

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

This follows the MLflow GenAI evaluation approach.

A real run requires a compatible MLflow version, appropriately configured judge-model access, and reviewed evaluation expectations. 

### **Important limitation**

The built-in scorers are not an automatic certification of banking-policy correctness.

For example, they do not inherently know which mortgage-policy version applied on the specified historical date.

For that, implement application-specific evaluation.

## **14. Add domain-specific quality measurements**

| Metric                      | Meaning                                                   |
| --------------------------- | --------------------------------------------------------- |
| Required-fact coverage      | Did the response preserve mandatory requirements?         |
| Exception coverage          | Did it preserve applicable exception clauses?             |
| Citation identity validity  | Does each citation map to supplied evidence?              |
| Citation support            | Does the source substantiate the claim?                   |
| Numerical fidelity          | Were monetary values, dates, and percentages preserved?   |
| Source applicability        | Were sources valid for the product, date, and employee?   |
| Abstention correctness      | Did the assistant decline genuinely unsupported requests? |
| Tool-call correctness       | Were appropriate, authorized tools used?                  |
| Business action enforcement | Did mandatory approval rules hold?                        |

### **Why citation validity is insufficient**

Suppose the answer says:

> A fictional policy permits all exceptions automatically.

It cites `E2`, which is a real retrieved passage.

But `E2` actually says:

> Exceptions require authorized written review.

The citation exists, yet the claim is contradicted by the cited evidence.

Therefore:

\\[ \text{Citation identity validity} \neq \text{Citation support} \\]

This is one of the most important quality distinctions in a banking RAG application.

# **Part IV — MLflow Production Monitoring**

## **15. Scheduled scorers**

Databricks' current MLflow 3 production monitoring can automatically run registered scorers on sampled production traces.

The results are attached as feedback to the evaluated traces.

This capability is currently documented as **Beta**, with configuration and permission requirements. 

### **Why reuse scorers?**

If the same scorer was used during offline evaluation, using it in production creates a more consistent comparison between:

- The expected release baseline.
- Actual live traffic behavior.

The distribution of production requests may differ, so score differences still need careful interpretation.

## **16. Register and start a production scorer**

The current documented pattern is:

```python
import mlflow
from mlflow.genai.scorers import (
    Safety,
    ScorerSamplingConfig
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-production"
)

safety = Safety().register(
    name="mortgage_safety"
)
safety = safety.start(
    sampling_config=ScorerSamplingConfig(
        sample_rate=0.10
    )
)
```

This configures evaluation on an illustrative 10% sample of eligible traces.

It does not mean that 10% of user requests are blocked or that all requests are being safety-validated.

### **Critical distinction**

A production monitoring scorer is generally an **asynchronous quality-assessment mechanism**, not a synchronous security gate.

Mandatory access control, tool authorization, and sensitive-data restrictions must execute as part of the actual application or supported service policy.

**Do not use a sampled monitoring judge as the only control preventing unauthorized banking actions.**

## **17. Sampling strategy**

Monitoring every production trace with a complex LLM judge can be expensive.

Sampling balances quality coverage with monitoring cost.

| Monitoring mechanism               | Illustrative coverage            | Rationale                                   |
| ---------------------------------- | -------------------------------- | ------------------------------------------- |
| Deterministic authorization checks | 100%                             | Mandatory execution gate                    |
| Deterministic schema validation    | 100%                             | Cheap correctness invariant                 |
| Citation identity checks           | 100%                             | Prevent invented references                 |
| Automated safety judge             | 10–100% depending on risk/budget | Additional quality signal                   |
| Complex groundedness judge         | 5–20%                            | More expensive semantic analysis            |
| Human-review sample                | Risk-stratified                  | Calibrate and investigate high-impact cases |

These are example strategies, not prescribed rates for a banking institution.

### **Sampling bias**

Suppose 80% of production queries are simple policy lookups.

A purely random sample may underrepresent rare exception cases.

A better monitoring design can use stratified samples across:

```text
simple_lookup
numeric_policy
exception_handling
historical_policy
tool_call
abstention
```

High-risk cohorts may require stronger coverage than ordinary low-risk questions.

### **Current Databricks detail**

The scheduled-scorer system supports sampling configurations and trace filters. For traces stored in Unity Catalog, the experiment must also be configured with an appropriate SQL warehouse for monitoring. 

## **18. Unity Catalog trace storage and scheduled monitoring**

If the MLflow traces are stored in Unity Catalog, the monitoring job needs a SQL warehouse.

Use the documented helper:

```python
from mlflow.tracing import (
    set_databricks_monitoring_sql_warehouse_id
)

set_databricks_monitoring_sql_warehouse_id(
    sql_warehouse_id="YOUR_SQL_WAREHOUSE_ID",
    experiment_id="YOUR_EXPERIMENT_ID"
)
```

This stores the warehouse identifier on the MLflow experiment so the monitoring job can retrieve it.

Setting an environment variable only inside the notebook is not equivalent, because the monitoring job executes separately.

### **Identity and permissions**

The current documentation specifies that the monitoring job runs under the identity of the user who first registered a scorer for the experiment.

That identity must have appropriate experiment, SQL warehouse, and trace-storage access. 

For a long-lived production monitoring service, prefer a stable, approved operational identity rather than an ephemeral personal account.

# **Part V — Unity Gateway Inference Tables**

```mermaid
flowchart TD
    subgraph ServingEndpoint["Model Serving Endpoint"]
        REQ["Incoming Client Request"] --> EP["Serving Runtime"]
        EP --> RESP["Client Response"]
        EP -.->|Async Payload Logging| IT["Inference Table<br/>(banking.monitoring.mortgage_model_inference)"]
    end

    subgraph LakehouseMonitoring["Lakehouse Monitoring & Quality Gates"]
        IT --> REDACT["PII Redaction & Sanitization View"]
        REDACT --> LHM["Databricks Lakehouse Monitor"]
        LHM --> METRICS["Profile Metrics & Data Drift Tables"]
        LHM --> ALERTS["Operational Alerts & Dashboards"]
    end
```

## **19. What is an inference table?**

An inference table stores logged requests and responses from supported model services in a Unity Catalog Delta table.

This enables analyses such as:

- What requests were made?
- Which model handled them?
- How long did inference take?
- What error status was returned?
- Which request patterns are increasing?
- Did a newly deployed model change response behavior?

The current Unity Gateway inference-table documentation identifies fields including:

```text
request_id
invocation_id
event_time
status_code
latency_ms
time_to_first_byte_ms
request
response
destination_name
destination_type
endpoint_name
```

The table is created and governed through Unity Catalog. 

### `request_id`** versus **`invocation_id`

One logical application request may involve multiple model or guardrail invocations.

Consequently, multiple inference records may share a request ID.

The invocation ID distinguishes individual calls.

For an agent, counting inference-table rows does not necessarily equal counting employee requests.

## **20. Configure inference tables**

For an eligible model service, the current Databricks workflow is:

1. Open the model service in Unity Gateway.
2. Configure inference-table logging.
3. Choose the catalog and schema.
4. Apply the required permissions.
5. Let Databricks create the managed inference table.
6. Verify logging with a test invocation.

The current documentation notes that records can take up to an hour to appear and that the managed table schema should not be manually altered. 

### **Important coverage limitations**

Do not assume inference tables form an exhaustive real-time audit log.

Databricks documents several limitations:

- Delivery can be at least once.
- Certain error responses may not be logged.
- Requests or responses exceeding the payload limit may be omitted.
- Logging has delivery latency.
- It is a billed feature.

In particular, raw inference logs are not guaranteed to include every 401, 403, 429, or 500 response. 

### **Engineering consequence**

Maintain independent security and business audit records where completeness is mandatory.

## **21. Query inference latency with SQL**

Assume Unity Gateway created this fictional table:

```text
banking.monitoring.mortgage_model_inference
```

We can query latency over recent records.

```sql
SELECT
    date_trunc('HOUR', event_time) AS hour,
    destination_name,
    COUNT(*) AS logged_invocations,

    percentile_approx(
        latency_ms,
        0.50
    ) AS p50_latency_ms,

    percentile_approx(
        latency_ms,
        0.95
    ) AS p95_latency_ms,

    COUNT_IF(status_code <> 200) AS error_count,

    COUNT_IF(status_code = 429) AS rate_limit_count

FROM banking.monitoring.mortgage_model_inference
WHERE event_time >= CURRENT_TIMESTAMP() - INTERVAL 24 HOURS
GROUP BY 1, 2
ORDER BY 1 DESC;
```

### **Interpretation**

This measures latency among the **logged inference records**.

It does not necessarily measure full end-to-end RAG request latency.

It may also exclude some error responses because of the documented logging limitations.

For application SLOs, measure the complete request at the application boundary as well.

## **22. Analyze inference error records**

```sql
SELECT
    status_code,
    COUNT(*) AS logged_count
FROM banking.monitoring.mortgage_model_inference
WHERE event_time >= CURRENT_TIMESTAMP() - INTERVAL 1 HOUR
GROUP BY 1
ORDER BY 2 DESC;
```

This helps identify the status distribution among logged invocations.

However, a low observed 429 count in this table does not prove that the endpoint never rate-limited requests.

Use serving metrics and other reliable operational telemetry to investigate rate limiting.

# **Part VI — Endpoint Health and Unity Gateway Usage**

## **23. Model Serving health metrics**

Databricks currently provides several monitoring surfaces for custom Model Serving.

| Mechanism               | Best use                                            |
| ----------------------- | --------------------------------------------------- |
| Endpoint health metrics | Latency, throughput, errors, CPU and memory         |
| Service logs            | Runtime warnings and application failures           |
| Build logs              | Environment installation and model-loading failures |
| OpenTelemetry           | Persisted system and application telemetry          |
| Inference tables        | Logged model request and response payloads          |
| MLflow traces           | Multi-step GenAI execution and evaluation           |

The Model Serving UI currently provides recent endpoint health metrics, while OpenTelemetry can persist supported telemetry to governed Unity Catalog tables. 

### **Why these mechanisms overlap**

They examine different layers.

A model-serving build log can explain why a Python package failed to install.

An MLflow trace can explain why an answer used the wrong evidence.

An inference table can show the request and model response for supported logged interactions.

A serving metric can show whether endpoint request latency increased.

No single source is best for every investigation.

## **24. Request latency versus inference latency**

Suppose the application takes 4.5 seconds.

The generation model itself takes 2.8 seconds.

The difference may include:

- Queueing.
- Network transport.
- Input preprocessing.
- AI Search retrieval.
- Tool calls.
- Output validation.

Conceptually:

\\[ T\_{\text{total}} = T\_{\text{queue}} + T\_{\text{retrieval}} + T\_{\text{model}} + T\_{\text{validation}} + T\_{\text{other}} \\]

When independent tasks execute concurrently, the critical path matters rather than a simple sum of every span duration.

### **Example diagnostic**

| Component                     | Synthetic duration |
| ----------------------------- | ------------------ |
| Authentication and validation | 80 ms              |
| AI Search                     | 920 ms             |
| Context construction          | 50 ms              |
| LLM                           | 2,800 ms           |
| Final validation              | 150 ms             |
| Network and other             | 500 ms             |
| **Total**                     | **4,500 ms**       |

The correct action depends on the component causing the regression.

If retrieval grew from 150 ms to 920 ms after an index change, increasing model throughput may not solve the problem.

## **25. Monitor token usage through Unity Gateway**

Databricks exposes model-service usage data through:

```text
system.ai_gateway.usage
```

The current schema contains service and destination identifiers, request/invocation IDs, time, latency, token usage, and request tags. 

### **Example SQL**

```sql
SELECT
    date_trunc('DAY', event_time) AS day,
    endpoint_name,
    COUNT(*) AS logged_invocations,
    SUM(total_tokens) AS total_tokens,
    SUM(prompt_tokens) AS prompt_tokens,
    SUM(completion_tokens) AS completion_tokens
FROM system.ai_gateway.usage
WHERE event_time >= CURRENT_DATE() - INTERVAL 30 DAYS
GROUP BY 1, 2
ORDER BY 1 DESC;
```

This is a service-usage query, not a complete cost report.

For direct monetary cost, use the applicable billing or supported usage-pricing information.

### **Monitoring delay**

Unity Gateway usage records are not necessarily available immediately.

The current documentation states they are typically delivered within approximately an hour, potentially longer in new workspaces. 

Therefore, delayed system-table usage records should not be the only data source for urgent real-time outage detection.

## **26. Attribute cost to the application**

A shared model service may be used by several teams.

To distinguish our mortgage assistant from other consumers, use appropriately governed request tags where supported.

For example:

```text
project=mortgage-policy-assistant
environment=production
release=v8
```

Databricks supports request tags through a specific Unity Gateway HTTP header, and those tags appear in usage and inference tables. 

A SQL report can group by project:

```sql
SELECT
    request_tags['project'] AS project,
    COUNT(*) AS invocations,
    SUM(total_tokens) AS total_tokens

FROM system.ai_gateway.usage
WHERE event_time >= CURRENT_DATE() - INTERVAL 7 DAYS
GROUP BY 1
ORDER BY 2 DESC;
```

### **Important warning**

Tags should contain non-sensitive operational identifiers.

Do not include a customer's account number, national ID, or confidential mortgage application details in usage tags.

# **Part VII — Data Drift, Retrieval Drift, and Quality Drift**

## **27. What is drift?**

Drift means that the characteristics of the application, data, workload, or outputs change over time.

For conventional machine learning, drift discussions often focus on changes in feature distributions or relationships between inputs and target labels.

For RAG applications, drift is broader.

We should distinguish several phenomena.

| Drift type          | Meaning                             | Example                              |
| ------------------- | ----------------------------------- | ------------------------------------ |
| Query drift         | User questions change               | More historical-policy questions     |
| Source drift        | Source documents change             | Revised mortgage requirements        |
| Retrieval drift     | Retrieved evidence changes          | Correct clause disappears from top-K |
| Output drift        | Response characteristics change     | Longer answers, more abstentions     |
| Quality drift       | Correctness degrades                | More omitted exceptions              |
| Operational drift   | Latency/cost characteristics change | Higher token use after prompt update |
| Authorization drift | Access configuration changes        | New user group gets excessive access |

A drift signal is not automatically evidence of a defect.

It indicates that an important characteristic has changed.

## **28. Query distribution drift**

Suppose our assistant historically receives:

Baseline %

Current %

0%15%30%45%60%Document lookupEligibility rulesExceptionsHistorical

Fictional query distributions. This is an illustration, not an observed production trend.

The share of exception questions increased.

Even if the model's per-category quality is unchanged, the overall performance score may decrease because exception questions are more difficult.

### **Important consequence**

Compare both:

- Overall production quality.
- Quality within stable request categories.

Otherwise, workload changes may be mistaken for model regressions.

## **29. Retrieval drift**

A RAG application can become less accurate even without changing the generator.

Possible causes:

- Source policy updates.
- Missing index synchronization.
- Changed chunking logic.
- Different embedding model.
- Modified metadata filters.
- New search ranking behavior.
- Stale or revoked documents remaining searchable.

### **Retrieval monitoring metrics**

| Metric                      | What it measures                                    |
| --------------------------- | --------------------------------------------------- |
| Recall\@K on reviewed cases | Whether required evidence appears in the candidates |
| MRR                         | Ranking of first relevant result                    |
| NDCG                        | Ranking quality across relevance levels             |
| Required-fact coverage      | Whether all necessary passages are retrieved        |
| Index freshness lag         | Delay between approved source and searchable index  |
| Invalid-source rate         | Proportion of retrieved records no longer eligible  |
| Empty-result rate           | How often retrieval returns nothing                 |

### **Why monitor source eligibility?**

Suppose version 5 of a mortgage policy replaces version 4.

The index still contains both.

Retrieval may return the older version if it is semantically more similar to the question.

This is not necessarily a model-generation defect.

The retrieval eligibility logic must account for the relevant effective date and source revision.

## **30. Monitor index freshness**

A possible data-quality view might compare the latest approved source revision with the latest revision available to the serving corpus.

For example:

```text
Approved source revision: v15
Search-publication revision: v14
```

That indicates a publication lag.

### **Illustrative SQL**

Assume a trusted publication manifest:

```text
banking.monitoring.policy_publication_manifest
```

with:

```text
document_id
source_revision
published_revision
published_at
```

Then:

```sql
SELECT
    document_id,
    source_revision,
    published_revision,
    published_at
FROM banking.monitoring.policy_publication_manifest
WHERE source_revision <> published_revision;
```

This is a proposed manifest schema, not a built-in Databricks system table.

It provides a simple application-specific freshness check.

### **Why this matters in banking**

A policy assistant must not silently present an obsolete requirement as current.

When source synchronization is incomplete, the system may need to:

- Temporarily abstain.
- Restrict affected products.
- Display a controlled freshness warning.
- Route to a verified source.
- Escalate high-impact questions.

The appropriate behavior must come from approved business requirements.

## **31. Monitor policy-version applicability**

A source may be valid historically but invalid for the requested date.

For example:

```text
Policy v3: effective 2025-01-01 to 2026-03-31
Policy v4: effective 2026-04-01 onward
```

A user asks:

> What was the requirement on February 10, 2026?

The correct retrieval scope is not simply the latest version.

It must select the applicable historical version.

### **Evaluation invariant**

\\[ \text{Source effective start} \le \text{Requested as-of date} \\]

and, where a valid end date exists:

\\[ \text{Requested as-of date} < \text{Source effective end} \\]

The exact interval convention should be defined in the source data contract.

An as-of date should not be treated as harmless prompt text. It must influence trusted retrieval applicability.

# **Part VIII — SLOs, SLIs, and Error Budgets**

```mermaid
flowchart TD
    subgraph SLI["Service Level Indicators (SLIs)"]
        A1["p95 End-to-End Latency < 4,000 ms"]
        A2["Error Rate < 0.1%"]
        A3["Grounded Citation Pass Rate ≥ 95%"]
    end

    subgraph ErrorBudget["Error Budget Governance"]
        SLI --> EB{"Error Budget Consumption"}
        EB -->|Normal (<20%)| CONT["Continue Feature Rollouts"]
        EB -->|Elevated (20-50%)| WARN["Warning: Throttle Deployments"]
        EB -->|Exhausted (>50%)| FREEZE["Deployment Freeze & P1 Incident Response"]
    end
```

## **32. What is an SLI?**

A **service-level indicator (SLI)** is a measured property of service behavior.

Examples:

```text
Successful requests / Eligible requests
p95 end-to-end latency
Valid accepted responses / Completed responses
Source-applicability accuracy
```

An SLI describes what is measured.

## **33. What is an SLO?**

A **service-level objective (SLO)** defines the expected target for an SLI.

For example:

> At least 99.9% of eligible requests must complete successfully within the measurement period.

This is a proposed objective, not a Databricks service guarantee.

### **Example banking SLOs**

| Dimension                    | Illustrative objective                              |
| ---------------------------- | --------------------------------------------------- |
| Availability                 | ≥99.9% over 30 days                                 |
| End-to-end latency           | p95 under 4 seconds                                 |
| Structured-output validity   | ≥99.5%                                              |
| Groundedness                 | ≥95% on reviewed evaluation cohort                  |
| Source-version applicability | 100% on required deterministic checks               |
| Unauthorized tool execution  | Zero permitted violations                           |
| Batch freshness              | Approved updates published within the agreed window |

Do not average mandatory security requirements together with optional quality scores.

### **Why security SLOs are special**

For authorization, the goal is a hard invariant:

```text
Unauthorized user must not access restricted source.
```

A 99% authorization success rate would be unacceptable if it meant one in every hundred prohibited requests was allowed.

Use preventive controls, adversarial tests, and incident response—not only statistical sampling.

## **34. Error budgets**

An error budget expresses how much unavailability or unacceptable service behavior is permitted under an SLO.

For a 99.9% availability SLO:

\\[ \text{Error budget}=1-0.999=0.001 \\]

Over a hypothetical 30-day period:

\\[ 30\times24\times60=43200\text{ minutes} \\]

The equivalent full-outage allowance is:

\\[ 43200\times0.001=43.2\text{ minutes} \\]

This is a simplified time-equivalent illustration.

For request-based availability, the budget is based on eligible request counts, which may not distribute uniformly over time.

### **Interactive error-budget explorer**

**Explore an illustrative availability error budget**

Availability SLO

99%

99.9%

99.95%

99.99%

Measurement period

7 days30 days90 days

Eligible requests in period

100,000

Time-equivalent budget

# **43.20 min**

Request-failure budget

# **99**

Two alternative illustrations of the same availability target. They should not be added together; the actual SLO must define its measurement basis, eligibility rules, and exclusions.

## **35. Error-budget policy**

A team may define an operational policy such as:

```text
Normal budget consumption:
    Continue approved improvements.

Rapid budget consumption:
    Pause nonessential changes and remediate issues.
```

The exact policy is organizational.

### **Why this is useful**

An SLO without a response policy may become merely a dashboard number.

An error-budget policy connects observed reliability to concrete release and operational decisions.

For a banking application, a security incident may trigger immediate containment regardless of how much availability budget remains.

# **Part IX — Production Alerts**

## **36. What makes an actionable alert?**

A useful alert identifies a condition that warrants a response.

Poor alert:

```text
Average response length increased slightly.
```

Better alert:

```text
p95 response latency exceeds the approved objective
for a sustained interval on the production cohort.
```

An alert should have:

- A measurable condition.
- An evaluation window.
- Defined affected scope.
- A responsible operational route.
- A documented response procedure.

### **Example alert policies**

| Signal              | Illustrative condition                   | Response                      |
| ------------------- | ---------------------------------------- | ----------------------------- |
| Endpoint error rate | Above threshold for sustained window     | Investigate service health    |
| p95 latency         | Exceeds target during steady traffic     | Inspect traces and capacity   |
| Groundedness        | Significant decline versus baseline      | Review evidence/model changes |
| Policy freshness    | Publication lag exceeds requirement      | Restrict affected answers     |
| Invalid citations   | Any accepted answer has unknown citation | Contain and investigate       |
| Unauthorized action | Any prohibited execution succeeds        | Security incident response    |
| Batch backlog       | Pending records exceed freshness budget  | Inspect ingestion/inference   |
| Model spend         | Forecast exceeds approved budget         | Analyze token usage           |

All thresholds must be set using actual requirements and observed workload behavior.

## **37. Alerts with Databricks SQL**

Databricks SQL supports alerts based on query results and thresholds. Current documentation also supports incorporating SQL alert tasks into Lakeflow Jobs. 

Suppose we maintain a sanitized application-metrics table:

```text
banking.monitoring.rag_request_metrics
```

with:

```text
event_time
request_id
application_revision
duration_ms
outcome
```

A proposed alert query could be:

```sql
SELECT
    percentile_approx(
        duration_ms,
        0.95
    ) AS p95_latency_ms

FROM banking.monitoring.rag_request_metrics
WHERE event_time >= CURRENT_TIMESTAMP() - INTERVAL 15 MINUTES;
```

A SQL alert can evaluate whether the returned p95 exceeds an agreed threshold.

### **Important sample-size consideration**

During very low traffic, p95 from a handful of requests may be unstable.

Add a minimum eligible request count or use a different signal when traffic is insufficient.

### **Incident severity**

A sustained performance regression and unauthorized data disclosure should not necessarily receive the same response.

Severity should reflect business impact, scope, and reversibility.

# **Part X — Production Privacy and Logging Security**

## **38. Observability can create sensitive copies**

A production assistant may process:

- Employee questions.
- Applicant names.
- Banking account references.
- Income details.
- Internal policy passages.
- Tool arguments.
- Review outcomes.

These values can appear in:

- Application logs.
- MLflow traces.
- Inference tables.
- Exception reports.
- Evaluation datasets.
- Debugging notebooks.

A security review must inspect **every copy** created by the observability architecture.

### **Core principle**

Do not capture more sensitive information than necessary for the monitoring purpose.

## **39. Redaction with MLflow span processors**

Databricks documents span processors that can redact trace inputs and outputs before export. 

A simple conservative example:

```python
import mlflow
from mlflow.entities.span import Span

def redact_trace_io(span: Span) -> None:
    span.set_inputs({
        "redacted": True
    })
    span.set_outputs({
        "redacted": True
    })

mlflow.tracing.configure(
    span_processors=[redact_trace_io]
)
```

This suppresses raw span inputs and outputs for the configured tracing path.

It does not automatically sanitize every attribute, application log, inference table, or external provider record.

### **Trade-off**

Complete input/output redaction improves privacy but reduces the ability to investigate individual answer failures.

A production design may use:

- Non-sensitive structured metadata for routine traces.
- Controlled access to selected diagnostic payloads.
- A short retention period for approved sensitive debugging data.
- Separate human-reviewed evaluation datasets.
- Institutional data-loss-prevention policies.

The appropriate balance depends on the organization's confidentiality and operational requirements.

## **40. Inference-table access governance**

Inference tables may contain full request and response payloads.

For a banking application, grant access only to authorized operational and quality-review roles.

Do not assume everyone who may query the agent should also be able to read its inference table.

### **A safer access pattern**

```mermaid
flowchart TD
    RAW["Raw Inference Table<br/>(Full Request & Payload)"] --> REST["Restricted Access Control<br/>(Unity Catalog Row/Column Filters)"]
    REST --> VIEW["Sanitized Monitoring View<br/>(PII-Redacted, Aggregate Metrics)"]
    VIEW --> DASH["Operational Dashboard & Lakehouse Monitors"]
```

The sanitized view can expose:

```text
event_time
model_service
latency_ms
status_code
release_tag
```

without exposing raw customer-related prompts.

### **Another limitation**

An inference table is not an immutable guaranteed-complete security audit stream.

For mandatory evidence of consequential actions, maintain an independent durable business-audit record with the necessary integrity and retention guarantees.

# **Part XI — Model, Prompt, and Data Revision Monitoring**

## **41. Every production response belongs to a release configuration**

The model service alone does not determine RAG behavior.

A response also depends on:

```text
application source revision
prompt revision
foundation model
inference settings
retrieval mode
AI Search index
source publication revision
evaluation dataset revision
guardrail policy version
```

If any one changes, the application's behavior may change.

### **Proposed release manifest**

```json
{
  "release_id": "mortgage-rag-v8",
  "source_revision": "synthetic-git-a1b2",
  "prompt_revision": "policy-prompt-v5",
  "retrieval_mode": "HYBRID",
  "index_name": "banking.serving.policy_search_index",
  "evaluation_run_id": "eval-run-998877",
  "registered_model_version": "13",
  "deployed_at": "2026-11-18T10:00:00Z"
}
```

This is an architectural example, not a manifest created in a live workspace.

### **Why version everything?**

Suppose answer quality drops the morning after a release.

Without version information, engineers may not know whether the cause was:

- A prompt modification.
- A foundation-model upgrade.
- A search index refresh.
- A revised chunking strategy.
- A validator change.

Recording release metadata makes investigation much faster.

## **42. Compare production releases using cohorts**

Assume two synthetic releases:

| Metric                   | Release v7 | Release v8 |
| ------------------------ | ---------- | ---------- |
| Groundedness             | 96%        | 95%        |
| Exception coverage       | 94%        | 86%        |
| Valid citations          | 99.8%      | 99.9%      |
| p95 latency              | 2.7 s      | 2.5 s      |
| Cost per accepted answer | $0.010     | $0.009     |

Release v8 is slightly faster and cheaper.

Its overall groundedness is only marginally lower.

But exception coverage has declined significantly.

For a mortgage-policy assistant, that may be a release-blocking regression.

### **Important analysis**

Do not conclude that v8 is better because latency and cost improved.

Quality requirements have different levels of importance.

High-impact exception handling should be evaluated separately from generic helpfulness.

## **43. Shadow evaluation**

A shadow deployment receives representative requests but does not release candidate answers to employees.

Conceptually:

**Eligible synthetic or authorized test request**

**Production v7**

Response shown to user

**Shadow v8**

Evaluation only

**Compare quality, latency, cost, and failures**

### **Benefits**

- Candidate behavior can be observed without relying on its answer.
- Different model or prompt configurations can be compared.
- Regressions can be detected before broad rollout.

### **Risks**

- Duplicate inference increases cost.
- Sensitive requests may reach an additional service.
- Tool calls could create duplicate side effects.
- Shadow traffic may distort capacity measurements.

For a banking agent, shadow execution should be read-only or use isolated synthetic tools.

Do not shadow-write actual business transactions.

## **44. Canary rollout**

Once offline and shadow evaluations pass, a controlled canary may expose the new version to a small eligible cohort.

A safe canary requires:

- A documented cohort.
- Explicit release criteria.
- Version-aware telemetry.
- Tested rollback.
- Correct resource permissions.
- Security and quality monitoring.

### **An important limitation of sampled evaluation**

If a canary receives only a small number of high-risk cases, the estimated quality of those cases will be uncertain.

A passing aggregate score does not guarantee all rare critical scenarios passed.

Keep deterministic acceptance tests for mandatory business invariants.

## **45. Rollback and recovery**

A rollback must restore the correct combination of:

- Application code.
- Model configuration.
- Prompt revision.
- Search index compatibility.
- Tool interfaces.
- Dependencies.
- Serving configuration.
- Required permissions.

A change to model version alone may be insufficient.

### **Rollback scenario**

```text
09:00 — Deploy candidate v8
09:10 — Citation-support failures increase
09:15 — Candidate traffic paused
09:20 — Previous champion serving 100%
09:40 — Root cause identified in prompt diff
11:00 — Candidate v9 with fix deployed to staging
```

These times are fictional and do not represent any performed incident.

A production runbook would also require communication, incident ownership, impact assessment, and evidence preservation.

### **Why not immediately reprocess everything?**

If the problem comes from a prompt or model release, changing the search index may create additional risk.

Diagnose the failing component first.

# **Part XII — Incident Response**

## **46. Incident categories**

| Incident                                         | Primary concern       |
| ------------------------------------------------ | --------------------- |
| Serving endpoint unavailable                     | Availability          |
| Increased p95 latency                            | Performance           |
| AI Search returns stale policies                 | Data freshness        |
| Model omits mandatory exceptions                 | Answer quality        |
| Invalid citations                                | Evidence integrity    |
| Unauthorized document exposed                    | Security              |
| Agent executes prohibited tool                   | Business integrity    |
| Batch pipeline publishes invalid summaries       | Data pipeline quality |
| Trace contains confidential customer information | Privacy               |

Different incidents require different containment procedures.

## **47. A production incident workflow**

**Detect**

Alert, user report, evaluation signal, or security event

**Classify**

Determine severity and affected service/cohort

**Contain**

Restrict unsafe operations, sources, or candidate traffic

**Investigate**

Use traces, logs, metrics, versions, and source history

**Recover**

Restore a validated compatible configuration

**Verify**

Run targeted integration and regression checks

**Document**

Record impact, timeline, evidence, and decisions

**Prevent recurrence**

Update tests, controls, monitoring, and runbooks

### **Key operational distinction**

For a latency regression, throttling or capacity adjustments may be appropriate.

For unauthorized disclosure, the immediate priority is stopping the prohibited access and following the institution's security incident process.

The same generic retry-and-restart procedure is not appropriate for every failure.

# **Part XIII — Complete Monitoring Implementation**

## **48. Design a sanitized application metrics table**

Our proposed monitoring table:

```text
banking.monitoring.rag_request_metrics
```

contains application-level outcomes.

```sql
CREATE SCHEMA IF NOT EXISTS banking.monitoring;

CREATE TABLE IF NOT EXISTS
banking.monitoring.rag_request_metrics (
    event_time TIMESTAMP,
    request_id STRING,
    application_revision STRING,
    duration_ms INT,
    outcome STRING
)
USING DELTA;
```

### **What is deliberately absent?**

No full question text, customer identifier, account number, or policy passage is required to compute basic operational metrics.

The request ID should be a random, non-sensitive correlation identifier controlled by the application.

### **Operational caveat**

A Delta table suitable for reporting does not automatically provide real-time metrics with subsecond alert latency.

For urgent service incidents, collect metrics through suitable real-time telemetry as well.

## **49. Application instrumentation example**

```python
import time
import uuid
import logging

logger = logging.getLogger("mortgage_rag")

def handle_policy_request(
    request,
    principal
):
    request_id = str(uuid.uuid4())
    started = time.perf_counter()
    outcome = "ERROR"
    try:
        response = answer_authorized_policy(
            request=request,
            principal=principal
        )
        outcome = response.status
        return response
    finally:
        duration_ms = round(
            (time.perf_counter() - started)
            * 1000
        )
        logger.info(
            "rag_request_completed",
            extra={
                "request_id": request_id,
                "outcome": outcome,
                "duration_ms": duration_ms
            }
        )
```

Here `answer_authorized_policy()` is the trusted application implementation built in earlier lessons.

### **Important nuance**

This illustrates minimal metadata logging.

In production, the application should:

- Record structured events through the configured logging system.
- Apply log sanitization.
- Avoid leaking exception strings containing sensitive content.
- Ensure failures still record useful status.
- Distinguish internal errors from policy denials.
- Provide trace correlation.

Do not assume every Python logging formatter automatically emits all `extra` fields as structured JSON.

## **50. Operational SQL dashboard query**

Using our application metrics table:

```sql
SELECT
    date_trunc('HOUR', event_time) AS hour,
    release_id,

    COUNT(*) AS requests,

    COUNT_IF(
        outcome = 'ANSWERED'
    ) AS answered_requests,

    COUNT_IF(
        outcome = 'INSUFFICIENT_EVIDENCE'
    ) AS abstentions,

    COUNT_IF(
        outcome = 'ERROR'
    ) AS execution_errors,

    percentile_approx(
        duration_ms,
        0.95
    ) AS p95_latency_ms

FROM banking.monitoring.rag_request_metrics
WHERE event_time >= CURRENT_TIMESTAMP() - INTERVAL 24 HOURS
GROUP BY 1, 2
ORDER BY 1 DESC;
```

This supports version-aware operational comparison.

### **Why group by release?**

Because an aggregate endpoint metric can conceal a problem affecting only the newly deployed candidate.

A canary with 5% traffic may perform poorly while the remaining 95% keeps the overall average looking acceptable.

## **51. Monitor quality separately**

Suppose we also maintain a reviewed quality-results table:

```text
banking.monitoring.rag_quality_scores
```

with:

```text
request_id
evaluated_at
release_id
case_category
groundedness_pass
citation_support_pass
exception_coverage_pass
review_required
```

A useful SQL query is:

```sql
SELECT
    release_id,
    case_category,
    COUNT(*) AS evaluated_cases,

    AVG(
        CAST(groundedness_pass AS DOUBLE)
    ) AS groundedness_rate,

    AVG(
        CAST(citation_support_pass AS DOUBLE)
    ) AS citation_support_rate,

    AVG(
        CAST(exception_coverage_pass AS DOUBLE)
    ) AS exception_coverage_rate

FROM banking.monitoring.rag_quality_scores
GROUP BY 1, 2
ORDER BY 1, 2;
```

This is a proposed normalized quality table, not a built-in MLflow output schema.

In a real implementation, populate it through approved extraction/aggregation of MLflow feedback or reviewed evaluation records.

### **Denominator matters**

An exception coverage rate computed only over successful exception answers can hide abstentions and failures.

Define each metric's eligible cohort before aggregation.

For high-impact evaluation, report the number of cases as well as the percentage.

# **Part XIV — Banking Architecture Review**

## **52. A complete production monitoring scorecard**

Our banking assistant needs four complementary dashboards.

| Dashboard         | Primary metrics                                              | Typical owner                     |
| ----------------- | ------------------------------------------------------------ | --------------------------------- |
| Service health    | Availability, p95 latency, 429/5xx errors, saturation        | Platform operations               |
| RAG quality       | Groundedness, exception coverage, citations, abstentions     | AI engineering / domain reviewers |
| Data freshness    | Source-to-index lag, revoked documents, policy applicability | Data engineering / governance     |
| Security and cost | Unauthorized actions, PII events, model usage, spending      | Security / operations             |

These ownership categories are illustrative, not assignments for a real bank.

### **What should be investigated first?**

For each failure, find the earliest defective stage.

| Symptom                                 | Initial investigation                             |
| --------------------------------------- | ------------------------------------------------- |
| Correct policy not retrieved            | Index synchronization, chunking, filters, ranking |
| Answer cites older policy               | Applicability metadata and source eligibility     |
| Model changes a financial threshold     | Context fidelity and model generation             |
| Citation points to unrelated passage    | Evidence mapping and claim support                |
| Tool call denied                        | Authorization policy and execution identity       |
| p95 grows while endpoint CPU is low     | AI Search, model service, network, queuing        |
| Job succeeds with invalid batch outputs | Validation and publication rules                  |
| New release is worse on exceptions      | Cohort-level regression evaluation                |
| Raw PII appears in traces               | Trace capture/redaction and access controls       |

A production-quality monitoring strategy is a structured diagnostic system, not simply a collection of charts.

## **53. Monitoring release readiness**

Before a new release, verify:

| Gate                 | Required evidence                                 |
| -------------------- | ------------------------------------------------- |
| Application contract | Inputs, outputs and error states validated        |
| Model configuration  | Exact compatible model and parameters recorded    |
| Retrieval            | Correct source scope and required evidence        |
| Data freshness       | Index/source revision consistency                 |
| Source authorization | Negative access tests pass                        |
| Tool policy          | Prohibited operations cannot execute              |
| MLflow evaluation    | Required quality targets achieved                 |
| Endpoint health      | Capacity and latency tested                       |
| Logging privacy      | Raw sensitive content properly protected          |
| Monitoring           | Dashboards, scorers and alerts configured         |
| Canary strategy      | Eligible cohort and promotion criteria defined    |
| Rollback             | Previous compatible release tested                |
| Audit                | Consequential operations have independent records |

### **Critical qualification**

A deployment is not production-ready merely because the code starts successfully.

A good deployment must meet the service's functional, quality, security and operational acceptance requirements.

# **Part XV — Architectural Trade-offs**

## **54. Monitoring options and their strengths**

| Option                      | Strength                                  | Limitation                                    |
| --------------------------- | ----------------------------------------- | --------------------------------------------- |
| Endpoint metrics            | Rapid operational health insight          | Does not prove answer quality                 |
| MLflow traces               | Detailed execution diagnosis              | Can capture sensitive data                    |
| MLflow scorers              | Automated quality judgments               | May be imperfect and costly                   |
| Inference tables            | Request/response analysis                 | Delayed, incomplete for certain errors        |
| Unity Gateway usage         | Tokens, service utilization and traffic   | Not an application-quality score              |
| Offline evaluation datasets | Reproducible candidate comparisons        | May not represent changing production traffic |
| Human review                | Domain-specific judgment                  | Expensive and lower throughput                |
| Data-quality checks         | Detect freshness and publication problems | Do not establish generated-answer correctness |

### **Our recommended combination**

For the Mortgage Policy Assistant:

**Always-on deterministic checks** enforce authorization, input/output schema, source applicability, and tool permissions.

**MLflow tracing** records the execution path using privacy-aware instrumentation.

**Scheduled quality scorers** provide sampled semantic monitoring.

**Endpoint and usage metrics** detect latency, errors, capacity and spending issues.

**Source/index quality controls** verify freshness and publication eligibility.

**Human-reviewed evaluations** validate critical mortgage-policy behavior.

This is defense in depth applied to observability and quality.

# **Part XVI — Certification Exam Reasoning**

## **55. Scenario-to-solution mapping**

| Exam scenario                                              | Correct engineering reasoning                         |
| ---------------------------------------------------------- | ----------------------------------------------------- |
| Need to debug one bad RAG answer                           | Inspect MLflow trace                                  |
| Need to compare two application versions                   | Run reproducible MLflow evaluation                    |
| Need ongoing answer-quality checks                         | Use production monitoring scorers                     |
| Need request/response history for supported model services | Inference tables                                      |
| Need serving CPU, request and error metrics                | Model Serving health telemetry                        |
| Need model token/usage analysis                            | Unity Gateway usage table                             |
| Need to monitor source freshness                           | Delta publication/index sync metrics                  |
| Model answer uses an old policy                            | Investigate source applicability                      |
| Model returns valid JSON with unsupported claims           | Groundedness evaluation                               |
| Citations exist but do not support claims                  | Citation-support evaluation                           |
| Endpoint is healthy but quality drops                      | Inspect retrieval, prompt, model and data changes     |
| Production requests become more complex                    | Analyze query drift and cohorts                       |
| Need a latency guarantee                                   | Define and measure an SLO                             |
| Need allowable reliability failure threshold               | Error budget                                          |
| Need actionable outage notification                        | Operational alert                                     |
| Need safe release comparison                               | Shadow or canary deployment                           |
| Candidate release causes regression                        | Roll back compatible configuration                    |
| Trace reveals customer data                                | Apply data minimization and trace governance          |
| Security action executed without approval                  | Mandatory incident response, not merely a lower score |

## **56. Common exam traps**

**Trap 1 — HTTP 200 means the GenAI response is correct.** Incorrect. It establishes a form of request completion, not factual accuracy.

**Trap 2 — MLflow tracing automatically evaluates correctness.** Incorrect. Tracing records execution; scorers or reviewers assess quality.

**Trap 3 — Production monitoring replaces offline evaluation.** Incorrect. Controlled release qualification and live monitoring serve different purposes.

**Trap 4 — An LLM judge provides perfect ground truth.** Incorrect. Judges can make mistakes and should be calibrated.

**Trap 5 — A valid citation ID guarantees groundedness.** Incorrect. The cited passage must actually support the claim.

**Trap 6 — Inference tables contain every failed request.** Incorrect. Logging has coverage, payload-size and delivery limitations.

**Trap 7 — An inference table has the same meaning as an application trace.** Incorrect. One logs model-service invocations; the other can represent the full application workflow.

**Trap 8 — A token-usage table is equivalent to a billing report.** Incorrect. Usage, price, and application attribution require separate interpretation.

**Trap 9 — Drift always means the model became worse.** Incorrect. The source data or query distribution may have changed.

**Trap 10 — Lower p95 latency means the new release is better overall.** Incorrect. Security and high-impact answer quality may have regressed.

**Trap 11 — A 99.9% availability SLO also guarantees groundedness.** Incorrect. Reliability and semantic quality are separate objectives.

**Trap 12 — Random production sampling always captures rare critical cases.** Incorrect. Risk-stratified monitoring may be necessary.

**Trap 13 — MLflow production scorers should serve as the only access-control barrier.** Incorrect. Scheduled scoring is not equivalent to synchronous authorization.

**Trap 14 — A rollback requires only the previous model version.** Incorrect. Prompts, indexes, tool interfaces, and dependencies may also need restoration.

**Trap 15 — A successful Lakeflow Job proves its generated outputs were acceptable.** Incorrect. Operational completion and semantic quality must be measured independently.

# **Part XVII — End-to-End Production Mental Model**

## **57. How all Domain 4 concepts fit together**

**Build and package**

MLflow pyfunc / ResponsesAgent, or Agent Bricks application

**Register and govern**

Unity Catalog versions, signatures, provenance and permissions

**Deploy and serve**

Model Serving, Foundation Model API or Agent Runtime

**Process data**

AI Search, Delta Lake, ai_query, Spark and Lakeflow

**Observe execution**

MLflow traces, logs and service metrics

**Evaluate quality**

Offline datasets and scheduled production scorers

**Monitor real traffic**

Inference tables, Unity Gateway usage and source freshness

**Detect problems**

SLOs, alerts, drift and regression analysis

**Recover safely**

Incident handling, compatible rollback and revalidation

This is the complete progression from a packaged generative AI application to a dependable production service.

Model Serving handles inference infrastructure.

Unity Catalog controls governed resources.

Delta Lake and Lakeflow manage data-processing lifecycles.

MLflow traces execution and supports evaluation.

Unity Gateway provides supported model and MCP service governance and usage visibility.

The application still owns its business authorization, validation, and safety invariants.

## **58. Official documentation**

[MLflow Tracing Overview](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/overview?utm_source=chatgpt.com)Tracing model calls, retrieval, tools and agent execution

[Set Up MLflow Production Monitoring](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/production-monitoring?utm_source=chatgpt.com)Scheduled scorers, sampling, trace feedback and permissions

[Monitor Model Quality and Endpoint Health](https://docs.databricks.com/aws/en/machine-learning/model-serving/monitor-diagnose-endpoints?utm_source=chatgpt.com)Serving metrics, logs, OpenTelemetry and inference tables

[Unity Gateway Inference Tables](https://docs.databricks.com/aws/en/ai-gateway/inference-tables?utm_source=chatgpt.com)Request/response schemas, delivery behavior and limitations

[Unity Gateway Usage Tracking](https://docs.databricks.com/aws/en/ai-gateway/usage-tracking?utm_source=chatgpt.com)Model and MCP usage, token accounting, request tags and dashboards

[Govern and Redact MLflow Traces](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/govern-redact?utm_source=chatgpt.com)Sensitive-data minimization and trace-access controls

[Databricks SQL Alerts](https://docs.databricks.com/aws/en/sql/user/alerts?utm_source=chatgpt.com)Condition-based operational notifications

[MLflow GenAI Evaluation and Monitoring](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor?utm_source=chatgpt.com)Offline evaluation, scorers, production feedback and release comparison

## **59. Lesson 4.5 — Key takeaways**

1. **Production monitoring must measure service health, model quality, data freshness, security and recovery separately.**
2. Logs, metrics, traces and evaluations answer different diagnostic questions.
3. MLflow tracing captures detailed application execution.
4. MLflow production scorers can evaluate sampled traces continuously, subject to platform availability and configuration.
5. Sampled semantic evaluation is not a substitute for mandatory synchronous security controls.
6. Unity Gateway inference tables provide valuable request/response information but are not guaranteed-complete audit logs.
7. `system.ai_gateway.usage` supports model and tool usage analysis, not direct proof of response quality.
8. RAG drift can originate from queries, source documents, indexes, models, prompts or output behavior.
9. Source-version applicability and retrieval freshness are particularly important for banking.
10. SLOs describe measurable production objectives; error budgets connect those objectives to operational decisions.
11. Canary and shadow deployment help evaluate releases while controlling exposure.
12. Privacy-aware observability must minimize and protect sensitive information.
13. Production alerts should be actionable and tied to impact.
14. **A reliable GenAI deployment is one whose correctness, safety, performance and recoverability can be demonstrated—not merely one that responds successfully.**
