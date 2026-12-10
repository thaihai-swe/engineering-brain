---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 4 — Assembling and Deploying Applications**

## **Lesson 4.4: Batch Inference, Data Pipelines, and Scalable GenAI Processing**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · SQL `ai_query` · PySpark · Delta Lake · Lakeflow · Incremental processing · Banking use cases · No knowledge checks

## **1. Purpose of this lesson**

In Lessons 4.1–4.3, we learned how to package applications, deploy inference endpoints, and govern models and resource dependencies.

So far, most of our examples have been interactive:

> An employee asks a question, the banking assistant retrieves evidence, calls a model, and returns an answer.

But imagine a bank has **500,000 historical policy clauses** that must be classified, summarized, and checked for missing metadata.

Sending each clause manually through an interactive chatbot would be inefficient.

Instead, the bank needs a scalable data-processing workflow that:

- Reads governed records from Delta Lake.
- Applies preprocessing and data-quality checks.
- Performs model inference over many records.
- Produces validated structured results.
- Persists outputs in Unity Catalog.
- Processes new or changed records incrementally.
- Retries failures without corrupting existing results.
- Tracks throughput, cost, and quality.

This is **batch GenAI inference**.

Databricks supports this through AI Functions, especially `ai_query`, together with Spark, Delta Lake, Lakeflow pipelines, Lakeflow Jobs, and Structured Streaming. The current documentation describes complete pipelines that combine ingestion, preprocessing, inference, and postprocessing. 

### **Central principle**

**Distributed batch inference is not simply calling an LLM many times. It is coordinating expensive, potentially nondeterministic external computations inside a reliable data-processing system.**

That distinction explains most of the design decisions in this lesson.

## **2. How Lesson 4.4 fits Domain 4**

| Lesson                    | Primary capability                                                       |
| ------------------------- | ------------------------------------------------------------------------ |
| 4.1 — Packaging           | Turn application code into a deployable artifact                         |
| 4.2 — Serving             | Operate online endpoints and inference APIs                              |
| 4.3 — Governance          | Control models, identities, permissions, and releases                    |
| **4.4 — Batch Inference** | **Process large datasets with scalable and recoverable GenAI workflows** |

Our continuing example is the fictional **Enterprise Mortgage Policy Processing Platform**.

Unlike the interactive Mortgage Policy Assistant, this pipeline processes policy records automatically.

Its outputs can subsequently support AI Search, analytics, evaluation datasets, or human review.

All banking policies, tables, records, thresholds, and evaluation targets below are synthetic. No Databricks workload has been executed.

# **Part I — Online, Batch, and Streaming Inference**

## **3. Three execution patterns**

**Online inference**

A user or application sends an individual request and expects a responsive result.

Example: An employee asks what documentation is required for a mortgage.

**Batch inference**

A finite dataset is processed as a workload. Results are written to a durable output destination.

Example: Classify 500,000 policy clauses overnight.

**Streaming or micro-batch inference**

New or updated data is processed incrementally as it arrives, generally with managed progress tracking.

Example: Extract metadata from newly approved policy documents throughout the day.

### **Compare their operational goals**

| Dimension             | Online              | Batch                      | Streaming/micro-batch                   |
| --------------------- | ------------------- | -------------------------- | --------------------------------------- |
| Primary objective     | Low request latency | Efficient bulk processing  | Fresh incremental results               |
| Input                 | Individual request  | Bounded dataset            | Continuous change stream                |
| Output                | Immediate response  | Delta table or artifact    | Continuously updated table              |
| Failure handling      | Per-request errors  | Retry failed records/tasks | Checkpoint and replay                   |
| Performance metric    | p95 latency         | Rows/hour and cost/row     | Processing lag and throughput           |
| State                 | Request context     | Batch/job state            | Persistent offsets and state            |
| Typical orchestration | Serving runtime     | Lakeflow Jobs              | Structured Streaming/Lakeflow pipelines |

### **An important subtlety**

Batch does not necessarily mean that the model processes an entire dataset in one physical invocation.

The execution engine may distribute many inference requests concurrently.

The batching benefit comes from **managed orchestration, throughput optimization, durable outputs, and failure recovery**.

## **4. Interactive RAG versus offline RAG preparation**

Recall the two pipelines:

Online RAG

Employee question

AI Search retrieval

Context assembly

LLM answer

Validated response

Offline GenAI processing

Document records

Data validation

AI extraction/classification

Delta result tables

Search/analytics inputs

Online RAG answers user questions. Offline GenAI processing enriches and validates the data that downstream applications consume.

This separation often improves production reliability.

For example, extracting document classifications once during ingestion is usually preferable to asking the online model to rediscover those classifications every time an employee searches.

# **Part II — **`ai_query`** from First Principles**

## **5. What is **`ai_query`**?**

`ai_query` is a Databricks SQL function that invokes a supported model-serving endpoint and returns the inference result.

A simple form is:

```sql
SELECT ai_query(
    'model-service-name',
    'Summarize this text.'
);
```

More importantly, it can operate on a column:

```sql
SELECT
    document_id,
    ai_query(
        'model-service-name',
        CONCAT(
            'Summarize: ',
            clause_text
        )
    ) AS summary
FROM banking.prepared.policy_clauses;
```

Each selected row supplies its own prompt.

Databricks can execute these inference operations as part of a distributed SQL or Spark workload. 

### **Why this is significant**

Without `ai_query`, an engineer might:

1. Collect thousands of rows to the driver.
2. Loop through them in Python.
3. Make external HTTP calls.
4. Manually manage concurrency.
5. Manually persist successful results.
6. Manually recover failed items.

That pattern becomes difficult to manage at scale.

`ai_query` lets us express model inference as a data transformation within supported Databricks processing workflows.

## **6. Current **`ai_query`** requirements**

As documented on November 5, 2026:

- `ai_query` is not available on Classic SQL warehouses.
- Databricks Runtime 15.4 LTS or above is currently required, with 18.2 or above recommended for newer features and performance.
- The workspace must be in a supported region.
- The relevant model service must be supported and accessible.
- Custom and external endpoints have additional endpoint and permission requirements.

The documentation also announces an upcoming runtime requirement change, so production teams should verify the requirement for their exact Databricks Runtime version. 

### **Types of models**

| Model category                     | Example usage                                            |
| ---------------------------------- | -------------------------------------------------------- |
| Databricks-hosted foundation model | Text summarization and extraction                        |
| Custom Model Serving endpoint      | Structured ML/pyfunc inference                           |
| External-model serving endpoint    | Supported external model integration                     |
| Supported provisioned model        | Batch inference using supported `ai_query` configuration |

### **Important 2026 platform nuance**

For supported provisioned-throughput models, Databricks' AI Functions batch execution manages inference scaling separately rather than simply consuming the endpoint's provisioned compute allocation. Do not assume the performance or billing characteristics of a live provisioned endpoint automatically apply to `ai_query` batch execution. 

## **7. The fundamental SQL interface**

For a supported foundation model:

```text
ai_query(endpoint, request)
```

The `request` is typically a string expression.

For a custom serving endpoint with a model signature, the request can be a column or a `STRUCT` whose fields correspond to model input features.

For example:

```sql
SELECT ai_query(
    endpoint => 'mortgage-classifier-endpoint',
    request => named_struct(
        'policy_text', clause_text,
        'product_type', 'HOME_LOAN'
    )
);
```

This custom-endpoint example assumes an existing compatible endpoint.

### **Why the **`STRUCT`** matters**

A custom model may expect:

```text
policy_text
product_type
```

rather than one combined prompt string.

The SQL request must satisfy that model's registered serving contract.

# **Part III — Complete Banking Batch Reference Architecture**

```mermaid
flowchart TD
    subgraph Ingestion["1. Ingestion & Change Detection"]
        SRC["banking.prepared.policy_clauses"] --> CDF["Change Data Feed / Delta Streaming"]
        CDF --> FILT["Filter: Approved & Effective Clauses"]
    end

    subgraph BatchCompute["2. Scalable Distributed Inference"]
        FILT --> KEY["Generate Idempotency Key (SHA-256)"]
        KEY --> AIQ["Batch ai_query() via PySpark / SQL<br/>(Provisioned Throughput Endpoint)"]
        AIQ --> STG["banking.operations.policy_inference_stage<br/>(Delta Lake Stage)"]
    end

    subgraph ValidationGold["3. Quality Gate & Serving"]
        STG --> VAL{"Schema & Grounding Gate"}
        VAL -->|Pass| MERGE["Idempotent MERGE into<br/>banking.serving.policy_enrichment"]
        VAL -->|Fail| QUAR["Quarantine / Dead Letter Table"]
        MERGE --> SYNC["Databricks AI Search Sync"]
        MERGE --> MON["Lakehouse Monitoring"]
    end
```

## **8. Define the banking workload**

Our fictional bank maintains an approved policy-clause table:

```text
banking.prepared.policy_clauses
```

Each record represents a clause extracted from an approved document.

The batch pipeline must produce:

- A short summary.
- A policy category.
- Whether the clause describes an exception.
- The original source reference.
- The model and prompt revision used.
- A validation status.
- A durable record suitable for audit and reprocessing.

### **The central architecture**

**Approved policy source**

Unity Catalog volume and Delta source tables

**Input eligibility**

Approved · Current/applicable · Authorized · Changed

**Preprocessing**

Normalize · Validate · Deduplicate · Minimize PII

**Batch model inference**

SQL ai_query · Supported foundation model

**Validation and quarantine**

Response schema · Allowed categories · Error records

**Delta Lake publication**

Idempotent MERGE · Revision-aware results

**Downstream consumers**

AI Search · Analytics · Evaluation · Human review

**Operations**

Lakeflow Jobs · CDF · Monitoring · Cost

### **The key design decision**

We will first build a **bounded scheduled batch**.

Once that works reliably, we'll introduce incremental processing through change detection and Structured Streaming.

This progression makes it easier to understand the difference between a valid transformation and a recoverable production pipeline.

## **9. Source table design**

For the fictional example:

```sql
CREATE SCHEMA IF NOT EXISTS banking.prepared;
CREATE SCHEMA IF NOT EXISTS banking.serving;
CREATE SCHEMA IF NOT EXISTS banking.operations;

CREATE TABLE IF NOT EXISTS
banking.prepared.policy_clauses (
    clause_id STRING,
    document_id STRING,
    document_version INT,
    product_type STRING,
    clause_text STRING,
    approval_status STRING,
    effective_date DATE,
    content_hash STRING
)
USING DELTA;
```

This is a teaching schema. The source system should enforce its own stable record identities, source versioning and approval authority.

### **Why these columns?**

| Column             | Purpose                         |
| ------------------ | ------------------------------- |
| `clause_id`        | Stable business record identity |
| `document_id`      | Source provenance               |
| `document_version` | Source lifecycle                |
| `product_type`     | Applicability filtering         |
| `clause_text`      | Content to process              |
| `approval_status`  | Publication eligibility         |
| `effective_date`   | Time applicability              |
| `content_hash`     | Change detection                |
| `updated_at`       | Operational freshness           |

The source table should not rely on `updated_at` alone to detect semantic changes. The content hash allows the application to distinguish actual text changes from unrelated metadata updates.

## **10. Insert a small synthetic dataset**

```sql
INSERT INTO banking.prepared.policy_clauses
VALUES
(
  'C001',
  'HOME-POLICY',
  4,
  'HOME_LOAN',
  'Self-employed applicants must supply two years of complete federal tax returns.',
  'APPROVED',
  DATE '2026-01-01',
  'hash-c001-v1'
),
(
  'C002',
  'HOME-POLICY',
  4,
  'HOME_LOAN',
  'Applicants with an established relationship of at least 36 months may substitute audited financial statements.',
  'APPROVED',
  DATE '2026-01-01',
  'hash-c002-v1'
),
(
  'C003',
  'HOME-POLICY',
  4,
  'HOME_LOAN',
  'Internal marketing summaries do not establish lending documentation standards.',
  'REVOKED',
  DATE '2026-01-01',
  'hash-c003-v1'
);
```

These examples do not establish any actual bank's mortgage requirements.

They simply let us demonstrate extraction and validation.

## **11. Filter before model inference**

An expensive inference function should operate only on eligible records.

For example:

```sql
CREATE OR REPLACE TEMP VIEW eligible_clauses AS
SELECT
    clause_id,
    document_id,
    document_version,
    product_type,
    clause_text,
    content_hash
FROM banking.prepared.policy_clauses
WHERE approval_status = 'APPROVED'
  AND product_type = 'HOME_LOAN'
  AND effective_date <= CURRENT_DATE()
  AND clause_text IS NOT NULL
  AND length(trim(clause_text)) > 0;
```

This avoids paying for inference over empty and unapproved records.

### **A subtle governance point**

A SQL `WHERE` clause helps define the workload, but authorization is still enforced independently through Unity Catalog and approved source-access controls.

If unapproved clauses are confidential, the job identity should not receive unnecessary access to them merely because the query includes a filter.

Where possible, expose an approved view or source table restricted to the intended workload.

# **Part IV — Structured Batch Inference**

## **12. Basic classification with **`ai_query`

Suppose the model must classify clauses into:

```text
DOCUMENTATION
EXCEPTION
OTHER
```

We can use a prompt:

```sql
SELECT
    clause_id,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify this fictional policy clause as ',
            'DOCUMENTATION, EXCEPTION, or OTHER: ',
            clause_text
        )
    ) AS raw_category
FROM eligible_clauses;
```

The model service name is an example listed in Databricks' supported batch-model documentation; availability must be confirmed in the workspace. 

### **Why prompt-only labels are fragile**

A model might return:

```text
The category is EXCEPTION.
```

rather than:

```text
EXCEPTION
```

This may break downstream transformations expecting an exact enum value.

Structured output provides a better contract.

## **13. Structured responses with **`responseFormat`

For a compatible model, we can request a defined structure.

```sql
SELECT
    clause_id,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify the policy clause. ',
            'Respond with a JSON object containing: ',
            'category (DOCUMENTATION|EXCEPTION|OTHER), ',
            'summary (one sentence), ',
            'is_exception (boolean). Clause: ',
            clause_text
        ),
        responseFormat => 'STRUCT<category:STRING, summary:STRING, is_exception:BOOLEAN>'
    ) AS parsed_result
FROM eligible_clauses;
```

Databricks documents `responseFormat` for supported chat-model structured output, including DDL-style schemas and JSON Schema representations. 

### **Structural versus semantic validation**

The returned structure might be:

```json
{
  "category": "DOCUMENTATION",
  "summary": "Applicants must supply income evidence.",
  "is_exception": false
}
```

But the format alone does not prove the classification is correct.

A follow-up validation step should check the enum values and any business relationships between fields.

For example:

```sql
category IN ('DOCUMENTATION', 'EXCEPTION', 'OTHER')
```

The application should also evaluate whether summaries preserve required qualifications.

## **14. Capture row-level inference failures**

By default, model errors can fail the query.

Databricks provides:

```sql
failOnError => false
```

which returns a structured result including the response and an error message when supported endpoint-level inference errors occur.

This allows a pipeline to retain successful rows while identifying failures. It does not catch every possible SQL or authorization failure. 

```sql
CREATE OR REPLACE TABLE
banking.operations.policy_inference_stage
USING DELTA
AS
SELECT
    clause_id,
    document_id,
    document_version,
    content_hash,
    ai_query(
        'system.ai.gpt-oss-20b',
        CONCAT(
            'Classify this policy clause as ',
            'DOCUMENTATION, EXCEPTION, or OTHER. ',
            'Summarize faithfully. Clause: ',
            clause_text
        ),
        responseFormat => 'STRUCT<category:STRING, summary:STRING, is_exception:BOOLEAN>',
        failOnError => false
    ) AS inference_result,
    CURRENT_TIMESTAMP() AS processed_at
FROM eligible_clauses;
```

### **Why create a staging table?**

Because once inference results are materialized:

- Validation can run without invoking the LLM again.
- Failed records can be isolated.
- Successful results can be published.
- Operators can inspect failures.
- Downstream transformations can be rerun independently of inference.

A temporary view alone is not a durable execution boundary.

### **Important safety qualification**

This `CREATE OR REPLACE TABLE` pattern is for a **bounded development run**, not the recommended production incremental design.

Repeated execution can rescore every eligible record and overwrite historical staging results.

Later sections replace it with a stable request identity and revision-aware processing.

## **15. Separate successful and failed results**

Since `failOnError => false` returns a `STRUCT`, we can inspect:

```text
inference_result.response
inference_result.errorMessage
```

For successful records:

```sql
SELECT
    clause_id,
    inference_result.response AS extraction
FROM banking.operations.policy_inference_stage
WHERE inference_result.errorMessage IS NULL;
```

For failed records:

```sql
SELECT
    clause_id,
    inference_result.errorMessage AS error_message,
    processed_at
FROM banking.operations.policy_inference_stage
WHERE inference_result.errorMessage IS NOT NULL;
```

These queries avoid triggering another model call.

### **Why a separate failure dataset?**

A failed inference should not become:

```json
{
  "category": "OTHER",
  "summary": ""
}
```

because that conceals the operational failure as a valid business classification.

Keep explicit statuses:

```text
SUCCEEDED
RETRYABLE_ERROR
NON_RETRYABLE_ERROR
VALIDATION_FAILED
REVIEW_REQUIRED
```

The status classification belongs to trusted pipeline logic, not only the model.

# **Part V — PySpark and Distributed Inference**

## **16. Why use PySpark?**

SQL is often the simplest choice for a straightforward row-wise transformation.

PySpark becomes useful when the pipeline requires more complicated processing, such as:

- Joining multiple source tables.
- Filtering by sophisticated eligibility rules.
- Computing hashes and revision keys.
- Preparing custom prompt columns.
- Combining AI Functions with deterministic transformations.
- Writing to multiple Delta tables.
- Integrating specialized Python packages.

The key idea is that **Spark DataFrames describe distributed computations**.

Unlike pandas, a Spark DataFrame is not automatically collected into the driver's memory.

## **17. Build a Spark DataFrame pipeline**

Read the source:

```python
from pyspark.sql import functions as F

source = spark.table(
    "banking.prepared.policy_clauses"
)
eligible = (
    source
    .filter(
        (F.col("approval_status") == "APPROVED")
        & (F.col("product_type") == "HOME_LOAN")
        & (F.col("effective_date") <= F.current_date())
        & F.col("clause_text").isNotNull()
        & (F.length(F.trim("clause_text")) > 0)
    )
    .select(
        "clause_id",
        "document_id",
        "document_version",
        "content_hash",
        "clause_text"
    )
)
```

### **Why not call **`collect()`**?**

This would transfer the data to the driver:

```python
records = eligible.collect()
```

For hundreds of thousands of large policy passages, that can cause memory pressure and defeat distributed processing.

Prefer transformations and inference operating on DataFrame columns.

## **18. Invoke **`ai_query`** from PySpark**

Spark SQL expressions can invoke `ai_query` within a DataFrame transformation.

```python
from pyspark.sql import functions as F

schema_ddl = (
    "STRUCT<category:STRING,"
    "summary:STRING,"
    "is_exception:BOOLEAN>"
)
# SQL-escape the DDL used as a string literal.
schema_sql = schema_ddl.replace("'", "''")

inferred = eligible.withColumn(
    "inference_result",
    F.expr(f"""
        ai_query(
            'system.ai.gpt-oss-20b',
            concat(
                'Classify this policy clause as ',
                'DOCUMENTATION, EXCEPTION, or OTHER. ',
                'Summarize faithfully. Clause: ',
                clause_text
            ),
            responseFormat => '{schema_sql}',
            failOnError => false
        )
    """)
)
```

This builds a distributed inference expression.

### **Important Spark concept: lazy evaluation**

A transformation such as:

```python
inferred = eligible.withColumn(...)
```

usually builds a query plan.

Execution occurs when an action requires results, such as a write or materialization.

Therefore, avoid unnecessarily repeating actions over an uncached, inference-bearing DataFrame.

For example:

```python
inferred.count()
inferred.write.saveAsTable(...)
```

may cause additional computation depending on optimization and caching behavior.

Do not assume that constructing a DataFrame or viewing its plan has already produced and durably saved model results.

## **19. Persist the inference result once**

For a controlled bounded run:

```python
(
    inferred
    .select(
        "clause_id",
        "document_id",
        "document_version",
        "content_hash",
        "inference_result"
    )
    .withColumn(
        "processed_at",
        F.current_timestamp()
    )
    .write
    .format("delta")
    .mode("overwrite")
    .saveAsTable(
        "banking.operations.policy_inference_stage"
    )
)
```

This provides a durable intermediate result.

In a production pipeline, use release-scoped staging or an append/upsert pattern so concurrent runs do not overwrite each other's results.

### **Why persistence matters for LLM inference**

A conventional Spark arithmetic expression is typically deterministic.

An LLM inference call is more expensive and may return different text on a repeated invocation.

Even if the eventual Delta write is transactional, it is valuable to avoid unnecessarily issuing external model calls twice.

## **20. When a Spark UDF is appropriate**

`ai_query` is not the only way to run batch inference.

Databricks also documents batch inference using registered MLflow models and Spark UDFs. 

A Spark UDF is useful when you need to run a compatible model directly within distributed execution.

For example, traditional predictive models can be loaded into Spark workers and used to score DataFrame records.

### **Why not put unrestricted HTTP calls in a Python UDF?**

A naive UDF that invokes an LLM REST API for every row can produce:

- Uncontrolled concurrent requests.
- Excessive connection overhead.
- Rate-limit failures.
- Duplicate calls on Spark retries.
- Difficult credential management.
- Poor observability.
- Unpredictable cost.

For supported Databricks model services, `ai_query` is generally the better starting point for large-scale SQL/Spark GenAI inference.

If you need a custom API client, use a carefully designed partition/batch executor with quotas, authentication, timeouts and idempotency—not an uncontrolled per-row call.

# **Part VI — Delta Lake Output Persistence**

## **21. Why use Delta Lake for inference outputs?**

LLM inference produces data that other systems may consume.

Delta Lake gives us:

- Transactional table writes.
- Schema management.
- Upserts through `MERGE`.
- Versioned table history.
- Structured Streaming integration.
- Change data feed.
- Governed access through Unity Catalog.

These properties make it more suitable than writing thousands of unmanaged JSON files into an arbitrary folder.

### **Output architecture**

```mermaid
flowchart TD
    P["banking.prepared.policy_clauses<br/>(Cleaned Bronze / Silver)"] --> O["banking.operations.policy_inference_stage<br/>(Batch ai_query inference)"]
    O --> S["banking.serving.policy_enrichment<br/>(Validated Gold Serving)"]
    S --> C["AI Search / Analytics / Evaluation"]
```

The staging table preserves raw inference outcomes.

The serving table contains validated, published results.

## **22. Define a validated output table**

```sql
CREATE TABLE IF NOT EXISTS
banking.serving.policy_enrichment (
    clause_id STRING,
    document_id STRING,
    document_version INT,
    content_hash STRING,
    category STRING,
    summary STRING,
    is_exception BOOLEAN,
    inference_revision STRING,
    published_at TIMESTAMP
)
USING DELTA;
```

### **Why include **`inference_revision`**?**

Because an inference result depends on more than the source text.

Consider:

```text
Source clause C001
    +
Prompt version P3
    +
Model version M2
    +
Output schema S1
```

If the prompt changes, we may intentionally reprocess the same unchanged clause.

Therefore, the result identity should account for both:

1. The source revision.
2. The inference configuration revision.

## **23. Design an idempotency key**

A useful logical key is:

\\[ K = (\text{clause ID}, \text{content hash}, \text{inference revision}) \\]

This distinguishes:

- A clause that changed.
- An unchanged clause processed with a new model/prompt.
- A retried execution of the same logical inference request.

For example:

```text
C001 : hash-v1 : inference-v3
```

### **Important distinction**

This is an **application-level logical key**.

A Delta `MERGE` can prevent duplicate published rows for that key when correctly designed, but it does not automatically prevent duplicate external LLM calls.

We will return to that distinction in the retry section.

## **24. Validate before publishing**

We can transform the staging output into a validated table.

```sql
CREATE OR REPLACE TEMP VIEW validated_stage AS
SELECT
    clause_id,
    document_id,
    document_version,
    content_hash,
    inference_result.response.category AS category,
    inference_result.response.summary AS summary,
    inference_result.response.is_exception AS is_exception,
    'mortgage-enrichment-v1' AS inference_revision,
    CURRENT_TIMESTAMP() AS published_at,
    CASE
        WHEN inference_result.errorMessage IS NOT NULL
        THEN 'INFERENCE_ERROR'
        WHEN inference_result.response.category NOT IN (
            'DOCUMENTATION',
            'EXCEPTION',
            'OTHER'
        )
        THEN 'INVALID_CATEGORY'
        WHEN length(trim(inference_result.response.summary)) = 0
        THEN 'EMPTY_SUMMARY'
        ELSE 'VALID'
    END AS validation_status
FROM banking.operations.policy_inference_stage;
```

This is a deterministic validation layer.

It checks structural and basic business invariants.

It does not establish that the summary faithfully reflects the source clause.

For that, add targeted source-aware evaluation.

## **25. Publish with **`MERGE`

```sql
MERGE INTO
banking.serving.policy_enrichment AS target
USING (
    SELECT *
    FROM validated_stage
    WHERE validation_status = 'VALID'
) AS source
ON target.clause_id = source.clause_id
WHEN MATCHED
  AND target.content_hash <> source.content_hash
THEN UPDATE SET
    target.document_version = source.document_version,
    target.content_hash = source.content_hash,
    target.category = source.category,
    target.summary = source.summary,
    target.is_exception = source.is_exception,
    target.inference_revision = source.inference_revision,
    target.published_at = source.published_at
WHEN NOT MATCHED THEN INSERT (
    clause_id,
    document_id,
    document_version,
    content_hash,
    category,
    summary,
    is_exception,
    inference_revision,
    published_at
) VALUES (
    source.clause_id,
    source.document_id,
    source.document_version,
    source.content_hash,
    source.category,
    source.summary,
    source.is_exception,
    source.inference_revision,
    source.published_at
);
```

### **Important prerequisite**

The `source` relation must contain at most one row per merge key.

Otherwise, duplicate source matches can cause errors or ambiguous updates.

Databricks documents the duplicate-match conditions for Delta `MERGE`. 

### **Production improvement**

For immutable inference results, consider `WHEN NOT MATCHED THEN INSERT` without updating an existing successful result.

That prevents a retry from replacing an accepted result with a different model response under the same logical inference key.

If a new inference result is intentional, assign a new inference revision or attempt identity.

## **26. Why **`MERGE`** is better than repeated appends**

Consider three executions of the same job.

A naive append might create:

| clause_id | inference_revision | category      |
| --------- | ------------------ | ------------- |
| C001      | v1                 | DOCUMENTATION |
| C001      | v1                 | DOCUMENTATION |
| C001      | v1                 | DOCUMENTATION |

A properly designed `MERGE` can maintain one published row for each logical key.

However, no relational key by itself guarantees that your upstream LLM was invoked only once.

**Idempotent publication and idempotent external inference are distinct guarantees.**

# **Part VII — Incremental Processing and Change Data Feed**

## **27. Why full reprocessing is often wasteful**

Suppose the bank has 500,000 policy clauses.

Only 120 changed today.

A full batch would process all 500,000 again.

An incremental pipeline should ideally process only the changed clauses, plus any records that require reprocessing because the model or prompt configuration changed.

### **Two independent change sources**

**Source change:** Clause text, applicability, approval status or metadata changes.

**Inference change:** The prompt, generation model, schema or extraction logic changes.

A production pipeline should respond differently to these events.

For example:

```mermaid
flowchart TD
    C1["Clause text changed"] --> A1["Reprocess affected clause"]
    C2["Prompt v3 → v4"] --> A2["Reprocess selected corpus or evaluation cohort"]
    C3["Source approval revoked"] --> A3["Remove or invalidate published output"]
```

Do not treat a revoked document as simply another input to summarize. Its previously published results may need to be withdrawn.

## **28. Change Data Feed**

Delta Change Data Feed (CDF) exposes row-level changes from a Delta table after CDF is enabled.

It can indicate:

- Inserts.
- Deletes.
- Update preimages.
- Update postimages.

Databricks recommends using CDF with Structured Streaming when incrementally processing changes. 

Enable CDF on the source:

```sql
ALTER TABLE banking.prepared.policy_clauses
SET TBLPROPERTIES (
    delta.enableChangeDataFeed = true
);
```

### **Important CDF behavior**

Enabling CDF does not retroactively create a complete change history for all earlier table versions.

The pipeline must define its initial-load strategy and starting point.

CDF history is also subject to source-table retention and cleanup. A consumer that falls too far behind can encounter unavailable change versions.

### **Why changes matter beyond inference**

If an approved policy is deleted or revoked, downstream AI Search and serving tables must stop exposing stale content.

An incremental pipeline must reconcile updates and deletions, not merely append newly generated summaries.

## **29. Incremental processing flow**

**Delta source change**

Insert · Update · Delete · Approval change

**CDF or streaming source**

Read records since saved progress

**Change interpretation**

Determine latest state and publication eligibility

**Inference planning**

Identify missing source/configuration combinations

**Model inference**

Process eligible new or changed records

**Validated publication**

Revision-aware upsert or withdrawal

**Checkpoint and monitoring**

Record progress, lag and failures

### **Why use a change planner?**

A record's current state and its change event are not the same thing.

For example, a document may change from:

```text
APPROVED → REVOKED
```

That change requires an output invalidation, not a fresh classification.

By interpreting the change first, the pipeline avoids unnecessary inference and handles governance correctly.

# **Part VIII — Structured Streaming and Checkpoints**

## **30. What is a streaming checkpoint?**

Structured Streaming uses checkpoints to preserve execution progress.

A checkpoint can track the source offsets or other state needed to continue after a restart.

For a Delta source, the streaming engine can resume processing changes using the saved checkpoint rather than starting from the beginning.

Databricks documents checkpoint persistence and restart constraints. 

### **Checkpoint versus output table**

| Checkpoint                      | Delta output table                   |
| ------------------------------- | ------------------------------------ |
| Records processing progress     | Records business results             |
| Supports source offset recovery | Supports querying and downstream use |
| Specific to streaming query     | Independent managed dataset          |
| Must be managed carefully       | Governed through table lifecycle     |

A checkpoint does not replace an output table.

An output table does not tell Structured Streaming exactly which source changes have been processed.

## **31. Read a Delta Change Data Feed stream**

A PySpark streaming source can subscribe to CDF.

```python
changes = (
    spark.readStream
    .option("readChangeFeed", "true")
    .table(
        "banking.prepared.policy_clauses"
    )
)
latest_changes = changes.filter(
    F.col("_change_type").isin(
        "insert",
        "update_postimage",
        "delete"
    )
)
```

This is an incremental input stream.

A production implementation also needs to decide how to handle an initial snapshot, changing schemas, update ordering and source history retention.

### **Why include deletes?**

Because previously published summaries must not remain available after their source is removed or loses publication eligibility.

A correct CDC workflow implements both additions and withdrawals.

## **32. Use **`availableNow`** for scheduled incremental processing**

Databricks supports the `availableNow` trigger for processing available input and then stopping.

For example:

```python
checkpoint = (
    "/Volumes/banking/operations/checkpoints/"
    "policy_change_processor"
)
query = (
    latest_changes
    .writeStream
    .option("checkpointLocation", checkpoint)
    .trigger(availableNow=True)
    .foreachBatch(process_policy_changes)
    .start()
)
query.awaitTermination()
```

Here `process_policy_changes` is a required application function that must implement:

- Change-event reconciliation.
- Eligible-record filtering.
- Safe inference request planning.
- Durable staging.
- Delta publication.
- Delete/revocation handling.
- Failure recording.

It is intentionally not defined as a trivial append operation because that would hide the most important reliability responsibilities.

### **What **`availableNow`** does**

It processes data currently available under the supported trigger semantics, then terminates.

This is useful for scheduled incremental workflows that should not remain continuously active.

## **33. **`foreachBatch`** from first principles**

`foreachBatch()` provides the rows for each micro-batch to a Python function.

The callback receives:

```python
def process_batch(batch_df, batch_id):
    ...
```

The `batch_id` identifies the micro-batch for the streaming query.

Databricks specifically documents that `foreachBatch` provides **at-least-once execution semantics** by default and requires application-level deduplication for exactly-once effects. 

### **Why this matters**

Suppose a batch successfully calls an LLM 1,000 times.

Then the application crashes before recording progress.

After restart, the same micro-batch may run again.

The pipeline could call the model another 1,000 times.

Checkpointing helps track progress, but a failed batch may be replayed.

### **Appropriate design**

Use durable per-record request identities and staging:

```mermaid
flowchart TD
    S1["Source revision + inference revision"] --> S2["Durable request identity (inference_key)"]
    S2 --> S3["Check existing result in Delta cache"]
    S3 --> S4["Invoke model only for outstanding work"]
    S4 --> S5["Persist raw result in stage"]
    S5 --> S6["Publish via idempotent MERGE"]
```

This reduces unnecessary repeat calls and enables safe recovery.

It is not an automatic guarantee of exactly-once external model invocation.

## **34. The subtle problem with model calls inside **`foreachBatch`

A naive implementation might do:

```python
def process_batch(batch_df, batch_id):
    results = batch_df.withColumn(
        "prediction",
        F.expr("ai_query(...)")
    )
    results.write.mode("append").saveAsTable(
        "banking.serving.policy_enrichment"
    )
```

This is insufficient because:

- The inference may be repeated after failures.
- The output may contain duplicate rows.
- Invalid results may be published.
- Deletes are not reconciled.
- Model and prompt revisions aren't tracked.
- The job may exceed downstream capacity.

The correct implementation should use a durable request/result ledger and idempotent publication.

### **Batch-level idempotency is not always enough**

A single `batch_id` helps identify a replayed micro-batch.

But if the application needs to reprocess the same clause after a prompt change, we need a different logical inference identity.

Use both:

- Streaming progress identifiers.
- Business/inference revision keys.

# **Part IX — Retry and Idempotency Semantics**

## **35. Three levels of successful execution**

**Level A — Model inference succeeded**

The model returned a response.

**Level B — Result was durably recorded**

The response and its status were committed to a persistent store.

**Level C — Valid result was published**

The accepted result became available to downstream systems.

These levels are not equivalent.

An LLM may respond successfully but the database write may fail.

A database write may succeed but the model's answer may fail business validation.

A robust pipeline records and distinguishes these outcomes.

## **36. Model invocation is not always deterministic**

Even with a low temperature, different inference attempts may produce different wording or classifications.

Therefore, when reprocessing the same logical record:

- Prefer reusing a previously accepted result when appropriate.
- Keep an immutable attempt history when audit requirements justify it.
- Associate output with the exact model and prompt revision.
- Avoid silently replacing previously reviewed results.

### **Logical request identity**

```python
import hashlib

def inference_key(
    clause_id: str,
    content_hash: str,
    inference_revision: str
) -> str:
    raw = (
        f"{clause_id}|"
        f"{content_hash}|"
        f"{inference_revision}"
    )
    return hashlib.sha256(
        raw.encode("utf-8")
    ).hexdigest()
```

This provides a stable key for the same logical inference request.

### **Key limitation**

A key identifies duplicate logical requests.

To prevent duplicate external calls across concurrent workers, the runtime also needs atomic claiming or coordination.

Simply computing the same key in two workers does not prevent both workers from invoking the model simultaneously.

## **37. Retry policy**

| Failure                       | Retry?                         | Reason                     |
| ----------------------------- | ------------------------------ | -------------------------- |
| Temporary 429/rate limit      | Usually bounded retry          | Capacity pressure          |
| Temporary 5xx service error   | Usually bounded retry          | Transient failure          |
| Invalid input schema          | No                             | Input needs correction     |
| Missing source permission     | No                             | Authorization failure      |
| Unsupported model parameters  | No                             | Configuration error        |
| Model returned malformed JSON | Controlled repair/retry policy | Output contract failure    |
| Unsupported business claim    | Usually review/re-evaluation   | Not a transport failure    |
| Source was revoked            | No new inference               | Withdraw old result        |
| Unknown outcome after timeout | Reconcile first                | May already have succeeded |

### **Exponential backoff**

A basic delay strategy is:

\\[ d_n = \min(d\_{\max}, d_0 2^n)+\epsilon \\]

where \\(\epsilon\\) is jitter.

In a distributed system, jitter reduces the risk of thousands of workers retrying simultaneously.

However, the pipeline must also enforce an overall work budget. Infinite retries can exhaust both time and money.

# **Part X — Lakeflow Jobs and Orchestration**

## **38. Why orchestration is needed**

A batch pipeline generally contains several dependent stages.

For our banking example:

```mermaid
flowchart TD
    T1["Validate source readiness"] --> T2["Prepare eligible changes"]
    T2 --> T3["Run model inference (ai_query)"]
    T3 --> T4["Validate and quarantine outputs"]
    T4 --> T5["Publish Delta results (MERGE)"]
    T5 --> T6["Refresh downstream consumers (AI Search)"]
    T6 --> T7["Run quality monitoring"]
```

These tasks may run on different compute resources.

Some can be retried independently.

Others must wait for successful upstream completion.

Lakeflow Jobs provides scheduling and task dependency management for Databricks workloads, including notebooks, Python scripts, SQL queries and pipelines. 

## **39. Define a task-oriented workflow**

| Task              | Input              | Output                    | Typical retry decision        |
| ----------------- | ------------------ | ------------------------- | ----------------------------- |
| Source validation | Policy Delta table | Eligibility report        | No retry for invalid source   |
| Change planning   | Source/CDF         | Work queue                | Retry transient failures      |
| Inference         | Pending requests   | Staged results            | Bounded retry                 |
| Validation        | Staged results     | Accepted/quarantined rows | Deterministic rerun           |
| Publication       | Accepted rows      | Serving Delta table       | Idempotent retry              |
| Index refresh     | Published records  | Search-ready data         | Retry if supported            |
| Monitoring        | Job results        | Metrics and alerts        | Appropriate operational retry |

This separation allows an expensive inference stage to be reused rather than rerun whenever downstream validation code changes.

### **Important optimization**

An inference job shouldn't automatically rerun if only the analytics report fails.

The task graph should preserve already completed durable outputs.

## **40. Scheduling and triggers**

Lakeflow Jobs supports multiple trigger mechanisms, including:

- Time-based schedules.
- File-arrival triggers.
- Table-update triggers.
- Continuous modes for suitable workloads.

Current Databricks documentation also describes task-level retries and dependency-based control flow. 

### **Choosing a trigger**

| Requirement                               | Suitable option                            |
| ----------------------------------------- | ------------------------------------------ |
| Summarize all approved clauses nightly    | Scheduled job                              |
| Process new files after arrival           | File-arrival trigger                       |
| Reprocess when source Delta table changes | Table-update trigger or CDC-based workflow |
| Maintain near-real-time enrichment        | Structured Streaming                       |
| Run a controlled one-time migration       | Manual/bounded batch job                   |

### **A subtle distinction**

A table-update trigger starts a workflow when a table changes.

It does not automatically decide which rows need inference.

That responsibility still belongs to the incremental processing logic.

## **41. Example Databricks bundle job configuration**

A simplified Declarative Automation Bundle resource could describe a multi-task job:

```yaml
resources:
  jobs:
    policy_enrichment:
      name: mortgage-policy-enrichment

      tasks:
        - task_key: prepare_eligible
          spark_python_task:
            python_file: src/prepare_eligible.py

        - task_key: batch_inference
          depends_on:
            - task_key: prepare_eligible
          spark_python_task:
            python_file: src/run_inference.py

        - task_key: validate_and_merge
          depends_on:
            - task_key: batch_inference
          spark_python_task:
            python_file: src/validate_and_merge.py
```

This is an illustrative resource fragment.

A deployable configuration also requires appropriate task compute, actual notebook paths, workspace permissions and selected scheduling/retry settings.

### **Why separate the tasks?**

Suppose inference succeeds but the final publication fails due to a temporary table-lock or permission problem.

If staged results are durable, the publication task can be repaired without automatically repeating the expensive model calls.

# **Part XI — Throughput, Parallelism, and Token Cost**

## **42. What limits batch inference throughput?**

A batch workload has at least three bottleneck classes:

**Data-processing capacity:** Spark workers, query execution and input/output operations.

**Inference capacity:** Model-service token quotas, supported concurrency and processing limits.

**Persistence capacity:** Delta writes, merges, small-file handling and downstream refresh.

Adding more Spark partitions is not always helpful.

For example, 500 partitions attempting to invoke the same constrained model service may increase rate limiting rather than throughput.

### **Conceptual throughput**

\\[ R\_{\text{effective}} = \min( R\_{\text{data}}, R\_{\text{model}}, R\_{\text{write}} ) \\]

where each \\(R\\) represents a sustainable processing rate.

The slowest stage limits the pipeline's end-to-end throughput.

## **43. Estimating batch duration**

Suppose we need to process a hypothetical 500,000 records.

Assume sustained model inference throughput of 100 records per second.

Ignoring startup, retries and writing:

\\[ T = \frac{500000}{100} =5000\text{ seconds} \\]

That's approximately 83 minutes.

This is an idealized estimate, not a measured Databricks capacity.

Real duration includes:

- Varying prompt lengths.
- Output-token variability.
- Queuing.
- Retries.
- Source preprocessing.
- Data writes.
- Rate limits.
- Job startup.

A meaningful capacity test should use representative prompt lengths and concurrency.

## **44. Why token budgets matter more than row counts alone**

Consider two records.

**Clause A:**

```text
20 input tokens → 30 output tokens
```

**Clause B:**

```text
8,000 input tokens → 700 output tokens
```

Both count as one record.

But their inference costs and processing demands are very different.

### **Token cost**

A simplified cost model is:

\\[ C\_{\text{inference}} = \frac{N\_{\text{input tokens}}}{10^6}P\_{\text{input}} + \frac{N\_{\text{output tokens}}}{10^6}P\_{\text{output}} \\]

This excludes special billing categories such as cached tokens and provider-specific charges.

The total pipeline cost is:

\\[ C\_{\text{total}} = C\_{\text{compute}} + C\_{\text{model}} + C\_{\text{storage}} + C\_{\text{retries}} + C\_{\text{other services}} \\]

Databricks explicitly distinguishes the compute executing an AI Function from additional managed model-inference charges. 

## **45. An interactive batch cost estimator**

**Illustrative batch inference cost planner**

Records

100,000

Input tokens/attempt

1,200

Output tokens/attempt

200

Input $/million tokens

$1.00

Output $/million tokens

$4.00

Additional attempts due to retries

5%

Estimated inference attempts

# **105,000**

Estimated model spend

# **$210**

Fictional prices and simplified assumptions, not current Databricks pricing. Excludes SQL/Spark compute, task-specific AI Function charges, storage, caching, data transfer and other services.

### **Engineering implication**

Before running a large batch, estimate token demand from a representative sample.

Do not calculate the budget only from the number of rows.

# **Part XII — Monitoring and Operational Quality**

## **46. Pipeline monitoring requires several levels**

A successful Lakeflow Job does not necessarily mean every model result is correct.

Monitor:

| Layer                | Important measurements                         |
| -------------------- | ---------------------------------------------- |
| Job orchestration    | Success, failure, duration, retries            |
| Data input           | Records discovered, eligible, excluded         |
| Model inference      | Attempts, successes, failures, latency         |
| Validation           | Valid schema, allowed categories, groundedness |
| Publication          | Inserted/updated/deleted records               |
| Incremental progress | Input lag, pending backlog                     |
| Cost                 | Tokens, compute, model charges                 |
| Governance           | Source eligibility and access violations       |

### **A useful batch status summary**

For a hypothetical run:

```text
Input records:            100,000
Eligible for inference:    12,000
Previously processed:       9,500
New inference requests:     2,500
Failed requests:                4
Quarantined records:            4
Successfully merged:        2,496
```

These are synthetic values.

The important distinction is that **inference success does not equal publication success**.

## **47. Monitor inference quality**

For banking policy extraction, evaluate:

- Classification accuracy.
- Exception-detection recall.
- Required-fact coverage.
- Exact numeric and date fidelity.
- Unsupported-summary rate.
- Source-version correctness.
- Schema-validity rate.
- Review escalation rate.

### **Why aggregate success rate can be misleading**

Suppose 99% of records are easy documentation clauses.

The model handles them well.

But it misses 30% of rare exception clauses.

Overall accuracy may appear excellent while the most important business category performs poorly.

Evaluate high-impact cohorts separately.

## **48. Databricks billing and operational visibility**

Databricks documents AI Function inference cost records in system tables, including:

```text
system.billing.usage
```

and related pricing data:

```text
system.billing.list_prices
```

Some AI Functions appear under the `AI_FUNCTIONS` billing product, while other supported inference usage appears under `MODEL_SERVING`, including batch-inference offering categories. 

### **Basic investigation**

```sql
SELECT
    usage_date,
    billing_origin_product,
    sku_name,
    usage_unit,
    SUM(usage_quantity) AS total_usage
FROM system.billing.usage
WHERE usage_date >= CURRENT_DATE() - INTERVAL 30 DAYS
  AND (
      sku_name LIKE '%MODEL_SERVING%'
      OR sku_name LIKE '%FOUNDATION_MODEL%'
  )
GROUP BY 1, 2, 3, 4
ORDER BY 1 DESC;
```

This reports usage quantities rather than actual dollar cost.

It also includes other relevant AI workloads in the workspace/account scope, so it must be filtered appropriately when attributing usage to this pipeline.

### **Why not sum every usage quantity into one number?**

Different SKUs may have different usage units.

Adding unrelated usage quantities without normalizing units is not meaningful.

For cost reporting, join to the appropriate pricing intervals and sum monetary amounts after the applicable unit and pricing rules are applied.

## **49. Lakeflow Jobs monitoring**

Lakeflow Jobs provides run histories, task statuses, failure details and job-level monitoring.

For our pipeline, useful alerts include:

- Inference task repeatedly fails.
- Backlog age exceeds the freshness requirement.
- Validation failure rate increases.
- Publishing task cannot commit results.
- Input change volume unexpectedly spikes.
- Model cost exceeds the approved budget.
- Revoked policies remain published.
- Output quality regresses on a reviewed evaluation set.

### **Operational alerting principle**

A pipeline should alert on **business-impacting failures**, not only whether the compute process exited unsuccessfully.

A job may finish successfully while publishing zero useful records because every inference failed validation.

# **Part XIII — Complete Production Banking Example**

## **50. Put the architecture together**

Our fictional mortgage-policy processing workflow now has the following structure:

**Approved policy source**

Delta Lake · Unity Catalog

**Change planner**

CDF · Eligibility · Content hash · Inference revision

**Durable inference request ledger**

Pending · Claimed · Succeeded · Failed · Superseded

**Distributed AI inference**

SQL/PySpark `ai_query` · Compatible model service

**Materialized inference results**

Response · Error · Model revision · Source revision

**Validation and quarantine**

Schema · Category · Business rules · Evidence fidelity

**Governed Delta publication**

MERGE · Revisions · Revocations · Audit

AI Search

Analytics

Evaluation

**Lakeflow orchestration · Monitoring · Cost · Security**

This design treats inference as one stage within a governed data lifecycle.

That is the most important conceptual shift from interactive chatbot development.

## **51. Production readiness review**

| Area                   | Required evidence before release                             |
| ---------------------- | ------------------------------------------------------------ |
| Source governance      | Only eligible, authorized policy records enter inference     |
| Model selection        | Compatible, approved model service                           |
| Output contract        | Structured output and validation rules tested                |
| Scalability            | Throughput and quota behavior measured                       |
| Durability             | Inference results persisted before downstream publication    |
| Incremental processing | Insert, update and delete behavior tested                    |
| Retry behavior         | Bounded failures and replay recovery                         |
| Idempotency            | Published results do not duplicate logical requests          |
| Cost                   | Representative token and compute budgets established         |
| Security               | Runtime identity and source privileges verified              |
| Monitoring             | Job, inference, validation and publication metrics available |
| Reproducibility        | Source, model, prompt and configuration revisions recorded   |

### **A critical additional requirement**

The bank must define the relationship between **published enrichments** and **current source eligibility**.

For example, when a source document is revoked, the published results must either be withdrawn, marked unavailable or excluded through an enforceable serving policy.

Keeping an obsolete summary in a table is not necessarily harmful if it is retained for audit.

Allowing an online RAG assistant to retrieve it as current approved policy is harmful.

This difference between *retention* and *publication eligibility* is essential.

# **Part XIV — Architectural Trade-offs**

## **52. Choose the simplest appropriate processing pattern**

| Scenario                                                 | Preferred starting point                   |
| -------------------------------------------------------- | ------------------------------------------ |
| One employee asks a question                             | Online Foundation Model API / agent        |
| Classify a finite Delta dataset                          | SQL `ai_query`                             |
| Transform rows with complex Spark logic                  | PySpark plus AI Functions                  |
| Apply a task-specific extraction/classification function | Evaluate `ai_extract` / `ai_classify`      |
| Score a compatible custom MLflow model across Spark data | Spark UDF or supported batch inference     |
| Process new policy records periodically                  | Scheduled incremental batch                |
| React to Delta table changes                             | CDF or table-update trigger                |
| Near-real-time document enrichment                       | Structured Streaming/Lakeflow              |
| Maintain slowly changing source records                  | Delta `MERGE` or supported CDC pipeline    |
| Recover transient processing failures                    | Checkpoints plus durable result tracking   |
| Prevent duplicate external inference work                | Stable request keys and coordinated claims |
| Publish once logically                                   | Idempotent Delta writes                    |
| Track operational spending                               | AI Function usage and billing tables       |

### **Why not use streaming for everything?**

Continuous processing introduces checkpoint management, long-running resource concerns and complex recovery semantics.

If policies are updated once per day and downstream users accept next-day availability, a scheduled incremental batch may be simpler and cheaper.

### **Why not use a Python loop for everything?**

A driver-side loop becomes difficult to scale, monitor and recover for large datasets.

For supported AI Functions, SQL or PySpark can better integrate inference with the existing lakehouse processing environment.

# **Part XV — Certification Exam Reasoning**

## **53. Scenario-to-solution mapping**

| Exam scenario                                            | Correct reasoning                                        |
| -------------------------------------------------------- | -------------------------------------------------------- |
| Need to summarize millions of Delta rows                 | Batch inference with `ai_query`                          |
| Need one interactive answer                              | Online serving                                           |
| Need to process rows using Spark transformations         | PySpark/DataFrame processing                             |
| Need classification with supported managed functionality | Consider task-specific AI Functions                      |
| Need custom model inference over structured columns      | Use compatible `ai_query` request `STRUCT`               |
| Need downstream structured fields                        | Use supported `responseFormat` and validation            |
| Some inference rows fail                                 | Consider `failOnError => false` and quarantine           |
| Want to avoid repeated inference                         | Materialize results and use revision-aware work planning |
| Source table changes incrementally                       | Delta CDF                                                |
| Need checkpointed processing                             | Structured Streaming                                     |
| Need to upsert output from micro-batches                 | `foreachBatch` with Delta `MERGE`                        |
| Want to avoid duplicates after retries                   | Design idempotency explicitly                            |
| Model calls are repeated after failure                   | Distinguish checkpoints from external side effects       |
| Processing is limited by model quotas                    | Tune concurrency and model capacity                      |
| Daily inference cost is too high                         | Reduce unchanged work, prompt tokens and retries         |
| Need scheduled orchestration                             | Lakeflow Jobs                                            |
| Job is successful but outputs are invalid                | Add business-quality validation and monitoring           |
| Revoked policy remains searchable                        | Reconcile published outputs and downstream index         |

## **54. Common exam traps**

**Trap 1 — **`ai_query`** is only for interactive inference.** Incorrect. It supports batch inference over SQL and Spark data.

**Trap 2 — **`ai_query`** is available on every SQL warehouse.** Incorrect. Classic SQL warehouses are not supported.

**Trap 3 — A successful model response means the result is valid.** Incorrect. Validate schema and business content.

**Trap 4 — **`failOnError => false`** guarantees the query never fails.** Incorrect. It handles supported row-level inference errors, not all SQL, authorization or infrastructure failures.

**Trap 5 — A Spark DataFrame transformation immediately executes inference.** Incorrect. Spark transformations are generally lazy.

**Trap 6 — More Spark partitions always improve throughput.** Incorrect. Downstream model quotas may be the bottleneck.

**Trap 7 — Delta **`MERGE`** prevents all duplicate LLM calls.** Incorrect. It controls publication, not necessarily inference execution.

**Trap 8 — Structured Streaming checkpoints guarantee exactly-once external API calls.** Incorrect. External inference may be repeated during recovery.

**Trap 9 — CDF automatically decides which records need re-embedding or re-inference.** Incorrect. The application must interpret changes and configuration revisions.

**Trap 10 — A changed prompt requires no data reprocessing.** Incorrect. If stored outputs depend on the prompt, a new revision may require reprocessing.

**Trap 11 — A successful Lakeflow Job proves all generated results are correct.** Incorrect. Task success and semantic quality are different properties.

**Trap 12 — Batch cost is determined only by the number of rows.** Incorrect. Token volumes, compute, model choice and retries all matter.

**Trap 13 — Deleting a source automatically makes all downstream enriched data disappear.** Incorrect. Retained results and serving eligibility must be explicitly reconciled.

**Trap 14 — Every GenAI workload should use the most complex streaming architecture.** Incorrect. Choose based on freshness, scale and operational requirements.

## **55. Official documentation**

[Databricks SQL — ai_query Function](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_query?utm_source=chatgpt.com)Syntax, supported endpoints, `responseFormat`, `failOnError` and model parameters

[Use ai_query](https://docs.databricks.com/aws/en/large-language-models/ai-query?utm_source=chatgpt.com)Supported foundation models, custom models and batch inference considerations

[Deploy Batch Inference Pipelines](https://docs.databricks.com/aws/en/large-language-models/batch-inference-pipelines?utm_source=chatgpt.com)SQL, PySpark, Lakeflow and Structured Streaming production patterns

[Delta Lake Change Data Feed](https://docs.databricks.com/aws/en/tables/features/change-data-feed?language=SQL\&utm_source=chatgpt.com)Incremental insert, update and delete processing

[Structured Streaming foreachBatch](https://docs.databricks.com/aws/en/structured-streaming/foreach?utm_source=chatgpt.com)Micro-batch processing, MERGE and at-least-once semantics

[Lakeflow Jobs](https://docs.databricks.com/aws/en/jobs?utm_source=chatgpt.com)Scheduling, task dependencies, retries and operational monitoring

[Databricks AI Functions](https://docs.databricks.com/aws/en/large-language-models/ai-functions?utm_source=chatgpt.com)Task-specific AI Functions, inference billing and system-table cost tracking

## **56. Lesson 4.4 — Key takeaways**

1. **Batch inference is a governed data-processing workflow, not merely a large number of LLM calls.**
2. `ai_query` integrates supported model inference with SQL and Spark workloads.
3. Structured outputs require both model-format controls and downstream validation.
4. Materialize inference results before independently rerunning validation or publication.
5. Delta Lake provides transactional persistence and revision-aware `MERGE` operations.
6. Incremental processing must account for source changes, inference revisions and deletions.
7. CDF identifies changes; application logic determines which changes require inference.
8. Structured Streaming checkpoints enable progress recovery, but do not guarantee exactly-once external inference.
9. Stable inference identities and coordinated work claims reduce duplicate execution.
10. Lakeflow Jobs orchestrates tasks, schedules, retries and production processing.
11. Throughput depends on Spark, model service and storage capacity.
12. Cost depends on token volume, inference attempts, compute and downstream services.
13. Monitoring must distinguish successful job completion from correct, publishable model output.
14. **The most reliable design separates change planning, model inference, validation and publication into independently recoverable stages.**

