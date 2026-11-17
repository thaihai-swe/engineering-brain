# **Domain 2 — Data Preparation**

## **Lesson 2.6: Retrieval Quality, Hybrid Search, and Reranking**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.6 of 7

Retrieval Evaluation

Suggested study time: 4–6 hours, including implementation and evaluation

## **1. Purpose and exam alignment**

In Lessons 2.1–2.5, we developed the foundations of a retrieval system:

| Previous lesson                    | What we created                                         |
| ---------------------------------- | ------------------------------------------------------- |
| 2.1 — Document Parsing             | Structured information from PDFs, DOCX, HTML and images |
| 2.2 — Cleaning                     | Meaning-preserving, normalized content                  |
| 2.3 — Chunking                     | Retrieval-sized units with source context               |
| 2.4 — Delta Lake and Unity Catalog | Governed, versioned retrieval records                   |
| 2.5 — Embeddings                   | Numerical representations of our chunks                 |

We now reach the next critical question:

**When a user asks a question, how do we retrieve the correct evidence, rank it appropriately, and verify that it is actually useful?**

This is not merely an infrastructure concern.

An LLM may be excellent at reading and reasoning over a passage, yet produce an incorrect answer because the retrieval system supplied the wrong passage.

The official March 2026 certification guide explicitly includes these Domain 2 competencies:

- Use tools and metrics to evaluate retrieval performance.
- Design retrieval systems using advanced chunking strategies.
- Explain the role of reranking in information retrieval.&#x20;

  [image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

  Mar26



### **Important 2026 terminology**

Databricks now calls its formerly named *Vector Search* product **AI Search**. Some APIs and examination materials still use `vector_search` or "Vector Search." These refer to the same product lineage, not entirely unrelated services.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



Our guiding principle for this lesson is:

**Retrieve broadly enough to find all necessary evidence, filter by authoritative business constraints, rerank for relevance, and evaluate whether the final evidence actually supports the intended answer.**

We will continue with our fictional Enterprise Banking Knowledge Assistant, covering mortgage policies, underwriting exceptions, internal policy identifiers, financial tables and historical policy versions.

No knowledge checks.

# **Part I — Retrieval from First Principles**

## **2. What exactly is information retrieval?**

Information retrieval is the process of selecting relevant items from a corpus in response to an information need.

A corpus could contain:

- 50,000 policy chunks.
- 20,000 underwriting procedures.
- 5,000 regulatory notices.
- Historical versions of these documents.

The user asks:

> Which supporting documents must self-employed mortgage applicants provide?

The retriever should return passages answering that question.

Ideally, these include both the requirements and any material exceptions.

### **2.1 Query, corpus and ranking**

Let the corpus be:

\\[ D=\\{d_1,d_2,\ldots,d_N\\} \\]

For a query \\(q\\), the retriever computes or estimates a relevance score:

\\[ s(q,d_i) \\]

It then returns a ranked set:

\\[ R_K(q)=[d\_{(1)},d\_{(2)},\ldots,d\_{(K)}] \\]

where \\(K\\) is the number of results returned.

For example:

| Rank | Retrieved passage                             | Relevance          |
| ---- | --------------------------------------------- | ------------------ |
| 1    | Self-employed applicant document requirements | Highly relevant    |
| 2    | Income-document exception rules               | Highly relevant    |
| 3    | General mortgage eligibility                  | Partially relevant |
| 4    | Corporate banking onboarding                  | Irrelevant         |
| 5    | Online banking password recovery              | Irrelevant         |

A retrieval system should ideally rank the most useful evidence earlier.

But ranking alone is not enough. The system must also avoid unauthorized, outdated or otherwise inapplicable sources.

## **3. Retrieval quality has several dimensions**

A useful retrieval system must satisfy multiple properties.

**Relevance**

Evidence addresses the actual question

**Completeness**

All necessary facts are available

**Ranking**

Strongest evidence appears early

**Authority**

Sources are applicable and authorized

**Freshness**

Current or correct historical versions

**Efficiency**

Acceptable latency, context size and cost

A search result may be semantically relevant but fail the authority requirement.

For example, a superseded mortgage policy stating a 30-year maximum tenure may match a tenure question extremely well.

If the current policy permits only 25 years, the old passage is unsuitable for a current-policy answer.

This gives us a fundamental separation:

\\[ \text{Semantic relevance}\ne\text{Business applicability} \\]

Both must be addressed.

# **Part II — Approximate Nearest Neighbor Search**

## **4. Exact nearest neighbor versus approximate nearest neighbor**

In Lesson 2.5, we learned that an embedding model maps text into a vector.

A semantic retrieval system compares the query vector against document vectors.

Suppose we have one million document vectors.

An exact nearest-neighbor approach could calculate the similarity between the query and every document vector.

This is conceptually simple.

However, comparing against every vector for every request can become expensive as the corpus and query load grow.

Approximate Nearest Neighbor search, or **ANN**, seeks highly similar vectors without exhaustively evaluating every possible candidate.

### **4.1 Exact search**

**Exact nearest-neighbor search**

**Query vector**

**Compare against all N vectors**

Full similarity computation

**Rank exact nearest vectors**

### **4.2 ANN search**

**Approximate nearest-neighbor search**

**Query vector**

**Search efficient index structure**

Prioritize promising vector candidates

**Return approximate nearest results**

### **Why approximate?**

ANN trades some potential retrieval exactness for scalability and performance.

An ANN algorithm may miss a vector that an exhaustive search would have ranked among the nearest neighbors.

In return, it can substantially reduce the amount of work needed for large-scale retrieval.

### **Important distinction**

ANN recall relative to exact vector nearest neighbors is not the same as business-document Recall\@K.

A search system can retrieve the mathematically nearest vectors perfectly while still missing the correct policy clause because of weak embeddings, chunking or metadata.

## **5. ANN index structures**

ANN systems may use methods such as:

- Graph-based search, including HNSW.
- Inverted-file partitioning.
- Quantization-based representations.
- Other specialized approximate indexing techniques.

These methods reduce candidate-search work in different ways.

For example, HNSW uses a graph that helps navigate toward nearby vectors without calculating similarity against the entire corpus.

### **What matters for certification?**

Understand the architectural role of ANN rather than assuming a particular internal algorithm is used by every Databricks endpoint.

| Aspect                  | Exact vector search        | ANN search                         |
| ----------------------- | -------------------------- | ---------------------------------- |
| Candidate comparisons   | Potentially exhaustive     | Selective                          |
| Result guarantee        | Exact under defined metric | Approximate                        |
| Large-scale performance | Can become costly          | Designed for efficient retrieval   |
| Index complexity        | May be simple              | More specialized                   |
| Primary trade-off       | Compute versus exactness   | Speed versus approximation quality |

Databricks AI Search exposes ANN as a retrieval query type. Its documentation describes ANN as appropriate for semantic or conceptual questions where meaning matters more than exact wording.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **6. Banking failure: Embeddings are semantically close but factually different**

Suppose our source contains:

**Document A**

> Home-loan tenure must not exceed 25 years.

**Document B**

> Home-loan tenure must not exceed 30 years.

The embeddings may be very similar.

ANN may retrieve both.

But if A is current and B is superseded, the correct solution is not merely to improve the ANN algorithm.

We need policy-version and effective-date constraints.

This is why **ANN, metadata filtering, and source governance solve different problems**.

# **Part III — Lexical, Semantic and Hybrid Search**

## **7. Lexical search**

Lexical or full-text search identifies documents using words, terms, or phrases.

A common traditional ranking family is BM25, which uses term frequency and document-frequency-related signals. The exact scoring implementation is service-specific.

For example:

> Find policy HL-POL-0042.

Lexical search is useful because the identifier is exact.

It may also perform well for specialized banking terms that a general embedding model does not distinguish reliably.

### **When lexical search is strong**

- Policy identifiers.
- Financial product codes.
- Exact statutory references.
- Error codes.
- Unusual abbreviations.
- Specific named forms.

### **When lexical search is weaker**

- Synonyms.
- Paraphrases.
- Conceptually equivalent language.
- Cross-lingual retrieval where terms differ.

## **8. Semantic search**

Semantic search compares query and document embedding vectors.

The query:

> What proof of earnings does someone running their own business need?

may retrieve:

> Self-employed mortgage applicants must submit tax assessments and business financial statements.

This is a semantic match.

### **Main strengths**

Semantic retrieval handles different ways of expressing similar information.

It is useful for natural-language questions about enterprise documentation.

### **Main risks**

It may overlook:

- Exact identifiers.
- Numeric thresholds.
- Negation.
- Subtle legal distinctions.
- Domain-specific terminology.
- Policy effective dates.

This is why pure semantic retrieval should be treated as one candidate strategy, not a universal solution.

## **9. Hybrid search**

Hybrid retrieval combines lexical and semantic candidates.

In Databricks AI Search, hybrid search runs ANN and full-text search, then merges results using **Reciprocal Rank Fusion**, or RRF.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



**"HL-POL-0042 self-employed income evidence"**

**Full-text**

Finds exact policy code and terminology

**ANN**

Finds semantic paraphrases

**Reciprocal Rank Fusion**

Combine rankings from both retrieval methods

**Merged candidate ranking**

### **Why hybrid is a strong starting point**

Real banking queries often combine exact and conceptual signals.

For example:

> Under policy HL-POL-0042, what supporting income documents are acceptable for business owners?

The code benefits from lexical matching.

"Business owners" benefits from semantic matching against "self-employed applicants."

Databricks' current retrieval-quality guidance recommends evaluating hybrid search early because it often improves both conceptual and keyword-heavy queries.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **10. Reciprocal Rank Fusion**

RRF combines different ranked result lists without requiring their raw similarity scores to be directly comparable.

A common form is:

\\[ \operatorname{RRF}(d)= \sum\_{r\in R} \frac{1}{k+\operatorname{rank}\_r(d)} \\]

Where:

- \\(R\\) represents the retrieval systems.
- \\(\operatorname{rank}\_r(d)\\) is a document's position in ranking \\(r\\).
- \\(k\\) is a rank-smoothing constant.

This is the general method, not a claim about the exact internal Databricks parameter value.

### **Worked example**

Suppose two retrieval systems return the following:

| Document                       | Lexical rank | Semantic rank |
| ------------------------------ | ------------ | ------------- |
| A — Correct policy passage     | 1            | 3             |
| B — Related policy explanation | 3            | 1             |
| C — General eligibility        | 2            | 2             |

Using an illustrative \\(k=60\\):

\\[ RRF(A)=\frac1{61}+\frac1{63} \\]

\\[ RRF(B)=\frac1{63}+\frac1{61} \\]

\\[ RRF(C)=\frac1{62}+\frac1{62} \\]

The result is a close ranking between these candidates.

RRF emphasizes their positions in source rankings rather than trying to compare raw cosine similarity and lexical scores directly.

### **Why this matters**

Cosine similarity and lexical-search scores may have entirely different numeric ranges.

Simply adding them can produce unstable results unless properly calibrated.

RRF avoids that particular calibration problem by combining ranks.

# **Part IV — Metadata Filtering and Business Applicability**

## **11. Why relevance alone is insufficient**

Suppose the employee asks:

> What is the current maximum home-loan tenure?

Our corpus contains:

| Document  | Maximum tenure | Status                        |
| --------- | -------------- | ----------------------------- |
| Policy v2 | 30 years       | Superseded                    |
| Policy v3 | 25 years       | Current                       |
| Policy v4 | 20 years       | Approved but future-effective |

All three documents are relevant to the topic.

Only one is applicable to the specified current date, assuming our synthetic policy lifecycle.

The retrieval system needs to enforce additional conditions.

### **11.1 Semantic filtering versus metadata filtering**

Semantic retrieval asks:

> Which passages resemble the query?

Metadata filtering asks:

> Which passages satisfy specified structured conditions?

Examples:

```
product_type = HOME_LOAN
approval_status = APPROVED
effective_from <= as_of_date
effective_to > as_of_date or null
classification within authorized scope
```

A metadata filter removes inapplicable records before the application constructs the answer context.

### **Why this improves quality**

Filtering reduces the candidate universe.

The search engine no longer has to rank current policies against every unrelated or obsolete source.

Databricks highlights metadata filtering as one of the highest-impact retrieval-quality improvements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **12. Filtering on Databricks AI Search**

AI Search supports filter expressions over suitable indexed metadata columns.

The filter format differs by endpoint type.

### **Standard endpoints**

Use a filter dictionary:

```
filters = {    "approval_status": "APPROVED",    "product_type": "HOME_LOAN"}
```

### **Storage-optimized endpoints**

Use a SQL-like string:

```
filters = (    "approval_status = 'APPROVED' "    "AND product_type = 'HOME_LOAN'")
```

The current Databricks documentation distinguishes these interfaces.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Important restriction**

Filters can be applied only to compatible indexed fields.

If `product_type` was omitted from the index, a query cannot simply assume that field is available for filtering.

Design retrieval metadata during data preparation, not after deployment.

## **13. Filtering is not automatically authorization**

A user cannot be trusted to declare:

```
{
  "classification": "RESTRICTED",
  "authorized": true
}
```

and thereby gain access.

Authorization must come from a verified user identity and trusted access-control policy.

A safe retrieval system should establish which data is permitted before passing evidence to the LLM.

### **Example architecture**

**Authenticated employee**

**Trusted authorization layer**

Permitted sources and business scopes

**Construct enforced retrieval scope**

**Filtered AI Search**

**Authorized source evidence**

For particularly sensitive banking records, separate access-domain indexes may provide a clearer boundary than relying solely on shared-index metadata filtering.

## **14. A subtle filtering problem: Post-filter candidate loss**

The current Databricks documentation notes that storage-optimized AI Search endpoints can overfetch candidates and then apply filters to that fetched set.

Consequently, a filter may return fewer than the requested number of results—even when matching records exist elsewhere in the corpus.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This can create a misleading symptom:

> "The search returned no documents, so the policy must not exist."

That conclusion may be wrong.

The issue could be candidate retrieval and filtering behavior rather than absence from the underlying data.

### **Diagnostic strategy**

Compare:

1. Whether eligible records exist in the governed source table.
2. Whether those records are present in the synchronized index.
3. Whether a filter-only lookup can locate the eligible records.
4. Whether ANN or hybrid retrieval ranks them among fetched candidates.
5. Whether reranking or context selection excludes them.

Do not immediately lower security filters to obtain more results.

# **Part V — Reranking**

## **15. What is reranking?**

Reranking is a second-stage process that reevaluates an initial candidate set and changes its ordering according to a more detailed relevance assessment.

The first-stage retriever is designed to efficiently retrieve plausible candidates.

The reranker is designed to discriminate more accurately among those candidates.

### **Two-stage retrieval**

**Employee question**

**Stage 1 — Candidate retrieval**

ANN / Full-text / Hybrid

**Candidate passages**

Potentially relevant documents

**Stage 2 — Reranker**

Evaluate query–passage relationships more carefully

**Better-ranked evidence for the LLM**

### **Why not use the reranker on every document?**

A reranker often requires more computation per query-document pair than the initial index search.

Applying it across hundreds of thousands of records for every request would usually be inefficient.

Instead, the initial retriever narrows the set.

## **16. Bi-encoders versus cross-encoders**

### **Bi-encoder approach**

An embedding model encodes the query and documents independently.

\\[ \mathbf q=f(q),\qquad \mathbf d=f(d) \\]

Similarity is computed between these representations.

Documents can be embedded in advance.

This makes large-scale retrieval efficient.

### **Cross-encoder approach**

A reranker evaluates the query and candidate passage together.

Conceptually:

\\[ s(q,d)=g(q,d) \\]

Instead of comparing two independently generated vectors, the model can examine the relationship between query terms and document content jointly.

This can improve fine-grained relevance judgment.

For example, the reranker may better distinguish:

- Required documents for employed applicants.
- Required documents for self-employed applicants.

Both passages might be broadly similar, but only one matches the user category.

Databricks describes its built-in reranker as a second-stage cross-encoder-based relevance evaluator.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Comparison**

| Property                    | Embedding-based retrieval | Cross-encoder reranking                             |
| --------------------------- | ------------------------- | --------------------------------------------------- |
| Query and document encoding | Separate                  | Joint evaluation                                    |
| Precompute document vectors | Yes                       | Not in the same way                                 |
| Large-corpus efficiency     | High                      | Usually unsuitable as first-stage exhaustive search |
| Fine-grained pair relevance | Depends on embeddings     | Often stronger                                      |
| Typical role                | Candidate generation      | Candidate reordering                                |

## **17. Reranking cannot recover evidence never retrieved**

This is one of the most important distinctions.

Suppose the relevant exception clause was not returned by the first-stage retriever.

The reranker receives only other passages.

It cannot assign a better rank to a document it never saw.

### **Example**

The corpus contains:

- A: Main tenure rule.
- B: Exception approval requirement.
- C: General loan eligibility.
- D: Corporate account opening.

Initial retrieval returns:

```
A, C, D
```

The reranker may improve the order to:

```
A, C, D
```

But B is absent.

No reranking of these three candidates can recover B.

### **Correct response**

If necessary evidence is consistently missing, improve the candidate-retrieval stage.

Possible actions include:

- Increase candidate coverage.
- Use hybrid retrieval.
- Improve chunking.
- Add relevant metadata.
- Introduce related-section or parent expansion.
- Correct source ingestion.
- Improve the embedding model.

**Reranking improves precision among available candidates; candidate recall sets its ceiling.**

## **18. Reranker input and latency trade-offs**

Rerankers add computational work.

The cost depends on the number and length of candidate passages and the service implementation.

Databricks' current API documentation notes that its reranker considers only the first 2,000 characters across the specified reranking columns, in the order those columns are provided.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This matters.

If the most important policy clause appears near the end of a very long passage, the reranker may not evaluate it.

### **Column ordering example**

A sensible configuration might use:

```
columns_to_rerank = [    "section_title",    "chunk_to_retrieve"]
```

rather than placing a long generic document summary before the relevant source passage.

The optimal order should be evaluated for the corpus.

### **Important service considerations**

The Databricks reranker is a designated service with data-residency considerations. Depending on the workspace geography, additional cross-Geo configuration may be required.

Its availability and use should be checked against the organization's security and data-processing requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **19. Reranking versus LLM generation**

A reranker is not responsible for writing the final answer.

Its task is to decide which candidate passages are most useful for that answer.

The generator then reads selected evidence and produces a response.

```
Retriever: "Which passages might help?"
Reranker:  "Which of those passages help most?"
Generator: "What supported answer follows from them?"
```

A system can use all three stages without using a multi-agent architecture.

# **Part VI — Databricks AI Search Implementation**

## **20. Prepare the retrieval environment**

Assume we already created the Delta Sync index from Lesson 2.4:

```
banking.serving.policy_search_index
```

The source table contains fields such as:

```
chunk_id
document_id
document_version
section_id
section_title
chunk_to_retrieve
chunk_to_embed
product_type
approval_status
source_uri
```

For the code below, the relevant columns must have been synchronized into the index.

### **Install the SDK**

In a Databricks notebook:

```
%pip install -U databricks-ai-search
```

Restart the Python environment if required by the notebook runtime.

### **Obtain the index**

```
from databricks.ai_search.client import AISearchClientclient = AISearchClient()index = client.get_index(    index_name="banking.serving.policy_search_index")
```

This assumes configured Databricks authentication and an existing accessible index.

The examples are documented API patterns and have not been executed in this lesson.

## **21. ANN retrieval in Python**

ANN is the default query type in the current Databricks AI Search SDK.

```
question = (    "What income evidence must "    "self-employed mortgage applicants provide?")ann_results = index.similarity_search(    query_text=question,    query_type="ANN",    columns=[        "chunk_id",        "document_id",        "section_id",        "chunk_to_retrieve",        "source_uri"    ],    num_results=5)
```

This uses the index's configured embedding model to process the query.

### **When is this appropriate?**

Use ANN as a baseline when:

- Queries are conversational.
- Users often paraphrase the documents.
- Semantic relevance is important.
- Exact identifier matching is not the dominant requirement.

Its quality must still be measured.

## **22. Full-text retrieval in Python**

Full-text search is currently a Beta capability in Databricks AI Search.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



```
full_text_results = index.similarity_search(    query_text="HL-POL-0042",    query_type="FULL_TEXT",    columns=[        "chunk_id",        "document_id",        "chunk_to_retrieve",        "source_uri"    ],    num_results=5)
```

### **When is this appropriate?**

Exact policy codes, technical identifiers and distinctive terminology are strong candidates.

### **Important distinction**

Full-text retrieval and exact equality filtering are different.

If a precise `document_id` is available as indexed metadata, an exact filter or lookup can provide stronger identity constraints than relying solely on textual relevance.

## **23. Hybrid retrieval in Python**

```
hybrid_results = index.similarity_search(    query_text=(        "HL-POL-0042 income evidence "        "for self-employed borrowers"    ),    query_type="HYBRID",    columns=[        "chunk_id",        "document_id",        "document_version",        "section_id",        "chunk_to_retrieve",        "source_uri"    ],    num_results=5)
```

This allows lexical and semantic signals to contribute to the result ranking.

### **What should we compare?**

Run ANN and hybrid retrieval against the same evaluated questions.

Measure:

- Recall\@5.
- Precision\@5.
- MRR.
- NDCG\@5.
- Required-fact coverage.
- Latency.

If hybrid consistently retrieves more correct policy identifiers or abbreviations, it may justify the additional retrieval work.

## **24. Hybrid search with metadata filters**

For a **standard AI Search endpoint**, the Python SDK uses filter dictionaries.

```
filtered_results = index.similarity_search(    query_text=(        "income documentation for "        "self-employed mortgage applicants"    ),    query_type="HYBRID",    columns=[        "chunk_id",        "document_id",        "document_version",        "chunk_to_retrieve",        "source_uri"    ],    filters={        "product_type": "HOME_LOAN",        "approval_status": "APPROVED"    },    num_results=5)
```

This assumes the source records and index contain `product_type` and `approval_status`.

For a **storage-optimized endpoint**, use the appropriate SQL-like filter string:

```
filters = (    "product_type = 'HOME_LOAN' "    "AND approval_status = 'APPROVED'")
```

### **Do these filters fully solve policy validity?**

No.

The query also may require effective-date filtering, scope rules, and authorization.

A versioned active-policy serving table can simplify current-policy retrieval by excluding inactive records during publication.

For historical queries, use explicit as-of-date logic consistent with the organization's policy lifecycle.

## **25. Add the Databricks reranker**

The current SDK exposes `DatabricksReranker`.

```
from databricks.ai_search.reranker import (    DatabricksReranker)reranked_results = index.similarity_search(    query_text=(        "What income documents are needed "        "for self-employed home-loan applicants?"    ),    query_type="HYBRID",    columns=[        "chunk_id",        "document_id",        "section_title",        "chunk_to_retrieve",        "source_uri"    ],    num_results=5,    reranker=DatabricksReranker(        columns_to_rerank=[            "section_title",            "chunk_to_retrieve"        ]    ),    debug_level=1)
```

This follows the current Databricks reranker API.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why&#x20;**`debug_level=1`**?**

It enables supported diagnostic timing information.

You can inspect total query time and reranker-related timing.

### **Important detail**

`num_results=5` specifies the final number of returned results.

It does not directly specify how many candidates the built-in reranker considers internally.

Do not assume changing `num_results` alone controls reranker candidate depth.

### **Reranker failure behavior**

The current documentation shows that a temporarily unavailable reranker may produce a warning while returning results that were not reranked.

A production application should distinguish:

- Reranked response.
- Unreranked fallback response.
- Complete retrieval failure.

A successful search response is not proof that reranking was applied.

# **Part VII — Databricks SQL Retrieval**

## **26. SQL&#x20;**`vector_search()`**&#x20;function**

Databricks supports the `vector_search()` SQL function for querying AI Search indexes.

As of October 2026, this capability is in **Public Preview** and is unavailable on classic SQL warehouses.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



The function is useful when retrieval must be integrated into SQL workflows.

### **ANN query**

```

SELECT *
FROM vector_search(
    index => 'banking.serving.policy_search_index',
    query_text => (
        'Income requirements for '
        || 'self-employed mortgage applicants'
    ),
    query_type => 'ANN',
    num_results => 5
);

```

This assumes a managed-embedding index supporting text queries.

### **Hybrid query**

```

SELECT *
FROM vector_search(
    index => 'banking.serving.policy_search_index',
    query_text => 'HL-POL-0042 self-employed income',
    query_type => 'HYBRID',
    num_results => 5
);

```

This is useful for combining identifier and conceptual matching.

### **Self-managed embedding index**

For a self-managed vector index, SQL supports a compatible query vector.

For example, assuming a query-embedding column already exists:

```
SELECT *
FROM vector_search(
    index => 'banking.serving.policy_vector_index',
    query_vector => ARRAY(
        0.12D, -0.08D, 0.33D, 0.41D
    ),
    num_results => 5
);
```

The four-dimensional vector above is purely illustrative and would not work against an index requiring, for example, 1,024 dimensions.

A real query must supply a correctly sized vector generated by a compatible embedding model.

### **SQL filtering: Important distinction**

The SQL `vector_search()` function returns indexed rows.

In suitable workflows, a SQL query can filter those returned rows afterward.

But filtering the top results **after** vector retrieval is not necessarily equivalent to applying an index-side filter during candidate selection.

For strict eligibility constraints, use a supported index-side filtering interface or a suitably partitioned/eligible source index.

Do not assume an outer SQL `WHERE` clause guarantees the search engine considered only authorized records.

## **27. Python retrieval versus SQL retrieval**

| Dimension                   | Python SDK                         | SQL `vector_search()`                   |
| --------------------------- | ---------------------------------- | --------------------------------------- |
| Typical integration         | RAG applications and Python agents | SQL-centric workflows                   |
| ANN                         | Supported                          | Supported                               |
| Hybrid                      | Supported                          | Supported                               |
| Full-text                   | Supported where available          | Refer to supported SQL features         |
| Index-side filters          | Documented SDK interfaces          | SQL interface has different constraints |
| Built-in reranker           | Explicit SDK configuration         | Do not assume identical parameters      |
| Model-based query embedding | Supported for managed indexes      | Supported in appropriate configurations |
| Operational fit             | Flexible application orchestration | Declarative data integration            |

For our production banking assistant, the Python SDK is a practical starting point because we need trusted authorization logic, dynamic query handling, citations and subsequent LLM invocation.

SQL remains valuable for batch retrieval experiments and data-processing integrations.

# **Part VIII — Retrieval Evaluation from First Principles**

## **28. Why we need a labeled evaluation dataset**

We cannot improve retrieval reliably by inspecting a few answers and guessing.

Instead, define a representative set of questions and known relevant source passages.

For our fictional bank:

| Query ID | Employee question                                            | Required evidence             |
| -------- | ------------------------------------------------------------ | ----------------------------- |
| Q1       | What income documents must self-employed applicants provide? | Self-employed requirement     |
| Q2       | Can alternative evidence be accepted?                        | Exception authorization       |
| Q3       | What is the maximum loan tenure?                             | Current tenure rule           |
| Q4       | What was the rule in June 2025?                              | Applicable historical version |
| Q5       | What does HL-POL-0042 require?                               | Exact identified policy       |
| Q6       | Which steps precede exception approval?                      | Ordered review procedure      |

### **28.1 Ground truth**

For each question, record known relevant source IDs or spans.

Example:

```
{
  "query_id": "Q2",
  "question": "Can alternative income evidence be accepted?",
  "relevant_chunk_ids": [
    "HL-POL-0042-EXCEPTION-01",
    "HL-POL-0042-APPROVAL-01"
  ],
  "required_facts": [
    "alternative_evidence_conditions",
    "approval_requirement"
  ]
}
```

These IDs are fictional.

The labels should come from verified policy documents and subject-matter experts.

### **28.2 Relevance labels**

A binary approach uses:

```
Relevant
Not relevant
```

A graded approach is more expressive.

Databricks' built-in retrieval evaluation uses the following four-point scale.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



| Score | Meaning                                          |
| ----- | ------------------------------------------------ |
| 3     | Highly relevant; directly answers                |
| 2     | Relevant; useful but possibly incomplete         |
| 1     | Partially relevant; topic-related but not enough |
| 0     | Not relevant                                     |

In the Databricks evaluation, scores of 2 and above are treated as relevant for binary metrics such as Precision\@K and MRR.

### **Why graded relevance matters**

A passage may mention income verification without explaining the required documents.

That passage should not receive the same grade as the clause directly answering the question.

## **29. Recall\@K**

Recall\@K measures how many known relevant items appear in the first K results.

\\[ \operatorname{Recall\@K}= \frac{\text{Relevant items in top K}} {\text{Total known relevant items}} \\]

Suppose a question requires three passages.

The top five contain two.

Then:

\\[ \operatorname{Recall\@5}=\frac23\approx0.667 \\]

### **When Recall\@K matters most**

Use it when missing evidence can cause an incomplete or unsafe conclusion.

For example:

> Explain the tenure rule and all approval exceptions.

If the exception clause is missing, the answer may be materially wrong.

High recall is valuable for compliance, legal requirements and multi-clause policies.

## **30. Precision\@K**

Precision\@K measures the fraction of the first K results that are relevant.

\\[ \operatorname{Precision\@K}= \frac{\text{Relevant results in top K}}{K} \\]

If four of five results are relevant:

\\[ \operatorname{Precision\@5}=\frac45=0.8 \\]

### **When precision matters**

Precision is important when:

- The LLM context window is constrained.
- Unrelated passages increase answer confusion.
- Users expect concise search results.
- Retrieval must identify a specific document.

### **The recall–precision trade-off**

A system that returns many candidates may find more relevant documents but also more irrelevant ones.

Reranking can help prioritize relevant candidates for the final context.

# **Part IX — MRR, DCG and NDCG**

## **31. Mean Reciprocal Rank**

Mean Reciprocal Rank, or MRR, evaluates how early the **first relevant result** appears.

For one query:

\\[ RR=\frac{1}{\text{rank of first relevant result}} \\]

If the first relevant document appears at rank 2:

\\[ RR=\frac12=0.5 \\]

Across multiple queries:

\\[ MRR=\frac1N\sum\_{i=1}^{N}RR_i \\]

Queries with no relevant result contribute zero.

### **Example**

Suppose three questions have first relevant documents at ranks 1, 2 and 4.

\\[ MRR=\frac{1+\frac12+\frac14}{3} =\frac{1.75}{3}\approx0.583 \\]

### **Main limitation**

MRR ignores later relevant results.

If the question requires three separate policy clauses, finding one clause at rank 1 does not establish completeness.

Therefore, combine MRR with Recall\@K or required-fact coverage.

## **32. Discounted Cumulative Gain**

DCG evaluates how much graded relevance appears near the top of the ranking.

A common formula is:

\\[ DCG\@K= \sum\_{i=1}^{K} \frac{2^{rel_i}-1}{\log_2(i+1)} \\]

where \\(rel_i\\) is the graded relevance at rank \\(i\\).

High-relevance items contribute more gain.

Lower-ranked items receive a logarithmic discount.

### **Worked example**

Suppose the first three results have grades:

\\[ [3,2,0] \\]

Then:

\\[ DCG\@3= \frac{2^3-1}{\log_2 2} +\frac{2^2-1}{\log_2 3} +\frac{2^0-1}{\log_2 4} \\]

\\[ =7+\frac3{1.585}+0 \\]

\\[ \approx8.893 \\]

Now consider:

\\[ [0,2,3] \\]

The same relevance grades exist, but the best passage appears later.

The DCG is lower because rank matters.

### **Why this is useful**

RAG prompts often consume the top results preferentially.

Putting strong evidence first helps the application construct useful context.

Databricks' built-in evaluation uses graded relevance and recommends **DCG\@10** as its primary overall retrieval-quality metric.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **33. Normalized DCG**

NDCG compares the observed DCG with the best possible ranking of the available relevant items.

\\[ NDCG\@K= \frac{DCG\@K}{IDCG\@K} \\]

where `IDCG` is the ideal DCG.

Its value ranges from 0 to 1 under the standard nonnegative relevance setup.

- 1 means the observed ranking is ideal for the evaluated relevance grades.
- Lower values indicate less ideal ordering.

### **Important interpretation**

NDCG measures ordering relative to an ideal ranking.

It does not always describe total evidence quantity.

Two result sets can have perfect relative ordering even when they contain different numbers of highly relevant results.

That is one reason Databricks recommends DCG\@10 as a prominent metric in its built-in evaluation dashboard while still reporting NDCG and other metrics.

## **34. Interactive ranking comparison**

**How ranking order affects DCG**

Ranking ARanking BRanking C

Rank 1

3

Rank 2

2

Rank 3

0

Rank 4

1

Rank 5

0

DCG\@5

# **9.323**

NDCG\@5

# **0.993**

Illustrative relevance grades: 0 = not relevant, 3 = highly relevant. Each scenario is evaluated against its own ideal ordering.

Notice that moving a highly relevant result closer to rank 1 improves ranking utility.

Also notice that Ranking C contains more high-relevance evidence than Ranking A, so raw DCG captures a difference that a perfect normalized ordering score may not fully express.

# **Part X — Implement Retrieval Metrics in Python**

## **35. Build a small evaluation dataset**

We'll use synthetic results where document IDs represent evaluated evidence units.

```
ground_truth = {    "Q1": {"doc_a", "doc_b"},    "Q2": {"doc_c"},    "Q3": {"doc_d", "doc_e"}}retrieved = {    "Q1": ["doc_a", "doc_x", "doc_b"],    "Q2": ["doc_y", "doc_c", "doc_z"],    "Q3": ["doc_d", "doc_x", "doc_y"]}
```

### **Implement binary metrics**

```
def recall_at_k(    relevant: set[str],    ranked: list[str],    k: int) -> float:    if not relevant:        return 0.0    return len(        relevant.intersection(ranked[:k])    ) / len(relevant)def precision_at_k(    relevant: set[str],    ranked: list[str],    k: int) -> float:    if k <= 0:        raise ValueError("k must be positive")    return sum(        doc_id in relevant        for doc_id in ranked[:k]    ) / kdef reciprocal_rank(    relevant: set[str],    ranked: list[str]) -> float:    for rank, doc_id in enumerate(        ranked,        start=1    ):
```

### **Evaluate all questions**

```
k = 3rows = []for query_id, relevant in ground_truth.items():    ranked = retrieved[query_id]    rows.append({        "query_id": query_id,        "recall_at_3": recall_at_k(            relevant, ranked, k        ),        "precision_at_3": precision_at_k(            relevant, ranked, k        ),        "reciprocal_rank": reciprocal_rank(            relevant, ranked        )    })for row in rows:    print(row)
```

### **Important evaluation design decisions**

This implementation assumes document IDs are unique in each ranked result list.

If overlapping chunks from one document appear repeatedly, you may need to collapse results by source identity or evaluate against source spans.

It also defines recall as zero when no relevant items are labeled.

For unanswerable queries, use a separate abstention or false-positive retrieval metric rather than interpreting a zero-relevance case as ordinary recall.

## **36. Implement DCG and NDCG**

```
import mathdef dcg_at_k(    grades: list[int],    k: int) -> float:    return sum(        (2 ** grade - 1)        / math.log2(rank + 1)        for rank, grade in enumerate(            grades[:k],            start=1        )    )def ndcg_at_k(    grades: list[int],    k: int) -> float:    observed = dcg_at_k(grades, k)    ideal = dcg_at_k(        sorted(grades, reverse=True),        k    )    return observed / ideal if ideal else 0.0grades = [3, 2, 0, 1, 0]print("DCG@5:", dcg_at_k(grades, 5))print("NDCG@5:", ndcg_at_k(grades, 5))
```

### **Technical limitation of this implementation**

It computes NDCG using the relevance grades supplied in the list.

For a complete retrieval evaluation, the ideal ranking should be determined from all known eligible candidate relevance labels, not merely the observed results, when that information is available.

Otherwise, NDCG can appear artificially high.

This distinction matters when comparing different retrievers with different candidate sets.

## **37. Required-fact coverage**

For banking policy questions, whole-document relevance may not be enough.

Suppose the required facts are:

```
required_facts = {    "tenure_limit",    "exception_conditions",    "approval_authority"}
```

Retrieved evidence supports only:

```
supported_facts = {    "tenure_limit",    "exception_conditions"}
```

Then:

\\[ \text{Coverage}=\frac23 \\]

A custom evaluator can compute the ratio after verified mapping of evidence to facts.

```
def fact_coverage(required, supported):    if not required:        raise ValueError(            "Required facts must be defined"        )    return len(        required & supported    ) / len(required)
```

This is an application-defined metric.

The difficult part is establishing trustworthy evidence-to-fact labels.

An LLM judge can help, but high-impact cases may still require subject-matter expert validation.

# **Part XI — Databricks Built-In Retrieval Quality Evaluation**

## **38. Current Databricks evaluation capability**

Databricks AI Search provides a built-in retrieval-quality evaluation experience, currently in **Beta**.

It can:

1. Generate representative queries from indexed documents.
2. Run ANN, hybrid and full-text retrieval strategies.
3. Compare results with and without the reranker.
4. Use an LLM judge to grade query–passage relevance.
5. Compute metrics and confidence intervals.
6. Display results for comparison over time.

The documented workflow requires a managed Delta Sync AI Search index.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Workflow**

**AI Search index**

**Generate evaluation queries**

Natural-language and keyword-based

**Compare retrieval strategies**

ANN · Full-text · Hybrid · Reranking

**LLM-as-judge relevance grading**

Scores from 0 to 3

**Quality dashboard**

DCG, NDCG, recall, precision, MRR and comparisons

### **How to use it**

From the AI Search index page, select **Evaluate search quality**.

After the evaluation completes, open the results dashboard.

You can compare the tested strategies, inspect poor-performing queries and initiate later evaluation runs.

Databricks recommends DCG\@10 as the principal overall quality indicator in this particular evaluation experience.

### **Important limitation**

Automatically generated queries and LLM-judged labels are useful for comparison, but are not guaranteed to represent every real banking use case.

For production acceptance, add a curated dataset containing:

- Realistic approved policy questions.
- Historical version cases.
- Exact identifiers.
- Financial thresholds.
- Negation.
- Multi-clause exceptions.
- Unanswerable requests.
- Authorized and unauthorized source boundaries.

Use the built-in evaluation to accelerate analysis, not to replace all project-specific verification.

## **39. Human relevance labeling**

Suppose the model judges a passage as highly relevant.

A banking subject-matter expert may disagree because the passage comes from an obsolete policy or applies to a different product.

The issue is not necessarily the judge's understanding of language.

The judge may lack business applicability information.

### **Suggested labeling dimensions**

| Dimension         | Example question                                        |
| ----------------- | ------------------------------------------------------- |
| Topical relevance | Does the passage discuss the requested subject?         |
| Answer usefulness | Does it contain the needed information?                 |
| Source authority  | Is the document approved and applicable?                |
| Temporal validity | Does it apply to the question's date?                   |
| Completeness      | Does it include required exceptions and qualifications? |
| Authorization     | Is the passage permitted for this requesting identity?  |

These dimensions should not all be collapsed into one generic similarity score without a clear evaluation policy.

### **Inter-rater consistency**

If different reviewers assign very different grades to the same passage, the evaluation results become less reliable.

A useful response is to establish:

- Clear labeling rubrics.
- Representative examples for each grade.
- Reviewer calibration.
- Adjudication for disagreements.
- Versioned ground truth.

This is an important bridge from Domain 2 into Domain 6, Evaluation and Monitoring.

# **Part XII — Failure Diagnosis**

## **40. Diagnose retrieval failures by stage**

A common mistake is changing the embedding model whenever an answer is wrong.

But retrieval failures originate from multiple possible stages.

1

**Source coverage**

Does the authoritative document actually exist in the corpus?

2

**Parsing and cleaning**

Was the relevant text or table preserved correctly?

3

**Chunking**

Was the rule separated from essential context?

4

**Index freshness**

Has the latest source state been synchronized?

5

**Embedding relevance**

Does vector search find conceptually related evidence?

6

**Lexical relevance**

Are exact codes or terms being recognized?

7

**Metadata filtering**

Are valid records accidentally excluded?

8

**Reranking**

Are useful candidates ordered correctly?

9

**Context assembly**

Did necessary evidence survive deduplication and token budgeting?

10

**Generation**

Did the LLM interpret the supplied evidence correctly?

### **Failure A — Relevant document is missing from the index**

**Symptom:** The correct policy is never retrieved.

**Diagnosis:** Check source ingestion, parsing, approval scope, Delta records and index synchronization.

**Incorrect reaction:** Immediately replace the LLM.

### **Failure B — Correct source is indexed but never retrieved**

**Symptom:** Vector search returns thematically similar but incorrect passages.

**Diagnosis:** Compare ANN, full-text and hybrid; investigate chunking and embedding model suitability.

### **Failure C — Correct source retrieved at a low rank**

**Symptom:** Evidence appears at rank 20, outside the final prompt context.

**Diagnosis:** Evaluate reranking and candidate selection.

### **Failure D — Correct source excluded by metadata filters**

**Symptom:** The index contains the right policy but filtered queries return nothing.

**Diagnosis:** Check metadata completeness, effective dates, source-scope logic and endpoint-specific filtering behavior.

**Security rule:** Do not bypass mandatory authorization to make the search succeed.

### **Failure E — High retrieval scores but incomplete answers**

**Symptom:** Topically relevant passages are retrieved, but a material exception is missing.

**Diagnosis:** Evaluate required-fact coverage, parent-child context expansion and evidence-selection logic.

### **Failure F — Reranker adds no improvement**

**Symptom:** Quality remains unchanged, while latency increases.

**Diagnosis:** The initial ranking may already be strong, the reranking fields may be poorly chosen, or candidate recall may be inadequate.

Consider omitting the reranker if measured benefit does not justify the cost.

## **41. Diagnostic decision matrix**

| Observation                                    | Likely next investigation                         |
| ---------------------------------------------- | ------------------------------------------------- |
| Hybrid much better than ANN                    | Exact terminology and identifiers matter          |
| Full-text much better than ANN                 | Embedding quality or domain coverage              |
| Reranker greatly improves top results          | Initial ranking lacks fine-grained discrimination |
| Reranker changes nothing                       | Candidate quality, fields or existing ranking     |
| Every strategy performs poorly                 | Source quality, chunking, relevance labels        |
| Correct documents missing only after filtering | Metadata and authorization scope                  |
| Many duplicate results                         | Chunk overlap, deduplication, parent expansion    |
| Older policy outranks current version          | Temporal validity and source selection            |
| Retrieval is good but answer is wrong          | Generation and answer validation                  |

Databricks' retrieval-quality documentation provides similar diagnostic patterns and recommends evaluating hybrid search, metadata filters and reranking before investing immediately in more complex retrieval architectures.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



# **Part XIII — Latency, Cost and Throughput**

## **42. Retrieval quality must respect application latency**

A high-quality retrieval system may still be unsuitable if it violates response-time requirements.

Consider two applications.

**Internal policy assistant:** Employees may tolerate a few seconds for a well-grounded explanation.

**Search-as-you-type interface:** Users may expect results within a small fraction of a second.

The same reranking configuration may be appropriate for the first but too slow for the second.

### **Illustrative latency breakdown**

| Stage                          | Duration     |
| ------------------------------ | ------------ |
| Query embedding                | 120 ms       |
| ANN/hybrid candidate retrieval | 100 ms       |
| Reranking                      | 500 ms       |
| Context assembly               | 40 ms        |
| LLM generation                 | 1,500 ms     |
| **Nominal total**              | **2,260 ms** |

These are synthetic values, not Databricks benchmarks.

Reranking represents a substantial proportion of the retrieval time but a smaller proportion of the complete RAG response time.

This is one reason reranking may be more acceptable for conversational RAG than for interactive search interfaces.

### **42.1 First-stage retrieval versus reranking trade-offs**

| Configuration        | Expected characteristic                         |
| -------------------- | ----------------------------------------------- |
| ANN only             | Lower retrieval complexity                      |
| Full-text only       | Strong exact-term matching                      |
| Hybrid               | Better coverage of mixed query types            |
| ANN + reranker       | Improved fine-grained semantic ordering         |
| Hybrid + reranker    | Broad candidates plus detailed ranking          |
| Large candidate sets | More potential evidence, higher processing cost |

No configuration is always the best.

Measure the specific workload.

## **43. Synthetic strategy comparison**

Recall\@5

Precision\@5

0%25%50%75%100%ANNFull-textHybridHybrid + rerank

Hypothetical evaluation results only. No actual index tests were performed.

In this illustration, reranking improves precision but does not increase candidate recall.

That matches the architecture: reranking primarily reorders an existing candidate set.

If the relevant evidence was never retrieved, reranking alone cannot add it.

### **A subtle evaluation point**

If Recall\@5 is measured after reranking, it **can** change because a relevant candidate from outside the initial top five may be promoted into the final top five.

The ceiling is the relevance coverage of the complete candidate set supplied to the reranker.

Therefore, distinguish:

- Candidate Recall\@N before reranking.
- Final Recall\@K after reranking.

These measure different stages.

## **44. Cost optimization**

Important cost drivers include:

- Query embedding inference.
- Search index infrastructure.
- Number of retrieval requests.
- Reranking operations.
- Additional query transformations.
- Context tokens sent to the LLM.
- Monitoring and evaluation jobs.

### **Practical optimization order**

First, remove unnecessary work.

Then improve candidate quality.

Then introduce more expensive techniques only if needed.

For example:

```
Baseline ANN
     ↓
Evaluate
     ↓
Enable appropriate metadata filters
     ↓
Evaluate
     ↓
Test hybrid retrieval
     ↓
Evaluate
     ↓
Add reranking
     ↓
Evaluate quality, latency and cost
```

This avoids building a complex system without knowing which component provides value.

### **Why caching is tricky**

Caching query results can reduce latency and cost.

But for banking-policy questions, cached results must respect:

- User authorization.
- Policy-version changes.
- Index freshness.
- Query context.
- Applicable dates.

A cached answer based on last month's policy is not acceptable merely because it is fast.

# **Part XIV — Practical Banking Cases**

## **45. Scenario A: Exact policy-code lookup**

**Question:**

> Find policy HL-POL-0042.

**Recommended retrieval:** Exact lookup or full-text retrieval.

**Reasoning:** The identifier is the primary signal.

ANN alone may retrieve conceptually related policies with different IDs.

## **46. Scenario B: Paraphrased eligibility requirements**

**Question:**

> What records does a borrower who operates a small company need to provide?

**Relevant source:**

> Self-employed mortgage applicants must submit tax assessments and business financial statements.

**Recommended retrieval:** ANN or hybrid search.

**Reasoning:** Conceptual similarity connects the differently worded query and source.

## **47. Scenario C: Exact code and conceptual language**

**Question:**

> Under HL-POL-0042, what is the income-document exception for business owners?

**Recommended retrieval:** Hybrid search with appropriate policy filters.

**Reasoning:** The identifier needs exact matching, while the remainder benefits from semantic retrieval.

## **48. Scenario D: Incorrect applicant category**

**Question:**

> Which documents do self-employed applicants need?

**Initial results:**

1. Salaried applicant requirements.
2. Self-employed applicant requirements.
3. General eligibility requirements.

**Recommended improvement:** Reranking, with useful section headings and source text included.

**Reasoning:** The initial retriever found the relevant evidence, but its ranking needs improvement.

## **49. Scenario E: Obsolete policy answer**

**Question:**

> What is the current maximum tenure?

**Problem:** Search returns an old policy with a different tenure value.

**Recommended improvement:** Correct active-source selection, effective-date filtering and synchronization.

**Reasoning:** A semantically relevant source can be business-inapplicable.

Reranking cannot be trusted to establish legal policy authority.

## **50. Scenario F: Missing exception**

**Question:**

> Explain the maximum tenure and its exceptions.

**Problem:** Only the main rule is retrieved.

**Recommended improvement:** Increase candidate coverage, preserve rule/exception relationships, or apply parent-child retrieval.

**Reasoning:** The failure is missing evidence, not necessarily poor answer wording.

## **51. Scenario G: High-throughput search bar**

**Requirement:** Hundreds of short searches per second with strict latency limits.

**Recommended reasoning:** Benchmark ANN, lexical and hybrid configurations before enabling expensive reranking.

**Reasoning:** The system must balance quality and latency under the actual throughput requirement.

Do not assume a RAG chatbot's optimal configuration also fits a low-latency search interface.

# **Part XV — Certification Exam Reasoning**

## **52. Worked architectural reasoning patterns**

The official certification specifically emphasizes retrieval performance tools and metrics and the role of reranking.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



| Scenario                                                  | Correct architectural principle                         |
| --------------------------------------------------------- | ------------------------------------------------------- |
| One million document vectors must be searched efficiently | Use ANN-style indexed vector retrieval                  |
| User queries contain exact policy identifiers             | Evaluate lexical or hybrid search                       |
| User wording differs from document wording                | Semantic embeddings help                                |
| Both identifiers and paraphrases matter                   | Hybrid retrieval                                        |
| Relevant documents exist but are ranked poorly            | Reranking                                               |
| Relevant documents never reach the candidate set          | Improve first-stage retrieval or source preparation     |
| Some retrieved records are superseded                     | Apply authoritative metadata constraints                |
| The task requires all relevant regulatory clauses         | Emphasize Recall\@K and fact coverage                   |
| Only the first useful result matters                      | MRR                                                     |
| Evaluate graded relevance and ordering                    | DCG or NDCG                                             |
| Too many top results are irrelevant                       | Precision\@K                                            |
| Compare retrieval configurations automatically            | AI Search retrieval-quality evaluation                  |
| Reranking improves quality but violates latency           | Reconsider or selectively apply reranking               |
| All strategies perform poorly                             | Investigate data, chunking, source coverage and labels  |
| The search is relevant but the final answer is wrong      | Investigate generation, grounding and answer validation |

### **Exam trap A — ANN always finds the exact nearest neighbor**

Incorrect.

ANN is approximate. Its advantage is efficient retrieval at scale.

### **Exam trap B — Hybrid search is just averaging cosine and lexical scores**

Incorrect for Databricks AI Search.

Its documented hybrid method uses Reciprocal Rank Fusion of ANN and full-text rankings.

### **Exam trap C — A reranker searches the entire corpus**

Incorrect.

It evaluates an initial candidate set.

### **Exam trap D — Reranking always improves Recall\@K**

Incorrect as a universal claim.

It can improve final top-K recall by promoting relevant candidates, but cannot recover evidence absent from the candidate pool.

### **Exam trap E — NDCG and Recall\@K measure the same thing**

Incorrect.

Recall measures relevant-evidence coverage.

NDCG measures ranked graded relevance relative to an ideal ranking.

### **Exam trap F — High similarity means the policy is authoritative**

Incorrect.

Approval status, effective dates, product scope, and user permissions are separate constraints.

### **Exam trap G — An LLM-judged evaluation is ground truth**

Incorrect.

LLM judges are useful evaluation tools, but can make mistakes and may not know business-specific source authority.

### **Exam trap H — Enabling reranking is always free**

Incorrect.

Reranking adds processing, latency and potentially additional service costs.

### **Exam trap I — A SQL&#x20;**`WHERE`**&#x20;after vector retrieval is equivalent to index-side filtering**

Not necessarily.

Filtering a limited retrieved result set afterward can lose eligible relevant documents.

## **53. Retrieval design decision framework**

1

**Define the information need**

Determine what a correct answer requires.

2

**Establish source authority**

Identify authorized documents, policy versions and effective dates.

3

**Build ground truth**

Label relevant source spans and required facts.

4

**Choose first-stage retrieval**

Evaluate ANN, full-text and hybrid.

5

**Apply trusted filtering**

Enforce source scope and available metadata constraints.

6

**Evaluate candidate recall**

Ensure necessary evidence reaches the candidate set.

7

**Consider reranking**

Improve ordering where measured benefit justifies latency.

8

**Build final context**

Deduplicate, preserve citations and enforce token budgets.

9

**Evaluate end-to-end quality**

Verify grounding, answer correctness and completeness.

10

**Monitor and improve**

Track regressions, index freshness, latency and cost.

## **54. Consolidated retrieval architecture**

**Authenticated banking question**

**Trusted query and access interpretation**

Product · As-of date · Authorized source scope

**ANN**

Semantic matching

**Full-text**

Lexical matching

**Hybrid fusion and filtering**

**Optional reranking**

**Source-grounded context**

Deduplicated passages, metadata and citations

**LLM generation and output validation**

This pipeline brings together the major concepts from Domain 2.

The original source quality, chunk boundaries, embeddings, source metadata, retrieval method and ranking all influence the final evidence available to the model.

## **55. Official documentation**

[Databricks Generative AI Engineer Associate — March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Domain 2 retrieval-performance, advanced chunking and reranking objectives

[Query an AI Search Index](https://docs.databricks.com/aws/en/ai-search/query-ai-search?utm_source=chatgpt.com)ANN, hybrid, full-text, filtering, Python SDK and reranking

[Databricks SQL vector_search()](https://docs.databricks.com/gcp/en/sql/language-manual/functions/vector_search?utm_source=chatgpt.com)SQL query syntax, managed and self-managed vectors, hybrid retrieval

[Evaluate AI Search Retrieval Quality](https://docs.databricks.com/aws/en/ai-search/retrieval-quality-eval?utm_source=chatgpt.com)Built-in comparison, graded relevance, DCG\@10, NDCG, recall, precision and MRR

[AI Search Retrieval Quality Guide](https://docs.databricks.com/aws/en/ai-search/retrieval-quality?utm_source=chatgpt.com)Systematic optimization, metadata filtering, hybrid search and reranking

## **56. Lesson 2.6 — Key takeaways**

1. **ANN retrieves semantically similar vectors efficiently, but approximately.**
2. **Lexical search is valuable for exact codes and specialized terminology.**
3. **Hybrid retrieval combines lexical and semantic signals using rank fusion.**
4. **Metadata filtering enforces structured applicability constraints.**
5. **Authorization must be independent of the model and retrieval ranking.**
6. **Reranking reevaluates candidates; it is not a replacement for first-stage retrieval.**
7. **Recall\@K measures evidence coverage.**
8. **Precision\@K measures relevance concentration among returned results.**
9. **MRR measures how quickly the first relevant result appears.**
10. **DCG and NDCG evaluate graded relevance and ranking order.**
11. **Databricks provides built-in retrieval-quality evaluation and a reranker.**
12. **Choose retrieval strategies using measured quality, latency and cost—not assumptions.**

## **Domain 2 — Lesson 2.6 complete**

**Teaching content complete**

We have covered ANN, lexical and semantic search, hybrid fusion, metadata filtering, reranking, Python and SQL integration, retrieval metrics, Databricks evaluation, latency, cost, failure diagnosis, and certification reasoning.

Domain 2 curriculum coverage

6 / 7 lessons

**Next: Lesson 2.7 — End-to-End RAG Data Preparation, Quality Gates, and Production Readiness**

Our final Domain 2 lesson will integrate source selection, parsing, cleaning, chunking, embeddings, Delta Lake, Unity Catalog, AI Search indexing, retrieval evaluation, incremental refresh, and governance into one complete banking RAG data architecture.

Continue to Lesson 2.7&#x20;
