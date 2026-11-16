# **Domain 2 — Data Preparation**

## **Lesson 2.1: Document Structure, Parsing, and Content Extraction**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 2 of 6

Lesson 2.1

Data Engineering for RAG

Suggested study time: 4–6 hours, including hands-on examples

## **1. Purpose of this lesson**

In Domain 1, we learned how to choose and design the right Generative AI application.

We now enter **Domain 2 — Data Preparation**, which represents 14% of the Databricks Certified Generative AI Engineer Associate exam.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Databricks



Our main question changes from:

> How should we design the AI application?

to:

> How do we transform real-world documents into reliable, structured, traceable knowledge that an AI application can use?

This is a critical transition. Even an excellent language model can produce an incorrect answer if the source material was extracted incorrectly, important tables were flattened, pages were mixed up, or metadata was discarded.

Throughout this lesson, we'll use a synthetic **Enterprise Banking Knowledge Assistant** that processes mortgage policies, application forms, income statements, and internal procedures.

The central principle is:

**Document parsing is not merely extracting characters. It is preserving the information, structure, relationships, and provenance required for downstream AI tasks.**

### **A current Databricks capability to know**

As of November 2026, Databricks provides managed **Document Parsing**, powered by `ai_parse_document`, as part of its Intelligent Document Processing capabilities. It supports PDF, image, Word, and PowerPoint documents, including complex layouts. Its structured results can feed extraction, classification, and retrieval preparation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



We'll cover both traditional Python parsing libraries, which remain useful for the certification and custom applications, and these current managed Databricks features.

## **2. Learning objectives**

By the end of this lesson, you should understand:

1. How PDF, DOCX, HTML, text, and image documents store information differently.
2. Why document text extraction is distinct from layout interpretation.
3. When to use standard parsers, OCR, or layout-aware document understanding.
4. How to preserve headings, tables, lists, page references, and source metadata.
5. How to ingest and govern files using Unity Catalog volumes.
6. How Databricks `ai_parse_document` processes binary documents.
7. How parsed `VARIANT` outputs can feed Delta tables and retrieval preparation.
8. How to detect low-quality extraction, handle failures, and avoid unnecessary reprocessing.
9. How parsing decisions affect retrieval, citation quality, latency, and cost.
10. How to recognize the right extraction approach in certification scenarios.

No knowledge checks or quizzes.

# **Part I — Document Structure from First Principles**

## **3. What is a document?**

A document is more than a string of text.

Consider a mortgage policy PDF containing:

- A title.
- Numbered sections.
- Paragraphs.
- Tables.
- Footnotes.
- Page numbers.
- Signatures.
- Images.
- Effective dates.
- References to other policies.

A human reader naturally understands how these elements relate to one another.

For example, a person can see that a footnote below a table modifies the rule in that table.

A naive text extractor may simply return a sequence of characters, losing the relationship.

### **3.1 The three layers of document information**

**Layer 1 — Physical representation**

File bytes, pages, pixels, fonts, bounding boxes and embedded objects.

**Layer 2 — Logical structure**

Titles, headings, paragraphs, tables, captions, lists and section hierarchy.

**Layer 3 — Business meaning**

Requirements, exceptions, effective dates, values, conditions and relationships.

These layers require different processing techniques.

A PDF parser can read stored text.

A layout-aware parser can identify document regions.

An extraction model may interpret business fields.

A deterministic validator checks whether the resulting values satisfy declared rules.

### **3.2 Parsing versus extraction versus interpretation**

| Operation               | Main responsibility            | Example                              |
| ----------------------- | ------------------------------ | ------------------------------------ |
| File decoding           | Read the stored representation | Decode PDF text objects              |
| OCR                     | Recognize text from pixels     | Recognize a scanned salary figure    |
| Layout analysis         | Identify document structure    | Recognize a three-column table       |
| Document parsing        | Produce structured content     | Extract paragraphs, tables, headings |
| Information extraction  | Identify business fields       | `requested_loan_amount = 600000`     |
| Business interpretation | Apply domain rules             | Determine required documents         |

For the exam, distinguishing these stages is important because similar-looking questions may require different tools.

## **4. Why document structure affects retrieval**

Imagine the source contains this table.

Fictional mortgage policy — document requirements

| Applicant type | Required income evidence                          |
| -------------- | ------------------------------------------------- |
| Employed       | Recent payslips                                   |
| Self-employed  | Tax assessments and business financial statements |

Synthetic requirements for teaching; not an actual bank policy.

A poorly implemented parser might output:

```
Employed Self-employed
Recent payslips
Tax assessments and business financial statements
```

The words are present, but the row relationships have become ambiguous.

A RAG assistant might incorrectly attribute the self-employed requirements to employed applicants.

### **4.1 Structure-aware representation**

A better representation preserves the relationship:

```
Section: Income Verification

Applicant type: Employed
Required evidence: Recent payslips

Applicant type: Self-employed
Required evidence: Tax assessments and
business financial statements
```

Or it preserves the table as structured HTML:

```
<table>
  <tr>
    <th>Applicant type</th>
    <th>Required evidence</th>
  </tr>
  <tr>
    <td>Self-employed</td>
    <td>Tax assessments and business financial statements</td>
  </tr>
</table>
```

Both representations provide information about which value belongs to which row.

### **4.2 The critical insight**

**A parser that extracts all the words can still lose the meaning.**

For RAG, this means extraction quality must be evaluated at the level of document relationships, not only character recognition.

# **Part II — Understanding Document Formats**

## **5. PDF: A page-oriented format**

PDF is designed primarily for presenting a document consistently across systems.

It is not fundamentally designed as a clean sequence of semantic paragraphs.

Text in a PDF can be stored as positioned glyphs or text objects.

The visual reading order can differ from the order in which those objects appear in the file.

### **Types of PDFs**

| PDF type     | Characteristics                    | Suitable initial approach   |
| ------------ | ---------------------------------- | --------------------------- |
| Born-digital | Selectable embedded text           | PDF text extraction         |
| Scanned      | Pages primarily contain images     | OCR                         |
| Mixed        | Embedded text plus scanned regions | Hybrid extraction           |
| Layout-heavy | Columns, tables, diagrams          | Layout-aware parser         |
| Form-based   | Fields, labels, checkboxes         | Form/field-aware processing |

### **5.1 Why text order matters**

Consider a two-column policy.

LEFT COLUMN

**4. Income requirements**

Applicants must supply current income evidence.

**4.1 Employed applicants**

Provide applicable payslips.

RIGHT COLUMN

**4.2 Self-employed applicants**

Provide applicable tax assessments.

**5. Exceptions**

Exceptions require approval.

A parser should preserve the intended reading order within and across columns.

A simple extractor might interleave lines from the two columns.

The resulting text could incorrectly connect the income requirements, exceptions, and applicant types.

### **5.2 PDF extraction risks**

- Incorrect reading order.
- Lost column boundaries.
- Tables flattened into ordinary text.
- Repeated headers inserted into passages.
- Footnotes detached from the clauses they qualify.
- Missing text from scanned pages.
- Missing diagrams or signatures.
- Ligatures or unusual characters extracted incorrectly.

The parser should therefore be selected according to the documents' actual structure.

## **6. DOCX: A more semantically structured format**

A Word `.docx` file is generally a ZIP package containing XML documents and related assets.

It often has accessible structural elements such as paragraphs, runs, tables, and styles.

This can make logical extraction easier than with PDFs.

For example, `python-docx` can access paragraph styles and tables.

However, complex Word documents may still contain:

- Nested tables.
- Headers and footers.
- Text boxes.
- Embedded images.
- Section breaks.
- Tracked revisions.
- Fields and footnotes.

Simply reading `document.paragraphs` is not a complete solution for every DOCX file.

### **Practical consequence**

Use native structure when available.

If the file already records headings and tables, preserve those relationships rather than flattening everything prematurely.

## **7. HTML: A document tree rather than a page**

HTML stores content as a hierarchy of elements.

For example:

```
<h2>Loan Eligibility</h2>
<p>Applicants must provide evidence of income.</p>
<table>
  <tr>
    <td>Self-employed</td>
    <td>Tax assessment</td>
  </tr>
</table>
```

The Document Object Model, or DOM, provides structural relationships that can help a parser distinguish headings, paragraphs, and table rows.

### **HTML-specific challenges**

Real web pages also contain navigation menus, scripts, hidden elements, advertisements, repeated footers, and unrelated links.

The goal is often to extract the **main content**, not the entire page.

This is why indiscriminately calling `get_text()` on an entire HTML document can introduce substantial retrieval noise.

## **8. Images: Pixels are not text**

A scanned document in JPEG, PNG, or TIFF format consists primarily of pixel values.

Unlike a born-digital PDF or DOCX, the content may contain no underlying text representation.

The application needs a recognition or document-understanding step.

For example:

```
Scanned income statement
         ↓
OCR / vision processing
         ↓
Recognized text
         ↓
Layout and field interpretation
```

Text recognition and document interpretation are different.

Recognizing the number `600,000` does not establish whether it represents annual income, loan principal, or property valuation.

# **Part III — OCR and Layout-Aware Parsing**

## **9. Optical Character Recognition (OCR)**

OCR converts images of text into machine-readable characters.

A basic OCR pipeline is:

**Scanned document**

**Image preprocessing**

Orientation, contrast, noise reduction

**OCR engine**

Recognize text from pixels

**Text and position information**

**Validation and layout interpretation**

### **9.1 Common OCR failure modes**

Consider the source number:

```
SGD 600,000
```

An OCR engine might recognize:

```
SGD 600.000
```

Or:

```
SGD 6OO,OOO
```

Here, the letters `O` may be confused with zeroes.

Other mistakes include:

- `1` versus `l`.
- `0` versus `O`.
- Missing decimal points.
- Incorrect dates.
- Split words.
- Missed handwritten annotations.
- Reading a checkbox label without detecting its state.

For banking, small character errors can become material financial errors.

A recognized monetary value should not automatically be trusted as a verified amount.

## **10. OCR versus layout understanding**

OCR answers:

> What characters appear in the image?

Layout understanding answers:

> Where do those characters belong, and how are they related?

For example:

Synthetic loan form

Requested loan amount

**SGD 600,000**

Property valuation

**SGD 800,000**

Requested tenure

**25 years**

Basic OCR may return:

```
Requested loan amount
Property valuation
Requested tenure
600000
800000
25 years
```

A layout-aware system should preserve the label-value relationships.

The goal is not just recovering the symbols but identifying their intended structure.

### **10.1 When layout-aware parsing matters**

It is especially useful for:

- Financial statements.
- Application forms.
- Regulatory tables.
- Contracts with numbered sections.
- Multi-column PDFs.
- Charts.
- Documents containing captions and footnotes.

A simple text extractor may still be preferable for clean, uncomplicated digital documents when it meets the required quality.

# **Part IV — Python Parsing Libraries**

## **11. Choosing the right Python package**

The official March 2026 exam guide explicitly tests the ability to choose an appropriate Python package for extracting document content based on source format.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



This is an important mapping:

| Source format             | Python package                 | Main responsibility                            |
| ------------------------- | ------------------------------ | ---------------------------------------------- |
| Text-based PDF            | `pypdf`                        | Extract embedded PDF text                      |
| PDF with positional text  | `pdfplumber`                   | Text, positions, and selected table extraction |
| PDF rendering             | `PyMuPDF`                      | Page text, geometry, images and rendering      |
| DOCX                      | `python-docx`                  | Paragraphs, styles, and tables                 |
| HTML                      | `beautifulsoup4`               | Parse HTML structure                           |
| Scanned JPEG/PNG          | `pytesseract`                  | OCR using Tesseract                            |
| Images                    | `Pillow`                       | Load and preprocess images                     |
| Multiple document types   | `unstructured`                 | Higher-level document partitioning             |
| Managed complex documents | Databricks `ai_parse_document` | Structure-aware parsing                        |

These libraries have overlapping capabilities, but their primary use cases differ.

## **12. Extract text from a PDF with&#x20;**`pypdf`

Install in a Databricks notebook:

```
%pip install pypdf
```

Read a file from a Unity Catalog volume:

```
from pypdf import PdfReaderpath = (    "/Volumes/banking/raw/policy_files/"    "home_loan_policy.pdf")reader = PdfReader(path)pages = []for page_number, page in enumerate(    reader.pages,    start=1):    text = page.extract_text() or ""    pages.append({        "page_number": page_number,        "text": text    })print("Total pages:", len(pages))
```

This assumes the specified volume and file exist.

### **Why process one page at a time?**

Page-level processing preserves useful provenance.

For example, a downstream citation can identify:

```
Document: Home Loan Policy
Page: 14
Section: Income Verification
```

Concatenating the entire document immediately into one string makes accurate page attribution more difficult.

### **Limitations**

`pypdf` does not automatically provide OCR for scanned images.

It can also struggle with layout-heavy documents.

An empty extracted page is not necessarily an empty source page—it may contain scanned content.

## **13. Extract DOCX content with&#x20;**`python-docx`

Install:

```
%pip install python-docx
```

Example:

```
from docx import Documentpath = (    "/Volumes/banking/raw/policy_files/"    "mortgage_procedures.docx")document = Document(path)paragraphs = []for paragraph in document.paragraphs:    if paragraph.text.strip():        paragraphs.append({            "text": paragraph.text,            "style": paragraph.style.name        })for paragraph in paragraphs:    print(paragraph)
```

This provides text and paragraph style names.

For example:

```
{    "text": "4.2 Self-Employed Applicants",    "style": "Heading 2"}
```

The style can help identify section boundaries.

### **Access tables**

```
for table in document.tables:    for row in table.rows:        values = [            cell.text            for cell in row.cells        ]        print(values)
```

### **Important limitation**

Reading paragraphs first and tables afterward can lose their original interleaved order.

For production ingestion, use a structure-aware traversal that preserves the relationship between paragraphs and tables, or a document parser that handles those relationships.

## **14. Extract HTML with Beautiful Soup**

Install:

```
%pip install beautifulsoup4
```

Example:

```
from bs4 import BeautifulSouphtml = """<html>  <body>    <nav>Home | Products | Contact</nav>    <main>      <h1>Mortgage Policy</h1>      <h2>Income Requirements</h2>      <p>        Self-employed applicants must provide        supporting income documentation.      </p>    </main>  </body></html>"""soup = BeautifulSoup(    html,    "html.parser")main = soup.find("main")if main is None:    raise ValueError("Main content not found")text = main.get_text(    separator="\n",    strip=True)print(text)
```

This extracts the main policy content without the navigation.

For real pages, the main content may not be wrapped in a `<main>` element.

A production scraper may need more advanced content-selection rules.

### **Why not use a web crawler for one HTML document?**

A crawler is responsible for discovering and fetching pages.

A parser is responsible for extracting structure and content from an existing HTML document.

Packages such as Scrapy are useful for crawling websites but are not automatically the simplest choice for parsing a single supplied HTML file.

## **15. OCR image documents using&#x20;**`pytesseract`

For a scanned PNG or JPEG, `pytesseract` is a commonly used Python interface to the Tesseract OCR engine.

Install the Python packages:

```
%pip install pytesseract pillow
```

The underlying Tesseract executable must also be installed and available in the execution environment.

Example:

```
from PIL import Imageimport pytesseractpath = (    "/Volumes/banking/raw/policy_files/"    "scanned_income_statement.png")image = Image.open(path)text = pytesseract.image_to_string(image)print(text)
```

This is a runnable Python pattern only when the OCR engine is available and the file exists.

### **Why&#x20;**`pytesseract`**&#x20;for scanned images?**

Because the input consists of pixels rather than embedded text.

`BeautifulSoup` is designed for HTML.

`pypdf` can process PDFs but does not inherently recognize text contained in arbitrary scanned images.

`pytesseract` provides the OCR capability.

### **Exam distinction**

If the source is scanned image content in `.jpeg` or `.png`, OCR is the primary requirement.

For the official exam's traditional Python-library selection questions, `pytesseract` is the appropriate match among typical options such as Beautiful Soup, Scrapy, PyQuery, and PyTesseract.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



# **Part V — Unity Catalog Volumes and Document Ingestion**

## **16. Why use Unity Catalog volumes?**

The document pipeline needs a place to store original files before converting them into structured records.

Unity Catalog volumes provide governed storage for non-tabular files, including PDFs, images, Word files, and other document formats.

A volume uses the namespace:

```
catalog.schema.volume
```

Files are accessed using:

```
/Volumes/catalog/schema/volume/path/file.pdf
```

A Delta table is different: it stores queryable rows and columns and is addressed using its table name.

Databricks recommends volumes for governing non-tabular data. Volumes can be managed by Databricks or mapped to external cloud storage.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **17. Suggested banking storage layout**

```
banking
├── raw
│   ├── policy_files/           # Unity Catalog volume
│   │   ├── home_loan_v3.pdf
│   │   ├── income_policy.docx
│   │   └── underwriting.html
│   │
│   └── application_files/      # Separate UC volume
│       ├── APP-1001.pdf
│       └── APP-1002.png
│
└── prepared
    ├── document_manifest      # Delta table
    ├── parsed_documents       # Delta table
    └── document_elements      # Delta table
```

The exact storage separation should follow the organization's actual data classification and access requirements.

In particular, customer application files may require more restrictive permissions than general internal policy documents.

## **18. Create a volume**

Assuming the `banking` catalog exists and the executing user has appropriate privileges:

```
CREATE SCHEMA IF NOT EXISTS banking.raw;
```

Then:

```
CREATE VOLUME IF NOT EXISTS
  banking.raw.policy_files;
```

Databricks volume files can then be accessed under:

```
/Volumes/banking/raw/policy_files/
```

### **18.1 Grant read access**

```
GRANT USE CATALOG
ON CATALOG banking
TO `policy_ingestion_service`;

GRANT USE SCHEMA
ON SCHEMA banking.raw
TO `policy_ingestion_service`;

GRANT READ VOLUME
ON VOLUME banking.raw.policy_files
TO `policy_ingestion_service`;
```

Unity Catalog volume operations use privileges such as `READ VOLUME` and `WRITE VOLUME`, in addition to the relevant catalog and schema usage permissions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



A production ingestion identity should receive only the privileges required for its work.

## **19. Reading document files through Spark**

Spark's `binaryFile` reader produces a DataFrame containing raw binary content and file metadata.

```
documents = (    spark.read    .format("binaryFile")    .load("/Volumes/banking/raw/policy_files/"))documents.select(    "path",    "length",    "modificationTime").show(truncate=False)
```

The DataFrame normally includes:

| Column             | Meaning                     |
| ------------------ | --------------------------- |
| `path`             | Location of the source file |
| `modificationTime` | File modification timestamp |
| `length`           | File size in bytes          |
| `content`          | Raw file bytes              |

### **Why binary content?**

The parser requires the actual document bytes.

For example, `ai_parse_document` accepts binary document content rather than expecting the application to flatten the document into text first.

### **Important Spark consideration**

Avoid collecting entire large binary datasets into the driver process.

For scalable ingestion, use Spark transformations or supported Databricks document-processing workflows that operate over the data in an appropriate execution environment.

# **Part VI — Databricks Document Parsing**

## **20. What is&#x20;**`ai_parse_document`**?**

`ai_parse_document` is a managed Databricks AI Function for converting supported document formats into structured information.

It processes document content and identifies layout elements such as paragraphs, section headers, tables, figures, captions, footnotes, and page markers.

As of November 2026, Databricks documents output schema version `2.0`, returned as a `VARIANT` value. The function is supported on compatible Databricks Runtime 17.3+ or supported serverless environments, with regional availability requirements.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Input and output contract**

**Binary document**

PDF · JPEG · PNG · TIFF · DOCX · PPTX

**ai_parse_document()**

**Structured VARIANT**

Elements · Layout · Pages · Confidence · Error status

### **Important distinction**

`ai_parse_document` is not the same as `ai_extract`.

**Parsing** reconstructs the document's structure and content.

**Extraction** identifies specified business fields from that content.

Databricks' Intelligent Document Processing architecture treats parsing, extraction, classification, and search preparation as complementary stages.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



## **21. Parse PDFs with Databricks SQL**

This is a current documented pattern:

```

SELECT
  path,
  ai_parse_document(
    content,
    map('version', '2.0')
  ) AS parsed
FROM READ_FILES(
  '/Volumes/banking/raw/policy_files/',
  format => 'binaryFile'
);

```

This requires:

- Documents stored in the specified volume.
- A supported SQL warehouse or runtime.
- Access to the managed AI Function.
- Appropriate source permissions.
- Supported document sizes and formats.

It is not an executed query in this lesson.

### **What does this query accomplish?**

`READ_FILES` reads each source file and exposes its bytes.

`ai_parse_document` converts the binary document into structured elements.

The resulting `parsed` column contains the structured representation.

The source `path` is retained for provenance.

## **22. Parse files with PySpark**

You can also use Spark's binary-file reader and call the AI Function using `expr()`.

```
from pyspark.sql import functions as Fsource_path = (    "/Volumes/banking/raw/policy_files/")documents = (    spark.read    .format("binaryFile")    .load(source_path))parsed_documents = (    documents    .withColumn(        "parsed",        F.expr(            "ai_parse_document("            "content, map('version', '2.0'))"        )    ))display(    parsed_documents.select(        "path",        "parsed"    ))
```

This follows Databricks' documented Spark integration.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why use PySpark?**

PySpark is useful when parsing is part of a broader data engineering pipeline that also performs filtering, enrichment, validation, and persistence.

For example:

```
Read files
    ↓
Filter supported inputs
    ↓
Parse documents
    ↓
Inspect errors
    ↓
Normalize elements
    ↓
Write Delta tables
```

### **A practical cost concern**

Parsing every file again whenever a notebook runs is generally undesirable.

Use incremental processing, source hashes, or supported job tasks when the corpus is large or frequently updated.

## **23. Understand the&#x20;**`VARIANT`**&#x20;output**

A simplified representation of the `ai_parse_document` output is:

```

{
  "document": {
    "pages": [
      {
        "id": 0,
        "image_uri": null
      }
    ],
    "elements": [
      {
        "id": 0,
        "type": "title",
        "content": "Home Loan Policy",
        "confidence": 0.99,
        "bbox": [
          {
            "page_id": 0,
            "coord": [40, 30, 520, 90]
          }
        ],
        "description": null
      },
      {
        "id": 1,
        "type": "section_header",
        "content": "Income Requirements",
        "confidence": 0.98,
        "bbox": [
          {
            "page_id": 0,
            "coord": [40, 110, 530, 150]
          }
        ],
        "description": null
      }
    ]
  },
  "error_status": [],
  "metadata": {
    "version": "2.0"
  }
}

```

This is an illustrative subset of the documented structure, not an actual parser response. Exact values and identifiers are model-generated or service-generated.

### **Important fields**

| Field                | Meaning                                |
| -------------------- | -------------------------------------- |
| `document.elements`  | Ordered detected content elements      |
| `element.id`         | Element position identifier            |
| `element.type`       | Text, table, figure, heading, etc.     |
| `element.content`    | Extracted content                      |
| `element.confidence` | Reported content-extraction confidence |
| `element.bbox`       | Position on rendered page              |
| `document.pages`     | Page records                           |
| `error_status`       | Parsing error details                  |
| `metadata.version`   | Output-schema version                  |

The current documented element types include `text`, `table`, `figure`, `signature`, `title`, `caption`, `section_header`, `page_header`, `page_footer`, `page_number`, and `footnote`.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



### **Why preserve bounding boxes?**

A bounding box identifies where an element appeared on the page.

This can support:

- Visual review.
- Source highlighting.
- Citation verification.
- Matching labels to nearby values.
- Locating extraction errors.

The documented coordinates are relative to rendered page images, so they should not be assumed to use the original PDF's coordinate system.

## **24. Tables and figures in parsed output**

For version 2.0, Databricks represents parsed tables as HTML content.

This is useful because row and column relationships can be retained in a structured format.

### **Conceptual table element**

```
{
  "type": "table",
  "content": "<table><tr><th>Applicant</th><th>Evidence</th></tr><tr><td>Self-employed</td><td>Tax assessment</td></tr></table>"
}
```

### **What about figures?**

A chart or diagram may not have an obvious textual equivalent.

Databricks can generate descriptions for supported figure elements.

The parser can also retain rendered page images in a Unity Catalog volume, allowing downstream multimodal processing.

### **Configuration options**

| Option                    | Purpose                                |
| ------------------------- | -------------------------------------- |
| `version`                 | Pins output schema, currently `2.0`    |
| `imageOutputPath`         | Saves rendered page images             |
| `descriptionElementTypes` | Controls supported figure descriptions |
| `pageRange`               | Parses selected pages                  |

Example:

```
SELECT
  path,
  ai_parse_document(
    content,
    map(
      'version', '2.0',
      'imageOutputPath',
      '/Volumes/banking/raw/parsed_page_images/',
      'descriptionElementTypes',
      'figure'
    )
  ) AS parsed
FROM READ_FILES(
  '/Volumes/banking/raw/policy_files/',
  format => 'binaryFile'
);
```

The destination volume must exist and be writable by the executing identity.

### **Performance trade-off**

Figure descriptions and saved page images may improve multimodal retrieval and visual verification.

They can also increase processing, storage, and operating cost.

Enable them where the source documents and downstream tasks justify the additional information.

# **Part VII — Persisting Parsed Documents in Delta Lake**

## **25. Why retain both the raw document and parsed output?**

A well-designed ingestion pipeline preserves several forms of the same document.

| Artifact               | Purpose                                           |
| ---------------------- | ------------------------------------------------- |
| Original file          | Authoritative source and reprocessing             |
| Source manifest        | Identity, hash, version, classification           |
| Parsed result          | Reconstructed structure and extraction confidence |
| Normalized elements    | Queryable paragraphs, tables, headings, figures   |
| Retrieval-ready chunks | Search and RAG                                    |

The original document should not be discarded after parsing.

If a new parser produces better results, the team may need to reprocess the original.

If an employee challenges an answer, the team may need to inspect the original page.

If a regulator or reviewer requests provenance, normalized text alone may be insufficient.

## **26. Define a source manifest**

A manifest records document identity and ingestion metadata.

```
CREATE TABLE IF NOT EXISTS banking.prepared.document_manifest (
    document_id STRING,
    document_version INT,
    source_path STRING,
    source_sha256 STRING,
    content_type STRING,
    classification STRING,
    approval_status STRING,
    ingestion_timestamp TIMESTAMP
)
USING DELTA;
```

### **Why include a hash?**

A SHA-256 hash can help detect whether the source bytes have changed.

Example:

```
import hashlibdef source_hash(document_bytes: bytes) -> str:    return hashlib.sha256(        document_bytes    ).hexdigest()
```

This is useful for deduplication and reprocessing decisions.

However, identical bytes do not guarantee identical business applicability.

A document's approval status or effective dates may change without its file bytes changing.

The pipeline must account for both content changes and metadata changes.

## **27. Store parsed results**

A straightforward first step is storing the complete structured output in a Delta table.

```
CREATE TABLE IF NOT EXISTS banking.prepared.parsed_documents (
    source_path STRING,
    parser_version STRING,
    parsed VARIANT,
    processed_at TIMESTAMP
)
USING DELTA;
```

The following example creates a new snapshot table from source files. It is intended for a first run, not an idempotent recurring production job.

```

CREATE OR REPLACE TABLE
  banking.prepared.parsed_documents
USING DELTA
AS
SELECT
  path AS source_path,
  '2.0' AS parser_version,
  ai_parse_document(
    content,
    map('version', '2.0')
  ) AS parsed,
  current_timestamp() AS processed_at
FROM READ_FILES(
  '/Volumes/banking/raw/policy_files/',
  format => 'binaryFile'
);

```

`CREATE OR REPLACE` changes the complete table contents on each run. Do not use that strategy casually for a shared production table containing manually reviewed or incrementally maintained records.

For a production pipeline, prefer a controlled incremental strategy keyed by document identity, source revision, and parser configuration.

### **Why store&#x20;**`VARIANT`**?**

It preserves the structured result without requiring every nested field to be represented in a separate column.

This is useful because different documents can contain different element types.

Downstream processing can later extract the required fields into normalized tables.

## **28. Flatten document elements**

Suppose the parsed result contains:

```
document.elements
```

Each element has a type, content, confidence, and location information.

We can turn the array into separate records.

Databricks supports `variant_explode` for working with `VARIANT` arrays.

```

SELECT
  p.source_path,
  e.value:id::INT AS element_id,
  e.value:type::STRING AS element_type,
  e.value:content::STRING AS content,
  e.value:confidence::DOUBLE AS confidence,
  e.value:bbox AS bounding_boxes,
  p.parser_version
FROM banking.prepared.parsed_documents AS p,
LATERAL variant_explode(
  p.parsed:document.elements
) AS e;

```

This is a Databricks SQL pattern for environments supporting `VARIANT` and `variant_explode`.

The result could look like:

| element_id | element_type   | content                       | confidence |
| ---------- | -------------- | ----------------------------- | ---------- |
| 0          | title          | Home Loan Policy              | 0.99       |
| 1          | section_header | Income Verification           | 0.98       |
| 2          | text           | Applicants must verify income | 0.96       |
| 3          | table          | HTML table content            | 0.93       |

These are illustrative parser values.

### **28.1 Why normalize the elements?**

Once elements are represented as records, the pipeline can:

- Inspect low-confidence content.
- Identify tables and figures.
- Reconstruct section hierarchy.
- Remove repeated headers and footers.
- Preserve page coordinates.
- Apply specialized downstream processing.

### **28.2 Preserve element order**

`element_id` identifies the element's position within the parsed document.

For display or reconstruction, order elements explicitly by that value.

Do not rely on the physical row order of a Delta table.

### **28.3 Preserve full location metadata**

A single element may have bounding boxes associated with one or more pages.

Store the original bounding-box array rather than arbitrarily selecting only its first coordinate.

This helps retain provenance for content that spans page boundaries.

# **Part VIII — Provenance and Source Traceability**

## **29. What is provenance?**

Provenance describes where information came from and how it was processed.

For our banking assistant, a typical evidence chain is:

**Original policy document**

Source path and source hash

**Parsed document**

Parser version and result

**Element**

Heading, table, paragraph and page location

**Retrieval chunk**

Stable chunk ID and source references

**Search result**

Returned passage and index metadata

**Generated answer**

Claim and cited chunk ID

If any part of this chain is lost, source verification becomes more difficult.

### **29.1 Proposed provenance contract**

```
{
  "document_id": "HOME-LOAN-POLICY",
  "document_version": 3,
  "source_path": "/Volumes/banking/raw/policy_files/home_loan_v3.pdf",
  "source_sha256": "example-hash",
  "parser_name": "ai_parse_document",
  "parser_version": "2.0",
  "element_id": 14,
  "page_id": 3,
  "element_type": "table",
  "section_id": "4.2"
}
```

This is an application-designed record, not the exact native parser output.

The `page_id` field uses the parser's zero-based page index convention. When displaying citations to users, a human-facing page number may instead be one-based.

### **29.2 Document identity versus source path**

Do not assume that the full path is a stable business identifier.

For example:

```
/Volumes/banking/raw/policy_files/home_loan_v3.pdf
```

may be renamed or moved.

A separate stable `document_id` is often a better reference.

The source path remains useful for resolving the original file, while document identity supports business-level version management.

### **29.3 Citation correctness**

Suppose the assistant answers:

> Self-employed applicants must provide tax assessments.

A citation to the correct document is useful, but a document-level citation may be too broad.

A stronger citation points to the particular section, page, or chunk containing the requirement.

The application should verify that the citation resolves to the expected evidence.

It should also assess whether that evidence supports the claim.

# **Part IX — Cleaning, Quality Control, and Failure Handling**

## **30. Extraneous content in documents**

Not all extracted content is equally useful for retrieval.

A policy PDF may contain:

- Repeated page headers.
- Page footers.
- Navigation links.
- Legal disclaimers.
- Copyright notices.
- Decorative images.
- Blank pages.
- Watermarks.
- Obsolete appendix references.

Some of these may be noise.

Others may contain essential information.

For example, a legal disclaimer or footnote may materially change how a policy should be interpreted.

### **The danger of aggressive cleaning**

Suppose the source says:

> The maximum loan tenure is 25 years.\*

And a footnote states:

> \*Exceptions require separate authorization.

If the cleaning pipeline removes all footnotes, it changes the practical meaning.

A better design preserves important exceptions, references, and qualifiers.

### **Suggested cleaning policy**

| Content                    | Typical treatment                               |
| -------------------------- | ----------------------------------------------- |
| Repeated decorative header | Remove from retrieval text if verified safe     |
| Page number                | Preserve as metadata                            |
| Section heading            | Preserve as structural context                  |
| Policy footnote            | Preserve near applicable clause                 |
| Table                      | Preserve row/column relationships               |
| Blank page                 | Exclude from retrieval, retain ingestion record |
| Figure with relevant rules | Preserve or describe appropriately              |
| Draft watermark            | Preserve approval information as metadata       |

**Cleaning is a semantic decision, not merely a string manipulation.**

## **31. Document extraction quality metrics**

A parser should be evaluated against representative source documents.

Useful measures include:

| Metric                     | What it assesses                                |
| -------------------------- | ----------------------------------------------- |
| Character error rate (CER) | Incorrect characters relative to reference text |
| Word error rate (WER)      | Incorrect words relative to reference text      |
| Layout accuracy            | Correct identification of document regions      |
| Reading-order accuracy     | Correct sequence of extracted content           |
| Table structure accuracy   | Preservation of rows and columns                |
| Field extraction accuracy  | Correct business values                         |
| Page coverage              | Percentage of pages processed successfully      |
| Provenance coverage        | Percentage of elements with usable references   |
| Processing failure rate    | Documents that could not be parsed              |

### **Character error rate**

A common definition is:

\\[ CER=\frac{S+D+I}{N} \\]

Where:

- \\(S\\) is character substitutions.
- \\(D\\) is deletions.
- \\(I\\) is insertions.
- \\(N\\) is the number of reference characters.

Lower CER generally indicates better character recognition.

However, CER alone does not establish table or business correctness.

A parser might recognize every word correctly but associate the wrong number with the wrong field.

### **Why confidence is not enough**

Databricks' parser can return confidence scores for extracted element content.

A high-confidence text element may still be associated with the wrong table row or effective policy version.

Confidence is useful diagnostic information, but it is not a replacement for source-level evaluation.

## **32. Validate parsed data before indexing**

A useful pipeline should include data-quality gates.

**File validity**

Supported format, acceptable size, readable bytes

**Parsing success**

No unhandled parser errors

**Text coverage**

Required pages and sections extracted

**Structural integrity**

Tables, headings, and references preserved

**Business metadata**

Source, version, approval and classification known

**Index readiness**

Nonempty, appropriately structured content

### **Example: Detect parser errors**

For version 2.0 results, errors are represented in the `error_status` array.

A SQL query can inspect records with errors:

```
SELECT
  source_path,
  parsed:error_status AS errors
FROM banking.prepared.parsed_documents
WHERE SIZE(
  from_json(
    to_json(parsed:error_status),
    'ARRAY<STRUCT<error_message: STRING, page_id: INT>>'
  )
) > 0;
```

This illustrates one way to convert the `VARIANT` array into a typed value for inspection. Actual implementations can also flatten the error array with `variant_explode` and should handle null or malformed results explicitly.

### **Failure handling policy**

A failed document should not simply disappear.

The pipeline may mark it for:

- Retry.
- Alternate parser.
- Manual review.
- Quarantine.
- Rejection with a recorded reason.

For banking, silent document omission can lead to incomplete retrieval and unsupported conclusions.

# **Part X — Incremental Processing and Operational Design**

## **33. Why incremental processing matters**

Suppose the repository contains 100,000 documents.

Each day, 200 documents are added and 50 are revised.

Reprocessing all 100,000 documents every day may be wasteful.

The application should identify what changed.

Potential change signals include:

- New file paths.
- Modification timestamps.
- Source content hashes.
- Business metadata revisions.
- Parser-version changes.

### **Reprocessing rules**

| Change                  | Required action                                               |
| ----------------------- | ------------------------------------------------------------- |
| New document            | Parse and register                                            |
| Content changed         | Reparse and update downstream data                            |
| Parser upgraded         | Consider reprocessing affected documents                      |
| Approval status changed | Update eligibility/filtering and index as needed              |
| Effective date changed  | Update relevant metadata and retrieval logic                  |
| Document retired        | Remove from active retrieval scope, preserve required history |

### **Databricks AI Function tasks**

Databricks now supports AI Function tasks in Lakeflow Jobs as Beta features, including `ai_parse_document` tasks.

These tasks can process new or changed documents from a volume or table and write results to a Unity Catalog table.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



This can simplify recurring document-processing jobs.

For more control, teams may implement SQL or PySpark pipelines that manage their own change detection, parser configuration, validation, and write behavior.

## **34. End-to-end bank ingestion pipeline**

**Policy file arrives**

**Ingestion checks**

File type · Size · Hash · Source authorization

**Document parsing**

Python parser / OCR / ai_parse_document

**Persist structured output**

Delta Lake + Unity Catalog

**Quality gates**

Coverage · Structure · Metadata · Errors

**Retrieval preparation**

Chunking · Context enrichment · Metadata

**AI Search indexing**

Embedding generation and synchronization

**Retrieval evaluation**

Representative banking questions

This is the complete source-to-search preparation lifecycle.

The final stage is important because a successfully parsed and indexed document is not automatically easy to retrieve.

# **Part XI — From Parsing to Retrieval Preparation**

## **35. How parsing connects to chunking**

Parsing produces document structure.

Chunking determines how that structure is divided into retrievable units.

These are related, but different operations.

### **Parsing output**

```
Document title
Section header
Paragraph
Paragraph
Table
Footnote
Section header
Paragraph
```

### **Chunking output**

```
Chunk 1:
Document title + section header + paragraph

Chunk 2:
Section header + paragraph + table

Chunk 3:
Section header + paragraph + footnote
```

Good chunking preserves meaningful relationships.

For example, a table should not be split in a way that disconnects column headings from their values.

A policy exception should not be separated from the rule it qualifies without preserving the reference.

The full mechanics of token-based, recursive, semantic, and parent-child chunking will be covered in later Domain 2 lessons.

## **36. Current Databricks&#x20;**`ai_prep_search`

Databricks provides `ai_prep_search()` as a Beta function that can transform parsed documents into retrieval-ready chunks.

It accepts `ai_parse_document` structured results or plain text and can enrich each chunk with titles, section headings, page references, and document context.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS



This creates a useful separation:

```
ai_parse_document()
        ↓
Structured document elements
        ↓
ai_prep_search()
        ↓
Semantic chunks
        ↓
AI Search source table
```

### **Practical SQL example**

```

WITH parsed_documents AS (
  SELECT
    path,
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
    path,
    ai_prep_search(parsed) AS prepared
  FROM parsed_documents
)
SELECT
  chunk.value:chunk_id::STRING AS chunk_id,
  chunk.value:chunk_position::INT
    AS chunk_position,
  chunk.value:chunk_to_retrieve::STRING
    AS chunk_to_retrieve,
  chunk.value:chunk_to_embed::STRING
    AS chunk_to_embed,
  p.path AS source_uri
FROM prepared_documents AS p,
LATERAL variant_explode(
  p.prepared:document.contents
) AS chunk;

```

This follows the documented function composition and requires the supported `ai_prep_search` environment, including Databricks Runtime 18.2+ where applicable.

### **Two important output fields**

| Field               | Purpose                                               |
| ------------------- | ----------------------------------------------------- |
| `chunk_to_retrieve` | The source content to return as evidence              |
| `chunk_to_embed`    | Context-enriched text prepared for semantic embedding |

Why distinguish them?

Adding a document title, section header, or relevant summary can improve how a chunk is represented during retrieval.

But the content presented as evidence should remain attributable to the original source.

This separation can help improve retrieval while preserving source fidelity.

### **Current limitation**

`ai_prep_search` is Beta, and its output is versioned.

Production designs should pin supported schema versions where appropriate and validate the output before integrating it with long-lived pipelines.

# **Part XII — Worked Banking Scenarios**

## **37. Scenario A: Text-based mortgage policy PDF**

**Source:** A machine-readable PDF containing simple paragraphs.

**Goal:** Extract policy content for RAG.

**Appropriate initial solution:** `pypdf` or a suitable PDF parser.

A managed document parser is also a valid option when structural extraction, consistency across document types, or operational integration justifies it.

**Reasoning:** OCR may be unnecessary because text is already embedded.

### **Main concern**

Preserve page references, section identifiers, and policy versions.

## **38. Scenario B: Scanned income statement**

**Source:** A JPEG image of a paper income statement.

**Goal:** Recognize text and prepare structured values.

**Appropriate approach:** OCR followed by information extraction and validation.

For a Python-library selection scenario, `pytesseract` is relevant.

For a managed Databricks workflow, `ai_parse_document` can process supported image inputs.

**Reasoning:** A scanned image cannot be processed like a plain text-based PDF.

### **Main concern**

Recognition errors in financial values and label-value relationships.

## **39. Scenario C: Complex mortgage policy table**

**Source:** A PDF with multiple columns and tables.

**Goal:** Answer questions about requirements for different applicant categories.

**Appropriate approach:** A layout-aware parser, such as Databricks Document Parsing, followed by structure-preserving retrieval preparation.

**Reasoning:** The row and column relationships are necessary to answer correctly.

### **Main concern**

Avoid flattening the table into a sequence that loses which requirement belongs to which applicant category.

## **40. Scenario D: HTML underwriting manual**

**Source:** HTML pages containing headings, navigation, and policy content.

**Goal:** Prepare relevant policy sections for RAG.

**Appropriate approach:** Beautiful Soup or another HTML content parser, with main-content extraction and source metadata.

**Reasoning:** The HTML DOM already provides useful structural elements.

### **Main concern**

Do not index navigation menus, repeated page furniture, or unrelated links as if they were the authoritative policy text.

## **41. Scenario E: Mixed repository**

**Source:** Thousands of PDFs, DOCX files, image scans, and presentations.

**Goal:** Build a repeatable enterprise knowledge pipeline.

**Appropriate approach:** A document processing workflow that supports multiple formats, with governed source storage, consistent output contracts, quality validation, and incremental processing.

Databricks `ai_parse_document` is especially relevant because it supports multiple document types and integrates with Delta Lake, Lakeflow, and subsequent AI Functions.

### **Main concern**

The system must handle different structures and failure modes without silently discarding unsupported or poorly parsed documents.

# **Part XIII — Architectural Trade-offs**

## **42. Traditional parsing versus managed document understanding**

| Dimension                     | Traditional Python libraries          | Databricks `ai_parse_document`                     |
| ----------------------------- | ------------------------------------- | -------------------------------------------------- |
| Simple text-based PDF         | Often sufficient                      | Also supported                                     |
| Scanned images                | Separate OCR capability needed        | Supported document parsing                         |
| Complex layouts               | Requires suitable libraries and logic | Layout-aware structured output                     |
| Tables and figures            | Parser-specific handling              | Structured elements, supported figure descriptions |
| Control over algorithms       | High                                  | Managed behavior                                   |
| Infrastructure responsibility | More developer-managed                | More managed                                       |
| Databricks integration        | Custom code needed                    | Native SQL and Spark integration                   |
| Output structure              | Library-specific                      | Documented versioned schema                        |
| Cost                          | Library compute and maintenance       | Managed AI Function processing costs               |

There is no universally best parser.

A small collection of straightforward documents may not justify a complex managed pipeline.

A large, heterogeneous corpus with tables and scans may justify a more capable document-understanding system.

Evaluate the actual corpus, not only the advertised format support.

## **43. OCR versus native extraction**

**Native text extraction** is usually attractive when the source already has reliable embedded text.

**OCR** is necessary when the relevant information exists only as pixels.

A hybrid pipeline may inspect the source and select the appropriate technique.

For example:

```
PDF received
     ↓
Does it contain usable embedded text?
     ├── Yes → Native extraction
     └── No  → OCR / document understanding
```

However, a PDF with some embedded text can still contain important scanned tables.

Therefore, the decision should consider page-level coverage and layout quality, not just whether `extract_text()` returns a nonempty string.

## **44. Cost versus fidelity**

A simple parser may be inexpensive but fail on complex tables.

A managed document-understanding model may preserve more structure but consume additional resources.

The correct engineering choice depends on the consequences of extraction errors.

For example:

- A minor formatting error in a general FAQ may be tolerable.
- A misplaced decimal in a financial statement is much more serious.
- A lost policy exception can materially change the meaning of a lending requirement.

Higher-fidelity processing should be prioritized where the business risk justifies it.

# **Part XIV — Certification Exam Relevance**

## **45. What the official exam expects**

The March 2026 exam guide identifies several Data Preparation objectives, including choosing an appropriate Python extraction package, filtering extraneous content, selecting chunking strategies, writing prepared chunks into Delta Lake and Unity Catalog, and evaluating retrieval performance.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26



Lesson 2.1 concentrates on the beginning of that lifecycle: **turning source documents into reliable structured content**.

### **Worked exam-reasoning patterns**

| Scenario                                       | Appropriate reasoning                                |
| ---------------------------------------------- | ---------------------------------------------------- |
| Scanned JPEG or PNG                            | OCR, such as `pytesseract`                           |
| Simple machine-readable PDF                    | PDF text parser                                      |
| DOCX with headings and tables                  | `python-docx` or structure-aware parser              |
| HTML containing navigation noise               | Beautiful Soup and content filtering                 |
| Complex financial tables                       | Layout-aware parsing                                 |
| Many mixed-format documents                    | Standardized managed parsing pipeline                |
| Need page-level citations                      | Preserve page IDs and source metadata                |
| Text is correct but tables are misinterpreted  | Investigate layout and table structure               |
| Document updated but search returns old result | Investigate source changes and index synchronization |
| Missing source document                        | Fix ingestion/coverage, not merely the prompt        |
| Repeated parsing costs too much                | Use incremental processing and change detection      |

### **Important exam distinctions**

**Parsing is not chunking.** Parsing reconstructs document content and structure. Chunking prepares retrieval units.

**OCR is not semantic extraction.** OCR identifies text; extraction determines business-field meaning.

**Unity Catalog volumes are not Delta tables.** Volumes govern files; tables store queryable records.

**A valid parser response is not proof of retrieval quality.** Evaluate downstream behavior.

**Document confidence is not business correctness.** Validate critical values and source relationships.

## **46. Key principles to retain**

**Understand the source format**

Different formats require different extraction strategies.

**Preserve structure**

Headings, tables, footnotes and reading order can carry essential meaning.

**Use OCR where needed**

Scanned image content requires recognition before ordinary text processing.

**Preserve original documents**

Raw files enable auditing, verification and reprocessing.

**Govern source storage**

Unity Catalog volumes provide file-oriented access controls.

**Use appropriate Databricks parsing tools**

ai_parse_document converts supported documents into structured elements.

**Record provenance**

Document IDs, versions, pages and element locations support verifiable citations.

**Validate quality before indexing**

Parsing success and source coverage are separate from retrieval relevance.

**Process changes incrementally**

Avoid repeatedly parsing unchanged sources without reason.

**Treat ingestion as part of answer quality**

Upstream errors propagate into retrieval and generation.

## **47. Official references**

[Databricks Generative AI Engineer Associate — Official March 2026 Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Domain 2 data-preparation and package-selection objectives

[Databricks Document Parsing](https://docs.databricks.com/aws/en/agents/agent-bricks/document-parsing?utm_source=chatgpt.com)Current supported formats, UI, APIs and batch processing

[ai_parse_document SQL Function](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_parse_document?utm_source=chatgpt.com)Version 2.0 schema, elements, tables, page coordinates and examples

[Unity Catalog Volumes](https://docs.databricks.com/aws/en/volumes?utm_source=chatgpt.com)Governed file storage and volume paths

[Intelligent Document Processing on Databricks](https://docs.databricks.com/aws/en/agents/agent-bricks/intelligent-document-processing?utm_source=chatgpt.com)Parsing, extraction, classification and production ingestion workflows

[ai_prep_search Function](https://docs.databricks.com/aws/en/sql/language-manual/functions/ai_prep_search?utm_source=chatgpt.com)Structure-aware retrieval chunks and embedding-ready context
