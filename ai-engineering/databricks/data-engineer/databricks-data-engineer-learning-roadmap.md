# Databricks Certified Data Engineer Associate — 8-Week Day-by-Day Roadmap

A structured, bite-sized study plan aligned with the **2026 Exam Blueprint (7 Domains)**. Designed for **5 days/week (\~1–1.5 hours per day)**, starting from zero Databricks experience.

---

## 1. Exam Overview (2026 Update)

* **Format:** 45 scored multiple-choice questions (+ up to 10 unscored items)
* **Time Limit:** 90 minutes
* **Languages:** SQL (primary) and Python (PySpark)
* **Practice Environment:** [Databricks Free Edition](https://www.databricks.com/learn/free-edition) (Community Edition was retired at the end of 2025)

### Exam Blueprint & Domain Weights

| Domain | Weight | Core Focus Areas |
| :--- | :---: | :--- |
| **1. Databricks Intelligence Platform** | 6% | Lakehouse architecture, Delta Lake fundamentals, compute types & cost models |
| **2. Data Ingestion and Loading** | 21% | Auto Loader, `COPY INTO`, Lakeflow Connect, JDBC/REST, semi-structured data, schema evolution |
| **3. Data Transformation and Modeling** | 22% | Spark SQL & PySpark DataFrames, joins, deduplication, `MERGE INTO`, Medallion architecture, data quality |
| **4. Working with Lakeflow Jobs** | 16% | Multi-task workflows, task dependencies, control flow, triggers, scheduling, parameters |
| **5. Implementing CI/CD** | 10% | Git folders, Declarative Automation Bundles (formerly Asset Bundles), Databricks CLI |
| **6. Troubleshooting, Monitoring & Optimization** | 10% | Spark UI (data skew, shuffle, disk spill), Liquid Clustering, Predictive Optimization, job run history |
| **7. Governance and Security** | 15% | Unity Catalog, managed vs. external tables, permissions, row filters, column masking, ABAC |

### Updated Product Name Cheat Sheet

* **Lakeflow Spark Declarative Pipelines** ← *Delta Live Tables (DLT)*
* **Lakeflow Jobs** ← *Databricks Workflows*
* **Declarative Automation Bundles** ← *Databricks Asset Bundles (DABs)*
* **Git Folders** ← *Databricks Repos*

---

## 2. Day-by-Day Study Plan

### Week 1: Core Fundamentals & Workspace Setup

*Target: Domain 1 (6%) + Foundations for Domain 7*

* **Day 1: Workspace & Lakehouse Basics**
  * \[ \] Sign up for **Databricks Free Edition** and tour the UI (Notebooks, Catalog Explorer, Compute, Jobs).
  * \[ \] Learn the **Lakehouse Architecture** and **Medallion Architecture** (Bronze → Silver → Gold).
* **Day 2: Delta Lake Under the Hood**
  * \[ \] Study how Delta tables store data: Parquet files + `_delta_log/` JSON commits + checkpoints.
  * \[ \] Understand immutability, ACID transactions, and Deletion Vectors.
* **Day 3: Delta SQL Operations & Time Travel**
  * \[ \] Practice `CREATE TABLE`, `INSERT`, `UPDATE`, `DELETE`, and `DESCRIBE HISTORY`.
  * \[ \] Practice Time Travel (`VERSION AS OF`, `TIMESTAMP AS OF`), `RESTORE`, `OPTIMIZE`, and `VACUUM` (7-day default retention).
* **Day 4: Databricks Compute Types**
  * \[ \] Compare **Serverless**, **All-Purpose**, **Job Compute**, and **SQL Warehouses**.
  * \[ \] Learn when to pick each based on cost, startup time, and workload type.
* **Day 5: Week 1 Hands-on Milestone**
  * \[ \] Create a Delta table, run an `INSERT`, `UPDATE`, and accidental `DELETE`, inspect `_delta_log` via `DESCRIBE HISTORY`, and `RESTORE` it to the version before the delete.

---

### Week 2: Batch Ingestion & Semi-Structured Data

*Target: Domain 2 (21% — Part 1)*

* **Day 6: Unity Catalog Volumes & Reading Files**
  * \[ \] Create a Unity Catalog **Volume** and upload sample CSV/JSON files.
  * \[ \] Read raw files directly using Spark SQL (`read_files`) and PySpark (`spark.read`).
* **Day 7: `COPY INTO` for Incremental Batch Loading**
  * \[ \] Practice `COPY INTO` to load files idempotently into a Bronze Delta table.
  * \[ \] Learn `COPY INTO` limitations (best for thousands of files, not millions).
* **Day 8: Semi-Structured Data (JSON, Structs, Arrays)**
  * \[ \] Practice querying nested JSON fields using SQL dot notation (`col.field`) and colon notation (`json_col:field`).
  * \[ \] Practice `from_json()`, `schema_of_json()`, and handling nested arrays.
* **Day 9: Enterprise & External Ingestion**
  * \[ \] Understand **Lakeflow Connect** for managed ingestion from databases and SaaS apps.
  * \[ \] Review JDBC/REST ingestion basics and when to use each ingestion pattern.
* **Day 10: Week 2 Hands-on Milestone**
  * \[ \] Load a batch of nested JSON files from a Volume into a Bronze table using `COPY INTO`, then query and flatten nested fields with SQL.

---

### Week 3: Streaming Ingestion & Auto Loader

*Target: Domain 2 (21% — Part 2)*

* **Day 11: Structured Streaming Basics**
  * \[ \] Understand `readStream`, `writeStream`, checkpoints, and output modes (`append`, `complete`, `update`).
  * \[ \] Understand trigger options, especially `availableNow=True` for cost-effective incremental batch processing.
* **Day 12: Auto Loader (`cloudFiles`) Fundamentals**
  * \[ \] Learn how Auto Loader tracks ingested files using RocksDB state in checkpoints.
  * \[ \] Compare **Directory Listing** mode vs. **File Notification** mode.
* **Day 13: Schema Inference & Schema Hints**
  * \[ \] Configure `cloudFiles.schemaLocation` and `cloudFiles.schemaHints`.
  * \[ \] Understand how Auto Loader handles type inference for JSON/CSV.
* **Day 14: Schema Evolution & Rescued Data**
  * \[ \] Practice `cloudFiles.schemaEvolutionMode`: `addNewColumns`, `rescue`, `failOnNewColumns`, and `none`.
  * \[ \] Inspect the `_rescued_data` column when unexpected or corrupt fields arrive.
* **Day 15: Week 3 Hands-on Milestone**
  * \[ \] Build an Auto Loader pipeline (`availableNow=True`) that ingests a folder of JSON files, then drop a new JSON file with an extra column and verify schema evolution works cleanly.

---

### Week 4: Core Transformations (Spark SQL & PySpark)

*Target: Domain 3 (22% — Part 1)*

* **Day 16: PySpark DataFrame API Essentials**
  * \[ \] Practice `select`, `filter`/`where`, `withColumn`, `withColumnRenamed`, `cast`, and `drop`.
  * \[ \] Practice handling nulls (`na.drop`, `na.fill`, `coalesce`).
* **Day 17: Complex Types & String/Date Functions**
  * \[ \] Practice `explode()`, `explode_outer()`, `flatten()`, and `collect_list()`/`collect_set()`.
  * \[ \] Practice date/timestamp parsing (`to_timestamp`, `date_trunc`, `datediff`).
* **Day 18: Aggregations & Window Functions**
  * \[ \] Practice `groupBy().agg()` in PySpark and `GROUP BY` / `HAVING` in SQL.
  * \[ \] Master window functions (`ROW_NUMBER()`, `RANK()`, `DENSE_RANK()`, `LAG()`, `LEAD()`) with `PARTITION BY` and `ORDER BY`.
* **Day 19: Deduplication & Data Quality**
  * \[ \] Deduplicate Bronze records using `dropDuplicates()` and `ROW_NUMBER()` (keeping the latest record by timestamp).
  * \[ \] Add basic Delta table constraints (`NOT NULL`, `CHECK` constraints).
* **Day 20: Week 4 Hands-on Milestone**
  * \[ \] Transform your Week 3 Bronze table into a clean, deduplicated Silver table with proper data types, flattened arrays, and a `CHECK` constraint.

---

### Week 5: Modeling, Upserts & Declarative Pipelines

*Target: Domain 3 (22% — Part 2)*

* **Day 21: Joins & Broadcast Joins**
  * \[ \] Practice inner, left, right, full outer, left semi, and left anti joins.
  * \[ \] Understand when to use `broadcast()` for small dimension tables.
* **Day 22: `MERGE INTO` & Upserts**
  * \[ \] Write `MERGE INTO` statements for inserts, updates, and deletes in a single atomic transaction.
  * \[ \] Understand SCD Type 1 (overwrite) vs. SCD Type 2 (track history with start/end dates).
* **Day 23: Gold Layer Modeling**
  * \[ \] Design business-level Gold tables (star schema facts/dimensions and pre-aggregated reporting tables).
  * \[ \] Compare views, materialized views, and standard Delta tables for Gold serving.
* **Day 24: Lakeflow Spark Declarative Pipelines (formerly DLT)**
  * \[ \] Learn the difference between **Streaming Tables**, **Materialized Views**, and **Temporary Views**.
  * \[ \] Practice **Expectations** (`EXPECT`, `EXPECT OR DROP`, `EXPECT OR FAIL`) for data quality enforcement.
* **Day 25: Week 5 Hands-on Milestone**
  * \[ \] Complete an end-to-end **Bronze → Silver → Gold** pipeline using `MERGE INTO` for Silver updates and an aggregated Gold summary table.

---

### Week 6: Orchestration & Unity Catalog Governance

*Target: Domain 4 (16%) & Domain 7 (15%)*

* **Day 26: Multi-Task Lakeflow Jobs**
  * \[ \] Create a multi-task **Lakeflow Job** chaining your Bronze, Silver, and Gold notebooks.
  * \[ \] Configure task dependencies (sequential and parallel) and compute settings (Job/Serverless compute).
* **Day 27: Control Flow, Parameters & Triggers**
  * \[ \] Practice passing **job parameters** and **task values** (`dbutils.jobs.taskValues`) between tasks.
  * \[ \] Explore `If/else` conditional tasks, `For each` loops, scheduled cron triggers, and file-arrival triggers.
* **Day 28: Unity Catalog Hierarchy & Managed vs. External Tables**
  * \[ \] Review the 3-level namespace (`catalog.schema.object`) and remember that the Metastore is *not* part of it.
  * \[ \] Drill the exact differences between **Managed** and **External** tables (especially `DROP TABLE` behavior).
* **Day 29: Permissions, Row Filters & Column Masking**
  * \[ \] Practice `GRANT`/`REVOKE` and privilege inheritance (`USE CATALOG` + `USE SCHEMA` + `SELECT`).
  * \[ \] Create a SQL UDF and apply it as a **Column Mask** (for PII) and a **Row Filter**.
  * \[ \] Review **Attribute-Based Access Control (ABAC)** concepts and tags.
* **Day 30: Week 6 Hands-on Milestone**
  * \[ \] Schedule your Bronze → Silver → Gold Lakeflow Job with parameters, then apply least-privilege Unity Catalog grants and a column mask on a sensitive field in your Silver/Gold table.

---

### Week 7: CI/CD & Performance Optimization

*Target: Domain 5 (10%) & Domain 6 (10%)*

* **Day 31: Git Folders & Version Control**
  * \[ \] Connect a GitHub/GitLab repo using **Git folders** (formerly Repos).
  * \[ \] Practice creating a feature branch, committing notebook changes, and merging.
* **Day 32: Databricks CLI & Declarative Automation Bundles**
  * \[ \] Learn the structure of a **Declarative Automation Bundle** (`databricks.yml` with `resources` and `targets` like `dev` and `prod`).
  * \[ \] Review key CLI commands: `databricks bundle validate`, `databricks bundle deploy`, and `databricks bundle run`.
* **Day 33: Reading the Spark UI (Skew, Shuffle, Spill)**
  * \[ \] Learn how to spot **Data Skew** (max task duration >> median task duration).
  * \[ \] Learn how to spot **Excessive Shuffling** (wide transformations) and **Disk Spilling** (memory pressure).
* **Day 34: Liquid Clustering & Predictive Optimization**
  * \[ \] Practice enabling **Liquid Clustering** (`CLUSTER BY`) and understand why it replaces manual partitioning and `ZORDER`.
  * \[ \] Understand **Predictive Optimization** (automated `OPTIMIZE` and `VACUUM` on managed Unity Catalog tables).
* **Day 35: Week 7 Hands-on Milestone**
  * \[ \] Run a skewed join or `groupBy` query, inspect the stage/task metrics in the Spark UI, then alter a Delta table to use `CLUSTER BY` (Liquid Clustering).

---

### Week 8: Timed Mock Exams & Final Review

*Target: Full Exam Readiness*

* **Day 36: Official Exam Guide Audit**
  * \[ \] Read through every bullet point of the official 2026 Exam Guide and flag any unfamiliar terms.
* **Day 37: Timed Mock Exam 1**
  * \[ \] Take a full 45-question practice exam under strict 90-minute exam conditions.
  * \[ \] Log every missed question by Domain and identify *why* the right answer won.
* **Day 38: Targeted Weak-Domain Review**
  * \[ \] Deep-dive into your 2 lowest-scoring domains from Mock Exam 1 using hands-on SQL/PySpark checks.
* **Day 39: Timed Mock Exam 2**
  * \[ \] Take a second full 45-question timed practice exam (aim for **75%+ consistently** across all 7 domains).
* **Day 40: Light Review & Exam Readiness**
  * \[ \] Review your High-Yield Exam Traps (Managed vs. External `DROP`, `USE CATALOG`/`USE SCHEMA`, Auto Loader vs. `COPY INTO`, Job vs. All-Purpose compute, Liquid Clustering).
  * \[ \] Rest up and take the exam!