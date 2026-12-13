# Guide 01 — Security Architecture & Threat Modeling Decision Guide

**Phase 04 · Enterprise Security Engineering Handbook | ADR-SEC-001 | Proposed baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility 160. Research date: 2026-12-11.**

Purpose: protect the banking reference architecture through traceable, risk-based controls. All tests are restricted to owned disposable environments, synthetic identities and explicit written authorization. This is an educational design, not regulatory certification, a completed penetration test or production bank. No attack against real systems is required.

Predecessors: [SQL Server enterprise architecture](../../databases/sql-server/enterprise-database-architecture.md), [Backend enterprise architecture](../../system-design/decision-guides/enterprise-reference-architecture.md), [Distributed enterprise architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Backend application security](../../system-design/decision-guides/application-security.md). Preserve local financial authority, durable obligations and independent reconciliation from those decisions. Do not assume their teaching code is hardened.

## 01 — Core principles and mental models

Security architecture establishes the assets, permitted information flows, authority boundaries, controls and evidence that make an unacceptable outcome difficult or detectable. Threat modeling is a recurring design activity: what are we building, what could go wrong, what will we do, and how do we know the response is adequate? A vulnerability is a weakness, a threat is a possible harmful event, an attack is an attempt to realize it, and risk is the uncertain business consequence. A control is not evidence until its behavior has been verified. A threat model is not a vulnerability scanner report.

| Property | Banking requirement | Evidence |
|---|---|---|
| Confidentiality | Only entitled subjects read account records | Negative authorization tests, access logs |
| Integrity | Exact approved instruction results in exact postings | Independent ledger reconciliation |
| Availability | Authorized workloads meet service objectives under defined failures | Load and recovery test evidence |
| Authenticity | Validate issuer, subject, audience and workload identity | Token and certificate validation tests |
| Accountability | Attribute every privileged decision to a durable principal | Protected audit and identity mapping |
| Non-repudiation | Preserve verifiable evidence of authorization and intent | Signed evidence, key custody, trusted time and dispute process |

Non-repudiation is an evidentiary objective, not a promise provided by a JWT or ordinary log. Shared symmetric keys cannot independently attribute a signature to one of several holders; even asymmetric signatures need identity binding, key custody, revocation and legal interpretation. Privacy includes purpose limitation and minimization beyond secrecy.

### 1.1 Principles translated into invariants

| Principle | Design implication | Common mistake |
|---|---|---|
| Defense in depth | Independent prevention, containment, detection and recovery | Three filters trusting same compromised header |
| Least privilege | Resource-specific, short-lived grants; separate runtime and deployment identities | Runtime database owner |
| Separation of duties | Distinct human actors and independent recovery approvers | Two accounts controlled by same person |
| Secure by design | Model security before selecting implementation | Retrofitting checks after release |
| Secure by default | New routes deny access absent an approved exception | Opt-in authorization |
| Complete mediation | Check every operation including retry, worker and administrative action | Trusting initial login forever |
| Minimize attack surface | Remove unused endpoints, ports, identities and dependencies | Publishing internal management API |
| Zero Trust | Explicit verification, least privilege, assume breach | Trust because request originates on private network |
| Fail securely | Sensitive effects blocked if authorization or authority uncertain | Fallback to allow on identity outage |
| Economy of mechanism | Small verifiable trusted computing base | Custom cryptography and bespoke token issuer |
| Least common mechanism | Isolate tenants and privilege domains | One shared privileged service identity |
| Psychological acceptability | Safe path easier than workaround | Manual secret copying for routine operations |

NIST SP 800-207 describes resource-centric access decisions, policy decision and enforcement functions, and no implicit trust due solely to location or ownership. A policy engine evaluates identity, resource, device/workload posture and contextual signals; an administrator establishes the connection policy; an enforcement point mediates access. Reevaluate sensitive operations according to risk. Network segmentation limits exposure but cannot replace authorization. Zero Trust is not a single product or a requirement to call an external policy engine for every SQL row; local policy enforcement and bounded freshness can satisfy a carefully specified contract.

Security invariants SEC-I1 through SEC-I10: authenticated principal is mapped to immutable internal actor; every access scoped to tenant and object; maker and checker distinct authorized people; approval bound to exact immutable instruction/revision; no unauthorized or duplicate financial effect; funds guarded at authoritative transaction; no stale worker or regional owner commits; secrets and sensitive data never leak into normal telemetry; accepted obligations survive incidents; audit and independent reconciliation expose unauthorized or missing history. A financial integrity violation is a release blocker irrespective of availability budget.

### 1.2 Relationship to previous phases

Phase 01 ADR-014 provides the database integrity baseline; Phase 02 ADR-BE-016 establishes layered application security and ADR-BE-020 evolutionary modular architecture; Phase 03 ADR-DS-018 establishes regional cells with one financial owner per boundary. Security must protect routing directories, epochs, membership, outbox and inbox, version tokens and backup restore authority as carefully as payment balances. Security-sensitive decisions remain at the resource, not solely at YARP. Preserve unknown settlement states; security incident recovery cannot silently erase financial obligations.

## 02 — Architecture and internal mechanisms

### 2.1 Scope, assets, assumptions and actors

Scope: public and partner ingress, human identities, workload identities, runtime services, data plane, management plane, build pipeline, messaging, external settlement, telemetry, backup and recovery. Explicitly exclude real cardholder data and real payment rails from the lab. Model a compromised gateway, workload, support operator, build dependency, tenant user and regional administrator; distinguish capability from intent. Do not assume all insiders are malicious. Consider ordinary operational error and correlated outages as threats to integrity and availability.

| Asset ID | Asset / classification | Owner role | Critical property |
|---|---|---|---|
| A01 | Identity mapping / restricted | IAM | Authenticity, integrity |
| A02 | Membership and entitlements / restricted | IAM, payments | Integrity, freshness |
| A03 | Payment instructions and approval revisions / restricted | Payments | Integrity, attribution |
| A04 | Ledger balances, holds and postings / restricted | Accounting | Integrity, durability |
| A05 | Signing keys and credentials / secret | Security | Confidentiality, custody |
| A06 | Provider reference and outcome / restricted | Settlement | Authenticity, completeness |
| A07 | Outbox, inbox and sequence checkpoints / restricted | Integration | Integrity, liveness |
| A08 | Routing directory and epochs / restricted | Platform | Integrity, freshness |
| A09 | Cache and session data / confidential | Application | Isolation, freshness |
| A10 | Telemetry and security audit / restricted | SOC | Integrity, minimization |
| A11 | Backups and recovery evidence / restricted | DR | Durability, custody |
| A12 | Source code, build artifacts, policy / confidential | Engineering | Provenance, integrity |
| A13 | Independent accepted manifest / restricted | Accounting | Completeness, immutability |
| A14 | Risk decisions and rules / restricted | Fraud risk | Integrity, versioning |

Actor classes: anonymous internet client (untrusted); authenticated customer (resource scoped); maker/checker (separate conflicting duties); partner (contract-scoped workload); service principal (no implicit user rights); platform operator (control plane only); database operator (restricted maintenance); recovery approver (independent authority); compromised dependency (assume bounded permissions); security auditor (read evidence, not financial mutation). For each, record intended capabilities, prohibited capabilities, exposure, credentials, trust assumptions and revocation path.

### 2.2 DFD and trust boundaries

```mermaid
flowchart LR
    subgraph B0[TB01 External]
      U[Customer and maker/checker]
      P[Partner]
    end
    subgraph B1[TB02 Identity and ingress]
      I[Identity provider]
      G[WAF and YARP]
    end
    subgraph B2[TB03 Banking cell]
      API[Payments API]
      W[Workflow worker]
      R[Risk adapter]
    end
    subgraph B3[TB04 Financial data]
      DB[(SQL ledger and membership)]
      O[(Outbox)]
    end
    subgraph B4[TB05 Integration and derived data]
      C[(Redis)]
      SB[Service Bus]
      K[Kafka]
      V[(Consumer inbox and view)]
    end
    subgraph B5[TB06 External provider]
      Rail[Settlement rail]
    end
    U -->|F01 credentials| I
    U -->|F02 token and intent| G
    P --> G
    G -->|F03 verified ingress| API
    API -->|F04 typed command| DB
    DB --> O
    API -->|F05 derived read| C
    W -->|F06 fenced transition| DB
    W -->|F07 risk request| R
    W -->|F08 provider reference| Rail
    Rail -->|F09 outcome| W
    O -->|F10 immutable event| SB
    SB --> V
    O --> K
```

Mermaid subgraphs indicate logical trust boundaries, not proof of network enforcement. Add return paths, management flows and asynchronous identities to the diagram. Label each flow by protocol, sender/receiver principal, authorization, sensitivity, persistence, encryption, replay and failure handling. The following is the normative flow inventory; diagram is an overview.

| Flow | Trust boundary | Contract and controls |
|---|---|---|
| F01 | Client to IdP | OIDC auth code + PKCE, phishing-resistant MFA for privileged roles, no password proxy |
| F02 | Client to edge | TLS, request limits, token intended for API, no caller-supplied role authority |
| F03 | Edge to API | Private authenticated link, strip untrusted identity headers, API independently validates token |
| F04 | API to SQL | Parameterized procedures, scoped mapped actor, transactional entitlement and ownership |
| F05 | API to Redis | Separate ACL, TLS, tenant-scoped derived DTO; not financial authority |
| F06 | Worker to SQL | Worker identity, resource-enforced fence, bounded lease, idempotent transition |
| F07 | Worker to risk | Audience-specific service credential, immutable revision-bound result, explicit fail policy |
| F08 | Worker to rail | Approved egress, provider contract, stable reference, durable intent |
| F09 | Rail to callback | Authenticated source, freshness and replay checks, verify final provider status |
| F10 | Outbox to broker | Producer-specific send grant, immutable event, no bearer token in event |
| F11 | Broker to consumer | Receive grant, schema/tenant validation, atomic inbox and effect before ACK |
| F12 | Services to telemetry | OTLP authenticated transport, allowlisted attributes, bounded queues |
| F13 | CI to deploy | Reviewed signed provenance, environment approvals, short-lived workload identity |
| F14 | Operator to control plane | JIT elevation, separate role, MFA, audit, dual approval for ownership changes |
| F15 | Database to backup | Encryption, isolated storage, immutable policy, separate restore identity |
| F16 | Region to region | Private approved transport, residency mapping, fencing, verified recovery history |
| F17 | Reconciliation to evidence | Read-only independent receipt/provider access, no mutation permission |

```mermaid
flowchart TD
    Admin[Privileged operator] -->|TB07 JIT approval| Control[Policy and recovery control plane]
    Build[Reviewed build] -->|TB08 signed deployment| Control
    Control -->|Scoped provisioning| A[Cell A]
    Control -->|Scoped provisioning| B[Cell B]
    A -->|TB09 approved replication| B
    A -->|TB10 backup| Backup[(Isolated immutable backup)]
    B --> Backup
    A -->|TB11 sanitized telemetry| SOC[Security analytics]
    B --> SOC
    Evidence[(Independent accepted manifest)] --> Recon[Reconciliation]
    A --> Recon
    B --> Recon
    Provider[Provider statement] --> Recon
```

A control-plane breach can affect multiple cells. Protect deployment, directory, DNS, key vault, certificate issuance, backups and recovery journals with distinct identities and independent approvals. Inventory public endpoints, private endpoints, management ports, broker topics, consumer groups, SQL principals, Redis ACLs, CI permissions, webhooks, third-party endpoints, support interfaces, debug features and log exports. Each asset has lifecycle states: create, use, rotate, revoke, archive, delete. Explicitly model restored old privileges and secrets during DR.

### 2.3 STRIDE and per-element elicitation

| STRIDE | Violated property | Threat hypothesis | Design response |
|---|---|---|---|
| Spoofing | Authenticity | An unverified principal is accepted as checker | Validate identity and map approved actor |
| Tampering | Integrity | Payment instruction or event changes after approval | Immutable revision, authenticated transport, exact effect validation |
| Repudiation | Accountability | Approval cannot be attributed reliably | Protected durable audit, independent evidence |
| Information disclosure | Confidentiality | Cross-tenant resource returned | Object and tenant authorization, minimal DTO |
| Denial of service | Availability | Optional reporting exhausts settlement resources | Bounded pools, quotas, reserved recovery capacity |
| Elevation of privilege | Authorization | Runtime identity obtains control-plane rights | Separate roles, deny-by-default, JIT admin |

For external entities ask spoofing and repudiation questions; for flows consider tampering, disclosure and availability; for stores consider tampering, disclosure, repudiation evidence and availability; for processes consider all categories. This heuristic is not a rule excluding other threats. Review every trust-boundary crossing twice: sender and receiver. Record preconditions, affected assets, consequence, controls, owner and evidence. STRIDE does not by itself prioritize business risk or identify fraud policy mistakes. Use abuse cases, privacy review and failure modeling in parallel.

### 2.4 DREAD, PASTA and attack trees

DREAD is a historical scoring heuristic: Damage, Reproducibility, Exploitability, Affected users, Discoverability. Example scores 9, 6, 5, 8, 4 yield mean 6.4 on an illustrative 0–10 scale. Scores are subjective, correlated, sensitive to analyst experience, and conceal catastrophic single dimensions; discoverability is not a dependable protection. Do not treat DREAD as calibrated probability or mandatory modern Microsoft practice. Prefer explicit impact/likelihood bands, uncertainty and evidence with hard financial integrity gates.

PASTA (Process for Attack Simulation and Threat Analysis) is risk-centric: (1) define business objectives, (2) define technical scope, (3) decompose application, (4) analyze threats, (5) analyze weaknesses, (6) model attack scenarios, (7) analyze risk and impact. For banking, start from unauthorized or duplicated settlement, trace the required controls through identity, approval, dispatch, provider verification and accounting, then use authorized negative tests to establish whether the controls are effective. It requires more stakeholder time than lightweight STRIDE; use it on critical flows and reassess when scope changes.

```mermaid
flowchart TD
    G[Unapproved financial effect] --> OR[OR: control failure classes]
    OR --> A[Identity or entitlement failure]
    OR --> B[Instruction integrity failure]
    OR --> C[Recovery authority failure]
    A --> AA[AND: invalid identity accepted and resource guard fails]
    B --> BB[AND: changed revision accepted and capture guard fails]
    C --> CC[AND: competing owner enabled and effect fence fails]
    AA --> X[Evidence: identity and authorization tests]
    BB --> Y[Evidence: immutable revision and exact posting tests]
    CC --> Z[Evidence: isolated recovery drills]
```

This defensive attack tree expresses logical conditions, not instructions for exploiting systems. OR nodes represent alternative failure classes; AND nodes require all child conditions. Do not multiply independent probabilities unless justified; compromised identity infrastructure can correlate controls. Model detection and containment separately from prevention.

Abuse case: a legitimate maker requests self-approval; expected denial and no postings, with safe diagnostic event. Misuse case: operator accidentally sends same settlement twice; expected replay of original durable receipt. Abuse case: a user requests another tenant's payment; expected indistinguishable not-found response and no disclosure. Misuse case: restore operator activates stale region; expected independently enforced deny until fencing and history verified. Abuse and misuse cases should become executable negative acceptance criteria, not merely workshop notes.

### 2.5 Threat intelligence, ATT&CK and OWASP

MITRE ATT&CK describes observed adversary behaviors and tactics, not a complete application threat taxonomy or probability model. Example defensive mappings: Valid Accounts (T1078) informs identity anomaly detection; Account Manipulation (T1098) informs privileged change monitoring; Data Encrypted for Impact (T1486) informs immutable backup and recovery validation. Use current technique documentation and applicability review. Never infer an incident from a technique match alone. Collect internal incident trends, vendor advisories, dependency notices, trusted sector information-sharing and threat intelligence with source confidence, relevance, freshness and expiry. Translate relevant observations into controls and detection hypotheses; do not collect personal data unnecessarily.

OWASP Top 10 is an awareness baseline, not exhaustive certification. OWASP API Security Top 10 2023 covers object-level and function-level authorization, resource consumption, sensitive business flows, inventory and unsafe upstream API consumption. ASVS provides verifiable application requirements; select and pin the adopted release and level with security owners. OWASP threat modeling guidance supports combining STRIDE, PASTA and attack trees. Map business-specific invariants separately. CVSS rates technical severity; EPSS estimates exploitation probability for known vulnerabilities, not probability of fraud or architecture failure. Apply asset exposure, compensating controls and business impact before prioritization.

### 2.6 Risk evaluation and residual risk

Use illustrative ordinal likelihood L1 rare through L5 frequent, and impact I1 negligible through I5 catastrophic. Define likelihood horizon (one year for planning); document evidence and uncertainty. Impact includes unauthorized value movement, customer data, service interruption, legal and operational effects. Use maximum credible impact across dimensions, not an average hiding catastrophic loss. Score L×I for triage only, not expected dollars. Example thresholds 1–4 low, 5–9 moderate, 10–15 high, 16–25 critical. Any credible unauthorized posting, cross-tenant disclosure or unverified regional authority is separately a hard gate. Inherent risk assumes existing proposed controls absent; residual risk reflects implemented and verified controls, not aspiration. Target residual is a hypothesis until evidence exists.

| Likelihood / Impact | I1 | I2 | I3 | I4 | I5 |
|---|---:|---:|---:|---:|---:|
| L1 | 1 | 2 | 3 | 4 | 5 |
| L2 | 2 | 4 | 6 | 8 | 10 |
| L3 | 3 | 6 | 9 | 12 | 15 |
| L4 | 4 | 8 | 12 | 16 | 20 |
| L5 | 5 | 10 | 15 | 20 | 25 |

Treat risk by avoiding, reducing, transferring or accepting. Insurance/contractual transfer does not remove business accountability. Accept residual risks only with named accountable roles, expiry, compensating controls, evidence and explicit approval. Unknown effectiveness remains open. Example unauthorized checker inherent L4 I5=20; target L1 I5=5 after transactional enforcement and independent detection; catastrophic impact remains unchanged. The hard gate requires evidence despite moderate target score. Document credible worst-case scenarios, dependency correlation and exposure assumptions.

### 2.7 Security architecture layers

```mermaid
flowchart TD
    P[Policy decision: identity, tenant, context] --> E[Gateway enforcement]
    E --> A[API policy and resource authorization]
    A --> D[Domain invariant and approval revision]
    D --> S[SQL constrained transaction]
    S --> W[Worker identity and fence]
    W --> V[Provider evidence verification]
    S --> Q[Protected audit and reconciliation]
    V --> Q
```

- Gateway: TLS, WAF, known proxies, bounded body/headers, route allowlist and authentication. Backend validates its own audience and resource policy. No unverified forwarded identity; management endpoints isolated. WAF is not an authorization engine. BFF cookies require CSRF controls; bearer APIs require token audience validation and secure token storage.
- SQL Server: scoped execution privileges, composite tenant keys/FKs, parameterized SQL, transactional membership locks, rowversion, exact posting guards, auditing, TLS, encrypted backups. TDE protects files at rest, not query access. Always Encrypted protects selected values under a separate key model with query trade-offs. RLS filters and blocks rows but privileged roles and incorrect session context remain threats. SQL Ledger can support tamper evidence with independently protected digests; it is not a substitute for authorization or financial accounting.
- Redis: TLS and ACL command/key restrictions, separate workload identities, no public access, bounded TTL, no bearer tokens or authoritative balances in shared cache. Eviction and failover can erase advisory state. Cache keys include tenant and representation scope; authorization checked independently. Separate cache, durable key-ring and coordination workloads.
- Azure Service Bus: distinct Data Sender/Receiver roles scoped to intended entities; managed identity where supported; disable local auth only after compatibility check. Session order and duplicate detection are bounded guarantees. Validate event type, schema, tenant, origin contract and identity before applying effects. Broker send permission does not equal permission to settle a payment. Quarantine malformed or conflicting events with bounded redrive and audit.
- Kafka: TLS, SASL or mTLS as appropriate, ACLs for topic, group, transactional ID and cluster actions. Separate producer/consumer/admin identities and prevent unintended wildcard grants. Restrict schema registry separately. Check consumer scope and provenance; a valid broker credential does not prove a particular business statement is true. Kafka exactly-once scope does not include external SQL effects.
- Workflows: durable immutable commands, authenticated external events, stable provider references, worker identities, fencing at resource, revision-bound approvals, idempotent activities. No release on timeout. Risk decisions must bind exact instruction and policy revision and expire under defined rules. Reapproval on material changes.
- Recovery: traffic promotion separate from write authority; verify independent fencing and accepted history, allocate non-regressing epoch, revoke old credentials, revalidate membership and keys after restore. Backups cannot be the only copy of recovery authority or evidence. Preserve independent accepted manifest and external provider statements.

### 2.8 Threat-to-control traceability register

The following is a proposed register. Every row is **Open / target residual unverified**. IDs are stable. Scores use the illustrative matrix above. Controls C01–C20 are specified below; test IDs in section 09 bind evidence. A test pass alone does not prove every deployment path protected.

| Threat | Flow/asset | Scenario | Inherent → target | Control | Evidence test | Owner |
|---|---|---|---|---|---|---|
| T01 | F02/A01 | Untrusted token accepted | 20→5 | C01 | V01 | IAM |
| T02 | F03/A02 | Untrusted forwarded identity | 20→5 | C02 | V02 | Gateway |
| T03 | F04/A03 | Cross-tenant payment read | 20→5 | C03 | V03 | Payments |
| T04 | F04/A03 | Self approval | 20→5 | C04 | V04 | Payments |
| T05 | F04/A03 | Changed approved instruction | 20→5 | C05 | V05 | Payments |
| T06 | F04/A02 | Revoked checker commits | 20→5 | C04 | V06 | IAM |
| T07 | F04/A04 | Concurrent overspend | 20→5 | C06 | V07 | Ledger |
| T08 | F04/A04 | Duplicate financial posting | 20→5 | C06 | V08 | Ledger |
| T09 | F04/A04 | Partial debit after exception | 20→5 | C06 | V09 | Ledger |
| T10 | F05/A09 | Cross-tenant cached result | 16→4 | C07 | V10 | Cache |
| T11 | F05/A04 | Cache treated as funds authority | 20→5 | C07 | V11 | Ledger |
| T12 | F06/A08 | Obsolete worker commits | 20→5 | C08 | V12 | Workflow |
| T13 | F07/A14 | Stale risk decision authorizes changed payment | 20→5 | C09 | V13 | Risk |
| T14 | F08/A06 | Duplicate external settlement | 20→5 | C10 | V14 | Settlement |
| T15 | F09/A06 | Unverified callback marks final | 20→5 | C10 | V15 | Settlement |
| T16 | F09/A06 | Unknown outcome released prematurely | 20→5 | C10 | V16 | Settlement |
| T17 | F10/A07 | Unauthorized event producer | 16→4 | C11 | V17 | Integration |
| T18 | F11/A07 | Duplicate consumer effect | 16→4 | C12 | V18 | Integration |
| T19 | F11/A07 | Changed payload under same EventId | 16→4 | C12 | V19 | Integration |
| T20 | F12/A10 | Sensitive values in telemetry | 16→4 | C13 | V20 | SOC |
| T21 | F12/A10 | Audit evidence altered or missing | 20→5 | C14 | V21 | SOC |
| T22 | F13/A12 | Unapproved build deployed | 20→5 | C15 | V22 | DevSecOps |
| T23 | F14/A08 | Unauthorized ownership promotion | 20→5 | C16 | V23 | Platform |
| T24 | F15/A11 | Backup destroyed or unreadable | 20→5 | C17 | V24 | DR |
| T25 | F16/A08 | Split-brain after partition | 25→5 | C16 | V25 | DR |
| T26 | F16/A02 | Restore reactivates revoked grants | 20→5 | C16 | V26 | IAM |
| T27 | F17/A13 | Reconciliation source shares corruption | 20→5 | C18 | V27 | Accounting |
| T28 | F02/A04 | Reporting overload starves settlement | 16→8 | C19 | V28 | SRE |
| T29 | F08/A05 | Secret exposed through configuration | 20→5 | C20 | V29 | Security |
| T30 | F03/A12 | Unexpected outbound destination | 16→4 | C02 | V30 | Gateway |
| T31 | F04/A04 | Runtime direct table mutation | 20→5 | C06 | V31 | DBA |
| T32 | F11/A07 | Poison message advances checkpoint | 16→4 | C12 | V32 | Integration |
| T33 | F16/A11 | Unapproved data residency transfer | 20→5 | C17 | V33 | Privacy |
| T34 | F02/A03 | Cookie request lacks CSRF validation | 16→4 | C01 | V34 | API |
| T35 | F14/A05 | Emergency access persists indefinitely | 20→5 | C20 | V35 | Security |
| T36 | F07/A14 | Risk service outage silently allows | 20→5 | C09 | V36 | Risk |

| Control | Objective | Requirement |
|---|---|---|
| C01 | Identity | Validate signature issuer audience lifetime scope, approved mapping; CSRF for cookie clients |
| C02 | Ingress and egress | Known proxy configuration, header sanitization, approved destinations and transport |
| C03 | Resource isolation | Tenant plus object policy, scoped DTOs, composite keys and negative tests |
| C04 | Separation of duties | Current membership and distinct actors checked inside authoritative transaction |
| C05 | Intent integrity | Immutable payload and expected revision, reapproval after material change |
| C06 | Financial atomicity | Procedure-only runtime grants, durable identity, conditional debit, exact postings |
| C07 | Cache isolation | ACL and tenant namespace, derived state only, no cached authorization for critical writes |
| C08 | Worker ownership | Resource-enforced epoch/fence and stable attempt identity |
| C09 | Risk decision | Authenticated evidence bound to exact revision/policy; fail closed for mandatory checks |
| C10 | Settlement verification | Durable dispatch intent, stable reference, independently verified final outcome |
| C11 | Broker access | Least privilege sender/receiver identities and explicit event provenance |
| C12 | Consumer integrity | Inbox and effect atomic, conflict quarantine, checkpoint after commit |
| C13 | Telemetry minimization | Allowlisted structured fields, no secrets, bounded cardinality |
| C14 | Audit custody | Durable success audit, protected external evidence, denied-attempt detection |
| C15 | Supply chain | Reviewed changes, lockfiles, provenance, approved artifact promotion |
| C16 | Recovery authority | Independent fencing, non-regressing epoch, restore privilege review |
| C17 | Data protection | Approved residency, immutable isolated backups, restore drills |
| C18 | Reconciliation | Independent accepted manifest and provider evidence, exact per-instruction checks |
| C19 | Availability | Bounded admission and reserved financial recovery capacity |
| C20 | Privilege lifecycle | Managed identity where supported, vault, rotation, JIT and expiry |

### 2.9 Security review lifecycle

```mermaid
flowchart LR
    Scope[Scope and assets] --> DFD[DFD and trust boundaries]
    DFD --> Threat[Threat elicitation]
    Threat --> Risk[Risk and treatment]
    Risk --> Req[Controls and requirements]
    Req --> Tests[Verification evidence]
    Tests --> Review[Independent review]
    Review -->|Change or failed test| DFD
    Review -->|Approved evidence| Release[Governed release]
```

Review attendees: product owner, architect, payments/accounting, fraud, IAM, privacy, platform, DBA, SRE, security reviewer and incident responder. Pre-read diagram, data classification, deployed inventory, identity permissions, dependency contracts, incident lessons and previous risks. Record decisions and dissent, accountable role, deadline and evidence location. Reopen on new endpoint, identity issuer, tenant model, payment rail, service extraction, new data class, broker topology, geographic move, cryptographic key change, permission migration, incident or material dependency change. Compare design to actual deployed policies and runtime evidence. Security approval cannot substitute for accounting or regulatory approval.

## 03 — Capability comparison matrices

| Method | Best question | Strength | Limitation |
|---|---|---|---|
| STRIDE | What can go wrong at this boundary? | Repeatable classification | Not risk ranking |
| PASTA | Which business impacts matter? | Business-centric scenario analysis | Higher facilitation cost |
| Attack tree | What conditions enable a harmful outcome? | AND/OR reasoning | Incomplete/correlated branches |
| Abuse cases | What should never be permitted? | Direct negative acceptance tests | Coverage depends on scenarios |
| DREAD | How might threats be triaged? | Simple discussion aid | Subjective obsolete-style scoring |
| LINDDUN | What privacy harms arise? | Privacy-specific lens | Not financial authorization model |
| ATT&CK | Which observed behaviors inform detection? | Threat-informed defensive hypotheses | Not application threat model |
| ASVS | Which application requirements are verifiable? | Control verification baseline | Needs domain-specific additions |

| Control approach | Useful boundary | Cannot establish alone |
|---|---|---|
| RBAC | Stable capability groups | Object ownership |
| ABAC | Context/resource conditions | Correct policy inputs |
| Resource policy | Object-level access | Direct database restriction |
| SQL procedure grant | Mutation surface | True end-user identity if API compromised |
| RLS | Row filtering/blocking | Protection from all privileged actors |
| Database per tenant | Stronger isolation | Safe global admin tooling |
| mTLS | Workload authentication | End-user authorization |
| Signed event | Origin/integrity under key assumptions | Correct business decision |
| Outbox/inbox | Durable effect boundaries | Trusted event semantics |
| Fencing | Obsolete owner rejection | Independent authority allocation |
| Immutable backup | Recoverability | Valid restore or complete history |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    Start[New architecture or material change] --> D{Financial or sensitive effect?}
    D -->|Yes| H[Full asset and trust boundary review]
    D -->|No| L[Lightweight STRIDE and data review]
    H --> B[PASTA and abuse cases for critical flows]
    L --> B2[Applicable control requirements]
    B --> B2
    B2 --> E{Controls verified?}
    E -->|No| Fix[Remediate or keep blocked]
    E -->|Yes| R{Residual risk approved and no hard gate?}
    R -->|No| Fix
    R -->|Yes| Release[Governed release and monitoring]
```

Choose local ACID over distributed transaction when the invariant fits one database. Choose per-resource authorization in addition to coarse role checks whenever IDs refer to customer assets. Select separate tenant databases or identities when isolation requirements exceed shared-schema controls. Use short-lived workload credentials over static secrets when supported. Select a central policy decision service only if latency, failure semantics and consistency are acceptable; sensitive operations must still enforce authoritative current state. Prefer external supported IdP rather than custom token issuance. If a dependency is unavailable, classify mandatory versus optional: missing mandatory risk evidence blocks dispatch; optional derived catalog may degrade. If uncertain financial outcome, query stable reference, retain hold, escalate; never reinterpret timeout as rejection. If recovery fencing cannot be verified, keep financial writes disabled. Review data residency before placing logs, backups and replicas, not only the primary database.

## 05 — Practical implementation examples and integrated laboratories

The integrated core intentionally reuses the simpler Phase 02 maker-checker internal-transfer lab rather than deploying the whole Phase 03 capstone. Labs A–J cover identity, SQL authority, API, EF isolation, browser/egress controls, vault, Redis, concurrency, testing and fault injection. Extensions K–M bind the distributed design to risk, brokers, workflow and recovery. All code is illustrative and requires compilation and verification. No production credentials or real data. Local test configuration is not a production security boundary.

### Lab A — Environment, trust and identity setup

Use a disposable SQL Server 2022 instance, Redis with ACL/TLS for remote environments, .NET 10 SDK and a dedicated test Entra tenant/app registration. Never use live customer data. Install packages from approved sources, lock resolved versions and restore in locked mode in CI.

```bash
dotnet new web -n ThreatLab -f net10.0
cd ThreatLab
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.0.*'
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.0.*'
dotnet restore --use-lock-file
```

Floating patches above are bootstrap examples only; review resolved versions and commit packages.lock.json, then use `dotnet restore --locked-mode`. Configure Entra API app registration with delegated scope `Payments.Access`, v2 access tokens, and a separate public test client with registered redirect URI and delegated consent. Restrict the API to the approved directory; obtain tokens using MSAL authorization code + PKCE, not self-generated tokens in production. Set `Auth__Authority`, `Auth__Audience`, `Auth__DirectoryId`, `ConnectionStrings__Bank` using secure configuration. Audience must match the actual API token contract. Local SQL connection may use a development certificate trusted by client; never normalize `TrustServerCertificate=True` for production. Use HTTPS development certificate for loopback.

### Lab B — Database boundary and maker-checker transaction

Synthetic internal transfer in SGD minor units, fixed account universe. Maker creates immutable instruction; separate checker approves and posts it atomically. Membership row lock serializes permission revocation with sensitive writes; account locks are acquired in ascending ID order. All role changes and other account writers must follow compatible protocols. Application authenticates the caller; database receives trusted mapped actor ID, not arbitrary HTTP body data. A compromised application principal can impersonate actors at this boundary: consider per-user delegation or signed requests and independent controls for stronger threat models.

```sql
CREATE DATABASE ThreatDecisionLab;
GO
ALTER DATABASE ThreatDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE ThreatDecisionLab;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
 PRIMARY KEY(TenantId,ActorId));
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 OwnerId uniqueidentifier NOT NULL,
 PRIMARY KEY(TenantId,AccountId),
 FOREIGN KEY(TenantId,OwnerId) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, CheckerId uniqueidentifier NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 150000),
 State varchar(12) NOT NULL DEFAULT 'Pending',
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,MakerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,CheckerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId),
 CHECK((State='Pending' AND CheckerId IS NULL) OR
       (State='Posted' AND CheckerId IS NOT NULL AND CheckerId<>MakerId)));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.SecurityAudit(
 AuditId bigint IDENTITY PRIMARY KEY, TenantId int NOT NULL,
 PaymentId uniqueidentifier NOT NULL, ActorId uniqueidentifier NOT NULL,
 Action varchar(20) NOT NULL, OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, PRIMARY KEY(TenantId,PaymentId,EventType));
-- Replace the first two UUIDs with test users' approved internal IDs.
INSERT dbo.Member VALUES
 (1,'11111111-1111-1111-1111-111111111111',1,1,1),
 (1,'22222222-2222-2222-2222-222222222222',0,1,1),
 (2,'33333333-3333-3333-3333-333333333333',1,1,1);
INSERT dbo.Account VALUES
 (1,1,100000,'11111111-1111-1111-1111-111111111111'),
 (1,2,50000,'22222222-2222-2222-2222-222222222222'),
 (2,1,90000,'33333333-3333-3333-3333-333333333333');
GO
CREATE OR ALTER PROCEDURE dbo.CreatePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Caller or implicit transaction not supported',1;
 IF @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 150000
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanMake=1)
    THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId)
    THROW 51002,'Not authorized',1;
  IF EXISTS(SELECT 1 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId
    AND MakerId=@ActorId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request identity conflict',1;
   COMMIT; RETURN;
  END;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
    THROW 51001,'Invalid instruction',1;
  INSERT dbo.Payment(TenantId,PaymentId,MakerId,SourceId,DestinationId,AmountMinor)
    VALUES(@TenantId,@PaymentId,@ActorId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action)
    VALUES(@TenantId,@PaymentId,@ActorId,'Created');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApprovePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @ExpectedVersion binary(8),@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Caller or implicit transaction not supported',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state varchar(12),
  @version binary(8),@src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
     WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1)
     THROW 51002,'Not authorized',1;
  SELECT @maker=MakerId,@checker=CheckerId,@state=State,@version=Version,
    @src=SourceId,@dst=DestinationId,@amount=AmountMinor
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL THROW 51004,'Not found',1;
  IF @maker=@ActorId THROW 51002,'Not authorized',1;
  -- Check role and distinct actor BEFORE returning replay outcome.
  IF @state='Posted' AND @checker=@ActorId BEGIN COMMIT; RETURN; END;
  IF @state<>'Pending' OR @ExpectedVersion IS NULL OR @version<>@ExpectedVersion
    THROW 51003,'State conflict',1;
  SET @lo=IIF(@src<@dst,@src,@dst); SET @hi=IIF(@src<@dst,@dst,@src);
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@lo;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@hi;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount
    WHERE TenantId=@TenantId AND AccountId=@src AND OwnerId=@maker AND BalanceMinor>=@amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  IF @InjectFailure=1 THROW 51006,'Lab rollback test',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount
    WHERE TenantId=@TenantId AND AccountId=@dst;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  INSERT dbo.Posting VALUES(@TenantId,@PaymentId,@src,-@amount),(@TenantId,@PaymentId,@dst,@amount);
  UPDATE dbo.Payment SET State='Posted',CheckerId=@ActorId
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action)
    VALUES(@TenantId,@PaymentId,@ActorId,'Approved');
  INSERT dbo.Outbox(TenantId,PaymentId,EventType) VALUES(@TenantId,@PaymentId,'PaymentPosted');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 SELECT p.PaymentId,p.MakerId,p.SourceId,p.DestinationId,p.AmountMinor,p.State,p.Version
 FROM dbo.Payment p JOIN dbo.Member m ON m.TenantId=p.TenantId AND m.ActorId=@ActorId
 WHERE p.TenantId=@TenantId AND p.PaymentId=@PaymentId AND m.Active=1
 AND ((m.CanMake=1 AND p.MakerId=@ActorId) OR m.CanCheck=1);
END;
GO
CREATE ROLE payment_api;
GRANT EXECUTE ON dbo.CreatePayment TO payment_api;
GRANT EXECUTE ON dbo.ApprovePayment TO payment_api;
GRANT EXECUTE ON dbo.ReadPayment TO payment_api;
-- Production: remove the failure switch from the deployed procedure signature.
-- Provision a separate least-privilege login/user using approved identity tooling.
-- ALTER ROLE payment_api ADD MEMBER [approved_api_user];
```

Ownership chaining lets same-owner static procedures access underlying tables without granting direct DML to the caller. Do not grant db_owner or broad schema execute. For production, split maker/checker workload principals when warranted, add portfolio/amount limits and approval expiry, explicit risk decisions, revocation of maker authorization at posting if required by policy, and immutable external audit. Lab checker entitlement is tenant-wide; this is intentionally simplified. Lab lock order reduces common deadlocks but does not eliminate them (create locks account before payment; approval locks payment before account). Treat deadlock as bounded whole-operation retry with original ID. The receipt here is the immutable payment identity and posted state; preserve it across retries. Unknown outcomes are verified from primary, not cache. Denied attempts are logged separately from rolled-back transactions; success audit is atomic with business effects.

### Lab C — ASP.NET Core 10 JWT and authorization

Use the following minimal API in Program.cs. For this lab a single approved directory maps its test OIDs to business tenant 1 and the same internal UUIDs in the seed; production requires an authoritative identity mapping store. The API accepts only delegated tokens with approved scope and does not accept app-only credentials. Directory IDs, issuer, audience are configuration, not request values. Set exact issuer metadata appropriate to cloud; example public cloud v2.0 only. The SQL role is the primary resource authorization boundary, not a direct table reader.

```csharp
using System.Data;
using System.Security.Claims;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
string Required(string k) => b.Configuration[k] ?? throw new InvalidOperationException(k);
var directory = Guid.Parse(Required("Auth:DirectoryId")).ToString();
var issuer = $"https://login.microsoftonline.com/{directory}/v2.0";
var audience = Required("Auth:Audience");
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = issuer;
    o.Audience = audience;
    o.MapInboundClaims = false;
    o.RequireHttpsMetadata = true;
    o.TokenValidationParameters = new TokenValidationParameters
    {
        ValidateIssuer = true, ValidIssuer = issuer,
        ValidateAudience = true, ValidAudience = audience,
        ValidateLifetime = true, ValidateIssuerSigningKey = true,
        RequireSignedTokens = true, ClockSkew = TimeSpan.FromSeconds(60)
    };
});
b.Services.AddAuthorization(o =>
{
    var policy = new AuthorizationPolicyBuilder(JwtBearerDefaults.AuthenticationScheme)
        .RequireAuthenticatedUser()
        .RequireAssertion(c => Guid.TryParse(c.User.FindFirst("tid")?.Value,out var tid)
            && tid.ToString() == directory
            && Guid.TryParse(c.User.FindFirst("oid")?.Value,out _)
            && (c.User.FindFirst("scp")?.Value.Split(' ') ?? [])
                 .Contains("Payments.Access",StringComparer.Ordinal)).Build();
    o.DefaultPolicy = policy;
    o.FallbackPolicy = policy;
});
b.Services.AddProblemDetails();
b.Services.AddScoped(_ => new PaymentStore(Required("ConnectionStrings:Bank")));
var app=b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.UseHttpsRedirection();
app.Use(async (ctx,next) => { ctx.Response.Headers.CacheControl="no-store"; await next(); });
app.UseAuthentication(); app.UseAuthorization();
// Fixed business tenant is a lab assumption. Never bind it from a caller DTO.
static Guid Actor(ClaimsPrincipal p) => Guid.Parse(p.FindFirst("oid")!.Value);
app.MapPost("/payments/{id:guid}", async (Guid id, CreateDto dto, ClaimsPrincipal user,
    PaymentStore store,CancellationToken ct) =>
{
    if(id==Guid.Empty || dto.SourceId<=0 || dto.DestinationId<=0 ||
       dto.SourceId==dto.DestinationId || dto.AmountMinor is <1 or >150000)
        return Results.Problem(statusCode:400,title:"Invalid instruction");
    try { await store.Create(1,Actor(user),id,dto,ct); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Map(e); }
});
app.MapGet("/payments/{id:guid}", async (Guid id,ClaimsPrincipal user,PaymentStore store,CancellationToken ct) =>
{
    var p=await store.Read(1,Actor(user),id,ct);
    return p is null ? Results.NotFound() : Results.Ok(p);
});
app.MapPost("/payments/{id:guid}/approve", async (Guid id,ApproveDto dto,ClaimsPrincipal user,
    PaymentStore store,CancellationToken ct) =>
{
    byte[] version;
    try { version=Convert.FromBase64String(dto.Version ?? ""); }
    catch(FormatException) { return Results.BadRequest(); }
    if(version.Length!=8) return Results.BadRequest();
    try { await store.Approve(1,Actor(user),id,version,ct); return Results.NoContent(); }
    catch(SqlException e) { return Map(e); }
});
app.Run();
static IResult Map(SqlException e) => e.Number switch
{
    51001 => Results.Problem(statusCode:400,title:"Invalid instruction"),
    51002 => Results.Problem(statusCode:403,title:"Not authorized"),
    51004 => Results.NotFound(),
    51003 or 51005 => Results.Problem(statusCode:409,title:"Payment conflict"),
    _ => Results.Problem(statusCode:503,title:"Outcome not established",
        detail:"Verify or retry the original payment identity; do not create a new one.")
};
public record CreateDto(int SourceId,int DestinationId,long AmountMinor);
public record ApproveDto(string Version);
public record PaymentView(Guid PaymentId,Guid MakerId,int SourceId,int DestinationId,
    long AmountMinor,string State,byte[] Version);
public sealed class PaymentStore(string cs)
{
    private static SqlCommand Command(SqlConnection c,string name,int tenant,Guid actor,Guid id)
    {
        var q=new SqlCommand(name,c){CommandType=CommandType.StoredProcedure};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=tenant;
        q.Parameters.Add("@ActorId",SqlDbType.UniqueIdentifier).Value=actor;
        q.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
        return q;
    }
    public async Task Create(int t,Guid a,Guid id,CreateDto dto,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.CreatePayment",t,a,id);
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=dto.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=dto.DestinationId;
        q.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=dto.AmountMinor;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task Approve(int t,Guid a,Guid id,byte[] v,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ApprovePayment",t,a,id);
        q.Parameters.Add("@ExpectedVersion",SqlDbType.Binary,8).Value=v;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task<PaymentView?> Read(int t,Guid a,Guid id,CancellationToken ct)
    {
        await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ReadPayment",t,a,id);
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct) ? new(r.GetGuid(0),r.GetGuid(1),r.GetInt32(2),
            r.GetInt32(3),r.GetInt64(4),r.GetString(5),r.GetFieldValue<byte[]>(6)) : null;
    }
}
public partial class Program { }
```

The example returns broad 503 for unclassified SQL errors conservatively; production must log safe diagnostic category, classify permanent faults versus transient/unknown outcomes, add bounded retries and trace IDs, and avoid exposing internal messages. No custom tokens, secrets, or bypass endpoints are included. Use an authorized test client to POST a stable GUID and then GET the returned base64 version. Maker attempts approve => 403. Checker approves using version => 204; repeated identical approval by same checker => 204 with no additional posting. Third actor without membership => no access. Wrong issuer/audience, expired or tampered token => 401; valid token missing scope => 403. Request body cannot grant role or change tenant. Add strict unknown JSON member handling if contract requires rejection rather than ignoring extras. Use server rate limits and request-size bounds before deployment.

### Lab D — EF Core tenant filters and resource policies

This is a separate read-side extension, using a dedicated read principal granted SELECT only on an approved projection/view; do not grant that access to the procedure-only writer by default. EF filters are convenience, not a complete boundary. Raw SQL, direct connections and IgnoreQueryFilters can bypass filters. EF Core 10 named filters allow selective disabling; security-sensitive tenant filters must never be disabled by general business code.

```csharp
using Microsoft.EntityFrameworkCore;
using Microsoft.AspNetCore.Authorization;
public sealed record TenantContext(int Id,Guid Actor);
public sealed class AccountRow
{
    public int TenantId {get;set;}
    public int AccountId {get;set;}
    public Guid OwnerId {get;set;}
    public long BalanceMinor {get;set;}
}
public sealed class ReadDb(DbContextOptions<ReadDb> options,TenantContext tenant):DbContext(options)
{
    public DbSet<AccountRow> Accounts => Set<AccountRow>();
    protected override void OnModelCreating(ModelBuilder m)
    {
        var a=m.Entity<AccountRow>();
        a.ToTable("Account","dbo"); a.HasKey(x=>new{x.TenantId,x.AccountId});
        a.HasQueryFilter("TenantIsolation",x=>x.TenantId==tenant.Id);
        a.HasQueryFilter("OwnerIsolation",x=>x.OwnerId==tenant.Actor);
    }
}
public sealed class OwnAccount : IAuthorizationRequirement { }
public sealed class OwnAccountHandler(TenantContext tenant)
    : AuthorizationHandler<OwnAccount,AccountRow>
{
    protected override Task HandleRequirementAsync(AuthorizationHandlerContext c,
        OwnAccount requirement,AccountRow resource)
    {
        if(c.User.Identity?.IsAuthenticated==true && resource.TenantId==tenant.Id &&
           resource.OwnerId==tenant.Actor) c.Succeed(requirement);
        return Task.CompletedTask;
    }
}
```

Register TenantContext scoped from verified identity mapping, ReadDb with AddDbContext and OwnAccountHandler scoped. Use `AuthorizeAsync(User, resource, new OwnAccount())` after lookup; check Succeeded before projecting safe DTO. Never serialize entity graph. For live revocation, query current membership and enforce relevant operation policy; this snippet only checks ownership. Avoid pooled contexts capturing scoped tenant state. Validate every ID in bulk query, use explicit tenant predicate for raw DML and composite FKs. RLS can add SQL-side filter/block predicates with trusted session context; use separate constrained connection setup that sets context before any query, test pooled connection resets and do not allow arbitrary caller SQL to change context. For high assurance, prefer database-per-tenant or identity-based RLS if feasible. RLS does not defend against every privileged administrator or compromised writer.

### Lab E — Browser, API and outbound protections

For a separate cookie-authenticated UI/BFF, use OIDC middleware or Microsoft.Identity.Web and configure cookies Secure, HttpOnly and suitable SameSite; keep state/nonce handling in middleware. Register `AddAntiforgery` and use antiforgery middleware for supported endpoints, MVC `[ValidateAntiForgeryToken]` or global auto-validation filter, and explicit `IAntiforgery.ValidateRequestAsync` for custom JSON handlers where needed. Never assume all Minimal API JSON posts automatically validate antiforgery. Render through Razor encoding; use restrictive CSP with nonce for required scripts. CORS example for a bearer API: `AddCors(o => o.AddPolicy("ui", p => p.WithOrigins("https://ui.example.invalid").WithMethods("GET","POST").WithHeaders("Authorization","Content-Type")))`; call UseCors before authorization (after routing). Do not enable credentials unless intentionally needed. Cookie UI needs separate policy and CSRF tests.

For outbound fraud queries, configure a fixed typed HttpClient base address; reject untrusted path segments containing separators and use approved identifier format. Disable automatic redirects or verify each hop, enforce TLS and egress allowlist, bound response size, set a deadline. Test with a local mock that attempts to redirect to another local service, confirm egress blocks it. No internet targets are necessary. Parameterize SQL using SqlParameter or EF `FromSql` interpolation (not concatenated FromSqlRaw). Test names with apostrophes as ordinary input; verify exact matching and no unexpected command effects.

### Lab F — Azure Key Vault, workload identity and key rotation

For Azure hosting, assign managed identity and minimum Key Vault roles (secret reader if reading secrets, crypto user only if wrap/unwrap needed). Set SQL authentication to supported Entra managed identity for Azure SQL; on-prem SQL Server 2022 requires its own supported identity configuration, not an assumed managed identity connection string. Use local developer identity only for dev. Never log connection strings. In production prefer explicit ManagedIdentityCredential; DefaultAzureCredential is convenient locally but its credential chain must be constrained in deployed environments.

```csharp
// Separate Azure deployment extension; packages Azure.Identity and Azure.Security.KeyVault.Secrets.
using Azure.Identity;
using Azure.Security.KeyVault.Secrets;
var credential = new ManagedIdentityCredential(); // system-assigned identity
var vault = new SecretClient(new Uri("https://approved-vault.vault.azure.net/"),credential);
var secret = await vault.GetSecretAsync("partner-api-key", cancellationToken: ct);
// Use secret.Value.Value only in the authorized client; never print it.
```

The vault name is a placeholder. Grant network connectivity/private endpoint DNS as applicable. Prefer direct token credentials instead of secrets when supported. Test rotation by introducing version B, updating writers, verifying A/B readers, monitoring old-key use then retiring A after approved retention. Test vault unavailable: do not fall back to embedded credentials. Cache secrets only for approved bounded duration and handle revocation; rotate dependent connections safely. For Data Protection, use `AddDataProtection().SetApplicationName("BankPortal")` plus durable Blob key persistence and Key Vault key protection (packages Azure.Extensions.AspNetCore.DataProtection.Blobs/Keys). Use versionless Key Vault key URI for rotation and retain old versions. Validate replica A cookie decrypts on B and after restart; separate app name cannot decrypt. Redis key-ring provider is available but requires durable, non-evicting protected storage; do not share disposable cache.

### Lab G — Redis and admission control

Redis is for derived reference data and advisory velocity counters, not authorization or authoritative funds. Use ACLs per workload, TLS, private network, bounded TTL, separate environments, tenant-scoped keys and no raw PII. Do not share key prefixes as the only access boundary; Redis ACL/key patterns or dedicated instances enforce real separation. Use fixed-window limiter only as a simple baseline; sliding/token bucket reduces boundary bursts. ASP.NET Core rate limiting can protect each replica independently; cluster-wide limits require coordinated admission or gateway.

```csharp
// Example independent local admission policy, register before Build.
using System.Threading.RateLimiting;
b.Services.AddRateLimiter(o =>
{
    o.RejectionStatusCode=429;
    o.AddPolicy("payment",ctx=>RateLimitPartition.GetFixedWindowLimiter(
        ctx.User.FindFirst("oid")?.Value ?? "anonymous", _=>new FixedWindowRateLimiterOptions
        {PermitLimit=10,Window=TimeSpan.FromMinutes(1),QueueLimit=0,AutoReplenishment=true}));
});
// After routing and authentication: app.UseRateLimiter();
// Apply .RequireRateLimiting("payment") to sensitive endpoints.
```

Distributed Redis example using StackExchange.Redis: single-key Lua script increments counter and sets expiry on first increment atomically; use approved fixed key namespace derived from verified actor. TTL anchored to first request. Script atomic on one primary, but failover can lose updates. Do not claim strict global compliance limits from this alone.

```lua
local n = redis.call('INCR', KEYS[1])
if n == 1 then redis.call('PEXPIRE', KEYS[1], ARGV[1]) end
return n
```

Call via `IDatabase.ScriptEvaluateAsync` with one RedisKey and TTL argument; compare result to threshold. Bound cardinality, TTL and Redis timeout. On Redis failure, sensitive writes use authoritative SQL limits or reject; low-risk public reads may use bounded local fallback. Never silently bypass an essential fraud or authorization policy. Do not store bearer or refresh tokens in shared general cache. For financial fraud detection, use velocity, device risk, beneficiary change and unusual amount signals, but require human review for ambiguous cases and measure false positives; don't automatically infer wrongdoing from a single score.

### Lab H — Multi-session financial and authorization tests

Run as a lab administrator to seed and inspect, then repeat API procedure calls under the constrained user. Each scenario starts from a fresh disposable fixture or uses a new payment ID with sufficient opening funds. Do not reset a real ledger. The UUIDs below refer to Lab B fixture values.

```sql
USE ThreatDecisionLab;
DECLARE @id uniqueidentifier='aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
EXEC dbo.CreatePayment 1,'11111111-1111-1111-1111-111111111111',@id,1,2,12500;
SELECT PaymentId,State,Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id;
-- Maker also has CanCheck=1, so distinct-person control is tested independently.
DECLARE @v binary(8)=(SELECT Version FROM dbo.Payment WHERE TenantId=1 AND PaymentId=@id);
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'11111111-1111-1111-1111-111111111111',@id,@v;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS Expected51002; END CATCH;
-- Inject failure after debit, prove no partial effects.
BEGIN TRY
 EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS Expected51006; END CATCH;
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
-- Expect 100000 and 50000, payment still Pending.
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
EXEC dbo.ApprovePayment 1,'22222222-2222-2222-2222-222222222222',@id,@v;
-- Expect 87500 and 62500, two postings, one Approved audit and one outbox event.
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
SELECT * FROM dbo.Posting WHERE TenantId=1 AND PaymentId=@id;
```

**Concurrent duplicate approval:** create a fresh pending payment, copy its version from a trusted lab connection, start two sessions with same checker and same version. Both may return success but exactly one journal effect commits. To make blocking visible, session A begins an administrator transaction and acquires an UPDLOCK on the target payment row, session B calls ApprovePayment, then A rolls back to release. Do not wrap the procedure itself in A's transaction because it rejects ambient transactions. Check `sys.dm_exec_requests.blocking_session_id` from a third authorized diagnostic session. Repeat with two distinct authorized checkers (seed a new approved member): one posts, other gets 51003. Verify no self approval even if roles overlap.

**Revocation:** session A begins a transaction, updates checker Active=0, waits for session B to call ApprovePayment; B should block on membership row. Commit A; B should reject. Restore membership through lab admin for next scenario. Reverse ordering: approval may commit first if it obtained membership lock before revocation; this is the documented serialization boundary, not instantaneous revocation at request arrival.

**Competing payments:** create two pending payments each 80000 against source balance 100000, use two sessions for approval. At most one may post; the other fails funds check or may encounter a deadlock and require bounded replay. Keep identities stable; never generate new ID on uncertain outcome. Verify source nonnegative and destination movement exact. Simulate lost acknowledgement by discarding a successful response in a test client; read authorized receipt and repeat original request, verify counts unchanged. For real transport fault injection use an isolated proxy or connection termination at controlled checkpoints, not production traffic.

**Reconciliation:** totals alone cannot prove correctness. Check per payment posting directions, count, amount, distinct approver, audit and outbox. The following queries must return zero rows after successful tests.

```sql
SELECT p.TenantId,p.PaymentId
FROM dbo.Payment p LEFT JOIN dbo.Posting j
 ON j.TenantId=p.TenantId AND j.PaymentId=p.PaymentId
GROUP BY p.TenantId,p.PaymentId,p.State,p.SourceId,p.DestinationId,p.AmountMinor
HAVING (p.State='Posted' AND (COUNT(j.AccountId)<>2 OR SUM(j.DeltaMinor)<>0
 OR SUM(CASE WHEN j.AccountId=p.SourceId AND j.DeltaMinor=-p.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN j.AccountId=p.DestinationId AND j.DeltaMinor=p.AmountMinor THEN 1 ELSE 0 END)<>1))
 OR (p.State='Pending' AND COUNT(j.AccountId)<>0);
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p WHERE p.State='Posted' AND
 (p.CheckerId=p.MakerId OR NOT EXISTS(SELECT 1 FROM dbo.SecurityAudit a WHERE a.TenantId=p.TenantId
 AND a.PaymentId=p.PaymentId AND a.ActorId=p.CheckerId AND a.Action='Approved') OR
 NOT EXISTS(SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.EventType='PaymentPosted'));
```

Reconcile each account against opening balance plus signed postings, and reconcile against independent external confirmations for real settlement. The lab implements internal posting only, not external payment-rail settlement.

### Lab I — Security test automation and architecture enforcement

Use xUnit and WebApplicationFactory with real SQL Server integration tests (disposable test database); replace authentication only in isolated test host to generate deterministic principals. Separate tests against actual configured Entra tokens for signature, issuer, audience and expiry. A fake authentication handler does not test JWT validation. Never include a production header-to-principal bypass. Run the app with the constrained database principal and verify direct table access fails while procedure execution succeeds.

```csharp
// Unit test in an xUnit project referencing the application.
using Xunit;
using System.Security.Claims;
using Microsoft.AspNetCore.Authorization;
public class ResourceTests
{
    [Fact] public async Task CrossTenantOwnershipDoesNotGrantAccess()
    {
        var actor=Guid.NewGuid();
        var tenant=new TenantContext(1,actor);
        var resource=new AccountRow{TenantId=2,AccountId=1,OwnerId=actor};
        var req=new OwnAccount();
        var principal=new ClaimsPrincipal(new ClaimsIdentity(
            new[]{new Claim("oid",actor.ToString())},"Test"));
        var context=new AuthorizationHandlerContext(new[]{req},principal,resource);
        await new OwnAccountHandler(tenant).HandleAsync(context);
        Assert.False(context.HasSucceeded);
    }
}
```

Production solution structure: Domain has no ASP.NET, EF, Redis, SQL or Azure dependencies; Application owns policy interfaces and typed actor context; Infrastructure implements SQL/Redis/Key Vault adapters; API is composition root and maps external DTOs. Enforce dependency direction via project references and assembly tests. For example, in a split solution assert `typeof(PaymentAggregate).Assembly.GetReferencedAssemblies()` contains none of Microsoft.EntityFrameworkCore, Microsoft.AspNetCore, StackExchange.Redis, Microsoft.Data.SqlClient; also enforce transitive dependencies and source analyzers. The single-project lab does not prove those boundaries; split it as the exercise. CI tests inspect endpoint metadata for explicit anonymous exceptions, prohibit IgnoreQueryFilters outside reviewed admin adapters, scan for raw SQL interpolation, require approved authorization on all mutation routes and validate migrations do not expand grants.

### Lab J — Failure injection and benchmarking

Use isolated test environment with synthetic data. Establish baseline then vary one dependency at a time: identity discovery temporarily unavailable (known cached keys may still validate until configured limits; unknown keys fail closed); Key Vault access revoked; Redis stopped; SQL connection dropped; entitlement revoked during approval; audit exporter down; process terminated after commit. Record hypothesis, start/end, telemetry, expected control, observed result, rollback plan and owner. Use fault proxy or test doubles to exercise failure modes; never disrupt shared production infrastructure. A valid response alone is insufficient: verify durable effects and security invariants after recovery.

Measure JWT validation CPU and metadata refresh separately, policy lookup latency, Redis throttler latency, SQL procedure reads/locks, end-to-end p50/p95/p99, 401/403/429 rates, audit queue lag and false rejection. Compare identical secure semantics: never benchmark a bypass and declare it a deployable optimization. Use load generator with bounded concurrency and pre-acquired test tokens; separate token acquisition load from API load. Use `SET STATISTICS IO,TIME ON`, actual execution plans, Query Store and application traces. Record hardware, versions, cardinality, cache warmness, TLS configuration and concurrency. No measured values are supplied.

### Lab K — Threat-to-control evidence automation

Store the threat register and evidence records in version control, but keep sensitive operational details in a restricted repository. The following pure policy evaluates release evidence without impersonating an authorized approver. Production must verify signed evidence provenance, immutable build identifier and separation of approvers. This exercise is independent of the API project.

```csharp
public sealed record Threat(string Id, string[] Controls, string[] Tests,
    bool HardGate, int Inherent, int TargetResidual);
public sealed record Evidence(string TestId, string BuildId, bool Passed,
    DateTimeOffset ValidUntil);
public static class SecurityGate
{
    public static string[] Blockers(IEnumerable<Threat> threats,
        IReadOnlyCollection<Evidence> evidence, string buildId,
        DateTimeOffset now, IReadOnlySet<string> approvedResiduals)
    {
        var result = new List<string>();
        foreach (var t in threats)
        {
            if (t.Controls.Length == 0 || t.Tests.Length == 0)
                result.Add($"{t.Id}: incomplete mapping");
            foreach (var test in t.Tests)
            {
                var records = evidence.Where(e => e.TestId == test &&
                    e.BuildId == buildId && e.ValidUntil > now).ToArray();
                if (records.Length != 1 || !records[0].Passed)
                    result.Add($"{t.Id}: invalid evidence {test}");
            }
            if (!approvedResiduals.Contains(t.Id))
                result.Add($"{t.Id}: residual risk not approved");
        }
        return result.ToArray();
    }
}
```

All threats are conservatively gated in this minimal implementation; HardGate is metadata for governance, not an exception permitting other threats to skip evidence. Test duplicate, stale, missing, failed and wrong-build records. Do not let CI self-approve residual risks. A release gate cannot detect undocumented threats; require independent inventory review as well.

### Lab L — Distributed integration and risk decision binding

Use the workflow and broker schemas in [distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md) in separate disposable databases. Do not execute those procedures against ThreatDecisionLab. Introduce an authenticated risk adapter that verifies the immutable payment ID, revision, exact amount/currency/beneficiary, risk policy version, result expiry and approved provider identity. Persist the accepted risk decision inside the transition transaction. The worker must compare the evidence to the current instruction and reject missing or stale results. The following pure decision predicate illustrates the policy only; it does not authenticate evidence or enforce transaction ownership.

```csharp
public sealed record Instruction(int Tenant, Guid Payment, long Revision,
    string Fingerprint);
public sealed record RiskEvidence(int Tenant, Guid Payment, long Revision,
    string Fingerprint, string Policy, bool Allowed, DateTimeOffset Expires);
public static class RiskGate
{
    public static bool MayDispatch(Instruction p, RiskEvidence? e,
        string approvedPolicy, DateTimeOffset now) => e is not null &&
        e.Tenant == p.Tenant && e.Payment == p.Payment &&
        e.Revision == p.Revision && e.Fingerprint == p.Fingerprint &&
        e.Policy == approvedPolicy && e.Allowed && e.Expires > now;
}
```

Authenticate evidence before constructing the trusted record. Use canonical fingerprinting from [Guide 12](../../system-design/distributed-systems/decision-guides/idempotency-deduplication-and-retries.md); store exact typed fields alongside the digest. Enforce the same predicate at the authoritative resource, not just in a UI. Use SQL authority time for expiration where required. Risk revocation, policy change, material instruction change and delayed dispatch require explicit re-evaluation semantics.

```mermaid
sequenceDiagram
    participant M as Maker
    participant C as Checker
    participant S as SQL authority
    participant R as Risk adapter
    participant W as Worker
    participant P as Provider
    M->>S: Immutable instruction
    C->>S: Independent approval and revision
    S->>S: Reserve funds
    W->>R: Exact revision and fingerprint
    R-->>W: Authenticated policy evidence
    W->>S: Fenced dispatch with evidence
    S->>S: Verify current revision and persist intent
    W->>P: Stable provider reference
    P-->>W: Outcome or uncertainty
    W->>S: Verified capture or retain hold
```

Provision a dedicated Service Bus namespace only in an approved sandbox. Assign one relay identity Data Sender on the intended entity and one consumer identity Data Receiver; administrative provisioning identity separate. Use Azure.Identity and Azure.Messaging.ServiceBus. Broker host and entity are configuration, not request parameters. The sender snippet is an adapter, not a relay transaction; source SQL outbox claim/mark and consumer SQL inbox transaction come from the Phase 03 capstone.

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;
// Approved namespace and topic from validated configuration.
await using var client = new ServiceBusClient(namespaceFqdn,
    new ManagedIdentityCredential());
await using var sender = client.CreateSender(topicName);
var msg = new ServiceBusMessage(BinaryData.FromString(immutableEventJson))
{
    MessageId = eventId.ToString("D"),
    ContentType = "application/json",
    Subject = "payment.captured.v1"
};
await sender.SendMessageAsync(msg, ct);
// Mark only the original fenced outbox claim after confirmed send.
```

Consumer procedure: receive PeekLock; validate size, known contract, authenticated producer channel and business tenant; compare immutable event ID plus payload; commit inbox and view atomically; only then CompleteMessageAsync. Unknown or conflicting message goes to restricted review, without advancing a required financial domain checkpoint. Never embed access tokens in messages. Do not use broker delivery count as business identity. For Kafka use a configured TLS/SASL client, restricted topic and group ACLs, manual safe offset commit after durable SQL effects; credential and certificate material supplied by approved secret store. Keep topic-wide reads separate from customer API authorization. Test identities against allowed and disallowed synthetic entities, without probing third-party infrastructure. No live broker deployment is included.

### Lab M — Recovery and security observability

Reuse [Guide 17 recovery laboratory](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md) with a shared SQL gate to simulate epochs. Add a separate evidence register for approved recovery attempt, independent fence confirmation, accepted-history comparison, restored entitlement validation, key status, backup integrity and two distinct authorized approvers. A simulation in one SQL database cannot prove cross-region fencing. Before a real promotion, verify the old owner cannot write through *any* permitted path and that the recovery authority is independent of restored state. Do not allocate epochs from a regressed backup.

```mermaid
stateDiagram-v2
    [*] --> Blocked
    Blocked --> Fenced: independent confirmation
    Fenced --> Verified: history and identity review
    Verified --> Approved: dual authorized review
    Approved --> Enabled: higher epoch enforced
    Enabled --> Blocked: authority uncertain
```

Instrument allowed events with a narrow contract, avoiding raw token, full payload, account number and arbitrary exception message. This example emits diagnostic evidence only; durable successful financial audit remains within the SQL transaction. Persist deny-attempt evidence through a separate bounded protected pipeline, not by rolling it back with rejected transactions.

```csharp
using System.Diagnostics.Metrics;
public sealed class SecurityTelemetry(ILogger<SecurityTelemetry> log)
{
    private static readonly Meter Meter = new("Bank.Security", "1.0.0");
    private static readonly Counter<long> Denials =
        Meter.CreateCounter<long>("bank.security.denials");
    public void Denied(string category, string route)
    {
        var safe = category switch
        {
            "tenant" or "maker_checker" or "epoch" or "entitlement" => category,
            _ => "other"
        };
        var safeRoute = route switch
        {
            "create" or "read" or "approve" => route, _ => "other"
        };
        Denials.Add(1, new KeyValuePair<string, object?>("category", safe),
            new KeyValuePair<string, object?>("operation", safeRoute));
        log.LogWarning("Security decision denied {Category} {Operation}", safe, safeRoute);
    }
}
```

Register Meter in OpenTelemetry with AddMeter("Bank.Security"); use bounded dimensions. Correlate protected audit separately via restricted business identifiers and attempt identity; never use customer identifiers as metric labels. Test synthetic secret markers to verify log redaction, exporter unavailability and security alert delivery. Example PromQL after mapping actual exporter metric names: `sum by (category) (rate(bank_security_denials_total[5m]))`. Alert on unexpected baseline changes and missing signals, not on every expected negative test. Independently verify missing or duplicate financial effects even when traces are sampled out.

## 06 — Enterprise banking scenarios

| Scenario | Security decision | Failure behavior and evidence |
|---|---|---|
| Corporate batch maker-checker | Separate individuals, approval bound to frozen manifest | Changed instruction invalidates approval; exact per-item reconciliation |
| Retail account read | Tenant and resource scope plus minimum projection | Unauthorized object returns generic not-found; verify no cross-tenant body |
| Privileged support | Read-only scoped JIT session, masked fields | Expiry revokes privilege; independent session audit |
| Risk and fraud checks | Rule/model revision and signed or authenticated decision contract | Mandatory evidence unavailable: no dispatch; preserve pending obligation |
| Duplicate payment | Durable identity with exact payload | Original receipt or conflict; never a second debit |
| Partner callback | Authenticated source and original reference | Uncertain or conflicting status enters review; no automatic release |
| Cache outage | Derived reads only, bounded fallback | No authorization from cached balances; reserve SQL capacity |
| Broker compromise | Restrict identity and entity; consumer business validation | Quarantine suspect events; rebuild derived views from verified source |
| Regional evacuation | Independent fence and history verification | Healthy standby remains write-disabled until approval |
| Ransomware recovery | Isolated immutable backups and separate restore role | Restore into quarantined environment; validate history, credentials and grants |
| Employee departure | Revoke membership and JIT sessions, rotate impacted credentials | Sensitive transaction checks current membership; reconcile in-flight work |
| Analytics privacy | Pseudonymized purpose-bound data, tenant-aware views | Restrict export and retention; no raw payment payload in telemetry |

### 6.1 Financial fraud versus security authorization

Fraud control examines behavioral and transactional risk, authorization checks whether an actor is entitled to act, and accounting enforces exact financial effects. All three are necessary. A legitimate authorized actor may still initiate a fraudulent payment; a favorable fraud score cannot grant a missing permission. Design velocity checks, transaction limits, beneficiary changes, step-up verification and independent review according to approved policy. For strict monetary caps, implement the authoritative limit in the same transaction as the effect, not an evictable Redis counter. Model false positives, false negatives, review capacity, customer impact and appeal. Avoid exposing exact internal fraud rules in external error messages.

### 6.2 Threat-model workshop example

Use T04 self approval as a workshop trace: A03 instruction integrity; F04 API to SQL; attacker class authorized maker; precondition maker also has checker capability; consequence unauthorized posting; C04 distinct actor guard and current membership lock; V04 same-actor negative test; accounting verifies zero postings and unchanged balances. The inherited SQL lab implements distinct UUIDs, but production needs assurance that accounts correspond to distinct people; shared or delegated identities require explicit policy. T25 similarly requires real independent infrastructure fencing, not just the SQL gate simulation. Keep both threats open until relevant evidence exists.

## 07 — Performance, security and operations

### 7.1 Worked calculations (illustrative, not measurements)

| Calculation | Example and interpretation |
|---|---|
| Risk score | L4 × I5 = 20; proposed L1 × I5 = 5, impact unchanged |
| DREAD mean | (9+6+5+8+4)/5 = 6.4; not calibrated probability |
| Expected loss scenario | Assumed 0.02 events/year × S$2M/event = S$40k/year; uncertainty dominates |
| Correlated defense | P(A)=0.1, P(B given A)=0.6 → joint 0.06, not independent 0.01 |
| Review coverage | 34 verified requirements / 36 = 94.4%; two open still block hard gates |
| Auth CPU | 2,000 validations/s × 0.4 ms CPU = 0.8 CPU cores before headroom |
| Policy lookup occupancy | 800/s × 15 ms = 12 mean concurrent lookups |
| Bounded throughput | 16 permits / 0.04 s = 400/s idealized ceiling |
| Token lifetime exposure | 10 min lifetime + 1 min skew yields up to 11 min validation horizon from issuance under assumptions |
| Audit storage | 300 events/s × 700 bytes × 86,400 = 18.144 GB/day raw |
| Audit retention | 18.144 × 90 × 3 copies = 4,898.88 GB raw excluding indexes |
| Export outage | 300/s × 600 s = 180,000 queued events; durable buffer needed |
| Catch-up | 180,000 / (900−300) = 300 s if ingress continues |
| Cardinality | 10 routes × 5 outcomes × 4 regions × 20 instances = 4,000 combinations |
| Fraud review | 100,000/day × 1% = 1,000 flagged/day; 5 min each ≈83.3 reviewer-hours |
| Positive predictive value | 100 actual fraud among 100,000, 90% sensitivity, 1% false positive rate → 90/(90+999)=8.26% |
| Quorum | Five voters require three; 2/2/1 placement survives any single region if connected |
| RPO exposure | 12 s × 400 accepted/s = 4,800 identities potentially affected, not confirmed losses |
| Restore lower bound | 600 GB at 150 MB/s ≈4,000 s = 66.7 min before verification |
| Security test repeatability | 100 independent trials with zero failures: rule-of-three approximate upper 95% bound 3%; not a security guarantee |

Measure auth and policy costs under realistic key rotation, connection reuse and load. Use BenchmarkDotNet for pure risk predicate and serialization overhead, not as a replacement for end-to-end load tests. Compare equal security semantics, run k6 with approved test tokens and separate identity acquisition load. Track successful authorized goodput, p95/p99, 401/403/429, unknown outcome age, audit loss, SQL locks, queue age and reconciliation. Record SDK/OS/hardware, dependency versions, sample count, load shape and fault timeline. Results template: baseline TBD, secured TBD, failure mode TBD, p99 TBD, incorrect effects TBD, evidence URI TBD. No measured results claimed.

### 7.2 Operational response runbooks

| Trigger | Containment | Recovery and evidence |
|---|---|---|
| Suspected token compromise | Revoke sessions/grants, restrict affected subject | Verify current membership and all attempted effects |
| Unauthorized approval | Suspend affected mutation path | Preserve payment and audit evidence; reconcile exact effects |
| Cross-tenant disclosure | Disable affected read/export route | Determine scope with protected evidence, notify privacy owner |
| Unexpected role change | Freeze privilege changes and inspect approvals | Restore reviewed policy and rotate impacted credentials |
| Redis isolation failure | Remove cache from affected path | Rebuild namespace with verified ACLs, inspect disclosure scope |
| Broker identity compromise | Revoke scoped producer grant, isolate events | Verify source outbox, quarantine conflicts, rebuild views |
| Provider outcome uncertainty | Retain holds and stop unsafe resubmission | Query original reference and reconcile verified outcome |
| Risk evidence stale | Block affected dispatches | Re-evaluate exact revision and policy; audit decision |
| Audit exporter outage | Bound queues, preserve durable financial audit | Restore sink, verify gaps and independent detection |
| Supply-chain incident | Freeze promotion, isolate artifact | Verify provenance, deploy approved build, inspect runtime access |
| Regional partition | Block uncertain writes | Verify fence, history, epoch and entitlements before promotion |
| Backup corruption | Quarantine restore candidate | Test independent copy, reconcile accepted history |

Incident commander coordinates containment, evidence custody, business impact, communications, legal/privacy review and recovery. Use UTC plus source clock confidence. Maintain timeline distinguishing observations, hypotheses and confirmed causes. Do not paste sensitive logs into public channels. Recovery must not delete accepted obligations or silently reverse postings. Conduct blameless root-cause analysis with control failures, contributing conditions, detection gaps, corrective actions and verification deadlines.

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective design |
|---|---|
| Threat modeling once at launch | Review on material changes |
| Treating STRIDE as risk scoring | Separate likelihood and impact |
| DREAD as objective probability | Document uncertainty |
| Ignoring fraud and abuse cases | Model business invariants |
| Ignoring data return flows | Inventory all flows |
| Implicit private-network trust | Authenticate and authorize resources |
| Gateway as only authorization | Enforce at service and database |
| Caller-controlled tenant ID | Map verified identity |
| Role equals object ownership | Resource policy |
| Mutable email as identity | Immutable subject mapping |
| Maker and checker share account | Independent human identity |
| Approval of mutable payload | Bind revision and intent |
| Cached entitlement as final authority | Current sensitive write guard |
| Redis balance authorization | SQL atomic funds guard |
| Runtime db_owner | Procedure-only scoped identity |
| EF filters as sole boundary | Database controls and negative tests |
| RLS without pool testing | Validate session context lifecycle |
| TDE as access control | Separate entitlement and encryption |
| Shared broker admin credential | Scoped producer and receiver |
| Broker ACK before SQL commit | Inbox atomic effect first |
| Duplicate window as permanent identity | Durable receipts |
| Callback equals final proof | Verify provider contract |
| Timeout equals rejection | Retain unknown obligation |
| Lease alone guarantees exclusivity | Resource fence |
| Health probe authorizes promotion | Independent fencing |
| Restore old epoch | Non-regressing authority |
| Restore old memberships blindly | Revalidate entitlements |
| Backups accessible to runtime | Separate immutable custody |
| Logs as sole audit | Durable independent evidence |
| Tokens in logs | Allowlist diagnostic fields |
| Customer IDs as metric labels | Bounded labels |
| Fail open on mandatory risk outage | Hold pending |
| Unbounded security queues | Admission and durable audit design |
| One identity for deployment and runtime | Separate roles |
| Permanent emergency grant | JIT expiry and review |
| Security scan equals assurance | Architecture and invariant tests |
| Benchmark insecure bypass | Compare equal semantics |
| Production penetration without approval | Owned scope and written authorization |
| Green dashboards override reconciliation | Independent financial checks |
| Risk accepted without expiry | Named approval and review |

## 09 — Testing and validation

All tests are proposed and restricted to authorized disposable environments. Use synthetic actors and known local endpoints; no external scanning or exploit activity. Capture build ID, fixture, test result, exact before/after financial state and reviewer. Stop experiments on unexpected data disclosure or financial discrepancy.

| Test | Procedure and acceptance criterion |
|---|---|
| V01 | Reject wrong issuer/audience/expired test token; no effects |
| V02 | Supply untrusted identity header in local fixture; verified identity unchanged |
| V03 | Read synthetic other-tenant object; no disclosure |
| V04 | Maker with both capabilities attempts self-approval; deny and zero postings |
| V05 | Attempt approval with obsolete rowversion; reject |
| V06 | Revoke checker and race approval; result follows authoritative lock order |
| V07 | Competing debits exceed funds; no negative balance |
| V08 | Concurrent same ID and payload; one posting pair |
| V09 | Inject exception after debit using privileged lab session; rollback all effects |
| V10 | Read same cache key under different tenant fixture; no cross-tenant data |
| V11 | Stop Redis; SQL authorization unchanged |
| V12 | Reclaim lease; stale token cannot commit |
| V13 | Change revision or expire risk evidence; block dispatch |
| V14 | Replay provider reference; one provider effect |
| V15 | Unverified callback fixture; no capture |
| V16 | Lose provider reply; reservation retained |
| V17 | Sender identity cannot publish to unapproved synthetic entity |
| V18 | Redeliver event after inbox commit; one consumer effect |
| V19 | Same EventId changed payload; quarantine |
| V20 | Synthetic secret marker excluded from logs/traces |
| V21 | Disable audit export; durable successful audit preserved and gap detected |
| V22 | Unapproved artifact fails promotion policy |
| V23 | Recovery approval missing; write gate remains disabled |
| V24 | Restore isolated backup and validate exact accepted manifest |
| V25 | Simulated competing region; obsolete epoch denied |
| V26 | Restore old membership; revalidate before writes |
| V27 | Remove expected receipt from isolated candidate; independent manifest detects |
| V28 | Reporting load cannot consume reserved settlement capacity |
| V29 | Revoke vault grant; no embedded fallback credential |
| V30 | Local mock redirect to disallowed destination; request blocked |
| V31 | Runtime identity denied direct UPDATE and DDL |
| V32 | Malformed required sequence does not advance checkpoint |
| V33 | Unapproved destination region rejected by placement policy |
| V34 | Cookie mutation without antiforgery denied |
| V35 | Emergency grant expires and no privileged access remains |
| V36 | Mandatory risk adapter unavailable; dispatch blocked |
| V37 | Strict request DTO rejects or safely ignores unrecognized fields per contract |
| V38 | Negative amount and overflow rejected |
| V39 | Distinct legitimate identical payloads retain separate business identities |
| V40 | Changed payload under existing key conflicts |
| V41 | Read authorization reevaluated after revocation |
| V42 | Different checker replay follows explicit policy |
| V43 | Account owner changes before approval; guard rejects |
| V44 | Failed approval does not log success audit |
| V45 | Audit read role cannot alter payment |
| V46 | Provider final rejection releases exact hold only once |
| V47 | Consumer cannot mutate financial source |
| V48 | Cache TTL expiry does not affect financial receipt retention |
| V49 | Rate limiter rejects excess without unbounded queue |
| V50 | Unknown token signing key fails closed under configured discovery limits |
| V51 | Key rotation retains approved old decryption keys until migration |
| V52 | Old workflow version replays compatible history |
| V53 | DAG approval gate cannot skip failed mandatory branch |
| V54 | Restored backup cannot reset recovery epoch |
| V55 | DR drill measures actual RPO/RTO and unresolved obligations |
| V56 | Telemetry sampling cannot hide missing financial receipt from reconciliation |
| V57 | SQL query uses parameters and composite tenant predicate |
| V58 | EF IgnoreQueryFilters restricted to reviewed admin code |
| V59 | Dependency rules forbid infrastructure references in domain |
| V60 | Unapproved anonymous endpoint fails CI metadata review |
| V61 | Evidence gate rejects stale or wrong-build test record |
| V62 | Security alert routes to authorized on-call |
| V63 | Load benchmark records p99 and no unauthorized effects |
| V64 | Reconciliation detects wrong destination even if total balances match |

### 9.1 Verification strategy

Unit-test pure policy and state reducers; property-test identity and accounting invariants; use real SQL integration tests for locks, constraints and privileges; use WebApplicationFactory only for test host with test-only authentication fixtures, then separately validate actual issuer/audience/token configuration. Use Testcontainers where supported, pinned image and disposable database. Integration checks must run under runtime principal, not administrator. Architecture tests enforce dependency direction and route metadata. Fault injection tests use scoped local mocks and controlled outages. Chaos tests require steady-state hypothesis, blast radius, abort criteria, restoration and independent reconciliation. Production experiments need separate approval and change process.

For every test capture exact expected and observed state, including receipt, actor, version, signed posting legs, outbox and audit. A denied HTTP response is insufficient if effects were already committed. A successful response is insufficient if authorization was wrong. For reconciliation compare each expected payment's source/destination/amount to exact postings, membership/approval evidence and independent accepted manifest; global net zero alone cannot detect offsetting errors.

## 10 — Production readiness checklist

All gates unchecked: evidence must come from executed tests and approved deployment configuration.

- [ ] Scope and assumptions reviewed
- [ ] Asset inventory and classifications approved
- [ ] DFD matches deployed topology
- [ ] All trust boundaries and management flows mapped
- [ ] External provider contracts reviewed
- [ ] Threat register owner assigned
- [ ] STRIDE reviewed per boundary
- [ ] Critical abuse cases and PASTA scenarios reviewed
- [ ] Privacy impact assessment completed where required
- [ ] Residual risk assessed with uncertainty
- [ ] Hard financial gates independently approved
- [ ] Risk acceptance expires and has owner
- [ ] Identity issuer and audience verified
- [ ] Immutable actor mapping approved
- [ ] Tenant membership current at sensitive operations
- [ ] Resource-level authorization enforced
- [ ] Maker-checker distinct human actors verified
- [ ] Approval bound to immutable intent and revision
- [ ] Mandatory risk decision bound to revision
- [ ] SQL procedure-only grants tested
- [ ] Composite keys and foreign keys verified
- [ ] Conditional balance and exact postings verified
- [ ] Durable idempotency retention approved
- [ ] Optimistic concurrency and retry semantics tested
- [ ] Tenant isolation verified on reads and writes
- [ ] EF filter bypass review completed
- [ ] RLS session pooling tested if adopted
- [ ] TLS and certificates configured
- [ ] Known proxy/header policy tested
- [ ] Ingress and egress allowlists reviewed
- [ ] Cookie CSRF protection tested where applicable
- [ ] CORS policy constrained
- [ ] Secrets stored and rotated appropriately
- [ ] Runtime and deployment identities separated
- [ ] Redis ACL and tenant isolation verified
- [ ] Redis outage cannot grant authorization
- [ ] Broker entity permissions tested
- [ ] Consumer inbox and conflict handling verified
- [ ] Durable workflow fence enforced
- [ ] Unknown settlement retains obligation
- [ ] Recovery authority independent of backup
- [ ] Old writer independently fenced
- [ ] Restored entitlements revalidated
- [ ] Recovery epoch cannot regress
- [ ] Backup encryption and immutable custody verified
- [ ] Restore and PITR drills completed
- [ ] Data residency includes replicas logs backups
- [ ] Security audit independent and protected
- [ ] Log fields allowlisted and redacted
- [ ] Metric cardinality bounded
- [ ] Alert routing and incident runbooks exercised
- [ ] Settlement capacity reserved under overload
- [ ] SLO and benchmark evidence recorded
- [ ] Architecture and negative tests executed
- [ ] Concurrency and fault injection executed
- [ ] Financial reconciliation independently verified
- [ ] Supply-chain provenance and dependency review complete
- [ ] Incident response contacts and responsibilities approved
- [ ] Emergency access expiration tested
- [ ] Release evidence tied to exact build
- [ ] Security and accounting sign-off recorded
- [ ] Review triggers and next review date recorded

## 11 — Architecture Decision Record — ADR-SEC-001

**Title:** Adopt resource-centric defense in depth and continuous threat modeling for banking cells. **Status:** Proposed; approval and implementation evidence pending. **Date:** 2026-12-11.

**Context:** Phases 01–03 preserve local financial authority and recoverable distributed obligations. Exposing more services, regional operations, brokers and control-plane APIs expands the trust boundary. Financial authorization, correctness and recovery must survive individual control failures without relying on cache, gateway or telemetry alone.

**Decision:** Model assets and flows using DFDs, STRIDE and business abuse cases; use PASTA and attack trees selectively for critical risks. Map threat IDs to concrete control requirements, accountable roles and evidence. Apply Zero Trust, least privilege, explicit tenant and resource authorization, current transactional maker-checker guards, immutable intent, durable identity, scoped workload permissions, independent recovery authority and reconciliation. Use standard supported identity and cryptography services rather than bespoke authentication. Treat Redis as derived/advisory, brokers as transport, risk results as revision-bound evidence, and telemetry as diagnosis. Approve residual risks explicitly and block releases on unverified critical invariants.

**Alternatives:** perimeter-only security (insufficient); central gateway-only authorization (resource bypass risk); universal bespoke policy engine (complexity and availability coupling); independent security controls with no threat register (weak traceability); strict database-per-tenant everywhere (cost and operational complexity, adopt selectively).

**Consequences:** Additional transactional policy checks, isolated identities, audit and review costs; fail-closed sensitive writes may temporarily reduce availability. Benefits: reduced blast radius, clear ownership, reproducible evidence, safer recovery.

**Acceptance:** All applicable section 09 tests executed against the release build and deployment; no unresolved hard financial gate; independent approval of residual risks and exact reconciliation. **Review triggers:** new trust boundary, identity or data classification, permission or workflow change, region or provider change, incident, dependency compromise, materially changed threat intelligence. **Owners:** architecture, IAM, security, payments, accounting, platform, privacy and SRE roles. **Reversal:** change controls only through reviewed migration with equivalent guarantees; never remove financial evidence or bypass policy to restore availability.

Reusable ADR template: ID, title, status, date, assets and invariants, scope, DFD, threat register links, alternatives, decision, control requirements, evidence, residual risk, cost, migration, rollback, ownership and review triggers.

Phase 04 transition: Guide 02 Identity & Authentication; Guide 03 Authorization & Access Control; Guide 04 OAuth 2.0 & OIDC; Guide 05 API & Web Application Security; Guides 06–10 cryptography, secrets, data, Zero Trust and supply chain; Guides 11–15 cloud security, privacy, monitoring, testing and reference architecture.

## 12 — Official technical references

Selected threat-modeling, Zero Trust and ASP.NET Core documentation was researched for this guide. Other official starting points below are retained from previous guides or provided for further reading, not individually verified. Pin adopted versions and confirm regulatory applicability with accountable owners.

1. [R1 OWASP Web Top 10:2025](https://top10.owasp.org/2025/0x00_2025-Introduction/)
2. [R2 OWASP API Security Project (2023 edition)](https://owasp.org/projects/api-security-project/)
3. [R3 Microsoft identity platform authorization code flow](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-auth-code-flow)
4. [R4 JWT bearer authentication in ASP.NET Core 10](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
5. [R5 ASP.NET Core Data Protection overview](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction?view=aspnetcore-10.0)
6. [R6 Data Protection key storage providers](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/implementation/key-storage-providers?view=aspnetcore-10.0)
7. [R7 SQL Server security best practices](https://learn.microsoft.com/en-us/sql/relational-databases/security/sql-server-security-best-practices)
8. [R8 Transparent Data Encryption](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/transparent-data-encryption)
9. [R9 SQL Server Ledger overview](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview)
10. [Microsoft identity platform app types](https://learn.microsoft.com/en-us/entra/identity-platform/v2-app-types)
11. [MSAL authentication flows](https://learn.microsoft.com/en-us/entra/msal/msal-authentication-flows)
12. [Microsoft identity platform access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens)
13. [Microsoft identity platform refresh tokens](https://learn.microsoft.com/en-us/entra/identity-platform/refresh-tokens)
14. [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview)
15. [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation)
16. [Passwordless authentication](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-passwordless)
17. [Conditional Access authentication strengths](https://learn.microsoft.com/en-us/entra/identity/authentication/concept-authentication-strengths)
18. [ASP.NET Core Identity introduction](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/identity?view=aspnetcore-10.0)
19. [ASP.NET Core policy authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/policies?view=aspnetcore-10.0)
20. [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
21. [Claims authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/claims?view=aspnetcore-10.0)
22. [Role authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/roles?view=aspnetcore-10.0)
23. [Antiforgery](https://learn.microsoft.com/en-us/aspnet/core/security/anti-request-forgery?view=aspnetcore-10.0)
24. [CORS](https://learn.microsoft.com/en-us/aspnet/core/security/cors?view=aspnetcore-10.0)
25. [Prevent XSS](https://learn.microsoft.com/en-us/aspnet/core/security/cross-site-scripting?view=aspnetcore-10.0)
26. [Certificate authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/certauth?view=aspnetcore-10.0)
27. [HTTPS enforcement](https://learn.microsoft.com/en-us/aspnet/core/security/enforcing-ssl?view=aspnetcore-10.0)
28. [Rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
29. [Key Vault overview](https://learn.microsoft.com/en-us/azure/key-vault/general/overview)
30. [Key Vault RBAC](https://learn.microsoft.com/en-us/azure/key-vault/general/rbac-guide)
31. [Azure Identity credential chains](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains)
32. [Data Protection configuration](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/configuration/overview?view=aspnetcore-10.0)
33. [EF Core global query filters](https://learn.microsoft.com/en-us/ef/core/querying/filters)
34. [EF Core SQL queries](https://learn.microsoft.com/en-us/ef/core/querying/sql-queries)
35. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
36. [SQL Server row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security)
37. [Always Encrypted](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/always-encrypted-database-engine)
38. [SQL Server Audit](https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine)
39. [Zero Trust](https://learn.microsoft.com/en-us/security/zero-trust/)
40. [Microsoft Security Development Lifecycle](https://www.microsoft.com/en-us/securityengineering/sdl/)
41. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
42. [Redis ACL](https://redis.io/docs/latest/operate/oss_and_stack/management/security/acl/)
43. [Redis TLS](https://redis.io/docs/latest/operate/oss_and_stack/management/security/encryption/)
44. [OAuth 2.0 Security Best Current Practice RFC 9700](https://www.rfc-editor.org/rfc/rfc9700)
45. [PKCE RFC 7636](https://www.rfc-editor.org/rfc/rfc7636)
46. [Microsoft secure design](https://learn.microsoft.com/en-us/azure/security/develop/secure-design)
47. [Microsoft Threat Modeling Tool](https://learn.microsoft.com/en-us/azure/security/develop/threat-modeling-tool-getting-started)
48. [Microsoft security review checklist](https://learn.microsoft.com/en-us/azure/well-architected/security/checklist)
49. [Microsoft threat modeling architecture](https://learn.microsoft.com/en-us/azure/well-architected/security/threat-model)
50. [NIST SP 800-207 Zero Trust](https://doi.org/10.6028/NIST.SP.800-207)
51. [NIST SP 800-30 Rev 1 risk assessments](https://csrc.nist.gov/pubs/sp/800/30/r1/final)
52. [NIST CSF](https://www.nist.gov/cyberframework)
53. [NIST SSDF](https://csrc.nist.gov/pubs/sp/800/218/final)
54. [CISA Secure by Design](https://www.cisa.gov/securebydesign)
55. [OWASP threat modeling project](https://owasp.org/www-project-threat-modeling/)
56. [OWASP threat modeling cheat sheet](https://cheatsheetseries.owasp.org/cheatsheets/Threat_Modeling_Cheat_Sheet.html)
57. [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
58. [MITRE ATT&CK](https://attack.mitre.org/)
59. [MITRE Valid Accounts](https://attack.mitre.org/techniques/T1078/)
60. [MITRE Account Manipulation](https://attack.mitre.org/techniques/T1098/)
61. [MITRE Data Encrypted for Impact](https://attack.mitre.org/techniques/T1486/)
62. [FIRST CVSS](https://www.first.org/cvss/)
63. [FIRST EPSS](https://www.first.org/epss/)
64. [LINDDUN](https://linddun.org/)
65. [Service Bus Entra authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/authenticate-application)
66. [Kafka security](https://kafka.apache.org/documentation/#security)
67. [YARP authentication and authorization](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/authn-authz)
68. [OpenTelemetry sensitive data](https://opentelemetry.io/docs/security/handling-sensitive-data/)
69. [Azure immutable blob storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview)
70. [SLSA provenance](https://slsa.dev/)
71. [OWASP logging cheat sheet](https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html)

**Verification status:** Structural review only. No compiled or executed .NET, SQL, Redis, broker, identity tenant, security scanner, Mermaid rendering or benchmark results. Inherited API and SQL examples require environment configuration; SQL lab checker scope is tenant-wide, API maps a single approved directory to business tenant 1, database trusts the application-mapped actor, and lab failure injection must be removed for production. Separate read-side EF example is not an integrated database authorization boundary. Distributed risk evidence predicate, broker adapters and recovery controls are extensions, not deployed enforcement. Full rail, ledger accounting, identity mapping and audit custody are production work.
