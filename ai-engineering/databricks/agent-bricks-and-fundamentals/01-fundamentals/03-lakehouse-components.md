---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Lakehouse Components

## 1. Lakebase
**Lakebase** is a key component of the Lakehouse architecture, providing a centralized repository for storing and managing structured and unstructured data. It supports various data formats and enables organizations to easily integrate new data sources, ensuring that data is accessible and ready for analysis.

Lakebase is Databricks' fully managed, serverless Postgres database — built directly into the Databricks platform. It separates stateless Postgres compute from a durable cloud storage layer, enabling autoscaling, scale-to-zero, instant branching, and fast failover.

Transactional workloads — Build low-latency OLTP applications alongside your lakehouse data, connected via Databricks Apps or any standard Postgres driver.
Lakehouse sync — Sync Unity Catalog Delta tables into Lakebase so applications can query them at sub-millisecond latency.
AI & agent state — Use Lakebase as an online feature store for ML models or as a state and memory store for AI agents.
Native Unity Catalog integration — Governance, permissions, and identity flow seamlessly across the platform.
With that foundation in place, the next question is: how do we search this data efficiently? That's where Lakebase Search comes in.

![](assets/03-lakehouse-components/image.png)

### 1.1  Lakebase Search for Retrieval

Managed retrieval products like Genie Agents handle document-based RAG end to end. But when your data already lives in an operational database — customer reviews, product records, support tickets — you may want search inside that database so a single query can retrieve, JOIN, and enforce permissions in one transaction.

Lakebase Search (GA) adds hybrid vector and keyword search directly to Lakebase Postgres projects through two managed extensions:

![alt text](assets/03-lakehouse-components/image-1.png)

### 1.2 Lakebase Search Modes: Vector, Keyword, and Hybrid


- Vector (semantic) search
![alt text](assets/03-lakehouse-components/image-3.png)

- Keyword (full-text) search
  ![alt text](assets/03-lakehouse-components/image-4.png)

- Hybrid
 ![](assets/03-lakehouse-components/image-2.png)

 
## 2. Comparing Lakeflow, Lakehouse, and Lakebase

| Component | What it is | Primary purpose | Typical activities | Easy way to remember |
|---|---|---|---|---|
| **Lakeflow** | A data ingestion, transformation, and orchestration layer | Move and prepare data reliably | Ingest batch or streaming data, run ETL pipelines, schedule tasks, monitor workflows, and handle retries | **Move and process data** |
| **Lakehouse** | A unified data platform and architecture | Store, analyze, and use data for analytics and AI | Store data, run SQL and Spark workloads, support BI, data science, machine learning, and streaming | **The overall data and AI platform** |
| **Lakebase** | An operational database or data store in the Lakehouse ecosystem | Serve structured data to applications and operational workloads | Store and query application data, support transactions, and provide low-latency access | **Serve data to applications** |

**In short:** Lakeflow moves and transforms data, the Lakehouse stores and analyzes it, and Lakebase serves operational data to applications.

## 3. Unity Catalog

Unity Cataklig as combination of database catalog, a file inventory and permission-management system. It provides a unified governance solution for all data assets in the Lakehouse architecture, ensuring that data is used responsibly and ethically. Unity Catalog enables organizations to manage data access and permissions across various data sources, ensuring that sensitive information is protected and governed consistently.

**Unity Catalog** is a unified governance solution for all data assets in the Lakehouse architecture. It provides centralized access control, auditing, and lineage tracking, ensuring that data is used responsibly and ethically. Unity Catalog enables organizations to manage data access and permissions across various data sources, ensuring that sensitive information is protected and governed consistently.




## 4. Genie Ontology
Enable AI to understand enterprise context with a **continuously learning ontology**. Genie Ontology is a key component of the Lakehouse architecture, providing a structured representation of enterprise knowledge and relationships. It enables AI systems to understand the context of data and make informed decisions based on that understanding. Genie Ontology supports continuous learning, allowing organizations to adapt to changing business needs and improve the accuracy and relevance of AI-driven insights.

![Genie Ontology](assets/overview/image-4.png)

## 5. Genie One

Genie One is a powerful AI assistant that leverages the capabilities of the Lakehouse architecture to provide intelligent insights and recommendations. It integrates seamlessly with the existing data infrastructure, enabling organizations to unlock the full potential of their data.

![Genie One](assets/overview/image-5.png)

![Genie One capabilities](assets/overview/image-6.png)
