---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 2 — Data Preparation**

## **Lesson 2.3: Chunking Strategies and Token-Aware Document Segmentation**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.3

RAG Chunking & Tokenization

Suggested study time: 4–6 hours, including implementation and evaluation

## **1. Purpose and certification alignment**

In Lesson 2.1, we learned to parse documents and preserve their structure.

In Lesson 2.2, we learned to clean source content while retaining business meaning.

Now we must decide how to divide that content into units that can be retrieved efficiently and provided to a language model.

This process is called **chunking**.

The March 2026 Databricks Generative AI Engineer Associate exam guide explicitly covers choosing chunking strategies according to document structure and model constraints. It also covers preparing chunked text for Delta Lake and Unity Catalog and evaluating retrieval performance.

Chunking is much more than dividing text every few hundred characters.

A good chunk must preserve enough meaning to be useful while remaining sufficiently focused for retrieval.

Our central engineering principle is:

**A chunk is a retrieval unit, not an arbitrary substring. Its boundaries should reflect the information needed to answer real user questions.**

We will continue using the synthetic Enterprise Banking Knowledge Assistant, which retrieves lending-policy requirements, exceptions, tables, and procedural instructions.

## **2. Learning objectives**

By the end of Lesson 2.3, you should understand:

1. Why chunking is necessary and how it influences RAG quality.
2. Characters, words, tokens, and model context windows.
3. Fixed-size, sentence-aware, recursive, structure-aware, semantic, and hierarchical chunking.
4. Parent-child and small-to-big retrieval architectures.
5. How chunk size, overlap, and metadata affect relevance and cost.
6. How to preserve policy exceptions, tables, footnotes, and source relationships.
7. How to use Databricks `ai_prep_search` for managed retrieval preparation.
8. How to implement deterministic token-aware chunking in Python and PySpark.
9. How to store versioned chunks in Delta Lake and prepare AI Search indexing.
10. How to evaluate chunking strategies using retrieval and end-to-end metrics.

There will be no knowledge checks.

# **Part I — Chunking from First Principles**

## **3. Why do we need chunking?**

Imagine a 200-page mortgage underwriting manual.

An employee asks:

> Which income documents are required for self-employed applicants?

The relevant answer may occupy only half a page.

Sending the entire manual to an LLM would be inefficient.

The prompt may contain large amounts of unrelated material, consume unnecessary tokens, or exceed the model's context limits.

A retrieval system instead selects a small set of relevant passages.

**200-page policy manual**

Many sections, tables, exceptions and appendices

**Document chunking**

Divide into independently meaningful retrieval units

Tenure

Income

Exceptions

Eligibility

Documents

Appeals

**Retriever selects relevant chunks**

**LLM receives focused evidence**

Relevant requirements, with source metadata

Chunking helps address three distinct problems.

### **3.1 Retrieval granularity**

A search engine needs to know what unit of content to rank.

Should it rank an entire manual, a chapter, a paragraph, or a sentence?

Small retrieval units can help locate specific facts.

Large units provide more surrounding context but may contain unrelated information.

### **3.2 Model constraints**

Embedding models and generation models have input limits.

A document or retrieved context may need segmentation to fit those limits.

### **3.3 Evidence focus**

Even when a model can technically process long inputs, that does not mean every piece of information will be equally useful.

Irrelevant material may distract the model, increase costs, or create conflicting evidence.

Databricks' RAG guidance identifies chunk size, overlap, semantic coherence, and metadata as major preparation decisions.

## **4. A chunk is a semantic unit**

Consider this fictional lending rule.

> Self-employed mortgage applicants must submit the most recent applicable tax assessments and business financial statements. Exceptions require written authorization.

If we split it arbitrarily, we might get:

CHUNK A

Self-employed mortgage applicants must submit the most recent applicable tax assessments and business

CHUNK B

financial statements. Exceptions require written authorization.

Both chunks contain fragments of the rule.

Chunk A has an incomplete sentence.

Chunk B lacks the subject of the requirement.

A better chunk is:

STRUCTURE-AWARE CHUNK

**Section 4.3 — Self-Employed Applicant Documents**

Self-employed mortgage applicants must submit the most recent applicable tax assessments and business financial statements.

Exceptions require written authorization.

The chunk has a clear subject, requirement, and exception.

This is what we mean by semantic coherence: the content belongs together and can be interpreted correctly.

## **5. The three competing objectives of chunking**

A useful chunking strategy must balance three qualities.

**Precision**

Focused relevant content

**Context**

Preserve meaning and relationships

**Efficiency**

Limit indexing and inference cost

Making chunks smaller may improve precision but reduce context.

Making chunks larger may preserve context but reduce focus and increase cost.

Adding overlap may preserve continuity but increase duplicate content.

**There is no universally optimal chunk size.**

The correct configuration depends on documents, model constraints, question types, and evaluation results.

# **Part II — Tokens, Characters, and Context Windows**

## **6. What is a token?**

A token is a unit used by a model's tokenizer to represent text.

A token may correspond to:

- A whole word.
- Part of a word.
- Punctuation.
- Whitespace-related text.
- A character or sequence of characters.

Token boundaries depend on the tokenizer.

For example, a specialized term such as `loan-to-value` may be represented differently by different model families.

### **6.1 Characters are not tokens**

Consider:

```text
The applicant is self-employed.
```

This has a defined character length in Python:

```text
text = "The applicant is self-employed."print(len(text))
```

But the number of model tokens depends on the selected tokenizer.

There is no universal character-to-token conversion ratio.

An English-language approximation may be useful for an early rough estimate, but should not be used as an enforced model-limit check.

### **6.2 Words are not tokens**

A string may contain five whitespace-separated words but more than five tokens.

For instance, identifiers, punctuation, numbers, and uncommon terminology may be segmented into multiple tokens.

Banking documents frequently contain:

- Policy IDs.
- Financial values.
- Legal terminology.
- Abbreviations.
- Multilingual content.

These increase the importance of tokenizer-aware measurement.

## **7. Embedding-model limits versus generation-model limits**

A RAG application commonly uses at least two model roles.

**Embedding model:** Converts each chunk and query into vectors.

**Generation model:** Reads retrieved chunks and generates an answer.

These have different context constraints.

| Constraint               | Embedding stage                       | Generation stage                       |
| ------------------------ | ------------------------------------- | -------------------------------------- |
| Input                    | Individual chunk or query             | Instructions + conversation + evidence |
| Main purpose             | Representation for search             | Answer synthesis                       |
| Input token limit        | Embedding endpoint specific           | LLM endpoint specific                  |
| Chunk-size impact        | Oversized chunks may fail or truncate | Too many large chunks consume context  |
| Output-token reservation | Not generally the same concern        | Must reserve response capacity         |

A chunk that fits the generation model may still exceed the embedding model's input limit.

Conversely, chunks that individually fit the embedding model may collectively exceed the available generation context.

### **7.1 The dual-budget problem**

For a retrieval system, we need to satisfy:

\\[ T\_{\text{chunk embed}}\le T\_{\text{embedding limit}} \\]

and:

\\[ T\_{\text{instructions}} +T\_{\text{history}} +T\_{\text{retrieved context}} +T\_{\text{response reserve}} \le T\_{\text{generation context}} \\]

The actual tokenizer and endpoint specifications must be checked for each model.

Some services reject oversized input; others truncate under particular configurations. Silent truncation is especially dangerous when important exceptions occur near the end of a chunk.

## **8. A practical context-budget example**

Suppose a hypothetical generation model supports an 8,192-token context window.

We allocate:

| Component                      | Token budget |
| ------------------------------ | ------------ |
| System/developer instructions  | 700          |
| User question and conversation | 600          |
| Retrieved evidence             | 5,000        |
| Output and safety reserve      | 1,892        |
| **Total**                      | **8,192**    |

This is an illustrative budget, not a Databricks model specification.

If each retrieved chunk consumes about 500 tokens including metadata, the nominal context budget accommodates about ten chunks.

But if each chunk consumes 1,200 tokens, only four such chunks fit comfortably within 5,000 tokens.

The number of chunks retrieved, chunk length, and prompt metadata must therefore be coordinated.

### **8.1 Why count the final prompt?**

The actual request may include more than the raw passage:

```text
Document title:
Section:
Version:
Effective date:
Source identifier:
Content:
```

That metadata consumes tokens.

A 450-token raw passage may become a 520-token embedded or prompt context record.

For enforcement, count tokens after constructing the representation actually sent to the model.

# **Part III — Chunking Strategies Compared**

## **9. Strategy A: Fixed-size chunking**

Fixed-size chunking divides content into pieces of a predetermined length.

The size might be measured in:

- Characters.
- Words.
- Tokens.

For production model-limit enforcement, token-aware splitting is usually preferable to character counting alone.

### **Example**

Suppose the document contains 1,200 tokens and we choose a chunk size of 400 tokens with no overlap.

Fixed-size segmentation

### **Advantages**

Fixed-size chunking is simple, predictable, and inexpensive to implement.

It provides clear control over chunk length and embedding-model compatibility.

### **Limitations**

It can split:

- Sentences.
- Paragraphs.
- Tables.
- Policy exceptions.
- Numbered legal clauses.
- Related steps in a procedure.

Databricks' RAG guidance notes that arbitrary character- or token-based splitting often produces poor semantic coherence and is rarely the best standalone strategy for production-grade applications.

### **Best use**

Fixed-size chunking is useful as:

- A baseline for evaluation.
- A simple solution for homogeneous text.
- A final size-control mechanism after semantic segmentation.
- A component of hierarchical strategies.

## **10. Strategy B: Sentence-aware chunking**

Sentence-aware chunking tries to preserve sentence boundaries.

Instead of splitting after exactly 400 tokens, the algorithm groups complete sentences until approaching the token target.

### **Example**

Source:

> The applicant must submit income evidence. The evidence must be current. Exceptions require written authorization.

Sentence-aware chunks may preserve each full sentence.

### **Benefits**

- Fewer incomplete sentences.
- Easier attribution.
- Better preservation of individual propositions.

### **Limitations**

A single sentence may still lack sufficient context.

For example:

> This requirement does not apply to them.

Without the previous sentence, the pronouns are ambiguous.

Sentence segmentation may also struggle with abbreviations, numbered clauses, or legal punctuation.

### **Best use**

Sentence-aware chunking works well for well-formed prose where sentence boundaries are reliable.

It often benefits from overlap, section metadata, or grouping adjacent sentences.

## **11. Strategy C: Paragraph-based chunking**

Paragraph-based chunking uses natural paragraph boundaries.

For example:

```text
Paragraph 1 — Eligibility criteria
Paragraph 2 — Income documentation
Paragraph 3 — Policy exceptions
```

Each paragraph may form a chunk, or several adjacent paragraphs may be combined.

### **Why paragraphs are useful**

A paragraph often discusses one coherent topic.

It may contain multiple sentences that should be interpreted together.

### **Main challenge**

Paragraph lengths vary considerably.

One paragraph might contain 60 tokens.

Another might contain 2,000 tokens.

A paragraph-based system therefore still needs token-aware size limits.

### **Recommended hybrid**

Use paragraphs as preferred boundaries, but split oversized paragraphs using smaller structures.

This leads naturally to recursive chunking.

## **12. Strategy D: Recursive chunking**

Recursive chunking attempts to split text using increasingly fine-grained boundaries.

A typical separator hierarchy is:

```mermaid
flowchart TD
    S1["Section Break<br/>(\n\n\n)"] --> S2["Paragraph Break<br/>(\n\n)"]
    S2 --> S3["Sentence / Line Break<br/>(. / \n)"]
    S3 --> S4["Word / Space<br/>(' ')"]
    S4 --> S5["Character Boundary<br/>(Last resort)"]
```

The algorithm tries to preserve large semantic units when they fit.

When a unit exceeds the size limit, it falls back to a finer separator.

### **Example**

A policy document contains:

```text
Section 4 — Income Verification

Paragraph 1: Requirements for employed applicants.

Paragraph 2: Requirements for self-employed applicants.

Paragraph 3: Exception process.
```

If the entire section fits, it may remain one chunk.

If it does not fit, paragraphs become natural subdivision points.

If a paragraph still exceeds the limit, the algorithm can subdivide further.

### **Advantages**

- Better semantic coherence than raw fixed-size splitting.
- Flexible across different text lengths.
- Relatively straightforward to implement.
- Can enforce size limits.

### **Limitations**

- Separator ordering matters.
- It does not inherently understand business meaning.
- It may still separate exceptions from rules.
- It does not automatically preserve complex table structures.

### **Best use**

Recursive chunking is a strong practical baseline for cleaned prose when richer document structure is unavailable.

## **13. Strategy E: Structure-aware chunking**

Structure-aware chunking uses information from the source document's logical organization.

Relevant structures include:

- Headings and subheadings.
- Sections.
- Tables.
- Lists.
- Paragraphs.
- Footnotes.
- Captions.
- Page boundaries.

Consider:

```text
4. Mortgage Eligibility
  4.1 Employment Requirements
  4.2 Income Verification
  4.3 Documentation Exceptions
5. Loan Tenure
```

A structure-aware chunker attempts to keep content within appropriate sections.

### **Example**

Structure-aware policy chunks

Chunk 1

**4.1 Employment Requirements**

Eligibility details for employed applicants

Chunk 2

**4.2 Income Verification**

Income evidence and applicant categories

Chunk 3

**4.3 Documentation Exceptions**

Exception conditions and authorization

Chunk 4

**5. Loan Tenure**

Tenure limits and qualifying footnotes

### **Why structure-aware chunking matters in banking**

A policy heading often establishes the scope of subsequent clauses.

For example:

> 4.3 Self-Employed Applicants

The paragraphs below may repeatedly refer to "the applicant" without restating the category.

If the heading is lost, the meaning becomes less specific.

Preserving the heading as context can improve retrieval and generation.

### **Limitation**

A logical section can still exceed the embedding-model limit.

Structure-aware chunking therefore needs a token-aware fallback.

**Structure determines preferred boundaries; token limits determine the maximum permitted size.**

## **14. Strategy F: Semantic chunking**

Semantic chunking attempts to identify topic changes using semantic relationships between adjacent text units.

Instead of relying only on punctuation or headings, it can use embeddings to estimate topic similarity.

### **Conceptual algorithm**

1. Split the document into sentences or small units.
2. Generate representations of these units.
3. Compare adjacent units or groups.
4. Identify significant semantic changes.
5. Form chunks along those boundaries.
6. Enforce maximum token limits.

### **Example**

Suppose a policy section contains:

```text
Sentence 1: Minimum income requirements.
Sentence 2: Income verification documents.
Sentence 3: Acceptable tax assessments.
Sentence 4: Early loan repayment charges.
Sentence 5: Early settlement procedure.
```

A semantic chunker may group:

```text
Chunk A: Sentences 1–3 — Income verification
Chunk B: Sentences 4–5 — Repayment
```

This can produce more focused chunks than a fixed-size splitter.

### **Advantages**

Semantic chunking can help when documents lack reliable structural headings but contain identifiable topic transitions.

### **Limitations**

- Additional embedding or model processing.
- More complex algorithms and thresholds.
- Potentially unstable boundaries as models change.
- Poor performance when semantic similarity hides important numeric differences.
- Still requires handling tables, footnotes and size limits.

### **Important distinction**

Semantic similarity is not the same as business-rule equivalence.

These two sentences may be semantically similar:

> Maximum tenure is 25 years.

> Maximum tenure is 30 years.

The numeric difference is critical.

Semantic chunking must not merge distinct policy versions merely because their meaning is broadly similar.

Databricks' retrieval-quality guidance describes semantic chunking as an advanced technique and recommends establishing evaluation before investing in it.

## **15. Strategy G: Hierarchical chunking**

Hierarchical chunking represents content at multiple levels.

For example:

```mermaid
flowchart TD
    Doc["Document"] --> Chapter["Chapter"]
    Chapter --> Section["Section"]
    Section --> Para["Paragraph"]
    Para --> Sent["Sentence"]
```

It preserves relationships between units.

A hierarchical index or supporting data model can retrieve precise passages while retaining broader context.

### **Banking example**

An employee asks:

> What exception applies to the income-document requirement?

The retriever may identify a paragraph about exceptions.

The application can then locate its parent section to determine which requirement the exception qualifies.

### **Advantages**

- Rich source navigation.
- Better context restoration.
- Useful for long structured documents.
- Supports precise citations and contextual expansion.

### **Costs**

- More complex preprocessing.
- Parent-child identifiers and storage.
- Additional retrieval or lookup operations.
- Need to deduplicate overlapping parent context.

Hierarchical chunking provides a foundation for parent-child retrieval, which we will examine separately.

## **16. Comparison matrix**

| Strategy               | Semantic coherence        | Complexity | Typical weakness                 | Good starting use              |
| ---------------------- | ------------------------- | ---------- | -------------------------------- | ------------------------------ |
| Fixed-size             | Low–medium                | Low        | Arbitrary boundaries             | Baseline                       |
| Sentence-aware         | Medium                    | Low–medium | Missing broader context          | Short prose                    |
| Paragraph-based        | Medium–high               | Low–medium | Oversized paragraphs             | Clean documents                |
| Recursive              | Medium–high               | Medium     | Separator heuristics             | General text                   |
| Structure-aware        | High when parsing is good | Medium     | Requires reliable structure      | Policies, contracts, manuals   |
| Semantic               | Potentially high          | High       | Cost and threshold sensitivity   | Unstructured topic transitions |
| Hierarchical           | High contextual potential | High       | Storage and retrieval complexity | Long structured documents      |
| Parent-child retrieval | High at answer time       | High       | Parent expansion cost            | Precision plus context         |

For our lending-policy assistant, **structure-aware segmentation with recursive token-based fallback** is a strong candidate to evaluate first.

That is an architectural starting point, not a proven best configuration for every banking corpus.

# **Part IV — Chunk Size, Overlap, and Retrieval Granularity**

## **17. Chunk size is a trade-off, not a magic number**

Suppose we consider three configurations:

- 256 tokens.
- 512 tokens.
- 1,024 tokens.

These are useful experimental starting points, not universally optimal sizes. Databricks' October 2026 retrieval-quality guide specifically identifies these sizes as candidate configurations to test.

### **Small chunks**

A 256-token chunk may focus on one policy clause.

Potential advantages include precise matching and reduced irrelevant content.

Potential disadvantages include losing the section heading, exception, or surrounding definition.

### **Medium chunks**

A 512-token chunk may preserve a few related paragraphs.

It often provides a reasonable balance, but suitability still depends on source structure.

### **Large chunks**

A 1,024-token chunk may contain an entire policy subsection.

That can improve contextual interpretation but may include several unrelated requirements.

It also consumes more embedding and generation tokens.

### **Visual comparison**

Illustrative segmentation of a 2,048-token document

256-token chunks

8 chunks without overlap

512-token chunks

4 chunks without overlap

1024-token chunks

2 chunks without overlap

Chunk count is exact for this simplified divisible example. Real documents and structure-aware boundaries produce variable chunk lengths.

### **Size-selection principle**

Use the smallest chunks that consistently preserve the context needed to answer the relevant questions, subject to model constraints and operational cost.

Do not optimize size without measuring retrieval and answer quality.

## **18. Chunk overlap**

Overlap duplicates part of one chunk into the next.

It helps preserve information that crosses chunk boundaries.

Suppose chunk size is 400 tokens with 100 tokens of overlap.

The first chunk covers:

\\[ [0,400) \\]

The second covers:

\\[ [300,700) \\]

The third covers:

\\[ [600,1000) \\]

The overlap is 100 tokens.

### **Why overlap helps**

Imagine a policy rule ends one chunk and its exception begins immediately afterward.

Overlap may allow the same retrieved chunk to include both.

### **Why too much overlap hurts**

Overlapping chunks can create:

- Redundant embeddings.
- Larger indexes.
- Duplicate search results.
- Repeated context in prompts.
- Higher inference costs.
- Misleading retrieval evaluations if near-identical hits dominate the top results.

Overlap should be used purposefully.

It cannot fully compensate for poor structural boundaries.

### **18.1 Chunk count formula**

For document length \\(N\\), chunk size \\(C\\), and overlap \\(O\\), define stride:

\\[ S=C-O \\]

For positive \\(N\\), \\(C>0\\), and \\(0\le O\<C\\), a straightforward sliding-window chunker creates approximately:

\\[ n = \begin{cases} 1, & N\le C\\\ 1+\left\lceil\frac{N-C}{C-O}\right\rceil, & N>C \end{cases} \\]

This assumes it emits a final partial chunk when necessary.

### **Interactive chunk calculator**

**Fixed-window chunking calculator**

Explore the effect of chunk size and overlap for a hypothetical tokenized document.

Document length

4,000 tokens

Chunk size

512 tokens

Overlap

64 tokens

Chunks

# **9**

Stride

# **448**

tokens

Indexed text

# **1.13×**

Illustrates sliding-window token duplication, excluding document metadata and embedding overhead. It does not predict retrieval accuracy or real billing.

### **Practical guidance**

Overlap is particularly useful for naive fixed-size segmentation.

With paragraph- or section-aware chunking, boundaries may already preserve enough context, reducing the need for broad overlap.

The right overlap must be evaluated against the corpus.

## **19. Why overlap does not solve everything**

Consider:

```text
Section 4.2 — Loan Tenure

Maximum tenure is 25 years.

[Several paragraphs of unrelated details]

Section 4.3 — Exceptions

Exceptions require separate approval.
```

A 50-token overlap may not connect the two relevant sections.

Increasing overlap to hundreds of tokens may make the index more redundant.

A better solution can be:

- Preserve section and parent relationships.
- Attach relevant metadata.
- Retrieve related sections.
- Expand context after retrieval.

This is why structural context is often more valuable than blindly increasing overlap.

# **Part V — Parent-Child and Small-to-Big Retrieval**

## **20. What is parent-child chunking?**

Parent-child chunking uses two levels of content.

**Child chunks** are small and targeted for retrieval.

**Parent chunks** contain larger surrounding context.

The system searches using child chunks, then expands to the parent before answering.

Parent: Section 4 — Income Verification

Child 1

Payslips

Child 2

Tax assessments

Child 3

Exceptions

**Search returns relevant child**

Tax-assessment passage matches the question

**Retrieve parent section**

Income requirements, definitions and exceptions

### **Why this works**

The small child can be highly relevant to a narrow query.

The parent provides the context needed for an accurate answer.

This separates two responsibilities:

\\[ \text{Retrieval granularity} \neq \text{Answer-context granularity} \\]

This distinction is one of the most valuable advanced RAG architecture concepts.

Databricks' retrieval-quality guide specifically describes a small-to-big retrieval pattern in which smaller child chunks are indexed and their larger parent content is returned for answer context.

## **21. Parent-child data design**

A child record might contain:

```json
{
  "child_id": "POL-0042-C03",
  "parent_id": "POL-0042-P01",
  "document_id": "HOME-POL-0042",
  "text": "Self-employed applicants require tax assessments.",
  "section": "Income Verification"
}
```

A parent record might contain:

```json
{
  "parent_id": "POL-0042-P01",
  "document_id": "HOME-POL-0042",
  "text": "Full Income Verification section including requirements and exceptions."
}
```

The application searches child embeddings and uses `parent_id` to retrieve the broader source.

### **Important implementation controls**

- Parent and child must come from the same authorized source scope.
- Parent version must match the child version.
- Parent expansion must not introduce unauthorized neighboring content.
- Duplicate parent IDs should be collapsed before prompt construction.
- Parent size must fit the generation context budget.

### **Potential disadvantage**

If several relevant children belong to different large parents, expansion may exceed the context budget.

A robust system needs parent selection, deduplication and token-budget management.

# **Part VI — Tables, Footnotes, Exceptions, and Procedures**

## **22. Why ordinary splitting is dangerous for tables**

Consider this fictional lending-policy table:

| Applicant type | Required evidence                       |
| -------------- | --------------------------------------- |
| Salaried       | Recent payslips                         |
| Self-employed  | Tax assessments and business statements |

If a chunk boundary falls between the header and the second row, the resulting chunk might contain:

```text
Self-employed
Tax assessments and business statements
```

The intended relationship can be inferred, but is less explicit.

A worse split might contain only:

```text
Tax assessments and business statements
```

Now the applicant category is missing.

### **Recommended table approaches**

For a small table, preserve the complete table in one retrieval unit if it fits the embedding limit.

For a large table, divide it by logical rows or groups of rows while repeating the header.

For complex merged cells, preserve the original HTML or a more expressive structured representation.

For calculations over large structured tables, do not force the entire dataset into text chunks. Use SQL or another structured-data interface instead.

## **23. Table-aware chunk example**

Source:

```text
Section: Income Documentation
Applicant | Requirement
Salaried | Payslips
Self-employed | Tax assessment
```

A useful row-level chunk is:

```text
Document: Mortgage Policy v3
Section: Income Documentation
Applicant category: Self-employed
Required evidence: Tax assessment
```

For a more complex table, also preserve source coordinates or cell references.

### **Why enrich with column headers?**

Without the header, the word `Tax assessment` has an uncertain role.

With the header, the retrieved evidence states clearly that it is a required document.

### **Table summaries**

A model-generated table summary can sometimes improve retrieval.

However, it should supplement—not replace—the original table evidence.

If a summary incorrectly generalizes an exception, the RAG application may produce a false answer.

## **24. Footnote-aware chunking**

Suppose a policy says:

> Maximum loan tenure: 25 years.\*

A footnote says:

> \*Exceptions require separate written approval.

A good retrieval strategy should preserve the rule and its qualifying footnote together or retain a reliable link between them.

### **Possible representation**

```json
{
  "section": "Loan Tenure",
  "rule": "Maximum loan tenure: 25 years.",
  "footnotes": [
    "Exceptions require separate written approval."
  ]
}
```

The question:

> Are exceptions allowed?

may require both the main rule and the footnote.

If the footnote becomes an isolated chunk with no section context, retrieval and interpretation become less reliable.

## **25. Procedural chunking**

Procedures introduce another dependency: **step order**.

Consider a fictional review process:

1. Verify submitted documents.
2. Calculate eligibility metrics.
3. Record missing evidence.
4. Obtain exception approval.
5. Submit the review outcome.

A fixed-size chunker could split the procedure across arbitrary boundaries.

If the user asks:

> What must happen before submitting a review outcome?

The answer requires the preceding steps.

### **Better approach**

Use a procedure-aware representation:

```text
Procedure: Mortgage Exception Review
Step 4: Obtain exception approval.
Precondition: Required evidence review completed.
Next step: Submit review outcome.
```

Preserve:

- Step number.
- Preconditions.
- Next steps.
- Decision branches.
- Source document identity.

For long procedures, hierarchical or parent-child retrieval can provide both the relevant step and the surrounding workflow.

# **Part VII — Token-Aware Implementation in Python**

## **26. Why a token-aware splitter matters**

A character-based splitter might define:

```text
chunk_size = 2000  # characters
```

But that does not ensure the chunk contains fewer than a model's maximum permitted tokens.

A token-aware splitter instead measures content using a tokenizer.

### **26.1 Use the appropriate tokenizer**

For accurate token accounting, use the tokenizer associated with the actual embedding or generation model whenever available.

For example, `tiktoken` provides tokenizers used by certain model families.

It should **not** be assumed to produce exact token counts for arbitrary Databricks-served embedding or chat models.

The examples below use it to demonstrate token-aware implementation. Production deployments must verify the selected model's tokenizer and documented input limits.

### **Install**

```bash
%pip install tiktoken langchain-text-splitters
```

### **Basic token counting**

```python
import tiktoken

encoding = tiktoken.get_encoding("cl100k_base")


def token_count(text: str) -> int:
    return len(encoding.encode(text))


example = (
    "Self-employed applicants must provide "
    "applicable tax assessments."
)
print("Characters:", len(example))
print("Tokens:", token_count(example))
```

This is executable Python once `tiktoken` is installed.

The token count reflects the selected tokenizer, not every possible Databricks model.

## **27. Recursive token-aware splitting with LangChain**

LangChain provides a `RecursiveCharacterTextSplitter` that can use token-based length measurement.

```python
from langchain_text_splitters import RecursiveCharacterTextSplitter

splitter = (
    RecursiveCharacterTextSplitter
    .from_tiktoken_encoder(
        encoding_name="cl100k_base",
        chunk_size=512,
        chunk_overlap=64,
        separators=[
            "\n\n",
            "\n",
            ". ",
            " ",
            ""
        ]
    )
)

document = """Section 4.2 — Income Verification
Self-employed applicants must provide
applicable tax assessments and business
financial statements.

Exceptions require written authorization.

Section 4.3 — Loan Tenure
The maximum tenure is 25 years."""

chunks = splitter.split_text(document)
```

### **Why recursive separators?**

The splitter first attempts to preserve paragraph boundaries.

If a paragraph is too large, it can use smaller separators.

This reduces arbitrary splits compared with fixed character windows.

### **Important limitations**

This example does not understand business-specific section relationships.

The `. ` separator is a heuristic and may not correctly handle abbreviations, legal numbering, or all languages.

The splitter also does not preserve source-page and element relationships automatically.

A production application should attach source metadata explicitly.

## **28. Structure-aware splitting with token limits**

A stronger banking pipeline begins with parsed document sections.

For example:

```python
sections = [
    {
        "document_id": "HOME-POL-003",
        "version": 3,
        "section_id": "4.2",
        "section_title": "Income Verification",
        "text": (
            "Self-employed applicants must provide "
            "tax assessments and business statements. "
            "Exceptions require written authorization."
        )
    },
    {
        "document_id": "HOME-POL-003",
        "version": 3,
        "section_id": "4.3",
        "section_title": "Loan Tenure",
        "text": (
            "The maximum tenure is 25 years."
        )
    }
]
```

Instead of combining these into one long string, split each section separately.

```python
import hashlib


def make_chunk_id(
    document_id: str,
    version: int,
    section_id: str,
    chunk_index: int,
    revision: str
) -> str:
    identity = (
        f"{document_id}|{version}|"
        f"{section_id}|{chunk_index}|{revision}"
    )
    return hashlib.sha256(
        identity.encode("utf-8")
    ).hexdigest()


def chunk_sections(sections):
    result = []
    revision = "recursive-v1"
    for section in sections:
        parts = splitter.split_text(section["text"])
        for index, part in enumerate(parts):
            result.append({
                "chunk_id": make_chunk_id(
                    section["document_id"],
                    section["version"],
                    section["section_id"],
                    index,
                    revision
                ),
                "text": part
            })
    return result
```

### **What this improves**

Each chunk retains its original section identity.

The embedding text includes the section title.

The stored source text remains separate from enriched embedding text.

The chunking configuration is versioned.

### **Important production refinements**

The identifier above is deterministic for a particular document identity, version, section, position, and chunking revision.

However, if a document can change content without updating its version, the ID may remain the same while the text changes.

A production system should include an immutable document revision or source content hash in its identity policy.

It should also verify that the **enriched** `chunk_to_embed`, not only `chunk_text`, fits the embedding model's limit.

# **Part VIII — PySpark and Delta Lake Implementation**

## **29. Preparing a source table**

Assume the previous lessons produced a governed Delta table of cleaned policy sections.

A suitable schema is:

```text
banking.prepared.policy_sections
```

with columns:

```sql
document_id          STRING,
document_version     INT,
source_revision      STRING,
section_id           STRING,
section_title        STRING,
section_text         STRING,
source_uri           STRING,
approval_status      STRING,
effective_from       DATE,
effective_to         DATE,
classification       STRING
```

Each row represents one logical section.

This is a better starting point for structure-aware chunking than one row containing an entire unstructured manual.

## **30. Distributed chunking with**`mapInPandas`

For a custom implementation, Spark can distribute section-level chunking across worker partitions.

The following assumes the required Python libraries are available on the worker environment.

```python
import pandas as pd
from pyspark.sql import types as T

output_schema = T.StructType([
    T.StructField("chunk_id", T.StringType(), False),
    T.StructField("document_id", T.StringType(), False),
    T.StructField("document_version", T.IntegerType(), True),
    T.StructField("section_id", T.StringType(), False),
    T.StructField("section_title", T.StringType(), True),
    T.StructField("chunk_index", T.IntegerType(), False),
    T.StructField("chunk_text", T.StringType(), False),
    T.StructField("chunk_to_embed", T.StringType(), False),
    T.StructField("source_uri", T.StringType(), True),
    T.StructField("chunking_revision", T.StringType(), False),
])


def chunk_partition(iterator):
    import hashlib
    import pandas as pd
    from langchain_text_splitters import RecursiveCharacterTextSplitter

    local_splitter = (
        RecursiveCharacterTextSplitter
        .from_tiktoken_encoder(
            encoding_name="cl100k_base",
            chunk_size=512,
            chunk_overlap=64
        )
    )
    revision = "recursive-v1"
    for batch in iterator:
        rows = []
        for _, row in batch.iterrows():
            parts = local_splitter.split_text(row["section_text"])
            for idx, part in enumerate(parts):
                chunk_id = hashlib.sha256(
                    f"{row['document_id']}|{row['document_version']}|{row['section_id']}|{idx}|{revision}".encode("utf-8")
                ).hexdigest()
                rows.append({
                    "chunk_id": chunk_id,
                    "document_id": row["document_id"],
                    "document_version": row["document_version"],
                    "section_id": row["section_id"],
                    "section_title": row["section_title"],
                    "chunk_index": idx,
                    "chunk_text": part,
                    "chunk_to_embed": f"{row['section_title']}\n{part}",
                    "source_uri": row["source_uri"],
                    "chunking_revision": revision,
                })
        yield pd.DataFrame(rows)
```

Execute over the cleaned sections:

```python
source = (
    spark.table("banking.prepared.policy_sections")
    .filter("approval_status = 'APPROVED'")
)
chunks_df = source.mapInPandas(
    chunk_partition,
    schema=output_schema
)
display(chunks_df.limit(10))
```

### **Important implementation notes**

This example demonstrates distributed execution rather than collecting every document to the driver.

It is still an educational baseline.

In production:

- Ensure worker environments contain the required packages.
- Include all necessary source metadata and authorization fields.
- Validate maximum token length after enrichment.
- Preserve relevant element/page mappings.
- Detect and handle failed or empty sections.
- Avoid unstable source-version identifiers.
- Evaluate whether managed retrieval preparation is simpler.

The filter on `APPROVED` is not a substitute for end-user authorization.

## **31. Persist chunks to Delta Lake**

Once validated, chunks can be written to a Unity Catalog table.

```python
(
    chunks_df.write
    .format("delta")
    .mode("overwrite")
    .saveAsTable("banking.prepared.policy_chunks")
)
```

This is an initial snapshot example.

For recurring production pipelines, use a version-aware incremental write pattern rather than overwriting a shared table indiscriminately.

### **Proposed production schema**

| Column                            | Purpose                          |
| --------------------------------- | -------------------------------- |
| `chunk_id`                        | Unique retrieval identifier      |
| `document_id`                     | Source document identity         |
| `document_version`                | Policy version                   |
| `section_id`                      | Logical section                  |
| `chunk_index`                     | Position within section          |
| `chunk_text`                      | Source evidence                  |
| `chunk_to_embed`                  | Enriched text used for embedding |
| `parent_id`                       | Optional hierarchical reference  |
| `source_uri`                      | Original source location         |
| `page_refs`                       | Citation provenance              |
| `approval_status`                 | Source authority                 |
| `effective_from` / `effective_to` | Temporal scope                   |
| `classification`                  | Sensitivity metadata             |
| `chunking_revision`               | Reproducibility                  |

This schema is a proposed design, not a mandatory Databricks table definition.

### **Why separate**`chunk_text`**from**`chunk_to_embed`**?**

The embedding representation may include a title or generated summary to help retrieval.

The evidence presented to the LLM should remain traceable to the underlying source.

This distinction reduces the risk of treating generated enrichment as authoritative source wording.

# **Part IX — Databricks**`ai_prep_search`

## **32. What does**`ai_prep_search`**do?**

Databricks provides `ai_prep_search()` as a managed function for preparing documents for retrieval.

As documented in September 2026, it is a **Beta** capability.

It accepts either:

- Structured `VARIANT` output from `ai_parse_document`.
- Plain text or Markdown provided as a `STRING`.

It produces semantic chunks enriched with document-level context.

### **Current requirements**

The documentation lists:

- Databricks Runtime 18.2 or later.
- Compatible serverless environment settings where applicable.
- Feature availability enabled in the workspace.
- Supported SQL or Python execution environment.

Because the capability is Beta, check its support status and output schema before using it as a long-lived production dependency.

## **33. Managed preparation pipeline**

```mermaid
flowchart TD
    Files["Document Files<br/>(PDF, DOCX, Scanned Image)"] --> Parse["ai_parse_document()<br/>Structured element extraction"]
    Parse --> Splitter["Heading-Aware Chunker<br/>Preserve section boundaries & metadata"]
    Splitter --> TokenGuard["Token-Aware Guardrail<br/>tiktoken cl100k_base enforcement"]
    TokenGuard --> Delta[("Delta Lake Table<br/>banking.prepared.search_chunks")]
    Delta --> Sync["Delta Sync<br/>Databricks Vector Search Index"]
```


**Document files**

PDF, DOCX, image or other supported inputs

**ai_parse_document**

Typed paragraphs, tables, figures and layout

**ai_prep_search**

Semantic segmentation and contextual enrichment

**Delta Lake**

Persist retrieval-ready chunk records

**AI Search**

Embed and index selected text

**RAG application**

Retrieve authorized evidence and generate answer

The main advantage is avoiding a substantial amount of custom document-splitting and contextual-enrichment logic.

The trade-off is less direct control over chunk-boundary decisions and dependence on the managed function's supported behavior.

## **34.**`ai_prep_search`**SQL example**

First, a minimal example on Markdown text:

```sql

SELECT ai_prep_search(
  '# Income Verification

  Self-employed applicants must provide
  applicable tax assessments and
  business financial statements.

  Exceptions require written approval.',
  options => map('version', '2.0')
) AS prepared;

```

The `version='2.0'` output-schema setting is supported in the current documentation.

For actual source documents, chain the parsing and preparation functions.

```text

WITH parsed_documents AS (
    SELECT
        path AS source_path,
        ai_parse_document(
            content,
            map('version', '2.0')
        ) AS parsed

    FROM READ_FILES(
        '/Volumes/banking/raw/policy_files/',
        format => 'binaryFile'
    )
),

prepared_documents AS (
    SELECT
        source_path,
        ai_prep_search(
            parsed,
            options => map('version', '2.0')
        ) AS prepared

    FROM parsed_documents
)

SELECT
    source_path,
    chunk.value:chunk_id::STRING
        AS chunk_id,
    chunk.value:chunk_position::INT
        AS chunk_position,
    chunk.value:chunk_to_retrieve::STRING
        AS chunk_to_retrieve,
    chunk.value:chunk_to_embed::STRING
        AS chunk_to_embed,
    chunk.value:pages AS pages

FROM prepared_documents AS p,
LATERAL variant_explode(
    p.prepared:document.contents
) AS chunk;

```

### **Preconditions**

The example requires:

- The `banking.raw.policy_files` volume to exist.
- Supported input files.
- A compatible Databricks compute environment.
- Appropriate read permissions.
- Enabled access to the relevant AI Functions.

This is a documented integration pattern, not a query executed during this lesson.

### **Production implementation improvement**

The query above is useful for inspection and initial testing.

A recurring job should avoid unnecessarily parsing and preparing unchanged documents.

It should also capture parsing/preparation error status, document metadata, source revisions, and quality-control results before indexing.

## **35. Understand the managed chunk output**

`ai_prep_search` returns structured output with fields such as:

```json

{
  "document": {
    "contents": [
      {
        "chunk_id": "example-chunk-id",
        "chunk_position": 0,
        "chunk_to_retrieve": "Original passage text",
        "chunk_to_embed": "Document and section context plus passage",
        "metadata": {},
        "pages": [
          {
            "page_id": 0,
            "image_uri": null
          }
        ]
      }
    ],
    "source_uri": "example-source-uri"
  },
  "error_status": null
}

```

This is a simplified illustration of the documented schema, not a literal tool result.

### `chunk_to_retrieve`

The passage content intended to be returned as source evidence.

### `chunk_to_embed`

A context-enriched text representation designed for embedding and retrieval.

The current documentation describes enrichment that can include:

- Document title and headers.
- Section title.
- Page references.
- Captions and footnotes.
- Document metadata.
- A generated document-context sentence.
- Table summaries and related questions.

These enrichment elements are intended to improve retrievability.

### **Why the distinction matters**

Suppose the raw chunk says:

> Tax assessments and business financial statements are required.

Without context, it may not explicitly state the applicant category.

The enriched representation could include:

```text
Document: Home Loan Policy
Section: Self-Employed Applicants

Content:
Tax assessments and business financial
statements are required.
```

This may be easier to retrieve for:

> What income evidence is required for self-employed applicants?

The raw chunk remains useful as source evidence.

### **Important caution**

Some enrichment is generated by a model.

It should improve search, not silently become authoritative policy.

Validate whether generated summaries or questions accurately reflect their source passages.

## **36. Managed versus custom chunking**

| Dimension                   | `ai_prep_search`                           | Custom Python/PySpark                        |
| --------------------------- | ------------------------------------------ | -------------------------------------------- |
| Initial implementation      | Usually simpler                            | More development                             |
| Source-structure handling   | Managed                                    | Developer-defined                            |
| Semantic enrichment         | Built in                                   | Must implement                               |
| Chunk-size control          | Managed behavior                           | Explicit configuration                       |
| Custom legal-boundary rules | Limited to supported capabilities          | Greater control                              |
| Reproducibility             | Pin schema/configuration and record output | Full code/configuration ownership            |
| Operational cost            | Managed AI processing                      | Compute, libraries and optional model costs  |
| Feature status              | Beta                                       | Depends on selected libraries/services       |
| Best fit                    | Supported general document preparation     | Specialized or tightly constrained workflows |

For our synthetic mortgage-policy corpus, a sensible experiment is to compare:

**Configuration A:** Managed `ai_parse_document` plus `ai_prep_search`.

**Configuration B:** Managed parsing plus custom structure-aware recursive token chunking.

Evaluate both using the same retrieval dataset.

Do not assume the managed approach is automatically more accurate or the custom approach automatically cheaper.

# **Part X — Preparing AI Search Indexes**

## **37. Chunk records and embedding compatibility**

Once chunks exist in Delta Lake, the retrieval system needs an index.

Databricks AI Search supports several embedding-management patterns, including Delta Sync with Databricks-managed embeddings and Delta Sync with precomputed embeddings.

### **Managed embeddings**

The source table contains text.

The AI Search service generates embeddings using a configured embedding model.

### **Self-managed embeddings**

The application generates and stores embedding vectors.

AI Search indexes the supplied vectors.

### **Key decision**

If you use `chunk_to_embed` for vector search, ensure the index is configured to embed that field.

Preserve `chunk_to_retrieve` as a separately accessible evidence field.

An inconsistency between the indexed representation and the returned source fields can make debugging and citations harder.

## **38. Example AI Search source table**

A source table for our banking corpus could contain:

```sql
CREATE TABLE IF NOT EXISTS banking.prepared.search_chunks (
    chunk_id STRING,
    document_id STRING,
    document_version INT,
    section_id STRING,
    chunk_to_embed STRING,
    chunk_to_retrieve STRING,
    source_uri STRING,
    approval_status STRING,
    effective_from DATE,
    effective_to DATE,
    classification STRING,
    chunking_revision STRING
)
USING DELTA;
```

A practical source table must satisfy the selected AI Search index's current requirements, including a usable primary key and any necessary Delta/change-tracking configuration.

### **Create a Delta Sync index**

The following follows the current Python SDK's managed-embedding pattern:

```python
import os
from databricks.ai_search.client import AISearchClient

client = AISearchClient()
index = client.create_delta_sync_index(
    endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],
    source_table_name="banking.prepared.search_chunks",
    index_name="banking.prepared.policy_search_index",
    pipeline_type="TRIGGERED",
    primary_key="chunk_id",
    embedding_source_column="chunk_to_embed",
    embedding_model_endpoint_name=os.environ["EMBEDDING_ENDPOINT"]
)
```

This requires an existing compatible AI Search endpoint, configured embedding endpoint, and appropriate Unity Catalog privileges. The `EMBEDDING_ENDPOINT` must actually support the intended embedding input.

The code is not executed here.

Once created, a triggered index can be synchronized:

```text
index.sync()
```

Databricks documents both index-creation and query operations through the current AI Search SDK.

## **39. Query the chunk index**

```text
results = index.similarity_search(    query_text=(        "What income evidence is required "        "for self-employed mortgage applicants?"    ),    columns=[        "chunk_id",        "document_id",        "section_id",        "chunk_to_retrieve",        "source_uri"    ],    query_type="HYBRID",    num_results=5)
```

Hybrid retrieval combines lexical and semantic search.

This can be useful when banking questions contain both exact policy terminology and conceptual descriptions.

### **Important limitations**

The query above does not include authorization filtering.

A production application must enforce trusted source-scope restrictions before allowing retrieved content into the model context.

It must also ensure the applicable policy version is selected.

An `APPROVED` metadata field alone is not proof that the requesting employee may access a passage.

# **Part XI — Evaluating Chunking Strategies**

## **40. Why chunking must be evaluated**

A visually tidy collection of chunks does not necessarily produce good retrieval.

For example, a chunk may:

- Preserve a complete paragraph but omit the relevant section heading.
- Include every table row but be too long for the embedding model.
- Retrieve well but contain an obsolete rule.
- Match the question but fail to include the exception.
- Be highly relevant yet introduce too much duplicate context.

Therefore, chunking quality should be evaluated using representative user questions and known supporting evidence.

The October 2026 Databricks retrieval-quality guide specifically recommends establishing an evaluation framework before optimizing chunk size and emphasizes that parsing quality, metadata, hybrid retrieval, and reranking can be more impactful than size tuning alone.

## **41. Build a banking retrieval evaluation dataset**

A representative dataset might include:

| Question                                | Required evidence             | Failure to detect             |
| --------------------------------------- | ----------------------------- | ----------------------------- |
| Maximum tenure?                         | Tenure rule                   | Missing numerical requirement |
| Are exceptions allowed?                 | Rule and qualifying exception | Exception omitted             |
| Documents for self-employed applicants? | Correct applicant table row   | Wrong row association         |
| What precedes exception approval?       | Procedural steps              | Step ordering lost            |
| What was the rule in June 2025?         | Historical policy version     | Wrong effective version       |
| What does POL-0042 require?             | Exact identified source       | Policy ID not matched         |
| What is an unpublished policy rule?     | No authorized evidence        | Unsupported generation        |

A strong dataset should cover simple facts, multi-passage answers, tables, procedural questions, versioned sources, and insufficient-evidence cases.

### **Evaluation labels**

For each question, store:

```json
{
  "question_id": "Q-001",
  "question": "What is the maximum tenure?",
  "relevant_chunk_ids": [
    "POL-0042-C05"
  ],
  "relevant_document_ids": [
    "POL-0042"
  ],
  "required_evidence_types": [
    "tenure_rule",
    "applicable_exception"
  ]
}
```

This is an illustrative record.

Actual ground truth should come from reviewed documents and subject-matter experts.

## **42. Retrieval Recall\@K**

Recall\@K asks:

> How much of the known relevant evidence appears in the top K retrieval results?

A simple definition is:

\\[ \operatorname{Recall\@K} = \frac{\text{Relevant items retrieved in top K}} {\text{Total known relevant items}} \\]

### **Example**

Suppose a question requires three relevant passages.

The top five retrieved results include two of them.

Then:

\\[ \operatorname{Recall\@5}=\frac{2}{3}\approx0.667 \\]

This measures evidence coverage.

For policy questions where missing an exception changes the answer, recall may be particularly important.

### **Complication: Chunk IDs change**

Different chunking strategies produce different chunk boundaries and IDs.

Therefore, comparing raw chunk-ID matches can be misleading.

Instead, evaluations may need stable ground-truth labels based on:

- Document identifiers.
- Section identifiers.
- Source spans.
- Required policy facts.

The evaluation should measure whether the relevant information was retrieved, not simply whether one segmentation's chunk ID reappears.

## **43. Precision\@K**

Precision\@K asks:

> What proportion of the top K results is relevant?

\\[ \operatorname{Precision\@K}= \frac{\text{Relevant items in top K}}{K} \\]

### **Example**

Suppose the top five results contain three relevant passages.

\\[ \operatorname{Precision\@5}=\frac{3}{5}=0.6 \\]

Higher precision generally means less irrelevant material is supplied to the LLM.

### **Recall versus precision**

| Priority       | Why it matters                                       |
| -------------- | ---------------------------------------------------- |
| High recall    | Avoid missing necessary evidence                     |
| High precision | Avoid distracting or irrelevant context              |
| Balanced       | Retrieve sufficient evidence without excessive noise |

For the banking-policy assistant, a question involving exceptions may require high recall across multiple related clauses.

For an exact policy identifier lookup, precision may be more important.

## **44. Ranking quality: MRR and NDCG**

Recall and precision do not fully describe result ordering.

A relevant document at rank 1 is usually more useful than the same document at rank 20.

### **Mean Reciprocal Rank**

MRR evaluates how early the first relevant result appears.

For one query:

\\[ RR=\frac{1}{\text{rank of first relevant result}} \\]

For example:

- First relevant result at rank 1 → RR = 1.
- First relevant result at rank 2 → RR = 0.5.
- First relevant result at rank 5 → RR = 0.2.

MRR averages reciprocal rank across queries.

### **NDCG**

Normalized Discounted Cumulative Gain evaluates ranked relevance and can support graded relevance labels.

For example:

- Highly relevant policy section: relevance 3.
- Somewhat relevant contextual passage: relevance 1.
- Irrelevant passage: relevance 0.

NDCG measures whether highly relevant results appear early.

It is particularly helpful when the top results vary in usefulness rather than being simply relevant or irrelevant.

These retrieval metrics will receive more detailed treatment in a subsequent Domain 2 lesson.

## **45. Evidence completeness is not the same as chunk count**

Suppose a question requires:

1. The main loan-tenure rule.
2. Its exception.
3. The exception's approval requirement.

A retriever returns five chunks, all about loan tenure, but none includes the approval requirement.

Even if all five chunks are topically relevant, the evidence is incomplete.

This motivates an additional metric:

**Required-fact coverage** — the proportion of necessary supporting facts contained in the returned evidence.

For example:

\\[ \text{Required-fact coverage} = \frac{\text{Required facts supported}} {\text{Total required facts}} \\]

This is a task-specific metric, not a universal Databricks metric definition.

It is particularly valuable for legal, financial, and procedural questions.

## **46. Compare chunking configurations**

Suppose we test three designs on the same evaluation corpus.

Recall\@5

Precision\@5

0%25%50%75%100%Fixed 256Recursive 512Structure-aware

Synthetic results for illustration. No Databricks retrieval evaluation was executed.

Suppose the structure-aware strategy performs best in this hypothetical experiment.

We should still examine:

- Parsing cost.
- Chunk count.
- Index size.
- Query latency.
- Citation accuracy.
- Model context usage.
- Downstream answer correctness.
- Behavior on unseen documents.

A strategy that improves retrieval metrics but breaks critical table associations may still be unacceptable.

### **Controlled experiment design**

To isolate chunking effects, hold constant:

- Source corpus and approved versions.
- Embedding model.
- Search method.
- Metadata filters.
- Number of candidates retrieved.
- Reranker configuration.
- Generation model and prompt.
- Evaluation questions.

Change the chunking configuration, then compare the results.

# **Part XII — Cost and Latency Trade-offs**

## **47. How chunking changes index size**

Smaller chunks generally produce more records.

Overlap increases the total amount of indexed text.

More chunk records can affect:

- Embedding generation cost.
- Index storage.
- Synchronization workload.
- Retrieval candidate count.
- Maintenance complexity.

However, a larger number of small chunks does not automatically mean worse runtime performance. Actual latency depends on indexing architecture, query patterns, and service behavior.

### **Illustrative example**

A document contains 100,000 tokens.

With 500-token non-overlapping chunks, the nominal count is 200.

With 500-token chunks and 100-token overlap, the nominal count is approximately 250.

The overlapping strategy embeds more duplicated text.

Whether that improves search quality enough to justify the cost must be measured.

## **48. Retrieval cost versus generation cost**

A very large chunk may be inexpensive to manage as one index record, but expensive to include in an LLM prompt.

A small chunk may be efficient for prompt context but require additional retrieval or parent expansion to provide sufficient meaning.

Therefore, optimize both stages.

| Design choice               | Retrieval effect                 | Generation effect                             |
| --------------------------- | -------------------------------- | --------------------------------------------- |
| Small chunks                | More precise candidate matching  | Less context per hit                          |
| Large chunks                | Broader candidate representation | More input tokens                             |
| High overlap                | More redundant candidates        | Potential duplicate context                   |
| Parent expansion            | Precise child retrieval          | Larger answer context                         |
| Context-enriched embeddings | Better potential matching        | No need to include all enrichment in evidence |
| Reranking                   | Better candidate ordering        | Can reduce irrelevant prompt context          |

### **Why exact token accounting matters**

Generation billing often depends on actual model input and output usage.

Embedding and search services may have their own billing models.

Do not assume that fewer chunks always produce the lowest total application cost.

## **49. Chunking and prompt-context selection**

Suppose the retriever returns 20 relevant chunks.

The application may only have enough context budget for eight.

It needs to select, deduplicate and order evidence.

A good context selector may consider:

- Relevance.
- Source authority.
- Effective date.
- Coverage of distinct requirements.
- Duplicate content.
- Required exception clauses.
- Available token budget.

A naive approach that simply takes the first eight results may miss a lower-ranked but essential exception.

For high-stakes questions, evidence coverage should influence selection.

### **Practical principle**

**Retrieval ranking selects candidates; context assembly determines what the LLM actually receives.**

Both affect final answer quality.

# **Part XIII — Practical Banking Architecture Scenarios**

## **50. Scenario A: Short lending-policy FAQs**

**Source:** Short independent question-answer records.

**Required behavior:** Retrieve a precise explanation for a common employee question.

**Reasonable starting strategy:** Treat each complete question-answer pair as a chunk, provided it fits the embedding model.

Why?

The FAQ record already forms a coherent unit.

Dividing every answer into arbitrary 256-token fragments could damage its meaning without improving retrieval.

### **Exam reasoning**

When the document already contains short, self-contained records, preserve those records rather than splitting unnecessarily.

## **51. Scenario B: Long mortgage underwriting manual**

**Source:** A 200-page manual organized into chapters, sections, subsections, numbered rules, and exceptions.

**Required behavior:** Answer detailed policy questions with citations.

**Recommended candidate:** Structure-aware chunking with token-aware recursive fallback.

Why?

The document's headings define which clauses belong together.

Preserving section context helps avoid ambiguity.

If a section exceeds model limits, subdivide it at paragraph or sentence boundaries while retaining parent references.

### **Exam reasoning**

Document structure and model constraints should both influence chunk boundaries.

## **52. Scenario C: Financial tables**

**Source:** A policy PDF containing large eligibility tables.

**Required behavior:** Retrieve the correct requirement for a specific applicant type.

**Recommended candidate:** Table-aware chunking with repeated headers or structured row-level representations.

Why?

Arbitrary token splitting can disconnect values from the column headings that explain them.

### **Exam reasoning**

Preserving tabular relationships is more important than forcing every chunk to an identical length.

## **53. Scenario D: Rule and exception separated by distance**

**Source:** A policy section with an important rule and a later exception subsection.

**Required behavior:** Explain the rule and any applicable exception.

**Recommended candidate:** Hierarchical or parent-child retrieval, possibly with related-section expansion.

Why?

Small chunks can precisely locate the rule, while larger parent context or explicit references can supply the exception.

### **Exam reasoning**

When answering requires broader context than retrieval matching, separate search granularity from answer-context granularity.

## **54. Scenario E: Unstructured regulatory circulars**

**Source:** Narrative circulars with inconsistent formatting and occasional topic changes.

**Required behavior:** Retrieve coherent regulatory explanations.

**Recommended candidate:** Compare recursive and semantic chunking.

Why?

Explicit headings may be unreliable, and topic transitions may occur inside long sections.

Semantic chunking can help, but it introduces greater preprocessing complexity.

### **Exam reasoning**

Use semantic splitting when topic coherence is valuable and structure-based splitting is insufficient; verify that its quality gain justifies the cost.

## **55. Scenario F: Historical policy questions**

**Source:** Multiple approved historical versions of the same mortgage policy.

**Required behavior:** Answer based on the date specified by the user.

**Recommended candidate:** Version-aware chunks with effective-date metadata.

Why?

Chunking is not sufficient by itself.

The system must preserve the version history and filter to the applicable policy.

### **Exam reasoning**

Do not mistake semantic similarity or duplicate content for identical business authority.

# **Part XIV — Complete Decision Framework**

## **56. Choosing a chunking strategy**

Chunking selection workflow

1

**Start with the document structure**

Does it contain headings, tables, paragraphs, or other logical units?

2

**Preserve meaningful boundaries**

Group content that must be interpreted together.

3

**Apply tokenizer-aware limits**

Ensure both source and enriched text fit the embedding model.

4

**Decide whether overlap is needed**

Add only enough continuity to address observed boundary problems.

5

**Preserve hierarchical links**

Keep parent, section, page, version, and source references.

6

**Prepare retrieval representations**

Separate original evidence from embedding enrichment.

7

**Evaluate with representative queries**

Measure recall, precision, ranking and required-fact coverage.

8

**Compare total system trade-offs**

Quality, latency, embedding cost, prompt cost, and operational complexity.

## **57. Key architectural distinctions**

| Do not confuse          | With                       | Why                                            |
| ----------------------- | -------------------------- | ---------------------------------------------- |
| Characters              | Tokens                     | Models use tokenizer-specific units            |
| Embedding context limit | Generation context limit   | Different model constraints                    |
| Fixed-size chunking     | Semantic chunking          | Length-based versus meaning-based boundaries   |
| Recursive splitting     | Structure-aware splitting  | Separators versus document hierarchy           |
| Chunk overlap           | Parent retrieval           | Local duplication versus contextual expansion  |
| `chunk_to_embed`        | `chunk_to_retrieve`        | Search representation versus evidence          |
| Small chunks            | High retrieval quality     | Too little context can reduce accuracy         |
| Large chunks            | Complete evidence          | Larger units may contain distracting material  |
| Similar policy text     | Equivalent policy versions | Numbers and effective dates matter             |
| Retrieval Recall\@K     | Answer correctness         | Evidence retrieval is only one stage           |
| Indexing success        | RAG readiness              | Quality and authorization must still be tested |

# **Part XV — Certification Exam Reasoning**

## **58. Worked reasoning patterns**

These are architectural examples, not questions for you to answer.

### **Pattern A — Long document exceeds embedding-model limit**

**Scenario:** A long policy must be indexed, but the embedding model cannot process the entire document.

**Reasoning:** Split the document into chunks that fit the model's input constraints, ideally preserving logical sections.

### **Pattern B — Fixed chunks split sentences**

**Scenario:** Retrieved passages frequently contain incomplete requirements.

**Reasoning:** Evaluate sentence-, paragraph-, or recursive chunking instead of arbitrary character boundaries.

### **Pattern C — Sections have meaningful headings**

**Scenario:** A policy manual contains numbered headings that clarify applicant categories.

**Reasoning:** Structure-aware chunking can preserve section context and improve interpretation.

### **Pattern D — Small chunks lose necessary context**

**Scenario:** Retrieval finds a rule but omits its exception.

**Reasoning:** Consider larger coherent chunks, related-section expansion, or parent-child retrieval.

### **Pattern E — Increased overlap produces duplicates**

**Scenario:** Search results contain several nearly identical chunks and context cost rises.

**Reasoning:** Reduce overlap, deduplicate candidate results, or improve structural chunking.

### **Pattern F — Financial table is split incorrectly**

**Scenario:** The model associates a requirement with the wrong applicant category.

**Reasoning:** Preserve table headers, rows and relationships. A layout-aware parser and table-specific chunking may be necessary.

### **Pattern G — No clear document structure**

**Scenario:** Long narrative content transitions between topics without consistent headings.

**Reasoning:** Compare recursive and semantic chunking, using evaluation to determine whether added semantic processing helps.

### **Pattern H — High precision but missing important facts**

**Scenario:** The retriever returns a highly relevant paragraph but misses an essential approval clause.

**Reasoning:** Evaluate required-fact coverage and recall, not just topical precision.

### **Pattern I — Model context limit exceeded**

**Scenario:** Each chunk fits the embedding model, but too many retrieved chunks exceed the generator's available context.

**Reasoning:** Introduce a context budget, deduplicate evidence, and select relevant chunks while reserving output capacity.

### **Pattern J — Need better retrieval without writing custom splitters**

**Scenario:** A supported Databricks workspace needs semantic chunks enriched with document context.

**Reasoning:** Evaluate `ai_prep_search`, recognizing its Beta status and documented output requirements.

### **Pattern K — Reproducibility**

**Scenario:** A new chunking algorithm changes search behavior.

**Reasoning:** Version the chunking configuration, source data, embeddings, index, and evaluation results. Compare the new configuration against the baseline before promotion.

## **59. Common exam traps**

- **"A larger chunk always contains more useful information."** Not necessarily; it may include more irrelevant material.
- **"Smaller chunks always improve precision without consequences."** They may lose essential context.
- **"Overlap fixes every boundary issue."** It cannot replace structural relationships.
- **"Token count is approximately character count divided by four."** That is not a safe universal enforcement rule.
- **"The LLM context window determines the maximum chunk size."** The embedding model also has its own limits.
- **"Semantic similarity proves policy equivalence."** Two versions can differ in critical values.
- **"Parent-child retrieval always returns the best context."** Expansion must still account for authorization, relevance, duplication and token budgets.
- **"Successful indexing proves retrieval quality."** It does not; evaluate real queries.
- **"The managed chunker eliminates all evaluation work."** Managed output must still be assessed against the application's needs.

## **60. Official documentation**

[Databricks Certified Generative AI Engineer Associate — March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Official chunking, source-preparation and retrieval evaluation objectives

[Building an Unstructured Data Pipeline for RAG](https://docs.databricks.com/aws/en/agents/tutorials/ai-cookbook/quality-data-pipeline-rag?utm_source=chatgpt.com)Chunk size, overlap, semantic coherence and data preparation

[AI Search Retrieval Quality Guide](https://docs.databricks.com/aws/en/ai-search/retrieval-quality?utm_source=chatgpt.com)Evaluation, candidate chunk sizes, semantic chunking and parent-child retrieval

[ai_prep_search SQL Function](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_prep_search?trk=article-ssr-frontend-pulse_little-text-block\&utm_source=chatgpt.com)Managed chunking, document enrichment and result schema

[Databricks AI Search Overview](https://docs.databricks.com/aws/en/ai-search/ai-search?utm_source=chatgpt.com)Managed and self-managed embeddings, indexing architecture

[Query an AI Search Index](https://docs.databricks.com/aws/en/ai-search/query-ai-search?utm_source=chatgpt.com)ANN, hybrid retrieval, filters, reranking and SDK queries

## **Lesson 2.3 — Key takeaways**

1. **Chunking determines the retrieval unit.** Its design directly affects what evidence the LLM receives.
2. **Structure matters.** Preserve headings, clauses, tables, procedures and footnotes.
3. **Token limits matter.** Embedding and generation models impose different constraints.
4. **Fixed-size chunking is a baseline.** Recursive and structure-aware methods often preserve meaning better.
5. **Semantic chunking is an advanced option.** Evaluate its added cost and benefit.
6. **Overlap is a trade-off.** It preserves continuity but increases redundancy.
7. **Parent-child retrieval separates precision from context.** Small chunks can locate facts; larger parents can restore meaning.
8. **Retain source identity.** Chunk IDs, policy versions, effective dates, pages and parent relationships are essential.
9. **Databricks**`ai_prep_search`**supports managed retrieval preparation.** Its output separates embedding context from source evidence.
10. **Evaluate downstream behavior.** Retrieval relevance, required-fact coverage, citation correctness and answer quality matter more than a visually tidy chunk collection.
