---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Retrieval Agents and Lakebase Search on Databricks

## 1. Introduction

### 1.1 Why Retrieval Agents?

Large Language Models (LLMs) are powerful, but they have hard limits. 

- Knowledge Curtoffs:
    The model does not know anything beyond its training data, which is typically up to a certain date. This means that any information or events that occurred after that date are not known to the model.
- Hallucinations:
    LLMs can generate information that is not accurate or true. This can lead to the model providing incorrect answers or making up facts. The model give plausible-sounding responses, but they may not be based on real information.
- Misising Private Context: 
    LLMs do not have access to private or proprietary information unless it has been explicitly provided to them. This means that they cannot answer questions about specific internal documents, databases, or other confidential information.

Retrieval Augmented Generation (RAG) addresses these limits by injecting relevant external data into the model's context at query time. Instead of relying on frozen training data, a RAG system retrieves relevant documents, augments the prompt with them, and lets the model generate a grounded response.

A retrieval agent is a concrete implementation of this pattern that handles query routing, retrieval orchestration, and context assembly within a real system.

![alt text](assets/01-retrieval-agents-and-lakebase-search-on-databricks/image.png)

### 1.2 The Common Retrieval Pipeline

Regardless of the framework or product you choose, every RAG system follows the same four-stage workflow.

![alt text](assets/01-retrieval-agents-and-lakebase-search-on-databricks/image-1.png)

Every RAG system — whether managed or custom — flows through four stages: two offline (preparing the index) and two online (handling the request), with a feedback loop that improves quality over time.

Indexing: Ingest source documents, parse, chunk, embed, and index them into a searchable store (plus normalize metadata).
Retrieval: Receive the user query, plan retrieval by selecting sources and crafting sub-queries, then search and rank results from one or more indexes.
Generation: Use an LLM to generate a grounded answer from the retrieved context, including source citations back to the original documents.
Feedback loop: Use tracing, evaluation (LLM judges, human review), and user feedback to continuously refine both retrieval behavior and answer quality.

## 2. AI Engineering

### From Prompt Engineering to Context Engineering to Harness Engineering

Prompt engineering focuses on crafting the instruction text sent to a model. It involves choosing the right words, formatting, and examples. It's tactical and operates at the level of a single query.

Context engineering is broader. It's the art and science of designing the entire information environment a model receives at inference time: not just the question, but all the supporting data, instructions, history, and constraints that shape the model's decision. It answers one question: "What does the model see?"

Harness engineering is broader still. It's the entire scaffolding around the model — the runtime loop that executes each conversation turn, the source of truth codified in-repo, the deterministic guardrails, and the workflow automation that make an agent reliable in production. It answers a different question: "How does the system around the model operate?" Context engineering is one component of it — the Foundry framing calls this "Context Engineering++": context engineering plus workflow engineering, spec-driven development, and deterministic enforcement of invariants.

Think of it this way: prompt engineering is writing a good question on an exam. Context engineering is designing the entire exam room — the reference materials on the desk, the instructions on the board, the rules about what's allowed. Harness engineering is running the whole institution around it — writing the rules, invigilating, grading, and re-running the exam reliably every term. Context engineering makes the agent smart; harness engineering makes the agent reliable and repeatable.


![alt text](assets/01-retrieval-agents-and-lakebase-search-on-databricks/image-2.png)

## 3. Retrieval Approaches on Databricks

Databricks offers a spectrum of retrieval approaches — from fully managed to fully custom. Genie Agents are the recommended managed path for RAG; Knowledge Assistants remain available but are a legacy option. The code-first path gives you complete control.

Genie Agents are the go-forward declarative option: you declare what you want retrieved, and the system optimizes how.

Knowledge Assistants offer additional customization (bring your own AI Search index) but are a legacy path — Genie Agents are recommended for new projects.

Custom agents are code-first: you own the retrieval logic end to end.

![alt text](assets/01-retrieval-agents-and-lakebase-search-on-databricks/image-3.png)

### 3.1 Genie Agents: Attach a Volume, Get Search

A Genie Agent is the fastest managed path for retrieval on Databricks. In the simplest case, you attach a Unity Catalog volume containing your documents and Databricks handles the rest. But the more complete picture is that a Genie Agent sits on top of Unity Catalog governed data: structured data works in both Chat and Agent mode, while unstructured volume files are available in Agent mode.

![](assets/01-retrieval-agents-and-lakebase-search-on-databricks/image-4.png)

### 3.2 Knowledge Source Types

| Source Type | Description | Best For |
|---|---|---|
| **Files in UC Volume** | Point to a Unity Catalog Volume containing files like `txt`, `pdf`, `md`, `ppt/pptx`, or `doc/docx` files. KA parses, chunks, embeds, and indexes them for you. Files >50 MB are automatically skipped. | Document collections that change over time (policies, manuals, specs) |
| **AI Search Index** | Attach a pre-built AI Search index (using embedding models like `databricks-gte-large-en`). You own the parsing/chunking/indexing pipeline. | Custom RAG pipelines where you already manage the index and schema |
| **Files in UC Table / File Table** | Use a UC table (e.g. **streaming table** or have **Change Data Feed enabled**) with a `content` column (BINARY/STRING) storing file contents plus a `_metadata` / `metadata` struct with file path/name/size/mod time. | Documents ingested via connectors (SharePoint, Google Drive, Jira, Confluence) that land as file tables |


### 3.3 Declarative vs. Code-First

| | Declarative (Genie Agent) | Code-First (Custom Agents) |
|---|---|---|
| **Approach** | Declare what you want; the system learns and optimizes how | Write retrieval logic, prompts, tools, and orchestration yourself |
| **Setup time** | Minutes | Hours to days |
| **Customizability** | Configuration- and feedback-driven | Essentially unlimited |
| **Optimization** | Automatic via feedback loops and platform research upgrades | Manual tuning and experimentation |
| **Best for** | High-quality Q&A over docs, fast prototyping | Novel architectures, complex multi-step / tool-heavy workflows |


This course focuses on the declarative path. We’ll explore the components that understand the retrieval building blocks (document parsing, chunking, and AI Search), then bring them together using Genie Agents as the recommended managed approach.
