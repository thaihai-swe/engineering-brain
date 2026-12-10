---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 2 — Data Preparation**

## **Lesson 2.7: End-to-End RAG Data Preparation, Quality Gates, and Production Readiness**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.7 of 7

Architecture Integration

Suggested study time: 5–7 hours, including implementation analysis

## **1. Purpose and certification alignment**

This is the concluding lesson in **Domain 2 — Data Preparation**, which represents approximately 14% of the Databricks Certified Generative AI Engineer Associate exam.

The official March 2026 examination guide identifies five central responsibilities:

1. Apply a chunking strategy appropriate to document structure and model constraints.
2. Filter extraneous source content that degrades RAG quality.
3. Choose the appropriate Python package for extracting content.
4. Define the operations and sequence for writing chunked text into Delta Lake tables governed by Unity Catalog.
5. Use tools and metrics to evaluate retrieval performance. 

Our previous lessons developed these ideas individually. This lesson integrates them into **one reliable, governed, production-oriented RAG data pipeline**.

The main architectural question is:

> How can a bank continuously transform approved source documents into trustworthy retrieval evidence while controlling quality, security, freshness, operational risk, latency, and cost?

A correct answer requires much more than creating embeddings.

The entire source-to-search lifecycle matters.

## **2. Domain 2 learning journey**

| Lesson                               | Primary responsibility                                               |
| ------------------------------------ | -------------------------------------------------------------------- |
| 2.1 — Document Structure and Parsing | Recover text, layout, tables and page references                     |
| 2.2 — Cleaning and Normalization     | Remove noise without changing source meaning                         |
| 2.3 — Chunking                       | Create coherent, token-compatible retrieval units                    |
| 2.4 — Delta Lake and Unity Catalog   | Persist and govern versioned retrieval records                       |
| 2.5 — Embeddings                     | Produce compatible numerical representations                         |
| 2.6 — Retrieval and Reranking        | Find and rank relevant evidence                                      |
| **2.7 — End-to-End Integration**     | **Operate the complete pipeline with measurable quality guarantees** |

We'll work through a fictional banking use case: an **Enterprise Mortgage Policy Knowledge Assistant**.

All banking policies, names, dates, numbers and operational thresholds in the examples are illustrative, not real institutional rules or observed benchmark results.

# **Part I — Design from the Business Outcome**

## **3. Define the application before designing the pipeline**

A bank wants employees to ask questions such as:

> Which income documents must self-employed mortgage applicants provide under the currently applicable policy?

The assistant should return:

- The applicable documentation requirements.
- Relevant exceptions.
- Correct source citations.
- The policy version and effective date.
- An indication when evidence is unavailable or conflicting.

It must not expose restricted sources, invent requirements, or silently rely on superseded rules.

### **3.1 Business requirements**

| Area               | Requirement                                                                |
| ------------------ | -------------------------------------------------------------------------- |
| Users              | Authorized lending employees                                               |
| Documents          | Approved mortgage policies and procedures                                  |
| Input              | Natural-language question and trusted identity context                     |
| Output             | Grounded answer with verifiable citations                                  |
| Authority          | Applicable approved policy, not merely newest uploaded file                |
| Historical support | Explicit as-of-date questions when permitted                               |
| Security           | Source access enforced before model context construction                   |
| Freshness          | New approved policy releases become searchable within the agreed objective |
| Quality            | Required rules, exceptions and qualifications are preserved                |
| Operations         | Failures are visible, recoverable and auditable                            |

The architecture should follow these requirements.

For example, if historical policy questions are mandatory, deleting every superseded document would be an architectural mistake.

If source-level permissions differ, indexing every document together without enforceable access separation could be unsafe.

## **4. Translate requirements into a data contract**

A production retrieval corpus needs two kinds of contracts.

**Source contract:** What information must arrive from the original document?

**Serving contract:** What information must each retrieval record provide to the search application?

A possible serving record is:

```json
{
  "chunk_id": "deterministic-chunk-id",
  "document_id": "HOME-LOAN-POLICY",
  "document_version": 4,
  "section_id": "4.2",
  "chunk_to_retrieve": "Applicable income requirements...",
  "chunk_to_embed": "Mortgage Policy, Income Verification...",
  "source_uri": "governed-source-reference",
  "page_refs": [7, 8],
  "product_type": "HOME_LOAN",
  "approval_status": "APPROVED",
  "effective_from": "2026-11-01",
  "effective_to": null,
  "classification": "INTERNAL",
  "chunking_revision": "structure-aware-v2"
}
```

The field `chunk_to_embed` may contain useful retrieval context, while `chunk_to_retrieve` represents source evidence.

The application must preserve the link between the two.

### **Core principle**

**A text chunk without identity, version, authority, and provenance is not a complete enterprise retrieval record.**

# **Part II — Complete Reference Architecture**

## **5. Source-to-search architecture**

```mermaid
flowchart TD
    subgraph SourceGov["1. Source & Governance Layer"]
        Files["Source Documents<br/>(PDF, DOCX, Scanned)"] --> Vol[("Unity Catalog Volumes<br/>banking.raw.policy_files")]
        Manifest[("Source Manifest<br/>banking.raw.source_manifest<br/>(Hash, Approval, Version)")]
    end

    subgraph Preparation["2. Preparation Pipeline"]
        Vol --> Parse["ai_parse_document<br/>(Structure, Tables, Coordinates)"]
        Parse --> Clean["Conservative Cleaning<br/>(Artifacts, Whitespace)"]
        Clean --> Chunk["Structure-Aware Chunking<br/>(Token Limits, Overlap)"]
        Chunk --> Separate["Separate Content Representation<br/>• chunk_to_retrieve (Original Evidence)<br/>• chunk_to_embed (Semantic Headers)"]
    end

    subgraph PersistenceGov["3. Persistence & Quality Gates"]
        Separate --> Hist[("Historical / Prepared Snapshots<br/>banking.prepared.*")]
        Hist & Manifest --> QualGate{"Quality & Governance Gates<br/>• Lakeflow Expectations<br/>• Deduplication & Null Checks<br/>• Approved Status Check"}
        QualGate -->|Pass| ActiveDelta[("Active Serving Delta Table<br/>banking.serving.active_policy_chunks<br/>(Change Data Feed Enabled)")]
        QualGate -->|Fail| Quarantine[("Quarantine / Alert")]
    end

    subgraph SearchIndex["4. Databricks AI Search"]
        ActiveDelta -->|Delta Sync Pipeline| AISearch[("AI Search Index<br/>banking.serving.policy_search_index<br/>(Managed Embeddings + BM25)")]
    end

    subgraph OnlineServing["5. Online Retrieval & Generation"]
        Query["User Application Query"] --> Hybrid["Hybrid Retrieval<br/>(Dense Vector + Sparse BM25)"]
        AISearch -.-> Hybrid
        Hybrid --> Rerank["Cross-Encoder Reranker<br/>(DatabricksReranker)"]
        Rerank --> Context["Filtered & Verified Evidence"]
        Context --> LLM["LLM Generation with Strict Grounding"]
    end
```

SOURCE & GOVERNANCE

**Approved policy sources**

PDF · DOCX · HTML · Scanned documents

**Unity Catalog volumes + source manifest**

Identity · Hash · Approval · Version · Access classification

PREPARATION

**Document parsing**

Text · Reading order · Tables · Footnotes · Page coordinates

**Conservative cleaning**

Normalize artifacts; preserve meaning and provenance

**Structure-aware chunking**

Token constraints · Parent relationships · Context enrichment

PERSISTENCE & PUBLICATION

**Delta Lake historical/prepared records**

Immutable source revisions · Auditable transformation metadata

**Quality and authorization gates**

Completeness · Duplicates · Versions · Source eligibility

**Active retrieval Delta table**

Applicable, approved, appropriately scoped chunks

**AI Search Delta Sync index**

Embeddings · Lexical search · Metadata · Synchronization

**Retrieval evaluation and release verification**

Evidence coverage · Ranking · Freshness · Security

ONLINE SERVING

**Authorized RAG application**

Filter → Retrieve → Rerank → Assemble evidence → Generate

Databricks' current platform supports the key managed components of this architecture: `ai_parse_document`, `ai_prep_search`, Unity Catalog-governed tables and volumes, and Delta Sync AI Search indexes. 

### **5.1 An important separation**

The offline preparation system answers:

> What source evidence is available, approved, and searchable?

The online application answers:

> Which authorized evidence is relevant to this particular user's question?

These are not the same problem.

The online application should never assume the contents of the search index are universally authorized merely because they were approved for ingestion.

## **6. Bronze, Silver, and Gold logical layers**

A Medallion-style design helps separate concerns.

| Layer  | Main content                                            | Primary responsibility                 |
| ------ | ------------------------------------------------------- | -------------------------------------- |
| Bronze | Original files, manifests, parser results               | Preserve source and ingestion evidence |
| Silver | Cleaned elements, structured sections, versioned chunks | Prepare trustworthy content            |
| Gold   | Eligible retrieval records                              | Publish search-ready data              |

This separation is an engineering convention, not a mandatory number of Databricks schemas.

A small project may combine some layers.

A regulated enterprise may separate them physically for security, ownership and operational reasons.

### **Example organization**

```text
banking
├── raw
│   ├── policy_files                 # UC volume
│   ├── source_manifest             # Delta table
│   └── parsed_documents            # Delta table
│
├── prepared
│   ├── cleaned_elements            # Delta table
│   ├── policy_sections             # Delta table
│   ├── historical_chunks           # Delta table
│   └── staged_chunks               # Delta table
│
├── serving
│   ├── active_policy_chunks        # Delta table
│   └── policy_search_index         # AI Search index
│
└── governance
    ├── policy_version_history      # Delta table
    └── ingestion_runs              # Delta table
```

The strongest design principle is not the folder naming.

It is the separation between **source authority, content preparation, publication eligibility, and online retrieval**.

# **Part III — Source Selection and Document Processing**

## **7. Choose the authoritative source**

Before parsing, determine which documents are permitted to become knowledge.

Consider the following repository:

| Document                   | Status               | Intended treatment                       |
| -------------------------- | -------------------- | ---------------------------------------- |
| Mortgage Policy v3         | Superseded           | Preserve for historical queries          |
| Mortgage Policy v4         | Approved and current | Eligible for current-policy retrieval    |
| Mortgage Policy v5         | Draft                | Exclude from ordinary production answers |
| Internal credit assessment | Restricted           | Separate authorization scope             |
| Unapproved employee notes  | Informal             | Do not treat as authoritative policy     |

A technically valid PDF is not necessarily an approved business source.

The pipeline should distinguish **file validity**, **source authority**, and **retrieval eligibility**.

### **Source manifest**

A governed manifest could record:

```sql
CREATE TABLE IF NOT EXISTS banking.raw.source_manifest (
    document_id STRING,
    document_version INT,
    source_revision STRING,
    source_uri STRING,
    source_sha256 STRING,
    content_type STRING,
    approval_status STRING,
    effective_from DATE,
    effective_to DATE,
    classification STRING,
    ingested_at TIMESTAMP
)
USING DELTA;
```

A source hash helps identify byte changes.

However, it does not capture every business change. For example, a policy may become superseded without any modification to its PDF.

Therefore, incrementality must account for both content changes and metadata changes.

## **8. Select the parsing approach**

The correct parser depends on the source representation.

| Source                     | Starting approach                    | Important risk                         |
| -------------------------- | ------------------------------------ | -------------------------------------- |
| Born-digital PDF           | `pypdf`, PyMuPDF, or managed parsing | Reading order                          |
| Scanned PDF or image       | OCR / document understanding         | Recognition errors                     |
| DOCX                       | `python-docx` or managed parsing     | Tables and interleaved elements        |
| HTML                       | Beautiful Soup / DOM parser          | Navigation and boilerplate             |
| Layout-heavy financial PDF | Layout-aware parsing                 | Row, column and footnote relationships |
| Mixed-format repository    | Standardized multi-format parsing    | Inconsistent output contracts          |

### **The current Databricks option**

`ai_parse_document` converts supported binary documents into structured elements such as text, headings, tables, captions, figures, and page references.

The current documented output version is `2.0`. 

A basic SQL pattern is:

```sql
SELECT
    path AS source_uri,
    ai_parse_document(
        content,
        map('version', '2.0')
    ) AS parsed
FROM READ_FILES(
    '/Volumes/banking/raw/policy_files/',
    format => 'binaryFile'
);
```

This assumes the volume, compute capabilities and appropriate permissions exist.

### **Parsing quality gate**

Before moving forward, verify:

- Every expected source file is accounted for.
- Parsing errors are recorded.
- Important pages have usable content.
- Table relationships are preserved.
- Page and section provenance is available.
- Financial values have not been silently altered.

An empty text extraction from a scanned page should not automatically be interpreted as an empty source page.

## **9. Clean content without changing policy meaning**

Suppose a source passage contains:

```text
EXAMPLE BANK — MORTGAGE POLICY — PAGE 14

4.2 Loan Tenure

The maximum tenure is 25 years.*

*Exceptions require written approval.

CONFIDENTIAL — PRINTED COPY UNCONTROLLED
```

The retrieval representation should preserve:

- Section heading.
- Tenure rule.
- Exception qualification.

It may remove repeated page furniture from the embedding body while retaining document title, page number and classification in metadata.

### **Safe versus unsafe cleaning**

| Transformation                            | Treatment                                |
| ----------------------------------------- | ---------------------------------------- |
| Normalize excessive whitespace            | Usually safe when structure is preserved |
| Remove repeated decorative headers        | Safe after verification                  |
| Retain source page number as metadata     | Recommended                              |
| Remove every footnote                     | Unsafe                                   |
| Delete every repeated sentence            | Unsafe                                   |
| Strip decimal points                      | Unsafe                                   |
| Merge unrelated table cells               | Unsafe                                   |
| Remove obsolete policies from all storage | Unsafe if history is required            |

A useful implementation maintains:

```text
raw_content
clean_content
cleaning_action
cleaning_revision
source_element_id
```

That enables reviewers to compare transformed content against the original.

### **Important principle**

**Cleaning should improve retrievability without rewriting the bank's rules.**

A model-generated paraphrase may assist retrieval, but it should not silently replace authoritative source text.

## **10. Chunk according to structure and token limits**

Our mortgage-policy document contains:

```text
4.1 Eligibility

4.2 Income Verification
  - Salaried applicants
  - Self-employed applicants
  - Documentary exceptions

4.3 Maximum Tenure

4.4 Exception Approval Procedure
```

A structure-aware splitter can maintain section relationships.

If a section exceeds the embedding model's input limit, recursively subdivide it using paragraph or sentence boundaries.

### **Chunking decision matrix**

| Requirement                           | Candidate strategy           |
| ------------------------------------- | ---------------------------- |
| Short independent FAQs                | Keep complete QA pairs       |
| Long prose documents                  | Recursive splitting          |
| Manuals with meaningful headings      | Structure-aware              |
| Inconsistent narrative structure      | Evaluate semantic chunking   |
| Large tables                          | Table-aware segmentation     |
| Rule requiring surrounding exceptions | Parent-child retrieval       |
| Strict embedding token limit          | Token-aware size enforcement |

### **Token budget**

For each embedded record:

\\[ T\_{\text{embedding input}} \le T\_{\text{model maximum}} \\]

Remember that context enrichment consumes additional tokens.

If `chunk_to_embed` contains a title, section heading and summary, count tokens for that complete representation—not only the raw passage.

### **Overlap trade-off**

Overlap can preserve continuity across boundaries, but it also increases duplicated indexing text and may crowd top-K results with similar chunks.

It is not a substitute for preserving section, table or parent-child relationships.

## **11. Preserve source text and embedding context separately**

A strong chunk record contains both representations.

Source evidence — `chunk_to_retrieve`

The maximum home-loan tenure is 25 years. Exceptions require written authorization.

Embedding representation — `chunk_to_embed`

Document: Home Loan Policy v3

Section: Loan Tenure

The maximum home-loan tenure is 25 years. Exceptions require written authorization.

The embedding representation helps retrieval understand what the passage concerns.

The source representation provides evidence for the final answer.

Databricks `ai_prep_search` uses this distinction and enriches chunks with document context, including section information and potentially generated table summaries. 

### **Why this separation matters**

Generated enrichment may contain interpretation.

The application should not mistake every generated phrase in `chunk_to_embed` for an authoritative quotation from the policy.

# **Part IV — Retrieval Data Contracts and Governance**

## **12. Design the persistent chunk schema**

Our prepared Delta table should preserve:

| Field               | Purpose                                         |
| ------------------- | ----------------------------------------------- |
| `chunk_id`          | Stable identity for a particular chunk revision |
| `document_id`       | Logical source document                         |
| `document_version`  | Approved business version                       |
| `source_revision`   | Immutable source-content revision               |
| `chunking_revision` | Processing configuration                        |
| `section_id`        | Logical location                                |
| `chunk_position`    | Ordering within document                        |
| `chunk_to_retrieve` | Source evidence                                 |
| `chunk_to_embed`    | Context-enriched retrieval representation       |
| `source_uri`        | Original file reference                         |
| `page_refs`         | Citation provenance                             |
| `approval_status`   | Source authority                                |
| `effective_from/to` | Temporal applicability                          |
| `classification`    | Sensitivity                                     |
| `processed_at`      | Processing timestamp                            |

### **Design a deterministic identifier**

A useful pattern is:

\\[ \text{chunk ID} = H( \text{document ID}, \text{source revision}, \text{chunking revision}, \text{chunk position} ) \\]

Changing the original document or chunking configuration can produce a new chunk identity.

If new chunk IDs replace old ones, the publication process must remove superseded IDs from the active serving table.

Otherwise, both chunk generations remain searchable.

### **Authority versus similarity**

An embedding model might rank a superseded policy ahead of the current policy.

The authoritative-source decision must be enforced through trusted metadata, version-selection rules and source publication.

A high similarity score does not make an obsolete policy current.

## **13. Unity Catalog governance**

The three-level namespace is:

```text
catalog.schema.object
```

For example:

```text
banking.prepared.policy_chunks
```

Unity Catalog volumes govern original non-tabular documents, while Delta tables hold structured rows.

The serving pipeline should use purpose-specific identities.

| Identity            | Typical responsibility                                |
| ------------------- | ----------------------------------------------------- |
| Ingestion service   | Read approved source files and write prepared records |
| Publication service | Validate and publish eligible serving records         |
| Search service      | Query permitted indexes                               |
| Employee            | Access only permitted business knowledge              |

Unity Catalog offers access governance and lineage for supported assets and workloads. 

### **Important limitation**

Permission to query an AI Search index does not automatically imply that every document within that index is appropriate for every business user.

For sensitive sources, use a design that enforces authorization before retrieved content reaches the LLM.

Possible approaches include trusted metadata filters, access-domain separation, or supported identity-aware retrieval.

Security metadata must survive the entire pipeline.

## **14. Temporal policy versioning**

Consider the fictional sequence:

| Policy | Effective period     | Current interpretation        |
| ------ | -------------------- | ----------------------------- |
| v2     | Before January 2026  | Historical                    |
| v3     | January–October 2026 | Historical after supersession |
| v4     | From November 2026   | Current                       |
| v5     | Future date          | Not yet applicable            |

The retrieval system needs to answer both:

> What is the current policy?

and:

> What policy applied in August 2026?

These are different retrieval scopes.

### **Two possible designs**

**One version-aware index:** Store multiple approved historical versions and require trusted as-of-date filtering.

**Separate current and historical search sources:** Keep current eligible records in one serving index, with a separate path for historical queries.

A current-only index is simpler for ordinary employee questions.

A version-aware historical index may better support audit and historical research.

The correct design depends on governance and business requirements.

# **Part V — End-to-End Databricks Reference Implementation**

## **15. Implementation assumptions**

The following walkthrough uses **Databricks on AWS documentation** as the API reference, although the conceptual architecture also applies to supported Azure and Google Cloud environments.

It assumes:

- A Unity Catalog-enabled workspace.
- Suitable privileges to create schemas, volumes, tables and indexes.
- Databricks SQL or runtime support for the relevant AI Functions.
- A compatible AI Search endpoint.
- Access to a supported embedding model endpoint.
- Synthetic or otherwise authorized documents.

The implementation is split into a **managed preparation path** and an **incremental publication path**.

The SQL and Python are intended as implementation examples. They have not been executed in a user workspace.

## **16. Create the governed storage structure**

Assume an existing `banking` catalog and sufficient administrative privileges.

```sql
CREATE SCHEMA IF NOT EXISTS banking.raw;
CREATE SCHEMA IF NOT EXISTS banking.prepared;
CREATE SCHEMA IF NOT EXISTS banking.serving;

CREATE VOLUME IF NOT EXISTS
  banking.raw.policy_files;
```

Original documents are stored under:

```text
/Volumes/banking/raw/policy_files/
```

Example fictional files:

```text
home_loan_policy_v4.pdf
income_documentation.docx
exception_approval_procedure.pdf
```

Do not use a volume as though it were a Delta table.

The original files remain in the volume, while parsed and chunked records are written to tables.

## **17. Stage A — Parse documents**

The current Databricks parser accepts document bytes and returns structured `VARIANT` output.

```sql
CREATE OR REPLACE TABLE
banking.prepared.parsed_policy_snapshot
USING DELTA
AS
SELECT
    path AS source_uri,
    sha2(content, 256) AS source_sha256,
    length(content) AS source_bytes,
    current_timestamp() AS parsed_at,

    ai_parse_document(
        content,
        map('version', '2.0')
    ) AS parsed

FROM READ_FILES(
    '/Volumes/banking/raw/policy_files/',
    format => 'binaryFile'
);

```

This is a full-snapshot development example.

It recomputes parsing for every file on each execution and replaces the destination table.

For recurring production ingestion, process only changed sources and preserve previous validated results.

### **Parsing validation**

Inspect error status:

```sql
SELECT
    source_uri,
    source_bytes,
    parsed:error_status AS parse_errors
FROM banking.prepared.parsed_policy_snapshot;
```

The parser's error status must be interpreted according to the documented schema.

Do not assume that a non-null parsed object means every page was successfully processed.

### **Quality requirements**

A controlled pipeline should verify:

- Input file identity is known.
- Input is within supported size and format constraints.
- Parsing completed to the expected extent.
- Important tables and figures are represented.
- Source provenance remains available.
- No required pages were silently skipped.

## **18. Stage B — Convert parsed content into retrieval chunks**

The current `ai_prep_search` function accepts the structured parser output and produces contextualized chunks.

Its documented requirements include Databricks Runtime 18.2 or newer, with additional serverless-environment requirements. It is a Beta feature. 

```sql
CREATE OR REPLACE TABLE
banking.prepared.prepared_policy_snapshot
USING DELTA
AS
SELECT
    source_uri,
    source_sha256,

    ai_prep_search(
        parsed,
        options => map('version', '2.0')
    ) AS prepared

FROM banking.prepared.parsed_policy_snapshot;

```

The output remains a structured `VARIANT`.

### **Inspect its contents**

```sql
SELECT
    source_uri,
    prepared:error_status AS preparation_errors,
    prepared:document.contents AS chunks
FROM banking.prepared.prepared_policy_snapshot;
```

The chunk array contains `chunk_to_retrieve`, `chunk_to_embed`, position, and source-context fields.

### **Why not immediately publish these chunks?**

They still need validation and authoritative business metadata.

A managed parser can identify document content, but a bank must establish which policy version is actually approved, when it applies, and which employees may access it.

## **19. Stage C — Flatten the chunks**

Next, convert the nested chunk array into one Delta row per chunk.

```sql
CREATE OR REPLACE TABLE
banking.prepared.chunk_snapshot
USING DELTA
AS
SELECT
    p.source_uri,
    p.source_sha256,

    c.value:chunk_id::STRING AS parser_chunk_id,
    c.value:chunk_position::INT AS chunk_position,
    c.value:chunk_to_retrieve::STRING
      AS chunk_to_retrieve,
    c.value:chunk_to_embed::STRING
      AS chunk_to_embed,
    c.value:metadata AS extracted_metadata,
    c.value:pages AS page_refs,

    'ai-pipeline-v1' AS preparation_revision,
    current_timestamp() AS processed_at

FROM banking.prepared.prepared_policy_snapshot p,
LATERAL variant_explode(
    p.prepared:document.contents
) AS c;

```

This follows the documented `ai_prep_search` output structure. 

### **Important identity nuance**

`ai_prep_search` provides a generated chunk ID based on its document identity and chunk position.

In a production corpus, we should also ensure uniqueness across every document and source revision.

A bank can derive its own indexed ID from:

```text
logical document ID
source revision
preparation revision
chunk position
```

or establish a documented equivalent identity policy.

A chunk's numeric position by itself is not globally unique.

## **20. Stage D — Join verified business metadata**

Assume the source manifest contains verified information supplied through the bank's document-management and approval process.

Our preparation output should be joined with that manifest rather than asking the LLM to infer authority from a PDF title.

Conceptually:

```sql
SELECT
    c.*,
    m.document_id,
    m.document_version,
    m.approval_status,
    m.effective_from,
    m.effective_to,
    m.classification

FROM banking.prepared.chunk_snapshot c

JOIN banking.raw.source_manifest m
  ON c.source_uri = m.source_uri
 AND c.source_sha256 = m.source_sha256;
```

This is the general pattern.

In production, use a stable source key, validated manifest uniqueness, and a source-revision model appropriate to the organization's repository.

### **Why not infer approval automatically?**

A document saying "Approved" in its header may be stale or forged.

Approval status should come from the trusted business system or a validated governance process.

A model-generated metadata field can be useful as a candidate, but cannot independently establish authorization.

## **21. Stage E — Define a publication-ready schema**

Create an active serving table.

```sql
CREATE TABLE IF NOT EXISTS
banking.serving.active_policy_chunks (
    chunk_id STRING NOT NULL,
    document_id STRING NOT NULL,
    document_version INT,

    source_revision STRING,
    preparation_revision STRING,
    chunk_position INT,

    chunk_to_retrieve STRING,
    chunk_to_embed STRING,
    source_uri STRING,

    product_type STRING,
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

This example uses explicitly enabled legacy CDF for compatibility with a conventional standard Delta Sync workflow.

Databricks also supports **automatic Change Data Feed** on eligible row-tracked tables with the required runtime. Do not enable both mechanisms on the same table. 

### **Why this table is different from historical storage**

The active table represents what the designated search scope should contain now.

A historical prepared table may keep superseded chunks for retention and audit.

That distinction prevents ordinary current-policy retrieval from accidentally blending incompatible versions.

## **22. Stage F — Build a validated candidate publication**

The bank's publication step should create a complete staged dataset for each affected document.

For illustration, suppose a batch contains the new version of `HOME-LOAN-POLICY`.

The candidate data must satisfy invariants before publication.

### **Example PySpark validation**

```python
from pyspark.sql import functions as F

candidate = spark.table("banking.prepared.staged_active_chunks")

required = [
    "chunk_id",
    "document_id",
    "source_revision",
    "chunk_to_retrieve",
    "chunk_to_embed",
    "classification",
]

bad_required = candidate.filter(
    " OR ".join(f"{column} IS NULL" for column in required)
)

duplicates = (
    candidate.groupBy("chunk_id")
    .count()
    .filter(F.col("count") > 1)
)

empty_text = candidate.filter(
    (F.length(F.trim("chunk_to_retrieve")) == 0)
    | (F.length(F.trim("chunk_to_embed")) == 0)
)

if bad_required.limit(1).count():
    raise ValueError("Required fields missing")
```

The example assumes the staging table has already been constructed with compatible columns.

It checks some structural invariants only.

It does not prove all policy clauses survived or that a reviewer approved the source.

### **Additional necessary checks**

- Every document maps to the correct source hash.
- The chunking revision is known.
- No active policy intervals conflict.
- Every chunk satisfies embedding input limits.
- Essential tables, exceptions and references are preserved.
- Publication scope and classification are valid.
- The batch is complete for the documents it replaces.

Only then should the active serving state be modified.

## **23. Stage G — Publish incrementally with Delta **`MERGE`

A common mistake is to append newly generated chunks while leaving obsolete chunks active.

For a changed document, the intended operation is:

**Replace that document's complete active chunk set without deleting unrelated documents.**

A document-scoped `MERGE` can implement that behavior.

```sql
MERGE INTO banking.serving.active_policy_chunks t

USING (
    SELECT *
    FROM banking.prepared.staged_active_chunks
    WHERE document_id = 'HOME-LOAN-POLICY'
) s

ON t.chunk_id = s.chunk_id

WHEN MATCHED THEN
    UPDATE SET *

WHEN NOT MATCHED THEN
    INSERT *

WHEN NOT MATCHED BY SOURCE
    AND t.document_id = 'HOME-LOAN-POLICY'
THEN DELETE;

```

### **Preconditions**

This operation assumes:

- The staged dataset is a complete replacement for that document.
- Staging and target columns are compatible.
- Staging chunk IDs are unique.
- The affected document ID is trusted and correctly scoped.
- The required validation has completed.

The `WHEN NOT MATCHED BY SOURCE` condition is deliberately restricted to the affected document.

Without that restriction, a partial batch could delete unrelated records.

### **A critical deletion edge case**

If a document is withdrawn and produces zero replacement chunks, the pipeline still needs an explicit retirement operation.

Otherwise, an absent source row can leave its old index records active.

Databricks supports Delta `MERGE` operations for controlled insert/update/delete behavior. The implementation must define the replacement scope correctly.

# **Part VI — AI Search Indexing and Retrieval**

## **24. Choosing the index strategy**

Databricks AI Search supports two primary index ownership patterns.

| Index type                 | Who manages data updates?                 | Typical fit                                    |
| -------------------------- | ----------------------------------------- | ---------------------------------------------- |
| Delta Sync index           | Synchronizes from an upstream table       | Governed Delta-based RAG pipeline              |
| Direct Vector Access index | Application upserts/deletes index records | Systems requiring explicit direct index writes |

Our banking reference implementation uses a Delta Sync index because we already have governed, versioned source records in Delta Lake.

### **Managed versus self-managed embeddings**

A Delta Sync index can generate embeddings from a configured text column or index vectors precomputed by the application.

| Dimension               | Managed embeddings               | Self-managed embeddings       |
| ----------------------- | -------------------------------- | ----------------------------- |
| Document embedding      | Databricks-managed               | Custom pipeline               |
| Query embedding         | Integrated with compatible model | Application-managed           |
| Operational simplicity  | Generally higher                 | More responsibility           |
| Custom model behavior   | Supported options                | Greater control               |
| Source text persistence | Required                         | Recommended alongside vector  |
| Model migration         | Reindex/re-embed as needed       | Recompute vectors and migrate |

For this teaching example, managed embeddings are the simpler starting choice.

## **25. Create a Delta Sync index**

Install the SDK in a Databricks notebook:

```bash
%pip install databricks-ai-search
```

Restart Python if the environment requires it.

Then create an index:

```python
import os
from databricks.ai_search.client import AISearchClient

client = AISearchClient()

index = client.create_delta_sync_index(
    endpoint_name=os.environ["AI_SEARCH_ENDPOINT"],
    source_table_name="banking.serving.active_policy_chunks",
    index_name="banking.serving.policy_search_index",
    pipeline_type="TRIGGERED",
    primary_key="chunk_id",
    embedding_source_column="chunk_to_embed",
    embedding_model_endpoint_name=os.environ["EMBEDDING_ENDPOINT"],
    columns_to_sync=[
        "document_id",
        "document_version",
        "chunk_to_retrieve",
        "source_uri",
        "product_type",
        "approval_status",
        "effective_from",
        "effective_to",
        "classification",
    ],
)
```

This uses the documented Databricks AI Search Python SDK pattern. It assumes an existing compatible standard endpoint, a supported embedding endpoint, and sufficient privileges. 

### **Important production detail**

Index creation is a provisioning operation, not a step to repeat on every ingestion batch.

After initial creation, retrieve the existing index and synchronize its current source.

### **Column-selection principle**

Only include fields needed for retrieval, filtering, and provenance.

Unnecessary columns increase indexed metadata and may expose information that the retrieval system does not need.

## **26. Triggered versus Continuous synchronization**

| Property                    | Triggered sync                            | Continuous sync             |
| --------------------------- | ----------------------------------------- | --------------------------- |
| Activation                  | Explicit operation                        | Ongoing synchronization     |
| Appropriate for             | Controlled policy releases, batch updates | Frequently updated sources  |
| Freshness                   | Depends on trigger and completion         | Lower typical lag, not zero |
| Operational cost            | Often easier to control                   | Ongoing resources           |
| Standard endpoints          | Supported                                 | Supported                   |
| Storage-optimized endpoints | Supported                                 | Not supported               |

The current Databricks documentation confirms that standard endpoints support incremental Triggered and Continuous synchronization, while storage-optimized endpoints support Triggered mode only. 

### **Synchronize an existing index**

```python
index = client.get_index(
    index_name="banking.serving.policy_search_index"
)
index.sync()
```

This initiates the synchronization.

**Do not treat the return of **`sync()`** alone as proof that the index has completed its update or that the correct policy can be retrieved.**

A production publication workflow should inspect sync status and execute retrieval smoke tests.

## **27. Query the index with hybrid retrieval**

Our employee asks:

> Which documents must self-employed mortgage applicants provide?

```python
question = (
    "Which documents must self-employed "
    "mortgage applicants provide?"
)
results = index.similarity_search(
    query_text=question,
    query_type="HYBRID",
    columns=[
        "chunk_id",
        "document_id",
        "document_version",
        "chunk_to_retrieve",
        "source_uri",
    ],
    filters={
        "product_type": "HOME_LOAN",
        "approval_status": "APPROVED",
    },
    num_results=5,
)
```

This filter format applies to a standard AI Search endpoint.

For storage-optimized endpoints, the SDK uses a different SQL-like filter-string interface. 

### **Why hybrid?**

This corpus contains both conceptual policy questions and exact banking terminology.

Hybrid retrieval combines lexical and semantic signals, making it a useful candidate.

It is not automatically best for every query.

The retrieval strategy must be evaluated.

### **Security warning**

The example's product and approval filters do **not** constitute complete authorization.

A trusted system must determine the requesting user's actual permitted retrieval scope.

If employee-specific access cannot be enforced correctly in this shared index, use an architecture with an appropriate access boundary before exposing sensitive content.

## **28. Add reranking where justified**

A reranker reevaluates retrieved candidates and improves their ordering.

A candidate set may contain:

- Documentation requirements for employed applicants.
- Documentation requirements for self-employed applicants.
- General eligibility text.
- Exception procedures.

A reranker may help promote the self-employed requirement to the top.

The current Python SDK supports a built-in reranker through `DatabricksReranker`. 

```python
from databricks.ai_search.reranker import DatabricksReranker

results = index.similarity_search(
    query_text=question,
    query_type="HYBRID",
    columns=[
        "chunk_id",
        "document_id",
        "chunk_to_retrieve",
        "source_uri",
    ],
    filters={
        "product_type": "HOME_LOAN",
        "approval_status": "APPROVED",
    },
    num_results=5,
    reranker=DatabricksReranker(
        columns_to_rerank=[
            "chunk_to_retrieve"
        ]
    ),
)
```

### **What reranking cannot do**

It cannot recover a crucial exception passage that was never included in the candidate set.

If evidence coverage is low, improve first-stage retrieval, source preparation, or context expansion.

Reranking may also increase latency and processing costs.

Evaluate its contribution before enabling it by default.

# **Part VII — Quality Gates Throughout the Pipeline**

## **29. Why one final quality test is insufficient**

Imagine a retrieved answer is wrong.

Possible root causes include:

- The document was never ingested.
- OCR misread a monetary value.
- Cleaning deleted a footnote.
- Chunking separated a rule from its exception.
- The embedding model failed to match a query.
- The search index remained stale.
- A metadata filter selected an incorrect version.
- Reranking prioritized the wrong applicant type.
- The LLM misinterpreted correct evidence.

An end-to-end failure tells us the outcome was unacceptable.

It does not necessarily tell us which component caused it.

A robust architecture therefore introduces quality gates at multiple boundaries.

## **30. The quality-gate matrix**

| Gate             | Verification                               | Example failure             |
| ---------------- | ------------------------------------------ | --------------------------- |
| G1 — Source      | Identity, approval, format, classification | Unapproved PDF ingested     |
| G2 — Parsing     | Page coverage, table structure, errors     | Scanned page omitted        |
| G3 — Cleaning    | Critical content preservation              | Exception footnote deleted  |
| G4 — Chunking    | Coherence, model limits, provenance        | Table header separated      |
| G5 — Persistence | Unique IDs, valid metadata                 | Duplicate chunks            |
| G6 — Publication | Version, dates, authorization scope        | Superseded policy active    |
| G7 — Index       | Sync readiness, record presence            | New policy not queryable    |
| G8 — Retrieval   | Recall, precision, ranking                 | Wrong category ranked first |
| G9 — End-to-end  | Groundedness, citation accuracy            | Unsupported final answer    |

The meaning of a quality gate

**Candidate data**

**Validation**

**Pass**

Advance to the next stage

**Fail**

Block, quarantine or escalate

The exact gate behavior should depend on business impact.

A blank decorative page may be excluded.

A missing mandatory legal clause may require publication to stop.

## **31. Technical versus semantic quality checks**

### **Technical checks**

These are relatively easy to automate.

- Required fields are non-null.
- Chunk IDs are unique.
- Chunk text is not empty.
- Effective dates are valid.
- Embedding input length is within model limits.
- Every published record has a source ID.

### **Structural checks**

These verify document relationships.

- Tables retain row/column meaning.
- Section headings remain associated with paragraphs.
- Footnotes remain linked to relevant clauses.
- Procedural steps preserve order.
- Page references resolve to actual source content.

### **Semantic checks**

These require understanding the meaning of evidence.

- Did the correct tenure value survive extraction?
- Was the exception preserved?
- Did normalization change negation?
- Did a table value become associated with the wrong applicant category?
- Does an extracted policy claim match the original document?

Technical checks are necessary, but they are not sufficient.

## **32. Lakeflow quality expectations**

Databricks Lakeflow Spark Declarative Pipelines supports expectations that can warn, drop, or fail on invalid data. 

Example pipeline-source code:

```python
from pyspark import pipelines as dp

@dp.materialized_view(
    name="validated_policy_chunks"
)
@dp.expect_or_fail(
    "has_chunk_id",
    "chunk_id IS NOT NULL",
)
@dp.expect_or_fail(
    "has_retrieval_text",
    "chunk_to_retrieve IS NOT NULL "
    "AND length(trim(chunk_to_retrieve)) > 0",
)
@dp.expect_or_fail(
    "has_embedding_text",
    "chunk_to_embed IS NOT NULL "
    "AND length(trim(chunk_to_embed)) > 0",
)
def validated_policy_chunks():
    return spark.read.table(
        "banking.prepared.staged_active_chunks"
    )
```

This is code for a Lakeflow pipeline definition, not an ordinary Python script that creates a table immediately when called.

### **Why fail instead of drop?**

If a policy chunk has no source evidence, silently dropping it could leave the resulting policy incomplete.

For mandatory evidence, it may be safer to stop publication.

For harmless empty decorative elements, exclusion can be appropriate.

### **Critical limitation**

An expectation checking that text is nonempty does not prove the correct policy text is present.

Semantic validation requires additional checks or reviewed evaluation cases.

# **Part VIII — Evaluation and Production Acceptance**

## **33. Build a banking retrieval evaluation dataset**

A strong RAG pipeline needs a representative dataset of questions and verified supporting evidence.

For our fictional bank:

| Query                           | Required evidence              | Risk to detect          |
| ------------------------------- | ------------------------------ | ----------------------- |
| What is the maximum tenure?     | Current tenure rule            | Wrong numeric threshold |
| Are exceptions possible?        | Main rule plus exception       | Missing qualification   |
| What do business owners submit? | Self-employed documentation    | Paraphrase mismatch     |
| What does HL-POL-0042 say?      | Exact policy identifier        | Wrong document          |
| What applied in June 2025?      | Historically effective version | Wrong date              |
| Who approves an exception?      | Approval procedure             | Wrong authority         |
| What is an unpublished rule?    | No approved evidence           | Unsupported answer      |

Ground truth should be labeled by source document, section and required facts—not only by unstable chunk IDs.

Changing chunking configurations can change chunk identifiers while preserving the same relevant source passages.

## **34. Evaluate at the correct level**

### **Retrieval Recall\@K**

\\[ \operatorname{Recall\@K} = \frac{\text{Known relevant evidence found in top K}} {\text{All known relevant evidence}} \\]

Useful for determining whether required passages are found.

### **Precision\@K**

\\[ \operatorname{Precision\@K} = \frac{\text{Relevant results in top K}}{K} \\]

Useful for detecting irrelevant context.

### **Mean Reciprocal Rank**

\\[ MRR=\frac1N\sum\_{i=1}^{N}\frac1{r_i} \\]

Where \\(r_i\\) is the rank of the first relevant result for query \\(i\\); queries with no relevant result contribute zero.

Useful when the first relevant hit matters.

### **DCG and NDCG**

These evaluate graded relevance and result ordering.

Databricks' built-in AI Search retrieval-quality evaluation compares retrieval strategies using graded relevance and highlights DCG\@10 in its results dashboard. It is currently documented as a Beta feature. 

### **Additional banking metrics**

For our application, useful custom metrics include:

- Required-fact coverage.
- Correct policy-version rate.
- Citation-resolution rate.
- Material-exception preservation.
- Unauthorized evidence exposure rate.
- Index freshness.
- End-to-end supported-answer correctness.

A good retrieval ranking does not establish that the final LLM answer is correct.

## **35. Built-in evaluation versus curated evaluation**

Databricks AI Search can generate evaluation queries and compare ANN, hybrid, full-text, and reranked retrieval configurations.

This is valuable for rapidly identifying general retrieval weaknesses.

However, automatically generated questions may not cover important institutional cases.

For example, an ordinary synthetic evaluation set may not ask:

> Which policy applied during a short transition period when two approved versions had overlapping effective dates?

A manually curated banking evaluation set should contain difficult authority, exception, temporal, and authorization cases.

### **Evaluation layers**

| Layer                                     | Main purpose                                 |
| ----------------------------------------- | -------------------------------------------- |
| Automatically generated search evaluation | Broad comparison of retrieval configurations |
| Curated domain evaluation                 | Banking terminology, tables, policy versions |
| Security evaluation                       | Verify forbidden sources cannot be exposed   |
| End-to-end RAG evaluation                 | Grounded answers, citations, abstention      |
| Production monitoring                     | Detect behavior changes after deployment     |

Use all relevant layers rather than relying on a single score.

## **36. Illustrative architecture comparison**

Suppose we compare three candidate pipelines.

Recall\@5

Precision\@5

0%25%50%75%100%Basic PDF + fixed chunksStructured + hybridStructured + reranker

Illustrative measurements only. No Databricks workload has been evaluated or executed.

The third configuration appears strongest on these synthetic metrics.

But before choosing it, we still need:

- Full end-to-end latency measurements.
- Index and model cost estimates.
- Policy-version correctness.
- Authorization verification.
- Failure handling.
- Operational readiness.

### **Why the highest retrieval score is not enough**

Suppose the reranker improves Precision\@5 by eight points but causes the application to exceed its mandatory latency limit.

It may not be acceptable for that particular interface.

Or suppose a high-scoring configuration still retrieves one unauthorized document in a test.

That is a security failure regardless of its average relevance.

**Mandatory constraints are gates, not optional weighted preferences.**

# **Part IX — Incremental Updates, Deletions, and Freshness**

## **37. Four kinds of changes**

A production knowledge base must respond differently to different changes.

| Change                            | Appropriate action                                                        |
| --------------------------------- | ------------------------------------------------------------------------- |
| New policy document               | Parse, validate, publish eligible chunks                                  |
| Existing document content revised | Reprocess changed content and replace affected chunks                     |
| Approval/effective date changes   | Update eligibility and serving metadata                                   |
| Document withdrawn                | Retire from active search; preserve or delete history according to policy |

A fifth event is important:

**Preparation algorithm changed.**

If the chunker or embedding model changes, the source document may be unchanged but the derived retrieval representation needs rebuilding.

### **Change-detection principle**

Track both:

- Source content revision.
- Transformation/model configuration revision.

Do not rely only on file modification time.

## **38. Change Data Feed**

Delta Lake Change Data Feed exposes supported row-level inserts, updates and deletes.

For example:

```text
insert
update_preimage
update_postimage
delete
```

The current Databricks platform supports both explicitly configured legacy CDF and automatic CDF on eligible tables with appropriate row tracking and runtime support. 

### **Why this matters**

A source synchronization process must propagate removals.

If policy v3 is removed from the current serving table, the index should eventually stop returning its chunks after successful synchronization.

An ingestion pipeline that only appends new chunks can leave obsolete content searchable.

### **CDF caveat**

CDF is subject to history retention.

It is not a substitute for an independent durable audit history when longer retention is required.

A consumer that falls behind available CDF history needs a defined recovery path, potentially including a fresh snapshot.

## **39. Source commit versus index readiness**

Consider a fictional update:

Illustrative policy publication timeline

1. **10:00 — Policy approved**

   Trusted business approval recorded
2. **10:03 — Active Delta table updated**

   New chunks committed transactionally
3. **10:05 — Index synchronization starts**

   AI Search processes source changes
4. **10:07 — Index verified**

   Correct policy is found; obsolete one is absent
5. **10:08 — Release declared ready**

   Application uses the verified retrieval state

All timings are hypothetical and not Databricks performance guarantees.

The Delta table may be current before the index becomes current.

That creates a freshness gap.

### **Two useful metrics**

\\[ \text{Index sync lag} = t\_{\text{queryable}}-t\_{\text{Delta commit}} \\]

\\[ \text{Publication delay} = t\_{\text{ready}}-t\_{\text{approval}} \\]

These measure different parts of the lifecycle.

### **Strict release requirements**

For high-impact policy updates, consider versioned index preparation, retrieval verification, and a controlled switch in application configuration.

This is especially useful when source schema, embedding models, or chunking methods change substantially.

## **40. Blue/green index migration**

Suppose we're replacing a fixed-size chunker with structure-aware chunking and a new embedding model.

The new index must be prepared using compatible embeddings.

Index A

Current chunker + embedding model

Index B

New chunker + embedding model

**Evaluate Index B against Index A**

Quality · Governance · Latency · Cost · Source coverage

**Switch after acceptance**

Retain rollback capability as required

### **Benefits**

- Production retrieval remains available during preparation.
- New schema and embeddings can be evaluated.
- Rollback can be easier.
- Invalid or incomplete indexes can be rejected before use.

### **Costs**

Two sets of index resources may coexist temporarily.

That is an operational trade-off, not a free reliability mechanism.

# **Part X — Security, Lineage, and Production Operations**

## **41. Governance must propagate through transformations**

Consider a restricted document in the raw volume.

If its classification is lost during chunking, the active search table may no longer contain the information required to enforce access boundaries.

The source data pipeline must therefore carry relevant governance metadata forward.

```mermaid
flowchart TD
    A["Original Document Classification"] --> B["Parsed Document Metadata"]
    B --> C["Chunk Metadata"]
    C --> D["Serving Record"]
    D --> E["Index Scope and Authorization"]
```

### **Source provenance versus platform lineage**

Unity Catalog captures lineage for supported operations and can help identify table and column dependencies. 

But a generated answer also needs row-level source provenance.

| Platform lineage                                     | Citation provenance                              |
| ---------------------------------------------------- | ------------------------------------------------ |
| Tracks upstream/downstream assets                    | Tracks specific source evidence                  |
| Useful for change impact                             | Useful for answer verification                   |
| Often captured through supported platform operations | Must be retained by document/chunk pipeline      |
| Table, column and workflow level                     | Document, version, section, page and chunk level |

Both are important.

## **42. Operational monitoring**

A production RAG ingestion pipeline should monitor more than successful job execution.

| Metric                               | Why it matters               |
| ------------------------------------ | ---------------------------- |
| Number of new/revised documents      | Workload visibility          |
| Parsing failure rate                 | Missing source knowledge     |
| Low-quality page count               | OCR/layout risk              |
| Required-content preservation        | Semantic correctness         |
| Number of duplicate chunk IDs        | Source identity risk         |
| Unexpected active chunk-count change | Accidental addition/deletion |
| Index synchronization lag            | Freshness                    |
| Recall\@K regression                 | Retrieval coverage           |
| Citation-resolution rate             | Evidence integrity           |
| p95 retrieval latency                | User experience              |
| Embedding/index processing costs     | Operating efficiency         |
| Unauthorized retrieval attempts      | Security                     |

### **Failure classification**

Distinguish:

- Technical failure.
- Source-quality failure.
- Business-authority failure.
- Security failure.
- Retrieval-quality failure.

A retry is suitable for some transient infrastructure failures.

A policy approval conflict should not be resolved by endlessly retrying the same processing code.

## **43. Recovery and idempotency**

Suppose an ingestion job fails after producing chunks but before updating the search index.

On retry, it should not create duplicate chunks.

Useful mechanisms include:

- Deterministic chunk IDs.
- Source-revision tracking.
- Validated Delta `MERGE`.
- Processed-batch checkpoints.
- Explicit publication status.
- Repeatable index synchronization.
- Post-sync validation.

### **Example state model**

```mermaid
flowchart TD
    S1["DISCOVERED"] --> S2["PARSED"]
    S2 --> S3["CLEANED"]
    S3 --> S4["CHUNKED"]
    S4 --> S5["VALIDATED"]
    S5 --> S6["PUBLISHED_TO_DELTA"]
    S6 --> S7["INDEX_SYNCED"]
    S7 --> S8["RETRIEVAL_VERIFIED"]
```

These are proposed internal ingestion states, not official Databricks job states.

A failed document may require:

```text
QUARANTINED
```

rather than silently disappearing.

### **Important consistency nuance**

Publishing a Delta update and completing AI Search synchronization are separate operations.

They are not automatically one cross-service atomic transaction.

For strict consistency requirements, use release coordination, verified readiness, or versioned index switching.

# **Part XI — Architecture Trade-offs and Production Readiness**

## **44. Managed versus custom preparation**

| Dimension                      | Managed `ai_parse_document` + `ai_prep_search` | Custom Python/PySpark                       |
| ------------------------------ | ---------------------------------------------- | ------------------------------------------- |
| Time to initial pipeline       | Often lower                                    | More implementation effort                  |
| Complex document layout        | Managed structure-aware processing             | Depends on chosen libraries                 |
| Chunk boundaries               | Managed semantics                              | Greater control                             |
| Specialized banking exceptions | Requires validation and supplementary logic    | Can implement domain-specific rules         |
| Operational ownership          | More managed functionality                     | More engineering responsibility             |
| Change reproducibility         | Version configuration and retain outputs       | Version code, dependencies and outputs      |
| Cost structure                 | Managed AI Function usage                      | Compute, libraries and optional models      |
| Platform integration           | Native Databricks integration                  | Flexible integration                        |
| Best fit                       | Supported general RAG workflows                | Specialized requirements or tighter control |

A managed capability should not be chosen simply because it exists.

A custom implementation should not be chosen merely because it offers more knobs.

Use the simplest pipeline that achieves the required source fidelity, retrieval quality, governance and operating constraints.

## **45. Quality versus cost versus latency**

Suppose three architectures produce these fictional measurements:

| Architecture                        | Recall\@5 | p95 retrieval latency | Relative preparation cost |
| ----------------------------------- | --------- | --------------------- | ------------------------- |
| A — Basic parsing + fixed chunks    | 76%       | 150 ms                | Low                       |
| B — Structured parsing + hybrid     | 91%       | 230 ms                | Medium                    |
| C — Structured + hybrid + reranking | 94%       | 620 ms                | Higher                    |

Illustrative values only, not measurements of Databricks products.

If the business requires at least 90% Recall\@5 and p95 retrieval latency below 400 ms, B is the only one of these hypothetical candidates that meets both constraints.

C achieves higher recall but violates the latency target.

A is faster and cheaper but fails the quality target.

### **The architectural principle**

**The best system is the simplest one that satisfies all mandatory requirements.**

More expensive parsing, more chunks, more embeddings, or more reranking do not automatically produce a better production design.

## **46. Production-readiness checklist**

Production RAG data readiness

0/11 reviewed

Source authority

Approved, classified, versioned documents

Parsing

Coverage, layout, table and OCR validation

Cleaning

Business meaning and exceptions preserved

Chunking

Coherent boundaries, token limits, provenance

Persistence

Unique IDs, validated Delta operations

Publication

Current eligible versions and scoped access

Indexing

Compatible embeddings and synchronized index

Retrieval

Evaluated recall, precision and ranking

Security

Unauthorized content excluded from model context

Operations

Monitoring, recovery, cost and latency controls

Lifecycle

Versioned changes and rollback path

Personal study/review tracker; checking a box does not establish actual production compliance.Reset

# **Part XII — Domain 2 Certification Reasoning**

## **47. Map every exam objective to the correct design decision**

| Official Domain 2 objective         | What the scenario is really testing                                     |
| ----------------------------------- | ----------------------------------------------------------------------- |
| Apply chunking strategy             | Select boundaries according to document structure and token constraints |
| Filter extraneous content           | Remove noise while preserving important information                     |
| Choose Python package               | Match parser/OCR capability to source format                            |
| Write chunks to Delta/Unity Catalog | Transform records, validate schema and persist governed data            |
| Evaluate retrieval                  | Measure whether relevant evidence is found and ranked appropriately     |

These five objectives form a connected pipeline.

The exam may describe a failure at one stage and ask for the most appropriate corrective action.

A strong answer identifies the stage responsible rather than changing unrelated components.

## **48. Worked exam patterns**

| Scenario                                          | Most appropriate reasoning                                    |
| ------------------------------------------------- | ------------------------------------------------------------- |
| Source is scanned JPEG                            | Use OCR or image-capable document parsing                     |
| Source is HTML with navigation noise              | Extract main content and filter irrelevant page elements      |
| Long legal document has section headings          | Structure-aware chunking with token-aware fallback            |
| A table loses column associations                 | Preserve structural table relationships                       |
| A chunk exceeds the embedding limit               | Re-chunk or select a compatible embedding model               |
| Existing chunks must be governed                  | Write structured rows into Unity Catalog-managed Delta tables |
| Batch retries create duplicate chunks             | Use deterministic identities and idempotent writes            |
| Policy update leaves old chunks searchable        | Remove obsolete active records and synchronize index          |
| Search retrieves wrong policy version             | Correct source applicability and metadata constraints         |
| Paraphrased questions are not matching            | Evaluate semantic retrieval and embedding suitability         |
| Exact identifiers are missed                      | Test lexical or hybrid search                                 |
| Relevant candidate is retrieved but ranked poorly | Evaluate reranking                                            |
| Important evidence is never retrieved             | Improve source coverage or first-stage recall                 |
| Top results contain substantial noise             | Evaluate Precision\@K and ranking                             |
| Need graded ranking evaluation                    | Use DCG/NDCG                                                  |
| Need to measure evidence coverage                 | Use Recall\@K and required-fact coverage                      |

### **Common exam traps**

**Trap 1: Fix everything with a stronger LLM.** A generation model cannot reliably recover facts that were lost during parsing or never retrieved.

**Trap 2: Treat embedding similarity as truth.** Similarity does not establish the correct policy version, exact value, or authorization.

**Trap 3: Assume valid Delta writes guarantee correct RAG data.** Transactional correctness and semantic correctness are different.

**Trap 4: Assume a synchronized index is automatically ready for production.** Test retrieval and source applicability.

**Trap 5: Treat deduplication as deleting similar policies.** Different approved versions may legitimately contain similar wording with materially different requirements.

**Trap 6: Assume reranking fixes missing candidates.** It only evaluates the candidates it receives.

**Trap 7: Confuse source retention with search eligibility.** A superseded policy may need to remain in historical storage while being excluded from current answers.

**Trap 8: Ignore access controls in a retrieval system.** Data governance is necessary throughout preparation and serving.

# **Part XIII — Domain 2 Consolidated Mental Model**

## **49. The full source-to-answer lifecycle**

```mermaid
flowchart TD
    D1["1. Select Authoritative Sources"] --> D2["2. Parse Text, Tables & Layout"]
    D2 --> D3["3. Clean Noise Conservatively"]
    D3 --> D4["4. Chunk with Token Boundaries"]
    D4 --> D5["5. Enrich with Provenance & Headings"]
    D5 --> D6["6. Persist to Versioned Delta Lake"]
    D6 --> D7["7. Govern with Unity Catalog"]
    D7 --> D8["8. Embed via Compatible Models"]
    D8 --> D9["9. Index via Delta Sync"]
    D9 --> D10["10. Retrieve via Hybrid + Reranker"]
    D10 --> D11["11. Evaluate Relevance & Recall"]
    D11 --> D12["12. Maintain via CDF Incremental Updates"]
```

**1. Select**

Identify authoritative, permitted source documents

**2. Parse**

Recover text, tables, reading order and layout

**3. Clean**

Remove verified noise while preserving meaning

**4. Chunk**

Create coherent, token-compatible retrieval units

**5. Enrich**

Attach provenance, headings and metadata

**6. Persist**

Write versioned records into Delta Lake

**7. Govern**

Apply source eligibility and access policy

**8. Embed**

Use compatible embedding model configurations

**9. Index**

Build and synchronize AI Search

**10. Retrieve**

Filter, search and rerank candidates

**11. Evaluate**

Measure evidence coverage, relevance and answer quality

**12. Maintain**

Process revisions, deletions and regressions

The most important lesson from Domain 2 is that **retrieval quality is an end-to-end data-engineering property**.

A state-of-the-art embedding model cannot compensate for an omitted source document.

A perfectly synchronized index cannot correct a wrongly associated table row.

An excellent reranker cannot recover a clause absent from the candidate set.

And a fluent final answer does not demonstrate that the underlying policy was applicable or authorized.

## **50. Key Databricks capabilities to retain**

| Capability            | Architectural purpose                                    |
| --------------------- | -------------------------------------------------------- |
| Unity Catalog volumes | Govern original files                                    |
| `ai_parse_document`   | Reconstruct document content and structure               |
| `ai_prep_search`      | Produce context-enriched retrieval chunks                |
| Delta Lake            | Persist transactional, versioned records                 |
| Unity Catalog         | Govern supported data and AI assets                      |
| Delta `MERGE`         | Incrementally insert, update or retire chunk records     |
| Change Data Feed      | Expose supported row-level change events                 |
| Foundation Model APIs | Generate compatible embedding representations            |
| AI Search Delta Sync  | Maintain search representation from governed source data |
| Hybrid search         | Combine lexical and semantic signals                     |
| Reranking             | Improve the ordering of retrieved candidates             |
| AI Search evaluation  | Compare retrieval strategies and metrics                 |
| Lakeflow expectations | Apply automated data-quality constraints                 |
| Unity Catalog lineage | Trace supported data dependencies                        |

These capabilities are complementary.

They should be assembled according to the application's requirements rather than all enabled indiscriminately.

## **51. Official documentation**

[Official Generative AI Engineer Associate Exam Guide — March 2026](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Domain 2 objectives and examination scope

[ai_parse_document Documentation](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_parse_document?language=SQL\&utm_source=chatgpt.com)Structured document parsing, elements and layouts

[ai_prep_search Documentation](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_prep_search?trk=public_post_comment-text\&utm_source=chatgpt.com)Semantic chunking and context enrichment

[Delta Lake Change Data Feed](https://docs.databricks.com/aws/en/tables/features/change-data-feed?language=SQL\&utm_source=chatgpt.com)Incremental updates, change events and recovery considerations

[Create AI Search Endpoints and Indexes](https://docs.databricks.com/aws/en/ai-search/create-ai-search?utm_source=chatgpt.com)Delta Sync, managed embeddings and index synchronization

[Evaluate AI Search Retrieval Quality](https://docs.databricks.com/aws/en/ai-search/retrieval-quality-eval?utm_source=chatgpt.com)Built-in retrieval evaluations, relevance grades and ranking metrics

[Lakeflow Data Quality Expectations](https://docs.databricks.com/aws/en/ldp/expectations?utm_source=chatgpt.com)Warn, drop and fail behaviors

[Unity Catalog Lineage](https://docs.databricks.com/aws/en/data-governance/unity-catalog/data-lineage?utm_source=chatgpt.com)Source-to-target data lineage and impact analysis

## **Domain 2 — Complete**

**All seven Domain 2 lessons delivered**

2.1 — Document Structure, Parsing, and Content Extraction

2.2 — Cleaning, Normalization, and Filtering

2.3 — Chunking Strategies and Token-Aware Segmentation

2.4 — Delta Lake and Unity Catalog Retrieval Data

2.5 — Embeddings and Model Selection

2.6 — Retrieval Quality, Hybrid Search, and Reranking

2.7 — End-to-End Data Preparation and Production Readiness

100% of the planned Domain 2 teaching content delivered; practical proficiency and examination readiness have not been independently assessed.
