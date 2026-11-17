# **Domain 2 — Data Preparation**

## **Lesson 2.5: Embeddings, Vector Representations, and Embedding Model Selection**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.5

Embeddings & Semantic Retrieval

Suggested study time: 4–6 hours, including implementation and retrieval evaluation

## **1. Purpose and certification alignment**

In Lessons 2.1–2.4, we built a document preparation pipeline:

- Parse PDFs, DOCX, HTML and scanned documents.
- Normalize content without changing its meaning.
- Split documents into coherent chunks.
- Persist those chunks in governed Delta Lake tables.
- Prepare them for synchronization into Databricks AI Search.

Now we need to understand how the search engine determines which chunks are semantically related to a user's question.

This is where **embedding models** become essential.

The Databricks Generative AI Engineer Associate certification assesses the design and implementation of RAG applications, including vector-based semantic retrieval, model selection, and the use of Databricks AI Search. Domain 2 — Data Preparation accounts for 14% of the exam.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Databricks



Our central principle is:

**An embedding model transforms content into numerical representations for similarity search. A good embedding model is one that retrieves the right evidence for your real tasks—not simply one that produces large or sophisticated vectors.**

We will continue using the fictional Enterprise Banking Knowledge Assistant, working with mortgage policies, loan terminology, financial tables, multilingual documents, and policy versions.

## **2. Learning objectives**

By the end of this lesson, you should understand:

1. What embedding vectors represent and how embedding models learn useful similarity.
2. The differences between semantic search, keyword search, and hybrid search.
3. Vector dimensionality, cosine similarity, dot product, and Euclidean distance.
4. Why vector normalization changes similarity rankings.
5. Embedding token limits, chunk sizes, truncation, and long-document handling.
6. Query/document compatibility and asymmetric retrieval models.
7. Model selection for multilingual and domain-specific banking content.
8. Current Databricks embedding model and endpoint capabilities.
9. Managed versus self-managed embeddings in Databricks AI Search.
10. Python, SQL, and PySpark embedding workflows.
11. Retrieval quality, latency, cost, security, and model migration.
12. Worked certification reasoning patterns.

No knowledge checks are included.

# **Part I — What Is an Embedding?**

## **3. From text to numbers**

Computers cannot directly calculate semantic similarity between natural-language sentences in the way humans do.

Consider these three statements:

**A.** "What income documents do self-employed mortgage applicants need?"

**B.** "Evidence requirements for borrowers who operate their own businesses."

**C.** "How do I reset my online banking password?"

A human recognizes that A and B are closely related, even though they share few exact words.

C concerns a different topic.

Traditional keyword matching may struggle with A and B because their wording differs.

An embedding model attempts to represent their meaning in a numerical space so that semantically related inputs have useful geometric relationships.

### **3.1 Embedding function**

Let \\(x\\) be a piece of text.

An embedding model implements a function:

\\[ f\_\theta(x)=\mathbf{v}\in\mathbb{R}^d \\]

Where:

- \\(f\_\theta\\) is the trained embedding model.
- \\(x\\) is the input text.
- \\(\mathbf{v}\\) is its embedding vector.
- \\(d\\) is the vector's dimensionality.

For example, a hypothetical four-dimensional embedding might look like:

```
[0.18, -0.42, 0.71, 0.09]
```

The individual coordinates are generally not directly interpretable as named concepts such as "mortgage" or "income."

The information is encoded across the vector as a whole.

### **3.2 The core retrieval pipeline**

OFFLINE — BUILD THE SEARCH INDEX

**Policy chunks in Delta Lake**

Text, IDs, effective dates, source metadata

**Embedding model**

Generate numerical representation for each chunk

**AI Search index**

Vectors associated with chunk IDs and metadata

ONLINE — ANSWER AN EMPLOYEE'S QUESTION

**Employee question**

**Compatible query embedding**

**Similarity retrieval with authorization filters**

**Relevant source passages**

Supplied to the generation model as evidence

Notice that the **embedding model retrieves evidence**, while the **generation model produces the final explanation**.

These are different responsibilities.

## **4. What does an embedding model actually learn?**

An embedding model is trained to create useful relationships between representations.

A common training approach exposes the model to pairs or groups of texts with known relevance relationships.

For example:

- A question and a passage that correctly answers it.
- Two descriptions of the same concept.
- A relevant document and less-relevant alternatives.

Training can encourage relevant pairs to score more similarly than unrelated pairs.

This is often described as **contrastive learning**, although embedding models can use different objectives and training strategies.

### **Conceptual training objective**

Given a query \\(q\\), a relevant document \\(d^+\\), and an irrelevant document \\(d^-\\), the desired relationship is:

\\[ s(f(q),f(d^+)) > s(f(q),f(d^-)) \\]

Here, \\(s\\) is an appropriate similarity function.

The model is not necessarily learning a universal, perfect representation of human meaning.

It learns patterns useful for the tasks and data represented during training.

### **Important limitation**

Two sentences may be very similar semantically but differ in a critical fact:

> The maximum mortgage tenure is 25 years.

> The maximum mortgage tenure is 30 years.

An embedding model may place these sentences close together because nearly all their wording is identical.

That does not mean the policies are equivalent.

**Embedding similarity measures representational resemblance, not factual correctness or business authority.**

# **Part II — Semantic Search Versus Keyword Search**

## **5. Keyword retrieval**

Keyword retrieval relies on lexical evidence, such as exact terms or their normalized variants.

For example, the query:

> Find policy HL-POL-0042.

contains a specific identifier.

An exact match or lexical retrieval method is highly valuable here.

Keyword search can also distinguish numbers and uncommon product codes that semantic representations may not reliably separate.

### **Strengths**

- Exact identifiers.
- Product names.
- Specific dates.
- Policy reference numbers.
- Rare terminology.
- Precise phrases.

### **Weaknesses**

It can miss passages expressed using synonyms or paraphrases.

For example, "self-employed borrower" and "business owner" may refer to related concepts even without matching every word.

## **6. Semantic retrieval**

Semantic retrieval compares numerical representations.

Consider the query:

> Which documents are required for a borrower who owns a business?

A document might say:

> Self-employed applicants must submit tax assessments and business financial statements.

These passages are related even though the wording differs.

Embedding-based retrieval is designed to capture such relationships.

### **Strengths**

- Paraphrases.
- Conceptual similarity.
- Vocabulary variation.
- Some multilingual or cross-lingual relationships, depending on the model.

### **Weaknesses**

- Critical numeric differences.
- Exact identifiers.
- Domain-specific abbreviations unfamiliar to the model.
- Negation and subtle policy exceptions.
- Potentially incorrect conceptual matches.

## **7. Hybrid retrieval**

Hybrid retrieval combines lexical and semantic retrieval signals.

This is especially useful for enterprise banking questions that contain both exact identifiers and conceptual language.

For example:

> Under HL-POL-0042, what documents must a self-employed borrower provide?

The identifier `HL-POL-0042` is a lexical cue.

The remaining question benefits from semantic matching.

**Question**

**Lexical retrieval**

Exact codes and terms

**Vector retrieval**

Semantic similarity

**Hybrid ranking and optional reranking**

**Relevant policy evidence**

Databricks AI Search supports vector retrieval, hybrid retrieval, and full-text search in supported index configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Exam principle**

A vector model is not always the right tool for exact lookup.

Use semantic retrieval for conceptual relevance, lexical retrieval for exact matching, and evaluate hybrid search when both are important.

# **Part III — Vector Geometry and Similarity**

## **8. Vector dimensionality**

An embedding is a vector with a fixed number of coordinates for a given output configuration.

For example:

\\[ \mathbf v=[v_1,v_2,\dots,v_d] \\]

If \\(d=1024\\), every resulting vector from that configuration contains 1,024 numerical values.

### **What does dimensionality mean?**

Dimensionality describes the number of coordinates in the representation.

It does **not** directly describe:

- Number of words.
- Number of documents.
- Number of topics.
- Maximum input tokens.
- Number of sentences.

These quantities are independent.

### **A two-dimensional analogy**

Real embedding spaces often have hundreds or thousands of dimensions, which are difficult to visualize.

We can use two dimensions to understand the geometry.

Conceptual 2D projection. These positions are illustrative—not actual embeddings or measured similarities.

A and B point in similar directions.

C is more separated.

A real model learns a far higher-dimensional geometry, and projections into two dimensions can lose information.

## **9. Dot product**

The dot product measures a relationship between two vectors.

For vectors:

\\[ \mathbf a=[a_1,a_2,\dots,a_d] \\]

\\[ \mathbf b=[b_1,b_2,\dots,b_d] \\]

the dot product is:

\\[ \mathbf a\cdot\mathbf b =\sum\_{i=1}^{d}a_i b_i \\]

### **Worked example**

Let:

\\[ \mathbf a=[3,4] \\]

\\[ \mathbf b=[6,8] \\]

Then:

\\[ \mathbf a\cdot\mathbf b=(3)(6)+(4)(8)=50 \\]

The vectors point in exactly the same direction.

However, the dot product also reflects their magnitudes.

### **Interactive vector illustration**

\\(\mathbf a\cdot\mathbf b=a_xb_x+a_yb_y=\lVert\mathbf a\rVert\lVert\mathbf b\rVert\cos\theta\\)

\\(4(-1)+1(3)=-1\\)

Obtuse angle: negative

Inputs

x, yr, θ

\\(a_x\\)

\\(a_y\\)

\\(b_x\\)

\\(b_y\\)

Drag vector a or b

-6-4-2246-6-4-224xyab

Give feedback

This visualization demonstrates how the dot product changes with vector direction and magnitude.

### **Why magnitude matters**

Compare a query:

\\[ \mathbf q=[1,0] \\]

with two documents:

\\[ \mathbf d_1=[10,0] \\]

\\[ \mathbf d_2=[0.8,0.6] \\]

Their dot products are:

\\[ \mathbf q\cdot\mathbf d_1=10 \\]

\\[ \mathbf q\cdot\mathbf d_2=0.8 \\]

The first document receives a much larger dot-product score because its vector is longer.

This may or may not be desirable, depending on how the embedding model was trained and how the search index scores vectors.

## **10. Vector magnitude**

The Euclidean magnitude of a vector is:

\\[ \\|\mathbf v\\|=\sqrt{\sum\_{i=1}^{d}v_i^2} \\]

For \\([3,4]\\):

\\[ \\|\mathbf v\\|=\sqrt{3^2+4^2}=5 \\]

Magnitude becomes important when distinguishing dot product from cosine similarity.

## **11. Cosine similarity**

Cosine similarity compares the direction of two nonzero vectors.

\\[ \operatorname{cosine}(\mathbf a,\mathbf b)= \frac{\mathbf a\cdot\mathbf b} {\\|\mathbf a\\|\\|\mathbf b\\|} \\]

Its value ranges from −1 to 1 for real-valued nonzero vectors.

| Cosine similarity | Geometric interpretation     |
| ----------------- | ---------------------------- |
| 1                 | Same direction               |
| 0                 | Orthogonal                   |
| −1                | Opposite direction           |
| 0.8               | Relatively similar direction |
| −0.5              | Obtuse angle                 |

A cosine score of 0.8 does **not** mean the document has an 80% probability of being relevant.

It is a geometric score, not a calibrated probability.

### **Worked example**

Let:

\\[ \mathbf a=[1,0],\quad \mathbf b=[0.8,0.6] \\]

We have:

\\[ \\|\mathbf a\\|=1,\qquad \\|\mathbf b\\|=1 \\]

and:

\\[ \mathbf a\cdot\mathbf b=0.8 \\]

Therefore:

\\[ \operatorname{cosine}(\mathbf a,\mathbf b)=0.8 \\]

### **Why cosine is useful**

It removes the direct effect of vector magnitude.

That makes it useful when the embedding model's intended similarity interpretation is primarily directional.

But cosine is not automatically the best metric for every model.

Use the metric recommended for the chosen embedding model and supported by the retrieval system.

## **12. Vector normalization**

L2 normalization converts a nonzero vector to unit length.

\\[ \widehat{\mathbf v}= \frac{\mathbf v}{\\|\mathbf v\\|} \\]

After normalization:

\\[ \\|\widehat{\mathbf v}\\|=1 \\]

For unit vectors:

\\[ \widehat{\mathbf a}\cdot\widehat{\mathbf b} = \operatorname{cosine}(\mathbf a,\mathbf b) \\]

This is a crucial relationship.

**Dot product and cosine similarity produce the same ranking when all compared vectors have been normalized to unit length.**

Without normalization, the rankings may differ.

### **Python demonstration**

```
import numpy as npa = np.array([1.0, 0.0])b = np.array([0.8, 0.6])c = np.array([10.0, 0.0])def l2_normalize(v):    magnitude = np.linalg.norm(v)    if magnitude == 0:        raise ValueError(            "Cannot normalize a zero vector"        )    return v / magnitudedef cosine_similarity(x, y):    return float(        np.dot(            l2_normalize(x),            l2_normalize(y)        )    )print("Dot(a, b):", np.dot(a, b))print("Dot(a, c):", np.dot(a, c))print("Cosine(a, b):", cosine_similarity(a, b))print("Cosine(a, c):", cosine_similarity(a, c))
```

Expected conceptual results:

```
Dot(a, b): 0.8
Dot(a, c): 10.0
Cosine(a, b): 0.8
Cosine(a, c): 1.0
```

The dot product strongly favors the long vector `c`, while cosine identifies it as exactly aligned with `a`.

## **13. Euclidean distance**

Euclidean distance measures the straight-line distance between vectors:

\\[ d(\mathbf a,\mathbf b)= \sqrt{\sum\_{i=1}^{d}(a_i-b_i)^2} \\]

A smaller distance means vectors are geometrically closer.

For unit-normalized vectors:

\\[ \\|\widehat{\mathbf a}-\widehat{\mathbf b}\\|^2 =2-2\operatorname{cosine}(\mathbf a,\mathbf b) \\]

Therefore, with unit-normalized embeddings, minimizing Euclidean distance and maximizing cosine similarity produce equivalent rankings.

Without normalization, they need not.

### **Similarity metric comparison**

| Metric                      | Considers magnitude?   | Directional interpretation | Main consideration           |
| --------------------------- | ---------------------- | -------------------------- | ---------------------------- |
| Dot product                 | Yes                    | Partly                     | Magnitudes affect scores     |
| Cosine similarity           | No                     | Yes                        | Undefined for zero vectors   |
| Euclidean distance          | Yes                    | Not purely                 | Absolute spatial distance    |
| Dot product on unit vectors | No magnitude variation | Yes                        | Equivalent to cosine ranking |

### **Exam reasoning**

The most important facts are:

- Embeddings are vectors.
- Similarity metrics rank candidates.
- Normalization changes how magnitude influences similarity.
- The score is not automatically a probability.
- A vector score alone does not establish factual correctness.

# **Part IV — Embedding Dimensions, Storage, and Model Constraints**

## **14. Does a higher embedding dimension mean better retrieval?**

Not necessarily.

A 3,072-dimensional model may outperform a 1,024-dimensional model on one benchmark and perform worse on another specialized dataset.

Embedding quality depends on:

- Training data.
- Training objectives.
- Query/document representations.
- Model architecture.
- Domain coverage.
- Language coverage.
- Tokenization.
- Input preparation.
- Similarity metric.
- Retrieval and ranking configuration.

Dimensionality is one design attribute, not a universal quality score.

### **14.1 Storage impact**

For a dense embedding stored as 32-bit floating-point values, raw vector storage is approximately:

\\[ S\_{\text{vector}}=4d\text{ bytes} \\]

For 1 million vectors:

| Dimensions | Raw vector bytes per record | Raw vector storage |
| ---------- | --------------------------- | ------------------ |
| 384        | 1,536 B                     | 1.536 GB           |
| 768        | 3,072 B                     | 3.072 GB           |
| 1,024      | 4,096 B                     | 4.096 GB           |
| 1,536      | 6,144 B                     | 6.144 GB           |
| 3,072      | 12,288 B                    | 12.288 GB          |

These are decimal gigabytes and exclude index structures, replicated data, metadata, compression, and other overhead.

If vectors use a different precision or quantization strategy, storage requirements change.

### **14.2 Dimension consistency**

Suppose an index is configured for 1,024-dimensional vectors.

A 768-dimensional vector cannot simply be inserted as an ordinary vector of the configured dimensionality.

Likewise, even if two models both produce 1,024 dimensions, their coordinate spaces are not necessarily compatible.

**Matching dimensions do not imply matching embedding spaces.**

This is critical when changing models.

## **15. Embedding input token limits**

An embedding model has a maximum supported input length.

That limit can differ substantially across models.

The current Databricks model documentation includes these examples:

| Databricks model                  | Embedding dimensions      | Documented input context | Primary characteristics         |
| --------------------------------- | ------------------------- | ------------------------ | ------------------------------- |
| `databricks-bge-large-en`         | 1,024                     | 512 tokens               | English, normalized vectors     |
| `databricks-gte-large-en`         | 1,024                     | 8,192 tokens             | English, unnormalized vectors   |
| `databricks-qwen3-embedding-0-6b` | Configurable, up to 1,024 | Approximately 32K tokens | Multilingual, instruction-aware |

These specifications are documented for the current supported model configurations, but endpoint availability and serving parameters should be verified in the target workspace.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Important distinction**

**Embedding dimension is not the embedding token limit.**

For example, GTE Large produces a 1,024-dimensional embedding even when the input contains substantially fewer or more than 1,024 tokens, provided it fits the model's supported input length.

### **Why this matters for Lesson 2.3**

Suppose your chunks contain 700 tokens.

They may fit GTE Large but exceed the documented 512-token window of BGE Large.

That makes the existing chunking configuration potentially incompatible with BGE Large.

The correct solution may involve:

- Reducing chunk size.
- Re-chunking at structure-aware boundaries.
- Choosing a model with a larger supported input window.
- Using supported truncation only when its information loss is acceptable.

For policy data, silent truncation can be dangerous because a qualifying exception may appear near the end of a passage.

## **16. Long-context embeddings are not automatically superior**

Imagine embedding an entire 20-page policy section as one vector.

Even if the model accepts the input length, the representation must compress many distinct ideas into one vector.

The section may discuss:

- Eligibility.
- Income verification.
- Tenure.
- Exceptions.
- Escalation.
- Documentation.

A query about one narrow requirement may not match the broad vector as effectively as a well-formed chunk about that requirement.

This is a representation-granularity problem.

### **Practical design rule**

Choose the chunking strategy and embedding model together.

A longer model input window gives you flexibility, but does not remove the need for meaningful chunk boundaries.

# **Part V — Query and Document Embedding Compatibility**

## **17. Why the same embedding space matters**

Suppose our source documents are embedded with model A:

\\[ \mathbf d=f_A(\text{document}) \\]

But user queries are embedded with model B:

\\[ \mathbf q=f_B(\text{question}) \\]

Unless these models were intentionally designed to produce compatible representations, comparing \\(\mathbf q\\) with \\(\mathbf d\\) is generally invalid.

Even equal dimensions do not solve the problem.

### **Correct default architecture**

**Document text**

Prepared policy chunk

**Embedding model A**

**User query**

Employee question

**Compatible model A**

**Comparable vectors**

Same compatible embedding space and output configuration

### **Model upgrades**

When changing from model A to model B:

1. Generate embeddings for the corpus with model B.
2. Configure a compatible new index.
3. Embed queries with model B's required query procedure.
4. Evaluate retrieval quality.
5. Promote the new index after validation.

Do not mix arbitrary model A and model B vectors in one search space.

## **18. Symmetric versus asymmetric embedding tasks**

Not every embedding model treats queries and documents identically.

### **Symmetric similarity**

The inputs have similar roles.

Examples:

- Detecting near-duplicate documents.
- Comparing two policy clauses.
- Clustering related support articles.

### **Asymmetric retrieval**

The inputs have different roles.

For example:

**Query:** "Which documents are required?"

**Document:** A full paragraph containing the answer.

The query is short and interrogative.

The document is longer and explanatory.

Some embedding models are trained with different query and document representations or instructions.

### **Query instructions**

A model may recommend an input prefix such as:

```
Represent this sentence for searching relevant passages:
```

The current Databricks documentation mentions such an instruction for BGE Large's query side, while noting that its usefulness is domain dependent.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



Other instruction-aware models have their own required or recommended formatting.

### **Correct principle**

**Compatible query and document embeddings do not always mean identical input strings or identical preprocessing.**

They mean using the model's intended query/document encoding process within one compatible representation space.

### **Example architecture**

```
def encode_document(text: str):    return embedding_model.embed_document(text)def encode_query(question: str):    return embedding_model.embed_query(question)
```

This is a conceptual interface, not a literal requirement of every SDK.

The two methods may apply different instructions while using a compatible model.

# **Part VI — Banking Terminology and Multilingual Retrieval**

## **19. Why general embedding benchmarks are insufficient**

A model may perform well on general-purpose semantic search but struggle with specialized banking vocabulary.

Consider:

- LTV — loan-to-value ratio.
- DSR — debt-servicing ratio, in contexts using that term.
- TDSR — total debt servicing ratio.
- NPL — non-performing loan.
- KYC — know your customer.
- AML — anti-money laundering.
- ECL — expected credit loss.
- Collateral haircut.
- Underwriting exception.
- Loan covenant.

These terms may be used differently across regions, products, and institutional procedures.

The model may also encounter internal abbreviations that were absent from its training data.

### **Banking semantic failure**

Question:

> What is the TDSR treatment for variable income?

A relevant policy passage might discuss:

> Total debt servicing ratio calculations for applicants with irregular earnings.

A good embedding model should connect the abbreviation to the relevant concept.

But that behavior must be demonstrated through evaluation.

### **Practical improvement options**

- Preserve section headings and business context.
- Maintain a verified domain glossary.
- Include applicable synonyms during retrieval preparation.
- Use hybrid keyword/vector search.
- Evaluate domain-relevant models.
- Consider approved model adaptation only when simpler approaches underperform.

Do not indiscriminately replace internal terms with model-generated synonyms.

A bank may have precise internal definitions.

## **20. Multilingual embeddings**

Suppose employees ask questions in English, while some policies are written in another language.

The model needs to connect semantically related expressions across languages.

For example:

**English question:** "What documents are required for mortgage eligibility?"

**Chinese document:** A corresponding policy section written in Chinese.

A multilingual embedding model may represent them in a compatible cross-lingual space.

However, multilingual capability is not automatically equally strong across all languages or domains.

### **Three possible architectures**

| Architecture                 | How it works                            | Main trade-off                                   |
| ---------------------------- | --------------------------------------- | ------------------------------------------------ |
| Multilingual embedding model | Embed each language directly            | Requires verified cross-lingual quality          |
| Translate queries            | Translate question to document language | Translation errors and additional latency        |
| Translate documents          | Maintain translated retrieval corpus    | Versioning and translation-governance complexity |

### **Relevant Databricks model**

The currently documented Qwen3-Embedding-0.6B supports more than 100 languages and instruction-aware retrieval. It is therefore a reasonable multilingual candidate to evaluate alongside other eligible models.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



It is not automatically the best banking model just because it supports many languages.

### **Critical banking concern**

Translation can alter the meaning of legal qualifiers, financial terminology, or exceptions.

For regulated content, preserve original-language source evidence and verify that any translated explanation maintains the intended meaning.

## **21. Negation, numeric values, and policy versions**

Semantic embeddings can make sentences with conflicting facts appear similar.

Consider these examples:

| Statement A                | Statement B                | Business difference        |
| -------------------------- | -------------------------- | -------------------------- |
| Maximum tenure is 25 years | Maximum tenure is 30 years | Different thresholds       |
| Approval is required       | Approval is not required   | Negation reverses rule     |
| Applies before 2026        | Applies after 2026         | Different effective period |
| Unsecured loan             | Secured loan               | Different product category |
| Draft policy               | Approved policy            | Different authority        |

### **Architectural implications**

Do not expect embedding similarity alone to enforce:

- Exact numeric conditions.
- Approval status.
- Effective dates.
- Authorization.
- Product scope.

Use structured metadata filters and trusted business rules alongside semantic retrieval.

For example, a question about current mortgage policy may need:

```
product_type = HOME_LOAN
approval_status = APPROVED
effective_from <= as_of_date
effective_to > as_of_date OR NULL
```

These are business constraints, not semantic similarity concepts.

**Embedding quality and authoritative-source selection are separate requirements.**

# **Part VII — Embedding Models on Databricks**

## **22. Current supported model options**

As of November 2026, Databricks documents embedding models accessed through Foundation Model APIs, including:

- `databricks-qwen3-embedding-0-6b`
- `databricks-gte-large-en`
- `databricks-bge-large-en`

It also supports selected external embedding models through supported endpoint configurations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Model comparison**

| Dimension                          | Qwen3 Embedding 0.6B               | GTE Large (En)       | BGE Large (En)          |
| ---------------------------------- | ---------------------------------- | -------------------- | ----------------------- |
| Main strength to investigate       | Multilingual / instruction-aware   | Longer English input | Short English retrieval |
| Maximum documented dimension       | Up to 1,024                        | 1,024                | 1,024                   |
| Approximate documented input limit | 32K tokens                         | 8,192 tokens         | 512 tokens              |
| Language coverage                  | 100+ languages                     | English              | English                 |
| Vector normalization               | Configuration/model dependent      | Not normalized       | Normalized              |
| Selection criterion                | Multilingual and domain evaluation | Long English chunks  | Compact English chunks  |

A model's API support, endpoint availability, query instructions, output dimensions, and pricing can vary by deployment.

Use these specifications for shortlist design, not as a substitute for verification in the actual workspace.

## **23. Calling an embedding endpoint**

Databricks documents the `DatabricksOpenAI` client for embedding requests.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Install**

```
%pip install databricks-openai numpy
```

### **Python example**

```
from databricks_openai import DatabricksOpenAIclient = DatabricksOpenAI()response = client.embeddings.create(    model="system.ai.gte-large-en",    input=(        "Self-employed applicants must provide "        "applicable tax assessments."    ))vector = response.data[0].embeddingprint("Dimensions:", len(vector))print("First 5 values:", vector[:5])
```

This uses the Databricks Foundation Model service name documented for GTE Large.

The notebook must have appropriate Databricks authentication and model access.

The code has not been executed in this lesson.

### **Expected structure**

The response contains an embedding vector and may include metadata such as token usage.

The actual floating-point values vary by model and configuration.

Do not hardcode expected vector coordinates.

## **24. Check vector properties**

A production embedding pipeline should validate the returned vector.

```
import mathdef validate_embedding(    embedding: list[float],    expected_dim: int):    if len(embedding) != expected_dim:        raise ValueError(            "Unexpected embedding dimension"        )    if any(        not math.isfinite(value)        for value in embedding    ):        raise ValueError(            "Embedding contains NaN or infinity"        )    if all(value == 0 for value in embedding):        raise ValueError(            "Zero vector is not usable here"        )
```

For the documented 1,024-dimensional GTE Large configuration:

```
validate_embedding(    vector,    expected_dim=1024)
```

### **Why validate?**

A mismatched dimension can prevent indexing or similarity computation.

Non-finite values can corrupt downstream calculations.

Zero vectors cause problems for cosine normalization.

This validation does not establish whether the embedding is semantically good.

It only checks basic structural correctness.

## **25. Use Databricks SQL&#x20;**`ai_query`

Databricks supports calling compatible embedding endpoints through the `ai_query` SQL function. Its documentation currently identifies embedding use through `ai_query`, with the relevant interface in Public Preview.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **SQL example**

```

SELECT
  ai_query(
    'system.ai.gte-large-en',
    'What documents must self-employed applicants submit?'
  ) AS query_embedding;

```

This is a minimal embedding inference example.

The output is a vector-like array, not an English answer.

### **Batch SQL example**

Assume a governed table contains prepared retrieval text:

```
banking.prepared.search_chunks
```

with:

```
chunk_id
chunk_to_embed
source_uri
```

Then:

```

SELECT
  chunk_id,
  ai_query(
    'system.ai.gte-large-en',
    chunk_to_embed
  ) AS embedding,
  source_uri
FROM banking.prepared.search_chunks
WHERE chunk_to_embed IS NOT NULL
  AND length(trim(chunk_to_embed)) > 0;

```

The chosen SQL environment must support embedding calls and `ai_query`.

This does not automatically persist the output.

For a production pipeline, run the transformation through an appropriate governed batch workflow and write the resulting vectors to a validated Delta table.

### **Important operational consideration**

Do not call the embedding model repeatedly on every query against an unchanged corpus.

Generate document embeddings once per relevant source/model revision, then reuse them through the search index.

Only the incoming question generally requires embedding at retrieval time.

## **26. PySpark batch embedding**

Suppose we want to embed 1,000 cleaned policy chunks.

A simple Spark SQL approach is:

```
from pyspark.sql import functions as Fsource = (    spark.table(        "banking.prepared.search_chunks"    )    .filter(        F.col("chunk_to_embed").isNotNull()    )    .filter(        F.length(            F.trim("chunk_to_embed")        ) > 0    ))embedded = source.withColumn(    "embedding",    F.expr(        "ai_query("        "'system.ai.gte-large-en', "        "chunk_to_embed)"    ))display(    embedded.select(        "chunk_id",        "embedding"    ).limit(5))
```

This uses Databricks SQL AI inference through the Spark DataFrame expression interface.

### **Persist to Delta**

```
(    embedded.write    .format("delta")    .mode("overwrite")    .saveAsTable(        "banking.prepared.embedded_policy_chunks"    ))
```

This overwrites the destination, so it is appropriate for a controlled snapshot or development run.

For production, use incremental processing and source/model revision tracking.

### **Potential performance considerations**

The embedding service may impose:

- Maximum input tokens.
- Request concurrency limits.
- Throughput quotas.
- Rate limits.
- Payload size limits.

For large corpora, plan:

- Batching where supported.
- Bounded concurrency.
- Retry with backoff for transient failures.
- Checkpointing successful work.
- Incremental embedding of changed chunks.
- Cost monitoring.

Do not assume that submitting one enormous Spark job guarantees optimal inference throughput.

# **Part VIII — Managed Versus Self-Managed Embeddings**

## **27. Databricks-managed embeddings**

With a managed-embedding Delta Sync index:

1. The source table stores text and metadata.
2. Databricks generates document embeddings using the configured endpoint.
3. The index maintains the searchable vectors.
4. Query text is embedded through the compatible query endpoint.
5. AI Search ranks and returns relevant source records.

**Delta source table: text + metadata**

**AI Search Delta Sync**

Databricks calls configured embedding model

**Vector index**

This simplifies application engineering.

It also means query embedding may add inference latency at query time.

Databricks' performance documentation explicitly discusses this trade-off.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Create a managed-embedding index**

```
import osfrom databricks.ai_search.client import AISearchClientsearch_client = AISearchClient()managed_index = search_client.create_delta_sync_index(    endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],    source_table_name=(        "banking.prepared.search_chunks"    ),    index_name=(        "banking.prepared.policy_managed_index"    ),    pipeline_type="TRIGGERED",    primary_key="chunk_id",    embedding_source_column="chunk_to_embed",    embedding_model_endpoint_name=(        "databricks-gte-large-en"    ),    columns_to_sync=[        "chunk_to_retrieve",        "document_id",        "document_version",        "section_id",        "source_uri"    ])
```

This follows the current AI Search SDK configuration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



The selected model endpoint and AI Search endpoint must be compatible, accessible, and configured in the workspace.

The source table must also meet the index's change-tracking and primary-key requirements.

## **28. Self-managed embeddings**

With self-managed embeddings:

1. Your pipeline computes document vectors.
2. You store them in a Delta table.
3. AI Search indexes the precomputed vector column.
4. Your application produces compatible query vectors.
5. You submit the vectors for similarity search.

**Delta table: chunks**

**Custom embedding pipeline**

**Delta table: vector column**

**AI Search indexes vectors**

### **Create a self-managed embedding index**

```
self_managed_index = (    search_client.create_delta_sync_index(        endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],        source_table_name=(            "banking.prepared.embedded_policy_chunks"        ),        index_name=(            "banking.prepared.policy_vector_index"        ),        pipeline_type="TRIGGERED",        primary_key="chunk_id",        embedding_dimension=1024,        embedding_vector_column="embedding",        columns_to_sync=[            "chunk_to_retrieve",            "document_id",            "source_uri"        ]    ))
```

The indexed `embedding` column must contain a supported numeric vector representation with the configured dimensions.

### **Query with a compatible vector**

```
question = (    "What income evidence is required "    "for self-employed borrowers?")query_result = client.embeddings.create(    model="system.ai.gte-large-en",    input=question)query_vector = query_result.data[0].embeddingresults = self_managed_index.similarity_search(    query_vector=query_vector,    columns=[        "chunk_id",        "chunk_to_retrieve",        "source_uri"    ],    num_results=5)
```

The query vector and indexed document vectors must use compatible model configurations.

A self-managed index does not automatically select or call your query embedding model in the way a managed-embedding index does.

## **29. Which approach should we choose?**

| Dimension             | Managed embeddings                    | Self-managed embeddings                 |
| --------------------- | ------------------------------------- | --------------------------------------- |
| Initial development   | Simpler                               | More custom code                        |
| Document embedding    | Databricks-managed                    | Application-managed                     |
| Query embedding       | Automatically integrated              | Application-managed                     |
| Model/version control | Supported endpoint configuration      | Greater pipeline control                |
| Embedding reuse       | Managed index lifecycle               | Explicit persistence possible           |
| Custom preprocessing  | Supported source transformation       | Greater flexibility                     |
| Runtime latency       | Includes managed query embedding call | Can optimize query embedding separately |
| Operational burden    | Generally lower                       | Generally higher                        |
| Best fit              | Standard RAG pipelines                | Specialized embedding requirements      |

There is no universally best choice.

**Choose managed embeddings when they satisfy quality and operational needs. Choose self-managed embeddings when their flexibility provides measurable value.**

# **Part IX — Embedding Model Selection as an Engineering Experiment**

## **30. Why model selection must use real questions**

Choosing an embedding model based only on its dimension count or general benchmark ranking is insufficient.

Our banking application has specific retrieval requirements:

- Correctly identify mortgage documentation rules.
- Distinguish products and policy versions.
- Handle abbreviations such as LTV and TDSR.
- Retrieve relevant policy passages from paraphrased questions.
- Support the required languages.
- Remain within latency and cost limits.

We should evaluate candidate models using representative, reviewed banking questions.

### **Example evaluation dataset**

| Question                                                  | Required supporting evidence          |
| --------------------------------------------------------- | ------------------------------------- |
| What documents must business owners provide?              | Self-employed documentation clause    |
| What is the maximum permitted loan tenure?                | Applicable tenure rule                |
| What is the TDSR requirement?                             | Correct debt-servicing policy section |
| Does policy HL-POL-0042 permit an exception?              | Exact policy and exception clause     |
| What applied in June 2025?                                | Historically effective policy version |
| Can alternative income evidence be used?                  | Exception and approval requirements   |
| What is the requirement in the Chinese-language circular? | Correct multilingual passage          |

The benchmark should include both ordinary and difficult cases.

### **Evaluation design**

For every question, record:

- Query ID and text.
- Applicable date and business scope.
- Authorized source scope.
- Relevant document IDs and source spans.
- Required supporting facts.
- Whether the expected result is an abstention.

These labels must come from reviewed source content.

## **31. Retrieval metrics**

### **Recall\@K**

Measures how much of the known relevant evidence appears among the top K results.

\\[ \operatorname{Recall\@K} = \frac{\text{Relevant items retrieved in top K}} {\text{All relevant items}} \\]

If three passages are relevant and the top five results contain two:

\\[ \operatorname{Recall\@5}=\frac{2}{3}\approx0.667 \\]

### **Precision\@K**

Measures how many top K results are relevant.

\\[ \operatorname{Precision\@K} = \frac{\text{Relevant results in top K}}{K} \\]

If three of the top five are relevant:

\\[ \operatorname{Precision\@5}=\frac35=0.6 \\]

### **Mean Reciprocal Rank**

Evaluates how early the first relevant result appears.

\\[ MRR=\frac1N\sum\_{i=1}^{N} \frac{1}{\operatorname{rank}\_i} \\]

Queries with no relevant result contribute zero.

### **NDCG**

Normalized Discounted Cumulative Gain evaluates ranked retrieval using graded relevance labels.

This is useful when a passage can be:

- Highly relevant.
- Somewhat relevant.
- Irrelevant.

### **Required-fact coverage**

For banking policies, we may also need a custom metric.

Suppose a correct answer requires:

1. The main rule.
2. The applicable exception.
3. The approval requirement.

If retrieval returns the main rule and exception but misses approval:

\\[ \text{Required-fact coverage}=\frac23 \\]

This is an application-specific measure, not a universal Databricks metric definition.

### **Critical distinction**

A good Recall\@5 score does not prove:

- The policy version was correct.
- The user was authorized.
- The evidence was interpreted correctly.
- The final answer was accurate.

Retrieval is one component of RAG quality.

## **32. Compare candidate models fairly**

Suppose we evaluate three candidates.

The following figures are synthetic.

Recall\@5

Precision\@5

0%25%50%75%100%BGE LargeGTE LargeQwen3 Embedding

Hypothetical values for instructional comparison. No benchmark or Databricks experiment was executed.

If the third model performs best, it may still not be the best production choice.

We must also examine:

- p95 query latency.
- Indexing cost.
- Query inference cost.
- Available serving capacity.
- Multilingual performance.
- Required output dimensions.
- Operational compatibility.
- Security and governance.
- Model lifecycle and migration risk.

A model offering a small retrieval improvement at substantially higher total cost may not meet the application's constraints.

### **Controlled experiment requirements**

For a fair comparison, hold constant:

- Source document versions.
- Cleaning and chunking configuration.
- Approved source scope.
- Query set.
- Retrieval type.
- Number of results.
- Evaluation labels.

If different models have different token limits, additional experiments can test model-specific chunking configurations—but those results should be identified as end-to-end configuration comparisons, not isolated model comparisons.

## **33. A model-selection scorecard**

Illustrative model-selection scorecard

Change the priority to see how architectural constraints affect a weighted decision.

Balanced priorities

Retrieval quality first

Multilingual retrieval first

Latency and cost first

Model A

82.0 / 100

Model B

82.0 / 100

Model C

81.8 / 100

All scores and weights are synthetic. Real selection requires calibrated measurements and mandatory constraints; a weighted total must not override security or minimum quality requirements.

### **Why weighted scoring is not enough**

Suppose Model A scores highly on cost but fails the minimum multilingual retrieval requirement.

It should be excluded before ranking, rather than rescued by a high cost score.

A robust model-selection process uses:

1. Mandatory constraints.
2. Task-quality evaluation.
3. Cost and latency comparisons.
4. Operational and governance review.
5. Controlled release.

# **Part X — Production Cost and Latency**

## **34. Document embedding is an offline cost**

Suppose our corpus contains 100,000 chunks, each averaging 500 embedding-input tokens.

The total embedding input is:

\\[ 100000\times500=50,000,000\text{ tokens} \\]

If an illustrative service charges $0.10 per million input tokens, the model inference cost would be:

\\[ 50\times\\$0.10=\\$5.00 \\]

This is a fictional rate and excludes index storage, orchestration, retries, and other charges.

The key architectural insight is that document embeddings should usually be reused.

If 500 chunks change, we should ideally re-embed those affected chunks rather than the entire corpus.

### **Revision tracking**

A useful embedding record might include:

```
{
  "chunk_id": "HL-V4-C01",
  "text_hash": "sha256-of-embedding-input",
  "embedding_model_id": "model-id",
  "embedding_model_revision": "model-revision",
  "embedding_dimension": 1024,
  "embedding_config_revision": "embedding-v1"
}
```

This enables change detection and reproducibility.

## **35. Query embeddings are an online cost**

Every new user query may require embedding generation.

Suppose the online path is:

```
Receive query
     ↓
Generate query embedding
     ↓
Search vector index
     ↓
Rerank evidence
     ↓
Call generation model
```

The query embedding adds both inference latency and cost.

### **Illustrative latency budget**

| Component          | Duration     |
| ------------------ | ------------ |
| Request processing | 50 ms        |
| Query embedding    | 120 ms       |
| Vector search      | 90 ms        |
| Reranking          | 250 ms       |
| Answer generation  | 1,500 ms     |
| **Nominal total**  | **2,010 ms** |

These are hypothetical figures, not Databricks measurements.

End-to-end p95 must be measured directly; it cannot be inferred from summing individual component p95 values.

### **Optimization ideas**

- Keep embedding endpoints warm when low latency is required.
- Evaluate appropriately sized models.
- Limit unnecessary query transformation calls.
- Use caching only within appropriate authorization and freshness boundaries.
- Avoid embedding an unchanged corpus repeatedly.
- Evaluate self-managed query embeddings where operational requirements justify them.

Databricks' current AI Search performance guide recommends avoiding scale-to-zero for real-time production endpoints when cold starts would violate latency requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **36. Caching embeddings**

Embedding results are often deterministic or sufficiently stable for reuse under a pinned model configuration.

A cache key should include more than the text alone.

For example:

\\[ K=H(\text{input text}, \text{model ID}, \text{model revision}, \text{encoding configuration}) \\]

If model instructions or dimensionality change, the old cache entry may no longer be valid.

### **Cache safety**

Do not cache sensitive user queries indiscriminately.

Where caching is justified, apply appropriate:

- Access controls.
- Data minimization.
- Retention rules.
- Encryption.
- Tenant or authorization isolation.

A cache must not become an alternative path for leaking confidential content.

# **Part XI — Embedding Model Migration**

## **37. Why changing embedding models is a major index change**

Imagine our current index contains GTE Large vectors.

We want to switch to Qwen3 embeddings.

We cannot simply start embedding queries with Qwen3 while retaining the GTE document vectors.

The representations are not guaranteed compatible.

A safe migration requires a new embedding corpus or index.

### **Blue/green migration**

**Current index A**

Existing embedding model and chunks

**Build index B**

New model, compatible dimensions, fresh embeddings

**Evaluate B against A**

Retrieval, answer quality, freshness, latency, cost

**Switch query routing to B**

**Retain or retire A under release policy**

### **Required safeguards**

- Maintain stable source document IDs.
- Record the embedding model and revision.
- Do not mix incompatible vector spaces.
- Verify the new query encoder matches index B.
- Evaluate the same business queries.
- Confirm authorization and metadata behavior.
- Validate rollback before retiring the old index.

### **Important nuance**

Databricks AI Search can support a separate endpoint for query embeddings when it serves the **same embedding model** as the ingestion endpoint. That is an operational optimization, not permission to switch query embedding models arbitrarily.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



# **Part XII — Banking Architecture Scenarios**

## **38. Scenario A — Exact policy identifiers**

**Employee request:**

> Retrieve policy HL-POL-0042.

A vector model can attempt to find semantically related content, but the exact identifier is the most important evidence.

**Recommended architecture:** Exact or lexical retrieval, optionally combined with semantic search.

**Reasoning:** Semantic similarity should not override an exact source identifier.

## **39. Scenario B — Paraphrased income questions**

**Employee request:**

> Which records must a borrower who runs their own company submit?

Source policy:

> Self-employed mortgage applicants must provide applicable tax assessments and business financial statements.

**Recommended architecture:** Semantic retrieval using an evaluated embedding model.

**Reasoning:** The question and policy use different wording for related concepts.

This is a strong example of where embeddings can improve retrieval beyond exact keyword matching.

## **40. Scenario C — Multilingual policy questions**

**Employee request:** An English question about a policy written in Chinese.

**Recommended architecture:** Evaluate a multilingual embedding model, potentially with multilingual hybrid retrieval or translation-assisted alternatives.

**Reasoning:** The model must connect concepts across languages.

**Special concern:** Validate financial terminology, numerical thresholds, and legal qualifiers.

## **41. Scenario D — Policy versions with nearly identical wording**

Two documents state:

- Version 3: Maximum tenure is 25 years.
- Version 4: Maximum tenure is 20 years.

**Recommended architecture:** Version-aware metadata filtering combined with retrieval.

**Reasoning:** Embedding similarity alone cannot determine which policy is authoritative.

The system must know which version applies.

## **42. Scenario E — Large source sections**

A policy section contains 7,000 tokens.

The proposed embedding model supports only 512 tokens.

**Recommended architecture:** Structure-aware chunking that enforces the model's input limit, or an appropriately evaluated model supporting longer inputs.

**Reasoning:** A source must fit the selected embedding model's processing constraints.

Do not silently discard the end of the section.

## **43. Scenario F — Banking abbreviations**

An employee asks about TDSR, but the policy spells out "total debt servicing ratio."

**Recommended architecture:** Evaluate semantic retrieval with domain-specific questions, and consider verified glossary enrichment or hybrid retrieval.

**Reasoning:** The embedding model may need additional context to connect an abbreviation with its expanded terminology.

## **44. Scenario G — Indexing cost is high**

A pipeline repeatedly generates embeddings for 200,000 unchanged documents.

**Recommended architecture:** Track source hashes, embedding-model revisions, and changed chunk IDs. Embed only affected records where the chosen pipeline supports incremental processing.

**Reasoning:** Document embedding is a reusable preprocessing step.

## **45. Scenario H — New model performs worse on exact amounts**

A newer embedding model has higher general benchmark scores but frequently retrieves the wrong financial threshold.

**Recommended architecture:** Evaluate hybrid search, exact filters, specialized reranking, and alternative embedding models.

**Reasoning:** General semantic benchmark quality does not guarantee correctness on numeric or regulatory distinctions.

# **Part XIII — Certification Exam Reasoning**

## **46. The core principles exam scenarios test**

| Exam scenario                                      | Correct architectural reasoning                         |
| -------------------------------------------------- | ------------------------------------------------------- |
| Search should match paraphrases                    | Use semantic embeddings                                 |
| Exact identifier must match                        | Prefer lexical/exact signals                            |
| A vector has 1,024 dimensions                      | It contains 1,024 coordinates                           |
| Embedding text exceeds model limit                 | Re-chunk or choose a compatible model                   |
| Two models output the same vector length           | Their embeddings may still be incompatible              |
| Similar policy passages contain different numbers  | Similarity does not imply factual equivalence           |
| Dot product changes with magnitude                 | Normalize when appropriate for the model                |
| Cosine similarity measures direction               | It is not a calibrated relevance probability            |
| A user asks in another language                    | Evaluate multilingual cross-lingual retrieval           |
| Domain-specific abbreviations are missed           | Evaluate domain coverage and retrieval enrichment       |
| Source documents are stored in Delta               | Build embeddings/index from governed source records     |
| AI Search generates vectors automatically          | Managed embeddings                                      |
| Application generates vectors itself               | Self-managed embeddings                                 |
| The embedding model changes                        | Re-embed and rebuild/migrate the compatible index       |
| Retrieval metrics improve but answers remain wrong | Investigate grounding, source authority, and generation |

### **Exam trap 1 — Bigger dimension means better quality**

Incorrect. Embedding dimension is a representation property. Retrieval quality depends on learned representations and the task.

### **Exam trap 2 — Cosine similarity is the probability of relevance**

Incorrect. It is a geometric measure.

### **Exam trap 3 — Every text should be embedded in one large vector**

Incorrect. Retrieval granularity and model input limits still matter.

### **Exam trap 4 — Matching dimensions make embedding models interchangeable**

Incorrect. Coordinate systems may differ.

### **Exam trap 5 — Embeddings replace metadata filtering**

Incorrect. Structured constraints such as effective dates, permission scope, and policy status still require trusted enforcement.

### **Exam trap 6 — Self-managed embeddings are always faster overall**

Not necessarily. They can optimize parts of the retrieval path but introduce model management, pipeline, caching, and operational trade-offs.

### **Exam trap 7 — An embedding model is the generation model**

Incorrect. The embedding model retrieves relevant evidence; the generation model uses that evidence to produce an answer.

# **Part XIV — Complete Engineering Decision Framework**

## **47. How to select an embedding model**

1

**Define the retrieval task**

Policy Q&A, multilingual retrieval, exact lookup, clustering or duplicate detection.

2

**Characterize the corpus**

Languages, banking terminology, tables, document length and versions.

3

**Check hard constraints**

Token limit, dimensions, endpoint availability, security and permissions.

4

**Establish a baseline**

Choose a supported model and index configuration.

5

**Create ground truth**

Reviewed queries, relevant passages and business facts.

6

**Evaluate candidate models**

Recall, precision, ranking and required-fact coverage.

7

**Evaluate system cost**

Embedding cost, vector storage, query latency and indexing operations.

8

**Choose retrieval composition**

Semantic, lexical, hybrid, metadata filters and reranking.

9

**Version and deploy**

Record embedding model and configuration; maintain compatible query/index paths.

10

**Monitor and re-evaluate**

Track relevance regressions, model changes, latency, cost and content updates.

## **48. Consolidated reference architecture**

DOCUMENT PREPARATION

**Unity Catalog volumes — source documents**

**Parsing → Cleaning → Chunking**

**Delta Lake — retrieval-ready chunks**

**Embedding model + AI Search index**

ONLINE RETRIEVAL & GENERATION

**Authorized employee question**

**Compatible query embedding**

**Filtered similarity / hybrid retrieval**

**Relevant source chunks and citations**

**Generation model + output validation**

**Grounded banking policy answer**

## **49. Official references**

[Databricks Generative AI Engineer Associate Certification](https://www.databricks.com/learn/certification/genai-engineer-associate?itm_category=learn\&itm_component=card\&itm_location=Generative+AI+Engineer\&itm_offer=genai-engineer-associate\&itm_page=certification\&utm_source=chatgpt.com)Exam domains, weighting and application competencies

[Databricks Supported Foundation Models](https://docs.databricks.com/aws/en/machine-learning/foundation-model-apis/supported-models?utm_source=chatgpt.com)GTE Large, BGE Large, Qwen3 embeddings and model specifications

[Query an Embedding Model](https://docs.databricks.com/aws/en/machine-learning/model-serving/query-embedding-models?utm_source=chatgpt.com)Python, SQL, REST and LangChain embedding calls

[Databricks AI Search](https://docs.databricks.com/aws/en/ai-search/ai-search/?utm_source=chatgpt.com)Search architecture, managed and self-managed embeddings

[Create AI Search Endpoints and Indexes](https://docs.databricks.com/aws/en/ai-search/create-ai-search?utm_source=chatgpt.com)Delta Sync index creation and embedding configuration

[AI Search Performance Guide](https://docs.databricks.com/aws/en/ai-search/best-practices?utm_source=chatgpt.com)Latency, embedding management, throughput and production recommendations

## **50. Lesson 2.5 — Key takeaways**

1. **Embeddings represent text as vectors.** Similarity search operates over numerical representations rather than raw language.
2. **Embedding models and generation models solve different problems.**
3. **Cosine, dot product, and Euclidean distance use different geometric relationships.**
4. **Normalization determines how vector magnitude affects comparison.**
5. **Higher dimensions do not guarantee better retrieval.**
6. **Input token limits must influence chunking.**
7. **Query and document embeddings must occupy compatible spaces.**
8. **Domain and language coverage must be evaluated with representative questions.**
9. **Embedding similarity does not establish policy correctness, authorization, or temporal applicability.**
10. **Databricks supports managed and self-managed embedding pipelines.**
11. **Model changes generally require re-embedding and a compatible index migration.**
12. **Choose the model through measured retrieval quality, latency, cost, and governance—not specifications alone.**
