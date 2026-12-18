---
status: draft
tags: [ai-engineering, databricks, data-engineer]
updated: 2026-12
---

Day 1 focuses on **Domain 1 (Databricks Intelligence Platform)** and sets up your hands-on environment for the next eight weeks[cite: 1]. Expect this session to take about **60–75 minutes**.

## 1. Set Up Databricks Free Edition & Tour the UI (20 min)

### Sign Up
1. Go to [signup.databricks.com](https://signup.databricks.com/) and select the **Personal (Free Edition)** path—not the 28-day business trial.
2. Sign up with a personal email address (no credit card required).
3. Wait a moment for Databricks to provision your single **serverless workspace** with default storage ready out of the box. *(Note: Free Edition has no classic compute and applies daily fair-use limits, which is plenty for this roadmap.)*

### 4 Core UI Areas to Locate
Once inside your workspace, click through the left sidebar to get familiar with the four surfaces you will use every week[cite: 1]:
* **Workspace:** Your folder tree for storing Notebooks, Python/SQL files, and Git Folders.
* **Catalog (Catalog Explorer):** The UI for **Unity Catalog**, showing your 3-level namespace (`catalog` → `schema` → `tables` / `views` / `volumes`). Check out the default catalog and sample datasets already available here.
* **Compute:** Where compute resources live. In Free Edition, you run on **Serverless compute** (auto-provisioned in seconds) rather than manually configuring classic clusters.
* **Jobs & Pipelines:** The home of **Lakeflow Jobs** (multi-task workflow orchestration) and **Lakeflow Spark Declarative Pipelines**[cite: 1].

### 2-Minute Smoke Test
Verify your workspace is ready before diving into architecture:
1. Click **+ New → Notebook** in the top left.
2. Ensure **Serverless** compute is attached (top right of the notebook).
3. Run a SQL cell and a Python cell using magic commands:

```sql
%sql
SELECT current_catalog(), current_schema(), current_timestamp();
```

```python
%python
df = spark.range(5)
display(df)
```

Notice that a single notebook can mix SQL and Python seamlessly—magic commands (`%sql`, `%python`, `%md`) override the notebook's default language per cell.

---

## 2. The Lakehouse Architecture (20 min)

Historically, engineering teams had to maintain **two separate systems**: a **Data Lake** (cheap object storage for raw files and ML) and a **Data Warehouse** (strict schemas and ACID transactions for BI SQL queries), constantly building fragile ETL pipelines to copy data between them.

The **Data Lakehouse** unifies both by adding a transactional metadata and governance layer directly on top of open cloud object storage (S3, ADLS, GCS).

| Dimension | Data Warehouse | Data Lake | Data Lakehouse (Databricks) |
| :--- | :--- | :--- | :--- |
| **Storage Format** | Proprietary, tightly coupled to engine | Open files (Parquet, JSON, CSV, images) | Open files (Parquet) + **Delta Lake** transaction log |
| **Data Types** | Structured only | Structured, semi-structured, unstructured | Structured, semi-structured, unstructured |
| **ACID & Reliability** | Full ACID, schema enforcement | No native ACID; partial writes corrupt folders | Full ACID, schema enforcement & evolution, time travel |
| **Workloads** | BI & SQL reporting | ML, streaming, raw archive | BI, SQL, streaming, and ML from one copy of data |
| **Cost & Scaling** | Expensive storage; often coupled scaling | Cheap object storage | Cheap object storage + independently scaled compute |

### Core Databricks Architecture Concepts (Exam High-Yield)
* **Decoupled Storage and Compute:** Data stays in low-cost cloud object storage in open formats; compute spins up only when needed and terminates when idle. You never pay for idle compute just to keep data online.
* **Delta Lake:** The open-source storage protocol that turns Parquet files in a data lake into reliable, ACID-compliant tables (we will dissect `_delta_log` tomorrow).
* **Unity Catalog:** One centralized governance layer across all workspaces for fine-grained permissions, lineage, and auditing across tables, views, files (Volumes), and AI/ML assets.
* **Control Plane vs. Data Plane:**
  * **Control Plane** (managed by Databricks): Web UI, notebook definitions, job schedules, cluster management APIs, and query history.
  * **Data Plane** (where data is processed and stored): Compute engines and cloud storage. In **Classic** deployments, compute runs inside the customer's own cloud account (VPC/VNet) so raw data never leaves their boundary. In **Serverless** deployments, compute runs in Databricks' managed serverless compute plane for instant startup and zero infrastructure management.

---

## 3. The Medallion Architecture (20 min)

The **Medallion Architecture** (also called a **multi-hop architecture**) organizes data quality progression across three logical layers inside your Lakehouse[cite: 1]. All three layers typically store data as **Delta tables**.

| Layer | Purpose | Typical Transformations | Consumers |
| :--- | :--- | :--- | :--- |
| **Bronze** (Raw) | Faithful, append-only archive of raw source data | Minimal or none; preserve exact payload + ingestion metadata (`_ingest_timestamp`, `_source_file`) | Data engineers (reprocessing & audit) |
| **Silver** (Validated & Enriched) | Clean, conformed "single source of truth" for core entities | Deduplication, null handling, type casting, flattening JSON, joining/enriching, schema & quality checks | Data engineers, data scientists, ad-hoc analysts |
| **Gold** (Curated / Business-Level) | Consumption-ready aggregates and business models | Star schemas (facts/dimensions), KPI rollups, project-specific denormalized tables | BI dashboards, executives, downstream apps, ML features |

### Concrete Example: E-Commerce Order Pipeline
* **Bronze (`bronze_orders_raw`):** Raw JSON webhook payloads ingested as-is from the storefront API, keeping duplicate deliveries and malformed records intact so you can always replay downstream logic without re-querying the source system.
* **Silver (`silver_orders`, `silver_order_items`):** Parsed JSON fields cast to proper `DECIMAL` / `TIMESTAMP` types, duplicate order IDs removed, invalid negative quantities filtered or quarantined, and joined with customer/seller IDs.
* **Gold (`gold_daily_seller_revenue`):** Pre-aggregated daily revenue, order counts, and refund rates per seller—optimized for fast BI dashboard queries with zero complex joins at query time.

### Key Exam Nuances
* **It is a logical pattern, not a rigid rule:** You can have more than one Silver table (e.g., `silver_staging` → `silver_enriched`) or skip straight from Silver to ML training if aggregation isn't needed.
* **Immutability at Bronze saves you from bugs:** Because Bronze keeps raw historical records untouched, fixing a transformation bug in Silver simply means re-running the Silver pipeline from Bronze.
* **Streaming and batch can share the same layers:** You can ingest into Bronze via streaming (Auto Loader) and build Gold via scheduled batch jobs—or stream end-to-end.
![alt text](assets/day-001-workspace-and-lakehouse-basics/image.png)
---

## 4. Day 1 Checkpoint (5–10 min)

Try answering these three quick exam-style checks from memory:

1. **Architecture:** A security team asks where their raw customer files are actually stored and processed when using Databricks Classic compute—the Control Plane or the Data Plane?
2. **Lakehouse:** What specific open-source layer enables Databricks to bring ACID transactions and schema enforcement directly onto cloud object storage?
3. **Medallion:** Your analytics team wants to fix a rounding bug in a Silver transformation without re-extracting 6 months of historical data from an external REST API. Which Medallion layer makes this possible, and why?

Drop your answers when you're ready (or let me know if you hit any snags setting up Free Edition), and we'll verify them before locking in Day 1.
