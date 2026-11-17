# **Domain 2 — Data Preparation**

## **Lesson 2.4: Preparing and Persisting Retrieval Data in Delta Lake and Unity Catalog**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.4

Delta Lake & Unity Catalog

Suggested study time: 4–6 hours, including the SQL and PySpark implementation

## **1. Purpose and certification alignment**

In our previous lessons, we learned to:

- **2.1:** Parse source documents and preserve structure.
- **2.2:** Clean content while preserving business meaning.
- **2.3:** Divide documents into meaningful, token-aware retrieval chunks.

Now those chunks must become a reliable, governed, updatable data product.

The official 2026 Databricks exam guide explicitly tests the operations and sequence required to write chunked text into Delta Lake tables governed by Unity Catalog. The same domain covers source extraction, chunking, filtering, and retrieval evaluation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



This lesson focuses on the question:

**How do we turn prepared chunks into durable, traceable, incrementally maintained knowledge that an AI Search index and a RAG application can safely consume?**

We'll continue with our synthetic banking knowledge assistant, which retrieves mortgage policies and associated requirements.

The central principle is:

**The Delta table is the governed source of retrieval knowledge; the search index is a synchronized serving representation, not the authoritative source of truth.**

## **2. Learning objectives**

By the end of this lesson, you should understand:

1. Delta Lake's transaction log, ACID guarantees, and table operations.
2. Unity Catalog's namespaces, permissions, volumes, tables, and lineage.
3. Retrieval-ready schemas, stable identifiers, source metadata, and temporal validity.
4. How to write chunked records using PySpark and SQL.
5. Why `MERGE` is useful for idempotent incremental updates.
6. How Change Data Feed (CDF) represents inserts, updates, and deletes.
7. How AI Search Delta Sync indexes follow governed source-table changes.
8. How to handle re-chunking, policy supersession, file deletion, and stale indexes.
9. How to manage data access, provenance, cost, and reliability.
10. How to recognize correct data-preparation operations in exam scenarios.

No knowledge checks.

# **Part I — Delta Lake from First Principles**

## **3. Why not simply store chunks in a JSON file?**

Suppose our pipeline produces 50,000 policy chunks.

We could write them to a JSON file and load that file into a vector database.

But what happens when:

- An updated policy replaces an older version?
- A chunk is deleted?
- Several pipeline jobs update the corpus?
- The ingestion process fails halfway through?
- We need to identify which source version generated an answer?
- We need to rebuild the search index?

A flat file offers no built-in solution to all these concerns.

A production retrieval corpus benefits from transactional storage.

That is where Delta Lake fits.

## **4. What is Delta Lake?**

Delta Lake is a table storage format that combines data files with a transaction log.

In simplified terms:

\\[ \text{Delta Table} = \text{Data Files} + \text{Transaction Log} \\]

The data is stored in columnar files, commonly Parquet.

The Delta transaction log records which files constitute each committed table version and the operations applied to the table.

Conceptual Delta table

**Policy Chunks**

Logical table queried through SQL and Spark

**Data files**

part-0001.parquet

part-0002.parquet

part-0003.parquet

**Transaction log**

Commit versions

File additions/removals

Table metadata

The transaction log defines the committed state of the table.

### **4.1 ACID properties**

| Property    | Meaning in retrieval-data preparation                           |
| ----------- | --------------------------------------------------------------- |
| Atomicity   | A transaction is committed or not committed as a unit           |
| Consistency | Committed updates follow the relevant transactional rules       |
| Isolation   | Concurrent operations observe supported consistent table states |
| Durability  | Committed changes persist in storage                            |

Consider an ingestion job replacing 500 chunks from a revised policy.

A transactional operation avoids exposing a partially committed table update as the final state.

However, ACID guarantees do not automatically verify that every chunk is factually correct. Business-quality validation remains our responsibility.

### **4.2 Delta tables versus AI Search indexes**

| Delta table                             | AI Search index                                 |
| --------------------------------------- | ----------------------------------------------- |
| Governed system of record for chunks    | Search-serving representation                   |
| Supports SQL transformations            | Supports semantic and lexical retrieval         |
| Stores source and business metadata     | Stores configured searchable fields             |
| Supports transactional updates          | Synchronizes from an upstream source            |
| Maintains data history within retention | Follows index-specific synchronization behavior |
| Used to reconstruct retrieval data      | Used to retrieve evidence efficiently           |

Delta Lake is not itself an embedding model.

AI Search is not a substitute for source-document governance.

## **5. Transaction versions and time travel**

Every committed Delta transaction advances the table version.

Conceptually:

```
Version 10 — Original policy chunks
Version 11 — Additional document inserted
Version 12 — Policy chunks updated
Version 13 — Retired chunks removed
```

We can inspect the table's history:

```
DESCRIBE HISTORY banking.prepared.policy_chunks;
```

And, while required historical files and logs remain available, query a previous table version:

```
SELECT *
FROM banking.prepared.policy_chunks
VERSION AS OF 11;
```

### **Important distinction: Two kinds of versioning**

**Delta table version** identifies a transactional snapshot.

**Policy document version** identifies a business-approved revision.

These are not interchangeable.

For example:

```
Delta table version: 178
Document version: 3
Chunking revision: recursive-v2
```

All three may be relevant to reproducing an answer.

### **Time-travel retention**

Do not assume old Delta versions remain available indefinitely.

Historical queries depend on retention policies and availability of required data files and transaction logs.

Business-required historical policies should be preserved as governed records, not solely through Delta time travel.

# **Part II — Unity Catalog Architecture**

## **6. Unity Catalog's three-level namespace**

Unity Catalog organizes governed objects using:

```
catalog.schema.object
```

For example:

```
banking.prepared.policy_chunks
```

Here:

- `banking` is the catalog.
- `prepared` is the schema.
- `policy_chunks` is the table.

This namespace also applies to supported volumes and other governed assets.

### **Suggested banking organization**

```
banking
├── raw
│   ├── policy_files            (Volume)
│   └── document_manifest      (Delta table)
│
├── prepared
│   ├── parsed_documents       (Delta table)
│   ├── cleaned_elements       (Delta table)
│   ├── policy_sections        (Delta table)
│   └── policy_chunks          (Delta table)
│
├── serving
│   ├── active_policy_chunks   (Delta table)
│   └── policy_search_index    (AI Search index)
│
└── governance
    └── policy_version_history (Delta table)
```

This is an illustrative design, not a required Databricks folder structure.

### **Why separate&#x20;**`prepared`**&#x20;and&#x20;**`serving`**?**

The prepared layer preserves approved and historical knowledge records needed for reprocessing and audit.

The serving layer contains the specifically selected data that the online assistant should search.

That separation can make policy-version changes and retrieval eligibility easier to control.

However, it introduces another synchronization responsibility. Simpler projects can start with fewer layers.

## **7. Unity Catalog tables versus volumes**

**Volume**

Stores governed files such as PDFs, DOCX files, images, and other non-tabular artifacts.

`/Volumes/banking/raw/policy_files/`

**Table**

Stores queryable structured records such as parsed elements, chunks, and source metadata.

`banking.prepared.policy_chunks`

Use a volume to preserve the original policy PDF.

Use a Delta table to store the passages extracted from that PDF.

Do not confuse a volume file path with a table name.

## **8. Unity Catalog permissions**

Data access commonly requires privileges at multiple levels:

1. `USE CATALOG` on the catalog.
2. `USE SCHEMA` on the schema.
3. The relevant privilege on the object.

For example, reading a table requires `SELECT`; modifying its data requires appropriate write privileges such as `MODIFY`.

For volumes, reading files requires `READ VOLUME`.

The current Unity Catalog documentation confirms this model and recommends granting creation privileges at the narrowest suitable scope.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Example: Grant access to an ingestion service**

Assume the administrator has created a trusted service principal named `policy_ingestion_service`.

```
GRANT USE CATALOG
ON CATALOG banking
TO `policy_ingestion_service`;

GRANT USE SCHEMA
ON SCHEMA banking
TO `policy_ingestion_service`;
```

Those grants alone are insufficient because the relevant data objects sit inside individual schemas.

A typical deployment would grant access to the actual `raw` and `prepared` schemas:

```
GRANT USE SCHEMA
ON SCHEMA banking.raw
TO `policy_ingestion_service`;

GRANT USE SCHEMA
ON SCHEMA banking.prepared
TO `policy_ingestion_service`;

GRANT READ VOLUME
ON VOLUME banking.raw.policy_files
TO `policy_ingestion_service`;

GRANT SELECT, MODIFY
ON TABLE banking.prepared.policy_chunks
TO `policy_ingestion_service`;
```

This example assumes the objects already exist and the grantor has authority to issue these statements.

Creating the table additionally requires the relevant `CREATE TABLE` privilege if the service is responsible for creating it.

### **Why separation of identities matters**

The ingestion service requires permission to read original documents and write prepared records.

A RAG serving application may need only read access to selected retrieval assets.

It generally should not be able to change policy source records.

**An application that answers policy questions should not automatically receive permission to edit the policy corpus.**

# **Part III — Designing Retrieval-Ready Delta Tables**

## **9. From document to durable retrieval record**

A chunk is no longer just a string after it enters a production data pipeline.

It becomes a record with content, ownership, source identity, version information, and lifecycle state.

For example:

```
{
  "chunk_id": "c18f...",
  "document_id": "HOME-LOAN-POLICY",
  "document_version": 3,
  "section_id": "4.2",
  "chunk_index": 0,
  "chunk_text": "The maximum tenure is 25 years.",
  "chunk_to_embed": "Home Loan Policy. Section 4.2 — Loan Tenure. The maximum tenure is 25 years.",
  "source_uri": "policy://HOME-LOAN-POLICY/v3",
  "approval_status": "APPROVED",
  "effective_from": "2026-01-01",
  "effective_to": null,
  "classification": "INTERNAL"
}
```

All policy values and identifiers here are synthetic.

### **9.1 Five categories of chunk fields**

| Category   | Fields                                    | Purpose                           |
| ---------- | ----------------------------------------- | --------------------------------- |
| Identity   | Chunk ID, document ID, revision           | Identify a specific record        |
| Content    | Original passage, embedding text          | Provide search and evidence       |
| Structure  | Section, position, parent, page           | Restore document context          |
| Governance | Classification, approval, effective dates | Interpret authority and scope     |
| Processing | Parser/chunking revision, hash, timestamp | Reproduce the data transformation |

A high-quality schema must support more than today's search query. It should also support policy updates, incident investigation, and controlled index rebuilding.

## **10. Stable IDs versus content hashes**

Identifiers are deceptively important.

Suppose we create chunk IDs from a document's position:

```
HOME-POLICY-3-SECTION4-CHUNK0
```

This works until the chunking algorithm changes.

Adding a paragraph near the beginning may shift every subsequent chunk position.

Alternatively, we might use a hash of the chunk text:

```
SHA256(chunk_text)
```

But identical text in two policy versions would then receive the same ID despite having different sources or authority.

### **Better approach**

Define the identity according to what must be distinguished.

For example:

\\[ \text{Chunk ID}= H(\text{document ID},\text{source revision}, \text{chunking revision},\text{section ID},\text{position}) \\]

Where \\(H\\) is a cryptographic hash function.

```
import hashlibdef make_chunk_id(    document_id: str,    source_revision: str,    chunking_revision: str,    section_id: str,    chunk_index: int) -> str:    parts = [        document_id,        source_revision,        chunking_revision,        section_id,        str(chunk_index)    ]    canonical = "|".join(        f"{len(x)}:{x}" for x in parts    )    return hashlib.sha256(        canonical.encode("utf-8")    ).hexdigest()
```

The length prefixes avoid ambiguities from separator characters appearing inside source fields.

### **Identity design principles**

- Use a persistent logical document ID.
- Use an immutable source revision or content hash.
- Record the chunking configuration revision.
- Keep ID generation deterministic across retries.
- Ensure one source row per indexed chunk ID.
- Avoid reusing IDs for logically different chunks.

### **What about corrections?**

If the source changes, the source revision should change.

If the chunking algorithm changes, the chunking revision should change.

This typically creates new chunk IDs.

The old IDs must then be retired from the active search source, or the index may retain obsolete passages.

## **11. Design the historical chunk table**

For our banking assistant, we'll preserve multiple source versions in a prepared table.

Assume the `banking` catalog and `prepared` schema already exist.

```

CREATE TABLE IF NOT EXISTS
banking.prepared.policy_chunks (
    chunk_id STRING NOT NULL,
    document_id STRING NOT NULL,
    document_version INT,
    source_revision STRING NOT NULL,
    chunking_revision STRING NOT NULL,

    section_id STRING,
    section_title STRING,
    chunk_index INT,

    chunk_text STRING,
    chunk_to_embed STRING,
    parent_id STRING,
    page_refs ARRAY<INT>,

    source_uri STRING,
    approval_status STRING,
    effective_from DATE,
    effective_to DATE,
    classification STRING,

    content_sha256 STRING,
    processed_at TIMESTAMP
)
USING DELTA
TBLPROPERTIES (
    'delta.enableChangeDataFeed' = 'true'
);

```

This is a schema for historical/prepared records. It intentionally includes fields that may not all belong in the online search index.

The `NOT NULL` declarations ensure that selected fields cannot be null. They do not enforce uniqueness of `chunk_id`.

The CDF property enables the legacy, explicitly configured change-feed mechanism. We will compare it with the newer automatic mechanism in Part VI.

### **11.1 Why keep both source and embedding text?**

`chunk_text` is the source-grounded passage.

`chunk_to_embed` may include additional section titles, source context, or retrieval-oriented enrichment.

Separating them improves provenance.

### **11.2 Why keep&#x20;**`content_sha256`**?**

It lets us distinguish changed text from metadata-only updates.

For example, changing `classification` may require re-evaluating access without changing the embedding text.

Changing `chunk_to_embed` may require recomputing the embedding.

The pipeline should distinguish these cases instead of unnecessarily regenerating every vector.

### **11.3 Why keep&#x20;**`parent_id`**&#x20;and&#x20;**`page_refs`**?**

Parent-child retrieval may use `parent_id` to restore surrounding context.

Page references help the application create verifiable citations.

These fields must be generated from the source parser and chunking process rather than invented later by the language model.

## **12. Historical records versus active retrieval records**

The system may need to preserve policy v2 even after v3 becomes current.

But an assistant answering today's policy question should not automatically retrieve both.

One practical design uses two tables:

**Historical prepared table**

All retained governed versions, including superseded policies

**Eligibility and version-selection process**

Approval · Effective date · Product scope · Classification

**Active serving table**

Only the records eligible for the intended search scope

**AI Search Delta Sync index**

This adds work, but it separates retention requirements from online retrieval requirements.

### **Trade-off**

A single version-rich index can support historical queries using filters.

Separate active and historical indexes may create clearer boundaries and simpler current-policy retrieval.

Neither strategy is always superior.

Choose according to authorization, corpus size, historical-query requirements, and operational complexity.

# **Part IV — Business Time and Policy Validity**

## **13. Effective dates are not ingestion dates**

Consider this fictional sequence:

| Date             | Event                          |
| ---------------- | ------------------------------ |
| October 20, 2026 | Policy v4 is approved          |
| October 23, 2026 | File is uploaded               |
| November 1, 2026 | Policy v4 becomes effective    |
| November 3, 2026 | Search index finishes updating |

These represent different facts.

- **Approval date:** When a permitted authority approved the document.
- **Ingestion date:** When the pipeline received it.
- **Effective date:** When the rule becomes applicable.
- **Index synchronization date:** When the serving index reflects it.

An application should not assume that a newly ingested document is immediately effective.

### **Temporal correctness**

A source is eligible for a question at date \\(t\\) only when the applicable business rules say it is.

A common effective-interval convention is:

\\[ \text{effective\\\_from}\le t<\text{effective\\\_to} \\]

with a null end representing an open-ended interval.

### **SQL**

```
SELECT
    document_id,
    document_version,
    section_id,
    chunk_text
FROM banking.prepared.policy_chunks
WHERE approval_status = 'APPROVED'
  AND effective_from <= DATE '2026-11-16'
  AND (
      effective_to IS NULL
      OR effective_to > DATE '2026-11-16'
  );
```

This is a useful filter, but real policy lifecycle models may need separate approval history and supersession history.

For historical queries, a current `SUPERSEDED` status does not necessarily mean a source was invalid on the historical date.

### **Design recommendation**

Use explicit policy-version history or temporal relationships if your application must answer legally meaningful historical questions.

Do not rely on the latest file timestamp.

## **14. Avoid overlapping authoritative versions**

Suppose the active policy metadata contains:

| Version | Effective from   | Effective to     |
| ------- | ---------------- | ---------------- |
| v3      | January 1, 2026  | December 1, 2026 |
| v4      | November 1, 2026 | Open-ended       |

The intervals overlap during November 2026.

If the two versions contain conflicting rules, the RAG system may retrieve both.

An approval-status filter does not resolve the conflict.

### **Required business validation**

For a particular policy, product scope, and effective date, confirm which approved version is authoritative.

If overlaps are prohibited by the organization's rules, reject conflicting metadata before publishing the serving table.

### **Example validation query**

```
SELECT
    a.document_id,
    a.document_version AS version_a,
    b.document_version AS version_b
FROM banking.governance.policy_version_history a
JOIN banking.governance.policy_version_history b
  ON a.document_id = b.document_id
 AND a.document_version < b.document_version
 AND a.effective_from <
       COALESCE(b.effective_to, DATE '9999-12-31')
 AND b.effective_from <
       COALESCE(a.effective_to, DATE '9999-12-31')
WHERE a.approval_status = 'APPROVED'
  AND b.approval_status = 'APPROVED';
```

This is a simplified overlap detector. Actual implementations should also account for product scope, jurisdiction, explicit precedence, and whether historical approval statuses are valid for the relevant periods.

**Temporal validity is a data-quality requirement, not an LLM reasoning task.**

# **Part V — Writing and Updating Chunks**

## **15. Initial ingestion into Delta Lake**

Suppose the chunking pipeline from Lesson 2.3 produces a Spark DataFrame called `chunks_df`.

The typical initial sequence is:

1. Validate source metadata.
2. Check required fields.
3. Confirm unique chunk IDs.
4. Check token limits and content quality.
5. Persist to a governed Delta table.
6. Verify the written data.

### **Example validation**

```
from pyspark.sql import functions as Frequired_fields = [    "chunk_id",    "document_id",    "source_revision",    "chunk_to_embed"]invalid_rows = chunks_df.filter(    " OR ".join(        f"{name} IS NULL" for name in required_fields    ))if invalid_rows.limit(1).count() > 0:    raise ValueError(        "Required chunk fields are missing"    )
```

This detects null values in selected fields.

It does not establish that the fields contain meaningful values.

For example, an empty string is non-null.

Add explicit empty-content and metadata checks where needed.

### **Detect duplicate IDs**

```
duplicate_ids = (    chunks_df    .groupBy("chunk_id")    .count()    .filter(F.col("count") > 1))if duplicate_ids.limit(1).count() > 0:    raise ValueError(        "Duplicate chunk identifiers detected"    )
```

Uniqueness matters because a Delta Sync index identifies source records through its configured primary-key column.

### **Initial append**

```
(    chunks_df.write    .format("delta")    .mode("append")    .saveAsTable(        "banking.prepared.policy_chunks"    ))
```

This is appropriate only if the DataFrame matches the target schema and the write is intended to append new, nonduplicate rows.

A plain append is **not inherently idempotent**. Running the same batch twice can create duplicates.

For recurring ingestion, use a deterministic key and an upsert process.

## **16. What is an upsert?**

An upsert combines two possible actions:

- If a matching record exists, update it.
- If no matching record exists, insert it.

Databricks Delta Lake supports `MERGE INTO` for this purpose. It can also express conditional deletions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example**

Imagine we receive these chunks:

| chunk_id | source_revision | text                        |
| -------- | --------------- | --------------------------- |
| A        | v3              | Maximum tenure is 25 years  |
| B        | v3              | Exceptions require approval |

The next batch contains:

| chunk_id | source_revision | text                                       |
| -------- | --------------- | ------------------------------------------ |
| A        | v3              | Maximum tenure is 25 years                 |
| B        | v3              | Exceptions require written authorization   |
| C        | v3              | Required documents are listed in section 5 |

We want:

- A unchanged.
- B updated.
- C inserted.

`MERGE` can express this without replacing the entire table.

## **17. SQL&#x20;**`MERGE INTO`

Suppose an ingestion job has produced a staging table:

```
banking.prepared.staged_policy_chunks
```

And the target exists:

```
banking.prepared.policy_chunks
```

The following query demonstrates insert/update semantics for selected fields.

```

MERGE INTO banking.prepared.policy_chunks AS target
USING banking.prepared.staged_policy_chunks AS source
ON target.chunk_id = source.chunk_id

WHEN MATCHED
  AND target.content_sha256 <> source.content_sha256
THEN UPDATE SET
    target.chunk_text = source.chunk_text,
    target.chunk_to_embed = source.chunk_to_embed,
    target.content_sha256 = source.content_sha256,
    target.processed_at = current_timestamp()

WHEN NOT MATCHED
THEN INSERT (
    chunk_id,
    document_id,
    document_version,
    source_revision,
    chunking_revision,
    section_id,
    section_title,
    chunk_index,
    chunk_text,
    chunk_to_embed,
    parent_id,
    page_refs,
    source_uri,
    approval_status,
    effective_from,
    effective_to,
    classification,
    content_sha256,
    processed_at
)
VALUES (
    source.chunk_id,
    source.document_id,
    source.document_version,
    source.source_revision,
    source.chunking_revision,
    source.section_id,
    source.section_title,
    source.chunk_index,
    source.chunk_text,
    source.chunk_to_embed,
    source.parent_id,
    source.page_refs,
    source.source_uri,
    source.approval_status,
    source.effective_from,
    source.effective_to,
    source.classification,
    source.content_sha256,
    current_timestamp()
);

```

### **Important limitation**

This example only updates content when the hash changes.

It does not update metadata-only changes.

If `approval_status`, `effective_to`, or `classification` changes while text remains the same, this query would not propagate those updates.

A production merge must compare all fields whose changes matter to downstream behavior, or use a validated record fingerprint covering those fields.

### **Metadata-aware update**

For simpler maintenance, a full-field update can be acceptable:

```
MERGE INTO banking.prepared.policy_chunks t
USING banking.prepared.staged_policy_chunks s
ON t.chunk_id = s.chunk_id

WHEN MATCHED THEN UPDATE SET
  t.chunk_text = s.chunk_text,
  t.chunk_to_embed = s.chunk_to_embed,
  t.approval_status = s.approval_status,
  t.effective_from = s.effective_from,
  t.effective_to = s.effective_to,
  t.classification = s.classification,
  t.content_sha256 = s.content_sha256,
  t.processed_at = s.processed_at

WHEN NOT MATCHED THEN INSERT *;
```

This version assumes staging and target schemas are compatible.

It may rewrite unchanged records and produce unnecessary downstream change processing. Use a record comparison when incremental efficiency matters.

### **Key requirement: One source row per target key**

A `MERGE` can fail or behave ambiguously when multiple source rows attempt to update the same target record.

Deduplicate and validate your staging batch before merging.

Databricks documents duplicate-match constraints and version-dependent matching behavior for `MERGE`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **18. PySpark Delta&#x20;**`MERGE`

The Python Delta API offers equivalent functionality.

```
from delta.tables import DeltaTabletarget = DeltaTable.forName(    spark,    "banking.prepared.policy_chunks")(    target.alias("t")    .merge(        chunks_df.alias("s"),        "t.chunk_id = s.chunk_id"    )    .whenMatchedUpdate(        set={            "chunk_text": "s.chunk_text",            "chunk_to_embed": "s.chunk_to_embed",            "source_uri": "s.source_uri",            "approval_status": "s.approval_status",            "effective_from": "s.effective_from",            "effective_to": "s.effective_to",            "classification": "s.classification",            "content_sha256": "s.content_sha256",            "processed_at": "current_timestamp()"        }    )    .whenNotMatchedInsertAll()    .execute())
```

This is an environment-dependent example. `chunks_df` must contain compatible fields and satisfy the target table's required columns.

This implementation updates matched rows unconditionally.

For an efficient production pipeline, use a meaningful `whenMatchedUpdate` condition to avoid rewriting unchanged records.

### **Why&#x20;**`MERGE`**&#x20;matters for GenAI**

Re-running an ingestion batch should not produce multiple copies of the same chunk.

Idempotent upserts help preserve retrieval correctness.

Otherwise, duplicate passages can inflate the index and dominate top search results.

## **19. Re-chunking introduces deletion requirements**

Suppose an old version of the chunking algorithm produced four chunks:

```
A
B
C
D
```

A revised structure-aware chunker produces three:

```
E
F
G
```

If we merely insert E, F, and G, the resulting active source may contain:

```
A B C D E F G
```

Now the old and new segmentation coexist.

A RAG search might retrieve duplicate or conflicting passages.

### **Correct lifecycle**

For the affected document revision:

1. Produce and validate the complete new chunk set.
2. Identify which previous chunks belong to the superseded chunking revision.
3. Insert the new chunks.
4. Retire or remove old active chunks.
5. Synchronize the search index.
6. Verify obsolete chunks are no longer returned.

For historical prepared storage, old chunk records may remain available.

For an active search-serving table, retired chunks should generally be removed from the active source.

### **Avoid global deletion**

Do not delete every target row missing from one incremental batch.

If today's batch contains only one revised document, every other document will be absent from that batch.

A global `WHEN NOT MATCHED BY SOURCE THEN DELETE` could remove the entire rest of the corpus.

## **20. Safe document-scoped replacement**

For a complete replacement of one logical document in an active source, the intended semantics are:

```
Replace all active chunks for document X
while leaving documents Y and Z unchanged.
```

A bounded `MERGE` can accomplish this.

For example, assume the staging table contains the complete new chunk set for `HOME-LOAN-POLICY`.

```

MERGE INTO banking.serving.active_policy_chunks t
USING (
  SELECT *
  FROM banking.prepared.staged_active_chunks
  WHERE document_id = 'HOME-LOAN-POLICY'
) s
ON t.chunk_id = s.chunk_id

WHEN MATCHED THEN UPDATE SET *

WHEN NOT MATCHED THEN INSERT *

WHEN NOT MATCHED BY SOURCE
  AND t.document_id = 'HOME-LOAN-POLICY'
THEN DELETE;

```

The staging table must contain the full intended replacement set for that document, not a partial change batch.

The target and source schemas must be compatible with `UPDATE SET *` and `INSERT *`.

The document ID is illustrative. Parameterize such operations in production code instead of embedding untrusted values directly into SQL.

Databricks supports the `WHEN NOT MATCHED BY SOURCE` clause and recommends restricting its scope to avoid unexpectedly rewriting or deleting unrelated data.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Critical edge case**

If a document has been withdrawn and its new chunk set is empty, a pipeline must still issue an explicit retirement/deletion operation.

An inner join or filtered staging table that silently drops the document can leave obsolete chunks active.

# **Part VI — Change Data Feed and Incremental Ingestion**

## **21. What is Change Data Feed?**

Change Data Feed, or **CDF**, exposes row-level changes made to a table.

Instead of repeatedly reading an entire Delta table, a downstream consumer can process the changes between table versions.

For example:

```
Version 10: Insert chunk A
Version 11: Update chunk B
Version 12: Delete chunk C
```

CDF can tell a consumer which records were inserted, updated, or deleted.

This is useful for:

- Incremental ETL.
- Downstream synchronization.
- Replication.
- Change processing.
- Auditing and diagnosis.

Databricks' October 2026 documentation distinguishes automatic CDF from the older explicitly enabled CDF mechanism. Both can be read through the same supported APIs.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **22. Automatic versus legacy CDF**

| Feature            | Automatic CDF                                       | Legacy CDF                              |
| ------------------ | --------------------------------------------------- | --------------------------------------- |
| How enabled        | Supported tables with required row lineage/tracking | Explicit table property                 |
| Availability       | Runtime 19+ and eligible table configuration        | Supported Delta runtimes                |
| Change computation | Computed during reads                               | Recorded as part of writes where needed |
| Read interface     | `table_changes`, `readChangeFeed`                   | Same APIs                               |

Automatic CDF requires suitable row tracking or row-lineage support; it is not enabled merely by registering an arbitrary table in Unity Catalog.

For the broadest compatibility across older Delta workloads, many examples still use:

```
ALTER TABLE banking.prepared.policy_chunks
SET TBLPROPERTIES (
  'delta.enableChangeDataFeed' = 'true'
);
```

Do not enable legacy CDF alongside automatic CDF on the same table.

The current docs recommend migration to automatic CDF where supported.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Exam relevance**

If an exam scenario asks how downstream processes can detect row-level changes instead of repeatedly rebuilding all data, think of **Change Data Feed**.

But the current platform distinction matters for real implementation.

## **23. CDF event types**

CDF includes metadata describing the operation.

| `_change_type`     | Meaning                     |
| ------------------ | --------------------------- |
| `insert`           | New row inserted            |
| `update_preimage`  | Row values before an update |
| `update_postimage` | Row values after an update  |
| `delete`           | Row deleted                 |

It also includes metadata such as:

- `_commit_version`
- `_commit_timestamp`

These fields are documented for both automatic and legacy change-feed reads.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example**

Suppose chunk B changes from:

```
Exceptions require approval.
```

to:

```
Exceptions require written authorization.
```

CDF may contain an update preimage and postimage.

Illustrative CDF events

| Type               | Chunk | Text                                     |
| ------------------ | ----- | ---------------------------------------- |
| `update_preimage`  | B     | Exceptions require approval              |
| `update_postimage` | B     | Exceptions require written authorization |

For a downstream current-state replica, the postimage represents the new row value.

A delete event indicates the row should be removed from the corresponding downstream state.

However, a consumer must still apply events in a correct, deterministic manner.

## **24. Read CDF using Databricks SQL**

Example:

```

SELECT
    chunk_id,
    document_id,
    chunk_text,
    _change_type,
    _commit_version,
    _commit_timestamp
FROM table_changes(
    'banking.prepared.policy_chunks',
    10,
    15
)
ORDER BY
    _commit_version,
    chunk_id;

```

This assumes CDF is available for the requested version range.

The numbers 10 and 15 are hypothetical table versions.

### **Important constraints**

CDF is not an infinite historical archive.

Change records are subject to retention and version availability.

If a consumer falls behind the retained history, it may need a controlled full refresh or another recovery strategy.

A CDF-based consumer should track its last successfully processed commit version.

It should advance that checkpoint only after downstream processing has completed successfully.

## **25. Read CDF with PySpark**

```
changes = (    spark.read    .option("readChangeFeed", "true")    .option("startingVersion", 10)    .option("endingVersion", 15)    .table("banking.prepared.policy_chunks"))changes.select(    "chunk_id",    "_change_type",    "_commit_version",    "_commit_timestamp").show(truncate=False)
```

This is a batch read of an illustrative version range.

A streaming read uses:

```
changes_stream = (    spark.readStream    .option("readChangeFeed", "true")    .table("banking.prepared.policy_chunks"))
```

A complete streaming consumer also needs an output sink, checkpoint location, failure handling, and appropriate starting behavior.

Databricks recommends Structured Streaming with CDF for automatically tracking incremental source progress.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **CDF versus a watermark**

A timestamp watermark such as `updated_at` can be useful for incremental processing.

But it is not automatically equivalent to CDF.

For example, a physical delete may produce no updated row to read through a simple `updated_at > last_timestamp` query.

CDF captures delete events within its supported change history.

## **26. Incremental ingestion end to end**

Consider an hourly banking-policy pipeline.

**Discover source changes**

New, revised, withdrawn or reclassified documents

**Determine affected documents**

Compare source revisions and metadata

**Parse and clean changed sources**

Reuse existing outputs where valid

**Generate new chunks**

Stable IDs and versioned configuration

**Validate complete replacement sets**

No duplicates, invalid metadata or missing required content

**MERGE into prepared data**

Transactional insert/update/retirement

**Publish active serving state**

Only eligible, approved chunks

**Synchronize AI Search**

Triggered or continuous mode

**Run post-sync checks**

Verify new content and obsolete-content removal

The crucial point is that **incremental processing must handle both positive changes and removals**.

A pipeline that appends new content but never retires old content is not a correct current-policy retrieval pipeline.

# **Part VII — AI Search Delta Sync Indexes**

## **27. What is a Delta Sync index?**

A Delta Sync index is an AI Search index that tracks a configured upstream table or supported managed source.

It uses a source primary-key column to identify records.

As the source changes, the index updates according to its synchronization configuration.

Databricks currently supports Delta Sync indexes with Databricks-managed embeddings or precomputed embeddings. Direct Vector Access indexes use a different update model in which the application manages indexed records explicitly.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Architecture**

**Delta serving table**

Chunk IDs · Text · Metadata · Current eligible records

**Delta Sync**

Track source changes and synchronize index state

**AI Search index**

Searchable embeddings, configured text and metadata

**RAG retriever**

Filtered ANN, hybrid or supported full-text search

### **Why is the source primary key important?**

Suppose chunk `A` changes.

The sync system needs to identify which indexed record should be updated.

Without a reliable key, it cannot safely distinguish an update from a new document.

For our design:

```
Primary key = chunk_id
```

The application must guarantee uniqueness and stable identity in its source data.

## **28. Standard versus storage-optimized endpoints**

Databricks currently distinguishes standard AI Search endpoints and storage-optimized endpoints.

The differences matter for synchronization architecture.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



| Dimension              | Standard endpoint                                      | Storage-optimized endpoint                         |
| ---------------------- | ------------------------------------------------------ | -------------------------------------------------- |
| Triggered sync         | Supported                                              | Supported                                          |
| Continuous sync        | Supported                                              | Not supported                                      |
| Source change handling | Incremental sync using CDF                             | Sync may partially rebuild index structures        |
| Embedding reuse        | Depends on changes and configuration                   | Unchanged generated embeddings can be reused       |
| Appropriate use        | Frequent updates and low-latency synchronization needs | Workloads suited to triggered bulk synchronization |

For standard endpoints, the source must provide an appropriate change feed. Supported row-tracking configurations can provide this automatically.

Storage-optimized endpoints support Triggered sync rather than Continuous sync.

### **Important architectural consequence**

Do not assume every Delta Sync index provides immediate visibility of source changes.

The actual freshness behavior depends on:

- Endpoint type.
- Sync mode.
- Sync schedule.
- Source update timing.
- Index-processing duration.

## **29. Triggered versus Continuous sync**

### **Triggered**

The index updates when a sync is initiated.

Good fit:

- Scheduled policy publication.
- Batch ingestion.
- Controlled releases.
- Moderate freshness requirements.

### **Continuous**

The index automatically tracks source changes.

Good fit:

- Frequent source updates.
- Low-latency synchronization requirements.
- Workloads where continuous maintenance cost is justified.

**Triggered sync**

Source changes → scheduled or manually initiated sync → refreshed index

**Continuous sync**

Source changes → ongoing synchronization process → updated index

Continuous synchronization is not a guarantee of zero lag or immediate query visibility.

### **Banking recommendation**

If policies are published through a controlled release workflow, Triggered sync may be sufficient and operationally simpler.

If knowledge changes frequently and the business requires short freshness delays, Continuous sync may be appropriate where supported.

Choose based on measured freshness requirements and operating cost.

## **30. Create a Delta Sync index**

First install the current SDK in an appropriate Databricks notebook:

```
%pip install databricks-ai-search
```

Then:

```
import osfrom databricks.ai_search.client import AISearchClientclient = AISearchClient()index = client.create_delta_sync_index(    endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],    source_table_name=(        "banking.serving.active_policy_chunks"    ),    index_name=(        "banking.serving.policy_search_index"    ),    pipeline_type="TRIGGERED",    primary_key="chunk_id",    embedding_source_column="chunk_to_embed",    embedding_model_endpoint_name=(        os.environ["EMBEDDING_ENDPOINT"]    ),    columns_to_sync=[        "chunk_to_retrieve",        "document_id",        "document_version",        "section_id",        "source_uri",        "classification",        "effective_from",        "effective_to"    ])
```

This follows the documented SDK pattern for an index with Databricks-managed embeddings.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Preconditions**

The code assumes:

- The source table exists.
- The endpoint exists and is compatible.
- The embedding model endpoint is supported.
- The index name is available.
- The calling principal has the required privileges.
- The source table satisfies index prerequisites.

The endpoint is assumed to be a standard endpoint with Triggered sync.

### **Why select columns?**

Only synchronized/indexed columns can be returned in search results or used for supported filters.

Do not blindly sync every source column.

If a table includes sensitive metadata not required by the retriever, excluding it from the search index helps reduce unnecessary exposure and duplication.

## **31. Synchronize the index**

For a Triggered index:

```
index.sync()
```

This initiates synchronization.

It does not by itself establish that the index has finished processing or that the new content is queryable.

The application or deployment workflow should inspect index status and verify successful completion before declaring publication complete.

### **Important release sequence**

```
Validate source data
       ↓
Commit Delta changes
       ↓
Start index synchronization
       ↓
Wait for confirmed index readiness
       ↓
Run retrieval smoke tests
       ↓
Publish new application/search configuration
```

In a controlled policy release, the last verification steps help prevent an assistant from serving partially updated or stale knowledge.

# **Part VIII — Source Updates, Deletions, and Freshness**

## **32. What happens when a policy changes?**

Suppose our synthetic Home Loan Policy changes from version 3 to version 4.

Illustrative policy revision

Version 3 — Superseded

**Maximum tenure: 25 years**

Applicable before the new effective date

Version 4 — Current

**Maximum tenure: 20 years**

Applicable from the new effective date

Fictional banking policy used solely to explain the data lifecycle.

The ingestion system should:

1. Preserve version 3 as historical source evidence.
2. Record version 4 and its effective date.
3. Produce the new chunks.
4. Update the active serving table.
5. Remove version 3 chunks from the current-policy serving scope.
6. Synchronize AI Search.
7. Verify the current-policy query returns version 4.
8. Verify historical queries still have access to version 3 through an appropriate historical path.

### **Why a table update alone is insufficient**

A Delta transaction commits a source-table change.

The search index may still contain its previous synchronized state until synchronization catches up.

This distinction creates a freshness interval.

## **33. Three deletion scenarios**

Deletion semantics are particularly important in RAG.

| Scenario                                                | Correct business interpretation                                                                            |
| ------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------- |
| Document superseded                                     | Preserve historical source if required; exclude from current search                                        |
| Source document withdrawn                               | Remove from eligible retrieval and follow retention rules                                                  |
| Document must be erased under an applicable requirement | Coordinate removal across source storage, tables, indexes, caches, backups and relevant retention controls |

These are not the same operation.

### **33.1 Soft retirement**

A prepared record may remain with:

```
approval_status = SUPERSEDED
```

But the active serving table no longer includes it.

This supports historical audit while preventing current retrieval.

### **33.2 Physical deletion**

A record is removed from the relevant Delta table.

If that table is the Delta Sync source, a successful subsequent synchronization should reflect the deletion in the index.

### **33.3 Complete data removal**

Removing a row from the active Delta table does not necessarily remove every historical file, backup, cached result, or trace.

Regulatory deletion or retention requirements may demand additional controls.

Do not assume that `DELETE FROM` alone implements a complete data-erasure workflow.

## **34. Example: Remove superseded active chunks**

If the policy version has been formally retired from the active serving scope:

```
DELETE FROM banking.serving.active_policy_chunks
WHERE document_id = 'HOME-LOAN-POLICY'
  AND document_version = 3;
```

This changes the Delta source table.

The Triggered Delta Sync index must then be synchronized.

```
index.sync()
```

After successful synchronization, verify that the old chunks are no longer returned.

### **Example post-sync validation**

A search test for the relevant section should confirm the current policy version is retrieved and the obsolete text is absent.

The application should not infer index correctness solely from a successful source-table deletion.

### **Important race condition**

If an employee queries the assistant while the index is being updated, they may encounter the previous serving state.

For strict publication guarantees, consider a controlled release using a new versioned index, validation, and an application-level switch.

## **35. Blue/green index replacement**

Suppose we want to change the chunking algorithm or search schema.

Modifying an indexed source table's columns does not automatically update an existing index schema.

Databricks' current documentation states that source schema changes require creating a new index for the changes to take effect.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



A blue/green migration can reduce disruption.

**Current source and index — v1**

**Prepare new source/index — v2**

Updated chunking, metadata or schema

**Build and validate v2**

Record counts, quality, retrieval evaluation

**Switch application configuration**

Use tested v2 index

**Retire v1 after verification**

### **Advantages**

- Existing application queries continue against v1 during v2 preparation.
- The new schema is validated before use.
- Rollback can be simpler while v1 remains available.
- Retrieval-quality regressions can be detected before promotion.

### **Cost**

For a period, two indexes and their supporting resources may coexist.

That duplication can increase cost.

The decision should be based on uptime, data consistency, and rollback requirements.

# **Part IX — Security, Authorization, and Governance**

## **36. Unity Catalog permission is necessary but not always sufficient**

Suppose an AI Search index contains two classes of documents:

- General employee policies.
- Restricted underwriting procedures.

If the RAG service can query the entire index through a broadly privileged service identity, the application must still ensure that an ordinary employee cannot receive restricted passages.

**Being authorized to query an index is not the same as being authorized to see every business document represented within it.**

Databricks documents permissions required to query AI Search indexes, including `USE CATALOG`, `USE SCHEMA`, and `SELECT` on the index. These privileges govern index access; document-level authorization may require additional design.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **36.1 Possible authorization architectures**

| Architecture                      | Benefit                          | Main concern                                      |
| --------------------------------- | -------------------------------- | ------------------------------------------------- |
| Separate indexes by access domain | Strong, clear isolation boundary | More indexes to maintain                          |
| Trusted metadata filtering        | Flexible within shared corpus    | Filter correctness and enforcement                |
| Identity-aware source retrieval   | Aligns with user permissions     | Depends on supported architecture                 |
| Post-retrieval authorization      | Additional defense               | Must not expose unauthorized content to the model |

For sensitive banking records, prefer architectures that prevent unauthorized passages from entering the model context at all.

A prompt saying "ignore restricted information" is insufficient.

### **36.2 Production identity**

Databricks recommends service-principal authentication for production AI Search applications instead of relying on individual personal access tokens.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



The service principal should receive only the privileges needed for its function.

The serving application should generally not have permission to modify the ingestion source.

## **37. Prevent security metadata loss**

Consider a parsed chunk:

```
{
  "chunk_id": "C-1001",
  "text": "Confidential underwriting procedure...",
  "classification": "RESTRICTED",
  "access_group": "UNDERWRITING_TEAM"
}
```

If the chunking pipeline writes only:

```
chunk_id
text
```

then the retrieval layer loses the information needed for business access filtering.

This is a data architecture defect.

### **Required principle**

Governance metadata must survive every transformation that requires it.

That includes:

```
Raw document
    ↓
Parsed document
    ↓
Cleaned elements
    ↓
Chunks
    ↓
Active serving table
    ↓
Search index
```

Do not assume an ACL from the original storage location automatically becomes an equivalent per-chunk permission in every downstream system.

The propagation and enforcement must be designed and tested.

# **Part X — Data Lineage and Provenance**

## **38. What is lineage?**

Lineage records how data flows between sources, transformations, and downstream assets.

For the policy assistant:

**Unity Catalog volume**

Original PDF source

**Parsed documents**

Document parsing results

**Cleaned elements**

Normalized and reviewed content

**Policy chunks**

Token-aware source passages

**Active serving table**

Approved eligible retrieval records

**AI Search index**

Searchable representation

**RAG application**

Question answering

Unity Catalog can capture lineage automatically for supported Databricks SQL and Spark operations, including table- and column-level relationships where available. The coverage varies by workload and operation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **38.1 Why lineage helps**

Suppose a policy answer is incorrect.

We might need to determine:

- Which source file contained the rule?
- Which parser produced its text?
- Which cleaning revision was used?
- Which chunker generated the chunk?
- Which Delta table supplied the index?
- Which search index was queried?

Lineage helps explain the flow.

However, platform lineage does not replace row-level business provenance.

### **38.2 Platform lineage versus citation provenance**

| Platform lineage                       | Citation provenance                                  |
| -------------------------------------- | ---------------------------------------------------- |
| Tracks data assets and transformations | Tracks specific evidence used in an answer           |
| Table/job/column relationships         | Document/version/page/section/chunk                  |
| Useful for impact analysis             | Useful for factual verification                      |
| Often automatically captured           | Must be designed into records and application output |

A retrieved chunk needs its own stable source reference even if Unity Catalog knows which table produced the search index.

## **39. Reproducibility manifest**

A useful retrieval build manifest might include:

```
{
  "corpus_revision": "policy-corpus-2026-11",
  "parser_revision": "parse-v2",
  "cleaning_revision": "clean-v3",
  "chunking_revision": "recursive-v2",
  "embedding_model": "configured-model-id",
  "embedding_model_revision": "configured-revision",
  "source_table": "banking.serving.active_policy_chunks",
  "search_index": "banking.serving.policy_search_index",
  "build_status": "VALIDATED"
}
```

This is a proposed manifest, not a Databricks system-generated record.

The manifest should be supplemented with actual source-table revisions, deployment identifiers, validation results, and trustworthy build timestamps.

### **Why record embedding-model revision?**

If the embedding model changes, the vector representation can change.

A reproducible retrieval environment needs to know which embedding model and version produced the indexed vectors.

Do not assume embeddings from unrelated models can be compared meaningfully in one vector space.

# **Part XI — End-to-End Implementation Walkthrough**

## **40. Build a small synthetic corpus**

We will now connect the major operations in one practical workflow.

Assume the Databricks workspace has a Unity Catalog catalog named `banking` and suitable permissions.

All policy text below is fictional.

### **Step 1 — Create schemas**

```
CREATE SCHEMA IF NOT EXISTS banking.raw;
CREATE SCHEMA IF NOT EXISTS banking.prepared;
CREATE SCHEMA IF NOT EXISTS banking.serving;
```

The executing identity must have privileges to create schemas, or an administrator must create them in advance.

### **Step 2 — Create a small staging table**

```

CREATE OR REPLACE TABLE
banking.prepared.staged_active_chunks
USING DELTA
AS
SELECT
  'HL-V3-C01' AS chunk_id,
  'HOME-LOAN-POLICY' AS document_id,
  3 AS document_version,
  'section-4.2' AS section_id,
  'The maximum home loan tenure is 25 years.'
    AS chunk_to_retrieve,
  'Home Loan Policy v3, section 4.2. '
    || 'The maximum home loan tenure is 25 years.'
    AS chunk_to_embed,
  'policy://home-loan/v3' AS source_uri,
  'INTERNAL' AS classification,
  DATE '2026-01-01' AS effective_from,
  CAST(NULL AS DATE) AS effective_to;

```

This staging table contains one retrieval chunk.

It omits several historical and processing fields from the more comprehensive schema discussed earlier to keep the example focused.

### **Step 3 — Create the active serving source**

```

CREATE TABLE IF NOT EXISTS
banking.serving.active_policy_chunks (
  chunk_id STRING NOT NULL,
  document_id STRING NOT NULL,
  document_version INT,
  section_id STRING,
  chunk_to_retrieve STRING,
  chunk_to_embed STRING,
  source_uri STRING,
  classification STRING,
  effective_from DATE,
  effective_to DATE
)
USING DELTA
TBLPROPERTIES (
  'delta.enableChangeDataFeed' = 'true'
);

```

This uses explicit legacy CDF for a compatible Delta Sync source.

In a supported Runtime 19+ and row-tracking configuration, automatic CDF may be preferable.

### **Step 4 — Merge the staged chunks**

```
MERGE INTO banking.serving.active_policy_chunks t
USING banking.prepared.staged_active_chunks s
ON t.chunk_id = s.chunk_id

WHEN MATCHED THEN UPDATE SET *

WHEN NOT MATCHED THEN INSERT *;
```

This expects compatible columns in both tables.

Afterward:

```
SELECT
    chunk_id,
    document_id,
    document_version,
    chunk_to_retrieve
FROM banking.serving.active_policy_chunks;
```

The intended result is one active chunk.

### **Step 5 — Verify data quality**

```
SELECT chunk_id, COUNT(*) AS occurrences
FROM banking.serving.active_policy_chunks
GROUP BY chunk_id
HAVING COUNT(*) > 1;
```

No rows should be returned if the intended uniqueness invariant holds.

Check empty content:

```
SELECT *
FROM banking.serving.active_policy_chunks
WHERE chunk_to_embed IS NULL
   OR length(trim(chunk_to_embed)) = 0
   OR chunk_to_retrieve IS NULL
   OR length(trim(chunk_to_retrieve)) = 0;
```

This should likewise return no invalid rows.

### **Step 6 — Create a Delta Sync index**

Assuming a compatible standard AI Search endpoint and embedding endpoint exist:

```
import osfrom databricks.ai_search.client import AISearchClientsearch_client = AISearchClient()index = search_client.create_delta_sync_index(    endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],    index_name=(        "banking.serving.policy_search_index"    ),    source_table_name=(        "banking.serving.active_policy_chunks"    ),    primary_key="chunk_id",    pipeline_type="TRIGGERED",    embedding_source_column="chunk_to_embed",    embedding_model_endpoint_name=(        os.environ["EMBEDDING_ENDPOINT"]    ),    columns_to_sync=[        "document_id",        "document_version",        "section_id",        "chunk_to_retrieve",        "source_uri",        "classification",        "effective_from",        "effective_to"    ])
```

This code should be executed once to create the new index, not on every ingestion run.

For later updates, retrieve the existing index.

### **Step 7 — Synchronize**

```
index.sync()
```

Inspect the index status and confirm readiness using the supported UI or API before performing your retrieval test.

### **Step 8 — Query**

```
results = index.similarity_search(    query_text=(        "What is the maximum home loan tenure?"    ),    columns=[        "chunk_id",        "document_id",        "document_version",        "chunk_to_retrieve",        "source_uri"    ],    num_results=3)print(results)
```

The conceptual expected result includes chunk `HL-V3-C01`.

The actual ranking and returned response format depend on the configured index and embedding model.

The query contains no user-level authorization filter; this small example is for controlled development only.

## **41. Simulate a policy revision**

Now suppose the fictional policy changes from 25 years to 20 years.

We want the active source to contain version 4 rather than version 3.

### **Step 1 — Update the complete staging set**

```

CREATE OR REPLACE TABLE
banking.prepared.staged_active_chunks
USING DELTA
AS
SELECT
  'HL-V4-C01' AS chunk_id,
  'HOME-LOAN-POLICY' AS document_id,
  4 AS document_version,
  'section-4.2' AS section_id,
  'The maximum home loan tenure is 20 years.'
    AS chunk_to_retrieve,
  'Home Loan Policy v4, section 4.2. '
    || 'The maximum home loan tenure is 20 years.'
    AS chunk_to_embed,
  'policy://home-loan/v4' AS source_uri,
  'INTERNAL' AS classification,
  DATE '2026-11-01' AS effective_from,
  CAST(NULL AS DATE) AS effective_to;

```

### **Step 2 — Replace that document's active chunks**

```

MERGE INTO banking.serving.active_policy_chunks t
USING banking.prepared.staged_active_chunks s
ON t.chunk_id = s.chunk_id

WHEN MATCHED THEN UPDATE SET *

WHEN NOT MATCHED THEN INSERT *

WHEN NOT MATCHED BY SOURCE
  AND t.document_id = 'HOME-LOAN-POLICY'
THEN DELETE;

```

Because the staging set is complete for this document, the operation inserts the version 4 chunk and deletes the old version 3 chunk.

It leaves unrelated documents unchanged.

### **Step 3 — Inspect the result**

```
SELECT
    chunk_id,
    document_version,
    chunk_to_retrieve
FROM banking.serving.active_policy_chunks
WHERE document_id = 'HOME-LOAN-POLICY';
```

Expected conceptual output:

| chunk_id  | document_version | chunk_to_retrieve          |
| --------- | ---------------- | -------------------------- |
| HL-V4-C01 | 4                | Maximum tenure is 20 years |

### **Step 4 — Inspect CDF**

Read the relevant commit versions, which can be determined using `DESCRIBE HISTORY`.

You might observe events corresponding to an insertion for `HL-V4-C01` and a deletion for `HL-V3-C01`.

### **Step 5 — Synchronize the existing index**

```
index = search_client.get_index(    index_name="banking.serving.policy_search_index")index.sync()
```

After the synchronization completes, test that:

- Version 4 is retrievable.
- Version 3 is not returned by the current-policy index.
- Citations point to version 4.
- The source version in the response matches the result metadata.

### **Important distinction**

The version 3 record can remain preserved in the historical prepared table.

We have removed it from the **active serving table**, not necessarily from the organization's governed history.

# **Part XII — Reliability and Operational Considerations**

## **42. Failure scenarios**

A reliable pipeline should detect failures at different stages.

| Failure                                | Risk                                   | Appropriate handling                 |
| -------------------------------------- | -------------------------------------- | ------------------------------------ |
| Parser fails                           | Source missing from corpus             | Quarantine and report                |
| Duplicate chunk IDs                    | Incorrect update or retrieval identity | Reject batch                         |
| Invalid policy dates                   | Wrong source authority                 | Fail validation                      |
| `MERGE` receives duplicate source keys | Ambiguous updates                      | Deduplicate before merge             |
| CDF consumer falls behind retention    | Missed changes                         | Controlled resnapshot/recovery       |
| Index sync fails                       | Stale retrieval content                | Alert and preserve known state       |
| Index updated but retrieval wrong      | Semantic failure                       | Run search regression tests          |
| Authorization metadata missing         | Data exposure                          | Block publication                    |
| Source schema changes                  | Index incompatibility                  | Build and validate replacement index |

### **42.1 CDF retention and recovery**

A CDF consumer must not assume every historical commit will remain queryable.

If the last processed version is no longer available, the consumer should reconcile with an authoritative source snapshot rather than guessing which changes occurred.

### **42.2 Idempotency**

A job retry should not duplicate source chunks.

Use deterministic keys and appropriate `MERGE` semantics.

For writes with side effects outside Delta Lake, idempotency may require additional safeguards.

### **42.3 Schema evolution**

Adding a new column to a Delta table is not the same as updating the AI Search index schema.

The index schema is established when the index is created.

For a serving schema change that affects indexed or returned fields, use a supported rebuild/migration plan rather than assuming automatic compatibility.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **43. Freshness as a measurable service characteristic**

A useful metric is:

\\[ \text{Index freshness lag} = t\_{\text{queryable}} - t\_{\text{source commit}} \\]

Where:

- \\(t\_{\text{source commit}}\\) is when the relevant active source update committed.
- \\(t\_{\text{queryable}}\\) is when the new content is verifiably available in search.

A related metric is the total publication delay from policy approval through the ingestion and index lifecycle.

These are different measures.

### **Illustrative monitoring dimensions**

| Metric                          | Why it matters                        |
| ------------------------------- | ------------------------------------- |
| Source ingestion delay          | Detect late documents                 |
| Parsing failure count           | Detect missing knowledge              |
| Source-to-Delta delay           | Monitor preparation                   |
| Delta-to-index delay            | Monitor sync freshness                |
| Active chunk count              | Detect unexpected additions/deletions |
| Duplicate ID count              | Detect identity issues                |
| Obsolete-content hits           | Detect stale index data               |
| Retrieval regression results    | Detect degraded search quality        |
| Unauthorized retrieval attempts | Detect security issues                |

A sync job reporting success is useful, but direct retrieval validation gives stronger evidence that the application can use the updated knowledge.

## **44. Cost and performance trade-offs**

| Design choice                  | Benefit                               | Cost or risk                       |
| ------------------------------ | ------------------------------------- | ---------------------------------- |
| Append-only historical storage | Audit and reproducibility             | Storage growth                     |
| Incremental `MERGE`            | Avoid full table rebuild              | Key/change management              |
| Change Data Feed               | Efficient downstream change detection | Retention and configuration        |
| Triggered AI Search sync       | Controlled batch updates              | Freshness delay                    |
| Continuous sync                | Lower sync latency                    | Ongoing compute cost               |
| Managed embeddings             | Less custom infrastructure            | Managed model cost and constraints |
| Precomputed embeddings         | More control                          | Pipeline ownership                 |
| Blue/green index deployment    | Safer index migration                 | Temporary duplicated resources     |
| Many metadata columns          | Better traceability                   | More storage and indexing overhead |

The best combination depends on corpus size, update frequency, freshness requirements, availability targets, and governance needs.

# **Part XIII — Certification Exam Reasoning**

## **45. What the exam expects you to understand**

The central Domain 2 objective for this lesson is the ability to **define the operations and correct sequence required to write chunked text into Delta Lake tables in Unity Catalog**.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



A strong conceptual sequence is:

**Extract and clean document content**

Use source-appropriate parsing

**Chunk content**

Respect structure and embedding limits

**Build structured records**

Add IDs, text and provenance

**Validate records**

Check duplicates and required fields

**Write to Delta Lake**

Use governed tables and supported writes

**Maintain changes**

MERGE, CDF and retirement handling

**Create or synchronize AI Search**

Configure source key and embedding

**Verify retrieval**

Confirm correct, current evidence

## **46. Worked exam patterns**

| Scenario                                                        | Correct architectural reasoning                           |
| --------------------------------------------------------------- | --------------------------------------------------------- |
| Chunk records must be saved for reuse                           | Write them to a Delta table                               |
| Documents require governed access                               | Use Unity Catalog tables and volumes                      |
| A file is a PDF or image                                        | Store original files in a suitable volume                 |
| A table is addressed by three names                             | `catalog.schema.table`                                    |
| Duplicate chunks appear after job retries                       | Use deterministic IDs and idempotent upserts              |
| A policy update changes source text                             | Update source rows and synchronize index                  |
| A revised chunker produces fewer chunks                         | Remove retired chunks from active retrieval               |
| A downstream pipeline needs changed rows                        | Use supported Change Data Feed                            |
| A standard Delta Sync source lacks a valid change feed          | Enable a supported CDF/row-tracking approach              |
| A Triggered index is stale                                      | Initiate and verify synchronization                       |
| A storage-optimized index must refresh continuously             | Reconsider design; this endpoint supports Triggered sync  |
| A source schema changes                                         | Rebuild or migrate the affected index                     |
| A user can query an index but must not see restricted documents | Enforce business-level authorization independently        |
| A historical policy must remain available                       | Preserve versioned records separately from current search |
| An index is synchronized but returns the wrong policy           | Evaluate data eligibility, retrieval and ranking          |

### **Exam trap 1 — Delta and AI Search are interchangeable**

They are not.

Delta stores and manages structured source records.

AI Search provides a search-serving interface over indexed representations.

### **Exam trap 2 —&#x20;**`append`**&#x20;is automatically idempotent**

It is not.

Appending the same chunk batch repeatedly can create duplicate records.

### **Exam trap 3 —&#x20;**`MERGE`**&#x20;automatically removes obsolete chunks**

Only if you explicitly implement deletion semantics.

A simple upsert leaves rows absent from a new source batch untouched.

### **Exam trap 4 — CDF is a permanent audit database**

CDF is subject to retention and processing constraints.

A regulated organization may need separate durable audit records.

### **Exam trap 5 — Index synchronization guarantees business correctness**

It does not.

The index may correctly synchronize invalid, outdated, or unauthorized source content.

Upstream validation is essential.

### **Exam trap 6 — More permissions make integration easier**

Overly broad permissions increase risk.

Use purpose-specific identities and least privilege.

# **Part XIV — Production Design Checklist**

## **47. Retrieval data readiness**

**Source documents**

Governed volume, source identity, version and retention

**Parsing and cleaning**

Versioned processing with provenance

**Chunk identity**

Unique deterministic IDs and documented revision rules

**Schema**

Source, content, structural and governance metadata

**Delta write**

Validated idempotent updates

**Version lifecycle**

Correct approval and effective-date interpretation

**Deletion lifecycle**

Retired chunks removed from active serving

**Change tracking**

CDF or another supported incremental method

**Index configuration**

Compatible endpoint, key, embeddings and fields

**Synchronization**

Known Triggered/Continuous behavior and readiness checks

**Authorization**

Trusted, tested access restrictions

**Lineage**

Trace source through transformation and retrieval

**Quality**

Retrieval and citation regression tests

**Operations**

Monitoring, recovery, retention and migration

## **48. Official references**

[Databricks Generative AI Engineer Associate — March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Domain 2 objectives, including writing chunked text to Delta Lake and Unity Catalog

[Delta Lake MERGE and Upserts](https://docs.databricks.com/aws/en/delta/merge?utm_source=chatgpt.com)Incremental inserts, updates, deletes and duplicate-match rules

[Change Data Feed on Databricks](https://docs.databricks.com/aws/en/tables/features/change-data-feed?utm_source=chatgpt.com)Automatic versus legacy CDF, change types and incremental reads

[Create AI Search Endpoints and Indexes](https://docs.databricks.com/aws/en/ai-search/create-ai-search?utm_source=chatgpt.com)Delta Sync prerequisites, endpoint types, embeddings and synchronization modes

[Unity Catalog Privileges Reference](https://docs.databricks.com/aws/en/data-governance/unity-catalog/access-control/privileges-reference?utm_source=chatgpt.com)Table, schema, catalog and volume permissions

[Unity Catalog Data Lineage](https://docs.databricks.com/aws/en/data-governance/unity-catalog/data-lineage?utm_source=chatgpt.com)Lineage, impact analysis and supported workload tracking

[Query an AI Search Index](https://docs.databricks.com/aws/en/ai-search/query-ai-search?utm_source=chatgpt.com)Index querying, permissions and retrieval interfaces

## **49. Lesson 2.4 — Key takeaways**

1. **Delta Lake is the transactional source of retrieval records.**
2. **Unity Catalog governs the relevant data assets and permissions.**
3. **Chunk IDs must be deterministic and unique for the intended logical record.**
4. **Business document versions differ from Delta transaction versions.**
5. **Approval status and effective dates determine source applicability.**
6. `MERGE`**&#x20;supports incremental, repeatable data updates.**
7. **Source replacement must also retire obsolete active chunks.**
8. **CDF supports incremental change processing, including deletions.**
9. **Delta Sync maintains search indexes from eligible source records.**
10. **Triggered and Continuous sync have different freshness and cost implications.**
11. **Schema changes can require new AI Search indexes.**
12. **Lineage, authorization, and retrieval verification are essential to a production RAG data lifecycle.**
