---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Exam Tips

## 1. Chunk Size and Chunk Overlap

### 1.1. Key Distinction

- **Chunk size** determines how much information each embedding represents.
- **Chunk overlap** preserves context between adjacent chunks.

Chunk size controls how much information is embedded together, while chunk overlap preserves continuity between adjacent chunks. Both should be tuned together. Excessive overlap can introduce redundancy and increase indexing costs.

![Chunk size and overlap](assets/04-exam-tip/image.png)

### 1.2. Exam Tip

For Databricks RAG and Agent Bricks questions, associate:

- **Large chunks** → Lower retrieval precision, potential truncation.
- **Small chunks** → More focused semantic retrieval.
- **Modest overlap** → Better continuity across chunk boundaries.
- **Embedding token limit** → Maximum supported input length.

When a RAG question mentions large passages, buried information, lost in the middle, or embedding truncation, look for smaller, focused chunks with modest overlap.

> **Remember:** Smaller, semantically focused chunks with modest overlap are generally preferable to oversized chunks, although optimal settings depend on the documents and retrieval workload.

## 2. Embedding and Retrieval Columns

### 2.1. Key Mappings

For Databricks Agent Bricks and Vector Search questions, remember:

- `embedding_source_column` → Column containing the text to embed.
- `primary_key` → Column uniquely identifying each indexed record.
- `retrieval_text` → Application-facing text that can be returned in search results.
- `source_path` → Metadata for source identification and traceability.

**Important exam rule:** When the scenario distinguishes `chunk_to_embed` from `chunk_to_retrieve`, choose the column derived from `chunk_to_embed` as the embedding source.

```text
chunk_text = What the embedding model should understand.

retrieval_text = What the user or LLM should read after retrieval.
```

### 2.2 When should you use different columns?

| Scenario | `chunk_text` | `retrieval_text` |
|---|---|---|
| Simple FAQ chatbot | Original FAQ answer | Same FAQ answer |
| HR policy chatbot | Policy text + title + section context | Original policy passage |
| Technical standards RAG | Requirement + standard name + clause number | Exact requirement wording |
| Legal document search | Clause + contract metadata | Original legal clause |
| Product support chatbot | Issue description + product/version context | Clean troubleshooting instructions |

### 2.3  Example Databricks PySpark Implementation

```python
from pyspark.sql.functions import col, expr

chunks = (
    chunks_df
    .withColumn("chunk_id", expr("uuid()"))
    .select(
        "chunk_id",
        col("chunk_to_embed").alias("chunk_text"),
        col("chunk_to_retrieve").alias("retrieval_text"),
        "source_path"
    )
)

index = client.create_delta_sync_index(
    endpoint_name="hr_vector_endpoint",
    index_name="main.hr.policy_index",
    source_table_name="main.hr.policy_chunks",
    pipeline_type="TRIGGERED",
    primary_key="chunk_id",
    embedding_source_column="chunk_text",
    embedding_model_endpoint_name="embedding_endpoint"
)

# When querying, you can request it explicitly
results = index.similarity_search(
    query_text="How many annual leave days do I get?",
    columns=["chunk_id", "retrieval_text", "source_path"],
    num_results=3
)

# result
retrieval_text:
Full-time employees are entitled to
20 days of paid annual leave per calendar year.
```

## Change Data Feed (CDF) vs. Delta Sync Index 

### 3.1. Key Distinction

| Feature | Change Data Feed (CDF) | Delta Sync Index |
|---|---|---|
| Purpose | Tracks row-level changes | Maintains a searchable index |
| Operates on | Delta table | Vector Search index |
| Tracks INSERT/UPDATE/DELETE | Yes | Applies relevant source changes |
| Generates vector embeddings | No | Yes, with managed embeddings |
| Supports incremental synchronization | Provides change 
information | Uses change information to update the index |


![alt text](assets/04-exam-tip/image-1.png)

### 3.2. Exam Tip

For Databricks AI Search and Delta Sync questions, remember:
- CDF → Tracks changes in Delta tables.
- Delta Sync → Synchronizes Delta table data into a search index.
- Standard endpoint → Requires CDF on the source Delta table.
- num_results → Controls the number of search results.
- query_type → Controls retrieval behavior, such as ANN, HYBRID, or FULL_TEXT where supported.
- 
Important exam rule: When a Delta Sync index on a standard endpoint fails to propagate incremental updates and the source table lacks CDF, the best answer is to enable Change Data Feed, not repeatedly rebuild the index.

## Unity Catalog file table vs. Unity Catalog Volume

### 4.1. Key Distinction

| Feature | File table | Volume |
|---|---|---|
| Stores data as | Table rows and columns | Files and directories |
| Typical content | Document content and metadata | PDF, DOCX, TXT, and other files |
| Access pattern | SQL / DataFrame | File paths |
| Knowledge Assistant source | Supported file-table source | Separate file-based source workflow |
| Change tracking | Streaming table or CDF | Different ingestion mechanisms |

### 4.2. Exam Tip
For Databricks Agent Bricks Knowledge Assistant questions, remember:
- File table → Document content (BINARY or STRING) plus required metadata structure.
- Streaming table → Supports continuously arriving data.
- Change Data Feed (CDF) → Tracks changes to Delta tables for incremental processing.
- Unity Catalog Volume → File-based storage, not a mandatory replacement for a file table.
- Precomputed embeddings → Not required for this managed Knowledge Assistant ingestion scenario.
Important exam rule: When a question mentions a Knowledge Assistant using a Unity Catalog file table with continuously arriving documents, look for streaming table or CDF support, together with the required content and metadata schema.

## Per-file size limit vs. total Volume size

### 5.1. Key Distinction

| Concept | Meaning |
|---|---|
| Per-file limit | Each individual document must meet the supported file-size requirement. |
| Total Volume size | Combined storage size of all documents in the Volume. |
| Skipped file | Its content is unavailable for indexing, retrieval, and citation. |
| Indexed file | Its content can potentially be retrieved and cited when relevant. |

A Unity Catalog Volume can contain many documents. An oversized document does not necessarily prevent other eligible documents from being indexed.

### 5.2. Exam Tip

For Databricks Agent Bricks Knowledge Assistant questions:
- Missing citations from specific large files → Investigate file-size limits and ingestion status.
- Smaller files work but larger files do not → Suspect oversized documents.
- PDF format → Not inherently unsupported.
- Unity Catalog Volume → Can contain multiple files; a per-file limit is different from a total Volume limit.
Important exam rule: If a question explicitly contrasts several 80 MB files with successfully indexed smaller documents and offers a 50 MB per-file ingestion limit, choose the oversized-file explanation.

## Context window vs. maximum output tokens vs. conversation memory

### 6.1. Key Distinction

| Concept | Purpose | Example |
|---|---|---|
| Context window | Limits the information available to the model during an inference | System instructions, conversation history, tool results |
| Maximum output tokens | Limits the number of tokens generated in a response | Generate up to 1,000 tokens |
| Conversation memory | Preserves important information across turns | Customer account details, active constraints |
| Context pruning | Removes unnecessary or outdated information | Discard yesterday's network status |
| Conversation summarization | Compresses previous interactions | Summarize 30 messages into a short state summary |

### 6.2. Exam Tip
For Databricks Agent Bricks and AI agent architecture questions, remember:
- Long conversation + forgotten constraints → Preserve persistent instructions and important state.
- Excessive token usage → Summarize and prune context.
- Stale tool results → Prefer current, relevant retrieval results.
- Increasing output tokens → Does not solve input context management.
- Switching models → Does not automatically fix poor context engineering.
  
Important exam rule: When a multi-turn agent becomes unreliable as conversation history grows, prioritize context management, summarization, pruning, and state preservation rather than simply increasing token limits.

## Structured document parsing vs. flattened elements vs. semantic chunks

### 7.1. Key Distinction

| Concept | Purpose | Typical representation |
|---|---|---|
| `ai_parse_document()` | Parse document content and structure | Structured VARIANT |
| Flattened elements | Analyze individual document components | One element per row |
| `ai_prep_search()` | Prepare context-aware chunks for search | Structured chunk output |
| Embedding model | Convert text chunks into vectors | Numerical vectors |
| Vector Search | Retrieve relevant indexed chunks | Search results |

![](assets/04-exam-tip/image-2.png)
### 7.2. Exam Tip

| Question keywords | Correct concept |
|---|---|
| Parse PDFs into structured elements | `ai_parse_document()` |
| Classify individual parsed text blocks | Flattened elements + `ai_classify()` |
| Extract fields from text blocks | `ai_extract()` |
| Generate semantic chunks from parsed documents | `ai_prep_search()` |
| Required input for `ai_prep_search()` | Complete parsed-document VARIANT |
| Convert chunks into vectors | Embedding model |
| Search indexed document chunks | Vector Search |


Important exam rule: When a question says that ai_prep_search() is receiving a single flattened text block and chunking behaves incorrectly, choose the full structured ai_parse_document() VARIANT rather than individual elements.


## Knowledge source count vs. document count vs. Volume count

### 8.1. Key Distinction

| Concept | Meaning |
|---|---|
| Knowledge source | A configured source of information attached to the assistant |
| Unity Catalog Volume | A governed location containing files and directories |
| Document count | Number of individual files within a source |
| Knowledge Assistant | Managed agent that answers questions using configured knowledge sources |

The important distinction is that the limit applies to configured knowledge sources, not individual PDF files.

For example, a single Unity Catalog Volume may contain hundreds or thousands of documents while representing one configured knowledge source.

Therefore, the agency does not necessarily need one assistant per document or one assistant per Volume.

## variant_explode() vs. explode() vs. posexplode()

### 9.1. Key Distinction



### 9.2. Exam Tip

Important exam rule: When the question specifically mentions a VARIANT array and asks for one row per element with pos, key, and value, choose variant_explode().

| Question keywords | Function or concept |
|---|---|
| VARIANT array into rows | `variant_explode()` |
| VARIANT object into rows | `variant_explode()` |
| Access nested VARIANT field | `:` |
| Convert VARIANT value to string | `::STRING` |
| Flatten SQL ARRAY | `explode()` |
| Flatten SQL ARRAY with positions | `posexplode()` |
| Preserve rows for empty typed arrays | `explode_outer()` |
| Parse JSON string | `from_json()` |
| Classify flattened text blocks | `ai_classify()` |

