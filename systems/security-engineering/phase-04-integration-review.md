# Phase 04 — Enterprise Security Engineering Integration Review & Capstone

**Deliverable:** phase-level consolidation, not Guide 16. **Baseline:** 13 December 2026. **Status:** authored integration design; static corpus audit completed; execution, independent assurance and production approval pending.

## 01 — Core principles and mental models

### 1.1 Executive decision and evidence boundaries

The roadmap specifies a defense-in-depth banking security baseline following Phase 02 and building on the ledger, modular API and distributed payment processing established across Phases 01–03. The 15 guides exist. All 180 numbered top-level sections are present. Guide 15 was renamed from Enterprise Security Reference Architecture to Security Governance, Compliance & Continuous Assurance; its integration blueprint partially addresses the original scope. This review closes the *design documentation* gap, not the implementation or assurance gap.

| Evidence label | Meaning | Current phase |
|---|---|---|
| V-DOC | Observed directly in retrieved source Markdown or computed from it | Available |
| V-REF | Official source located and relevant limited claim checked | Selected references only |
| P | Proposed target, design, threshold or mapping | Capstone below |
| U | Not established by available evidence | Runtime, legal applicability, operational effectiveness |
| E | Executed test with immutable result, environment and artifact identity | None produced here |
| A | Independent accountable approval | None produced here |

Do not combine labels: a valid reference is not a passing control. A source code fragment is not a deployed application. A passing unit test is not a regulatory opinion. Treat every proposed control as unverified until evidence demonstrates scope, freshness, version and outcome.

### 1.2 Source inventory and repeatable review method (V-DOC)

All 16 input files were retrieved from the user's Library, without altering originals. The script inspected numbered headings, fence delimiters, fenced block languages, Markdown relative `.md` link targets, exact duplicate blocks longer than 200 characters, ADR text and stated limitations. Counts are whitespace-token counts, not linguistic word counts. URL counts are distinct strings per guide, not distinct reachable references. SHA-256 prefixes identify this review snapshot; full digests below. Anchor correctness, Markdown rendering, semantic duplication, all individual reference claims and code compilation were not established.

| Guide | Source | Lines | Words | Sections | Fenced blocks | Mermaid | URL strings | Relative links | SHA-256 prefix |
|---|---|---:|---:|---:|---:|---:|---:|---:|---|


| 01 | [security-architecture-threat-modeling-decision-guide](guide-01-architecture-and-threat-modeling.md) | 1,366 | 14,076 | 12 | 22 | 8 | 74 | 7 | `5b092c30b00338c4` |


| 02 | [security-identity-authentication-decision-guide](guide-02-identity-and-authentication.md) | 955 | 10,624 | 12 | 21 | 8 | 64 | 8 | `0ea09996182f2e9a` |


| 03 | [security-authorization-access-control-decision-guide](guide-03-authorization-and-access-control.md) | 1,248 | 12,203 | 12 | 23 | 6 | 59 | 9 | `31309ebb1224c826` |


| 04 | [security-oauth2-openid-connect-decision-guide](guide-04-oauth2-and-openid-connect.md) | 1,463 | 15,106 | 12 | 27 | 10 | 76 | 9 | `2800afbe4e003b78` |


| 05 | [security-api-web-application-security-decision-guide](guide-05-api-and-web-application-security.md) | 1,688 | 15,257 | 12 | 29 | 8 | 72 | 11 | `a233af7a89f6a892` |


| 06 | [security-cryptography-key-management-decision-guide](guide-06-cryptography-and-key-management.md) | 1,273 | 13,099 | 12 | 24 | 9 | 64 | 10 | `d17d5c0967def01f` |


| 07 | [security-secrets-workload-identity-decision-guide](guide-07-secrets-and-workload-identity.md) | 1,303 | 12,740 | 12 | 26 | 8 | 65 | 8 | `61ffbcfdefd34e05` |


| 08 | [security-database-data-security-decision-guide](guide-08-database-and-data-security.md) | 1,685 | 13,792 | 12 | 41 | 8 | 51 | 13 | `b6c011e496f281e7` |


| 09 | [security-zero-trust-network-security-decision-guide](guide-09-zero-trust-and-network-security.md) | 1,665 | 15,731 | 12 | 25 | 7 | 68 | 21 | `e48bc6ba841e2dcd` |


| 10 | [security-secure-software-supply-chain-decision-guide](guide-10-secure-software-supply-chain.md) | 1,646 | 14,662 | 12 | 28 | 6 | 57 | 18 | `94906f522f92f74b` |


| 11 | [security-cloud-container-security-decision-guide](guide-11-cloud-and-container-security.md) | 1,657 | 14,947 | 12 | 28 | 6 | 72 | 13 | `463046cce0d5f0c8` |


| 12 | [security-privacy-data-governance-decision-guide](guide-12-privacy-and-data-governance.md) | 915 | 11,146 | 12 | 12 | 6 | 42 | 15 | `2541368fe24b75da` |


| 13 | [security-monitoring-incident-response-decision-guide](guide-13-monitoring-and-incident-response.md) | 1,706 | 16,989 | 12 | 29 | 8 | 63 | 17 | `b5c1891cfeb62178` |


| 14 | [security-testing-assurance-decision-guide](guide-14-testing-and-assurance.md) | 1,297 | 13,403 | 12 | 24 | 8 | 52 | 0 | `aaadfa4a87c89755` |


| 15 | [security-governance-compliance-decision-guide](guide-15-governance-and-compliance.md) | 1,264 | 13,746 | 12 | 28 | 10 | 36 | 0 | `97b6b214e6990768` |


| Total | 15 guides | 21,131 | 207,521 | 180 | 387 | 116 | 915 | 159 | — |

Roadmap: [enterprise-engineering-master-roadmap.md](../../roadmaps/enterprise-engineering/README.md), SHA-256 `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`. Its status table predates these authored guides and should be updated in a separate change, without marking execution complete.

### 1.3 Full structural audit against the 12-section standard

Legend: H = numbered heading present; it does not assert content quality or test success. All heading sequences are 01–12 and all fence delimiter counts are even. Manual spot review of ADR sections confirms each is present and proposed, not an approved institutional decision.

| Guide | Principles | Architecture | Matrices | Decisions | Implementation | Scenarios | Operations | Anti-patterns | Tests | Readiness | ADR | References |
|---|---|---|---|---|---|---|---|---|---|---|---|---|


| 01 | H | H | H | H | H | H | H | H | H | H | H | H |


| 02 | H | H | H | H | H | H | H | H | H | H | H | H |


| 03 | H | H | H | H | H | H | H | H | H | H | H | H |


| 04 | H | H | H | H | H | H | H | H | H | H | H | H |


| 05 | H | H | H | H | H | H | H | H | H | H | H | H |


| 06 | H | H | H | H | H | H | H | H | H | H | H | H |


| 07 | H | H | H | H | H | H | H | H | H | H | H | H |


| 08 | H | H | H | H | H | H | H | H | H | H | H | H |


| 09 | H | H | H | H | H | H | H | H | H | H | H | H |


| 10 | H | H | H | H | H | H | H | H | H | H | H | H |


| 11 | H | H | H | H | H | H | H | H | H | H | H | H |


| 12 | H | H | H | H | H | H | H | H | H | H | H | H |


| 13 | H | H | H | H | H | H | H | H | H | H | H | H |


| 14 | H | H | H | H | H | H | H | H | H | H | H | H |


| 15 | H | H | H | H | H | H | H | H | H | H | H | H |


### 1.4 Coverage and cross-guide dependency matrix

The following is an editorial synthesis of source scope and ADRs; dependencies are recommended build-order constraints rather than an assertion that every link appears in the source. Every guide has a capstone deliverable and a measurable exit test.

| Guide | Scope observed | Depends on | Capstone deliverable | Exit evidence (P) |
|---|---|---|---|---|


| 01 | Threat modeling | 01–03 phases | DFD, assets, abuse cases | All critical flows mapped to controls |


| 02 | Identity & authentication | 01 | Issuer/actor directory, MFA policy | Revoked/invalid actor denied |


| 03 | Authorization | 01,02 | Tenant entitlement and transaction guard | Cross-tenant and self-approval denied |


| 04 | OAuth/OIDC | 02,03 | BFF and API token profiles | Wrong issuer/audience/token type denied |


| 05 | API/web | 03,04 | Strict DTO, limits, egress and callback policy | Negative contract tests |


| 06 | Cryptography | 01,05 | Versioned envelope and key custody | Old data decrypts after rotation |


| 07 | Secrets/workload identity | 04,06 | Scoped per-workload credentials | Wrong principal denied at target |


| 08 | Database/data security | 03,06,07 | Procedure-only ledger writes and scoped reads | Direct DML denied, restore reconciled |


| 09 | Zero Trust/network | 07,08 | Private endpoints and allowed paths | Denied path matrix verified |


| 10 | Supply chain | 05,07,09 | Signed digest, SBOM and provenance | Tampered artifact denied |


| 11 | Cloud/container | 07,09,10 | ACA API and AKS worker deployment | Restricted admission and identity tests |


| 12 | Privacy/data governance | 06,08,11 | Purpose, retention and per-sink receipts | Restore honors deletion/hold journal |


| 13 | Monitoring/IR | 01–12 | Protected audit and detection-as-code | Synthetic incident tabletop |


| 14 | Testing/assurance | 01–13 | Traceable security regression pipeline | Mandatory invariant tests pass |


| 15 | Governance/reference architecture | 01–14 | Risk/control/evidence catalog | Independent release decision |


### 1.5 Decision philosophy

Resource authority is local to the durable financial transaction. A gateway validates transport and tokens, never owns account entitlement. A policy decision service distributes versioned policy, never replaces transaction guards. SQL is the financial authority; Redis, read models, dashboards and Service Bus carry derived state or obligations. Security events and ledger facts have different retention and assurance contracts. Independent reconciliation compares expected instructions and external settlement to committed journals, not the same projection against itself.

## 02 — Architecture and internal mechanisms

### 2.1 Enterprise reference architecture (P)

Synthetic Singapore banking payments cell; no real customer data, payment rails or credentials. Use ACA for the stateless API/BFF; use AKS only for independently scaled reconciliation and asynchronous worker laboratories requiring policy/admission control. Use SQL Server 2022 compatibility 160 as inherited local baseline; evaluate Azure SQL Managed Instance or SQL Server on Azure VM for cloud deployment, subject to feature and identity compatibility. Do not silently substitute Azure SQL Database for instance-level features. Redis is a disposable tenant-scoped read cache. Service Bus Premium is a proposed production-like tier, not a mandatory lab purchase.

```mermaid
flowchart LR
  U[Customer browser] --> W[WAF and APIM]
  U --> I[Entra External ID or approved CIAM]
  O[Bank operators] --> E[Entra workforce identity]
  O --> W
  subgraph CELL[Private banking cell]
    W --> API[ACA BFF and payment API]
    API --> DB[(SQL Server financial authority)]
    API --> R[(Redis derived cache)]
    DB --> REL[Outbox relay in AKS]
    REL --> SB[Azure Service Bus]
    SB --> WK[AKS settlement simulator]
    WK --> DB
    REC[Independent reconciliation] --> DB
    API --> KV[Key Vault]
    WK --> KV
  end
  CI[GitHub Actions federated release] --> REG[ACR signed artifacts]
  REG --> API
  REG --> WK
  POL[Azure Policy and admission] --> CELL
  API --> OT[OTel collector]
  WK --> OT
  OT --> MON[Azure Monitor and Sentinel]
  DB --> AUD[Protected audit custody]
  DEF[Defender for Cloud] --> MON
  REC --> AUD
```

### 2.2 Trust boundary and identity map

```mermaid
flowchart TD
  subgraph Public[Untrusted internet]
    B[Browser or approved partner]
  end
  subgraph Edge[Ingress trust boundary]
    G[APIM and rate limits]
  end
  subgraph Runtime[Application trust boundary]
    P[Payment API identity]
    S[Settlement identity]
    L[Relay identity]
  end
  subgraph Data[Resource authority boundary]
    D[(Financial SQL)]
    K[Key Vault]
    M[Service Bus]
  end
  subgraph Independent[Independent control boundary]
    A[Audit evidence]
    Q[Reconciler and recovery controller]
  end
  B --> G --> P --> D
  P --> K
  L --> D
  L --> M --> S --> D
  D --> A
  Q --> D
  Q --> A
```

| Principal | Allowed | Explicitly denied |
|---|---|---|
| Customer | Own tenant accounts, submit permitted instruction | Approve own payment, read other tenant |
| Maker | Create instruction within delegated accounts | Checker action on own instruction |
| Checker | Independently approve exact revision and amount within limits | Modify immutable intent, self-approve |
| ACA API | Execute named payment procedures, approved projections, required key use | Direct ledger DML, broker administration, vault administration |
| AKS relay | Lease outbox and send specified topic | Post ledger, receive unrelated queues |
| AKS simulator | Receive dedicated subscription, execute inbox procedure | Arbitrary ledger writes, manage topic |
| Reconciler | Read protected expected and actual records, raise discrepancies | Repair money automatically, change audit history |
| CI deployer | Promote approved digest to specific environment | Key plaintext, customer data, payment approval |
| SOC responder | Read alerts and execute bounded approved containment | Unilateral payment recovery or audit deletion |
| Recovery controller | Verify fencing and approve tested recovery | Concurrent write ownership |

### 2.3 Payment sequence and data flow

```mermaid
sequenceDiagram
  participant M as Maker
  participant C as Checker
  participant A as Payment API
  participant D as SQL authority
  participant R as Relay
  participant B as Service Bus
  participant S as Settlement worker
  M->>A: Submit immutable intent + idempotency key
  A->>D: Validate mapped actor and insert pending intent
  D-->>A: Payment ID and revision
  C->>A: Approve exact revision + step-up proof
  A->>D: Lock current grants, epoch, intent and accounts
  D->>D: Commit balanced journal, approval, audit and outbox
  D-->>A: Committed result
  R->>D: Lease outbox
  R->>B: Send stable MessageId
  B-->>R: Accepted
  R->>D: Mark dispatched using lease token
  B->>S: Deliver event
  S->>D: Transactional inbox and settlement update
  S->>B: Complete only after commit
```

```mermaid
flowchart LR
  P[Personal profile store] -->|Minimal actor reference| T[Payment intent]
  T --> J[Append-only journal]
  J --> O[Outbox with opaque references]
  O --> B[Broker]
  B --> S[Settlement evidence]
  T --> A[Audit record]
  J --> A
  S --> R[Independent reconciliation]
  J --> R
  P --> L[Privacy lifecycle journal]
  L --> X[Per-sink deletion receipts]
  X --> A
```

### 2.4 State model and invariant ownership

```mermaid
stateDiagram-v2
  [*] --> Pending
  Pending --> Rejected
  Pending --> Posted: independent approval and SQL commit
  Posted --> SettlementPending
  SettlementPending --> Settled: verified external outcome
  SettlementPending --> Investigation: ambiguous outcome
  Investigation --> Settled: independent confirmation
  Investigation --> ReversalPending: separately authorized
  ReversalPending --> Reversed: new balancing journal
```

Separate instruction status from settlement status in persistence; the diagram is a workflow view. Never change posted entries to simulate reversal. Use an additional balanced journal linked to original. Immutable intent includes tenant, source, destination, currency, minor-unit amount, revision and canonical hash. A checker approves this exact tuple. Any edit creates a new revision invalidating prior approval/proof. The authoritative database verifies account ownership, currency, sufficient funds, actor entitlement, amount limit, current risk policy, freeze and write epoch within the same serializable transaction or equivalent locking protocol. Recovery uses a separately governed fencing mechanism; a stored epoch in a restored database alone cannot prove global exclusive ownership.

## 03 — Capability comparison matrices

### 3.1 Cross-reference and duplication audit (V-DOC)

159 Markdown relative `.md` links were extracted across all guides. Of these, 88 resolve within the 16-file review snapshot; the remaining 71 point to 16 other filenames, all present in the Library listing. This is filename-level resolution, not validation of anchors or target content. Guides 14 and 15 contain no links matching the relative Markdown link extraction pattern: add explicit dependencies and backlinks. Guide 01 also has no forward relative links to the other reviewed guides; add phase index backlink. No missing `security-*` link targets were observed. The complete external-to-snapshot inventory follows.

| Target outside snapshot | Occurrences | Status |
|---|---:|---|


| `distributed-enterprise-reference-architecture-decision-guide.md` | 16 | Library filename exists; contents/anchors not reviewed |


| `distributed-multi-region-architecture-disaster-recovery-decision-guide.md` | 13 | Library filename exists; contents/anchors not reviewed |


| `backend-enterprise-reference-architecture-decision-guide.md` | 6 | Library filename exists; contents/anchors not reviewed |


| `sql-server-database-security-access-control-decision-guide.md` | 6 | Library filename exists; contents/anchors not reviewed |


| `backend-application-security-decision-guide.md` | 5 | Library filename exists; contents/anchors not reviewed |


| `distributed-idempotency-deduplication-retry-decision-guide.md` | 5 | Library filename exists; contents/anchors not reviewed |


| `sql-server-enterprise-database-architecture-decision-guide.md` | 4 | Library filename exists; contents/anchors not reviewed |


| `distributed-workflow-orchestration-state-machines-decision-guide.md` | 4 | Library filename exists; contents/anchors not reviewed |


| `distributed-observability-troubleshooting-decision-guide.md` | 3 | Library filename exists; contents/anchors not reviewed |


| `backend-api-design-architecture-decision-guide.md` | 2 | Library filename exists; contents/anchors not reviewed |


| `sql-server-database-devops-schema-evolution-decision-guide.md` | 2 | Library filename exists; contents/anchors not reviewed |


| `distributed-rate-limiting-backpressure-flow-control-decision-guide.md` | 1 | Library filename exists; contents/anchors not reviewed |


| `distributed-service-discovery-load-balancing-api-gateway-decision-guide.md` | 1 | Library filename exists; contents/anchors not reviewed |


| `distributed-resilience-fault-tolerance-decision-guide.md` | 1 | Library filename exists; contents/anchors not reviewed |


| `distributed-messaging-event-driven-architecture-decision-guide.md` | 1 | Library filename exists; contents/anchors not reviewed |


| `sql-server-database-observability-troubleshooting-decision-guide.md` | 1 | Library filename exists; contents/anchors not reviewed |


### 3.2 Exact duplicated implementation blocks (V-DOC)

Normalized only leading/trailing whitespace; compare SHA-256 of fenced content, excluding Mermaid, plain text and blocks <=200 chars. These are reuse candidates, not automatically defects. Multiple independently edited examples create regression risk; move canonical SQL, identity contracts and API code to one versioned repository, keep excerpts linked to a commit.

| Language | Guides containing same block | Characters per block | SHA-256 prefix |


| csharp | 01, 03, 08 | 1319 | `c90900907e215eee` |


| csharp | 03, 08 | 5941 | `2ff71433c517781a` |


| sql | 03, 08 | 990 | `8fd80e0a130c7070` |


| sql | 04, 05 | 1538 | `11809dac77a0c11c` |


| csharp | 05, 09, 10, 11, 13 | 9195 | `cb3495c9b543c761` |


| csharp | 05, 09, 10, 11, 13 | 1125 | `b8298b31e3da74f9` |


| csharp | 05, 09 | 837 | `c132e446540df219` |


| csharp | 07, 09, 11 | 1195 | `178ce30ed57be836` |


| csharp | 07, 09, 11 | 556 | `78900763ad7c058a` |


| csharp | 07, 09, 11 | 364 | `61da057a4ccb7e96` |


| bicep | 10, 11 | 299 | `efbdba048c613d77` |


In particular the 9,195-character C# block shared across 05, 09, 10, 11 and 13 should become a single maintained fixture. Exact duplicate detection does not establish whether near-duplicate SQL versions disagree. Run an AST-aware comparison after extracting each complete project; compare normalized schema metadata, procedure signatures, package manifests, token policies and test assertions. Do not merge distinct privacy, financial and governance lab databases by concatenation.

### 3.3 Terminology normalization (P)

| Existing concepts | Canonical meaning | Enforcement |
|---|---|---|
| Tenant, directory, organization | BusinessTenantId distinct from issuer directory ID | Explicit validated mapping |
| Actor, subject, user | Stable internal ActorId from verified issuer + subject; not email | Current entitlement lookup |
| Payment, transfer, instruction | PaymentId stable across retries | Unique tenant/payment key |
| Operation ID, request ID | Client idempotency key scoped to tenant, actor, command type | Hash mismatch conflict |
| Correlation ID, trace ID | Diagnostic identifiers only | No authorization or dedup use |
| Event ID, message ID | Durable outbox EventId reused on retry | Consumer inbox uniqueness |
| Revision, version | Immutable intent revision; policy and schema versions separate | Approval binds intent revision |
| Epoch, lease | Epoch fences writer ownership; lease claims relay work | CAS and independent fencing |
| Audit, telemetry | Audit mandatory evidence; telemetry best-effort diagnosis | Separate storage/access |
| Control, test, evidence | Requirement, verification method, immutable execution outcome | Stable distinct IDs |
| Exception, acceptance | Time-bound waiver vs accountable residual risk decision | Cannot bypass hard invariants |
| RPO, RTO | Maximum tolerable loss vs restoration duration | Exercise and reconcile |

### 3.4 Technology selection matrix (P)

| Decision | Selected | Alternatives | Why / limit |
|---|---|---|---|
| Hosting | ACA API, AKS workers only for lab/justified control | All ACA; all AKS | Avoid duplicate platform operations in production unless measured need |
| Financial authority | SQL procedures + EF Core reads | ORM-only writes; event sourcing | Local ACID and independently governed grants |
| Cache | Redis derived | SQL only | Use only if measured benefit and safe fallback |
| Broker | Service Bus | RabbitMQ | Azure identity and durable messaging; no exactly-once guarantee |
| IaC | Bicep | Terraform | Azure-native for this project; choose one source of truth |
| Delivery | GitHub Actions OIDC | Azure DevOps federation | No persistent cloud secrets; pin actions by reviewed commit |
| Identity | Entra workforce + approved External ID | Other CIAM | Separate token profiles; verify tenant/product support |
| Audit | SQL atomic evidence + independent immutable export | SIEM alone | Preserve evidence even when telemetry unavailable |
| Policy | Azure Policy + Kubernetes admission + local transaction guard | Central synchronous PDP alone | Different enforcement layers |

## 04 — Decision trees and selection criteria

### 4.1 Release and exception decision

```mermaid
flowchart TD
  C[Change proposed] --> I{Hard financial or isolation invariant affected?}
  I -->|Yes| T[Mandatory real integration tests]
  I -->|No| R[Risk-based test selection]
  T --> E{Fresh passing evidence?}
  R --> E
  E -->|No| B[Block promotion]
  E -->|Yes| V{Residual risk within appetite?}
  V -->|No| X[Remediate or formal review]
  V -->|Yes| A[Independent approval and digest promotion]
  X --> B
```

Exception path may accept a lower-risk compensating control with expiry and owner. It cannot waive tenant separation, balanced posting, authorization or independent recovery fencing. Risk appetite is board-approved qualitative/quantitative direction, tolerance is measurable deviation limit, residual risk is remaining exposure after controls. Never use a scanner severity alone as acceptance authority.

### 4.2 Findings, architectural gaps and technical debt

These findings distinguish observed limitations from proposed improvements. They are not accusations of exploitable defects in deployed systems; none was deployed or tested here.

| ID | Evidence / status | Finding and consequence | Priority | Owner | Closure |
|---|---|---|---|---|---|
| D01 | V-DOC roadmap vs Guide 15 title | Original reference architecture renamed; phase design must consolidate scope | P1 | Architect | Approve this integration baseline and roadmap change |
| D02 | V-DOC guides 01,03,04 limitations | Fixture identity/tenant mappings, step-up not fully integrated | P0 | Identity | Real issuer and current-grant revocation tests |
| D03 | V-DOC Guide 02 limitation | Identity lab not actual posting | P0 | Payments | Unified end-to-end approval and posting test |
| D04 | V-DOC Guide 08 limitation | SQL Ledger example separate from financial transaction | P0 | DBA | Atomically required audit and journal; independent digest export |
| D05 | V-DOC Guide 06 limitation | Key activation, recovery and actual HSM incomplete | P1 | Crypto | Rotation and historical restore drill |
| D06 | V-DOC Guide 11 limitation | Diagnostic container and partial manifests not deployable banking system | P1 | Platform | Bicep deployment plus actual workload tests |
| D07 | V-DOC Guide 12 limitation | Privacy sink receipts, restore replay and legal rules not integrated | P0 | Privacy | Quarantined restore and independent receipt tests |
| D08 | V-DOC exact block reuse | Multiple copies of core API and SQL risk drift | P1 | Engineering | Single buildable repo and reviewed excerpts |
| D09 | V-DOC guide validation notes | No compiled or executed evidence supplied; no empirical benchmarks | P0 | QA | CI evidence for same immutable artifact |
| D10 | V-DOC link extraction | 14/15 lack explicit Markdown dependency links | P2 | Docs | Backlinks and anchor CI |
| D11 | P integration concern | SQL Server local versus cloud database capabilities can diverge | P1 | DBA/platform | Feature matrix and actual target integration |
| D12 | P integration concern | ACA + AKS increases cost, identity and network surface | P2 | Platform | Measured hosting decision; simplify if possible |
| D13 | P integration concern | Central logging or policy outage could impair payments | P0 | SOC/payments | Fail-safe outage tests and mandatory audit path |
| D14 | U | Legal scope, control ownership and current notices not signed off | P0 | Compliance | Entity-specific obligations register |
| D15 | U | Provider compatibility, Mermaid rendering, source code correctness not proved | P1 | QA/docs | Pinned toolchain, render and compile report |
| D16 | P integration concern | Cross-region fencing and external settlement ambiguity | P0 | Recovery | Exclusive ownership drill, independent expected manifest |

P0 means blocks capstone acceptance, P1 blocks affected deployment until resolved, P2 planned improvement. No invented remediation dates or named institutional owners; role owners must be assigned by the team.

### 4.3 Implementation milestones and dependencies

| Milestone | Deliverable | Entry | Exit |
|---|---|---|---|
| M0 | Evidence repository and approved threat model | Source snapshot | Catalog IDs and roles assigned |
| M1 | Local SQL and API authority | M0 | Negative/positive real SQL tests, no direct DML |
| M2 | Real identity, crypto, privacy | M1 | Sandbox issuer, key rotation, lifecycle evidence |
| M3 | Messaging, cache, recovery | M1 | Duplicate, crash, ambiguous commit and restore tests |
| M4 | Private Azure deployment and supply chain | M2/M3 | Federated deployment, private endpoints, digest gates |
| M5 | SOC and assurance | M4 | Synthetic incident, test coverage, independent reconciliation |
| M6 | Independent review | M5 | All hard gates pass, residual risk approved |

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository design and execution contract

This is a design and illustrative source workbook, not a generated runnable repository. The source snippets below require implementation, package restore, migrations, real identity configuration and security review. Use .NET 10 SDK, C# 14, EF Core 10 and matching ASP.NET Core packages; exact patch versions must be pinned after supported-version verification. SQL Server 2022 container for isolated local tests; never use EF InMemory for locking or authorization proof.

```text
bank-security-capstone/
  global.json
  Directory.Build.props
  Directory.Packages.props
  src/Bank.Api/             # BFF/API, authentication, resource policies
  src/Bank.Domain/          # canonical intent, money, state transitions
  src/Bank.Persistence/     # EF Core projections, procedure adapters
  src/Bank.Relay/           # outbox dispatch, lease CAS
  src/Bank.Settlement/      # synthetic settlement and transactional inbox
  src/Bank.Reconciliation/  # independent read-only verification
  src/Bank.Privacy/         # purpose, hold and per-sink workflows
  src/Bank.Evidence/        # manifests and immutable export
  db/migrations/           # authoritative SQL and permissions
  infra/bicep/              # modules and environment params
  infra/k8s/                # worker manifests and policy tests
  security/threats/         # DFD, threat catalog, attack assumptions
  security/controls/        # canonical mappings and risk register
  security/detections/      # detection KQL and fixtures
  tests/Unit/
  tests/Integration/        # xUnit + Testcontainers
  tests/Security/           # API negatives, real issuer, access controls
  tests/Recovery/           # duplicate, faults and reconciliation
  tests/Architecture/
  tests/Load/
  .github/workflows/
  evidence/                 # manifests only; immutable store for results
  docs/adr/
```

### 5.2 Proposed SQL Server schema: authority and isolation

Use integer minor units and supported currency scale; only SGD in lab, no FX. Production requires explicit currency metadata, overflow testing, fees, suspense, limits, settlement and accounting policy. A composite tenant FK is required on each tenant-scoped relationship. The following DDL is illustrative and incomplete; SQL compilation not performed. SQL `CHECK` cannot enforce a multi-row balanced journal: only the reviewed posting procedure and denied direct DML enforce it. SQL Ledger may supplement tamper evidence, not replace access control or independent custody.

```sql
CREATE SCHEMA bank AUTHORIZATION dbo;
GO
CREATE TABLE bank.Tenant(
 TenantId uniqueidentifier NOT NULL PRIMARY KEY,
 WriteEpoch bigint NOT NULL CHECK (WriteEpoch > 0), Frozen bit NOT NULL
);
CREATE TABLE bank.Actor(
 TenantId uniqueidentifier NOT NULL REFERENCES bank.Tenant(TenantId),
 ActorId uniqueidentifier NOT NULL, Issuer nvarchar(200) NOT NULL,
 SubjectId nvarchar(200) NOT NULL, Enabled bit NOT NULL,
 PRIMARY KEY(TenantId,ActorId), UNIQUE(TenantId,Issuer,SubjectId)
);
CREATE TABLE bank.Account(
 TenantId uniqueidentifier NOT NULL REFERENCES bank.Tenant(TenantId),
 AccountId uniqueidentifier NOT NULL, Currency char(3) NOT NULL,
 AvailableMinor bigint NOT NULL CHECK(AvailableMinor>=0),
 PRIMARY KEY(TenantId,AccountId)
);
CREATE TABLE bank.Entitlement(
 TenantId uniqueidentifier NOT NULL, ActorId uniqueidentifier NOT NULL,
 AccountId uniqueidentifier NOT NULL, CanMake bit NOT NULL, CanCheck bit NOT NULL,
 LimitMinor bigint NOT NULL CHECK(LimitMinor>=0), Version bigint NOT NULL,
 PRIMARY KEY(TenantId,ActorId,AccountId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES bank.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES bank.Account(TenantId,AccountId)
);
CREATE TABLE bank.Payment(
 TenantId uniqueidentifier NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, CheckerId uniqueidentifier NULL,
 SourceId uniqueidentifier NOT NULL, DestinationId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0), Currency char(3) NOT NULL,
 Revision int NOT NULL CHECK(Revision>0), IntentHash binary(32) NOT NULL,
 State varchar(12) NOT NULL CHECK(State IN ('Pending','Rejected','Posted')),
 PRIMARY KEY(TenantId,PaymentId), CHECK(SourceId<>DestinationId),
 CHECK(CheckerId IS NULL OR CheckerId<>MakerId),
 CHECK(State<>'Posted' OR CheckerId IS NOT NULL),
 FOREIGN KEY(TenantId,MakerId) REFERENCES bank.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,CheckerId) REFERENCES bank.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES bank.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES bank.Account(TenantId,AccountId)
);
CREATE TABLE bank.CommandReceipt(
 TenantId uniqueidentifier NOT NULL, ActorId uniqueidentifier NOT NULL,
 CommandType varchar(30) NOT NULL, IdempotencyKey uniqueidentifier NOT NULL,
 RequestHash binary(32) NOT NULL, PaymentId uniqueidentifier NOT NULL,
 PRIMARY KEY(TenantId,ActorId,CommandType,IdempotencyKey),
 FOREIGN KEY(TenantId,ActorId) REFERENCES bank.Actor(TenantId,ActorId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES bank.Payment(TenantId,PaymentId)
);
CREATE TABLE bank.Journal(
 TenantId uniqueidentifier NOT NULL, JournalId uniqueidentifier NOT NULL,
 PaymentId uniqueidentifier NOT NULL, Kind varchar(12) NOT NULL,
 PRIMARY KEY(TenantId,JournalId), UNIQUE(TenantId,PaymentId,Kind),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES bank.Payment(TenantId,PaymentId)
);
CREATE TABLE bank.Entry(
 TenantId uniqueidentifier NOT NULL, JournalId uniqueidentifier NOT NULL,
 LineNo smallint NOT NULL, AccountId uniqueidentifier NOT NULL,
 Currency char(3) NOT NULL, SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,JournalId,LineNo),
 FOREIGN KEY(TenantId,JournalId) REFERENCES bank.Journal(TenantId,JournalId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES bank.Account(TenantId,AccountId)
);
CREATE TABLE bank.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId uniqueidentifier NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(64) NOT NULL, CreatedUtc datetime2 NOT NULL,
 LeaseToken uniqueidentifier NULL, LeaseUntilUtc datetime2 NULL,
 DispatchedUtc datetime2 NULL,
 FOREIGN KEY(TenantId,PaymentId) REFERENCES bank.Payment(TenantId,PaymentId)
);
CREATE TABLE bank.Inbox(
 Consumer varchar(64) NOT NULL, EventId uniqueidentifier NOT NULL,
 ProcessedUtc datetime2 NOT NULL, PRIMARY KEY(Consumer,EventId)
);
CREATE TABLE bank.AuditEvent(
 AuditId uniqueidentifier NOT NULL PRIMARY KEY, TenantId uniqueidentifier NOT NULL,
 ActorId uniqueidentifier NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(64) NOT NULL, OccurredUtc datetime2 NOT NULL,
 IntentHash binary(32) NOT NULL, PolicyVersion bigint NOT NULL,
 FOREIGN KEY(TenantId,PaymentId) REFERENCES bank.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES bank.Actor(TenantId,ActorId)
);
```

Missing schema objects to implement: step-up proof consumption, policy registry/version and risk evidence, payment limits and daily exposure, reservation or settlement workflow, reversal link and multi-reversal policy, expected instruction manifest, privacy journal, current fencing grant, immutable digest manifests, roles and RLS. No claim that this DDL alone secures the platform.

### 5.3 Posting procedure contract (algorithm, not executable SQL)

```text
ApproveAndPost(mappedActor, tenant, paymentId, revision, proofId, epoch, key, requestHash):
  begin transaction; XACT_ABORT ON; use appropriate update/serializable locks
  lock idempotency key range; if receipt exists:
      if hash differs: conflict; otherwise return original outcome after authorization
  lock tenant and independently authorized current writer epoch; reject frozen or stale
  lock payment; require Pending, matching revision and intent hash
  require actor enabled, checker distinct from maker
  lock current grants and policy; validate BOTH original maker and current checker,
      account and amount scope, sanctions/risk evidence bound to revision
  atomically consume valid single-use step-up proof bound to checker and intent
  lock accounts in deterministic key order; verify tenant and currency; check funds
  subtract/add with overflow protection; append journal and two signed entries
  assert SUM(CAST(SignedMinor AS decimal(38,0))) = 0 by currency
  set Posted; insert receipt, audit and outbox in same transaction
  commit; return stable PaymentId; on error rollback; retry only safe command identity
```

Use unique constraints to settle races; transaction order must be consistent with grant changes and posting. Deadlock retries use bounded jitter and the original request identity; unknown commit means query receipt on authoritative writer before retry. A same-key replay is not a new authorization to disclose information. Never accept issuer, actor, tenant, role or proof validity from raw request headers. Deny direct table writes to application role; grant only named stored procedures, avoid broad `db_owner`, test actual SQL principal. Procedure signing/ownership chain and RLS require explicit target-specific implementation review. A pooled SQL connection must not retain another tenant's context; prefer explicitly tenant-bound procedures and independently scoped principals for sensitive reads.

### 5.4 ASP.NET Core and EF Core boundary (illustrative)

```csharp
// Program.cs fragment; package references and production issuer registration omitted.
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.IdentityModel.Tokens;
var builder = WebApplication.CreateBuilder(args);
var issuer = builder.Configuration["Auth:Issuer"]
    ?? throw new InvalidOperationException("Missing issuer");
var audience = builder.Configuration["Auth:Audience"]
    ?? throw new InvalidOperationException("Missing audience");
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(o => {
        o.Authority = issuer;
        o.Audience = audience;
        o.RequireHttpsMetadata = true;
        o.MapInboundClaims = false;
        o.TokenValidationParameters = new TokenValidationParameters {
            ValidateIssuer = true, ValidIssuer = issuer,
            ValidateAudience = true, ValidAudience = audience,
            ValidateLifetime = true, RequireExpirationTime = true,
            RequireSignedTokens = true, ValidateIssuerSigningKey = true,
            ClockSkew = TimeSpan.FromMinutes(1)
        };
    });
builder.Services.AddAuthorization(o => o.AddPolicy("PaymentDelegated", p =>
    p.RequireAuthenticatedUser().RequireAssertion(c =>
        c.User.FindFirst("scp")?.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries)
            .Contains("payments.write", StringComparer.Ordinal) == true)));
// Register validated issuer/subject mapper and SQL procedure adapter separately.
var app = builder.Build();
app.UseAuthentication(); app.UseAuthorization();
// Map endpoints only after implementing current actor mapping, resource checks,
// token profile validation, proof binding, request limits and error contracts.
app.Run();
```

A single issuer example is not a multi-issuer production policy. Configure separate schemes or validated issuer allowlists and token profiles for workforce, customer, partner and workload access. Distinguish delegated `scp` and application `roles`; reject tokens minted for another API or unsupported profile. Use provider-supported auth libraries and actual issuer integration tests; do not rely solely on a token claim name. Browser BFF uses authorization code + PKCE, secure HttpOnly cookies, anti-CSRF, session rotation and server-held tokens; distinguish this from bearer API endpoints. APIM performs independent token and rate policy but backend must validate token/identity again. Do not forward untrusted identity headers. Use EF Core `AsNoTracking` projections with explicit tenant filters, and parameterized procedure calls for writes; the database is last authority. Never expose raw DbContext or accept caller tenant as authorization proof.

### 5.5 Workload identity, messaging, cache and cryptography

```csharp
// Illustrative SDK composition, not a deployable host.
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Security.KeyVault.Keys;
// ACA: explicit managed identity; AKS: explicit WorkloadIdentityCredential.
var credential = new ManagedIdentityCredential();
await using var bus = new ServiceBusClient("sandbox.servicebus.windows.net", credential);
await using var sender = bus.CreateSender("payment-events");
var keys = new KeyClient(new Uri("https://sandbox-vault.vault.azure.net/"), credential);
// Reuse clients for host lifetime. Never send actual bank records in lab.
```

Relay contract: lease via SQL compare-and-set with expiry and random token; publish stable EventId as MessageId; mark dispatched only after confirmed send and matching lease. If send succeeded but acknowledgment lost, resend same ID. Service Bus duplicate detection is bounded by configured window, not permanent exactly-once delivery. Consumer commits inbox uniqueness and business update together, then completes message; if completion fails, redelivery observes existing inbox. Do not automatically replay ambiguous external settlement: consult provider by stable operation reference. Use dead-letter alerts, age SLO, bounded retry and manual review.

Redis key contract: `v1:tenant:{opaqueTenant}:account:{opaqueAccount}:projection:{version}`; never cache financial authority or long-lived grants. TTL jitter, bounded memory, tenant-scoped ACL/network access, encryption in transit, no PII in key or value where avoidable. On cache outage fallback to bounded SQL reads; reject overload rather than bypassing entitlement. On revocation, current SQL grant always checked for money movement.

Key rotation: versioned KEK in Key Vault; encrypt with fresh DEK and nonce using approved AEAD, bind tenant/purpose/schema as authenticated associated data, persist key version and ciphertext. Maintain write epoch and rotation state, decrypt old records until authorized migration and backup restore verified, then retire under dual control. Key Vault identity is scoped to use; separate admin, recovery and audit. Never log plaintext, tokens or DEKs. Test negative tampering, wrong AAD, expired identity and key disable in sandbox only.

### 5.6 Cloud and delivery design

Bicep modules: management group/policy assignment (separate privileged deployment), subscriptions/resource groups per environment, hub/spoke VNet, private DNS and endpoints, ACR, ACA environment, AKS private cluster, APIM suitable private connectivity SKU, SQL target, Redis, Service Bus, Key Vault, Log Analytics, Sentinel and Defender configuration. Each module emits resource IDs not credentials. Check region, SKU, quotas, supported API versions and network integration before deployment; no fabricated Bicep API versions. Separate public WAF/edge from private workloads. Restrict DNS and egress to required provider endpoints; allow identity token exchange without opening arbitrary outbound traffic. Use explicit private endpoint access tests rather than assuming routing.

```yaml
# Kubernetes worker pod specification excerpt, not a full deployment.
metadata:
  labels:
    app: settlement-worker
    azure.workload.identity/use: "true"
spec:
  serviceAccountName: settlement-worker
  securityContext:
    runAsNonRoot: true
    seccompProfile:
      type: RuntimeDefault
  containers:
    - name: worker
      image: registry.example/worker@sha256:<reviewed-digest>
      securityContext:
        allowPrivilegeEscalation: false
        readOnlyRootFilesystem: true
        capabilities:
          drop: [ALL]
      resources:
        requests: {cpu: "250m", memory: "256Mi"}
        limits: {cpu: "1", memory: "512Mi"}
```

Placeholder digest must be replaced with an actual signed digest; configure annotated service account, federated credential and supported Azure Identity package. Default-deny network policies require enforcing CNI, explicit DNS and approved endpoints. Workload identity is distinct from kubelet image-pull identity. Azure Policy can audit or deny supported resource configurations; Kubernetes admission enforces pod policies. Defender findings and Sentinel alerts supplement preventive controls, not a substitute.

GitHub Actions stages: locked restore -> compile -> unit + real SQL/Redis integration -> SAST/SCA/secret/IaC scan -> SBOM and image scan -> sign digest + provenance -> independent verify -> deploy sandbox using OIDC -> DAST (authorized only) + identity/negative/recovery tests -> independent approval -> promote same digest -> monitor and rollback compatibility. Pin actions to reviewed commit SHA; narrowly scope `id-token: write` to deployment job and repository/environment/ref subject; no untrusted PR privileged execution. Store evidence with artifact digest, source commit, environment, tool version and timestamp. No production scanning without written authorization and agreed rules of engagement.

### 5.7 xUnit and Testcontainers test design

```csharp
// Illustrative test fixture skeleton. Implement PaymentHarness against real SQL.
using Xunit;
using Testcontainers.MsSql;
public sealed class SqlFixture : IAsyncLifetime
{
    public MsSqlContainer Container { get; } = new MsSqlBuilder()
        .WithImage("mcr.microsoft.com/mssql/server:2022-latest") // replace with reviewed digest
        .Build();
    public Task InitializeAsync() => Container.StartAsync();
    public Task DisposeAsync() => Container.DisposeAsync().AsTask();
}
```

Use xUnit version compatible with fixture interface (example targets v2), pin compatible Testcontainers version, replace mutable image tag with reviewed digest, verify platform architecture; run migrations per isolated database and least-privileged principal. `WebApplicationFactory` tests may inject test issuer only in dedicated test host, never production; real sandbox Entra tests separate. Do not treat fake claims as proof of signature validation. Add concurrent barriers, fault points, and independent SQL reconciliation queries. No test has been run here.

### 5.8 Integrated laboratories and verification workbook

All labs are proposed and authorized for synthetic isolated environments. Each produces an evidence manifest; abort on non-test environment, unexpected external route, sensitive data or uncontrolled resource consumption.

| Lab | Setup / action | Expected evidence |


| L01 — Threat inventory | Map each DFD edge and privilege, classify data | Reviewed threat/control catalog |


| L02 — Identity | Configure test issuer and two users, validate login/MFA | Real issuer logs and denial cases |


| L03 — Token profiles | Exercise valid token, expired token, wrong audience and issuer | HTTP decisions and no effects |


| L04 — Tenant isolation | Seed two tenants with same logical account reference; attempt cross-tenant access | Denied and unchanged database |


| L05 — Maker-checker | Submit and independently approve revision; try self-approval | Exactly one journal; denied self approval |


| L06 — Concurrency | Race approval, freeze, revocation and balance contention | Serializable business outcomes and no overdraft |


| L07 — Idempotency | Repeat same key and change payload; simulate lost response | Stable receipt and conflict |


| L08 — Audit | Inject mandatory audit insertion failure | No partial posting |


| L09 — Outbox | Stop relay after send before mark; restart | Stable message ID and one inbox effect |


| L10 — Cache | Stop Redis, revoke grant, issue reads and payment | Bounded fallback; no stale authorization |


| L11 — Encryption | Rotate sandbox KEK and decrypt prior ciphertext; alter AAD | Successful authorized restore; tampering rejected |


| L12 — Workload identity | Deploy two distinct identities; verify allowed and denied grants | Target-side access evidence |


| L13 — Private network | Test allowed API paths and denied direct SQL ingress | Connection matrix |


| L14 — Supply chain | Build synthetic image, sign digest, test unsigned admission | Provenance and denial |


| L15 — Kubernetes | Submit compliant and deliberately noncompliant lab manifests | Admission and network results |


| L16 — Privacy | Issue deletion request with legal hold and per-sink receipts | Scoped lifecycle state; held records retained |


| L17 — SOC | Generate synthetic credential misuse events | Alert correlation and protected incident timeline |


| L18 — Incident response | Tabletop compromised worker and scoped containment | Approval, action and recovery records |


| L19 — Recovery | Restore quarantined SQL; compare independent manifests and fences | RPO/RTO and exact reconciliation |


| L20 — Load | Exercise bounded synthetic traffic, cache failure and broker backlog | Raw k6 metrics and invariant results |


| L21 — Governance | Attempt expired exception and stale evidence promotion | Release blocked |


| L22 — Capstone | Execute integrated release and independent review | Signed readiness decision and open risks |


## 06 — Enterprise banking scenarios

### 6.1 Unified threat, control and evidence catalog

Canonical IDs below are new phase-level proposals; original guide-local IDs remain unchanged. Map each local ID into this registry in a reviewed migration, not by guessing equivalence. Threat severity depends on asset, reachability and business consequence. Control evidence is not yet collected. The test ID is the required executable assertion, evidence ID denotes a planned artifact (not an actual result). Framework mappings are thematic, not clause-level certification.

| Threat ID | Threat / business impact | Control ID and enforcement | Guide | Test ID / acceptance | Evidence ID / artifact | Owner |
|---|---|---|---|---|---|---|


| TH-001 | Unmodeled trust boundary | CT-001: DFD inventory and threat review | 01 | TS-001: All sensitive flows mapped | EV-001: Reviewed model (pending) | Architecture |


| TH-002 | Credential takeover | CT-002: MFA, session policy and current actor mapping | 02 | TS-002: Revoked actor denied | EV-002: Issuer and API logs (pending) | Identity |


| TH-003 | Cross-tenant access | CT-003: Composite keys and resource authorization | 03,08 | TS-003: No unauthorized records or effects | EV-003: SQL and API tests (pending) | Payments |


| TH-004 | Self-approval | CT-004: Current transactional maker-checker | 03 | TS-004: Same actor denied | EV-004: Journal assertions (pending) | Payments |


| TH-005 | Token substitution | CT-005: Issuer/audience/lifetime/profile validation | 04 | TS-005: Wrong profile rejected | EV-005: Issuer test report (pending) | Identity |


| TH-006 | Unsafe browser action | CT-006: BFF anti-CSRF and secure session | 05 | TS-006: Cross-origin action denied | EV-006: Browser test report (pending) | AppSec |


| TH-007 | Malformed input | CT-007: Strict DTO, parameterized SQL and validation | 05 | TS-007: Invalid input has no effect | EV-007: API test results (pending) | AppSec |


| TH-008 | Untrusted outbound call | CT-008: Allowlisted destinations and egress | 05,09 | TS-008: Denied sandbox destinations | EV-008: Network evidence (pending) | Platform |


| TH-009 | Data exposure | CT-009: AEAD and versioned key custody | 06 | TS-009: Wrong AAD and unauthorized key use denied | EV-009: Crypto test report (pending) | Crypto |


| TH-010 | Key loss | CT-010: Rotation and recovery dual control | 06 | TS-010: Old backup decrypts with approved key | EV-010: Restore transcript (pending) | Crypto |


| TH-011 | Static credentials | CT-011: Separate managed/workload identities | 07 | TS-011: Wrong identity denied by target | EV-011: Resource logs (pending) | Platform |


| TH-012 | Privileged data mutation | CT-012: Procedure-only writes, scoped reads | 08 | TS-012: Direct DML denied | EV-012: SQL principal test (pending) | DBA |


| TH-013 | Network lateral movement | CT-013: Private endpoints and segmentation | 09 | TS-013: Forbidden path denied | EV-013: Connectivity matrix (pending) | Network |


| TH-014 | Artifact tampering | CT-014: Signed digest, SBOM, provenance | 10 | TS-014: Modified image rejected | EV-014: Signature verification (pending) | Supply chain |


| TH-015 | Container escape exposure | CT-015: Restricted pod security and admission | 11 | TS-015: Privileged pod denied | EV-015: Admission logs (pending) | Platform |


| TH-016 | Privacy over-retention | CT-016: Purpose and hold-aware lifecycle | 12 | TS-016: All required sink receipts or pending | EV-016: Lifecycle evidence (pending) | Privacy |


| TH-017 | Audit deletion | CT-017: Atomic audit + immutable independent export | 08,13 | TS-017: Posting rollback on audit failure | EV-017: Audit manifest (pending) | Audit owner |


| TH-018 | Detection blind spot | CT-018: Structured events and detection tests | 13 | TS-018: Synthetic event creates expected alert | EV-018: Alert timeline (pending) | SOC |


| TH-019 | Unsafe containment | CT-019: Scoped response and dual approval | 13 | TS-019: Unauthorized freeze/reopen denied | EV-019: Action audit (pending) | SOC |


| TH-020 | Undetected regression | CT-020: Risk-based CI and independent assurance | 14 | TS-020: Critical test set all passes | EV-020: Signed CI manifest (pending) | QA |


| TH-021 | Unapproved risk | CT-021: Versioned control catalog and expiry | 15 | TS-021: Stale exception blocks promotion | EV-021: Release decision (pending) | Risk |


| TH-022 | Duplicate posting | CT-022: Durable idempotency and hash binding | 03,05,08 | TS-022: One journal per approved intent | EV-022: SQL race results (pending) | Payments |


| TH-023 | Lost message | CT-023: Transactional outbox and inbox | 08,13 | TS-023: Crash/redelivery preserves obligation | EV-023: Broker and SQL evidence (pending) | Integration |


| TH-024 | Stale cache authorization | CT-024: Derived Redis only, SQL grants | 03,08 | TS-024: Revocation enforced with stale cache | EV-024: Cache fault test (pending) | Payments |


| TH-025 | Split brain | CT-025: Independent exclusive writer fencing | 09,13,15 | TS-025: Old writer denied after failover | EV-025: Recovery evidence (pending) | Recovery |


| TH-026 | Unbalanced ledger | CT-026: Atomic signed entries and procedure guards | 03,08 | TS-026: Zero sum by journal/currency | EV-026: Independent query (pending) | Financial control |


| TH-027 | Ambiguous settlement | CT-027: Stable provider reference and independent reconciliation | 13,14 | TS-027: Uncertain outcome stays pending | EV-027: Provider simulator log (pending) | Financial control |


| TH-028 | Sensitive telemetry | CT-028: Allowlisted fields and redaction | 12,13 | TS-028: No token or PII in captured telemetry | EV-028: Redaction report (pending) | SOC |


| TH-029 | Supplier compromise | CT-029: Dependency policy and vendor controls | 10,15 | TS-029: Unapproved dependency blocks build | EV-029: SBOM and review (pending) | Procurement |


| TH-030 | Unbounded resource exhaustion | CT-030: Quotas, concurrency limits and backpressure | 05,09,11 | TS-030: Overload bounded; no bypass | EV-030: Load report (pending) | SRE |


### 6.2 Risk register and treatment

Risk scale (illustrative): likelihood 1 rare to 5 frequent, impact 1 minor to 5 catastrophic. Score L × I; >=15 high; 8–14 significant; <=7 moderate/low for triage only. Residual estimates are hypotheses contingent on effective controls, not measured values. Financial correctness hard gates override numeric scores.

| Risk | Linked threats | Inherent L×I | Proposed residual L×I | Treatment | Accountable role |
|---|---|---:|---:|---|---|


| RK-001 | Unauthorized financial transfer | 002,003,004,005 | 4×5=20 | 2×5=10 | Identity + transactional authorization | Payments risk |


| RK-002 | Ledger loss/duplication | 022,023,025,026,027 | 4×5=20 | 2×5=10 | Idempotency, fencing, reconciliation | Financial control |


| RK-003 | Privacy breach | 009,012,016,028 | 4×5=20 | 2×5=10 | Encryption, purpose, redaction | Data protection |


| RK-004 | Supply chain compromise | 014,015,029 | 4×5=20 | 2×5=10 | Signed builds, admission and vendor review | Technology risk |


| RK-005 | Credential privilege abuse | 010,011,013 | 4×5=20 | 2×5=10 | Scoped identities, rotation, separation | Identity risk |


| RK-006 | Control evidence loss | 017,018,019,020,021 | 4×4=16 | 2×4=8 | Independent audit and tested response | Security risk |


| RK-007 | Service disruption | 024,030 | 4×4=16 | 2×4=8 | Bounded fallback, load and recovery | Operational risk |


| RK-008 | Unsafe app entry paths | 001,006,007,008 | 4×4=16 | 2×4=8 | Threat-driven boundary tests | App risk |


All risks open; no acceptance granted. For FAIR-style analysis use frequency and magnitude distributions separately, including primary and secondary loss; example annualized expected loss 0.4 events/year × SGD 500,000 = SGD 200,000/year. Hypothetical control reduces frequency to 0.1, residual SGD 50,000/year; gross reduction SGD 150,000/year. If annual control cost SGD 80,000, expected net benefit SGD 70,000. This is a simplified mean model, not a calibrated FAIR assessment; model uncertainty, correlated events, tail loss and expert validation before decisions.

### 6.3 Scenario walkthroughs

**A — Fraudulent self-approval.** Valid login is not enough. Maker attempts checker action using another tenant's identifier. API maps issuer/subject to actor and tenant; SQL rejects self-approval and missing account scope under current locks. No entries, audit success or outbox may appear. A denied-attempt security event may appear independently. SOC correlates by opaque request ID, never raw token.

**B — Compromised relay identity.** Relay may send to specific broker entity and lease outbox, cannot execute payment posting or administer vault. Contain by revoking target grants, stopping worker and preserving evidence. Investigate outstanding event IDs and independent expected instructions; reissue scoped identity under approval; replay only verified obligations. Do not destroy evidence or blindly replay payment commands.

**C — Region failure during settlement.** Freeze or fence old write ownership independently, restore database in quarantine, verify recovery point and privacy journal, compare expected instruction manifest and provider references. An ambiguous settlement remains investigation, not automatically failed or paid. Resume only after financial control and recovery owner approve. Record real RPO/RTO and discrepancies.

**D — Data subject deletion vs statutory retention.** Distinguish mutable personal profile from minimal financial facts. Compliance determines lawful retention and legal hold; deletion workflow issues versioned sink commands, verifies receipts and replays journal after restore. Report partial completion until all required sinks satisfy policy; no blanket ledger deletion.

**E — High severity supplier defect.** Match affected component in SBOM, deployed digest and reachability; quarantine new promotion, assess active exposure, apply patched immutable digest with regression and recovery tests, document compensating measures and expiry if justified. Do not use exception to bypass hard business invariants.

## 07 — Performance, security and operations

### 7.1 Financial correctness invariants

1. Each posted journal balances to zero per currency using exact arithmetic; no floating-point money.
2. Every posted payment references immutable intent and independent maker/checker with current authorized scope at commit.
3. At most one posting journal per tenant/payment/operation kind; replay same request identity is effect-idempotent; changed request hash is rejected.
4. No cross-tenant foreign key or resource access; no overdraft under concurrent approval.
5. Ledger and mandatory audit/outbox are atomic; no false posted acknowledgment before commit.
6. Consumer inbox and local effects atomic; external settlement uncertainty tracked explicitly.
7. No region writes without verified exclusive ownership; recovery reconciles independent expected and actual facts.
8. Reversal is a new journal, not historical mutation. Privacy deletion never removes required financial evidence without authorized record-class policy.

Independent SQL diagnostic (read-only, execute only with approved scoped principal):

```sql
SELECT TenantId, JournalId, Currency,
       SUM(CAST(SignedMinor AS decimal(38,0))) AS NetMinor,
       COUNT_BIG(*) AS EntryCount
FROM bank.Entry
GROUP BY TenantId, JournalId, Currency
HAVING SUM(CAST(SignedMinor AS decimal(38,0))) <> 0 OR COUNT_BIG(*) <> 2;
```

The two-line assumption applies only to lab transfers; production fees may require more entries. This query cannot detect a missing journal or balanced fraudulent journal. Separately left-join independently retained expected instruction IDs to journals and compare amount/currency, count, status and external settlement reference; reverse compare orphan journals. Reconcile opening balance + net movements = closing balance using independent snapshots. Verify complete cutoffs and late events before declaring exact reconciliation.

### 7.2 Capacity and benchmark model (P, illustrative)

Assume peak 400 API requests/s, 100 posted payments/s, mean request time 80 ms; Little's Law gives 32 average in-flight requests (400 × .08). At 2× burst, 64 average; use load tests to determine tail, queue and worker requirements, not 64 as guaranteed safe concurrency. At 100 posts/s × 2 entries = 200 ledger entries/s; if each post creates 1 outbox and 1 audit row, at least 400 inserts/s excluding receipt, journal, indexes and updates. Measure log bytes/transaction; hypothetical 12 KiB × 100 = 1.17 MiB/s logical log; physical writes and HA replication may differ. 20-minute broker outage at 100 events/s accumulates 120,000 events; with recovery capacity 250/s and arrival 100/s, drain time 120,000/150=800s (13m20s), assuming no retry overhead. If sustained service <= arrivals, backlog cannot drain.

Evidence storage: 200 events/s × 800 bytes × 86,400 = 13.824 GB/day raw, 414.72 GB/30 days, excluding compression, replicas and indexing. For 1% trace sampling, traces cannot prove completeness; mandatory audit remains unsampled. Redaction must occur before export. High-cardinality labels (actor IDs, payment IDs) belong only in protected logs/traces where necessary, not metric labels.

| Proposed SLI | Target (lab only) | Measurement |
|---|---|---|
| Payment API p95 | <=250 ms under defined 400 rps | k6 raw histogram per endpoint |
| Error rate | <1% unexpected at steady load | Exclude expected denial separately |
| Financial invariants | 100% satisfied | Independent SQL and expected manifest |
| Outbox age p99 | <=30 s healthy | Durable created/dispatch timestamps |
| Critical detection | <=5 min from synthetic event | Event and alert UTC timestamps |
| Recovery | RTO <=60 min, RPO <=5 min proposed | Actual drill; no missing acknowledged obligation without resolution |
| Tenant isolation | Zero unauthorized effect | Real principal and cross-tenant tests |

RPO target does not authorize loss of acknowledged payments. If business requires zero acknowledged loss, design stronger synchronous durability and independent recovery obligations or do not reopen until reconciled. Measure warmup, steady, ramp, burst and soak, with production-like index and data skew. Report CPU, memory, SQL log waits, deadlocks, connection pools, Redis hit rate, broker backlog, p50/p95/p99, error categories, throughput and financial invariant check. Compare controls enabled vs baseline only in isolated tests; never disable security in production to improve performance.

### 7.3 Security coverage and maturity metrics

For 30 proposed controls, if hypothetically 24 tested, 21 passed, 3 failed and 6 untested: assessment coverage 24/30=80%; tested pass rate 21/24=87.5%; effective coverage 21/30=70%. Current actual execution evidence in this deliverable is 0/30, so effective verified coverage is **not demonstrated**, not evidence that all controls failed. Weighted coverage = sum of passing control weights / sum applicable weights; stale/unknown/waived does not count as passing. Define freshness windows by change and risk; invalidate evidence when artifact, policy, dependencies, scope or environment changes.

| Maturity dimension | Observed documentation | Actual operating maturity |
|---|---|---|
| Threat modeling | Guide 01 authored | Unknown |
| Identity/access | Guides 02–04 authored | Unknown |
| App/data/crypto | Guides 05–08 authored | Unknown |
| Infrastructure/supply chain | Guides 09–11 authored | Unknown |
| Privacy/IR | Guides 12–13 authored | Unknown |
| Testing/governance | Guides 14–15 authored | Unknown |

Suggested maturity levels 0 absent, 1 ad hoc, 2 repeatable, 3 defined, 4 measured, 5 continuously improving. Score only after representative evidence and independent interview; do not infer organization maturity from handbook quality. KPI example time to remediate, KRI open critical residual exposure, KCI percent current passing mandatory controls. Show denominator, data freshness and owner on executive dashboard.

### 7.4 Observability and response

OTel instrument ASP.NET Core, SQL client, Azure SDK and custom ActivitySource for opaque payment lifecycle; correlate trace and durable IDs without logging tokens/PII. Mandatory audit transactional row plus independent export; SIEM may sample operational telemetry but cannot replace audit. Sentinel detection-as-code uses synthetic fixtures and source-health alerts; Defender for Cloud recommendations triaged with ownership and risk. For example, query normalized custom events (table and fields must be provisioned; not built-in KQL schema):

```kusto
BankSecurityEvent_CL
| where TimeGenerated > ago(15m)
| where EventType == "AuthorizationDenied"
| summarize Denials=count(), TenantCount=dcount(TenantOpaqueId) by ActorOpaqueId, bin(TimeGenerated, 5m)
| where Denials >= 10 and TenantCount >= 2
```

Threshold illustrative; calibrate false positives and privacy scope. Incident runbook: identify and classify, preserve evidence/chain of custody, scope and approve containment, revoke target credentials, investigate financial impact independently, recover with fencing, notify under applicable institution-specific rules, review and add regression test. Do not assume a universal notification deadline; compliance maintains current instruments, trigger, clock start, owner and channels.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Preferred design |
|---|---|---|
| Gateway as sole authorization | Bypass or stale decision | Resource-side current guard |
| Directory ID as business tenant | Incorrect mapping | Explicit tenant membership |
| JWT role as payment proof | Revoked/stale rights | Current SQL and revision-bound proof |
| Redis ledger or grant authority | Eviction/staleness | Durable SQL authority |
| Exactly-once broker claim | Redelivery and bounded dedup | Outbox/inbox plus stable identities |
| Global privileged workload | Correlated compromise | Separate scoped principals |
| Key retirement on schedule alone | Historical data loss | Verified restore and migration |
| SQL Ledger as authorization | Tamper evidence not prevention | Denied DML and independent custody |
| SIEM as ledger | Sampled/late telemetry | Atomic business evidence |
| Blind active-active payment writers | Split brain | Independently fenced ownership |
| Restore directly to service | Stale privacy and financial state | Quarantine and reconcile |
| Mutable image tag promotion | Artifact drift | Same signed digest |
| Scanner pass equals compliance | Semantic and scope gaps | Risk-based tests and independent review |
| Waiver with no expiry | Permanent debt | Versioned exception and retest |
| Duplicate code copied into every guide | Divergence | Canonical repository and reviewed excerpts |
| All platforms by default | Excess complexity | Hosting choice based on demonstrated need |

## 09 — Testing and validation

### 9.1 Actual review results and remaining verification

The 15 original guide texts and roadmap were retrieved and structurally analyzed. Numbered sections, paired fence counts, filenames, ADR sections, exact duplicate blocks and validation disclaimers were checked. This review did not compile extracted projects, execute SQL, render Mermaid, deploy Azure, run scanners, execute load tests, or obtain legal/independent approvals. Node is available but Mermaid CLI, .NET SDK, Docker and sqlcmd were not found on PATH at review time. A paired fence count is not a parser or diagram validity proof. Original code blocks include standalone fragments, examples in separate databases and placeholders; do not assemble them blindly. A complete semantic audit of ~207k words and every code path/reference remains open.

### 9.2 Required reproducible verification pipeline

```bash
# Run in approved isolated engineering environment after repository implementation.
dotnet --info
dotnet restore --locked-mode
dotnet build --no-restore -c Release
dotnet test --no-build -c Release --logger trx
# Render extracted Mermaid files with a pinned @mermaid-js/mermaid-cli install.
# Validate Bicep using az bicep build and reviewed nonproduction what-if.
# Validate Kubernetes manifests with server-side dry-run against sandbox admission.
# Execute actual SQL migrations and permission checks against approved test instance.
```

Reference audit: extract every link with source guide, line, URL and version requirement; check redirects/status, official domain, relevant page claim, version/date and applicable feature; store result and date. Relative links need anchor validation with target renderer's slug rules, case sensitivity and repository paths. Mermaid review: extract fences; pin renderer; render every block; inspect labels, direction, trust boundaries and readability; fix and rerender. Code review: separate language blocks into named projects; distinguish pseudo-code from complete files; build locked dependency graph; run analyzers, SQL compilation, real principal tests, Azure SDK integration and fault tests. Record tool versions, exact commit, environment, artifact digest and outcome. Do not claim the whole corpus passed based on one example.

### 9.3 Security and financial test scenario matrix

Every TS-001–030 in Section 6 must have positive, negative and failure tests as applicable. The following additional scenarios target integrated races and recovery. Expected outcomes are specifications, not results.

| Test | Stimulus | Expected | Required independent check |
|---|---|---|---|


| TS-031 | Concurrent approvals | Two distinct checkers race on same revision | One journal and stable result | Count journals and entries |


| TS-032 | Grant race | Revoke checker while approval starts | Outcome linearizes before or after revocation | Transaction ordering and policy version |


| TS-033 | Maker revoked | Disable maker before checker commits | Reject current grant check | No journal or outbox |


| TS-034 | Revision changed | Approve stale hash/revision | Reject | Current intent unchanged |


| TS-035 | Balance race | Two payments exceed shared funds | At most permissible total | Exact balances and journals |


| TS-036 | Unknown commit | Drop response after commit | Replay same receipt, no second effect | Unique journal |


| TS-037 | Audit failure | Fail audit write before commit | Rollback all effects | Independent SQL snapshot |


| TS-038 | Broker redelivery | Crash after inbox commit before Complete | No duplicate consumer effect | Inbox and settlement rows |


| TS-039 | Poison event | Deliver invalid synthetic contract | Quarantine/DLQ with alert | No unauthorized effects |


| TS-040 | Redis outage | Disconnect cache and increase load | Bounded fallback or rejection | SQL load and no bypass |


| TS-041 | Vault outage | Disable test key access | Controlled failure; no plaintext fallback | Logs and ciphertext |


| TS-042 | Key rollback | Restore data encrypted by historical key | Authorized decrypt or quarantine | Key version and restore evidence |


| TS-043 | Network deny | Attempt sandbox direct access outside allowed path | Denied by actual target network | Connection evidence |


| TS-044 | Token confusion | Use ID token at API | Rejected by token profile | No resource access |


| TS-045 | Unapproved digest | Deploy altered test artifact | Admission denies | Policy report |


| TS-046 | Privacy restore | Restore before deletion completion | Quarantine and replay lifecycle | Per-sink receipts |


| TS-047 | Old writer | Attempt write after promotion fence | Rejected | Independent owner/epoch evidence |


| TS-048 | Settlement uncertainty | Simulator accepts then loses response | Investigation; no blind resend | Provider operation record |


| TS-049 | SOC gap | Stop synthetic event source | Source-health alert | Timestamp and incident ticket |


| TS-050 | Expired exception | Try release under expired waiver | Blocked | Policy decision manifest |


### 9.4 Evidence manifest and assurance case

```json
{
  "evidenceId": "EV-003",
  "controlId": "CT-003",
  "testId": "TS-003",
  "status": "pending",
  "sourceCommit": null,
  "artifactDigest": null,
  "environmentId": null,
  "toolVersion": null,
  "executedUtc": null,
  "resultUri": null,
  "resultSha256": null,
  "reviewer": null,
  "expiresUtc": null
}
```

Evidence store is access-controlled, immutable where required, independently retained and privacy-minimized. Sign manifest and verify digest; never store raw tokens or personal data. Assurance case: top claim authorized payments remain correct and recoverable; subclaims identity, tenant authorization, exact ledger, durable obligations, independent recovery and auditable governance; each linked to tested controls and explicit assumptions. Defeaters include unknown commit, key loss, stale policy, split brain, incomplete audit and compromised evidence custody. A claim is open if evidence absent, stale or contradictory.

## 10 — Production readiness checklist

All boxes intentionally unchecked: this is a release contract, not a certification. Proposed owners must supply actual evidence and independent approval. Phase authoring complete is separate from phase engineering acceptance.


- [ ] G-001 **Source baseline:** All fifteen guide versions and roadmap recorded; correct Guide 15 title mapping.


- [ ] G-002 **Documentation:** All cross-references and anchors rendered; exact duplicated blocks canonicalized.


- [ ] G-003 **Threat model:** All trust boundaries, data classes and critical threats reviewed.


- [ ] G-004 **Identity:** Real issuer, audience, lifetime and token profile negatives pass.


- [ ] G-005 **MFA:** Step-up proof bound to intent, actor and expiry; single-use enforced.


- [ ] G-006 **Authorization:** Tenant/resource tests and current grant races pass.


- [ ] G-007 **Maker-checker:** Self-approval, stale revision and revoked grants denied.


- [ ] G-008 **SQL:** Direct writes denied and actual least-privilege procedures tested.


- [ ] G-009 **Ledger:** Balanced entries and independent expected manifest reconciliation.


- [ ] G-010 **Idempotency:** Ambiguous commit and same-key conflict pass.


- [ ] G-011 **Audit:** Mandatory audit atomic and independent immutable export verified.


- [ ] G-012 **Outbox:** Crash, lease expiry, redelivery and inbox atomicity tested.


- [ ] G-013 **Settlement:** External ambiguity and reversal controls demonstrated.


- [ ] G-014 **Redis:** Cache outage and stale authorization test pass.


- [ ] G-015 **Crypto:** AEAD tamper, key rotation and historical restore pass.


- [ ] G-016 **Identity workloads:** Scoped ACA/AKS target access and negative tests.


- [ ] G-017 **Network:** Private endpoints, DNS and denied paths verified.


- [ ] G-018 **Supply chain:** Locked dependencies, SBOM, signed digest, provenance verified.


- [ ] G-019 **Container:** Restricted admission and nonroot/runtime tests pass.


- [ ] G-020 **IaC:** Reviewed plan, policy and drift evidence.


- [ ] G-021 **Privacy:** Data inventory, legal holds, deletion receipts and restore replay.


- [ ] G-022 **Observability:** Redaction, mandatory audit and telemetry correlation verified.


- [ ] G-023 **SOC:** Detection source health and incident tabletop pass.


- [ ] G-024 **Recovery:** Exclusive writer fencing, restore and exact reconciliation pass.


- [ ] G-025 **Performance:** Defined synthetic workload and raw benchmark results captured.


- [ ] G-026 **Risk:** All P0 closed, residual risk owner approvals current.


- [ ] G-027 **Compliance:** Applicable legal instruments and control mappings independently reviewed.


- [ ] G-028 **Evidence:** Artifact-bound, fresh results and independent signoff.


- [ ] G-029 **Vendor:** Supplier scope, exit and recovery obligations reviewed.


- [ ] G-030 **Release:** Rollback compatibility and production change approval.


- [ ] G-031 **Maturity:** Evidence-based assessment and remediation backlog.


- [ ] G-032 **Phase exit:** Master roadmap exit criteria satisfied; no fabricated execution.


### Phase completion decision

Documentation completeness: 15/15 guides and integration document authored; structural section coverage 180/180. Practical execution and production approval: open. Master roadmap exit criteria require technical review, executed examples, positive/negative/failure tests, demonstrated capstone invariants, ADR review and explicit residual risks. Phase 05 can be studied in parallel because roadmap dependencies are recommended, not rigid, but do not represent Phase 04 as engineering-assured until gates pass. Hard invariant failures block production regardless of project schedule.

## 11 — Architecture Decision Record — ADR consolidation

### 11.1 ADR-SEC-001 through ADR-SEC-015 (source synthesis)

All source ADRs are proposed. The summaries are derived from Section 11 of each actual guide, not newly approved decisions. Alternatives and review triggers are consolidated here; consult original sections for full detail.

| ADR | Source decision | Alternative rejected/conditional | Integration constraint / review trigger |
|---|---|---|---|


| ADR-SEC-001 | Resource-centric defense in depth and continuous threats | Perimeter or gateway only | New asset/flow or changed risk |


| ADR-SEC-002 | Supported identity and durable actor mapping | Bespoke identity or weak credential proof | Issuer or assurance policy change |


| ADR-SEC-003 | RBAC + ABAC, current SQL authorization | Central PDP or Redis as sole authority | New entitlement/transaction model |


| ADR-SEC-004 | Code + PKCE, BFF, explicit token profiles | Implicit/password grant, broad shared token | New issuer/client/FAPI requirement |


| ADR-SEC-005 | Strict contracts, layered API security | Gateway/WAF alone | New endpoint or external integration |


| ADR-SEC-006 | Purpose-bound crypto and governed custody | Universal encryption or unmanaged keys | Algorithm/provider/rotation change |


| ADR-SEC-007 | Managed/federated workload identity | Persistent shared credentials | New resource or credential lifecycle |


| ADR-SEC-008 | Procedure writes, RLS, independent audit | App-only filter; DB per tenant conditional | Tenant/regulatory isolation changes |


| ADR-SEC-009 | Segmented cells, explicit identity and private paths | Flat network or mTLS alone | New region/network/mesh |


| ADR-SEC-010 | Locked build, SBOM, signed digest and provenance | Unsigned tags or single privileged pipeline | Builder/registry/SDK change |


| ADR-SEC-011 | Governed landing zones and restricted workloads | All AKS or flat shared cluster | New platform isolation need |


| ADR-SEC-012 | Purpose-scoped data lifecycle with sink evidence | Cascade delete or catalogue only | New data class/region/legal rule |


| ADR-SEC-013 | Normalized telemetry, independent audit, scoped response | SIEM as sole audit | Incident or detection gap |


| ADR-SEC-014 | Layered risk-based assurance | Scanner-only/manual-only | Critical regression or new risk |


| ADR-SEC-015 | Federated governance, canonical controls and evidence | Manual-only or central synchronous policy | Regulatory/control ownership change |


### 11.2 Integration decision — ADR-SEC-INT-001 (proposed, not a sixteenth guide)

**Context:** Individual guides contain reusable but partially disconnected fixtures, repeated code and unexecuted examples. A single banking capstone must prove the interaction of security and financial authority without introducing a central policy bottleneck or duplicate financial writers.

**Decision:** Maintain a canonical versioned control catalog and reference repository. Use local SQL transaction authority and independent reconciliation; separate customer, workforce and workload identities. Prefer ACA for stateless API and AKS only for justified worker controls. Use Bicep and GitHub Actions OIDC, digest-bound releases, immutable evidence and independent approvals. Require traceability through all fifteen guide decisions; block hard invariant exceptions. Treat technical reference version verification and legal applicability as separate workstreams.

**Alternatives:** (1) retain 15 independent demo systems — easy authoring, poor integration; (2) deploy all components in one privileged cluster — simpler routing, excessive shared risk; (3) fully centralized authorization and audit — uniform policy, common-mode outage and race with financial authority. Chosen approach balances local correctness, independent controls and measurable operations.

**Consequences:** Additional roles, evidence storage, integration test expense, deployment and recovery complexity. Reduce duplicate code and platform components when measurements justify. Review after first real build, first private deployment, recovery drill, major identity/platform change or regulatory change. Decision owners: payments, architecture, security, data, platform, financial control and independent risk; actual signatures pending.

## 12 — Official references and further reading

### 12.1 Framework and MAS mapping (proposed)

Not a legal opinion or certification. Map only after verifying actual licensed entity, jurisdiction, data class, service criticality, contractual scope, effective dates and operative instrument text. MAS guidelines, notices and consultations differ in legal character; use current entity-specific notices, not obsolete numbers copied from older sources. The official MAS cyber-security page notes reference changes effective 10 May 2024. MAS operational resilience page groups operational risk, technology/cyber risk, third-party risk and BCM. Official third-party page distinguishes banks and merchant banks from non-bank FIs. These limited source observations were checked via official search results on 13 December 2026; complete clause-by-clause review is pending.

| Domain | Canonical controls | Framework theme | MAS / Singapore engineering mapping | Evidence |
|---|---|---|---|---|
| Governance | CT-001,020,021 | NIST CSF Govern; ISO ISMS; COBIT governance | TRM governance, oversight and risk management | Threat model, signed control register |
| Identity | CT-002–006,011 | CSF Protect; ASVS authentication/authorization; CIS access control | Cyber hygiene administrative accounts and strengthened authentication | Actual issuer and privileged access tests |
| Data | CT-003,009,010,012,016,028 | ISO 27002 data protection; NIST 800-53 AC/SC; PDPA/GDPR | TRM data protection, PDPA purpose/retention/protection | Access, key and lifecycle evidence |
| Network/runtime | CT-008,013,015,030 | CSF Protect; CIS secure configuration; Zero Trust | Cyber hygiene baselines, network devices, patching and malware defenses | Network/admission/config tests |
| Supply chain | CT-014,029 | NIST SSDF; CSF supply chain; ISO supplier controls | Bank outsourced relevant services obligations where applicable | Vendor review, SBOM, signed release |
| Detection/IR | CT-017–019,028 | CSF Detect/Respond; NIST incident response | TRM incident management and applicable notification duties | Incident timeline, evidence custody |
| Resilience | CT-022–027,030 | CSF Recover; ISO continuity; NIST contingency | MAS BCM, critical business services and operational resilience | Fencing, restore and reconciliation |
| Payment assurance | CT-004,022,026,027 | ASVS business logic; PCI DSS or Swift CSP only if scoped | Banking internal controls and applicable payment obligations | Independent exact ledger evidence |

PCI DSS scope is determined by cardholder data environment and connected systems; Swift CSP by actual Swift architecture and applicability. SOC 2 is an attestation over defined scope/time, not a generic security certification. Do not assert equivalence across frameworks. Establish many-to-many mappings with applicability reason, exact clause version and control owner; evaluate design and operating effectiveness separately. For GDPR, determine territorial scope and actual controller/processor roles; for Singapore PDPA, confirm applicable obligations and exceptions with DPO/legal.

### 12.2 Official reference validation register

Status **V-REF** means the official search result supported the limited claim shown; not a complete page/claim/version validation. **U** means official starting reference supplied, not live checked in this review. Inherited guide URLs: 915 distinct-per-guide URL occurrences, full reachability and semantic validation open. No fabricated HTTP success results.

| Ref | Official source | Status / scope |
|---|---|---|


| REF-001 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience) | V-REF: four risk/resilience pillars and instrument applicability |


| REF-002 | [MAS cyber security](https://www.mas.gov.sg/regulation/cyber-security) | V-REF: notice reference changes effective 10 May 2024 |


| REF-003 | [MAS third-party risk](https://www.mas.gov.sg/regulation/third-party-risk-management) | V-REF: bank-specific outsourcing instruments |


| REF-004 | [MAS BCM](https://www.mas.gov.sg/regulation/guidelines/guidelines-on-business-continuity-management) | V-REF: official BCM guidelines landing page located |


| REF-005 | [OWASP ASVS](https://owasp.org/projects/asvs/) | V-REF: stable 5.0.0 listed |


| REF-006 | [OWASP API Security](https://owasp.org/API-Security/) | U: official project starting point |


| REF-007 | [ACA managed identity](https://learn.microsoft.com/en-us/azure/container-apps/managed-identity) | V-REF: managed identity supported |


| REF-008 | [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview) | V-REF: federated workload identity supported |


| REF-009 | [Azure hosting choice](https://learn.microsoft.com/en-us/azure/architecture/guide/container-service-general-considerations) | V-REF: differing platform identity/control capabilities |


| REF-010 | [Service Bus deduplication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection) | V-REF: bounded window, not permanent exactly once |


| REF-011 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) | V-REF: integration test infrastructure; exact version page not opened |


| REF-012 | [NIST CSF](https://www.nist.gov/cyberframework) | U |


| REF-013 | [NIST SSDF](https://csrc.nist.gov/pubs/sp/800/218/final) | U |


| REF-014 | [NIST 800-53](https://csrc.nist.gov/pubs/sp/800/53/r5/upd1/final) | U |


| REF-015 | [NIST Zero Trust](https://csrc.nist.gov/pubs/sp/800/207/final) | U |


| REF-016 | [ISO 27001](https://www.iso.org/standard/27001) | U |


| REF-017 | [CIS Controls](https://www.cisecurity.org/controls) | U |


| REF-018 | [COBIT](https://www.isaca.org/resources/cobit) | U |


| REF-019 | [PCI SSC](https://www.pcisecuritystandards.org/) | U |


| REF-020 | [Swift CSP](https://www.swift.com/myswift/customer-security-programme-csp) | U |


| REF-021 | [PDPC](https://www.pdpc.gov.sg/) | U |


| REF-022 | [GDPR](https://eur-lex.europa.eu/eli/reg/2016/679/oj) | U |


| REF-023 | [OAuth BCP](https://www.rfc-editor.org/rfc/rfc9700) | U |


| REF-024 | [OpenID Connect](https://openid.net/specs/openid-connect-core-1_0.html) | U |


| REF-025 | [.NET](https://learn.microsoft.com/en-us/dotnet/) | U |


| REF-026 | [EF Core](https://learn.microsoft.com/en-us/ef/core/) | U |


| REF-027 | [SQL Server Ledger](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-landing-sql-server) | U |


| REF-028 | [Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/) | U |


| REF-029 | [Defender for Cloud](https://learn.microsoft.com/en-us/azure/defender-for-cloud/) | U |


| REF-030 | [Sentinel](https://learn.microsoft.com/en-us/azure/sentinel/) | U |


| REF-031 | [Azure Key Vault](https://learn.microsoft.com/en-us/azure/key-vault/) | U |


| REF-032 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/) | U |


| REF-033 | [Kubernetes](https://kubernetes.io/docs/) | U |


| REF-034 | [GitHub Actions](https://docs.github.com/en/actions) | U |


| REF-035 | [Testcontainers](https://dotnet.testcontainers.org/) | U |


| REF-036 | [xUnit](https://xunit.net/) | U |


| REF-037 | [OpenTelemetry](https://opentelemetry.io/docs/) | U |


| REF-038 | [Redis](https://redis.io/docs/latest/) | U |


| REF-039 | [Mermaid](https://mermaid.js.org/) | U |


| REF-040 | [k6](https://grafana.com/docs/k6/latest/) | U |


### 12.3 Snapshot manifest (V-DOC)

```text


973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446  enterprise-engineering-master-roadmap.md


5b092c30b00338c4062929e013111f1e5ba584bb3d94986d9973a3db06119649  security-architecture-threat-modeling-decision-guide.md


0ea09996182f2e9a696b1e6c207405a36521b35bf6fa59e6e66e08a351d308ef  security-identity-authentication-decision-guide.md


31309ebb1224c826010d03d8cbe55295d4d54fc942bbaed67d97e3db9343ae8c  security-authorization-access-control-decision-guide.md


2800afbe4e003b785c1713046fa09d20ea9e582fc1d949348d9f0509539e5063  security-oauth2-openid-connect-decision-guide.md


a233af7a89f6a8924d2df2d18455a22a77f95a405805bd5268d6d830a5550ade  security-api-web-application-security-decision-guide.md


d17d5c0967def01f52aa6d37913114b1d19ca34199865de80b2f9f39e9797006  security-cryptography-key-management-decision-guide.md


61ffbcfdefd34e0589914ce1c17beb1a8b8788369f46ecda0546bae129a34f0f  security-secrets-workload-identity-decision-guide.md


b6c011e496f281e7da572b93c7e1dbb0e2c4daad41b9e444b181171091eaf9fc  security-database-data-security-decision-guide.md


e48bc6ba841e2dcd40b459a94584cb979347a005555e0b692d2df43eec7c99ff  security-zero-trust-network-security-decision-guide.md


94906f522f92f74b58d850b2124029eafb8c818c5d8489ad3849795538bcd463  security-secure-software-supply-chain-decision-guide.md


463046cce0d5f0c8e56b26416627d7aa1ec48e42d193631fdb9d178b77b57ac7  security-cloud-container-security-decision-guide.md


2541368fe24b75da926026fcfa1002365c967e6987deaabf95aa5fa70df19028  security-privacy-data-governance-decision-guide.md


b5c1891cfeb6217803a0dbeb2a68a272baef3ba61e2b6bb500240864a6bdc3bb  security-monitoring-incident-response-decision-guide.md


aaadfa4a87c89755850d61d9fccaeec0366cb680a85cd4f1bd46d9aaf7f462f5  security-testing-assurance-decision-guide.md


97b6b214e6990768c7d856ae7443f35caf2c4694fc8ed2f2213370967dea5014  security-governance-compliance-decision-guide.md


```

### 12.4 Final Phase 04 integration and transition

```mermaid
flowchart TD
  G15[15 Governance and risk] --> G1[01 Threat architecture]
  G1 --> G2[02 Identity]
  G2 --> G3[03 Authorization]
  G2 --> G4[04 OAuth OIDC]
  G3 --> G5[05 API security]
  G4 --> G5
  G5 --> G6[06 Crypto]
  G6 --> G7[07 Workload identity]
  G7 --> G8[08 Data security]
  G8 --> G9[09 Network]
  G9 --> G10[10 Supply chain]
  G10 --> G11[11 Cloud containers]
  G8 --> G12[12 Privacy]
  G11 --> G13[13 Monitoring and IR]
  G12 --> G13
  G13 --> G14[14 Testing assurance]
  G14 --> G15
  G15 --> P5[Phase 05 secure reproducible infrastructure]
```

This final blueprint links threat -> control -> implementation -> test -> evidence -> risk decision -> monitoring -> change. For actual release, evidence must belong to the same artifact and environment, not independently selected green dashboards. Reuse Phase 01 authoritative ledger, Phase 02 modular backend and Phase 03 recoverable distributed contracts; Phase 05 should provision this same synthetic cell reproducibly rather than invent another banking system.

**Verified roadmap next phase:** Phase 05 — Cloud & Infrastructure Engineering (15 guides), starting with 05.01 Cloud Architecture Fundamentals: IaaS/PaaS/SaaS, shared responsibility and regions; practical evidence is selection of a deployment model using cost and risk evidence. Phase 05 capstone: reproducible private cloud banking environment. Carry forward D02–D16 and all pending execution gates; do not mark them closed by moving phases.

Recommended next deliverable: `cloud-architecture-fundamentals-decision-guide.md` (proposed filename; roadmap specifies title, not filename). Use established 12 sections. Compare cloud service models, responsibility boundaries, region/zone selection, landing zones, compute/data choices, hybrid connectivity, identity, availability, cost and regulatory constraints; use Phase 04 capstone as workload and produce deployment-model ADR, cost/risk matrix, Mermaid diagrams, practical labs, and explicit verification limits. No knowledge assessment.

**Final disposition:** documentation review and integration design delivered; implementation, external reference audit, code compilation, Mermaid rendering, regulatory applicability, independent assurance and production acceptance remain pending. No original source file was changed.

