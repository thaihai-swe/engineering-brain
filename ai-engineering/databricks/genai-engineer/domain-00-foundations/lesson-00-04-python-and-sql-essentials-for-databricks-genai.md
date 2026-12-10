---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Foundation — Databricks Generative AI Ecosystem**

## **Foundation F0.4: Python and SQL Essentials for Databricks GenAI**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Foundational coding patterns · Databricks SDK · Model Serving OpenAI client · MLflow 3 Tracing · Delta Lake SQL · `ai_query` Batch Inference · No knowledge checks

---

## **1. The dual-language foundation of the Databricks Lakehouse**

Building production Generative AI on the Databricks Intelligence Platform requires mastery of two interconnected execution environments:

| Language | Primary GenAI Domain Roles | Key Libraries & Engines |
| :--- | :--- | :--- |
| **Python** | Model invocation, LangChain/LangGraph orchestration, tool execution, MLflow 3 evaluation, and custom scoring logic | `databricks-sdk`, `openai`, `mlflow`, `pydantic`, `pyspark` |
| **SQL** | Delta table schema design, governance policies (row filters, column masks), batch inference with `ai_query()`, Lakehouse Monitoring | Serverless SQL Warehouses, Unity Catalog SQL Engine |

```mermaid
flowchart LR
    subgraph PYTHON["Python Execution Plane"]
        P1["Agent Orchestration<br/>(LangGraph / Tools)"]
        P2["Model Serving Client<br/>(OpenAI SDK / Databricks SDK)"]
        P3["MLflow 3 Tracing & Evaluation<br/>(Spans & Custom Scorers)"]
    end

    subgraph LAKEHOUSE["Unity Catalog & Lakehouse Storage"]
        UC["Unity Catalog 3-Level Namespace<br/>(catalog.schema.table)"]
        DELTA["Delta Lake Tables & Volumes<br/>(ACID, Time Travel, CDF)"]
        VS["AI Search Index<br/>(Delta Sync Managed)"]
    end

    subgraph SQL["SQL Engine Plane"]
        S1["Batch Inference via ai_query()<br/>(High Throughput)"]
        S2["Governance Policies<br/>(Row Filters & Column Masks)"]
        S3["Lakehouse Monitoring Queries<br/>(Inference Tables & SLIs)"]
    end

    PYTHON <--> LAKEHOUSE
    SQL <--> LAKEHOUSE

    classDef py fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef lake fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef sql fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    class P1,P2,P3 py;
    class UC,DELTA,VS lake;
    class S1,S2,S3 sql;
```

---

# **Part I — Python Essentials for Model Serving and Tool Calling**

## **2. Calling Databricks Model Serving via the OpenAI Python SDK**

Databricks Model Serving endpoints expose an OpenAI-compatible REST API. All Foundation Model APIs and custom external models can be called using standard OpenAI client semantics:

```python
import os
from openai import OpenAI

# Initialize client pointing to Databricks Model Serving
client = OpenAI(
    api_key=os.environ.get("DATABRICKS_TOKEN", "dapi-synthetic-token"),
    base_url=(
        os.environ.get("DATABRICKS_HOST", "https://workspace.cloud.databricks.com").rstrip("/")
        + "/serving-endpoints"
    )
)

response = client.chat.completions.create(
    model="databricks-meta-llama-3-3-70b-instruct",
    messages=[
        {
            "role": "system",
            "content": "You are a professional banking assistant. Answer strictly based on evidence."
        },
        {
            "role": "user",
            "content": "What is the maximum loan-to-value ratio for a residential mortgage?"
        }
    ],
    temperature=0.0,
    max_tokens=256
)

print(response.choices[0].message.content)
```

## **3. Structured outputs and schema validation via Pydantic**

Deterministic contracts prevent downstream pipeline failures when parsing agent tool arguments and LLM responses:

```python
from decimal import Decimal
from pydantic import BaseModel, ConfigDict, Field


class LoanEligibilityResult(BaseModel):
    model_config = ConfigDict(extra="forbid")
    
    applicant_id: str = Field(description="Unique identifier for the applicant")
    max_qualifying_loan: Decimal = Field(ge=0, description="Maximum loan approved in USD")
    ltv_ceiling_percentage: Decimal = Field(ge=0, le=100, description="Maximum LTV percentage")
    requires_underwriter_review: bool = Field(description="Flag indicating mandatory human escalation")


def parse_model_recommendation(payload: dict) -> LoanEligibilityResult:
    return LoanEligibilityResult.model_validate(payload)
```

---

# **Part II — SQL Essentials: Delta Lake & Batch Inference**

## **4. The Unity Catalog 3-level namespace and Delta DDL**

All GenAI assets—tables, volumes, vector indexes, and registered models—are governed under Unity Catalog's `catalog.schema.object` hierarchy:

```sql
-- 1. Create governed catalog and schema
CREATE CATALOG IF NOT EXISTS enterprise_banking;
CREATE SCHEMA IF NOT EXISTS enterprise_banking.mortgage_knowledge;

-- 2. Create versioned Delta table for document chunks
CREATE TABLE IF NOT EXISTS enterprise_banking.mortgage_knowledge.policy_chunks (
    chunk_id STRING NOT NULL,
    document_id STRING NOT NULL,
    revision STRING NOT NULL,
    section_name STRING,
    chunk_text STRING NOT NULL,
    token_count INT,
    created_at TIMESTAMP
)
USING DELTA
TBLPROPERTIES (
    'delta.enableChangeDataFeed' = 'true',
    'delta.autoOptimize.optimizeWrite' = 'true'
);
```

## **5. High-throughput batch inference with `ai_query()`**

Databricks SQL provides the native `ai_query()` function to execute model inference over millions of rows directly inside a serverless SQL query without moving data out of the lakehouse:

```sql
SELECT
    chunk_id,
    section_name,
    ai_query(
        'databricks-meta-llama-3-3-70b-instruct',
        CONCAT(
            'Summarize the following policy clause in one concise sentence:\n\n',
            chunk_text
        )
    ) AS generated_summary
FROM enterprise_banking.mortgage_knowledge.policy_chunks
WHERE revision = 'v4.2'
LIMIT 100;
```

---

# **Part III — MLflow 3 Tracing and Observability Essentials**

```mermaid
flowchart TD
    ROOT["answer_mortgage_inquiry (Root Trace)"] --> SPAN1["1. retrieve_chunks [span_type='RETRIEVER']"]
    ROOT --> SPAN2["2. validate_eligibility_tool [span_type='TOOL']"]
    ROOT --> SPAN3["3. generate_response [span_type='LLM']"]

    classDef root fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef span fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class ROOT root;
    class SPAN1,SPAN2,SPAN3 span;
```

## **6. Complete tracing contract implementation**

```python
import mlflow
from mlflow.entities import Document


@mlflow.trace(name="retrieve_chunks", span_type="RETRIEVER")
def retrieve_chunks(query: str) -> list[Document]:
    # Synthetic vector retrieval lookup
    return [
        Document(
            id="CHUNK-882",
            page_content="Underwriting Exception: Self-employed applicants require 2 years of audited returns.",
            metadata={"doc_id": "MORTGAGE-POLICY-2026", "version": "1.0"}
        )
    ]


@mlflow.trace(name="generate_response", span_type="LLM")
def generate_response(query: str, docs: list[Document]) -> str:
    context = "\n".join(d.page_content for d in docs)
    return f"Based on the underwriting policy: {context}"


@mlflow.trace(name="answer_mortgage_inquiry")
def answer_mortgage_inquiry(query: str) -> dict:
    docs = retrieve_chunks(query)
    answer = generate_response(query, docs)
    return {
        "status": "SUCCESS",
        "answer": answer,
        "citations": [d.id for d in docs]
    }
```

---

# **Part IV — Governance: Row Filters & Column Masks**

## **7. Declarative SQL security policies in Unity Catalog**

Attribute-based access control (ABAC) is enforced at the storage engine level so that unauthorized users or service principals never see protected customer data:

```sql
-- 1. Create masking UDF
CREATE OR REPLACE FUNCTION enterprise_banking.mortgage_knowledge.mask_ssn(ssn STRING)
RETURNS STRING
RETURN CASE
    WHEN is_account_group_member('mortgage_compliance_officers') THEN ssn
    ELSE '***-**-****'
END;

-- 2. Apply mask to customer table column
ALTER TABLE enterprise_banking.mortgage_knowledge.customer_dossiers
ALTER COLUMN tax_identifier SET MASK enterprise_banking.mortgage_knowledge.mask_ssn;
```

---

## **8. Foundation F0.4 Key Takeaways**

- **Use `ai_query()` for Batch Inference:** Scale offline summarization, embedding generation, and classification across Delta Lake tables using serverless SQL warehouses.
- **Enforce Contracts with Pydantic:** Never trust unvalidated LLM output strings for tool execution or downstream database mutations.
- **Standardize MLflow Traces:** Instrument execution pipelines using `@mlflow.trace` with standardized span types (`RETRIEVER`, `LLM`, `TOOL`) to unlock automated MLflow evaluation.
- **Govern with Unity Catalog:** Implement row filters and column masks in SQL so security boundaries remain independent of model behavior.
