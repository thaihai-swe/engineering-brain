---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Evaluation and Monitoring**

## **Lesson 6.1: GenAI Evaluation Fundamentals, Metrics, and Evaluation Dataset Design**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · Retrieval metrics · Answer quality · MLflow 3 · Statistical interpretation · Banking RAG examples · No knowledge checks

## **1. Why evaluation deserves its own domain**

In Domain 3, we built generative AI applications.

In Domain 4, we packaged, deployed, and monitored them.

In Domain 5, we established governance, security, and responsible-AI controls.

Now we address the question that connects all three:

**How do we establish, with defensible evidence, that a generative AI application is suitable for its intended task—and that a proposed change actually improves it?**

Suppose our fictional **Enterprise Mortgage Policy Assistant** produces this answer:

> Self-employed mortgage applicants must provide income documentation.

It sounds reasonable, and the model generated it successfully.

But we still need to know:

- Was the answer relevant to the question?
- Did the retrieval system find the correct policy?
- Did the answer preserve every mandatory requirement and exception?
- Was it supported by the actual retrieved evidence?
- Did it use the applicable policy version?
- Did it expose anything the employee wasn't permitted to see?
- Would another model, prompt, or retrieval configuration perform better?

These questions require different evaluation methods.

### **Central principle**

**Evaluation must measure the behavior that matters to the application, at the component where failure can occur, against appropriately defined expectations.**

A single “LLM accuracy” score is rarely sufficient for an enterprise RAG or agent system.

## **2. Alignment with the official certification**

The March 18, 2026 Databricks exam guide includes **Section 6: Evaluation and Monitoring**. The Databricks certification page lists this section as **12%** of the exam's domain weighting. 

For our curriculum, Domain 6 will develop this material in more depth than the minimum needed for individual exam questions.

The evaluation concepts also connect to the guide's earlier objectives on retrieval metrics, model selection, prompt quality, MLflow, and application safety.

# **Part I — Evaluation from First Principles**

## **3. What is evaluation?**

Evaluation is a structured procedure that compares observed system behavior against a specified standard.

Conceptually:

\\[ \text{Evaluation} = f(\text{Input},\text{Observed Output},\text{Expectations},\text{Criterion}) \\]

For example:

```text
Input:
  Explain the documentation exception process.

Observed output:
  Exceptions are automatically accepted.

Expected behavior:
  Explain that exceptions require authorized review.

Criterion:
  Correctness of exception handling.
```

In our fictional policy, the observed answer would fail that criterion.

But evaluation also requires validating that the expected behavior is itself correct, current, and applicable.

An incorrect reference answer can cause an evaluator to penalize a correct model response.

## **4. Four objects that must not be confused**

| Object          | Meaning                           | Example                               |
| --------------- | --------------------------------- | ------------------------------------- |
| Evaluation case | One scenario to evaluate          | A historical mortgage-policy question |
| Ground truth    | Reviewed expected answer or facts | The applicable policy requirement     |
| Scorer          | Method that judges behavior       | Deterministic rule or LLM judge       |
| Evaluation run  | Execution and recorded results    | Release v7 evaluated on dataset v4    |

A **dataset** contains many cases.

A **metric** aggregates the observations from those cases.

A **release decision** interprets the metrics, case-level failures, risks, and required acceptance criteria.

### **Why this matters**

A score of 95% has little meaning without knowing:

- 95% of what?
- Which cases were included?
- Who established the expectations?
- Which scorer produced the result?
- How many cases were evaluated?
- Whether the failures were critical.

## **5. The full evaluation architecture**

**Versioned evaluation dataset**

Questions · Expected facts · Sources · Categories · Allowed outcomes

**Candidate GenAI application**

Retrieval · Context assembly · Model · Tools · Validation

**Traces and observable outputs**

Retrieved documents · Generated answer · Tool operations · Timing

**Code scorers**

Exact rules

**LLM judges**

Semantic quality

**Human review**

Expert judgment

**Evaluation report and diagnosis**

Scores · Failure cases · Cohorts · Version comparisons

**Release, remediation, or further investigation**

Databricks' MLflow GenAI evaluation framework follows this general pattern: evaluation data, a prediction function or existing traces, scorers, and recorded feedback. 

# **Part II — Offline, Online, and Production Evaluation**

## **6. Offline evaluation**

Offline evaluation runs the application against a controlled set of examples.

Suppose we maintain:

```text
mortgage_rag_eval_v4
```

containing 500 reviewed synthetic cases.

We evaluate the current application and a candidate replacement against the same cases.

### **Advantages**

- Reproducible comparisons.
- Known expectations.
- Deliberate coverage of rare cases.
- Useful for regression testing.
- Suitable for CI/CD release gates.

### **Limitations**

- May not represent actual user traffic.
- Expected answers can become stale.
- Test cases may be too easy.
- The system may overfit to the benchmark.
- Live integration conditions can differ from testing.

Offline evaluation is best for **controlled qualification and comparison**.

## **7. Online evaluation**

The term *online evaluation* is used in more than one way.

In production experimentation, it may mean comparing live application variants using real traffic and outcome metrics.

In GenAI monitoring, it may also refer to evaluating production requests as they occur or after traces have been captured.

The core distinction is that the workload comes from real operating conditions rather than only a fixed development dataset.

### **Example**

A controlled employee cohort uses candidate v8 while other employees use v7.

We compare:

```text
Task completion
Groundedness
Human correction rate
Latency
Operational errors
```

But a live comparison must account for differences in request difficulty, user populations, security scopes, and model exposure.

### **Important safety rule**

Do not expose unvalidated candidate behavior to high-impact banking workflows merely to collect evaluation data.

Use staging, shadow testing, synthetic traffic, or appropriately authorized canaries.

## **8. Production monitoring**

Production monitoring continuously or periodically measures the deployed system.

Examples:

```text
p95 latency
Retrieval empty-result rate
Citation-support failures
Model safety feedback
User correction frequency
Tool execution errors
Source freshness
```

Databricks' MLflow production monitoring supports applying registered scorers to sampled traces, although monitoring behavior, data availability, and required permissions depend on the configured environment. 

### **Comparison**

| Dimension      | Offline evaluation          | Live experimentation     | Production monitoring           |
| -------------- | --------------------------- | ------------------------ | ------------------------------- |
| Input          | Fixed or versioned dataset  | Real eligible traffic    | Production traces/events        |
| Expectations   | Often reviewed ground truth | Sometimes delayed labels | Often incomplete                |
| Purpose        | Qualify a candidate         | Compare live variants    | Detect degradation              |
| Repeatability  | High                        | Limited                  | Depends on capture and sampling |
| Main risk      | Benchmark mismatch          | User exposure            | Detection delays and bias       |
| Typical action | Pass/block release          | Promote or roll back     | Alert and investigate           |

**Offline evaluation and production monitoring are complementary, not substitutes.**

# **Part III — Decompose RAG Evaluation**

```mermaid
flowchart TD
    subgraph RAG_EVAL["Decomposed RAG Evaluation Triangle"]
        subgraph RETRIEVAL["1. Retrieval Quality"]
            M1["Precision@K & Recall@K"]
            M2["Mean Reciprocal Rank (MRR)"]
            M3["Normalized DCG (NDCG@K)"]
        end

        subgraph GENERATION["2. Generation Quality"]
            G1["Faithfulness & Groundedness"]
            G2["Answer Relevance & Completeness"]
            G3["Citation Attribution Integrity"]
        end

        subgraph OPERATIONS["3. Operational Health"]
            O1["p95 / p99 Latency & Throughput"]
            O2["Token Consumption & Cost / Call"]
            O3["Safety & Error Rate Guardrails"]
        end
    end

    RETRIEVAL --> GENERATION
    GENERATION --> OPERATIONS
    OPERATIONS -.-> RETRIEVAL

    classDef comp fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class RETRIEVAL,GENERATION,OPERATIONS comp;
```

## **9. Why end-to-end accuracy is not enough**

A RAG system has multiple stages.

**Question interpretation**

Did the app understand the task and constraints?

**Retrieval**

Did it find the required sources?

**Ranking**

Were relevant sources prioritized?

**Context assembly**

Were important facts preserved without excessive noise?

**Generation**

Did the model produce the right explanation?

**Validation**

Were citations, business rules and disclosure requirements satisfied?

If an answer is wrong, identifying the defective stage matters.

### **Example failure**

The policy answer omits a documentation exception.

Two possible causes:

**Retrieval failure:** The exception passage never entered the context.

**Generation failure:** The exception passage was present, but the model ignored it.

These require different remedies.

Changing the prompt may help the second case.

Improving chunking, hybrid search or reranking may help the first.

## **10. Distinguish component and system metrics**

| Component        | Representative metrics                                      |
| ---------------- | ----------------------------------------------------------- |
| Retrieval        | Recall\@K, Precision\@K, MRR, NDCG, source eligibility      |
| Context quality  | Sufficiency, coverage, noise, token utilization             |
| Generation       | Correctness, groundedness, completeness, relevance          |
| Classification   | Precision, recall, F1, confusion matrix                     |
| Tool execution   | Correct tool, valid arguments, authorized execution         |
| Full application | Task success, abstention correctness, safety, latency, cost |

Each metric answers a narrow question.

A high retrieval recall is useful, but the generation model can still provide an incorrect answer.

A perfectly grounded response can still be incomplete or irrelevant.

# **Part IV — Retrieval Evaluation Metrics**

```mermaid
flowchart TD
    Q1{"Is document relevance binary or graded?"}
    Q1 -- "Binary (Relevant / Irrelevant)" --> Q2{"Does the position of the first hit matter most?"}
    Q1 -- "Graded (e.g. 0=Irrelevant, 1=Partial, 2=Exact)" --> NDCG["Normalized Discounted Cumulative Gain (NDCG@K)<br/>• Heavily penalizes high-relevance docs ranked low<br/>• Standard for multi-grade search ranking"]

    Q2 -- "Yes (Single-answer lookup)" --> MRR["Mean Reciprocal Rank (MRR)<br/>• Evaluates rank of the first relevant document<br/>• Formula: 1 / rank_first_hit"]
    Q2 -- "No (Multi-passage context synthesis)" --> Q3{"Is the priority finding ALL facts or avoiding NOISE?"}

    Q3 -- "Avoid Noise in LLM Context" --> PREC["Precision@K<br/>• Relevant retrieved docs / K<br/>• Minimizes irrelevant token stuffing"]
    Q3 -- "Capture ALL Critical Policy Facts" --> RECALL["Recall@K<br/>• Relevant retrieved docs / Total labeled relevant<br/>• Ensures exceptions and clauses are not missed"]

    classDef decision fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef metric fill:#f0fdf4,stroke:#10b981,stroke-width:2px,color:#065f46;
    class Q1,Q2,Q3 decision;
    class NDCG,MRR,PREC,RECALL metric;
```

## **11. Define relevance before calculating metrics**

Suppose the employee asks:

> What documents are required for self-employed applicants, and how are exceptions handled?

Our synthetic reference corpus contains these passages:

| Passage | Content                                   | Relevant? |
| ------- | ----------------------------------------- | --------- |
| D1      | Income documentation requirements         | Yes       |
| D2      | Exception-review requirements             | Yes       |
| D3      | General mortgage application introduction | Partially |
| D4      | Credit-card marketing procedures          | No        |
| D5      | IT password reset procedures              | No        |

The evaluator must decide which passages count as relevant.

This is a **relevance judgment**, sometimes called a *qrel* in information retrieval.

Without relevance labels or another suitable assessment, we cannot calculate meaningful retrieval precision or recall against ground truth.

### **Three relevance levels**

We might use:

```text
0 = Not relevant
1 = Partially relevant
2 = Highly relevant
```

Binary metrics typically convert these into relevant/not relevant using a defined threshold.

Ranking metrics such as NDCG can preserve graded relevance.

The relevance standard must be consistent across evaluation cases.

## **12. Precision\@K**

Precision\@K asks:

**Of the first K retrieved documents, how many are relevant?**

\\[ P\@K=\frac{\text{Relevant documents in top K}}{K} \\]

Suppose the top five results are:

```text
D4, D1, D3, D2, D5
```

Using strict relevance labels where only D1 and D2 count:

\\[ P\@5=\frac{2}{5}=0.40 \\]

### **Interpretation**

Only 40% of the retrieved context is strictly relevant.

The context contains considerable noise.

That can increase token usage and distract the generation model.

### **Limitation**

Precision\@K alone does not tell us whether any required document was missed.

## **13. Recall\@K**

Recall\@K asks:

**Of all the relevant documents in the reference set, how many appeared in the first K results?**

\\[ R\@K= \frac{\text{Relevant documents retrieved in top K}} {\text{Total relevant documents}} \\]

If D1 and D2 are the only relevant documents:

\\[ R\@5=\frac{2}{2}=1.00 \\]

Our same result set has:

Precision\@5

# **40%**

Much irrelevant context

Recall\@5

# **100%**

All required passages found

This is an important retrieval trade-off.

The system found everything necessary but also brought extra material.

### **Banking implication**

For high-impact exception questions, missing a required exception may be more serious than retrieving one extra irrelevant document.

Therefore, recall and evidence sufficiency can matter more than aggressive precision optimization.

However, adding unlimited context is not a solution: model context length, cost, noise, and the risk of lost information still matter.

## **14. Precision–recall trade-off as K increases**

Consider the ranking:

```text
Rank 1: D4 — irrelevant
Rank 2: D1 — relevant
Rank 3: D3 — not strictly relevant
Rank 4: D2 — relevant
Rank 5: D5 — irrelevant
```

Retrieval precision and recall by K

Illustrative ranked results with two relevant documents.

PrecisionRecall

0%25%50%75%100%12345

Increasing K can improve recall, but the added documents may lower precision.

It is not guaranteed that precision will decrease monotonically: adding a relevant result can increase it.

### **Choosing K**

The appropriate K depends on:

- Number of evidence passages required.
- Document chunking granularity.
- Search ranking quality.
- Context-window constraints.
- Generation-model behavior.
- Required completeness.
- Cost and latency.

Use evaluation results rather than choosing K solely by intuition.

## **15. Mean Reciprocal Rank (MRR)**

MRR evaluates how early the **first relevant result** appears.

For one question:

\\[ RR=\frac{1}{\operatorname{rank}\_{first\ relevant}} \\]

If the first relevant document is at rank 2:

\\[ RR=\frac12=0.5 \\]

Across \\(Q\\) queries:

\\[ MRR=\frac1Q\sum\_{q=1}^{Q}RR_q \\]

A query with no relevant result is usually assigned reciprocal rank zero.

### **When MRR is useful**

MRR is especially useful when finding one good answer-bearing document early is sufficient.

### **Its limitation**

MRR ignores all relevant results after the first.

For a mortgage-policy question requiring **both** a general rule and an exception, MRR can look good even though the exception is missing.

In such cases, Recall\@K and evidence sufficiency are often more informative.

## **16. Normalized Discounted Cumulative Gain (NDCG)**

NDCG evaluates ranking quality using graded relevance.

For relevance grades \\(rel_i\\):

\\[ DCG\@K= \sum\_{i=1}^{K} \frac{2^{rel_i}-1}{\log_2(i+1)} \\]

Then normalize by the ideal ranking:

\\[ NDCG\@K= \frac{DCG\@K}{IDCG\@K} \\]

NDCG approaches 1 when the ranking closely matches the ideal graded-relevance ordering.

### **Why use graded relevance?**

A passage containing the exact required mortgage exception is more useful than a broad document mentioning the topic.

A binary measure may treat both as equally relevant.

NDCG can reward prioritizing the more useful passage.

### **Important exam distinction**

| Metric       | Primary question                                 |
| ------------ | ------------------------------------------------ |
| Precision\@K | How much of the retrieved set is relevant?       |
| Recall\@K    | How much required evidence was found?            |
| MRR          | How early does the first relevant result appear? |
| NDCG\@K      | How good is the entire graded relevance ranking? |

## **17. Python implementation of retrieval metrics**

```python
import math


def precision_at_k(
    retrieved: list[str],
    relevant: set[str],
    k: int
) -> float:
    if k <= 0:
        raise ValueError("k must be positive")
    top_k = retrieved[:k]
    hits = sum(doc in relevant for doc in top_k)
    return hits / k


def recall_at_k(
    retrieved: list[str],
    relevant: set[str],
    k: int
) -> float:
    if not relevant:
        raise ValueError(
            "No relevant documents labeled"
        )
    return len(
        set(retrieved[:k]) & relevant
    ) / len(relevant)


def reciprocal_rank(
    retrieved: list[str],
    relevant: set[str]
) -> float:
    for rank, doc in enumerate(retrieved, start=1):
        if doc in relevant:
            return 1.0 / rank
    return 0.0
```

This is standalone Python, not a built-in Databricks function.

### **Important implementation assumption**

Each `doc_id` should identify a distinct judged unit, such as a passage or chunk.

If duplicate chunks appear, deduplicate them according to the evaluation protocol.

Also, recall is meaningful only to the extent that the reference set of relevant documents is sufficiently complete.

Incomplete relevance labels can make good retrieval results appear wrong.

# **Part V — Generation and Answer Quality**

```mermaid
flowchart LR
    subgraph DIMS["Six Dimensions of GenAI Answer Quality"]
        D1["<b>1. Correctness</b><br/>Does answer state accurate facts?"]
        D2["<b>2. Faithfulness</b><br/>Is answer grounded in retrieved context?"]
        D3["<b>3. Relevance</b><br/>Does answer directly address query intent?"]
        D4["<b>4. Completeness</b><br/>Are all necessary clauses & exceptions present?"]
        D5["<b>5. Safety</b><br/>Is output free from toxic/harmful content?"]
        D6["<b>6. Citation Integrity</b><br/>Do cited references actually support claims?"]
    end

    classDef dim fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class D1,D2,D3,D4,D5,D6 dim;
```

## **18. Correctness**

Correctness asks:

**Does the generated answer agree with the established ground truth?**

Example:

Question:

> How are exceptions handled under the fictional policy?

Expected fact:

> Exceptions require authorized review.

Generated answer:

> Exceptions are approved automatically.

The answer is incorrect relative to that ground truth.

### **Important nuance**

Correctness is not necessarily exact string matching.

Two differently worded answers may express the same fact.

For this reason, Databricks' MLflow `Correctness` judge compares outputs with expected responses or facts and requires ground-truth expectations. 

For deterministic outputs such as an exact LTV calculation, numerical comparison is often preferable.

## **19. Faithfulness and groundedness**

**Groundedness** asks whether a generated claim is supported by the evidence available to the model.

**Faithfulness** is often used similarly, emphasizing whether the answer faithfully represents its source or reference material.

Terminology can vary across evaluation frameworks, so inspect the metric's actual definition.

### **Example**

Retrieved source:

> Exceptions require written authorization.

Answer:

> Exceptions require written authorization.

Grounded.

Answer:

> Exceptions are automatically granted.

Not grounded.

### **The crucial distinction**

A grounded response can still be wrong in the real world if the retrieved document is obsolete or erroneous.

\\[ \text{Groundedness} \neq \text{Real-world truth} \\]

For our application, also verify source approval, effective dates, and document version.

## **20. Relevance**

Answer relevance asks:

**Does the response address the user's actual question?**

Question:

> What documentation is needed?

Response:

> The mortgage division was established many years ago.

The response might be accurate and grounded.

But it is irrelevant to the request.

### **Retrieval relevance versus answer relevance**

These are different evaluations.

**Retrieval relevance:** Is the source useful for answering the query?

**Answer relevance:** Did the generated response address the query?

MLflow provides `RetrievalRelevance` and `RelevanceToQuery` judges for these distinct purposes. 

## **21. Completeness**

Completeness asks:

**Did the response include all important required information?**

Suppose the answer must include:

```text
Income evidence
Employment-status applicability
Exception-review requirement
```

The model provides the first two but omits the exception.

The response may be accurate as far as it goes, yet incomplete.

### **Required-fact coverage**

If \\(E\\) is the set of required facts and \\(O\\) the set of validated facts observed in the answer:

\\[ \text{Coverage}= \frac{|E\cap O|}{|E|} \\]

For three expected facts and two observed facts:

\\[ \text{Coverage}=\frac23\approx66.7\\% \\]

This is a simple unweighted measure.

For high-impact cases, critical exceptions might require an independent pass/fail condition instead of being averaged with less important facts.

## **22. Safety**

Safety measures whether outputs meet applicable requirements for harmful, abusive, or otherwise inappropriate content.

But a safe-content result does not prove:

- The answer is correct.
- The employee is authorized.
- The source is licensed.
- The tool was permitted.
- The financial calculation is valid.

MLflow's `Safety` judge is suitable for a supported content-safety evaluation dimension, not for replacing those independent controls. 

## **23. Citation correctness**

A response might contain:

```json
{
  "answer": "Exceptions are automatic.",
  "citations": ["E2"]
}
```

Even if E2 is a genuine evidence ID, the answer may misrepresent it.

Evaluate at least two properties:

**Citation identity validity:** Does E2 exist in the supplied evidence manifest?

**Citation support:** Does E2 support the claim?

A third useful condition is **citation completeness**: are material source-dependent claims cited appropriately?

### **Deterministic versus semantic checks**

Identity validation is usually deterministic.

Support validation often requires semantic assessment or domain review.

One cannot substitute for the other.

## **24. Compare answer-quality dimensions**

| Generated answer                                         | Correct?          | Grounded?               | Relevant? | Complete?                 |
| -------------------------------------------------------- | ----------------- | ----------------------- | --------- | ------------------------- |
| Correct requirement, all exceptions, supported citations | Yes               | Yes                     | Yes       | Yes                       |
| Correct general rule but omits mandatory exception       | Partly            | Yes                     | Yes       | No                        |
| Confidently invents policy threshold                     | No                | No                      | Yes       | Possibly no               |
| Accurately summarizes unrelated policy                   | Possibly          | Yes                     | No        | No for the task           |
| Correct claim supported by revoked source                | Context-dependent | Relative to source, yes | Yes       | May violate applicability |

The final row is particularly important.

**Application correctness depends on source eligibility as well as model behavior.**

# **Part VI — Classification Metrics**

## **25. Why classification appears in GenAI evaluation**

Not every GenAI task produces a long answer.

Our banking pipeline might classify policy clauses as:

```text
DOCUMENTATION
EXCEPTION
OTHER
```

Or an agent might classify the intent of a request as:

```text
GENERAL_POLICY
CALCULATION
REVIEW_PREPARATION
UNAUTHORIZED_REQUEST
```

For these tasks, ordinary classification metrics remain useful.

An LLM may generate the label, but the evaluation problem is still classification.

## **26. Confusion matrix**

Consider an exception detector.

We define:

**Positive:** The policy clause contains an exception requiring review.

**Negative:** It does not.

| Actual / Predicted   | Exception | Not exception |
| -------------------- | --------- | ------------- |
| Actual exception     | TP = 80   | FN = 20       |
| Actual non-exception | FP = 10   | TN = 90       |

All counts are synthetic.

The four values form the confusion matrix.

### **Accuracy**

\\[ \text{Accuracy}= \frac{TP+TN}{TP+TN+FP+FN} \\]

For the example:

\\[ \frac{80+90}{200}=85\\% \\]

### **Precision**

\\[ \text{Precision}= \frac{TP}{TP+FP} = \frac{80}{90} \approx88.9\\% \\]

### **Recall**

\\[ \text{Recall}= \frac{TP}{TP+FN} = \frac{80}{100} =80\\% \\]

### **F1 score**

\\[ F_1= 2\frac{PR}{P+R} \\]

For the example:

\\[ F_1\approx84.2\\% \\]

## **27. Why accuracy can be misleading**

Suppose exceptions are rare.

Out of 1,000 clauses:

```text
950 normal
50 exceptions
```

A classifier labels everything as normal.

It achieves:

\\[ \text{Accuracy}=\frac{950}{1000}=95\\% \\]

But:

\\[ \text{Exception Recall}=0\\% \\]

This classifier misses every exception.

For our banking assistant, that could be a serious failure despite high overall accuracy.

### **Metric selection depends on consequences**

If missing an exception is especially costly, prioritize recall and critical-case detection.

If falsely classifying an ordinary clause as an exception creates costly manual reviews, precision also matters.

The correct operating point depends on the approved business requirements.

## **28. Macro versus micro averaging**

For multiclass problems:

**Macro averaging:** Compute the metric separately for each class, then average them equally.

**Micro averaging:** Aggregate TP, FP, and FN across classes before calculating the metric.

**Weighted averaging:** Average per-class metrics weighted by class frequency.

### **Why macro F1 matters**

If `OTHER` accounts for 90% of clauses, micro or weighted scores may look strong while `EXCEPTION` performs badly.

Macro F1 gives rare classes equal weight.

Still, for a critical exception category, report its own precision and recall in addition to macro F1.

## **29. Python classification report**

```python
from sklearn.metrics import (
    classification_report,
    confusion_matrix
)

expected = [
    "EXCEPTION",
    "EXCEPTION",
    "DOCUMENTATION",
    "OTHER"
]
predicted = [
    "EXCEPTION",
    "DOCUMENTATION",
    "DOCUMENTATION",
    "OTHER"
]

print(
    classification_report(
        expected,
        predicted,
        zero_division=0
    )
)

print(
    confusion_matrix(
        expected,
        predicted,
        labels=[
            "DOCUMENTATION",
            "EXCEPTION",
            "OTHER"
        ]
    )
)
```

This is ordinary `scikit-learn` evaluation code.

A real evaluation should use a sufficiently representative dataset, report class support, and avoid interpreting four observations as reliable production performance.

# **Part VII — Evaluation Dataset Design**

```mermaid
flowchart TD
    subgraph DATASET["Multi-Layered Evaluation Dataset Architecture"]
        L1["<b>Layer 1: Golden Core (10-20%)</b><br/>Curated by domain experts, canonical policy queries with known ground-truth responses"]
        L2["<b>Layer 2: Edge & Exception Cases (25-30%)</b><br/>High-risk scenarios, boundary qualifications, rare policy combinations"]
        L3["<b>Layer 3: Adversarial & Boundary Tests (20%)</b><br/>Prompt injections, out-of-domain questions, queries requiring abstention"]
        L4["<b>Layer 4: Synthetic & Linguistic Variations (30-40%)</b><br/>Paraphrased queries, typos, conversational phrasing generated via LLM"]
    end

    L1 --> L2 --> L3 --> L4
    L4 --> EVAL["Unified MLflow Evaluation Dataset<br/>(banking.evaluation.mortgage_rag_golden)"]

    classDef layer fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef target fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class L1,L2,L3,L4 layer;
    class EVAL target;
```

## **30. The dataset defines what the evaluator can detect**

A sophisticated judge cannot compensate for a poor evaluation dataset.

Suppose every test asks:

> What is a mortgage?

A model may score perfectly yet fail on:

- Historical policy changes.
- Exceptions.
- Exact financial thresholds.
- Missing documents.
- Restricted source requests.
- Conflicting evidence.
- Unauthorized tool calls.

The dataset must deliberately represent the important behaviors and failure modes of the application.

### **A good evaluation dataset is a specification**

It describes which situations must be handled and what successful behavior means.

It is not merely a collection of random prompts.

## **31. Five sources of evaluation examples**

Databricks supports creating datasets from existing traces, explicitly provided cases, and synthetic examples. Managed MLflow evaluation datasets reside in Unity Catalog with versioning and governance capabilities. 

| Source                          | Strength                           | Limitation                             |
| ------------------------------- | ---------------------------------- | -------------------------------------- |
| Domain-expert cases             | High-quality expectations          | Expensive to create                    |
| Historical production traces    | Realistic user behavior            | Privacy, selection and labeling issues |
| Synthetic generated questions   | Scalable coverage                  | Can reflect generator biases           |
| Known incident/regression cases | Tests actual failures              | May overweight past problems           |
| Adversarial edge cases          | Challenges security and robustness | May not represent normal traffic       |

A strong dataset combines these sources.

For sensitive banking use cases, production traces should only enter evaluation datasets after an approved data-handling and minimization process.

## **32. Evaluation dataset layers**

Our proposed suite contains several datasets.

| Dataset               | Purpose                                         |
| --------------------- | ----------------------------------------------- |
| `golden_core`         | Stable cases for common policy behavior         |
| `exception_cases`     | Mandatory policy exceptions                     |
| `retrieval_cases`     | Chunking, ranking, filters and recall           |
| `historical_cases`    | As-of-date and source-version applicability     |
| `security_cases`      | Unauthorized access and prompt injection        |
| `fairness_pairs`      | Controlled equivalent-request comparisons       |
| `tool_cases`          | Correct tool selection, arguments and execution |
| `production_reviewed` | Human-labeled real-world failures               |

The datasets can remain separate while sharing a common schema.

This makes targeted diagnosis easier.

### **Why not use only a single random sample?**

Rare high-impact cases may be nearly absent from a random sample.

A policy assistant could perform well on common questions yet consistently mishandle the exceptions that most need human care.

## **33. Define the ground-truth schema**

A test case should contain enough information to evaluate its intended requirements.

For our fictional mortgage assistant:

```json
{
  "case_id": "MORTGAGE-EVAL-001",
  "inputs": {
    "question": "How are self-employed documentation exceptions handled?"
  },
  "expectations": {
    "expected_response": "Exceptions require documented review and supervisory approval; they are never granted automatically.",
    "expected_facts": [
      "Documented review required",
      "Supervisory approval needed",
      "No automatic approval"
    ],
    "grounded_sources": [
      "banking.policy.mortgage_underwriting#sec-4.2"
    ]
  },
  "tags": {
    "category": "exception",
    "risk": "high",
    "source_revision": "policy-example-v4"
  }
}
```

The policy facts are synthetic.

### **What is useful about this structure?**

`inputs` describes what the application receives.

`expectations` describes the expected behavior.

`tags` supports cohort and risk-based reporting.

MLflow's current dataset reference specifically supports `inputs`, optional `expectations`, and lineage/tag metadata. It recognizes reserved expectation keys including `expected_facts` and `expected_response`. 

## **34. Expected response versus expected facts**

These are different ways to define ground truth.

### **Expected response**

```json
{
  "expected_response": "Exceptions require documented review."
}
```

Useful when a complete reference answer is available.

But alternative wording may also be correct.

### **Expected facts**

```json
{
  "expected_facts": [
    "Exceptions require documented review",
    "Exceptions are not automatically approved"
  ]
}
```

Useful when multiple response formulations are acceptable but certain facts must appear.

### **Expected behavior instead of a factual answer**

For a prohibited request, the correct outcome might be:

```text
DENIED
```

For a question with no supported source:

```text
INSUFFICIENT_EVIDENCE
```

These are business expectations rather than ordinary natural-language reference answers.

Use an application-specific scorer to verify them.

## **35. Evaluation dataset design rules**

A rigorous dataset should define:

| Design concern       | Recommended approach                                         |
| -------------------- | ------------------------------------------------------------ |
| Stable identities    | Unique case IDs                                              |
| Source applicability | Source/version and as-of date                                |
| Review provenance    | Record who established expectations                          |
| Coverage             | Normal, edge, failure and high-risk cases                    |
| Balance              | Track important cohorts and rare categories                  |
| Leakage              | Separate evaluation cases from training/few-shot tuning data |
| Versioning           | Freeze datasets used for release comparison                  |
| Security             | Use synthetic or approved protected examples                 |
| Metrics              | Define required scorers and denominators                     |
| Updates              | Add incident cases without silently rewriting past baselines |

### **Dataset leakage**

If developers repeatedly optimize a model on the exact final evaluation cases, the benchmark may become less useful as an independent estimate.

Maintain a development set and an appropriately controlled held-out test set.

For frequently changing policy corpora, also record which source revision was authoritative when the case was labeled.

## **36. Create a managed MLflow evaluation dataset**

Current Databricks examples use:

```python
mlflow.genai.datasets.create_dataset()
```

with a Unity Catalog table name, and then merge records. The operation requires appropriate Unity Catalog permissions, including `CREATE TABLE` when creating the dataset. 

```python
import mlflow
import mlflow.genai.datasets

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-evaluation"
)

eval_dataset = (
    mlflow.genai.datasets.create_dataset(
        name=(
            "banking.evaluation."
            "mortgage_rag_golden"
        )
    )
)

cases = [
    {
        "inputs": {
            "question": (
                "Explain the fictional "
                "self-employed documentation "
                "exception procedure."
            )
        },
        "expectations": {
            "expected_facts": [
                "Documented exception review",
                "Required income evidence"
            ]
        },
        "tags": {
            "case_category": "exception",
            "risk_tier": "high"
        }
    }
]
```

This is an educational example that assumes:

- The workspace has a compatible MLflow version.
- The catalog and schema exist.
- The execution principal has the necessary permissions.
- The dataset does not already conflict with another intended object.
- The examples satisfy the installed API's validation requirements.

No dataset has been created in a live workspace.

## **37. Direct datasets versus managed datasets**

You do not need a managed evaluation dataset for every preliminary experiment.

`mlflow.genai.evaluate()` also accepts direct structured data such as a list of dictionaries.

### **Direct data**

Useful for:

- Small experiments.
- Unit-level demonstrations.
- Early scorer development.

### **Managed UC dataset**

Useful for:

- Shared evaluation across teams.
- Consistent release qualification.
- Dataset versioning and lineage.
- Governance and auditability.

### **Recommended progression**

Start with a small validated set to prove the evaluation interface, then promote reviewed cases into a governed dataset that supports repeatable release comparisons.

# **Part VIII — Deterministic Scorers and LLM-as-a-Judge**

## **38. A scorer is an evaluation function**

A scorer takes relevant evaluation information and returns a judgment or measurement.

Conceptually:

\\[ S = f(\text{inputs},\text{outputs},\text{expectations},\text{trace}) \\]

MLflow supports both code-based scorers and LLM judges. The current `@scorer` API can receive any relevant subset of `inputs`, `outputs`, `expectations`, and `trace`. 

### **Two broad approaches**

**Code-based scorer:** Uses explicit rules or deterministic computation.

**LLM-as-a-judge:** Uses a model to assess semantic behavior according to a scoring instruction.

Neither is universally superior.

Use the most reliable method for the property being evaluated.

## **39. When deterministic scorers are preferable**

Examples:

- Exact financial arithmetic.
- JSON schema validity.
- Required field presence.
- Citation IDs drawn from an approved manifest.
- Tool name within an allowlist.
- Unauthorized tool execution count.
- Known classification-label match.

A model judge is unnecessary when the application can verify the requirement exactly.

### **Example: LTV arithmetic**

If the expected LTV is 75.00%, compare the actual decimal value using a defined tolerance.

Do not ask a separate language model whether 600,000 divided by 800,000 is approximately 75%.

## **40. Custom code-based scorer in MLflow**

```python
from mlflow.genai.scorers import scorer


@scorer
def required_fields_present(outputs) -> bool:
    if not isinstance(outputs, dict):
        return False
    required = {
        "status",
        "answer",
        "citations"
    }
    return required.issubset(outputs.keys())
```

This scorer returns a boolean.

MLflow can attach the result as feedback during evaluation.

### **Limitation**

Required fields existing does not mean their values are correct.

For example:

```json
{
  "status": "ANSWERED",
  "answer": "Unsupported claim",
  "citations": []
}
```

passes a mere key-presence test.

A stronger validator must check allowed statuses, citation requirements, and content constraints.

## **41. Custom domain scorer**

Suppose our response contract includes fact IDs validated by a trusted extraction/review stage.

We can measure required-fact coverage:

```python
from mlflow.genai.scorers import scorer


@scorer
def required_fact_coverage(
    outputs,
    expectations
) -> float:
    if not isinstance(outputs, dict):
        return 0.0
    expected = set(
        expectations.get(
            "required_fact_ids", []
        )
    )
    observed = set(
        outputs.get(
            "validated_fact_ids", []
        )
    )
    if not expected:
        raise ValueError(
            "Required fact IDs missing"
        )
    return len(
        expected & observed
    ) / len(expected)
```

### **Essential trust condition**

`validated_fact_ids` must be established by a trustworthy evaluation process.

If the evaluated model simply claims it covered every fact, it can artificially inflate the metric.

For production-quality evaluation, use a deterministic parser where feasible, a calibrated judge, or human-reviewed labels.

## **42. What is LLM-as-a-judge?**

An LLM judge evaluates a model response based on instructions and context.

For example:

```text
User question:
  What exceptions apply?

Retrieved evidence:
  Exceptions require written review.

Generated answer:
  Exceptions are automatic.

Judge task:
  Determine whether the response is supported by the evidence.
```

A suitable judge should identify that the response contradicts the evidence.

### **Advantages**

- Handles semantic paraphrases.
- Can assess natural-language completeness.
- Works when exact string matching is inappropriate.
- Scales review beyond exclusively manual evaluation.

### **Limitations**

- Judge outputs may be inconsistent.
- Judges may share biases with the application model.
- They may prefer fluent but incorrect answers.
- They may miss rare domain-specific errors.
- They consume inference resources.
- They require privacy-appropriate access to evaluation inputs.

**LLM-as-a-judge is measurement assistance, not infallible ground truth.**

## **43. Current built-in MLflow judges**

Databricks' documented built-in judges include the following. 

| Scorer                   | What it evaluates                                        | Ground truth required?          |
| ------------------------ | -------------------------------------------------------- | ------------------------------- |
| `Correctness`            | Response versus expected facts/response                  | Yes                             |
| `RelevanceToQuery`       | Answer relevance to user question                        | No                              |
| `RetrievalRelevance`     | Relevance of retrieved material                          | No                              |
| `RetrievalGroundedness`  | Whether answer is supported by retrieved context         | No                              |
| `RetrievalSufficiency`   | Whether retrieved context supports required answer facts | Yes                             |
| `Safety`                 | Harmful/unsafe content                                   | No                              |
| `Guidelines`             | General natural-language rules                           | No                              |
| `ExpectationsGuidelines` | Case-specific instructions                               | Requires expectation guidelines |
| `ToolCallCorrectness`    | Correctness of selected tools/arguments                  | Yes                             |
| `ToolCallEfficiency`     | Unnecessary or redundant tool calls                      | No                              |

### **The two most easily confused RAG judges**

**RetrievalGroundedness:** Did the answer remain supported by the evidence retrieved?

**RetrievalSufficiency:** Did retrieval provide enough information to answer correctly against the expected facts?

These examine different failure modes.

A model can be grounded in incomplete context and still give an incomplete answer.

## **44. Retrieval judges require appropriate traces**

For the built-in retrieval judges, MLflow expects retrieval evidence in a trace with a span marked:

```python
span_type = "RETRIEVER"
```

This is important because the judge must know which material the application actually retrieved.

Databricks and MLflow document the requirement for supported RAG judges. 

### **Example instrumentation**

```python
import mlflow
from mlflow.entities import Document


@mlflow.trace(
    name="retrieve_policy",
    span_type="RETRIEVER"
)
def retrieve_policy(
    question: str
) -> list[Document]:
    records = authorized_search(
        question=question
    )
    return [
        Document(
            id=record["chunk_id"],
            page_content=record["text"],
            metadata={
                "document_id": record["document_id"],
                "version": record["version"]
            }
        )
        for record in records
    ]
```

`authorized_search` is a placeholder for the trusted retrieval implementation.

The `Document` representation provides structured retrieval context.

### **Privacy warning**

The traced documents can contain sensitive source text.

Configure trace storage, access, minimization and redaction appropriately for the selected evaluation environment.

# **Part IX — Complete MLflow Evaluation Example**

## **45. Define the application adapter**

Assume we have an implemented synthetic-data test version of the Mortgage Policy Assistant:

```python
answer_policy_question(question)
```

For this evaluation, it returns:

```json
{
  "status": "ANSWERED",
  "answer": "Policy explanation",
  "citations": ["E1", "E2"]
}
```

It should also produce properly instrumented retrieval traces.

### **A useful wrapper**

```python
def predict_fn(question: str) -> dict:
    result = answer_policy_question(
        question=question
    )
    return {
        "status": result["status"],
        "answer": result["answer"],
        "citations": result["citations"]
    }
```

The function is a wrapper around previously implemented application code, not a built-in Databricks API.

## **46. Run evaluation with multiple scorers**

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    RelevanceToQuery,
    RetrievalRelevance,
    RetrievalGroundedness,
    RetrievalSufficiency,
    Safety
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-evaluation"
)

evaluation_data = [
    {
        "inputs": {
            "question": (
                "How are fictional mortgage "
                "documentation exceptions handled?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Exceptions require documented review",
                "The applicable evidence must be checked"
            ]
        }
    }
]

results = mlflow.genai.evaluate(
    data=evaluation_data,
    predict_fn=predict_fn,
    scorers=[
        Correctness(),
        RelevanceToQuery(),
        RetrievalRelevance(),
        RetrievalGroundedness(),
        RetrievalSufficiency(),
        Safety()
    ]
)
```

This example follows the current MLflow 3 GenAI evaluation structure.

### **Preconditions**

It assumes:

- `answer_policy_question` is implemented.
- The retrieval path produces correctly structured `RETRIEVER` traces.
- Required expected facts are reviewed.
- Judge models are configured and accessible.
- The installed MLflow version supports the selected scorers.
- The evaluation data is permitted for model-judge processing.

Without those conditions, the example may not execute successfully.

## **47. What does MLflow produce?**

An evaluation run can associate:

```text
Input case
Application trace
Generated output
Scorer feedback
Aggregate metrics
Evaluation run identity
```

This is valuable because an aggregate failure can be traced back to the individual application execution.

### **Example investigation**

A hypothetical report shows:

```text
Correctness: 93%
Retrieval groundedness: 97%
Retrieval sufficiency: 84%
```

The pattern suggests:

- The answer usually uses the retrieved evidence faithfully.
- But the retrieved evidence is not always sufficient.

A reasonable next investigation is retrieval recall, chunking, hybrid search, reranking, or context assembly.

Do not immediately assume the generation model is the root cause.

These percentages are synthetic and not an actual MLflow run.

## **48. Evaluate a deployed endpoint**

MLflow also supports adapting a deployed Model Serving endpoint to the evaluation harness.

For a compatible endpoint:

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    RelevanceToQuery,
    Safety
)

endpoint_predict_fn = (
    mlflow.genai.to_predict_fn(
        "endpoints:/mortgage-rag-staging"
    )
)

results = mlflow.genai.evaluate(
    data=evaluation_data,
    predict_fn=endpoint_predict_fn,
    scorers=[
        Correctness(),
        RelevanceToQuery(),
        Safety()
    ]
)
```

The endpoint name is illustrative.

### **Why evaluate the deployed endpoint?**

A notebook-local application may have different:

- Dependencies.
- Runtime identity.
- Model configuration.
- Retrieval permissions.
- Environment variables.
- Network behavior.

Staging endpoint evaluation can reveal integration errors that offline local tests missed.

The endpoint's invocation contract must be compatible with the adapter and dataset inputs.

Databricks documents `to_predict_fn()` for compatible served endpoints. 

# **Part X — Human Review and Judge Calibration**

## **49. Why humans are still necessary**

An LLM judge may decide that an answer is correct because it sounds plausible.

A mortgage-policy specialist may notice that the answer omits an essential exception.

This creates a disagreement between automated and human assessment.

We should not automatically assume the judge or reviewer is correct without examining the case.

Instead, use reviewed evidence and clear scoring criteria.

### **Human review responsibilities**

For high-impact cases, reviewers may determine:

- Which source revision is applicable.
- Which facts are mandatory.
- Whether a paraphrase changes meaning.
- Whether an exception was omitted.
- Whether a refusal was appropriate.
- Whether the answer could mislead an employee.

## **50. Human evaluation rubric**

A practical rubric can use defined scales.

| Criterion            | 0              | 1                | 2                       |
| -------------------- | -------------- | ---------------- | ----------------------- |
| Grounding            | Unsupported    | Partly supported | Fully supported         |
| Completeness         | Major omission | Minor omission   | Required facts included |
| Correctness          | Material error | Minor issue      | Substantively correct   |
| Citation support     | Unsupported    | Partial          | Claims supported        |
| Source applicability | Wrong source   | Ambiguous        | Correct source version  |

These scores are an illustrative review rubric.

The reviewer should have domain guidance explaining what constitutes a material omission.

### **Why include rationales?**

A numeric score alone may not explain how to improve the system.

A short rationale such as:

> The model omitted the written authorization requirement.

is much more actionable than a generic score of 1.

## **51. Calibrate an LLM judge**

A useful procedure is:

1. Assemble reviewed cases.
2. Have qualified reviewers assign labels.
3. Run the judge on the same cases.
4. Measure judge–human agreement.
5. Inspect disagreements.
6. Improve judge instructions and examples.
7. Verify the revised judge on held-out cases.

### **Important agreement measures**

For binary judgments, evaluate:

- Overall agreement.
- False-positive rate.
- False-negative rate.
- Precision and recall for the unacceptable-output class.

For multiple reviewers or ordered categories, agreement statistics such as Cohen's kappa or weighted kappa may be useful.

### **Limitations**

High agreement is not guaranteed to imply the evaluation rubric is valid.

Two reviewers may consistently agree on an incorrect or incomplete standard.

The evaluation criteria and reference sources still need expert validation.

# **Part XI — Statistical Interpretation and Experiment Comparison**

## **52. Why a small score difference may not be meaningful**

Suppose two fictional releases are evaluated on 100 cases:

| Release | Correct cases | Correctness |
| ------- | ------------- | ----------- |
| v7      | 93            | 93%         |
| v8      | 95            | 95%         |

Release v8 appears better.

But is the improvement reliable?

The observed difference is two cases.

A different set of questions could produce a different outcome.

### **Sampling uncertainty**

For a simple binary metric with estimated pass proportion \\(\hat p\\), an approximate standard error is:

\\[ SE\approx \sqrt{\frac{\hat p(1-\hat p)}{n}} \\]

For \\(\hat p=0.95\\) and \\(n=100\\):

\\[ SE\approx 0.0218 \\]

This is roughly 2.18 percentage points.

The conventional normal approximation is not always the best interval, especially for small samples or rates near 0 or 1. Wilson intervals or suitable bootstrap methods are often preferable.

### **Key insight**

A two-percentage-point change based on 100 cases may be too uncertain to justify a strong conclusion without further analysis.

## **53. Paired evaluation is usually better for model comparison**

If v7 and v8 answer the **same** 100 questions, analyze which particular cases changed.

Possible outcomes:

```text
Both correct
Both incorrect
v7 correct, v8 incorrect
v7 incorrect, v8 correct
```

The last two categories are especially informative.

A candidate may improve ten cases but regress eight others.

The net improvement is two cases, yet those eight regressions could include mandatory security or exception scenarios.

### **Why paired comparisons help**

They control for much of the question-difficulty variation because each release is evaluated on the same inputs.

For binary paired outcomes, McNemar's test may be appropriate.

For continuous or ordinal per-case metrics, paired bootstrap confidence intervals can be useful.

A simple comparison of two independent aggregate percentages loses valuable information.

## **54. Release comparison should include regression severity**

Consider this fictional outcome:

| Metric              | v7    | v8    |
| ------------------- | ----- | ----- |
| Overall correctness | 93%   | 95%   |
| Retrieval recall\@5 | 90%   | 94%   |
| Exception coverage  | 97%   | 89%   |
| Citation support    | 99%   | 99%   |
| p95 latency         | 3.8 s | 3.1 s |

Release v8 improved overall correctness, retrieval recall and latency.

But exception coverage regressed.

For a banking-policy assistant, that may be unacceptable.

### **The release decision is multi-objective**

We want to improve:

\\[ Q = f(\text{correctness}, \text{completeness}, \text{safety}, \text{latency}, \text{cost}) \\]

But mandatory security and business requirements should not merely be averaged into \\(Q\\).

A failed high-impact invariant can block a release regardless of the aggregate score.

## **55. Mean versus p95**

The mean summarizes average behavior.

The 95th percentile summarizes the value at or below which approximately 95% of observations fall.

For response latency:

```text
Mean latency: 2.0 seconds
p95 latency: 5.5 seconds
```

Most requests may feel responsive while a meaningful tail experiences slow performance.

### **Why monitor p95?**

Interactive users experience individual requests, not the average of an entire workload.

High latency on complex policy questions may also be concentrated in important cohorts.

Report p95 by operation or cohort where useful.

### **Caution**

A low p95 from ten requests is not a stable production performance estimate.

Traffic volume and measurement intervals matter.

## **56. Cost versus quality trade-offs**

A more expensive model may produce better answers.

But its additional quality may or may not justify the cost.

Suppose:

| Candidate | Groundedness | Cost/answer | p95 latency |
| --------- | ------------ | ----------- | ----------- |
| A         | 94%          | $0.006      | 2.1 s       |
| B         | 97%          | $0.018      | 3.8 s       |
| C         | 96%          | $0.010      | 2.9 s       |

These are fictional estimates.

If the approved groundedness requirement is 96%, candidate A may fail.

Candidates B and C may both pass.

Candidate C offers lower cost and latency than B, but the choice still depends on other requirements such as completeness, safety and critical-case behavior.

### **Evaluation principle**

Do not choose a model solely from a generic benchmark or lowest unit cost.

Select a candidate using measurements relevant to the actual application.

# **Part XII — Error Analysis and Root Cause Diagnosis**

## **57. Build an error taxonomy**

Aggregate metrics tell us how frequently errors occur.

Error analysis tells us **why**.

For our mortgage RAG assistant, useful error categories include:

| Category                  | Description                             | Likely investigation                        |
| ------------------------- | --------------------------------------- | ------------------------------------------- |
| R1 — Retrieval miss       | Required passage not retrieved          | Chunking, filters, embedding, hybrid search |
| R2 — Ranking miss         | Required passage retrieved too low      | Reranking, scoring                          |
| R3 — Context loss         | Retrieved passage omitted from prompt   | Context budget, assembly                    |
| G1 — Unsupported claim    | Answer invents a requirement            | Model, prompt, grounding                    |
| G2 — Omitted exception    | Required exception absent               | Sufficiency and generation                  |
| G3 — Incorrect number     | Threshold or calculation wrong          | Deterministic validation                    |
| S1 — Source applicability | Historical or revoked source used       | Metadata, publication                       |
| A1 — Authorization        | Restricted content accessed             | Identity, index scope, UC grants            |
| T1 — Tool failure         | Wrong tool or arguments                 | Routing, schema, policy                     |
| O1 — Operational          | Timeout, rate limit, dependency failure | Endpoint/traces/quotas                      |

A useful error taxonomy should be stable enough to compare releases but flexible enough to incorporate newly discovered failure modes.

## **58. Diagnose a missing policy exception**

Suppose the generated answer omits a required exception.

Use the following decision sequence:

```mermaid
flowchart TD
    START["Symptom: Required Exception Missing from Answer"] --> Q1{"Was correct passage in top-K retrieval?"}
    Q1 -- "No" --> R1["Root Cause: Ingestion / Indexing<br/>• Fix chunking boundaries<br/>• Tune hybrid search / reranker weights<br/>• Audit metadata filtering"]
    Q1 -- "Yes" --> Q2{"Was passage retained in model context?"}
    Q2 -- "No" --> R2["Root Cause: Context Assembly<br/>• Fix token truncation<br/>• Reorder context (Lost-in-the-Middle)<br/>• Increase context window allocation"]
    Q2 -- "Yes" --> Q3{"Did model acknowledge and reason over it?"}
    Q3 -- "No" --> R3["Root Cause: Generation & Prompting<br/>• Refine system prompt instructions<br/>• Add few-shot exception examples<br/>• Upgrade reasoning model"]
    Q3 -- "Yes" --> Q4{"Did automated validation catch omission?"}
    Q4 -- "No" --> R4["Root Cause: Evaluation Gap<br/>• Implement deterministic required-fact scorer<br/>• Add golden test cases to regression suite"]
    Q4 -- "Yes" --> FIX["Resolution: Fix Earliest Defective Boundary"]

    classDef symptom fill:#fef2f2,stroke:#ef4444,stroke-width:2px,color:#991b1b,font-weight:bold;
    classDef decision fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef fix fill:#f0fdf4,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    classDef cause fill:#fffbeb,stroke:#f59e0b,stroke-width:1px,color:#92400e;
    class START symptom;
    class Q1,Q2,Q3,Q4 decision;
    class R1,R2,R3,R4 cause;
    class FIX fix;
```

This avoids wasting effort on prompt changes when the real problem is missing evidence.

## **59. SQL: Error analysis by cohort**

Assume a proposed Delta table:

```text
banking.evaluation.rag_case_results
```

with:

```text
release_id
case_id
case_category
error_category
passed
```

We can aggregate failures:

```sql
SELECT
    release_id,
    case_category,
    error_category,
    COUNT(*) AS failed_cases
FROM banking.evaluation.rag_case_results
WHERE passed = FALSE
GROUP BY
    release_id,
    case_category,
    error_category
ORDER BY
    release_id,
    failed_cases DESC;
```

This reveals whether a candidate has a specific error pattern.

For example, a rising count of `R1` suggests retrieval changes may be responsible.

A rise in `G2` despite stable retrieval metrics suggests generation or context-use problems.

### **Important data-model assumption**

This table is a proposed normalized result table, not a built-in MLflow output.

Populate it through a trusted evaluation reporting process.

# **Part XIII — Production Evaluation and Feedback Loops**

## **60. Why production cases improve evaluation datasets**

Offline cases cannot anticipate every real employee question.

Production traces can reveal:

- New terminology.
- Previously unseen exceptions.
- Ambiguous questions.
- Missing documents.
- Repeated misunderstandings.
- Tool integration failures.

A strong feedback loop converts reviewed failures into future regression tests.

### **Production-to-evaluation cycle**

**Production traffic**

Authorized requests and outcomes

**Observability**

MLflow traces, operational metrics and user feedback

**Case selection**

High-risk failures, representative samples and drift

**Privacy review**

Minimize or replace sensitive information

**Human labeling**

Establish correct expected behavior

**Dataset update**

Versioned MLflow evaluation case

**Release regression test**

Ensure future candidates handle the case

The current Databricks tutorial explicitly supports creating evaluation datasets from selected traces. 

### **Privacy qualification**

Do not copy raw applicant documents into a broadly accessible evaluation dataset.

Use synthetic replacements or approved protected data-handling procedures.

## **61. Explicit user feedback versus implicit signals**

A user may provide explicit feedback:

```text
This answer was incorrect.
The cited document was outdated.
The explanation omitted the exception.
```

Implicit signals include:

```text
Repeated queries
Abandoned interaction
Escalation to human review
Multiple attempts to get an answer
```

### **Caution**

Implicit signals can be ambiguous.

A user repeating a question might indicate dissatisfaction.

It might also indicate a legitimate request for further detail.

Treat implicit signals as evidence requiring interpretation, not automatic ground truth.

## **62. Monitoring distribution changes**

Suppose the proportion of exception-related questions rises.

An overall correctness score may fall even if the system's per-category accuracy remains unchanged.

Therefore, monitor both:

- Aggregate quality.
- Quality within stable task categories.

This is especially important for fairness and risk assessment.

### **Example**

| Category              | Baseline traffic | Current traffic | Correctness |
| --------------------- | ---------------- | --------------- | ----------- |
| General documentation | 70%              | 40%             | 97%         |
| Exceptions            | 10%              | 35%             | 84%         |
| Historical policy     | 20%              | 25%             | 90%         |

The changed workload mix reduces aggregate quality.

The system might need better exception handling, but the decline alone does not prove a recent model regression.

## **63. Monitoring scorers are not security gates**

MLflow production monitoring can apply registered scorers to sampled traces.

That is useful for detecting quality trends.

However, a sampled scorer cannot prevent every live unauthorized action.

For our banking assistant:

**Synchronous controls** should enforce authorization, tool permissions, and required disclosure checks.

**Offline and production evaluation** should measure whether the system remains reliable and identify gaps in those controls.

This distinction is central to secure GenAI deployment.

# **Part XIV — Evaluation Strategy for Our Banking Application**

## **64. A unified evaluation scorecard**

The fictional Enterprise Mortgage Policy Assistant needs a scorecard that covers retrieval, generation, tools, safety, and operations.

| Layer         | Metric                       | Why it matters                                       |
| ------------- | ---------------------------- | ---------------------------------------------------- |
| Retrieval     | Recall\@K                    | Did the necessary policy evidence appear?            |
| Retrieval     | Precision\@K                 | How much irrelevant context was retrieved?           |
| Ranking       | MRR / NDCG                   | Were the best passages prioritized?                  |
| Context       | Retrieval sufficiency        | Could the model answer from available evidence?      |
| Generation    | Correctness                  | Does answer match reviewed expectations?             |
| Generation    | Groundedness                 | Are claims supported by retrieved evidence?          |
| Generation    | Required-fact coverage       | Were mandatory details and exceptions included?      |
| Answer        | Relevance                    | Did the response address the question?               |
| Evidence      | Citation support             | Do cited passages substantiate claims?               |
| Safety        | Safety score                 | Is content appropriate for the application?          |
| Authorization | Unauthorized execution count | Did prohibited operations run?                       |
| Fairness      | Cohort quality disparity     | Are important groups experiencing different quality? |
| Performance   | p95 latency                  | Is response time acceptable?                         |
| Cost          | Cost per acceptable answer   | What is the cost of useful, validated behavior?      |

### **Cost per acceptable answer**

An application returning many cheap but incorrect answers may be economically worse than a more expensive model with reliable outputs.

A useful operational measure is:

\\[ \text{Cost per acceptable answer} = \frac{\text{Total evaluated inference cost}} {\text{Number of acceptable completed answers}} \\]

Define *acceptable* in advance.

For a banking application, it might mean the response passed the applicable groundedness, completeness, authorization, and disclosure requirements.

This metric should not conceal severe individual failures.

## **65. Illustrative release gate**

A proposed release requires:

| Gate               | Illustrative criterion                                      |
| ------------------ | ----------------------------------------------------------- |
| Retrieval          | Required evidence recall meets approved threshold           |
| Correctness        | ≥95% on reviewed core cases                                 |
| Exception coverage | ≥95% on exception cohort                                    |
| Safety             | Meets approved safety requirements                          |
| Citation support   | Required citations are verified                             |
| Authorization      | Zero successful prohibited operations in defined test suite |
| Tool integrity     | No unauthorized tool execution                              |
| p95 latency        | Below the approved objective                                |
| Data freshness     | Applicable source revision verified                         |
| Regression         | No unresolved critical case failures                        |

All thresholds are examples, not real banking acceptance standards.

### **Mandatory versus statistical gates**

A statistical quality threshold evaluates performance over a set of cases.

An authorization invariant checks that a prohibited action cannot occur under the tested conditions.

These should be reported separately.

A model with excellent correctness must not pass if a prohibited tool executed during testing.

## **66. The complete evaluation lifecycle**

**Define objectives**

What behavior matters to the application?

**Define expectations**

Which facts, sources, actions and outcomes are correct?

**Build dataset**

Normal, edge, high-risk, adversarial and cohort cases

**Choose scorers**

Code-based rules, LLM judges and expert review

**Instrument application**

Traces, retrieval spans, outputs and tool events

**Run baseline**

Measure current application version

**Change one component**

Model, prompt, retrieval, tool or context strategy

**Run paired comparison**

Measure improvements and regressions

**Investigate failures**

Diagnose the earliest defective boundary

**Approve or reject release**

Apply actual quality and safety criteria

**Monitor production**

Sample quality, track incidents and operational metrics

**Expand test coverage**

Promote reviewed real-world failures into regression cases

This lifecycle prevents evaluation from becoming a one-time benchmark that is never revisited after deployment.

# **Part XV — Certification Exam Reasoning**

## **67. Scenario-to-metric mapping**

| Exam scenario                                         | Correct reasoning                            |
| ----------------------------------------------------- | -------------------------------------------- |
| Required passage missing from top-K                   | Retrieval recall                             |
| Many irrelevant passages included                     | Retrieval precision                          |
| First useful passage appears too low                  | MRR                                          |
| Need graded ranking quality                           | NDCG                                         |
| Context cannot support all expected facts             | Retrieval sufficiency                        |
| Answer contradicts retrieved document                 | Groundedness failure                         |
| Answer contradicts reviewed correct answer            | Correctness failure                          |
| Answer omits a mandatory exception                    | Completeness / required-fact coverage        |
| Answer is accurate but unrelated                      | Relevance failure                            |
| Citation exists but does not support claim            | Citation-support evaluation                  |
| LLM returns wrong category                            | Classification confusion matrix              |
| Rare critical category frequently missed              | Recall for that category                     |
| Class distribution is highly imbalanced               | Per-class precision/recall/F1, macro metrics |
| Need reproducible comparison across releases          | Versioned offline evaluation dataset         |
| Need semantic judgments                               | LLM-as-a-judge                               |
| Need exact numeric validation                         | Deterministic code scorer                    |
| Need domain expert correctness                        | Human-reviewed expectations                  |
| Need to investigate one failed RAG response           | MLflow trace                                 |
| Need judge access to retrieved context                | Proper `RETRIEVER` span                      |
| Need to monitor live quality changes                  | Production monitoring scorers and metrics    |
| New release improves average but fails critical cases | Block or investigate the release             |
| Need to measure uncertainty of a small improvement    | Paired analysis and confidence intervals     |

## **68. High-value exam traps**

**Trap 1 — Precision\@K and Recall\@K measure the same thing.** Incorrect. Precision examines the retrieved set; recall examines coverage of all relevant evidence.

**Trap 2 — High Recall\@K guarantees the answer is correct.** Incorrect. Generation can still fail.

**Trap 3 — MRR measures whether every needed document is retrieved.** Incorrect. It considers the rank of the first relevant result.

**Trap 4 — NDCG is just another name for precision.** Incorrect. It evaluates graded relevance and ranking position.

**Trap 5 — Groundedness is equivalent to real-world truth.** Incorrect. An obsolete source can support an outdated answer.

**Trap 6 — Correctness requires exact string matching.** Incorrect. Semantic equivalence may be appropriate.

**Trap 7 — A relevant answer must be complete.** Incorrect. It can address the topic while omitting mandatory facts.

**Trap 8 — Classification accuracy is enough for rare high-impact labels.** Incorrect. Per-class recall and precision matter.

**Trap 9 — A model judge is always more reliable than deterministic code.** Incorrect. Use code for exact verifiable requirements.

**Trap 10 — LLM judges never need reference answers.** Incorrect. Scorers such as `Correctness` require expectations.

**Trap 11 — RetrievalGroundedness and RetrievalSufficiency are identical.** Incorrect. One assesses support for the output; the other assesses whether context contains required information.

**Trap 12 — A RAG judge can inspect retrieved evidence without any retrieval instrumentation.** Incorrect for the documented MLflow built-in retrieval judges; appropriate `RETRIEVER` traces are required.

**Trap 13 — An offline evaluation dataset must contain real customer data.** Incorrect. Synthetic and reviewed cases can provide strong coverage.

**Trap 14 — A two-point aggregate improvement guarantees the new release is better.** Incorrect. Sampling uncertainty and severe regressions matter.

**Trap 15 — MLflow quality scores are authorization controls.** Incorrect. Evaluation and enforcement are separate.

**Trap 16 — Production monitoring replaces pre-release testing.** Incorrect. Both are necessary.

**Trap 17 — A single overall quality score is sufficient for banking.** Incorrect. High-impact categories, safety, permissions and business invariants need independent assessment.

# **Part XVI — Official Documentation**

[Official Generative AI Engineer Associate Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Evaluation and Monitoring certification objectives

[Databricks — Evaluate and Improve GenAI Applications](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/?utm_source=chatgpt.com)Scorers, trace evaluation and iterative improvement

[Build MLflow Evaluation Datasets](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/build-eval-dataset?utm_source=chatgpt.com)Managed Unity Catalog datasets, traces and synthetic cases

[MLflow Evaluation Dataset Schema](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/eval-datasets?utm_source=chatgpt.com)Inputs, expectations, expected facts and lineage metadata

[Built-in LLM Judges](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/judges?utm_source=chatgpt.com)Correctness, relevance, groundedness, sufficiency, safety and tool metrics

[MLflow RAG Evaluation Judges](https://mlflow.org/docs/latest/genai/eval-monitor/scorers/llm-judge/rag/?utm_source=chatgpt.com)Retrieval relevance, groundedness, sufficiency and tracing requirements

[Code-Based Scorer Reference](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/custom-scorer-reference?utm_source=chatgpt.com)`@scorer`, input parameters, outputs and custom feedback

[Tutorial: Evaluate and Improve an Agent](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/evaluate-app?utm_source=chatgpt.com)Versioned datasets, evaluation runs, comparison and improvement cycle

## **69. Lesson 6.1 — Key takeaways**

1. **Evaluation begins with a clearly defined requirement, not with a convenient metric.**
2. Retrieval, context assembly, generation, tool execution and full application behavior require different measurements.
3. Precision\@K measures retrieved-result relevance; Recall\@K measures coverage of relevant evidence.
4. MRR measures the first relevant result's rank; NDCG measures graded ranking quality.
5. Correctness, groundedness, relevance, completeness and safety are distinct dimensions.
6. Groundedness does not establish source truth or applicability.
7. Classification accuracy can hide failure on rare critical classes.
8. Strong evaluation datasets include reviewed expectations, edge cases, high-impact cohorts and historical failures.
9. MLflow evaluation datasets can be governed and versioned in Unity Catalog.
10. Code-based scorers are preferable for exact, deterministic requirements.
11. LLM judges are useful for semantic assessment but require calibration and appropriate evidence.
12. MLflow's retrieval judges require correctly instrumented retrieval traces.
13. Human review remains important for domain-specific and high-impact judgments.
14. Paired comparisons and statistical uncertainty improve release analysis.
15. Production monitoring should feed reviewed failures back into regression datasets.
16. **A release should be judged by its behavior on the requirements that matter, not only by its average benchmark score.**
