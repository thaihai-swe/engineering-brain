# **Lesson 12 — Databricks Platform Foundations Integration & Milestone M02**

**Phase 02 — Databricks Platform Fundamentals**

Databricks Data Engineering Master Roadmap v2.0

# **1. Learning objectives and engineering context**

Lesson 12 is the integration lesson for Phase 02. Rather than introducing another isolated Databricks feature, we will connect the components studied in Lessons 07–11 into a reproducible data engineering environment.

Our objective is to establish a governed banking development platform that will support our subsequent lessons on Spark internals, distributed execution, Delta Lake, batch ingestion, streaming and production pipeline engineering.

## **1.1 Phase 02 consolidation**

| Lesson | Subject                                  | Integration responsibility           |
| ------ | ---------------------------------------- | ------------------------------------ |
| 07     | Databricks Data Intelligence Platform    | Platform capabilities                |
| 08     | Control plane, compute plane and storage | Infrastructure architecture          |
| 09     | Workspace, notebooks, Git and utilities  | Development environment              |
| 10     | Compute types, runtime and cost models   | Execution infrastructure             |
| 11     | Unity Catalog                            | Data organization and governance     |
| 12     | Platform integration and M02             | Reproducible engineering environment |

## **1.2 Learning objectives**

By the end of this lesson, you will understand how to:

- Integrate Databricks infrastructure, compute, storage and governance.
- Organize reproducible notebook-based engineering projects.
- Select appropriate compute for different banking workloads.
- Separate environment configuration from financial business logic.
- Execute parameterized workloads against governed data assets.
- Verify source integrity using cryptographic hashes.
- Perform exact monetary reconciliation.
- Inspect table metadata, execution history and query diagnostics.
- Design regression tests and reproducible execution evidence.
- Evaluate infrastructure costs without compromising financial correctness.
- Establish the foundation for future Bronze, Silver and Gold pipelines.

## **1.3 Milestone progression**

**M01 — Data Engineering Foundations**

Source fixtures, incremental processing, reconciliation and local regression tests

**M02 — Databricks Platform Foundations**

Governed storage, reproducible development, compute selection and execution evidence

**M03 — Spark Architecture and Execution**

Distributed processing, execution plans, scheduling and performance engineering

We will preserve the original M01 financial controls and Lesson 09 parameterization contract rather than replace them with unrelated demonstration data.

# **2. Fundamental concepts — The integrated Databricks platform**

## **2.1 The seven architectural responsibilities**

Databricks is not a single database engine. It is an integrated platform composed of several cooperating systems.

**Development**

Workspace · notebooks · Git folders · source code

**Orchestration**

Lakeflow Jobs · parameters · task dependencies

**Governance**

Unity Catalog · identities · privileges · lineage

**Compute**

Serverless · classic compute · SQL warehouses

**Execution engines**

Apache Spark · Photon · SQL execution

**Transactional storage**

Delta Lake · snapshots · transaction logs

**Physical storage**

ADLS · S3 · GCS · managed cloud storage

Logical responsibility model, not a literal network topology or mandatory request path.

Each component answers a different engineering question.

| Component        | Engineering question                         |
| ---------------- | -------------------------------------------- |
| Workspace        | Where do engineers develop?                  |
| Git              | Which version of the code is being executed? |
| Lakeflow Jobs    | When and in what order should tasks run?     |
| Unity Catalog    | Who can access which data assets?            |
| Compute          | Which resources execute the workload?        |
| Spark and Photon | How is the computation performed?            |
| Delta Lake       | Which transactional table state is valid?    |
| Object storage   | Where are the physical bytes persisted?      |

## **2.2 Storage-compute separation**

In a traditional SQL Server deployment, the database engine manages access to database files, transaction logs, buffer pools and query execution within a closely integrated architecture.

Databricks separates persistent data storage from the lifecycle of compute resources.

Interactive compute

Job compute

SQL warehouse

Unity Catalog governance

**Persistent Delta tables and volumes**

Independent compute lifecycles can operate on shared governed storage.

Terminating a compute resource does not normally delete a persistent Unity Catalog managed table.

However, terminating compute may remove or invalidate:

- Python variables.
- Temporary views.
- Local temporary files.
- Cached DataFrames.
- In-memory execution state.
- Uncommitted or incomplete workload results.

This distinction is fundamental to reproducibility.

## **2.3 Durable versus ephemeral state**

| State                         | Normally durable?                                          |
| ----------------------------- | ---------------------------------------------------------- |
| Git commit                    | Yes, when persisted in repository                          |
| Workspace notebook source     | Yes                                                        |
| Managed Delta table           | Yes                                                        |
| Unity Catalog volume file     | Yes                                                        |
| Python variable               | No                                                         |
| Temporary SQL view            | Session-scoped                                             |
| Spark cache                   | No                                                         |
| Driver-local temporary file   | No durability guarantee                                    |
| Persisted pipeline checkpoint | Yes, subject to storage lifecycle                          |
| Notebook output               | May persist, but not a reliable transactional audit record |

A production pipeline must never depend on a variable created manually in an earlier interactive notebook session.

## **2.4 Reproducibility model**

We can represent a workload result as:

\\[ R=f(D,C,P,E,S) \\]

Where:

- \\(D\\): input dataset and source identity.
- \\(C\\): code version.
- \\(P\\): execution parameters.
- \\(E\\): runtime and dependency environment.
- \\(S\\): relevant external state and configuration.
- \\(R\\): workload result.

Two runs should produce equivalent business results when these relevant inputs are equivalent.

Execution identifiers, elapsed time and completion timestamps may differ without violating business reproducibility.

For our banking reconciliation, the central invariant is:

\\[ Reconcile(D,C,P,E_1) = Reconcile(D,C,P,E_2) \\]

when both environments implement the same financial semantics correctly.

# **3. Problem statement — Building a reproducible banking platform**

## **3.1 Existing engineering assets**

Our banking curriculum already contains several reusable components.

| Asset                         | Responsibility                                   |
| ----------------------------- | ------------------------------------------------ |
| M01 baseline transactions     | Deterministic financial test dataset             |
| M01 normal transactions       | Larger processing workload                       |
| M01 incremental batches       | CDC and replay scenarios                         |
| M01 reference datasets        | Customers, accounts, branches, products and FX   |
| M01 manifest                  | Source integrity and expected controls           |
| Lesson 09 notebook            | Parameterized reconciliation                     |
| Lesson 09 Python module       | Reusable financial business logic                |
| Lesson 10 compute methodology | Resource selection and performance investigation |
| Lesson 11 namespace           | Governed banking data organization               |

The objective of M02 is to integrate these assets without introducing unnecessary changes to their financial semantics.

## **3.2 Original banking source inventory**

The original M01 archive contains the following datasets.

| Dataset                      | Records |
| ---------------------------- | ------- |
| Customers                    | 1,001   |
| Accounts                     | 2,000   |
| Branches                     | 20      |
| Products                     | 12      |
| Exchange rates               | 1,825   |
| Golden baseline transactions | 100     |
| Normal workload transactions | 20,000  |
| Incremental batch 001        | 50      |
| Incremental batch 002        | 50      |
| Incremental batch 003        | 6       |
| Incremental batch 004        | 8       |

The baseline dataset is intentionally small because its expected financial results are precisely known.

The normal workload is suitable for introductory processing experiments.

The incremental batches exercise duplicate deliveries, stale versions, invalid records, updates and deletions.

These datasets serve different purposes and must not be treated as interchangeable.

## **3.3 Functional requirements**

Our M02 integration must support:

| Requirement            | Expected behavior                                       |
| ---------------------- | ------------------------------------------------------- |
| Source integrity       | Verify original SHA-256 hashes                          |
| Parameter validation   | Reject invalid dates, currencies and identifiers        |
| Namespace independence | Resolve governed storage from configuration             |
| Monetary correctness   | Preserve four decimal places                            |
| Timezone correctness   | Use Asia/Singapore business dates                       |
| Reproducibility        | Equivalent inputs produce equivalent results            |
| Governance             | Access files and tables through Unity Catalog           |
| Observability          | Record execution evidence                               |
| Regression safety      | Preserve existing M01 and Lesson 09 behavior            |
| Cloud portability      | Support a Free Edition laboratory and enterprise design |

## **3.4 Non-functional requirements**

The proposed production architecture should additionally support:

- Least-privilege authorization.
- Environment isolation.
- Controlled dependency versions.
- Independent compute lifecycles.
- Source retention.
- Failure recovery.
- Cost attribution.
- Traceable code changes.
- Repeatable deployment.

M02 establishes these foundations. It does not yet implement a complete production banking platform with every enterprise security, reliability and regulatory control.

# **4. Integrated platform architecture**

## **4.1 Enterprise Azure Databricks architecture**

Engineers and analysts

Microsoft Entra ID

**Databricks-managed control plane**

Workspace services

Job orchestration

Compute management

Governance services

**Classic compute**

Customer Azure compute environment

Spark driver

Worker 1

Worker N

**Serverless compute**

Databricks-managed compute environment

Managed execution

Managed scaling and provisioning

**Governed persistent storage**

Azure Databricks access connector and managed identity where applicable

Landing volumes

Delta tables

Control evidence

Conceptual enterprise architecture. Actual network paths depend on deployment, connectivity configuration and compute type.

## **4.2 Control plane responsibilities**

The control plane provides platform management and coordination capabilities.

These include workspace services, compute management, job orchestration, APIs and governance-related services.

The control plane is not normally responsible for executing every Spark task or physically processing every transaction record.

## **4.3 Compute plane responsibilities**

The compute plane provides the resources required to execute workloads.

Depending on compute type, responsibilities include:

- Running Python and SQL workloads.
- Executing Spark tasks.
- Reading and writing governed storage.
- Performing joins and aggregations.
- Managing execution memory.
- Exchanging shuffle data.
- Returning query results.

Classic and serverless compute differ in provisioning responsibilities, configuration flexibility and infrastructure boundaries.

## **4.4 Identity and authorization flow**

Cloud storageUnity CatalogExecution computeDatabricks workspaceEngineer or job identityCloud storageUnity CatalogExecution computeDatabricks workspaceEngineer or job identity#chatgpt-mermaid-\_r_9a5\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9a5\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9a5\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9a5\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9a5\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9a5\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9a5\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9a5\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9a5\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9a5\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9a5\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9a5\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9a5\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9a5\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9a5\_ p{margin:0;}#chatgpt-mermaid-\_r_9a5\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_9a5\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9a5\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9a5\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_9a5\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9a5\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9a5\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9a5\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9a5\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9a5\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9a5\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9a5\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_9a5\_ .labelText,#chatgpt-mermaid-\_r_9a5\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9a5\_ .loopText,#chatgpt-mermaid-\_r_9a5\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9a5\_ .sectionTitle,#chatgpt-mermaid-\_r_9a5\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9a5\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_9a5\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9a5\_ .noteText,#chatgpt-mermaid-\_r_9a5\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_9a5\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9a5\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9a5\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9a5\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_9a5\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_9a5\_ .actor-man circle,#chatgpt-mermaid-\_r_9a5\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_9a5\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9a5\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9a5\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9a5\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9a5\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticate and submit workloadStart or attach executionResolve governed sourceEvaluate applicable authorizationAuthorized metadata and accessRead source dataReturn dataValidate and reconcileReturn execution resultsDisplay results and diagnostics

This is a conceptual responsibility sequence, not an observed network trace.

The executing principal, workspace identity and cloud storage identity may be different entities.

## **4.5 Free Edition architecture**

Our learning environment uses a simpler deployment.

Databricks Free Edition workspace

Python notebooks

SQL editor

Supported serverless compute

Unity Catalog — workspace catalog

Managed volumes and Delta tables

Free Edition allows us to practice the fundamental engineering model without provisioning an enterprise Azure networking and identity infrastructure.

It does not establish production-equivalent networking, availability, administrative or compliance capabilities.

# **5. Detailed technical engineering**

## **5.1 Workspace organization**

A reproducible engineering project should separate source code, configuration, data, tests and operational evidence.

Our proposed workspace organization is:

```plaintext
Workspace/
└── Banking/
    ├── development/
    │   ├── notebooks/
    │   │   ├── 01_environment_inspection
    │   │   ├── 02_source_verification
    │   │   ├── 03_baseline_reconciliation
    │   │   └── 04_metadata_inspection
    │   ├── src/
    │   ├── tests/
    │   └── config/
    └── Git folders/
        └── banking-data-engineering/
```

Persistent business data belongs in Unity Catalog tables and volumes, not inside the notebook source tree.

| Asset                     | Preferred location                          |
| ------------------------- | ------------------------------------------- |
| Notebook source           | Git folder or workspace                     |
| Reusable Python modules   | Git repository or packaged library          |
| Unit tests                | Git repository                              |
| Environment configuration | Version-controlled non-secret configuration |
| Credentials               | Approved identity or secret management      |
| Incoming data files       | Unity Catalog volume                        |
| Transactional data        | Managed Delta tables                        |
| Operational checkpoints   | Dedicated governed storage                  |
| Execution evidence        | Governed control tables or evidence storage |

## **5.2 Git integration and reproducibility**

The original Lesson 09 archive contains a real Git bundle and recorded commit history.

The recovered repository has these commits:

```plaintext
41422be Document currency reconciliation invariant
56baece Add reproducible M01 banking reconciliation notebook
```

The current recorded `main` and `feature/reconciliation-docs` branches point to:

```plaintext
41422bec3aee0d6fb0cec5af5c70f4fa3e4ddf38
```

This was inspected from the original Git bundle, rather than generated as an illustrative commit identifier.

### **Proposed production development workflow**

\#chatgpt-mermaid-\_r_9bi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9bi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9bi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9bi\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9bi\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9bi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9bi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9bi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9bi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9bi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9bi\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9bi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9bi\_ p{margin:0;}#chatgpt-mermaid-\_r_9bi\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9bi\_ .label text,#chatgpt-mermaid-\_r_9bi\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .node rect,#chatgpt-mermaid-\_r_9bi\_ .node circle,#chatgpt-mermaid-\_r_9bi\_ .node ellipse,#chatgpt-mermaid-\_r_9bi\_ .node polygon,#chatgpt-mermaid-\_r_9bi\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .rough-node .label text,#chatgpt-mermaid-\_r_9bi\_ .node .label text,#chatgpt-mermaid-\_r_9bi\_ .image-shape .label,#chatgpt-mermaid-\_r_9bi\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9bi\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .rough-node .label,#chatgpt-mermaid-\_r_9bi\_ .node .label,#chatgpt-mermaid-\_r_9bi\_ .image-shape .label,#chatgpt-mermaid-\_r_9bi\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9bi\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9bi\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9bi\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9bi\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9bi\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9bi\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9bi\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9bi\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9bi\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9bi\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9bi\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9bi\_ .icon-shape,#chatgpt-mermaid-\_r_9bi\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9bi\_ .icon-shape p,#chatgpt-mermaid-\_r_9bi\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9bi\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9bi\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9bi\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9bi\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9bi\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9bi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9bi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9bi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9bi\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9bi\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9bi\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9bi\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9bi\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .node rect,#chatgpt-mermaid-\_r_9bi\_ .node circle,#chatgpt-mermaid-\_r_9bi\_ .node ellipse,#chatgpt-mermaid-\_r_9bi\_ .node polygon,#chatgpt-mermaid-\_r_9bi\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9bi\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9bi\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9bi\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9bi\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9bi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Main branchFeature branchCode changesUnit testsPull requestReview and integration testsMergeDeploy approved revisionExecute workload

A production job should execute an identifiable, approved code revision.

Running a notebook directly from a mutable development folder can make it difficult to determine which source version produced a particular financial report.

### **Recover the original local repository**

```bash
git clone lesson09/evidence/practice.bundle banking-repository

cd banking-repository

git log --oneline --all
git branch -a
git rev-parse HEAD
```

A Git bundle is a portable Git repository transfer mechanism. It does not automatically create a remote GitHub or Azure DevOps repository.

## **5.3 Notebook execution state**

Consider this notebook:

```python
# Cell 1
currency = "SGD"
```

```python
# Cell 2
currency = "USD"
```

```python
# Cell 3
print(currency)
```

Executing all cells sequentially produces:

```plaintext
USD
```

But executing Cell 1 followed directly by Cell 3 produces:

```plaintext
SGD
```

The source code has not changed, yet the result differs because the execution history differs.

**Clean sequential run**

Cell 1: SGD

Cell 2: USD

Result: USD

**Out-of-order run**

Cell 1: SGD

Cell 2 skipped

Result: SGD

For reproducible workloads:

- Initialize configuration explicitly.
- Avoid dependencies on manually executed cells.
- Encapsulate business logic in functions.
- Validate parameters before reading or writing data.
- Run regression tests from clean processes.
- Persist important results independently of notebook output.

## **5.4 Parameterized execution**

The original Lesson 09 notebook already defines the following parameter contract.

| Parameter    | Default or M02 value |
| ------------ | -------------------- |
| `catalog`    | `workspace`          |
| `schema`     | `banking_bronze`     |
| `volume`     | `m01_fixtures`       |
| `start_date` | `2026-12-25`         |
| `end_date`   | `2026-12-26`         |
| `currency`   | `ALL`                |

The M02 schema value replaces the original Lesson 09 default of `lesson09`.

The underlying reconciliation function remains unchanged.

```python
dbutils.widgets.text("catalog", "workspace")

dbutils.widgets.text(
    "schema",
    "banking_bronze"
)

dbutils.widgets.text(
    "volume",
    "m01_fixtures"
)

dbutils.widgets.text(
    "start_date",
    "2026-12-25"
)

dbutils.widgets.text(
    "end_date",
    "2026-12-26"
)

dbutils.widgets.dropdown(
    "currency",
    "ALL",
    ["ALL", "SGD", "USD"]
)
```

### **Configuration versus business logic**

Poor implementation:

```python
if environment == "development":
    amount = float(record["amount"])
else:
    amount = Decimal(record["amount"])
```

This changes financial semantics between environments.

Preferred implementation:

```python
amount = Decimal(record["amount"])
```

Only the governed source and target locations should change when moving between development and production, unless a deliberate, reviewed business-rule change is required.

## **5.5 Compute selection**

Compute selection is an engineering decision involving workload characteristics, runtime compatibility, governance and cost.

| Compute type                | Suitable workload                                                  |
| --------------------------- | ------------------------------------------------------------------ |
| Serverless notebook compute | Interactive development and supported Python/Spark workloads       |
| Serverless job compute      | Supported scheduled or automated workloads                         |
| Classic all-purpose compute | Development requiring additional infrastructure or runtime control |
| Classic job compute         | Automated workloads requiring explicit cluster configuration       |
| SQL warehouse               | SQL analytics, reporting and BI workloads                          |

### **Workload selection matrix**

| Requirement                                | Preferred starting point   |
| ------------------------------------------ | -------------------------- |
| Learn Spark DataFrames                     | Serverless notebook        |
| Reconcile 100 synthetic transactions       | Notebook or SQL warehouse  |
| Execute nightly transformation             | Job compute                |
| Run BI dashboards                          | SQL warehouse              |
| Require specialized runtime configuration  | Evaluate classic compute   |
| Require explicit node sizing               | Classic compute            |
| Minimize infrastructure management         | Serverless                 |
| Investigate worker-level hardware behavior | Compatible classic compute |

The best compute option is workload-dependent. Serverless is not automatically cheaper for every workload, and classic compute is not automatically faster.

## **5.6 Driver and worker execution**

In a conventional Spark cluster architecture:

**Driver**

Application coordination · planning · scheduling

**Worker 1**

Executor resources

Task

Task

**Worker 2**

Executor resources

Task

Task

**Worker 3**

Executor resources

Task

Task

Distributed data files

The driver coordinates the application. Executors perform distributed tasks.

For serverless and Spark Connect environments, client, session and execution responsibilities may be separated differently. Do not assume every notebook Python process is the traditional Spark driver JVM.

### **Why our 100-row fixture does not require a large cluster**

For a small workload:

\\[ T\_{total}=T\_{startup}+T\_{planning}+T\_{execution}+T\_{result} \\]

If the actual data processing takes 0.1 seconds but startup and planning take several seconds, adding more workers may have little benefit.

Small datasets are excellent for validating correctness but poor for measuring distributed scalability.

## **5.7 Databricks Runtime and dependencies**

Databricks Runtime packages compatible versions of components such as:

- Apache Spark.
- Python.
- JVM components.
- Delta Lake integration.
- Databricks-specific execution capabilities.
- Supported libraries.

Classic compute generally exposes more explicit runtime selection, while serverless environments use managed environment versions and supported dependency configuration.

For reproducibility, record the available environment metadata.

```python
import platform
import sys

environment = {
    "python_version": platform.python_version(),
    "python_implementation": platform.python_implementation(),
    "platform": platform.platform(),
    "python_executable": sys.executable
}

print(environment)
```

Inside Databricks, also inspect:

```python
print("Spark version:", spark.version)
```

Record the runtime or serverless environment version from the supported workspace interface.

Do not assume all Spark configuration properties or JVM internals are accessible from serverless compute.

## **5.8 Spark Connect**

Spark Connect separates a client-facing API from remote Spark execution.

```plaintext
Python client
    │
    ├── DataFrame API calls
    │
    ▼
Logical plan representation
    │
    ▼
Remote Spark execution service
    │
    ▼
Distributed execution
    │
    ▼
Results returned to client
```

This differs from the traditional PySpark architecture in which Python communicates with a closely associated Spark driver JVM.

Consequences include differences in:

- Access to JVM internals.
- Availability of RDD-oriented APIs.
- SparkContext access.
- Session configuration.
- Local versus remote execution.
- Dependency handling.

Our Lesson 09 reconciliation module uses ordinary Python and therefore does not depend on Spark JVM internals.

Future distributed implementations will use supported DataFrame and SQL APIs.

## **5.9 Photon**

Photon is Databricks' native vectorized execution engine for supported SQL and DataFrame workloads.

Conceptually, instead of processing every value through an individual row-oriented interpretation path, vectorized execution processes batches of values.

**Row-oriented illustration**

100.00

Process row

250.00

Process row

75.00

Process row

300.00

Process row

**Vectorized illustration**

100.00

250.00

75.00

300.00

Process value batch

Potential benefits include improved CPU utilization, reduced interpretation overhead and efficient processing of columnar data.

However, Photon does not automatically accelerate arbitrary Python loops or every user-defined function.

Our local `Decimal` reconciliation function is not a Photon benchmark.

## **5.10 Governed banking hierarchy**

We retain the Lesson 11 namespace design.

```plaintext
workspace
├── banking_bronze
│   ├── m01_fixtures             [VOLUME]
│   └── transactions_raw         [TABLE]
├── banking_silver
│   └── transactions             [TABLE]
├── banking_gold
│   └── daily_reconciliation     [TABLE]
└── banking_control
    └── reconciliation_runs       [TABLE]
```

For M02, we will also use an isolated demonstration schema:

```plaintext
workspace.banking_lab12
```

This prevents foundational experiments from interfering with the future production-style medallion pipelines.

# **6. Practical implementation — Banking M02 integration laboratory**

## **6.1 Implementation package**

I have created the M02 integration package using the recovered original M01 fixtures and Lesson 09 notebook.

**Download banking-m02.zip**

Original fixtures, notebooks, integration code, SQL setup, regression tests and actual execution evidence

The original artifacts are preserved without changing their financial business logic.

### **Package structure**

```plaintext
m02/
├── README.md
├── integrate.py
├── test_integration.py
├── setup.sql
├── lesson12_notebook.py
│
├── integration-result.json
├── integration-tests.txt
├── m01-tests.txt
├── lesson09-tests.txt
│
├── banking-m01/
│   ├── pipeline.py
│   ├── test_pipeline.py
│   ├── DATA_DICTIONARY.md
│   └── fixtures/
│
└── lesson09/
    ├── banking_reconcile.py
    ├── lesson09_banking_reconcile.py
    ├── test_reconcile.py
    ├── fixtures/
    └── evidence/
```

The new integration layer uses the original Lesson 09 reconciliation module instead of implementing an unrelated replacement.

## **6.2 Implementation responsibilities**

| Component                  | Responsibility                                  |
| -------------------------- | ----------------------------------------------- |
| `integrate.py`             | Verify source files and execute reconciliation  |
| `test_integration.py`      | Validate integration invariants                 |
| `setup.sql`                | Establish required laboratory namespaces        |
| `lesson12_notebook.py`     | Adapt original notebook to M02 governed volume  |
| `integration-result.json`  | Record actual local results                     |
| Original M01 package       | Preserve source datasets and CDC implementation |
| Original Lesson 09 package | Preserve reconciliation logic and Git evidence  |

## **6.3 Source integrity verification**

The original M01 manifest contains SHA-256 hashes for 11 fixture files.

Our integration implementation verifies every listed file.

```python
from pathlib import Path
from hashlib import sha256
import json


def verify(root):
    manifest = json.loads(
        (root / "manifest.json").read_text()
    )

    for name, digest in manifest["files"].items():

        payload = (root / name).read_bytes()

        actual = sha256(payload).hexdigest()

        if actual != digest:
            raise ValueError(
                "Hash mismatch: " + name
            )

    return len(manifest["files"])
```

### **Integrity verification flow**

Original manifest

Expected SHA-256

Actual fixture files

Calculate SHA-256

Compare expected and actual digests

Match: continue

Mismatch: fail

A hash verifies byte-level integrity relative to a trusted expected digest.

It does not independently establish the authenticity of a manifest. An attacker able to modify both a file and its expected hash could defeat this simple integrity mechanism.

A production design would additionally protect or digitally sign the manifest.

## **6.4 Verify the original Lesson 09 fixture**

The integration also compares the original M01 baseline with the fixture packaged inside Lesson 09.

```python
m01_source = (
    ROOT
    / "banking-m01"
    / "fixtures"
    / "source"
    / "transactions.jsonl"
).read_bytes()

lesson09_source = (
    ROOT
    / "lesson09"
    / "fixtures"
    / "source"
    / "transactions.jsonl"
).read_bytes()

if m01_source != lesson09_source:
    raise ValueError(
        "Lesson 09 source mismatch"
    )
```

Actual verification:

| Attribute                    | Result    |
| ---------------------------- | --------- |
| Original source bytes        | 24,342    |
| Baseline transaction records | 100       |
| M01 versus Lesson 09 bytes   | Identical |
| Manifest files verified      | 11        |
| Integrity result             | PASS      |

Original baseline SHA-256:

```plaintext
9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c
```

## **6.5 Exact monetary representation**

The original Lesson 09 module converts monetary amounts into scaled integer units.

For scale \\(s=4\\):

\\[ Units=Amount\times10^4 \\]

For example:

\\[ 139.3456\times10^4=1,393,456 \\]

Debit transactions receive a negative sign, while credit transactions receive a positive sign.

\\[ SignedUnits= \begin{cases} Units & \text{CREDIT}\\\ -Units & \text{DEBIT} \end{cases} \\]

The final amount is:

\\[ NetAmount=\frac{\sum SignedUnits}{10^4} \\]

This avoids binary floating-point representation errors for the supported fixed-scale monetary values.

### **Fixed-scale monetary reconciliation**

Illustrative amounts using four decimal places and one currency.

Credit amount (SGD)

Debit amount (SGD)

Credit units

1,393,456

Debit units

-251,234

Net units

1,142,222

Exact net amount

# **SGD 114.2222**

The interactive example uses a bounded integer range. The actual Python implementation uses `Decimal` and Python integers.

## **6.6 Business-date normalization**

A banking business date is not necessarily the UTC calendar date.

For example:

```plaintext
UTC posting time:
2026-12-24 18:30:00 UTC

Singapore posting time:
2026-12-25 02:30:00 SGT

Business date:
2026-12-25
```

The same instant belongs to different calendar dates in UTC and Singapore.

The original Python implementation uses:

```python
from datetime import datetime
from zoneinfo import ZoneInfo

timestamp = datetime.fromisoformat(
    record["posted_at"]
)

business_date = timestamp.astimezone(
    ZoneInfo("Asia/Singapore")
).date()
```

The corresponding Spark expression is:

```python
from pyspark.sql import functions as F

spark.conf.set(
    "spark.sql.session.timeZone",
    "UTC"
)

df = df.withColumn(
    "business_date",
    F.to_date(
        F.from_utc_timestamp(
            F.to_timestamp("posted_at"),
            "Asia/Singapore"
        )
    )
)
```

The explicit UTC session setting is important for this particular conversion approach.

## **6.7 Actual integration implementation**

The new `integrate.py` combines integrity verification, namespace configuration, reconciliation and evidence collection.

Its core logic is:

```python
def run(p, root=ROOT / "banking-m01/fixtures"):

    start = time.perf_counter()

    verified_files = verify(root)

    data = (
        root / "source/transactions.jsonl"
    ).read_bytes()

    original_lesson09 = (
        ROOT
        / "lesson09/fixtures/source/transactions.jsonl"
    ).read_bytes()

    if data != original_lesson09:
        raise ValueError(
            "Lesson 09 source mismatch"
        )

    result = report(
        reconcile(data, p),
        p
    )

    return {
        "business_result": result,

        "evidence": {
            "verified_files": verified_files,
            "namespace": p.root,
            "source_bytes": len(data),
            "python": platform.python_version(),
            "elapsed_seconds":
                time.perf_counter() - start,

            "completed_at":
                datetime.now(timezone.utc).isoformat(),

            "execution":
                "local Python, not Databricks"
        }
    }
```

Notice the separation between:

```plaintext
business_result
```

and:

```plaintext
evidence
```

The business result should remain deterministic.

The evidence contains runtime-specific information such as execution duration and completion timestamp.

## **6.8 Execute the integration locally**

After extracting the package:

```bash
cd m02

python integrate.py
```

Run the new integration regression tests:

```bash
python -m unittest -v test_integration
```

Run the original M01 tests:

```bash
cd banking-m01

python -m unittest -v
```

Run the original Lesson 09 tests:

```bash
cd ../lesson09

python -m unittest -v
```

No external Python packages are required for these local integration tests.

The cloud notebook requires a compatible Databricks Python and Spark environment.

## **6.9 Actual reconciliation results**

The integration executed successfully against the original baseline.

Baseline transactions

# **100**

Original M01 fixture

Reconciliation groups

# **4**

Date and currency

Source integrity

# **11/11**

Manifest-listed files verified

Financial reconciliation

# **PASS**

Exact expected controls

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

SGD net amount

USD net amount

-400-2000200400Dec 25Dec 26

The chart displays separate currency amounts. It does not represent a consolidated monetary total.

## **6.10 Parameterized reconciliation demonstration**

### **Explore the verified M01 reconciliation**

Business dateBoth dates

CurrencyAll currencies

Selected transactions

# **100**

Output groups

# **4**

| Business date | Currency | Net amount |
| ------------- | -------- | ---------- |
| 2026-12-25    | SGD      | 115.0000   |
| 2026-12-25    | USD      | -140.0000  |
| 2026-12-26    | SGD      | 365.0000   |
| 2026-12-26    | USD      | -390.0000  |

SGD net amount

480.0000

USD net amount

-530.0000

Interactive filtering of actual verified control totals. Changing these controls does not launch a Databricks workload.

## **6.11 Independent Python and Spark reconciliation**

The adapted Lesson 12 notebook retains an important design from Lesson 09.

It first calculates the expected result using ordinary Python.

It then independently calculates the result using Spark DataFrames.

\#chatgpt-mermaid-\_r_9l7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9l7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9l7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9l7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9l7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9l7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9l7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9l7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9l7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9l7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9l7\_ p{margin:0;}#chatgpt-mermaid-\_r_9l7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9l7\_ .label text,#chatgpt-mermaid-\_r_9l7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .node rect,#chatgpt-mermaid-\_r_9l7\_ .node circle,#chatgpt-mermaid-\_r_9l7\_ .node ellipse,#chatgpt-mermaid-\_r_9l7\_ .node polygon,#chatgpt-mermaid-\_r_9l7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .rough-node .label text,#chatgpt-mermaid-\_r_9l7\_ .node .label text,#chatgpt-mermaid-\_r_9l7\_ .image-shape .label,#chatgpt-mermaid-\_r_9l7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9l7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .rough-node .label,#chatgpt-mermaid-\_r_9l7\_ .node .label,#chatgpt-mermaid-\_r_9l7\_ .image-shape .label,#chatgpt-mermaid-\_r_9l7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9l7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9l7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9l7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9l7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9l7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9l7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9l7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9l7\_ .icon-shape,#chatgpt-mermaid-\_r_9l7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9l7\_ .icon-shape p,#chatgpt-mermaid-\_r_9l7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9l7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9l7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9l7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9l7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9l7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9l7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9l7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9l7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9l7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9l7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9l7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9l7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9l7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9l7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9l7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .node rect,#chatgpt-mermaid-\_r_9l7\_ .node circle,#chatgpt-mermaid-\_r_9l7\_ .node ellipse,#chatgpt-mermaid-\_r_9l7\_ .node polygon,#chatgpt-mermaid-\_r_9l7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9l7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9l7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9l7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9l7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9l7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Original M01 sourceSHA-256 validationPython reconciliationSpark DataFramereconciliationCompare exact controlsEquivalent results?PASSFail workloadYesNo

The Spark aggregation uses:

```python
full = transformed.groupBy(
    "business_date",
    "currency"
).agg(
    F.count("*").alias("count"),

    F.sum("signed_amount").alias(
        "net_amount"
    )
)
```

The full baseline is validated before the parameter filter is applied.

This prevents a narrow filter from concealing errors in another date or currency group.

The Python path has been executed locally. The Spark path is included in the adapted notebook but still requires live Databricks execution.

# **7. Execution internals, diagnostics and cost engineering**

## **7.1 End-to-end workload lifecycle**

EvidenceSpark executionPython clientSource volumeUnity CatalogNotebook or jobEvidenceSpark executionPython clientSource volumeUnity CatalogNotebook or job#chatgpt-mermaid-\_r_9le\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9le\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9le\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9le\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9le\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9le\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9le\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9le\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9le\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9le\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9le\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9le\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9le\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9le\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9le\_ p{margin:0;}#chatgpt-mermaid-\_r_9le\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_9le\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9le\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9le\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_9le\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9le\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9le\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9le\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9le\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9le\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_9le\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9le\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_9le\_ .labelText,#chatgpt-mermaid-\_r_9le\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9le\_ .loopText,#chatgpt-mermaid-\_r_9le\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9le\_ .sectionTitle,#chatgpt-mermaid-\_r_9le\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_9le\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_9le\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9le\_ .noteText,#chatgpt-mermaid-\_r_9le\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_9le\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9le\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9le\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_9le\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_9le\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_9le\_ .actor-man circle,#chatgpt-mermaid-\_r_9le\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_9le\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9le\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9le\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9le\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9le\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9le\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9le\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9le\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Initialize parametersResolve source volumeAuthorized accessRead original sourceSource bytesVerify SHA-256Calculate expected controlsSubmit DataFrame computationRead source recordsParse and aggregateReconciliation resultsCompare expected and actualRecord result and diagnostics

This is the intended cloud execution flow. It is not a captured Databricks execution trace.

## **7.2 Spark logical and physical plans**

Consider:

```python
result = (
    df.groupBy("business_date", "currency")
      .agg(
          F.count("*").alias("transaction_count"),
          F.sum("signed_amount").alias("net_amount")
      )
)
```

Spark represents the requested computation as a logical plan, applies analysis and optimization, and constructs a physical execution plan.

**DataFrame API**

groupBy · count · sum

**Unresolved logical plan**

Requested relations and expressions

**Analyzed logical plan**

Resolved columns and data types

**Optimized logical plan**

Logical transformation rules

**Physical plan**

Execution operators and exchanges

**Distributed execution**

Stages · tasks · partitions

Inspect the plan:

```python
result.explain("extended")
```

Or:

```python
result.explain("formatted")
```

An illustrative physical plan could contain:

```plaintext
AdaptiveSparkPlan
└── HashAggregate
    └── Exchange
        └── HashAggregate
            └── Project
                └── Scan
```

This is a representative aggregation plan, not an actual plan captured during M02.

The actual plan depends on runtime, execution engine, input format, optimizer decisions and configuration.

## **7.3 Partial and final aggregation**

Distributed aggregation commonly separates local partial aggregation from final aggregation.

Partition 1

SGD: +100

Partition 2

SGD: −35

Partition 3

SGD: +50

Exchange by aggregation key

Final aggregation

# **SGD 115.0000**

Illustrative partition-level values, not observed M01 partition statistics.

The mathematical property that enables this approach is associativity of exact integer addition:

\\[ \sum\_{i=1}^{N}x_i = \sum\_{j=1}^{P} \left(\sum\_{i\in Partition_j}x_i\right) \\]

With fixed-scale decimal or integer arithmetic and no overflow, the aggregation can preserve exact monetary semantics across different partitioning strategies.

Floating-point arithmetic does not generally provide the same strict associativity.

## **7.4 Execution latency decomposition**

A more useful performance model than simply measuring total notebook duration is:

\\[ T\_{total}= T\_{queue} +T\_{startup} +T\_{metadata} +T\_{planning} +T\_{execution} +T\_{result} \\]

These components may overlap in real systems, so this additive model is a simplified critical-path illustration.

Consider the following hypothetical execution.

### **Illustrative 15-second workload**

Queue

2s

Startup

5s

Metadata

1s

Planning

1s

Execution

5s

Result

1s

Illustrative timing breakdown, not measured Databricks telemetry.

If execution time is reduced from five seconds to one second, total time becomes eleven seconds.

The overall speedup is:

\\[ Speedup=\frac{15}{11}\approx1.36 \\]

Even though the execution component became five times faster, the complete workload became only about 36% faster in throughput terms for sequential runs.

This is a practical application of Amdahl's Law.

## **7.5 Execution diagnostics**

Different Databricks interfaces expose different diagnostic information.

| Diagnostic interface           | Information                                           |
| ------------------------------ | ----------------------------------------------------- |
| Notebook execution output      | Cell results and exceptions                           |
| Spark UI, where available      | Jobs, stages, tasks, executors                        |
| Query profile                  | SQL operator-level execution details                  |
| Job run history                | Task attempts, status and duration                    |
| Compute metrics                | CPU, memory and resource behavior                     |
| Delta history                  | Committed table operations                            |
| Unity Catalog metadata         | Object identity, privileges and storage relationships |
| System tables, where available | Account-level operational and billing telemetry       |

For serverless compute, some classic Spark UI or infrastructure-level diagnostics may be unavailable or replaced by other supported interfaces.

## **7.6 Important performance metrics**

| Metric                  | Engineering interpretation       |
| ----------------------- | -------------------------------- |
| Input rows              | Logical processing volume        |
| Input bytes             | Physical scan volume             |
| Output rows             | Result cardinality               |
| Shuffle read/write      | Distributed data exchange        |
| Spill bytes             | Memory pressure during execution |
| Task duration           | Individual work-unit latency     |
| Task skew               | Uneven distribution of work      |
| CPU utilization         | Compute resource consumption     |
| Startup duration        | Provisioning overhead            |
| DBU consumption         | Databricks usage measurement     |
| Failure and retry count | Reliability and wasted execution |

We will investigate these metrics in greater depth during Phase 03.

## **7.7 Lesson 10 compute methodology**

The original Lesson 10 compute experiment files were not present among the recovered artifacts available for this execution.

Consequently, I am carrying forward its compute-selection and performance-investigation methodology, but I cannot reproduce or claim its original measured timings.

The following cost and scaling examples are explicitly illustrative.

## **7.8 Classic compute cost model**

A simplified classic compute cost model is:

\\[ C\_{classic} = C\_{VM} +C\_{DBU} +C\_{storage} +C\_{network} +C\_{other} \\]

For a fixed-size cluster:

\\[ C\_{VM}=T(N_dc_d+N_wc_w) \\]

Where:

- \\(T\\): running time in hours.
- \\(N_d\\): driver count.
- \\(N_w\\): worker count.
- \\(c_d\\): hourly driver VM price.
- \\(c_w\\): hourly worker VM price.

The DBU component is:

\\[ C\_{DBU}=T\times DBU\_{hour}\times Price\_{DBU} \\]

Actual billing depends on cloud, workload SKU, contract, region, resource configuration and usage measurement.

## **7.9 Interactive compute cost calculator**

### **Illustrative classic compute cost model**

One driver and configurable workers, assuming identical per-node rates.

Workers

## **4**

Running time

## **30 min**

VM cost/node/hour (USD)

DBUs/node/hour

Price per DBU (USD)

Runs per month

VM cost per run

$1.25

DBU cost per run

$1.13

Total per run

# **$2.38**

Estimated monthly cost

# **$71.25**

Hypothetical rates, not current Azure or Databricks prices. Excludes storage, network, taxes, discounts and other charges.

## **7.10 Serverless cost model**

A simplified serverless model is:

\\[ C\_{serverless} = DBU\_{consumed}\times Price\_{SKU} +C\_{additional} \\]

Unlike classic compute, the user does not directly provision and separately size the underlying VM fleet in the same way.

Do not compare classic and serverless solely by the nominal DBU price. Compare the complete cost of producing the same correct business output.

## **7.11 Scale-up versus scale-out**

Consider an illustrative workload processing one million records.

| Workers | Runtime | Worker-minutes |
| ------- | ------- | -------------- |
| 2       | 40 min  | 80             |
| 4       | 23 min  | 92             |
| 8       | 15 min  | 120            |
| 16      | 12 min  | 192            |

9 min18 min27 min36 min45 min24816

05511016522024816

Doubling resources does not necessarily halve execution time.

The engineering decision depends on the service-level objective.

If the workload must finish within 25 minutes, four workers satisfy the hypothetical requirement with fewer worker-minutes than eight or sixteen workers.

If the deadline is 13 minutes, sixteen workers may be necessary under this model.

These are illustrative scaling values, not measured Lesson 10 results.

## **7.12 Cost per successful reconciliation**

A better financial workload metric is:

\\[ CostPerSuccessfulRun= \frac{TotalWorkloadCost} {SuccessfulValidatedRuns} \\]

Suppose a pipeline costs $2 per attempt and succeeds on 90 of 100 attempts.

\\[ CostPerSuccessfulRun= \frac{100\times2}{90} =\\$2.22 \\]

Failed attempts consume resources without producing an accepted financial result.

Reliability and correctness are therefore also cost-engineering concerns.

# **8. Architecture comparisons and engineering decisions**

## **8.1 Databricks versus SQL Server**

| Dimension               | SQL Server                           | Databricks                                            |
| ----------------------- | ------------------------------------ | ----------------------------------------------------- |
| Primary execution model | Relational database engine           | Distributed data and SQL processing                   |
| Storage architecture    | Database files and transaction logs  | Cloud object storage and table formats                |
| Compute lifecycle       | Instance or managed database service | Independently provisioned compute                     |
| Transactional storage   | Database engine-managed              | Delta Lake for Delta tables                           |
| Metadata governance     | System catalogs and permissions      | Unity Catalog                                         |
| Development             | T-SQL, procedures, applications      | Notebooks, SQL, Python, Git                           |
| Workload orchestration  | SQL Agent, SSIS or external tools    | Lakeflow Jobs                                         |
| Parallelism             | Engine operators and worker threads  | Distributed tasks and execution resources             |
| Performance diagnostics | DMVs, execution plans, Query Store   | Query profiles, plans, Spark and job diagnostics      |
| Typical strengths       | OLTP and relational workloads        | Large-scale analytical and data engineering workloads |

Databricks is not a universal replacement for SQL Server.

Our enterprise banking architecture will retain transactional source systems while using Databricks for downstream data engineering, analytics and reporting.

## **8.2 SSIS versus Databricks**

| SSIS concept           | Databricks counterpart in purpose          |
| ---------------------- | ------------------------------------------ |
| SSIS project           | Git-managed engineering project            |
| Package                | Notebook, script or pipeline               |
| Control flow           | Lakeflow Jobs task graph                   |
| Data flow              | Spark DataFrame or SQL transformations     |
| Connection manager     | Governed connection or storage integration |
| Package parameter      | Notebook or job parameter                  |
| SSIS Catalog execution | Job run history and operational evidence   |
| Script task            | Python or supported code task              |

These are conceptual mappings. SSIS and Databricks have different execution engines, deployment models and failure semantics.

## **8.3 Local Python versus distributed Spark**

| Characteristic                         | Local Python                          | Spark                                                     |
| -------------------------------------- | ------------------------------------- | --------------------------------------------------------- |
| Execution scope                        | Single process in this implementation | Distributed execution                                     |
| Monetary representation                | Decimal and scaled integers           | DECIMAL or scaled integer columns                         |
| Startup overhead                       | Usually small                         | Can be significant                                        |
| Suitable for 100-row control fixture   | Yes                                   | Yes, primarily for integration validation                 |
| Suitable for terabyte-scale processing | Not this implementation               | Designed for distributed workloads                        |
| Infrastructure requirements            | Python environment                    | Spark-compatible compute                                  |
| Governance integration                 | Depends on environment                | Unity Catalog integration on supported Databricks compute |

Our independent Python implementation is valuable as a reference oracle for validating Spark results.

It is not intended to replace the future distributed pipeline.

## **8.4 Managed tables versus volumes**

| Requirement                           | Recommended object                |
| ------------------------------------- | --------------------------------- |
| Preserve original JSONL files         | Volume                            |
| Preserve CSV reference extracts       | Volume                            |
| Query validated transactions          | Managed Delta table               |
| Store financial reconciliation        | Managed Delta table               |
| Store file-based test evidence        | Governed volume                   |
| Maintain queryable run history        | Control table                     |
| Access existing external landing zone | External volume where appropriate |

## **8.5 Workload architecture decision**

For our current M02 laboratory, the selected approach is:

| Decision               | Selection                      | Rationale                          |
| ---------------------- | ------------------------------ | ---------------------------------- |
| Environment            | Free Edition                   | Learning-focused deployment        |
| Source data            | Original M01 fixtures          | Known financial controls           |
| File access            | Managed volume                 | Governed namespace                 |
| Development            | Python notebook                | Reuse existing implementation      |
| Execution              | Supported serverless compute   | Reduced infrastructure management  |
| Financial oracle       | Original Python reconciliation | Independent exact calculation      |
| Distributed comparison | Spark DataFrame                | Preparation for Phase 03           |
| Experimental target    | Isolated laboratory schema     | Avoid future pipeline interference |
| Production integration | Deferred                       | Requires enterprise resources      |

# **9. Enterprise banking integration architecture**

## **9.1 Target banking data platform**

SQL Server core banking

Payment processing

Reference systems

**Ingestion boundary**

Snapshots · CDC · batch delivery · source manifests

Governed landing volumes

**Bronze**

Raw records · source versions · ingestion evidence

**Silver**

Validated records · deduplication · CDC application

**Gold**

Reconciliation · financial reporting · risk data products

Finance

Risk

Compliance

**Cross-cutting governance and operations**

Unity Catalog · Git · Lakeflow Jobs · audit · observability · financial controls

M02 establishes the platform foundations for this architecture. The complete medallion and incremental processing implementation belongs to later phases.

## **9.2 Proposed workload orchestration**

A future Lakeflow Jobs workflow could contain the following task dependencies.

\#chatgpt-mermaid-\_r_9ps\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_9ps\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ps\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_9ps\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_9ps\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_9ps\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_9ps\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_9ps\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_9ps\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_9ps\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9ps\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9ps\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_9ps\_ p{margin:0;}#chatgpt-mermaid-\_r_9ps\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_9ps\_ .label text,#chatgpt-mermaid-\_r_9ps\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .node rect,#chatgpt-mermaid-\_r_9ps\_ .node circle,#chatgpt-mermaid-\_r_9ps\_ .node ellipse,#chatgpt-mermaid-\_r_9ps\_ .node polygon,#chatgpt-mermaid-\_r_9ps\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .rough-node .label text,#chatgpt-mermaid-\_r_9ps\_ .node .label text,#chatgpt-mermaid-\_r_9ps\_ .image-shape .label,#chatgpt-mermaid-\_r_9ps\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_9ps\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .rough-node .label,#chatgpt-mermaid-\_r_9ps\_ .node .label,#chatgpt-mermaid-\_r_9ps\_ .image-shape .label,#chatgpt-mermaid-\_r_9ps\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_9ps\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_9ps\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9ps\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9ps\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_9ps\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9ps\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9ps\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9ps\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_9ps\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_9ps\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_9ps\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_9ps\_ .icon-shape,#chatgpt-mermaid-\_r_9ps\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_9ps\_ .icon-shape p,#chatgpt-mermaid-\_r_9ps\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_9ps\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_9ps\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_9ps\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_9ps\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_9ps\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_9ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_9ps\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_9ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_9ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ps\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_9ps\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_9ps\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9ps\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_9ps\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_9ps\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_9ps\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .node rect,#chatgpt-mermaid-\_r_9ps\_ .node circle,#chatgpt-mermaid-\_r_9ps\_ .node ellipse,#chatgpt-mermaid-\_r_9ps\_ .node polygon,#chatgpt-mermaid-\_r_9ps\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_9ps\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_9ps\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_9ps\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_9ps\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_9ps\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Validate environmentVerify source manifestIngest Bronze recordsValidate Silver recordsReconcile financial controlsPublication permitted?Publish Gold dataBlock publicationRecord execution evidenceYesNo

A successful infrastructure execution is not necessarily a successful business execution.

A job may complete all technical steps but still be required to block publication if reconciliation or data-quality controls fail.

## **9.3 Financial publication invariant**

For a banking pipeline:

\\[ Publish= SourceValid \land TransformValid \land ReconciliationValid \land Authorized \land QualityPolicySatisfied \\]

Our M01 incremental scenario deliberately contains six quarantined deliveries.

The original pipeline's engineering tests passed, but its publication control blocked the affected scenario.

M02 preserves that distinction.

A successful baseline reconciliation must not be interpreted as authorization to publish every incremental batch.

## **9.4 Production identity model**

| Identity                    | Proposed responsibility                      |
| --------------------------- | -------------------------------------------- |
| Data engineer               | Development and approved testing             |
| Ingestion service principal | Write Bronze data                            |
| Silver service principal    | Validate and transform                       |
| Gold service principal      | Produce approved reporting outputs           |
| Finance analyst             | Read approved Gold objects                   |
| Data steward                | Governance and classification                |
| Auditor                     | Read approved evidence                       |
| Platform administrator      | Infrastructure and administrative operations |

Production workload identities should receive only the privileges needed for their assigned operations.

For example, a Gold transformation identity should not automatically possess permission to modify original source files.

## **9.5 Evidence correlation model**

A future production reconciliation run should record:

| Evidence field            | Purpose                           |
| ------------------------- | --------------------------------- |
| Run identifier            | Correlate workload attempts       |
| Logical batch identifier  | Identify business processing unit |
| Source hash               | Establish source identity         |
| Code commit               | Identify executable revision      |
| Parameters                | Establish business scope          |
| Execution identity        | Attribute the workload            |
| Compute type              | Identify execution environment    |
| Runtime version           | Support reproducibility           |
| Source and target objects | Establish data dependencies       |
| Input and output counts   | Reconciliation evidence           |
| Financial control totals  | Establish business correctness    |
| Execution duration        | Performance monitoring            |
| Publication status        | Business acceptance               |
| Failure reason            | Operational investigation         |

Our current integration records a subset of these fields. It is not yet a durable enterprise audit system.

## **9.6 Reproducible evidence versus operational evidence**

Consider two executions of the same baseline.

```plaintext
Run A
    Financial result: identical
    Duration: 1.2 seconds
    Timestamp: T1

Run B
    Financial result: identical
    Duration: 1.5 seconds
    Timestamp: T2
```

The financial results should match.

The operational evidence should remain distinct.

Do not include volatile timestamps and execution durations in a business-result equality assertion.

# **10. Practical laboratories, regression testing and Milestone M02**

## **10.1 Laboratory execution strategy**

We divide the laboratories into three execution categories.

| Category                      | Execution environment        | Status                         |
| ----------------------------- | ---------------------------- | ------------------------------ |
| Local integration             | Python environment           | Actually executed              |
| Databricks Free Edition       | Your workspace               | Runnable instructions supplied |
| Enterprise Azure architecture | Enterprise cloud environment | Proposed design                |

This distinction prevents conceptual architecture and expected results from being confused with observed execution evidence.

## **Laboratory 1 — Recover and inspect the original engineering assets**

Download and extract:

Banking M02 integration laboratory

Inspect the source files:

```bash
cd m02

ls banking-m01/fixtures

ls lesson09

ls lesson09/evidence
```

The original fixtures, source code and Git evidence are included.

No new synthetic replacement for the golden baseline was generated.

## **Laboratory 2 — Execute the complete local integration**

Run:

```bash
python integrate.py
```

The actual execution produced:

```json
{
  "fixture_sha256": "9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c",
  "start": "2026-12-25",
  "end": "2026-12-26",
  "currency": "ALL",
  "status": "PASS",
  "groups": [
    {
      "date": "2026-12-25",
      "currency": "SGD",
      "count": 25,
      "net_amount": "115.0000"
    },
    {
      "date": "2026-12-25",
      "currency": "USD",
      "count": 25,
      "net_amount": "-140.0000"
    },
    {
      "date": "2026-12-26",
      "currency": "SGD",
      "count": 25,
      "net_amount": "365.0000"
    },
    {
      "date": "2026-12-26",
      "currency": "USD",
      "count": 25,
      "net_amount": "-390.0000"
    }
  ]
}
```

This is the business-result portion of the actual execution output.

### **Actual environment evidence**

| Attribute             | Observed value        |
| --------------------- | --------------------- |
| Python version        | 3.13.5                |
| Verified source files | 11                    |
| Baseline source size  | 24,342 bytes          |
| Execution duration    | Approximately 19.1 ms |
| Execution environment | Local Python          |
| Financial status      | PASS                  |

The measured duration includes local manifest verification and reconciliation.

It is not a Databricks, Spark, Photon or cloud-storage performance measurement.

## **Laboratory 3 — Execute all regression suites**

I reran the original M01 suite, the original Lesson 09 suite and the new M02 integration suite.

Actual regression execution

## **37/37**

M01 pipeline

18/18

Suite duration: 1.382 s

Lesson 09 reconciliation

11/11

Suite duration: 0.006 s

M02 integration

8/8

Suite duration: 0.099 s

All three suites executed locally. No live Databricks regression suite is included in this count.

### **New M02 integration tests**

| Test                                             | Actual result |
| ------------------------------------------------ | ------------- |
| Verify all manifest-listed files                 | PASS          |
| Repeat execution produces equal business results | PASS          |
| Namespace-independent reconciliation             | PASS          |
| Currency filtering                               | PASS          |
| Baseline transaction count                       | PASS          |
| Tampered reference file rejected                 | PASS          |
| Invalid storage identifier rejected              | PASS          |
| Reversed date range rejected                     | PASS          |

### **Tamper detection test**

The integration suite creates a temporary copy of the original fixture directory.

It modifies the copied `accounts.csv` file by appending a byte.

```python
with (root / "source/accounts.csv").open("ab") as f:
    f.write(b"x")
```

The manifest verification is expected to fail:

```python
with self.assertRaises(ValueError):
    verify(root)
```

The test passed.

The original source file was not modified.

## **Laboratory 4 — Establish the Free Edition environment**

Open your Databricks Free Edition workspace.

The following setup assumes that you have a writable Unity Catalog catalog named `workspace`.

Verify:

```sql
SHOW CATALOGS;
```

```sql
SELECT
    CURRENT_USER() AS identity,
    CURRENT_CATALOG() AS catalog,
    CURRENT_SCHEMA() AS schema;
```

If the catalog has a different name, substitute it consistently in the SQL and notebook parameters.

### **Create the banking schemas**

The package includes `setup.sql`.

```sql
CREATE SCHEMA IF NOT EXISTS
workspace.banking_bronze;

CREATE SCHEMA IF NOT EXISTS
workspace.banking_silver;

CREATE SCHEMA IF NOT EXISTS
workspace.banking_gold;

CREATE SCHEMA IF NOT EXISTS
workspace.banking_control;

CREATE SCHEMA IF NOT EXISTS
workspace.banking_lab12;
```

### **Create the managed volume**

```sql
CREATE VOLUME IF NOT EXISTS
workspace.banking_bronze.m01_fixtures;
```

### **Create the isolated M02 demonstration table**

```sql
CREATE TABLE IF NOT EXISTS
workspace.banking_lab12.reconciliation_snapshot
(
    business_date DATE,
    currency STRING,
    transaction_count BIGINT,
    net_amount DECIMAL(28,4)
)
USING DELTA;
```

The setup script establishes the required namespaces, source volume and isolated snapshot table.

The future Bronze, Silver, Gold and control table definitions remain those supplied in Lesson 11.

## **Laboratory 5 — Upload the original banking fixture**

Upload this exact file from the extracted package:

```plaintext
banking-m01/fixtures/source/transactions.jsonl
```

To:

```plaintext
/Volumes/workspace/banking_bronze/m01_fixtures/transactions.jsonl
```

Use Catalog Explorer and the managed volume's file-upload interface.

Verify from a Python notebook:

```python
from pathlib import Path
from hashlib import sha256

path = Path(
    "/Volumes/workspace/banking_bronze/"
    "m01_fixtures/transactions.jsonl"
)

payload = path.read_bytes()

print("Bytes:", len(payload))
print("Records:", len(payload.splitlines()))
print("SHA-256:", sha256(payload).hexdigest())
```

Expected:

```plaintext
Bytes: 24342
Records: 100
SHA-256:
9be95ceaa1eba598a3c572ad1416f2c83116a08e115311f2afafcea4012b1f5c
```

These expected values are grounded in actual local inspection.

For the cloud baseline laboratory, only the baseline source file is required. Full 11-file manifest verification was performed locally; reproducing it in the cloud would require uploading the complete fixture hierarchy and manifest.

## **Laboratory 6 — Import and execute the adapted Lesson 12 notebook**

The package contains:

```plaintext
lesson12_notebook.py
```

This is a Databricks source-format notebook derived from the original Lesson 09 notebook.

The primary functional configuration change is:

```python
dbutils.widgets.text(
    "schema",
    "banking_bronze"
)
```

instead of:

```python
dbutils.widgets.text(
    "schema",
    "lesson09"
)
```

The original financial transformation logic is preserved.

### **Execution steps**

### **Free Edition notebook laboratory**

0/8

Import lesson12_notebook.py into the workspace

Select supported serverless notebook compute

Confirm the catalog and schema parameters

Confirm the original source file is available

Start a fresh notebook session

Run all notebook cells sequentially

Verify Python and Spark reconciliation equality

Inspect the resulting temporary SQL view

The notebook should validate the complete baseline and compare the independent Python and Spark results.

The adapted notebook also passed local Python syntax compilation. This does not establish that its Databricks-specific APIs have executed successfully.

## **Laboratory 7 — Inspect execution plans**

After executing the notebook, inspect the aggregated DataFrame.

```python
full.explain("formatted")
```

Then inspect the filtered DataFrame.

```python
filtered.explain("extended")
```

Investigate the available operators and execution properties.

| Observation   | Engineering significance                    |
| ------------- | ------------------------------------------- |
| Scan operator | Source reading                              |
| Project       | Column selection and expression calculation |
| Filter        | Predicate evaluation                        |
| Aggregate     | Grouped computation                         |
| Exchange      | Distributed redistribution                  |
| Adaptive plan | Runtime-dependent optimization              |
| Sort          | Requested output ordering                   |

The actual operator names and plan structure may differ from the conceptual examples.

In Phase 03, we will study these operators and their execution behavior in depth.

## **Laboratory 8 — Persist a governed reconciliation snapshot**

The adapted notebook creates the temporary view:

```plaintext
lesson09_reconciliation
```

Despite its original name, the view can be reused in the M02 laboratory.

First ensure the notebook parameters select the complete baseline:

```plaintext
start_date = 2026-12-25
end_date   = 2026-12-26
currency   = ALL
```

Then execute this SQL in the same notebook session:

```sql
INSERT OVERWRITE TABLE
workspace.banking_lab12.reconciliation_snapshot

SELECT
    business_date,
    currency,
    count AS transaction_count,
    CAST(net_amount AS DECIMAL(28,4))

FROM lesson09_reconciliation;
```

The overwrite is intentional and restricted to the isolated demonstration table.

It must not be applied indiscriminately to production Gold tables.

### **Inspect the persisted result**

```sql
SELECT *
FROM workspace.banking_lab12.reconciliation_snapshot
ORDER BY business_date, currency;
```

Expected:

| Business date | Currency | Count | Net amount |
| ------------- | -------- | ----- | ---------- |
| 2026-12-25    | SGD      | 25    | 115.0000   |
| 2026-12-25    | USD      | 25    | -140.0000  |
| 2026-12-26    | SGD      | 25    | 365.0000   |
| 2026-12-26    | USD      | 25    | -390.0000  |

### **Why not append?**

If the same complete baseline were appended twice, the snapshot table would contain eight rows instead of four.

**Append twice**

Run 1: 4 rows

Run 2: +4 rows

# **8 rows**

Duplicate snapshot grain

**Overwrite snapshot**

Run 1: 4 rows

Run 2: replace

# **4 rows**

Same snapshot grain

For this complete, isolated snapshot, overwrite provides repeatable final contents.

For future incremental production pipelines, we will use appropriately designed `MERGE`, CDC and idempotency mechanisms instead of indiscriminate full-table replacement.

## **Laboratory 9 — Inspect Unity Catalog and Delta metadata**

Run:

```sql
DESCRIBE TABLE EXTENDED
workspace.banking_lab12.reconciliation_snapshot;
```

```sql
DESCRIBE DETAIL
workspace.banking_lab12.reconciliation_snapshot;
```

```sql
DESCRIBE HISTORY
workspace.banking_lab12.reconciliation_snapshot;
```

```sql
SHOW GRANTS
ON TABLE workspace.banking_lab12.reconciliation_snapshot;
```

Inspect the table through Catalog Explorer.

Record the actual returned metadata rather than assuming a storage location, table identifier or Delta version.

### **Verify reporting grain**

```sql
SELECT
    business_date,
    currency,
    COUNT(*) AS duplicate_count

FROM workspace.banking_lab12.reconciliation_snapshot

GROUP BY
    business_date,
    currency

HAVING COUNT(*) > 1;
```

Expected for the complete baseline snapshot:

```plaintext
0 rows
```

This query validates uniqueness at the intended reporting grain.

## **Laboratory 10 — Clean-session reproducibility**

After persisting the demonstration snapshot, restart the notebook session or use a fresh supported execution session.

The temporary view should not be assumed to survive.

Query the persistent table:

```sql
SELECT *
FROM workspace.banking_lab12.reconciliation_snapshot
ORDER BY business_date, currency;
```

The persisted table should remain accessible, subject to authorization.

Rerun the notebook from the beginning.

Verify:

\\[ Result\_{first\ run}=Result\_{second\ run} \\]

The local M02 suite has already verified deterministic repeated business results.

The corresponding clean-session Databricks experiment remains pending.

## **Laboratory 11 — Compute and query diagnostics**

Execute the baseline reconciliation using supported notebook compute.

Then query the persisted reconciliation table using a SQL warehouse.

Record your actual observations.

| Metric           | Notebook run  | SQL warehouse query |
| ---------------- | ------------- | ------------------- |
| Compute type     | Record actual | Record actual       |
| Startup time     | Measure       | Measure             |
| Query duration   | Measure       | Measure             |
| Input rows       | Inspect       | Inspect             |
| Output rows      | Inspect       | Inspect             |
| Execution plan   | Inspect       | Inspect             |
| Financial result | Verify        | Verify              |

These two operations perform different work: the notebook validates and transforms source data, while the SQL query reads an already aggregated table.

Their elapsed times should not be presented as a fair head-to-head compute benchmark.

A controlled comparison would execute equivalent transformations against equivalent inputs with comparable cache and startup conditions.

## **Laboratory 12 — Recover the original Git history**

From the extracted package:

```bash
git clone \
    lesson09/evidence/practice.bundle \
    banking-repository
```

```bash
cd banking-repository

git log --oneline --all
git rev-parse HEAD
```

Expected repository revision:

```plaintext
41422bec3aee0d6fb0cec5af5c70f4fa3e4ddf38
```

The bundle's branch references were actually inspected during this lesson.

Cloning it into a new repository and connecting that repository to a Databricks Git folder are practical follow-up operations for your environment.

The new M02 integration files are supplied as a package; they have not been committed to your remote Git repository.

# **11. Troubleshooting, anti-patterns and production best practices**

## **11.1 Failure-domain analysis**

**Identity failure**

Authentication or workload principal

**Governance failure**

Catalog binding or missing privilege

**Storage failure**

Missing file, credential or connectivity

**Compute failure**

Provisioning, quota or execution resources

**Application failure**

Invalid parameters, code or dependencies

**Data-quality failure**

Invalid records or reconciliation mismatch

**Publication failure**

Target write or acceptance policy

Each failure domain requires a different diagnostic approach.

Increasing cluster size will not resolve an incorrect source hash. Granting additional privileges will not resolve a monetary calculation error.

## **11.2 Troubleshooting matrix**

| Symptom                                | Likely cause                             | Investigation                    |
| -------------------------------------- | ---------------------------------------- | -------------------------------- |
| Notebook cannot start                  | Compute availability or quota            | Compute status                   |
| Catalog not found                      | Incorrect namespace or visibility        | `SHOW CATALOGS`                  |
| Permission denied                      | Missing usage or object privilege        | `SHOW GRANTS`                    |
| Volume path not found                  | Incorrect upload location                | Catalog Explorer                 |
| SHA-256 mismatch                       | Wrong or modified fixture                | Compare original source          |
| Import error                           | Missing dependency or source path        | Environment inspection           |
| Wrong business date                    | Timezone configuration                   | UTC and Singapore conversion     |
| Incorrect monetary totals              | Invalid arithmetic or sign handling      | Exact reference controls         |
| Duplicate Gold rows                    | Non-idempotent append                    | Reporting-grain query            |
| Temporary view missing                 | Session restarted                        | Recreate view                    |
| Table remains after compute restart    | Expected durable storage                 | Query registered table           |
| Unexpected slow execution              | Startup, planning or resource bottleneck | Execution diagnostics            |
| Missing lineage                        | Unsupported operation or visibility      | Catalog lineage interface        |
| Test passes locally but fails in cloud | Environment or API differences           | Compare runtime and dependencies |

## **11.3 Anti-pattern — Running notebooks with hidden state**

Poor implementation:

```python
# Assumes df was created earlier
result = df.groupBy("currency").sum("amount")
```

Preferred:

```python
def reconcile_source(path):
    df = load_source(path)
    return calculate_reconciliation(df)
```

Explicit inputs and dependencies make workloads easier to test and reproduce.

## **11.4 Anti-pattern — Hardcoded environment configuration**

Poor implementation:

```python
source = "/Volumes/workspace/lesson09/m01_fixtures/"
```

Preferred:

```python
source = params.root
```

The original Lesson 09 `Params` class already validates the catalog, schema and volume identifiers.

M02 reuses that contract.

## **11.5 Anti-pattern — Trusting notebook output as the only evidence**

A displayed message such as:

```plaintext
SUCCESS
```

does not establish:

- Which source was processed.
- Which code revision executed.
- Whether financial controls passed.
- Whether a target transaction committed.
- Whether publication was authorized.

Persist structured execution evidence and associate it with the appropriate workload and business identifiers.

## **11.6 Anti-pattern — Treating Free Edition as production infrastructure**

Free Edition is appropriate for our synthetic banking laboratories.

It does not establish:

- Enterprise network isolation.
- Production-grade identity provisioning.
- Regulatory compliance.
- Contractual availability guarantees.
- Complete account-level administration.
- Production disaster recovery.

Use it to learn engineering behavior, not to host real customer banking data.

## **11.7 Anti-pattern — Optimizing before validating correctness**

Suppose two implementations produce these results.

| Implementation                     | Runtime    | Net SGD amount |
| ---------------------------------- | ---------- | -------------- |
| Correct implementation             | 10 seconds | 480.0000       |
| Incorrect optimized implementation | 2 seconds  | 479.9998       |

The second implementation is five times faster but financially incorrect.

Performance optimization must preserve the required business invariants.

## **11.8 Anti-pattern — Treating every Spark workload as distributed at every step**

The following Python operation executes in the notebook's Python environment:

```python
payload = Path(path).read_bytes()
```

It is not automatically distributed across Spark workers.

Similarly:

```python
hashlib.sha256(payload)
```

is ordinary Python computation.

This is acceptable for our 24 KB golden fixture.

For very large datasets, reading all source bytes into a single Python process can create memory and performance problems. Large-scale integrity verification requires a different design, such as trusted file manifests, streaming hashes or distributed verification.

## **11.9 Anti-pattern — Repeated unbounded&#x20;**`collect()`

```python
rows = large_dataframe.collect()
```

This transfers the result into the client or driver-side Python environment, depending on the execution architecture.

For a four-row reconciliation result, collection is appropriate.

For hundreds of millions of transaction records, it can exhaust memory.

Our notebook deliberately collects only bounded aggregate results.

## **11.10 Anti-pattern — Treating the manifest as a security signature**

SHA-256 provides integrity verification against an expected digest.

It does not independently authenticate the source or manifest.

For enterprise banking, combine integrity verification with:

- Trusted manifest provenance.
- Restricted source-write permissions.
- Immutable or protected evidence retention.
- Approved delivery identities.
- Digital signatures where appropriate.

## **11.11 Engineering readiness checklist**

### **Platform engineering readiness**

6/14

Source fixture identity verified

Original financial business logic preserved

Parameters validated before execution

Exact monetary arithmetic used

Singapore business-date semantics preserved

Local regression suites passed

Cloud notebook imported and executed

Python and Spark results compared in Databricks

Persistent managed snapshot created

Actual Unity Catalog metadata inspected

Clean-session cloud rerun completed

Execution diagnostics captured

Approved code revision deployed

Enterprise authorization and storage controls validated

Initial checked items represent actual local verification. Remaining items require additional environment-specific work.

# **12. Key takeaways, official references and milestone completion**

## **12.1 Phase 02 consolidated engineering model**

| Component          | Essential engineering responsibility  |
| ------------------ | ------------------------------------- |
| Databricks account | Administrative and identity boundary  |
| Workspace          | Development and workload interaction  |
| Control plane      | Platform coordination                 |
| Compute plane      | Workload execution                    |
| Classic compute    | Configurable compute infrastructure   |
| Serverless compute | Managed execution infrastructure      |
| SQL warehouse      | SQL analytical execution              |
| Databricks Runtime | Compatible execution software         |
| Spark              | Distributed data processing           |
| Spark Connect      | Client-server Spark interaction       |
| Photon             | Native accelerated execution          |
| Unity Catalog      | Centralized governance                |
| Delta Lake         | Transactional table storage           |
| Volumes            | Governed file access                  |
| Git                | Source versioning                     |
| Lakeflow Jobs      | Workload orchestration                |
| Reconciliation     | Financial correctness                 |
| Regression testing | Protection against unintended changes |
| Execution evidence | Operational traceability              |

## **12.2 Certification relevance**

Phase 02 establishes foundational knowledge relevant to the Databricks Data Engineer Associate certification.

| Knowledge area                    | Phase 02 coverage               |
| --------------------------------- | ------------------------------- |
| Databricks platform architecture  | Detailed                        |
| Compute selection                 | Detailed                        |
| Workspace and notebook operations | Detailed                        |
| Git integration                   | Foundational practical coverage |
| Unity Catalog                     | Detailed                        |
| Managed and external data assets  | Detailed                        |
| Parameterized execution           | Practical                       |
| SQL and Spark interfaces          | Foundational                    |
| Monitoring and troubleshooting    | Foundational                    |
| Lakeflow Jobs                     | Architectural introduction      |
| Cost-aware engineering            | Worked examples                 |

We will continue prioritizing deep engineering knowledge before dedicated certification preparation.

## **12.3 Official references**

### **Platform and compute**

| Reference                                                                                                    | Subject                      |
| ------------------------------------------------------------------------------------------------------------ | ---------------------------- |
| [Azure Databricks documentation](https://learn.microsoft.com/en-us/azure/databricks/?utm_source=chatgpt.com) | Platform architecture        |
| [Databricks compute](https://docs.databricks.com/aws/en/compute/?utm_source=chatgpt.com)                     | Compute configuration        |
| [Serverless compute](https://docs.databricks.com/aws/en/compute/serverless/?utm_source=chatgpt.com)          | Managed execution            |
| [Databricks Runtime](https://docs.databricks.com/aws/en/runtime/?utm_source=chatgpt.com)                     | Runtime versions             |
| [Photon](https://docs.databricks.com/aws/en/compute/photon?utm_source=chatgpt.com)                           | Native execution engine      |
| [Databricks pricing](https://www.databricks.com/product/pricing?utm_source=chatgpt.com)                      | Official pricing information |

### **Development and orchestration**

| Reference                                                                                                    | Subject                 |
| ------------------------------------------------------------------------------------------------------------ | ----------------------- |
| [Databricks notebooks](https://docs.databricks.com/aws/en/notebooks/?utm_source=chatgpt.com)                 | Notebook development    |
| [Databricks widgets](https://docs.databricks.com/aws/en/notebooks/widgets?utm_source=chatgpt.com)            | Parameterized execution |
| [Databricks utilities](https://docs.databricks.com/aws/en/dev-tools/databricks-utils?utm_source=chatgpt.com) | Workspace utilities     |
| [Databricks Git folders](https://docs.databricks.com/aws/en/repos/?utm_source=chatgpt.com)                   | Source control          |
| [Lakeflow Jobs](https://docs.databricks.com/aws/en/jobs/?utm_source=chatgpt.com)                             | Orchestration           |

### **Governance and storage**

| Reference                                                                                                                      | Subject                           |
| ------------------------------------------------------------------------------------------------------------------------------ | --------------------------------- |
| [Unity Catalog](https://docs.databricks.com/aws/en/data-governance/unity-catalog/?utm_source=chatgpt.com)                      | Governance architecture           |
| [Unity Catalog volumes](https://docs.databricks.com/aws/en/volumes/?utm_source=chatgpt.com)                                    | Governed file access              |
| [Delta Lake documentation](https://docs.delta.io/?utm_source=chatgpt.com)                                                      | Transactional storage             |
| [Free Edition limitations](https://docs.databricks.com/aws/en/getting-started/free-edition-limitations?utm_source=chatgpt.com) | Learning environment restrictions |

### **Spark and certification**

| Reference                                                                                                                              | Subject                            |
| -------------------------------------------------------------------------------------------------------------------------------------- | ---------------------------------- |
| [Apache Spark documentation](https://spark.apache.org/docs/latest/?utm_source=chatgpt.com)                                             | Distributed execution              |
| [Spark Connect overview](https://spark.apache.org/docs/latest/spark-connect-overview.html?utm_source=chatgpt.com)                      | Client-server architecture         |
| [Spark SQL performance tuning](https://spark.apache.org/docs/latest/sql-performance-tuning.html?utm_source=chatgpt.com)                | Execution optimization             |
| [Data Engineer Associate certification](https://www.databricks.com/learn/certification/data-engineer-associate?utm_source=chatgpt.com) | Official certification information |

These are official reference entry points. Current pricing, feature availability and certification domain weights have not been independently reverified during this lesson.

## **12.4 Milestone M02 — Final implementation report**

Milestone M02 — Databricks Platform Foundations

# **Local implementation complete**

Live Databricks deployment and acceptance pending

Regression tests passed

# **37/37**

Source hashes verified

# **11/11**

Baseline records reconciled

# **100**

Financial control groups

# **4/4**

Original M01 package preserved

Original Lesson 09 notebook recovered

Original Git bundle inspected

Exact financial controls verified

Namespace portability tested

Source tampering detected

M02 integration package generated

Databricks notebook syntax checked

Live Unity Catalog object deployment

Live Spark reconciliation

Cloud clean-session reproducibility

Actual query profiles and compute measurements

## **12.5 Actual versus proposed results**

| Component                               | Status                  |
| --------------------------------------- | ----------------------- |
| M01 fixture recovery                    | Actually completed      |
| Original fixture integrity verification | Actually completed      |
| M01 regression tests                    | 18 passed               |
| Lesson 09 regression tests              | 11 passed               |
| M02 integration tests                   | 8 passed                |
| Exact baseline reconciliation           | Actually completed      |
| Namespace portability                   | Actually tested locally |
| Git bundle reference inspection         | Actually completed      |
| Adapted notebook creation               | Actually completed      |
| Notebook syntax compilation             | Actually completed      |
| Unity Catalog deployment                | Pending                 |
| Spark execution                         | Pending                 |
| Photon performance measurement          | Not performed           |
| Serverless cost measurement             | Not performed           |
| Enterprise Azure deployment             | Proposed                |
| Production authorization tests          | Pending                 |

### **Implementation decisions and limitations**

I retained the Lesson 11 banking namespace, reused the original reconciliation module, introduced an isolated `banking_lab12` schema, and preserved the original M01 and Lesson 09 directories inside the integration package.

The exact Lesson 10 experiment artifacts and the complete master-roadmap file were not recovered in the available files. Consequently, the lesson follows our established curriculum structure and previous lesson context, but the cost and scaling examples are illustrative rather than reproduced Lesson 10 measurements.

The local M02 engineering implementation is complete. Full platform acceptance requires running the supplied laboratories in a live Databricks workspace.

## **12.6 Final implementation artifact**

**Download Banking M02 — Complete Integration Package**

Approximately 467 KB · Python code · SQL · Databricks notebook · original fixtures · test evidence

# **Curriculum progression**

Master roadmap lesson coverage

# **12 / 80**

# **15%**

Phase 01 — Data Engineering Foundations

M01 completed

Phase 02 — Databricks Platform Fundamentals

M02 local implementation complete; cloud acceptance pending

Phase 03 — Spark Architecture and Execution

Next phase

Phase 04 — SQL and PySpark Transformations

Phase 05 — Delta Lake

Phase 06 — Medallion Architecture and Data Modeling

Phase 07 — Batch Data Ingestion

Phase 08 — Streaming Data Ingestion

Phase 09 — Pipeline Development and Orchestration

Phase 10 — Governance and Security

Phase 11 — Production Engineering and Deployment

Phase 12 — Certification Preparation

Progress represents curriculum lesson coverage, not completion of every cloud laboratory.

# **Next lesson**

## **Lesson 13 — Apache Spark Fundamentals & Distributed Computing Architecture**

**Begin Phase 03 — Spark Architecture and Execution.**

Phase 01 taught us what data engineering systems must accomplish.

Phase 02 taught us how the Databricks platform organizes, governs and executes workloads.

Phase 03 will investigate how distributed computation actually works inside Apache Spark.

We will move from platform-level understanding into Spark applications, drivers, executors, partitions, DAGs, jobs, stages, tasks, scheduling, serialization, shuffle, memory management and query execution.

Spark application

Driver and scheduling

Executor A

Executor B

Partition 0

Partition 1

Partition 2

Partition 3

Next phase: distributed execution internals.

## **Reusable Lesson 13 prompt**

Start Lesson 13 — Apache Spark Fundamentals & Distributed Computing Architecture.

Begin Phase 03 — Spark Architecture and Execution of our Databricks Data Engineering Master Roadmap v2.0.

Follow our established 12-section learning standard. Teach me in full technical detail, including distributed computing fundamentals, shared-nothing architecture, Apache Spark architecture, Spark applications, driver processes, executors, cluster managers, SparkContext, SparkSession, Spark Connect, RDDs, DataFrames, Datasets, lazy evaluation, transformations, actions, partitions, lineage, DAGs, jobs, stages, tasks, narrow and wide dependencies, scheduling, data locality, serialization, shuffle fundamentals, fault tolerance, recomputation, caching and persistence.

Include internal architecture diagrams, worked mathematical calculations, SQL Server parallel execution comparisons, actual standalone Python distributed-processing simulations, practical PySpark and Databricks Free Edition laboratories, execution-plan inspection and enterprise banking scenarios.

Carry forward our actual M01 banking fixtures, Lesson 09 parameterized notebook, Lesson 11 governed banking hierarchy and completed local M02 integration package. Reuse the original 100-row golden baseline and 20,000-row normal workload to introduce distributed processing and exact financial reconciliation.

Distinguish actual implementation and execution results from conceptual Spark architecture and pending Databricks experiments. No knowledge assessment.

&#x20;Copy Lesson 13 prompt
