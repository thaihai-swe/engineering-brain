---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Document Parsing and Chunking Strategies for AI Search

Before a retrieval agent can answer questions about your documents, those documents must be transformed from raw files into searchable, structured data. This lecture covers the key Databricks AI Functions that power this pipeline: `ai_parse_document` for extracting text from PDFs, `ai_classify` and `ai_extract` for structuring content, and `ai_prep_search` for chunking text for AI Search or leveraging reverse ETL for Lakebase Search integration. We'll also cover how chunks flow into an AI Search index: what happens when you create one, how it stays in sync, and why the text you embed differs from the text you retrieve.

**Learning objectives:**

- Describe how `ai_parse_document` extracts structured content from PDFs.
- Explain the role of `ai_classify` and `ai_extract` in document processing.
- Use `ai_prep_search` to chunk text for AI Search.
- Compare different chunking strategies and their trade-offs.
- Explain what happens when an AI Search index is created and how it stays in sync.
- Distinguish between `chunk_to_embed` and `chunk_to_retrieve` and why they differ.

## 1. The Document Processing Pipeline

![Document processing pipeline](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image.png)

RAG systems are only as good as the data they retrieve. Before documents can power a RAG agent, they must be processed through a pipeline that extracts, classifies, and chunks the content. Databricks Knowledge Assistant can ingest UC Volumes and tables directly. It runs its own parsing and chunking pipeline under the hood, so you don't need to wire these AI Functions yourself.

Databricks provides a set of AI Functions (AWS | Azure | GCP), SQL-callable functions powered by foundation models, that handle each stage. As an example workflow, we might have:

- `ai_parse_document` produces a `VARIANT` output.
- `ai_prep_search`, `ai_classify`, and `ai_extract` run in parallel off that parsed document.
- Join the classifications and extracted fields onto the chunk table as extra metadata columns for filtering or ranking in AI Search.

## 2. Parsing Documents with `ai_parse_document`

`ai_parse_document` invokes state-of-the-art generative AI models to extract structured content from PDFs and images. It returns a structured JSON object (VARIANT type) with layout-aware text extraction.

![Knowledge Assistant document processing stages](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-1.png)

**Knowledge Assistant document processing stages**

Databricks AI Functions transform raw PDFs into searchable data in three stages:

- **Parse** (`ai_parse_document`) extracts text and layout as structured JSON.
- **Classify + Extract** (`ai_classify`, `ai_extract`) categorize and pull structured fields.
- **Chunk** (`ai_prep_search`) splits text into semantic chunks for AI Search.

```json
{
  "document": {
    "elements": [
      {
        "type": "title",
        "content": "Bank Lending Policy"
      },
      {
        "type": "section_header",
        "content": "Loan Eligibility"
      },
      {
        "type": "text",
        "content": "Applicants must have a minimum credit score of 700."
      }
    ]
  }
}
```

## 3. Classifying and Extracting with AI Functions

The `variant_explode` table-valued function turns a `VARIANT` array or object into a set of rows with three columns:

- `pos` (`INT`) — the position of the element within the array or object.
- `key` (`STRING`) — the field name (objects only; `NULL` for arrays).
- `value` (`VARIANT`) — the field value or array element.

Behavior depends on the input shape:

- `VARIANT` object → `key` and `value` are the object's keys and values.
- `VARIANT` array → `key` is always `NULL`; `value` holds each element.
- `NULL` or non-`VARIANT` array/object input → no rows are produced. To preserve the row with `NULL` values instead, use `variant_explode_outer`.

```sql
SELECT pos, key, value
FROM variant_explode(parse_json('{"name": "Ada", "age": 36}'));

-- pos | key  | value
-- ----+------+--------
--  0  | name | "Ada"
--  1  | age  | 36
```

### 3.1 Categorize Content: `ai_classify`

Classification is the process of assigning an input to one or more predefined categories.

`ai_classify` assigns a label to text from a set of categories you define. It's useful for routing documents through different processing paths.

- `ai_parsed_document` produces a `VARIANT` column called `parsed_content`. Passing `parsed_content` lets `ai_classify` see the full, parsed document instead of just a single text string.
- `["invoice", "receipt", "contract", "report"]` is the set of categories you want the model to choose from.

![Document classification example](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-2.png)

### 3.2 Pull Structured Fields: `ai_extract`

`ai_extract` extracts specific fields from unstructured text. You define what to extract, and the AI model finds the values.

![Structured field extraction example](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-3.png)

## 4. Chunking with `ai_prep_search`

### 4.1 What Is `ai_prep_search`?

`ai_prep_search` is a Databricks AI Function that chunks text for AI Search. Instead of manually splitting text by character count or using custom chunking logic, `ai_prep_search` uses AI models to split text into semantically meaningful chunks.

![Semantic text chunking example](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-4.png)

### 4.2 Chunking Strategy Considerations

Regardless of the chunking method, keep these principles in mind:

- **Chunk size vs. embedding model limits** — chunks must fit within the embedding model's context window (e.g., 512 tokens for many models). Text beyond the limit is silently truncated.
- **Overlap** — including a small overlap between consecutive chunks (e.g., 10-20%) prevents information from being lost at chunk boundaries.
- **Granularity trade-off** — smaller chunks are more precise for retrieval but may lack surrounding context. Larger chunks capture more context but may dilute the signal.

> The "Lost in the Middle" phenomenon means LLMs tend to overlook information buried deep in long contexts. Creating smaller, focused chunks ensures critical details aren't missed during retrieval.

### 4.3 Embed vs. Retrieve: Why They're Different Columns

From `ai_prep_search` we can produce two distinct columns from the same parsed content. Understanding this separation is important before you create an AI Search Index.

![Embedding and retrieval text columns](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-5.png)

**Why not use the same text for both?**

Embedding and retrieval serve different goals:

- **Embedding:** The goal is to create a vector representation of the text that captures its meaning and allows for similarity search. The embedding model needs to understand the context and semantics of the text.
- **Retrieval:** The goal is to fetch the most relevant text snippets for a given query. The retrieval system needs to ensure that the text is readable and provides the necessary information.

## 5. From Chunks to AI Search Index

### 5.1 What Happens When You Create an Index

Once your chunks are in a Delta table, you create an AI Search index to make them searchable.

![AI Search index creation](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-6.png)

**Parameters to pay attention to when creating a VS endpoint:**

| Parameter | What It Does |
|---|---|
| `endpoint_name` | Which VS endpoint serves the index (shared compute in this course) |
| `source_table_name` | The Delta table containing your chunks |
| `index_name` | Fully-qualified name for your index in Unity Catalog |
| `pipeline_type` | `TRIGGERED` (sync on demand) or `CONTINUOUS` (sync automatically) |
| `primary_key` | Unique row identifier used to track which rows have been processed |
| `embedding_source_column` | Which column to send to the embedding model |
| `embedding_model_endpoint_name` | The model that converts text to vectors (e.g., `databricks-gte-large-en`) |
| `columns_to_sync` | Which columns to store alongside vectors so they can be returned in search results |

### 5.2 Keeping the Index in Sync with Change Data Feed

When you write chunks to a Delta table for AI Search, you'll enable Change Data Feed (CDF):

```sql
ALTER TABLE chunks_table SET TBLPROPERTIES (delta.enableChangeDataFeed = true)

ALTER TABLE main.default.policy_chunks
SET TBLPROPERTIES (
  delta.enableChangeDataFeed = true
);
```

For Delta Sync indexes on standard endpoints, CDF is required and is what enables incremental sync behavior. With CDF enabled, AI Search processes only rows changed since the last sync, rather than rebuilding the index the way storage-optimized endpoints partially do on each sync.

![Change Data Feed synchronization](assets/02-document-parsing-and-chunking-strategies-for-ai-search/image-7.png)

Sync modes control when those changes flow to the index:

| Mode | Behavior | Trade-off |
|---|---|---|
| **`TRIGGERED`** | Syncs only when you explicitly call `index.sync()` or through the UI | You control when updates happen, which is good for batch workflows where you update chunks periodically |
| **`CONTINUOUS`** | Syncs automatically as the source table changes | Near-real-time freshness, but uses more compute |
