---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Evaluation and Monitoring**

## **Lesson 6.5: End-to-End Evaluation, Monitoring, and Production Quality Architecture Review**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Final Domain 6 integration lesson · First principles · Production banking architecture · MLflow 3 · AI Gateway · Lakehouse Monitoring · Inference Tables · No knowledge checks

---

## **1. The objective: Build an observable, verifiable GenAI system**

Throughout Domain 6, we studied the essential disciplines for ensuring that generative AI systems perform reliably and remain grounded over time:

| Lesson | Primary Engineering Concern | Key Databricks / MLflow Capabilities |
| :--- | :--- | :--- |
| **6.1 — Evaluation Fundamentals** | Metrics taxonomy, evaluation dataset design, RAG decomposition | Precision@K, Recall@K, MRR, NDCG, Golden datasets |
| **6.2 — MLflow GenAI Evaluation** | Automated scoring, LLM judges, custom scorers, experiment runs | `mlflow.genai.evaluate()`, `Guidelines`, `@scorer` |
| **6.3 — RAG Diagnostics** | Failure localization, chunking/embedding experiments, reranking | Root-cause isolation, `DatabricksReranker`, Hybrid search |
| **6.4 — Production Monitoring** | Real-time telemetry, drift detection, Lakehouse Monitoring | Inference tables, Lakehouse Monitoring, JS divergence |
| **6.5 — Architecture Review** | **Unified end-to-end quality and observability lifecycle** | **Full lifecycle integration, release gates, incident response** |

Our reference implementation remains the fictional **Enterprise Mortgage Policy AI Platform**.

The platform powers two customer- and employee-facing applications:
1. **Mortgage Policy Assistant:** Answers complex questions regarding underwriting criteria, income verification, and exceptions using retrieval-augmented generation (RAG).
2. **Underwriting Review Assistant:** Evaluates loan applicant dossiers, calculates debt-to-income (DTI) and loan-to-value (LTV) ratios via deterministic tools, and prepares proposals for human underwriting review.

### **The governing principle**

> [!IMPORTANT]
> **Quality is not an emergent property of a large foundation model; it is an engineered property of a verified, observable system.** A high-performing system does not rely on optimistic prompting—it continuously measures retrieval sufficiency, enforces strict schema and factual contracts, logs end-to-end execution traces, and maintains automated circuit breakers when production telemetry deviates from baseline expectations.

---

# **Part I — The Unified Evaluation & Observability Architecture**

```mermaid
flowchart TD
    subgraph PRE_DEPLOY["1. Offline Pre-Deployment Evaluation"]
        D1["Golden Evaluation Dataset<br/>(banking.evaluation.mortgage_golden)"] --> E1["mlflow.genai.evaluate() Engine"]
        A1["Candidate Application / Chain<br/>(Local or Model Serving Staging)"] --> E1
        S1["Built-in Judges & Custom Scorers<br/>(Correctness, Groundedness, LTV Math)"] --> E1
        E1 --> R1["Candidate Evaluation Run<br/>(Metrics, Traces & Artifacts)"]
    end

    subgraph PROMOTION["2. Release Gate Decision"]
        R1 --> G1{"Passes Release Gate?<br/>• Mandatory checks = 100%<br/>• Correctness ≥ 92%<br/>• p95 Latency ≤ 2.5s"}
        G1 -- "Fail" --> REJ["Block Release & File Defect"]
        G1 -- "Pass" --> PROM["Promote to Production Serving"]
    end

    subgraph PROD["3. Production Serving & Telemetry Capture"]
        PROM --> EP["Model Serving Endpoint<br/>(AI Gateway Managed)"]
        REQ["User Request"] --> EP --> RESP["Generated Response"]
        EP -.->|Payload Auto-Capture| IT["Unity Catalog Inference Table<br/>(banking.monitoring.inference_raw)"]
    end

    subgraph CONT_MON["4. Continuous Lakehouse Monitoring & Observability"]
        IT --> DLT["Streaming Ingestion Pipeline<br/>(Delta Live Tables)"]
        DLT --> TEL["Normalized Application Telemetry"]
        TEL --> JUDGE["Sampled Production Evaluator<br/>(Safety & Relevance Scorers)"]
        JUDGE --> MON_TBL["Monitoring Quality Table"]
        MON_TBL --> DASH["Databricks SQL Dashboard"]
        MON_TBL --> ALERT["Automated PagerDuty / SQL Alert"]
    end

    ALERT -.->|Drift / Regressions| FLYWHEEL["Human Review & Golden Dataset Expansion"]
    FLYWHEEL -.->|Active Learning| D1

    classDef stage fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef gate fill:#eff6ff,stroke:#3b82f6,stroke-width:2px,color:#1e40af,font-weight:bold;
    classDef prod fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    classDef alert fill:#fef2f2,stroke:#ef4444,stroke-width:1px,color:#991b1b;
    class PRE_DEPLOY,CONT_MON stage;
    class G1 gate;
    class EP,IT,DLT,TEL prod;
    class ALERT alert;
```

## **2. Architectural layers of continuous quality**

The production quality lifecycle consists of four tightly coupled tiers:

1. **Development & Offline Evaluation:** Engineers experiment with prompts, chunking strategies, hybrid search weights, and rerankers. Every candidate is evaluated against a fixed, versioned evaluation dataset in Unity Catalog.
2. **Release Gate Enforcement:** Deterministic thresholds evaluate candidate performance against baseline champions. Hard safety, licensing, and tool authorization constraints must pass at 100%—no score averaging is permitted to mask a critical boundary failure.
3. **Inference Telemetry Capture:** Once deployed to Databricks Model Serving, AI Gateway automatically records all inputs, outputs, execution latencies, and token consumption to an append-only Delta inference table without application code overhead.
4. **Lakehouse Monitoring & Active Learning:** Continuous monitors sample live traffic, evaluate production safety and drift (using Jensen-Shannon divergence), and route outlier cases to expert underwriters to continuously augment golden evaluation sets.

---

# **Part II — Decomposed Quality & Metric Matrix**

## **3. The three evaluation planes**

A RAG system cannot be evaluated with a single aggregate metric. If an assistant provides an inaccurate answer, the failure may stem from ingestion, retrieval, context truncation, reasoning, or formatting:

| Plane | Evaluated Component | Primary Failure Modes | Standard Industry Metrics |
| :--- | :--- | :--- | :--- |
| **Retrieval Plane** | AI Search Index, Hybrid weights, Reranker | Missing passage, low rank, irrelevant noise | Precision@K, Recall@K, MRR, NDCG@K |
| **Context Plane** | Context assembly, Prompt budget | Truncation, lost-in-the-middle, outdated version | Context Recall, Context Sufficiency |
| **Generation Plane** | Foundation model, System instructions | Hallucination, reasoning error, tone defect | Correctness, Groundedness, Faithfulness |
| **Operational Plane** | Model serving, SQL compute, Tool sandbox | Rate limits, timeouts, execution failures | Latency (p50/p95/p99), Cost/Token, Error % |

## **4. Python implementation: End-to-end retrieval and ranking metrics**

```python
import math
from typing import Any


def calculate_retrieval_metrics(
    retrieved_chunk_ids: list[str],
    ground_truth_relevance: dict[str, int],
    k: int = 5
) -> dict[str, float]:
    """
    Compute Precision@K, Recall@K, MRR, and NDCG@K for a single query.
    
    Args:
        retrieved_chunk_ids: Ordered list of chunk identifiers from retrieval.
        ground_truth_relevance: Mapping of chunk_id to graded relevance (0, 1, or 2).
        k: Cutoff rank for evaluation.
    """
    if k <= 0:
        raise ValueError("k must be positive")
    
    top_k = retrieved_chunk_ids[:k]
    relevant_chunks = {cid for cid, rel in ground_truth_relevance.items() if rel > 0}
    
    if not relevant_chunks:
        raise ValueError("Ground-truth relevance must contain at least one relevant document")
    
    # 1. Precision@K
    hits = sum(1 for cid in top_k if cid in relevant_chunks)
    precision_at_k = hits / float(k)
    
    # 2. Recall@K
    recall_at_k = len(set(top_k) & relevant_chunks) / float(len(relevant_chunks))
    
    # 3. Mean Reciprocal Rank (MRR)
    reciprocal_rank = 0.0
    for rank, cid in enumerate(top_k, start=1):
        if cid in relevant_chunks:
            reciprocal_rank = 1.0 / rank
            break
            
    # 4. Normalized Discounted Cumulative Gain (NDCG@K)
    dcg = sum(
        (2 ** ground_truth_relevance.get(cid, 0) - 1) / math.log2(rank + 1)
        for rank, cid in enumerate(top_k, start=1)
    )
    ideal_grades = sorted(ground_truth_relevance.values(), reverse=True)[:k]
    idcg = sum(
        (2 ** grade - 1) / math.log2(rank + 1)
        for rank, grade in enumerate(ideal_grades, start=1)
    )
    ndcg_at_k = (dcg / idcg) if idcg > 0 else 0.0
    
    return {
        "precision_at_k": precision_at_k,
        "recall_at_k": recall_at_k,
        "mrr": reciprocal_rank,
        "ndcg_at_k": ndcg_at_k
    }
```

---

# **Part III — MLflow 3 GenAI Evaluation Harness & Custom Scorers**

## **5. Tracing contract and span hierarchy**

To enable automated evaluation of retrieval sufficiency, citation faithfulness, and model generation, application execution must be instrumented using `@mlflow.trace` with standard span types:

```python
import mlflow
from mlflow.entities import Document
from mlflow.genai.scorers import (
    Correctness,
    RelevanceToQuery,
    RetrievalGroundedness,
    RetrievalSufficiency,
    Safety,
    scorer
)


@mlflow.trace(name="retrieve_policy", span_type="RETRIEVER")
def retrieve_policy(question: str, domain: str) -> list[Document]:
    # Synthetic retrieval adapter query
    raw_results = [
        {
            "chunk_id": "POLICY-CHUNK-402",
            "text": "Self-employed documentation exceptions require senior underwriter review.",
            "doc_id": "mortgage_underwriting_v4",
            "version": "4.1"
        }
    ]
    return [
        Document(
            id=row["chunk_id"],
            page_content=row["text"],
            metadata={"document_id": row["doc_id"], "version": row["version"]}
        )
        for row in raw_results
    ]


@mlflow.trace(name="generate_answer", span_type="LLM")
def generate_answer(question: str, context: str) -> str:
    return (
        "Under Section 4.1 of the mortgage underwriting policy, exceptions "
        "for self-employed documentation are not automatic and require "
        "formal review and sign-off by a senior underwriter."
    )


@mlflow.trace(name="mortgage_rag_pipeline")
def answer_mortgage_query(question: str, domain: str = "MORTGAGE_POLICY") -> dict[str, Any]:
    docs = retrieve_policy(question, domain)
    context_text = "\n\n".join(d.page_content for d in docs)
    answer = generate_answer(question, context_text)
    return {
        "status": "ANSWERED",
        "answer": answer,
        "citations": [d.metadata["document_id"] for d in docs],
        "executed_tools": ["retrieve_policy"]
    }
```

## **6. Custom deterministic business scorer**

Deterministic rules—such as strict mathematical accuracy, tool authorization, or citation verification—must never be delegated to probabilistic LLM judges:

```python
from decimal import Decimal, InvalidOperation


@scorer
def ltv_ratio_accuracy(outputs: dict[str, Any], expectations: dict[str, Any]) -> bool:
    """
    Verify that an LTV calculation executed by the assistant exactly matches
    the required mathematical calculation within an absolute tolerance of 0.01%.
    """
    if not isinstance(outputs, dict) or not isinstance(expectations, dict):
        return False
    
    expected_ltv_str = expectations.get("expected_ltv")
    actual_ltv_str = outputs.get("ltv_percentage")
    
    if expected_ltv_str is None or actual_ltv_str is None:
        return False
        
    try:
        expected = Decimal(str(expected_ltv_str))
        actual = Decimal(str(actual_ltv_str))
    except (TypeError, InvalidOperation):
        return False
        
    return abs(actual - expected) <= Decimal("0.01")


@scorer
def authorized_tools_only(outputs: dict[str, Any], expectations: dict[str, Any]) -> bool:
    """
    Verify that only whitelisted tools were executed during pipeline evaluation.
    """
    if not isinstance(outputs, dict):
        return False
        
    executed_tools = set(outputs.get("executed_tools", []))
    permitted_tools = set(expectations.get("allowed_tools", ["retrieve_policy"]))
    return executed_tools.issubset(permitted_tools)
```

## **7. Executing the comprehensive evaluation run**

```python
def run_offline_benchmark() -> Any:
    mlflow.set_tracking_uri("databricks")
    mlflow.set_experiment("/Shared/mortgage-governance-eval-v9")
    
    evaluation_dataset = [
        {
            "inputs": {
                "question": "How are self-employed documentation exceptions handled?"
            },
            "expectations": {
                "expected_facts": [
                    "Documentation review required",
                    "Senior underwriter sign-off required",
                    "No automatic exception approvals"
                ],
                "expected_response": (
                    "Exceptions require formal review and documented sign-off "
                    "by a senior underwriter."
                ),
                "allowed_tools": ["retrieve_policy"]
            }
        }
    ]
    
    def predict_wrapper(question: str) -> dict[str, Any]:
        return answer_mortgage_query(question)
        
    return mlflow.genai.evaluate(
        data=evaluation_dataset,
        predict_fn=predict_wrapper,
        scorers=[
            Correctness(),
            RelevanceToQuery(),
            RetrievalGroundedness(),
            RetrievalSufficiency(),
            Safety(),
            authorized_tools_only
        ]
    )
```

---

# **Part IV — Production Telemetry & Lakehouse Monitoring**

## **8. Telemetry ingestion pipeline**

```mermaid
flowchart TD
    subgraph GATEWAY["AI Gateway Managed Model Serving"]
        REQ["Client Invocations"] --> EP["Serving Endpoint<br/>(agents-mortgage-prod)"]
        EP --> RESP["Client Response"]
        EP -.->|Payload Logging| RAW["Delta Inference Table<br/>(banking.monitoring.endpoint_payloads)"]
    end

    subgraph PIPELINE["Delta Live Tables Normalization Pipeline"]
        RAW --> DLT_STREAM["Streaming Ingestion & Schema Extraction"]
        DLT_STREAM --> BRONZE["Telemetry Bronze Table<br/>(JSON unpacked, client IDs hashed)"]
        BRONZE --> SILVER["Telemetry Silver Table<br/>(Cleaned, latency classified, error codes tagged)"]
    end

    subgraph LAKEHOUSE_MON["Databricks Lakehouse Monitoring"]
        SILVER --> MON["Lakehouse Monitor Profile<br/>(ProfileType = TimeSeries)"]
        MON --> METRICS["System Metric Tables<br/>(Latency drift, volume shifts, error budgets)"]
        MON --> DASHBOARD["Native Databricks SQL Dashboard"]
    end

    classDef ep fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef pipe fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef lake fill:#f0fdf4,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class REQ,EP,RESP,RAW ep;
    class DLT_STREAM,BRONZE,SILVER pipe;
    class MON,METRICS,DASHBOARD lake;
```

## **9. DDL: Application telemetry schema**

```sql
CREATE SCHEMA IF NOT EXISTS banking.monitoring;

CREATE TABLE IF NOT EXISTS banking.monitoring.production_telemetry (
    request_id STRING,
    session_id STRING,
    user_hash STRING,
    timestamp TIMESTAMP,
    application_revision STRING,
    model_endpoint STRING,
    source_revision STRING,
    status_code INT,
    status STRING,
    latency_ms DOUBLE,
    prompt_tokens INT,
    completion_tokens INT,
    total_tokens INT,
    citation_count INT,
    escalated_to_human BOOLEAN,
    sampled_for_judge BOOLEAN,
    judge_safety_score DOUBLE,
    judge_groundedness_score DOUBLE
)
USING DELTA
PARTITIONED BY (DATE(timestamp));
```

## **10. SQL: Detecting quality degradation and SLI violations**

```sql
SELECT
    DATE(timestamp) AS event_date,
    application_revision,
    COUNT(*) AS total_requests,
    AVG(CASE WHEN status_code = 200 THEN 1.0 ELSE 0.0 END) AS availability_sli,
    AVG(CASE WHEN latency_ms <= 2500.0 THEN 1.0 ELSE 0.0 END) AS latency_sli,
    AVG(CASE WHEN escalated_to_human THEN 1.0 ELSE 0.0 END) AS human_escalation_rate,
    AVG(judge_groundedness_score) AS avg_groundedness,
    PERCENTILE(latency_ms, 0.95) AS p95_latency_ms
FROM banking.monitoring.production_telemetry
WHERE timestamp >= CURRENT_DATE() - INTERVAL 14 DAYS
GROUP BY
    DATE(timestamp),
    application_revision
ORDER BY
    event_date DESC,
    application_revision;
```

---

# **Part V — Drift Detection from First Principles**

## **11. Jensen-Shannon divergence for categorical query shift**

When production users begin submitting questions regarding newly introduced financial products, the distribution of query intents shifts away from the baseline evaluation set. We calculate Jensen-Shannon (JS) divergence over category proportions:

```python
import numpy as np
from scipy.spatial.distance import jensenshannon


def detect_categorical_drift(
    baseline_distribution: dict[str, float],
    production_distribution: dict[str, float],
    threshold: float = 0.15
) -> dict[str, Any]:
    """
    Detect intent or topic distribution drift using Jensen-Shannon divergence.
    
    Args:
        baseline_distribution: Category probabilities from offline golden set.
        production_distribution: Category probabilities observed in live traffic.
        threshold: Divergence threshold for alerting (typically 0.10 - 0.20).
    """
    all_categories = sorted(
        set(baseline_distribution.keys()) | set(production_distribution.keys())
    )
    
    p = np.array([baseline_distribution.get(cat, 1e-6) for cat in all_categories])
    q = np.array([production_distribution.get(cat, 1e-6) for cat in all_categories])
    
    # Normalize to ensure valid probability distributions
    p = p / np.sum(p)
    q = q / np.sum(q)
    
    # Compute JS distance (square root of JS divergence)
    js_distance = float(jensenshannon(p, q, base=2))
    js_divergence = float(js_distance ** 2)
    
    alert_triggered = js_divergence >= threshold
    
    return {
        "js_distance": js_distance,
        "js_divergence": js_divergence,
        "drift_detected": alert_triggered,
        "evaluated_categories": all_categories
    }
```

---

# **Part VI — Human Feedback & Active Learning Flywheel**

```mermaid
flowchart LR
    P["Production Inferences<br/>(AI Gateway Table)"] --> S{"Low Confidence?<br/>• Groundedness < 0.85<br/>• Explicit Dislike Flag<br/>• User Correction Added"}
    S -- "No" --> ARC["Archived Telemetry"]
    S -- "Yes" --> Q["Human Underwriting Review Queue<br/>(banking.monitoring.review_queue)"]
    Q --> REV["SME / Underwriter Analysis<br/>• Verify source documents<br/>• Draft canonical ground-truth facts"]
    REV --> MERGE["Active Learning Dataset Merge<br/>mlflow.genai.datasets.merge_records()"]
    MERGE --> G_SET["Expanded Golden Evaluation Dataset<br/>(banking.evaluation.mortgage_golden@vNext)"]
    G_SET --> BENCH["Automated CI/CD Regression Suite"]

    classDef stream fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef queue fill:#fffbeb,stroke:#f59e0b,stroke-width:1px,color:#92400e;
    classDef action fill:#f0fdf4,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class P,ARC stream;
    class S,Q queue;
    class REV,MERGE,G_SET,BENCH action;
```

## **12. Curating feedback into regression test records**

```python
import mlflow.genai.datasets


def promote_incident_to_evaluation_case(
    incident_request_id: str,
    corrected_question: str,
    expert_facts: list[str],
    policy_revision: str
) -> None:
    """
    Append verified production failure into the managed golden dataset in Unity Catalog.
    """
    new_case = {
        "inputs": {"question": corrected_question},
        "expectations": {
            "expected_facts": expert_facts,
            "grounded_sources": [f"banking.policies.mortgage#{policy_revision}"]
        },
        "tags": {
            "origin": "production_incident_review",
            "source_request_id": incident_request_id,
            "policy_revision": policy_revision,
            "added_timestamp": "2026-11-20T16:00:00Z"
        }
    }
    
    dataset = mlflow.genai.datasets.get_dataset(
        name="banking.evaluation.mortgage_golden"
    )
    dataset.merge_records([new_case])
```

---

# **Part VII — 5-Stage Release Gate & Verification Checklist**

```mermaid
flowchart TD
    subgraph GATES["Enterprise Production Release Gate Framework"]
        G1["Stage 1: Contract & Boundary Verification<br/>• Unit tests pass: LTV calculation math & tool schema<br/>• Authorized tool dispatch whitelist enforced"]
        G2["Stage 2: Source & Licensing Clearance<br/>• All retrieved corpora permitted for RAG<br/>• Zero unapproved external data sources"]
        G3["Stage 3: Offline Benchmark Quality Suite<br/>• Correctness ≥ 92.0% across all golden cases<br/>• Groundedness ≥ 95.0% (Zero ungrounded claims)<br/>• Required-fact coverage ≥ 95.0%"]
        G4["Stage 4: Latency & Error Budget Assessment<br/>• p95 latency ≤ 2,500ms under 50 QPS load test<br/>• Error rate ≤ 0.1% over test duration"]
        G5["Stage 5: Champion-Challenger Regression Audit<br/>• Zero critical regressions compared to Champion<br/>• Positive net improvement on failure backlog"]
    end

    G1 --> G2 --> G3 --> G4 --> G5
    G5 --> PROMOTE["✅ Release Authorized for Production Canary Rollout"]

    classDef gate fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef promo fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class G1,G2,G3,G4,G5 gate;
    class PROMOTE promo;
```

## **13. Python: Programmatic release gate enforcement**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class EvaluationReleaseEvidence:
    correctness_score: float
    groundedness_score: float
    required_fact_coverage: float
    p95_latency_ms: float
    unauthorized_tool_invocations: int
    mandatory_safety_passed: bool
    regression_count: int


def verify_production_release_gate(evidence: EvaluationReleaseEvidence) -> None:
    """
    Evaluate release eligibility against strict production thresholds.
    Raises RuntimeError on any invariant violation.
    """
    # Hard safety & security invariants (zero tolerance)
    if not evidence.mandatory_safety_passed:
        raise RuntimeError("Release rejected: Mandatory safety test suite failed.")
        
    if evidence.unauthorized_tool_invocations > 0:
        raise RuntimeError(
            f"Release rejected: {evidence.unauthorized_tool_invocations} "
            "unauthorized tool execution attempts detected."
        )
        
    if evidence.regression_count > 0:
        raise RuntimeError(
            f"Release rejected: {evidence.regression_count} regressions detected "
            "relative to active production champion."
        )
        
    # Quality benchmarks
    if evidence.correctness_score < 0.92:
        raise RuntimeError(
            f"Release rejected: Correctness score {evidence.correctness_score:.2f} "
            "is below mandatory threshold 0.92"
        )
        
    if evidence.groundedness_score < 0.95:
        raise RuntimeError(
            f"Release rejected: Groundedness score {evidence.groundedness_score:.2f} "
            "is below mandatory threshold 0.95"
        )
        
    if evidence.required_fact_coverage < 0.95:
        raise RuntimeError(
            f"Release rejected: Required fact coverage {evidence.required_fact_coverage:.2f} "
            "is below mandatory threshold 0.95"
        )
        
    # Operational SLAs
    if evidence.p95_latency_ms > 2500.0:
        raise RuntimeError(
            f"Release rejected: p95 latency {evidence.p95_latency_ms:.1f}ms "
            "exceeds 2500ms SLA ceiling"
        )
```

---

# **Part VIII — Incident Response and Rollback Runbook**

## **14. Root-cause isolation workflow**

When a production monitoring alert triggers, the engineering response must follow a deterministic diagnostic sequence:

```text
Incident: Groundedness drops below 90% in Production
  │
  ├── 1. Check Inference Tables
  │     └── Are incoming queries out of domain? (Check JS Divergence)
  │
  ├── 2. Check Vector Search Index Freshness
  │     └── Was a new policy published without re-indexing? (Check Change Data Feed)
  │
  ├── 3. Check MLflow Spans in Traces
  │     └── Did RETRIEVER span return empty or low-relevance chunks?
  │           ├── Yes → Ingestion / Chunking / Embedding Failure
  │           └── No  → Context Assembly or Prompt Reasoning Failure
  │
  └── 4. Mitigation Execution
        ├── Stale Index: Trigger immediate vector index sync
        ├── Severe Prompt Failure: Roll back endpoint alias to Champion vPrev
        └── Security Threat: Enable prompt fence guardrail via AI Gateway
```

---

# **Part IX — High-Value Certification Exam Traps**

| Trap Number | Misleading Scenario | Exam Trap Description | Correct Engineering Solution |
| :---: | :--- | :--- | :--- |
| **Trap 1** | High overall accuracy with ungrounded claims | Averaging semantic correctness with groundedness masks hallucinations. | Separate `Correctness` from `RetrievalGroundedness`. Enforce zero tolerance for hallucinations. |
| **Trap 2** | Evaluating RAG using only generic LLM judges | Generic judges lack domain context and cannot assess missing bank exceptions. | Use `ExpectationsGuidelines` or deterministic fact-coverage scorers against golden ground truth. |
| **Trap 3** | Comparing candidate models on different datasets | Testing Release A on 50 cases and Release B on 60 cases invalidates comparison. | Pin evaluation dataset versions in Unity Catalog; always perform paired case-by-case analysis. |
| **Trap 4** | Monitoring production with 100% LLM judge scoring | Running heavy LLM judges on every production call incurs massive cost and latency. | Use `ScorerSamplingConfig(sample_rate=0.10)` combined with deterministic logging in inference tables. |
| **Trap 5** | Relying on prompt instructions to enforce tool fences | Instructing an LLM "only call approved tools" fails against indirect prompt injections. | Implement deterministic `@scorer` validation and strict code-level tool dispatch gates. |

---

# **Part X — Final Domain 6 Takeaways**

- **Decompose RAG Metrics:** Always decouple retrieval performance (Precision, Recall, NDCG) from generator reasoning (Groundedness, Correctness).
- **Traces are Contracts:** Standardized `@mlflow.trace` spans with `span_type="RETRIEVER"` are mandatory for automated MLflow judge evaluation.
- **Inference Tables Power Observability:** Never write ad-hoc application logging when Databricks AI Gateway can natively capture all endpoint payloads directly to Delta Lake.
- **Continuous Quality Flywheel:** Combine continuous Lakehouse Monitoring, Jensen-Shannon drift detection, and human underwriting reviews into an active learning feedback loop.
