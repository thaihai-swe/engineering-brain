---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 1 — Design Applications**

## **Lesson 1.2: Selecting the Correct AI Model Task**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 1 of 6

Lesson 1.2 of 7

Model & Task Selection

Suggested study time: 3–4 hours, including implementation examples

## **1. Purpose of this lesson**

In Lesson 1.1, we learned how to translate business objectives into functional requirements, nonfunctional requirements, data contracts, and AI pipeline specifications.

Now we will address the next architectural decision:

**Which AI task, model type, or deterministic technique is actually appropriate for the problem?**

This distinction is fundamental to the Databricks certification. The official March 18, 2026 exam guide explicitly includes selecting model tasks for business requirements, while the application-development objectives also address selecting LLMs based on task attributes and evaluation results.

The most important principle is:

**Choose the required behavior first, the task second, the algorithm or model third, and the Databricks implementation last.**

For example, a company that wants to shorten lengthy memos to one sentence needs *summarization*, not necessarily classification. A company that wants to extract customer names needs *entity extraction*, not necessarily an autonomous agent.

Those differences determine the architecture, training requirements, evaluation metrics, and cost.

## **2. Learning objectives**

By the end of Lesson 1.2, you should understand:

1. The fundamental differences between traditional ML, NLP, generative AI, and deterministic processing.
2. Text classification, named entity recognition (NER), information extraction, summarization, question answering, and text generation.
3. Embeddings, semantic search, and retrieval-augmented generation.
4. When to use an LLM versus a specialized model or ordinary software.
5. How to select and combine multiple tasks within one AI pipeline.
6. Which Databricks capabilities implement each task.
7. How model choice affects latency, cost, quality, security, and maintainability.
8. Which evaluation metrics suit each task.
9. How to interpret realistic banking scenarios and certification questions.

We will use synthetic banking scenarios throughout. No unsolicited knowledge checks.

# **Part I — First Principles: What Is an AI Task?**

## **3. A business use case is not the same as a model task**

Consider the business request:

> Automate the processing of incoming loan application documents.

This describes a business capability, not one specific AI task.

The implementation might involve:

- Classifying each uploaded document.
- Extracting names, dates, and monetary values.
- Validating extracted fields.
- Retrieving current lending requirements.
- Comparing application details against rules.
- Summarizing missing information.
- Routing the application for human review.

Each operation has a different input/output relationship.

### **3.1 Understand the four major computational categories**

```mermaid
flowchart TD
    Req["Business Requirement"] --> Decision{"Problem Nature"}
    Decision -->|Exact Math / Formulaic Rules| Det["<b>Deterministic Rules / Code</b><br/>Zero hallucination, microsecond latency<br/><i>e.g. LTV, Debt-to-Income, Amortization</i>"]
    Decision -->|Tabular / Numerical Prediction| ML["<b>Traditional Machine Learning</b><br/>Tabular scoring, calibrated probabilities<br/><i>e.g. Credit score, Default probability, Fraud</i>"]
    Decision -->|Token Tagging / Predefined Classes| NLP["<b>Specialized NLP Models</b><br/>Lightweight BERT, spaCy, RegEx<br/><i>e.g. NER, PII Masking, Sentiment</i>"]
    Decision -->|Unstructured Reasoning / Generation| GenAI["<b>Generative AI (LLMs)</b><br/>Contextual understanding, synthesis<br/><i>e.g. Policy RAG, Document Extraction</i>"]
```


**Deterministic processing**

Explicit rules and algorithms produce defined results.

**Traditional ML**

Models learn statistical mappings from features to predictions.

**Specialized NLP**

Language-focused models classify, tag, extract, or represent text.

**Generative AI**

Models produce new text, code, or structured outputs conditioned on inputs.

These categories overlap. Specialized NLP models may use deep learning, and LLMs can perform classification and extraction through prompting.

### **Deterministic processing**

The behavior is explicitly defined by code or rules.

Example:

```python
def calculate_loan_to_value(
    loan_amount: float,
    property_value: float
) -> float:
    if property_value <= 0:
        raise ValueError("Invalid property value")
    return loan_amount / property_value
```

For the same valid numerical inputs, the function produces the same numerical result.

An LLM is unnecessary for this calculation.

### **Traditional machine learning**

The model learns patterns from data.

For example, a supervised model may predict the probability that a loan application belongs to a risk category.

Unlike deterministic rules, the prediction depends on learned model parameters.

A classification model might return:

```json
{
  "risk_category": "MEDIUM",
  "probability": 0.78
}
```

The probability is meaningful only insofar as the model has been appropriately trained and calibrated. It is not automatically a reliable probability of a real-world event.

### **Specialized NLP**

A named entity recognition model can identify entities within text.

For example:

> Example Applicant submitted a request on 12 October 2026.

Output:

```json
[
  {
    "text": "Example Applicant",
    "label": "PERSON"
  },
  {
    "text": "12 October 2026",
    "label": "DATE"
  }
]
```

### **Generative AI**

An LLM can produce new text according to an instruction.

For example:

> Explain the income-verification requirement in simple language.

The model generates a natural-language explanation.

The challenge is ensuring that the explanation is based on the applicable policy rather than unsupported assumptions.

## **4. How input/output relationships reveal the task**

An effective task-selection approach begins by examining the output.

| Input                               | Desired output            | Primary task                 |
| ----------------------------------- | ------------------------- | ---------------------------- |
| Customer complaint                  | `PAYMENT_DISPUTE`         | Classification               |
| Sentence containing names and dates | Entity spans and labels   | NER                          |
| Loan application                    | Structured fields         | Information extraction       |
| Long policy memo                    | One-paragraph overview    | Summarization                |
| Question + evidence                 | Direct factual answer     | Question answering           |
| Topic + instructions                | Newly written explanation | Text generation              |
| Search query                        | Vector representation     | Embedding generation         |
| Query + document index              | Ranked passages           | Information retrieval        |
| Question + external documents       | Grounded answer           | RAG                          |
| Transaction records                 | Exact count or total      | SQL/deterministic processing |

One important distinction: **RAG is an application architecture, not a single model task.**

RAG combines retrieval with a downstream generation or question-answering task.

Similarly, an agent is an orchestration approach that can invoke multiple tasks and tools.

# **Part II — Text Classification**

## **5. What is text classification?**

Text classification assigns one or more predefined labels to an input.

Mathematically, a classifier estimates a mapping:

\\[ f(x)\rightarrow y \\]

where \\(x\\) is the input text and \\(y\\) is a category or set of categories.

For example:

> I would like to repay my mortgage before its maturity date.

The desired result might be:

```json
{
  "category": "EARLY_REPAYMENT"
}
```

The classifier's responsibility is to determine the appropriate category, not to explain all relevant mortgage policies.

### **5.1 Single-label classification**

Exactly one label is selected.

Example labels:

```text
LOAN_ELIGIBILITY
EARLY_REPAYMENT
DOCUMENTATION
APPLICATION_STATUS
OTHER
```

A single request is assigned to one category.

This works when categories are mutually exclusive or when the business defines a priority rule for selecting one.

### **5.2 Multi-label classification**

One input may belong to several categories.

For example:

> My home-loan application is delayed because I have not submitted the required income documents.

Possible labels:

```json
{
  "labels": [
    "APPLICATION_STATUS",
    "DOCUMENTATION"
  ]
}
```

Multi-label classification should not be confused with multi-class classification.

A multi-class classifier chooses one label from several alternatives. A multi-label classifier can return multiple labels independently.

### **5.3 Binary classification**

Binary classification distinguishes between two outcomes.

Examples:

- Spam versus non-spam.
- Requires review versus does not require review.
- Relevant versus irrelevant.

A binary classifier can be implemented using traditional ML, specialized NLP, or an LLM.

### **5.4 Classification implementation choices**

| Approach                     | Strength                                    | Limitation                                        |
| ---------------------------- | ------------------------------------------- | ------------------------------------------------- |
| Keyword rules                | Fast, inexpensive, transparent              | Brittle for varied language                       |
| Logistic regression + TF-IDF | Efficient for stable labeled categories     | Limited semantic flexibility                      |
| Fine-tuned transformer       | Strong language representation              | Requires labeled data and model operations        |
| Prompted LLM                 | Flexible, often effective with few examples | Inference cost, latency, output variability       |
| Embedding + classifier       | Reuses semantic representations             | Quality depends on representations and classifier |

### **Banking example**

A bank processes 200,000 support messages per day.

All messages must be categorized into six fixed labels.

If sufficient labeled historical messages exist, a smaller dedicated classifier may provide excellent throughput and cost efficiency.

If categories change frequently or the task requires nuanced contextual interpretation, an LLM may be easier to adapt initially.

The correct choice depends on evaluation data, workload size, latency targets, and operational requirements.

### **Classification metrics**

| Metric           | Meaning                                            |
| ---------------- | -------------------------------------------------- |
| Accuracy         | Fraction of predictions classified correctly       |
| Precision        | How many predicted positives are actually positive |
| Recall           | How many actual positives are identified           |
| F1 score         | Harmonic mean of precision and recall              |
| Confusion matrix | Counts of predicted versus actual categories       |
| Macro-F1         | Gives each class equal weight when averaging F1    |

Class imbalance matters.

Suppose 99% of incoming messages are ordinary inquiries and 1% are serious complaints.

A classifier that always predicts "ordinary inquiry" would achieve 99% accuracy while failing to detect every serious complaint.

Therefore, overall accuracy alone is inadequate.

### **Exam takeaway**

If the requirement asks to assign a predefined category, start by considering **classification**, not general text generation.

# **Part III — Named Entity Recognition and Information Extraction**

## **6. Named Entity Recognition (NER)**

NER identifies and labels entities mentioned in text.

Typical entity categories include:

- Person
- Organization
- Location
- Date
- Monetary value
- Product
- Identifier

Consider:

> Example Applicant applied for an SGD 250,000 mortgage at Example Bank on 15 October 2026.

A conceptual NER output might be:

Entity annotation example

Example Applicant

PERSON

applied for an

SGD 250,000

MONEY

mortgage at

Example Bank

ORG

on

15 October 2026

DATE

Synthetic text and illustrative labels. Actual labels depend on the NER model's supported entity taxonomy.

### **6.1 How NER works**

NER is often implemented as a sequence-labeling task.

For each token, the model predicts an entity tag.

A common scheme is BIO tagging:

- `B-PER`: Beginning of a person entity.
- `I-PER`: Inside a person entity.
- `O`: Outside any recognized entity.

For example:

| Token     | Label  |
| --------- | ------ |
| Example   | B-PER  |
| Applicant | I-PER  |
| applied   | O      |
| on        | O      |
| 15        | B-DATE |
| October   | I-DATE |
| 2026      | I-DATE |

Token-level predictions must subsequently be converted into entity spans.

NER is different from tokenization: the tokenizer divides text into processing units, while NER determines which spans represent meaningful entities.

### **6.2 Practical implementation with Transformers**

This is a runnable library pattern after installing `transformers`, `torch`, and a compatible model:

```python
from transformers import pipeline

ner = pipeline(
    task="token-classification",
    model="dslim/bert-base-NER",
    aggregation_strategy="simple"
)
text = (
    "Example Applicant visited Example Bank "
    "on 15 October 2026."
)
entities = ner(text)
for entity in entities:
    print(
        entity["word"],
        entity["entity_group"],
        entity["score"]
    )
```

This particular model supports a limited general-purpose entity taxonomy. It should not be assumed to extract banking-specific fields such as loan tenure or account type.

That distinction is critical.

### **6.3 When is NER appropriate?**

NER is useful when the application needs entity mentions and their locations in text.

Examples include identifying organizations in contracts, dates in correspondence, or people mentioned in a document.

NER is less suitable when the application needs to infer a complex structured relationship.

For example:

> Applicant requests a mortgage of SGD 250,000, repayable over 20 years.

A generic NER model might recognize the monetary amount, but it may not reliably distinguish whether that amount is the loan amount, property valuation, or existing debt.

This requires broader information extraction.

## **7. Information extraction**

Information extraction transforms unstructured content into specifically defined information.

The output typically follows a business schema.

For example, from:

> Customer requests a home loan of SGD 250,000 over 20 years. Income details were not provided.

We want:

```json
{
  "product_type": "HOME_LOAN",
  "requested_amount": 250000,
  "currency": "SGD",
  "tenure_months": 240,
  "monthly_income": null
}
```

This includes several operations:

- Entity detection.
- Relationship interpretation.
- Field assignment.
- Unit normalization.
- Missing-value handling.

### **7.1 Extraction versus NER**

| Dimension             | NER                   | Information extraction             |
| --------------------- | --------------------- | ---------------------------------- |
| Primary output        | Labeled text spans    | Structured fields or relationships |
| Example               | `SGD 250,000` = MONEY | `requested_amount = 250000`        |
| Source position       | Often preserved       | May be preserved                   |
| Normalization         | Not necessarily       | Often required                     |
| Complex relationships | Limited in basic NER  | Central capability                 |
| Common output         | Token/span labels     | JSON or records                    |

**NER can be one component of an extraction pipeline, but the two tasks are not identical.**

### **7.2 Schema-first extraction**

A reliable extraction design begins with the target schema.

```python
from typing import Literal
from pydantic import BaseModel, Field


class LoanApplication(BaseModel):
    product_type: Literal[
        "HOME_LOAN",
        "PERSONAL_LOAN",
        "OTHER"
    ]
    requested_amount: float | None = Field(
        default=None,
        ge=0
    )
    currency: str | None = None
    tenure_months: int | None = Field(
        default=None,
        ge=1
    )
    monthly_income: float | None = Field(
        default=None,
        ge=0
    )
```

A document extraction model can produce proposed field values.

Pydantic can validate their types and simple constraints.

However, schema validation cannot establish that the extracted values are faithful to the source document.

For sensitive workflows, preserve supporting spans or source references and validate critical fields.

### **7.3 Databricks implementation**

```mermaid
flowchart TD
    Doc["Input Document<br/>(PDF, scanned image, or form)"] --> Parse["Document Parsing<br/>(Extract layout, text & tables)"]
    Parse --> AI["Schema-Driven Extraction<br/>(ai_extract / Agent Bricks)"]
    AI --> Val["Schema & Evidence Validation<br/>(Types, ranges, citations)"]
    Val --> Delta[("Delta Table<br/>(Structured governed records)")]
    Val -.->|Low confidence| Review["Human-in-the-Loop Review"]
```


Databricks provides an **Information Extraction** capability within Agent Bricks. Its documentation describes extracting structured information from documents and text using defined schemas, including PDFs, images, and tables.

Current Databricks also supports task-oriented AI Functions, including `ai_extract`, and SQL/Python batch inference through `ai_query()`.

The architecture can be:

**Input document**

PDF, image, or text

**Document parsing**

Extract content and layout

**Information extraction**

Populate required fields

**Validation**

Check types, ranges, source evidence

**Delta table**

Persist approved structured results

### **7.4 Why not simply prompt an LLM to extract everything?**

A general-purpose LLM may work, but production requirements still include:

- Valid output structure.
- Correct field interpretation.
- Missing-value handling.
- Source traceability.
- PII protection.
- Cost and throughput.
- Consistent processing across document formats.

A specialized extraction workflow can reduce the burden of implementing some of these capabilities manually.

### **Exam takeaway**

When the business requirement says *identify named entities*, NER is a strong candidate.

When it says *populate structured business fields from unstructured documents*, consider information extraction with explicit schema validation.

# **Part IV — Summarization and Text Generation**

## **8. Summarization**

Summarization transforms a longer source into a shorter representation preserving information relevant to the task.

Given a document \\(D\\), a summarizer produces:

\\[ S=f(D) \\]

where \\(S\\) is a compressed representation of the source.

The important goal is not just shorter output.

It is shorter output **without losing essential meaning or introducing unsupported claims**.

### **8.1 Extractive summarization**

Extractive summarization selects existing sentences or passages from the source.

For example, consider:

> The bank revised its lending policy. The maximum home-loan tenure is 25 years. Exceptions require additional approval. Employees must use the latest approved application forms.

An extractive summarizer might select:

> The maximum home-loan tenure is 25 years. Exceptions require additional approval.

These sentences appear in the original text.

Advantages include higher surface-level traceability and less rewriting.

Disadvantages include awkward transitions, redundancy, and difficulty compressing complex meaning.

### **8.2 Abstractive summarization**

Abstractive summarization generates new wording that conveys the important content.

Example:

> The revised policy limits home loans to 25 years and requires separate approval for exceptions.

This sentence is newly composed.

A generative LLM is often well suited for abstractive summarization.

However, it may introduce unsupported interpretations or omit important qualifications.

### **8.3 Generic versus query-focused summarization**

A generic summary captures the major themes of the entire document.

A query-focused summary concentrates on information relevant to a particular question.

For example:

**Generic:** Summarize all changes to the lending policy.

**Query-focused:** Summarize only the changes affecting self-employed mortgage applicants.

The second request benefits from instructions that identify which information is relevant.

### **8.4 Summary length as a requirement**

A business request may specify:

- One sentence.
- Three bullet points.
- Maximum 100 words.
- Executive summary.
- Structured JSON.
- Plain-language explanation.

These are output constraints.

They should guide prompting, model selection, and validation.

### **Practical Databricks SQL example**

Databricks `ai_query()` can apply a supported model to rows in a table.

```sql

SELECT
    document_id,
    ai_query(
        'YOUR_CHAT_ENDPOINT',
        CONCAT(
            'Summarize this policy in one sentence. ',
            'Preserve material exceptions and do not ',
            'invent facts: ',
            policy_text
        )
    ) AS summary
FROM banking.prepared.policy_memos;

```

This assumes the named endpoint, table, and column exist and are accessible.

For large batch workloads, verify runtime prerequisites and compare the cost of AI inference against simpler techniques.

### **8.5 Summarization evaluation**

| Metric            | What it assesses                                |
| ----------------- | ----------------------------------------------- |
| Faithfulness      | Are claims supported by the source?             |
| Coverage          | Are important facts preserved?                  |
| Conciseness       | Is unnecessary detail omitted?                  |
| Readability       | Is the summary understandable?                  |
| Format compliance | Does it meet length and structure requirements? |
| ROUGE             | N-gram overlap with reference summaries         |

ROUGE can be helpful but does not fully capture semantic correctness.

A summary may be accurate despite using different wording from a reference.

Conversely, it may share many words with a source while misstating a key exception.

### **Exam takeaway**

If the requirement is to turn a paragraph into a single-sentence gist, the primary task is **summarization**.

Do not confuse summarization with sentence segmentation, classification, or general unrestricted text generation.

This distinction also appears in the official exam guide's sample material.

## **9. Text generation**

Text generation creates new content according to the supplied context and instructions.

Examples include:

- Drafting customer-service responses.
- Rewriting technical policies in plain language.
- Generating explanations.
- Producing formatted correspondence.
- Drafting technical documentation.
- Generating code.

Text generation is broad enough to include many specific tasks, but using a more precise task label helps choose the correct evaluation method.

### **9.1 Text-to-text generation**

Text-to-text models take text as input and produce transformed text.

Examples:

| Input                 | Output                        |
| --------------------- | ----------------------------- |
| Technical explanation | Simplified explanation        |
| English text          | Japanese translation          |
| Informal note         | Formal business communication |
| Unstructured request  | Structured response           |
| Long content          | Short summary                 |

Summarization is therefore often implemented using a text-generation model.

But the task *category* remains important.

### **9.2 Banking scenario: Customer explanation**

Input:

> The repayment schedule changed because the floating interest rate was revised.

Desired output:

> Explain the change clearly to the customer, using only the confirmed account facts.

This is natural-language generation conditioned on verified data.

A safe architecture would retrieve the relevant account information through authorized services and then produce the explanation.

The LLM should not calculate or invent interest amounts.

### **9.3 Constrained generation**

A production system often needs output restrictions.

For example:

```json
{
  "subject": "Repayment Schedule Update",
  "message": "Your repayment schedule has been updated...",
  "requires_review": true
}
```

Databricks supports structured outputs for compatible chat models using `response_format`, including JSON schema-based formats.

Structured outputs help control the response shape, but application code must still verify business logic and factual grounding.

### **Exam takeaway**

Use text generation when the desired output is new language.

Use classification or extraction when the primary objective is to produce defined labels or fields.

# **Part V — Question Answering, Embeddings, Semantic Search, and RAG**

## **10. Question answering**

Question answering (QA) is the task of producing an answer to a particular question.

There are several important forms.

### **10.1 Extractive question answering**

Extractive QA selects an answer span from the provided text.

Example:

Context:

> The maximum permitted home-loan tenure is 25 years.

Question:

> What is the maximum loan tenure?

Answer:

> 25 years

A specialized extractive QA model can identify the start and end positions of the answer.

The output is grounded in a specific span of the supplied text.

### **10.2 Generative question answering**

Generative QA produces an answer in natural language.

Using the same context, the model might answer:

> Under the supplied policy, the maximum home-loan tenure is 25 years.

The answer does not need to be an exact substring of the input.

### **10.3 Closed-book versus open-book QA**

| Closed-book QA                               | Open-book QA                             |
| -------------------------------------------- | ---------------------------------------- |
| Relies on prompt and learned model knowledge | Receives external evidence               |
| May lack current internal facts              | Can incorporate current source documents |
| No retrieval dependency                      | Retrieval or context-supply dependency   |
| Harder to provide source attribution         | Can support evidence-backed citations    |

A standalone LLM may be useful for general knowledge.

For current enterprise policies, open-book or retrieval-grounded QA is usually a more suitable starting design.

### **10.4 Question answering is not necessarily RAG**

Suppose a user pastes a short document into the prompt and asks a question about it.

The model can answer using that supplied document.

No external retrieval is required.

That is question answering with provided context, not necessarily a complete RAG pipeline.

RAG becomes relevant when the application retrieves external content to augment the question-answering process.

## **11. Embeddings**

An embedding transforms text into a numerical vector that captures learned features useful for tasks such as semantic similarity.

Conceptually:

\\[ e=f\_{\text{embed}}(x) \\]

where \\(x\\) is the input and \\(e\\) is its vector representation.

Consider:

- "What salary is required to qualify for a mortgage?"
- "Minimum income eligibility for home loans."

A suitable embedding model should represent these as semantically related, even though their vocabulary differs.

### **11.1 Embedding models do not directly answer questions**

An embedding model generally returns something like:

```json
[0.12, -0.43, 0.08, 0.91, ...]
```

This is not a natural-language answer.

It is a representation that can be compared with other vectors.

### **11.2 Embeddings support multiple tasks**

| Task            | Embedding use                          |
| --------------- | -------------------------------------- |
| Semantic search | Retrieve conceptually related passages |
| Clustering      | Group similar documents                |
| Deduplication   | Identify near-duplicate content        |
| Recommendation  | Find semantically similar items        |
| Classification  | Use vectors as classifier features     |
| RAG             | Retrieve evidence before generation    |

### **11.3 Practical Python example**

```python
from sentence_transformers import SentenceTransformer, util

model = SentenceTransformer(
    "sentence-transformers/all-MiniLM-L6-v2"
)
documents = [
    "Mortgage eligibility requires income verification.",
    "Home loan applicants must provide salary evidence.",
    "Employees must submit annual leave requests."
]
query = "What salary documents are required?"
document_vectors = model.encode(
    documents,
    convert_to_tensor=True
)
query_vector = model.encode(
    query,
    convert_to_tensor=True
)
scores = util.cos_sim(
    query_vector,
    document_vectors
)[0]
for index in scores.argsort(descending=True):
    print(
        float(scores[index]),
        documents[int(index)]
    )
```

This example uses a publicly available embedding model through a Python library.

It can run on suitable Databricks compute after dependencies are installed and model access is configured.

It is not an example of a Databricks-managed embedding endpoint.

## **12. Semantic search**

Semantic search retrieves content based on meaning rather than only exact text matching.

The usual pipeline is:

**User query**

**Query embedding**

**Vector similarity search**

**Ranked relevant passages**

### **12.1 Keyword versus semantic search**

Suppose the user searches for:

> Home loan salary requirement

The source document says:

> Mortgage applicants must demonstrate sufficient income.
