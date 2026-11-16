# **Domain 2 — Data Preparation**

## **Lesson 2.2: Cleaning, Normalization, and Filtering Extraneous Content**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.2

RAG Data Quality

Suggested study time: 4–6 hours, including implementation and architectural analysis

## **1. Purpose and certification alignment**

In Lesson 2.1, we learned how to extract structured content from PDFs, Word documents, HTML, scanned images, and complex layouts.

Now we address an equally important problem:

**How do we transform extracted content into clean, trustworthy knowledge without accidentally removing information that changes its meaning?**

The official March 2026 Databricks Generative AI Engineer Associate exam guide explicitly includes the objective:

> Filter extraneous content in source documents that degrades quality of a RAG application.

This is part of Domain 2 — Data Preparation, worth 14% of the examination.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26+1



Document cleaning affects the quality of every downstream stage:

\\[ \text{Parsing} \rightarrow \boxed{\text{Cleaning}} \rightarrow \text{Chunking} \rightarrow \text{Embeddings} \rightarrow \text{Retrieval} \rightarrow \text{Answer generation} \\]

A poor cleaning strategy can produce two opposite failures:

- **Under-cleaning:** Irrelevant headers, navigation links, duplicates, and artifacts interfere with retrieval.
- **Over-cleaning:** Important exceptions, numeric values, tables, and legal qualifications disappear.

Our guiding principle is:

**Remove or normalize representation noise while preserving business meaning, document relationships, and provenance.**

This lesson continues our synthetic Enterprise Banking Knowledge Assistant, using lending policies, underwriting procedures, mortgage forms, and financial statements.

## **2. Learning objectives**

By the end of Lesson 2.2, you should understand:

1. What constitutes extraneous content in a RAG knowledge base.
2. The difference between normalization, cleaning, filtering, and semantic transformation.
3. How to remove headers, footers, navigation, boilerplate, and PDF extraction artifacts.
4. How Unicode, punctuation, whitespace, and tokenization affect source integrity.
5. How to identify exact duplicates, near-duplicates, and legitimate policy revisions.
6. Why tables, footnotes, exceptions, and numeric values require special handling.
7. How to build Python, PySpark, and SQL cleaning transformations.
8. How to integrate cleaning into Unity Catalog-governed Delta Lake and Lakeflow pipelines.
9. How to evaluate cleaning quality and its effect on retrieval.
10. How to reason about exam scenarios and architectural trade-offs.

No knowledge checks or quizzes.

# **Part I — First Principles of Document Cleaning**

## **3. What is extraneous content?**

Extraneous content is material that does not contribute useful information to the intended retrieval task and may interfere with correct retrieval or answer generation.

Consider a policy document that was extracted as:

Raw extracted mortgage policy

EXAMPLE BANK — INTERNAL POLICY MANUAL — PAGE 12

**4.2 Loan Tenure Requirements**

The maximum home-loan tenure is 25 years.

Exceptions require separate authorization.

CONFIDENTIAL — PRINTED COPIES ARE UNCONTROLLED

Fictional document for teaching; not an actual bank policy.

Several parts have different semantic roles.

| Content                     | Role                   | Suggested treatment                       |
| --------------------------- | ---------------------- | ----------------------------------------- |
| Repeated manual title       | Source identification  | Retain as document metadata               |
| Page number                 | Provenance             | Retain as page metadata                   |
| Section heading             | Important context      | Preserve                                  |
| Tenure requirement          | Business rule          | Preserve exactly                          |
| Exception requirement       | Business qualification | Preserve exactly                          |
| Repeated footer             | May be boilerplate     | Remove from search text only if safe      |
| Confidential classification | Security metadata      | Preserve and enforce appropriate controls |

An important distinction emerges:

**Removing text from the embedding input is not the same as deleting information from the source record.**

A source's security classification, for example, may not need to be repeated in every embedded chunk, but it must remain available to the trusted authorization system.

## **4. Four different transformations**

These terms are related but not interchangeable.

### **4.1 Normalization**

Normalization changes representation while intending to preserve meaning.

Examples:

- Normalize newline conventions.
- Remove invisible formatting characters.
- Convert Unicode text to a consistent normalization form.
- Standardize certain spacing patterns.

### **4.2 Cleaning**

Cleaning identifies and corrects extraction artifacts.

Examples:

- Remove repeated decorative headers.
- Repair a verified word split across lines.
- Remove HTML scripts and navigation.
- Correct known encoding anomalies.

### **4.3 Filtering**

Filtering decides whether content should be included in a downstream dataset or representation.

Examples:

- Exclude empty pages from retrieval.
- Exclude approved-to-be-ignored navigation blocks.
- Exclude superseded policy versions from a *current-policy retrieval view*, while preserving them in governed storage.

### **4.4 Semantic transformation**

Semantic transformation changes how information is expressed.

Examples:

- Summarize a paragraph.
- Rewrite a table as prose.
- Expand abbreviations.
- Translate text.
- Replace terminology with synonyms.

These operations can be useful, but they are not harmless cleaning.

They may change the meaning and should be evaluated as content transformations.

### **Decision matrix**

| Operation                     | Typical risk                             | Reversible?                         |
| ----------------------------- | ---------------------------------------- | ----------------------------------- |
| Convert `\r\n` to `\n`        | Low                                      | Usually                             |
| Remove trailing spaces        | Low                                      | Usually                             |
| Remove repeated footer text   | Medium                                   | Only if original preserved          |
| Repair hyphenated line breaks | Medium                                   | Often ambiguous                     |
| Deduplicate policy sections   | High                                     | Requires identity/version awareness |
| Rewrite tables as prose       | High                                     | Can alter relationships             |
| Remove exceptions             | Unacceptable                             | Business meaning lost               |
| Replace monetary figures      | Unacceptable without verified correction | Financial facts changed             |

The core design goal is **meaning-preserving transformation with explicit traceability**.

## **5. Why cleaning affects retrieval**

Suppose an employee asks:

> What documents are required for self-employed mortgage applicants?

A search index contains three passages.

**Passage A — Relevant**

"Self-employed applicants must provide applicable tax assessments and business financial statements."

**Passage B — Repeated boilerplate**

"Mortgage Policy Manual. Example Bank. Confidential. For internal use only. Contact the policy team."

**Passage C — Parsing artifact**

"self em ployed docu ments ta x assess ment 4 3 policy page"

Passage B may appear on hundreds of pages.

Passage C contains recognizable fragments but poor textual structure.

If these are indexed indiscriminately:

- The index contains redundant content.
- Keyword matching can be distorted.
- Embeddings may reflect artifacts rather than actual meaning.
- Retrieved results may waste context-window space.
- The LLM receives less useful evidence.
- Latency and processing cost can increase.

Cleaning helps make the retrieval corpus better aligned with the information users actually need.

### **But cleaning can also degrade retrieval**

If we remove the word *self-employed* because it appears frequently, the remaining passage may become ambiguous:

> Applicants must provide tax assessments and business financial statements.

The rule's intended subject has been lost.

This is why cleaning rules should be based on document structure and meaning, not solely token frequency.

# **Part II — Removing Boilerplate, Headers, and Footers**

## **6. What is boilerplate?**

Boilerplate is repeated standardized content that appears across documents or pages.

Examples include:

- Repeated publication notices.
- Decorative titles.
- Corporate website navigation.
- Generic contact information.
- Document-management banners.
- Print-control footers.
- Repeated disclaimer blocks.

However, legal disclaimers and confidentiality notices can be materially important.

The correct treatment depends on their purpose.

### **6.1 Repetition is a signal, not proof of irrelevance**

Suppose every page begins:

```
EXAMPLE BANK — HOME LOAN POLICY MANUAL
```

This is probably a repeating page header.

But suppose every section also contains:

```
Exceptions require separate written approval.
```

That statement may be repeated because it is an important business rule.

Removing every repeated sentence would be unsafe.

### **6.2 Structural identification**

A layout-aware parser can identify a page header or footer explicitly.

Databricks `ai_parse_document` version 2.0 produces element types such as:

- `page_header`
- `page_footer`
- `page_number`
- `section_header`
- `footnote`
- `table`
- `text`

The result also includes element content, confidence, and page-location information. Tables are represented as HTML.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This is more reliable than treating all repeated lines as equivalent.

### **6.3 Recommended strategy**

Prefer the following decision order:

1. Identify element type using parser structure.
2. Check whether the content carries business or regulatory significance.
3. Retain essential content and metadata.
4. Exclude verified boilerplate only from the intended search representation.
5. Keep the original parsed record for audit and reprocessing.

### **Example element filtering**

```
def should_include_in_search(element):
    excluded_types = {
        "page_header",
        "page_footer",
        "page_number"
    }

    return element["type"] not in excluded_types
```

This is a **teaching baseline**, not a universal production policy.

Real page headers may contain a policy identifier or effective date that should instead be retained as metadata.

Page footers can contain critical notes.

Do not deploy this rule blindly without evaluating the source corpus.

## **7. Detecting repeated headers across pages**

For a simple parser that does not provide layout types, the application may use page-level frequency analysis.

Suppose five pages begin with:

```
Example Bank — Lending Policy Manual
```

A heuristic can identify the first line of each page and count repetition.

```

from collections import Counter

pages = [
    "Example Bank — Policy Manual\nSection 1\n...",
    "Example Bank — Policy Manual\nSection 2\n...",
    "Example Bank — Policy Manual\nSection 3\n..."
]

def first_nonempty_line(page_text: str) -> str | None:
    for line in page_text.splitlines():
        line = line.strip()
        if line:
            return line
    return None

candidates = [
    first_nonempty_line(page)
    for page in pages
]

counts = Counter(
    line for line in candidates
    if line is not None
)

print(counts)

```

This identifies repeated candidate lines.

It does not determine whether they are safe to remove.

A production algorithm should also consider:

- Physical page position.
- Font and layout role.
- Cross-page frequency.
- Document type.
- Business-content exceptions.
- Metadata extraction.

### **Exam principle**

If a question describes repeated page headers degrading RAG retrieval, removing or excluding those extraneous headers is generally appropriate.

But if the content defines a business condition or exception, preserving it takes priority.

# **Part III — HTML Noise and PDF Extraction Artifacts**

## **8. HTML cleaning**

HTML pages often contain information unrelated to the document's actual purpose.

Examples include:

- Navigation bars.
- Cookie notices.
- Site search controls.
- Advertisements.
- Social-media links.
- Scripts and CSS.
- Repeated corporate footers.

Consider a fictional banking web page:

```
<html>
  <body>
    <nav>Home | Products | Contact | Careers</nav>
    <main>
      <h1>Mortgage Eligibility</h1>
      <p>Applicants must provide income evidence.</p>
    </main>
    <footer>Contact us | Privacy | Terms</footer>
  </body>
</html>
```

Calling `soup.get_text()` on the whole document may extract both the policy and navigation.

The ideal output for semantic retrieval is closer to:

```
Mortgage Eligibility

Applicants must provide income evidence.
```

### **8.1 Python implementation with Beautiful Soup**

```

from bs4 import BeautifulSoup

def extract_main_html(html: str) -> str:
    soup = BeautifulSoup(html, "html.parser")

    for tag in soup(
        ["script", "style", "noscript"]
    ):
        tag.decompose()

    main = soup.find("main")

    if main is None:
        main = soup.find("article")

    if main is None:
        raise ValueError(
            "Main content could not be identified"
        )

    for tag in main.select(
        "nav, footer, aside"
    ):
        tag.decompose()

    return main.get_text(
        separator="\n",
        strip=True
    )

```

The function deliberately fails when it cannot identify the main document body.

This is often safer than silently indexing an entire page containing unrelated material.

### **8.2 Why preserve the HTML tree before flattening?**

Suppose the page contains a policy table.

```
<table>
  <tr>
    <th>Applicant</th>
    <th>Required evidence</th>
  </tr>
  <tr>
    <td>Self-employed</td>
    <td>Tax assessments</td>
  </tr>
</table>
```

Flattening it immediately may lose header-to-cell relationships.

A more robust parser should extract the table as a structured element or as normalized rows.

For example:

```
{
  "applicant_type": "SELF_EMPLOYED",
  "required_evidence": "Tax assessments"
}
```

That transformation requires preserving the original table and verifying the field mapping.

### **8.3 Avoid excessive HTML deletion**

An `<aside>` element may contain an important legal notice rather than irrelevant navigation.

A CSS class named `footer` may represent a footnote within the policy.

Therefore, selectors such as `nav`, `footer`, and `aside` are starting heuristics, not universally safe semantic rules.

## **9. PDF extraction artifacts**

PDF parsing can introduce artifacts that do not reflect the author's intended text.

Typical examples include:

| Artifact             | Extracted form                        | Intended form            |
| -------------------- | ------------------------------------- | ------------------------ |
| Broken line          | `income veri\nfication`               | `income verification`    |
| Word hyphenation     | `eligibil-\nity`                      | `eligibility`            |
| Broken ligature      | `ﬁnancial`                            | `financial`              |
| Column mixing        | Income and tenure clauses interleaved | Separate ordered clauses |
| Page transition      | Rule separated from exception         | Connected policy context |
| Repeated page number | `12` within every paragraph           | Page metadata            |

Some problems can be repaired with deterministic rules.

Others require layout-aware reprocessing.

### **9.1 Safe line-break normalization**

Consider:

```
Applicants must provide
income documentation
before approval.
```

For a plain paragraph, combining the lines into a sentence is reasonable:

```
Applicants must provide income documentation before approval.
```

But the same operation is unsafe for a list:

```
Required documents:
- Identity document
- Income assessment
- Application form
```

Replacing every newline with a space would destroy the list structure.

### **9.2 Hyphenation is ambiguous**

Consider:

```
The applicant must provide docu-
mentation.
```

Removing the line-break hyphen gives:

```
The applicant must provide documentation.
```

But consider:

```
An up-to-
date valuation is required.
```

The intended text may be:

```
An up-to-date valuation is required.
```

Blindly removing the hyphen would produce `uptodate`, which is wrong.

For this reason, hyphen repair should use a verified language-aware rule or preserve ambiguity for review.

### **9.3 Layout errors need structural solutions**

Suppose a two-column PDF is extracted in this order:

```
Column 1 line 1
Column 2 line 1
Column 1 line 2
Column 2 line 2
```

A whitespace-cleaning function cannot reliably reconstruct the original reading order.

This requires a parser that preserves column and layout relationships.

**Do not use regular expressions to solve fundamentally structural parsing errors.**

# **Part IV — Unicode, Whitespace, and Text Normalization**

## **10. Unicode fundamentals**

Unicode provides a system for representing characters across languages and writing systems.

Different Unicode sequences can sometimes display identically.

For example, an accented character may be stored as:

- One precomposed code point.
- A base character followed by a combining mark.

Unicode normalization can standardize these representations.

### **10.1 NFC normalization**

NFC performs canonical composition.

```
import unicodedata

def normalize_unicode(text: str) -> str:
    return unicodedata.normalize(
        "NFC",
        text
    )
```

NFC is a useful default for many text-processing tasks because it preserves canonical character equivalence without performing broader compatibility substitutions.

### **10.2 NFKC normalization**

NFKC performs compatibility normalization.

It can change some visually or typographically distinct character forms into common representations.

This can improve matching, but it may change information important to the source.

For regulated or legally significant documents, retaining the original representation is important.

### **NFC versus NFKC**

| Form | Main purpose                | Engineering caution                    |
| ---- | --------------------------- | -------------------------------------- |
| NFC  | Canonical normalization     | Usually relatively conservative        |
| NFD  | Canonical decomposition     | Different internal representation      |
| NFKC | Compatibility normalization | Can collapse meaningful distinctions   |
| NFKD | Compatibility decomposition | Can alter representation significantly |

Avoid applying aggressive normalization without first evaluating how it affects the relevant source documents.

## **11. Invisible characters and unusual whitespace**

Extracted documents may include:

- Nonbreaking spaces (`\u00A0`).
- Zero-width spaces (`\u200B`).
- Byte-order marks (`\uFEFF`).
- Carriage returns (`\r`).
- Tabs.
- Excessive blank lines.

Some are extraction artifacts.

Others may carry intentional formatting or language information.

### **11.1 Conservative normalization function**

```

import re
import unicodedata

def normalize_text(text: str) -> str:
    if text is None:
        raise ValueError("Text cannot be None")

    text = unicodedata.normalize("NFC", text)

    text = text.replace("\r\n", "\n")
    text = text.replace("\r", "\n")
    text = text.replace("\u00A0", " ")

    # Remove known non-content artifacts.
    text = text.replace("\uFEFF", "")
    text = text.replace("\u200B", "")

    # Normalize horizontal whitespace only.
    text = re.sub(r"[ \t]+", " ", text)

    # Remove trailing spaces on each line.
    text = re.sub(r" *\n", "\n", text)

    # Limit excessive blank lines.
    text = re.sub(r"\n{3,}", "\n\n", text)

    return text.strip()

```

This function preserves ordinary line breaks, which helps retain list and paragraph structure.

It is a useful baseline for documents whose zero-width characters are confirmed to be artifacts. For some languages or file formats, those characters may be intentional and should not be deleted.

### **11.2 Demonstration**

Input:

```
raw = (
    "Income\u00A0Requirements\r\n"
    "Applicants  must   provide  evidence.\r\n"
    "\r\n\r\n\r\n"
    "Exceptions require approval."
)
```

Normalized output:

```
Income Requirements
Applicants must provide evidence.

Exceptions require approval.
```

The main wording is preserved while formatting noise is reduced.

## **12. Why not lowercase all source text?**

Lowercasing is common in traditional NLP preprocessing.

For example:

```
HOME LOAN POLICY
```

becomes:

```
home loan policy
```

This may improve matching for a case-insensitive keyword index.

But case can sometimes carry meaning.

Examples:

- Product codes.
- Contract identifiers.
- Acronyms.
- Named entities.
- Legal defined terms.

Modern embedding models generally do not require every document to be lowercased manually.

The best choice depends on the retrieval method and model.

### **Recommended design**

Keep the original content representation.

If a separate normalized lookup key is useful, derive it as another field.

```
record = {
    "original_text": "HOME-POL-0042",
    "lookup_text": "home-pol-0042"
}
```

Do not overwrite the authoritative identifier.

## **13. Numbers, dates, currencies, and punctuation**

Financial documents are particularly sensitive to normalization errors.

Compare:

SOURCE

**SGD 600,000.00**

UNSAFE TRANSFORMATION

**SGD 60000000**

Removing punctuation indiscriminately can change monetary values.

The same risk applies to:

- Percentage signs.
- Decimal separators.
- Thousands separators.
- Negative signs.
- Account or contract identifiers.
- Date formats such as `03/04/2026`.

### **13.1 Preserve source representation**

For a monetary field, a better structured record is:

```
{
  "source_text": "SGD 600,000.00",
  "parsed_amount": 600000.0,
  "currency": "SGD",
  "parsing_status": "VALIDATED"
}
```

The parsed amount should be produced using an appropriate locale-aware, validated process.

Do not assume all documents use the same decimal or thousands-separator conventions.

### **13.2 Do not remove stop words blindly**

Traditional search pipelines sometimes remove common words such as `the`, `is`, or `not`.

But negation is essential.

Compare:

> The applicant is eligible.

and:

> The applicant is **not** eligible.

Removing `not` reverses the meaning.

For generative-AI retrieval, broad stop-word removal from source text is generally a poor default.

# **Part V — Deduplication and Document Versioning**

## **14. Why duplicated content degrades RAG**

A document repository often contains multiple copies of the same material.

Examples:

- The same PDF uploaded twice.
- A policy copied into several folders.
- Different filenames containing identical bytes.
- The same text exported as PDF and DOCX.
- Several historical policy versions.
- A paragraph repeated legitimately across different sections.

Duplicated passages can affect search rankings, occupy retrieval slots, and increase processing and embedding cost.

However, not every repeated passage is redundant.

## **15. Three kinds of duplication**

### **15.1 Exact byte duplicates**

Two files contain identical bytes.

A cryptographic hash can help identify them.

```
import hashlib

def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()
```

If two documents have identical SHA-256 values, they are extraordinarily likely to have identical byte content.

This is useful for avoiding redundant processing.

### **15.2 Exact normalized-text duplicates**

Two documents have different byte representations but identical cleaned text.

For example, a DOCX file and its PDF export may contain the same wording.

A hash of the normalized text can identify such duplicates.

```
def normalized_text_hash(text: str) -> str:
    normalized = normalize_text(text)

    return hashlib.sha256(
        normalized.encode("utf-8")
    ).hexdigest()
```

This uses the `normalize_text` function introduced in Section 11.

Identical normalized text does not imply identical approval status, security classification, or effective dates.

### **15.3 Near-duplicates**

Two passages are highly similar but not identical.

For example:

**Policy v2**

> The maximum home-loan tenure is 30 years.

**Policy v3**

> The maximum home-loan tenure is 25 years.

These passages are near-duplicates in language but differ in a critical numerical requirement.

An automatic semantic deduplication process must not collapse them into a single record.

### **Deduplication matrix**

| Method                      | Detects                      | Main risk                             |
| --------------------------- | ---------------------------- | ------------------------------------- |
| Byte hash                   | Identical files              | Misses equivalent exports             |
| Normalized-text hash        | Identical normalized text    | Can ignore metadata differences       |
| MinHash/Jaccard             | Similar token sets           | Can confuse revisions                 |
| Embedding similarity        | Semantic similarity          | Similarity is not factual equivalence |
| Business identity + version | Controlled document versions | Requires reliable metadata            |

**For governed policy documents, business identity and temporal validity are more important than text similarity alone.**

## **16. Deduplication levels**

We should distinguish:

- **Storage deduplication:** Avoid storing or processing redundant byte copies.
- **Logical document deduplication:** Identify equivalent source records.
- **Retrieval deduplication:** Avoid returning multiple effectively identical passages.
- **Version filtering:** Select the policy version applicable to the question.

These solve different problems.

### **Example: A historical policy question**

> What was the mortgage tenure rule in June 2025?

The retrieval system may need an older policy version.

Deleting all older versions because they resemble newer ones would prevent the application from answering historical questions correctly.

A better design preserves all governed versions and creates a current-policy retrieval view that applies the correct effective-date rules.

## **17. Deduplication in PySpark**

Suppose our source manifest contains:

```
document_id
document_version
source_sha256
source_path
```

A basic exact-byte deduplication operation is:

```

from pyspark.sql import functions as F
from pyspark.sql.window import Window

manifest = spark.table(
    "banking.raw.document_manifest"
)

window = (
    Window
    .partitionBy("source_sha256")
    .orderBy(
        F.col("ingested_at").asc(),
        F.col("source_path").asc()
    )
)

representative_files = (
    manifest
    .withColumn(
        "copy_rank",
        F.row_number().over(window)
    )
    .filter(F.col("copy_rank") == 1)
    .drop("copy_rank")
)

```

This identifies one representative record per content hash.

### **Important qualification**

Do not replace the source manifest with this deduplicated view if different copies have distinct ownership, permissions, or business metadata.

Instead, a more robust architecture maintains all logical source records and optionally uses one physical parsing result for identical content.

In other words:

```
Multiple source records
         ↓
One content hash
         ↓
One shared parsing result
         ↓
Distinct authorized document references
```

This can reduce redundant computation while preserving governance and provenance.

# **Part VI — Preserving Tables, Footnotes, and Legal Meaning**

## **18. Why tables need special treatment**

A table expresses relationships through rows, columns, and headers.

Consider this fictional policy.

Income verification requirements

| Applicant     | Documents                             |
| ------------- | ------------------------------------- |
| Employed      | Recent payslips                       |
| Self-employed | Tax assessments and business accounts |

\* Alternative evidence may be accepted only with authorized exception approval.

A naive text-cleaning function may remove HTML tags, collapse whitespace, and delete the footnote.

The resulting text may be:

```
Applicant Documents Employed Recent payslips
Self-employed Tax assessments and business accounts
```

Some information survives, but the relationships are less explicit.

The exception has also been lost.

### **18.1 Recommended representation**

Preserve:

- Table title.
- Header labels.
- Row/column associations.
- Cell values.
- Relevant footnotes.
- Source section and page references.

For retrieval, you may produce a secondary textual representation:

```
Section: Income Verification

Applicant type: Employed
Required documents: Recent payslips

Applicant type: Self-employed
Required documents: Tax assessments and business accounts

Exception:
Alternative evidence may be accepted only with
authorized exception approval.
```

This representation is often easier for a semantic model to retrieve.

However, it is a semantic transformation and should be checked against the original table.

### **18.2 Databricks table parsing**

Databricks `ai_parse_document` version 2.0 identifies tables as typed elements and represents their extracted content as HTML.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



That enables different downstream policies:

- Preserve the original HTML table.
- Index an enriched textual representation.
- Validate table structure.
- Attach nearby captions and footnotes.
- Keep page-location references.

The parser's element types provide a stronger starting point than indiscriminately deleting markup.

## **19. Footnotes and exceptions**

Footnotes often carry information that qualifies the main statement.

Consider:

> Maximum tenure: 25 years.\*

Footnote:

> \*Exceptions require prior approval from the designated authority.

If the footnote is removed, the model may incorrectly state that the tenure rule has no exceptions.

The opposite failure is also possible: the model may apply an exception too broadly if its relationship to the original rule is lost.

### **19.1 Footnote preservation strategy**

Retain the footnote in the parsed document and link it to the clause, table, or section it qualifies.

A conceptual normalized record:

```
{
  "section_id": "4.2",
  "main_text": "Maximum tenure: 25 years.",
  "footnotes": [
    {
      "marker": "*",
      "text": "Exceptions require prior approval."
    }
  ]
}
```

This link may require layout-aware interpretation or manual validation.

### **19.2 Why section context matters**

Suppose two neighboring sections have different exception rules.

If a cleaning pipeline moves a footnote into the wrong section, retrieval could produce an incorrect policy interpretation.

Therefore, preserving only footnote text is not always enough.

Its **relationship to the relevant rule** matters.

## **20. Figures, diagrams, and captions**

A flowchart may describe an approval process that is not fully represented in nearby paragraphs.

For example:

```
Application complete?
    ↓
No → Request additional documents
    ↓
Yes → Continue assessment
```

Deleting the figure could remove an entire workflow.

Possible approaches include:

- Preserve the image reference.
- Generate a reviewed figure description.
- Extract labeled nodes and arrows where supported.
- Use multimodal retrieval when appropriate.

Databricks Document Parsing supports figure elements and configurable figure descriptions; generated descriptions should still be evaluated for fidelity.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Practical rule**

Treat a meaningful figure as content, not decoration.

Remove it from retrieval only when its lack of business relevance has been established.

# **Part VII — A Structured Cleaning Policy**

## **21. Clean by element type, not only by string patterns**

A modern document parser may return typed elements.

For example:

```
[
  {
    "type": "page_header",
    "content": "Example Bank Policy Manual"
  },
  {
    "type": "section_header",
    "content": "4.2 Loan Tenure"
  },
  {
    "type": "text",
    "content": "Maximum tenure is 25 years."
  },
  {
    "type": "footnote",
    "content": "Exceptions require separate approval."
  },
  {
    "type": "page_footer",
    "content": "Page 12"
  }
]
```

Instead of using one global text-cleaning function, define policies by element role.

### **Suggested policy**

| Element type     | Search-text treatment                          | Metadata / source treatment                |
| ---------------- | ---------------------------------------------- | ------------------------------------------ |
| `title`          | Include as context                             | Preserve                                   |
| `section_header` | Include                                        | Preserve                                   |
| `text`           | Normalize conservatively                       | Preserve                                   |
| `table`          | Preserve structure                             | Preserve raw HTML                          |
| `caption`        | Include with associated element                | Preserve                                   |
| `footnote`       | Include with relevant clause                   | Preserve                                   |
| `figure`         | Use description or multimodal path if relevant | Preserve image reference                   |
| `page_header`    | Usually exclude from body                      | Preserve useful metadata                   |
| `page_footer`    | Conditionally exclude                          | Preserve important notices                 |
| `page_number`    | Usually exclude from body                      | Preserve page number                       |
| `signature`      | Typically exclude from ordinary semantic text  | Preserve in source and applicable metadata |

This is a proposed banking RAG policy, not an automatic rule built into Databricks.

### **Why avoid deleting records immediately?**

A document may have multiple downstream uses.

The RAG index may not need signature content, but an audit application may.

A better design stores the parsed elements and derives task-specific representations from them.

## **22. Implement an auditable Python cleaning function**

The following implementation preserves both raw and cleaned content and records how each element was handled.

```

from dataclasses import dataclass
from typing import Literal

ElementAction = Literal[
    "INCLUDE",
    "METADATA_ONLY",
    "REVIEW"
]

@dataclass(frozen=True)
class CleanElement:
    element_id: int
    element_type: str
    raw_content: str
    clean_content: str
    action: ElementAction
    reason: str

def clean_element(element: dict) -> CleanElement:
    kind = element["type"]
    raw = element.get("content") or ""

    if kind == "table":
        return CleanElement(
            element_id=element["id"],
            element_type=kind,
            raw_content=raw,
            clean_content=raw,
            action="INCLUDE",
            reason="Preserve original HTML table"
        )

    if kind in {
        "page_header",
        "page_number"
    }:
        return CleanElement(
            element_id=element["id"],
            element_type=kind,
            raw_content=raw,
            clean_content="",
            action="METADATA_ONLY",
            reason="Page furniture"
        )

    if kind == "page_footer":
        return CleanElement(
            element_id=element["id"],
            element_type=kind,
            raw_content=raw,
            clean_content=normalize_text(raw),
            action="REVIEW",
            reason="May contain important footnotes"
        )

    if kind in {
        "figure",
        "signature"
    }:
        return CleanElement(
            element_id=element["id"],
            element_type=kind,
            raw_content=raw,
            clean_content=raw,
            action="REVIEW",
            reason="Requires content-specific handling"
        )

    return CleanElement(
        element_id=element["id"],
        element_type=kind,
        raw_content=raw,
        clean_content=normalize_text(raw),
        action="INCLUDE",
        reason="Conservative text normalization"
    )

```

This uses `normalize_text()` from Section 11.

### **Why an explicit action field?**

It distinguishes between:

- Content included in retrieval.
- Content retained only as metadata.
- Content requiring further review.

It also supports debugging and reproducibility.

### **Example output**

For:

```
{
    "id": 3,
    "type": "page_number",
    "content": "12"
}
```

The resulting action is `METADATA_ONLY`.

The original content remains available through `raw_content`.

### **What this function intentionally avoids**

It does not automatically:

- Remove all repeated sentences.
- Deduplicate policy versions.
- Rewrite tables.
- Delete footnotes.
- Correct uncertain OCR values.
- Combine unrelated sections.

Those transformations require stronger evidence or specialized logic.

# **Part VIII — Implementing Cleaning with Databricks SQL and PySpark**

## **23. Data model for the cleaning pipeline**

We'll use three logical layers.

**Bronze — Parsed elements**

Preserve original content, layout and parser output

**Silver — Cleaned elements**

Normalize safely, classify cleaning actions

**Gold — Retrieval-ready content**

Include approved context, source metadata and chunks

The Bronze/Silver/Gold terminology is an architectural convention.

It is not necessary to use three separate catalogs or databases. The physical layout should follow governance, ownership, and operational requirements.

### **Proposed element schema**

```
document_id
document_version
element_id
element_type
raw_content
clean_content
action
source_uri
parser_version
cleaning_revision
```

Keeping `raw_content` and `clean_content` side by side enables before/after comparisons.

The `cleaning_revision` field is important because changing normalization rules can change retrieval behavior.

## **24. Extract typed elements from Databricks parser output**

Assume Lesson 2.1 produced a Delta table:

```
banking.prepared.parsed_documents
```

with:

```
source_path STRING
parser_version STRING
parsed VARIANT
```

We can flatten the parser output.

```

CREATE OR REPLACE TABLE
  banking.prepared.document_elements
USING DELTA
AS
SELECT
  p.source_path,
  p.parser_version,
  e.value:id::INT AS element_id,
  e.value:type::STRING AS element_type,
  e.value:content::STRING AS raw_content,
  e.value:confidence::DOUBLE AS confidence,
  e.value:bbox AS bounding_boxes
FROM banking.prepared.parsed_documents AS p,
LATERAL variant_explode(
  p.parsed:document.elements
) AS e;

```

This is an initial snapshot-building example, not a production incremental-write strategy.

The `variant_explode` pattern is appropriate for supported Databricks runtimes using the parser's `VARIANT` element array.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why separate elements before cleaning?**

It allows the application to treat a `table` differently from a `page_footer`.

Otherwise, string-based cleaning loses the structural information supplied by the parser.

## **25. SQL-based conservative cleaning**

Databricks SQL provides functions such as `trim` and `regexp_replace`.

The documented `regexp_replace` function supports regular-expression substitutions and recommends raw string literals for regex patterns where appropriate.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Example**

```

CREATE OR REPLACE TABLE
  banking.prepared.cleaned_elements
USING DELTA
AS
SELECT
  source_path,
  parser_version,
  element_id,
  element_type,
  raw_content,
  confidence,
  bounding_boxes,

  CASE
    WHEN element_type IN (
      'page_header',
      'page_number'
    )
      THEN 'METADATA_ONLY'

    WHEN element_type IN (
      'page_footer',
      'figure',
      'signature'
    )
      THEN 'REVIEW'

    ELSE 'INCLUDE'
  END AS cleaning_action,

  CASE
    WHEN element_type IN (
      'page_header',
      'page_number'
    )
      THEN NULL

    WHEN element_type = 'table'
      THEN raw_content

    ELSE trim(
      regexp_replace(
        regexp_replace(
          raw_content,
          r'[ \t]+',
          ' '
        ),
        r'\n{3,}',
        '\n\n'
      )
    )
  END AS clean_content,

  'cleaning-v1' AS cleaning_revision

FROM banking.prepared.document_elements;

```

This transformation:

- Preserves the original element.
- Classifies cleaning actions.
- Excludes selected page furniture from `clean_content`.
- Retains raw HTML tables.
- Normalizes some spacing for text elements.
- Records the cleaning-rule revision.

### **Important limitations**

This SQL does not implement the complete Python Unicode NFC normalization from Section 11.

Also, `page_footer` and figure content are marked for review rather than automatically trusted as searchable content.

For production, implement separate inclusion rules that use the review decisions.

### **Do not index all&#x20;**`clean_content`**&#x20;indiscriminately**

Because `REVIEW` elements may contain unverified or unsuitable content, they should not automatically enter the retrieval corpus.

A search-ready filter might begin with:

```
SELECT *
FROM banking.prepared.cleaned_elements
WHERE cleaning_action = 'INCLUDE'
  AND clean_content IS NOT NULL
  AND length(clean_content) > 0;
```

Footnotes and policy exceptions should remain included and correctly associated with their source sections.

## **26. PySpark cleaning implementation**

PySpark can implement similar transformations using DataFrame operations.

```

from pyspark.sql import functions as F

elements = spark.table(
    "banking.prepared.document_elements"
)

cleaned = (
    elements
    .withColumn(
        "cleaning_action",
        F.when(
            F.col("element_type").isin(
                "page_header",
                "page_number"
            ),
            F.lit("METADATA_ONLY")
        )
        .when(
            F.col("element_type").isin(
                "page_footer",
                "figure",
                "signature"
            ),
            F.lit("REVIEW")
        )
        .otherwise(F.lit("INCLUDE"))
    )
    .withColumn(
        "normalized_text",
        F.trim(
            F.regexp_replace(
                F.regexp_replace(
                    F.col("raw_content"),
                    r"[ \t]+",
                    " "
                ),
                r"\n{3,}",
                "\n\n"
            )
        )
    )
    .withColumn(
        "clean_content",
        F.when(
            F.col("cleaning_action")
                == "METADATA_ONLY",
            F.lit(None).cast("string")
        )
        .when(
            F.col("element_type") == "table",
            F.col("raw_content")
        )
        .otherwise(
            F.col("normalized_text")
        )
    )
    .withColumn(
        "cleaning_revision",
        F.lit("cleaning-v1")
    )
    .drop("normalized_text")
)

```

This uses built-in Spark functions rather than a Python UDF for each row.

That is generally a good starting point for simple distributed transformations.

For operations requiring Unicode normalization, complex document relations, or specialized parsing, a more sophisticated transformation may be necessary.

### **Persist the result**

```
(
    cleaned.write
    .format("delta")
    .mode("overwrite")
    .saveAsTable(
        "banking.prepared.cleaned_elements"
    )
)
```

This overwrites the table.

Use it for a controlled initial snapshot or isolated development environment. A production incremental pipeline should use an appropriate versioned update strategy and protect reviewed data.

# **Part IX — Lakeflow Data Quality Gates**

## **27. Why cleaning needs automated validation**

Cleaning code can run successfully while producing incorrect content.

For example, a regex may remove every line containing the word `exception`.

The job might complete with no technical error even though essential policy content has disappeared.

We therefore need quality gates that validate both structural properties and business meaning.

### **Three levels of quality control**

| Level      | Example                                                   |
| ---------- | --------------------------------------------------------- |
| Technical  | Text is non-null and valid                                |
| Structural | Required sections, tables and elements survive            |
| Semantic   | Material policy rules and exceptions retain their meaning |

SQL constraints can automate many technical checks.

Structural and semantic checks may require additional logic, labeled source comparisons, or human review.

## **28. Lakeflow expectations**

Databricks Lakeflow Spark Declarative Pipelines supports expectations that monitor and enforce data-quality constraints.

The supported violation behaviors are:

- **Warn:** Keep the record and track violations.
- **Drop:** Exclude records that violate the condition.
- **Fail:** Stop the affected update when a violation occurs.

These behaviors are documented in the current Lakeflow pipeline guide.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Python example**

The following is a pipeline-source pattern, not an ordinary standalone notebook script.

```

from pyspark import pipelines as dp
from pyspark.sql import functions as F

@dp.materialized_view(
    name="search_ready_elements"
)
@dp.expect(
    "nonempty_search_text",
    "clean_content IS NOT NULL AND "
    "length(trim(clean_content)) > 0"
)
def search_ready_elements():
    return (
        spark.read.table(
            "banking.prepared.cleaned_elements"
        )
        .filter(
            F.col("cleaning_action") == "INCLUDE"
        )
    )

```

The `@dp.expect` decorator records violations but retains invalid rows.

For a strict search-ready output, a team might choose `expect_or_drop` or `expect_or_fail` instead, depending on the requirements.

### **Choosing violation behavior**

| Data problem                    | Possible treatment  | Reason                        |
| ------------------------------- | ------------------- | ----------------------------- |
| Blank decorative page           | Exclude from search | No useful content             |
| Missing critical policy section | Fail or quarantine  | Source incomplete             |
| Unknown approval status         | Quarantine or fail  | Authority unclear             |
| Low OCR confidence              | Flag for review     | May contain incorrect values  |
| Missing financial figure        | Review or fail      | Could change business meaning |
| Invalid source classification   | Fail                | Governance risk               |

The correct policy is business-dependent.

### **Critical distinction: Drop versus quarantine**

If a malformed record is simply dropped, the system may lose evidence that ingestion failed.

For regulated banking documents, quarantine is often preferable for important source records.

A quarantine design retains the failed record and the reason it could not advance.

Databricks explicitly documents quarantine patterns and warns that expectations govern record quality rather than acting as a complete orchestration system.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



# **Part X — Measuring Cleaning Quality**

## **29. The goal is not maximum text reduction**

A common misconception is:

> The cleaner the document, the fewer words it should contain.

That is incorrect.

A very aggressive cleaning pipeline might remove 70% of the text and produce a small, cheap-to-index corpus—but lose essential policies.

The right objective is:

**Reduce irrelevant content while preserving the information required for correct retrieval and generation.**

### **29.1 Cleaning metrics**

| Metric                        | What it measures                                            | Interpretation                  |
| ----------------------------- | ----------------------------------------------------------- | ------------------------------- |
| Retained-character ratio      | How much source text remains                                | Diagnostic, not a quality score |
| Boilerplate removal precision | How often removed content truly is noise                    | Higher is better                |
| Boilerplate removal recall    | How much true boilerplate is removed                        | Higher is better                |
| Critical-clause preservation  | Whether important business requirements remain              | Must meet strict standards      |
| Table preservation            | Whether row/column relationships survive                    | Crucial for financial documents |
| Footnote preservation         | Whether material qualifications remain                      | Important for policy fidelity   |
| Provenance coverage           | Share of retained elements with traceable source references | Higher is better                |
| Retrieval Recall\@K           | Whether relevant evidence is retrieved                      | Downstream effectiveness        |
| Answer groundedness           | Whether generated claims are supported                      | End-to-end quality              |

A high retained-character ratio does not automatically mean good cleaning.

A low ratio does not automatically mean bad cleaning.

The correct interpretation depends on what was removed.

## **30. Precision and recall for boilerplate removal**

Suppose reviewers label 100 text elements.

Of those, 30 are truly extraneous boilerplate.

The cleaning rule removes 25 elements:

- 22 are genuine boilerplate.
- 3 contain relevant content.
- 8 boilerplate elements remain.

Then:

\\[ \text{Removal Precision}=\frac{22}{25}=88\\% \\]

\\[ \text{Removal Recall}=\frac{22}{30}\approx73.3\\% \\]

Precision tells us how safely the cleaner removes text.

Recall tells us how completely it removes identified noise.

For high-impact policy documents, **removal precision is particularly important** because falsely removing a business rule can damage the answer's correctness.

### **Interactive trade-off illustration**

**Illustrative cleaning strictness comparison**

ConservativeBalancedAggressive

Elements removed

## **14**

Precision

## **99%**

Recall

## **45%**

Lower risk of discarding important clauses; more boilerplate may remain.

Hypothetical values illustrating the trade-off. No cleaning experiments have been run.

A robust design establishes policy-specific quality thresholds through representative evaluations rather than simply choosing the most aggressive cleaning configuration.

## **31. Before-and-after retrieval evaluation**

Cleaning quality should be assessed using actual retrieval queries.

Consider a held-out dataset of 100 synthetic banking questions.

We compare two indexes:

- Index A: Raw parsed content.
- Index B: Cleaned content.

Creating chart

These hypothetical results show the kind of improvement cleaning *could* produce.

However, an observed increase in retrieval Recall\@5 is not sufficient if critical policy clauses were deleted.

Therefore, evaluate both:

1. **Content preservation:** Did we retain essential information?
2. **Retrieval effectiveness:** Can the search system find the right evidence?

### **31.1 Controlled experiment design**

A meaningful comparison should hold other major variables constant:

- Same evaluation questions.
- Same embedding model.
- Same retrieval method.
- Same `top_k`.
- Same model and prompt for downstream answering.
- Comparable source version and approval scope.

Then change the cleaning configuration.

This isolates the likely effect of the cleaning transformation.

### **31.2 Diagnose failures by stage**

| Observed failure                  | Likely investigation       |
| --------------------------------- | -------------------------- |
| Rule absent from cleaned corpus   | Cleaning logic             |
| Rule present but not indexed      | Indexing pipeline          |
| Rule indexed but never retrieved  | Retrieval and ranking      |
| Rule retrieved but ignored by LLM | Generation and prompting   |
| Citation points to wrong page     | Provenance mapping         |
| Outdated rule retrieved           | Temporal/version filtering |
| Unauthorized rule appears         | Access-control enforcement |

This demonstrates why data quality, retrieval quality, and answer quality should be evaluated separately.

# **Part XI — Complete Banking Cleaning Examples**

## **32. Scenario A — Repeated mortgage-policy headers**

### **Input**

Every page contains:

```
EXAMPLE BANK
MORTGAGE POLICY MANUAL
CONFIDENTIAL
PAGE 12
```

### **Recommended treatment**

Extract the document title and classification as metadata.

Store page number as provenance.

Exclude repeated decorative text from the retrieval body where verified safe.

Preserve the original document and parser output.

### **Exam reasoning**

The repeated header is a plausible example of extraneous content that can distort retrieval.

The objective is to remove irrelevant repetition while retaining necessary document identity and governance information.

## **33. Scenario B — Critical exception in a footer**

### **Input**

Body:

> Maximum tenure is 25 years.

Footer:

> Exceptions require written authorization.

### **Recommended treatment**

Do **not** automatically remove the footer.

Determine whether the footer qualifies the body rule.

Preserve the clause and its relationship to the relevant section.

### **Exam reasoning**

A structural label like `page_footer` is not sufficient proof that content is extraneous.

Semantic importance takes precedence over location.

## **34. Scenario C — Financial table flattened incorrectly**

### **Input**

| Applicant type | Required documents |
| -------------- | ------------------ |
| Salaried       | Recent payslips    |
| Self-employed  | Tax assessments    |

### **Incorrect cleaned text**

```
Applicant Required Salaried Self-employed
Payslips Tax assessments
```

### **Better approach**

Preserve the table HTML or reconstruct explicit row-level text.

For example:

```
Applicant type: Salaried
Required documents: Recent payslips

Applicant type: Self-employed
Required documents: Tax assessments
```

### **Exam reasoning**

The key problem is structure loss, not unnecessary whitespace.

A layout-aware parser and structure-preserving transformation are preferable to simple regex cleanup.

## **35. Scenario D — Duplicate policy revisions**

### **Source versions**

| Version | Maximum tenure |
| ------- | -------------- |
| v2      | 30 years       |
| v3      | 25 years       |

### **Incorrect approach**

Collapse the two passages because their text embeddings are highly similar.

### **Better approach**

Preserve both versions and their effective dates.

Filter to the applicable version at query time.

### **Exam reasoning**

Semantic similarity is not business equivalence.

Deduplication should not eliminate valid historical policy records.

## **36. Scenario E — OCR financial error**

### **Source**

```
Loan amount: SGD 600,000
```

### **OCR result**

```
Loan amount: SGD 6OO,OOO
```

### **Recommended approach**

Retain the original source evidence.

Use verified OCR or extraction correction methods.

For critical amounts, validate against source images or authoritative records.

Do not simply replace every `O` with `0` in the document.

### **Exam reasoning**

The problem is OCR recognition accuracy, not generic text normalization.

Global character replacement could corrupt other legitimate text.

## **37. Scenario F — HTML page with navigation noise**

### **Input**

A corporate policy page contains:

- Navigation links.
- Cookie banner.
- Page content.
- A policy table.
- Footer links.

### **Recommended approach**

Use HTML structure to identify the principal content.

Remove irrelevant navigation and scripts.

Preserve the policy text, table structure, and legal qualifications.

### **Exam reasoning**

An HTML-aware parser such as Beautiful Soup can help identify and remove extraneous markup.

A regex that removes all tags without preserving relationships is less reliable for complex documents.

# **Part XII — Databricks-Specific Retrieval Preparation**

## **38. How&#x20;**`ai_prep_search`**&#x20;relates to cleaning**

Databricks provides `ai_prep_search()` as a Beta capability for turning document content into chunks designed for information retrieval.

It can accept a parsed-document `VARIANT` or plain text/Markdown and produce semantic chunks enriched with context.

Its documented output includes:

- `chunk_to_retrieve`
- `chunk_to_embed`
- Chunk position and identifiers.
- Document and page metadata.

The function may incorporate title, section headings, captions, footnotes, table summaries, and related context.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on Google Cloud



### **Important architectural distinction**

Cleaning and retrieval preparation should not be confused.

**Cleaning:** Remove or correct irrelevant or malformed content while preserving the source's meaning.

**Retrieval preparation:** Organize and enrich that content to make relevant evidence easier to find.

For example:

```
Raw parsed document
       ↓
Safe normalization
       ↓
Document-element review
       ↓
Structure-aware retrieval preparation
       ↓
Embedding-ready chunks
```

### `chunk_to_embed`**&#x20;versus&#x20;**`chunk_to_retrieve`

`chunk_to_embed` may contain contextual enrichment intended to improve search.

`chunk_to_retrieve` represents the content returned as source evidence.

This distinction matters because generated summaries or related questions can improve retrieval but should not be mistaken for verbatim authoritative policy text.

### **Avoid duplicate transformations**

If `ai_prep_search` already attaches a document title and section context, a custom pipeline should not automatically repeat the same context several times.

Unnecessary repetition increases token usage and may degrade retrieval quality.

Use one clearly defined responsibility for each transformation.

# **Part XIII — Architectural Trade-offs**

## **39. Conservative versus aggressive cleaning**

| Dimension                 | Conservative cleaning              | Aggressive cleaning                   |
| ------------------------- | ---------------------------------- | ------------------------------------- |
| Content preservation      | Usually greater                    | More risk of deleting details         |
| Boilerplate removal       | May leave some noise               | Removes more noise                    |
| Semantic risk             | Lower                              | Higher                                |
| Corpus size               | Often larger                       | Often smaller                         |
| Implementation complexity | Lower                              | Can be higher                         |
| Best fit                  | Regulated, high-fidelity documents | Well-understood, low-risk boilerplate |

For internal lending policies, a conservative approach with measured removal rules is usually a sensible starting point.

A rule should become more aggressive only after demonstrating that the removed content is genuinely irrelevant and that retrieval or downstream quality improves.

## **40. Rule-based versus model-assisted cleaning**

| Criterion              | Deterministic rules                 | Model-assisted processing                |
| ---------------------- | ----------------------------------- | ---------------------------------------- |
| Predictability         | Usually high                        | More variable                            |
| Cost                   | Typically lower per operation       | Inference costs                          |
| Reproducibility        | Straightforward                     | Requires versioned model/settings        |
| Complex semantic cases | Limited                             | Potentially stronger                     |
| Layout interpretation  | Limited without structural metadata | Can help                                 |
| Auditability           | Easier for explicit rules           | Requires additional evidence and tracing |

A hybrid architecture is often practical.

Use deterministic rules for well-understood artifacts such as newline conventions.

Use layout-aware or model-assisted methods for complex document relationships.

Use human review for high-impact uncertain corrections.

Do not use an LLM to rewrite entire source policies unnecessarily.

## **41. Proposed production cleaning specification**

| Design area        | Recommended baseline                                               |
| ------------------ | ------------------------------------------------------------------ |
| Source of truth    | Original file in a governed Unity Catalog volume                   |
| Parsing            | Suitable native or managed document parser                         |
| Structural storage | Delta table with typed elements                                    |
| Normalization      | Conservative and versioned                                         |
| Boilerplate        | Exclude verified noise from retrieval                              |
| Tables             | Preserve HTML or structured cells                                  |
| Footnotes          | Preserve and link to relevant clauses                              |
| Deduplication      | Hash-based where safe; maintain policy versions                    |
| Metadata           | Document identity, source, version, dates and classification       |
| Quality control    | Automated checks plus semantic review                              |
| Invalid records    | Quarantine or fail according to risk                               |
| Change processing  | Incremental, version-aware                                         |
| Evaluation         | Content preservation and retrieval quality                         |
| Monitoring         | Removal rates, failures, coverage and downstream retrieval metrics |

The most important property is **reproducibility**.

A team should be able to identify which parser, cleaning revision, source version, and retrieval-preparation configuration produced a particular chunk.

# **Part XIV — Certification Exam Reasoning**

## **42. The official Data Preparation objective**

The official March 2026 exam guide includes filtering extraneous source content that degrades RAG quality, alongside selecting extraction tools, chunking methods, and Delta Lake/Unity Catalog operations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



The exam-relevant reasoning patterns are:

| Scenario                                     | Correct architectural principle                    |
| -------------------------------------------- | -------------------------------------------------- |
| Repeated page headers pollute search results | Exclude verified boilerplate                       |
| HTML navigation appears in embedded text     | Extract main content                               |
| Text contains excessive whitespace           | Normalize without destroying structure             |
| OCR breaks financial amounts                 | Validate recognition and preserve source           |
| Table rows become ambiguous                  | Preserve table structure                           |
| Footnote qualifies a lending rule            | Preserve the footnote                              |
| Old and new policies are similar             | Retain versions and apply temporal filtering       |
| Duplicate copies inflate index size          | Deduplicate safely using content identity          |
| Cleaning removes important clauses           | Reduce aggressiveness and add preservation checks  |
| Search still retrieves irrelevant content    | Evaluate both cleaning and retrieval configuration |
| Some parsed files silently disappear         | Add error tracking and quarantine                  |
| Source text is correct but citations fail    | Repair provenance rather than the model prompt     |

### **Exam trap: Removing everything that looks repetitive**

Repeated text is not automatically unimportant.

A repeated regulatory warning may be essential.

An approved policy clause may appear in several documents for legitimate reasons.

Use structural role and business meaning to determine the correct treatment.

### **Exam trap: Normalizing away numbers and punctuation**

Financial information depends on precision.

Commas, decimal points, negative signs and percentages may affect meaning.

Do not assume that transformations commonly used for traditional bag-of-words models are safe for modern RAG source content.

### **Exam trap: Solving parsing problems with prompt engineering**

If a table is flattened incorrectly before retrieval, the LLM may receive fundamentally wrong evidence.

A stronger prompt cannot reliably reconstruct missing layout relationships.

Repair the upstream data transformation.

## **43. Consolidated mental model**

**Original governed document**

**Parse and preserve structure**

**Normalize representation**

**Filter verified extraneous content**

**Preserve tables, clauses, metadata and provenance**

**Quality validation and quarantine**

**Retrieval-ready knowledge**

## **44. Official documentation**

[Databricks Generative AI Engineer Associate — March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Official Domain 2 filtering, chunking, source extraction and data-preparation objectives

[ai_parse_document SQL Function](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_parse_document?utm_source=chatgpt.com)Structured content elements, headings, tables, footnotes, headers and provenance

[ai_prep_search Function](https://docs.databricks.com/gcp/en/sql/language-manual/functions/ai_prep_search?utm_source=chatgpt.com)Retrieval preparation, contextual enrichment and embedding-ready chunks

[Lakeflow Data Quality Expectations](https://docs.databricks.com/aws/en/ldp/expectations?utm_source=chatgpt.com)Warn, drop, fail and data-quality monitoring

[Lakeflow Spark Declarative Pipelines](https://docs.databricks.com/aws/en/ldp/concepts/how-to-use-pipelines?utm_source=chatgpt.com)Data processing, transformation and quality pipeline patterns

[Databricks SQL regexp_replace](https://docs.databricks.com/aws/en/sql/language-manual/functions/regexp_replace?utm_source=chatgpt.com)SQL-based string normalization and regex usage

## **45. Lesson 2.2 — Key takeaways**

1. **Cleaning is not summarization.** Its primary objective is meaning-preserving removal or correction of noise.
2. **Extraneous content is task-dependent.** A repeated header may be noise; a repeated policy exception may be critical.
3. **Use document structure whenever available.** Element types and page locations are better evidence than line frequency alone.
4. **Normalize conservatively.** Preserve monetary amounts, identifiers, negation, dates, and meaningful punctuation.
5. **Deduplicate with version awareness.** Similar text does not imply equivalent policy authority.
6. **Preserve tables and footnotes.** Relationships matter as much as individual words.
7. **Keep raw and cleaned representations.** This enables auditability and reprocessing.
8. **Implement quality gates.** Technical success does not guarantee semantic preservation.
9. **Evaluate downstream retrieval.** Cleaning is valuable when it improves search without losing essential knowledge.
10. **Prefer measured simplicity.** Start with explicit low-risk transformations and add complexity only when needed.

## **Domain 2 — Lesson 2.2 complete**

**Teaching content complete**

We have covered boilerplate, headers and footers, HTML cleaning, Unicode, whitespace, PDF artifacts, deduplication, version preservation, tables, footnotes, Python, PySpark, SQL, Lakeflow expectations, retrieval evaluation, and banking scenarios.

**Next: Lesson 2.3 — Chunking Strategies and Token-Aware Document Segmentation**

We will explore fixed-size, recursive, sentence-aware, structure-aware, semantic, parent-child, and hierarchical chunking; tokenization, chunk overlap, boundary preservation, model context limits, Databricks implementation, and retrieval evaluation.

Continue to Lesson 2.3&#x20;
