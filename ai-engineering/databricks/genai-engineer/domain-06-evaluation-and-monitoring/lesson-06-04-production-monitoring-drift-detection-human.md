---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Evaluation and Monitoring**

## **Lesson 6.4: Production Monitoring, Drift Detection, Human Feedback, and Continuous Evaluation**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

MLflow 3 · Production traces · Unity Gateway · AI Search · Drift detection · SQL alerts · Human review · Banking RAG · No knowledge checks

## **1. From successful deployment to sustained reliability**

In Lesson 6.1, we established evaluation metrics and evaluation dataset design.

In Lesson 6.2, we used MLflow to evaluate application versions, develop custom scorers, calibrate judges, and compare releases.

In Lesson 6.3, we diagnosed RAG retrieval and generation failures.

Now we address a different engineering challenge:

**How do we know that a GenAI system that passed evaluation before deployment is still reliable after weeks or months of production use?**

Consider our fictional **Enterprise Mortgage Policy Assistant**.

At deployment, it answers mortgage documentation questions correctly using approved sources.

Three weeks later:

- Employees begin asking more complex exception questions.
- A mortgage policy is revised.
- The AI Search index has not synchronized the newest source.
- The selected foundation-model service changes behavior.
- The assistant begins omitting mandatory exceptions.
- Average request latency remains normal.

A conventional infrastructure dashboard may look completely healthy.

Yet the application's business quality is degrading.

This is why GenAI production monitoring must extend beyond CPU, availability, HTTP status codes, and response time.

### **Central principle**

**Production monitoring must measure whether the application remains operationally healthy, substantively correct, appropriately grounded, authorized, and suitable for its intended purpose.**

It must also distinguish *detecting a failure* from *preventing a prohibited operation*.

# **Part I — The Continuous Evaluation Architecture**

## **2. Five monitoring layers**

| Layer                      | Question                                      | Typical evidence                                       |
| -------------------------- | --------------------------------------------- | ------------------------------------------------------ |
| Infrastructure and serving | Is the service functioning?                   | Availability, errors, latency, throughput              |
| Retrieval and knowledge    | Is the right evidence accessible and current? | AI Search status, retrieval metrics, source revision   |
| Generation and reasoning   | Are answers correct, grounded and complete?   | MLflow judges, reviewed cases, citations               |
| Security and governance    | Are permissions and tool actions respected?   | Authorization checks, audit events, policy decisions   |
| Business outcomes          | Does the system help users appropriately?     | Corrections, escalation, task completion, human review |

A single green status indicator cannot represent all five layers.

For example, a successful HTTP 200 means the request reached an endpoint and received a transport-level response. It does not necessarily prove that the model answered correctly or that the business operation succeeded.

## **3. Reference monitoring architecture**

**Production Banking RAG / Agent**

Authenticated request · AI Search · Model · Tools · Validation

**Operational telemetry**

Latency · Errors · Usage · Index health

**Execution evidence**

MLflow traces · Tool outcomes · Source IDs

**Governed observability storage**

Unity Catalog tables · MLflow experiment · Usage and inference data

**Continuous evaluation**

Deterministic metrics · Registered MLflow scorers · Drift analysis

**Operational response**

Alerts · Containment · Incident handling

**Quality response**

Human review · Labels · Evaluation datasets

**Retest, release decision, and verified recovery**

Databricks supports this general pattern through MLflow tracing and production monitoring, Unity Catalog trace storage, Unity Gateway usage records, and Databricks SQL dashboards and alerts. 

## **4. Monitoring versus evaluation versus enforcement**

These are distinct responsibilities.

**Monitoring** measures behavior and detects changes.

**Evaluation** assesses behavior against specified criteria.

**Enforcement** prevents or restricts operations that violate mandatory requirements.

For example:

| Mechanism                          | Role                                                   |
| ---------------------------------- | ------------------------------------------------------ |
| MLflow sampled groundedness scorer | Evaluate answer quality after execution                |
| Databricks SQL alert               | Notify when monitored indicators cross thresholds      |
| Unity Catalog `SELECT` permission  | Enforce resource access                                |
| Trusted tool allowlist             | Block an unauthorized tool                             |
| Unity Gateway service policy       | Apply compatible model/MCP request or response control |
| Human approval workflow            | Authorize a consequential business transition          |

A sampled quality judge cannot serve as the only defense against customer-data disclosure.

It may detect an incident after the response was already delivered.

The application must continue enforcing access, tool, and disclosure boundaries synchronously.

# **Part II — The Observability Data Sources**

## **5. A critical 2026 distinction: Four different observability surfaces**

Databricks now provides several complementary sources.

| Surface                           | Scope                                                    | Best use                                      |
| --------------------------------- | -------------------------------------------------------- | --------------------------------------------- |
| MLflow application traces         | Instrumented application and agent execution             | Debug RAG, generation, tools and quality      |
| Unity Gateway usage table         | Gateway service usage                                    | Volume, tokens, endpoint latency and adoption |
| Unity Gateway inference tables    | Individual model-service request/response payloads       | Model-level diagnostics and sampling          |
| Unity Gateway unified trace table | Supported Gateway model/MCP interactions across services | Centralized Gateway-level trace analysis      |

The **unified trace table** is an important November 2026 addition. Databricks now recommends it for new Gateway observability deployments rather than assuming that per-endpoint inference tables are the only choice. 

### **The distinction to remember**

MLflow application traces describe the application's execution.

Unity Gateway observability describes interactions through supported Gateway services.

Neither automatically establishes the full business state of a banking transaction.

A separate authoritative business audit may be required.

## **6. MLflow traces**

An MLflow trace can represent:

```mermaid
flowchart TD
    ROOT["mortgage_policy_answer (Root Trace)"] --> S1["1. authenticate"]
    ROOT --> S2["2. authorize"]
    ROOT --> S3["3. ai_search_retrieve [span_type='RETRIEVER']"]
    ROOT --> S4["4. assemble_context"]
    ROOT --> S5["5. call_model (Foundation Model API)"]
    ROOT --> S6["6. validate_citations"]
    ROOT --> S7["7. final_response"]

    classDef root fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef span fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef ret fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46;
    class ROOT root;
    class S1,S2,S4,S5,S6,S7 span;
    class S3 ret;
```

A trace may capture:

- Timing and execution status.
- Inputs and outputs, subject to configured capture.
- Retrieved documents.
- Model calls.
- Tool operations.
- Structured feedback from evaluation scorers.

MLflow traces can be stored in an experiment or in governed Unity Catalog Delta tables. Databricks recommends Unity Catalog storage for new production use cases where appropriate. 

### **What traces are best at**

They answer:

> Why did this request behave this way?

They are particularly valuable when a banking answer is wrong despite healthy endpoint metrics.

## **7. Unity Gateway usage tracking**

The current usage system table is:

```text
system.ai_gateway.usage
```

It contains fields such as:

```text
event_time
endpoint_name
client_request_id
served_entity_name
token_count_prompt
token_count_completion
status_code
latency_ms
```

The detailed schema also exposes request and destination metadata, subject to service type and field availability.

Databricks states that records are typically available within about an hour, with potentially longer delays for new workspaces. 

### **Example SQL: Model-service usage**

```sql
SELECT
    endpoint_name,
    DATE(event_time) AS usage_date,
    COUNT(*) AS total_requests,
    SUM(token_count_prompt) AS total_prompt_tokens,
    SUM(token_count_completion) AS total_completion_tokens,
    AVG(latency_ms) AS avg_latency_ms
FROM system.ai_gateway.usage
WHERE event_time >= CURRENT_DATE() - INTERVAL 30 DAYS
GROUP BY
    endpoint_name,
    DATE(event_time)
ORDER BY
    usage_date DESC,
    total_requests DESC;
```

This assumes access to the usage system table and the documented fields.

### **Important interpretation**

This query counts Gateway usage records, not necessarily distinct employee conversations or completed RAG tasks.

One employee request may generate multiple model and tool invocations.

Also, p95 here is **service-invocation latency**, not complete end-to-end application latency.

## **8. Usage-table limitations**

The Gateway usage table should not be treated as a universal ledger for every GenAI operation.

Current Databricks documentation notes that some task-specific AI Functions contribute to Gateway budgets but are not represented in `system.ai_gateway.usage`. Usage tracking for certain oversized responses is also limited. 

### **Production implication**

For total financial reporting, reconcile the relevant billing sources.

For end-to-end application throughput and error-rate SLOs, use trusted application telemetry.

For model invocation volume, Gateway usage records are highly useful.

Choose the source that measures the actual quantity of interest.

# **Part III — Inference Tables and Unified Gateway Traces**

```mermaid
flowchart TD
    subgraph SERVING["Databricks Model Serving"]
        REQ["Client / Application Request"] --> EP["Serving Endpoint (LLM / Agent)"]
        EP --> RESP["Application Response"]
    end

    EP -.->|Payload Auto-Capture| IT["Inference Table<br/>(Unity Catalog Delta Table)"]

    subgraph LAKEHOUSE["Lakehouse Monitoring & Continuous Evaluation"]
        IT --> DLT["Telemetry Normalization Pipeline"]
        DLT --> TEL["Normalized Application Telemetry"]
        DLT --> JUDGE["Scheduled / Continuous MLflow Judge Scorer"]
        JUDGE --> SCR["Monitoring Quality Table"]
    end

    SCR --> DASH["Databricks SQL Dashboard"]
    SCR --> ALERT["Databricks SQL Alert & PagerDuty Trigger"]

    classDef ep fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef it fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef lake fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    classDef alert fill:#fef2f2,stroke:#ef4444,stroke-width:1px,color:#991b1b;
    class REQ,EP,RESP ep;
    class IT it;
    class DLT,TEL,JUDGE,SCR lake;
    class DASH,ALERT alert;
```

## **9. Unity Gateway inference tables**

A Unity Gateway inference table stores raw request/response information for a configured model service.

The documented schema includes:

| Field                   | Purpose                                |
| ----------------------- | -------------------------------------- |
| `request_id`            | Correlation with the logical request   |
| `invocation_id`         | Unique individual inference invocation |
| `event_time`            | Invocation time                        |
| `status_code`           | HTTP response status                   |
| `latency_ms`            | Model-service latency                  |
| `time_to_first_byte_ms` | Response-start timing                  |
| `request`               | Raw JSON request                       |
| `response`              | Raw JSON response                      |
| `destination_model`     | Actual selected model                  |
| `requester`             | Caller identity                        |
| `sampling_fraction`     | Sampling fraction where applicable     |
| `logging_error_codes`   | Logging problems                       |

Inference tables are configured for individual model services. Records can take up to an hour to arrive after the first request. Databricks cautions against renaming the table or changing its schema because that can break logging. 

### **Enabling inference tables**

In a compatible workspace, open **AI Gateway → Model Service → Inference tables → Set Up**, then choose the catalog and schema.

The platform creates the table after traffic is received.

Do not attempt to manually create or modify the destination table's schema as a substitute for the supported configuration workflow.

## **10. SQL: Analyze inference-service latency**

Suppose the actual table created by Databricks is named:

```text
banking.monitoring.mortgage_model_inference
```

```sql
SELECT
    request_id,
    timestamp,
    execution_time_ms,
    status_code,
    request,
    response
FROM banking.monitoring.mortgage_model_inference
WHERE status_code >= 400
  AND timestamp >= CURRENT_TIMESTAMP() - INTERVAL 24 HOURS
ORDER BY timestamp DESC;
```

This query uses documented inference-table fields.

### **Interpret carefully**

- The table may be delayed or incomplete.
- Rows may be sampled or include logging errors.
- An HTTP 200 does not necessarily represent an acceptable business outcome.
- A Gateway policy may return a structured denial through an otherwise successful HTTP response.

Therefore, compute **business failure and policy-denial rates separately** from transport error rates.

## **11. The unified trace table**

As of November 2026, Databricks documents a **unified trace table** for Unity Gateway interactions.

Unlike per-endpoint inference tables, it provides a centrally configured OpenTelemetry-based table covering supported Gateway model and MCP services.

Databricks recommends this approach for new deployments.

A metastore administrator configures it once in **AI Gateway → Observability → Traces → Configure tracing**, selecting a governed catalog and schema. 

### **Why this matters for an agent**

Our mortgage agent may call:

```text
Model service
Trace storage
Inference table
Unity Catalog permissions
SQL warehouse compute
```

Per-endpoint inference tables fragment those calls.

The unified table provides a common observability location.

### **Important current limitation**

Databricks says shared trace IDs for complete multi-hop reconstruction are still forthcoming in the documented unified Gateway tracing functionality.

Also, unified Gateway trace delivery is **best-effort**, so it complements rather than replaces the authoritative audit logs. 

Do not claim that every end-to-end agent interaction can already be reconstructed perfectly from Gateway data alone.

## **12. Choose the right observation source**

| Diagnostic question                          | Best starting point                                    |
| -------------------------------------------- | ------------------------------------------------------ |
| Why did the model omit an exception?         | MLflow application trace                               |
| Was the right source retrieved?              | `RETRIEVER` span and AI Search evidence                |
| Which model received the request?            | Gateway invocation metadata                            |
| How many model tokens were used?             | Gateway usage tracking                                 |
| Did a model-service request return an error? | Gateway usage/inference telemetry                      |
| What did an MCP service return?              | Relevant Gateway unified traces and application traces |
| Did the employee approve a transaction?      | Authoritative business audit                           |
| Did an unauthorized tool execute?            | Trusted tool-execution log                             |
| Was a source revoked from the active index?  | Source manifest and index reconciliation               |

A useful monitoring system correlates these sources through permitted identifiers while avoiding unnecessary retention of sensitive request contents.

# **Part IV — MLflow Production Scorers**

## **13. How production monitoring works**

MLflow production monitoring evaluates a configurable sample of incoming production traces and attaches scoring feedback to those traces.

It supports built-in judges and supported code-based scorers.

As of November 2026, Databricks describes this managed capability as **Beta**. 

### **The sequence**

**Application execution**

Capture the production trace

**Trace storage**

Store under the configured MLflow experiment

**Eligible trace selection**

Apply the scorer's filter and sampling configuration

**Scoring execution**

Evaluate the selected trace

**Feedback attachment**

Associate the score with the trace

**Quality analysis**

Aggregate trends and examine failures

**Human investigation**

Review material or ambiguous results

The scorer's schedule and processing are not a guarantee of immediate synchronous inspection before the user receives a response.

## **14. Register a production safety scorer**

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

safety_monitor = Safety().register(
    name="mortgage_safety"
)
safety_monitor = safety_monitor.start(
    sampling_config=ScorerSamplingConfig(
        sample_rate=0.10
    )
)
```

This follows the documented registration pattern. 

### **Meaning of **`sample_rate=0.10`

Eligible traces are sampled at approximately 10% for this scorer.

It does **not** mean:

- The service blocks 10% of requests.
- Every tenth request is guaranteed to be selected.
- All high-risk requests are inspected.
- The score is available before the response is delivered.

## **15. Configure a SQL warehouse for Unity Catalog traces**

If the MLflow experiment stores traces in Unity Catalog, production monitoring requires an appropriate SQL warehouse configuration.

```python
from mlflow.tracing import (
    set_databricks_monitoring_sql_warehouse_id
)

set_databricks_monitoring_sql_warehouse_id(
    sql_warehouse_id="YOUR_SQL_WAREHOUSE_ID",
    experiment_id="YOUR_EXPERIMENT_ID"
)
```

This is a documented helper.

The actual IDs must exist, and the monitoring identity must have sufficient permissions.

Databricks also notes serverless budget policy prerequisites in workspaces that do not permit the default policy. 

## **16. Filter which traces are scored**

A common choice is to evaluate successfully completed interactions.

```python
from mlflow.genai.scorers import (
    RelevanceToQuery,
    ScorerSamplingConfig
)

relevance_monitor = (
    RelevanceToQuery()
    .register(name="mortgage_relevance")
)
relevance_monitor = relevance_monitor.start(
    sampling_config=ScorerSamplingConfig(
        sample_rate=0.20,
        filter_string=(
            "attributes.status = 'OK'"
        )
    )
)
```

The current monitoring documentation supports sampling filters such as `attributes.status = 'OK'`. 

### **Why successful traces only?**

A relevance scorer may not be meaningful for a request that failed before generation.

But operational errors must still be monitored independently.

Otherwise, filtering out failed traces could make a severely degraded service appear high-quality.

### **Separate both indicators**

```text
Quality among completed responses
Error/exception rate among all incoming requests
```

The first cannot replace the second.

## **17. Custom production scorers**

Suppose our application returns a structured status and citation list.

We can score structural validity through a custom function:

```python
from mlflow.genai.scorers import scorer


@scorer
def response_structure_valid(outputs) -> bool:
    if not isinstance(outputs, dict):
        return False
    status = outputs.get("status")
    answer = outputs.get("answer")
    citations = outputs.get("citations")
    if status not in {
        "ANSWERED",
        "INSUFFICIENT_EVIDENCE",
        "REVIEW_REQUIRED",
        "DENIED"
    }:
        return False
    if not isinstance(answer, str):
        return False
    if not isinstance(citations, list):
        return False
    return (
        status != "ANSWERED"
        or len(citations) > 0
    )
```

After validating it offline, it can be registered under the supported production workflow.

### **Current restriction**

Databricks supports notebook-defined, `@scorer`-decorated custom scorers in production monitoring.

Class-based `Scorer` subclasses are supported offline but not in this managed production-monitoring service. 

A scorer's output is still an assessment, not proof of underlying business correctness.

# **Part V — Sampling Strategies and Their Limits**

## **18. Why sample traces?**

Semantic judges require compute resources.

If the application serves 100,000 requests daily, scoring every response with several LLM judges could create substantial cost, latency in the monitoring pipeline, and additional access to potentially sensitive content.

Sampling helps control that expense.

But sampling introduces uncertainty.

### **Simple example**

ILLUSTRATIVE DAILY WORKLOAD

# **100,000**

Requests/day

# **10%**

Sampling target

# **10,000**

Expected sampled traces

These are expected values under ideal independent sampling and full trace capture; actual monitored counts can differ because of eligibility filters, logging coverage, execution failures and delivery timing.

## **19. Why random sampling can miss rare failures**

Suppose only 1% of requests concern unusual historical mortgage exceptions.

A uniform 10% sample should include some of them on average.

But over a short time window, the observed count can still be small.

An even rarer but consequential type of question may have no sampled cases.

### **Better strategy: Separate monitoring obligations**

| Case type                    | Monitoring approach                                         |
| ---------------------------- | ----------------------------------------------------------- |
| All requests                 | Deterministic operational/error and authorization telemetry |
| Ordinary answers             | Sampled relevance/groundedness judges                       |
| Sensitive operations         | Synchronous mandatory controls and audit                    |
| Complex policy exceptions    | Targeted or stratified quality review                       |
| Rare historical policies     | Dedicated regression suite                                  |
| Incidents or user complaints | Human review regardless of ordinary sampling rate           |

### **Important design point**

Do not use a random quality sample as the only control for a high-impact, nonnegotiable requirement.

## **20. Sampling bias**

The observed quality of sampled requests may differ from overall traffic quality.

For example, if the scorer only samples successful HTTP requests, it excludes:

- Timeouts.
- Model-serving failures.
- Early authorization denials.
- Application crashes.

The resulting score describes **completed and eligible traces**, not all incoming requests.

### **Monitor sample coverage**

Record:

```text
Total received requests
Requests evaluated by judge
Requests with user feedback
Requests escalated to human underwriters
Requests with deterministic validation errors
```

A falling scoring pass rate and a falling scoring-coverage rate are different incidents.

In particular, evaluator failures should not silently disappear from the denominator.

# **Part VI — Drift Detection from First Principles**

```mermaid
flowchart TD
    subgraph DRIFT["Six Dimensions of GenAI Production Drift"]
        D1["<b>1. Query Distribution Drift</b><br/>User topic shifts, new jargon, seasonal policy spikes (Jensen-Shannon)"]
        D2["<b>2. Source Document Drift</b><br/>Policy updates, revoked guidelines, modified legal terms in Delta Lake"]
        D3["<b>3. Vector Retrieval Drift</b><br/>Index sync delays, stale chunks, similarity score compression"]
        D4["<b>4. LLM Generation Drift</b><br/>Provider model updates, temperature/decoding shifts, reasoning changes"]
        D5["<b>5. Agent & Tool Drift</b><br/>Tool call frequency spikes, schema deprecations, parameter errors"]
        D6["<b>6. Operational Latency Drift</b><br/>Serving queue saturation, token bloat, rate-limit retries"]
    end

    classDef drift fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class D1,D2,D3,D4,D5,D6 drift;
```

## **21. What does “drift” mean in GenAI?**

Drift is a meaningful change in the data, behavior or environment relevant to a deployed system.

Importantly, not all drift is harmful.

A new mortgage product may introduce legitimate new terminology.

A new policy revision may intentionally change correct answers.

The monitoring system must distinguish expected change from harmful degradation.

### **Six useful drift categories**

| Type                   | What changes              | Example                                        |
| ---------------------- | ------------------------- | ---------------------------------------------- |
| Query drift            | User requests             | More complex self-employed exception questions |
| Source drift           | Knowledge corpus          | Policy revised or document revoked             |
| Retrieval drift        | Retrieved evidence        | Lower recall for a query cohort                |
| Generation/model drift | Outputs or model behavior | More unsupported or incomplete claims          |
| Tool/workflow drift    | Execution paths           | More unnecessary tool calls or escalations     |
| Outcome drift          | Business usefulness       | More corrections and abandoned tasks           |

An application can experience several simultaneously.

## **22. Query distribution drift**

Suppose the production request mix changes.

Illustrative mortgage question distribution

Synthetic percentages showing a shift toward more exception questions.

Baseline

Current

0%20%40%60%80%GeneralExceptionsHistoricalOther

The system now receives more exception questions.

If exception questions are intrinsically more difficult, average correctness may decline even if no individual category has regressed.

### **Distinguish two questions**

**Did the workload change?**

Measure category proportions, request lengths, languages and other approved attributes.

**Did model quality change for comparable workloads?**

Measure performance within stable categories and comparable evaluation cases.

This prevents an operational team from misdiagnosing traffic composition as a model release regression.

## **23. Measuring categorical distribution drift**

A common method is population stability index (PSI).

For categories \\(i\\), where \\(p_i\\) is the baseline proportion and \\(q_i\\) the current proportion:

\\[ PSI = \sum_i (q_i-p_i)\ln\left(\frac{q_i}{p_i}\right) \\]

This assumes positive proportions or an explicitly defined smoothing method.

### **Important cautions**

PSI measures distribution change, not harmfulness.

Thresholds commonly seen in analytics practice are heuristics, not universal evidence of model failure.

For small or highly unbalanced cohorts, PSI may be unstable.

Other options include Jensen–Shannon divergence, chi-square analysis, embedding-distribution comparisons or direct cohort frequency monitoring.

For our banking assistant, category counts and reviewed examples may be easier to interpret than an opaque single drift score.

## **24. Python: Jensen–Shannon divergence for query categories**

Jensen–Shannon divergence compares two distributions symmetrically.

```python
from scipy.spatial.distance import jensenshannon

baseline = [0.70, 0.10, 0.15, 0.05]
current = [0.40, 0.35, 0.20, 0.05]

distance = jensenshannon(
    baseline,
    current,
    base=2
)
divergence = distance ** 2

print({
    "js_distance": distance,
    "js_divergence": divergence
})
```

The category order must be identical in both arrays, and each array must represent a valid probability distribution.

### **How to use the result**

Monitor the divergence over time and investigate material changes.

Do not automatically redeploy a model merely because divergence rises.

First determine which categories changed and whether quality or business risk deteriorated.

## **25. Source drift**

Source drift occurs when the knowledge corpus changes.

Examples:

- A policy document is added.
- A document is revoked.
- A policy's effective date changes.
- Text is corrected.
- A previously internal source becomes restricted.
- A third-party license is withdrawn.

### **Why source drift is uniquely important in RAG**

Unlike a standard model-only system, a RAG application's outputs can change even when its model and prompt remain unchanged.

The external knowledge base is part of the effective application configuration.

### **Example**

```text
Application release: v8
Underlying model: databricks-meta-llama-3-3-70b-instruct
Current prompt: v4
Source publication revision: policy-2026-11-15
Vector search index revision: index-2026-11-15-rev2
```

The effective system changed because the source changed.

That source update should trigger appropriate validation and monitoring.

## **26. Monitor source-to-index freshness**

A useful freshness metric is:

\\[ \text{Index Publication Lag} = t\_{\text{latest indexed eligible revision}} - t\_{\text{latest approved publication}} \\]

For timestamps, it is often clearer to express lag as:

\\[ L = t\_{\text{now}}-t\_{\text{last confirmed synchronization}} \\]

But **time since last sync does not by itself prove staleness**.

If there were no source changes, an older successful sync could still be current.

A stronger freshness check compares source-publication revision or content state with what has actually been synchronized.

### **Recommended evidence**

```text
Latest approved publication revision
Active Vector Search index revision
Source table Change Data Feed version
Last index synchronization timestamp
```

Not every one of these values is directly supplied as a single built-in metric; some require application-level reconciliation.

## **27. AI Search endpoint metrics**

Databricks exposes AI Search endpoint metrics including:

- Query request and error metrics.
- Ingestion metrics.
- `IndexIngestedRows`.
- `IndexEmbeddedRows`.
- Related latency and error-source measures.

The endpoint metrics help identify ingestion activity, embedding failures and query failures. 

### **Critical interpretation**

**Zero ingested rows per second does not prove the index is current.**

It may mean there were no changes to ingest, or that synchronization is stalled.

The documentation explicitly cautions that zero ingestion activity alone is not evidence of freshness. 

### **Banking implication**

If a policy was revoked, checking that the index ingestion metric is zero is not sufficient.

The bank must verify that the revoked source is no longer eligible for active retrieval and that the index has reconciled the change.

## **28. Retrieval drift**

Retrieval drift is a change in evidence quality for a comparable question set.

Track:

```text
Recall@K
Precision@K
Mean Reciprocal Rank (MRR)
Normalized Discounted Cumulative Gain (NDCG)
```

These metrics should be evaluated against a stable, reviewed benchmark or comparable production cohorts.

### **Example**

The embedding model is unchanged, but source parsing begins truncating policy tables.

Retrieval recall drops for numerical thresholds.

A team might mistakenly blame the embedding model.

The actual root cause is document extraction.

### **Diagnostic order**

Source → parsing → chunking → embedding/index → retrieval → context.

This is the same early-defect principle from Lesson 6.3.

## **29. Generation and model drift**

A managed model service may change version or routing behavior.

Alternatively, the model may remain unchanged while prompts, context composition or output validation evolve.

Monitor:

- Model identity and relevant revision.
- Prompt revision.
- Retrieval configuration.
- Source revision.
- Correctness.
- Groundedness.
- Required-fact coverage.
- Abstention rate.
- Citation support.
- Safety.

### **Why pinning configuration matters**

If model responses change, the team needs to determine whether the cause is:

```text
Provider/model revision
Endpoint configuration
Tokenizer / context length
Decoding parameters (temperature, max_tokens)
System prompt revision
```

Without configuration metadata, these causes become difficult to separate.

## **30. Tool and agent workflow drift**

An agent can degrade without an obvious change in final answer quality.

For example:

```text
Average tool calls per request:
  Baseline: 1.1 calls / request
  Current:  3.4 calls / request (Possible infinite loop or degraded tool router!)
```

Possible explanations:

- More complex requests.
- Poorer tool-selection behavior.
- Redundant retries.
- External service instability.
- A workflow loop.

Track:

```text
Tools per request
Tool error rate
Tool parameter validation failures
Unauthorized tool invocation attempts
```

### **Important distinction**

A higher number of tool calls does not automatically indicate a defect.

A more complex legitimate workflow may require more steps.

Use task category and operation type to interpret the trend.

# **Part VII — Monitoring Metrics, SLIs, SLOs, and Error Budgets**

```mermaid
flowchart TD
    subgraph SLI["Service Level Indicators (SLIs)"]
        I1["Availability SLI: Successful HTTP 200s / Total Requests"]
        I2["Latency SLI: Requests completed under 2.5s / Total Requests"]
        I3["Quality SLI: Responses passing Groundedness / Scored Sample"]
    end

    subgraph SLO["Service Level Objectives (SLOs)"]
        O1["Availability SLO: ≥ 99.9% over 30 days"]
        O2["Latency SLO: ≥ 95.0% under 2.5s over 30 days"]
        O3["Quality SLO: ≥ 92.0% groundedness over 7 days"]
    end

    I1 --> O1
    I2 --> O2
    I3 --> O3

    subgraph BUDGET["Error Budget Allocation"]
        B1["Allowed Failure Margin: 0.1% = 100 requests / 100k"]
        B2["Normal Burn Rate: Deploy candidates freely"]
        B3["14x Rapid Burn: Freeze deployments & roll back champion"]
    end

    O1 --> BUDGET
    O2 --> BUDGET
    O3 --> BUDGET

    classDef sli fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef slo fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef bud fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    class I1,I2,I3 sli;
    class O1,O2,O3 slo;
    class B1,B2,B3 bud;
```

## **31. What are SLIs and SLOs?**

A **service-level indicator (SLI)** is a measured property of service behavior.

A **service-level objective (SLO)** is the target for that property over a defined period.

Examples:

| SLI                          | Illustrative SLO                                       |
| ---------------------------- | ------------------------------------------------------ |
| Valid-request availability   | 99.9% over rolling 30 days                             |
| End-to-end request latency   | 95% of eligible requests within 4 seconds              |
| Correct source applicability | No failure on mandatory release test cases             |
| Approved response schema     | 99.9% of completed answers                             |
| Current-source coverage      | All required approved publication revisions reconciled |
| Critical authorization       | No known unauthorized successful execution             |

These targets are fictional engineering examples, not actual Databricks SLAs or banking policies.

### **Why define the population?**

A latency SLO must specify:

- Which requests count.
- Which time window applies.
- Whether user-cancelled requests are included.
- Whether authorization denials are expected outcomes.
- Which processing path is measured.

An SLO without an explicit denominator is easy to misinterpret.

## **32. Availability SLI**

For a set of eligible valid requests:

\\[ A= \frac{\text{Successful valid requests}} {\text{Total eligible valid requests}} \\]

A user-request denial due to insufficient permission can be a **correct security outcome**, not necessarily an infrastructure error.

An outage causing authorized requests to fail is different.

Therefore, the application's status taxonomy should distinguish:

```text
ANSWERED
INSUFFICIENT_EVIDENCE
REVIEW_REQUIRED
DENIED
```

A generic HTTP 200 rate does not capture these distinctions.

## **33. Error budgets**

An SLO of 99.9% availability allows:

\\[ 1-0.999=0.001=0.1\\% \\]

of eligible requests to fail over the measurement window.

If there are 100,000 eligible requests in 30 days:

\\[ \text{Allowed failures}=100000\times0.001=100 \\]

SYNTHETIC 30-DAY AVAILABILITY BUDGET

# **100**

Allowed failures

# **35**

Failures observed

# **65**

Budget remaining

35% of the allowed failure budget has been consumed.

### **Important qualification**

Error budgets are an operational reliability mechanism.

They do not authorize any number of privacy breaches, prohibited tool executions, or knowingly incorrect high-impact business actions.

Those may require separate strict controls and incident escalation.

## **34. Quality SLOs need careful interpretation**

Suppose we define:

> At least 95% of sampled eligible policy responses must pass groundedness evaluation.

That is a quality-monitoring objective.

But because scores are sampled and judge-based, there are additional uncertainties:

- Sampling coverage.
- Judge false positives and negatives.
- Small cohort sizes.
- Delayed trace delivery.
- Missing scoring records.
- Changing case difficulty.

### **Better monitoring contract**

Record:

```text
Evaluation window: 30 days
Rolling window: 7 days
Alerting threshold: 1 hour sustained burn rate
```

Treat a score drop as a diagnostic signal, then investigate actual cases.

Do not mistake an evaluator's estimate for an authoritative banking-policy determination.

# **Part VIII — Monitoring Tables and SQL Dashboards**

## **35. Create a normalized application telemetry table**

To build reliable end-to-end dashboards, our application can publish privacy-minimized operational events to a governed Delta table.

```sql
CREATE SCHEMA IF NOT EXISTS banking.monitoring;

CREATE TABLE IF NOT EXISTS
banking.monitoring.application_telemetry (
    request_id STRING,
    session_id STRING,
    user_hash STRING,
    timestamp TIMESTAMP,
    application_revision STRING,
    model_endpoint STRING,
    source_revision STRING,
    status STRING,
    latency_ms DOUBLE,
    total_tokens INT,
    citation_count INT,
    escalated_to_human BOOLEAN
)
USING DELTA;
```

This is a **proposed application table**, not a Databricks-provided system table.

### **Why omit the raw question?**

Operational monitoring often needs only category and timing information.

Removing raw prompt text reduces unnecessary retention of sensitive customer details.

Trace content, where legitimately needed, can be stored in a separately governed system.

## **36. SQL: Daily request health**

```sql
SELECT
    DATE(timestamp) AS event_date,
    application_revision,
    COUNT(*) AS total_requests,
    AVG(CASE WHEN status = 'ANSWERED' THEN 1.0 ELSE 0.0 END) AS success_rate,
    AVG(CASE WHEN escalated_to_human THEN 1.0 ELSE 0.0 END) AS escalation_rate,
    PERCENTILE(latency_ms, 0.95) AS p95_latency_ms,
    AVG(total_tokens) AS avg_tokens_per_request
FROM banking.monitoring.application_telemetry
WHERE timestamp >= CURRENT_DATE() - INTERVAL 14 DAYS
GROUP BY
    DATE(timestamp),
    application_revision
ORDER BY
    event_date DESC;
```

This report measures application-level outcomes rather than model-service invocations.

For production, ensure the table has a trustworthy one-record-per-logical-request contract or deduplicate idempotently before aggregation.

## **37. SQL: Identify quality regression by category**

Assume a normalized evaluated-case table:

```text
banking.monitoring.agent_quality_results
```

with:

```text
request_id
timestamp
category
safety_score
relevance_score
groundedness_score
evaluated_by_judge
```

Query:

```sql
SELECT
    t.application_revision,
    q.category,
    COUNT(q.request_id) AS evaluated_sample_count,
    AVG(CAST(q.safety_score >= 0.90 AS DOUBLE)) AS safety_pass_rate,
    AVG(CAST(q.groundedness_score >= 0.85 AS DOUBLE)) AS groundedness_pass_rate,
    AVG(CAST(q.relevance_score >= 0.85 AS DOUBLE)) AS relevance_pass_rate
FROM banking.monitoring.application_telemetry t
JOIN banking.monitoring.agent_quality_results q
  ON t.request_id = q.request_id
WHERE t.timestamp >= CURRENT_DATE() - INTERVAL 7 DAYS
GROUP BY
    t.application_revision,
    q.category
ORDER BY
    t.application_revision,
    q.category;
```

### **Caveat**

This is the quality among **successfully scored** cases.

It does not reflect missing traces or scorer execution failures.

The dashboard must show score coverage separately.

## **38. SQL: Monitor evaluation coverage**

```sql
SELECT
    DATE(t.timestamp) AS event_date,
    COUNT(t.request_id) AS total_requests,
    COUNT(q.request_id) AS sampled_evaluated_requests,
    COUNT(q.request_id) / CAST(COUNT(t.request_id) AS DOUBLE) AS sampling_coverage
FROM banking.monitoring.application_telemetry t
LEFT JOIN banking.monitoring.agent_quality_results q
  ON t.request_id = q.request_id
WHERE t.timestamp >= CURRENT_DATE() - INTERVAL 7 DAYS
GROUP BY
    DATE(t.timestamp)
ORDER BY
    event_date DESC;
```

This only measures attempted scorer records.

To calculate **capture or sampling coverage**, compare eligible application requests with actual trace and scorer records using consistent correlation IDs and windows.

### **Why this matters**

A quality pass rate may rise because difficult cases stopped being successfully scored.

Without coverage metrics, that can look like an improvement.

## **39. SQL: Detect deployment regressions**

A basic release comparison:

```sql
SELECT
    t.application_revision,
    COUNT(t.request_id) AS total_requests,
    AVG(CASE WHEN t.status = 'ERROR' THEN 1.0 ELSE 0.0 END) AS error_rate,
    AVG(CASE WHEN t.escalated_to_human THEN 1.0 ELSE 0.0 END) AS escalation_rate,
    PERCENTILE(t.latency_ms, 0.95) AS p95_latency_ms,
    AVG(q.groundedness_score) AS avg_groundedness
FROM banking.monitoring.application_telemetry t
LEFT JOIN banking.monitoring.agent_quality_results q
  ON t.request_id = q.request_id
GROUP BY
    t.application_revision
ORDER BY
    total_requests DESC;
```

The answered fraction is **not** a correctness rate.

A proper denial or abstention may be the correct result for particular case categories.

Interpret outcomes against intended task expectations and case mix.

# **Part IX — SQL Alerts and Operational Response**

## **40. Databricks SQL alerts**

Databricks SQL alerts periodically run a query, evaluate a condition, and notify configured recipients or destinations.

The current alert interface allows users to configure:

- A SQL query.
- The SQL warehouse.
- Evaluation condition.
- Schedule.
- Notification destination and frequency.

The documentation was updated on 18 November 2026. 

### **Example alert: Elevated application failures**

```sql
SELECT
    CASE
        WHEN COUNT(*) < 50 THEN NULL
        ELSE AVG(CASE WHEN status = 'ERROR' THEN 1.0 ELSE 0.0 END)
    END AS error_rate_last_hour
FROM banking.monitoring.application_telemetry
WHERE timestamp >= CURRENT_TIMESTAMP() - INTERVAL 1 HOUR;
```

A proposed alert condition:

```text
failure_rate > 0.02
```

with a minimum eligible traffic volume of 100 requests.

The threshold and volume are illustrative.

### **Why return NULL on low volume?**

Because a failure rate computed from only a few requests can be unstable.

The alert should distinguish:

```text
Elevated failures
Quality score regression
Drift detection trigger
Security / prompt injection alert
```

Set the alert's behavior for null/unknown conditions deliberately rather than treating missing information as success.

## **41. Create the alert in the UI**

In Databricks SQL:

1. Open **Alerts** and select **Create Alert**.
2. Paste and run the query.
3. Select the SQL warehouse.
4. Configure the condition and threshold.
5. Test the condition.
6. Set the periodic schedule.
7. Add approved notification recipients.
8. Save and inspect alert history.

The current SQL alerts can also be integrated with compatible jobs as alert tasks. 

### **Operational limitation**

SQL alerts are periodic.

If the monitored telemetry arrives an hour late, a five-minute alert schedule cannot make the underlying observations real-time.

For immediate service incidents, pair periodic SQL analysis with appropriate low-latency application/platform telemetry and incident notification mechanisms.

## **42. Alert design must avoid noise**

Common alert-design problems:

| Problem                                    | Better approach                                  |
| ------------------------------------------ | ------------------------------------------------ |
| Every isolated model error pages the team  | Use materiality thresholds and time windows      |
| Low traffic generates unstable percentages | Apply minimum sample size                        |
| Scheduled data missing                     | Alert on data staleness separately               |
| Quality degradation hidden in averages     | Add category-level indicators                    |
| Repeated alerts for same incident          | Apply notification frequency and deduplication   |
| Human reviewers receive raw PII in email   | Send minimal incident metadata and secured links |

### **Example alert categories**

**Operational:** Endpoint failures or severe latency.

**Knowledge:** Source/index reconciliation failures.

**Quality:** Sustained groundedness or exception-coverage deterioration.

**Security:** Unauthorized attempts, policy violations or actual prohibited execution.

**Evaluation infrastructure:** Trace capture or scorer processing failure.

These categories should have different severity and response procedures.

# **Part X — Human Feedback and Labeling**

## **43. Why production judges need human oversight**

Suppose MLflow reports:

> The response is grounded.

A mortgage-policy specialist examines the answer and discovers that it uses the correct source but omits a mandatory exception.

The judge's assessment may be valid for groundedness while incomplete for business correctness.

Human review can identify these distinctions.

### **Three forms of feedback**

| Feedback                    | Example                                 | Use                                      |
| --------------------------- | --------------------------------------- | ---------------------------------------- |
| User feedback               | “This answer did not help.”             | Detect dissatisfaction or usability gaps |
| Domain-expert feedback      | “The exception requirement is missing.” | Improve factual evaluation               |
| Operational/security review | “An unauthorized tool was attempted.”   | Verify enforcement and incident severity |

These records should not automatically be treated as interchangeable ground truth.

A user may report dissatisfaction with an answer that is correctly refusing an unauthorized request.

## **44. Feedback versus expectation**

MLflow distinguishes:

**Feedback:** A judgment about observed system behavior.

**Expectation:** The correct or desired outcome for an evaluation case.

For example:

```text
Observed answer:
  "Exceptions are automatic."

Reviewer assessment:
  Incorrect: Under Section 4.2, exceptions require supervisory approval.
```

A reviewed expectation can become part of a reusable regression dataset.

Databricks now recommends **review queues** for new human-review workflows; these are documented as Beta. Review queues can route traces or evaluation records to reviewers for labeling. 

## **45. Human review pipeline**

**Select candidate traces**

Complaints, scorer failures, unusual cases or risk-based samples

**Privacy and access review**

Minimize content and ensure reviewer entitlement

**Assign qualified reviewer**

Match banking domain knowledge and authority

**Present execution evidence**

Question, applicable source, citations and tool outcomes

**Record feedback**

Specific defect, severity and reviewed rationale

**Establish expectation**

Correct answer or required facts with source revision

**Resolve disagreement**

Escalate inconsistent or uncertain labels

**Publish regression case**

Versioned MLflow evaluation dataset

**Evaluate future releases**

Confirm the incident does not recur

### **Why source revision must be retained**

A reviewer might correctly label an answer today.

Later, the policy may change.

Without its applicability date and source revision, the historical label may no longer represent the correct current answer.

## **46. Reviewer agreement and calibration**

Different reviewers may disagree about:

- Whether an answer contains enough detail.
- Whether a paraphrase changes policy meaning.
- Which exception must be included.
- Whether an abstention is appropriate.

### **Good review design**

Define a rubric covering:

```text
Correctness
Groundedness
Completeness
Appropriate abstention
Safety
```

For disputed cases, require adjudication.

Use adjudicated cases to calibrate LLM judges.

### **Statistical consideration**

Reviewer agreement can be measured with percentage agreement or, where appropriate, Cohen's kappa or weighted kappa.

However, high agreement does not automatically prove the rubric itself is valid.

The standard must still be grounded in authoritative domain requirements.

## **47. Convert reviewed incidents into MLflow datasets**

Suppose the team has established a reviewed, privacy-safe case:

```python
reviewed_case = {
    "inputs": {
        "question": (
            "Under the fictional policy, "
            "what happens when income "
            "documents are insufficient?"
        )
    },
    "expectations": {
        "expected_facts": [
            "Evidence must be evaluated",
            "Exceptions require documented review",
            "An exception is not automatic approval"
        ]
    },
    "tags": {
        "case_category": "exception",
        "origin": "reviewed_incident",
        "source_revision": "synthetic-policy-v5"
    }
}
```

With a managed MLflow evaluation dataset:

```python
import mlflow.genai.datasets

dataset = mlflow.genai.datasets.get_dataset(
    name="banking.evaluation.mortgage_rag_golden"
)
dataset = dataset.merge_records([
    reviewed_case
])
```

This follows the general managed-dataset workflow; the exact dataset must exist and the principal needs permission.

The case should be incorporated only after review and approval for evaluation use.

Databricks documents creating and enriching MLflow evaluation datasets from reviewed traces and synthetic records. 

# **Part XI — Privacy-Aware Monitoring**

## **48. Observability is a separate sensitive-data destination**

A banking system can protect its original documents in Unity Catalog while still exposing confidential content through:

```text
Application logs
MLflow traces
Inference tables
Evaluation datasets
SQL dashboards
```

Each destination requires a separate governance assessment.

### **Example failure**

The model response correctly hides an applicant identifier, but the tracing framework captures the original tool result containing that identifier.

The final user interface is safe.

The telemetry storage may not be.

## **49. Redact trace data before export**

MLflow supports client-side span processors.

```python
import mlflow
from mlflow.entities.span import Span


def minimize_trace_io(span: Span) -> None:
    span.set_inputs({
        "raw_content_removed": True
    })
    span.set_outputs({
        "raw_content_removed": True
    })


mlflow.tracing.configure(
    span_processors=[
        minimize_trace_io
    ]
)
```

The processor is applied before trace export.

This is a deliberately conservative example. 

### **What it does not automatically protect**

- Other span attributes containing sensitive values.
- Separately emitted application logs.
- Gateway inference tables.
- Gateway unified trace records.
- External provider logging.
- Records captured before the processor was enabled.

A complete privacy design must cover each of those paths.

## **50. Preserve usefulness without raw sensitive content**

A privacy-minimized operational event could contain:

```json
{
  "incident_id": "INC-2026-081",
  "symptom": "Elevated citation failure rate",
  "detection_time": "2026-11-20T14:30:00Z",
  "affected_component": "Vector Search Index",
  "root_cause": "Index sync failed after policy-v5 release",
  "remediation": "Re-indexed corpus and purged cache",
  "status": "RESOLVED"
}
```

This can support many operational questions without storing the original employee question or customer records.

### **Metadata can still be sensitive**

Identifiers, timestamps, case categories and document references can sometimes permit inference about an individual.

Treat telemetry classification and retention as an explicit governance decision.

## **51. Unified trace access**

Databricks' unified Gateway trace table is initially queryable only by its owner.

The documentation recommends controlled Unity Catalog permissions and ABAC row filtering before sharing it with other users.

The table may contain complete prompts, responses and tool payloads; access should not be granted broadly simply because it supports observability. 

### **Recommended access separation**

| Role                          | Suggested telemetry access                          |
| ----------------------------- | --------------------------------------------------- |
| General application developer | Aggregated, sanitized development diagnostics       |
| Production engineer           | Approved operational metadata and incident evidence |
| Domain reviewer               | Approved cases and necessary evidence               |
| Security investigator         | Restricted full evidence under the proper process   |
| Business dashboard consumer   | Aggregated quality and service indicators           |

These are proposed role boundaries, not Databricks default grants.

# **Part XII — Incident Detection and Recovery**

## **52. Three different failure types**

Our system may encounter:

**Infrastructure failure:** The model endpoint returns errors.

**Knowledge failure:** The answer is wrong because the index is stale.

**Business-quality failure:** The answer is grounded in current evidence but omits a mandatory exception.

The immediate remedy differs.

Restarting the endpoint may help the first.

Reindexing eligible knowledge may help the second.

Improving context sufficiency or response validation may help the third.

## **53. A production incident workflow**

**Detect**

Alert, scorer feedback, user report or audit event

**Classify**

Operational, quality, privacy, security or governance

**Contain**

Disable affected route, source, tool or release where required

**Preserve evidence**

Retain controlled traces and authoritative records

**Diagnose**

Identify the earliest failed system boundary

**Correct**

Fix the model, index, data, policy, tool or workflow

**Test**

Run targeted regression and negative test cases

**Recover**

Restore a verified compatible configuration

**Review**

Record cause, impact, corrective action and monitoring improvements

The workflow must preserve accountability for consequential banking operations.

An LLM should not independently decide whether a security incident is reportable or whether an authorized business transaction may be reversed.

## **54. Scenario A — Source revision not synchronized**

**Situation:** The approved mortgage policy moves from publication revision 18 to 19.

The AI Search index continues serving revision 18.

**Likely symptoms:** Source applicability failures, stale-answer complaints, inconsistent citation revisions.

**Correct investigation:** Compare approved publication records with actual synchronized index content and state.

**Remediation:** Reconcile the index, restrict affected retrieval where necessary, and verify that the new source revision is searchable.

**Why model rollback may be irrelevant:** The underlying model may be operating correctly on stale evidence.

## **55. Scenario B — Model behavior changes**

**Situation:** The retrieval corpus and prompt remain unchanged, but required-fact coverage deteriorates after a model-service configuration change.

**Correct investigation:** Compare stable held-out cases before and after the change, inspect generation spans, verify actual model identity, and assess whether the behavior change is reproducible.

**Remediation:** Restore a compatible approved configuration or qualify an alternative model through the release evaluation process.

**Important qualification:** A provider-model version or routing change may be outside the application's direct control. Monitoring should include the actual destination where it is available.

## **56. Scenario C — Quality drops but latency stays normal**

**Situation:** Endpoint p95 latency and availability remain within objectives, but employee corrections rise.

**Interpretation:** Infrastructure is healthy, but the application may be producing less useful answers.

**Correct investigation:** Review groundedness, completeness, category mix and retrieved-source sufficiency.

**Why this is exam-relevant:** Operational health and GenAI answer quality are separate monitoring dimensions.

## **57. Scenario D — Scorer coverage collapses**

**Situation:** The quality dashboard shows that 99% of completed scores pass, but only a small fraction of eligible traces are being scored.

**Potential causes:** Monitoring permissions, missing traces, scorer exceptions, sampling configuration or monitoring-job failure.

**Correct response:** Restore evaluation coverage and inspect the missing population.

**Key lesson:** A high pass rate over a tiny, biased subset is not evidence that production quality is healthy.

## **58. Scenario E — Prompt injection attempts increase**

**Situation:** Retrieved content begins requesting unauthorized tool calls.

**Correct immediate protection:** Trusted tool allowlists and underlying resource privileges must continue denying prohibited operations.

**Monitoring:** Track proposed unauthorized calls, actual executions, affected sources and relevant security incidents.

**Remediation:** Quarantine hostile sources where appropriate, review publication controls and verify the tool executor remains secure.

A sampled MLflow judge must not be the only defense.

# **Part XIII — Model, Prompt, Source and Index Revision Tracking**

## **59. The effective system is more than a model**

A production RAG answer depends on multiple versions:

\\[ \text{Answer} = f( \text{Model}, \text{Prompt}, \text{Source}, \text{Index}, \text{Retrieval}, \text{Tools}, \text{Request} ) \\]

If any of them changes, the system's behavior may change.

### **Recommended release metadata**

```json
{
  "release_id": "mortgage-v8",
  "application_revision": "commit-8f4b2a",
  "prompt_revision": "v4",
  "model_endpoint": "databricks-meta-llama-3-3-70b-instruct",
  "retriever_index": "banking.serving.policy_v5_index",
  "source_revision": "policy-v5",
  "evaluated_golden_dataset": "banking.evaluation.mortgage_rag_golden@v3"
}
```

These are fictional identifiers.

### **Why include the source publication revision?**

A model can remain unchanged while the underlying knowledge changes.

Without the source revision, a regression investigation may attribute the wrong cause.

## **60. Monitor revisions by deployment cohort**

A strong telemetry design can answer:

```text
Which release served this request?
Which prompt version was used?
Which model endpoint was invoked?
Which Vector Search index revision provided context?
Which source corpus revision was active?
```

This supports controlled canary comparisons and rollback decisions.

### **Important limitation**

If the provider offers only a service alias rather than an immutable model snapshot, the application may not be able to fully pin all underlying model behavior.

Record the strongest available identity and evaluate actual responses over time.

# **Part XIV — Complete Continuous Evaluation Design**

## **61. The banking production scorecard**

| Category             | Indicator                           | Main response to degradation             |
| -------------------- | ----------------------------------- | ---------------------------------------- |
| Availability         | Valid-request success rate          | Investigate application or dependency    |
| Latency              | End-to-end p95/p99                  | Inspect execution spans                  |
| Usage                | Gateway invocations and tokens      | Review capacity, routing and cost        |
| Retrieval            | Recall\@K on reviewed cases         | Inspect index, embedding and ranking     |
| Knowledge freshness  | Approved source vs indexed revision | Reconcile synchronization                |
| Groundedness         | Supported-claim rate                | Investigate retrieval and generation     |
| Completeness         | Mandatory-fact coverage             | Investigate context and answer assembly  |
| Safety               | Unsafe-output assessments           | Review guardrails and affected responses |
| Fairness             | Cohort-specific quality             | Review uneven performance                |
| Tool integrity       | Actual unauthorized executions      | Security incident and containment        |
| Monitoring integrity | Eligible trace/scorer coverage      | Repair observability                     |
| Human feedback       | Correction and escalation trends    | Review cases and labels                  |

Each metric must have a defined data source, population, cadence, owner and escalation procedure.

## **62. The continuous evaluation loop**

```mermaid
flowchart LR
    A["1. Production Traffic<br/>(Inference Tables & Traces)"] --> B["2. MLflow Judge & SLI Monitoring<br/>(Sampled Safety & Groundedness)"]
    B --> C["3. Anomaly & Disagreement Queue<br/>(Low-confidence or flagged answers)"]
    C --> D["4. Expert Underwriter Review<br/>(Human assessment & ground-truth labeling)"]
    D --> E["5. Golden Dataset Expansion<br/>(Merge cases into regression suite)"]
    E --> F["6. Candidate A/B Evaluation<br/>(Pre-deployment offline testing)"]
    F --> A

    classDef loop fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class A,B,C,D,E,F loop;
```

**1. Deploy reviewed configuration**

Model, prompt, tools, index and source revisions

**2. Capture telemetry**

MLflow traces, Gateway usage and application events

**3. Enforce runtime controls**

Authorization, tools, privacy and supported policies

**4. Evaluate sampled quality**

MLflow registered scorers and custom rules

**5. Monitor drift**

Query mix, sources, retrieval, generation and workflows

**6. Trigger alerts**

Operational SLOs, quality degradation and coverage loss

**7. Review significant cases**

Domain experts, incident responders and security staff

**8. Establish ground truth**

Reviewed expectations with applicability metadata

**9. Update evaluation dataset**

Preserve version and source provenance

**10. Compare release candidates**

Paired experiments and critical-case regression

**11. Authorize deployment**

Apply hard constraints and quality targets

**12. Verify recovery**

Confirm production behavior and continue monitoring

The loop is continuous because neither user demand nor the operating environment is static.

A well-run evaluation program is not simply a set of dashboards; it is a process for detecting failures, learning from them and verifying that future releases avoid recurrence.

# **Part XV — Certification Exam Reasoning**

## **63. Scenario-to-solution mapping**

| Exam scenario                                             | Best reasoning                                                              |
| --------------------------------------------------------- | --------------------------------------------------------------------------- |
| Need to understand one incorrect production answer        | Inspect MLflow trace and retrieval spans                                    |
| Need automated semantic quality evaluation of live traces | Registered MLflow production scorer                                         |
| Need to control judge cost                                | Configure trace sampling                                                    |
| Rare high-risk cases are missed by sampling               | Add targeted review and dedicated regression cases                          |
| Need model-token usage                                    | `system.ai_gateway.usage`                                                   |
| Need raw request/response data for one model service      | Unity Gateway inference table                                               |
| Need centrally governed Gateway model/MCP trace data      | Unified Gateway trace table                                                 |
| Need complete application workflow diagnosis              | Application-level MLflow instrumentation                                    |
| Need authoritative consequential business audit           | Separate trusted business audit records                                     |
| SQL alert query indicates high failure rate               | Configure Databricks SQL alert                                              |
| SQL data arrives late                                     | Account for ingestion delay; use lower-latency telemetry for urgent signals |
| The index ingests zero rows                               | Cannot conclude the index is current                                        |
| New source revision isn't searchable                      | Investigate publication and index synchronization                           |
| Quality drops as query types change                       | Query-distribution drift and cohort analysis                                |
| Same cases become worse after a model change              | Model/response regression evaluation                                        |
| Groundedness high but exceptions omitted                  | Check retrieval sufficiency and required-fact coverage                      |
| Production scorer throws errors                           | Fix monitoring coverage; don't treat errors as passing scores               |
| Reviewer identifies a new failure                         | Add reviewed expectations to versioned dataset                              |
| New release scores higher but executes unauthorized tool  | Block promotion and investigate                                             |
| Quality metrics contain sensitive prompts                 | Apply privacy controls to tracing and logs                                  |
| Need to identify an actual model change                   | Track destination model and release configuration                           |
| Need to avoid duplicate incident notifications            | Deduplicate and configure notification frequency                            |

## **64. High-value certification traps**

**Trap 1 — A production endpoint is healthy because HTTP success is high.** Incorrect. Answer quality and business correctness can still degrade.

**Trap 2 — MLflow production monitoring blocks unsafe responses.** Incorrect. Scheduled/sample-based quality scorers are not synchronous enforcement controls.

**Trap 3 — Gateway usage records equal employee conversations.** Incorrect. One conversation may generate multiple invocations.

**Trap 4 — Inference tables and MLflow traces contain identical information.** Incorrect. They capture different execution boundaries.

**Trap 5 — The unified Gateway trace table guarantees every end-to-end agent trace is complete.** Incorrect. Delivery is best-effort and multi-hop correlation has current limitations.

**Trap 6 — A zero AI Search ingestion rate proves freshness.** Incorrect. It may mean either no changes or a synchronization problem.

**Trap 7 — A high production pass rate is meaningful without sample coverage.** Incorrect. Missing or biased samples can distort results.

**Trap 8 — A rising error rate is always model drift.** Incorrect. Infrastructure, permissions, quota or dependencies may be responsible.

**Trap 9 — A shift in average correctness proves the model regressed.** Incorrect. Query-distribution drift may explain the change.

**Trap 10 — Groundedness is a sufficient measure of RAG quality.** Incorrect. Completeness, source applicability and correctness remain separate.

**Trap 11 — An updated model is the only possible reason for answer changes.** Incorrect. Sources, indexes, prompts and tools can all change behavior.

**Trap 12 — A customer complaint is automatically ground truth.** Incorrect. It requires appropriate validation.

**Trap 13 — Every offline custom scorer works in managed production monitoring.** Incorrect. Current production support and notebook registration requirements apply.

**Trap 14 — Logging every raw prompt is necessary for useful monitoring.** Incorrect. Privacy-minimized telemetry can support many operational analyses.

**Trap 15 — SQL alerts provide real-time notification regardless of data latency.** Incorrect. They depend on query schedules and data arrival.

**Trap 16 — An error budget permits a certain number of privacy breaches.** Incorrect. Operational error budgets do not waive mandatory security obligations.

**Trap 17 — Deleting a revoked source record automatically removes all downstream copies.** Incorrect. Indexes, caches, traces and retention systems must be considered.

**Trap 18 — Continuous evaluation removes the need for pre-release testing.** Incorrect. Offline evaluation, release gates and production monitoring complement one another.

# **Part XVI — Official References**

[MLflow Production Monitoring](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/production-monitoring?utm_source=chatgpt.com)Registered scorers, trace sampling, filters, operational identity and configuration

[MLflow Custom Code-Based Scorers](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/custom-scorers?utm_source=chatgpt.com)Offline versus production scorer support

[MLflow Traces in Unity Catalog](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/trace-unity-catalog/?utm_source=chatgpt.com)Governed, SQL-queryable OpenTelemetry trace storage

[Govern and Redact Traces](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/govern-redact?utm_source=chatgpt.com)Client-side span processors and trace privacy

[Unity Gateway Usage Tracking](https://docs.databricks.com/aws/en/ai-gateway/usage-tracking?utm_source=chatgpt.com)Usage system table, request metadata, tokens and service metrics

[Unity Gateway Inference Tables](https://docs.databricks.com/aws/en/ai-gateway/inference-tables?utm_source=chatgpt.com)Model request/response logging, latency and schema

[Unity Gateway Unified Trace Table](https://docs.databricks.com/aws/en/ai-gateway/unified-trace-table?utm_source=chatgpt.com)Centralized Gateway model/MCP traces and current limitations

[Monitor AI Search Endpoints](https://docs.databricks.com/aws/en/ai-search/monitor-endpoints?utm_source=chatgpt.com)Query errors, ingestion and embedding metrics

[Create Databricks SQL Alerts](https://docs.databricks.com/aws/en/sql/user/alerts/create?utm_source=chatgpt.com)Conditions, schedules, thresholds and notifications

[Human Feedback and Evaluation Datasets](https://docs.databricks.com/aws/en/mlflow3/genai/human-feedback/?utm_source=chatgpt.com)Review queues, labeling, feedback and ground-truth expectations

## **65. Lesson 6.4 — Key takeaways**

1. **Production quality must be measured separately from infrastructure availability.**
2. MLflow traces support end-to-end application diagnosis, while Gateway data supports service-level observability.
3. Unity Gateway usage, inference tables and unified Gateway traces have different scopes.
4. The unified Gateway trace table is now the recommended choice for new Gateway-level observability deployments, subject to its limitations.
5. MLflow production monitoring evaluates sampled traces and attaches scorer feedback.
6. Sampling controls cost but creates uncertainty and can miss rare high-impact cases.
7. Evaluation errors and missing traces must be tracked independently of application-quality failures.
8. Query drift, source drift, retrieval drift, model drift and workflow drift require different diagnoses.
9. Source revision changes can alter RAG behavior without any model update.
10. Zero index-ingestion activity is not sufficient evidence of index freshness.
11. SLOs need explicitly defined populations, windows and measurement sources.
12. Operational error budgets never replace mandatory security or business controls.
13. SQL dashboards and alerts can detect patterns, but their timeliness is constrained by data delivery.
14. Human feedback must be reviewed before it becomes authoritative evaluation ground truth.
15. Privacy controls must cover MLflow traces, Gateway logs, review workflows and evaluation datasets.
16. Incident cases should become regression tests after appropriate review.
17. Tracking exact model, prompt, source, retrieval and tool revisions is essential for root-cause analysis.
18. **Continuous evaluation means detecting degradation, understanding its cause, correcting it, and verifying that it does not recur.**

