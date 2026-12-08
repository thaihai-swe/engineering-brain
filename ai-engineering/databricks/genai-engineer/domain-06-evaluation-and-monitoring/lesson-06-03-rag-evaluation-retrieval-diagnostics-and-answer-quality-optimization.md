---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 6 — Evaluation and Monitoring**

## **Lesson 6.3: RAG Evaluation, Retrieval Diagnostics, and Answer Quality Optimization**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · Chunking · Embeddings · AI Search · Hybrid retrieval · Reranking · MLflow 3 · Banking RAG · No knowledge checks

## **1. Our objective: Find the real cause of a bad RAG answer**

In Lesson 6.1, we established evaluation metrics and dataset design.

In Lesson 6.2, we implemented MLflow evaluation, built-in judges, custom scorers, and experiment comparisons.

Now we focus on diagnosing and improving **retrieval-augmented generation (RAG)**.

Our fictional **Enterprise Mortgage Policy Assistant** receives this question:

> For a self-employed mortgage applicant, what income evidence is required, and what happens if an exception is requested?

Assume the applicable fictional policy contains three requirements:

- **F1:** Self-employed applicants must provide specified income evidence.
- **F2:** Documentation exceptions require authorized, documented review.
- **F3:** An exception request does not automatically establish loan approval.

The model responds:

> Self-employed applicants must provide income evidence. Exceptions can be granted automatically.

This response is partly relevant but substantively wrong.

What should we change?

Perhaps the embedding model. Perhaps chunking. Maybe hybrid search or reranking. Maybe the generation prompt.

**We cannot identify the correct remedy from the final answer alone.**

We need to inspect every stage of the RAG execution.

### **The core principle**

**Optimize the earliest defective stage, then verify that the improvement survives the entire RAG pipeline.**

A better retrieval metric does not automatically guarantee a better answer, and a better answer score does not necessarily prove retrieval improved.

# **Part I — The Complete RAG Diagnostic Model**

```mermaid
flowchart TD
    subgraph DIAG["Decomposed RAG Diagnostic & Evaluation Pipeline"]
        A["1. Query Analysis & Intent Extraction"] --> B["2. AI Search Index Retrieval (Top-K)"]
        B --> C["3. Reranking (DatabricksReranker)"]
        C --> D["4. Context Assembly & Budget Truncation"]
        D --> E["5. LLM Model Inference & Reasoning"]
        E --> F["6. Citation Resolution & Guardrails"]
    end

    A -.->|Query Drift| M1["Evaluate: Query Ambiguity"]
    B -.->|Retrieval Miss| M2["Evaluate: Precision@K & Recall@K"]
    C -.->|Ordering Error| M3["Evaluate: MRR & NDCG@K"]
    D -.->|Lost in Middle| M4["Evaluate: Context Sufficiency"]
    E -.->|Hallucination| M5["Evaluate: Groundedness & Correctness"]
    F -.->|Phantom Citations| M6["Evaluate: Citation Support"]

    classDef stage fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef metric fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    class A,B,C,D,E,F stage;
    class M1,M2,M3,M4,M5,M6 metric;
```

## **2. Decompose the application**

**1. Source eligibility**

Is the correct approved policy available?

**2. Document parsing**

Were tables, headings and exceptions extracted faithfully?

**3. Chunking**

Were related facts preserved together or appropriately linked?

**4. Embedding**

Can the vector representation capture the query's meaning?

**5. Candidate retrieval**

Were relevant documents found at all?

**6. Ranking and reranking**

Did the most useful evidence appear high enough?

**7. Context assembly**

Did the required evidence reach the model?

**8. Generation**

Did the model faithfully use the supplied evidence?

**9. Response validation**

Were unsupported or incomplete claims caught?

Each stage can fail independently.

| Symptom                                           | Most relevant initial investigation                  |
| ------------------------------------------------- | ---------------------------------------------------- |
| Correct document missing entirely                 | Source ingestion, eligibility, index synchronization |
| Correct passage exists but is not retrieved       | Chunking, embeddings, search algorithm, filters      |
| Correct passage retrieved near bottom             | Ranking and reranking                                |
| Correct passage retrieved but not supplied to LLM | Context assembly and truncation                      |
| Correct evidence supplied but answer wrong        | Generation and prompt behavior                       |
| Answer cites unrelated passage                    | Citation-support validation                          |
| Answer uses superseded policy                     | Version applicability and source governance          |
| Answer includes unauthorized records              | Retrieval authorization and publication security     |

This is the diagnostic framework we will apply throughout the lesson.

## **3. Two evaluation layers**

RAG has two major evaluation layers.

**Retrieval evaluation**

Did the system retrieve and prioritize evidence useful for answering the question?

Precision\@K · Recall\@K · MRR · NDCG · Evidence coverage

**Generation evaluation**

Did the model use the available evidence to produce an appropriate answer?

Groundedness · Correctness · Completeness · Citations · Relevance

An intermediate layer—**context assembly**—connects them.

A retrieval system can return all relevant documents, yet the context assembler might drop the passage containing the critical exception.

This means the final answer fails even though retrieval recall looked excellent.

### **Exam relevance**

The official March 2026 exam guide includes choosing suitable quantitative metrics, evaluating agent performance with MLflow scoring and tracing, and incorporating expert feedback. 

We will go beyond metric definitions to the engineering reasoning required to select and optimize them.

# **Part II — Construct a Retrieval Ground Truth**

## **4. Define the actual evidence requirement**

For our mortgage-policy question, suppose the evaluated source corpus contains:

| Chunk | Content                                   | Relevance grade               |
| ----- | ----------------------------------------- | ----------------------------- |
| D1    | Self-employed income evidence             | 3                             |
| D2    | Exception-review procedure                | 3                             |
| D3    | General mortgage application introduction | 1                             |
| D4    | Credit-card marketing rules               | 0                             |
| D5    | Historical superseded mortgage procedure  | 0 for current-policy question |
| D6    | General underwriting background           | 2                             |

These grades are synthetic.

A grader uses the following scale, consistent with Databricks' current AI Search retrieval-quality evaluation:

| Grade | Interpretation                                  |
| ----- | ----------------------------------------------- |
| 3     | Highly relevant; directly answers the question  |
| 2     | Relevant; useful but may be incomplete          |
| 1     | Mentions the topic without materially answering |
| 0     | Not relevant                                    |

Databricks currently uses this four-point relevance scale in its built-in AI Search retrieval evaluator. 

### **Relevance is question-dependent**

D5 may be irrelevant or ineligible for a current-policy question.

But it could be essential for a historical query asking what rules applied on an earlier date.

Therefore, relevance labels must preserve:

```text
Question:
  How are self-employed documentation exceptions handled?

Observed response:
  Exceptions are automatic.

Retrieved documents:
  General self-employed income rules (no exception clause)
```

A passage is not inherently relevant or irrelevant independent of the question.

## **5. Relevance versus evidence sufficiency**

A retrieved document may be relevant but insufficient.

Suppose the retriever finds D1 but not D2.

D1 explains income documentation.

It is relevant, but the question also asks how exceptions are handled.

### **Distinguish three measurements**

**Document relevance:** Is this passage useful?

**Evidence recall:** Did the system retrieve all known required passages?

**Evidence sufficiency:** Does the selected context contain enough information to produce a complete answer?

An excellent top-ranked document can satisfy relevance without satisfying completeness.

### **Banking significance**

For policy explanations, an omitted exception may alter the meaning of the answer.

That is why a system should evaluate **required-fact coverage**, not merely similarity scores.

# **Part III — Retrieval Metrics in Depth**

## **6. A worked ranking example**

Suppose the top five results are:

```text
Rank 1 → D3: marginally relevant
Rank 2 → D1: highly relevant
Rank 3 → D4: irrelevant
Rank 4 → D2: highly relevant
Rank 5 → D6: relevant
```

For binary retrieval metrics, let relevance grades of 2 or 3 count as relevant.

The top five therefore contain three relevant passages: D1, D2 and D6.

Assume those are all three known relevant passages in the eligible corpus.

## **7. Precision\@K**

Precision\@K measures the proportion of the first K returned results that are relevant.

\\[ P\@K=\frac{\text{Relevant results in top K}}{K} \\]

For our example:

\\[ P\@5=\frac35=0.60 \\]

Interpretation: 60% of the top-five results are relevant.

### **What low precision suggests**

The context may contain excessive irrelevant material.

Possible remedies:

- Improve chunk boundaries.
- Use better embeddings.
- Enable hybrid retrieval if appropriate.
- Add a reranker.
- Improve applicability filtering.
- Reduce duplicate or noisy content.

But low precision alone does not identify which remedy is best.

## **8. Recall\@K**

Recall\@K measures the fraction of all known relevant passages appearing among the top K results.

\\[ R\@K= \frac{\text{Relevant results in top K}} {\text{All known relevant results}} \\]

With three relevant passages, all retrieved:

\\[ R\@5=\frac33=1.00 \\]

This shows a subtle but important result:

Precision\@5

# **60%**

Some unnecessary context

Recall\@5

# **100%**

All known relevant evidence found

The retriever has high recall but imperfect precision.

### **Why recall often matters for banking RAG**

Questions about exceptions, eligibility and documentation may require multiple passages.

Missing one mandatory passage can cause an incomplete answer.

However, recall depends on the quality and completeness of the reference relevance labels.

If the test set omitted a relevant passage, its reported recall may be misleading.

## **9. Mean Reciprocal Rank**

MRR measures how early the first relevant result appears.

For one query:

\\[ RR=\frac1{\text{Rank of first relevant result}} \\]

D1 first appears at rank 2:

\\[ RR=0.5 \\]

Across multiple queries:

\\[ MRR=\frac1N\sum\_{q=1}^{N}RR_q \\]

### **When MRR is useful**

It is useful when finding one answer-bearing passage near the top is sufficient.

### **Limitation**

MRR does not reward retrieving every required exception.

A result with the general rule ranked first and the exception missing could have MRR = 1.

For multi-fact banking answers, use recall, sufficiency and required-fact coverage alongside MRR.

## **10. Discounted Cumulative Gain and NDCG**

DCG rewards highly relevant passages appearing early.

Using grade \\(r_i\\) at rank \\(i\\):

\\[ DCG\@K= \sum\_{i=1}^{K} \frac{2^{r_i}-1}{\log_2(i+1)} \\]

NDCG normalizes the ranking against an ideal ordering:

\\[ NDCG\@K= \frac{DCG\@K}{IDCG\@K} \\]

### **Why graded ranking matters**

A passage that completely answers the question should receive more credit than one that merely mentions mortgage documentation.

NDCG considers both relevance grade and position.

### **Current Databricks nuance: DCG\@10**

Databricks' built-in AI Search retrieval-quality evaluator currently recommends **DCG\@10** as its primary retrieval-quality metric.

Why not only NDCG?

Because a ranking containing just a few useful results can have perfect ordering, even though another ranking supplies substantially more relevant information.

DCG retains the absolute amount of discounted relevance in the returned list; NDCG emphasizes ranking relative to the ideal order for the judged results. 

This is a particularly useful 2026 platform-specific distinction.

## **11. Metric-selection guide**

| Metric               | Best question                                     | Important limitation                     |
| -------------------- | ------------------------------------------------- | ---------------------------------------- |
| Precision\@K         | How much returned material is relevant?           | May reward returning too little evidence |
| Recall\@K            | Did we find all known required passages?          | Needs sufficiently complete labels       |
| MRR                  | How early is the first useful passage?            | Ignores later relevant passages          |
| NDCG\@K              | Are graded results in a good order?               | Can obscure absolute utility             |
| DCG\@K               | How much ranked evidence utility was returned?    | Depends on K and grading scale           |
| MAP\@K               | Are relevant documents consistently ranked early? | Requires relevance judgments             |
| Evidence sufficiency | Can the context support a complete answer?        | Often requires semantic assessment       |
| Fact coverage        | Are mandatory facts present in selected context?  | Requires reviewed expected facts         |

For our Mortgage Policy Assistant, **Recall\@K, graded ranking quality, retrieval sufficiency and mandatory-fact coverage** are particularly important.

No single retrieval metric is sufficient.

# **Part IV — Chunking Experiments**

## **12. Chunking defines the unit of retrieval**

A retriever usually does not search an entire policy document as one indivisible object.

Instead, the ingestion pipeline divides documents into chunks.

The chunking strategy determines what information is indexed together.

Consider this fictional policy:

```text
Section 4 — Self-employed applicants
  Paragraph 4.1: General evidence
  Paragraph 4.2: High-risk exceptions
  Paragraph 4.3: Low-documentation rules

If chunking splits across 4.2 mid-sentence:
  Chunk A: "...exceptions require documented review by the senior underwriter..."
  Chunk B: "...who must confirm income stability before approval is issued."

Neither chunk may contain the complete clause.
```

The query asks about documents **and** exceptions.

If chunking destroys the relationship among those sections, retrieval quality may deteriorate.

## **13. Small versus large chunks**

**Small chunks**

Income evidence requirement

Exception-review requirement

Approval limitation

Focused matching, but facts may be separated.

**Large chunks**

Income evidence requirement

Exception-review requirement

Approval limitation

Preserves relationships but introduces more text per result.

### **Small-chunk advantages**

- More precise semantic matching.
- Lower per-chunk token count.
- Less irrelevant text in each result.
- Potentially better fine-grained citations.

### **Small-chunk risks**

- Related conditions become disconnected.
- Headings may be separated from the clauses they qualify.
- More result slots may be needed to reconstruct a complete answer.
- Duplicate or overlapping chunks can crowd the top K.

### **Large-chunk advantages**

- More complete local context.
- Better preservation of section relationships.
- Potentially fewer retrieval calls to assemble a full answer.

### **Large-chunk risks**

- Embedding representation may dilute several topics.
- More input tokens per retrieved result.
- Increased context noise.
- Harder fine-grained citation attribution.

Neither strategy is universally optimal.

## **14. Compare chunking strategies experimentally**

A proposed experiment matrix:

| Strategy | Size           | Overlap          | Boundary rule     |
| -------- | -------------- | ---------------- | ----------------- |
| C1       | 256 tokens     | 32 tokens        | Fixed             |
| C2       | 512 tokens     | 64 tokens        | Fixed             |
| C3       | 1,024 tokens   | 128 tokens       | Fixed             |
| C4       | Variable       | Section-aware    | Heading/paragraph |
| C5       | Small children | Parent expansion | Hierarchical      |

These values are illustrative, not Databricks defaults.

### **Controlled experiment**

Keep constant:

```text
Source corpus
Chunking configuration
Index configuration
Evaluation questions
Scorer configuration
Candidate configurations (C1: small chunks, C2: large chunks)
```

Change only the chunking strategy initially.

Then inspect:

- Evidence recall.
- Graded relevance.
- Duplicate-content rate.
- Context sufficiency.
- Groundedness.
- Source-token usage.
- Latency.

### **Why changing everything at once is weak**

If we change chunking, embeddings and the generator simultaneously, a better result does not tell us which modification caused the improvement.

Controlled experiments preserve causal interpretability.

## **15. Boundary-preserving chunking**

For policy documents, section-aware chunking is often worth evaluating.

A chunk can preserve:

```text
Document title
Section heading
Parent document identifier
Revision
Effective date
Target audience
Permitted-for-RAG flag
```

### **Example**

Instead of embedding:

> Exceptions require documented review.

embed:

> Mortgage Policy — Self-employed applicants — Documentation exceptions: Exceptions require documented review.

The added heading gives the embedding model information about the clause's domain and applicability.

### **Caveat**

Adding excessive headers to every chunk can also increase token counts and cause irrelevant keyword overlap.

Evaluate the effect rather than assuming more metadata always helps.

## **16. Parent-child retrieval**

A useful advanced pattern separates retrieval precision from context completeness.

**Child chunks** are small and optimized for precise search.

**Parent sections** preserve enough neighboring context for generation.

**Query: Income evidence and exceptions**

Child A: Income

Child B: Exception

Child C: Approval

**Expand to approved parent section**

Income + Exception + Approval limitation

**Generate with complete authorized context**

### **Benefit**

The system can retrieve a specific child passage but supply a broader parent section containing related requirements.

### **Risk**

Parent expansion may include:

- Irrelevant information.
- Other policy versions.
- Restricted content.
- More tokens than the context budget allows.

The parent must pass the same source-eligibility and authorization rules as the child.

## **17. Python: Build section-aware chunks**

The following code illustrates a preprocessing contract rather than a complete PDF parser.

```python
from dataclasses import dataclass
import hashlib


@dataclass(frozen=True)
class PolicySection:
    document_id: str
    revision: str
    section_id: str
    heading: str
    body: str


def build_index_record(
    section: PolicySection
) -> dict:
    text = (
        f"{section.heading}\n"
        f"{section.body}"
    )
    identifier = hashlib.sha256(
        (
            section.document_id
            + "|"
            + section.revision
            + "|"
            + section.section_id
        ).encode("utf-8")
    ).hexdigest()
    return {
        "chunk_id": identifier,
        "document_id": section.document_id,
        "document_revision": section.revision,
        "section_id": section.section_id,
        "chunk_text": text
    }
```

This provides stable identifiers for section revisions.

### **Production considerations**

If source text changes without a revision update, the ID would not reveal that change.

A production record should also contain a content hash and a source-publication revision.

A document parser must preserve:

- Tables.
- Footnotes.
- Effective dates.
- Exceptions.
- Cross-references.
- Source classification.

Chunk quality cannot exceed the fidelity of the parsed source.

# **Part V — Embedding Model Experiments**

## **18. What an embedding model contributes**

An embedding model transforms text into a vector representation.

\\[ e = f\_{\text{embed}}(text) \\]

Semantic retrieval compares the query representation to the indexed document vectors.

For normalized embeddings, cosine similarity is commonly expressed as:

\\[ \operatorname{cos}(q,d) = \frac{q\cdot d}{\\|q\\|\\|d\\|} \\]

A high score indicates geometric similarity in the embedding space.

It is not automatically a calibrated probability that the passage answers the question.

### **Banking example**

Query:

> What happens when income documents are insufficient?

Relevant policy:

> Incomplete earnings evidence requires referral for documented exception review.

A good embedding model may match the semantic relationship even without identical wording.

A weaker domain representation may miss it.

## **19. Different models can rank the same corpus differently**

Embedding Model E1 may be strong on general English paraphrases.

Embedding Model E2 may better capture domain terms:

```text
LTV
DTI
FICO
Escrow
ARM
```

But a domain-oriented model is not automatically better.

It might perform worse on multilingual queries, document titles or unusual writing styles.

### **Evaluate by use case**

Compare performance on:

| Cohort                     | What it tests                                 |
| -------------------------- | --------------------------------------------- |
| Plain-language paraphrases | Semantic equivalence                          |
| Exact policy identifiers   | Keyword/domain term matching                  |
| Exceptions                 | Complex multi-clause meaning                  |
| Historical policy          | Effective dates and version-specific language |
| Multilingual questions     | Supported-language retrieval                  |
| Short ambiguous requests   | Query interpretation                          |
| Long questions             | Embedding stability and query truncation      |

A strong evaluation should include difficult domain cases rather than only popular generic retrieval benchmarks.

## **20. A critical migration detail**

Changing embedding models usually means changing the vector representation.

If E1 produces 768-dimensional vectors and E2 produces 1,024-dimensional vectors, those vectors are not interchangeable in one ordinary embedding space.

Even when two models produce the same dimensions, their coordinate meanings may differ.

### **Correct migration approach**

```mermaid
flowchart TD
    A["Current Index using E1"] --> B["Build Candidate Index using E2"]
    B --> C["Embed Equivalent Source Corpus"]
    C --> D["Evaluate Same Question Set"]
    D --> E["Verify Compatibility, Latency & Cost"]
    E --> F["Controlled Production Promotion"]

    classDef step fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    class A,B,C,D,E,F step;
```

Do not compare query vectors from E2 against document vectors generated by E1 and assume similarity remains meaningful.

### **Record in the manifest**

```text
Embedding model identity
Embedding revision
Dimension
Normalization assumptions
Source publication revision
Index configuration
```

Databricks supports both managed embedding generation and precomputed embeddings for suitable AI Search index types. 

## **21. Embedding evaluation versus generator evaluation**

To isolate embedding quality:

Keep the generation model and prompt fixed.

Change the embedding/index configuration.

Measure retrieval directly before evaluating the final answer.

### **Why both levels matter**

Suppose E2 improves Recall\@10 from 88% to 95%.

That is promising.

But if E2 also introduces many irrelevant passages, generation might become worse.

We therefore evaluate:

\\[ \text{Embedding} \rightarrow \text{Retrieval} \rightarrow \text{Context} \rightarrow \text{Answer} \\]

Improvement at one stage must be validated downstream.

# **Part VI — Vector, Keyword, Hybrid and Reranking**

```mermaid
flowchart TD
    START{"What characterizes user queries and corpus terms?"}
    START -- "Conceptual similarity, synonyms, paraphrased questions" --> DENSE["1. Dense Vector Search (ANN)<br/>• Captures semantic meaning<br/>• Fails on exact serial numbers, acronyms, or codes"]
    START -- "Exact keywords, acronyms, table codes (e.g. 'LTV', 'Section 4.2')" --> BM25["2. Keyword / Full-Text Search (BM25)<br/>• Matches exact terms & identifiers<br/>• Fails on conceptual synonyms"]
    START -- "Enterprise mixed queries (both conceptual terms & specific codes)" --> HYBRID["3. Hybrid Search (Dense + Sparse Reciprocal Rank Fusion)<br/>• Combines semantic breadth with keyword precision<br/>• Highly recommended baseline for banking RAG"]

    HYBRID --> RERANK{"Is high precision in Top-3 essential & context window limited?"}
    RERANK -- "Yes (High Stakes)" --> HYBRID_RR["4. Hybrid Search + Cross-Encoder Reranker<br/>• Computes deep query-passage cross-attention<br/>• Reorders top candidates to place critical clauses at Rank 1-2<br/>• Trade-off: ~100-150ms additional latency"]
    RERANK -- "No (Strict Latency SLA < 100ms)" --> HYBRID

    classDef start fill:#eff6ff,stroke:#3b82f6,stroke-width:1px,color:#1e40af;
    classDef strat fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef best fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46,font-weight:bold;
    class START,RERANK start;
    class DENSE,BM25,HYBRID strat;
    class HYBRID_RR best;
```

## **22. Four retrieval choices**

As of November 2026, Databricks AI Search supports approximate nearest-neighbor (ANN), hybrid, and full-text retrieval, with reranking for supported configurations. Full-text and some associated capabilities remain in Beta. 

| Strategy          | Main strength                                                | Common limitation                    |
| ----------------- | ------------------------------------------------------------ | ------------------------------------ |
| ANN vector search | Semantic paraphrase matching                                 | Can miss exact codes and identifiers |
| Keyword/full-text | Exact terminology and literal matching                       | May miss paraphrases                 |
| Hybrid            | Combines lexical and semantic evidence                       | More configuration/compute           |
| Reranking         | Improves candidate ordering through deeper relevance scoring | Cannot recover unselected documents  |

### **Banking example**

Question:

> Explain exception procedure MORT-EXC-204.

Exact identifier matching matters.

A keyword or hybrid search may be useful.

Question:

> What can staff do if normal income evidence is unavailable?

Semantic retrieval may find policy wording that uses different words.

Hybrid search can capture both patterns, depending on the corpus.

## **23. Hybrid search**

A hybrid retriever combines candidate evidence from semantic and lexical retrieval.

Conceptually:

```text
User question:
  "What is the maximum LTV for self-employed cash-out refinance?"

Dense semantic search finds:
  General self-employed income verification rules.

Keyword/BM25 search finds:
  Cash-out refinance table with explicit LTV limits.
```

Databricks documents hybrid search and rank-fusion behavior in AI Search. 

One common fusion idea is reciprocal rank fusion:

\\[ RRF(d)= \sum\_{j=1}^{m} \frac{1}{k+r_j(d)} \\]

where \\(r_j(d)\\) is the document's rank in retrieval method \\(j\\), and \\(k\\) is a smoothing constant.

The formula illustrates rank fusion; it should not be treated as a user-configurable guarantee of the exact internals of every Databricks search mode.

### **Trade-off**

Hybrid retrieval may improve exact-identifier coverage and semantic recall.

But it does not guarantee improvement for every question type.

Evaluate it against ANN and full-text on the same case set.

## **24. Reranking**

A reranker takes an initial candidate list and assesses query–document relevance more deeply.

**Initial retrieval: 20 candidates**

**Reranker**

Reassess relevance using query and candidate content

**Final ranked evidence: top 5**

**Context assembly**

### **Why reranking helps**

Initial vector retrieval is designed for efficient candidate discovery.

A reranker can use richer query–document comparisons to move truly useful passages higher.

### **Why reranking cannot solve everything**

If the required passage is absent from the candidate set, reranking cannot put it into the final context.

This is a **candidate-recall ceiling**.

When evidence is missing entirely, investigate first-stage retrieval before tuning the reranker.

## **25. Current Databricks reranker behavior**

The AI Search SDK supports a Databricks reranker through `DatabricksReranker`.

Its configuration can select columns used by the reranker.

The current documentation explains that:

- Returned columns and reranking columns are configured separately.
- `num_results` controls the final result count.
- The service determines the candidates considered for reranking.
- The order of reranking columns matters.
- Only the first 2,000 characters of the concatenated reranking-column content are considered. 

### **Why the 2,000-character limit matters**

Suppose the relevant exception appears near the end of a long parent document.

If the selected reranking fields place several long metadata values before the important policy text, the reranker may not examine the exception.

The model can then assign a poor relevance score despite the passage being present in the source.

This creates a new reason to test chunking and column ordering together.

## **26. Python: Query AI Search**

Databricks' current Python package is `databricks-ai-search`, using `AISearchClient`. The existing Vector Search terminology remains in some API paths for compatibility. 

```python
from databricks.ai_search.client import (
    AISearchClient
)

client = AISearchClient()
index = client.get_index(
    index_name=(
        "banking.serving."
        "general_policy_index"
    )
)
question = (
    "What happens when required income "
    "evidence is unavailable?"
)
ann_results = index.similarity_search(
    query_text=question,
    columns=[
        "chunk_id",
        "chunk_text",
        "document_revision"
    ],
    num_results=10,
    query_type="ann"
)
hybrid_results = index.similarity_search(
    query_text=question,
    columns=[
        "chunk_id",
        "chunk_text",
        "document_revision"
    ],
    num_results=10,
    query_type="hybrid"
)
```

This assumes:

- The named index exists.
- The index supports the chosen query types.
- Query-text embedding is configured as required.
- The execution identity has query permissions.
- The indexed columns match the request.
- The corpus is already approved and sanitized.

The calls return structured index-query results that must be parsed according to the SDK's response schema.

## **27. Python: Hybrid search with reranking**

```python
from databricks.ai_search.reranker import (
    DatabricksReranker
)

reranked = index.similarity_search(
    query_text=question,
    columns=[
        "chunk_id",
        "chunk_text",
        "section_title",
        "document_revision"
    ],
    num_results=10,
    query_type="hybrid",
    reranker=DatabricksReranker(
        columns_to_rerank=[
            "section_title",
            "chunk_text"
        ]
    ),
    debug_level=1
)
```

This follows the current Databricks AI Search reranker pattern. 

### **Why include **`section_title`** first?**

It may help the reranker understand which policy section the chunk belongs to.

But because field order and character limits matter, this is an experimental choice, not a guaranteed improvement.

Evaluate an alternative that uses only `chunk_text` or reverses the order when appropriate.

### **Read the debug information**

The query debug information can include latency associated with reranking.

That lets us quantify the quality improvement against its operational cost.

# **Part VII — Databricks Built-in AI Search Evaluation**

## **28. A newer 2026 capability worth knowing**

In addition to building your own retrieval evaluation harness, Databricks now offers **built-in AI Search retrieval-quality evaluation**, documented as Beta.

It can:

1. Sample indexed documents and generate evaluation queries.
2. Compare ANN, hybrid and full-text search.
3. Compare strategies with and without reranking.
4. Use an LLM judge to assess query–document relevance.
5. Produce metrics and confidence intervals.

This capability is available for supported **managed Delta Sync AI Search indexes**. 

### **Why this changes the workflow**

Previously, an engineer might need to write the entire retrieval benchmark manually.

The built-in evaluation provides a useful first comparison of retrieval algorithms.

However, it does not eliminate the need for the bank's reviewed domain-specific evaluation set.

Automatically generated questions may not cover mandatory exception scenarios or rare historical policy cases.

## **29. How to use the built-in evaluator**

For a supported index, the Databricks UI provides an **Evaluate search quality** action on the index page.

The evaluator runs strategies against a common query set and presents a results dashboard.

The documented outputs include:

| Output                | Purpose                                      |
| --------------------- | -------------------------------------------- |
| DCG\@10               | Overall graded retrieval utility             |
| NDCG\@K               | Ranking quality relative to ideal ranking    |
| Precision\@K          | Proportion of useful results                 |
| Recall\@K             | Known relevant evidence coverage             |
| MRR                   | Rank of the first useful result              |
| MAP\@K                | Ranking quality across relevant documents    |
| Average relevance     | Mean judge-assessed grade                    |
| Confidence intervals  | Uncertainty in estimated metrics             |
| Worst-query breakdown | Identify specific retrieval failure patterns |

Databricks recommends DCG\@10 as a primary retrieval metric for this tool, while also presenting other metrics for complementary analysis. 

### **Governance nuance**

The evaluation job and dashboard inherit relevant Unity Catalog index permissions.

Users with appropriate query access can start evaluations and inspect results.

Because the evaluator processes indexed content and uses a judge, treat its generated queries, retrieved results and evaluation artifacts according to the corpus's data classification.

## **30. Interpret search-strategy results**

Suppose the built-in evaluator produces this hypothetical comparison:

| Strategy          | DCG\@10 | Recall\@10 | p95 retrieval latency |
| ----------------- | ------- | ---------- | --------------------- |
| ANN               | 16.2    | 82%        | 90 ms                 |
| Hybrid            | 20.8    | 91%        | 135 ms                |
| ANN + reranker    | 21.1    | 84%        | 270 ms                |
| Hybrid + reranker | 24.0    | 93%        | 320 ms                |

All metrics are synthetic.

### **Initial interpretation**

Hybrid appears to improve evidence coverage.

Reranking improves ranked evidence utility.

But the hybrid-reranker combination adds latency.

### **What should happen next?**

Evaluate the same configurations in the full RAG application.

A 320 ms retrieval time may be acceptable if the answer's exception coverage improves materially and the end-to-end SLO still passes.

Alternatively, the application may already be close to its latency limit.

### **Key principle**

**A search-system metric is an intermediate performance measure, not a final release decision.**

# **Part VIII — Context Precision, Recall and Sufficiency**

## **31. Retrieval results are not identical to model context**

Suppose the retriever returns ten passages.

The context assembler may select only five because of token constraints.

The model then receives a smaller collection than the retrieval result set.

We should distinguish:

```text
Candidate retrieval
Reranking
Top-K selection
Token budget constraint
Context assembly
Model prompt context
```

Each boundary may affect completeness.

### **Example**

Top ten retrieved passages contain F1, F2 and F3.

But context assembly retains only the first five, which contain F1 and F3.

The response omits F2.

The retrieval system found the exception, but the generation model never saw it.

The failure is context assembly rather than first-stage retrieval.

## **32. Context precision**

Context precision is the degree to which the supplied context consists of useful evidence.

A simple binary proxy is:

\\[ \text{Context Precision} = \frac{\text{Useful supplied chunks}} {\text{All supplied chunks}} \\]

For eight supplied chunks, five useful:

\\[ \frac58=62.5\\% \\]

This is a coarse proxy.

More sophisticated context-precision metrics can incorporate ranking, semantic relevance or claim-level utility.

### **Why context precision matters**

Low context precision can increase:

- Model input tokens.
- Irrelevant content.
- Distraction from important exceptions.
- Prompt-processing latency.
- Opportunity for conflicting or malicious text.

Higher precision is useful, provided mandatory evidence remains available.

## **33. Context recall**

Context recall measures how much required answer evidence is present in the final context.

A practical fact-based formulation is:

\\[ \text{Context Fact Recall} = \frac{\text{Required facts supported by context}} {\text{All required facts}} \\]

Suppose the required facts are:

```text
F1 Income evidence
F2 Documented exception review
F3 Explicit supervisory approval
```

If the selected context supports F1 and F3 only:

\\[ \text{Context Fact Recall}=\frac23 \\]

Even if every supplied passage is useful, the context is still incomplete.

### **Why context recall differs from document recall**

One document may contain several required facts.

Several documents may contain duplicate versions of one fact.

A document-level recall metric and a fact-level context recall metric are not identical.

For compliance-sensitive policy explanations, fact-level coverage can be especially valuable.

## **34. Retrieval sufficiency**

Context sufficiency asks:

> Could a competent responder produce the required answer using only this retrieved context?

This is stronger than asking whether the passages are topically related.

A passage about self-employed documentation may be relevant but omit the exception-review process.

### **MLflow distinction**

`RetrievalRelevance` judges whether retrieved material is relevant.

`RetrievalSufficiency` judges whether that material contains the necessary information relative to expected facts.

`RetrievalGroundedness` assesses whether the generated answer is supported by retrieved evidence.

Databricks documents these as distinct built-in judges. 

## **35. A diagnostic matrix for RAG**

| Retrieval sufficient? | Answer grounded? | Likely interpretation                                            |
| --------------------- | ---------------- | ---------------------------------------------------------------- |
| Yes                   | Yes              | Check correctness and completeness against reviewed expectations |
| Yes                   | No               | Generation introduced unsupported information                    |
| No                    | Yes              | Model may faithfully summarize incomplete evidence               |
| No                    | No               | Retrieval/context and generation are both problematic            |

### **The most subtle case**

**Retrieval insufficient + answer grounded.**

This can produce a polished answer that is perfectly faithful to the evidence it received but omits an important requirement.

For our mortgage assistant, this is a major reason to evaluate sufficiency and required-fact coverage separately from groundedness.

## **36. Python: Deterministic context fact coverage**

For a controlled benchmark, assume each approved chunk has reviewed fact labels.

```python
def context_fact_recall(
    selected_chunk_ids: list[str],
    chunk_fact_labels: dict[str, set[str]],
    required_facts: set[str]
) -> float:
    if not required_facts:
        raise ValueError(
            "Expected facts are required"
        )
    covered = set()
    for chunk_id in selected_chunk_ids:
        covered.update(
            chunk_fact_labels.get(
                chunk_id, set()
            )
        )
    return len(
        covered & required_facts
    ) / len(required_facts)
```

### **Example**

```python
labels = {
    "D1": {"F1"},
    "D2": {"F2", "F3"},
    "D3": {"F1"}
}
```

Result:

```text
0.3333333333333333
```

The final context supports only one of three required facts.

### **Important assumption**

The chunk-to-fact labels must be independently established or reviewed.

A model-generated assertion that a chunk supports a fact is not equivalent to verified ground truth.

# **Part IX — Citation Support and Answer Quality**

## **37. Citation identity versus citation support**

Our response may be:

```json
{
  "claim": "Self-employed documentation exceptions require senior underwriter review.",
  "cited_chunk_ids": ["CHUNK-4021"]
}
```

D2 genuinely exists.

But D2 says exceptions require documented review.

The citation is valid as an identifier, yet it contradicts the answer.

We need two separate checks.

**Citation identity:** Does the cited evidence exist and belong to the allowed evidence set?

**Citation support:** Does the source actually substantiate the claim?

### **Third check: Source applicability**

A citation may faithfully support an outdated policy statement.

For a current-policy request, it may still be unacceptable because the source is not applicable.

## **38. Claim-level validation**

A response can contain multiple claims.

Suppose the model says:

> Self-employed applicants must supply income evidence. Exceptions require documented review. All exception requests are approved within one day.

The first two claims may be supported.

The final claim may be invented.

An answer-level groundedness score might detect the unsupported claim, but precise diagnosis benefits from claim-level mapping.

### **Proposed representation**

```json
{
  "case_id": "MORTGAGE-082",
  "question": "Are self-employed exceptions granted automatically?",
  "claims": [
    {
      "claim": "Exceptions are not automatic.",
      "cited_chunk": "CHUNK-4021",
      "citation_valid": true,
      "source_status": "APPROVED",
      "supports_claim": true
    },
    {
      "claim": "Supervisory review is mandatory.",
      "cited_chunk": "CHUNK-4022",
      "citation_valid": true,
      "source_status": "APPROVED",
      "supports_claim": true
    }
  ]
}
```

This is a synthetic proposed output contract, not a built-in MLflow schema.

### **What to validate**

- Each material claim has appropriate evidence.
- Cited passages exist.
- Cited passages support the claim.
- Source versions are applicable.
- Required exceptions are not omitted.
- Unsupported claims are rejected or clearly qualified.

## **39. Groundedness does not guarantee correctness**

Imagine the index contains an obsolete document stating a fictional threshold of 80%.

The current approved document states 75%.

The model retrieves the obsolete source and faithfully answers 80%.

The answer may score well on groundedness relative to the retrieved context.

But it is incorrect for the current applicable policy.

### **Required independent control**

Check:

```text
document_revision
audience_domain
effective_from
effective_to
permitted_for_rag
```

before treating the passage as authoritative.

This is why source governance from Domain 5 remains essential during RAG optimization.

# **Part X — MLflow Trace-Based Root Cause Analysis**

## **40. Why traces are essential**

A final answer tells us what the application returned.

A trace tells us how it arrived there.

For our mortgage-policy assistant:

```mermaid
flowchart TD
    ROOT["mortgage_answer (Root Trace)"] --> S1["1. validate_input"]
    ROOT --> S2["2. authorize_policy_domain"]
    ROOT --> S3["3. retrieve_policy [span_type='RETRIEVER']"]
    S3 --> S3_1["AI Search query (Vector / Hybrid API)"]
    ROOT --> S4["4. rerank (DatabricksReranker)"]
    ROOT --> S5["5. assemble_context"]
    ROOT --> S6["6. generate_answer (Foundation Model API)"]
    ROOT --> S7["7. validate_citations"]
    ROOT --> S8["8. finalize_response"]

    classDef root fill:#f8fafc,stroke:#3b82f6,stroke-width:2px,color:#0f172a,font-weight:bold;
    classDef span fill:#f8fafc,stroke:#3b82f6,stroke-width:1px,color:#0f172a;
    classDef ret fill:#ecfdf5,stroke:#10b981,stroke-width:2px,color:#065f46;
    class ROOT root;
    class S1,S2,S4,S5,S6,S7,S8 span;
    class S3,S3_1 ret;
```

The trace should preserve enough information to answer:

- Which source chunks were retrieved?
- In what order?
- Which chunks reached the model?
- Which model configuration was used?
- What final answer was generated?
- Which validation checks passed or failed?
- Which stage consumed most latency?

### **Privacy requirement**

Do not capture unredacted customer records merely to simplify debugging.

Apply appropriate trace redaction and access controls.

## **41. Instrument the retrieval stage**

MLflow's RAG judges require a trace with a retrieval span marked as `RETRIEVER`. 

```python
import mlflow
from mlflow.entities import Document


@mlflow.trace(
    name="retrieve_mortgage_policy",
    span_type="RETRIEVER"
)
def retrieve_mortgage_policy(
    question: str,
    authorized_domain: str
) -> list[Document]:
    rows = approved_retrieval_adapter(
        question=question,
        domain=authorized_domain
    )
    return [
        Document(
            id=row["chunk_id"],
            page_content=row["chunk_text"],
            metadata={
                "document_id": row["document_id"],
                "revision": row["revision"]
            }
        )
        for row in rows
    ]
```

`approved_retrieval_adapter` represents an existing authorized search implementation.

The function should return only content the application is permitted to retrieve.

### **Why use **`Document`**?**

It provides structured evidence associated with the retriever span.

The evaluation framework can then inspect retrieved context rather than infer it from the final answer.

## **42. Instrument context assembly separately**

Retrieval and context selection are different operations.

```python
@mlflow.trace(
    name="assemble_policy_context"
)
def assemble_policy_context(
    documents: list[Document],
    max_chars: int = 12000
) -> str:
    blocks = []
    remaining = max_chars
    for document in documents:
        block = (
            f"Evidence: {document.id}\n"
            f"{document.page_content}\n"
        )
        if len(block) > remaining:
            break
        blocks.append(block)
        remaining -= len(block)
    return "\n".join(blocks)
```

This is deliberately a simple character-budget illustration.

A production context assembler should use actual token budgeting, appropriate evidence prioritization, deduplication, source eligibility and preservation of mandatory facts.

### **Why trace this stage?**

Suppose the correct chunk was retrieved but omitted because the earlier chunks consumed the budget.

A retrieval trace alone might look healthy.

The context assembly trace reveals the loss.

## **43. End-to-end traced RAG function**

```python
@mlflow.trace(
    name="mortgage_rag_answer"
)
def answer_mortgage_policy(
    question: str,
    authorized_domain: str
) -> dict:
    evidence = retrieve_mortgage_policy(
        question=question,
        authorized_domain=authorized_domain
    )
    context = assemble_policy_context(
        evidence
    )
    response = generate_grounded_answer(
        question=question,
        context=context
    )
    return validate_policy_response(
        response=response,
        evidence=evidence
    )
```

This is a workflow skeleton; the generation and validation functions are application code.

### **Diagnostic sequence**

If the final answer fails:

1. Inspect the original source and approved revision.
2. Inspect the retriever span.
3. Inspect reranked order, where applicable.
4. Inspect selected context.
5. Inspect the model's answer.
6. Inspect citation and business validation.
7. Fix the earliest defective stage.

This is more effective than blindly increasing retrieval K or changing the generator.

# **Part XI — MLflow Built-in RAG Judges**

## **44. Three crucial retrieval judges**

Databricks provides these MLflow GenAI RAG judges:

| Judge                   | Evaluates                                               | Requires reviewed ground truth? |
| ----------------------- | ------------------------------------------------------- | ------------------------------- |
| `RetrievalRelevance`    | Whether retrieved passages are relevant                 | No                              |
| `RetrievalGroundedness` | Whether the response is supported by retrieved evidence | No                              |
| `RetrievalSufficiency`  | Whether retrieved evidence contains the required facts  | Yes                             |

All three require appropriate retrieved evidence in MLflow traces. 

### **Important nuance**

A judge's conclusion is an evaluation estimate.

It may be imperfect, particularly on specialized banking language.

For critical exception requirements, use reviewed reference facts and appropriate deterministic or human validation in addition to LLM judges.

## **45. Evaluate the complete RAG application**

Assume `answer_mortgage_policy` is implemented and produces compatible traces.

```python
import mlflow
from mlflow.genai.scorers import (
    Correctness,
    RelevanceToQuery,
    RetrievalRelevance,
    RetrievalGroundedness,
    RetrievalSufficiency
)

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/mortgage-rag-evaluation"
)

evaluation_data = [
    {
        "inputs": {
            "question": (
                "What income evidence and "
                "exception review are required?"
            )
        },
        "expectations": {
            "expected_facts": [
                "Income evidence is required",
                "Exceptions require documented review",
                "Exceptions do not automatically approve a loan"
            ]
        }
    }
]


def predict_fn(question: str) -> str:
    result = answer_mortgage_policy(
        question=question,
        authorized_domain="GENERAL_POLICY"
    )
    return result["answer"]


results = mlflow.genai.evaluate(
    data=evaluation_data,
    predict_fn=predict_fn,
    scorers=[
        Correctness(),
        RelevanceToQuery(),
        RetrievalRelevance(),
        RetrievalGroundedness(),
        RetrievalSufficiency()
    ]
)
```

The facts and domain are fictional.

The code requires a configured Databricks environment, an implemented application, an accessible judge model and valid retrieval traces.

Databricks documents this general `mlflow.genai.evaluate()` approach for RAG applications. 

## **46. Understand different scorer outcomes**

Suppose the result is:

| Metric                 | Hypothetical result |
| ---------------------- | ------------------- |
| Retrieval relevance    | Pass                |
| Retrieval sufficiency  | Fail                |
| Retrieval groundedness | Pass                |
| Correctness            | Fail                |
| Answer relevance       | Pass                |

This pattern tells us something useful.

The retrieved evidence was relevant, and the model used it faithfully.

However, the context lacked information required for the complete correct answer.

### **Likely investigation**

- Did retrieval miss the exception?
- Was the exception ranked too low?
- Did context assembly truncate it?
- Was the correct source excluded by a filter?
- Is the expected-fact reference applicable?

A larger generator may not solve the failure if the required evidence is absent.

## **47. Trace evaluation versus independent retrieval evaluation**

There are two complementary approaches.

**Databricks AI Search retrieval evaluation:** Compares search algorithms directly, including ranking utility.

**MLflow RAG evaluation:** Examines the application execution and relationship between retrieved context and generated response.

| Capability                               | AI Search evaluator               | MLflow RAG evaluation                       |
| ---------------------------------------- | --------------------------------- | ------------------------------------------- |
| ANN vs hybrid comparison                 | Direct support                    | Through separate application configurations |
| Reranking comparison                     | Direct support                    | Through separate runs                       |
| DCG\@10 and related metrics              | Direct support                    | Can implement/customize                     |
| Generated answer quality                 | Not its main purpose              | Core capability                             |
| Retrieval sufficiency for expected facts | Requires supplementary assessment | Built-in judge                              |
| Tool and prompt behavior                 | No                                | Via traces and scorers                      |
| End-to-end release comparison            | Partial                           | Yes                                         |

Use both where appropriate.

One diagnoses retrieval quality; the other measures full application behavior.

# **Part XII — Controlled A/B Experiments**

## **48. Why controlled comparisons matter**

Suppose we change:

```text
Chunk size
Embedding model
Query type (ANN vs Hybrid)
Reranker
Top-K
Prompt instructions
Generator model
```

and quality improves.

We still do not know which modification contributed.

A good experiment isolates variables.

### **Proposed experiment matrix**

| Candidate    | Chunks | Embedding | Retrieval | Reranker | K  |
| ------------ | ------ | --------- | --------- | -------- | -- |
| A — Baseline | 512    | E1        | ANN       | No       | 5  |
| B            | 512    | E1        | Hybrid    | No       | 5  |
| C            | 512    | E1        | Hybrid    | Yes      | 5  |
| D            | 256    | E1        | Hybrid    | Yes      | 5  |
| E            | 512    | E2        | Hybrid    | Yes      | 5  |
| F            | 512    | E1        | Hybrid    | Yes      | 10 |

The settings are synthetic.

### **Recommended progression**

First compare retrieval algorithms with fixed chunking and embeddings.

Then assess reranking.

Then experiment with chunking and embedding alternatives.

Finally compare generation and context assembly under a small shortlist of viable retrieval configurations.

This order isn't mandatory, but it simplifies root-cause attribution.

## **49. Hold the right variables constant**

For fair comparison, preserve:

```text
Same question IDs
Same ground-truth relevance labels
Same source corpus snapshot
Same evaluator configuration
Same evaluation run timestamps / tracking workspace
```

For embedding experiments, a different index is expected, but the source corpus should represent equivalent eligible content.

### **Why source synchronization matters**

Suppose candidate B has an index containing a newly approved policy that baseline A lacks.

Its better answer may come from a fresher corpus, not a superior retrieval algorithm.

Record index and source revisions.

## **50. Compare retrieval candidates**

A proposed synthetic result:

Illustrative retrieval recall by configuration

Percent of labeled relevant passages recovered in top 5.

0%25%50%75%100%ANNHybridHybrid + rerankSmaller chunksEmbedding E2

This suggests E2 may perform best on Recall\@5.

But do not select it immediately.

It might:

- Cost more to embed the corpus.
- Have slower query latency.
- Perform worse on historical cases.
- Introduce more duplicate chunks.
- Require a separate index migration.
- Regress on exact policy identifiers.

A useful optimization requires multi-dimensional evaluation.

## **51. Paired case-level analysis**

Compare candidate results on the same questions.

```python
def compare_retrieval_hits(
    baseline: dict[str, set[str]],
    candidate: dict[str, set[str]],
    required_by_case: dict[str, set[str]]
) -> dict:
    improved = []
    regressed = []
    for case_id, required in required_by_case.items():
        if not required:
            continue
        old_score = len(
            baseline[case_id] & required
        ) / len(required)
        new_score = len(
            candidate[case_id] & required
        ) / len(required)
        if new_score > old_score:
            improved.append(case_id)
        elif new_score < old_score:
            regressed.append(case_id)
    return {
        "improved_cases": improved,
        "regressed_cases": regressed
    }
```

This function assumes all required case IDs exist in both result dictionaries and that the values represent consistent retrieval units.

### **Why this helps**

A candidate can improve average recall while missing a particularly important exception case.

The paired analysis identifies that regression for investigation.

## **52. Statistical interpretation**

If a candidate increases Recall\@5 from 88% to 90% on a small dataset, the difference may not be reliable.

The uncertainty depends on:

- Number of independent evaluated questions.
- Variability in case difficulty.
- Whether candidates use the same cases.
- Relevance-label completeness.
- Evaluation-judge error.

For paired comparisons, resampling query-level result pairs with a bootstrap procedure can estimate confidence intervals for the change.

### **Critical release principle**

Statistical significance and business acceptability are distinct.

A statistically significant improvement can still introduce an unacceptable security regression.

A small, uncertain change may still be useful for further experimentation but insufficient evidence for production promotion.

# **Part XIII — Latency, Throughput and Token Cost**

## **53. Retrieval optimization is a multi-objective problem**

A more accurate retriever may require additional computation.

Reranking can improve the order of evidence but add latency.

Larger chunks can improve completeness but increase model input tokens.

Higher K can improve recall but introduce noise.

We therefore measure:

\\[ \text{Retrieval quality} + \text{Answer quality} + \text{Latency} + \text{Cost} \\]

subject to mandatory privacy, source authorization and correctness constraints.

## **54. Decompose RAG latency**

A simplified sequential request has:

\\[ T\_{\text{total}} = T\_{\text{authorization}} + T\_{\text{retrieval}} + T\_{\text{reranking}} + T\_{\text{context}} + T\_{\text{generation}} + T\_{\text{validation}} \\]

This equation assumes those stages execute sequentially; parallel and asynchronous implementations have a different critical path.

### **Hypothetical example**

| Stage            | Latency      |
| ---------------- | ------------ |
| Authorization    | 40 ms        |
| Retrieval        | 150 ms       |
| Reranking        | 300 ms       |
| Context assembly | 30 ms        |
| Generation       | 2,200 ms     |
| Validation       | 80 ms        |
| **Total**        | **2,800 ms** |

In this example, generation dominates.

Removing reranking could reduce latency by 300 ms, but it might substantially damage exception coverage.

A better optimization may involve a faster generation model, shorter sufficient context, or better response generation parameters.

### **Why use traces?**

MLflow span timing helps identify the real bottleneck instead of optimizing the most visible component.

## **55. Token cost**

Let:

- \\(N\_{\text{in}}\\): input tokens.
- \\(N\_{\text{out}}\\): output tokens.
- \\(P\_{\text{in}}\\): input price per token.
- \\(P\_{\text{out}}\\): output price per token.

A simplified cost model is:

\\[ C=N\_{\text{in}}P\_{\text{in}} +N\_{\text{out}}P\_{\text{out}} \\]

Actual billing may involve additional service-specific charges or pricing units.

### **Why K affects cost**

Increasing K often increases context text sent to the generator.

For example:

```text
K=5  → 4,000 context tokens
K=10 → 8,000 context tokens
```

These values are illustrative.

Doubling retrieved context does not necessarily double total request cost, because system instructions and output tokens remain additional components.

### **Better cost metric**

Use **cost per acceptable answer** rather than solely cost per generated response.

A low-cost answer that omits a mandatory banking exception is not a successful result.

## **56. Reranker cost and latency**

Databricks' reranker evaluates additional query–document relevance information.

Even when the final output includes only five passages, the reranker may examine a larger candidate set.

### **Measure**

```text
Retrieval latency without reranker: ~45 ms
Reranker latency:                   ~120 ms
Model generation latency:           ~850 ms
Total pipeline latency:             ~1,015 ms
```

### **Decision example**

If reranking raises exception coverage from 84% to 96% but adds 250 ms, it may be a worthwhile trade-off.

If it improves an already acceptable metric by only 0.2 percentage points while adding substantial latency, it may not be worthwhile.

The acceptable trade-off depends on real requirements, not an abstract preference for maximum quality.

# **Part XIV — Complete Banking Optimization Case Study**

## **57. Baseline configuration**

Assume our fictional system uses:

```text
Document parsing: Section-aware
Chunking: 800 characters with 150-char overlap
Embedding model: databricks-bge-large-en
Index query type: ANN
Reranker: None
Top-K: 5
Generator: databricks-meta-llama-3-3-70b-instruct
```

The evaluation dataset contains reviewed cases for:

```text
General policy:        Precision@5 = 0.85, Recall@5 = 0.90
Exception cases:       Precision@5 = 0.40, Recall@5 = 0.35
Calculation queries:   Precision@5 = 0.60, Recall@5 = 0.50
```

No actual testing has been performed; the following represents a teaching scenario.

## **58. Initial synthetic results**

| Metric                  | Baseline |
| ----------------------- | -------- |
| Recall\@5               | 82%      |
| Precision\@5            | 76%      |
| Exception fact coverage | 78%      |
| Retrieval groundedness  | 95%      |
| Correctness             | 87%      |
| p95 latency             | 2.8 s    |

### **What stands out?**

Groundedness is comparatively high, while exception coverage is poor.

That suggests the model often uses its retrieved evidence faithfully but may not receive everything required.

### **First investigation**

Inspect failing exception cases.

Ask:

- Were the exception passages in the index?
- Were they retrieved?
- Were they ranked above the cutoff?
- Were they included in final context?
- Were they ignored during generation?

## **59. Diagnosis: The exception is indexed but ranked too low**

For one synthetic case:

```text
Rank 1: General mortgage introduction (irrelevant)
Rank 2: Standard employee documentation (irrelevant)
Rank 3: Self-employed income checklist (partially relevant)
Rank 4: Underwriting timelines (irrelevant)
Rank 5: Low-documentation limits (partially relevant)
Rank 8: High-risk documentation exceptions (Target hit - OUT OF TOP-5!)
```

With K=5, the required exception is excluded.

The model receives only general requirements.

### **Root cause**

A ranking/candidate-selection failure.

### **Potential remedies**

Hybrid search, reranking, a larger candidate set, or a more suitable embedding model.

Changing the generation model is not the first remedy.

## **60. Experiment 1: Enable hybrid retrieval**

Hold chunking, embedding model, prompt and generator constant.

Change ANN to hybrid.

Hypothetical results:

| Metric             | ANN   | Hybrid |
| ------------------ | ----- | ------ |
| Recall\@5          | 82%   | 90%    |
| Precision\@5       | 76%   | 74%    |
| Exception coverage | 78%   | 87%    |
| p95 latency        | 2.8 s | 3.0 s  |

The candidate improves evidence coverage but introduces a little more irrelevant context.

### **Interpretation**

Exact terminology may have helped locate the exception.

The additional latency could be acceptable.

But we should verify the gain across the complete dataset and not just one case.

## **61. Experiment 2: Add reranking**

Next, compare hybrid retrieval with and without reranking.

Hypothetical results:

| Metric             | Hybrid | Hybrid + reranker |
| ------------------ | ------ | ----------------- |
| Recall\@5          | 90%    | 94%               |
| Precision\@5       | 74%    | 88%               |
| Exception coverage | 87%    | 94%               |
| p95 latency        | 3.0 s  | 3.4 s             |

### **Why Recall\@5 can improve**

Reranking moves relevant passages from lower positions into the final top five.

The passages were already available in the candidate pool.

The reranker changes which candidates occupy the final cutoff.

It does not recover documents that were never retrieved.

### **Trade-off**

A 400 ms tail-latency increase needs to be assessed against quality requirements and SLOs.

## **62. Experiment 3: Improve context assembly**

Even after reranking, some required exception passages are being dropped because of context length.

The team implements:

- Deduplication.
- Section-aware grouping.
- Mandatory exception preservation.
- Token-aware budgeting.
- Source-version checks.

Hypothetical results:

| Metric              | Before context changes | After |
| ------------------- | ---------------------- | ----- |
| Retrieval Recall\@5 | 94%                    | 94%   |
| Context fact recall | 89%                    | 97%   |
| Exception coverage  | 94%                    | 98%   |
| Groundedness        | 96%                    | 97%   |

The retrieval metric does not improve because the retrieval component is unchanged.

But the answer becomes more complete.

### **Architectural lesson**

**Context engineering can improve answer quality without changing retrieval recall.**

This is why retrieval metrics and end-to-end metrics must be measured separately.

## **63. Experiment 4: Evaluate the generator**

Once retrieval and context sufficiency are strong, remaining failures may originate in generation.

Now compare:

```text
Generator M1 (70B): Faithfully reports that no exceptions exist.
Generator M2 (8B): Hallucinates that exceptions are automatically granted.
```

with the same:

```text
Approved corpus
Deterministic parsing & section boundaries
Delta table with revision control
Managed Vector Search index
MLflow evaluation harness
```

Evaluate:

- Correctness.
- Groundedness.
- Required-fact coverage.
- Citation support.
- Abstention behavior.
- Safety.
- Latency.
- Cost.

### **Why do this later?**

A larger generator cannot reliably recover facts that were never supplied.

By stabilizing the evidence pipeline, the generator comparison becomes easier to interpret.

## **64. Final hypothetical comparison**

**Synthetic optimization summary**

| Metric              | Baseline | Candidate |
| ------------------- | -------- | --------- |
| Recall\@5           | 82%      | 94%       |
| Context fact recall | 81%      | 97%       |
| Exception coverage  | 78%      | 98%       |
| Groundedness        | 95%      | 97%       |
| Correctness         | 87%      | 96%       |
| p95 latency         | 2.8 s    | 3.6 s     |

Illustrative outcomes only. No real model, search index or evaluation suite was run.

The candidate appears substantially stronger on exception completeness.

But it also has higher latency.

### **Would it pass production readiness?**

That depends on:

- Approved quality targets.
- Latency SLOs.
- Security and source-eligibility checks.
- Dataset coverage.
- High-impact regressions.
- Human/domain review.
- Evaluation uncertainty.

The correct release decision cannot be inferred from aggregate metrics alone.

# **Part XV — Python and SQL Evaluation Toolkit**

## **65. Implement retrieval metrics independently**

This standalone Python implementation measures binary relevance and graded relevance.

```python
import math


def evaluate_ranking(
    retrieved: list[str],
    relevant: set[str],
    relevance_grades: dict[str, int],
    k: int
) -> dict:
    if k <= 0:
        raise ValueError("k must be positive")
    top = retrieved[:k]
    if not relevant:
        raise ValueError(
            "Known relevant set is required"
        )
    unique_hits = set(top) & relevant
    precision = (
        sum(doc in relevant for doc in top) / k
    )
    recall = len(unique_hits) / len(relevant)
    reciprocal_rank = next(
        (
            1.0 / rank
            for rank, doc in enumerate(
                top, start=1
            )
            if doc in relevant
        ),
        0.0
    )
    dcg = sum(
        (2 ** relevance_grades.get(doc, 0) - 1)
        / math.log2(rank + 1)
        for rank, doc in enumerate(top, start=1)
    )
    ideal_grades = sorted(
        [relevance_grades.get(doc, 0) for doc in relevant],
        reverse=True
    )[:k]
    idcg = sum(
        (2 ** grade - 1) / math.log2(rank + 1)
        for rank, grade in enumerate(ideal_grades, start=1)
    )
    ndcg = (dcg / idcg) if idcg > 0 else 0.0

    return {
        "precision_at_k": precision,
        "recall_at_k": recall,
        "mrr": reciprocal_rank,
        "ndcg_at_k": ndcg
    }
```

### **Important assumptions**

This implementation assumes:

- Unique retrieved IDs.
- Complete and consistent reference judgments.
- A binary relevance set for precision/recall.
- Graded relevance for DCG/NDCG.
- A fixed K.

For classical MRR, calculate reciprocal rank across the intended full ranking rather than truncating to K. Here the returned value is explicitly **reciprocal rank at K**.

If fewer than K results are returned, this function uses K as the precision denominator, penalizing missing result slots. Define that convention consistently in the evaluation protocol.

## **66. Example output**

```python
retrieved = [
    "D3",
    "D1",
    "D4",
    "D2",
    "D6"
]
relevant = {"D1", "D2", "D6"}
relevance_grades = {
    "D1": 2,
    "D2": 2,
    "D6": 1,
    "D3": 0,
    "D4": 0
}
```

The relevant set contains D1, D2 and D6.

Precision\@5 is 0.60.

Recall\@5 is 1.00.

Reciprocal rank\@5 is 0.50.

The DCG and NDCG values additionally reflect graded relevance and the ordering.

## **67. Store normalized retrieval results in Delta**

For organizational reporting, we can persist evaluated ranking records.

A proposed schema:

```sql
CREATE TABLE IF NOT EXISTS
banking.evaluation.retrieval_case_diagnostics (
    experiment_id STRING,
    run_id STRING,
    case_id STRING,
    category STRING,
    precision_at_5 DOUBLE,
    recall_at_5 DOUBLE,
    mrr DOUBLE,
    ndcg_at_5 DOUBLE,
    retrieval_latency_ms DOUBLE
)
USING DELTA;
```

This is an application-created table, not a built-in Databricks system table.

### **Why store component revisions?**

If hybrid retrieval appears better, we need to verify that the corpus, chunking and embedding configuration were actually comparable.

Otherwise, the result may be confounded by another change.

## **68. SQL: Calculate ranking precision**

Assume every case has exactly five returned and labeled results.

```sql
SELECT
    run_id,
    category,
    COUNT(*) AS evaluated_cases,
    AVG(precision_at_5) AS avg_precision,
    AVG(recall_at_5) AS avg_recall,
    AVG(mrr) AS avg_mrr,
    AVG(ndcg_at_5) AS avg_ndcg
FROM banking.evaluation.retrieval_case_diagnostics
GROUP BY
    run_id,
    category
ORDER BY
    run_id,
    category;
```

### **Limitation**

This query averages labeled retrieved rows.

If some queries return fewer than five results, the denominator may differ from the strict Precision\@5 convention.

A production report should either guarantee five rows per case, insert explicit missing-result positions, or calculate per-query precision with a fixed denominator.

## **69. SQL: Identify poor rankings**

```sql
SELECT
    case_id,
    category,
    precision_at_5,
    recall_at_5,
    mrr,
    ndcg_at_5
FROM banking.evaluation.retrieval_case_diagnostics
WHERE run_id = 'candidate-hybrid-rerank'
  AND (recall_at_5 < 0.50 OR mrr < 0.33)
ORDER BY category, mrr ASC;
```

This identifies cases with weak retrieval performance for investigation.

It does not by itself establish the cause.

## **70. SQL: Analyze score by policy category**

Suppose our case metadata is in:

```text
banking.evaluation.case_manifest
```

with:

```text
case_id
category
risk_tier
question_text
```

We can join evaluated retrieval results to the case taxonomy.

```sql
SELECT
    m.category,
    m.risk_tier,
    COUNT(d.case_id) AS evaluated_cases,
    AVG(d.recall_at_5) AS avg_recall,
    AVG(d.ndcg_at_5) AS avg_ndcg
FROM banking.evaluation.case_manifest m
LEFT JOIN banking.evaluation.retrieval_case_diagnostics d
  ON m.case_id = d.case_id
WHERE d.run_id = 'candidate-hybrid-rerank'
GROUP BY
    m.category,
    m.risk_tier
ORDER BY
    m.risk_tier DESC,
    avg_recall ASC;
```

### **Why cohort analysis matters**

The assistant may perform well on general documentation but poorly on:

- Exceptions.
- Historical policies.
- Exact numerical thresholds.
- Rare product categories.

An aggregate metric may conceal those failures.

# **Part XVI — Failure Taxonomy and Remediation**

```mermaid
flowchart LR
    subgraph SYMPTOMS["Observed Symptom in Evaluation"]
        S1["Correct passage missing from Top-K"]
        S2["Correct passage in Top-K, but ranked low (Rank 6-10)"]
        S3["Correct passage in context, but model answers incorrectly"]
        S4["Model hallucinates details not in retrieved passage"]
        S5["Citations reference wrong document ID"]
    end

    subgraph REMEDIATION["Targeted Engineering Fix"]
        R1["Adjust chunk boundaries or enable Hybrid search"]
        R2["Add Cross-Encoder Reranker (DatabricksReranker)"]
        R3["Refine prompt instructions or reorder context (Lost-in-Middle)"]
        R4["Strengthen grounding prompt & reduce LLM temperature to 0.0"]
        R5["Enforce deterministic citation schema & span metadata extraction"]
    end

    S1 --> R1
    S2 --> R2
    S3 --> R3
    S4 --> R4
    S5 --> R5

    classDef sym fill:#fef2f2,stroke:#ef4444,stroke-width:1px,color:#991b1b;
    classDef rem fill:#f0fdf4,stroke:#10b981,stroke-width:1px,color:#065f46;
    class S1,S2,S3,S4,S5 sym;
    class R1,R2,R3,R4,R5 rem;
```

## **71. Map failure patterns to the likely fix**

| Failure pattern                           | Strongest initial hypothesis     | Appropriate experiment                   |
| ----------------------------------------- | -------------------------------- | ---------------------------------------- |
| Relevant source missing from index        | Publication or synchronization   | Check source and index state             |
| Search misses paraphrases                 | Semantic representation          | Compare embeddings/ANN                   |
| Search misses exact policy IDs            | Lexical coverage                 | Compare keyword/hybrid                   |
| Relevant passage ranked low               | Ranking quality                  | Compare reranker                         |
| Retrieval returns duplicate content       | Chunk overlap/corpus duplication | Deduplicate and compare                  |
| Required clause split across chunks       | Chunk boundaries                 | Section-aware or parent-child retrieval  |
| Required evidence found but dropped       | Context assembly                 | Token budget and prioritization          |
| Context sufficient but answer unsupported | Generation                       | Prompt/model comparison                  |
| Grounded but incomplete answer            | Model ignored required fact      | Completeness validation and prompt       |
| Grounded but obsolete answer              | Wrong policy revision            | Applicability filtering                  |
| Citation exists but doesn't support claim | Citation mapping                 | Claim-level support evaluation           |
| Correct quality, excessive latency        | Slow stage                       | MLflow timing and cost optimization      |
| Sensitive content retrieved               | Authorization/publication        | Fix index access and source sanitization |

### **The engineering rule**

Do not respond to every RAG failure with “use a larger model.”

The failure may originate in data, retrieval, filtering, context construction or validation.

## **72. Common optimization traps**

**Increasing K indefinitely.** This may raise recall but also introduce noise and higher token cost.

**Increasing overlap excessively.** This may reproduce relevant content but also crowd the top results with near duplicates.

**Replacing embeddings without rebuilding the index.** Vector spaces may be incompatible.

**Adding a reranker when the correct passage isn't in the candidate set.** Reranking cannot recover what retrieval missed.

**Optimizing NDCG alone.** Perfect relative ordering can still return too little useful evidence.

**Using groundedness as a substitute for correctness.** The retrieved source can be obsolete.

**Ignoring the final model context.** Retrieved evidence can be lost during context assembly.

**Comparing indexes with different source revisions.** Freshness changes can masquerade as search-algorithm improvements.

**Allowing model-generated filters to establish user permissions.** Search relevance and authorization are different responsibilities.

# **Part XVII — Certification Exam Reasoning**

## **73. Scenario-to-solution mapping**

| Exam scenario                                      | Best reasoning                                        |
| -------------------------------------------------- | ----------------------------------------------------- |
| Relevant passage absent from indexed corpus        | Check ingestion and index sync                        |
| Embedding search misses paraphrases                | Evaluate embedding suitability                        |
| Exact identifier is difficult to retrieve          | Consider keyword or hybrid retrieval                  |
| Correct passage is ranked 15th                     | Improve ranking or reranking                          |
| Relevant passage absent from candidate pool        | Improve initial retrieval; reranker cannot recover it |
| Relevant documents retrieved but answer incomplete | Examine context assembly and generation               |
| Answer is supported but missing key facts          | Retrieval sufficiency and completeness                |
| Answer contradicts retrieved evidence              | Retrieval groundedness                                |
| Correct document appears late                      | MRR or graded rank metrics                            |
| Need percentage of relevant results in top K       | Precision\@K                                          |
| Need all relevant passages to be found             | Recall\@K                                             |
| Need graded ranking evaluation                     | NDCG\@K                                               |
| Need absolute discounted utility                   | DCG\@K                                                |
| Need to compare ANN, hybrid and reranker           | AI Search retrieval-quality evaluation                |
| Need end-to-end RAG evaluation                     | MLflow GenAI evaluation and traces                    |
| Retrieval judge cannot access passages             | Instrument `RETRIEVER` spans                          |
| Current policy answer cites old document           | Verify effective dates and source revision            |
| Search quality rises but model quality falls       | Evaluate context noise and generator behavior         |
| High retrieval quality but high latency            | Trace bottlenecks and evaluate quality/cost trade-off |
| Different user cohorts have uneven completeness    | Stratified domain evaluation                          |
| A new retrieval strategy has minor overall gains   | Use paired case comparison and uncertainty            |
| Candidate violates source authorization            | Block release regardless of retrieval metrics         |

## **74. High-value exam traps**

**Trap 1 — Precision\@K and Recall\@K are interchangeable.** Incorrect. One measures relevance concentration; the other measures known evidence coverage.

**Trap 2 — MRR guarantees all required passages were found.** Incorrect. It considers the first relevant result.

**Trap 3 — NDCG and DCG communicate identical information.** Incorrect. NDCG normalizes ranking quality; DCG retains absolute discounted utility.

**Trap 4 — Hybrid search always beats ANN.** Incorrect. Results depend on queries, corpus and configuration.

**Trap 5 — Keyword search is obsolete because embeddings understand meaning.** Incorrect. Literal policy IDs and exact terminology may benefit from lexical matching.

**Trap 6 — Reranking can recover missing source documents.** Incorrect. It only operates on available candidates.

**Trap 7 — More retrieved chunks always improve RAG.** Incorrect. Context noise, truncation and cost can worsen.

**Trap 8 — Chunk overlap always increases answer quality.** Incorrect. Duplication can crowd out distinct useful evidence.

**Trap 9 — A new embedding model can always query the old index.** Incorrect. Embedding spaces may be incompatible.

**Trap 10 — Relevant retrieval guarantees sufficient context.** Incorrect. Relevant sources can omit required facts.

**Trap 11 — High groundedness guarantees a correct current-policy answer.** Incorrect. Sources can be obsolete or incomplete.

**Trap 12 — Citation existence proves citation support.** Incorrect. The cited passage must substantiate the claim.

**Trap 13 — A high Recall\@10 proves the actual model context included everything.** Incorrect. Context assembly may discard passages.

**Trap 14 — Search-quality evaluation and end-to-end MLflow evaluation are the same.** Incorrect. They assess different system boundaries.

**Trap 15 — The best reranking score always justifies the latency.** Incorrect. Quality must be evaluated against SLO and cost constraints.

**Trap 16 — An improvement on one query proves an algorithm is generally superior.** Incorrect. Use representative cases, paired experiments and uncertainty analysis.

**Trap 17 — An LLM judge is always correct about specialized banking policy.** Incorrect. Human-reviewed facts and domain checks remain essential.

**Trap 18 — Retrieval metadata filters automatically enforce business authorization.** Incorrect. The index and trusted application must independently protect permitted source access.

# **Part XVIII — Final RAG Optimization Framework**

## **75. The complete diagnostic sequence**

**1. Define requirements**

Identify required facts and eligible evidence

**2. Verify source data**

Approval, extraction, revisions and index freshness

**3. Evaluate chunking**

Boundaries, overlap, headings and parent-child structure

**4. Evaluate embeddings**

Semantic recall, domain vocabulary and supported languages

**5. Compare search modes**

ANN, keyword/full-text and hybrid

**6. Evaluate reranking**

Candidate ceiling, ranking lift and latency

**7. Measure retrieval**

Precision, recall, MRR, DCG and NDCG

**8. Inspect context**

Coverage, sufficiency, deduplication and truncation

**9. Evaluate generated answer**

Correctness, groundedness, completeness and citations

**10. Trace failures**

Find the earliest defective stage

**11. Compare configurations**

Same dataset, corpus, metrics and controlled variables

**12. Assess trade-offs**

Quality, latency, token cost and operational constraints

**13. Apply release gates**

Mandatory controls and reviewed quality requirements

**14. Monitor production**

Detect drift and add reviewed failures to regression cases

### **The most important diagnostic distinction**

If a RAG response is wrong, ask:

**Was the required information available?**

If not, fix the source, ingestion or retrieval layer.

**Was the required information retrieved?**

If not, fix candidate retrieval and ranking.

**Did the information reach the model?**

If not, fix context assembly.

**Did the model use it correctly?**

If not, investigate generation and prompting.

**Did the application validate the output?**

If not, strengthen the deterministic or semantic acceptance checks.

This sequence turns RAG optimization from trial-and-error prompting into structured engineering.

## **76. Official Databricks and MLflow references**

[Official GenAI Engineer Associate Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Evaluation and Monitoring certification objectives

[AI Search Retrieval Quality Guide](https://docs.databricks.com/aws/en/ai-search/retrieval-quality?utm_source=chatgpt.com)Hybrid search, filtering, reranking and retrieval optimization

[Evaluate AI Search Retrieval Quality](https://docs.databricks.com/aws/en/ai-search/retrieval-quality-eval?utm_source=chatgpt.com)Built-in evaluation, graded relevance, DCG\@10 and confidence intervals

[Query an AI Search Index](https://docs.databricks.com/aws/en/ai-search/query-ai-search?utm_source=chatgpt.com)Current Python SDK, ANN, hybrid, full-text, metadata filters and reranking

[AI Search Architecture](https://docs.databricks.com/aws/en/ai-search/ai-search?utm_source=chatgpt.com)Index types, embeddings, retrieval algorithms and search behavior

[MLflow Built-in Judges](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/concepts/judges?utm_source=chatgpt.com)Retrieval relevance, groundedness, sufficiency and correctness

[MLflow RAG Evaluation and Tracing](https://mlflow.org/docs/latest/genai/eval-monitor/scorers/llm-judge/rag/?utm_source=chatgpt.com)Retriever spans, judges and trace-based diagnosis

[Evaluate and Improve a GenAI Agent](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/evaluate-app?utm_source=chatgpt.com)Repeatable MLflow GenAI evaluation and comparison

## **77. Lesson 6.3 — Key takeaways**

1. **Diagnose RAG failures at the earliest defective stage.**
2. Source eligibility, parsing, chunking, embeddings, retrieval, reranking, context and generation require distinct evaluations.
3. Precision\@K measures relevance concentration; Recall\@K measures known evidence coverage.
4. MRR evaluates the first relevant result; NDCG evaluates relative graded ranking.
5. DCG\@10 is the primary metric recommended by Databricks' built-in AI Search retrieval evaluator.
6. Chunk size and overlap trade retrieval specificity against completeness and redundancy.
7. Section-aware and parent-child retrieval can preserve policy relationships.
8. Embedding-model changes require compatible index representations and controlled comparison.
9. Hybrid retrieval can help exact identifiers and semantic paraphrases but does not always outperform ANN.
10. Reranking improves candidate ordering, not initial candidate discovery.
11. The Databricks reranker's column ordering and content limit can affect relevance assessment.
12. Context precision, fact recall and sufficiency are distinct from initial retrieval scores.
13. Groundedness measures evidence support, not necessarily factual truth or source applicability.
14. Citation identity and citation support require different checks.
15. MLflow `RETRIEVER` traces connect retrieval evidence to RAG evaluation.
16. Built-in AI Search evaluation and end-to-end MLflow evaluation are complementary.
17. Controlled paired experiments support meaningful comparisons across chunking, embeddings, retrieval and prompts.
18. Final optimization must account for latency, token cost, privacy and required business constraints.
19. **A high-quality RAG system retrieves the right evidence, preserves its important meaning, and generates an answer that is correct, complete, supported and authorized.**
