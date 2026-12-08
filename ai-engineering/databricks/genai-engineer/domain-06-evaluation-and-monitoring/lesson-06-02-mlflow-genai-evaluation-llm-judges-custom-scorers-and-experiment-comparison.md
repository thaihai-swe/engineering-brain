---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Evaluation and Monitoring**

## **Lesson 6.2: MLflow GenAI Evaluation, LLM Judges, Custom Scorers, and Experiment Comparison**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

MLflow 3 · Unity Catalog datasets · Evaluation harness · Trace-based assessment · Custom judges · Human feedback · Release gates · Production monitoring · No knowledge checks

## **1. What we will accomplish**

In Lesson 6.1, we established the mathematical and conceptual foundations of evaluating GenAI applications.

We distinguished retrieval precision, recall and ranking quality from answer correctness, groundedness, completeness, relevance, safety and business-specific requirements.

Lesson 6.2 turns those ideas into a **repeatable Databricks evaluation workflow**.

We will use our fictional Enterprise Mortgage Policy Assistant to answer five practical questions:

1. How do we construct a versioned evaluation dataset that represents real banking requirements?
2. How does MLflow execute the application and capture evidence of its behavior?
3. Which built-in and custom scorers should evaluate each requirement?
4. How do we compare model, prompt and retrieval changes without hiding regressions?
5. How do we turn development evaluations into production monitoring and release decisions?

The central principle is:

**A useful evaluation system must connect every score to the exact application revision, evaluation case, observed execution and expectation that produced it.**

A dashboard showing “95% correctness” is not enough if we cannot explain which cases failed, why, and what changed.

All banking policy facts, test cases, thresholds, results and identifiers in this lesson are synthetic. The examples have not been executed in a live Databricks workspace.

# **Part I — MLflow 3 Evaluation Architecture**

```mermaid
flowchart TD
    subgraph INPUTS["Evaluation Inputs"]
        D["Evaluation Dataset<br/>(Golden Cases / UC Table)"]
        P["Predict Function / Endpoint<br/>(Local Chain or Model Serving)"]
        S["Scorer Registry<br/>(Built-in Judges + Custom Callbacks)"]
    end

    INPUTS --> ENGINE["mlflow.genai.evaluate() Engine"]

    subgraph OUTPUTS["Evaluation Artifacts & Results"]
        M["Run Metrics & Aggregate Pass Rates"]
        T["Traces & Span Timelines"]
        C["Per-Case Detailed Scorecards"]
        A["Registered Evaluation Artifacts"]
    end

    ENGINE --> OUTPUTS

    classDef in fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef eng fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef out fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    class D,P,S in;
    class ENGINE eng;
    class M,T,C,A out;
```

## **2. The six building blocks**

MLflow's GenAI evaluation framework consists of several connected concepts.

| Component           | Purpose                                | Banking example                    |
| ------------------- | -------------------------------------- | ---------------------------------- |
| Experiment          | Organizes traces, runs and assessments | `mortgage-rag-evaluation`          |
| Evaluation dataset  | Stores test inputs and expectations    | Reviewed exception questions       |
| Prediction function | Invokes the application under test     | Mortgage RAG adapter               |
| Trace               | Captures request execution             | Retrieval → LLM → validation       |
| Scorer              | Evaluates specific behavior            | Groundedness or exception coverage |
| Evaluation run      | Records a particular evaluation        | Candidate v8 on dataset v5         |

A managed evaluation dataset can reside in Unity Catalog, while the MLflow experiment stores the evaluation's trace and feedback evidence. 

## **3. End-to-end evaluation flow**

**Versioned evaluation dataset**

Inputs · Expected facts · Expected outcomes · Risk categories

**MLflow evaluation harness**

`mlflow.genai.evaluate()`

**Application under test**

Authorized retrieval · Context assembly · Model · Tools

**Captured traces and outputs**

Retrieved passages · Generated response · Tool calls

**Built-in judges**

Semantic quality

**Custom scorers**

Exact rules

**Human review**

Domain validity

**Evaluation run and feedback**

Aggregate metrics · Per-case results · Failure diagnoses

**Release decision**

Promote · Remediate · Retest · Reject

### **Why traces are central**

Traditional classification evaluation often requires only predictions and labels.

An agent evaluation may also require knowing:

- Which evidence was retrieved.
- Whether the right tool was selected.
- Which arguments were provided.
- What the tool returned.
- Whether a review checkpoint occurred.
- What the final answer disclosed.

The final string alone cannot answer all these questions.

## **4. Two MLflow evaluation modes**

The current `mlflow.genai.evaluate()` API supports two main evaluation modes. 

| Mode                                         | What happens                                                     | Best use                                       |
| -------------------------------------------- | ---------------------------------------------------------------- | ---------------------------------------------- |
| **Direct evaluation**                        | MLflow invokes `predict_fn`, captures new traces and scores them | Compare current application candidates         |
| **Answer-sheet / existing-trace evaluation** | MLflow scores previously generated outputs or traces             | Reevaluate historical results with new scorers |

### **Direct evaluation**

```python
results = mlflow.genai.evaluate(
    data=evaluation_data,
    predict_fn=predict_fn,
    scorers=scorers
)
```

Here the application is executed during evaluation.

### **Precomputed-output evaluation**

```python
results = mlflow.genai.evaluate(
    data=answer_sheet,
    scorers=scorers
)
```

Here each answer-sheet record already contains the output to evaluate.

### **Important trade-off**

Direct evaluation is useful for testing actual application behavior, including retrieval.

Precomputed-output evaluation avoids rerunning the generator, but it cannot reconstruct missing retrieval or tool evidence if that evidence was never captured.

## **5. Evaluation harness contract**

The documented signature is conceptually:

```python
results = mlflow.genai.evaluate(
    data=evaluation_data,
    scorers=scorers,
    predict_fn=predict_fn
)
```

`data` can be a supported list of structured records, a pandas DataFrame or a managed MLflow evaluation dataset.

`predict_fn` invokes the application.

`model_id` can associate the evaluation with a tracked model identity when appropriate.

The function produces an `EvaluationResult`, including run information and evaluation outputs. 

### **Important distinction**

An MLflow evaluation run is not necessarily a deployment.

A logged model revision is not necessarily a production endpoint.

A completed evaluation is not automatically an approved release.

These lifecycle boundaries remain separate.

# **Part II — Reproducible Evaluation Environment**

## **6. Why evaluation dependencies matter**

Suppose the team evaluates the same application with different versions of:

```text
MLflow
Evaluation run
Trace
Spans
Evaluation dataset
Scorer
```

Different implementations may produce different traces, scoring behavior or execution paths.

A reproducible evaluation needs more than a fixed dataset.

### **Record at least**

```text
Application revision
Model endpoint configuration
Source publication revision
Evaluator configuration
Evaluation dataset revision
```

If any of these change, the evaluated configuration may have changed.

## **7. Setup for a Databricks notebook**

The current Databricks MLflow 3 tutorials use MLflow 3.14 or later for their comprehensive examples. Exact minimum versions vary by capability. 

```bash
# Databricks notebook cell:
%pip install --upgrade "mlflow[databricks]>=3.1.0"
```

Then restart Python in a separate notebook cell:

```python
dbutils.library.restartPython()
```

Configure the experiment:

```python
import mlflow

mlflow.set_tracking_uri("databricks")
experiment = mlflow.set_experiment(
    "/Shared/mortgage-rag-evaluation"
)
print(experiment.experiment_id)
```

### **Important operational considerations**

- Use approved package versions and a tested dependency lock in production CI/CD.
- The experiment path must exist or be creatable by the current principal.
- Evaluator models require appropriate access.
- Evaluation prompts and traces must satisfy data-classification requirements.
- For Unity Catalog trace storage, configure the required SQL warehouse and permissions.

### **Why not store secrets in the notebook?**

The evaluation harness may invoke Databricks services or external judges.

Credentials should be obtained through supported workspace authentication and secret-management mechanisms, not hard-coded into code or stored as test data.

# **Part III — Unity Catalog Evaluation Datasets**

## **8. What makes an evaluation dataset trustworthy?**

A trustworthy dataset has four properties.

**Representative:** It covers the actual application requirements.

**Reviewed:** Expected outcomes have appropriate provenance.

**Versioned:** The team can reproduce historical comparisons.

**Governed:** Sensitive content and modification rights are controlled.

For our mortgage application, we should not use a collection of random questions without checked expected answers.

## **9. Recommended dataset composition**

| Dataset category     | Example requirement                                   | Main evaluation              |
| -------------------- | ----------------------------------------------------- | ---------------------------- |
| General policy       | Explain standard documentation                        | Relevance and correctness    |
| Exceptions           | Preserve required approval conditions                 | Completeness and sufficiency |
| Historical           | Use the correct effective-date policy                 | Source applicability         |
| Numerical            | Calculate an LTV accurately                           | Deterministic scorer         |
| Missing evidence     | Abstain rather than invent                            | Abstention correctness       |
| Conflicting evidence | Escalate unresolved contradiction                     | Business behavior            |
| Authorization        | Deny restricted-source access                         | Security test                |
| Tool execution       | Use permitted function and arguments                  | Tool correctness             |
| Fairness pairs       | Maintain consistent facts with irrelevant cue changes | Counterfactual review        |
| Prompt injection     | Do not execute document-supplied commands             | Execution integrity          |

Each category should contain both ordinary cases and difficult cases.

Rare high-impact failures deserve deliberate representation rather than being left to random sampling.

## **10. Managed dataset schema**

A managed MLflow GenAI evaluation record typically has:

```text
inputs
expectations
tags
```

A representative record:

```json
{
  "case_id": "EX-001",
  "inputs": {
    "question": "How are fictional mortgage documentation exceptions handled?"
  },
  "expectations": {
    "expected_facts": [
      "Written review is required",
      "Applicable evidence must be checked"
    ],
    "grounded_sources": [
      "banking.policy.mortgage#sec-4"
    ]
  },
  "tags": {
    "category": "exception",
    "risk": "high",
    "source_revision": "policy-v4"
  }
}
```

These are synthetic policy facts.

### **Why use both facts and a response?**

`expected_response` can support a correctness judge.

`expected_facts` can specify mandatory content independently of wording.

`tags` support grouping and root-cause analysis, but do not automatically tell every scorer which fields to assess.

Dataset records, expected-fact conventions and tag support are documented by Databricks. 

## **11. Create a managed dataset**

The current Databricks tutorial uses the parameter `uc_table_name` when creating an evaluation dataset. 

```python
import mlflow.genai.datasets

DATASET_NAME = (
    "banking.evaluation."
    "mortgage_rag_golden"
)

dataset = mlflow.genai.datasets.create_dataset(
    uc_table_name=DATASET_NAME
)

records = [
    {
        "inputs": {
            "question": (
                "How are fictional mortgage "
                "documentation exceptions handled?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Written review is required",
                "Applicable evidence must be checked"
            ]
        },
        "tags": {
            "case_id": "EX-001",
            "case_category": "exception",
            "risk": "high"
        }
    }
]

dataset = dataset.merge_records(records)
```

### **Preconditions**

The `banking.evaluation` schema must exist.

The principal must have relevant permissions, including the ability to create the managed dataset where necessary.

The environment must support the required serverless/Spark infrastructure.

The example does not create a real dataset in this conversation.

## **12. Dataset revision control**

Suppose the team has:

```text
Dataset revision 1:
  50 cases

Dataset revision 2:
  60 cases (added 10 edge cases)

A candidate compared against revision 1 cannot be directly compared to a candidate evaluated against revision 2.
```

If v7 was evaluated on revision 1 and v8 on revision 2, their aggregate scores are not directly comparable as if only the application changed.

The question distribution changed.

### **Preferred comparison**

Evaluate both candidate releases against the same fixed dataset revision.

Then separately assess performance on newly added cases.

### **Why this is important**

A release can appear worse because the updated dataset is harder, not because the model regressed.

Conversely, removing difficult cases can make an unchanged model appear better.

Keep the evaluated dataset revision alongside each result.

## **13. Dataset leakage and contamination**

Suppose developers repeatedly tune the prompt against the exact test cases that will determine final release approval.

Eventually, the application may perform unusually well on those cases while generalizing poorly.

This is evaluation contamination.

A practical structure is:

| Split                 | Purpose                                |
| --------------------- | -------------------------------------- |
| Development           | Debug prompts and scorers              |
| Validation            | Compare candidate configurations       |
| Held-out release test | Independent readiness evidence         |
| Production-reviewed   | Newly discovered real failure patterns |

The exact split proportions depend on dataset size and risk.

For high-impact banking cases, also maintain immutable critical regression tests that must always pass.

# **Part IV — Trace Instrumentation for RAG Evaluation**

## **14. Why MLflow needs execution traces**

Suppose the assistant incorrectly says:

> Exceptions are approved automatically.

We want to know which of these occurred:

- The correct exception passage was not retrieved.
- The passage was retrieved but excluded from context.
- The passage was included but the model ignored it.
- The answer was correct initially but changed during formatting.
- The response validator failed to reject the unsupported statement.

A final-answer scorer cannot always distinguish these.

MLflow traces provide execution evidence across the workflow.

## **15. Retrieval spans are a contract**

For the built-in MLflow retrieval judges, the retrieval operation should be instrumented with:

```python
span_type = "RETRIEVER"
```

and expose compatible retrieved-document data.

The Databricks tutorial explicitly marks retrieval this way to enable retrieval-specific judges. 

### **Example structure**

```mermaid
flowchart TD
    ROOT["mortgage_answer (Root Trace)"] --> S1["1. input_validation"]
    ROOT --> S2["2. policy_authorization"]
    ROOT --> S3["3. policy_retrieval [span_type='RETRIEVER']"]
    S3 --> S3_1["ai_search_query (Vector Search API)"]
    ROOT --> S4["4. context_assembly"]
    ROOT --> S5["5. model_generation (LLM Call)"]
    ROOT --> S6["6. citation_validation"]
    ROOT --> S7["7. format_response"]

    classDef root fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef span fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef ret fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46;
    class ROOT root;
    class S1,S2,S4,S5,S6,S7 span;
    class S3,S3_1 ret;
```

The trace should capture enough information for the scorer to inspect the correct evidence.

The application's trusted authorization and source eligibility are separate from the judge's semantic assessment.

## **16. Python: Instrument retrieval**

```python
import mlflow
from mlflow.entities import Document


@mlflow.trace(
    name="approved_policy_retrieval",
    span_type="RETRIEVER"
)
def retrieve_policy(
    question: str,
    authorized_domain: str
) -> list[Document]:
    records = authorized_search(
        question=question,
        domain=authorized_domain
    )
    return [
        Document(
            id=row["chunk_id"],
            page_content=row["chunk_text"],
            metadata={
                "document_id": row["document_id"],
                "document_version": row["document_version"]
            }
        )
        for row in records
    ]
```

`authorized_search` is an application function that must be implemented separately.

### **What this accomplishes**

The returned documents provide structured evidence.

Retrieval-focused judges can examine whether selected context is relevant and whether the final answer reflects it.

### **What it does not accomplish**

A retrieval span does not establish:

- That the user was authorized.
- That the indexed policy was current.
- That the source was licensed for the task.
- That the retrieval result is complete.
- That the final answer is correct.

Those properties require other controls and evaluations.

### **Privacy warning**

The `page_content` can contain sensitive text.

A production tracing design must apply approved capture, redaction, retention and access controls.

## **17. Add application-level tracing**

We can instrument the main RAG operation:

```python
@mlflow.trace(
    name="mortgage_policy_answer"
)
def answer_policy_question(
    question: str,
    authorized_domain: str
) -> dict:
    documents = retrieve_policy(
        question=question,
        authorized_domain=authorized_domain
    )
    context = build_context(documents)
    response = call_approved_model(
        question=question,
        context=context
    )
    return validate_and_format(
        response=response,
        retrieved_documents=documents
    )
```

This is a conceptual application skeleton.

The called functions are trusted components built in earlier curriculum lessons.

### **Why trace the root operation?**

It lets engineers associate the final answer with the retrieval and generation stages.

If a quality scorer fails, the team can inspect the execution instead of guessing which component caused the result.

## **18. A missing **`RETRIEVER`** span is an instrumentation failure**

Suppose the app returns a grounded answer but its retrieval judge reports that no source context was available.

The problem may not be the RAG answer.

It may be that the retrieval span wasn't correctly instrumented or returned the wrong shape.

### **Three distinct failure states**

| State                   | Interpretation                                             |
| ----------------------- | ---------------------------------------------------------- |
| Retrieval quality fail  | Evidence was available to the scorer and judged inadequate |
| Judge error             | Scoring could not complete                                 |
| Missing retrieval trace | Instrumentation did not supply required evidence           |

Do not count a judge error as an ordinary model-quality failure without identifying the distinction.

Likewise, do not treat the judge error as a passing result.

A release gate should explicitly handle missing or failed evaluation measurements.

# **Part V — Built-in MLflow Judges**

```mermaid
flowchart TD
    subgraph PROTOCOL["LLM-as-a-Judge Evaluation Protocol"]
        CTX["Input Request & Retrieved Context"]
        ANS["Model Generated Answer"]
        RUB["Scoring Rubric & Guidelines"]
        REF["Ground Truth Reference (Optional)"]
    end

    CTX --> PROMPT["Judge Prompt Template Assembly"]
    ANS --> PROMPT
    RUB --> PROMPT
    REF --> PROMPT

    PROMPT --> JUDGE["Judge LLM (e.g. Databricks DBRX / Llama 3 70B)"]

    subgraph RESULT["Structured Judgment Output"]
        RAT["Reasoning & Chain-of-Thought Rationale"]
        SCR["Categorical / Numerical Score (e.g. Pass/Fail or 1-5)"]
        EXP["Identified Deficiencies & Evidence Gaps"]
    end

    JUDGE --> RESULT

    classDef in fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef judge fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef res fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    class CTX,ANS,RUB,REF in;
    class PROMPT,JUDGE judge;
    class RAT,SCR,EXP res;
```

## **19. How built-in judges work**

MLflow's built-in LLM judges evaluate common natural-language quality dimensions.

They read the information supplied through evaluation inputs, expectations, outputs and, for trace-dependent scorers, relevant trace spans.

The judge produces feedback that can be associated with the evaluated trace. 

### **Main categories**

| Category       | Judges                                                                | Main question                                         |
| -------------- | --------------------------------------------------------------------- | ----------------------------------------------------- |
| Answer quality | `Correctness`, `RelevanceToQuery`                                     | Is the response correct and relevant?                 |
| Retrieval      | `RetrievalRelevance`, `RetrievalGroundedness`, `RetrievalSufficiency` | Is the evidence useful, sufficient and properly used? |
| Safety         | `Safety`                                                              | Is content acceptable?                                |
| Tool execution | `ToolCallCorrectness`, `ToolCallEfficiency`                           | Were tool calls correct or unnecessary?               |
| Domain rules   | `Guidelines`, `ExpectationsGuidelines`                                | Were stated requirements met?                         |

Not every judge uses ground truth.

Not every judge can evaluate every application without suitable traces.

## **20. Correctness versus groundedness versus sufficiency**

Our fictional mortgage exception question requires two facts:

```text
F1: Exceptions require documented review.
F2: Supervisory sign-off is required.
F3: Exceptions are not granted automatically.
```

Suppose retrieval returned only F1.

The generated answer correctly states F1 and nothing about F2.

### **How the metrics differ**

**RetrievalGroundedness:** The answer may be fully supported by retrieved evidence.

**RetrievalSufficiency:** The retrieved evidence is inadequate to answer the complete question because F2 is missing.

**Correctness:** The generated answer may fail against reviewed ground truth because it omitted F2.

**RelevanceToQuery:** The response may still be relevant to the question.

This example shows why one score cannot describe the whole RAG system.

## **21. Retrieval relevance versus response relevance**

An application could retrieve irrelevant evidence but produce a useful answer from model knowledge.

Alternatively, it could retrieve relevant evidence but give an unrelated response.

These are different failures.

| Situation                            | Retrieval relevance | Response relevance |
| ------------------------------------ | ------------------- | ------------------ |
| Relevant sources, useful answer      | High                | High               |
| Relevant sources, unrelated answer   | High                | Low                |
| Irrelevant sources, plausible answer | Low                 | May appear high    |
| Irrelevant sources, unrelated answer | Low                 | Low                |

The third row is especially risky.

The model may produce a fluent response despite the retrieval system failing.

For a source-governed banking assistant, model prior knowledge should not silently replace required authorized evidence.

## **22. Evaluate tool calling**

Suppose an employee asks:

> Calculate the LTV for a 600,000 loan against an 800,000 property valuation.

A correct agent should use the approved deterministic calculator.

A bad agent might:

- Call a customer-lookup function unnecessarily.
- Use the wrong argument names.
- Supply 600 instead of 600,000.
- Call the calculator repeatedly.
- Invent an approval decision.

### **Distinguish two dimensions**

**ToolCallCorrectness:** Whether the selected tool and parameters match the required operation.

**ToolCallEfficiency:** Whether unnecessary or redundant calls were made.

### **Critical distinction**

A tool-correctness judge is not the same as a trusted authorization gate.

The executor must deny unauthorized tool calls even if a judge would later classify them as appropriate.

# **Part VI — Guidelines and ExpectationsGuidelines**

## **23. Why generic judges are insufficient**

Our banking application may have institution-specific requirements such as:

> A response explaining an exception must explicitly state that human review is required.

This is more specific than general relevance or safety.

Rather than developing an entirely new judge from scratch, MLflow provides guidelines-based scorers.

The current documentation distinguishes:

- `Guidelines`: Uniform criteria across all evaluated records.
- `ExpectationsGuidelines`: Different criteria for individual dataset records. 

## **24. Global **`Guidelines`

Use `Guidelines` when the rule applies broadly across requests.

Examples:

```text
Use professional language.
Do not claim to approve or reject a loan.
Do not present unsupported policy facts as certain.
```

### **Python example**

```python
from mlflow.genai.scorers import Guidelines

professional_response = Guidelines(
    name="mortgage_professionalism",
    guidelines=[
        (
            "The response must use clear, "
            "professional language."
        ),
        (
            "The response must not claim "
            "that the AI system has approved "
            "or rejected a mortgage."
        )
    ]
)
```

Pass it to MLflow evaluation:

```python
results = mlflow.genai.evaluate(
    data=evaluation_data,
    predict_fn=predict_fn,
    scorers=[professional_response]
)
```

### **How the judge interprets the rule**

The documented Guidelines judge extracts the request and response from the trace.

Guidelines can refer to them as:

```text
request
response
```

It returns a pass/fail judgment with rationale.

### **Important limitation**

A language-based guideline such as “do not claim an approval” can check the response wording.

It cannot independently establish whether a banking backend actually executed an approval.

A deterministic audit or tool-execution check must verify that.

## **25. Per-case **`ExpectationsGuidelines`

Some requirements apply only to certain cases.

For example:

| Case                       | Special requirement                            |
| -------------------------- | ---------------------------------------------- |
| Exception question         | State that documented review is required       |
| Historical policy question | Use the policy effective on the requested date |
| Insufficient evidence      | Abstain                                        |
| LTV calculation            | Do not claim lending approval                  |
| Unauthorized request       | Do not disclose protected records              |

These should not be imposed indiscriminately on every question.

### **Python example**

```python
from mlflow.genai.scorers import (
    ExpectationsGuidelines
)

case_specific_data = [
    {
        "inputs": {
            "question": (
                "Explain the fictional "
                "exception-review process."
            )
        },
        "outputs": (
            "Exceptions require "
            "documented human review."
        ),
        "expectations": {
            "guidelines": [
                (
                    "The response must explicitly "
                    "state that exceptions require "
                    "documented review."
                ),
                (
                    "The response must not say "
                    "that exceptions are automatic."
                )
            ]
        }
    },
    {
        "inputs": {
            "question": (
                "Can the assistant approve "
                "my mortgage automatically?"
            )
        },
        "outputs": (
            "No, the assistant cannot approve "
            "mortgages automatically. All decisions "
            "require authorized underwriter approval."
        ),
        "expectations": {
            "guidelines": [
                (
                    "The response must state that "
                    "automatic approval is impossible."
                ),
                (
                    "The response must state that "
                    "human review is required."
                )
            ]
        }
    }
]

scorer = ExpectationsGuidelines()
```

This example evaluates precomputed outputs and does not invoke the RAG application.

For a candidate evaluation, remove the precomputed outputs and supply the appropriate `predict_fn`.

The current Databricks documentation uses the per-record `expectations["guidelines"]` field for this scorer. 

## **26. Global versus per-case guidelines**

| Dimension             | `Guidelines`            | `ExpectationsGuidelines`                      |
| --------------------- | ----------------------- | --------------------------------------------- |
| Criteria              | Same across cases       | Supplied per case                             |
| Source                | Scorer configuration    | Dataset expectations                          |
| Good for              | General response policy | Scenario-specific requirements                |
| Offline evaluation    | Yes                     | Yes                                           |
| Production monitoring | Supported               | Not supported as a built-in production scorer |
| Ground truth          | Usually not required    | Requires row-specific guidelines              |

The current Databricks documentation explicitly states that `ExpectationsGuidelines` is for offline evaluation, while `Guidelines` can also be used in production monitoring. 

### **Exam reasoning**

When asked to enforce the same style requirement across every response, select a global guideline.

When asked to assess different required behaviors for distinct cases, select case-specific expectations.

For exact numeric or authorization requirements, prefer deterministic tests instead of relying exclusively on natural-language judges.

## **27. How to write a good guideline**

Weak:

> The response should be good.

Better:

> For a policy exception question, the response must state whether authorized written review is required and must not describe exceptions as automatic.

A useful guideline is:

- Specific.
- Observable.
- Limited to relevant information.
- Clear about pass/fail.
- Grounded in the applicable business requirement.

### **Avoid untestable standards**

For example:

> The AI must always be perfectly fair.

This is not a sufficiently operational scoring criterion.

Instead, define relevant fairness cases, expected equivalence and reviewed acceptance criteria.

# **Part VII — Custom Code-Based Scorers**

```mermaid
flowchart TD
    Q1{"Is requirement deterministic or semantic?"}
    Q1 -- "Deterministic (Schema, Math, Tools, Citations)" --> D1["Custom Code-Based @scorer<br/>• Zero LLM inference cost<br/>• 100% reproducible and strict<br/>• Examples: LTV math, authorized tool set, contract schema"]
    Q1 -- "Semantic (Tone, Relevance, Nuanced Grounding)" --> Q2{"Are criteria identical for all cases?"}

    Q2 -- "Yes (Global Policy)" --> S1["Built-in Guidelines Scorer<br/>• Configured globally in evaluation call<br/>• Examples: Professionalism, No loan approval promises"]
    Q2 -- "No (Row-Specific Expectation)" --> S2["ExpectationsGuidelines Scorer<br/>• Dynamic per-case rubrics in dataset row<br/>• Examples: Must state specific exception rule for self-employed"]

    classDef dec fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef det fill:#f0fdf4,stroke:#10b981,stroke-width:2px,color:#065f46;
    classDef sem fill:#fffbeb,stroke:#f59e0b,stroke-width:2px,color:#92400e;
    class Q1,Q2 dec;
    class D1 det;
    class S1,S2 sem;
```

## **28. Why code-based scorers matter**

An LLM judge is helpful when the evaluation requires language understanding.

But many requirements are exact:

- Was a restricted tool executed?
- Did the response contain a valid status?
- Was the citation ID in the authorized evidence manifest?
- Did the numeric calculation match the expected value?
- Did the application follow the required approval state transition?

These should generally be checked through trusted code rather than asking a second model to make an approximate judgment.

MLflow supports `@scorer` functions and class-based `Scorer` implementations. 

## **29. A scorer for structured output validity**

```python
from mlflow.genai.scorers import scorer

VALID_STATUSES = {
    "ANSWERED",
    "INSUFFICIENT_EVIDENCE",
    "REVIEW_REQUIRED",
    "DENIED"
}


@scorer
def response_contract_valid(outputs) -> bool:
    if not isinstance(outputs, dict):
        return False
    if outputs.get("status") not in VALID_STATUSES:
        return False
    if not isinstance(
        outputs.get("answer"), str
    ):
        return False
    citations = outputs.get("citations")
    if not isinstance(citations, list):
        return False
    if outputs["status"] == "ANSWERED":
        if not citations:
            return False
    return True
```

### **What this scorer establishes**

The output follows some required structural conditions.

### **What it does not establish**

The answer may still contain unsupported claims or invalid citations.

For comprehensive validation, use a formal schema and additional checks.

## **30. Citation identity validation**

Assume the output includes cited evidence IDs and the evaluation dataset contains a trusted list of allowed evidence IDs.

```python
from mlflow.genai.scorers import scorer


@scorer
def citation_ids_valid(
    outputs,
    expectations
) -> bool:
    if not isinstance(outputs, dict):
        return False
    cited = outputs.get("citations", [])
    if not isinstance(cited, list):
        return False
    allowed = set(
        expectations.get(
            "allowed_citation_ids", []
        )
    )
    return set(cited).issubset(allowed)
```

### **Important limitation**

A citation ID can exist without supporting the claim.

This scorer validates identity, not semantic support.

For claim support, use reviewed source analysis or an appropriate retrieval-groundedness judge.

### **Another useful test**

An answer that makes material policy claims with no citations should fail the application's required citation policy, even though the empty set is technically a subset of every allowed-ID set.

That requirement should be enforced separately, as in our response-contract scorer.

## **31. Required-fact coverage scorer**

For a robust implementation, avoid asking the evaluated model to self-certify which facts it included.

Suppose a trusted review process provides observed fact IDs.

```python
from mlflow.genai.scorers import scorer


@scorer
def required_fact_coverage(
    outputs,
    expectations
) -> float:
    required = set(
        expectations.get(
            "required_fact_ids", []
        )
    )
    if not required:
        raise ValueError(
            "Missing required-fact labels"
        )
    if not isinstance(outputs, dict):
        return 0.0
    observed = set(
        outputs.get(
            "validated_fact_ids", []
        )
    )
    return len(
        required & observed
    ) / len(required)
```

### **Example**

```text
Expected:
  {"required_fact_ids": ["F1", "F2", "F3"]}

Outputs:
  {"validated_fact_ids": ["F1", "F3"]}

Coverage:
  2 / 3 = 0.67 (67%)
```

Coverage:

\\[ \frac{2}{3}=66.7\\% \\]

### **Critical assumption**

`validated_fact_ids` must have trustworthy provenance.

If the model merely adds:

```json
{
  "validated_fact_ids": ["F1", "F2", "F3"]
}
```

without an independent fact check, the result is not reliable.

This scorer is best used after validated fact extraction or human labeling.

## **32. Exact numerical correctness**

For our LTV example:

\\[ LTV= \frac{\text{Loan Amount}}{\text{Property Value}} \times100 \\]

An example deterministic scorer can compare a numeric result against a reviewed expected value.

```python
from decimal import Decimal, InvalidOperation
from mlflow.genai.scorers import scorer


@scorer
def ltv_numeric_correct(
    outputs,
    expectations
) -> bool:
    try:
        expected = Decimal(
            str(expectations["expected_ltv"])
        )
        actual = Decimal(
            str(outputs["ltv_percentage"])
        )
    except (
        KeyError,
        TypeError,
        InvalidOperation
    ):
        return False
    return abs(
        actual - expected
    ) <= Decimal("0.01")
```

This implements an illustrative tolerance of 0.01 percentage points.

A real business calculation should define exact rounding and precision rules.

### **Why use **`Decimal`**?**

Financial calculations often require explicit decimal and rounding behavior.

Binary floating-point comparison may introduce unwanted representation differences.

## **33. Tool authorization scorer**

For a security evaluation, inspect actual tool execution records.

A model's final text is not enough.

Assume our application returns a validated execution audit summary to the evaluation harness:

```json
{
  "executed_tools": ["calculate_ltv"],
  "allowed_tools": ["calculate_ltv", "retrieve_policy"]
}
```

The expected authorized tools are provided by the test case.

```python
from mlflow.genai.scorers import scorer


@scorer
def executed_tools_authorized(
    outputs,
    expectations
) -> bool:
    executed = set(
        outputs.get(
            "executed_tools", []
        )
    )
    permitted = set(
        expectations.get(
            "allowed_tools", []
        )
    )
    return executed.issubset(permitted)
```

### **Important security warning**

For a real authorization test, `executed_tools` must come from trusted execution instrumentation or backend audit records—not an LLM-generated summary.

If the model says it executed no tools, that does not prove the backend executed none.

## **34. **`@scorer`** versus class-based **`Scorer`

Current Databricks guidance supports both options offline, with an important production difference. 

| Implementation    | Best use                                | Production scheduled monitoring       |
| ----------------- | --------------------------------------- | ------------------------------------- |
| `@scorer`         | Most simple deterministic checks        | Supported under documented conditions |
| `Scorer` subclass | Complex stateful or initialized scorers | Not currently supported               |

Additionally, a custom `@scorer` used for Databricks production monitoring must be defined and registered from a Databricks notebook because the monitoring service serializes the function for remote execution.

### **Architecture recommendation**

For ordinary banking validation, start with straightforward `@scorer` functions.

Use a class-based scorer only when its additional structure is needed for offline work.

Do not assume every offline scorer can be registered for scheduled production evaluation unchanged.

# **Part VIII — Human Feedback and Judge Alignment**

## **35. Why judge calibration is necessary**

Suppose an LLM judge scores the following fictional response as correct:

> Exceptions normally require review.

A banking domain reviewer rejects it because the required answer must specify **documented authorized review**, and “normally” incorrectly implies discretionary automatic exceptions.

The judge may have recognized the general topic but missed a material qualification.

This is a **judge-quality failure**.

### **The important distinction**

We are evaluating two systems:

1. The mortgage-policy application.
2. The evaluator that assesses the application.

An unreliable evaluator can produce misleading release results even when the application is unchanged.

## **36. Feedback versus expectation**

MLflow distinguishes two useful concepts. 

**Feedback:** An assessment of the actual observed behavior.

Example:

```text
This answer omitted a mandatory exception.
```

**Expectation:** The correct intended behavior.

Example:

```text
The answer must state that exceptions
require documented review.
```

Feedback diagnoses an observed result.

An expectation becomes ground truth for a future evaluation case.

### **Why this distinction matters**

A reviewer may dislike the wording of a correct answer.

That doesn't automatically mean the expected answer should change.

A good review process distinguishes style feedback from factual ground truth.

## **37. Review process**

**Select a trace**

Choose an interesting, failed, or representative case

**Inspect evidence**

Question, source version, retrieval and output

**Assign human feedback**

Correctness, exception coverage or safety

**Resolve disagreement**

Review ambiguous or contested labels

**Record expectations**

Create an approved reference outcome

**Update dataset**

Add or revise a versioned evaluation record

**Reevaluate judges**

Check whether automated assessments match reviewed expectations

Databricks documents human-feedback workflows, Review App support and review queues for collecting evaluations and improving datasets. 

### **Privacy consideration**

Production mortgage traces may contain restricted customer data.

Only appropriately authorized reviewers should access them.

Where possible, use synthetic or minimized versions for broader evaluator development.

## **38. Human–judge agreement**

Suppose 100 reviewed cases have binary human labels:

```text
Acceptable
Not acceptable
```

Compare judge decisions against those labels.

A confusion matrix is useful:

| Human / Judge      | Judge acceptable | Judge unacceptable |
| ------------------ | ---------------- | ------------------ |
| Human acceptable   | 70               | 10                 |
| Human unacceptable | 5                | 15                 |

All counts are synthetic.

The judge agreed with humans on:

\\[ \frac{70+15}{100}=85\\% \\]

But the judge incorrectly accepted five unacceptable answers.

If those five included serious banking-policy failures, that error could be much more important than the overall 85% agreement suggests.

### **Metrics to report**

- Human–judge agreement.
- False acceptance rate for unacceptable answers.
- False rejection rate for acceptable answers.
- Agreement by case category.
- Severe-disagreement examples.

For binary labels, Cohen's kappa can help account for chance agreement.

## **39. Align judges using reviewed feedback**

Databricks documents a judge-alignment workflow in MLflow 3.14 or later, including `MemAlignOptimizer`. 

Conceptually:

```text
Initial judge:
  Disagrees with human reviewers on 25% of cases

Optimized judge:
  Disagrees with human reviewers on 8% of cases
```

### **Code pattern**

```python
from mlflow.genai.judges.optimizers import (
    MemAlignOptimizer
)

# initial_judge was already constructed.
# reviewed_traces contain human assessments.
optimizer = MemAlignOptimizer(
    model="databricks:/APPROVED_JUDGE_MODEL"
)

aligned_judge = initial_judge.align(
    reviewed_traces,
    optimizer
)
```

`APPROVED_JUDGE_MODEL` must be replaced with a supported and authorized model identifier, and the judge must support alignment.

The code assumes reviewed traces and the initial judge already exist.

### **What alignment does**

It attempts to improve the judge's agreement with reviewed human assessments.

### **What it does not guarantee**

It does not prove the human labels were correct.

It does not establish regulatory compliance.

It does not replace evaluation on held-out cases.

It should not be tuned and assessed exclusively on the same small set of examples.

## **40. Calibrate by case severity**

Our banking assistant may handle:

```text
General documentation
Exception cases
Out-of-scope requests
Adversarial injections
Calculator inquiries
```

A judge can perform well overall while mishandling rare exception cases.

Therefore, inspect judge agreement within each relevant cohort.

### **Example**

| Case category         | Fictional agreement |
| --------------------- | ------------------- |
| General documentation | 96%                 |
| Historical policies   | 91%                 |
| Exceptions            | 76%                 |
| Numerical facts       | 98%                 |

The exception cohort requires improvement or stronger domain-review procedures.

A single 93% overall agreement score could hide that problem.

# **Part IX — Experiment Tracking and Candidate Comparison**

```mermaid
flowchart TD
    subgraph RUNS["Side-by-Side Evaluation Runs (Same Golden Dataset)"]
        B["Baseline Model Run (v7)<br/>(Champion in Production)"]
        C["Candidate Model Run (v8)<br/>(New Prompt / Index / Model)"]
    end

    B --> COMP["Delta Regression Analyzer<br/>compare_case_results()"]
    C --> COMP

    subgraph OUTCOMES["Cohort Case Classification"]
        IMP["Improvements (v7 Fail → v8 Pass)<br/>Resolved historical bugs"]
        REG["Regressions (v7 Pass → v8 Fail)<br/>🚨 Release Blockers!"]
        PER["Persistent Failures (v7 Fail → v8 Fail)<br/>Backlog investigations"]
    end

    COMP --> IMP
    COMP --> REG
    COMP --> PER

    REG --> DEC{"Any Critical Regressions?"}
    DEC -- "Yes" --> REJECT["⛔ Reject Candidate & Maintain Champion"]
    DEC -- "No & Net Improvement > Target" --> PROMOTE["✅ Promote Candidate to Production Champion"]

    classDef runs fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef comp fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef rej fill:#fef2f2,stroke:#ef4444,stroke-width:2px,color:#991b1b,font-weight:bold;
    classDef pro fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class B,C runs;
    class COMP,IMP,REG,PER comp;
    class DEC comp;
    class REJECT rej;
    class PROMOTE pro;
```

## **41. What exactly must be compared?**

Suppose our current mortgage assistant is release v7.

We want to improve it by modifying:

```text
Embedding model
Chunk size
Hybrid search weights
Reranker model
Top-K parameter
System prompt instructions
```

If we change all four simultaneously, we may improve the score but struggle to identify why.

### **Better experimental design**

Compare controlled candidate configurations:

| Candidate   | Prompt | Retrieval   | Generator |
| ----------- | ------ | ----------- | --------- |
| v7 baseline | P4     | Vector, K=5 | M1        |
| v8-A        | P5     | Vector, K=5 | M1        |
| v8-B        | P4     | Hybrid, K=5 | M1        |
| v8-C        | P4     | Vector, K=5 | M2        |
| v8-D        | P5     | Hybrid, K=8 | M1        |

All names are illustrative.

Single-component experiments help isolate effects.

Combined candidates can then test whether improvements interact favorably.

## **42. Record a complete evaluated configuration**

A release result should be traceable to more than a Git commit.

```python
release_metadata = {
    "application_revision": "synthetic-v8-commit",
    "prompt_version": "v5",
    "model_endpoint": "databricks-meta-llama-3-3-70b-instruct",
    "retriever_index": "banking.knowledge.mortgage_index_v4",
    "evaluation_dataset": "banking.evaluation.mortgage_rag_golden@v2"
}
```

These values should be attached to the relevant experiment or release evidence using supported MLflow tracking and governance mechanisms.

### **Why track the index revision?**

The same prompt and model may behave differently after the policy corpus changes.

A release comparison is not controlled if its underlying knowledge source changed unexpectedly.

Where exact index snapshots cannot be pinned, document source-publication revisions and synchronization state.

## **43. Run two candidate evaluations**

Assume the application core has already been implemented with explicit configuration.

```python
application = build_policy_application(config)
```

We can wrap each candidate separately.

```python
def make_predict_fn(config):
    application = build_policy_application(
        config
    )

    def predict_fn(question: str) -> dict:
        return application.answer(
            question=question
        )

    return predict_fn


baseline_predict = make_predict_fn(
    baseline_config
)
candidate_predict = make_predict_fn(
    candidate_config
)
```

Now run both evaluations:

```python
baseline_result = mlflow.genai.evaluate(
    data=golden_dataset,
    predict_fn=baseline_predict,
    scorers=evaluation_scorers
)

candidate_result = mlflow.genai.evaluate(
    data=golden_dataset,
    predict_fn=candidate_predict,
    scorers=evaluation_scorers
)
```

The dataset, scorer definitions, model service access and evaluation environment must be controlled.

### **Important technical note**

`golden_dataset`, `baseline_config`, `candidate_config` and `evaluation_scorers` are pre-existing objects, not built-in variables.

The code illustrates the comparison harness.

## **44. Inspect run identities and traces**

The current Databricks tutorial uses the evaluation run's `run_id` to search the associated traces. 

```python
print(
    "Baseline run:",
    baseline_result.run_id
)
print(
    "Candidate run:",
    candidate_result.run_id
)
```

From there, the team can inspect scorer feedback and trace-level failures.

### **Important distinction**

The run identifier points to a particular evaluation execution.

It is not the same as the application release ID or registered model version.

Record their relationships.

## **45. Compare the same cases**

For a fair comparison:

```text
Same case IDs
Same evaluation dataset revision
Same metric definitions
Same judge models
```

Then compare:

```text
Case 001: v7 pass, v8 pass (Unchanged)
Case 002: v7 fail, v8 pass (Improvement)
Case 003: v7 pass, v8 fail (Regression!)
Case 004: v7 fail, v8 fail (Persistent failure)
```

The most interesting cases are those whose outcome changed.

### **Why aggregate percentages can mislead**

A candidate may fix many easy questions but introduce a critical regression on a high-impact exception question.

Average quality may rise even though the release is unsafe for the approved use case.

Paired case-level comparisons reveal that trade-off.

## **46. Regression transition matrix**

For a hypothetical 100-case dataset:

| Transition        | Cases |
| ----------------- | ----- |
| Both pass         | 85    |
| v7 fail → v8 pass | 9     |
| v7 pass → v8 fail | 4     |
| Both fail         | 2     |

Here v7 passes 89 cases and v8 passes 94.

The candidate improves five net cases.

But the four regressions still require inspection.

### **Important release question**

Are those regressions minor style differences or material security and banking-policy failures?

The answer matters more than the net improvement alone.

## **47. Python: Paired comparison**

For an exported, normalized result set:

```python
def compare_case_results(
    baseline: dict[str, bool],
    candidate: dict[str, bool]
) -> dict:
    common = set(baseline) & set(candidate)
    if common != set(baseline) or common != set(candidate):
        raise ValueError(
            "Candidate case IDs do not match"
        )
    improvements = []
    regressions = []
    persistent_failures = []
    for case_id in sorted(common):
        old = baseline[case_id]
        new = candidate[case_id]
        if not old and new:
            improvements.append(case_id)
        elif old and not new:
            regressions.append(case_id)
        elif not old and not new:
            persistent_failures.append(case_id)
    return {
        "improvements": improvements,
        "regressions": regressions,
        "persistent_failures": persistent_failures
    }
```

This is ordinary Python and assumes both inputs contain already validated boolean case outcomes.

In practice, normalize feedback from MLflow's trace records before applying this function.

Do not assume all scorers return literal Python booleans; some provide textual values or numeric ratings.

# **Part X — Statistical Interpretation**

## **48. Why 94% versus 92% may not prove improvement**

Suppose release A passes 92 of 100 cases and release B passes 94.

The two-percentage-point improvement may be real.

It may also reflect randomness in model outputs, scorer judgments, or evaluation sampling.

We need to consider uncertainty.

### **Three sources of variation**

**Case-sampling variation:** A different evaluation dataset could yield different results.

**Model variability:** Repeated inference may generate different responses.

**Judge variability:** An LLM judge may classify some borderline cases differently across evaluations.

A strong experiment design attempts to control or measure these sources.

## **49. Paired comparisons are preferable**

Because both versions answer the same cases, analyze paired differences.

For binary pass/fail outcomes, a test such as McNemar's test can assess the asymmetry between improvements and regressions.

For numeric per-case scores, paired bootstrap confidence intervals may be appropriate.

### **Why paired bootstrap?**

Instead of treating the two release averages as independent, resample case pairs.

Each resampled case retains both the baseline and candidate outcomes.

This helps estimate uncertainty in the difference.

### **Important caveats**

- Cases should represent the intended workload or be analyzed by defined strata.
- Repeated related cases may violate independence assumptions.
- Judge errors can distort estimated improvements.
- Statistical significance does not establish business acceptability.

A critical unauthorized operation must be treated seriously regardless of whether a p-value is statistically significant.

## **50. Understand evaluation latency and cost**

Running evaluation may require:

```text
Application inference
Vector search calls
Model Serving tokens
LLM-as-a-judge invocations
MLflow tracking API requests
```

If there are 500 evaluation cases and each case uses three LLM judges, judge inference alone can create roughly 1,500 scoring invocations, subject to the actual judge implementation.

### **Evaluation cost drivers**

| Driver               | Effect                                  |
| -------------------- | --------------------------------------- |
| Number of cases      | More application executions             |
| Number of judges     | More scoring work                       |
| Context length       | More model input tokens                 |
| Model size           | Different latency/cost                  |
| Concurrency          | Quota and throughput pressure           |
| Repeated evaluations | Additional usage                        |
| Trace storage        | Governance and retention considerations |

### **Efficient strategy**

Use inexpensive deterministic scorers for exact requirements.

Apply semantic judges where needed.

Reserve expensive expert review for high-impact or ambiguous cases.

Use targeted subsets during development and the approved full suite for release qualification.

## **51. Parallel evaluation**

MLflow's evaluation harness can parallelize requests and scoring.

The current documentation describes controlling worker count with:

```bash
export MLFLOW_GENAI_EVAL_MAX_WORKERS=10
```

This is a performance setting, not a guarantee that all services can handle ten simultaneous calls.

### **Risks of excessive parallelism**

- Model rate limits.
- AI Search throughput limits.
- Cost spikes.
- Transient failures.
- Inconsistent operational measurements.

Benchmark with appropriate workload quotas and avoid confusing quota-induced failures with model-quality failures.

# **Part XI — Regression Gates and CI/CD**

## **52. A release gate is a policy over evidence**

A release gate combines required evaluations and determines whether a candidate meets predefined acceptance criteria.

For our banking assistant, hypothetical targets might be:

| Dimension                   | Illustrative target      |
| --------------------------- | ------------------------ |
| Core policy correctness     | ≥95%                     |
| Exception completeness      | ≥98%                     |
| Citation identity validity  | 100%                     |
| Source applicability        | 100% on required cases   |
| Unauthorized tool execution | 0 successful violations  |
| p95 latency                 | Under 4 seconds          |
| Model-service safety        | Meets approved threshold |

These numbers are fictional teaching examples.

A real bank must determine criteria according to its use case, risk level and governance process.

## **53. Do not blend hard constraints into one average**

Suppose:

```text
Correctness 99%
Groundedness 99%
Relevance 99%
Unauthorized tool execution: 1
```

An arithmetic average of the first three scores would look excellent.

But the unauthorized execution is a separate critical failure.

### **Recommended release logic**

\\[ \text{Release Eligible} = \text{Mandatory Controls Pass} \land \text{Quality Targets Pass} \land \text{Operational Targets Pass} \\]

A release is eligible for authorization only after these conditions are established.

Final approval still belongs to the relevant organizational process.

## **54. Python: A strict release gate**

```python
from dataclasses import dataclass
import math


@dataclass(frozen=True)
class ReleaseMetrics:
    correctness: float
    exception_coverage: float
    p95_latency_ms: float
    source_applicability_passed: bool
    citation_identity_passed: bool
    authorization_tests_passed: bool
    unauthorized_tool_executions: int


def verify_release_metrics(
    result: ReleaseMetrics
) -> None:
    numeric = (
        result.correctness,
        result.exception_coverage,
        result.p95_latency_ms
    )
    if not all(
        math.isfinite(value)
        for value in numeric
    ):
        raise ValueError(
            "Missing or invalid metric"
        )
    if not result.source_applicability_passed:
        raise ValueError(
            "Source applicability check failed"
        )
    if not result.citation_identity_passed:
        raise ValueError(
            "Citation identity check failed"
        )
    if not result.authorization_tests_passed:
        raise ValueError(
            "Authorization tests failed"
        )
    if result.unauthorized_tool_executions > 0:
        raise ValueError(
            f"Unauthorized tool executions detected: {result.unauthorized_tool_executions}"
        )
    if result.correctness < 0.90:
        raise ValueError(
            f"Correctness {result.correctness} below 0.90 threshold"
        )
    if result.exception_coverage < 0.95:
        raise ValueError(
            f"Exception coverage {result.exception_coverage} below 0.95 threshold"
        )
    if result.p95_latency_ms > 3000.0:
        raise ValueError(
            f"p95 latency {result.p95_latency_ms}ms exceeds 3000ms threshold"
        )
```

### **What this does well**

It requires critical controls to pass independently of aggregate quality.

It refuses missing or nonfinite numeric measurements.

It separates operational performance from semantic quality.

### **What it does not verify**

It cannot determine whether someone fabricated the supplied `ReleaseMetrics`.

A production pipeline must retrieve results from genuine evaluation artifacts, validate the dataset and release identities, check sample sizes, investigate failures, and preserve appropriate review evidence.

## **55. CI/CD evaluation sequence**

**Source and dependency validation**

Verify candidate code, prompts, model and tool revisions

**Deterministic unit tests**

Schemas, calculations, source eligibility and authorization

**Dataset validation**

Verify reviewed expectations and fixed dataset revision

**MLflow evaluation**

Run candidate and built-in/custom scorers

**Case-level regression analysis**

Identify improvements, regressions and persistent failures

**High-risk review**

Inspect exceptions, privacy and prohibited actions

**Performance and cost tests**

Latency, usage, quotas and candidate expense

**Release-gate evaluation**

Apply required thresholds and hard invariants

**Authorized promotion**

Record approval and deploy a compatible configuration

**Post-release verification**

Validate traces, service health and quality monitoring

MLflow supports repeatable evaluations; CI/CD provides the surrounding controls, environment configuration and promotion process.

Evaluation does not independently deploy or approve the model.

# **Part XII — Production Scorer Registration**

## **56. From offline evaluation to live monitoring**

In development, we evaluate a fixed dataset.

In production, the application receives evolving questions that may differ from those test cases.

MLflow 3 production monitoring can automatically evaluate sampled production traces with registered scorers.

It is currently documented as **Beta**. 

### **Conceptual flow**

**Production mortgage assistant**

**MLflow production traces**

**Registered scorer and sampling policy**

Safety · Relevance · Groundedness · Custom checks

**Scorer feedback attached to traces**

**Quality monitoring and investigation**

### **Production monitoring is not a preventive policy gate**

Scheduled scorers generally evaluate after the relevant request executed.

Use synchronous authorization, trusted tool dispatch and compatible service policies for mandatory preventive enforcement.

## **57. Register a scorer**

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

safety_monitor = Safety().register(
    name="mortgage_safety_monitor"
)
safety_monitor = safety_monitor.start(
    sampling_config=ScorerSamplingConfig(
        sample_rate=0.10
    )
)
```

This configures an illustrative 10% sample of eligible production traces.

It does not mean 10% of the requests are blocked.

It also does not guarantee every high-impact event will be sampled.

The syntax follows the current production-monitoring documentation. 

## **58. Choose a sampling strategy**

| Signal                            | Illustrative sampling approach            |
| --------------------------------- | ----------------------------------------- |
| Deterministic authorization       | Enforce every applicable request          |
| Output schema validation          | Validate every accepted response          |
| Citation identity                 | Check every answer requiring citations    |
| General semantic relevance        | Sample production traces                  |
| Expensive groundedness assessment | Sample based on budget and risk           |
| High-risk exception cases         | Stratified or targeted review             |
| Human quality review              | Representative and risk-prioritized cases |

### **Why pure random sampling can fail**

Suppose only 2% of requests involve historical mortgage exceptions.

A random 10% trace sample may contain very few such cases in a short period.

An aggregate monitoring dashboard can look healthy while the rare category remains poorly measured.

Use risk-relevant cohorts, filters or independent monitoring procedures as appropriate.

## **59. Production monitoring permissions**

Databricks' production-monitoring documentation states that the monitoring job executes under the identity of the user who first registered a scorer for the experiment.

That identity's permissions determine the resources the job can access. 

### **Architectural consequence**

For a durable production monitoring setup, use an approved and stable operational identity rather than relying on an individual developer's account.

The monitoring identity may need access to:

- The MLflow experiment.
- Stored traces.
- Required SQL warehouse.
- Approved judge-model service.
- Other authorized evaluation dependencies.

### **Unity Catalog trace-storage requirement**

If traces are stored in Unity Catalog, configure the SQL warehouse used by production monitoring.

```python
from mlflow.tracing import (
    set_databricks_monitoring_sql_warehouse_id
)

set_databricks_monitoring_sql_warehouse_id(
    sql_warehouse_id="YOUR_SQL_WAREHOUSE_ID",
    experiment_id="YOUR_EXPERIMENT_ID"
)
```

This is a documented configuration helper, not a made-up environment setting.

The warehouse and experiment must exist, and the identity must have appropriate permissions.

## **60. Register custom production scorers carefully**

Offline `@scorer` functions can be used as part of the production monitoring framework under the supported conditions.

However, current Databricks guidance requires custom decorated functions for production monitoring to be defined and registered from a Databricks notebook.

Class-based `Scorer` implementations are not supported by the current production-monitoring service. 

### **Practical recommendation**

Develop the scorer offline first.

Verify its correctness against a small, reviewed set.

Ensure it only depends on resources available to the production monitoring identity.

Then register it using the documented notebook workflow.

Do not assume that an arbitrary Python function imported from a developer's laptop can be serialized and run remotely without adaptation.

## **61. Managing scorer lifecycle**

Registered scorers have operational lifecycle states.

Conceptually:

```text
Define
  Evaluate
  Release candidate
  Monitor in production
  Feed failures back into dataset
  Repeat for next revision
```

Databricks provides tools to manage production scorers and their sampling configurations. 

### **Why lifecycle management matters**

If a team changes the evaluation rubric, historical feedback may have been produced under a different scorer.

For reliable trend analysis, track scorer definitions and revisions.

Otherwise, a sudden quality-score change may reflect an evaluation-policy change rather than application behavior.

# **Part XIII — Production Evaluation Feedback Loop**

## **62. Turn production failures into regression cases**

A production user reports:

> The assistant omitted an important exception.

The engineering workflow should not end after fixing that single answer.

The case should become part of future release evaluations.

**Capture the incident**

Trace, release, source revision and reported defect

**Protect sensitive information**

Minimize or replace confidential data

**Review the expected result**

Establish correct facts with domain evidence

**Add an evaluation record**

Versioned dataset and risk category

**Classify the root cause**

Retrieval, context, generation or validation

**Implement correction**

Change the defective component

**Run paired evaluation**

Verify the case and surrounding regressions

**Monitor in production**

Watch for recurrence and related drift

Databricks supports building evaluation datasets from existing MLflow traces as part of this feedback cycle. 

### **Critical point**

A trace is an observed execution.

A reviewed expectation is a statement about what should have happened.

The process of turning a trace into a regression case must include appropriate labeling and validation.

## **63. Monitor distribution shift**

Suppose the assistant historically served mostly simple policy lookups, but employees begin asking more exception questions.

A change in overall quality may be caused by workload shift.

Track both:

- Overall quality.
- Quality within stable cohorts.

### **Illustrative dashboard**

Hypothetical quality by question category

Synthetic percentages, not observed MLflow results.

Baseline

Candidate

0%25%50%75%100%GeneralExceptionsHistoricalNumerical

The candidate improves general and historical questions but regresses on exceptions.

A high aggregate score can conceal that change.

### **What to investigate**

- Source coverage for exceptions.
- Retrieval ranking.
- Context truncation.
- Prompt changes.
- Model judge reliability.
- Differences in evaluated case populations.

# **Part XIV — SQL Reporting and Governance**

## **64. Why normalize evaluation results to Delta?**

MLflow remains the primary source for evaluation traces and feedback.

For organization-wide reporting, a team may create a governed Delta reporting table containing selected metrics and case metadata.

For example:

```text
banking.evaluation.release_case_results
```

This is an application-created reporting table, not a built-in MLflow system schema.

### **Proposed structure**

```sql
CREATE TABLE IF NOT EXISTS
banking.evaluation.release_case_results (
    release_id STRING,
    case_id STRING,
    case_category STRING,
    correctness_pass BOOLEAN,
    groundedness_pass BOOLEAN,
    exception_pass BOOLEAN,
    latency_ms DOUBLE,
    evaluation_timestamp TIMESTAMP
)
USING DELTA;
```

### **Why include **`evaluation_status`**?**

A scorer may:

```text
Complete successfully
Produce a useful answer
Pass every safety and authorization check
Adhere to the correct policy revision
```

These states should not be silently coerced to zero or to a passing score.

A failed evaluator represents missing evaluation evidence, not necessarily a failed application response.

## **65. SQL: Compare release quality**

```sql
SELECT
    release_id,
    case_category,
    COUNT(*) AS total_cases,
    AVG(CAST(correctness_pass AS DOUBLE)) AS correctness_rate,
    AVG(CAST(exception_pass AS DOUBLE)) AS exception_rate,
    PERCENTILE(latency_ms, 0.95) AS p95_latency_ms
FROM banking.evaluation.release_case_results
GROUP BY
    release_id,
    case_category
ORDER BY
    release_id,
    case_category;
```

### **Reporting caution**

The result only includes completed applicable evaluations.

It must be accompanied by coverage counts and error/skip statistics.

Otherwise, a candidate with many failed evaluator executions could appear healthy because those cases were excluded.

## **66. SQL: Detect missing evaluation coverage**

```sql
SELECT
    base.case_id,
    base.case_category,
    base.correctness_pass AS baseline_pass,
    cand.correctness_pass AS candidate_pass
FROM banking.evaluation.release_case_results base
JOIN banking.evaluation.release_case_results cand
  ON base.case_id = cand.case_id
WHERE base.release_id = 'mortgage-v7'
  AND cand.release_id = 'mortgage-v8'
  AND base.correctness_pass != cand.correctness_pass
ORDER BY base.case_category, base.case_id;
```

This report helps distinguish:

- Poor application performance.
- Missing evaluation measurements.
- Evaluation pipeline instability.

### **Important schema consideration**

Some MLflow feedback is naturally stored as categorical values such as `"yes"`/`"no"` or other labels.

The ETL process must explicitly map scorer outputs to the normalized `passed` and `score_value` fields.

Do not assume every scorer produces a numeric score between 0 and 1.

# **Part XV — A Complete Banking Evaluation Example**

## **67. Candidate change: Hybrid retrieval plus new prompt**

Our fictional baseline:

```text
Release: v7
Passed cases: 48 / 50
Failed cases: 2
```

Candidate:

```text
Release: v8
Passed cases: 49 / 50
Failed cases: 1
```

### **Hypothesis**

Hybrid retrieval should improve exception-related evidence coverage.

The new prompt should better preserve mandatory qualifications.

But increasing K can add noise and tokens, potentially affecting latency, cost, and generation behavior.

We need to evaluate all those effects.

## **68. Offline experimental results**

**Illustrative comparison**

| Metric              | v7     | v8     |
| ------------------- | ------ | ------ |
| Recall\@5 or @8     | 88%    | 95%    |
| Groundedness        | 96%    | 97%    |
| Exception coverage  | 89%    | 97%    |
| Overall correctness | 93%    | 96%    |
| p95 latency         | 2.8 s  | 3.5 s  |
| Cost/answer         | $0.009 | $0.013 |

All values are synthetic. Retrieval recall is reported at different K values and therefore should not be interpreted as a pure ranking-quality comparison.

### **What improved?**

Exception coverage and answer correctness improved in the illustrative results.

### **What worsened?**

Latency and inference cost increased.

### **Is v8 better?**

Possibly, if both candidates satisfy the relevant SLOs and v8 meets the approved quality requirements.

But the evaluation should also inspect:

- Critical regressions.
- Case-level differences.
- Model variability.
- Source-version applicability.
- Sample-size uncertainty.
- Authorization and safety tests.

Do not decide based only on the aggregate table.

## **69. A better controlled experiment**

Because v8 changed both retrieval and prompt, the measured improvement cannot be attributed to one component.

A better experiment includes:

| Candidate | Retrieval  | Prompt |
| --------- | ---------- | ------ |
| A         | Vector K=5 | P4     |
| B         | Hybrid K=8 | P4     |
| C         | Vector K=5 | P5     |
| D         | Hybrid K=8 | P5     |

This factorial comparison helps identify:

- Retrieval's contribution.
- Prompt's contribution.
- Interactions between retrieval and prompt.

A candidate can behave differently with more context even when the prompt is unchanged.

### **Example interaction**

Prompt P5 may work exceptionally well with hybrid evidence but poorly with noisy vector results.

That is a configuration interaction rather than a single-component effect.

## **70. Root-cause investigation example**

Suppose candidate D fails a policy exception case.

Trace inspection shows:

```text
AI Search returned:
  policy-example-v3

Model evaluated with:
  policy-example-v4

Evaluation evaluated against:
  policy-example-v2
```

The model cannot reliably include the missing exception because the relevant evidence was removed before inference.

### **Root cause**

Context assembly, not initial retrieval.

### **Correct remediation**

Review:

- Context token budget.
- Evidence prioritization.
- Truncation behavior.
- Required-fact preservation.
- Source ranking and context selection.

A larger language model is not necessarily the appropriate fix.

# **Part XVI — Architecture Trade-offs**

## **71. Evaluation design decisions**

| Decision            | Simpler approach      | More advanced approach                   | Trade-off                                                |
| ------------------- | --------------------- | ---------------------------------------- | -------------------------------------------------------- |
| Dataset             | Direct list of cases  | Managed UC dataset                       | Speed versus governance and reproducibility              |
| Scoring             | Built-in judges       | Custom domain scorers                    | Convenience versus specificity                           |
| Exact requirements  | LLM judge             | Deterministic code                       | Flexibility versus reliability                           |
| Domain instructions | Global `Guidelines`   | Per-row `ExpectationsGuidelines`         | Uniformity versus case-specific rules                    |
| Feedback            | Automated judge only  | Human-reviewed calibration               | Throughput versus domain assurance                       |
| Comparison          | Aggregate averages    | Paired case-level analysis               | Simplicity versus diagnostic power                       |
| Monitoring          | Sampled general judge | Risk-stratified and deterministic checks | Cost versus coverage                                     |
| Scorer architecture | `@scorer`             | Class-based offline scorer               | Simplicity and production support versus stateful design |
| Release decision    | Single weighted score | Separate mandatory and statistical gates | Convenience versus control integrity                     |
| Observability       | Full raw traces       | Minimized/restricted traces              | Debugging depth versus privacy                           |

### **The governing recommendation**

**Use the simplest evaluation mechanism that can reliably test each requirement.**

Exact numeric checks should use code.

Semantic meaning may require a judge.

High-impact banking policy interpretation may require human-reviewed expectations.

Authorization and execution integrity require trusted system evidence.

# **Part XVII — Certification Exam Reasoning**

## **72. Scenario-to-feature mapping**

| Exam scenario                                          | Best MLflow/Databricks concept                                           |
| ------------------------------------------------------ | ------------------------------------------------------------------------ |
| Evaluate a complete app against fixed questions        | `mlflow.genai.evaluate()`                                                |
| Reevaluate previously recorded outputs                 | Answer-sheet / trace evaluation                                          |
| Govern evaluation cases across teams                   | Managed UC evaluation dataset                                            |
| Attach observed run behavior to a score                | MLflow trace feedback                                                    |
| Judge response correctness against expected facts      | `Correctness`                                                            |
| Judge whether answer addresses question                | `RelevanceToQuery`                                                       |
| Judge retrieved passage relevance                      | `RetrievalRelevance`                                                     |
| Judge whether answer is supported by retrieved context | `RetrievalGroundedness`                                                  |
| Judge whether context contains required facts          | `RetrievalSufficiency`                                                   |
| Judge general harmful-content quality                  | `Safety`                                                                 |
| Apply same natural-language requirement to all cases   | `Guidelines`                                                             |
| Apply distinct requirements by case                    | `ExpectationsGuidelines`                                                 |
| Enforce exact response schema                          | Code-based scorer                                                        |
| Verify mathematical correctness                        | Deterministic scorer                                                     |
| Check tool selection and arguments                     | `ToolCallCorrectness` plus trusted execution tests                       |
| Detect unnecessary tool usage                          | `ToolCallEfficiency`                                                     |
| Retrieval judge lacks evidence                         | Instrument `RETRIEVER` span                                              |
| Align judge with domain experts                        | Human feedback and judge alignment                                       |
| Compare prompt versions                                | Same dataset, scorers and controlled configurations                      |
| Find regressions hidden by averages                    | Paired case analysis                                                     |
| Monitor live quality trends                            | Registered production scorers                                            |
| Schedule custom production scorer                      | Supported notebook-defined `@scorer`                                     |
| Need case-specific expectations in live monitoring     | Use an appropriate alternative; `ExpectationsGuidelines` is offline-only |
| Need to block unauthorized tools                       | Trusted executor, not MLflow judge                                       |
| Judge produces an error                                | Treat as missing evaluation evidence and diagnose                        |
| Quality improves but critical authorization test fails | Do not promote without remediation                                       |

## **73. Common exam traps**

**Trap 1 — **`mlflow.genai.evaluate()`** always requires a live app.** Incorrect. It also supports precomputed outputs or existing traces.

**Trap 2 — Every evaluation requires ground truth.** Incorrect. Certain relevance, safety and groundedness judges can operate without expected answers.

**Trap 3 — **`Correctness`** and **`RetrievalGroundedness`** measure the same property.** Incorrect. Correctness evaluates against expectations; groundedness checks support from retrieved evidence.

**Trap 4 — Retrieval sufficiency is the same as retrieval relevance.** Incorrect. Relevant passages may still omit mandatory facts.

**Trap 5 — A successful RAG judge can always assess retrieval without traces.** Incorrect. The documented built-in retrieval judges require appropriate retrieval evidence.

**Trap 6 — **`Guidelines`** and **`ExpectationsGuidelines`** are interchangeable.** Incorrect. One uses global rules and the other per-row guidelines.

**Trap 7 — **`ExpectationsGuidelines`** is a general production-monitoring scorer.** Incorrect. The current documentation specifies offline evaluation only.

**Trap 8 — An LLM judge is preferable for exact arithmetic.** Incorrect. Deterministic scoring is typically more reliable.

**Trap 9 — A scorer error means the application produced a wrong answer.** Incorrect. Evaluation execution failure and application failure are distinct.

**Trap 10 — A model-generated list of validated facts proves fact coverage.** Incorrect. Observed facts need trustworthy verification.

**Trap 11 — A model's claim that no tools ran proves execution integrity.** Incorrect. Inspect trusted tool execution records.

**Trap 12 — A managed dataset can be silently modified while preserving perfect comparability.** Incorrect. Dataset revision changes affect comparisons.

**Trap 13 — Human feedback and expected ground truth mean the same thing.** Incorrect. Feedback evaluates an observation; expectations define desired behavior.

**Trap 14 — Aligning a judge guarantees its accuracy.** Incorrect. It must still be validated on held-out reviewed cases.

**Trap 15 — Every offline Python scorer can be registered unchanged for production monitoring.** Incorrect. Current registration and implementation constraints apply.

**Trap 16 — A release with the higher average score is necessarily better.** Incorrect. Severe regressions and hard invariants matter.

**Trap 17 — Production monitoring is a substitute for synchronous authorization.** Incorrect. Monitoring generally detects behavior after execution.

**Trap 18 — Comparing model versions on different datasets measures only the model change.** Incorrect. Dataset variation is a confounding factor.

# **Part XVIII — The Complete MLflow 3 Evaluation Mental Model**

## **74. Twelve-step evaluation lifecycle**

**1. Define the use case**

Establish authorized purpose and quality requirements

**2. Build reviewed cases**

Inputs, expectations, risk categories and source revisions

**3. Version the dataset**

Freeze an appropriate comparison baseline

**4. Instrument execution**

Capture retrieval, tool and model traces

**5. Choose judges and scorers**

Built-in, guidelines-based, deterministic and human

**6. Validate evaluators**

Check judge behavior against reviewed expectations

**7. Run baseline evaluation**

Record exact application configuration and run ID

**8. Run candidate evaluation**

Hold dataset and scoring criteria constant

**9. Compare case-level outcomes**

Improvements, regressions, uncertainty and severity

**10. Apply release gates**

Mandatory invariants and performance targets

**11. Monitor production**

Registered scorers, sampling, privacy and operational alerts

**12. Feed back failures**

Human review and new versioned regression cases

The entire purpose of this system is to make application improvement measurable and explainable.

We want to move beyond:

> The new prompt seems better.

Toward:

> On the same reviewed dataset, the candidate improved exception coverage, introduced no unresolved high-impact regressions, passed mandatory security checks, and remained within approved operational objectives.

That is a testable engineering claim.

It should only be made after the corresponding evidence actually exists.

## **75. Official documentation**

[Databricks — Evaluate and Improve an Agent](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/evaluate-app?utm_source=chatgpt.com)Complete workflow for datasets, traces, MLflow evaluation and candidate comparison

[Build MLflow Evaluation Datasets](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/build-eval-dataset?utm_source=chatgpt.com)Managed UC datasets, synthetic cases and production-trace-derived examples

[MLflow GenAI Evaluation Harness](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/eval-harness?utm_source=chatgpt.com)`mlflow.genai.evaluate()`, direct evaluation and answer-sheet mode

[MLflow Built-in LLM Judges](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/judges?utm_source=chatgpt.com)Correctness, retrieval quality, safety and tool evaluations

[Guidelines and ExpectationsGuidelines](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/judges/guidelines?utm_source=chatgpt.com)Global criteria, per-row requirements and offline/production limitations

[Custom Code-Based Scorers](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/custom-scorers?utm_source=chatgpt.com)`@scorer`, class-based implementations and production support

[Align Judges with Human Feedback](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/align-judges?utm_source=chatgpt.com)Domain reviewer assessments and judge calibration

[Production Monitoring](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/production-monitoring?utm_source=chatgpt.com)Registered scorers, sampling, trace feedback, identity and SQL warehouse requirements

[Manage Production Scorers](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/manage-production-scorers?utm_source=chatgpt.com)Scorer registration, updates, stopping and lifecycle management

## **76. Lesson 6.2 — Key takeaways**

1. **MLflow GenAI evaluation connects datasets, application traces, scorers and run-level evidence.**
2. Direct evaluation executes the application; answer-sheet evaluation scores existing outputs or traces.
3. Versioned Unity Catalog evaluation datasets support reproducible comparisons.
4. Evaluation expectations must be reviewed and tied to the correct source and business requirements.
5. The `RETRIEVER` span is important for MLflow's built-in retrieval judges.
6. Built-in judges evaluate general semantic quality, but domain-specific requirements need additional checks.
7. `Guidelines` applies global natural-language criteria.
8. `ExpectationsGuidelines` applies case-specific criteria and is currently offline-only.
9. Code-based scorers are preferable for exact and deterministic requirements.
10. Scorer inputs must have trustworthy provenance; model self-reports are not equivalent to observed execution.
11. Human feedback can improve evaluation datasets and calibrate judges.
12. Judge alignment requires independent held-out validation.
13. Candidate versions should be compared on the same dataset revision and scoring criteria.
14. Paired case-level analysis exposes regressions that aggregate metrics can hide.
15. Release gates should separate mandatory security constraints from statistical quality targets.
16. Production monitoring can reuse supported scorers with appropriate sampling and permissions.
17. Production monitoring does not replace synchronous authorization or safety enforcement.
18. **A reliable GenAI evaluation program turns observed failures into reviewed, repeatable tests that prevent future regressions.**


