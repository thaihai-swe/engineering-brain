# **Foundation F0.1 — Databricks Intelligence Platform**

Databricks Certified Generative AI Engineer Associate · 2026 Deep Dive

Foundation

Architecture

All six domains

Suggested study time: 90–120 minutes

## **1. Learning objectives**

By the end of F0.1, you should understand:

1. Why Databricks exists and what problems the platform solves.
2. How data lakes, data warehouses, and lakehouses differ.
3. How the Databricks account, workspace, control plane, compute plane, and cloud storage fit together.
4. What Delta Lake, Apache Spark, and Unity Catalog actually do.
5. How MLflow, AI Search (formerly Vector Search), Model Serving, and other AI services work together.
6. How to design a production-oriented RAG application on Databricks.
7. How to reason about architectural trade-offs and choose appropriate services in certification scenarios.

**Exam relevance:** This is a foundation lesson rather than a separately scored exam domain. The official March 18, 2026 exam guide explicitly covers AI retrieval, Model Serving, MLflow, Unity Catalog, deployment, governance, and evaluation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.databricks.com\&sz=32)

Mar26+1



## **2. First principles — Why does Databricks exist?**

Imagine a financial institution operating several independent systems:

- A transactional database containing customer and loan records.
- A document repository containing policies and procedures.
- A reporting warehouse used by analysts.
- Python infrastructure for training machine learning models.
- A separate vector database for semantic search.
- An LLM application deployed through another service.

Each component can work individually. The difficulty is making them work together reliably.

### **The fragmented architecture problem**

Transactional DB

Document Storage

Analytics Warehouse

ML Platform

Vector Database

LLM Application

**Integration complexity**

Duplicated data · Inconsistent access policies · Operational overhead · Difficult lineage

The problem is not that these technologies are inherently bad.

The problem is **fragmentation**: each system has its own operational and governance requirements.

For example, if a loan policy changes, several systems may need updating. A reporting pipeline may reflect the new policy while a vector index still contains an old version.

A Generative AI application can then produce an answer that is fluent but outdated.

### **The Databricks approach**

Databricks provides an integrated platform for working with data and AI, using shared data assets, governance, and managed services.

[From Lakehouse to Intelligence Platform: Databricks Declares a New Era at DAIS 2025 | by Sanjeev Mohan | Medium](https://images.openai.com/static-rsc-4/rXNs2mfFCfb46WO5C9XkbMuYOP_1MOmaSpDbjWaetdgLb5Lw70FKTicYHNjlVk7wLdZHmG_CnKVz5ZlILj6-9HdXNLyuNQUmEHL9Kv94rl5iEc_ftNq9o4JJy8qNK2xGmIZ9Qv0KAcb8gTzJChKk3JOgIp-G1TroXrx9CLgCYuo?purpose=inline)

Its central architectural principle is:

**Bring analytics, data engineering, machine learning, and AI applications closer to governed enterprise data, instead of maintaining unrelated copies and infrastructure for every workload.**

This does not mean that Databricks replaces every database, source system, application, or external AI service. It provides an integrated environment in which many of these capabilities can be built, governed, or connected.

### **Important distinction**

Databricks is not:

- Just a data warehouse.
- Just an Apache Spark service.
- Just a machine learning platform.
- Just a vector database.
- Just an LLM hosting platform.

It integrates these categories, with different managed services serving different engineering purposes.

## **3. Understanding the Lakehouse**

To understand Databricks, we first need to understand the architectural evolution of data systems.

### **3.1 Data warehouse**

A data warehouse is optimized primarily for structured analytical workloads.

For example:

```
SELECT region, SUM(loan_amount)
FROM loans
GROUP BY region;
```

A traditional warehouse provides strong SQL analytics and structured data management.

However, certain implementations can be expensive or restrictive when handling large volumes of unstructured files, streaming data, and ML workloads.

### **3.2 Data lake**

A data lake stores data in flexible, scalable storage, often as files in cloud object storage.

Examples include:

- JSON transaction events
- Parquet files
- PDF documents
- Audio recordings
- Images
- Application logs

A data lake offers storage flexibility, but raw object storage alone does not automatically provide reliable table-level transactions, data-quality enforcement, or unified governance.

### **3.3 Lakehouse**

A lakehouse combines flexible, scalable data-lake storage with database-like table management and analytical capabilities.

**Data Lake**

Flexible storage for diverse data

**Data Warehouse**

Reliable tables and analytical queries

## **Lakehouse**

Scalable storage + transactional tables + analytics + AI integration

| Capability            | Data lake alone             | Warehouse           | Lakehouse                           |
| --------------------- | --------------------------- | ------------------- | ----------------------------------- |
| Flexible file storage | Strong                      | Varies              | Strong                              |
| SQL analytics         | Requires engines            | Strong              | Strong                              |
| Table transactions    | Not inherent                | Strong              | Via transactional table formats     |
| ML data preparation   | Flexible                    | Varies              | Integrated                          |
| Unstructured data     | Strong                      | Varies              | Strong                              |
| Unified governance    | Requires additional systems | Typically available | Integrated through catalog services |

These are architectural generalizations; individual products vary.

### **Why the Lakehouse matters for GenAI**

A RAG system needs more than an LLM. It needs source documents, parsed text, metadata, retrieval indexes, and evaluation data.

A lakehouse provides a common foundation for storing and processing much of that information.

Consider this progression:

**Raw source data**

PDFs · HTML · JSON · Tables

**Cleaned / structured content**

Parsed text · Validated metadata

**Delta tables**

Chunks · Source identifiers · Versions

**AI Search index**

Semantic retrieval for RAG

The source-of-truth table and the search index serve different purposes. The index is optimized for retrieval and may need synchronization after source data changes.

That distinction will be central to Domain 2 and Domain 4.

## **4. Databricks platform architecture**

Databricks has several architectural layers. We should distinguish the organizational hierarchy from the infrastructure used to execute workloads.

### **4.1 Account, workspace, and metastore**

**Databricks Account**

Identity · Workspace administration · Billing · Metastore administration

Workspace A

DevelopmentNotebooks, jobs, experiments

Workspace B

ProductionJobs, serving, operations

**Unity Catalog Metastore**

Central metadata and governance for attached workspaces

A Databricks account is the top-level administration boundary. A workspace is the environment in which teams collaborate and execute workloads.

Unity Catalog metastores organize and govern data and AI assets. Multiple workspaces in a region can share a metastore, subject to configuration and permissions.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



**A workspace is not the same as a metastore.**

This is important because development and production workspaces can be separate while still participating in centrally governed data access.

### **4.2 Control plane versus compute plane**

A second distinction concerns where Databricks manages services versus where processing occurs.

**Control Plane**

Workspace UI · Management APIs · Orchestration and platform services

**Classic Compute**

Resources in the customer's cloud account

**Serverless Compute**

Managed Databricks compute plane

**Data Storage**

Delta tables · Cloud object storage · Managed and external locations

For the AWS architecture described in Databricks documentation:

- The **control plane** provides Databricks-managed backend and workspace services.
- The **classic compute plane** operates in the customer's AWS account.
- The **serverless compute plane** uses Databricks-managed infrastructure.
- The storage location and network access depend on the workspace and workload configuration.

These details can differ between AWS, Azure, and Google Cloud deployments.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



### **Example**

Suppose a developer executes a notebook that transforms policy text into chunks.

The notebook is authored through the Databricks workspace interface. The transformation code runs on suitable compute. Its output is written to storage, typically as a managed Delta table.

The control plane is not simply another name for the machine running the transformation.

### **Architectural trade-off: classic versus serverless compute**

| Dimension                  | Classic compute              | Serverless compute             |
| -------------------------- | ---------------------------- | ------------------------------ |
| Infrastructure management  | More customer configuration  | More Databricks-managed        |
| Configuration flexibility  | Often greater                | More standardized              |
| Startup and scaling        | Depends on configuration     | Managed by service             |
| Networking                 | Customer-cloud configuration | Serverless-specific controls   |
| Operational responsibility | More customer involvement    | Less infrastructure management |

Neither option is universally superior. A design must consider supported features, regional availability, networking constraints, governance, and workload economics.

## **5. The core Databricks components**

Now we can examine individual technologies and understand their distinct responsibilities.

### **5.1 Apache Spark — Distributed data processing**

[Machine Learning with Apache Spark Quick Start Guide | Data | Paperback](https://images.openai.com/static-rsc-4/zPdCi7lwWlZmr7_5JtM450HGvLMYpTgcPCRGQJf7fUru2jqMuX91H1gnVCD7BmpqnGGMqyRjXdTtcfIxJhvFcq6iAUCT60vbOZvO8jN3yKsT26NEM5VwpRsI7sYxoYAXw16RpIlU4fFLQWkIf1s-TYEzAPNgdfFa7CsqLQQoK-g?purpose=inline)

**Apache Spark** is a distributed data-processing engine used to execute transformations across compute resources.

It is useful when datasets are too large or processing is too expensive to handle efficiently on a single machine.

A simplified Spark architecture has a driver coordinating tasks and executors performing distributed work.

Suppose the bank has 2 million policy-related documents.

The system may need to parse records, normalize metadata, remove duplicates, and prepare chunk tables. Spark can parallelize suitable stages of this work.

Example using PySpark:

```
from pyspark.sql import functions as Fdocuments = spark.table(    "banking.raw.policy_documents")cleaned = (    documents    .withColumn(        "clean_text",        F.trim(F.regexp_replace("text", r"\s+", " "))    )    .filter(F.length("clean_text") > 0))cleaned.write.mode("overwrite").saveAsTable(    "banking.prepared.clean_documents")
```

This example assumes a `text` column already contains extracted document text. Parsing binary PDFs would require a separate processing step.

**What Spark does not do:** Spark is not itself an LLM, a vector index, or a model deployment endpoint.

For small datasets, ordinary Python or SQL can be simpler. Distributed processing is advantageous when scale justifies its overhead.

### **5.2 Delta Lake — Reliable transactional data**

Delta Lake provides a transactional storage layer for lakehouse tables.

**Delta Table**

**Parquet Files**

Actual table data

**Transaction Log**

Committed changes and metadata

Delta Lake combines Parquet data with a transaction log to support ACID transactions and reliable table operations.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



#### **Why ACID matters**

| Property    | Meaning                                       | Example                               |
| ----------- | --------------------------------------------- | ------------------------------------- |
| Atomicity   | A transaction commits completely or fails     | Avoid partially committed updates     |
| Consistency | Transactional rules preserve valid states     | Maintain table invariants             |
| Isolation   | Concurrent operations have defined visibility | Readers avoid partial transactions    |
| Durability  | Committed changes persist                     | Updates remain after compute failures |

Consider a policy table that is updated while an ingestion pipeline is reading it.

Without proper transaction semantics, a downstream process could encounter partially written data or inconsistent states.

Delta Lake addresses these table-level consistency problems.

It does not guarantee that a separate AI Search index has already synchronized with the updated table. That synchronization is another concern.

#### **Delta Lake versus Databricks**

This distinction is worth memorizing:

- **Delta Lake:** Table storage format and transactional capabilities.
- **Apache Spark:** Distributed computation engine.
- **Databricks:** Platform that integrates these and many additional services.

They are related, but not interchangeable.

### **5.3 Unity Catalog — Unified governance**

Unity Catalog governs access to data and AI assets across supported Databricks services.

The key idea is that defining an asset is not enough. We also need to define **who can discover it, use it, modify it, and audit its usage**.

Unity Catalog supports centralized permissions, discovery, lineage, and audit capabilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



#### **The three-level namespace**

`banking`

Catalog

`prepared`

Schema

`policy_chunks`

Table

banking.prepared.policy_chunks

A SQL query might be:

```
SELECT chunk_id, section, chunk_text
FROM banking.prepared.policy_chunks
WHERE document_status = 'ACTIVE';
```

The fully qualified name resolves the table. Access still depends on permissions.

For example, a service principal used by a production ingestion pipeline might have permission to read raw source records and write prepared tables.

A chatbot serving endpoint may only need read access to selected prepared assets or permission to query an appropriately secured retrieval service.

**Principle of least privilege:** Give each component only the access it requires.

#### **Unity Catalog is not the same as storage**

Unity Catalog manages metadata and governance. It is not synonymous with the Parquet data files stored in the underlying cloud storage.

It is also not identical to MLflow.

MLflow focuses on the AI development and operational lifecycle; Unity Catalog governs registered assets and access to supported resources.

### **5.4 Lakeflow — Data ingestion and orchestration**

Generative AI systems depend on reliable data pipelines.

Consider this sequence:

**Raw ingestion**

Collect source changes

**Document processing**

Extract text and metadata

**Chunk preparation**

Normalize and segment content

**Delta persistence**

Write validated chunk records

**Index synchronization**

Update retrieval index

Databricks Lakeflow capabilities support data engineering pipelines and workload orchestration.

It is helpful to distinguish:

- **Pipeline logic:** What data transformations should occur.
- **Orchestration:** When transformations run, in what order, and how failures are handled.
- **Storage:** Where the outputs are persisted.
- **Retrieval indexing:** How processed content becomes searchable.

A scheduled job succeeding does not, by itself, demonstrate that an LLM's answer is correct.

Later, we will connect data pipeline monitoring to retrieval and answer-quality evaluation.

### **5.5 Databricks SQL — Querying structured data**

Databricks SQL enables analysts and applications to query structured data using SQL.

For example:

```
SELECT
    product_type,
    COUNT(*) AS total_applications
FROM banking.analytics.loan_applications
GROUP BY product_type;
```

For an AI application, SQL can provide precise access to structured data.

That leads to an important distinction:

**Not every user request should go through vector search.**

If a user asks for the total number of approved loans, a governed SQL query may be more appropriate than asking an LLM to search narrative documents and estimate a number.

### **5.6 AI Search — Semantic retrieval**

Databricks documentation now uses **Databricks AI Search** for the capability previously known as Databricks Vector Search. The March 2026 exam guide still uses the earlier name in several objectives. We will recognize both names during exam preparation.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



AI Search helps applications retrieve relevant source content based on query semantics.

Suppose a policy contains the sentence:

> A borrower must satisfy the institution's minimum income eligibility requirements.

A user asks:

> What salary do I need to qualify?

These phrases use different words but express related intent.

Keyword-only matching may miss relevant wording, while semantic retrieval can use embeddings to find conceptually related passages.

#### **What is an embedding?**

An embedding is a numerical vector representing aspects of the meaning of some content.

For illustration, imagine three simplified vectors:

Conceptual embedding space

Illustrative 2D projection only. Real embedding models generally produce vectors with many more dimensions.

Semantically related text tends to produce vectors that are close under a suitable similarity measure.

The retrieval system can search for nearest neighbors and return corresponding passages.

#### **Source data versus search index**

| Component       | Role                                              |
| --------------- | ------------------------------------------------- |
| Delta table     | Stores source chunk records and metadata          |
| Embedding model | Converts text into numeric vector representations |
| AI Search index | Organizes content for retrieval                   |
| Retriever       | Queries the index and selects relevant results    |
| LLM             | Uses retrieved context to generate an answer      |

These pieces solve different problems.

An AI Search index is not the primary authoritative document repository.

It is a retrieval-optimized representation of data.

### **5.7 Model Serving — Running inference**

Model Serving exposes supported models and AI applications through managed endpoints.

It helps answer a practical question:

How does a production application call an LLM or deployed agent without manually maintaining an inference server?

A simplified API interaction is:

```
from databricks.sdk import WorkspaceClientclient = WorkspaceClient()response = client.serving_endpoints.query(    name="my-llm-endpoint",    messages=[        {            "role": "user",            "content": "Summarize this loan policy."        }    ])print(response)
```

This is an illustrative chat-compatible endpoint invocation; supported request formats depend on the endpoint and model type.

A serving endpoint provides a callable interface. The business application remains responsible for relevant input validation, authorization, retrieval logic, and response handling.

### **5.8 MLflow — Development, evaluation, and observability**

MLflow addresses a different set of questions:

How do we track which model, prompt, implementation, and configuration produced a result? How do we evaluate an agent? How do we diagnose a failed interaction?

**Experiments**

Compare versions and results

**Models**

Package and manage artifacts

**Tracing**

Inspect execution steps

**Evaluation**

Score outputs and behavior

MLflow 3 for GenAI provides tracing, evaluation, feedback integration, and version tracking for applications and agents.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://docs.databricks.com\&sz=32)

Databricks on AWS+1



For example, an application returns:

> The maximum loan tenure is 30 years.

But the actual policy says 25 years.

An MLflow trace may help determine whether the wrong policy was retrieved, the model ignored the correct passage, or a tool returned stale information.

#### **MLflow tracing example**

```
import mlflow@mlflow.tracedef retrieve_policy(question):    return {        "source": "loan_policy_v3",        "text": "Maximum tenure: 25 years."    }@mlflow.tracedef generate_answer(question):    policy = retrieve_policy(question)    # A real implementation would call a model.    return f"Based on {policy['source']}: {policy['text']}"answer = generate_answer(    "What is the maximum loan tenure?")
```

The code demonstrates instrumentation rather than a complete RAG implementation.

MLflow can record the relationship between the outer function and nested retrieval function, assisting diagnosis of multi-step application execution.

**Important:** Tracing is not equivalent to answer evaluation. A trace records what occurred; an evaluator uses criteria or reference data to assess whether that behavior was acceptable.

## **6. How the components work together: End-to-end RAG architecture**

Now we can combine the technologies into one application.

Our example is an internal banking assistant that answers policy questions using approved documentation.

### **6.1 Complete conceptual architecture**

A. Offline data preparation

**Source systems**

Policy PDFs · HTML · Data tables

**Databricks processing**

Lakeflow · Spark · Document parsing · Chunking

**Unity Catalog governed Delta tables**

Cleaned chunks · Metadata · Versions

**Embedding + AI Search indexing**

Searchable semantic representations

B. Online request processing

**User application**

Question and authenticated identity

**Deployed RAG agent**

Validation · Retrieval · Prompt construction

**AI Search**

Authorized passages

**LLM Endpoint**

Answer generation

**Answer with citations**

Response validation and unsupported-answer handling

**Cross-cutting services**

Unity Catalog permissions · MLflow tracing · Evaluation · Monitoring

This diagram separates data preparation from inference because they have different operational characteristics.

Data preparation may run periodically, when source documents change, or through incremental pipelines.

Inference must respond to individual user requests and usually has tighter latency requirements.

### **6.2 A request traced step by step**

User question:

> What is the maximum repayment period for a home loan?

1. **Receive and authenticate the request.**

   The application establishes the user's identity and determines the relevant authorization context.
2. **Search for supporting evidence.**

   The agent queries AI Search with appropriate access constraints and retrieves passages about loan repayment terms.
3. **Inspect retrieval results.**

   The system may apply filtering or reranking and preserve metadata such as source document, section, and version.
4. **Construct the model input.**

   The agent combines approved system instructions, the question, and retrieved evidence within the context-window budget.
5. **Call the model.**

   The LLM generates a proposed answer from the provided context.
6. **Validate the result.**

   The application checks output structure, citation references, and relevant safety rules. It can decline to answer if evidence is insufficient.
7. **Record the execution.**

   MLflow tracing captures suitable execution metadata, subject to privacy and retention controls.

This is a common RAG design. It is not the only valid architecture, and Databricks does not automatically perform every step unless the relevant components have been configured.

### **6.3 Why data quality matters as much as model quality**

Suppose the most recent home loan policy says 25 years, but an outdated document says 30 years.

Even a capable LLM may generate the wrong answer if the retriever supplies the outdated policy.

Changing from one powerful LLM to another does not correct the underlying data freshness problem.

The engineering solution may involve:

- Removing or filtering superseded documents.
- Maintaining source version metadata.
- Synchronizing indexes after approved updates.
- Defining a conflict-resolution policy.
- Evaluating queries against known current answers.

This leads to a foundational principle:

**RAG quality depends on both the quality of the retrieved evidence and the model's ability to use that evidence correctly.**

## **7. Practical implementation — Create a simple knowledge table**

Let's look at a small Databricks example that establishes the storage foundation for a future RAG application.

This example assumes a workspace with Unity Catalog and permissions to create a schema and table. It uses synthetic policies.

### **Step 1. Define the data organization**

We will use:

```
banking
└── prepared
    └── policy_chunks
```

Here, `banking` is the catalog, `prepared` is the schema, and `policy_chunks` is the table.

### **Step 2. Create the schema and table**

```

CREATE SCHEMA IF NOT EXISTS banking.prepared;

CREATE TABLE IF NOT EXISTS banking.prepared.policy_chunks (
    chunk_id STRING,
    document_id STRING,
    document_version INT,
    section STRING,
    chunk_text STRING,
    document_status STRING
)
USING DELTA;

```

The catalog must already exist and the executing identity must have the necessary privileges.

### **Step 3. Insert synthetic records**

```

INSERT INTO banking.prepared.policy_chunks
VALUES
(
    'CHUNK-001',
    'LOAN-POLICY',
    3,
    'Loan Tenure',
    'The maximum home loan tenure is 25 years.',
    'ACTIVE'
),
(
    'CHUNK-002',
    'LOAN-POLICY',
    3,
    'Income Requirements',
    'Loan eligibility is subject to income verification.',
    'ACTIVE'
),
(
    'CHUNK-003',
    'LOAN-POLICY',
    2,
    'Loan Tenure',
    'The maximum home loan tenure is 30 years.',
    'SUPERSEDED'
);

```

Notice that the last record describes an obsolete policy.

This is intentional: we need to understand why source metadata matters.

### **Step 4. Query only approved records**

```
SELECT
    chunk_id,
    document_version,
    section,
    chunk_text
FROM banking.prepared.policy_chunks
WHERE document_status = 'ACTIVE'
  AND section = 'Loan Tenure';
```

Expected result:

| chunk_id  | version | section     | content                              |
| --------- | ------- | ----------- | ------------------------------------ |
| CHUNK-001 | 3       | Loan Tenure | Maximum home loan tenure is 25 years |

This illustrates structured filtering before or alongside semantic retrieval.

For production use, an `ACTIVE` marker alone is insufficient as an authorization control. Real systems need reliable document lifecycle rules and enforced access permissions.

### **Step 5. Understand what we have not built**

At this point, we have:

- A Unity Catalog-governed Delta table.
- Searchable text through SQL.
- Source document metadata.
- Explicit policy version and status fields.

We have **not** yet created embeddings, an AI Search index, an LLM retriever, or a deployed agent.

That distinction is essential: creating a Delta table does not automatically create a semantic retrieval system.

## **8. Architecture decisions and trade-offs**

Certification questions often describe a business requirement and ask you to choose the most appropriate component or architecture.

The strongest approach is to identify the exact problem first.

### **8.1 Match problems to components**

| Requirement                             | Primary candidate | Reason                                    |
| --------------------------------------- | ----------------- | ----------------------------------------- |
| Transform millions of raw records       | Spark             | Distributed data processing               |
| Persist reliable processed tables       | Delta Lake        | Transactional storage                     |
| Control access to governed assets       | Unity Catalog     | Centralized permissions and governance    |
| Schedule dependent data jobs            | Lakeflow Jobs     | Orchestration                             |
| Answer structured analytical questions  | Databricks SQL    | Precise querying and aggregation          |
| Retrieve semantically relevant passages | AI Search         | Search over indexed content               |
| Host callable models or agents          | Model Serving     | Managed inference endpoints               |
| Track and evaluate agent behavior       | MLflow            | Tracing, evaluation, lifecycle management |
| Build an interactive internal interface | Databricks Apps   | Application hosting and integration       |

The words *primary candidate* matter: many production solutions combine several components.

### **8.2 RAG versus fine-tuning**

Suppose the company's policy documents change frequently.

**RAG**

Best suited to bringing external, current, retrievable knowledge into inference

Advantages: easier knowledge updates, source attribution, access-aware retrieval

Costs: retrieval latency, indexing, relevance tuning

**Fine-tuning**

Best suited to adapting learned task behavior or specialized patterns

Advantages: task adaptation, consistent learned patterns

Costs: training data, evaluation, retraining, model operations

For rapidly changing policies with a need for citations, RAG is usually the better starting point.

RAG and fine-tuning can also be combined. They solve different problems.

### **8.3 SQL versus semantic retrieval**

Consider two questions.

**Question A:** "How many loan applications were approved last month?"

This calls for an accurate count over structured records. A governed SQL query is generally the better tool.

**Question B:** "What are the exceptions to the income-verification policy?"

This calls for finding and synthesizing relevant policy passages. Semantic retrieval can be appropriate.

A sophisticated assistant can route each request to the correct capability.

The mistake would be using an LLM or vector database for every problem simply because the application is branded as Generative AI.

### **8.4 Managed services versus custom components**

Databricks provides integrated managed services, but some teams choose custom infrastructure.

| Consideration         | Databricks-managed                | Custom/self-managed                     |
| --------------------- | --------------------------------- | --------------------------------------- |
| Infrastructure effort | Usually lower                     | Usually higher                          |
| Platform integration  | Strong                            | Requires integration                    |
| Customization         | Within service boundaries         | Potentially greater                     |
| Portability           | Depends on service APIs           | Depends on design                       |
| Governance            | Integrated controls               | Controls must be assembled              |
| Cost                  | Consumption and service-dependent | Infrastructure and operations-dependent |

Managed infrastructure is attractive when operational simplicity and integration are priorities.

Custom components may be justified by specialized model requirements, existing enterprise systems, unique performance characteristics, or constraints unsupported by managed services.

The right decision depends on measurable requirements, not a blanket preference.

## **9. Exam reasoning — How these concepts appear in scenarios**

The official exam emphasizes applying technologies to engineering requirements, not merely recognizing their names.

These are worked scenario patterns, not exam questions or knowledge checks.

### **Scenario 1 — An outdated answer despite a correct LLM**

**Situation:** A deployed RAG application continues answering from last month's policy after the source Delta table has been updated.

**Reasoning:** The LLM may be functioning correctly. The failure may be that the AI Search index has not incorporated the new source data, or that retrieval is ranking obsolete content above the current version.

**Architectural decision:** Investigate index synchronization, update frequency, document lifecycle filtering, and retrieval evaluation before replacing the model.

**Principle:** Source data freshness and retrieval-index freshness are separate concerns.

### **Scenario 2 — Sensitive information appears in an answer**

**Situation:** The assistant returns a restricted customer document to an employee without permission.

**Reasoning:** An instruction telling the LLM to avoid sensitive information is not a sufficient authorization mechanism.

**Architectural decision:** Enforce access restrictions at the data and retrieval layers, use appropriate identity propagation, and apply complementary output controls.

**Principle:** Security must be enforced by trusted systems, not merely requested through natural-language prompts.

### **Scenario 3 — The assistant returns the right answer but nobody can explain why**

**Situation:** Developers can see the user question and final answer, but not the retrieved evidence or internal tool calls.

**Reasoning:** The application lacks adequate intermediate execution visibility.

**Architectural decision:** Instrument the retrieval, inference, and tool stages with MLflow tracing.

**Principle:** End-to-end observability is necessary for reliable diagnosis, but traces alone do not prove correctness.

### **Scenario 4 — A reporting request is routed to vector search**

**Situation:** A user asks for an exact count of approved applications in the last quarter.

**Reasoning:** The answer requires a structured aggregate rather than semantic similarity between documents.

**Architectural decision:** Use an authorized SQL query, potentially invoked through an agent tool.

**Principle:** Match the execution mechanism to the nature of the data and the task.

### **Scenario 5 — Development works, production fails**

**Situation:** A notebook can query an AI Search index, but the deployed agent cannot.

**Reasoning:** The notebook developer and serving endpoint may operate under different identities or credentials.

**Architectural decision:** Verify endpoint resource authorization, relevant service identities, permissions, and configuration.

**Principle:** Successful development-time access does not guarantee production-time access.

## **10. Essential distinctions to retain**

These distinctions are fundamental to interpreting the official exam objectives.

| Do not confuse       | With               | Critical difference                                     |
| -------------------- | ------------------ | ------------------------------------------------------- |
| Databricks workspace | Databricks account | Development environment versus top-level administration |
| Control plane        | Compute plane      | Platform management versus workload processing          |
| Apache Spark         | Delta Lake         | Processing engine versus transactional storage          |
| Delta Lake           | Unity Catalog      | Data format versus governance                           |
| Delta table          | AI Search index    | Source data versus retrieval representation             |
| Embedding model      | Generative LLM     | Vector representation versus text generation            |
| Retriever            | LLM                | Evidence selection versus answer generation             |
| MLflow               | Model Serving      | Lifecycle/observability versus inference hosting        |
| MLflow tracing       | MLflow evaluation  | Records execution versus judges quality                 |
| SQL retrieval        | Semantic retrieval | Structured query versus similarity-based search         |
| RAG                  | Fine-tuning        | Inference-time knowledge versus model-weight adaptation |
| Prompt guardrails    | Authorization      | Behavioral constraints versus enforced access control   |

## **11. Foundation architecture summary**

The six foundational layers

6

Application

Databricks Apps, agents, interfaces

5

Inference & retrieval

Model Serving, AI Search, tools

4

AI lifecycle

MLflow tracking, tracing, evaluation

3

Processing & analytics

Spark, Lakeflow, Databricks SQL

2

Data foundation

Delta Lake and cloud storage

1

Governance

Unity Catalog across supported assets

Conceptual learning layers, not a literal Databricks deployment stack. Governance spans the architecture rather than occupying only the bottom layer.

The key takeaway from F0.1 is that **a production GenAI application is a system, not just a language model**.

A reliable application depends on trustworthy data, appropriate processing, relevant retrieval, secure inference, governance, evaluation, and operational monitoring. Databricks provides integrated services for these responsibilities.

## **12. Official documentation for further reading**

These references are suitable for reinforcing the lesson:

[Databricks High-Level Architecture](https://docs.databricks.com/aws/en/getting-started/high-level-architecture/?utm_source=chatgpt.com)Account, workspaces, control plane, compute plane

[Delta Lake Fundamentals](https://docs.databricks.com/aws/en/delta?utm_source=chatgpt.com)Transactions, Parquet storage, and lakehouse tables

[Unity Catalog Documentation](https://docs.databricks.com/aws/en/data-governance/unity-catalog/?utm_source=chatgpt.com)Governance, access control, discovery, and lineage

[Databricks AI Search](https://docs.databricks.com/aws/en/vector-search/vector-search?utm_source=chatgpt.com)Semantic indexing and retrieval

[MLflow 3 for Generative AI](https://docs.databricks.com/aws/en/mlflow3/genai/?utm_source=chatgpt.com)Tracing, evaluation, quality, and monitoring

[Official Generative AI Engineer Associate Exam Guide (2026)](https://www.databricks.com/sites/default/files/2026-03/Databricks-Certified-Generative-AI-Engineer-Associate-Exam-Guide-Mar26.pdf?utm_source=chatgpt.com)Exam objectives and required competencies

## **Foundation F0.1 — Lesson wrap-up**

**Teaching content complete**

We have covered the platform's purpose, lakehouse principles, infrastructure architecture, data processing, governance, AI retrieval, inference, observability, a practical implementation example, and certification-oriented trade-offs.

The next lesson is **F0.2 — Generative AI Fundamentals**, where we will build from tokens and embeddings to transformer architecture, context windows, LLM inference, semantic similarity, prompt construction, and RAG mechanics.

Continue to F0.2 — Generative AI Fundamentals&#x20;
