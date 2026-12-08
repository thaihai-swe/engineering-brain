---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 1 — Design Applications**

## **Lesson 1.1: Translating Business Goals into AI Pipeline Specifications**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 1 of 6

Lesson 1.1 of 1.7

Architecture & Requirements

Suggested study time: 2–3 hours, including worked scenarios

In our four foundation lessons, we established how Databricks, LLMs, embeddings, RAG, Python, SQL, MLflow, and production operations work.

Now we enter the first official exam domain: **Design Applications**, representing 14% of the certification exam.

Our focus is the following objective from the official exam guide:

> Translate business use case goals into a description of the desired inputs and outputs for the AI pipeline.
>
>
> Mar26
>
>

This objective appears straightforward, but it tests a critical architectural skill: converting an ambiguous business request into an implementable AI system.

The central principle of this lesson is:

**Start with the business decision or outcome, identify the information required to achieve it, then select the smallest appropriate combination of deterministic processing, machine learning, retrieval, generation, and tools.**

## **1. Learning objectives**

By the end of Lesson 1.1, you should be able to:

1. Translate a business problem into a precise AI problem statement.
2. Separate business objectives, functional requirements, nonfunctional requirements, constraints, and acceptance criteria.
3. Identify inputs, outputs, transformations, data sources, dependencies, and failure behaviors.
4. Select suitable AI tasks: classification, extraction, summarization, generation, retrieval, or tool execution.
5. Design explicit input/output contracts for a GenAI application.
6. Decompose a complex use case into ordered pipeline components.
7. Select Databricks services based on their actual responsibilities.
8. Evaluate trade-offs involving latency, quality, security, cost, and complexity.
9. Design an architecture for realistic banking scenarios.
10. Recognize the reasoning patterns tested in Domain 1.

There are no knowledge checks or quizzes in this lesson.

# **Part I — From Business Problem to AI System**

## **2. Why requirements engineering matters in Generative AI**

Imagine a bank executive makes the following request:

> We want an AI assistant that helps employees answer lending-related questions faster.

This sounds like a reasonable business objective, but it is not yet an engineering specification.

Several important questions remain unresolved:

- What kinds of lending-related questions?
- Which employees may use the application?
- Where is the authoritative information stored?
- Is the user asking for information or requesting a business action?
- Must answers include citations?
- Can the assistant access customer information?
- What should happen if the answer cannot be determined?
- How will quality be measured?

Different answers lead to different architectures.

For example, a question about policy interpretation may require RAG. A request for the number of approved loans may require SQL. A request to approve a loan requires a controlled business workflow, not unrestricted text generation.

### **2.1 The hierarchy of requirements**

Business objective

Reduce time spent locating approved lending information

Business capability

Employees can ask questions about authorized policies

Functional requirement

Retrieve evidence and generate a citation-backed answer

Technical specification

Define source tables, retriever, model, contracts and validation

Verification criteria

Measure correctness, access enforcement, latency and citations

Each level answers a different question.

| Level                   | Question answered                      |
| ----------------------- | -------------------------------------- |
| Business objective      | Why are we building this?              |
| Business capability     | What must users be able to accomplish? |
| Functional requirement  | What must the system do?               |
| Technical specification | How will the system accomplish it?     |
| Verification criteria   | How will we know it works?             |

A common mistake is jumping directly from the first level to a specific LLM.

For example:

> We want faster lending-policy answers, so we should fine-tune a 70B model.

The conclusion does not follow from the requirement.

The objective describes a business outcome, but it does not establish the need for fine-tuning or a particular model size.

## **3. Business objectives versus technical requirements**

A business objective expresses desired organizational value.

A technical requirement expresses specific behavior or constraints that contribute to that value.

Consider this hypothetical banking use case.

**Enterprise Lending Policy Assistant**

Running example throughout Domain 1

**Business objective**

Help authorized employees find and understand approved lending-policy information efficiently, without weakening information-security controls.

**Proposed solution capability**

A natural-language interface that retrieves relevant policy passages and produces concise answers supported by verifiable references.

That capability can be decomposed into requirements.

### **Functional requirements**

| ID    | Requirement                                         |
| ----- | --------------------------------------------------- |
| FR-01 | Accept natural-language lending-policy questions    |
| FR-02 | Retrieve relevant passages from approved sources    |
| FR-03 | Respect the employee's authorized information scope |
| FR-04 | Generate an answer based on retrieved evidence      |
| FR-05 | Return references to supporting passages            |
| FR-06 | Handle missing or contradictory evidence            |
| FR-07 | Avoid performing lending approval actions           |
| FR-08 | Record protected execution traces for investigation |

These requirements describe **observable system behavior**.

They do not prescribe whether the team uses LangChain, LangGraph, a particular LLM, or a specific embedding model.

Those are design decisions to be made afterward.

### **Nonfunctional requirements**

Nonfunctional requirements describe how well the system must operate.

| Attribute           | Illustrative requirement                        |
| ------------------- | ----------------------------------------------- |
| Latency             | p95 response latency ≤ 5 seconds                |
| Quality             | ≥ 95% correctness on an approved evaluation set |
| Retrieval freshness | Approved updates searchable within 15 minutes   |
| Availability        | Monthly availability ≥ 99.9%                    |
| Privacy             | No unauthorized customer data exposure          |
| Cost                | Average inference cost ≤ $0.03 per request      |
| Auditability        | Relevant model and retrieval versions traceable |
| Scalability         | Support an agreed concurrent-user workload      |

These figures are **hypothetical teaching targets**, not official Databricks benchmarks or actual banking commitments.

Targets need business approval and validation under representative operating conditions.

### **Functional versus nonfunctional**

The distinction matters because they lead to different engineering choices.

- **Functional:** The system must cite its evidence.
- **Nonfunctional:** Citation verification must meet an agreed correctness threshold.
- **Functional:** The system must answer a lending-policy question.
- **Nonfunctional:** It must respond within the agreed latency budget.

A solution can satisfy functional requirements while failing nonfunctional requirements.

For example, an application that returns a correct answer after 45 seconds may fail a five-second latency requirement.

## **4. Constraints, assumptions, and requirements**

These concepts should not be confused.

| Concept     | Meaning                                 | Banking example                                          |
| ----------- | --------------------------------------- | -------------------------------------------------------- |
| Requirement | Condition the solution must satisfy     | Provide supporting citations                             |
| Constraint  | Restriction on available solutions      | Customer data must remain within approved infrastructure |
| Assumption  | Unverified premise used during planning | Policy PDFs have machine-readable text                   |
| Dependency  | External capability needed              | Access to an approved policy repository                  |
| Risk        | Uncertain event that could cause harm   | Source documents may contain contradictory rules         |

### **Why assumptions matter**

Suppose the design assumes that all source PDFs contain extractable text.

During implementation, the team discovers that half the documents are scans.

The pipeline now requires OCR or another document-understanding technique.

The original design was not necessarily incorrect, but a material assumption was invalid.

A good specification records assumptions so they can be verified before architecture becomes expensive to change.

# **Part II — Decompose the Business Use Case**

## **5. Identify the user's actual task**

Natural-language business requests frequently combine multiple technical tasks.

Consider:

> Read the customer's application, determine whether the income documents are complete, explain any missing information, and forward the case for review.

This is not a single text-generation operation.

It contains several distinct tasks.

Task decomposition

1

**Document extraction**

Read and extract application information

2

**Field validation**

Check required data and document presence

3

**Policy retrieval**

Find applicable document requirements

4

**Rule evaluation**

Compare extracted fields against policy

5

**Explanation**

Summarize missing or inconsistent information

6

**Workflow action**

Prepare or submit authorized review request

Each task may require a different implementation technique.

| Task                         | Suitable approach                         |
| ---------------------------- | ----------------------------------------- |
| Document extraction          | Parser, OCR, document-understanding model |
| Missing-field detection      | Deterministic schema validation           |
| Policy retrieval             | SQL, AI Search, or both                   |
| Eligibility rule checking    | Governed business-rule engine             |
| Natural-language explanation | Generative LLM                            |
| Submit review request        | Authorized workflow API                   |

This decomposition avoids a common error: asking an LLM to perform every operation through an unconstrained prompt.

### **5.1 Separate cognition from authoritative actions**

Generative models are valuable for interpreting language, extracting complex meaning, and producing explanations.

They should not be treated as authoritative transaction processors.

For example:

> Approve this loan because the applicant seems eligible.

The LLM's interpretation does not replace the bank's mandated approval process.

A safer design separates:

1. Information extraction.
2. Deterministic policy-rule evaluation.
3. Human or designated system approval.
4. Transaction execution.

The model may assist with preparation and explanation, but trusted systems enforce the decision and authorization boundaries.

## **6. Identify the inputs and outputs before choosing components**

This is the central skill tested by Lesson 1.1.

A precise AI pipeline specification starts by defining what enters the system and what must emerge.

### **6.1 Inputs**

A production application's inputs extend beyond the user's message.

For our policy assistant:

| Input                     | Type                           | Purpose                                |
| ------------------------- | ------------------------------ | -------------------------------------- |
| User question             | String                         | Expresses the information need         |
| Request identity          | Trusted authentication context | Establishes authorization              |
| Business domain           | Controlled enum                | Narrows relevant policy scope          |
| As-of date                | Date                           | Selects temporally applicable policies |
| Conversation context      | Structured messages            | Supports multi-turn interaction        |
| Authorized source records | Retrieved passages             | Grounds the answer                     |
| Application configuration | Versioned configuration        | Controls model and retrieval behavior  |

Some inputs are supplied directly by the user.

Others must come from trusted services.

For example, the user should not be allowed to establish their own authorization level by sending:

```json
{
  "role": "ADMIN"
}
```

A role value in a user-supplied JSON object is just untrusted data unless an authorization system establishes its validity.

### **6.2 Outputs**

The assistant's output should be defined explicitly.

A conceptual contract:

```json

{
  "status": "ANSWERED",
  "answer": "The maximum home loan tenure is 25 years.",
  "citations": [
    {
      "document_id": "HOME-LOAN-POLICY",
      "document_version": 3,
      "section": "4.2",
      "chunk_id": "HL-0042"
    }
  ],
  "requires_human_review": false
}

```

This is a sample output, not a result from a live Databricks system.

A production specification must also define what happens when a request cannot be answered.

For example:

```json
{
  "status": "INSUFFICIENT_EVIDENCE",
  "answer": null,
  "citations": [],
  "requires_human_review": true
}
```

A well-designed contract covers both successful and unsuccessful outcomes.

### **6.3 Prefer explicit status semantics**

A useful application might distinguish:

| Status                  | Meaning                                  |
| ----------------------- | ---------------------------------------- |
| `ANSWERED`              | Validated answer available               |
| `INSUFFICIENT_EVIDENCE` | No adequate supporting evidence          |
| `AMBIGUOUS_REQUEST`     | Essential context is missing             |
| `ACCESS_DENIED`         | Caller lacks necessary permission        |
| `CONFLICTING_SOURCES`   | Authoritative evidence is inconsistent   |
| `DEPENDENCY_ERROR`      | Required service failed                  |
| `HUMAN_REVIEW_REQUIRED` | Human decision or verification necessary |

These are proposed application statuses, not built-in Databricks run states.

Explicit statuses are more reliable than forcing every situation into a natural-language answer.

# **Part III — Select the Correct AI Task**

## **7. Not every business requirement is a generative task**

A major exam skill is selecting the appropriate model task for a business requirement.

A request may contain terms such as "understand," "analyze," or "process," but those words do not establish which AI operation is required.

The better method is to inspect the desired output.

### **7.1 Task-selection matrix**

| Desired business outcome         | Primary task                     | Example                               |
| -------------------------------- | -------------------------------- | ------------------------------------- |
| Assign one of several categories | Classification                   | Categorize a support request          |
| Find people, dates, or entities  | Named entity recognition         | Extract customer names                |
| Extract specific fields          | Information extraction           | Extract an invoice number and amount  |
| Shorten a long document          | Summarization                    | Convert a policy memo to a paragraph  |
| Answer from approved documents   | Retrieval + question answering   | Explain a lending exception           |
| Transform text into another form | Text-to-text generation          | Rewrite instructions in plain English |
| Convert language                 | Translation                      | Translate a policy explanation        |
| Find similar documents           | Embeddings + retrieval           | Locate related policy passages        |
| Calculate exact figures          | SQL or deterministic computation | Count approved applications           |
| Execute a business operation     | Controlled tool/workflow         | Submit a review request               |

The official exam guide explicitly includes selecting model tasks and chain components according to business requirements.

## **8. Classification versus extraction**

These are frequently confused.

### **Classification**

Classification maps an input into one of a defined set of labels.

Example input:

> I want to know whether I can repay my mortgage early.

Output:

```json
{
  "category": "EARLY_REPAYMENT"
}
```

The goal is to choose a category, not extract an arbitrary passage.

### **Information extraction**

Extraction identifies particular information contained in the input.

Example input:

> Applicant requests a $250,000 loan over 15 years.

Output:

```json
{
  "loan_amount": 250000,
  "currency": "USD",
  "loan_tenure_years": 15
}
```

The structured fields are derived from the supplied text.

However, extraction must distinguish between information that is present, missing, uncertain, or conflicting.

It should not invent absent fields merely to complete a schema.

### **Classification and extraction together**

A single workflow may need both.

For example:

```mermaid
flowchart TD
    Doc["Application Document"] --> Classify["Classify Document Type"]
    Classify --> Extract["Extract Relevant Fields"]
    Extract --> Validate["Validate Extracted Values"]
    Validate --> Store["Store Structured Results"]
```

This is an example of a **chain**: a sequence of components where one output becomes another component's input.

## **9. Summarization versus question answering**

Consider a 40-page lending-policy document.

### **Summarization**

Business request:

> Create a one-page executive overview of this policy.

The output should preserve key information while compressing the source.

A suitable task is summarization.

### **Question answering**

Business request:

> What is the maximum permitted loan tenure?

The output should address a particular question.

A suitable task is question answering, potentially with RAG if the relevant document is not already in the model context.

### **Different evaluation criteria**

| Dimension         | Summarization                 | Question answering           |
| ----------------- | ----------------------------- | ---------------------------- |
| Main objective    | Condense source information   | Resolve a specific question  |
| Important quality | Coverage and faithfulness     | Correctness and relevance    |
| Typical input     | One or more documents         | Question plus evidence       |
| Typical output    | Compressed narrative          | Direct answer                |
| Major failure     | Omitting a critical exception | Giving an unsupported answer |

A summarization model can still answer questions, and a capable generative model can perform both tasks.

The distinction concerns the **required behavior**, not necessarily different model architectures.

## **10. Extraction versus generation**

Suppose a bank receives this note:

> Customer requested a repayment extension due to temporary income disruption. Supporting income documents were not attached.

The business requirement is to populate:

```json
{
  "request_type": "REPAYMENT_EXTENSION",
  "reason": "TEMPORARY_INCOME_DISRUPTION",
  "income_documents_attached": false
}
```

This is primarily an extraction and classification problem.

The model should not produce a three-paragraph essay.

An appropriate pipeline might use structured outputs, field validation, and an exception state when the content is ambiguous.

### **Important distinction**

**Extraction requires fidelity to source content.**

**Generation allows construction of new text according to instructions.**

Both may use a generative LLM, but the application requirements and evaluation methods are different.

## **11. When does a task require RAG?**

RAG is appropriate when the application must incorporate external knowledge that is not reliably contained in the input prompt or model parameters.

Consider:

> What is the latest approved mortgage refinancing policy?

The answer depends on current enterprise documentation.

A standalone LLM may not have that information.

A retrieval system can locate the currently approved policy and provide it to the model.

**Without RAG**

User question

Response based on prompt and learned model behavior

**With RAG**

User question

Relevant evidence

Response informed by retrieved sources

The retriever does not guarantee that an answer is true.

The source corpus may be wrong, the retrieved documents may be outdated, or the LLM may interpret them incorrectly.

RAG provides an evidence pathway that can be governed and evaluated.

# **Part IV — Input and Output Contract Engineering**

## **12. Why explicit contracts matter**

An input/output contract defines the structure and meaning of data crossing a system boundary.

It helps answer:

- What fields are required?
- What data types are accepted?
- Which values are valid?
- What happens when fields are missing?
- Which fields are generated by the model?
- Which fields are generated by trusted application code?
- How are errors represented?

LLMs are probabilistic, but application contracts should be as explicit and deterministic as practical.

## **13. Design the request contract**

A possible request schema:

```json

{
  "question": "What is the maximum home loan tenure?",
  "domain": "HOME_LOAN",
  "as_of_date": "2026-11-15",
  "conversation_id": "conversation-1001"
}

```

Notice that the contract does not include a self-declared administrative role.

The user's verified identity should be established through the authentication layer, not accepted as an authoritative claim in the request body.

### **Python validation example**

```python
from datetime import date
from enum import Enum
from pydantic import BaseModel, Field, ConfigDict


class PolicyDomain(str, Enum):
    HOME_LOAN = "HOME_LOAN"
    PERSONAL_LOAN = "PERSONAL_LOAN"
    CREDIT_POLICY = "CREDIT_POLICY"


class PolicyQuestion(BaseModel):
    model_config = ConfigDict(extra="forbid")

    question: str = Field(min_length=1, max_length=4000)
    domain: PolicyDomain
    as_of_date: date
    conversation_id: str | None = None
```

Pydantic performs runtime validation of the request structure.

This example assumes Python 3.10 or later and Pydantic v2.

The `extra="forbid"` setting rejects unexpected fields.

For example, a request containing an undeclared `is_admin` field would fail validation instead of silently accepting it.

This does not itself enforce authentication or authorization.

## **14. Design the response contract**

A response contract should distinguish the generated answer from system-verified metadata.

```python
from enum import Enum
from pydantic import BaseModel, Field


class AnswerStatus(str, Enum):
    ANSWERED = "ANSWERED"
    INSUFFICIENT_EVIDENCE = "INSUFFICIENT_EVIDENCE"
    ACCESS_DENIED = "ACCESS_DENIED"
    HUMAN_REVIEW_REQUIRED = "HUMAN_REVIEW_REQUIRED"


class Citation(BaseModel):
    chunk_id: str
    document_id: str
    section: str
    document_version: int


class PolicyAnswer(BaseModel):
    status: AnswerStatus
    answer: str | None
    citations: list[Citation] = Field(default_factory=list)
    requires_human_review: bool = False
```

### **Why**`default_factory`**?**

In Python, mutable values such as lists should be initialized independently for each object.

A factory creates a new list for every response instance.

### **Why use enumerated statuses?**

A free-form field such as:

```json
{
  "status": "sort of answered, maybe"
}
```

is difficult for downstream software to interpret consistently.

An enumeration defines a finite set of states that application code can handle reliably.

## **15. Structured output does not equal factual validation**

Imagine an LLM returns:

```json
{
  "status": "ANSWERED",
  "answer": "The maximum tenure is 40 years.",
  "citations": []
}
```

The JSON may be syntactically valid.

The fields may even match the declared schema.

But the answer may be factually incorrect.

There are at least three separate validation layers:

**1. Structural validation**

Does the JSON match the declared schema?

**2. Business validation**

Are values and state combinations permitted?

**3. Evidence validation**

Are the claims supported by authorized sources?

A schema can verify that `answer` is a string.

It cannot prove that the maximum loan tenure is actually 25 years.

Likewise, a valid citation identifier does not prove that its document supports the generated claim.

### **Contract consistency rules**

A production specification can require:

- `ANSWERED` responses must contain nonempty answers.
- Answer citations must resolve to retrieved, authorized passages.
- `INSUFFICIENT_EVIDENCE` responses must not invent an answer.
- `ACCESS_DENIED` responses must not reveal restricted evidence.
- Requests requiring human approval must not report an action as completed prematurely.

These are application invariants.

Some can be enforced deterministically. Others require semantic evaluation or human review.

## **16. Distinguish output fields by provenance**

One especially important design improvement is separating model-generated values from system-generated values.

| Field                        | Appropriate owner           |
| ---------------------------- | --------------------------- |
| Natural-language explanation | LLM, subject to validation  |
| Retrieved document ID        | Retrieval system            |
| Document version             | Source metadata             |
| User authorization decision  | Trusted authorization layer |
| Tool execution status        | Tool executor               |
| Request ID                   | Application infrastructure  |
| Citation-support judgment    | Validation/evaluation layer |
| Human approval status        | Authorized workflow system  |

Do not let the model invent an execution status or authorization decision.

For example, the LLM should not be able to set:

```json
{
  "loan_approved": true
}
```

and have the application interpret that text as authoritative approval.

The correct design obtains approval state from a trusted workflow or system of record.

# **Part V — AI Pipeline Design**

## **17. Turn the requirements into a data-flow specification**

Once inputs, outputs, and model tasks are clear, we can identify the required components.

For the banking-policy assistant, the main operations are:

1. Authenticate the caller.
2. Validate the request.
3. Determine the information need.
4. Retrieve accessible policy evidence.
5. Select the most useful passages.
6. Construct the model input.
7. Generate a response.
8. Verify output and source references.
9. Return the appropriate result status.
10. Record protected execution telemetry.

The order matters.

For example, retrieving restricted documents before enforcing user authorization can expose sensitive information to the model.

Checking authorization only after generation is too late if unauthorized data has already entered the inference context.

## **18. Reference request-processing architecture**

```mermaid
flowchart TD
    User(["Employee Question + Trusted Identity"]) --> InVal["Input Validation<br/>(Schema, size, domain & request checks)"]
    InVal --> Intent{"Intent Determination<br/>(Policy inquiry vs other requests)"}
    Intent -->|Policy Path| Ret["Document Retrieval<br/>(Authorized chunks from AI Search)"]
    Intent -->|Structured Path| SQL["Structured Tool<br/>(Authorized SQL / Genie)"]
    Intent -->|Escalation| Esc["Human Workflow / Review"]
    Ret --> Gen["Augmented Generation<br/>(Model Serving with policy prompt)"]
    SQL --> Gen
    Gen --> OutVal["Output Validation & Logging<br/>(Citations, guardrails, MLflow trace)"]
    OutVal --> Ans(["Grounded Response with Citations"])
```


**Employee question + trusted identity**

**Input validation**

Schema, size, domain and request checks

**Intent determination**

Policy explanation, structured data, or escalation

**Policy path**

Authorized AI Search retrieval

**Structured path**

Authorized SQL / business tool

**Evidence assembly**

Source IDs, validity, ranking and context budget

**Model inference**

Appropriate LLM endpoint and structured response

**Trusted validation**

Schema, citations, policy and failure handling

**Answer / abstention / escalation**

**Cross-cutting concerns**

Unity Catalog · MLflow · Identity · Monitoring

This architecture intentionally separates intent handling, retrieval, generation, and validation.

It is a conceptual system diagram, not an assertion that one Databricks product automatically implements every box.

## **19. Define the pipeline as a contract between components**

A pipeline becomes easier to implement when each component has explicit inputs and outputs.

| Component           | Input                               | Output                          |
| ------------------- | ----------------------------------- | ------------------------------- |
| Validator           | Raw request                         | Validated question              |
| Intent router       | Validated question                  | Task classification             |
| Authorization layer | Trusted identity and resource scope | Permitted operations/resources  |
| Retriever           | Query and authorized scope          | Retrieved source records        |
| Reranker            | Query and candidate passages        | Ranked passages                 |
| Context builder     | Ranked passages and token budget    | Evidence context                |
| LLM                 | Instructions, question, context     | Candidate response              |
| Validator           | Candidate response and evidence     | Validated result or failure     |
| Telemetry           | Execution events                    | Traces, metrics, protected logs |

This is stronger than a vague specification such as:

> Use an agent to answer policy questions.

Each component has a concrete responsibility and a testable interface.

### **Example: Typed retrieval result**

```python
from dataclasses import dataclass


@dataclass(frozen=True)
class RetrievedPassage:
    chunk_id: str
    document_id: str
    document_version: int
    text: str
    section: str
    relevance_score: float | None
```

The `relevance_score` is not necessarily a calibrated probability.

Different retrieval methods may use scores with different ranges or interpretations.

The application should not assume that `0.9` always means "90% probability of correctness."

## **20. Pipeline components and ordering constraints**

Some operations have strict dependencies.

For example:

```mermaid
flowchart TD
    Parse["Parse Documents"] --> Val["Validate Extracted Content"]
    Val --> Chunk["Chunk Text"]
    Chunk --> Embed["Generate Embeddings"]
    Embed --> Index["Create / Update Index"]
```

Embedding an empty or badly parsed document is usually wasted work.

Indexing unapproved source content can create downstream security problems.

Similarly:

```mermaid
flowchart TD
    Auth["Authenticate"] --> Scope["Determine Access Scope"]
    Scope --> Ret["Retrieve Authorized Sources"]
    Ret --> Gen["Generate Grounded Answer"]
```

The application should not generate an answer from restricted evidence and then attempt to hide the evidence afterward.

### **Dependency-aware reasoning**

A useful way to specify a pipeline is as a directed acyclic graph when the workflow is fixed.

For an agent, there may instead be a bounded execution loop.

**Fixed chain**

Retrieve

Generate

Validate

**Agent loop**

Reason / select action

Invoke permitted tool

Observe tool result

Repeat within limits or finish

A fixed chain is more predictable.

An agent is more flexible but requires execution limits, robust state handling, tool authorization, and additional testing.

# **Part VI — Select the Correct Databricks Services**

## **21. Map requirements to platform capabilities**

The exam expects you to distinguish services by the problems they solve.

| Requirement                            | Databricks capability                         | Why                                  |
| -------------------------------------- | --------------------------------------------- | ------------------------------------ |
| Store source PDFs                      | Unity Catalog volumes                         | Governed file storage                |
| Transform large source datasets        | Spark / Lakeflow                              | Scalable processing                  |
| Store prepared chunks                  | Delta Lake tables                             | Reliable structured records          |
| Govern tables and AI assets            | Unity Catalog                                 | Permissions and metadata             |
| Retrieve semantically relevant content | AI Search                                     | Vector and hybrid retrieval          |
| Query exact business figures           | Databricks SQL                                | Structured querying                  |
| Invoke an LLM                          | Foundation Model APIs / Model Serving         | Managed inference                    |
| Develop custom tool-using agents       | Agent Bricks development/runtime capabilities | Agent execution and integration      |
| Track prompts and experiments          | MLflow                                        | Lifecycle management                 |
| Trace and evaluate behavior            | MLflow                                        | Observability and quality evaluation |
| Host an application interface          | Databricks Apps                               | User-facing and service applications |

Databricks explicitly identifies AI Search, Model Serving, MLflow, and Unity Catalog as important components of the certification.

### **21.1 AI Search is not a replacement for SQL**

Consider two user requests:

> What does the mortgage policy say about early repayment exceptions?

This is unstructured information retrieval.

AI Search is an appropriate candidate.

> How many mortgage applications were approved during October?

This requires an exact aggregation.

A governed SQL query is a better starting point.

Using vector search for exact transactional counts introduces unnecessary uncertainty.

### **21.2 MLflow is not the inference model**

MLflow tracks and evaluates applications, models, prompts, and traces.

Model Serving provides callable inference endpoints.

They serve complementary roles.

### **21.3 Unity Catalog is not an authorization prompt**

Unity Catalog manages permissions and governance over supported resources.

The LLM should not be expected to enforce access merely because a prompt tells it that some data is confidential.

When data access depends on individual users, the application must also implement appropriate identity propagation and resource-level authorization.

# **Domain 1 — Lesson 1.1 (Continued)**

## **Part V — Translating Requirements into AI Pipeline Architecture**

We have established the business objective, decomposed the user tasks, selected appropriate AI techniques, and defined input/output contracts.

The next step is to translate those requirements into a complete technical architecture.

This is where requirements engineering becomes AI solution design.

## **17. From requirements to pipeline components**

An AI pipeline is a coordinated sequence of processing stages that transforms inputs into outputs.

Each stage has a specific responsibility and contract.

For our banking policy assistant, the core pipeline is:

ONLINE INFERENCE PIPELINE

1

**Request validation**

Verify request format and required fields

2

**Authorization**

Establish permitted information scope

3

**Query processing**

Identify intent and retrieval requirements

4

**Evidence retrieval**

Search approved, accessible policy information

5

**Evidence selection**

Filter, rerank, and enforce context limits

6

**Prompt construction**

Combine instructions, evidence, and question

7

**LLM inference**

Generate a proposed answer

8

**Output verification**

Validate schema, citations, and safety

9

**Response delivery**

Return answer or controlled failure

The individual components have different responsibilities.

For example, an LLM is not responsible for determining whether the authenticated employee can access a confidential document.

That decision belongs to a trusted authorization system.

Likewise, a vector search system is responsible for finding relevant records, not proving that the final answer is correct.

### **17.1 Define a contract for every stage**

| Stage               | Input                              | Output                   | Failure behavior                       |
| ------------------- | ---------------------------------- | ------------------------ | -------------------------------------- |
| Validation          | Request payload                    | Validated request        | Reject invalid request                 |
| Authorization       | Trusted identity and request       | Permitted resource scope | Deny access                            |
| Query processing    | Validated question                 | Search request           | Report ambiguity                       |
| Retrieval           | Search request and permitted scope | Candidate passages       | Return no evidence or dependency error |
| Selection           | Candidate passages                 | Selected context         | Abstain if inadequate                  |
| Prompt construction | Question and evidence              | Model messages           | Reject oversized or invalid context    |
| Generation          | Model messages                     | Proposed response        | Timeout/error                          |
| Verification        | Response and evidence              | Validated result         | Reject or escalate                     |
| Delivery            | Validated result                   | API response             | Controlled error response              |

This contract-driven design provides three advantages.

First, it separates responsibilities. Second, individual components can be tested. Third, the system can distinguish a model failure from a retrieval or authorization failure.

### **17.2 Example of component-level reasoning**

Suppose an employee asks:

> What is the maximum home loan tenure?

The system returns:

> The maximum tenure is 30 years.

But the currently approved policy says 25 years.

Possible causes include:

- The source table contains outdated information.
- The search index has not synchronized.
- Retrieval selected a superseded document.
- The prompt included conflicting passages.
- The LLM ignored the correct source.
- The response validator did not identify the unsupported claim.

Each cause belongs to a different stage.

A clear pipeline specification makes those causes easier to isolate.

## **18. Offline versus online pipelines**

Production RAG applications normally separate knowledge preparation from answering requests.

Offline knowledge preparation

Document ingestion

Parsing and cleaning

Chunking and metadata

Delta Lake storage

**Databricks AI Search Index**

Searchable passages and metadata

Online request processing

Employee question

Authorized retrieval

LLM inference and validation

Grounded answer with citations

### **Why this separation matters**

Suppose a bank stores 500,000 policy documents.

The system should not parse every document and regenerate every embedding whenever an employee submits a question.

Instead, the preparation pipeline processes the corpus in advance.

The online pipeline then retrieves a small set of relevant passages.

| Dimension            | Offline pipeline                 | Online pipeline                   |
| -------------------- | -------------------------------- | --------------------------------- |
| Main objective       | Prepare knowledge                | Answer requests                   |
| Typical workload     | Parsing, chunking, indexing      | Retrieval, inference              |
| Execution            | Batch, scheduled, or incremental | Request-driven                    |
| Latency requirements | Often minutes or longer          | Usually seconds                   |
| Scaling factor       | Source data volume               | Request concurrency               |
| Main concerns        | Correctness, freshness, cost     | Relevance, latency, authorization |

**Exam principle:** Place expensive, reusable preprocessing in the offline pipeline when the business freshness requirements allow it.

# **Part VI — Selecting Databricks Services**

## **19. Map architectural responsibilities to Databricks**

A central exam skill is choosing the Databricks component that solves the stated problem.

The platform offers several interconnected services, but they are not interchangeable.

Conceptual Databricks GenAI architecture

**Application interface**

Databricks Apps or an authorized external client

**Agent / application logic**

Python · Request validation · Tool orchestration

**AI Search**

Policy retrieval

**Model Serving**

Model inference

**Databricks SQL**

Structured queries

**Workflow tools**

Authorized actions

**Delta Lake + Unity Catalog**

Governed data, metadata, permissions

**MLflow**

Traces, evaluation, versions, lifecycle

This is a logical architecture. MLflow and Unity Catalog are cross-cutting capabilities rather than simply sequential stages.

## **20. Service-selection matrix**

| Requirement                      | Databricks service             | Why                                        |
| -------------------------------- | ------------------------------ | ------------------------------------------ |
| Ingest and transform large data  | Spark / Lakeflow               | Scalable data processing and orchestration |
| Store transactional tables       | Delta Lake                     | Reliable data updates                      |
| Govern datasets and AI assets    | Unity Catalog                  | Permissions, discovery, governance         |
| Retrieve semantic passages       | AI Search / Vector Search      | Vector and supported hybrid retrieval      |
| Query structured banking data    | Databricks SQL                 | Exact filtering and aggregation            |
| Invoke a hosted LLM              | Foundation Model APIs          | Managed model access                       |
| Serve custom inference workloads | Model Serving                  | Managed endpoint execution                 |
| Host application interfaces      | Databricks Apps                | Application hosting                        |
| Trace application execution      | MLflow Tracing                 | Intermediate execution visibility          |
| Evaluate output quality          | MLflow Evaluation              | Repeatable quality assessment              |
| Automate resource deployment     | Declarative Automation Bundles | Deployment configuration as code           |

For the exam, the important reasoning is not simply recognizing the product name.

It is identifying **which responsibility the requirement describes**.

For example, if the question asks how to retrieve semantically similar policy paragraphs, Unity Catalog alone is not sufficient. Governance does not replace retrieval indexing.

Likewise, Model Serving provides inference access but does not automatically parse source PDFs or build a RAG index.

## **21. Selecting the appropriate model**

After identifying the task, we can choose a model.

A common error is assuming a larger model is always the best choice.

Model selection must consider several dimensions:

**Capability**

Can the model perform the required task correctly?

**Context**

Can it accept the necessary input and output lengths?

**Latency**

Can it meet response-time requirements?

**Cost**

Is its serving cost acceptable?

**Structured output**

Can it follow the required output contract?

**Tool calling**

Can it reliably select tools and produce valid arguments?

**Governance**

Does its deployment and data handling meet restrictions?

### **Example: Policy classification**

A bank needs to classify incoming requests into five fixed categories.

A large general-purpose reasoning model might perform the task well, but a smaller classifier or deterministic rule-based system could meet the required quality threshold at lower cost and latency.

### **Example: Complex policy interpretation**

A question requires combining several clauses and identifying exceptions.

A more capable reasoning model may provide better results, especially if the task involves nuanced interpretation.

However, the choice should still be supported by task-specific evaluation.

**Select the least costly suitable model that satisfies the required quality, latency, and governance constraints.**

## **22. When to use a chain versus an agent**

The correct architecture depends on whether the sequence of operations is predetermined or dynamically selected.

### **Deterministic chain**

A known sequence:

```text
Retrieve → Build prompt → Generate → Validate
```

Advantages include simpler testing, predictable execution, and generally lower orchestration complexity.

### **Tool-calling agent**

The model selects among permitted tools.

Example:

```mermaid
flowchart TD
    Q["Employee Question"] --> Agent["Agent Determines Request Type"]
    Agent -->|Policy Question| Search["AI Search (Vector Retrieval)"]
    Agent -->|Loan Count / Analytics| SQL["Authorized SQL (Genie)"]
    Agent -->|Review Request| Workflow["Approved Workflow Engine"]
```

The agent is useful when requests require conditional routing or multiple capabilities.

However, the application must enforce tool permissions, argument validation, deadlines, and approval boundaries.

### **Multi-agent architecture**

A multi-agent design may separate policy interpretation, structured analysis, and workflow preparation.

But multiple agents introduce more calls, handoffs, latency, cost, and failure modes.

**Exam reasoning:** Prefer a straightforward chain when the task has a predictable sequence. Introduce agents only when dynamic tool selection or meaningful specialization justifies their complexity.

# **Part VII — Complete Banking Architecture Walkthrough**

## **23. Scenario A: Internal Lending Policy Assistant**

Let's bring the requirements and component decisions together.

### **Business problem**

Loan officers spend time locating relevant lending-policy clauses across multiple internal documents.

The bank wants a natural-language assistant that retrieves approved policy information and provides verifiable answers.

### **Step 1 — Translate the business objective**

| Dimension          | Specification                                              |
| ------------------ | ---------------------------------------------------------- |
| Business outcome   | Reduce time spent locating policy information              |
| Primary users      | Authorized lending employees                               |
| Main task          | Document-grounded question answering                       |
| Knowledge source   | Approved lending policies                                  |
| Expected output    | Concise answer with citations                              |
| Prohibited action  | Autonomous loan approval                                   |
| Success criteria   | Correctness, evidence quality, latency, access enforcement |
| Exception behavior | Abstain or escalate when evidence is insufficient          |

Notice that we have not yet selected a model.

### **Step 2 — Identify required AI capabilities**

The solution needs four main capabilities:

1. Document processing to prepare source content.
2. Semantic retrieval to locate relevant passages.
3. Generative question answering to explain the evidence.
4. Output validation to check the resulting response.

It does not initially need multi-agent orchestration, model fine-tuning, or write-enabled transaction tools.

### **Step 3 — Define the Databricks architecture**

Reference implementation

**Policy documents**

Unity Catalog volumes / governed external sources

**Data preparation**

Python · Spark · Lakeflow

**Prepared policy chunks**

Unity Catalog-governed Delta table

**Databricks AI Search**

Indexed evidence with metadata

**Employee question**

Authenticated application request

**RAG application**

Authorization · Retrieval · Prompt construction

**Foundation Model API**

Generate evidence-grounded answer

**Validated response**

Answer · Citations · Status

**MLflow + governance**

Tracing · Evaluation · Permissions · Versioning

Databricks supports managed retrieval, foundation model access, agent development, and MLflow evaluation within this broader architecture.

### **Step 4 — Work through one request**

An employee asks:

> What documents are required for a self-employed home-loan applicant?

The application:

1. Validates the question and identifies the employee's authorized policy scope.
2. Retrieves passages about self-employed applicants.
3. Selects applicable, approved document requirements.
4. Builds the model input using those passages.
5. Generates a response listing the requirements.
6. Validates citation identifiers and assesses whether the answer is supported.
7. Returns the answer or indicates insufficient evidence.

A hypothetical response might be:

```json
{
  "status": "ANSWERED",
  "answer": "The current policy requires the applicable income and business-supporting documents.",
  "citations": [
    {
      "document_id": "MORTGAGE-POLICY",
      "document_version": 4,
      "section": "5.3",
      "chunk_id": "MP-053"
    }
  ],
  "requires_human_review": false
}
```

The response content is illustrative. Actual document requirements must come from the retrieved authorized policy, not from this teaching example.

### **Step 5 — Define failure behavior**

Suppose the retriever finds two policy revisions with conflicting requirements.

The system should not automatically choose whichever passage appears first.

It should apply defined precedence rules using source authority, approval status, version, and effective date. If the conflict cannot be resolved reliably, the application should return `CONFLICTING_SOURCES` or escalate to a policy specialist.

**Engineering lesson:** The correct output is sometimes a controlled refusal, not an answer.

## **24. Scenario B: Loan Application Document Extraction**

Now consider a fundamentally different banking use case.

### **Business request**

> Automatically read customer-submitted loan applications and extract the relevant information for verification.

This is not primarily a knowledge-retrieval problem.

The required output is structured data.

### **24.1 Inputs**

- Application PDFs or scanned documents.
- Supported document types.
- Target extraction schema.
- Trusted upload metadata.
- Applicable validation rules.

### **24.2 Outputs**

For example:

```json
{
  "application_id": "APP-1001",
  "applicant_name": "Example Applicant",
  "requested_loan_amount": 250000,
  "currency": "SGD",
  "requested_tenure_months": 240,
  "monthly_income": null,
  "missing_fields": ["monthly_income"],
  "requires_manual_review": true
}
```

All data is synthetic.

A critical distinction is that the extraction pipeline should not invent a monthly income value when the source document does not contain it.

### **24.3 Appropriate architecture**

```mermaid
flowchart TD
    Upload["Uploaded Application<br/>(PDF or scanned image)"] --> Parse["Document Processing<br/>(Text, layout & table extraction)"]
    Parse --> Extract["Structured Extraction<br/>(Extract named fields via schema)"]
    Extract --> Val["Schema Validation<br/>(Types, required fields, ranges)"]
    Val --> CrossVal["Cross-Field Validation<br/>(Internal consistency checks)"]
    CrossVal --> Store["Governed Persistence<br/>(Delta table in Unity Catalog)"]
    CrossVal -.->|Flagged / Uncertain| Human["Human Review Escalation"]
```


**Uploaded application**

PDF or scanned image

**Document processing**

Text, layout and table extraction

**Structured extraction**

Extract named fields using suitable model or rules

**Schema validation**

Types, required fields and permissible ranges

**Cross-field validation**

Check internal consistency

**Governed persistence**

Store verified and flagged extraction records

**Human review**

Resolve missing or uncertain information

### **24.4 Model selection**

A document extraction model or LLM with structured output may be appropriate.

A traditional parser or deterministic extraction method may be sufficient for consistent machine-readable forms.

Scanned documents may require OCR or layout-aware processing.

The choice depends on source complexity, field variability, quality requirements, and cost.

### **24.5 When is RAG necessary?**

Not necessarily at the initial extraction stage.

If the goal is simply to extract fields from an uploaded application, vector search may add unnecessary complexity.

However, if the workflow must also verify whether the submitted documents satisfy the current loan-policy requirements, retrieval may be appropriate for locating the applicable rules.

This illustrates an important exam distinction:

**Do not add RAG merely because the input is a document. RAG is useful when the task requires retrieving relevant external knowledge.**

## **25. Scenario C: Loan Portfolio Reporting Assistant**

### **Business request**

> Allow managers to ask questions about loan portfolio performance in natural language.

Example:

> How many home loans were approved in October, and what was their total value?

This task involves structured aggregation.

A vector search index over policy documents is not the correct primary data source.

### **Architecture**

**Natural-language question**

**Intent and query interpretation**

Identify measures, filters and time range

**Governed structured-data tool**

SQL / Genie where suitable

**Validated query result**

**Natural-language explanation**

An appropriate SQL query might be:

```text
SELECT
    COUNT(*) AS approved_loan_count,
    SUM(loan_amount) AS total_approved_amount
FROM banking.analytics.loan_applications
WHERE product_type = 'HOME_LOAN'
  AND application_status = 'APPROVED'
  AND approval_date >= DATE '2026-10-01'
  AND approval_date < DATE '2026-11-01';
```

This assumes a suitably governed table with the stated columns.

The calculation should be performed by SQL. The LLM can help interpret the request and explain the returned results.

Databricks also documents Genie as a way to expose governed structured-data querying to agents.

### **Architecture comparison**

| Policy Assistant             | Portfolio Reporting Assistant                   |
| ---------------------------- | ----------------------------------------------- |
| Unstructured documents       | Structured records                              |
| Semantic retrieval           | SQL or governed analytics tool                  |
| Citation-backed explanations | Exact aggregate values                          |
| Index freshness              | Data-query correctness and freshness            |
| Evaluate groundedness        | Evaluate query selection and numerical accuracy |

The user-facing experience may look similar, but the backend architecture is different.

# **Part VIII — Define Measurable Acceptance Criteria**

## **26. Convert quality goals into verification plans**

A requirements document is incomplete if nobody can determine whether the solution meets it.

Consider:

> The assistant must provide accurate answers.

This does not define how accuracy will be measured.

A stronger specification identifies a test population, a measurement method, and a threshold.

For example:

> On a representative, reviewed dataset of 300 current lending-policy questions, at least 95% of answers must satisfy the approved correctness rubric.

This is a hypothetical criterion, not a measured result.

### **26.1 Five important evaluation dimensions**

| Dimension    | Question                                     | Measurement approach                      |
| ------------ | -------------------------------------------- | ----------------------------------------- |
| Retrieval    | Did we retrieve the required evidence?       | Recall\@K, Precision\@K, nDCG             |
| Generation   | Is the answer correct and complete?          | Reference-based evaluation, expert review |
| Groundedness | Are claims supported by retrieved evidence?  | Groundedness scorers and claim review     |
| Operational  | Does the system meet service objectives?     | Latency, availability, throughput, cost   |
| Security     | Are resource and action boundaries enforced? | Positive and negative authorization tests |

These should be evaluated separately.

A retrieval failure and a generation failure can produce the same incorrect final answer, but require different remedies.

### **26.2 Build an acceptance matrix**

| ID    | Acceptance criterion                                      | Verification                |
| ----- | --------------------------------------------------------- | --------------------------- |
| AC-01 | Required input fields are validated                       | Schema tests                |
| AC-02 | Unsupported domain values are rejected                    | Negative input tests        |
| AC-03 | Authorized users retrieve approved passages               | Retrieval integration tests |
| AC-04 | Unauthorized content is not exposed                       | Security boundary tests     |
| AC-05 | Citations resolve to expected source records              | Citation validation         |
| AC-06 | Answers meet the defined quality threshold                | MLflow evaluation           |
| AC-07 | Missing evidence produces the agreed status               | Failure-path tests          |
| AC-08 | Latency is within approved limits                         | Load testing                |
| AC-09 | Source updates propagate within the freshness objective   | Index-update tests          |
| AC-10 | Each request can be traced to its effective configuration | Observability verification  |

### **26.3 What does "95% correct" actually mean?**

Suppose an evaluation set contains 300 questions and 285 answers are classified as correct.

Then:

\\[ \text{Correctness rate}=\frac{285}{300}=95\\% \\]

But that number alone is insufficient.

You must also know:

- Whether the sample represents real usage.
- How correctness was judged.
- Whether reviewers agree.
- Whether any critical failure categories require stricter thresholds.
- Whether the dataset includes ambiguous or adversarial cases.
- Whether the evaluation criteria changed between model versions.

A system could achieve 95% overall correctness while performing poorly on rare but high-risk questions.

For example, a banking organization may require zero known authorization bypasses regardless of average answer quality.

### **26.4 MLflow's role**

MLflow supports repeatable evaluation using stored traces, datasets, LLM judges, custom scorers, and feedback. This allows teams to compare application variants across development and production.

However, MLflow does not define the bank's acceptance criteria for it.

The business and engineering teams must still decide what success means and which failures are unacceptable.

## **27. Model selection as constrained optimization**

A model should not be selected solely because it scores highest on a general benchmark.

Instead, compare models against the actual requirements.

Consider three fictional model candidates.

| Model   | Quality score | p95 latency | Cost/request |
| ------- | ------------- | ----------- | ------------ |
| Model A | 97%           | 8.0 sec     | $0.060       |
| Model B | 95%           | 3.5 sec     | $0.020       |
| Model C | 89%           | 1.2 sec     | $0.005       |

All values are hypothetical, not measurements of real models.

Suppose the requirement is:

- Quality ≥ 94%.
- p95 latency ≤ 5 seconds.
- Cost ≤ $0.03 per request.

Model A meets quality but fails latency and cost.

Model C is fast and inexpensive but fails quality.

Model B meets all three constraints.

Model selection against the acceptance thresholds

Model A

Outside constraints

Quality: **97%**

p95: **8s**

Cost: **$0.060**

Model B

Meets constraints

Quality: **95%**

p95: **3.5s**

Cost: **$0.020**

Model C

Outside constraints

Quality: **89%**

p95: **1.2s**

Cost: **$0.005**

The general decision principle is:

\\[ \text{Choose } M \text{ subject to} \\]

\\[ Q(M)\ge Q\_{\min},\quad L(M)\le L\_{\max},\quad C(M)\le C\_{\max} \\]

where quality, latency, and cost represent measured characteristics under the intended workload.

This is how business requirements should influence model selection.

The same reasoning applies to retrieval settings, rerankers, chunking, and agent orchestration.

# **Part IX — Nonfunctional Architecture Trade-offs**

## **28. Trade-off: Quality versus latency**

Higher answer quality may require more expensive operations.

For example, a pipeline may use:

```mermaid
flowchart LR
    Q["Query"] --> Hybrid["Hybrid Retrieval"]
    Hybrid --> Rerank["Reranking"]
    Rerank --> Check["Multiple Evidence Checks"]
    Check --> Reason["Reasoning Model"]
    Reason --> Val["Answer Validation"]
```

Compared with a basic retrieval-and-generation pipeline, this may improve quality for difficult questions.

But it may also increase latency.

### **Latency budgeting**

Suppose the target is a five-second p95 response time.

A hypothetical budget could be:

| Component               | Budget          |
| ----------------------- | --------------- |
| Request processing      | 0.2 seconds     |
| Retrieval               | 0.5 seconds     |
| Reranking               | 0.7 seconds     |
| LLM inference           | 2.8 seconds     |
| Validation and delivery | 0.3 seconds     |
| **Total allocation**    | **4.5 seconds** |

The remaining 0.5 seconds provides a planning margin.

This allocation is not a guarantee of p95 latency. Individual percentile values cannot simply be added to calculate the end-to-end percentile.

Real systems need end-to-end load tests and trace-based measurements.

### **Design implication**

If the latency target is strict, avoid unnecessary sequential LLM calls.

Consider batching independent operations, parallelizing safe independent tasks, choosing appropriately sized models, and reducing irrelevant context.

But never remove mandatory authorization or safety controls merely to meet a latency target.

## **29. Trade-off: Retrieval freshness versus cost**

A policy assistant depends on timely knowledge updates.

Suppose approved policies change once per week.

Continuous indexing may provide more frequent updates than required.

A scheduled or triggered index synchronization could be more economical.

By contrast, a system tracking rapidly changing product availability may require tighter synchronization.

| Factor                 | Lower-frequency updates | Frequent updates              |
| ---------------------- | ----------------------- | ----------------------------- |
| Operating cost         | Potentially lower       | Potentially higher            |
| Data freshness         | Greater possible delay  | Smaller possible delay        |
| Operational complexity | Often simpler           | More ongoing coordination     |
| Suitable use           | Stable policy corpus    | Frequently changing knowledge |

The correct configuration follows the business freshness objective.

## **30. Trade-off: RAG versus long-context prompting**

Suppose the application contains only one short policy document.

It may be simplest to supply the entire relevant document in the prompt.

But if the organization maintains 100,000 policy documents, placing all documents into the prompt is infeasible.

| Factor                    | Direct context              | RAG                              |
| ------------------------- | --------------------------- | -------------------------------- |
| Small bounded source      | Often simple                | May be unnecessary               |
| Large corpus              | Poor fit                    | Better fit                       |
| Search efficiency         | Limited                     | Indexed retrieval                |
| Context relevance         | Depends on supplied content | Depends on retrieval quality     |
| Data freshness            | Prompt must be updated      | Index and source must be updated |
| Implementation complexity | Lower                       | Higher                           |

Long context does not eliminate retrieval's role.

Even with a large context window, retrieving relevant evidence can reduce unnecessary tokens, simplify source selection, and support more targeted access controls.

## **31. Trade-off: Simple chain versus multi-agent system**

A bank wants to answer questions from current lending policies.

A simple RAG pipeline may be sufficient.

Adding a supervisor agent, a retrieval agent, a validation agent, and an explanation agent could introduce:

- Additional inference calls.
- More complex failure handling.
- Increased token consumption.
- Additional security boundaries.
- More difficult debugging.
- More complicated evaluation.

Multi-agent orchestration can still be valuable when independent specialization or complex coordination provides measurable benefits.

The deciding factor is whether the added complexity solves an actual requirement.

**Design rule:** Do not use multi-agent architecture when a straightforward chain can satisfy the acceptance criteria.

# **Part X — Produce the Final AI Pipeline Specification**

## **32. What should an AI pipeline specification contain?**

The output of requirements-to-architecture work should be an actionable specification.

It should provide enough information for engineers to implement and evaluate the system without inventing major requirements.

A practical specification can include the following sections.

**AI Pipeline Specification — Banking Policy Assistant**

| System identifier | Banking Policy Assistant                                           |
| ----------------- | ------------------------------------------------------------------ |
| Business goal     | Improve access to approved lending-policy information              |
| Primary users     | Authorized lending employees                                       |
| AI task           | Retrieval-augmented question answering                             |
| Architecture      | Deterministic RAG pipeline                                         |
| Source data       | Approved policy documents and governed metadata                    |
| Retrieval         | Databricks AI Search with appropriate filtering                    |
| Generation        | Suitable model via Foundation Model APIs                           |
| Governance        | Unity Catalog and trusted authorization enforcement                |
| Observability     | MLflow tracing and protected operational telemetry                 |
| Evaluation        | Retrieval, correctness, groundedness, citation, and security tests |
| Fallback          | Abstention or human escalation                                     |

Reference specification for learning. Values not explicitly established here remain subject to discovery, evaluation, and approval.

### **32.1 Define the execution sequence**

```mermaid
flowchart TD
    Input["<b>INPUT</b><br/>Authenticated employee request<br/>Question + domain + as-of date"] --> Val["<b>VALIDATE</b><br/>Schema and request constraints"]
    Val --> Auth["<b>AUTHORIZE</b><br/>Establish trusted resource scope"]
    Auth --> Ret["<b>RETRIEVE</b><br/>Search approved and accessible policies"]
    Ret --> Sel["<b>SELECT CONTEXT</b><br/>Filter, rank, limit token budget"]
    Sel --> Gen["<b>GENERATE</b><br/>Versioned prompt + configured model"]
    Gen --> Ver["<b>VERIFY</b><br/>Schema + citations + evidence support"]
    Ver --> Out["<b>OUTPUT</b><br/>Answer, abstention, or controlled error"]
```

The specification should also define the offline source ingestion, document approval, indexing, and synchronization lifecycle.

### **32.2 Define the component contracts**

| Component             | Input                                 | Output                       |
| --------------------- | ------------------------------------- | ---------------------------- |
| Request validator     | Request JSON                          | Validated request            |
| Authorization service | Verified identity and requested scope | Allowed resource scope       |
| Retriever             | Query and trusted filters             | Source-attributed passages   |
| Context builder       | Selected passages and question        | Model messages               |
| LLM client            | Model messages                        | Generated response           |
| Output validator      | Generated response and evidence       | Verified response or failure |
| Trace recorder        | Execution metadata                    | Protected trace record       |

### **32.3 Define unresolved decisions explicitly**

Some specifications cannot be finalized until specific facts are established.

For example:

- The precise document-authority hierarchy.
- Required geographic data residency.
- Approved model and embedding endpoints.
- Access-control behavior for employee-specific content.
- Business-approved quality thresholds.
- The expected concurrency and request volume.
- Retention policies for prompts, responses, and traces.

An architect should record these as unresolved design inputs rather than invent values.

This preserves traceability and prevents false confidence in the design.

## **33. Requirements-to-design traceability**

A valuable final engineering artifact maps business objectives through system design to verification evidence.

| Business need               | Requirement             | Design                                      | Verification                       |
| --------------------------- | ----------------------- | ------------------------------------------- | ---------------------------------- |
| Find policy answers quickly | Natural-language QA     | RAG pipeline                                | End-to-end task evaluation         |
| Use approved policies       | Authoritative evidence  | Governed Delta source and retrieval         | Source-version and retrieval tests |
| Prevent data disclosure     | Enforce authorization   | Trusted identity and retrieval restrictions | Negative security tests            |
| Support audits              | Preserve provenance     | Source metadata, traces                     | Citation and trace inspection      |
| Keep answers current        | Refresh knowledge       | Incremental processing and index sync       | Freshness tests                    |
| Maintain quality            | Evaluate changes        | MLflow evaluation workflow                  | Regression criteria                |
| Control operating cost      | Respect spending target | Model and context optimization              | Cost measurement                   |

This matrix helps ensure that each architectural component exists for a reason.

It also identifies unsupported requirements.

For example, if the business requires verifiable citations but the proposed data model does not preserve source identifiers, the design is incomplete.

# **Part XI — Domain 1 Exam Reasoning**

## **34. What the certification expects you to recognize**

The official 2026 exam guide lists several Design Applications competencies, including:

- Designing prompts to elicit a particular output format.
- Selecting model tasks for business requirements.
- Choosing chain components for desired inputs and outputs.
- Translating business goals into AI pipeline input/output specifications.
- Ordering tools for multi-stage reasoning.
- Choosing when to use Agent Bricks capabilities such as Knowledge Assistant, Information Extraction, and Multiagent Supervisor.

Lesson 1.1 concentrates on translating business goals into the correct task and pipeline specification.

The remaining Domain 1 lessons will explore model tasks, prompts, chain components, agent orchestration, and Agent Bricks in greater depth.

## **35. Worked exam-reasoning patterns**

### **Pattern 1 — Choose the task from the desired output**

**Scenario:** A bank wants to extract names, monetary values, and dates from loan documents.

The expected output is structured fields.

**Reasoning:** This is primarily information extraction. A general conversational RAG assistant is not the most direct solution.

### **Pattern 2 — Identify external knowledge requirements**

**Scenario:** Employees need answers based on frequently updated internal policy documents.

**Reasoning:** A retrieval-augmented application is a suitable architecture because it can incorporate current, approved sources and preserve attribution.

### **Pattern 3 — Choose deterministic processing**

**Scenario:** An application must calculate the total value of approved loans.

**Reasoning:** Use an authorized SQL or deterministic calculation tool. An LLM may interpret the question or explain the result but should not be the authoritative calculator.

### **Pattern 4 — Define the correct failure output**

**Scenario:** A question cannot be answered from the available approved policy sources.

**Reasoning:** The output contract should support abstention or human escalation rather than forcing an unsupported answer.

### **Pattern 5 — Order dependent tools correctly**

**Scenario:** An agent must retrieve policy requirements, verify application completeness, and prepare an exception review.

**Reasoning:** Retrieve the relevant policy before evaluating completeness, then execute the workflow only after required validation and authorization.

Tool dependencies determine execution order.

### **Pattern 6 — Recognize inappropriate complexity**

**Scenario:** An application only needs to summarize a short supplied document.

**Reasoning:** A direct model call may be sufficient. Vector indexing and multi-agent coordination would add unnecessary components unless other requirements justify them.

### **Pattern 7 — Separate security from model behavior**

**Scenario:** Different employees may access different confidential documents.

**Reasoning:** Enforce access restrictions through trusted authorization and retrieval mechanisms. Prompt instructions alone are not adequate.

## **36. Common exam traps**

| Incorrect assumption                                 | Correct principle                              |
| ---------------------------------------------------- | ---------------------------------------------- |
| Every AI requirement needs an LLM                    | Choose the task-specific technique             |
| Every document task needs RAG                        | Direct extraction or summarization may suffice |
| Larger models are always better                      | Select by evaluated task fit and constraints   |
| The LLM should enforce permissions                   | Trusted systems enforce authorization          |
| Valid JSON means a correct answer                    | Structure and factual accuracy are separate    |
| More retrieval results always improve answers        | Additional context can add noise               |
| More agents improve reliability                      | Extra coordination adds complexity             |
| Successful deployment proves quality                 | Evaluate application behavior independently    |
| A correct answer needs no citation checks            | Verify evidence and provenance                 |
| A business goal is already a technical specification | Decompose it into observable requirements      |

# **Part XII — Lesson 1.1 Summary**

## **37. The complete reasoning framework**

When translating a business requirement into an AI system, use this progression:

1

**Understand the outcome**

What business result is expected?

2

**Define user capabilities**

What must users be able to do?

3

**Decompose tasks**

Classification, extraction, retrieval, generation, or tools?

4

**Identify data**

What information is required and who may access it?

5

**Define contracts**

What precisely enters and exits each component?

6

**Select architecture**

What is the simplest solution satisfying the requirements?

7

**Choose services**

Which Databricks capability fulfills each responsibility?

8

**Specify failures**

What happens when evidence, permissions, or dependencies fail?

9

**Define acceptance criteria**

How will we measure correctness and reliability?

10

**Establish traceability**

Can every requirement be connected to design and verification?

The most important principle is that architecture follows requirements.

We do not start by choosing a model and inventing a use case around it.

We determine what the business needs, identify which operations require AI, and construct a system whose inputs, outputs, constraints, and failure behaviors are explicit.

## **38. Official references**

[Databricks Generative AI Engineer Associate Exam Guide — March 2026](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Authoritative domain objectives and assessed competencies

[Develop Agents on Databricks](https://docs.databricks.com/aws/en/agents?utm_source=chatgpt.com)Agent design, tools, serving, retrieval, and governance

[Evaluate and Monitor Agents with MLflow](https://docs.databricks.com/aws/en/mlflow3/genai/eval-monitor/?utm_source=chatgpt.com)Quality criteria, tracing, evaluation, and production monitoring

[AI Playground — Model and Agent Prototyping](https://docs.databricks.com/aws/en/getting-started/gen-ai-llm-agent?utm_source=chatgpt.com)Experimenting with models and tool-calling agents

## **Domain 1 — Lesson 1.1 complete**

**Teaching content complete**

We have covered business requirements decomposition, functional and nonfunctional requirements, AI task selection, input/output contracts, pipeline composition, Databricks service mapping, three banking architectures, trade-offs, acceptance criteria, and exam reasoning.

DOMAIN 1 LEARNING PROGRESS

Lesson 1.1 of 7

1/7

Progress indicates curriculum coverage, not verified exam proficiency.

**Next lesson: 1.2 — Selecting the Correct AI Model Task**

We will explore classification, named entity recognition, extraction, summarization, question answering, embeddings, semantic search, RAG, and generative tasks in greater depth, including when traditional machine learning or deterministic processing is preferable.

Continue to Lesson 1.2
