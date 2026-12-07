---
Tags:
  - career
  - experience
  - skills
---

# Experience & Accomplishments

A structured summary of technical skills, completed tasks, domain experience, and incident management workflows.

---
## SKill
RAG, numpy, pandas. 

## 🛠 Skills & Competencies

### 1. Backend & Language (.NET / C#)
- **C# & .NET Core**: Modern language features (e.g., default implementation in interfaces, asynchronous programming).
- **ORM & Data Access**:
  - **Entity Framework Core (EF Core)**: Query inspection via `ToQueryString`, bulk updates via `ExecuteUpdate`, and raw SQL queries returning unmapped/custom types.
  - **Dapper vs. EF Core**: Evaluating performance and feature parity for high-throughput database interactions.
- **Framework & Architecture**: Designing shared common libraries (`common lib`), database middleware, and reusable components.

### 2. Database & Data Management
- **Performance Tuning**: Query optimization, execution plan analysis, and database indexing.
- **Batch Processing**: High-performance bulk insert and bulk update operations.
- **Data Lifecycle**: Designing and implementing data archival strategies for large historical datasets.
- **Data Reconciliation (`Recon`)**: Building reconciliation workflows to verify financial and transactional consistency across systems.

### 3. Security & Quality Engineering
- **SAST (Static Application Security Testing)**: SonarQube, Fortify static code analysis and quality gate enforcement.
- **DAST (Dynamic Application Security Testing)**: Identifying and remediating runtime vulnerabilities.
- **Code Quality & Remediation**: Vulnerability patching, reducing code smells, and fixing security compliance findings.

### 4. Distributed Systems & Reliability
- **Transactional Outbox Pattern**: Tuning outbox processing performance and throughput for reliable asynchronous messaging.
- **Incident Management (INC)**: Production triage, root cause investigation, mitigation, recovery, and long-term prevention.
- **Root Cause Analysis (RCA)**: Structured problem-solving methodology (defining events, multi-level causal analysis, action items, verification).

### 5. Developer Tooling & Productivity
- **Local Port Forwarding & Webhook Testing**: Visual Studio Dev Tunnels (in-IDE alternative to ngrok for local testing and debugging).

---

## 📋 Tasks & Projects Done

### 1. Payments & Financial Operations
- **Payment Processing**: Developed and supported end-to-end payment workflows and transaction processing.
- **Defaulter & IP Default Management**: Implemented logic for detecting, handling, and tracking payment defaulters and IP default states.
- **Refund Work Items & Service Requests (`Refund SR`)**: Built and maintained refund request processing, ensuring proper ledger adjustments and state transitions.
- **Financial Reconciliation (`Recon`)**: Developed automated reconciliation jobs to cross-verify internal transaction records against external provider statements.
- **Payment Initiatives (`PIP`)**: Delivered key technical improvements and reliability fixes for payment services.

### 2. Database Optimization & Performance Tuning
- **Query & Index Tuning**: Identified slow queries and designed targeted indexes to eliminate bottlenecks and optimize query execution plans.
- **Bulk Operations**: Implemented bulk insert operations and EF Core `ExecuteUpdate` to batch updates efficiently at the database level without in-memory entity tracking.
- **Query Inspection**: Utilized EF Core `ToQueryString` to inspect generated SQL and resolve query performance issues.
- **Outbox Performance Enhancement**: Tuned outbox pattern message polling and dispatching to scale event publication under high load.
- **Data Archival Implementation**: Built scheduled archival routines to offload historical records and optimize active table sizes.

### 3. Services, Middleware & Internal Platforms
- **UAM (User Access Management)**: Maintained access control, user authentication, and permission management services.
- **DB Middleware**: Developed and maintained middleware components for database connection handling, routing, and interception.
- **Common Libraries (`Common Lib`)**: Authored and maintained reusable shared packages used across multiple internal engineering teams.
- **Dashboard & Data Explorer**: Contributed to internal monitoring dashboards and data exploration tools.
- **Domain Services**: Maintained backend domain services including `Social Service` and `e-SD`.

### 4. Security Audits & Code Hardening
- Executed and managed **SAST** and **DAST** scan workflows using **SonarQube** and **Fortify**.
- Remediated reported vulnerabilities and enforced security quality gates across repositories.

### 5. Incident Management & Production Support (INC)
- Led and resolved production incidents end-to-end:
  - **Issue Identification**: Clarified the symptom, blast radius, and business impact.
  - **Source Tracing**: Traced root origin across application code, network, or database layers.
  - **Recovery & Mitigation**: Executed recovery procedures to restore service health rapidly.
  - **Permanent Fix & Prevention**: Delivered verified bug fixes and instituted guardrails to prevent recurrences.

---

## 🔍 Incident Response & RCA Framework

> [!note]+ Root Cause Analysis (RCA) Process
> - **Define the event**:
>   - What happened?
>   - What knowledge and metrics do you have now?
> - **Find causes**:
>   - What might be the immediate cause?
> - **Find the root cause**:
>   - Once one possible cause is found, drill down (5 Whys) until reaching the foundational root cause.
> - **Find solutions**:
>   - What short-term and long-term solutions can resolve the issue?
> - **Take action**:
>   - Develop a clear action plan, process updates, and code/config fixes around the solution.
> - **Verify solution effectiveness**:
>   - Test and monitor the solution to confirm permanent issue resolution.


