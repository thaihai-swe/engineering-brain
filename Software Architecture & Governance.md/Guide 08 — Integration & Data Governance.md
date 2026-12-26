# Guide 08 — Integration & Data Governance
Phase 07 · M2 · ADR-ARCH-008 · Proposed · 2026-12-25

**Evidence vocabulary:** V-DOC = observed in supplied source; P = proposal; I = illustrative calculation; S = static check; E = executed local check; U = unknown; A = independently approved (none). References below are pointers, not newly verified findings. Synthetic banking data only.

## 01 — Core principles and mental models

Integration architecture governs how independently owned capabilities exchange meaning and effects. Data architecture governs structures, persistence and movement; information architecture governs meaning and discoverability. Governance assigns decision rights, not just tools. A system of record owns a fact; engagement systems collect commands; insight systems derive interpretations. A data product is a maintained consumer-facing contract with owner, quality objectives, lineage and support, not merely a table.

| Concept | Decision rule | Banking example |

|---|---|---|

| Master data | Govern stable identity and lifecycle | Tenant-scoped account master |

| Reference data | Version controlled code sets | Currency and exponent |

| Transactional data | Preserve atomic business facts | Journal and approval proof |

| Derived data | Rebuildable, freshness explicit | Redis balance projection |

| Golden record | Resolve duplicates with survivorship and provenance | Customer identity registry, not a universal customer object |

| Data domain | Accountable business area | Payments |

| Data owner | Accountable for meaning, permitted use and quality | Payments control |

| Steward | Maintains glossary, rules, issue triage | Financial data steward |

| Custodian | Operates storage and access under policy | Platform operations |

Entity resolution must preserve issuer/subject and tenant mapping, record confidence and human adjudication for ambiguous matches; never merge accounts by name or infer tenant from an identity token. MDM survivorship rules cannot overwrite historical journals. Context-specific models distinguish intent, posted journal, settlement obligation and reconciled result. A canonical integration representation is a narrow published language, not a shared enterprise object graph.

DAMA-DMBOK provides a body of knowledge; ISO/IEC 38505-1 addresses governance of data, ISO 8000 and ISO/IEC 25012 address data quality concepts. None certifies this design. Singapore PDPA retention limitation and transfer limitation require applicability and purpose review; MAS TRM guidance informs technology risk controls, not a blanket residency mandate. Legal counsel must determine actual obligations, including banking secrecy and outsourcing arrangements. No retention period is approved here.

### Source baseline (V-DOC)
The roadmap row 07.08 specifies data contracts, lineage, residency and stewardship; practical objective: trace a financial record from origin to report. Guide 03 favors C, Guide 04 defines 18 contracts, Guide 05 preserves original ADR text but partial metadata, Guide 06 checks selected correspondence rules only, Guide 07 retains 32 unexecuted evaluations. Original catalogs remain unchanged. Source fingerprints below identify the inspected snapshots; reading and targeted extraction do not constitute exhaustive semantic review.

- `architecture-fundamentals-quality-attributes-decision-guide.md` — `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `requirements-architecture-traceability-decision-guide.md` — `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `architecture-styles-system-decomposition-decision-guide.md` — `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `domain-context-mapping-decision-guide.md` — `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a`
- `architecture-decision-records-decision-guide.md` — `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d`
- `architecture-documentation-views-decision-guide.md` — `18b3e90304abd4985834dfe295e901a7fe8aac283267435cc0e3cb4e3e1c3e25`
- `architecture-evaluation-tradeoff-analysis-decision-guide.md` — `8495a149c430225335b25d9a537f3f5a3179ab8bc65de0b65797574897862388`
- `requirements-traceability-catalog.json` — `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `architecture-decomposition-model.json` — `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `domain-context-catalog.json` — `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522`
- `architecture-decision-register.json` — `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339`
- `architecture-description-model.json` — `c6d8b5c2c85538b7f02f3ca0c5b1e5bb7787aaff1dde388ba77e2b2f8af98b25`
- `architecture-evaluation-catalog.json` — `b6a775c8de649fc29e558f34bb4d7a1b739f905d187d791a28f8e86a07df8f3b`
- `review-inputs/enterprise-engineering-master-roadmap.md` — `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`
- `phase-04-security-engineering-integration-review.md` — `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

## 02 — Architecture and internal mechanisms

```mermaid
flowchart LR
 I[Identity mapping] --> P[Intent and revision]
 P --> A[Approval proof]
 A --> J[SQL journal and balance]
 J --> O[Transactional outbox]
 O --> B[Service Bus]
 B --> S[Settlement inbox and obligation]
 S --> X[External provider]
 X --> R[Independent reconciliation]
 J --> R
 J --> C[Derived balance]
 C --> T[Reporting snapshot]
 R --> T
 R --> E[Protected evidence]
```

SQL is the sole financial authority. CMP-03 owns posting, current grants, funds and journal. CMP-02 may initiate via scoped procedures, never independently commit ledger effects. Relay leases outbox rows; broker transport is at least once. Settlement owns scoped obligations, not the ledger. Reconciliation independently queries provider and ledger with separate credentials; reporting cannot declare settlement based solely on a provider callback. Private paths and Entra workload identities limit access; Key Vault controls secrets/keys. ACA is the default candidate; AKS only after demonstrated need. Bicep primary; Terraform alternative separately owned scope and state.

### Delivery and consistency
At-most-once can lose work; at-least-once permits duplicates; exactly-once business effects require durable identity and atomic deduplication with the effect in the same authority. Broker duplicate detection has a finite window. Use stable EventId across retries, consumer-specific inbox key, canonical content hash, per-aggregate sequence and version. Partition by tenant and aggregate where order matters; no global order assumed. Detect gaps, quarantine incompatible versions, checkpoint only after durable effect, replay into isolated projections before cutover. DLQ is a work queue with owner, reason, age and audited redrive, not deletion. Backpressure uses bounded concurrency and admission; retry transient errors with jitter and budget, not validation errors. Provider timeout is UNKNOWN, not failure; query stable provider reference before any retry, and require independent reconciliation. Sagas coordinate local effects and compensations, not rollback of external irreversible actions; reverse a posted journal with a new linked journal.

```mermaid
sequenceDiagram
 participant Core
 participant SQL
 participant Relay
 participant Bus
 participant Worker
 Core->>SQL: Commit journal + audit + outbox
 SQL-->>Core: Durable receipt
 Relay->>SQL: Claim lease with fencing token
 Relay->>Bus: Publish stable EventId
 Bus-->>Relay: Accepted
 Relay->>SQL: Mark sent using lease token
 Bus->>Worker: Deliver possibly repeated
 Worker->>SQL: Inbox + obligation in one transaction
 Worker-->>Bus: Complete after commit
```

Crash after publish but before mark causes duplicate; crash after inbox commit but before completion causes redelivery; both are expected. A lease token prevents stale workers marking newer claims but does not prevent duplicate publication. External provider submission is outside SQL transaction; durable obligation state and stable provider reference bridge ambiguity.

```mermaid
stateDiagram-v2
 [*] --> Pending
 Pending --> Leased
 Leased --> Pending: lease expires
 Leased --> Published: broker accepted and CAS succeeds
 Published --> [*]
```

```mermaid
stateDiagram-v2
 [*] --> Pending
 Pending --> Submitted
 Submitted --> Unknown: timeout
 Submitted --> Confirmed: verified receipt
 Unknown --> Confirmed: independent query
 Unknown --> Rejected: verified rejection
 Confirmed --> Reconciled: independent match
```

### Governance operating model
Central council owns classifications, contract rules, residency policy and exceptions. Domain teams own meaning and quality; platform supplies catalog, private connectivity and observability; independent financial control owns reconciliation acceptance. Data mesh principles (domain ownership, product thinking, self-service platform, federated computational governance) are useful without deploying a mesh platform. Steward triages issue, owner approves remediation, custodian implements, independent control verifies; unresolved issues remain visible. Purview can catalog supported sources and lineage, but custom SQL procedures, external providers and manual controls need explicit metadata and evidence; discovery is not proof of complete lineage.

| Activity | Accountable | Responsible | Consulted | Independent verifier |

|---|---|---|---|---|

| Contract change | Producer owner | Producer team | Consumers | Architecture reviewer |

| Financial data rule | Financial control | Payments steward | DBA | Independent reconciliation |

| Retention | Privacy/legal owner | Custodian | Data owner | Audit |

| Release | Delegated release authority | Platform | Risk and consumers | Separate approver |

## 03 — Capability comparison matrices

| Pattern | Use when | Failure/constraint |

|---|---|---|

| Synchronous API / request-reply | Caller needs immediate answer | Timeout ambiguity, latency coupling |

| Async publish-subscribe | Multiple independent consumers | Duplicates, lag, contract drift |

| Competing consumers | Scale one logical subscription | Ordering and lock expiry |

| Event notification | Minimal change signal | Consumer fetch amplifies traffic |

| Event-carried state transfer | Local read projection | Stale copies and privacy expansion |

| Batch/file | Provider statements, large windows | Partial files, manifest and checksum |

| CDC | Replicate committed changes | Log retention, schema drift; not business event semantics |

| ETL | Transform before destination | Staging custody and loss of raw provenance |

| ELT | Transform in governed target | Raw sensitive data exposure |

| Routing/transformation | Explicit protocol adaptation | Hidden semantic changes |

| Orchestration | Visible obligation state | Coordinator availability |

| Choreography | Loosely coupled independent reactions | Event spaghetti, unclear ownership |

| Anti-corruption layer | External model differs | Mapping version and unknown values |

| Contract technology | Purpose | Choice |

|---|---|---|

| OpenAPI | HTTP operations and schemas | API contract candidate |

| AsyncAPI | Channels, messages, operations | Broker documentation candidate |

| CloudEvents | Common event envelope | Optional interoperability, not delivery guarantee |

| JSON Schema | JSON shape and constraints | Default candidate for fixtures |

| Avro | Compact schema-driven records | Consider only for justified stream workloads |

| Protocol Buffers | Tagged binary messages | Consider gRPC; reserve removed tags |

Backward compatibility means new consumer reads old producer; forward means old consumer reads new producer. Optional additions can break strict deserializers; type changes, unit changes and enum expansions can break semantics. Registry records immutable schema digest, owner, consumers and sunset dates. Run both directions with actual consumer fixtures; dual publish only with explicit deduplication identity. Deprecation requires usage evidence, notice, migration and rollback window.

### Asset authority catalog (P)

| ID | Asset | Context / component | Owner | Candidate storage | Meaning |

|---|---|---|---|---|---|

| DA-01 | Identity mapping | BC-01 / CMP-01 | Channel identity | SQL identity registry | Issuer, subject → ActorId and tenant |

| DA-02 | Account master and funds | BC-02 / CMP-03 | Payments | SQL financial authority | Tenant/account/currency key |

| DA-03 | Payment intent | BC-03 / CMP-02 | Payments | SQL financial authority | Canonical request hash and revision |

| DA-04 | Approval proof and grants | BC-04 / CMP-03 | Payments control | SQL financial authority | Current grant and single-use revision proof |

| DA-05 | Journal and balance | BC-05 / CMP-03 | Payments | SQL financial authority | Balanced append-only journal; atomic balance |

| DA-06 | Balance projection | BC-06 / CMP-04 | Payments | Azure Managed Redis | Versioned projection; no posting authority |

| DA-07 | Outbox | BC-07 / CMP-05 | Integration | SQL financial authority | Immutable payload, mutable lease metadata |

| DA-08 | Broker envelope | BC-08 / CMP-06 | Integration | Azure Service Bus | Stable EventId; no financial authority |

| DA-09 | Settlement obligation and inbox | BC-09 / CMP-07 | Settlement | Scoped SQL tables | Unique obligation and consumer EventId |

| DA-10 | Provider receipt | BC-09 / CMP-07 | Settlement | Scoped SQL receipt store | Raw provider claim plus normalized status |

| DA-11 | Reconciliation result | BC-10 / CMP-08 | Financial control | Independent SQL store | Compare journal and independently retrieved receipt |

| DA-12 | Protected evidence | BC-11 / CMP-09 | Audit | Azure Blob Storage | Digest, scope, independent custody |

| DA-13 | Risk policy | BC-12 / CMP-02 | Risk | SQL policy registry | Versioned policy; current check at posting |

| DA-14 | Notification | BC-13 / CMP-06 | Integration | Scoped delivery store | Deduplicate NoticeId |

| DA-15 | Reporting snapshot | BC-14 / CMP-04 | Payments reporting | Reporting SQL candidate | Watermark and reconciliation run |

| DA-16 | Privacy receipt | BC-15 / CMP-11 | Privacy control | Protected receipt store | Deletion/hold scope and restore gate |

| DA-17 | Release manifest | BC-16 / CMP-10 | Platform | Protected manifest store | Digest, target, expiry and independent approval |

| DA-18 | Writer epoch | BC-17 / CMP-11 | Recovery | External fence plus SQL epoch | External exclusion before local epoch |

| DA-19 | Operational telemetry | BC-18 / CMP-12 | SRE | Azure Monitor | Allowlisted bounded labels |

| DA-20 | Currency reference | BC-02 / CMP-03 | Payments | SQL reference tables | Versioned ISO currency exponent; no rounding drift |

| DA-21 | External provider source | BC-09 / CMP-07 | Provider contract owner (proposed) | External provider system (unverified) | Independent provider query; raw claim not bank ledger |

All classifications are proposed Restricted or Confidential; no actual discovery scan. Public/internal classifications may be used for approved non-sensitive metadata. The JSON contains per-asset stewardship, custody, requirements, controls, lineage, retention and evidence fields. Authority refers to the fact represented, not permission to write the financial ledger. External provider source is unverified. Telemetry has many sources; DA-17 is only the modeled release telemetry source, not complete provenance.

### Contract baseline (V-DOC) and proposed extension

| Contract | Producer → consumer | Required fields (unchanged) | Mode |

|---|---|---|---|

| IC-01 CreateIntent | BC-01 → BC-03 | TenantId, ActorId, RequestKey, Hash | sync |

| IC-02 ApproveRevision | BC-03 → BC-04 | TenantId, IntentId, Revision, Hash | local |

| IC-03 PostApproved | BC-04 → BC-05 | TenantId, IntentId, Revision, ProofId | local |

| IC-04 FundsCheck | BC-02 → BC-05 | TenantId, AccountId, Currency, MinorUnits | local |

| IC-05 BalanceChanged | BC-05 → BC-06 | EventId, TenantId, AccountId, Version | async |

| IC-06 CommittedObligation | BC-05 → BC-07 | EventId, TenantId, ObligationId | poll |

| IC-07 PublishObligation | BC-07 → BC-08 | EventId, TenantId, ObligationId | async |

| IC-08 SettlementRequested | BC-08 → BC-09 | EventId, TenantId, ObligationId | async |

| IC-09 ProviderOutcome | BC-09 → BC-10 | TenantId, ObligationId, ProviderReference | query |

| IC-10 JournalReceipt | BC-05 → BC-10 | TenantId, JournalId, Hash | query |

| IC-11 ReconciliationManifest | BC-10 → BC-11 | RunId, Digest, Scope | append |

| IC-12 RiskPolicyRevision | BC-12 → BC-05 | TenantId, PolicyVersion | local |

| IC-13 NotificationRequested | BC-08 → BC-13 | EventId, TenantId, NoticeId | async |

| IC-14 ReportingSnapshot | BC-06 → BC-14 | TenantId, Watermark | query |

| IC-15 PrivacyGate | BC-15 → BC-17 | Scope, ReceiptDigest | query |

| IC-16 RecoveryApproval | BC-16 → BC-17 | Scope, Digest, Expiry | query |

| IC-17 WriterEpoch | BC-17 → BC-05 | Scope, Epoch | local |

| IC-18 ReleaseTelemetry | BC-16 → BC-18 | ReleaseId, Outcome | async |

Each 1.0 contract is copied unchanged into JSON. Candidate 1.1 adds optional LineageRef; no acceptance or compatibility claim. Local commands may use internal metadata rather than serialized envelope. CRQ-08-01 proposes review of new lineage edges and contracts; CRQ-08-02 proposes legal schedules, classification and independent data-quality evidence. CRQ-06-01–04 and CRQ-07-01–02 remain open. D01–D16 and GAP-A01–A13 remain open.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Need integration] --> B{Atomic financial invariant?}
 B -->|Yes| C[Local SQL transaction]
 B -->|No| D{Immediate answer required?}
 D -->|Yes| E[Bounded synchronous contract]
 D -->|No| F{Large scheduled dataset?}
 F -->|Yes| G[Manifested batch]
 F -->|No| H[Durable async event]
```

```mermaid
flowchart TD
 A[Retention review] --> B{Legal hold?}
 B -->|Yes| C[Preserve scoped records]
 B -->|No| D{Approved purpose and schedule?}
 D -->|Unknown| E[Escalate; block release]
 D -->|Yes| F{Expiry reached?}
 F -->|No| G[Retain with access limits]
 F -->|Yes| H[Delete or anonymize per policy]
 H --> I[Verify sinks and restore receipts]
```

Select the smallest integration mechanism that preserves semantics. Never split atomic authorization, balance and journal for a messaging preference. Evaluate privacy propagation before event-carried state transfer. For files use signed manifest, expected count, digest, sequence, atomic staging and duplicate-file identity. For CDC preserve source LSN, transaction boundary and schema version; do not infer a payment event from arbitrary row changes.

## 05 — Practical implementation examples and integrated laboratories

All snippets are authored excerpts, not compiled or executed. C# 14/.NET 10 ASP.NET Core uses scoped identity mapping and explicit contracts. EF Core transaction and Microsoft.Data.SqlClient procedure calls must share the same transaction where required; avoid retrying ambiguous commits without durable request lookup.

```csharp
public sealed record CommittedObligation(string EventId, string TenantId,
    string ObligationId, string? LineageRef = null);
public interface IObligationStore
{
    // Implementation atomically inserts inbox identity and obligation.
    Task ApplyOnceAsync(CommittedObligation message, CancellationToken ct);
}
public sealed class Consumer(IObligationStore store)
{
    public Task HandleAsync(CommittedObligation message, CancellationToken ct)
        => store.ApplyOnceAsync(message, ct);
}
```

Complete Service Bus message only after HandleAsync returns a durable result; compare hash on duplicate, reject changed content. Use managed identity with scoped sender/receiver, no shared connection strings. EF Core unique indexes must be enforced in SQL, not only checked in memory.

```sql
CREATE TABLE dbo.Inbox (
 TenantId uniqueidentifier NOT NULL,
 Consumer varchar(80) NOT NULL,
 EventId uniqueidentifier NOT NULL,
 PayloadHash binary(32) NOT NULL,
 AppliedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY (TenantId, Consumer, EventId)
);
CREATE TABLE dbo.Outbox (
 TenantId uniqueidentifier NOT NULL,
 EventId uniqueidentifier NOT NULL,
 Payload nvarchar(max) NOT NULL CHECK (ISJSON(Payload)=1),
 LeaseToken uniqueidentifier NULL,
 LeaseUntil datetime2 NULL,
 SentAt datetime2 NULL,
 PRIMARY KEY(TenantId, EventId)
);
```

Posting procedure must serialize current grant, revision proof, writer epoch, funds and idempotency; insert balanced journal, audit and outbox in one transaction. Inbox procedure uses unique key and transaction-local locking; duplicate same hash returns prior outcome, changed hash rejects. DDL alone does not enforce this. Relay claim and mark are compare-and-set operations with lease token and expiry; never hold SQL transaction during network send.

```json
{"$schema":"https://json-schema.org/draft/2020-12/schema","type":"object","required":["EventId","TenantId","ObligationId"],"properties":{"EventId":{"type":"string"},"TenantId":{"type":"string"},"ObligationId":{"type":"string"},"LineageRef":{"type":"string"}}}
```

Candidate IC-06/07/08 shape only; no universal schema. Record envelope version, producer identity, source transaction identifier, transformation digest and event time in governed metadata. Do not embed raw customer identity or proof in broker metadata.

```sql
-- Diagnostic against independently staged expected and observed sets.
SELECT COALESCE(e.TenantId,o.TenantId) AS TenantId,
       COALESCE(e.ObligationId,o.ObligationId) AS ObligationId
FROM ExpectedObligation e FULL OUTER JOIN ProviderObserved o
 ON e.TenantId=o.TenantId AND e.ObligationId=o.ObligationId
WHERE e.ObligationId IS NULL OR o.ObligationId IS NULL
 OR e.Currency<>o.Currency OR e.MinorUnits<>o.MinorUnits
 OR o.Outcome IS NULL OR o.Outcome<>'Confirmed';
```

Require unique keys, NOT NULL currency/amount, independent provider extraction completeness, cutoff/watermark and separate duplicate checks. A zero-row result without expected manifest is UNKNOWN. Reporting uses exact integer minor units grouped by currency; never sum mixed currencies. Reversal has new JournalId and original reference.

```csharp
// xUnit contract fixture outline; real fixture supplies isolated SQL container.
[Fact]
public async Task DuplicateDoesNotDuplicateEffect()
{
    await fixture.DeliverAsync(fixture.Event);
    await fixture.DeliverAsync(fixture.Event);
    Assert.Equal(1, await fixture.CountObligationsAsync());
}
```

Testcontainers SQL Server fixture must use production-compatible schema and verify positive control, changed hash, concurrent duplicates, crash after commit, stale grant and cross-tenant negative tests. NetArchTest/ArchUnitNET checks reporting cannot reference posting adapter. BenchmarkDotNet measures serialization only; k6 open-loop load tests offered/admitted/completed counts and raw latency histogram. OpenTelemetry excludes tenant/payment IDs as metric labels. Purview lineage import should carry source and target qualified names, process version and evidence pointer; no raw payload in catalog. Bicep/Terraform deployment examples must retain separate ownership; GitHub Actions/Azure DevOps run validator on PR, but release requires independent digest-bound approval.

## 06 — Enterprise banking scenarios

Trace synthetic tenant T1, intent I1 revision 2, proof P2, journal J1, event E1, obligation O1, provider reference X1, reconciliation run R1, report snapshot S1. Source identity mapping records ActorId; intent canonical hash includes currency and amount. Maker and checker differ; proof is revision-bound and consumed in posting transaction. Journal J1 commits with balance and outbox E1. Relay retries E1 unchanged; inbox consumes once. Provider timeout leaves O1 unknown until independent query confirms X1. R1 compares expected J1/O1 against provider source, not just settlement worker's claim. S1 includes reconciled watermark and manifest digest; report remains provisional if any expected ID missing.

| Column-level lineage | Transformation | Evidence |

|---|---|---|

| Identity issuer/subject → ActorId | Scoped registry lookup | Mapping version and audit receipt |

| Intent amount → journal minor units | Exact currency exponent, no floating point | Canonical request hash and journal ID |

| Intent revision → proof revision | Equality and current grant | Atomic transaction receipt |

| Journal ID → obligation ID | Deterministic association | Outbox payload digest |

| Provider reference → observed status | Versioned ACL mapping | Raw receipt digest and query scope |

| Journal amount + provider amount → reconciliation variance | Exact same-currency subtraction | Expected/observed manifests |

| Reconciliation run → report watermark | Approved cutoff and aggregation | Report digest and run ID |

```mermaid
flowchart LR
 J[Journal manifest] --> R[Independent comparison]
 X[Provider statement manifest] --> R
 R -->|Matched| T[Reconciled report]
 R -->|Missing or mismatch| Q[Exception queue]
 Q --> R
 R --> E[Protected evidence]
```

Replay preserves original event identity and source version; projection rebuild uses new consumer generation, not a new financial effect. Failover requires independently established former writer exclusion before epoch increment, reconcile acknowledged IDs and provider obligations before canary. Restore into quarantine, replay privacy deletion/hold receipts across SQL, caches, broker, exports and evidence policy; independently verify sink completeness before traffic. Never delete legally held journal facts blindly; separate identifying attributes and lawful retention. Reversal creates linked journal, new event and reconciliation obligation, preserving original history.

### Lineage relationship register

| ID | Source → target | Contract | Kind |

|---|---|---|---|

| LN-01 | DA-01 → DA-03 | IC-01 | data |

| LN-02 | DA-03 → DA-04 | IC-02 | data |

| LN-03 | DA-04 → DA-05 | IC-03 | data |

| LN-04 | DA-02 → DA-05 | IC-04 | data |

| LN-05 | DA-05 → DA-06 | IC-05 | data |

| LN-06 | DA-05 → DA-07 | IC-06 | data |

| LN-07 | DA-07 → DA-08 | IC-07 | data |

| LN-08 | DA-08 → DA-09 | IC-08 | data |

| LN-09 | DA-10 → DA-11 | IC-09 | data |

| LN-10 | DA-05 → DA-11 | IC-10 | data |

| LN-11 | DA-11 → DA-12 | IC-11 | data |

| LN-12 | DA-13 → DA-05 | IC-12 | control |

| LN-13 | DA-08 → DA-14 | IC-13 | data |

| LN-14 | DA-06 → DA-15 | IC-14 | data |

| LN-15 | DA-16 → DA-18 | IC-15 | control |

| LN-16 | DA-17 → DA-18 | IC-16 | control |

| LN-17 | DA-18 → DA-05 | IC-17 | control |

| LN-18 | DA-17 → DA-19 | IC-18 | data |

| LN-19 | DA-21 → DA-10 | CRQ-08-01 pending | data |

| LN-20 | DA-11 → DA-15 | CRQ-08-01 pending | data |

| LN-21 | DA-20 → DA-02 | CRQ-08-01 pending | data |

## 07 — Performance, security and operations

Inherited I: 1,200 peak rps, 2,000 stress, 30m eligible requests/month, 3m independently reconciled payments/month, 20% peak offered writes = 240/s. These denominators differ; do not multiply peak by month and call it accounting volume. 4ms CPU/request, .5 CPU replica at 65% gives 81.25 rps; 15/25 steady, 24/39 balanced zone-resilient replicas; rollout 33/52 processes. SQL peak 33×3+140=239, stress 52×3+140=296; 300 envelope leaves 1.33% stress reserve, 370 required for 20%. Additional consumers must fit independently measured pool and downstream budgets.

| Model | Calculation | Result |

|---|---|---|

| Broker ingress | 240×2 KiB/s | 480 KiB/s |

| Two subscriptions | 2×480 | 960 KiB/s egress |

| Combined traffic | 1440/1024 | 1.40625 MiB/s |

| Monthly payload (new I: one event per reconciled payment) | 3m×2 KiB | 5.72 GiB ingress |

| Monthly delivery payload | 2×5.72 | 11.44 GiB egress |

| Lineage metadata (new I: 256 bytes/event) | 3m×256/2^30 | 0.715 GiB/month |

| 12-month metadata (no compression) | 12×0.715 | 8.58 GiB |

| Retention cost (new I: S$0.10/GiB-month) | 8.58×0.10 | S$0.86/month at full year, storage only |

| Backlog recovery | 66000/(350−240) | 600 s |

| 60s zero-completion startup | 60+(66000+14400)/110 | 790.9 s |

| Cache outage | 960 reads/s − 250 safe fallback | 710 shed/degraded reads/s |

| Journal growth | 3m×12 KiB | 34.33 GiB/month |

| Evidence growth | 3m×2×1.5 KiB×1.2 | 10.30 GiB/month |

Consumer concurrency 8 and mean 40ms implies ideal 200/s; hypothetical safe 120/s per worker ×4=480, downstream cap 350. At 200/s capacity backlog grows 40/s. Little's Law uses stable throughput and mean residence time, not p95. New I: reconciliation arrival 240/s, mean lag 30s gives 7200 in-flight obligations; candidate freshness 60s requires measurement of oldest unprocessed source watermark, not merely last successful job. A 99.9% freshness target over 3m eligible records permits 3000 late records, never 3000 unexplained financial effects. Quality denominator must be independent expected IDs. Missing signal is unknown. Separate validity, accuracy, completeness, consistency, uniqueness, timeliness and integrity; schema validity does not prove correct amount.

Recovery inherited: 600 GiB at 100 MiB/s = 102.4min transfer; fixed 55min gives 157.4min. Candidate RTO 30/60/120 unresolved; RPO example 78s exceeds 60s candidate. At 240/s, 18720 potentially affected instructions, not proven missing. Warm path 53min illustrative. Common-mode identity, DNS, keys, network and evidence dependencies must be tested; no automatic promotion from monitoring alone.

Telemetry inherited stress: 950.4m requests/month, 468k classic histogram series at 30s scrape → 40.4352b samples/month; bounded labels and sampling, independent unsampled financial evidence. Monthly cost baseline S$27,807.46768, S$0.009269 per reconciled payment; new lineage storage delta is illustrative and excludes ingestion, operations, requests, replication and retention overlap. Do not add hypothetical storage to actual invoice. Finance owns invoice bridge.

Security: Entra scoped workload identities, private endpoints/DNS, Key Vault key recovery, SQL procedure-only posting grants, separate reconciliation reader and evidence writer, no broad shared identities. Encrypt transport and storage, minimize payload, classify at source, redact logs, verify actual access with positive and negative controls. Residency includes backups, replicas, telemetry, support access, provider transfers and catalog metadata. Legal review and contractual evidence are mandatory before deployment.

## 08 — Best practices and anti-patterns

Use explicit contract ownership, versioned glossary, immutable source receipts, independent expected-ID sets, bounded retries and replay isolation. Record data quality incidents with affected scope, detection time, impact, containment, remediation, independent verification and closure authority. Never treat missing records as zero, DLQ as archive, cache as ledger, CDC as domain event, schema registry as semantic assurance, provider acknowledgement as settlement, shared database access as integration, or data catalog as complete lineage. Avoid universal domain objects, uncontrolled exports, tenant IDs in metrics, and blanket retention. CRQ-08-01 and CRQ-08-02 require review; original requirements and contracts unchanged. Prior partial ADR metadata and correspondence checks remain limitations.

## 09 — Testing and validation

The following laboratory plan is authored, not executed. Each test requires synthetic fixtures, source manifest, scope, version, actual output and independent review.

| Lab | Fault / exercise | Acceptance evidence |

|---|---|---|

| LAB-08-01 | Duplicate delivery | One obligation per scoped EventId |

| LAB-08-02 | Changed hash | Reject same identity with changed payload |

| LAB-08-03 | Crash after publish | Duplicate safe, no lost outbox |

| LAB-08-04 | Crash after inbox commit | Redelivery no new effect |

| LAB-08-05 | Provider timeout | Unknown until independent query |

| LAB-08-06 | Contract evolution | Old/new consumer fixtures both directions |

| LAB-08-07 | Sequence gap | Quarantine or repair without silent skip |

| LAB-08-08 | DLQ redrive | Audited scope and stable identity |

| LAB-08-09 | Cross tenant | Zero forbidden reads/effects with positive control |

| LAB-08-10 | Revoked grant | No commit after serialization |

| LAB-08-11 | Reversal | Original immutable, new balanced journal |

| LAB-08-12 | Cache loss | Bounded fallback and preserved writes |

| LAB-08-13 | Backlog | Measure unique completion and oldest age |

| LAB-08-14 | Restore | All privacy/hold receipts before release |

| LAB-08-15 | Regional failover | Former writer exclusion and reconciliation |

| LAB-08-16 | Report lineage | Trace every expected ID to source and report |

| LAB-08-17 | File ingestion | Reject partial or duplicate manifest |

| LAB-08-18 | CDC schema drift | Stop or compatible version mapping |

| LAB-08-19 | Telemetry | No sensitive labels; missing signal unknown |

| LAB-08-20 | Evidence custody | Independent digest/scope verification |

| LAB-08-21 | Load | Offered/admitted/completed and SQL pool reserve |

E: `python3 validate-integration-data-governance.py` executed locally. Initial run detected three inherited empty evidence arrays (risk, notification, reporting); added explicitly proposed evidence requirements to new catalog only. Rerun: structural diagnostics empty, 12 negative fixtures passed, three arithmetic assertions passed, 22 release blockers (21 unresolved residency/retention plus unavailable independent verifier). Checks cover selected endpoint consistency, required-field equality, ownership, storage authority, quality presence and unsupported release. They do not establish full lineage graph semantics, actual schema compatibility, cryptographic evidence, runtime authority or legal compliance. No C# compilation, SQL execution, cloud deployment, benchmark, rendering or external reference verification performed.

## 10 — Production readiness checklist

All gates remain pending unless explicitly marked local structural check. Independent approval required.

- [ ] Owner and steward appointed for each asset
- [ ] Legal residency and cross-border review
- [ ] Approved retention and hold schedule
- [ ] Actual source inventory and classification scan
- [ ] Contract consumer compatibility evidence
- [ ] Transaction-local authorization and maker-checker tests
- [ ] Immutable journal and durable idempotency tests
- [ ] Outbox/inbox crash and replay tests
- [ ] Provider ambiguity and independent reconciliation
- [ ] Expected-ID completeness and report lineage
- [ ] Private connectivity and scoped identity tests
- [ ] SQL capacity and cache fallback evidence
- [ ] Queue recovery and zone-loss evidence
- [ ] Exclusive regional writer fencing
- [ ] Restore privacy quarantine and sink receipts
- [ ] Telemetry minimization and evidence custody
- [ ] Independent release approval bound to digest and scope
- [ ] All inherited mandatory debt and gaps resolved or formally governed without weakening invariants

## 11 — Architecture Decision Record — ADR-ARCH-008

**Status:** Proposed; no supersession. **Context:** Guide 03 C and Guide 04 context contracts require governed integration and lineage. **Decision:** retain SQL financial authority, use explicit versioned contracts, durable outbox/inbox, domain-owned data assets with federated governance and independent reconciliation. **Alternatives:** shared database integration (reject unrestricted access); universal enterprise model (reject semantic coupling); fully distributed writable ledgers (reject inherited constraints); governed context contracts (preferred candidate). **Consequences:** more metadata, stewardship and compatibility testing; bounded failure propagation; explicit unknown states; independent evidence costs. **Review triggers:** provider contract change, residency ruling, missed freshness or capacity objective, reconciliation mismatch, new source or consumer, retention expiry, recovery exercise. **Acceptance:** independent financial, privacy, architecture and operational owners review actual evidence. CRQ-08-01/02 proposed only. No inherited debt closed.

## 12 — Official references and further reading

Reference pointers (not newly retrieved or verified):
- DAMA International: https://www.dama.org/
- ISO standards catalog (38505-1, 8000, 25012): https://www.iso.org/standards.html
- Singapore PDPC: https://www.pdpc.gov.sg/
- MAS technology risk management: https://www.mas.gov.sg/regulation/guidelines
- Microsoft Purview: https://learn.microsoft.com/purview/
- Azure Service Bus: https://learn.microsoft.com/azure/service-bus-messaging/
- Azure SQL Managed Instance: https://learn.microsoft.com/azure/azure-sql/managed-instance/
- EF Core transactions: https://learn.microsoft.com/ef/core/saving/transactions
- Azure architecture patterns: https://learn.microsoft.com/azure/architecture/patterns/
- OpenAPI: https://spec.openapis.org/oas/latest.html
- AsyncAPI: https://www.asyncapi.com/docs/reference/specification/latest
- CloudEvents: https://cloudevents.io/
- JSON Schema: https://json-schema.org/
- Avro: https://avro.apache.org/
- Protocol Buffers: https://protobuf.dev/
- OpenTelemetry: https://opentelemetry.io/docs/
- Testcontainers: https://dotnet.testcontainers.org/
- BenchmarkDotNet: https://benchmarkdotnet.org/
- k6: https://grafana.com/docs/k6/latest/

### Next step — Guide 09: Evolutionary Architecture
Automate boundary and compatibility checks, fitness functions, dependency enforcement, incremental migrations, expand-contract, architecture drift detection and evidence-gated change. Preserve Guide 08 asset/lineage IDs, proposed contracts and unresolved legal/evidence gates. No knowledge assessment.

### Inherited identifier index (source snapshot, unchanged)
- requirements: BR-01, BR-02, BR-03, FR-01, FR-02, FR-03, FR-04, FR-05, FR-06, FR-07, FR-08, CON-01, CON-02, CON-03, CON-04, IF-01, IF-02, IF-03, DATA-01, DATA-02, DATA-03, OPS-01, OPS-02, OPS-03, OPS-04, ASM-01, ASM-02, ASM-03, QR-01, QR-02, QR-03, QR-04, QR-05, QR-06, QR-07, QR-08, QR-09, QR-10, QR-11, QR-12, QR-13, QR-14, QR-15, QR-16, QR-17, QR-18, QR-19, QR-20, QR-21, QR-22, QR-23, QR-24, QR-25, QR-26, QR-27, QR-28, QR-29, QR-30, QR-31, QR-32, SEC-001, SEC-002, SEC-003, SEC-004, SEC-005, SEC-006, SEC-007, SEC-008, SEC-009, SEC-010, SEC-011, SEC-012, SEC-013, SEC-014, SEC-015, SEC-016, SEC-017, SEC-018, SEC-019, SEC-020, SEC-021, SEC-022, SEC-023, SEC-024, SEC-025, SEC-026, SEC-027, SEC-028, SEC-029, SEC-030
- components: CMP-01, CMP-02, CMP-03, CMP-04, CMP-05, CMP-06, CMP-07, CMP-08, CMP-09, CMP-10, CMP-11, CMP-12
- contexts: BC-01, BC-02, BC-03, BC-04, BC-05, BC-06, BC-07, BC-08, BC-09, BC-10, BC-11, BC-12, BC-13, BC-14, BC-15, BC-16, BC-17, BC-18
- contracts: IC-01, IC-02, IC-03, IC-04, IC-05, IC-06, IC-07, IC-08, IC-09, IC-10, IC-11, IC-12, IC-13, IC-14, IC-15, IC-16, IC-17, IC-18
- relationships: REL-01, REL-02, REL-03, REL-04, REL-05, REL-06, REL-07, REL-08, REL-09, REL-10, REL-11, REL-12, REL-13, REL-14, REL-15, REL-16, REL-17, REL-18
- controls: CT-001, CT-002, CT-003, CT-004, CT-005, CT-006, CT-007, CT-008, CT-009, CT-010, CT-011, CT-012, CT-013, CT-014, CT-015, CT-016, CT-017, CT-018, CT-019, CT-020, CT-021, CT-022, CT-023, CT-024, CT-025, CT-026, CT-027, CT-028, CT-029, CT-030
- quality_attributes: QA-01, QA-02, QA-03, QA-04, QA-05, QA-06, QA-07, QA-08, QA-09, QA-10, QA-11, QA-12, QA-13, QA-14, QA-15, QA-16, QA-17, QA-18, QA-19, QA-20, QA-21, QA-22, QA-23, QA-24, QA-25, QA-26, QA-27, QA-28, QA-29, QA-30, QA-31, QA-32
- fitness_functions: FF01, FF02, FF03, FF04, FF05, FF06, FF07, FF08, FF09, FF10, FF11, FF12
- tests: RT-BR-01, RT-BR-02, RT-BR-03, RT-FR-01, RT-FR-02, RT-FR-03, RT-FR-04, RT-FR-05, RT-FR-06, RT-FR-07, RT-FR-08, RT-CON-01, RT-CON-02, RT-CON-03, RT-CON-04, RT-IF-01, RT-IF-02, RT-IF-03, RT-DATA-01, RT-DATA-02, RT-DATA-03, RT-OPS-01, RT-OPS-02, RT-OPS-03, RT-OPS-04, RT-ASM-01, RT-ASM-02, RT-ASM-03, RT-QR-01, RT-QR-02, RT-QR-03, RT-QR-04, RT-QR-05, RT-QR-06, RT-QR-07, RT-QR-08, RT-QR-09, RT-QR-10, RT-QR-11, RT-QR-12, RT-QR-13, RT-QR-14, RT-QR-15, RT-QR-16, RT-QR-17, RT-QR-18, RT-QR-19, RT-QR-20, RT-QR-21, RT-QR-22, RT-QR-23, RT-QR-24, RT-QR-25, RT-QR-26, RT-QR-27, RT-QR-28, RT-QR-29, RT-QR-30, RT-QR-31, RT-QR-32, RT-SEC-001, RT-SEC-002, RT-SEC-003, RT-SEC-004, RT-SEC-005, RT-SEC-006, RT-SEC-007, RT-SEC-008, RT-SEC-009, RT-SEC-010, RT-SEC-011, RT-SEC-012, RT-SEC-013, RT-SEC-014, RT-SEC-015, RT-SEC-016, RT-SEC-017, RT-SEC-018, RT-SEC-019, RT-SEC-020, RT-SEC-021, RT-SEC-022, RT-SEC-023, RT-SEC-024, RT-SEC-025, RT-SEC-026, RT-SEC-027, RT-SEC-028, RT-SEC-029, RT-SEC-030
- threats: TH-001, TH-002, TH-003, TH-004, TH-005, TH-006, TH-007, TH-008, TH-009, TH-010, TH-011, TH-012, TH-013, TH-014, TH-015, TH-016, TH-017, TH-018, TH-019, TH-020, TH-021, TH-022, TH-023, TH-024, TH-025, TH-026, TH-027, TH-028, TH-029, TH-030
- security_evidence: EV-001, EV-002, EV-003, EV-004, EV-005, EV-006, EV-007, EV-008, EV-009, EV-010, EV-011, EV-012, EV-013, EV-014, EV-015, EV-016, EV-017, EV-018, EV-019, EV-020, EV-021, EV-022, EV-023, EV-024, EV-025, EV-026, EV-027, EV-028, EV-029, EV-030
- security_tests: TS-001, TS-002, TS-003, TS-004, TS-005, TS-006, TS-007, TS-008, TS-009, TS-010, TS-011, TS-012, TS-013, TS-014, TS-015, TS-016, TS-017, TS-018, TS-019, TS-020, TS-021, TS-022, TS-023, TS-024, TS-025, TS-026, TS-027, TS-028, TS-029, TS-030, TS-031, TS-032, TS-033, TS-034, TS-035, TS-036, TS-037, TS-038, TS-039, TS-040, TS-041, TS-042, TS-043, TS-044, TS-045, TS-046, TS-047, TS-048, TS-049, TS-050
- debt: D01, D02, D03, D04, D05, D06, D07, D08, D09, D10, D11, D12, D13, D14, D15, D16
- gaps: GAP-A01, GAP-A02, GAP-A03, GAP-A04, GAP-A05, GAP-A06, GAP-A07, GAP-A08, GAP-A09, GAP-A10, GAP-A11, GAP-A12, GAP-A13
- adrs: ADR-ARCH-001, ADR-ARCH-002, ADR-ARCH-003, ADR-ARCH-004, ADR-ARCH-005, ADR-CLOUD-001, ADR-CLOUD-002, ADR-CLOUD-003, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-006, ADR-CLOUD-007, ADR-CLOUD-008, ADR-CLOUD-009, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-012, ADR-CLOUD-013, ADR-CLOUD-014, ADR-CLOUD-015, ADR-SEC-001, ADR-SEC-002, ADR-SEC-003, ADR-SEC-004, ADR-SEC-005, ADR-SEC-006, ADR-SEC-007, ADR-SEC-008, ADR-SEC-009, ADR-SEC-010, ADR-SEC-011, ADR-SEC-012, ADR-SEC-013, ADR-SEC-014, ADR-SEC-015, ADR-ARCH-006
- views: VIEW-01, VIEW-02, VIEW-03, VIEW-04, VIEW-05, VIEW-06, VIEW-07, VIEW-08, VIEW-09, VIEW-10, VIEW-11, VIEW-12, VIEW-13, VIEW-14, VIEW-15, VIEW-16, VIEW-17, VIEW-18, VIEW-19, VIEW-20
- viewpoints: VP-01, VP-02, VP-03, VP-04, VP-05, VP-06, VP-07, VP-08, VP-09, VP-10, VP-11, VP-12, VP-13, VP-14, VP-15, VP-16, VP-17, VP-18, VP-19, VP-20
