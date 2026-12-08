---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# The Lakehouse

## 1. Concepts

### Ingest
**Data ingestion** is the process of collecting data from sources such as applications, databases, files, and devices and moving it into a storage or processing system. Ingestion can be performed in batch or continuously as data becomes available.

### ETL
**ETL (Extract, Transform, Load)** is a data integration process. Data is extracted from one or more sources, transformed to clean and structure it, and loaded into a target system such as a data warehouse or lakehouse.

### Streaming
**Streaming** is the continuous processing of data as it is generated or received. It enables near-real-time insights and responses for use cases such as monitoring, fraud detection, and personalized recommendations.

### Orchestration
**Orchestration** is the coordination and automation of data and AI workflows. It manages task dependencies, scheduling, retries, monitoring, and notifications so that pipelines run reliably in the correct order.

### Analytics
**Analytics** is the process of examining data to discover patterns, measure performance, and support decision-making. It includes descriptive analytics, which explains what happened, and predictive and prescriptive analytics, which help determine what may happen and what actions to take.

### Business Intelligence
**Business intelligence (BI)** is the use of data, reports, dashboards, and visualizations to provide actionable insights for business decisions. BI helps organizations track key performance indicators, understand trends, and communicate performance across teams.

### Data Science
**Data science** is an interdisciplinary field that combines statistics, computer science, and domain expertise to extract knowledge and insights from structured and unstructured data. It involves data collection, cleaning, analysis, modeling, and visualization to support decision-making and predictive analytics.

### Apache Spark
**Apache Spark** is an open-source distributed computing system that provides a fast and general-purpose cluster-computing framework for big data processing. It supports various programming languages and offers built-in libraries for machine learning, graph processing, and stream processing.

### Delta Lake
**Delta Lake** is an open-source storage layer that brings reliability and performance to data lakes. It provides ACID transactions, scalable metadata handling, and unifies streaming and batch data processing, making it easier to build robust data pipelines and analytics solutions.

### MLflow
**MLflow** is an open-source platform for managing the end-to-end machine learning lifecycle. It provides tools for tracking experiments, packaging code into reproducible runs, and deploying models to various production environments.

## 2. Data Warehouse vs. Data Lake

### Data Warehouse

A data warehouse is a centralized system that stores structured, historical data from multiple sources. It is optimized for querying, reporting, and analytics, helping organizations make informed business decisions.

- Strengths:
    - Purpose-built for analytics and reporting
    - Meant to unify disparate systems
    - House structured, clean data with a standardized schema
- Downsides:
    - Can be complex to set up and maintain
    - May require significant resources to operate effectively
    - No support for semi or unstructured data, which can limit flexibility and scalability
    - Expensive to scale, especially for large volumes of data
    - Poor support for real-time data processing, which can limit the ability to respond quickly to changing business needs

![Data warehouse](assets/overview/image.png)

### Data Lake
A data lake is a centralized repository that allows organizations to store all their structured and unstructured data at any scale. It enables organizations to store raw data in its native format and process it as needed. Data lakes are designed to handle large volumes of data and support various analytics and machine learning workloads.

A data lake was designed for exactly what a warehouse could not handle.

![Data lake](assets/overview/image-1.png)

- Strengths:
    - Can store large volumes of structured and unstructured data
    - Supports a wide range of analytics and machine learning workloads
    - Cost-effective storage for raw data
    - Flexible schema, allowing for easy integration of new data sources
    - Supports GenAI and real-time data processing, enabling organizations to respond quickly to changing business needs
- Downsides:
    - Can become a "data swamp" if not properly managed, leading to poor data quality
    - Requires significant expertise to manage and maintain effectively
    - May require additional tools and technologies to support analytics and reporting, which can increase complexity and cost
    - Governance and security can be challenging, especially when dealing with sensitive data

![Data lake strengths and downsides](assets/overview/image-2.png)

## 3. The Data Lakehouse Architecture

Data warehouses and data lakes have traditionally been separate systems, each with its own strengths and weaknesses. However, the Data Lakehouse architecture combines the best features of both, providing a unified platform for data storage, processing, and analytics.

The Data Lakehouse is a modern data architecture that combines the best features of data lakes and data warehouses. It allows organizations to store large volumes of raw data in a cost-effective manner while also providing the structure and performance needed for analytics and machine learning. The Lakehouse architecture enables seamless integration of batch and streaming data, supports ACID transactions, and provides a unified platform for data engineering, analytics, and AI workloads.

> **Mission:** Democratize data and AI, make them easy to use, and ensure that they are used responsibly.

![Data Lakehouse architecture](assets/overview/image-3.png)

### Lakeflow
**Lakeflow**, which handles data ingestion, ETL, and orchestration, is a key component of the Lakehouse architecture. It enables organizations to efficiently collect, process, and manage data from various sources, ensuring that it is clean, structured, and ready for analysis. Lakeflow supports both batch and streaming data processing, allowing organizations to respond quickly to changing business needs and make data-driven decisions in near real time.

### Lakehouse - where your data lives

**The Lakehouse** is the core of the Data Lakehouse architecture, providing a unified platform for data storage, processing, and analytics. It combines the flexibility of a data lake with the structure and performance of a data warehouse, enabling organizations to store and analyze large volumes of data in a cost-effective manner.

SQL analogy: A database warehouse plus flexible file storage
