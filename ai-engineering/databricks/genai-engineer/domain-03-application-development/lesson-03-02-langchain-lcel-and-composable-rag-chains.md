---
status: learning
tags: [ai-engineering, databricks, genai-engineer]
updated: 2026-12
---

# **Domain 3 — Application Development**

## **Lesson 3.2: LangChain, LCEL, and Composable RAG Chains**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive Curriculum

Domain 3 of 6

Lesson 3.2

LangChain · LCEL · Databricks · MLflow

Suggested study time: 5–7 hours, including implementation and architecture analysis

## **1. Purpose of this lesson**

In Lesson 3.1, we built a deterministic RAG application using ordinary Python functions.

Our application performed the following operations:

```mermaid
flowchart TD
    Q["Question"] --> V["Validate and Authorize"]
    V --> R["Retrieve Relevant Policy Evidence"]
    R --> P["Assemble Prompt Context"]
    P --> M["Call Model"]
    M --> A["Validate and Return Structured Answer"]
```

That implementation was straightforward, but the coordination logic was largely written manually.

Now imagine expanding the application to support different retrievers, prompt templates, model endpoints, streaming, asynchronous execution and reusable evaluation components.

We want to avoid repeatedly implementing the same orchestration patterns.

This is where **LangChain** and **LangChain Expression Language (LCEL)** become useful.

Our central architectural principle is:

**A RAG application can be modeled as a composition of well-defined transformations, each with explicit inputs, outputs, responsibilities and failure behavior.**

LCEL gives us a consistent way to express and execute that composition.

### **Certification relevance**

The official Databricks Generative AI Engineer Associate exam guide includes Application Development objectives involving LangChain components, selecting suitable tools, augmenting prompts with context and designing effective GenAI application workflows. 

This lesson focuses particularly on understanding *how components interact*, rather than merely memorizing imports.

## **2. Learning objectives**

By the end of this lesson, you should understand:

1. LangChain's architecture and its relationship to LangGraph.
2. The Runnable interface and LCEL composition.
3. `RunnableSequence`, `RunnableLambda`, `RunnablePassthrough` and `RunnableParallel`.
4. `ChatPromptTemplate`, retrievers, `Document` objects and output parsers.
5. How to integrate Databricks AI Search and `ChatDatabricks`.
6. How to build a complete evidence-grounded banking RAG chain.
7. How `.invoke()`, `.batch()`, `.stream()`, `.ainvoke()` and `.astream()` differ.
8. How to implement error handling, validation and controlled retries.
9. How MLflow traces LangChain components.
10. When to use direct Python, LCEL, LangGraph or an agent.

No knowledge checks.

# **Part I — LangChain from First Principles**

## **3. Why does LangChain exist?**

Consider a minimal RAG application:

```python
def answer(question):
    documents = retrieve(question)
    context = format_documents(documents)
    prompt = build_prompt(context, question)
    response = model.call(prompt)
    return parse_output(response)
```

This is a perfectly reasonable architecture.

But as the application grows, developers often need the same capabilities across different components:

- Synchronous invocation.
- Asynchronous invocation.
- Batch execution.
- Streaming.
- Timeouts and retries.
- Tracing.
- Component reuse.
- Standardized input/output transformations.

Without shared abstractions, every integration requires additional coordination code.

LangChain provides common interfaces for models, prompts, retrievers, tools and executable transformations.

Its core abstraction is the **Runnable**.

## **4. The LangChain ecosystem**

**LangChain Core**

Runnables, prompts, documents, messages, parsers and execution interfaces

**LangChain integrations**

Connectors for model providers, vector stores, retrievers and external systems

**LCEL**

Declarative composition of Runnable components

**LangGraph**

Stateful orchestration, branching, cycles, persistence and recovery

**LangSmith / MLflow**

Observability and evaluation systems; Databricks commonly uses MLflow

These are different layers of capability.

### **LangChain Core**

Defines reusable abstractions such as:

```text
Runnable
RunnableLambda
RunnablePassthrough
RunnableParallel
ChatPromptTemplate
StrOutputParser
Document
```

### **Provider integrations**

Databricks provides an integration package, `databricks-langchain`, with components such as `ChatDatabricks` and retrieval tools for AI Search. 

### **LangGraph**

LangGraph is valuable when an application requires explicit state, loops, durable execution, human approval, or complex tool decisions.

A deterministic RAG pipeline does not inherently require LangGraph.

### **Important 2026 distinction**

Modern LangChain has a modular package architecture. Older tutorials may import components from monolithic or legacy namespaces.

For our examples, we will generally import core components directly from `langchain_core` and Databricks integrations from `databricks_langchain`.

This helps separate LangChain abstractions from provider-specific implementations.

# **Part II — The Runnable Interface**

## **5. What is a Runnable?**

A Runnable is a component that transforms an input into an output through a standardized execution interface.

Conceptually:

\\[ f:X\rightarrow Y \\]

For example:

\\[ \operatorname{NormalizeQuestion}: \text{String}\rightarrow\text{String} \\]

\\[ \operatorname{Retriever}: \text{Question}\rightarrow\text{Documents} \\]

\\[ \operatorname{PromptTemplate}: \text{Dictionary}\rightarrow\text{Prompt} \\]

\\[ \operatorname{ChatModel}: \text{Prompt}\rightarrow\text{AIMessage} \\]

Each component has a responsibility and an expected input/output shape.

LangChain's Runnable interface supports methods such as `invoke`, `batch`, `stream`, and their asynchronous counterparts. 

## **6. The primary methods**

| Method                   | Behavior                    | Typical use                        |
| ------------------------ | --------------------------- | ---------------------------------- |
| `.invoke(input)`         | Execute once synchronously  | One question                       |
| `.ainvoke(input)`        | Execute once asynchronously | Async application server           |
| `.batch(inputs)`         | Process multiple inputs     | Evaluation or bulk tasks           |
| `.abatch(inputs)`        | Async batch processing      | Concurrent I/O-heavy workloads     |
| `.stream(input)`         | Yield output incrementally  | Interactive chat                   |
| `.astream(input)`        | Async incremental output    | Async streaming applications       |
| `.astream_events(input)` | Stream execution events     | Progress and diagnostic interfaces |

### **Example: A simple Runnable**

```python
from langchain_core.runnables import RunnableLambda

normalize_question = RunnableLambda(
    lambda question: question.strip()
)
result = normalize_question.invoke("  What is the mortgage policy?  ")
print(result)
```

Output:

```text
What is the mortgage policy?
```

The Python function becomes a Runnable and can now participate in an LCEL chain.

## **7. Batch execution**

```python
questions = [
    "  Mortgage eligibility? ",
    "  Income documents? ",
    "  Exception approval? ",
]
results = normalize_question.batch(questions)
print(results)
```

Conceptual result:

```json
[
  "Mortgage eligibility?",
  "Income documents?",
  "Exception approval?"
]
```

### **Why batching matters**

Suppose we want to evaluate 500 banking questions.

Batch execution avoids writing a separate invocation loop for each Runnable.

However, batching doesn't mean all calls are processed in one inference request or that concurrency is unlimited.

The behavior depends on the implementation.

For costly or rate-limited endpoints, configure bounded concurrency.

# **Part III — LCEL and the Pipe Operator**

## **8. What is LCEL?**

LCEL is a declarative syntax for composing Runnable components.

Its most recognizable operator is:

```text
|
```

This combines components into a sequence.

For example:

```python
chain = first_step | second_step | third_step
```

Mathematically, that represents function composition:

\\[ h(x)=f_3(f_2(f_1(x))) \\]

Each stage receives the previous stage's output.

### **Example**

```python
from langchain_core.runnables import RunnableLambda

strip_text = RunnableLambda(lambda x: x.strip())
uppercase = RunnableLambda(lambda x: x.upper())
prefix = RunnableLambda(lambda x: f"QUESTION: {x}")

chain = strip_text | uppercase | prefix
print(chain.invoke("  loan tenure?  "))
```

Output:

```text
QUESTION: LOAN TENURE?
```

### **Why LCEL is useful**

We can assemble a pipeline from independently testable components.

Instead of one large function, the architecture becomes:

```mermaid
flowchart TD
    In["Input"] --> Norm["Normalize"]
    Norm --> Ret["Retrieve"]
    Ret --> Fmt["Format"]
    Fmt --> Prm["Prompt"]
    Prm --> Mdl["Model"]
    Mdl --> Prs["Parse"]
```

That structure is easier to inspect and modify.

## **9. **`RunnableSequence`

The pipe operator commonly constructs a `RunnableSequence`.

For example:

```python
chain = step_a | step_b | step_c
```

is conceptually equivalent to:

```python
from langchain_core.runnables import RunnableSequence

chain = RunnableSequence(
    first=step_a,
    middle=[step_b],
    last=step_c,
)
```

The exact sequence constructor options are less important than the behavior: outputs flow sequentially from one compatible component to the next.

### **Exam-relevant property**

The application must maintain **type and shape compatibility**.

For example, if a retriever returns a list of `Document` objects but the prompt expects a string named `context`, the application needs a document-formatting transformation.

LCEL does not automatically infer every business-specific mapping.

## **10. **`RunnableLambda`

`RunnableLambda` wraps an ordinary Python callable.

It is useful for:

- Input normalization.
- Lightweight mapping.
- Metadata formatting.
- Schema conversion.
- Deterministic validation.
- Integrating custom retrieval functions.

Example:

```python
from langchain_core.runnables import RunnableLambda

def format_currency(amount: float) -> str:
    return f"SGD {amount:,.2f}"

formatter = RunnableLambda(format_currency)
print(formatter.invoke(600000.0))
```

Result:

```text
SGD 600,000.00
```

### **A streaming limitation**

`RunnableLambda` is useful for transformations that return one completed result.

It does not inherently preserve incremental streaming of incoming tokens through arbitrary transformations.

For custom streaming transformations, use an appropriate generator-based Runnable or streaming-capable implementation.

This matters because one non-streaming stage can prevent tokens from reaching the user incrementally. 

# **Part IV — **`RunnablePassthrough`** and **`RunnableParallel`

## **11. Why a RAG chain must preserve the question**

Suppose the input is:

```text
"What income documents are required?"
```

The retriever consumes the question and returns documents.

But the prompt needs **both**:

- The original question.
- The retrieved context.

If we simply write:

```python
retriever | prompt
```

the prompt may receive only the documents.

The original question has been lost.

We need a mechanism to route the question and retrieved context into separate prompt variables.

That is a major use case for `RunnablePassthrough` and `RunnableParallel`.

## **12. **`RunnablePassthrough`

`RunnablePassthrough` forwards its input unchanged.

Conceptually:

\\[ I(x)=x \\]

Example:

```python
from langchain_core.runnables import RunnablePassthrough

passthrough = RunnablePassthrough()
print(passthrough.invoke("Mortgage question"))
```

Output:

```text
Mortgage question
```

Why is this useful?

Because it allows a pipeline to retain the original input while other branches transform it.

## **13. **`RunnableParallel`

`RunnableParallel` executes a mapping of Runnable components against the same input and collects their results into a dictionary.

Example:

```python
from langchain_core.runnables import (
    RunnableLambda,
    RunnablePassthrough,
    RunnableParallel,
)

parallel = RunnableParallel(
    question=RunnablePassthrough(),
    length=RunnableLambda(len),
    uppercase=RunnableLambda(str.upper),
)
print(parallel.invoke("Mortgage policy"))
```

Output:

```json
{
  "question": "Mortgage policy",
  "length": 15,
  "uppercase": "MORTGAGE POLICY"
}
```

The three branches receive the same input.

### **Why use parallelism?**

Independent operations can run concurrently where supported.

For example, an application might independently retrieve from:

- A policy search index.
- A procedures search index.

Then combine the results.

But **independence is essential**.

If the second operation requires the first operation's output, they should execute sequentially.

## **14. A classic LCEL RAG composition**

Consider:

```python
chain = (
    {
        "context": retriever | format_documents,
        "question": RunnablePassthrough(),
    }
    | prompt
    | llm
    | output_parser
)
```

This is an important conceptual pattern.

**Employee question**

**Retriever branch**

Search and format context

**Passthrough branch**

Preserve original question

**Prompt dictionary**

context + question

**ChatPromptTemplate**

**ChatDatabricks**

**Output parser**

The dictionary is automatically interpreted as parallel Runnable branches in LCEL when used within a compatible sequence.

This idiom is especially common in LangChain RAG examples.

### **Important input-shape warning**

This pattern assumes the retriever and passthrough both receive the same string question.

For a banking application whose input includes `question`, `product_type`, `as_of_date` and trusted authorization scope, use explicit mappings from a dictionary rather than passing the entire dictionary to a string-only retriever.

## **15. **`RunnablePassthrough.assign`

For dictionary inputs, `assign()` adds derived keys while preserving the existing fields.

Example:

```python
from langchain_core.runnables import (
    RunnableLambda,
    RunnablePassthrough,
)

enrich = RunnablePassthrough.assign(
    normalized_question=RunnableLambda(
        lambda data: data["question"].strip()
    )
)
print(enrich.invoke({
    "question": "  What is the tenure rule?  ",
    "product_type": "HOME_LOAN",
}))
```

Output:

```json
{
  "question": "  What is the tenure rule?  ",
  "product_type": "HOME_LOAN",
  "normalized_question": "What is the tenure rule?"
}
```

This is particularly useful in enterprise applications because the chain can retain validated business context while adding retrieved documents or formatted evidence.

### **Security note**

Preserving request fields does not make those fields trustworthy.

Authorized source scope should already have been established by the application outside user-controlled inputs.

# **Part V — Prompts, Messages, and Documents**

## **16. **`ChatPromptTemplate`

A chat model consumes structured messages, not just one concatenated string.

Typical roles include:

- System.
- Human/user.
- Assistant.

`ChatPromptTemplate` constructs the appropriate message sequence.

```python
from langchain_core.prompts import ChatPromptTemplate

prompt = ChatPromptTemplate.from_messages([
    (
        "system",
        "You are a banking policy assistant. "
        "Answer from evidence only:\n{context}",
    ),
    (
        "user",
        "{question}",
    ),
])
```

The output is a LangChain chat prompt value containing messages.

### **Why use prompt templates?**

They provide:

- Consistent prompt structure.
- Explicit variable names.
- Reusable prompt components.
- Easier testing.
- Cleaner separation between application instructions and data.

### **Missing-variable errors**

If the template requires:

```text
context
question
```

but the chain supplies only:

```json
{"question": "..."}
```

prompt formatting fails.

This is a component-contract error.

It is not a model reasoning failure.

## **17. **`Document`** objects**

LangChain provides a `Document` abstraction that contains:

- `page_content`: textual content.
- `metadata`: source and other attributes.

Example:

```python
from langchain_core.documents import Document

document = Document(
    page_content=(
        "Self-employed applicants must provide "
        "applicable tax assessments."
    ),
    metadata={
        "document_id": "HOME-LOAN-POLICY",
        "version": 4,
        "section_id": "4.2",
        "chunk_id": "HL-V4-C01",
    },
)
```

This structure is convenient because the retriever can return a collection of documents with source metadata.

### **Why metadata matters**

The model may need contextualized evidence.

The application needs metadata to resolve citations.

The security layer may also need trusted access classifications.

Do not discard these attributes when converting search results into `Document` objects.

## **18. Format documents for prompt context**

A simple formatter might be:

```python
from langchain_core.documents import Document

def format_documents(documents: list[Document]) -> str:
    sections = []
    for i, doc in enumerate(documents, start=1):
        source_id = doc.metadata.get("chunk_id", f"DOC-{i}")
        sections.append(
            f"[{source_id}]\n{doc.page_content.strip()}"
        )
    return "\n\n".join(sections)
```

This creates an evidence-labeled context.

However, it does not preserve a mapping from `E1` to the full trusted document metadata outside the prompt.

For a production application, keep the original `Document` list or an explicit evidence map alongside the formatted context.

Otherwise, the model's citation identifiers may be difficult to validate.

## **19. Output parsers**

A model normally returns a LangChain `AIMessage`.

An application may want:

- Plain text.
- JSON.
- A validated Pydantic object.

LangChain provides parsers to convert model output into application-friendly representations.

### `StrOutputParser`

```python
from langchain_core.output_parsers import StrOutputParser

text_chain = prompt | llm | StrOutputParser()
```

This is the common pattern:

```mermaid
flowchart TD
    CPT["ChatPromptTemplate"] --> CM["Chat Model"]
    CM --> AIM["AIMessage"]
    AIM --> SOP["StrOutputParser"]
    SOP --> Out["String Output"]
```

The parser extracts the text rather than returning the full message object.

### **Structured output**

For JSON responses, `JsonOutputParser` or `PydanticOutputParser` can be used where compatible.

However, parsing JSON does not make unsupported policy claims correct.

The application still needs evidence verification.

# **Part VI — Databricks Integration Choices**

## **20. Two ways to connect LangChain to Databricks AI Search**

We need to distinguish a **retriever** from a **tool**.

A retriever is called by application code as part of a predefined pipeline.

A tool is an operation made available to an agent, which may decide when and how to call it.

Databricks provides `VectorSearchRetrieverTool` through `databricks-langchain`, including options for index name, columns, filters, result count and query type. 

### **Option A — Databricks retrieval tool**

```python
from databricks_langchain import VectorSearchRetrieverTool

policy_tool = VectorSearchRetrieverTool(
    index_name="banking.serving.policy_search_index",
    name="search_banking_policies",
    description="Searches mortgage policies by natural language query",
    num_results=5,
)
```

This is useful when building tool-enabled agents.

An agent might call:

```python
policy_tool.invoke(
    "What documents must self-employed applicants provide?"
)
```

But the tool's output is not necessarily the same as a list of LangChain `Document` objects.

For a deterministic RAG pipeline requiring controlled citations, it's often convenient to wrap the AI Search SDK directly in a Runnable that produces a known data contract.

### **Option B — Custom Runnable retriever**

Our second approach uses:

```mermaid
flowchart TD
    ASC["AISearchClient"] --> SS["similarity_search()"]
    SS --> NSR["Normalize Source Records"]
    NSR --> LCD["LangChain Document Objects"]
```

This provides explicit control over source metadata, filtering and citation mapping.

For the complete banking example, we'll use this approach.

### **Why not let the LLM generate authorization filters?**

Dynamic query interpretation can be useful for optional business facets.

But an LLM-generated filter is not an authorization control.

The employee's access scope must be resolved by trusted application logic, independent of model reasoning.

## **21. **`ChatDatabricks`

`ChatDatabricks` is LangChain's chat-model integration for supported Databricks model services and serving endpoints.

The current documentation demonstrates this form:

```python
from databricks_langchain import ChatDatabricks

llm = ChatDatabricks(
    model="system.ai.claude-sonnet-4-5"
)
```

The named model service or endpoint must be available and accessible in your workspace. 

### **Chat model as a Runnable**

A chat model supports the Runnable interface.

```python
response = llm.invoke(
    "Explain retrieval-augmented generation."
)
```

The output is an `AIMessage`.

For a chat prompt:

```python
chain = prompt | llm
```

The prompt produces compatible message objects, which are passed directly to the model.

### **Distinguish model services and endpoint names**

Some examples use:

```python
ChatDatabricks(model="system.ai.claude-sonnet-4-5")
```

Others use:

```python
ChatDatabricks(
    endpoint="configured-model-endpoint"
)
```

Which one you use depends on whether you're addressing the current model-service interface or a configured serving endpoint.

Don't assume every model name works with every interface.

For the full example, we'll use a model service name supplied by configuration and call:

```python
ChatDatabricks(model=...)
```

# **Part VII — Complete Composable Banking RAG Chain**

## **22. Reference architecture**

We'll build a deterministic LCEL application with this flow:

**Validated request + trusted retrieval scope**

**RunnableLambda — retrieve records**

**RunnableLambda — deduplicate, validate and format evidence**

**ChatPromptTemplate**

**ChatDatabricks**

**StrOutputParser + Pydantic validation**

**Resolve source citations and return answer**

This implementation separates model generation from the final response assembly.

That matters because the model may identify which source passages it used, but the application should resolve citations from trusted retrieval metadata.

## **23. Environment setup**

In a Databricks notebook:

```bash
%pip install -U     langchain-core     databricks-langchain     databricks-ai-search     "mlflow[databricks]>=3.14.0"     pydantic
```

For a reproducible application, test and lock compatible dependency versions before deployment rather than continually installing the newest versions.

Assume the following are configured:

```text
Model service or compatible serving endpoint
AI Search index
Databricks authentication
Appropriate network access
```

All source records and policy values in this example are synthetic.

## **24. Define typed request and response contracts**

```python
from typing import Literal
from pydantic import BaseModel, ConfigDict, Field

class BankingQuestion(BaseModel):
    question: str = Field(min_length=3, max_length=2000)
    product_type: Literal["HOME_LOAN", "PERSONAL_LOAN"]

class Citation(BaseModel):
    chunk_id: str
    document_id: str
    document_version: int
    section_id: str

class BankingAnswer(BaseModel):
    model_config = ConfigDict(extra="forbid")
    status: Literal[
        "ANSWERED",
        "INSUFFICIENT_EVIDENCE",
        "CONFLICTING_EVIDENCE",
        "REVIEW_REQUIRED",
    ]
    answer: str
    citations: list[Citation]

class GeneratedAnswer(BaseModel):
    model_config = ConfigDict(extra="forbid")
    status: Literal[
        "ANSWERED",
        "INSUFFICIENT_EVIDENCE",
        "CONFLICTING_EVIDENCE",
        "REVIEW_REQUIRED",
    ]
    answer: str
    evidence_ids: list[str] = Field(default_factory=list)
```

These contracts intentionally separate model output from application output.

The model chooses evidence identifiers.

The application resolves them into source citations.

## **25. Initialize clients once**

```python
import os
from databricks.ai_search.client import AISearchClient
from databricks_langchain import ChatDatabricks

INDEX_NAME = "banking.serving.policy_search_index"
search_client = AISearchClient()
search_index = search_client.get_index(index_name=INDEX_NAME)

llm = ChatDatabricks(
    endpoint=os.environ["CHAT_MODEL_ENDPOINT"]
)
```

For this example, the index must be an **authorized, current-policy search source**.

The application should not accept an arbitrary index name from the user.

Any identity-aware source restriction must be established before the chain executes.

## **26. Convert AI Search results into named records**

The SDK returns a column manifest and corresponding row values.

Use the manifest to avoid relying on fixed column positions.

```python
def parse_search_response(response: dict):
    columns = [
        column["name"]
        for column in response["manifest"]["columns"]
    ]
    records = []
    for row in response["result"]["data_array"]:
        records.append(dict(zip(columns, row)))
    return records
```

This conversion should be tested against the response shape of the installed SDK and actual index.

## **27. Build the retriever Runnable**

We'll use a dictionary input so that the question and product scope remain explicit.

```python
from langchain_core.documents import Document
from langchain_core.runnables import RunnableLambda

def retrieve_documents(request: dict):
    question = request["question"]
    product = request.get("product_type")

    filters = {"product_type": product} if product else None

    raw = search_index.similarity_search(
        query_text=question,
        query_type="HYBRID",
        columns=[
            "chunk_id",
            "document_id",
            "document_version",
            "section_id",
            "chunk_to_retrieve",
            "source_uri",
        ],
        filters=filters,
        num_results=6,
    )
    records = parse_search_response(raw)
    documents = []
    for r in records:
        documents.append(
            Document(
                page_content=r["chunk_to_retrieve"],
                metadata={
                    "chunk_id": r["chunk_id"],
                    "document_id": r["document_id"],
                    "document_version": int(r["document_version"]),
                    "section_id": r["section_id"],
                    "source_uri": r.get("source_uri"),
                },
            )
        )
    return documents

retrieve_runnable = RunnableLambda(retrieve_documents)
```

### **Why use **`RunnableLambda`** here?**

The AI Search client exposes its own SDK interface.

Wrapping the retrieval function allows it to participate in an LCEL chain without pretending the SDK itself is a LangChain Runnable.

### **Authorization boundary**

`product_type = HOME_LOAN` is a business filter, not a complete access-control mechanism.

The trusted application must ensure the chosen index and query cannot return documents beyond the caller's permissions.

For historical questions, the index and filters also need verified as-of-date handling.

## **28. Convert the document list into an evidence package**

We'll preserve explicit evidence IDs.

```python
def build_evidence_package(documents):
    selected = []
    seen = set()
    used_characters = 0
    max_characters = 12000

    for doc in documents:
        cid = doc.metadata["chunk_id"]
        if cid in seen:
            continue
        text = doc.page_content.strip()
        if not text:
            continue

        label = f"E{len(selected) + 1}"
        block = (
            f"[{label}]\n"
            f"Chunk: {cid}\n"
            f"Document: {doc.metadata['document_id']}\n"
            f"Version: {doc.metadata['document_version']}\n"
            f"Section: {doc.metadata['section_id']}\n"
            f"Content:\n{text}"
        )
        if used_characters + len(block) > max_characters:
            continue

        selected.append({
            "label": label,
            "block": block,
            "doc": doc,
        })
        seen.add(cid)
        used_characters += len(block)

    context = "\n\n".join(item["block"] for item in selected)
    evidence_map = {item["label"]: item["doc"] for item in selected}

    return {
        "context": context,
        "evidence_map": evidence_map,
    }

evidence_runnable = RunnableLambda(build_evidence_package)
```

This provides both:

- `context`: the string passed to the model.
- `evidence_map`: the trusted source lookup used for final citation validation.

### **Production limitations**

This uses a character budget for clarity.

A production system should apply a compatible tokenizer and enforce the actual model context budget.

It should also evaluate whether selected passages cover the facts necessary to answer the question.

Character limits alone cannot guarantee token-limit compliance.

## **29. Construct the retrieval preparation pipeline**

We'll start with a dictionary such as:

```json
{
  "question": "...",
  "product_type": "HOME_LOAN"
}
```

The chain adds retrieved documents and an evidence package.

```python
from langchain_core.runnables import (
    RunnableLambda,
    RunnablePassthrough,
)

prepare_context = (
    RunnablePassthrough.assign(
        documents=retrieve_runnable
    )
    | RunnablePassthrough.assign(
        evidence=RunnableLambda(
            lambda state: build_evidence_package(state["documents"])
        )
    )
)
```

### **Step-by-step data flow**

Input:

```json
{
  "question": "Are exceptions allowed?",
  "product_type": "HOME_LOAN"
}
```

After the first assignment:

```json
{
  "question": "Are exceptions allowed?",
  "product_type": "HOME_LOAN",
  "documents": [...]
}
```

After the second assignment:

```json
{
  "question": "Are exceptions allowed?",
  "product_type": "HOME_LOAN",
  "documents": [...],
  "evidence": {
    "context": "...",
    "evidence_map": {...}
  }
}
```

This is why `RunnablePassthrough.assign` is useful.

It lets a pipeline progressively enrich a dictionary without discarding existing fields.

## **30. Build the banking prompt**

```python
from langchain_core.prompts import ChatPromptTemplate

banking_prompt = ChatPromptTemplate.from_messages([
    (
        "system",
        """You are an internal banking policy assistant.
Answer only using the supplied authorized policy evidence.

Rules:
- Rely only on facts in the evidence.
- Never invent policy or state that exceptions are granted.
- Cite evidence labels such as [E1] for all factual claims.
- If evidence is insufficient, return status INSUFFICIENT_EVIDENCE.
- Return only a JSON object:
  {
    "status": "ANSWERED",
    "answer": "...",
    "evidence_ids": ["E1"]
  }
""",
    ),
    (
        "user",
        """Policy Evidence:
{context}

Employee Question:
{question}""",
    ),
])
```

The prompt contains two variables:

```text
context
question
```

Our prepared dictionary contains those values, but `context` is nested inside the `evidence` package.

We need to project the appropriate fields into the prompt.

## **31. Build the generation pipeline**

```python
from langchain_core.runnables import RunnableParallel
from langchain_core.output_parsers import StrOutputParser

prompt_inputs = RunnableParallel(
    question=RunnableLambda(lambda state: state["question"]),
    context=RunnableLambda(lambda state: state["evidence"]["context"]),
)

generation_chain = (
    prompt_inputs
    | banking_prompt
    | llm
    | StrOutputParser()
)
```

### **The exact sequence**

```mermaid
flowchart TD
    Req["Prepared Request Dictionary"] --> RP["RunnableParallel"]
    RP --> Assem["{'question': '...', 'context': '...'}"]
    Assem --> Prm["Prompt Template"]
    Prm --> Mdl["Databricks Chat Model"]
    Mdl --> Out["Parsed Structured Output"]
```

This demonstrates how LCEL organizes transformations with explicit input and output contracts.

## **32. Parse the structured model output**

We'll use Pydantic for final schema validation.

```python
import json

def parse_generated_answer(raw: str):
    data = json.loads(raw)
    return GeneratedAnswer.model_validate(data)

parse_answer_runnable = RunnableLambda(parse_generated_answer)
```

This can be composed:

```python
validated_generation = (
    generation_chain
    | parse_answer_runnable
)
```

If the model returns malformed JSON, the parser raises an error.

That is preferable to silently returning an invalid response as success.

For production, consider a compatible structured-output model interface or a bounded repair step.

## **33. Compose the final RAG pipeline**

Now combine preparation and generation while retaining the evidence map for citation validation.

```python
rag_execution = (
    prepare_context
    | RunnablePassthrough.assign(
        generated=validated_generation
    )
)
```

The result includes:

```json
{
  "question": "...",
  "product_type": "HOME_LOAN",
  "documents": [...],
  "evidence": {
    "context": "...",
    "evidence_map": {...}
  },
  "generated": GeneratedAnswer(...)
}
```

We can now validate the cited evidence IDs against the retained map.

## **34. Resolve citations**

```python
def finalize_answer(state: dict) -> BankingAnswer:
    generated = state["generated"]
    evidence_map = state["evidence"]["evidence_map"]
    citations = []
    seen = set()

    for eid in generated.evidence_ids:
        if eid in seen:
            continue
        seen.add(eid)
        if eid not in evidence_map:
            raise ValueError(f"Unknown evidence label cited: {eid}")
        doc = evidence_map[eid]
        citations.append(
            Citation(
                chunk_id=doc.metadata["chunk_id"],
                document_id=doc.metadata["document_id"],
                document_version=int(doc.metadata["document_version"]),
                section_id=doc.metadata["section_id"],
            )
        )

    if generated.status == "ANSWERED" and not citations:
        raise ValueError("Answered status without citations")

    return BankingAnswer(
        status=generated.status,
        answer=generated.answer,
        citations=citations,
    )

finalize_runnable = RunnableLambda(finalize_answer)
```

This checks that citation IDs refer to real retrieved records.

It does **not** prove each cited passage supports its corresponding claim.

Claim-level groundedness remains a separate evaluation and validation responsibility.

## **35. Complete application wrapper**

The final wrapper performs request validation and handles the no-evidence condition before generation.

```python
def answer_banking_question(request_data: dict):
    request = BankingQuestion.model_validate(request_data)
    state = prepare_context.invoke(request.model_dump())
    if not state["evidence"]["evidence_map"]:
        return BankingAnswer(
            status="INSUFFICIENT_EVIDENCE",
            answer="No relevant policy evidence could be found.",
            citations=[],
        )
    execution = rag_execution | finalize_runnable
    return execution.invoke(request.model_dump())
```

Example invocation:

```python
result = answer_banking_question({
    "question": (
        "Which income documents must "
        "self-employed applicants provide?"
    ),
    "product_type": "HOME_LOAN",
})
print(result.model_dump_json(indent=2))
```

### **Why use a wrapper outside LCEL?**

Because some application operations are important enough to remain explicit.

For example:

- Authentication.
- Authorization.
- No-evidence handling.
- Business-level validation.
- Final citation resolution.

LCEL does not require every line of application code to become a Runnable.

A hybrid design—LCEL for deterministic component composition and ordinary Python for trusted application boundaries—is often a good engineering choice.

### **Implementation caveat**

This teaching example retrieves from a preauthorized current-policy index.

It does not implement employee-specific authorization, arbitrary historical date filtering, or verified claim-level factual support.

Those cannot be supplied merely by adding another prompt instruction.

# **Part VIII — Streaming and Asynchronous Execution**

## **36. Why streaming matters**

Without streaming, an application typically waits until the generation model has produced its complete response.

Then it displays the answer.

Streaming allows an application to show output incrementally as the model generates it.

For a conversational interface, that can improve perceived responsiveness.

### **Non-streaming**

```mermaid
sequenceDiagram
    autonumber
    actor Employee
    participant App as RAG Application
    participant Ret as AI Search Retriever
    participant LLM as Databricks Foundation Model

    Employee->>App: Asks question
    App->>Ret: Retrieve evidence
    Ret-->>App: Return passages
    App->>LLM: Send prompt (wait full generation)
    LLM-->>App: Complete response received
    App-->>Employee: Display final answer
```

### **Streaming**

```mermaid
sequenceDiagram
    autonumber
    actor Employee
    participant App as RAG Application
    participant Ret as AI Search Retriever
    participant LLM as Databricks Foundation Model

    Employee->>App: Asks question
    App->>Ret: Retrieve evidence
    Ret-->>App: Return passages
    App->>LLM: Stream prompt
    loop Token Streaming
        LLM-->>App: Yield token chunk
        App-->>Employee: Render incremental token
    end
```

Streaming changes the delivery behavior.

It does not necessarily make the total model generation faster.

## **37. **`.stream()`

A LangChain Runnable can expose synchronous streaming.

For example, with a model that supports token streaming:

```python
streaming_chain = banking_prompt | llm | StrOutputParser()

stream = streaming_chain.stream({
    "question": "Explain the documentation requirements for self-employed applicants.",
    "context": "[E1] Fictional policy evidence.",
})

for chunk in stream:
    print(chunk, end="", flush=True)
```

The result may arrive as incremental strings.

The exact chunk granularity is model- and integration-dependent.

### **Important streaming limitation**

The retriever generally needs to finish before the generation model can answer from its evidence.

Therefore, the application may still have an initial delay:

\\[ T\_{\text{first token}} \approx T\_{\text{retrieval}} + T\_{\text{context assembly}} + T\_{\text{model startup}} \\]

Streaming primarily changes when generated content is delivered to the user.

## **38. Streaming and structured output validation**

Our application requires valid JSON with citations.

Consider the model streaming:

```json
{
  "status": "ANSWERED",
  "answer": "The policy requires ..."
}
```

At this point, the response is incomplete.

The JSON cannot yet be parsed.

Even if the first few tokens are syntactically plausible, later output may:

- Become malformed.
- Cite an unknown evidence ID.
- Contradict the source.
- Stop before completion.

### **Production consequence**

**A streamed model response is not necessarily a validated answer.**

For an ordinary low-risk chatbot, showing provisional tokens may be acceptable.

For a banking-policy application with strict output validation, a safer option is:

1. Stream internally or buffer the generation.
2. Wait for the complete result.
3. Validate its schema and source references.
4. Release the validated answer.

Alternatively, the UI can clearly distinguish provisional output from a finalized, validated response.

### **Trade-off**

Buffering reduces the perceived streaming benefit.

But it avoids displaying an unvalidated statement as an authoritative policy answer.

The correct choice depends on application risk and product requirements.

## **39. **`.astream()`

Async streaming is useful in asynchronous web applications.

```python
async def stream_policy_explanation():
    async for chunk in streaming_chain.astream({
        "question": (
            "Explain the income verification "
            "rules for home loans."
        ),
        "context": "[E1] Fictional supporting text.",
    }):
        print(chunk, end="", flush=True)
```

In an async-capable environment, invoke:

```python
await stream_policy_explanation()
```

The exact execution method depends on whether you are using a Databricks notebook, application server, or standard Python runtime.

## **40. **`.ainvoke()`

An asynchronous invocation processes one input and returns the completed output.

```python
response = await streaming_chain.ainvoke({
    "question": "What is the income requirement?",
    "context": "[E1] Fictional supporting evidence.",
})
```

This is particularly valuable in async application servers because waiting on network services should not unnecessarily block other requests.

### **Async does not guarantee faster single requests**

The individual request may take roughly the same time.

The benefit often appears in concurrency and resource utilization.

For example, while one request waits on an embedding endpoint, the server can process other requests.

## **41. **`.batch()`** and **`.abatch()`

For evaluating many questions, batching can simplify execution.

```python
test_inputs = [
    {
        "question": "What documents are needed?",
        "context": "[E1] Fictional policy evidence.",
    },
    {
        "question": "How long is maximum tenure?",
        "context": "[E2] Fictional tenure evidence.",
    },
]
```

Async version:

```python
responses = await streaming_chain.abatch(
    test_inputs,
    config={
        "max_concurrency": 2,
    },
)
```

### **Why bound concurrency?**

Foundation Model APIs and AI Search endpoints have finite resources and service limits.

Sending hundreds of concurrent requests without control can cause:

- Rate limiting.
- Resource saturation.
- Increased p95 latency.
- Transient errors.
- Unexpected inference spending.

A high-quality application must manage concurrency as an operational resource.

## **42. **`RunnableParallel`** versus asynchronous execution**

These concepts are related but different.

`RunnableParallel` describes a dataflow structure: independent branches receive the same input.

**Async execution** describes how operations wait and execute without blocking a thread in the conventional synchronous manner.

Example:

```python
parallel = RunnableParallel(
    policy_search=policy_retriever,
    procedure_search=procedure_retriever,
)
```

If both retrievers are independent and appropriately authorized, parallel execution may reduce latency.

However, if the procedure search depends on a policy identifier discovered by the first retrieval, they are not independent.

The application should execute them sequentially or use explicit conditional orchestration.

### **Context-engineering caution**

Parallel retrieval can increase evidence volume.

Combining two indexes without deduplication or priority rules can exceed the prompt budget or introduce incompatible policy versions.

# **Part IX — Error Handling, Retries, and Fallbacks**

## **43. Categorize failures before handling them**

Not all failures deserve the same reaction.

| Failure             | Example                            | Appropriate response        |
| ------------------- | ---------------------------------- | --------------------------- |
| Input validation    | Missing question                   | Reject                      |
| Authorization       | User lacks permission              | Deny                        |
| Retrieval service   | Temporary AI Search outage         | Bounded retry               |
| No evidence         | No applicable passage              | Abstain                     |
| Prompt formatting   | Missing `context` field            | Correct application code    |
| Model service       | Temporary timeout                  | Bounded retry               |
| JSON parsing        | Malformed model output             | Repair or controlled error  |
| Citation validation | Unknown evidence ID                | Reject/repair               |
| Policy conflict     | Two authoritative sources disagree | Escalate or report conflict |
| Groundedness        | Claim unsupported by evidence      | Correct or abstain          |

A useful architecture distinguishes operational failure from business insufficiency.

If no approved evidence exists, repeatedly calling the model will not create authoritative knowledge.

## **44. Runnable retries**

LangChain Runnables support retry composition.

For example:

```python
retrying_model = llm.with_retry(
    stop_after_attempt=3
)
```

Then:

```python
chain = banking_prompt | retrying_model | StrOutputParser()
```

The underlying Runnable retry support is documented in LangChain Core. 

### **Important caution**

A generic retry configuration may retry more failure types than intended.

In production, restrict retries to transient, retryable conditions where supported.

Use bounded exponential backoff and jitter when appropriate.

Do not automatically retry:

- Authorization denials.
- Invalid source-policy metadata.
- Deterministic prompt-template errors.
- Unsafe content.
- Business conflicts.

### **Idempotency**

Our initial RAG chain is read-only.

That makes retrying model and retrieval calls relatively straightforward, although still costly.

For an agent that can transfer funds, approve applications, or modify records, retries need much stronger idempotency and tool-execution controls.

## **45. Model fallbacks**

LangChain supports fallback Runnables.

Conceptually:

```python
model_with_fallback = primary_model.with_fallbacks([
    secondary_model
])
```

This can improve availability when an endpoint fails.

### **But fallback is not automatically safe**

A secondary model may differ in:

- Supported structured-output capabilities.
- Tool-calling behavior.
- Context window.
- Model safety behavior.
- Data-residency configuration.
- Cost.
- Quality.

For banking, all fallback models must satisfy the same mandatory requirements.

A fallback cannot be treated as interchangeable merely because it produces text.

## **46. Timeout and cancellation**

An online application needs a request deadline.

For example:

```text
Maximum application deadline: 15 seconds
```

That is a hypothetical product requirement.

The application should coordinate limits for:

- AI Search calls.
- Foundation Model inference.
- Retries.
- Reranking.
- Whole-request execution.

A retry budget that exceeds the overall deadline is poorly designed.

If the client disconnects, cancellation support can reduce unnecessary ongoing inference, depending on service capabilities.

The exact timeout settings depend on the SDK and hosting environment.

# **Part X — MLflow Tracing with LangChain**

## **47. Why tracing remains important**

LCEL makes application composition clearer, but the full chain still contains multiple operations.

Suppose a request takes eight seconds.

We need to know whether the delay came from:

- Retrieval.
- Prompt construction.
- Model inference.
- Output parsing.
- Retry behavior.
- External service calls.

Databricks integrates LangChain with MLflow Tracing.

The current documentation recommends `mlflow.langchain.autolog()` to capture chain execution and nested operations. 

## **48. Enable tracing**

```python
import mlflow

mlflow.set_tracking_uri("databricks")
mlflow.set_experiment(
    "/Shared/banking-rag-development"
)
mlflow.langchain.autolog()
```

This assumes the experiment exists or can be created and the execution identity has appropriate access.

For production, review what content is recorded in traces and configure the permitted trace destination.

### **Supported operations**

MLflow's LangChain integration documents tracing for:

- `invoke`
- `batch`
- `stream`
- `ainvoke`
- `abatch`
- `astream`

It can capture chain components and their nested activity. 

## **49. Inspect the chain execution**

A trace may conceptually show:

**RAG request**

End-to-end execution

**RunnablePassthrough.assign**

Preserve request and add documents

**RunnableLambda: retrieval**

Query AI Search

**RunnableLambda: evidence**

Deduplicate and format passages

**RunnableParallel**

Prepare question and context fields

**ChatPromptTemplate**

Render messages

**ChatDatabricks**

Invoke foundation model

**StrOutputParser**

Extract response text

**Pydantic validation**

Check output structure

**Citation resolution**

Match evidence IDs to source records

### **What tracing can reveal**

An engineer can inspect the timing and output structure of different steps.

For example:

- Did the retriever return five passages or none?
- Did the prompt contain the expected context?
- Did the model output malformed JSON?
- Which step raised the exception?
- Did a retry occur?

### **What tracing does not prove**

A successful trace does not prove the final policy answer is factually correct.

Tracing records execution behavior.

Evaluation assesses quality.

These are complementary tools.

## **50. Sensitive banking data in traces**

A chain may carry information such as:

- Customer identifiers.
- Internal policy passages.
- Confidential procedures.
- Search queries containing sensitive details.
- Model outputs.

Automatic tracing can record inputs and outputs.

That creates a data-governance responsibility.

For production:

- Restrict access to trace records.
- Use supported trace redaction or omission mechanisms.
- Apply retention requirements.
- Avoid collecting unnecessary sensitive fields.
- Review where trace data is stored.
- Test redaction before processing sensitive workloads.

Databricks provides documentation for governing and redacting MLflow traces in Unity Catalog. 

A trace system should not become an alternative path around document access controls.

# **Part XI — Architectural Trade-offs**

## **51. Direct Python versus LCEL**

Both are valid ways to build deterministic RAG.

| Dimension                  | Direct Python               | LangChain / LCEL                  |
| -------------------------- | --------------------------- | --------------------------------- |
| Basic linear workflow      | Straightforward             | Straightforward                   |
| Dependencies               | Fewer                       | Additional framework packages     |
| Explicit control           | High                        | High with appropriate composition |
| Reusable common interfaces | Developer-defined           | Built-in Runnable interfaces      |
| Parallel operations        | Manual concurrency          | `RunnableParallel`                |
| Streaming                  | SDK-specific handling       | Standard Runnable interfaces      |
| Batch execution            | Explicit loops/executors    | `.batch()` and `.abatch()`        |
| Tracing                    | Manual/integration-specific | Framework integration with MLflow |
| Input/output debugging     | Ordinary Python             | Runnable and trace introspection  |
| Framework learning curve   | Lower                       | Moderate                          |

For our banking assistant, LCEL is beneficial when we want consistent retriever, prompt, model and parser interfaces.

But wrapping every one-line transformation in a Runnable is not necessarily an improvement.

### **Engineering recommendation**

Use LangChain for its meaningful abstractions:

- Prompt templates.
- Chat models.
- Reusable retrievers.
- Composable dataflow.
- Streaming and async execution.
- Tracing integration.

Keep important security, validation and business-policy boundaries explicit.

## **52. LCEL versus LangGraph**

LCEL is particularly suitable for deterministic compositions.

LangGraph is designed for workflows that need explicit state transitions and more complex orchestration.

| Requirement                    | LCEL                              | LangGraph                   |
| ------------------------------ | --------------------------------- | --------------------------- |
| Retrieve → Prompt → Model      | Strong fit                        | Possible, often unnecessary |
| Reusable sequential transforms | Strong fit                        | Supported                   |
| Independent parallel branches  | `RunnableParallel`                | Supported through graph     |
| Conditional workflow           | Possible with branching Runnables | Natural fit                 |
| Cyclic execution               | Less natural                      | Strong fit                  |
| Durable execution and recovery | Requires additional design        | Purpose-built support       |
| Human approval checkpoints     | Requires additional workflow      | Strong fit                  |
| Long-running stateful agent    | Less suitable alone               | Strong fit                  |

### **Banking examples**

**Policy Q&A:** Deterministic LCEL chain.

**Multi-step mortgage review with conditional document requests:** Potential LangGraph workflow.

**Exception process requiring human approval and later continuation:** Stronger case for stateful orchestration.

### **Important distinction**

LangGraph does not automatically make a system more accurate, secure or compliant.

Those properties still depend on the application's design and controls.

## **53. When not to use an agent**

Consider the question:

> What income documents are required under the current mortgage policy?

We already know the workflow:

1. Retrieve the relevant policy.
2. Construct grounded context.
3. Generate and validate the answer.

There is no need for the model to decide among arbitrary tools or dynamically plan a series of actions.

A deterministic RAG chain is easier to reason about, test and constrain.

An agent becomes more appropriate when the application needs to decide which tools to use, discover additional information, or coordinate conditional operations.

Even then, agent actions require authorization and bounded tool permissions.

## **54. Comparison of three implementation levels**

**Level 1 — Direct Python**

Explicit functions for retrieval, context assembly, model inference and validation.

Best for simple pipelines and maximum implementation transparency.

**Level 2 — LangChain LCEL**

Reusable Runnables, prompt templates, chat models, output parsers and standardized execution interfaces.

Best for composable deterministic workflows.

**Level 3 — LangGraph / stateful orchestration**

Explicit state, conditional branching, loops, persistence and human-in-the-loop execution.

Best for complex or long-running workflows that require these capabilities.

The selection should be driven by real workflow requirements rather than framework popularity.

# **Part XII — Production Banking Considerations**

## **55. Recommended component boundaries**

A production-oriented banking RAG application should define ownership of every critical operation.

| Component          | Responsibility                                        |
| ------------------ | ----------------------------------------------------- |
| Authentication     | Establish verified user identity                      |
| Authorization      | Determine permitted source scope                      |
| Input validator    | Enforce request schema                                |
| Retriever          | Query permitted AI Search resources                   |
| Evidence selector  | Deduplicate, validate and budget context              |
| Prompt template    | Define model instructions and supplied context        |
| Chat model         | Generate response                                     |
| Output parser      | Convert model response into structured data           |
| Citation validator | Resolve source references and verify support          |
| MLflow tracing     | Record operational execution safely                   |
| Evaluator          | Measure retrieval, grounding, correctness and latency |

LCEL composes the execution steps.

It does not replace the trusted infrastructure responsibilities around them.

## **56. Production-hardening requirements**

Before deploying the teaching implementation, address these gaps.

| Area                  | Necessary improvement                                     |
| --------------------- | --------------------------------------------------------- |
| Authorization         | Resolve user permissions through trusted identity systems |
| Token budget          | Use a compatible tokenizer, not a character approximation |
| Retrieval eligibility | Enforce applicable policy versions and effective dates    |
| Evidence selection    | Cover all required facts, not just top-ranked passages    |
| Structured output     | Use supported constrained generation where appropriate    |
| Citation validation   | Verify claim-to-evidence support                          |
| Model settings        | Check endpoint-specific parameter compatibility           |
| Reliability           | Bounded retries, deadlines and cancellation               |
| Observability         | Trace useful metadata with sensitive-data controls        |
| Evaluation            | Curated banking questions and regression tests            |
| Configuration         | Pin prompts, model endpoints and package versions         |
| Operations            | Index freshness checks, rollback and incident handling    |

### **Why citations need special attention**

A model can cite an existing passage that is unrelated to its claim.

For example:

> All mortgage applications require exception approval. [E2]

If E2 only describes approvals for specific exceptional cases, the citation exists but does not support the universal statement.

The application needs claim-level groundedness evaluation to detect such errors.

A structured parser alone cannot solve this semantic problem.

# **Part XIII — Certification Exam Reasoning**

## **57. Key exam concepts**

The Databricks certification expects you to understand the relationships between LangChain components and the application requirements they serve.

| Scenario                                  | Architectural reasoning                              |
| ----------------------------------------- | ---------------------------------------------------- |
| Need a reusable component interface       | Runnable                                             |
| Need sequential execution                 | `RunnableSequence` / `\\|`                           |
| Need original input preserved             | `RunnablePassthrough`                                |
| Need independent branches                 | `RunnableParallel`                                   |
| Need to add computed dictionary fields    | `RunnablePassthrough.assign`                         |
| Need to wrap Python logic                 | `RunnableLambda`                                     |
| Need prompt variables and messages        | `ChatPromptTemplate`                                 |
| Need to retrieve policy documents         | Retriever or AI Search integration                   |
| Need to call a Databricks chat model      | `ChatDatabricks`                                     |
| Need plain text from `AIMessage`          | `StrOutputParser`                                    |
| Need validated structured data            | JSON/Pydantic parsing or supported structured output |
| Need incremental model output             | `.stream()` / `.astream()`                           |
| Need async execution                      | `.ainvoke()` / `.abatch()`                           |
| Need execution tracing                    | `mlflow.langchain.autolog()`                         |
| Need conditional long-running state       | Evaluate LangGraph                                   |
| Need mandatory document-level permissions | Trusted authorization outside model reasoning        |

### **Exam trap A — **`RunnablePassthrough`** performs retrieval**

Incorrect. It forwards input, or helps preserve and enrich dictionaries.

Retrieval is performed by a retriever or a wrapped retrieval function.

### **Exam trap B — **`RunnableParallel`** means every operation should be concurrent**

Incorrect. Only independent operations should run concurrently.

Dependent steps require sequencing.

### **Exam trap C — LCEL automatically handles every type mismatch**

Incorrect. A list of `Document` objects may need formatting before it can become prompt context.

### **Exam trap D — An output parser guarantees factual correctness**

Incorrect. It parses the response into a required form.

The content may still be wrong.

### **Exam trap E — Streaming makes the final answer trustworthy sooner**

Incorrect. Streaming exposes provisional output before full validation.

### **Exam trap F — Async always makes a single request faster**

Incorrect. Async is primarily useful for concurrency and efficient waiting.

### **Exam trap G — A retriever tool is the same as a deterministic retriever**

Not necessarily.

A tool may be made available for an agent to invoke.

A deterministic retriever can be executed directly as a fixed application step.

### **Exam trap H — LangChain automatically enforces Unity Catalog document authorization**

Incorrect.

Integrations can use configured credentials and resources, but business-level access constraints still require an explicit, correct security design.

### **Exam trap I — Tracing and evaluation are equivalent**

Incorrect.

Tracing explains what the system did.

Evaluation measures whether it did the right thing.

### **Exam trap J — LangGraph is always preferable to LCEL**

Incorrect.

A simple deterministic RAG chain usually does not need stateful orchestration.

## **58. The mental model to retain**

**Input**

Question + trusted application scope

**Runnable preparation**

Validate and retrieve relevant documents

**Runnable context assembly**

Preserve source references and prompt variables

**Prompt → ChatDatabricks → Parser**

Model generation and structured conversion

**Business validation**

Citations · Groundedness · Correct handling

**Grounded banking answer or controlled abstention**

**Across every stage: MLflow traces and security controls**

The essential value of LCEL is **composability**.

It lets developers describe a pipeline in reusable transformations while using consistent execution interfaces.

Its value is not that the pipe operator is shorter than ordinary Python.

Its value is that execution, integration, batching, streaming and tracing can follow common contracts.

## **59. Official references**

[LangChain Core — Runnable Interfaces](https://reference.langchain.com/python/langchain-core?utm_source=chatgpt.com)Runnable, RunnableSequence, RunnableParallel, RunnablePassthrough and output parsers

[Databricks — Query Chat Models](https://docs.databricks.com/aws/en/machine-learning/model-serving/query-chat-models?utm_source=chatgpt.com)ChatDatabricks model-service integration

[Databricks — Connect Agents to Unstructured Data](https://docs.databricks.com/aws/en/agents/custom-agents/unstructured-retrieval-tools?utm_source=chatgpt.com)Databricks AI Search retrieval tools and LangChain integration

[Databricks AI Search — Query Indexes](https://docs.databricks.com/aws/en/ai-search/query-ai-search?utm_source=chatgpt.com)Python SDK results, hybrid retrieval and metadata filters

[MLflow Tracing for LangChain](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/integrations/langchain?utm_source=chatgpt.com)Autologging, nested spans, sync/async invocation and streaming

[Govern and Redact MLflow Traces](https://docs.databricks.com/aws/en/mlflow3/genai/tracing/govern-redact?utm_source=chatgpt.com)Trace privacy, source redaction and Unity Catalog governance

## **60. Lesson 3.2 — Key takeaways**

1. **LangChain provides reusable interfaces for LLM application components.**
2. **LCEL composes Runnables using sequential and parallel execution.**
3. `RunnablePassthrough`** preserves inputs; **`.assign()`** enriches dictionaries.**
4. `RunnableParallel`** routes the same input to independent branches.**
5. `RunnableLambda`** adapts custom Python functions.**
6. `ChatPromptTemplate`** separates prompt structure from variable content.**
7. `Document`** objects retain source text and retrieval metadata.**
8. `ChatDatabricks`** integrates supported Databricks model services with LangChain.**
9. **Output parsing validates structure, not factual correctness.**
10. **Streaming, async execution, batch processing and retries are execution capabilities with different purposes.**
11. **MLflow tracing exposes component-level behavior, subject to sensitive-data governance.**
12. **Use LCEL for deterministic compositions and LangGraph when explicit stateful orchestration is justified.**
