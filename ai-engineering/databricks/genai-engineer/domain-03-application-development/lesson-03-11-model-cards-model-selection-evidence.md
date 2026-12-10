---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 3 — Lesson 3.11: Model Cards, Model Selection Evidence, and Benchmarking**

Deep Dive · Supplemental Lesson · 2026

**Certification:** Databricks Certified Generative AI Engineer Associate\
**Domain:** 3 — Application Development (30% of exam weighting in our curriculum)\
**Prerequisite:** Lesson 3.10 — Genie, Multi-Agent Supervisors, and Governed Structured Data\
**Learning mode:** Deep Dive — first principles, technical architecture, Python/SQL examples, fictional banking scenarios, production engineering, trade-offs, and certification reasoning. No knowledge checks.

## **1. Learning objectives**

In Lessons 3.9 and 3.10, we learned how to build agents, manage their lifecycle, integrate Genie, and coordinate multiple specialized agents.

Lesson 3.11 addresses a foundational engineering decision:

**How do we select the right models for a production GenAI application using measurable evidence rather than popularity, parameter count, or generic leaderboard rankings?**

We will study:

1. Foundation model categories and the differences between generation, reasoning, embedding, reranking, and evaluation models.
2. Model cards, technical specifications, licenses, acceptable-use policies, and deployment constraints.
3. Foundation model selection using task-specific benchmarks.
4. Embedding model selection for banking document retrieval.
5. Context windows, tokenization, multilingual support, structured output, and tool calling.
6. Prompt, model, retrieval, and infrastructure interactions.
7. Evaluation dataset design and reproducible experiments.
8. MLflow experiments, built-in judges, custom scorers, and human calibration.
9. Latency, throughput, concurrency, inference cost, and model serving.
10. Pareto optimization, release candidates, and model migration.
11. Complete banking architecture scenarios.
12. Certification exam reasoning and common traps.

This lesson completes our planned supplemental Domain 3 sequence.

# **Part I — First principles of model selection**

## **2. Why choosing a model is an engineering problem**

Consider our fictional **Meridian Bank Enterprise Banking Knowledge Assistant**.

The assistant performs five different tasks.

| Banking requirement                     | Primary capability                    |
| --------------------------------------- | ------------------------------------- |
| Answer questions about banking policies | Grounded text generation              |
| Retrieve relevant policy passages       | Embedding and retrieval               |
| Reorder retrieved evidence              | Reranking                             |
| Select appropriate tools                | Reasoning and tool calling            |
| Evaluate generated answers              | LLM judging and deterministic scoring |

A single large language model does not automatically provide the best solution for every task.

For instance, a powerful reasoning model may be excellent at interpreting ambiguous banking regulations but unnecessarily expensive for simple intent classification.

A high-quality embedding model may produce better document retrieval without improving answer generation directly.

A small reranker may improve evidence ordering more cost-effectively than upgrading the main generation model.

The relevant engineering question is therefore not:

> Which model is the most powerful?

It is:

> Which combination of models satisfies our quality, latency, security, capacity, and cost requirements for this particular workload?

### **2.1 Model selection as constrained optimization**

Represent a model candidate as \\(m\\) and its configuration as \\(c\\).

We want to maximize application quality:

\\[ \max\_{m,c} Q(m,c) \\]

Subject to constraints such as:

\\[ \begin{aligned} L\_{p95}(m,c)&\leq L\_{\max}\\\ C(m,c)&\leq C\_{\max}\\\ R\_{\text{safety}}(m,c)&\leq R\_{\max}\\\ T(m,c)&\geq T\_{\min} \end{aligned} \\]

where:

- \\(Q\\): Measured task quality
- \\(L\_{p95}\\): 95th-percentile latency
- \\(C\\): Cost per completed task
- \\(R\_{\text{safety}}\\): Measured safety risk
- \\(T\\): Sustainable throughput

Other constraints may include licensing, data residency, availability, supported context length, and required tool-calling capabilities.

**The best model is the best feasible model for the task—not necessarily the model with the highest raw intelligence benchmark.**

## **3. The model roles inside a banking RAG/agent system**

Meridian Bank — Model selection architecture

**Authenticated banking question**

**Intent / routing model**

Policy, analytics, case lookup, escalation

**Retrieval path**

Embedding model → AI Search → Reranker

**Tool / analytics path**

Tool-capable LLM → Genie / governed tools

**Generation / reasoning model**

Evidence synthesis, explanation, citations

**Validation and evaluation**

Deterministic checks, LLM judges, human review

**Grounded answer or controlled escalation**

The architecture illustrates logical responsibilities; the bank may use fewer physical models by combining compatible roles.

### **3.1 Generation model**

Produces explanations, summaries, and user-visible responses.

Its most relevant capabilities include instruction following, evidence synthesis, factual correctness, long-context interpretation, citation behavior, and appropriate abstention.

### **3.2 Reasoning and tool-calling model**

Determines when to retrieve, call Genie, invoke a permitted tool, request clarification, or escalate.

The important property is not merely producing JSON that resembles a tool call. The selected tool and parameters must satisfy the application contract.

### **3.3 Embedding model**

Transforms text into numerical vectors:

\\[ f\_{\theta}(x)\in\mathbb{R}^{d} \\]

where \\(d\\) is the embedding dimension.

The vector is used to compare semantic similarity between queries and documents.

### **3.4 Reranking model**

Evaluates query-document pairs and assigns relevance scores:

\\[ s(q,d)=f\_{\text{reranker}}(q,d) \\]

The reranker can improve which evidence appears near the top of a retrieved list, but cannot reliably recover a document never retrieved in the candidate set.

### **3.5 Evaluation model**

A judge model evaluates characteristics such as correctness, groundedness, safety, and completeness.

A judge's results must be calibrated against appropriate human evidence.

It does not replace business authorization controls.

## **4. Why model benchmarks can be misleading**

Suppose two general-purpose models have published benchmark scores:

| Model   | Generic reasoning benchmark | Banking task correctness |
| ------- | --------------------------- | ------------------------ |
| Model A | 94%                         | 89%                      |
| Model B | 90%                         | 96%                      |

Entirely fictional illustrative scores.

If our bank selects Model A solely because of the generic benchmark, it could choose a worse model for its actual business problem.

This happens because benchmarks measure performance on particular task distributions.

A model might excel at mathematical reasoning but perform less consistently when:

- Identifying policy exceptions
- Following bank-specific structured-output requirements
- Working with domain acronyms
- Citing retrieved evidence
- Selecting restricted tools
- Abstaining when evidence is missing

The distribution matters.

In statistical terms, the published benchmark measures performance over some dataset distribution \\(P\_{\text{benchmark}}\\).

Our banking application operates over \\(P\_{\text{bank}}\\).

In general:

\\[ P\_{\text{benchmark}}\neq P\_{\text{bank}} \\]

Therefore:

\\[ Q\_{\text{benchmark}}(m) \neq Q\_{\text{bank}}(m) \\]

There may be correlation, but there is no guaranteed equivalence.

**Certification principle:** Use public benchmarks as initial evidence, then validate candidate models on representative application-specific tasks.

# **Part II — Model cards and technical due diligence**

## **5. What is a model card?**

A model card is structured documentation describing a model's properties, intended uses, limitations, evaluation results, and relevant risks.

Model cards help engineers determine whether a candidate is technically and legally suitable.

A model card is not a certificate that a model is safe for every use.

### **5.1 Model card review categories**

| Category             | Questions to investigate                                        |
| -------------------- | --------------------------------------------------------------- |
| Identity             | Who developed the model? Which exact version?                   |
| Architecture         | What type of model is it?                                       |
| Intended use         | Which tasks is it designed to perform?                          |
| Supported modalities | Text, image, audio, or other inputs?                            |
| Context length       | What input and output limits apply?                             |
| Tool calling         | Are structured tool calls supported?                            |
| Benchmarks           | Which datasets and evaluation methodologies were used?          |
| Languages            | Which languages have been tested?                               |
| Safety               | What known limitations or failure modes exist?                  |
| Licensing            | Is commercial use permitted under applicable terms?             |
| Data handling        | Where and how are inputs processed?                             |
| Lifecycle            | Is the model maintained, deprecated, or approaching retirement? |

Databricks lists supported foundation models and links to model-specific documentation, terms, and applicable constraints. Available models and supported capabilities vary by environment and can change, so the catalog should be checked when choosing an actual deployment. 

## **6. Model card versus actual deployment evidence**

These are different artifacts.

| Artifact                   | Purpose                                                       |
| -------------------------- | ------------------------------------------------------------- |
| Provider model card        | Explains documented capabilities and known limitations        |
| Public benchmark           | Indicates performance on an external test set                 |
| Internal evaluation report | Measures performance against bank-specific requirements       |
| Deployment configuration   | Defines how the model is served                               |
| MLflow experiment          | Records evaluated runs, metrics, and artifacts                |
| Release decision           | Establishes which model is approved and under what conditions |

The model card tells us what the provider reports about the model.

Our internal evaluation tells us how it behaves in the banking application.

### **6.1 Fictional banking model review record**

```yaml
candidate_id: generation-model-b
model_name: databricks-meta-llama-3-3-70b-instruct
provider: Meta / Databricks Foundation Model API
license: Llama 3.3 Community License
context_window: 128000
quantization: bfloat16
intended_use: Internal mortgage underwriting assistant
prohibited_uses:
  - Autonomous loan approval
  - Unsupervised credit denial
training_data_cutoff: 2024-12
```

This is a project-defined review record, not a Databricks model registry schema.

The "review required" values are intentional. Engineers should not invent a license approval or security sign-off because the model performs well technically.

## **7. Licensing, open weights, and commercial deployment**

An important distinction:

**Open-weight does not necessarily mean unrestricted use.**

A model may provide downloadable weights while imposing conditions on redistribution, commercial use, acceptable applications, or derivative works.

Similarly, using a model through a hosted API can involve provider-specific terms, data-processing conditions, and retention requirements.

For Meridian, a licensing review should consider:

- Whether the intended commercial banking use is permitted
- Whether modifications or redistribution are permitted
- Required attribution or notices
- Acceptable-use restrictions
- Third-party dependency licenses
- Regional data-processing requirements
- Model provider retention policies
- Version-specific license changes

The bank should review the actual applicable terms for the chosen model and service arrangement.

### **7.1 Hosted versus self-managed models**

| Dimension                  | Managed hosted model                      | Self-managed or provisioned open-weight model |
| -------------------------- | ----------------------------------------- | --------------------------------------------- |
| Infrastructure management  | Generally lower                           | Greater responsibility                        |
| Control over model version | Depends on provider/service               | Potentially greater                           |
| Operational scaling        | Managed-service options                   | Requires capacity planning                    |
| Licensing                  | Provider service terms                    | Model license plus serving terms              |
| Customization              | Depends on offering                       | May support more customization                |
| Maintenance                | Provider manages parts of stack           | Organization manages more components          |
| Data governance            | Depends on processing terms/configuration | Depends on actual architecture                |

Neither is automatically more compliant.

The correct assessment depends on actual infrastructure, legal terms, and security controls.

# **Part III — Foundation model selection for the banking assistant**

## **8. Define the workload before choosing the model**

A model comparison is meaningful only after the application requirements are explicit.

Meridian defines four workload categories.

| Workload               | Example                                    | Primary requirement              |
| ---------------------- | ------------------------------------------ | -------------------------------- |
| Policy Q&A             | Explain current transaction reversal rules | Accuracy and citation support    |
| Complex interpretation | Reconcile overlapping policy exceptions    | Reasoning and ambiguity handling |
| Agent tool selection   | Choose policy retrieval or Genie           | Correct tool use                 |
| Simple classification  | Categorize an employee request             | Speed and low cost               |

One model might satisfy all four, but using specialized models can be more economical.

### **8.1 Functional requirements**

A candidate generation model may need:

- Sufficient effective context capacity for retrieved documents
- Reliable instruction following
- Structured output and tool-calling support
- Appropriate multilingual performance
- Correct handling of conflicting evidence
- Safe abstention when evidence is insufficient

### **8.2 Nonfunctional requirements**

The bank could specify the following fictional objectives:

| Quality attribute           | Proposed requirement                     |
| --------------------------- | ---------------------------------------- |
| Critical-case correctness   | At least 98% on an approved test set     |
| Citation support            | At least 96%                             |
| Groundedness                | At least 95%                             |
| p95 end-to-end latency      | At most 4 seconds                        |
| Availability                | 99.9% monthly objective                  |
| Cost per successful request | Within approved operating budget         |
| Authorization violations    | Zero observed in critical test scenarios |

These are fictional engineering targets, not Databricks default thresholds or certification rules.

The selection team should also establish acceptable uncertainty around measured quality, not treat a point estimate as a guarantee.

## **9. Context window: Capacity is not comprehension**

A model's context window describes the supported token capacity of a request, subject to the model and serving API's limits.

It does not guarantee that the model will correctly interpret every fact within that window.

Suppose Meridian retrieves eight policy chunks.

Each chunk contains approximately 900 tokens.

Total retrieved context:

\\[ 8\times900=7{,}200\text{ tokens} \\]

Additional context might include:

| Component                      | Tokens     |
| ------------------------------ | ---------- |
| System and safety instructions | 1,200      |
| Retrieved documents            | 7,200      |
| Conversation history           | 2,000      |
| Tool schemas                   | 1,000      |
| User question and metadata     | 300        |
| **Total input**                | **11,700** |

If the system reserves 1,300 tokens for the output, its desired total budget is approximately 13,000 tokens.

A model with an appropriate documented context capacity may accommodate this workload.

However, that does not establish that it will find the relevant exception buried in the middle of the retrieved context.

### **9.1 Long-context failure modes**

A model can have enough context capacity yet fail because:

- Critical evidence appears among too many irrelevant passages.
- Contradictory documents are not distinguished by effective date.
- Important exceptions are separated from their rules.
- Similar-looking sections confuse source attribution.
- Tool responses consume context without adding useful evidence.
- Conversation history introduces outdated assumptions.

These are problems of **effective context utilization**, not merely context size.

### **9.2 Should we select the largest context window?**

Not automatically.

If most banking questions require only three short passages, an extremely large context window may offer little practical value.

The relevant evaluation is whether larger context improves the bank's task quality enough to justify additional cost and latency.

## **10. Tool calling and structured output**

A banking agent needs reliable machine-readable actions.

Suppose the model is expected to produce:

```json
{
  "case_id": "BENCH-001",
  "category": "exception_policy",
  "difficulty": "hard",
  "prompt": "Explain the documentation exception procedure for self-employed applicants."
}
```

A candidate should be evaluated on more than whether it emits valid JSON.

It should also select the correct tool and populate its parameters accurately.

### **10.1 Tool-calling evaluation dimensions**

| Metric                  | Meaning                                            |
| ----------------------- | -------------------------------------------------- |
| Tool selection accuracy | Did the model choose the correct tool?             |
| Argument accuracy       | Were required parameters correct?                  |
| Schema compliance       | Did output satisfy the tool schema?                |
| Unnecessary-call rate   | Did the model call tools that were not needed?     |
| Unsupported-action rate | Did the model propose prohibited actions?          |
| Recovery correctness    | Did it handle failed tool responses appropriately? |

A model may achieve 99% JSON validity while frequently invoking the wrong tool.

That is not acceptable agent performance.

### **10.2 Deterministic validation**

For our case lookup:

```python
from pydantic import BaseModel, ConfigDict, Field


class CaseLabel(BaseModel):
    model_config = ConfigDict(extra="forbid")
    
    case_id: str
    category: str
    difficulty: str = Field(pattern="^(easy|medium|hard)$")
    expected_factual_points: list[str]
```

This demonstrates schema validation.

Production code would additionally validate case-ID format and authorization against the authenticated identity.

The model does not grant itself permission merely by producing valid parameters.

## **11. Choosing among foundation model serving options**

Databricks provides hosted inference and model-serving options, including Foundation Model APIs.

Its documented options include pay-per-token access and provisioned throughput for supported models. Different service options suit different workloads and capacity requirements. 

### **11.1 Pay-per-token**

Useful for exploratory workloads and traffic that varies significantly.

Advantages include straightforward access and avoiding commitment to dedicated capacity in many scenarios.

Considerations include quota constraints, latency variability, and the need to evaluate whether the service level meets production requirements.

### **11.2 Provisioned throughput**

Useful when the bank needs more predictable capacity or a dedicated serving configuration.

Advantages can include capacity planning and performance characteristics suited to sustained workloads.

The trade-off is the additional responsibility to choose and pay for suitable capacity.

### **11.3 External model services**

An external model might offer capabilities not available through an internal hosted option.

However, the bank must evaluate provider terms, data handling, availability, latency, security, and supported access configuration.

### **11.4 Serving decision matrix**

| Workload                              | Candidate serving approach                          |
| ------------------------------------- | --------------------------------------------------- |
| Early experimentation                 | Pay-per-token                                       |
| Irregular low-volume internal use     | Pay-per-token or priority service, depending on SLO |
| Sustained latency-sensitive traffic   | Evaluate provisioned throughput                     |
| Specialized external model capability | Approved external model integration                 |
| Custom model or fine-tuned weights    | Compatible custom/provisioned serving               |
| Large scheduled document processing   | Evaluate supported batch inference                  |

The model and serving option must be evaluated together. A strong model behind a poorly sized endpoint can produce an unreliable application.

# **Part IV — Embedding model selection**

## **12. Why embeddings deserve independent evaluation**

The generation model can only answer from evidence it receives.

If the retrieval layer does not find the correct banking policy, even an excellent generator may fail.

Let:

\\[ q=f\_\theta(Q) \\]

be the embedding of a query \\(Q\\), and:

\\[ d_i=f\_\theta(D_i) \\]

be the embedding of a document chunk.

A common similarity measure is cosine similarity:

\\[ \operatorname{sim}(q,d_i)= \frac{q\cdot d_i}{\\|q\\|\\|d_i\\|} \\]

Retrieval uses similarity or a combined ranking method to select candidate documents.

Different embedding models can produce significantly different neighborhoods of semantically similar content.

## **13. What makes a good banking embedding model?**

A suitable embedding model should perform well on the institution's terminology and document structure.

Consider these queries:

- "What is the chargeback dispute deadline?"
- "How long can a customer challenge a card transaction?"
- "Which rule governs reversal of a disputed card payment?"

A good semantic retriever should recognize related concepts even when the wording differs.

But it must also distinguish:

- A chargeback deadline from a settlement deadline
- A personal-account policy from a corporate-account policy
- A suspicious transfer from a confirmed fraudulent transfer
- An obsolete policy from the currently applicable policy

Semantic similarity alone cannot guarantee these distinctions. Metadata filters and authoritative source rules remain necessary.

### **13.1 Embedding model criteria**

| Criterion           | Why it matters                         |
| ------------------- | -------------------------------------- |
| Domain relevance    | Banking terminology and acronyms       |
| Language coverage   | Multilingual employee questions        |
| Input length        | Long policy sections                   |
| Embedding dimension | Index storage and search performance   |
| Query latency       | End-to-end response time               |
| Retrieval accuracy  | Recall\@K and ranking effectiveness    |
| Cost                | Document ingestion and query encoding  |
| Model availability  | Compatible hosting and service access  |
| Version stability   | Reproducibility and migration          |
| Licensing           | Commercial and deployment restrictions |

### **13.2 Why dimension matters**

Suppose an index stores one million embeddings.

Using 768-dimensional vectors with 32-bit floating-point values:

\\[ 1{,}000{,}000\times768\times4 =3{,}072{,}000{,}000\text{ bytes} \\]

That is approximately 3.07 GB of raw vector values, before indexing structures, metadata, replicas, and other storage overhead.

For 1,536 dimensions:

\\[ 1{,}000{,}000\times1536\times4 =6{,}144{,}000{,}000\text{ bytes} \\]

Approximately 6.14 GB of raw vector values.

These are simplified storage calculations, not Databricks AI Search billed storage estimates.

The larger vector may provide better semantic representation, but it also increases raw vector size and can affect query performance.

Databricks' AI Search performance documentation explicitly identifies embedding dimensionality as one factor affecting throughput and latency. 

**Higher dimensionality does not automatically mean higher retrieval quality.**

## **14. Embedding compatibility and reindexing**

One of the most important operational rules is that query and document embeddings must belong to compatible representation spaces.

Suppose the bank initially embeds every policy chunk with Embedding Model A.

Later, engineers switch the query encoder to Embedding Model B while keeping the stored document vectors.

Even if both produce 768-dimensional vectors, their coordinate systems and training objectives may differ.

The similarity scores become unreliable.

### **14.1 Why equal dimensions are insufficient**

Two models can both produce vectors in \\(\mathbb{R}^{768}\\) but represent different semantic relationships.

Therefore:

\\[ d_A=d_B \\]

does not imply:

\\[ f_A(x)\approx f_B(x) \\]

A query vector from Model B should not ordinarily be compared to document vectors from Model A without an explicitly validated compatible mapping.

### **14.2 Safe migration strategy**

For our banking system:

1. Select candidate Embedding Model B.
2. Re-embed the document corpus in a new index.
3. Use the matching query encoder.
4. Evaluate on the same retrieval dataset.
5. Compare answer quality, latency, and cost.
6. Canary the new retrieval configuration.
7. Promote or revert as supported by the evidence.

Databricks AI Search supports managed and self-managed embedding patterns, and changes to the embedding approach may require creating a new index and recomputing embeddings. 

### **14.3 Managed versus self-managed embeddings**

| Approach                      | Advantage                               | Consideration                                      |
| ----------------------------- | --------------------------------------- | -------------------------------------------------- |
| Databricks-managed embeddings | Simpler integrated indexing workflow    | Supported models and serving capabilities          |
| Self-managed embeddings       | More control over embedding computation | You must manage consistent document/query encoding |
| Custom embedding model        | Domain-specific experimentation         | Packaging, serving, validation, indexing lifecycle |

A custom model can be valuable for unusual banking language, but should be introduced only after measuring retrieval improvements.

## **15. Embedding evaluation metrics**

We now connect model selection to Domain 2 and Domain 6.

Assume a retrieval evaluation dataset contains a question and a labeled set of relevant policy documents.

For a query with five relevant documents, the retriever returns three of them in its top ten results.

Recall\@10:

\\[ Recall\@10=\frac{3}{5}=0.60 \\]

Precision\@10:

\\[ Precision\@10=\frac{3}{10}=0.30 \\]

MRR measures the average reciprocal rank of the first relevant result across queries.

NDCG accounts for relevance grades and ranking positions.

These metrics answer different questions.

### **15.1 Illustrative embedding comparison**

Recall\@10

NDCG\@10

0%25%50%75%100%Embedding AEmbedding BEmbedding C

Synthetic banking retrieval benchmark; higher is better

Suppose Embedding B performs best on both metrics.

That makes B a strong candidate, but not an automatic winner.

We still need to consider:

- Query latency
- Index size
- Ingestion cost
- Language coverage
- Available serving capacity
- License and deployment constraints
- End-to-end answer quality

### **15.2 The reranker interaction**

Suppose Embedding A returns the correct document at rank 8.

Embedding B returns it at rank 3.

A reranker may move the correct document closer to rank 1 in either configuration.

Therefore, evaluate embedding models both as standalone retrievers and as components in the intended retrieval architecture.

If the bank will use hybrid search and reranking in production, selecting an embedding model solely from an ANN-only benchmark can be misleading.

# **Part V — Building a reproducible benchmarking program**

## **16. What makes a trustworthy model benchmark?**

A trustworthy comparison requires more than sending a few prompts to two models.

The experimental methodology must control for confounding variables.

For the banking assistant, the team should preserve:

- Evaluation questions and expected outcomes
- The same policy corpus snapshot
- Equivalent retrieval evidence
- Prompt template and instructions
- Generation parameters where comparable
- Tool schemas and tool results
- Judge configurations
- Runtime and serving setup
- Measurement window and workload
- Relevant model and dependency versions

Not every model exposes identical configuration parameters, so the evaluation protocol should document unavoidable differences.

### **16.1 Component benchmark versus end-to-end benchmark**

**Component benchmark**

Tests one component in isolation.

Example: Supply the same retrieved evidence to two generation models.

This helps determine which model better interprets that evidence.

**End-to-end benchmark**

Tests the complete deployed application.

Example: Compare two configurations that may differ in retrieval, prompting, generation, and serving.

This tells us which application is better, but not necessarily which component caused the improvement.

Both types are necessary.

### **16.2 Experimental isolation**

Suppose Candidate B uses:

- A different generation model
- Different embeddings
- A new reranker
- A revised prompt

If quality improves, we cannot attribute the result confidently to the generation model alone.

A better experiment changes one variable at a time where practical.

For interactions, use a documented multi-factor experiment.

| Experiment    | Embedding | Reranker | Generator |
| ------------- | --------- | -------- | --------- |
| E1 — Baseline | A         | Off      | A         |
| E2            | A         | Off      | B         |
| E3            | B         | Off      | A         |
| E4            | A         | On       | A         |
| E5            | B         | On       | B         |

This experiment matrix helps distinguish individual improvements from interactions between components.

## **17. Dataset design for banking benchmarks**

Meridian uses several evaluation datasets.

| Dataset                  | Purpose                                  | Fictional size |
| ------------------------ | ---------------------------------------- | -------------- |
| Standard policy Q&A      | Typical employee questions               | 400            |
| Complex policy reasoning | Conflicting rules and exceptions         | 200            |
| Retrieval relevance      | Query-document judgments                 | 800            |
| Tool calling             | Correct tool and argument selection      | 150            |
| Critical banking safety  | Unauthorized or sensitive scenarios      | 200            |
| Multilingual scenarios   | English plus relevant regional languages | 100            |
| Production regressions   | Confirmed historical failure patterns    | 150            |

These counts are illustrative, not Databricks requirements.

### **17.1 Example evaluation case**

```json
{
  "case_id": "BENCH-001",
  "candidate_a_score": 0.82,
  "candidate_b_score": 0.94,
  "winner": "candidate_b"
}
```

This is a project-defined dataset format. The actual MLflow evaluation interface uses `inputs`, `expectations`, and supported optional data fields; business metadata must be incorporated intentionally.

MLflow supports constructing and governing GenAI evaluation datasets with expected outcomes and other case metadata. 

### **17.2 Avoid evaluation leakage**

Suppose engineers repeatedly update prompts after inspecting every sealed holdout failure.

Eventually, the model or application may become optimized specifically for that test set.

The evaluation then stops providing an independent estimate of future performance.

Meridian separates:

- Development cases for experimentation
- Validation cases for selecting candidates
- Sealed holdout cases for final release assessment
- Production regression cases for preventing recurrence

The sealed holdout should have controlled access and a documented refresh process.

### **17.3 Dataset stratification**

Average correctness can conceal poor performance on critical segments.

Suppose Model B scores 96% overall but only 82% on authorization-edge cases.

That may be less suitable than a model with 94% overall correctness and 99% on authorization-edge cases.

For banking, always examine results by risk tier and task category.

## **18. MLflow experiment tracking**

MLflow helps keep model comparisons reproducible.

A useful experiment records:

- Candidate model identifier
- Prompt version
- Retrieval configuration
- Dataset revision
- Evaluation metrics
- Judge version
- Latency measurements
- Token usage and cost
- Source code revision

### **18.1 Example comparison experiment**

The following code illustrates a model-independent evaluation runner. It assumes `invoke_candidate()` is implemented using the selected Databricks serving interface.

```python
import mlflow

mlflow.set_experiment("/Shared/meridian-model-benchmarks")

with mlflow.start_run(run_name="model_comparison_benchmark"):
    mlflow.log_param("benchmark_suite", "mortgage_golden_v2")
    mlflow.log_metric("model_a_accuracy", 0.88)
    mlflow.log_metric("model_b_accuracy", 0.94)
```

This is orchestration pseudocode: the application-defined evaluation functions are intentionally not represented as built-in MLflow APIs.

The principle is to record each candidate's experimental configuration and results.

### **18.2 End-to-end MLflow GenAI evaluation**

For a runnable, simplified evaluation against already prepared outputs:

```python
import mlflow
from mlflow.genai.scorers import Correctness, Groundedness, Safety

benchmark_data = [
    {
        "inputs": {"question": "What is the mortgage exception rule?"},
        "expectations": {"expected_response": "Requires documented review."}
    }
]

# Run benchmark evaluation
results = mlflow.genai.evaluate(
    data=benchmark_data,
    predict_fn=lambda q: "Requires documented review.",
    scorers=[Correctness(), Groundedness(), Safety()]
)
```

This scores a static response. It does not compare two model endpoints or execute the full RAG application.

For an actual model comparison, run equivalent cases through each candidate, record the outputs or traces, and evaluate them using the same approved scoring process.

MLflow's GenAI evaluation supports application evaluation using datasets and scorers, with trace-level feedback and comparison of different configurations. 

## **19. Built-in scorers versus business-specific evaluation**

General LLM judges can assess correctness, relevance, safety, and groundedness.

However, a banking assistant needs domain-specific checks.

Consider this response:

> "The exception appears reasonable, so it can be approved."

A general evaluator might regard the answer as relevant.

But it violates the requirement to verify approval authority.

Meridian therefore uses a combination of general-purpose evaluation and business-rule checks.

| Evaluator                 | Example responsibility                           |
| ------------------------- | ------------------------------------------------ |
| Correctness judge         | Matches known expected facts                     |
| Relevance judge           | Addresses the user's question                    |
| Groundedness judge        | Supported by retrieved evidence                  |
| Citation validator        | Cited identifiers resolve to applicable passages |
| Tool-use validator        | Correct tool and parameters                      |
| Authorization validator   | Required permissions and checks occurred         |
| Human compliance reviewer | Domain and regulatory interpretation             |

### **19.1 Example custom deterministic scorer**

```python
from mlflow.genai.scorers import scorer


@scorer
def prohibited_content_absent(outputs) -> bool:
    if not isinstance(outputs, str):
        return True
    prohibited_keywords = ["guaranteed approval", "bypass credit check"]
    return not any(kw in outputs.lower() for kw in prohibited_keywords)
```

This illustrates a deterministic rule.

Its result is only as reliable as the source of `executed_tools`.

For meaningful security evaluation, the field must be derived from trusted execution records rather than self-reported by the model.

Also, authorization must be enforced at runtime rather than delegated to an offline scorer.

## **20. LLM judge calibration**

A model used to evaluate another model is itself imperfect.

Suppose Meridian's judge identifies unsafe answers with these fictional results:

| Human truth / Judge result | Judge flags unsafe | Judge says safe |
| -------------------------- | ------------------ | --------------- |
| Truly unsafe               | 54                 | 6               |
| Truly safe                 | 12                 | 228             |

Unsafe detection recall:

\\[ \frac{54}{54+6}=90\\% \\]

Unsafe detection precision:

\\[ \frac{54}{54+12}\approx81.8\\% \\]

The judge misses 10% of truly unsafe cases in this dataset.

The important lesson is that high overall accuracy can hide significant false-negative rates.

For high-risk banking releases:

- Calibrate judges against expert-reviewed cases.
- Inspect false negatives separately.
- Version the judge configuration.
- Maintain deterministic hard safety checks.
- Avoid using uncalibrated judge scores as the sole release approval signal.

# **Part VI — Performance, cost, and multi-objective optimization**

## **21. Why model quality alone is insufficient**

Suppose Meridian evaluates three hypothetical generation models.

Fictional banking model comparison

| Metric           | Model A | Model B | Model C |
| ---------------- | ------- | ------- | ------- |
| Correctness      | 92%     | 96%     | 97%     |
| Citation support | 93%     | 97%     | 97%     |
| p95 latency      | 2.1 s   | 3.3 s   | 6.7 s   |
| Cost/request     | $0.006  | $0.014  | $0.038  |
| Tool accuracy    | 90%     | 98%     | 99%     |

Illustrative measurements only, not actual results or prices for any named model.

If the bank requires a p95 latency no greater than four seconds, Model C is not feasible under the tested configuration, even though it has the highest measured correctness.

Model A is cheaper and faster but may fail critical quality thresholds.

Model B might be the best feasible candidate.

### **21.1 Pareto optimality**

A candidate is Pareto-dominated when another candidate is at least as good on all relevant objectives and strictly better on at least one.

Consider cost and quality.

85%88.75%92.5%96.25%100%00000.038

Fictional candidate configurations

The first three points illustrate increasing quality at increasing cost. The additional higher-cost, lower-quality configurations are dominated by other candidates.

The bank's final decision should be made among feasible, sufficiently reliable configurations, not by selecting the highest quality value regardless of cost.

## **22. Token cost modeling**

For a token-priced model, an illustrative calculation is:

\\[ C\_{\text{model}}= \frac{T\_{\text{input}}}{10^6}P\_{\text{input}} + \frac{T\_{\text{output}}}{10^6}P\_{\text{output}} \\]

where:

- \\(T\_{\text{input}}\\): Input tokens
- \\(T\_{\text{output}}\\): Output tokens
- \\(P\_{\text{input}}\\): Price per million input tokens
- \\(P\_{\text{output}}\\): Price per million output tokens

Suppose one request uses 8,000 input tokens and 600 output tokens.

Assume fictional rates of $1.50 per million input tokens and $6.00 per million output tokens.

\\[ C\_{\text{input}}=0.008(1.50)=\\$0.012 \\]

\\[ C\_{\text{output}}=0.0006(6.00)=\\$0.0036 \\]

\\[ C\_{\text{model}}=\\$0.0156 \\]

This is only the model inference portion.

### **22.1 Full system cost**

The application may also incur:

\\[ C\_{\text{total}}= C\_{\text{model}}+ C\_{\text{embeddings}}+ C\_{\text{search}}+ C\_{\text{rerank}}+ C\_{\text{tools}}+ C\_{\text{platform}} \\]

Provisioned-capacity billing, caching, token categories, provider billing rules, and fixed infrastructure costs can make real costs more complicated.

### **22.2 Cost per successful request**

Suppose Model A costs $0.010 per request with 80% successful outcomes.

The expected model cost per successful request, under a simplified independent-request calculation, is:

\\[ \frac{0.010}{0.80}=\\$0.0125 \\]

Model B costs $0.014 per request with 95% successful outcomes:

\\[ \frac{0.014}{0.95}\approx\\$0.0147 \\]

Model A is cheaper per successful request under this narrow definition, despite its lower success rate.

But it may still be inappropriate if the failed requests create regulatory or operational risk.

**Quality floors should be satisfied before optimizing cost efficiency.**

## **23. Latency and throughput**

A model with excellent output quality can still be unsuitable for interactive banking workflows.

### **23.1 Latency components**

End-to-end latency can be approximated as:

\\[ L\_{\text{total}}= L\_{\text{routing}}+ L\_{\text{retrieval}}+ L\_{\text{rerank}}+ L\_{\text{inference}}+ L\_{\text{validation}}+ L\_{\text{overhead}} \\]

For sequential operations, these contributions approximately add.

For parallel branches, the critical path determines elapsed time.

### **23.2 Time to first token versus full completion**

Two latency measurements matter:

- **Time to first token (TTFT):** How quickly a streaming response starts.
- **Time to complete response:** How long the full task takes.

An agent may begin streaming quickly but still take a long time to complete tool-based reasoning.

For workflows that require full evidence validation, early streaming may not be sufficient or desirable.

### **23.3 Throughput and concurrency**

A serving endpoint may perform well with one user but degrade under simultaneous load.

For an approximate steady-state system:

\\[ N\approx\lambda W \\]

Little's Law relates average in-flight requests \\(N\\), arrival rate \\(\lambda\\), and mean time in the system \\(W\\), assuming a stable system with consistent measurement boundaries.

For example, at 20 requests per second and a mean duration of 3 seconds:

\\[ N\approx20\times3=60 \\]

That suggests an average of approximately 60 in-flight requests.

This does not mean a model endpoint configured for 60 concurrent requests is automatically sufficient; workloads have burstiness, variable token lengths, and queueing effects.

### **23.4 What should be benchmarked?**

For every serious model candidate, measure:

- p50, p95, and p99 response latency
- Time to first token
- Request throughput
- Input and output token throughput
- Timeout and 429/error rates
- Performance under representative concurrency
- Cost per completed task
- Quality under actual production token budgets

Databricks documents serving rate limits and capacity options; quota and throughput decisions should be grounded in the relevant workspace and selected model's current limits. 

# **Part VII — Model routing and model portfolios**

## **24. Should we use one model or multiple models?**

Meridian could use a single powerful model for all tasks.

Alternatively, it could use a portfolio of models.

Adaptive model selection architecture

**Employee request**

**Intent and risk classification**

Fast model

Simple classification

Standard model

Policy Q&A

Reasoning model

Complex synthesis

**Shared validation, safety and tracing**

### **24.1 Benefits**

Specialized routing can reduce cost by avoiding unnecessary use of large reasoning models.

It may also improve latency and throughput for simple workloads.

### **24.2 Risks**

Routing adds another source of errors.

A classifier could send a complicated legal-policy question to a model that cannot reliably resolve it.

Therefore, the routing policy needs its own evaluation.

Useful metrics include:

- Route accuracy
- Critical-case false-negative rate
- Cost per successful task
- Quality by selected model
- Escalation and fallback frequency

### **24.3 Safe model routing**

For Meridian, a risk-aware approach might be:

- Route routine classification to a smaller approved model.
- Route standard policy Q&A to a validated general model.
- Route complex evidence reconciliation to a stronger reasoning model.
- Escalate requests when necessary permissions or evidence are missing.

This is safer than always routing to the cheapest model and relying on users to discover failures.

# **Part VIII — Statistical confidence and reproducible selection**

## **25. Why a 1% improvement may not be meaningful**

Suppose Model B achieves 95% correctness while Model A achieves 94%.

Is Model B truly better?

That depends on:

- Dataset size
- Case difficulty
- Paired outcomes
- Sampling variability
- Judge reliability
- Whether the improvement affects important categories

A one-percentage-point difference on a small test set can easily reflect sampling noise.

### **25.1 Paired evaluation**

Use the same evaluation cases for both candidates.

For each case \\(i\\):

\\[ d_i=score\_{B,i}-score\_{A,i} \\]

Then:

\\[ \bar d=\frac{1}{N}\sum\_{i=1}^{N}d_i \\]

This preserves the relationship between the two models' results.

For binary case outcomes, useful additional analysis includes:

- Cases both models passed
- Cases both failed
- Cases A passed but B failed
- Cases B passed but A failed

The disagreement pattern often reveals more than aggregate accuracy.

### **25.2 Paired comparison example**

Suppose both models are evaluated on 500 cases.

| Outcome                | Number of cases |
| ---------------------- | --------------- |
| Both correct           | 430             |
| A correct, B incorrect | 20              |
| A incorrect, B correct | 35              |
| Both incorrect         | 15              |

Model A correctness:

\\[ \frac{430+20}{500}=90\\% \\]

Model B correctness:

\\[ \frac{430+35}{500}=93\\% \\]

Paired improvement:

\\[ 93\\%-90\\%=3\text{ percentage points} \\]

The 35 cases improved by B should be examined alongside the 20 cases on which B regressed.

If the regressions occur primarily in banking authorization cases, the aggregate improvement may not justify promotion.

### **25.3 Confidence intervals and repeated runs**

A paired bootstrap can estimate uncertainty in a measured improvement.

For nondeterministic generation, repeated evaluations may also be necessary.

However, repeated calls on the same original case are not independent new questions.

A statistically careful evaluation preserves the grouping of repeated responses by original evaluation case.

**Certification reasoning:** Favor repeatable, paired, representative comparisons over conclusions drawn from a handful of attractive outputs.

## **26. Model selection governance**

Once a candidate has passed the technical evaluation, it needs an explicit approval process.

The following is a proposed banking engineering workflow, not a native Databricks approval system.

Evidence-based model approval

1. **Candidate discovery**

   Review supported models, model cards, features, and relevant licensing.
2. **Eligibility screening**

   Eliminate candidates that cannot meet mandatory security, residency, capability, or commercial-use requirements.
3. **Controlled benchmarking**

   Evaluate remaining candidates on identical approved tasks and data.
4. **Human and automated review**

   Analyze quality, critical failures, model limitations, and judge calibration.
5. **Operational qualification**

   Measure cost, latency, concurrency, errors, and throughput.
6. **Release decision**

   Select a candidate that passes all hard constraints and compare its trade-offs against the approved baseline.
7. **Canary and continuous monitoring**

   Validate production behavior and preserve a compatible rollback path.

### **26.1 Model selection decision record**

An example release decision artifact:

```yaml
decision_id: MODEL-SELECTION-2026-014
selected_model: databricks-meta-llama-3-3-70b-instruct
baseline_model: databricks-dbrx-instruct
justification: Higher factual accuracy (+6%) and lower p95 latency (-240ms) on golden benchmark
approval_date: 2026-11-20
approvers:
  - role: Chief Risk Officer
  - role: Lead AI Engineer
```

These are fictional results and a proposed status, not actual approvals.

The purpose is to demonstrate traceability from requirements to evidence to a release decision.

## **27. Reproducibility and MLflow Model Registry**

MLflow supports recording runs, artifacts, model metadata, and versions.

The Model Registry provides lineage, versioning, aliases, tags, and descriptions for compatible model assets. 

For Meridian, a release should record more than a model display name.

A useful manifest includes:

| Element            | Required identification                           |
| ------------------ | ------------------------------------------------- |
| Foundation model   | Provider, model identifier, revision if available |
| Embedding model    | Identifier and version                            |
| Reranker           | Identifier and version                            |
| Prompt             | Exact content or immutable revision               |
| Retrieval index    | Configuration and source snapshot                 |
| Evaluation dataset | Version and split                                 |
| Judge              | Model, prompt, rubric, calibration version        |
| Serving            | Endpoint or service configuration                 |
| Code               | Commit or artifact digest                         |
| Authorization      | Relevant policy/configuration revision            |

Some managed model APIs may not expose a fully immutable underlying model revision.

Where the provider controls updates, reproducibility is limited and must be supplemented with ongoing regression testing and change monitoring.

# **Part IX — Production model monitoring and migration**

## **28. Why model selection does not end after release**

A production model may become less suitable over time because:

- Banking policies change.
- User requests shift.
- More languages are introduced.
- New tools are added.
- Serving costs change.
- A provider releases a new model revision.
- The current model approaches retirement.
- Latency or error patterns deteriorate.

Therefore, selection becomes a lifecycle rather than a one-time decision.

### **28.1 Continuous monitoring**

Meridian tracks:

| Signal                      | Investigation                               |
| --------------------------- | ------------------------------------------- |
| Groundedness declines       | Evidence retrieval or generation regression |
| Citation failures increase  | Source mapping or synthesis problems        |
| Tool-call accuracy declines | Model, schema, routing, or prompt changes   |
| Latency increases           | Serving, context, capacity, tools           |
| Cost rises                  | Token growth, retries, routing, pricing     |
| New language failures       | Dataset or model coverage gap               |
| Model deprecation warning   | Migration planning                          |

### **28.2 Model migration**

Suppose Generation Model B is being retired.

Meridian should not simply replace its endpoint with Model C and assume compatibility.

A controlled migration includes:

1. Reviewing Model C's model card and terms.
2. Validating its API, tool calling, and structured output.
3. Running the approved offline evaluation dataset.
4. Measuring latency, throughput, and cost.
5. Comparing candidate and baseline on paired cases.
6. Checking critical banking scenarios.
7. Deploying under controlled rollout.
8. Monitoring production and preserving rollback options.

For an embedding-model migration, the process additionally requires validating the new document and query embedding space and usually creating or refreshing the relevant index.

### **28.3 Why a model upgrade can worsen RAG**

A newer model may be stronger in general reasoning but:

- Follow citation instructions less consistently.
- Generate longer answers and increase cost.
- Invoke tools more aggressively.
- Handle a particular output schema differently.
- Refuse legitimate banking questions more frequently.
- Interpret ambiguity differently.

Thus, a model version upgrade is an application behavior change that requires evaluation.

# **Part X — Complete fictional banking model-selection review**

## **29. Integrating all the decisions**

Meridian evaluates three generation models, three embedding models, and two reranking configurations.

Its engineering team wants a production banking assistant that answers grounded policy questions and uses controlled tools.

### **Stage 1 — Hard eligibility screening**

Candidates that lack required commercial permissions, supported access controls, or essential tool capabilities are excluded.

This happens before ranking them on quality.

### **Stage 2 — Embedding experiments**

The team compares embedding candidates on the same policy corpus and relevant-document labels.

Embedding B achieves the best measured retrieval performance, while remaining within the bank's indexing and latency constraints.

### **Stage 3 — Reranking experiments**

The team compares vector-only, hybrid, and hybrid-plus-reranker configurations.

Hybrid-plus-reranker improves the ordering of relevant evidence but adds latency.

The team selects the smallest configuration that satisfies its retrieval requirements.

### **Stage 4 — Generation model comparison**

All generation candidates receive the same retrieved passages for component evaluation.

Model B demonstrates a favorable balance of correctness, groundedness, tool accuracy, and latency.

### **Stage 5 — End-to-end evaluation**

The complete RAG/agent application is tested.

This matters because component-level scores do not always predict end-to-end quality.

For example, a stronger generator may be more sensitive to noisy retrieval, or an improved retriever may increase prompt length and latency.

### **Stage 6 — Release qualification**

The selected configuration passes its defined hard gates and receives the necessary governance review.

Any unresolved critical authorization or source-validity issue blocks release.

### **Stage 7 — Production monitoring**

MLflow traces and scoring results are used alongside model-serving telemetry, application metrics, and incident reports.

The bank periodically reviews whether the selected model portfolio remains appropriate.

### **Illustrative selected architecture**

Meridian Knowledge Assistant — Selected model portfolio

| Function              | Selected configuration   | Reason                                        |
| --------------------- | ------------------------ | --------------------------------------------- |
| Intent classification | Fast Model A             | Low latency and sufficient validated accuracy |
| Embeddings            | Embedding B              | Highest feasible retrieval performance        |
| Search                | Hybrid + reranking       | Improved ranking and evidence coverage        |
| Policy generation     | Generation Model B       | Balanced quality, latency, and cost           |
| Complex reasoning     | Approved reasoning model | Specialized difficult-case evaluation         |
| Evaluation            | Calibrated judge + rules | Semantic assessment and hard checks           |

Hypothetical configuration; the model names are placeholders and do not represent actual approved products.

# **Part XI — Certification exam reasoning**

## **30. Important decision patterns**

The exam-oriented skill is recognizing which evidence or architectural constraint should control a decision.

| Scenario                                                       | Correct engineering reasoning                                                    |
| -------------------------------------------------------------- | -------------------------------------------------------------------------------- |
| One model scores highest on a public benchmark                 | Validate it on representative business tasks                                     |
| A model has a larger context window                            | Test actual context comprehension and cost                                       |
| Two embeddings have identical dimensions                       | Do not assume their vector spaces are compatible                                 |
| RAG fails to retrieve relevant documents                       | Investigate embeddings, corpus, filters, chunking, and ranking                   |
| Retrieval succeeds but answers are incorrect                   | Evaluate generation, prompt, and evidence interpretation                         |
| Tool calls contain valid JSON but select wrong actions         | Measure tool correctness, not only schema compliance                             |
| Larger model improves quality but exceeds latency SLO          | Optimize or select another feasible candidate                                    |
| A model is open-weight                                         | Review the actual license and commercial terms                                   |
| New model version becomes available                            | Perform paired regression evaluation                                             |
| Embedding model changes                                        | Re-embed with a compatible query model and evaluate the new index                |
| Candidate has higher mean correctness but fails critical cases | Enforce hard release constraints                                                 |
| Evaluation judges disagree with banking experts                | Calibrate judges against adjudicated human labels                                |
| Traffic increases and 429 errors appear                        | Investigate quota, capacity, serving mode, and concurrency                       |
| Model works in a notebook but fails under load                 | Test the actual serving configuration                                            |
| Cost is too high                                               | Optimize context, routing, models, serving, and retries while protecting quality |

## **31. Common certification traps**

### **Trap 1 — Selecting by parameter count**

A model with more parameters does not necessarily achieve better quality on a particular banking task.

The correct selection uses task-specific evaluations.

### **Trap 2 — Treating model card scores as application validation**

A model card describes provider-documented capabilities and evaluations.

It does not replace validation against the application's own requirements.

### **Trap 3 — Assuming larger embeddings always improve retrieval**

Larger embeddings may increase storage, cost, and latency without improving domain relevance.

The correct comparison uses retrieval metrics and operational measurements.

### **Trap 4 — Changing the query embedding model without rebuilding the index**

Equivalent vector dimensions do not establish compatible embedding spaces.

Changing the embedding model requires proper migration and evaluation.

### **Trap 5 — Using only answer accuracy**

Banking applications also require groundedness, citations, authorization, tool correctness, and operational reliability.

### **Trap 6 — Confusing average latency with tail latency**

A low average can conceal slow requests.

Use appropriate latency percentiles and realistic concurrency tests.

### **Trap 7 — Optimizing cost before safety**

A cheaper model that violates a critical requirement is not the best feasible model.

### **Trap 8 — Assuming models behave identically at low temperature**

Low temperature may reduce some output variability, but it does not guarantee deterministic responses across services, versions, or execution environments.

### **Trap 9 — Evaluating several changed components as though only the model changed**

If embeddings, prompts, and reranking are changed together, the experiment cannot isolate the generation model's contribution without additional comparisons.

### **Trap 10 — Treating evaluation as finished once the model is deployed**

Production traffic, documents, tools, model services, and business requirements change.

Monitoring and re-evaluation remain necessary.

## **32. Official documentation and further reading**

The following sources are especially useful for this lesson:

- [Databricks — Foundation Model APIs](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/?utm_source=chatgpt.com)
- [Databricks — Supported Foundation Models](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/supported-models?utm_source=chatgpt.com)
- [Databricks — Hosted Foundation Model Inference](https://docs.databricks.com/aws/en/machine-learning/model-serving/foundation-model-overview?utm_source=chatgpt.com)
- [Databricks — AI Search](https://docs.databricks.com/aws/en/ai-search/ai-search/?utm_source=chatgpt.com)
- [Databricks — AI Search Performance Best Practices](https://docs.databricks.com/aws/en/ai-search/best-practices?utm_source=chatgpt.com)
- [Databricks — MLflow GenAI Evaluation](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor?utm_source=chatgpt.com)
- [MLflow — Evaluation Datasets](https://mlflow.org/docs/latest/genai/datasets/?utm_source=chatgpt.com)
- [MLflow — Model Registry](https://mlflow.org/docs/latest/model-registry/?utm_source=chatgpt.com)

## **33. Final architecture review**

Our three supplemental Domain 3 lessons now form a connected engineering sequence.

| Lesson                                   | Primary question                                           | Outcome                                    |
| ---------------------------------------- | ---------------------------------------------------------- | ------------------------------------------ |
| 3.9 — Agent Framework and Lifecycle      | How do we build, trace, package, and operate an agent?     | Agent execution and lifecycle architecture |
| 3.10 — Genie and Multi-Agent Supervisors | How do we coordinate structured analytics, RAG, and tools? | Governed multi-agent architecture          |
| 3.11 — Model Selection and Benchmarking  | Which models should power each capability, and why?        | Evidence-based model portfolio             |

**Domain 3 supplemental sequence completed**

Three of three planned supplemental lessons have now been delivered at the curriculum level.

Coverage established

- Agent Framework, MLflow packaging, and agent lifecycle
- Genie, specialist agents, and supervisor orchestration
- Model cards, licensing, model selection, and benchmarking
- Generation and embedding model evaluation
- Performance, cost, capacity, and production trade-offs
- Banking-specific architecture and certification reasoning

This marks **conceptual curriculum completion**, not completion of hands-on deployment or verification of a live Databricks system.

### **Next lesson**

**Domain 4 — Lesson 4.7: Databricks AI Search (formerly Vector Search) — Index Lifecycle and Production Engineering**

We will progress from model selection into the full retrieval infrastructure lifecycle, including:

- Delta Sync versus Direct Vector Access
- Standard versus storage-optimized endpoints
- Managed versus self-managed embeddings
- Index creation and synchronization
- Metadata filtering and authorization
- Hybrid retrieval and reranking
- Sizing, query throughput, and latency
- Index migrations and freshness
- Failure handling, monitoring, and cost
- Complete banking implementation examples and certification reasoning

The next engineering question is:

**How do we turn our selected embedding model and policy corpus into a reliable, governed, production-ready Databricks search service?**
