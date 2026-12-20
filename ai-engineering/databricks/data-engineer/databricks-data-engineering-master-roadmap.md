# Databricks Data Engineering Master Roadmap

> Version 2.0 — December 19, 2026 | 12 phases · 80 lessons · 12 milestones · 1 enterprise banking capstone
>
> Fundamentals first. Certification second. Production engineering throughout.

## 1. Purpose and learning principles

The goal is to become a data engineer capable of explaining, designing, implementing and troubleshooting reliable lakehouse workloads, then prepare for the Databricks Certified Data Engineer Associate exam. This is an independent curriculum, not an official Databricks course. It preserves the revised 80-lesson numbering and integrates the supplied 8-week roadmap, including its concrete APIs, terminology, incremental labs and exam-domain tracking.

**Target learner:** SQL Server/backend/enterprise engineering practitioner learning Databricks from first principles. Use existing relational SQL knowledge to accelerate familiar topics; do not assume distributed SQL behaves like an OLTP database.

**Outcomes**
- Explain object storage, columnar files, Spark scheduling, shuffle and query execution.
- Choose storage, compute, ingestion, transformation and serving patterns with justified trade-offs.
- Implement batch and incremental data flows in SQL and PySpark.
- Understand Delta transactions, recovery, schema handling and file maintenance.
- Build auditable Bronze/Silver/Gold banking datasets, enforce quality and reconcile money.
- Orchestrate, govern, test, monitor, optimize and deploy workloads.
- Trace every published certification objective to study material and practical evidence.

**Study method:** learn → predict behavior → implement → observe → explain results → retain evidence. Lessons 01–75 have no quizzes or knowledge assessments; their labs verify software outcomes, not test the learner. Lessons 76–80 explicitly prepare for the exam.

## 2. Prerequisites and environment

No prior Databricks or Spark required. Helpful: SQL SELECT/JOIN/GROUP BY/window functions, basic relational design, Git and command-line familiarity. Python foundations are taught in lesson 21; before lesson 12, use guided snippets without needing Python mastery.

- Create a personal learning account in [Databricks Free Edition][free], use synthetic data only.
- Set up Git, Python 3 in an isolated virtual environment, and a code editor; install compatible PySpark/Java and Delta versions only when following the official compatibility instructions. Use local Spark for classic Spark UI experiments.
- Use a workspace-provided writable catalog if creating catalogs is unavailable; replace `banking_dev` everywhere with that catalog consistently. Use distinct scratch schemas, volumes and checkpoints for exercises.
- Azure Databricks and ADLS Gen2 are the primary enterprise context; explain analogous S3 and GCS capabilities without assuming identical deployment or IAM models.
- Record workspace edition, cloud, runtime/SQL warehouse version, compute type, access mode and documentation date when executing labs. Never install arbitrary dependencies or enter production credentials.
- Free Edition is serverless-only, quota-limited, with restricted outbound connectivity and administrative capabilities; it is not a production environment. See [limitations][free-limits] and [serverless limitations][serverless]. Classic compute, external locations, multi-user administration, some triggers/connectors, ABAC and system tables may require an approved sandbox or higher entitlement.
- **F** = Free Edition-first lab, subject to permissions/quota and current availability; **L** = local Spark/Python alternative; **E** = enterprise sandbox or documentation-backed design/simulation (mark simulated evidence, not completed live). **F/E** = attempt supported portion in Free Edition and document enterprise extension. For unsupported features, do not silently fabricate output.
- Avoid billable trials until explicitly needed. Use small datasets by default, stop resources, keep retention settings safe, and never run destructive examples against shared or production data.

### Product-name guide

| Older materials | Current terminology / study focus |
|---|---|
| Community Edition | Free Edition (current learning environment; not a drop-in equivalent) |
| Delta Live Tables / DLT | Lakeflow Spark Declarative Pipelines / Spark Declarative Pipelines on Lakeflow |
| Databricks Workflows | Lakeflow Jobs |
| Databricks Asset Bundles | Declarative Automation Bundles |
| Repos | Git folders |
| DBFS root / mounts | Legacy concepts; prefer governed Unity Catalog volumes and external locations |
| Data Intelligence Platform | Databricks platform / Data + AI Platform branding; exam retains its domain name |

## 3. Curriculum at a glance

| Phase | Lessons | Focus | Milestone |
|---|---:|---|---|
| 01 | 01–06 | Data Engineering Fundamentals | M01 source data |
| 02 | 07–12 | Databricks Platform Fundamentals | M02 workspace |
| 03 | 13–20 | Apache Spark Fundamentals & Internals | M03 execution analysis |
| 04 | 21–28 | PySpark & Spark SQL | M04 transformation |
| 05 | 29–36 | Delta Lake Fundamentals & Internals | M05 transactional lake |
| 06 | 37–42 | Lakehouse Architecture & Data Modeling | M06 medallion models |
| 07 | 43–48 | Batch Data Ingestion & Incremental Processing | M07 batch ingestion |
| 08 | 49–56 | Structured Streaming & Auto Loader | M08 streaming ingestion |
| 09 | 57–63 | Lakeflow Pipelines & Workflow Orchestration | M09 automated pipelines |
| 10 | 64–69 | Unity Catalog, Governance & Security | M10 governed access |
| 11 | 70–75 | Performance, Troubleshooting & Production Engineering | M11 production deployment |
| 12 | 76–80 | Data Engineer Associate Certification | M12 readiness |

Each lesson has an explicit prerequisite (lesson numbers imply usable artifacts from preceding work), domain tags, an objective, a detailed syllabus and a practical lab with observable output. The phase reference list is the starting point; validate exact APIs against the current documentation before generating each lesson. The IDs D1–D7 refer to the official domains below; FND denotes supplementary engineering material, not a claimed standalone exam objective.

## 4. Certification baseline and traceability

Verified December 19, 2026 against the [official certification page][cert] and its linked [August 2026 exam guide][guide]. The official guide identifies May 4, 2026 as the exam release date and August 6, 2026 as its update date. Use that revision rather than the older pre-May blueprint; re-open the official page two weeks before sitting the exam.

| Domain ID | Official domain | Weight | Primary phases | Review |
|---|---|---:|---|---|
| D1 | Databricks Intelligence Platform | 6% | 02, 05, 06 | 76 |
| D2 | Data Ingestion and Loading | 21% | 07, 08 | 77 |
| D3 | Data Transformation and Modeling | 22% | 03, 04, 05, 06, 09, 11 | 78 |
| D4 | Working with Lakeflow Jobs | 16% | 09 | 79 |
| D5 | Implementing CI/CD | 10% | 11 | 79 |
| D6 | Troubleshooting, Monitoring, and Optimization | 10% | 03, 05, 09, 11 | 79 |
| D7 | Governance and Security | 15% | 02, 05, 10 | 79 |

45 scored multiple-choice items; up to 10 additional unscored items; 90 minutes total. Fee USD 200 plus applicable taxes; proctored online or at a test center; no required prerequisite, no test aids, six months of relevant practice recommended. Certification lasts two years. SQL appears where practical and Python otherwise. Databricks does not publish the passing cutoff. Exam administration/redelivery details may change; use the current registration page.

### Objective-to-lesson coverage (paraphrased curriculum mapping)

This matrix is our interpretation of the official guide, not a claim that every subtopic is examined or has its own weight. Objective IDs below are local roadmap identifiers; use the guide's pages 3–5 for exact current wording.

| ID | Study objective | Lessons | Evidence |
|---|---|---|---|
| D1.a | Platform architecture, Delta, catalog | 07–08, 11, 29–30 | M02, M05 |
| D1.b | Select compute by workload, constraints, economics | 10, 72 | M02, M11 |
| D2.a | Select batch/stream/incremental and file/connector sources | 06, 43–48, 49–51 | M07, M08 |
| D2.b | Incremental file loads with COPY INTO | 45 | M07 |
| D2.c | Auto Loader discovery and changing schemas | 53–55 | M08 |
| D2.d | Enterprise connector configuration | 47 | M07 |
| D2.e | Notebook JDBC/ODBC/API ingestion and scheduling | 47, 60–62 | M07, M09 |
| D2.f | Compare managed, standard, partner and file connectors | 47, 53, 56 | M07, M08 |
| D2.g | Ingest nested and unstructured source data | 25, 46–47 | M04, M07 |
| D3.a | Bronze cleaning and typed Silver outputs | 22–24, 28, 38 | M04, M06 |
| D3.b | Join varieties, compound keys and set combination | 26 | M04 |
| D3.c | Column/row manipulation and collection expansion | 23–25 | M04 |
| D3.d | Duplicate handling, descriptive statistics, approximate counts | 27 | M04 |
| D3.e | Shuffle, parallelism, memory and broadcast settings; remeasure | 18–20, 70, 72 | M03, M11 |
| D3.f | Gold serving objects and streaming tables | 39, 42, 58 | M06, M09 |
| D3.g | Data validation | 33, 41, 59 | M05, M06, M09 |
| D4.a | Retry, condition, branching and iteration | 62–63 | M09 |
| D4.b | Task types and dependencies (including dashboard/SQL/pipeline) | 60–61 | M09 |
| D4.c | Schedule, arrival and table-change triggers | 62 | M09 |
| D4.d | Compare time- and data-driven triggers | 62 | M09 |
| D5.a | Git branches, commits, pushes and pull requests | 09, 74 | M11 |
| D5.b | Bundle variables/overrides and environment promotion | 75 | M11 |
| D5.c | Package and deploy jobs and declarative pipelines | 75 | M11 |
| D5.d | CLI validation, deployment and management | 74–75 | M11 |
| D6.a | Compare job-run history with baselines | 63, 73 | M09, M11 |
| D6.b | Job DAG health, blockers and failed runs | 60, 63, 73 | M09, M11 |
| D6.c | Diagnose stage skew, shuffle and spill | 20, 70, 73 | M03, M11 |
| D6.d | Liquid clustering and automated maintenance | 36, 71 | M05, M11 |
| D6.e | Startup, dependency conflicts and memory failures | 63, 70, 72–74 | M11 |
| D7.a | Table ownership/lifecycle, creation, modification, conversion | 31, 65 | M05, M10 |
| D7.b | UI/SQL permission management and hierarchies | 64, 66, 68 | M10 |
| D7.c | Group-sensitive row and column visibility | 67 | M10 |
| D7.d | Central tag-based access policies | 67 | M10 |

**Important:** The guide includes DENY in its access-control objective; current [SQL DENY reference][deny] limits the statement to legacy hive_metastore objects (separate from UC ABAC deny policies, which may be preview). Learn the distinction and use supported UC GRANT/REVOKE and policy mechanisms, not invalid SQL. Consult current docs if the exam guide and runtime differ.

## 5. Detailed 80-lesson curriculum

### Phase 01 — Data Engineering Fundamentals (01–06)

**Goal:** Explain data movement, storage and workload patterns before learning platform-specific tools.
**References:** [Spark][spark], [Parquet][parquet], [Azure Databricks][azure], [Delta Lake][delta].

#### Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem

- [ ] Lesson 01 completed
- **Prerequisites:** None
- **Certification relevance:** FND D1
- **Objective:** Explain engineering responsibilities across the data lifecycle.
- **Topics:** Sources, extraction, ingestion, storage, transformation, serving, consumers; lakehouse vs operational systems; data engineers vs analysts/ML engineers; reliability, freshness, governance.
- **Practical lab & evidence:** L: Draw a banking transaction lifecycle from core SQL Server to analytics. Label ownership, latency and failure points; save architecture.md.

#### Lesson 02 — OLTP, OLAP, Batch & Streaming Processing

- [ ] Lesson 02 completed
- **Prerequisites:** 01
- **Certification relevance:** FND D2
- **Objective:** Distinguish transactional requests from analytical and event-driven workloads.
- **Topics:** ACID vs analytical scans; workload grain, throughput, latency; bounded vs unbounded data; event vs processing time; batch, micro-batch, streaming; freshness trade-offs.
- **Practical lab & evidence:** L: Generate 100 transactions and summarize by day; compare a single-account lookup with a full-day group-by and sketch stream arrival.

#### Lesson 03 — Databases, Data Warehouses, Data Lakes & Lakehouses

- [ ] Lesson 03 completed
- **Prerequisites:** 01–02
- **Certification relevance:** FND D1
- **Objective:** Choose storage architecture by access pattern and governance needs.
- **Topics:** Row vs column storage; OLTP database, EDW, data mart, lake, lakehouse; schema-on-read/write; separation of compute/storage; analytical consistency; compare SQL Server, Synapse and Databricks.
- **Practical lab & evidence:** L: Create a decision matrix for operational ledger, archival events, BI and data science; justify four storage selections.

#### Lesson 04 — Cloud Object Storage Architecture: ADLS, S3 & GCS

- [ ] Lesson 04 completed
- **Prerequisites:** 03
- **Certification relevance:** FND D1 D2
- **Objective:** Explain why object storage differs from local disks and database pages.
- **Topics:** Buckets/containers, objects/keys, prefixes, hierarchical namespace, ABFS/ABFSS, request overhead, auth, listing, immutable data files, lifecycle, regions; consistency and rename semantics vary by provider.
- **Practical lab & evidence:** L/E: Simulate an object prefix with date-partitioned files; inventory objects and sizes; draw Azure identity and storage access; compare cloud request patterns.

#### Lesson 05 — Data File Formats: CSV, JSON, Avro, Parquet & ORC Internals

- [ ] Lesson 05 completed
- **Prerequisites:** 04
- **Certification relevance:** FND D2
- **Objective:** Choose file formats based on schema, compression and scan patterns.
- **Topics:** Delimited vs nested formats; Avro row-oriented serialization; Parquet row groups, column chunks, pages, encodings, metadata/statistics and predicate pushdown; ORC stripes; file sizes and compression.
- **Practical lab & evidence:** L: Generate the same records in CSV/JSON/Parquet; inspect Parquet metadata and compare stored bytes/selected column reads.

#### Lesson 06 — ETL, ELT, CDC, Incremental Processing & Pipeline Fundamentals

- [ ] Lesson 06 completed
- **Prerequisites:** 01–05
- **Certification relevance:** FND D2 D3
- **Objective:** Design replayable data movement with explicit source boundaries.
- **Topics:** ETL vs ELT; full snapshot, incremental high-water mark, log CDC, delete events; ingestion IDs, replay, source checkpoints, duplicate handling, schema contract, audit and reconciliation.
- **Practical lab & evidence:** L: Generate six synthetic source datasets and dated batches; rerun an idempotent load and record unchanged counts. Complete M01.


### Phase 02 — Databricks Platform Fundamentals (07–12)

**Goal:** Understand workspace, compute, storage and governance primitives.
**References:** [Platform][docs], [Azure][azure], [Free Edition][free-limits].

#### Lesson 07 — Introduction to Databricks & the Data Intelligence Platform

- [ ] Lesson 07 completed
- **Prerequisites:** 01–06
- **Certification relevance:** D1
- **Objective:** Identify components and how they form a data platform.
- **Topics:** Workspace, Spark, Delta, Photon, SQL warehouse, Unity Catalog, Lakeflow Connect/Jobs/Pipelines; platform vs open-source projects; product rename history; platform use cases.
- **Practical lab & evidence:** F: Create Free Edition account, inventory UI and map each component to a banking workload.

#### Lesson 08 — Databricks Internal Architecture: Control Plane, Compute Plane & Storage

- [ ] Lesson 08 completed
- **Prerequisites:** 07
- **Certification relevance:** D1
- **Objective:** Trace a request from notebook to storage and results.
- **Topics:** Account/workspace, control plane, classic vs serverless compute plane, cloud data plane, workspace boundaries, cloud identity/network paths; compare Azure/AWS/GCP; shared responsibility.
- **Practical lab & evidence:** F/E: Annotate architecture with notebook request, managed data and identity boundaries; distinguish observable vs conceptual components.

#### Lesson 09 — Workspace, Notebooks, Git Folders & Databricks Utilities

- [ ] Lesson 09 completed
- **Prerequisites:** 07–08
- **Certification relevance:** D1 D5
- **Objective:** Develop reproducible notebooks and understand source control.
- **Topics:** Workspace folders, cells, SQL/Python magics, widgets, notebook state, Git folders, commit/branch, dbutils.fs/widgets/secrets, workspace files vs volume files, scoped dependencies.
- **Practical lab & evidence:** F: Create and run a parameterized notebook; commit/export it to a practice repository; demonstrate rerun from a clean session.

#### Lesson 10 — Databricks Compute Types, Runtime, Serverless & Cost Models

- [ ] Lesson 10 completed
- **Prerequisites:** 08–09
- **Certification relevance:** D1
- **Objective:** Select compute for exploration, ETL and concurrent SQL BI.
- **Topics:** Classic all-purpose and job compute, serverless notebooks/jobs, SQL warehouse types, runtime/LTS, access modes, worker/driver, autoscaling, startup/autostop, DBUs and cloud infrastructure costs; restrictions.
- **Practical lab & evidence:** F/E: Execute a small SQL workload and notebook; compare three compute configurations in a decision record, using documented costs rather than assumed prices.

#### Lesson 11 — Unity Catalog Fundamentals: Catalogs, Schemas, Tables & Volumes

- [ ] Lesson 11 completed
- **Prerequisites:** 09
- **Certification relevance:** D1 D7
- **Objective:** Navigate governed object hierarchy and distinguish tables from files.
- **Topics:** Metastore, catalog.schema.object, Catalog Explorer, managed/external objects, volumes and /Volumes paths, namespace context, storage credentials preview, legacy DBFS and mounts.
- **Practical lab & evidence:** F: Create or reuse writable catalog, create schemas and managed volume; upload sample file; inspect object details and current context.

#### Lesson 12 — Databricks Development Environment & First End-to-End Pipeline

- [ ] Lesson 12 completed
- **Prerequisites:** 09–11
- **Certification relevance:** D1 D2 D3
- **Objective:** Connect basic file reading, transformation and table creation.
- **Topics:** Notebook execution, basic spark.read and SQL SELECT, explicit data location, CREATE TABLE/CTAS, display, simple filter, persistence, run parameters, save results.
- **Practical lab & evidence:** F: Read M01 CSV/JSON from volume; create a small Delta table, query count and amount; save notebook and baseline output. Complete M02.


### Phase 03 — Apache Spark Fundamentals & Internals (13–20)

**Goal:** Understand distributed query execution beyond syntax.
**References:** [Spark][spark], [PySpark][pyspark], [serverless][serverless], [serverless best practices][serverless-best].

#### Lesson 13 — Introduction to Apache Spark & Distributed Computing

- [ ] Lesson 13 completed
- **Prerequisites:** 06,12
- **Certification relevance:** FND D1
- **Objective:** Explain distributed data processing and its overheads.
- **Topics:** Spark versus single-node scripts and SQL Server; data parallelism, partitioned input, fault tolerance, Spark SQL, Structured Streaming, ML; scale-up/out; network and serialization trade-offs.
- **Practical lab & evidence:** L/F: Compare single-machine Python aggregation to Spark DataFrame aggregation; note startup overhead and equal outputs.

#### Lesson 14 — Spark Architecture: Driver, Executors & Cluster Management

- [ ] Lesson 14 completed
- **Prerequisites:** 13
- **Certification relevance:** FND D6
- **Objective:** Explain responsibility of each execution component.
- **Topics:** Driver, executors, cores, memory, cluster managers, resource negotiation, executor failures, heartbeat, serialization, Spark Connect client/server boundary.
- **Practical lab & evidence:** L: Run local Spark with multiple cores; inspect session/environment and draw driver/executor communication; explain local mode is not a multi-node cluster.

#### Lesson 15 — RDDs, DataFrames, Datasets & SparkSession

- [ ] Lesson 15 completed
- **Prerequisites:** 14
- **Certification relevance:** FND D3
- **Objective:** Choose abstraction and understand schema-aware optimization.
- **Topics:** RDD lineage and resilience; typed Dataset (Scala/Java), DataFrame, Catalyst integration, SparkSession; Python API limitations, Spark Connect and serverless RDD restrictions.
- **Practical lab & evidence:** L/F: Build range and structured DataFrame, query same data through temp view; in local Spark contrast RDD map with DataFrame expression.

#### Lesson 16 — Lazy Evaluation, Transformations, Actions & DAGs

- [ ] Lesson 16 completed
- **Prerequisites:** 15
- **Certification relevance:** FND D3
- **Objective:** Predict when work runs and when materialization occurs.
- **Topics:** Lazy plans, actions count/show/collect/write, transformations, narrow/wide dependencies, lineage, recomputation, persist/cache and unpersist, safe collect limits.
- **Practical lab & evidence:** L/F: Chain transformations and explain before action; run count twice; use supported cache in local Spark and compare repeated metrics.

#### Lesson 17 — Spark Jobs, Stages, Tasks & Scheduling

- [ ] Lesson 17 completed
- **Prerequisites:** 16
- **Certification relevance:** FND D6
- **Objective:** Relate logical work to jobs, stage boundaries and task partitioning.
- **Topics:** Jobs triggered by actions, DAG scheduler, task scheduler, shuffle stage dependencies, task retries, attempts, locality, speculative execution, task parallelism.
- **Practical lab & evidence:** L: Run filter/groupBy and inspect Spark UI jobs/stages/tasks. Explain why stage count is query-dependent; use serverless query profile for alternative.

#### Lesson 18 — Partitioning, Repartitioning, Coalesce & Shuffle Internals

- [ ] Lesson 18 completed
- **Prerequisites:** 17
- **Certification relevance:** D3 D6
- **Objective:** Predict and reduce network movement without sacrificing correctness.
- **Topics:** Input/file partitions vs table partitioning; repartition/coalesce, hash/range distribution, exchange, shuffle read/write, spark.sql.shuffle.partitions, spark.default.parallelism, skew and small files.
- **Practical lab & evidence:** L: Compare partition counts and shuffle bytes with two settings; record plan, duration and result equality. Distinguish fixed runtime configuration from serverless managed settings.

#### Lesson 19 — Catalyst Optimizer, Logical Plans & Physical Execution Plans

- [ ] Lesson 19 completed
- **Prerequisites:** 16–18
- **Certification relevance:** FND D3 D6
- **Objective:** Read Spark plans with the same rigor as SQL Server execution plans.
- **Topics:** Parsed/analyzed/optimized logical plans; relation binding, predicate pushdown, projection pruning, join choice, physical exchanges, estimates, code generation, AQE and executed plan.
- **Practical lab & evidence:** F/L: Compare explain extended/formatted for filter and join queries; identify Exchange, scan, join and pushed filter; distinguish estimated from observed metrics.

#### Lesson 20 — Spark UI, Execution Metrics & Distributed Query Diagnostics

- [ ] Lesson 20 completed
- **Prerequisites:** 17–19
- **Certification relevance:** D6
- **Objective:** Interpret stage metrics and develop a repeatable investigation method.
- **Topics:** Job/stage/task tabs; input/output, duration distribution, shuffle, spill, GC; query profiles, bottleneck versus correlation, critical path, plan comparison, baseline variability.
- **Practical lab & evidence:** L/F: Induce small controlled skew in test data; record stage/task distribution from local/classic UI or query profile on serverless; write evidence-backed hypothesis. Complete M03.


### Phase 04 — PySpark & Spark SQL (21–28)

**Goal:** Implement clean, correct and maintainable transformations in both interfaces.
**References:** [PySpark][pyspark], [Spark SQL][spark-sql], [Databricks docs][docs].

#### Lesson 21 — Python Fundamentals for Data Engineering

- [ ] Lesson 21 completed
- **Prerequisites:** 06,12
- **Certification relevance:** FND
- **Objective:** Write maintainable Python for pipeline logic.
- **Topics:** Types, lists/dicts/sets/tuples, comprehensions, functions, modules, typing, exceptions, context managers, venv, Decimal and timezone-aware datetime; avoid row-wise Python loops for distributed processing.
- **Practical lab & evidence:** L: Build deterministic generator for synthetic customers and transactions plus validation helpers; save source and assertions.

#### Lesson 22 — DataFrame API, Schemas, Data Types & Type Coercion

- [ ] Lesson 22 completed
- **Prerequisites:** 15,21
- **Certification relevance:** D3
- **Objective:** Model typed data correctly and avoid implicit conversion surprises.
- **Topics:** StructType/StructField, nullable metadata, primitive/complex types, decimal precision/scale, date/timestamp, explicit vs inferred schema, ANSI errors, try_cast, type widening.
- **Practical lab & evidence:** F: Read raw transactions with explicit schema; compare inferred types and malformed inputs; record accepted/rejected rows and decimal results.

#### Lesson 23 — DataFrame Transformations, Filtering, Casting & Null Handling

- [ ] Lesson 23 completed
- **Prerequisites:** 22
- **Certification relevance:** D3
- **Objective:** Convert messy Bronze rows into typed Silver records.
- **Topics:** select/selectExpr, alias, filter/where, withColumn/withColumnRenamed, drop, cast, split, when, fill/drop nulls, coalesce, null-safe equality, three-valued logic and CASE.
- **Practical lab & evidence:** F: Clean missing account IDs, invalid amounts and whitespace in both SQL and PySpark; compare canonical row sets and quarantine counts.

#### Lesson 24 — String, Numeric, Date & Timestamp Functions

- [ ] Lesson 24 completed
- **Prerequisites:** 23
- **Certification relevance:** D3
- **Objective:** Normalize financial fields and temporal keys reproducibly.
- **Topics:** trim, regexp_replace/extract, split, substring, round/bround, decimal overflow, to_timestamp, try_to_timestamp, date_trunc, datediff, session timezone, DST, UTC versus business date.
- **Practical lab & evidence:** F: Normalize currency and timestamps; verify midnight boundary for Asia/Singapore and exact amount totals; retain rejected malformed dates.

#### Lesson 25 — Complex Data Types: Arrays, Structs, Maps, JSON & VARIANT

- [ ] Lesson 25 completed
- **Prerequisites:** 22–24
- **Certification relevance:** D2 D3
- **Objective:** Transform nested payloads while preserving grain.
- **Topics:** Struct dot access, JSON/VARIANT colon paths where applicable, from_json, schema_of_json, parse_json, explode/explode_outer, flatten, map access, collect_list/collect_set, order and null semantics.
- **Practical lab & evidence:** F: Flatten transaction line items and retain parents with empty arrays; prove row multiplication is intentional and reconcile item totals.

#### Lesson 26 — Joins, Semi Joins, Anti Joins & Broadcast Joins

- [ ] Lesson 26 completed
- **Prerequisites:** 23,25
- **Certification relevance:** D3
- **Objective:** Combine datasets without accidental fan-out or data loss.
- **Topics:** Inner/left/right/full/cross/semi/anti, multi-key joins, null-safe conditions, broadcast hints, join cardinality, union vs union all, PySpark union/unionByName, alignment by name and type.
- **Practical lab & evidence:** F: Enrich transactions with accounts and FX rates; detect orphans via anti join; compare union/dedup and assert one match per fact.

#### Lesson 27 — Aggregations, Window Functions & Deterministic Deduplication

- [ ] Lesson 27 completed
- **Prerequisites:** 24,26
- **Certification relevance:** D3
- **Objective:** Produce stable aggregate and deduplication results.
- **Topics:** groupBy/agg, GROUP BY/HAVING, count vs count distinct, approx_count_distinct, mean, summary/describe, row_number/rank/dense_rank, lag/lead, frames, dropDuplicates versus total-order winner selection.
- **Practical lab & evidence:** F: Deduplicate by event ID and version with deterministic tie-breaker; aggregate by currency/day; compare approximate and exact customer counts.

#### Lesson 28 — DataFrame Read/Write Operations, Save Modes, UDFs & Testing

- [ ] Lesson 28 completed
- **Prerequisites:** 22–27
- **Certification relevance:** D3
- **Objective:** Persist transformation outputs safely and validate behavior.
- **Topics:** Reader/writer options, append/overwrite/error/ignore semantics where supported, saveAsTable/insertInto differences, partitioning, SQL/Python UDFs vs built-ins, unit/integration fixtures, schema and output assertions.
- **Practical lab & evidence:** F/L: Write distinct scratch Silver candidates, rerun safe writes, test null/cast/fan-out and decimal invariants; compare SQL/Python outputs. Complete M04.


### Phase 05 — Delta Lake Fundamentals & Internals (29–36)

**Goal:** Explain transactional storage, recovery and data layout.
**References:** [Delta Lake][delta], [Databricks docs][docs], [conversion][convert].

#### Lesson 29 — Introduction to Delta Lake & ACID Transactions

- [ ] Lesson 29 completed
- **Prerequisites:** 05,12,28
- **Certification relevance:** D1 D3
- **Objective:** Explain how Delta adds a transactional table abstraction to Parquet.
- **Topics:** ACID, atomic commits, consistent snapshots, durability, metadata, object storage challenges, read/write protocol, Delta vs raw Parquet vs Iceberg at conceptual level.
- **Practical lab & evidence:** F/L: Compare append and delete behavior for raw Parquet and Delta; verify table reads agree with committed state.

#### Lesson 30 — Delta Transaction Log, Snapshots, Checkpoints & File Immutability

- [ ] Lesson 30 completed
- **Prerequisites:** 29
- **Certification relevance:** D1 FND
- **Objective:** Reconstruct a snapshot conceptually from transaction actions.
- **Topics:** _delta_log, numbered JSON commits, add/remove actions, metadata/protocol, checkpoints, version replay, log cleanup, immutable file replacement, tombstones; Delta checkpoint vs streaming checkpoint.
- **Practical lab & evidence:** L: Write three versions to a local Delta path, inspect log actions and reconstruct active files; on UC use DESCRIBE HISTORY rather than bypassing managed storage.

#### Lesson 31 — Delta Table Creation, Managed Tables & External Tables

- [ ] Lesson 31 completed
- **Prerequisites:** 29–30,11
- **Certification relevance:** D1 D7
- **Objective:** Choose and inspect table ownership/lifecycle.
- **Topics:** CREATE TABLE, CTAS, CREATE OR REPLACE, IF NOT EXISTS, USING DELTA, LOCATION, DESCRIBE DETAIL/EXTENDED, catalog vs physical data, external table ownership, DROP/UNDROP conditions.
- **Practical lab & evidence:** F/E: Create a managed scratch table; inspect metadata; enterprise-only compare external table DROP with data preservation and document recovery.

#### Lesson 32 — INSERT, UPDATE, DELETE, MERGE & Deletion Vectors

- [ ] Lesson 32 completed
- **Prerequisites:** 31,27
- **Certification relevance:** D3
- **Objective:** Apply atomic changes with unambiguous source keys.
- **Topics:** DML, matched/not matched clauses, duplicate source matches, delete conditions, merge schema behavior, file rewrites vs deletion vectors, compatibility, idempotent version-based upsert.
- **Practical lab & evidence:** F: Apply transaction corrections and deletes with deduplicated MERGE source; replay twice and show unchanged rows and amounts.

#### Lesson 33 — Schema Enforcement, Schema Evolution & Table Constraints

- [ ] Lesson 33 completed
- **Prerequisites:** 22,32
- **Certification relevance:** D3
- **Objective:** Prevent unintended schema drift while allowing reviewed changes.
- **Topics:** Write-time enforcement, explicit ALTER, mergeSchema, evolution versus overwriteSchema, nullability, NOT NULL/CHECK, informational PK/FK constraints, compatibility and defaults.
- **Practical lab & evidence:** F: Reject malformed amount and missing ID, evolve an approved nullable field, verify rejection and preserved history.

#### Lesson 34 — Time Travel, DESCRIBE HISTORY, RESTORE & VACUUM

- [ ] Lesson 34 completed
- **Prerequisites:** 30–33
- **Certification relevance:** D1 D3
- **Objective:** Recover a table and explain retention boundaries.
- **Topics:** VERSION AS OF/TIMESTAMP AS OF, operation history vs raw log, RESTORE commits, VACUUM dry-run where supported, deleted-file vs log retention, typical 7-day file retention, recovery limitations, streaming impacts.
- **Practical lab & evidence:** F: Delete a known test row, inspect history, query prior version, restore and reconcile; use dry-run only or describe VACUUM if unavailable.

#### Lesson 35 — Delta Concurrency, Isolation, Protocols & Table Features

- [ ] Lesson 35 completed
- **Prerequisites:** 30–34
- **Certification relevance:** FND D1
- **Objective:** Predict conflicts and compatibility implications.
- **Topics:** Optimistic concurrency, read snapshot/validate/commit, WriteSerializable vs Serializable semantics, conflict retries, row-level concurrency conditions, reader/writer protocol and table features.
- **Practical lab & evidence:** L/E: Simulate two conflicting updates with a versioned scratch table or trace; document retry vs manual resolution and protocol compatibility.

#### Lesson 36 — OPTIMIZE, Compaction, Data Skipping, Z-ORDER & Liquid Clustering

- [ ] Lesson 36 completed
- **Prerequisites:** 30,35,19
- **Certification relevance:** D6
- **Objective:** Choose file layout improvements and verify actual scan reduction.
- **Topics:** Small files, compaction, stats and data skipping, partition pruning, OPTIMIZE, ZORDER, liquid clustering and CLUSTER BY, eligibility and migration; predictive optimization preview.
- **Practical lab & evidence:** F/E: Compare scan file/byte metrics before and after eligible compaction/clustering; don't combine incompatible layout modes. Complete M05.


### Phase 06 — Lakehouse Architecture & Data Modeling (37–42)

**Goal:** Design analytical data products with explicit contracts and financial correctness.
**References:** [Databricks docs][docs], [Delta][delta], [Lakeflow][lakeflow].

#### Lesson 37 — Lakehouse Architecture & Storage/Compute Separation

- [ ] Lesson 37 completed
- **Prerequisites:** 03,08,29
- **Certification relevance:** D1 FND
- **Objective:** Design logical and physical platform boundaries.
- **Topics:** Lakehouse versus EDW/lake; open formats, governed catalog, decoupled compute, ingestion/BI/ML, workload isolation, lineage and cost; compare centralized and domain-owned architecture.
- **Practical lab & evidence:** L: Draw banking platform context and deployment diagram; document ownership, serving needs and isolation decisions.

#### Lesson 38 — Medallion Architecture: Bronze, Silver & Gold

- [ ] Lesson 38 completed
- **Prerequisites:** 37,28,32
- **Certification relevance:** D3
- **Objective:** Assign clear responsibilities to data layers.
- **Topics:** Bronze raw fidelity and metadata, Silver types/dedup/conformance, Gold business grain and aggregates, replay boundaries, multiple Gold products, quarantine, medallion not mandatory physical pattern.
- **Practical lab & evidence:** F: Materialize Bronze/Silver/Gold for transactions; trace a source event to daily aggregate and prove invalid inputs are excluded.

#### Lesson 39 — Dimensional Modeling, Facts, Dimensions & Grain

- [ ] Lesson 39 completed
- **Prerequisites:** 38
- **Certification relevance:** D3 FND
- **Objective:** Model analytics without double-counting money.
- **Topics:** Transaction, periodic and accumulating snapshot facts; natural/surrogate keys, dimensions, star vs snowflake, conformed dimensions, additive/semi-additive/nonadditive metrics, currency grain.
- **Practical lab & evidence:** F: Build dim_customer, dim_account and fact_transaction; validate foreign key relationships and safe measures by currency.

#### Lesson 40 — Slowly Changing Dimensions: SCD Type 1 & Type 2

- [ ] Lesson 40 completed
- **Prerequisites:** 32,39
- **Certification relevance:** D3 FND
- **Objective:** Preserve customer attribute history with deterministic validity.
- **Topics:** Business key, surrogate key, Type 1 overwrite, Type 2 intervals and current flag, effective time vs arrival, CDC ordering, late changes, as-of join, no overlapping intervals.
- **Practical lab & evidence:** F: Apply customer address/version changes; assert single current record, no interval overlap and correct historical fact lookup.

#### Lesson 41 — Data Quality, Data Contracts, Validation & Reconciliation

- [ ] Lesson 41 completed
- **Prerequisites:** 33,38–40
- **Certification relevance:** D3
- **Objective:** Define checks that detect data loss and financial inconsistencies.
- **Topics:** Completeness, validity, uniqueness, referential quality, freshness, constraints vs pipeline expectations, schema contract, reason codes, tolerance, source/sink reconciliation, alerts.
- **Practical lab & evidence:** F: Inject invalid FX, duplicate and orphan rows; verify quarantine ledger and accepted + rejected accounting, exact currency control totals.

#### Lesson 42 — Gold Serving Models: Delta Tables, Views & Materialized Views

- [ ] Lesson 42 completed
- **Prerequisites:** 39–41
- **Certification relevance:** D3
- **Objective:** Choose serving objects by freshness, materialization and consumption.
- **Topics:** Views vs persisted Delta tables vs materialized views vs streaming tables, refresh policies, incremental eligibility, authorized access, BI grain and latency, query warehouse.
- **Practical lab & evidence:** F/E: Create equivalent daily summary table and view; create materialized view when eligible; compare refresh/read behavior and evidence. Complete M06.


### Phase 07 — Batch Data Ingestion & Incremental Processing (43–48)

**Goal:** Choose ingestion methods and implement repeatable source-to-Bronze loading.
**References:** [Auto Loader][autoloader], [Databricks docs][docs], [Azure][azure].

#### Lesson 43 — Unity Catalog Volumes, File Paths & File Ingestion

- [ ] Lesson 43 completed
- **Prerequisites:** 11,38
- **Certification relevance:** D2 D7
- **Objective:** Land and access governed unstructured data.
- **Topics:** Managed/external volumes, /Volumes/catalog/schema/volume path, upload/API, object storage paths, file discovery and metadata, READ/WRITE VOLUME, supported file formats.
- **Practical lab & evidence:** F: Land raw CSV, JSON, Parquet and a synthetic text document in volume; list metadata and record provenance.

#### Lesson 44 — Spark File Readers, read_files() & Schema Inference

- [ ] Lesson 44 completed
- **Prerequisites:** 43,22
- **Certification relevance:** D2
- **Objective:** Read files predictably with SQL and Python.
- **Topics:** spark.read.format/options/load, read_files, header/delimiter/multiline, explicit/inferred schema, format and timestamp options, partition discovery, _metadata, corrupt record mode.
- **Practical lab & evidence:** F: Load multiple files with explicit fields and metadata; compare SQL and PySpark results; demonstrate wrong schema or delimiter failure safely.

#### Lesson 45 — COPY INTO, Incremental Batch Loading & Idempotency

- [ ] Lesson 45 completed
- **Prerequisites:** 44,31
- **Certification relevance:** D2
- **Objective:** Implement repeatable incremental file loads and understand limitations.
- **Topics:** COPY INTO target FROM volume/object path, format options, pattern, validation, previously loaded file tracking, force reload risk, changed filenames and duplicates, choose vs Auto Loader.
- **Practical lab & evidence:** F: COPY INTO a Bronze table, rerun unchanged paths, add one file then rerun; record file and row counts, business dedup distinction.

#### Lesson 46 — JSON Parsing, Nested Data & Corrupt Record Handling

- [ ] Lesson 46 completed
- **Prerequisites:** 25,44
- **Certification relevance:** D2 D3
- **Objective:** Preserve raw payloads and parse nested records safely.
- **Topics:** Multiline JSON/NDJSON, struct/array/map, from_json/schema_of_json, VARIANT extraction, raw text, permissive/failfast, corrupt vs rescued data, schema drift and flattening grain.
- **Practical lab & evidence:** F: Load nested JSON and malformed files; parse and quarantine invalid rows, retain raw text and metadata.

#### Lesson 47 — JDBC, ODBC, REST APIs, SaaS Sources & Lakeflow Connect

- [ ] Lesson 47 completed
- **Prerequisites:** 43–46
- **Certification relevance:** D2
- **Objective:** Select connector and extraction mode for enterprise sources.
- **Topics:** JDBC partition bounds/predicates/connection limits; ODBC client trade-offs; REST pagination/retry/rate limits/auth; Lakeflow Connect standard/managed connectors and partner options; snapshots, CDC, unstructured files; catalog landing, scheduling, network/permissions.
- **Practical lab & evidence:** L/E: Simulate SQL Server source via local relational data and paginated API fixtures; design managed connector config and compare cost/latency/volume/governance; live connector only in approved sandbox.

#### Lesson 48 — Change Data Capture, Delta Change Data Feed & Incremental MERGE

- [ ] Lesson 48 completed
- **Prerequisites:** 32,40,45–47
- **Certification relevance:** D2 D3
- **Objective:** Process ordered changes without duplicate updates or lost deletes.
- **Topics:** Source CDC vs Delta CDF, enablement, _change_type/_commit_version, pre/post images, retention, high-water marks, late events, inserts/updates/deletes, replay and reconciliation.
- **Practical lab & evidence:** F: Enable CDF on scratch source, apply updates/deletes, consume version range and MERGE to target; replay and reconcile. Complete M07.


### Phase 08 — Structured Streaming & Auto Loader (49–56)

**Goal:** Understand incremental processing state and build recoverable file ingestion.
**References:** [Spark streaming][streaming], [Auto Loader][autoloader], [serverless limitations][serverless].

#### Lesson 49 — Streaming Data Processing Fundamentals

- [ ] Lesson 49 completed
- **Prerequisites:** 02,06,48
- **Certification relevance:** D2 FND
- **Objective:** Choose streaming semantics and understand failure boundaries.
- **Topics:** Bounded/unbounded sources, events, ordering, offsets, batch size, throughput/freshness, duplicates, late arrival, at-least-once/exactly-once scopes, Kafka/Event Hubs concepts.
- **Practical lab & evidence:** L: Generate timestamped out-of-order event batches; show arrival vs event ordering and identify duplicate IDs.

#### Lesson 50 — Structured Streaming Architecture, Micro-Batches & Output Modes

- [ ] Lesson 50 completed
- **Prerequisites:** 49,15–18
- **Certification relevance:** D2
- **Objective:** Explain incremental query execution and compatible sink modes.
- **Topics:** readStream/writeStream, source/sink, offsets/progress, micro-batches, append/update/complete depending on aggregation and sink, stateless/stateful queries, restart.
- **Practical lab & evidence:** F/L: Run supported file-to-Delta stream in append mode; compare conceptual or local output modes for aggregation; capture progress.

#### Lesson 51 — Streaming Triggers, Checkpoints, Recovery & AvailableNow

- [ ] Lesson 51 completed
- **Prerequisites:** 50
- **Certification relevance:** D2
- **Objective:** Resume ingestion safely and select triggers by latency and compute.
- **Topics:** AvailableNow, processing-time/continuous where supported, deprecated Once, checkpoint offsets/commits/state, separate paths, incompatible query changes, maxFiles/BytesPerTrigger, replay.
- **Practical lab & evidence:** F: Execute availableNow=True, add new file and restart with same checkpoint; confirm only new input; demonstrate fresh checkpoint risk on scratch target.

#### Lesson 52 — Event Time, Processing Time, Watermarks & Stateful Processing

- [ ] Lesson 52 completed
- **Prerequisites:** 50–51
- **Certification relevance:** FND D2 D3
- **Objective:** Handle late data with explicit time and state policies.
- **Topics:** Event vs processing timestamp, event windows, watermarks, state store, dedup within watermarks where supported, state eviction, stream-stream join constraints, trade-offs and late-event handling.
- **Practical lab & evidence:** L/F: Use deterministic out-of-order stream with window and watermark; observe accepted/late records and state metrics; separate financial corrections from analytical cutoff.

#### Lesson 53 — Auto Loader Architecture, cloudFiles & File Discovery

- [ ] Lesson 53 completed
- **Prerequisites:** 43,51
- **Certification relevance:** D2
- **Objective:** Choose Auto Loader discovery method and explain durable file tracking.
- **Topics:** cloudFiles source/format, supported paths and files, directory listing, file notification, managed file events where supported, RocksDB metadata state, checkpoint and schema paths, scaling vs COPY INTO.
- **Practical lab & evidence:** F/E: Build cloudFiles stream using volume and supported discovery; document external file-event prerequisites and compare costs/latency.

#### Lesson 54 — Auto Loader Schema Inference, Schema Hints & Schema Evolution

- [ ] Lesson 54 completed
- **Prerequisites:** 53,33
- **Certification relevance:** D2
- **Objective:** Configure ingestion schema and anticipate restart behavior.
- **Topics:** cloudFiles.schemaLocation, schemaHints, inferColumnTypes, sampling, initial schema, addNewColumns/rescue/failOnNewColumns/none modes; schema enforcement, restart on new fields, runtime-specific widening.
- **Practical lab & evidence:** F: Add JSON batch with extra column; observe schema evolution/restart and verify original records survive; repeat with rescue.

#### Lesson 55 — Rescued Data, Error Handling, Restart & Backfill Strategies

- [ ] Lesson 55 completed
- **Prerequisites:** 54,46
- **Certification relevance:** D2 D6
- **Objective:** Investigate incompatible fields without discarding evidence.
- **Topics:** _rescued_data versus corrupt record, unexpected types/case, schema drift alerting, ingest metadata, malformed JSON, backfill and includeExistingFiles, checkpoint isolation, failure/restart.
- **Practical lab & evidence:** F: Inject incompatible amount type and malformed field; persist rescued payload, repair under documented policy and reconcile counts.

#### Lesson 56 — Production Streaming Reliability, Idempotency & End-to-End Lab

- [ ] Lesson 56 completed
- **Prerequisites:** 49–55
- **Certification relevance:** D2 D3 FND
- **Objective:** Design reliable replay from source to Silver.
- **Topics:** Delivery vs sink exactly-once semantics, business dedup, foreachBatch at-least-once and idempotent MERGE, batch IDs, checkpoint recovery, version ordering, alerts/backpressure, rate limits, retention.
- **Practical lab & evidence:** F: Complete Auto Loader-to-Bronze-to-Silver flow; rerun and simulate interrupted/replayed batch; assert no duplicate transactions or amount drift. Complete M08.


### Phase 09 — Lakeflow Pipelines & Workflow Orchestration (57–63)

**Goal:** Build declarative data pipelines and reliable multi-task jobs.
**References:** [Lakeflow][lakeflow], [Databricks docs][docs], [serverless][serverless].

#### Lesson 57 — Lakeflow Ecosystem & Declarative Pipeline Fundamentals

- [ ] Lesson 57 completed
- **Prerequisites:** 38,56
- **Certification relevance:** D3 D4
- **Objective:** Distinguish managed ingestion, declarative transformations and orchestration.
- **Topics:** Lakeflow Connect vs Spark Declarative Pipelines vs Jobs; imperative vs declarative, SQL/Python declarations, flows, dependency graph, triggered vs continuous modes, development and production update behavior.
- **Practical lab & evidence:** F: Define minimal two-node pipeline over Bronze file source; inspect dependency graph and run update.

#### Lesson 58 — Streaming Tables, Materialized Views & Temporary Views

- [ ] Lesson 58 completed
- **Prerequisites:** 42,50,57
- **Certification relevance:** D3
- **Objective:** Choose correct pipeline data object by processing semantics.
- **Topics:** Streaming tables incremental inputs, materialized views refresh and query eligibility, private/temporary views scoped to pipeline; full vs incremental recompute, update behavior, consumer access.
- **Practical lab & evidence:** F/E: Build streaming Bronze and Silver plus Gold materialized view; add data and observe update behavior and persisted results.

#### Lesson 59 — Pipeline Expectations, Data Quality & Automatic CDC

- [ ] Lesson 59 completed
- **Prerequisites:** 40–41,48,58
- **Certification relevance:** D3
- **Objective:** Apply quality rules and ordered change handling.
- **Topics:** SQL EXPECT default record metrics, ON VIOLATION DROP ROW/FAIL UPDATE; Python expectations; quarantine pattern, event log, AUTO CDC, keys/sequence, SCD1/SCD2 and deletes.
- **Practical lab & evidence:** F/E: Inject invalid data, compare three expectation modes; apply ordered customer changes with AUTO CDC if supported, otherwise deterministic MERGE simulation.

#### Lesson 60 — Lakeflow Jobs, Multi-Task Workflows & Dependency Graphs

- [ ] Lesson 60 completed
- **Prerequisites:** 57–59
- **Certification relevance:** D4 D6
- **Objective:** Build explicit workflows for ETL and serving.
- **Topics:** Job/run/task, notebook, Python, SQL query, dashboard and pipeline tasks, compute selection, sequential/parallel DAG, run-if dependency rules, concurrency/queueing and notifications.
- **Practical lab & evidence:** F/E: Chain ingest, parallel account/customer transforms, reconciliation, Gold query and pipeline refresh; diagram dashboard task if unavailable.

#### Lesson 61 — Job Parameters, Task Values & Dynamic References

- [ ] Lesson 61 completed
- **Prerequisites:** 60
- **Certification relevance:** D4
- **Objective:** Pass bounded run context without using global state.
- **Topics:** Job parameter defaults/overrides, notebook widgets, task parameters, dynamic value references, dbutils.jobs.taskValues, run metadata, parameterized dates, secrets not in parameters.
- **Practical lab & evidence:** F: Pass business_date and batch_id into tasks and a small reconciliation status to downstream conditional task; capture resolved values.

#### Lesson 62 — Conditional Tasks, For Each Tasks, Scheduling & Triggers

- [ ] Lesson 62 completed
- **Prerequisites:** 61
- **Certification relevance:** D4
- **Objective:** Choose control flow and trigger based on upstream readiness.
- **Topics:** If/else, For each and concurrency, retries vs branching, scheduled cron/timezone, file-arrival and table-update triggers, polling versus event-driven, trigger eligibility and dependencies.
- **Practical lab & evidence:** F/E: Branch on quality status; loop over two dates; configure schedule and compare file/table trigger design. Keep actual schedule paused outside lab.

#### Lesson 63 — Retries, Repair Runs, Backfills, Monitoring & Pipeline Reliability

- [ ] Lesson 63 completed
- **Prerequisites:** 60–62
- **Certification relevance:** D4 D6
- **Objective:** Recover failed workloads without duplicating outputs.
- **Topics:** Retry policies, timeouts, transient/permanent errors, DAG failures, repair runs, idempotent tasks, backfill parameters, job run history and health, alerts, pipeline event log, startup/library/OOM diagnosis.
- **Practical lab & evidence:** F: Introduce controlled task failure, fix and repair; compare run history, replay date and verify no duplicate amounts. Complete M09.


### Phase 10 — Unity Catalog, Governance & Security (64–69)

**Goal:** Govern enterprise data across principals, objects and storage.
**References:** [Databricks docs][docs], [DENY reference][deny], [table conversion][convert], [Azure][azure].

#### Lesson 64 — Unity Catalog Architecture, Metastore & Object Hierarchy

- [ ] Lesson 64 completed
- **Prerequisites:** 11,31
- **Certification relevance:** D1 D7
- **Objective:** Explain object scoping, ownership and identity layers.
- **Topics:** Account, workspace/metastore association, catalog/schema/table/view/volume/function, principals and groups, ownership vs privilege, workspace binding, Catalog Explorer, namespace resolution.
- **Practical lab & evidence:** F/E: Draw actual workspace hierarchy, list catalog objects and owners; identify how isolation differs between learning and enterprise environments.

#### Lesson 65 — Managed vs. External Data, Storage Credentials & External Locations

- [ ] Lesson 65 completed
- **Prerequisites:** 31,64
- **Certification relevance:** D7
- **Objective:** Choose storage lifecycle and plan safe table conversion.
- **Topics:** Managed storage hierarchy, external location and credential, ADLS managed identity/access connector, DROP semantics/recovery, table modification, external-to-managed SET MANAGED prerequisites and reverse migration design; validate before/after.
- **Practical lab & evidence:** F/E: Create/modify managed table; simulate external compare and conversion if access unavailable; live sandbox conversion only after verifying path, history, grants and backup.

#### Lesson 66 — Unity Catalog Privileges, Ownership & Privilege Inheritance

- [ ] Lesson 66 completed
- **Prerequisites:** 64–65
- **Certification relevance:** D7
- **Objective:** Implement least privilege on the correct securables.
- **Topics:** USE CATALOG/USE SCHEMA/SELECT/MODIFY/CREATE TABLE, volume privileges, ownership/MANAGE, inherited grants, SHOW GRANTS, UI/SQL GRANT REVOKE; legacy SQL DENY vs UC policies, grant removal and group membership.
- **Practical lab & evidence:** F/E: Define engineers/analysts/compliance matrix; apply allowed grants or use simulation; prove allowed/denied operations with real test principals where available.

#### Lesson 67 — Row Filters, Column Masks, SQL UDFs, Governed Tags & ABAC

- [ ] Lesson 67 completed
- **Prerequisites:** 66
- **Certification relevance:** D7
- **Objective:** Control access by data and principal without duplicating datasets.
- **Topics:** Group membership logic, SQL UDF mask/filter, column type compatibility, policy association, governed tags, ABAC scope and policy evaluation, test multiple principals, policy conflicts and feature eligibility.
- **Practical lab & evidence:** F/E: Mask synthetic customer ID/contact, filter region-specific transactions; show differing role results or explicitly simulate; document centralized ABAC design and limitations.

#### Lesson 68 — Service Principals, Secrets, Workload Identity & Secure Access

- [ ] Lesson 68 completed
- **Prerequisites:** 65–67,60
- **Certification relevance:** D7 FND
- **Objective:** Design non-human execution identities and protect credentials.
- **Topics:** Human/service principals, job run-as, OAuth, managed identity, secret scope/ACL, credential rotation, least privilege, private connectivity, no plaintext secrets, separation of duties.
- **Practical lab & evidence:** E/L: Create identity and permission diagram and sanitized config; simulate token expiry and unauthorized access; avoid real banking credentials.

#### Lesson 69 — Data Lineage, Auditing, Discovery, Privacy & Delta Sharing

- [ ] Lesson 69 completed
- **Prerequisites:** 64–68
- **Certification relevance:** D7 FND
- **Objective:** Trace data use and plan accountable sharing.
- **Topics:** Column/table lineage, audit events and system tables, tags/classification, retention and deletion, internal/recipient sharing, open vs Databricks-to-Databricks, Lakehouse Federation concept, privacy and access reviews.
- **Practical lab & evidence:** F/E: Trace customer-to-Gold lineage in Catalog Explorer; design audit query and restricted sharing; document synthetic PII handling and principal tests. Complete M10.


### Phase 11 — Performance, Troubleshooting & Production Engineering (70–75)

**Goal:** Use measurements, version control and automation to operate reliable workloads.
**References:** [Spark][spark], [serverless best practices][serverless-best], [bundles][bundles], [Databricks docs][docs].

#### Lesson 70 — Spark Performance: Joins, AQE, Skew, Shuffle & Memory Spills

- [ ] Lesson 70 completed
- **Prerequisites:** 18–20,26–27
- **Certification relevance:** D3 D6
- **Objective:** Diagnose a bottleneck and prove a safe optimization.
- **Topics:** Broadcast/sort-merge/hash joins, AQE coalescing/skew join vs skewed aggregation, salting, preaggregation, repartition, shuffle partitions, default parallelism, autoBroadcastJoinThreshold, driver/executor memory, spills, OOM, remeasure.
- **Practical lab & evidence:** L/F: Create skew fixture, compare baseline and optimized plan, shuffle/spill/task metrics and equal output; vary one supported setting at a time.

#### Lesson 71 — Delta Performance: Data Layout, Liquid Clustering & Predictive Optimization

- [ ] Lesson 71 completed
- **Prerequisites:** 36,70
- **Certification relevance:** D6
- **Objective:** Tune table layout and decide when automation is beneficial.
- **Topics:** File counts, pruning/skipping, statistics, OPTIMIZE, target file sizes, partition vs ZORDER vs liquid clustering, CLUSTER BY/AUTO eligibility, predictive optimization maintenance of eligible managed tables, retention safeguards.
- **Practical lab & evidence:** F/E: Compare before/after scan metrics across supported layout options; inspect automation status where available, otherwise write configuration decision and rationale.

#### Lesson 72 — Photon, Compute Sizing, Autoscaling & Cost Optimization

- [ ] Lesson 72 completed
- **Prerequisites:** 10,70–71
- **Certification relevance:** D1 D3 D6
- **Objective:** Choose right compute and quantify resource trade-offs.
- **Topics:** Photon vectorized execution scope, DBUs, classic infrastructure cost vs serverless billing, driver/executor sizing, memory, autoscaling limits, startup dependencies, SQL warehouse concurrency, cost per successful batch.
- **Practical lab & evidence:** F/E: Run same workload under available configuration; estimate normalized cost with documented rates or synthetic cost inputs; identify classic-only tuning knobs.

#### Lesson 73 — Spark UI, Query Profiles, System Tables & Production Troubleshooting

- [ ] Lesson 73 completed
- **Prerequisites:** 20,63,70–72
- **Certification relevance:** D6
- **Objective:** Investigate a run regression through correlated evidence.
- **Topics:** Job history, failed/upstream blocked tasks, task duration, skew/shuffle/spill, query profile on serverless, audit/billing/job system tables availability, cluster startup/library conflict/OOM, runbooks, alert thresholds.
- **Practical lab & evidence:** L/F/E: Compare a normal and injected slow/failed run, locate root cause and verify fix; save supporting metrics and log excerpts without sensitive data.

#### Lesson 74 — Databricks CLI, SDK, Connect, Git Folders & Automated Testing

- [ ] Lesson 74 completed
- **Prerequisites:** 09,21,63,73
- **Certification relevance:** D5 D6 FND
- **Objective:** Version, test and interact with workspace automation safely.
- **Topics:** CLI auth profiles/OAuth, CLI help and workspace/jobs commands, SDK endpoints, Databricks Connect and compatibility, Git folders branch/commit/push/PR, packaging, pytest and integration tests, dependency isolation.
- **Practical lab & evidence:** F/L: Make a branch, commit testable transform, run deterministic tests, create PR in practice repo if connected; demonstrate authenticated CLI or mock fixture where unavailable.

#### Lesson 75 — Declarative Automation Bundles, CI/CD & Production Deployment

- [ ] Lesson 75 completed
- **Prerequisites:** 74,60,68
- **Certification relevance:** D5
- **Objective:** Promote the same tested source through controlled environments.
- **Topics:** databricks.yml, resources/jobs/pipelines, include, variables, target overrides, dev/test/prod, run-as identities, bundle validate/deploy/run, Git CI gates, drift, environments, rollback/redeploy known commit, data rollback separate.
- **Practical lab & evidence:** F/E: Validate bundle for dev, deploy/run in learning sandbox if supported; render test/prod config without deploying; record approvals, version, test evidence and rollback plan. Complete M11.


### Phase 12 — Data Engineer Associate Certification (76–80)

**Goal:** Review the official objectives and prepare under timed conditions only after engineering phases.
**References:** [Certification page][cert], [current guide][guide], [Academy][academy].

#### Lesson 76 — Certification Blueprint Audit & Platform Fundamentals Review

- [ ] Lesson 76 completed
- **Prerequisites:** 01–75
- **Certification relevance:** D1 (all-domain audit)
- **Objective:** Confirm coverage of the current exam and identify gaps.
- **Topics:** Version check, seven domain weights, architecture, Delta and UC, compute use cases, platform terminology, objective checklist and study evidence; distinguish FND depth from exam scope.
- **Practical lab & evidence:** F: Reopen current guide, reconcile objective matrix, perform platform selection mini-lab and update study log.

#### Lesson 77 — Data Ingestion, Auto Loader & Streaming Certification Review

- [ ] Lesson 77 completed
- **Prerequisites:** 43–56,76
- **Certification relevance:** D2
- **Objective:** Choose and implement ingestion patterns under exam-style constraints.
- **Topics:** COPY INTO vs Auto Loader vs Lakeflow Connect/partner/JDBC/ODBC/REST, schema and rescued data, checkpoints and triggers, nested data, managed connector selection, ingestion reliability.
- **Practical lab & evidence:** F: Re-run two batches and inspect schema changes; document why each ingestion pattern fits given scenarios; practice original domain questions.

#### Lesson 78 — Data Transformation, Modeling & Declarative Pipelines Review

- [ ] Lesson 78 completed
- **Prerequisites:** 22–42,57–59,76
- **Certification relevance:** D3
- **Objective:** Consolidate SQL/Python transformations and quality choices.
- **Topics:** Types, nulls, joins/union, arrays, dedup, aggregations, approximate counts, tuning parameters, Gold objects, Medallion, expectations, applied SQL vs PySpark interpretation.
- **Practical lab & evidence:** F: Rebuild Silver/Gold from fixture; compare row counts/currency totals and original scenario questions; record weak API concepts.

#### Lesson 79 — Lakeflow Jobs, Governance, CI/CD & Optimization Review

- [ ] Lesson 79 completed
- **Prerequisites:** 60–75,76
- **Certification relevance:** D4 D5 D6 D7
- **Objective:** Review production, access and diagnostic scenarios.
- **Topics:** DAGs, parameters, trigger selection, repair, Git PRs, bundle variables/targets/CLI, skew/shuffle/spill, maintenance, compute failures, UC grants/table lifecycle/ABAC/filter/mask, documentation nuance.
- **Practical lab & evidence:** F/L/E: Rehearse job failure and repair, review role matrix and bundle plan, interpret metric examples; practice original questions per domain.

#### Lesson 80 — Timed Mock Exams, Weak-Domain Analysis & Certification Masterclass

- [ ] Lesson 80 completed
- **Prerequisites:** 76–79, M11
- **Certification relevance:** D1–D7
- **Objective:** Demonstrate readiness through timed practice and targeted remediation.
- **Topics:** Two separate original 45-scored-item mocks (optionally 10 extra mixed items for realism), 90 min each, answer log, domain scores, revisiting official samples, time management, exam logistics; no leaked questions or unofficial passing-score claims.
- **Practical lab & evidence:** F/L: Take mock 1, analyze lowest two domains, repeat relevant labs, take mock 2 on fresh items; aim for 75%+ consistently as local practice target, not official cutoff. Complete M12.

## 6. Enterprise banking capstone — Unified Banking Lakehouse

### 6.1 Scenario and scope

A fictional bank needs a reliable analytical platform for account and transaction reporting, customer history, branch/product performance and currency-normalized summaries. Its core SQL Server platform remains the operational system of record. The lakehouse is an analytical copy, **not** a replacement for a regulated financial ledger or real-time payment execution. All entities, identifiers, events, FX rates and amounts are synthetic. No production PII or live financial data.

### 6.2 Target architecture

```mermaid
flowchart TB
    A["Synthetic SQL Server snapshots / CDC"] --> I["Lakeflow Connect / JDBC or fixture"]
    B["CSV and nested JSON arrivals"] --> F["COPY INTO / Auto Loader"]
    C["FX REST feed / fixture"] --> I
    I --> BR["Bronze Delta: raw events + provenance"]
    F --> BR
    BR --> SL["Silver Delta: typed, deduplicated, conformed"]
    BR --> Q["Quarantine: raw reference + reason"]
    SL --> FX["Reconciliation + quality gate"]
    FX --> G["Gold facts, dimensions, daily aggregates"]
    G --> BI["SQL warehouse / BI reports"]
    J["Lakeflow Jobs and declarative pipelines"] -.-> BR
    J -.-> SL
    J -.-> G
    U["Unity Catalog: permission, metadata, lineage"] -.-> BR
    U -.-> SL
    U -.-> G
    T["Git, tests, bundles, monitoring"] -.-> J
```

The diagram shows alternative ingestion routes, not duplicate loading of the same source into the same target. Define a distinct batch or streaming route per exercise/source. Store data separately from compute; enforce access through Unity Catalog, and do not manipulate managed table files directly.

### 6.3 Six canonical datasets

| Source | Grain / key | Minimum fields | Format or source | Approx. initial scale |
|---|---|---|---|---:|
| customers | customer_id + source_version | customer_id, name_token, country, segment, status, effective_at, source_version | SQL snapshot/CDC fixture | 1,000 |
| accounts | account_id | account_id, customer_id, branch_id, product_id, currency, opening_balance, opened_at, status | SQL fixture / CSV | 2,000 |
| transactions | transaction_id + source_version (events); transaction_id (current fact) | transaction_id, account_id, event_at, posted_at, amount, currency, direction, status, source_version, operation | nested JSON/CDC | 20,000 |
| branches | branch_id | branch_id, region, country, name | CSV | 20 |
| products | product_id | product_id, product_type, product_name | CSV | 12 |
| exchange_rates | rate_date + from_currency + to_currency | rate_date, from_currency, to_currency (SGD), rate, source_version | REST fixture / JSON | 365 × 5 currency pairs |

Seed generator deterministically (e.g. seed 42); use USD/EUR/SGD/JPY/GBP as test currencies. Keep a tiny fixed golden fixture with known answers (e.g. 12 transactions), a normal workload and an optional larger/skewed dataset generated locally under quotas. Do not compare elapsed time across different compute/storage configurations without recording them. Monetary amounts use a documented DECIMAL precision/scale (e.g. DECIMAL(20,4)), FX DECIMAL(20,8) and an explicit rounding policy only at reporting boundaries. Store event times in UTC; reporting day uses Asia/Singapore. Preserve original currency and rate source; never sum mixed currencies without conversion.

Use transactions with positive magnitude and explicit CREDIT/DEBIT direction; allow reversals as new linked events or deterministic source corrections according to fixture contract. A posted-only balance measure is opening balance + posted credits − posted debits for the account's currency, with opening timestamp and period boundaries recorded. FX-converted reports are illustrative, not financial accounting entries.

### 6.4 Storage contracts

Learning namespace (replace catalog with an assigned writable catalog if needed):

```text
banking_dev
  landing.raw_files        # Unity Catalog volume
  landing.state            # checkpoint/schema storage, distinct per stream
  bronze.customers
  bronze.accounts
  bronze.transactions
  bronze.branches
  bronze.products
  bronze.exchange_rates
  silver.customers_current
  silver.customers_history
  silver.accounts
  silver.transactions
  silver.branches
  silver.products
  silver.exchange_rates
  quality.transaction_quarantine
  quality.ingestion_ledger
  quality.reconciliation_results
  gold.dim_customer
  gold.dim_account
  gold.dim_branch
  gold.dim_product
  gold.fact_transaction
  gold.daily_account_balance
  gold.daily_branch_summary
```

Bronze append-only by application convention (not an assertion that Delta forbids updates): persist payload/file provenance, immutable source-event ID, ingestion timestamp, batch ID, source operation and version. For file sources use available _metadata fields; retain raw payload. Separate ingestion events from accepted current business records. Silver conforms IDs, timestamps, currencies, types, joins and source versions; preserve latest business record by explicit ordering, not arbitrary dropDuplicates. Quarantine contains original source reference, rejection reason, batch and resolution status. Gold matches dimensions as of fact time; dashboards distinguish native-currency and SGD metrics; balance snapshots are not additive over time.

Suggested repo (logical; create progressively, not a requirement to implement every path in lesson 01):

```text
banking-lakehouse/
  README.md
  databricks.yml
  resources/
    jobs.yml
    pipelines.yml
  src/
    generate_fixtures.py
    ingest/
    transform/
    quality/
  notebooks/
    01_bronze/
    02_silver/
    03_gold/
  sql/
    ddl/
    reporting/
    reconciliation/
  tests/
    fixtures/
    unit/
    integration/
  docs/
    architecture.md
    data-contracts.md
    decisions/
    runbooks/
    evidence/
  .gitignore
```

Exclude credentials, real data, local cache and checkpoint files from Git. Test/prod targets in learning mode are configuration examples unless authorized paid environments exist.

### 6.5 Quality and recovery requirements

- Each source event has an ingestion audit status. Reconcile distinct source events after accounting for retries, duplicates, accepted and quarantined events; do not confuse raw ingestion count with unique current business keys.
- Primary business keys unique in current Silver/Gold; reject or isolate orphans and unsupported currency/rates. Never assume informational primary/foreign-key declarations enforce uniqueness.
- Each SCD2 business key has at most one current version and disjoint validity intervals. Use deterministic source sequence for ordering, and resolve ties explicitly.
- Per currency, compare valid source control counts/amounts to accepted and rejected sets. FX joins must have exactly one rate for the conversion key; missing rates are flagged, not silently replaced with zero.
- No duplicate current transaction after same-file re-run, stream restart or repair. Backfill a bounded date and compare outputs to full recompute.
- Record Delta target version, source batch/version range, schema version, checkpoint identity, run ID, row counts, error counts, amount totals and quality status.
- Safe recovery: retain raw fixtures and restore from retained versions or recompute; never shorten VACUUM retention merely to force a lab.
- Use an intentionally invalid fixture for missing ID, duplicate/version conflict, missing FX, null/invalid amount, timestamp boundary, orphan account, schema addition, late event and skew. Keep expected behavior in fixture manifest.
- Operational targets for this learning capstone (not bank SLAs): all deterministic golden checks pass; zero unexplained differences in exact native-currency totals; replay unchanged; access tests match policy; before/after performance evidence with equal outputs.

### 6.6 Example analytical contracts

| Gold object | Grain | Key correctness check |
|---|---|---|
| fact_transaction | one accepted current transaction | unique transaction_id; accepted status; currency and dimension keys valid |
| dim_customer | customer surrogate/version | non-overlap, historical as-of match |
| daily_account_balance | one account, currency, business date | closing balance equals opening plus eligible net movement; no summing balance across dates |
| daily_branch_summary | branch, business date, currency | aggregates reconcile to eligible facts by matching grain |
| SGD reporting view | chosen business grain and rate policy | exact source rate join, documented conversion precision, missing rates explicitly reported |

### 6.7 Capstone test matrix

| Test | Injected or controlled condition | Expected evidence |
|---|---|---|
| T01 | identical source file rerun | no additional unique business facts |
| T02 | source sends duplicate ID with newer version | one deterministic current winner; raw versions preserved |
| T03 | invalid decimal, null ID | quarantine reason, rejected totals and no Gold contamination |
| T04 | new optional JSON field | reviewed schema evolution or rescue and restart trace |
| T05 | out-of-order CDC or delete | current state respects source sequence; deletion and history policy recorded |
| T06 | customer move and historical posting | as-of dimension version, no overlaps |
| T07 | missing/double FX match | blocked or quarantined conversion, no silent multiplication |
| T08 | accidental scratch deletion | history, restored row count and value totals before retention expires |
| T09 | checkpoint-preserving restart and failed task | successful recovery and replay equality |
| T10 | authorized/unauthorized role | expected access or documented simulation, no real PII |
| T11 | skewed join/aggregate | measured metrics before/after and identical results |
| T12 | bundle deployment from reviewed commit | validated dev config/run evidence; promotion/rollback plan |

## 7. Milestone gates and progress checklist

A milestone is complete when the listed artifact exists and its software acceptance checks pass. Record actual vs simulated evidence. Do not mark an enterprise-only feature as executed if only a design was produced.

| Done | Milestone | After | Deliverable / acceptance |
|---|---|---:|---|
| [ ] | M01 — Source data preparation | 06 | Six data fixtures plus data dictionary/manifest; deterministic expected counts, totals and event cases; replay design |
| [ ] | M02 — Workspace | 12 | Writable catalog/schema/volume, first notebook and table; can rerun and describe compute selection |
| [ ] | M03 — Execution analysis | 20 | Logical/physical plans plus UI or local/query-profile evidence; identify shuffle and task distribution |
| [ ] | M04 — Transformations | 28 | SQL and PySpark implementations match; stable dedup, null handling, decimal and join tests |
| [ ] | M05 — Transactional Delta Lake | 36 | CREATE/MERGE/constraints/history/restore and retention rationale; accepted rows and totals restored |
| [ ] | M06 — Medallion Lakehouse | 42 | Fact/dimension models, valid SCD2, Gold reports, quarantine and reconciliation checks |
| [ ] | M07 — Batch ingestion | 48 | COPY INTO increments without duplicates; connector selection/design and CDC/CDF replay evidence |
| [ ] | M08 — Streaming ingestion | 56 | AvailableNow Auto Loader, separate checkpoints, schema drift/rescue and restart; same business results on replay |
| [ ] | M09 — Automated pipelines | 63 | Declarative object graph, quality rules, job parameters/branch/repair and run evidence |
| [ ] | M10 — Governed access | 69 | Least-privilege role matrix, managed/external rationale, filter/mask and ABAC evidence or simulation |
| [ ] | M11 — Production deployment | 75 | Baseline/tuned metrics, tests, Git changes, validated bundle, dev run or explicit simulation, alert/rollback runbook; T01–T12 reviewed |
| [ ] | M12 — Exam readiness | 80 | Current guide audit, two timed mocks, weakness remediation and exam plan |

### Phase progress
- [ ] Phase 01 — Lessons 01–06 / M01
- [ ] Phase 02 — Lessons 07–12 / M02
- [ ] Phase 03 — Lessons 13–20 / M03
- [ ] Phase 04 — Lessons 21–28 / M04
- [ ] Phase 05 — Lessons 29–36 / M05
- [ ] Phase 06 — Lessons 37–42 / M06
- [ ] Phase 07 — Lessons 43–48 / M07
- [ ] Phase 08 — Lessons 49–56 / M08
- [ ] Phase 09 — Lessons 57–63 / M09
- [ ] Phase 10 — Lessons 64–69 / M10
- [ ] Phase 11 — Lessons 70–75 / M11
- [ ] Phase 12 — Lessons 76–80 / M12

Each detailed lesson heading has its own completion checkbox. Update those first, then milestones and phase status. Use this reusable evidence log:

| Date | Lesson / objective | Reading / lab minutes | Environment | Artifact or path | Actual/simulated | Result / next action |
|---|---|---:|---|---|---|---|
| YYYY-MM-DD | L01 / FND | 0 | local | docs/architecture.md | actual | pending |

## 8. Study schedule and pacing

Fundamentals should not be sacrificed for the exam. These are planning estimates and not official training durations. The reference's five-day cadence is retained as an optional weekly rhythm: three concept/implementation blocks, one diagnostics block, one integration lab/evidence block. A deep lesson may take several blocks. Take breaks and adapt to familiarity.

| Track | Duration | Hours/week | Estimated total |
|---|---:|---:|---:|
| Accelerated (existing SQL/data engineering experience) | 12 weeks | 20–25 | 240–300 |
| Standard | 20 weeks | 12–16 | 240–320 |
| Deep dive (recommended) | 24–30 weeks | 12–16 | 288–480 |

### Standard 20-week allocation

| Week | Lessons | Key milestone / focus |
|---|---|---|
| 1 | 01–06 | M01 |
| 2 | 07–12 | M02 |
| 3 | 13–16 | Spark architecture |
| 4 | 17–20 | M03 |
| 5 | 21–24 | types and cleaning |
| 6 | 25–28 | M04 |
| 7 | 29–32 | Delta fundamentals |
| 8 | 33–36 | M05 |
| 9 | 37–42 | M06 |
| 10 | 43–45 | file ingestion |
| 11 | 46–48 | M07 |
| 12 | 49–52 | streaming semantics |
| 13 | 53–56 | M08 |
| 14 | 57–59 | declarative pipelines |
| 15 | 60–63 | M09 |
| 16 | 64–69 | M10 |
| 17 | 70–73 | tuning and troubleshooting |
| 18 | 74–75 | M11, capstone end-to-end rerun |
| 19 | 76–79 | domain review and lab remediation |
| 20 | 80 | M12 |

For the deep-dive track add one week each to Spark, PySpark, Delta, streaming, orchestration, governance/production and capstone as needed. Official hands-on experience recommendation remains about six months; completing this plan is not a guarantee of exam readiness.

## 9. Standard 12-section lesson template

Every lesson should be a standalone, navigable learning chapter with the same numbering and use preceding artifacts rather than inventing new schemas. Use SQL Server analogies only when technically meaningful, and explicitly discuss where equivalence breaks down.

1. **Learning objectives, prerequisites and certification relevance:** lesson number, dependencies, outcome, objective IDs, FND depth vs exam requirements, environment availability.
2. **Fundamental concepts and terminology:** definitions, vocabulary, older/new product names, mental model.
3. **Problem statement and why:** business scenario and failure with simpler alternative; trade-offs.
4. **Architecture and internal mechanisms:** components, state, execution and failure boundaries; storage diagrams and engine internals.
5. **Detailed technical explanation:** semantics, APIs, options, data types, defaults and version caveats; worked examples/calculations where useful.
6. **Implementation:** runnable SQL and PySpark equivalents when applicable, setup/input fixture, expected output, explanation, cleanup; distinguish environment-specific code.
7. **Diagrams and execution flows:** valid Mermaid or tables; actual plans when captured, otherwise label illustrative plans. Explain metrics and what they establish.
8. **Comparisons and decisions:** decision matrix, alternative approaches, when/when not to use, SQL Server analogy, costs and compatibility constraints.
9. **Enterprise banking use cases:** current capstone fields and data contracts; correctness, access, reliability and failure behavior.
10. **Hands-on laboratory:** steps, exact inputs, expected outputs, reproducibility, acceptance checks, safe fault injection and Free Edition/local/enterprise alternatives.
11. **Troubleshooting, anti-patterns and best practices:** symptom → diagnostic evidence → fix → verification; production readiness, safety, monitoring and performance.
12. **Takeaways, references and next lesson:** concise summary, official links with versions/date, completed artifacts, next lesson ID/title and carry-forward prerequisites.

For 01–75: no quizzes, knowledge assessments or score-based tests; implementation assertions are encouraged. For 76–80: original scenario questions, feedback and timed mocks are permitted by the certification purpose. Never use unauthorized exam dumps. If current product functionality cannot be verified, explain uncertainty instead of inventing exact syntax/metrics. Distinguish illustrative code from code actually executed.

## 10. Key engineering decision checklists

| Decision | Choose based on | Common trap |
|---|---|---|
| Batch vs streaming | bounded data, latency, throughput, state | treating streaming as always faster/cheaper |
| COPY INTO vs Auto Loader | discovery/state, file scale, frequency, schema | equating file dedup with business dedup; file count heuristic is not hard cap |
| Lakeflow Connect vs custom extraction | supported sources, credentials, operations, CDC, portability | assuming all connectors/modes supported in every cloud or edition |
| Managed vs external tables | lifecycle responsibility, sharing, interoperability | assuming managed DROP immediately erases files or external DROP removes the data |
| Merge vs append | mutable entities, ordered changes, audit fidelity | ambiguous matched source rows or stale updates winning |
| Streaming tables vs materialized views | incremental source/refresh semantics, freshness, full recomputation | assuming every materialized view refresh is incremental |
| SQL warehouse vs job vs interactive | concurrency, workflow, runtime, latency, cost | serverless is deployment model, not mutually exclusive with job compute |
| Partitioning vs liquid clustering | data volume, filters, layout and feature compatibility | using table partitioning, Spark shuffle partitioning and clustering interchangeably |
| Batch trigger vs data-driven trigger | upstream data readiness, schedule, SLA | triggering on partial source drops |
| Row filters/masks vs ABAC | scope, governed policies, identity and compatibility | claiming one user's session proves policy enforcement for all users |
| Time travel vs backup | file/log retention, source replay, RPO/RTO | assuming historical snapshots survive VACUUM |
| Cache vs materialize | reuse, memory, lifecycle and supported features | assuming cache is always available on serverless |
| Performance tuning | baseline, plan, runtime evidence, equal output | confusing maximum task duration alone with verified skew |

### SQL Server mental-model bridge

| SQL Server concept | Databricks comparison | Non-equivalence |
|---|---|---|
| Database engine | Spark / Photon | distributed analytics engine, different transaction/storage architecture |
| Database/schema | Unity Catalog catalog/schema | namespace and security hierarchy, not database-file allocation |
| Tables | Delta tables | data files plus transaction protocol, not clustered B-tree pages |
| Execution plan | Catalyst logical/physical plan + runtime metrics | exchanges and stage/task metrics require distributed reasoning |
| Transaction log | Delta transaction log | table-level file/snapshot metadata, not SQL Server WAL |
| SSIS/SQL Agent | Lakeflow data pipelines / Jobs | declarative and managed patterns vs packages/job steps |
| Index tuning | file stats, clustering, scan pruning | no implication that traditional indexes have an identical equivalent |
| CDC | source CDC / Delta CDF | source DB log capture differs from downstream Delta change stream |
| Temp tables | DataFrames, temporary views | session and materialization semantics differ |
| GRANT/REVOKE | Unity Catalog permissions | compare privilege hierarchy and legacy DENY caveat |

## 11. Certification preparation playbook

Use the official guide and sample questions from Databricks Academy, plus independently generated original practice items. Spend review time roughly proportional to exam weights and measured weak domains, not solely the lesson count. A 45-question practice set can approximate domain weights with D1=3, D2=9, D3=10, D4=7, D5=5, D6=4, D7=7 (total 45; illustrative allocation, not guaranteed actual exam distribution). Optional 10 additional unlabeled practice items simulate unscored-item overhead. 90 min means approximately 2 min/item for 45 or 1 min 38 sec/item for 55; reserve final review time.

Track domain score, confidence, mistake type (concept/API/reading/unsupported feature), corrected explanation and targeted lab. Use two fresh mocks, not repeated memorized questions. A 75%+ mock target is an internal checkpoint, not a published passing score or guarantee. If readiness gaps persist, defer booking and revisit relevant lessons.

- [ ] Current official guide and weights checked two weeks before exam
- [ ] Every D1–D7 objective mapped to evidence or remediation
- [ ] Complete timed mock 1 (record domain breakdown)
- [ ] Revisit lowest two domains and repeat hands-on exercises
- [ ] Complete fresh timed mock 2
- [ ] Explain prior mistakes and verify practical behavior against official docs
- [ ] Review managed/external lifecycle, SQL DENY caveat, UC permissions and ABAC
- [ ] Review ingestion selection, schema handling, checkpoints and triggers
- [ ] Review CI/CD, job control flow, diagnostics and compute selection
- [ ] Confirm test requirements, current fee, time and registration on official portal

## 12. Reusable lesson-generation prompts

Attach this master roadmap to the new conversation (ChatGPT, Gemini or another tutor). It is the source of truth; avoid re-numbering lessons, silently reordering phases or inventing completion state.

### A. Short high-level prompt (recommended for Gemini)

```text
Use the attached Databricks Data Engineering Master Roadmap v2.0 as the source of truth. Teach Lesson [NN] in full technical depth following its 12-section learning standard, prerequisites, objectives, topic breakdown and hands-on lab. Prioritize first principles and internals, Azure Databricks, Spark SQL/PySpark, SQL Server comparisons and the banking lakehouse capstone. Include runnable examples, diagrams, decision matrices, troubleshooting, Free Edition alternatives, official documentation and the exact next lesson. No knowledge assessment in lessons 01–75; certification practice only in 76–80. Verify current APIs and exam alignment; label illustrative results.
```

### B. Start the first lesson

```text
Start Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem. Follow the attached 80-lesson Databricks master roadmap, 12-section standard and progressive banking capstone. Teach from first principles, use detailed diagrams and SQL Server comparisons, practical source-data lab, official references, and end with the next lesson. No knowledge assessment.
```

### C. Continue one lesson in a fresh session

```text
I have attached the master roadmap and my current progress/evidence. Continue with Lesson [NN] — [exact title]. First establish prerequisites and recover prior capstone contracts; don't claim I completed missing work. Follow the 12-section standard with technical depth, SQL/PySpark where applicable, diagrams, labs and production trade-offs. Preserve catalog names, IDs, data grain and decimal/time conventions. Use official current docs and state compatibility constraints. No quiz unless this is Phase 12. End with artifacts to save and the exact next lesson.
```

### D. Phase integration review

```text
Review Phase [NN] of the master roadmap and my evidence for its lessons. Consolidate architecture, key decisions, terminology, labs, failure modes and official references; verify milestone acceptance against actual artifacts, identify gaps, distinguish actual vs simulated results, and provide remediation steps before proceeding. No knowledge assessments.
```

### E. Capstone implementation and diagnostic session

```text
Continue the banking lakehouse capstone from milestone [MNN]. Use the six canonical synthetic datasets, existing grain, schema, currency rules and environment constraints. Give executable steps, expected outputs, test and reconciliation assertions, failure injection, safe recovery, and evidence to retain. If optimizing, baseline, change one variable, remeasure, prove result equality and distinguish observed from illustrative metrics.
```

### F. Certification final review (only Phase 12)

```text
Use the current official Databricks Data Engineer Associate exam guide linked from the certification page and compare it with the attached roadmap. Generate original scenario questions aligned to the seven domains, not exam dumps. Run a timed mock, report domain accuracy and explanations for all choices, then propose hands-on remediation for weakest objectives. Do not claim a published passing score or guarantee exam success.
```

## 13. Official reference register

Certification guide and domain weights, Free Edition restrictions, serverless diagnostics, Auto Loader, pipeline naming, bundle workflow, DENY and external-to-managed conversion checked on December 19, 2026. Other links are official documentation entry points for detailed lesson research; check feature availability, current syntax and cloud/runtime-specific versions at execution time.

- [Certification page][cert] — authoritative exam summary and current guide link.
- [Official exam guide (August 6, 2026 update)][guide] — pages 3–5 objective outline; compare against current link before booking.
- [Databricks Academy][academy] — official training.
- [Databricks Free Edition][free] and [limitations][free-limits] — learning environment and entitlement limits.
- [Databricks docs][docs] and [Azure Databricks][azure] — compute, Unity Catalog, SQL, Delta, Jobs, Connect, monitoring, security and platform release notes.
- [Apache Spark documentation][spark], [PySpark API][pyspark], [Spark SQL reference][spark-sql], [Structured Streaming][streaming] — execution, API and streaming semantics.
- [Delta Lake docs][delta] and [Apache Parquet][parquet] — open storage protocol and physical file format.
- [Auto Loader][autoloader] and [Lakeflow Spark Declarative Pipelines][lakeflow] — incremental ingest and declarative processing.
- [Serverless limitations][serverless] and [best practices][serverless-best] — supported triggers, configurations and query profiles.
- [Declarative Automation Bundles pipeline tutorial][bundles] — development/deployment example.
- [SQL DENY][deny] and [external/foreign-to-managed conversion][convert] — clarify governance and lifecycle syntax.

Source input: user-provided `databricks-data-engineer-learning-roadmap(1).md` (8-week/40-day outline) and our prior revised 12-phase/80-lesson curriculum. Adopted practical milestones, precise ingestion and transformation APIs, Auto Loader schema evolution, workflow control flow, governance, CLI, diagnostics and certification matrix while retaining deeper foundational topics.

[cert]: https://www.databricks.com/learn/certification/data-engineer-associate
[guide]: https://www.databricks.com/sites/default/files/2026-10/Databricks-Certified-Data-Engineer-Associate-Exam-Guide-August-2026.pdf
[academy]: https://www.databricks.com/learn/training
[free]: https://www.databricks.com/learn/free-edition
[free-limits]: https://docs.databricks.com/aws/en/getting-started/free-edition-limitations
[docs]: https://docs.databricks.com/
[azure]: https://learn.microsoft.com/en-us/azure/databricks/
[spark]: https://spark.apache.org/docs/latest/
[pyspark]: https://spark.apache.org/docs/latest/api/python/
[spark-sql]: https://spark.apache.org/docs/latest/sql-ref.html
[streaming]: https://spark.apache.org/docs/latest/streaming/
[delta]: https://docs.delta.io/
[parquet]: https://parquet.apache.org/docs/
[autoloader]: https://docs.databricks.com/aws/en/ingestion/cloud-object-storage/auto-loader
[lakeflow]: https://docs.databricks.com/aws/en/ldp
[serverless]: https://docs.databricks.com/aws/en/compute/serverless/limitations
[serverless-best]: https://docs.databricks.com/aws/en/compute/serverless/best-practices
[bundles]: https://docs.databricks.com/aws/en/dev-tools/bundles/pipelines-tutorial
[deny]: https://docs.databricks.com/aws/en/sql/language-manual/security-deny
[convert]: https://docs.databricks.com/aws/en/tables/convert-to-managed

## 14. Start here

Complete environment setup, then begin **Lesson 01 — Introduction to Data Engineering & the Modern Data Ecosystem**. Do not jump directly into certification questions. At the end of each lesson, save evidence and continue to the next numbered lesson. Revisit the source-of-truth roadmap if a tutor introduces an additional topic: incorporate as an extension within the relevant lesson, rather than changing the 80-lesson numbering without approval.
