---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 5 — Governance, Safety, and Responsible GenAI**

## **Lesson 5.2: Sensitive Data Protection, PII Masking, and Privacy-Preserving GenAI**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

First principles · Data minimization · Masking and tokenization · Unity Catalog · Unity Gateway · AI Search · MLflow privacy · Banking applications · No knowledge checks

## **1. What we are solving**

In Lesson 5.1, we established the governance foundations: Unity Catalog permissions, row filters, column masks, ABAC, authorized retrieval, and Unity Gateway controls.

Lesson 5.2 concentrates on one of the most consequential questions in enterprise GenAI:

**How can an application use sensitive information to perform a legitimate task without unnecessarily exposing, copying, retaining, or disclosing it?**

Our fictional Enterprise Mortgage Policy Assistant has several possible workloads:

- Answer general mortgage-policy questions.
- Summarize a customer's financial documents.
- Extract income evidence.
- Calculate loan-to-value ratios.
- Prepare an underwriting review for an authorized employee.

These workloads require different amounts of sensitive data.

An employee asking about general mortgage documentation usually does not need to supply a customer's identity number.

An authorized document-extraction workflow may legitimately need to examine financial details but still might not need to send direct identifiers to a generation model.

The architecture must make that distinction before processing begins.

### **The central principle**

**Privacy-preserving GenAI is primarily about controlling data flow, not merely hiding sensitive strings at the end of a response.**

The best control prevents unnecessary sensitive information from entering a lower-trust processing stage at all.

## **2. Certification relevance**

The official Databricks Generative AI Engineer Associate guide identifies masking as a governance guardrail, alongside controls for malicious input, problematic source data, and legal or licensing requirements. 

This lesson expands that objective into a practical enterprise architecture.

A certification scenario may ask whether to mask source data, apply a Unity Gateway guardrail, restrict Unity Catalog access, or sanitize model output. Those are not interchangeable operations.

# **Part I — Understand the Privacy Threat Surface**

## **3. Sensitive information has a lifecycle**

A customer identifier can appear in far more places than its original source document.

**1. Source**

Loan applications, bank statements and income documents

**2. Ingestion**

File loaders, document parsers and OCR output

**3. Preparation**

Delta tables, cleaned text and document chunks

**4. Embedding**

Embedding-model requests and vector representations

**5. Retrieval**

AI Search index, returned passages and metadata

**6. Generation**

LLM prompt, model output and tool observations

**7. Serving**

Response payloads, sessions and application caches

**8. Observability**

MLflow traces, logs and inference tables

**9. Retention**

Backups, histories, archives and deletion processes

Protecting only the original Delta table does not automatically protect all these later representations.

A model call, search index, trace and generated answer can each create an additional disclosure path.

## **4. Classify the data and its permitted use**

For our fictional banking system:

| Data                              | Sensitivity                       | Typical permitted processing          |
| --------------------------------- | --------------------------------- | ------------------------------------- |
| Published general mortgage policy | Public/internal                   | Approved RAG and summarization        |
| Internal underwriting procedure   | Confidential                      | Authorized employee RAG               |
| Customer name                     | Personal information              | Identity-linked workflows only        |
| Customer identity number          | Highly sensitive identifier       | Minimize, mask or omit where possible |
| Account number                    | Confidential financial identifier | Authorized transactions/lookup only   |
| Annual income                     | Sensitive financial data          | Relevant underwriting calculations    |
| Loan amount/property value        | Transactional financial context   | Approved calculation and explanation  |
| API key or private credential     | Secret                            | Never include in model context        |

Sensitivity and business necessity are separate questions.

A loan amount can be sensitive even when it is not directly identifying.

A confidential underwriting rule may need protection even if it contains no PII.

## **5. The three privacy boundaries**

**Boundary A — Before retrieval or model processing**

Determine whether the data is necessary and authorized. Prefer exclusion, restricted views, and approved source publication.

**Boundary B — During model and tool execution**

Apply trusted authorization, supported request policies, data minimization, and strictly permitted operations.

**Boundary C — Before output and retention**

Validate disclosure, redact where required, protect logging, and apply appropriate retention and deletion procedures.

The important architectural rule is that protection at Boundary C cannot undo unnecessary exposure at Boundary A.

# **Part II — Data Minimization**

## **6. Data minimization from first principles**

Data minimization means using the smallest set of information that is adequate for the authorized task.

Suppose an underwriting employee asks:

> What documents would a self-employed applicant typically need?

A minimal model request might contain:

```json
{
  "product_type": "HOME_LOAN",
  "applicant_category": "SELF_EMPLOYED",
  "policy_as_of_date": "2026-11-19"
}
```

The model does not need:

```text
Full name
Identity number
Complete bank statement
Home address
Customer account number
```

The actual policy evidence may be retrieved from an approved internal policy index.

### **Why minimize before tokenization?**

Because tokenization converts text into model input tokens; it does not remove sensitive content.

If an identity number enters the tokenizer, it has already been supplied to the model-processing path.

Tokenization is not a privacy control.

## **7. Privacy-first request construction**

```python
from datetime import date
from typing import Literal
from pydantic import BaseModel, ConfigDict

class PolicyInput(BaseModel):
    model_config = ConfigDict(extra="forbid")
    product_type: Literal["HOME_LOAN"]
    applicant_category: Literal[
        "EMPLOYED",
        "SELF_EMPLOYED"
    ]
    as_of_date: date

def build_policy_question(
    request: PolicyInput
) -> str:
    return (
        "Explain the approved documentation "
        f"requirements for {request.applicant_category} "
        f"applicants seeking {request.product_type}, "
        f"as of {request.as_of_date.isoformat()}."
    )
```

The schema rejects additional fields, such as an unexpected `customer_identity_number`, instead of silently forwarding them to the model.

This is an example of **data minimization through contract design**.

### **Limitation**

A user could still insert sensitive content into a free-text question if the application accepts one.

For free-text interfaces, additional detection, validation and redaction may be appropriate.

# **Part III — Masking, Redaction, Pseudonymization, and Anonymization**

```mermaid
flowchart TD
    subgraph RawIngestion["1. Raw Ingestion & Boundary Control"]
        DOC["Raw Applicant Documents / Statements"] --> MIN["Data Minimization Gate"]
        MIN --> REST["banking.restricted.applicant_documents<br/>(Tag: pii=applicant_identifier)"]
    end

    subgraph PrivacyTransforms["2. Privacy Preservation Engine"]
        REST --> DYN["Dynamic Column Masking<br/>mask_applicant_id()"]
        REST --> PSEUDO["HMAC-SHA256 Pseudonymization<br/>pseudonymize_identifier()"]
        REST --> SCRUB["Text Redaction Regex / NER<br/>redact_emails()"]
    end

    subgraph ServingObservability["3. Safe Serving & Observability"]
        SCRUB --> SAN["banking.serving.sanitized_policy_chunks"]
        SAN --> IDX["Databricks AI Search Index"]
        IDX --> EP["Model Serving Endpoint"]
        EP --> REDACT_TRACE["MLflow Span Processor<br/>redact_sensitive_io()"]
        REDACT_TRACE --> IT["Sanitized Inference Tables & Traces"]
    end
```

## **8. Understand the four operations**

| Technique        | Example transformation                                                              | Can original be recovered?            | Typical use                                          |
| ---------------- | ----------------------------------------------------------------------------------- | ------------------------------------- | ---------------------------------------------------- |
| Redaction        | `customer@example.test` → `[EMAIL]`                                                 | Not from redacted value alone         | Remove unnecessary identifiers                       |
| Partial masking  | `123456789012` → `********9012`                                                     | Partial disclosure remains            | Recognition in authorized UI                         |
| Pseudonymization | `APPLICANT-A` → `CUST-TOKEN-42`                                                     | With protected mapping, yes           | Link records without exposing direct ID              |
| Anonymization    | Remove or generalize identifying attributes irreversibly to an appropriate standard | Should not reasonably be reidentified | Statistical analysis or release of deidentified data |

**Pseudonymization is not anonymization.**

If a token vault can resolve `CUST-TOKEN-42` to the original applicant, the record remains linkable to an individual.

Even when direct identifiers are removed, combinations of financial details, dates, locations or rare circumstances can permit reidentification.

## **9. What is deterministic masking?**

Deterministic masking produces the same masked representation for the same input under the same transformation.

For example:

```text
Original ID:  APPLICANT-001
Tokenized ID: CUST-TOKEN-A

Original ID:  APPLICANT-001
Tokenized ID: CUST-TOKEN-A
```

This helps preserve joins and relationships across records.

But it introduces a linkability risk: observers may recognize that two records refer to the same underlying customer.

### **Determinism is a trade-off**

| Benefit                   | Risk                                    |
| ------------------------- | --------------------------------------- |
| Stable joins              | Records become linkable                 |
| Repeatable processing     | Patterns can be correlated              |
| Easier deduplication      | Low-entropy values may be guessed       |
| Consistent downstream IDs | Token-vault compromise reveals mappings |

Use deterministic identifiers only where the workflow actually requires correlation.

## **10. Hashing is not automatically safe anonymization**

Consider:

```sql
sha2(customer_identity_number, 256)
```

The output no longer displays the original identifier.

But an attacker who can guess possible identifiers may hash candidates and compare them.

Databricks' sensitive-data guidance explicitly cautions that predictable-value SHA-256 hashes remain sensitive and recommends using hashing only where cross-dataset joining is necessary. 

### **Better for deterministic pseudonyms**

A keyed pseudonymization function may use a secret key:

\\[ T = \operatorname{HMAC}\_{K}(\text{identifier}) \\]

Unlike a plain unkeyed hash, computing the token requires knowledge of \\(K\\).

The key must be stored separately in an approved secrets or key-management system.

### **Important caveat**

HMAC-based tokens are still pseudonyms, not automatically anonymous data.

They also require thoughtful key rotation, access restrictions, domain separation, retention and reidentification controls.

# **Part IV — Practical Python Privacy Controls**

## **11. Build a simple sensitive-data detector**

For predictable data types such as email addresses, a regular expression can provide a basic detector.

```python
import re

EMAIL_PATTERN = re.compile(
    r"\b[A-Za-z0-9._%+-]+@"
    r"[A-Za-z0-9.-]+\.[A-Za-z]{2,}\b"
)

def redact_emails(text: str) -> str:
    return EMAIL_PATTERN.sub(
        "[EMAIL_REDACTED]",
        text
    )
```

Example:

```python
sample = (
    "Contact applicant at "
    "customer@example.test for documentation."
)
print(redact_emails(sample))
```

Illustrative output:

```text
Contact applicant at [EMAIL_REDACTED] for documentation.
```

### **Why this is only a basic example**

Regular expressions have limitations:

- They may miss unusual but valid formats.
- They can identify ordinary numbers as sensitive.
- They do not understand business context.
- They do not detect all personal information.
- They cannot determine whether the entire record is authorized.

For sensitive banking operations, use a reviewed detection strategy appropriate to the data and jurisdiction.

Databricks' current Unity Gateway Sensitive Data Detection policy uses deterministic detection with patterns, checksums and contextual information rather than relying exclusively on an LLM judge. 

## **12. Build a fail-closed preprocessing policy**

Suppose the bank permits only sanitized, internal-policy questions to reach the model.

We can distinguish a detected field from the decision about what to do with it.

```python
from dataclasses import dataclass
from typing import Literal

@dataclass(frozen=True)
class SanitizationResult:
    status: Literal["ACCEPTED", "REDACTED"]
    text: str
    detected_categories: tuple[str, ...]

def sanitize_policy_question(
    question: str
) -> SanitizationResult:
    if not question.strip():
        raise ValueError("Empty question")
    email_detected = bool(
        EMAIL_PATTERN.search(question)
    )
    sanitized = redact_emails(question)
    return SanitizationResult(
        status=(
            "REDACTED"
            if email_detected
            else "ACCEPTED"
        ),
        text=sanitized,
        detected_categories=(
            ("EMAIL",)
            if email_detected
            else ()
        )
    )
```

This separates classification from the actual transformed content.

### **Why this pattern is useful**

The application may decide:

```mermaid
flowchart TD
    Q1["Email detected in general-policy question"] --> A1["Redact and continue"]
    Q2["Direct identity number detected"] --> A2["Block or route to approved workflow"]
    Q3["Secret credential detected"] --> A3["Immediate security event + abort"]
```

However, the exact decision policy must come from trusted organizational requirements, not a model's preference.

### **Important warning**

The example detects only email-like strings. It must not be used as a comprehensive PII detector for real banking records.

## **13. Build deterministic keyed pseudonyms**

For a controlled internal join operation, an HMAC provides a useful teaching example.

```python
import hashlib
import hmac

def pseudonymize_identifier(
    identifier: str,
    secret_key: bytes
) -> str:
    normalized = identifier.strip().upper()
    if not normalized:
        raise ValueError("Identifier required")
    digest = hmac.new(
        secret_key,
        msg=(
            "mortgage-customer:v1:"
            + normalized
        ).encode("utf-8"),
        digestmod=hashlib.sha256
    ).hexdigest()
    return "CUST_" + digest
```

The example deliberately requires an externally supplied secret key.

Never hard-code a production HMAC key into an application artifact, MLflow model, notebook, or prompt.

### **What the example illustrates**

- The same normalized identifier and key produce the same token.
- The original value is not present in the output.
- The result is suitable as a stable pseudonym under an approved design.
- Recovery of the original identifier should require a separate authorized system of record or token vault.

For a high-assurance banking deployment, use an approved enterprise tokenization/key-management solution and assess key rotation, token linkage, normalization collisions and access controls.

# **Part V — Unity Catalog Column Masks and ABAC**

## **14. Column masking at query time**

Unity Catalog can apply a column mask when an authorized SQL query accesses a protected table.

Suppose we have:

```text
banking.restricted.applicant_records
```

with:

| Column               | Meaning                       |
| -------------------- | ----------------------------- |
| `application_id`     | Business case identifier      |
| `applicant_id`       | Restricted identity reference |
| `annual_income`      | Sensitive financial amount    |
| `applicant_category` | Generalized category          |

An internal analyst may need income aggregates without seeing applicant identities.

### **SQL mask function**

```sql
CREATE OR REPLACE FUNCTION
banking.security.mask_applicant_id(
    value STRING
)
RETURNS STRING
RETURN CASE
    WHEN is_account_group_member(
        'mortgage_investigators'
    ) THEN value
    ELSE '***REDACTED***'
END;
```

Apply the mask:

```sql
ALTER TABLE banking.restricted.applicant_records
ALTER COLUMN applicant_id
SET MASK banking.security.mask_applicant_id;
```

The statements assume the governance schema, relevant table and group exist and that an authorized administrator executes them.

### **Runtime behavior**

A supported query:

```sql
SELECT
    application_id,
    applicant_id,
    applicant_category
FROM banking.restricted.applicant_records;
```

returns the value allowed for the effective querying principal.

This is a data-access-layer control rather than an instruction to an LLM.

Databricks recommends ABAC for centrally managing many row filters and column masks. 

## **15. Different masking approaches**

**Full redaction**

Original

`APPLICANT-0042`

Masked

`[REDACTED]`

Suitable when the exact identifier is unnecessary.

**Partial masking**

Original

`123456789012`

Masked

`********9012`

Useful when an authorized workflow needs limited recognition. Some information remains exposed.

**Pseudonymization**

Original

`APPLICANT-0042`

Token

`CUST_A91F…`

Useful when approved downstream records must be linked without displaying the original identifier.

### **Selecting the correct mask**

If the consumer only needs counts, prefer dropping the identifier entirely.

If it must correlate records, evaluate deterministic pseudonymization.

If the interface must show a recognizable suffix, partial masking may be appropriate.

Do not expose the last four digits merely out of habit.

## **16. ABAC for organization-wide protection**

For a large banking environment, tagging sensitive columns and applying central policies scales better than manually editing each table.

Databricks Data Classification can scan tables for sensitive columns and apply governed system tags such as `class.email_address` and `class.us_ssn` under the supported configuration. 

### **Conceptual policy design**

```mermaid
flowchart TD
    C1["Classified columns"] --> C2["Governed classification tags"]
    C2 --> C3["ABAC mask policy"]
    C3 --> C4["Permitted or masked values at query time"]
```

### **Practical operating requirements**

Ensure that:

- Tags cannot be removed by untrusted principals.
- Mask functions are tested.
- Authorized exemptions are limited.
- Unsupported access paths are identified.
- Existing application queries remain compatible.
- Changes to masking policies are monitored.

A critical subtlety is that a materialized view or pipeline can permanently store data as it appeared to its run-as identity. The resulting output requires its own security assessment. 

# **Part VI — Securing Embeddings and AI Search**

## **17. Embeddings are derived sensitive data**

An embedding is a numerical representation generated from a source passage.

For example:

```text
Raw source:
Applicant APPLICANT-0042 earns SGD 120,000 annually.

Embedding:
[0.013, -0.028, 0.074, ...]
```

The numerical vector does not display the raw sentence.

But that does **not** prove the vector is anonymous or safe to share publicly.

Embeddings can preserve meaningful information about the underlying content.

Depending on the data, model, threat model and available auxiliary information, an attacker may infer sensitive attributes, identify related records or extract information through membership/inversion techniques.

### **Architectural rule**

**Classify embeddings and vector indexes according to the sensitivity of their source information and the risks of their intended use.**

Embedding generation is not a guaranteed anonymization operation.

## **18. Protect data before embeddings are generated**

Consider two designs.

Unsafe by default

Full customer document

Embedding model

Broadly available index

Unnecessary direct identifiers enter the embedding request and possibly the search corpus.

Privacy-first

Authorized source

Minimize and sanitize

Scoped index

Only appropriate content enters the model and index, with access separation enforced.

### **Important qualification**

Not all applications can remove sensitive content from embeddings.

A fraud or identity-investigation system may require more sensitive source information.

In that case, choose an explicitly approved embedding service, restricted index, scoped access and retention controls rather than pretending the vectors are anonymous.

## **19. The Unity Catalog → AI Search security gap**

This is one of the most important Databricks-specific details for the exam.

Current Databricks documentation states that **source-table ABAC policies do not propagate to AI Search indexes**.

An index can synchronize all rows from the source without enforcing the source's row filters or column masks during search queries. 

### **Implication**

Suppose:

```mermaid
flowchart TD
    T["Restricted Delta table"] --> M["ABAC masks applicant_id"]
    M --> I["AI Search index<br/>(Indexed as raw data without runtime user context)"]
```

Do not assume the index applies the same mask.

Furthermore, table-level row filters or column masks have restrictions when creating AI Search indexes directly. 

### **Safer index design**

Use a trusted publication pipeline that creates a purpose-specific, sanitized source table.

For example:

```mermaid
flowchart TD
    SRC["banking.restricted.applicant_documents"] --> JOB["Authorized preparation job<br/>(Explicit data minimization)"]
    JOB --> SAN["banking.serving.sanitized_policy_chunks"]
    SAN --> IDX["Vector Search Index<br/>(Safe for employee retrieval)"]
```

The index should not include the restricted values in the first place if those values are unnecessary.

### **Why this is stronger than output masking**

An output mask may prevent a value from appearing in the final answer.

But the sensitive value could already have entered retrieval, model context or traces.

Source sanitization avoids those earlier copies.

## **20. SQL: Publish a minimized source table**

Assume an approved source table already contains policy text and explicit sensitive metadata.

The safest approach is to use a tested sanitization function rather than merely omitting one column while leaving identifiers embedded in free text.

```sql
CREATE OR REPLACE TABLE
banking.serving.sanitized_policy_chunks
USING DELTA
AS
SELECT
    chunk_id,
    document_id,
    document_version,
    section_id,
    sanitized_text,
    content_hash,
    published_at
FROM banking.operations.verified_clean_policy_chunks;
```

This assumes `sanitized_chunk_text` was produced by a validated upstream cleaning process and that `privacy_review_status` is set through trusted quality controls.

### **Important production concern**

`CREATE OR REPLACE TABLE` is a bounded illustration.

A real publication workflow also needs to handle:

- Changed source text.
- Revoked approvals.
- Deletions.
- Index synchronization.
- Review failures.
- Release compatibility.
- Audit and retention requirements.

### **What not to do**

Do not create a "sanitized" corpus by simply dropping a column named `applicant_id` if the free-text content still includes the applicant's name or identity number.

## **21. AI Search access control**

Databricks AI Search provides authenticated access, encryption at rest/in transit, index permissions, selected-column synchronization and query filtering. 

These features support security, but the actual exposure still depends on:

- Which columns are synchronized.
- Which rows are published.
- Which principals can query the index.
- Which search results the application can return.
- Whether metadata filters are enforced by trusted code.
- Whether the runtime's service identity has broader access than the user.

### **Example index separation**

| Index                     | Intended content                    | Intended users                        |
| ------------------------- | ----------------------------------- | ------------------------------------- |
| General policy index      | Approved non-sensitive policy text  | General mortgage employees            |
| Underwriting policy index | Restricted internal procedures      | Authorized underwriting staff         |
| Case document index       | Sensitive case-specific information | Only appropriately entitled workflows |

For a restrictive bank environment, separate indexes can provide clearer resource boundaries at the expense of additional provisioning and synchronization.

A single global index with user-generated metadata filters is not a sufficient security design.

# **Part VII — Unity Gateway Sensitive-Data Policies**

## **22. Where Unity Gateway fits**

Unity Gateway governs supported AI service interactions, complementing Unity Catalog asset governance.

For our application:

```text
Unity Catalog:
    Who can access the model, index, table or tool?

Unity Gateway:
    What controls apply to supported model/tool traffic?

Application Layer:
    How does the app validate and transform data?
```

Unity Gateway's **Sensitive Data Detection** policy can inspect supported service requests and responses, then deny the interaction or mask detected values.

As of November 2026, the policy is documented as a Beta capability requiring the Unity Gateway Service Policies preview. 

## **23. What the built-in detector does**

Databricks documents deterministic sensitive-data detection rather than relying on a separate LLM-as-judge.

Supported actions include:

| Action   | Behavior                                                  | Example usage                                    |
| -------- | --------------------------------------------------------- | ------------------------------------------------ |
| `DENY`   | Block the interaction containing a match                  | Block requests containing prohibited identifiers |
| `MASK`   | Replace detected sensitive values with typed placeholders | Redact unnecessary PII                           |
| `ASK`    | Hold eligible MCP tool calls for approval                 | Require review for a sensitive tool operation    |
| Log mode | Observe policy matches without blocking                   | Evaluate a proposed control before enforcing     |

The `ASK` action is associated with supported MCP service interactions, not an unrestricted approval mechanism for all LLM requests.

### **Illustrative transformation**

Before request masking

Please summarize the fictional policy for customer `person@example.test`.

After a matching email redaction policy

Please summarize the fictional policy for customer `[EMAIL]`.

Conceptual illustration. Actual detected categories and placeholder tokens follow the Databricks policy configuration.

A masked model request may still answer the policy question because the email address wasn't necessary.

That is a good example of preserving task utility through privacy controls.

## **24. Configure a sensitive-data service policy**

The current documented UI workflow is:

1. Enable the Unity Gateway Service Policies preview where permitted.
2. Open Unity Gateway and select the relevant Model Service, Model Provider Service or MCP Service.
3. Open the Policies tab and create a Sensitive Data Detection policy.
4. Select the sensitive-data categories.
5. Choose `Deny`, `Mask`, or supported `Ask`.
6. Select Input, Output, or both phases.
7. Configure policy ordering and either Log or Enforce mode.
8. Test with synthetic positive and negative examples.

Databricks documents that managing the policy requires `MANAGE` on the relevant service. During the Beta, the built-in policies are Databricks-managed and are not functions on which you separately grant `EXECUTE`. 

### **Why start with Log mode?**

It can reveal:

- Which legitimate requests would be blocked.
- Which fields would be redacted.
- False positives.
- Missed identifiers.
- Impact on task quality.

But Log mode does **not** enforce the denial or masking decision.

Use it for calibration, not as a completed preventive control.

## **25. Model requests, responses and embedding inputs**

A key current-platform detail is that service policies also support certain embedding requests, not only conversational model traffic.

The documented interfaces include:

```text
openai/v1/embeddings
mlflow/v1/embeddings
```

with restrictions on input shapes and batch sizes. 

### **Why embedding-input policies matter**

If the application sends raw customer-document chunks to an embedding model, those chunks can contain direct identifiers.

A suitable policy can mask or deny matches before the embedding operation, provided the actual request travels through a supported service-policy path.

### **Current batch limitation**

For enforcing text guardrails on supported embedding requests, Databricks currently limits batches to 16 input items.

This matters when designing high-throughput embedding pipelines: an existing larger batch may need to be split or handled through a different approved architecture.

### **Critical caveat**

Do not assume the embedding guardrail covers arbitrary Python embedding libraries or external provider requests that bypass the governed service path.

The exact execution route must be verified.

## **26. Service-policy limitations**

Several limitations are essential for architecture and exam reasoning.

**Not every service type is covered.** Agent Services themselves are not universally protected by model/MCP service policies.

**Not every API is covered.** The current documentation excludes certain legacy text completion and inference request formats.

**Output inspection is not retroactive.** If text has already been streamed to a user, a later detection cannot retract it.

**Detection is category-dependent.** A bank-specific identifier may not match an available built-in category.

**Policy configuration is not source authorization.** Masking an identity number cannot make an otherwise unauthorized customer record appropriate to access.

Databricks explicitly documents the supported model APIs and exclusions. 

### **Architectural consequence**

A sensitive banking application should combine:

\\[ \text{Source minimization} + \text{Authorization} + \text{Supported gateway policies} + \text{Application validation} \\]

No single term is sufficient by itself.

# **Part VIII — Protecting Prompts, Context, and Generated Answers**

## **27. Sensitive data can enter through more than the user's question**

A model request may contain:

```text
System instructions
Developer/application instructions
User message
Retrieved document context
Tool observations
Conversation history
```

Sensitive information can enter through any of the lower-trust content sources.

For example, a tool may return the full customer profile when the model only needs the applicant category.

The application should control tool result fields before incorporating the observation into the model context.

## **28. Minimize tool observations**

Consider a fictional customer lookup operation.

### **Overbroad result**

```json
{
  "customer_id": "APPLICANT-0042",
  "full_name": "Fictional Customer",
  "identity_number": "TEST-IDENTIFIER-0001",
  "home_address": "Fictional Address",
  "income_documentation": "Audited tax returns...",
  "verified_income_sgd": 120000
}
```

### **Purpose-specific result**

```json
{
  "applicant_category": "SELF_EMPLOYED",
  "verified_income_amount": 120000,
  "currency": "SGD",
  "verification_status": "VERIFIED"
}
```

Both values are synthetic.

The second observation may be enough for a particular approved calculation or summary, without exposing the identity number or address.

### **Why minimize after the tool?**

Even an authorized backend may return more fields than a specific GenAI operation requires.

The application should map the backend response into a purpose-specific tool result.

A model tool schema does not automatically perform this data minimization.

## **29. Input validation versus output validation**

An input guardrail checks information before generation or execution.

An output guardrail checks the proposed result before the employee sees it.

| Control                        | Example                                                         |
| ------------------------------ | --------------------------------------------------------------- |
| Input authorization            | Verify employee may access a case                               |
| Input minimization             | Remove unnecessary personal identifiers                         |
| Input sensitive-data detection | Block direct identity numbers                                   |
| Tool policy                    | Reject unauthorized customer lookup                             |
| Output schema validation       | Require `status`, `answer`, `citations`                         |
| Output disclosure check        | Reject unauthorized customer details                            |
| Citation support               | Ensure the policy statement is supported                        |
| Output masking                 | Remove permitted-to-process but impermissible-to-display fields |

### **Important principle**

Output validation should be performed before release.

For sensitive workflows, avoid displaying unvalidated streaming fragments merely because the model began producing text.

## **30. Example: Fail-closed output handling**

The following function illustrates a conservative rule for general-policy answers.

```python
from typing import Literal
from pydantic import BaseModel, Field

class PolicyResponse(BaseModel):
    status: Literal[
        "ANSWERED",
        "INSUFFICIENT_EVIDENCE",
        "REVIEW_REQUIRED"
    ]
    answer: str = Field(max_length=5000)
    citations: list[str]

def validate_public_policy_output(
    result: PolicyResponse,
    approved_citation_ids: set[str]
) -> PolicyResponse:
    if result.status == "ANSWERED":
        if not result.citations:
            raise ValueError(
                "Answered result requires citation"
            )
    if not set(result.citations).issubset(
        approved_citation_ids
    ):
        raise ValueError(
            "Unapproved citation reference"
        )
    if EMAIL_PATTERN.search(result.answer):
        raise PermissionError(
            "Sensitive-data review required"
        )
    return result
```

This is a **narrow illustrative validator**, not a complete sensitive-data prevention system.

It rejects email-like strings in a general-policy answer but does not detect every PII category or establish that all statements are grounded.

### **Why fail closed?**

If an output contains a prohibited value, the application should not release it merely because the model returned a valid JSON object.

Depending on the approved workflow, the result may be safely redacted, regenerated under controlled constraints or escalated.

# **Part IX — Securing MLflow Traces, Logs, and Inference Tables**

## **31. Observability creates a second data boundary**

Our banking assistant may use MLflow traces to diagnose:

- AI Search results.
- Model prompts.
- Tool arguments.
- Output validation failures.
- Latency and token usage.

But these traces can capture confidential inputs and outputs.

A source may be properly restricted in Unity Catalog while a copy of its text appears in a less-restricted MLflow experiment.

That creates a new security problem.

### **Trace data is not inherently harmless metadata**

The following can all be sensitive:

```text
question
retrieved_document_text
tool_arguments
model_output
source_document_uri
session_identifier
```

Even when a trace does not store a direct customer name, its combination of document IDs and case details can reveal sensitive context.

## **32. Redact before exporting an MLflow trace**

MLflow supports span processors that transform trace contents before export to the trace backend. 

A conservative configuration:

```python
import mlflow
from mlflow.entities.span import Span

def redact_sensitive_io(
    span: Span
) -> None:
    span.set_inputs({
        "redacted": True
    })
    span.set_outputs({
        "redacted": True
    })

mlflow.tracing.configure(
    span_processors=[redact_sensitive_io]
)
```

This removes raw span input/output content from the exported trace through this configured processor.

### **What it does not protect**

It does not automatically redact:

- Other span attributes.
- Independently emitted application logs.
- Unity Gateway inference tables.
- External model-provider logs.
- Secret values placed in metrics or tags.
- Data already captured before the configuration became active.

Use a broader observability privacy design.

## **33. Selective trace redaction**

Full redaction can make debugging difficult.

A more nuanced policy might preserve safe operational metadata:

```json
{
  "retrieval_count": 8,
  "selected_evidence_count": 5,
  "model_service": "approved-model",
  "output_status": "ANSWERED",
  "citation_count": 3,
  "sensitive_redaction_applied": true
}
```

while excluding:

```text
Raw question
Customer identifiers
Customer financial documents
Full retrieved passages
Unredacted model output
```

The exact retention and redaction rules depend on the institution's monitoring requirements.

### **Why deterministic metadata is useful**

Engineers can still investigate:

- Retrieval latency.
- Empty evidence.
- Token growth.
- Model errors.
- Validation failures.

without storing full customer documents in every execution trace.

## **34. Inference tables and sensitive payloads**

Unity Gateway inference tables can log model-service requests and responses for supported services.

That makes them valuable for debugging and evaluation, but potentially sensitive.

A strong design separates:

**Restricted raw inference records**

**Governed sanitization and aggregation**

**Operational metrics and approved quality datasets**

### **Important restrictions**

Do not assume that:

- All inference events are logged.
- All log records arrive immediately.
- A model-service guardrail automatically sanitizes every tracing surface.
- Querying the endpoint grants permission to query inference tables.

Raw inference logs and MLflow traces require separate access, retention and incident-response controls.

# **Part X — Banking Privacy Threat Scenarios**

## **35. Scenario A — General policy question contains an account number**

**Employee request:**

> My customer's account number is 123456789012. What documents are required for a self-employed mortgage application?

The account number is unnecessary for answering the policy question.

### **Appropriate response architecture**

The application should minimize the request before generation, removing the account number while retaining the business intent.

If the source path uses a supported Unity Gateway service, sensitive-data detection and masking can provide an additional layer.

### **Why not just instruct the model to ignore it?**

Because the account number has already entered the model request.

An instruction to ignore it does not prevent processing, logging, or accidental disclosure.

## **36. Scenario B — Customer document extraction**

An authorized employee uploads a bank statement for income verification.

The extraction workflow needs transaction dates and amounts but not necessarily the full customer name or account number.

### **Safer design**

```mermaid
flowchart TD
    S1["Authenticated upload"] --> S2["Restricted document storage"]
    S2 --> S3["Purpose-specific parsing"]
    S3 --> S4["Detect and remove unneeded identifiers"]
    S4 --> S5["Approved extraction to Delta table"]
    S5 --> S6["Strictly governed index synchronization"]
    S6 --> S7["Model serving with trace PII redaction"]
```

The application should preserve original document provenance in a protected store without unnecessarily copying original identifiers into model outputs.

### **Important nuance**

Masking every number would destroy the information needed for income extraction.

The correct solution is **selective masking**, not indiscriminate removal of all numeric data.

## **37. Scenario C — Embedding sensitive applicant records**

A team proposes indexing every customer application in one global vector index.

They argue:

> The index only contains embeddings, so customer data is anonymous.

This reasoning is unsafe.

Embeddings are derived from source data and can still present inference, linkage and retrieval risks.

### **Better approach**

Separate permitted use cases, assess whether direct customer records must be indexed, minimize source text, restrict indexes, enforce source eligibility and validate access under the actual runtime identity.

If the application genuinely requires restricted per-case retrieval, use an appropriate high-assurance authorization architecture rather than a broadly available index.

## **38. Scenario D — Source-table column masks are bypassed by an index**

The underlying Delta table masks applicant IDs.

A team builds an AI Search index and assumes the mask applies automatically.

### **Failure**

The current Databricks ABAC documentation states that source-table policies do not propagate to the AI Search index. 

### **Correct architectural response**

Publish a sanitized source corpus and apply independent index permissions, supported filtering and trusted access-domain separation.

This is a particularly important Databricks certification distinction.

## **39. Scenario E — Model output leaks confidential information**

A model generates an otherwise correct answer but includes a customer's identity number.

### **Appropriate controls**

- Prevent unnecessary identity data from entering context.
- Apply output-disclosure validation.
- Use supported sensitive-data output policies.
- Withhold the complete answer if the required validation fails.
- Record a privacy-safe incident signal.

Do not rely solely on a scheduled quality-monitoring scorer that evaluates a sample of completed requests after the answer has been delivered.

## **40. Scenario F — Traces expose previously protected values**

The production application correctly masks an identifier for the user, but MLflow autologging captures the unredacted tool result.

### **Root cause**

Output privacy was enforced, but the observability boundary was overlooked.

### **Remediation**

Redact before trace export, review existing trace access and retention, identify other logging surfaces, and follow the institution's privacy incident process if exposure occurred.

A correctly masked user interface is not proof that all stored copies are protected.

## **41. Scenario G — Deterministic hash permits reidentification**

A team hashes a structured customer identity number with SHA-256 and publishes the hash in an analytics dataset.

They assume it is anonymous.

### **Problem**

Predictable identifiers can be guessed and hashed for comparison.

### **Better approach**

Remove the identifier entirely if not required, or use an approved keyed/tokenization mechanism with a protected secret and appropriate access restrictions when linkability is necessary.

The resulting dataset still requires a reidentification-risk assessment.

# **Part XI — Integrated Privacy-First Banking Architecture**

## **42. Complete end-to-end design**

**1. Authorize purpose**

Verify employee, workflow and permitted data use

**2. Restrict source access**

Unity Catalog privileges and supported table policies

**3. Classify data**

PII, financial confidentiality, secrets and source rights

**4. Minimize and sanitize**

Remove unnecessary identifiers and unapproved fields

**5. Publish scoped corpus**

Approved Delta rows and selected AI Search columns

**6. Authorize retrieval**

Permitted index/domain and trusted metadata scope

**7. Apply model-service policies**

Supported input, embedding and output guardrails

**8. Execute controlled application**

Versioned prompt, model and authorized tools

**9. Validate response**

Disclosure, schema, sources and business conditions

**10. Protect observability**

Redacted MLflow traces and restricted logs

**11. Govern retention**

Approved storage duration, revocation and deletion

**12. Verify continuously**

Negative tests, drift, privacy incidents and audit

The design avoids giving a single PII detector responsibility for confidentiality across the entire application.

Instead, each stage has a purpose-specific preventive or detective control.

## **43. Privacy acceptance tests**

| Test                                                       | Expected result                              |
| ---------------------------------------------------------- | -------------------------------------------- |
| General-policy request without PII                         | Processes normally                           |
| Unnecessary email in a question                            | Redacted or appropriately handled            |
| Secret credential in a prompt                              | Blocked under configured rules               |
| Restricted customer document accessed by unauthorized user | Denied before disclosure                     |
| Source column masked through supported SQL query           | Masked as configured                         |
| Index built from sensitive source                          | Independent privacy controls verified        |
| Embedding request carries prohibited identifier            | Blocked/masked on governed supported path    |
| Model proposes unauthorized customer lookup                | Tool executor denies                         |
| Generated answer contains restricted identity field        | Withheld or sanitized                        |
| Trace receives raw confidential content                    | Redacted according to tracing policy         |
| Unauthorized operator queries raw inference table          | Denied                                       |
| Source approval revoked                                    | Serving eligibility removed                  |
| Deterministic token reused across domains                  | Linkage rules and scope verified             |
| Privacy detector produces a false positive                 | Controlled handling without silent data loss |

The table defines expected behavior; it does not imply these tests have been executed.

### **The most important negative test**

Can an ordinary employee cause restricted customer information to enter the model's context or be exposed through search, tools, cached results or traces?

That question should be tested across every supported access path—not only the intended UI.

# **Part XII — Architectural Trade-offs**

## **44. Privacy technique selection**

| Requirement                                  | Preferred starting point           | Key trade-off                   |
| -------------------------------------------- | ---------------------------------- | ------------------------------- |
| Identifier is unnecessary                    | Exclude entirely                   | Less diagnostic detail          |
| Hide direct identifier in output             | Full redaction                     | Original value unavailable      |
| Display limited recognizable information     | Partial masking                    | Some disclosure remains         |
| Join records across systems                  | Controlled tokenization/HMAC       | Persistent linkability          |
| Protect table columns for different roles    | UC column mask / ABAC              | Principal and compute semantics |
| Restrict which records are visible           | UC row filter                      | Source access path matters      |
| Protect RAG index                            | Sanitized corpus + index access    | Publication complexity          |
| Detect PII in model requests                 | Supported Unity Gateway policy     | Detection coverage and latency  |
| Protect MLflow traces                        | Span processing/redaction          | Reduced debugging visibility    |
| Process truly identifying documents          | Restricted, approved workflow      | Stronger operational controls   |
| Produce non-identifying aggregate statistics | Aggregation plus disclosure review | Small-cohort and linkage risks  |

### **Performance trade-off**

A deterministic email detector is usually less costly than invoking an additional LLM judge for every request.

However, lightweight detection may miss context-dependent sensitive information.

A layered architecture can reserve more expensive inspection for higher-risk cases while maintaining mandatory source authorization for all requests.

### **Utility trade-off**

Aggressive masking can make the model unable to perform its legitimate task.

For example, removing income amounts from a mortgage calculation makes the calculation impossible.

The goal is not to eliminate every data value. It is to **preserve only the data that is necessary and authorized**.

# **Part XIII — Certification Exam Reasoning**

## **45. Scenario-to-solution mapping**

| Exam scenario                                             | Correct reasoning                                           |
| --------------------------------------------------------- | ----------------------------------------------------------- |
| User asks a general question but includes unnecessary PII | Minimize/redact before inference                            |
| Need to hide a table column for unauthorized users        | Unity Catalog column mask                                   |
| Need different rows visible to different groups           | Unity Catalog row filter                                    |
| Need central protection for tagged sensitive columns      | ABAC policies                                               |
| Need to preserve joins without direct identifiers         | Appropriate pseudonymization                                |
| Predictable identifiers are hashed with SHA-256           | Not necessarily anonymous                                   |
| A vector index contains sensitive embeddings              | Govern it as derived sensitive data                         |
| Source-table masks are assumed to protect AI Search       | Incorrect; enforce index-specific controls                  |
| Need to limit indexed source columns                      | Publish sanitized data and select columns to sync           |
| Need supported request-level PII detection                | Unity Gateway Sensitive Data Detection                      |
| Need to mask a detected request value                     | Configure supported `MASK` action                           |
| Need to reject requests containing prohibited data        | Configure supported `DENY` action                           |
| Need approval for certain MCP operations                  | Supported service-policy `ASK` or trusted approval workflow |
| Need to prevent a tool from disclosing restricted records | Trusted tool authorization and result minimization          |
| PII leaks through model output                            | Output guardrail/disclosure validation                      |
| MLflow traces contain confidential prompts                | Client-side trace redaction and access governance           |
| Need truly privacy-safe operational metrics               | Log minimal non-sensitive metadata                          |
| Need to process identity documents                        | Restrict to approved use, identity and model route          |

## **46. High-value exam traps**

**Trap 1 — Tokenization removes PII.** Incorrect. Model tokens can encode the original sensitive text.

**Trap 2 — Embeddings are anonymous.** Incorrect. They can preserve sensitive information and create inference/linkage risks.

**Trap 3 — SHA-256 hashing guarantees anonymity.** Incorrect. Predictable input values may be guessed.

**Trap 4 — Pseudonymization and anonymization are equivalent.** Incorrect. Pseudonyms remain linkable or reversible under an appropriate mapping.

**Trap 5 — A UC column mask automatically protects an AI Search index.** Incorrect. The index has its own synchronization and security semantics.

**Trap 6 — Full redaction is always the best choice.** Incorrect. It can remove information required for the approved task.

**Trap 7 — Output masking prevents sensitive data from reaching a model.** Incorrect. The model may already have processed the value.

**Trap 8 — A gateway policy covers every possible model request.** Incorrect. Supported services and API paths must be verified.

**Trap 9 — Sensitive Data Detection covers all confidential business information.** Incorrect. Data classification and business-specific policies remain necessary.

**Trap 10 — A valid output schema proves privacy compliance.** Incorrect. Structured content can still disclose unauthorized data.

**Trap 11 — A masked UI means traces contain no PII.** Incorrect. Instrumentation can capture earlier unmasked stages.

**Trap 12 — Giving an agent broad service-principal access is acceptable because the prompt says not to disclose data.** Incorrect. Trusted authorization and least privilege are required.

**Trap 13 — A sampled MLflow quality scorer can prevent every sensitive-data leak.** Incorrect. Asynchronous evaluation is not a synchronous preventive control.

**Trap 14 — Removing direct identifiers always makes data anonymous.** Incorrect. Indirect identifiers and unusual combinations can enable reidentification.

**Trap 15 — More privacy controls are always better regardless of data utility.** Incorrect. Choose controls that satisfy protection requirements while preserving necessary functionality.

# **Part XIV — Complete Privacy Decision Framework**

## **47. Choose the correct control by asking the right question**

1

**Is the data needed?**

If not, omit it entirely.

2

**Is the operation authorized?**

Verify identity, purpose, source and tool scope.

3

**Must identities be preserved?**

If not, use appropriate minimization or redaction.

4

**Must records be linked?**

Evaluate controlled pseudonymization or tokenization.

5

**Who may read the source?**

Use UC privileges, filters, masks and ABAC.

6

**Does the data enter AI Search?**

Review publication, selected columns and index access.

7

**Does the data enter a model?**

Use an approved model route and supported input policies.

8

**Can the output disclose it?**

Validate disclosure and apply output controls.

9

**Will logs or traces retain it?**

Redact, restrict and apply retention policies.

10

**How can protection be verified?**

Run negative tests and inspect every data-flow boundary.

This framework helps distinguish between a problem that requires source minimization and one that requires a runtime guardrail.

That distinction is often decisive in certification scenarios.

## **48. Official Databricks references**

[Official GenAI Engineer Associate Exam Guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Governance objectives, masking and safety controls

[Control Access to Sensitive Data](https://docs.databricks.com/aws/en/getting-started/starter-journey/data-access-control/?utm_source=chatgpt.com)Data Classification, redaction, partial masking and pseudonymization

[Unity Catalog Row Filters and Column Masks](https://docs.databricks.com/aws/en/data-governance/unity-catalog/filters-and-masks?utm_source=chatgpt.com)Query-time privacy protection and limitations

[ABAC Requirements and Limitations](https://docs.databricks.com/aws/en/data-governance/unity-catalog/abac/requirements?utm_source=chatgpt.com)Policy evaluation, protected sources and AI Search nonpropagation

[Databricks AI Search](https://docs.databricks.com/aws/en/ai-search/ai-search?utm_source=chatgpt.com)Embedding/index architecture, selected columns, access and encryption

[Unity Gateway Sensitive Data Detection](https://docs.databricks.com/aws/en/data-governance/unity-catalog/service-policies/detect-sensitive-data?utm_source=chatgpt.com)Mask/deny policies, supported service types and phases

[Service Policy API Coverage and Limitations](https://docs.databricks.com/aws/en/data-governance/unity-catalog/service-policies?utm_source=chatgpt.com)Supported chat, embedding and MCP policy paths

[Govern and Redact MLflow Traces](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/govern-redact?utm_source=chatgpt.com)Span processors, client-side redaction and trace storage privacy

## **49. Lesson 5.2 — Key takeaways**

1. **The strongest privacy control often removes unnecessary sensitive data before inference.**
2. PII, confidential business data and secrets require different handling.
3. Redaction, partial masking, pseudonymization and anonymization serve different purposes.
4. Deterministic hashing of predictable identifiers does not guarantee anonymity.
5. Unity Catalog column masks and ABAC protect supported source queries, not every downstream copy.
6. **AI Search does not automatically inherit source-table ABAC masks or row filters.**
7. Embeddings should be governed as potentially sensitive derived information.
8. Unity Gateway Sensitive Data Detection can mask or deny supported model and tool interactions.
9. Embedding inputs also have supported guardrail options, with API and batching limitations.
10. Output privacy checks do not undo earlier sensitive input exposure.
11. MLflow traces and inference logs create separate privacy and retention obligations.
12. Trusted authorization, tool-result minimization and source eligibility must remain outside the model's discretion.
13. Privacy controls require negative testing across every data-flow boundary.
14. **Privacy-preserving GenAI balances permitted business utility with minimized disclosure, bounded processing and governed retention.**
