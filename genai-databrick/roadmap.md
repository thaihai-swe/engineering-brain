# **Databricks Certified Generative AI Engineer Associate**

2026 Deep-Dive Certification Curriculum

This curriculum is designed to build both **exam readiness and practical production engineering skills**, using the six domains of the official 2026 Databricks Generative AI Engineer Associate exam.

We will study each topic from first principles, connect it to Databricks architecture and services, examine realistic engineering scenarios, and explain how to make the correct technical decisions.

The curriculum follows three principles:

- **Deep Dive:** Understand how and why technologies work, not just memorize definitions.
- **Practical Engineering:** Learn to design, implement, evaluate, deploy, and govern real Generative AI systems.
- **Exam Alignment:** Connect technical decisions to the types of scenarios tested by the certification, without unsolicited knowledge checks.

## **Curriculum structure**

Learning path

6 domains

**Foundation: Databricks Generative AI architecture**

**Data Preparation & Retrieval**

**Application Design & Development**

**Assembly & Deployment**

**Evaluation & Monitoring**

**Governance & Security**

The six domains will be taught as a connected engineering lifecycle rather than six isolated sets of definitions.

## **Official exam domain coverage**

The official certification page confirms these six weighted domains.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Databricks+1



| Domain                                 | Weight   | Curriculum lessons |
| -------------------------------------- | -------- | ------------------ |
| 1. Design Applications                 | 14%      | 7                  |
| 2. Data Preparation                    | 14%      | 8                  |
| 3. Application Development             | 30%      | 12                 |
| 4. Assembling & Deploying Applications | 22%      | 15                 |
| 5. Governance                          | 8%       | 4                  |
| 6. Evaluation & Monitoring             | 12%      | 9                  |
| **Total**                              | **100%** | **55**             |

The 55-lesson structure is my proposed teaching breakdown, not an official Databricks lesson count.

## **Foundation — Databricks Generative AI ecosystem**

Before the six domains, we will establish a common architectural foundation.

[Simplifying GenAI Architecture with Databricks Mosaic AI Gateway](https://images.openai.com/static-rsc-4/pIWXHt_MOEMFW9rTAIuRkTQzv8o4B32HWukFHryD4Tq6obK4MQIKXkuDAIfE--T29pIGcYx_GMYT-nK9KXUrvVAXYLVrjlhXLZeE10k7F5IxoJaTsMBSktWxOmk4eVdX6u0Z4rXl-dZI18iECZ4qtG9SRFM4DEZ5L2kgxJSZuyM?purpose=inline)

**F0.1 — Databricks Intelligence Platform**

Understand the relationship between Databricks workspaces, compute, Delta Lake, Unity Catalog, MLflow, and Mosaic AI capabilities.

**F0.2 — Generative AI fundamentals**

Learn tokens, transformers, context windows, inference, embeddings, vector similarity, prompting, and retrieval-augmented generation.

**F0.3 — The production GenAI lifecycle**

Follow a solution from business requirements through ingestion, retrieval, model inference, deployment, evaluation, monitoring, and governance.

**F0.4 — Python and SQL essentials**

Cover the Python patterns used for model calls, chains, tools, MLflow logging, and data manipulation. SQL will support Delta tables and batch inference.

### **Reference project used throughout**

We will build a conceptual **Enterprise Banking Knowledge Assistant** that answers questions about internal policy documents, supports citation-backed answers, retrieves structured information when authorized, and can escalate requests to a human.

This is a hypothetical teaching project using synthetic data, not a real banking system.

## **Domain 1 — Design Applications**

Official exam weight

## **14%**

**Goal:** Translate a business problem into a technically appropriate GenAI application architecture.

1.1

**Translate business goals into AI pipeline specifications**

Define user personas, inputs, outputs, constraints, acceptance criteria, and failure behavior. Distinguish functional requirements from quality attributes.

1.2

**Select the correct model task**

Compare summarization, classification, extraction, question answering, text generation, and traditional NLP tasks such as named entity recognition.

1.3

**Structured prompt design**

Use system instructions, context, examples, delimiters, and JSON schemas to produce predictable outputs. Understand why prompting alone does not guarantee schema validity.

1.4

**Select chain components**

Study retrievers, prompt templates, LLMs, parsers, routers, tool interfaces, and memory components. Understand data dependencies and execution order.

1.5

**Multi-stage reasoning and tool ordering**

Define when a model should retrieve evidence, call a function, inspect results, and generate an answer. Distinguish deterministic workflows from agent-controlled decisions.

1.6

**Agent Bricks architecture**

Compare Knowledge Assistant, Information Extraction, and Multiagent Supervisor. Learn when a managed agent solution is preferable to custom orchestration.

1.7

**Architecture trade-offs**

Compare simple prompting, RAG, tool-calling agents, and multi-agent systems using reliability, latency, security, complexity, and cost.

### **Practical example: Selecting an architecture**

A bank wants to answer employee questions using internal policy documents.

A suitable starting design is:

Employee question

Retrieve authorized policy passages

LLM generates grounded answer

Answer + source citations

Why RAG rather than fine-tuning?

RAG retrieves current documents at inference time and supports source attribution. Fine-tuning is more appropriate for changing model behavior or learning specialized patterns, and is not a substitute for retrieving frequently updated facts.

**Domain outcome:** You can select and justify an appropriate GenAI architecture for a business scenario.

## **Domain 2 — Data Preparation**

Official exam weight

## **14%**

**Goal:** Convert unstructured enterprise information into clean, searchable, governed knowledge.

2.1

**Source identification**

Select the right source documents, versions, metadata, and authorization boundaries for the application's information needs.

2.2

**Document parsing and extraction**

Compare pypdf, PyMuPDF, BeautifulSoup, OCR, and document-processing pipelines. Understand text, tables, layout, and scanned PDF limitations.

2.3

**Content cleaning**

Remove navigation noise, repeated headers, irrelevant boilerplate, and corrupted text without discarding important context.

2.4

**Chunking strategies**

Study fixed-size, recursive, semantic, heading-aware, parent-child, and overlapping chunks. Evaluate context preservation against retrieval precision.

2.5

**Embeddings and vector representation**

Understand semantic embeddings, dimensionality, cosine similarity, model context limits, and consistent query/document embedding spaces.

2.6

**Delta Lake and Unity Catalog preparation**

Create chunk records with stable identifiers, source metadata, access attributes, and content. Understand managed tables and synchronization.

2.7

**Retrieval evaluation**

Learn Precision\@K, Recall\@K, MRR, nDCG, and the difference between relevant document retrieval and correct answer generation.

2.8

**Re-ranking and retrieval improvement**

Compare vector, keyword, hybrid, metadata-filtered, and reranked retrieval. Diagnose whether failures originate in parsing, chunking, or ranking.

### **Practical example: Chunking a banking policy**

Suppose a 30-page document contains separate sections on loan eligibility, income verification, exceptions, and approval authority.

A naive approach divides the entire text into arbitrary 500-character blocks. This can split a rule from its exception or separate a table heading from its values.

A better approach uses section-aware chunking:

```
chunks = [    {        "chunk_id": "policy-001",        "section": "Loan Eligibility",        "text": "Applicants must meet the stated income criteria...",        "source": "loan_policy_v3.pdf",        "version": 3    },    {        "chunk_id": "policy-002",        "section": "Exceptions",        "text": "Exceptions require additional approval...",        "source": "loan_policy_v3.pdf",        "version": 3    }]
```

Each chunk carries enough metadata to support filtering, citations, updates, and auditability.

A more sophisticated design might retrieve small passages for precision but provide their parent sections to the LLM for context.

**Domain outcome:** You can build and evaluate a reliable data-to-retrieval pipeline.

## **Domain 3 — Application Development**

Official exam weight

## **30%**

**Goal:** Implement LLM applications and agents that use models, retrieval, prompts, and tools reliably.

This is the highest-weighted exam domain.

3.1

**Application frameworks**

Compare direct model API calls, LangChain, LangGraph, and Databricks agent tooling. Learn when abstraction helps and when it adds unnecessary complexity.

3.2

**Prompt templates and augmentation**

Compose system instructions, user input, retrieved passages, and conversation state. Study field-aware, term-aware, and intent-aware prompt construction.

3.3

**Controlling model behavior**

Use few-shot examples, structured output, tool constraints, and deterministic validation. Analyze hallucinations, incomplete answers, and instruction conflicts.

3.4

**Response quality and safety**

Identify unsupported claims, irrelevant answers, citation errors, harmful content, and unauthorized information disclosure.

3.5

**Application-level guardrails**

Implement input validation, prompt-injection defenses, output filtering, PII handling, and human escalation. Understand defense in depth.

3.6

**LLM selection**

Compare reasoning capability, task fit, context length, throughput, latency, pricing, and deployment constraints.

3.7

**Embedding model selection**

Evaluate embedding context length, semantic quality, dimensionality, language coverage, cost, and compatibility with indexing.

3.8

**Model cards and experimental evidence**

Use model metadata, benchmark results, licenses, and task-specific evaluations rather than selecting models by reputation alone.

3.9

**Iterative retrieval optimization**

Tune chunk sizes, overlap, filters, search type, and top-K using measured retrieval and answer-quality outcomes.

3.10

**MLflow and Agent Framework**

Learn agent interfaces, tool integration, trace instrumentation, model packaging, and the lifecycle of an MLflow-tracked agent.

3.11

**Multi-agent systems and Genie**

Study supervisor routing, specialized agents, governed structured-data querying, conversational APIs, and cross-agent handoffs.

3.12

**Evaluation versus monitoring**

Distinguish development-time experiments from production observations and continuous quality improvement.

### **Practical example: Building a RAG chain**

The core runtime process can be expressed as:

```
def answer_question(question, retriever, llm):    documents = retriever.search(question)    context = "\n\n".join(        doc.page_content for doc in documents    )    prompt = f"""    Answer using only the provided context.    If the answer is not supported, say so.    Context:    {context}    Question:    {question}    """    return llm.invoke(prompt)
```

This is framework-neutral pseudocode; actual retriever and model interfaces vary.

In the deep dive, we will evolve it into a production-oriented agent with authorization-aware retrieval, structured outputs, source references, trace collection, error handling, and evaluation.

We will also distinguish **an LLM chain** (a defined sequence of operations) from **an agent** (a system that can select actions based on state and tool results).

**Domain outcome:** You can reason about and implement RAG applications, tool-using agents, and multi-agent systems.

## **Domain 4 — Assembling and Deploying Applications**

Official exam weight

## **22%**

**Goal:** Package, deploy, integrate, secure, and operate Databricks GenAI applications.

4.1

**RAG application packaging**

Identify application dependencies, retrieval configuration, model endpoints, input/output signatures, and MLflow packaging requirements.

4.2

**Implementing application chains**

Build simple and compound inference pipelines with preprocessing, model calls, and postprocessing.

4.3

**MLflow PyFunc**

Understand custom Python models, predict interfaces, serialization, environment dependencies, and serving considerations.

4.4

**Model registration in Unity Catalog**

Track versions, register models, understand aliases, and separate model artifacts from environment-specific configuration.

4.5

**Databricks Vector Search fundamentals**

Study endpoints, indexes, primary keys, embedding computation, synchronization, and search APIs.

4.6

**Creating and querying indexes**

Compare Delta Sync and Direct Vector Access patterns, query filters, similarity retrieval, and operational considerations.

4.7

**Vector Search sizing**

Compare standard and storage-optimized endpoint approaches, including capacity, synchronization, cost, and workload fit.

4.8

**Foundation Model APIs and Model Serving**

Compare serving models and deployment options, pay-per-token and provisioned throughput, endpoint invocation, and scaling.

4.9

**Resource access from serving endpoints**

Understand service identities, permissions, secrets, and on-behalf-of-user authorization. Avoid relying on unrestricted application credentials.

4.10

**Batch inference**

Use SQL ai_query() for large-scale inference and distinguish batch processing from interactive serving.

4.11

**Persistent agent memory**

Separate conversation history, short-term state, long-term memory, and structured persistence. Consider isolation and retention.

4.12

**Model Context Protocol**

Compare managed, external, and custom MCP servers, tool discovery, permissions, authentication, and trust boundaries.

4.13

**Prompt lifecycle management**

Version prompts, track evaluation results, manage aliases, and promote changes between environments.

4.14

**CI/CD and deployment lifecycle**

Test code, prompts, retrieval dependencies, permissions, and configuration before production promotion. Plan rollback.

4.15

**Application interfaces**

Expose agents through Databricks Apps and integrations such as Slack or Microsoft Teams, considering identity and user experience.

### **Practical example: Deployment architecture**

**Databricks App / Client**

User interface and authentication

**Agent Serving Endpoint**

Inference and orchestration

Vector Search

Retrieved evidence

Model Serving

LLM inference

MCP / Tools

Authorized actions

State Store

Persistent context

Cross-cutting services

Unity Catalog · MLflow · Governance · Monitoring

This conceptual architecture demonstrates why deployment is not simply creating a model endpoint. A working system also requires data access, identity propagation, dependency configuration, observability, and operational controls.

**Domain outcome:** You can explain how to assemble and deploy a secure, maintainable GenAI application on Databricks.

## **Domain 5 — Governance**

Official exam weight

## **8%**

**Goal:** Protect sensitive data, enforce access rules, and reduce legal and operational risk.

5.1

**Data masking and privacy**

Understand PII identification, static versus dynamic masking, redaction, and data minimization across ingestion, retrieval, prompts, traces, and responses.

5.2

**Prompt injection and malicious input**

Distinguish trusted instructions from untrusted retrieved content. Study instruction hierarchy, tool restrictions, output validation, and exfiltration prevention.

5.3

**Legal and licensing requirements**

Evaluate data usage rights, model licensing, attribution, commercial restrictions, privacy obligations, and third-party provider considerations.

5.4

**Problematic source content**

Detect sensitive, toxic, incorrect, or inappropriate material in the corpus. Compare filtering, quarantining, redaction, and human review.

### **Practical example: Unauthorized data access**

An employee asks an assistant to summarize a confidential credit assessment belonging to another customer.

A secure design should enforce authorization **before** retrieving sensitive passages, rather than relying on a prompt such as "do not reveal confidential information."

The distinction matters:

- **Authorization** determines which resources may be accessed.
- **Masking** limits exposure of sensitive fields.
- **Guardrails** reduce unsafe model inputs and outputs.
- **Audit logging** supports accountability.

A prompt cannot replace an access-control mechanism.

**Domain outcome:** You can identify governance risks and choose appropriate controls throughout the application lifecycle.

## **Domain 6 — Evaluation and Monitoring**

Official exam weight

## **12%**

**Goal:** Measure system quality, identify failures, monitor production behavior, and improve performance and cost.

6.1

**Model and system evaluation metrics**

Study accuracy, task success, relevance, faithfulness, latency, throughput, token usage, and cost. Learn which metric answers which question.

6.2

**LLM judges and ground truth**

Distinguish reference-free evaluation from evaluation requiring expected answers or labels. Understand judge bias and calibration.

6.3

**Custom MLflow scorers**

Create application-specific quality checks for citation correctness, business rules, structured output, and agent tool behavior.

6.4

**MLflow tracing and agent evaluation**

Analyze prompts, retrieved documents, model calls, tool executions, timing, errors, and outputs across complete agent traces.

6.5

**Subject-matter expert feedback**

Collect expert judgments, resolve disagreements, build representative evaluation datasets, and turn feedback into regression criteria.

6.6

**Production monitoring strategy**

Select signals for quality degradation, latency, failures, safety events, retrieval problems, and resource consumption.

6.7

**Inference tables and Agent Monitoring**

Understand production request/response logging, trace-based analysis, privacy constraints, and monitoring workflows.

6.8

**AI Gateway observability and controls**

Study inference tables, usage tables, rate limiting, and centralized inference governance.

6.9

**Cost and performance optimization**

Reduce unnecessary tokens, improve retrieval efficiency, choose appropriate models, manage concurrency, and evaluate cost-quality trade-offs.

### **Practical example: Diagnosing RAG quality**

Suppose an assistant provides an incorrect answer to a policy question.

We should not immediately change the LLM.

First, determine where the failure occurred:

| Observed problem                             | Likely investigation                             |
| -------------------------------------------- | ------------------------------------------------ |
| Correct document not retrieved               | Indexing, chunking, embeddings, filters, ranking |
| Correct document retrieved, answer wrong     | Prompt, model reasoning, context handling        |
| Answer correct but citation wrong            | Source mapping and citation generation           |
| Quality acceptable but latency high          | Model serving, retrieval calls, tool overhead    |
| Quality and latency acceptable but cost high | Token budgets, model routing, context size       |

This illustrates an important engineering principle: **evaluate the components and the end-to-end system separately**.

**Domain outcome:** You can design evaluation datasets, interpret traces, monitor production applications, and prioritize improvements using evidence.

## **Integrated hands-on capstone**

After completing all six domains, we will bring the concepts together into a single production-oriented design.

**Enterprise Banking Knowledge Assistant**

RAG + AI Agents + Databricks + MLflow

Engineering deliverables

1. Define application requirements, expected behavior, and architecture.
2. Ingest, parse, clean, and chunk synthetic policy documents.
3. Prepare Delta tables and create a searchable vector index.
4. Implement citation-aware RAG and an agent with controlled tool access.
5. Package and deploy the application using supported Databricks services.
6. Apply Unity Catalog governance and application guardrails.
7. Evaluate retrieval, answer quality, tool usage, latency, and cost with MLflow.
8. Define production monitoring and CI/CD promotion procedures.

## **Recommended learning schedule**

For a comprehensive deep dive, I recommend **8 weeks**, assuming roughly 8–12 hours of study per week. This is a planning estimate, not an official Databricks requirement.

| Week | Study focus                       |
| ---- | --------------------------------- |
| 1    | Foundations + Domain 1            |
| 2    | Domain 2: Data Preparation        |
| 3–4  | Domain 3: Application Development |
| 5–6  | Domain 4: Assembly and Deployment |
| 7    | Domain 5 + Domain 6               |
| 8    | Capstone integration and revision |

## **How each lesson will be taught**

Each lesson will follow a consistent Deep Dive format:

1. **Learning objectives:** What the official exam expects you to understand.
2. **First principles:** Fundamental concepts, terminology, and mechanisms.
3. **Technical architecture:** Components, data flows, and system behavior.
4. **Databricks implementation:** Relevant services, APIs, and Python/SQL examples.
5. **Practical scenario:** A realistic engineering problem with a worked solution.
6. **Trade-off analysis:** When to choose one approach over another.
7. **Exam reasoning:** Common scenario patterns, distinctions, and pitfalls.
8. **Key takeaways:** Essential principles to retain.

There will be **no unsolicited quizzes, knowledge checks, or mock exam questions**. Practical exercises will be explained with worked examples, and you can request exam practice separately.

## **Official references**

The primary sources for the curriculum are the [Databricks certification page](https://www.databricks.com/learn/certification/genai-engineer-associate?utm_source=chatgpt.com) and the [official March 2026 exam guide](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com). The 2026 guide has also been reported as reissued in August with the same six-domain structure.&#x20;

