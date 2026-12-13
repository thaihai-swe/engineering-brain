# Guide 12 — Enterprise Privacy & Data Governance Decision Guide

Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-012 | December 2026

**Baseline:** C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 compatibility 160, Redis, Kafka and Azure Service Bus. All examples use synthetic data. This is engineering guidance, not legal advice or a certification of compliance. Counsel and the data protection officer (DPO) must determine applicable law, exemptions, banking secrecy and retention schedules for each legal entity and processing purpose. No knowledge assessment; laboratories are engineering verification exercises.

## 01 — Core principles and mental models

Privacy concerns the effects of processing information about people, not just unauthorized disclosure. A perfectly encrypted marketing dataset can still violate purpose limitation. Governance assigns decision rights, accountability and evidence to the entire lifecycle. Security protects confidentiality, integrity and availability; privacy additionally constrains legitimate processing. Financial correctness constrains both: deleting an accounting obligation is not an acceptable privacy implementation.

### Principles and invariants

| Principle | Engineering translation | Evidence |
|---|---|---|
| Privacy by design | Threat model before selecting storage and events | Reviewed DPIA and data flow |
| Privacy by default | Optional analytics disabled; minimal response DTO | Default configuration tests |
| Purpose limitation | Explicit purpose per access, not generic consent | Policy revision and decision receipt |
| Data minimization | Collect only justified attributes; no raw PII in events | Schema and payload tests |
| Accuracy | Correct source record and propagate correction | Version and lineage acknowledgments |
| Storage limitation | Record-specific expiry and holds | Approved retention schedule |
| Accountability | Named owner, steward, processor and reviewer | Governance register |
| Transparency | Explain uses, recipients and rights | Versioned notice |
| Least privilege | Purpose-bound reads and controlled exports | Negative access tests |
| Financial integrity | Preserve required postings and proof | Independent reconciliation |

Personal data includes information relating to an identifiable individual, including indirect identifiers and linked pseudonyms. PII is a useful engineering label, not a universal statutory definition. A transaction ID, device ID, IP address, employee ID or precise location can become identifying in context. Sensitive categories under GDPR Article 9 are a distinct legal classification; financial sensitivity alone does not make every account balance Article 9 data. Treat bank identifiers, authentication data, biometrics and vulnerability information according to their specific risks and obligations.

Invariants: (1) all subject identities scoped by tenant; (2) each processing purpose has an approved basis; (3) no optional PII in immutable financial facts; (4) no arbitrary user-driven erasure of required records; (5) holds and deletion serialize; (6) a deletion blocks new optional writes; (7) stale messages cannot resurrect data; (8) deletion completion requires evidence from every registered sink; (9) backups remain isolated until deletion history is replayed; (10) no raw personal data in routine telemetry; (11) consent withdrawal is purpose-specific; (12) exports respect jurisdiction and recipient restrictions; (13) financial effects remain unchanged by profile deletion; (14) audit evidence itself is classified and retained only as justified.

### Ownership and stewardship

The controller determines purposes and means; a processor acts on documented instructions (GDPR terminology). Singapore PDPA uses organisation and data intermediary concepts that are not exact equivalents. A business owner approves purpose, quality targets and retention; a steward maintains the catalogue and definitions; custodians implement controls; DPO/privacy counsel assess legality; security controls access; independent reconciliation validates accounting; internal audit checks evidence. A cloud provider contract does not transfer the bank's accountability. Joint controllers, sub-processors and data intermediaries require explicit contractual and operational responsibilities.

| Classification | Example | Default handling |
|---|---|---|
| Public | Approved product brochure | Publish only approved revision |
| Internal | Nonpersonal operational procedure | Employee scoped access |
| Confidential | Customer correspondence | Encryption, restricted access, no public exports |
| Restricted | Identity documents, bank account linkage | Strong assurance, field-level controls, explicit retention |
| Credential/key material | Tokens, private keys | Separate secrets or key authority, never catalogue values |

Classification is multidimensional: personal/nonpersonal, sensitivity, jurisdiction, purpose, retention and contractual restrictions. Derived data inherits restrictions until an approved transformation demonstrates otherwise. A catalogue records asset metadata, not copies of sensitive values.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart TD
  U[Customer] --> A[Identity and purpose enforcement]
  A --> P[Mutable personal profile vault]
  A --> F[Financial authority]
  F --> L[Minimal financial postings and evidence]
  P --> O[Privacy lifecycle outbox]
  O --> C[Cache and projection consumers]
  O --> X[Processor deletion workflow]
  G[Governance catalogue and policy] --> A
  G --> O
  H[Legal hold authority] --> P
  L --> R[Independent reconciliation]
  B[Isolated immutable backups] --> Q[Quarantined restore]
  Q --> O
```

### 2.1 Governance architecture, discovery and lineage

Build an asset register with stable asset ID, owner, schema, classification, data subjects, tenant key, approved purpose, basis, source, recipients, processor, region, retention trigger, retention duration, deletion method, hold authority, backup dependencies, access review and evidence endpoint. Catalogue and metadata lineage are complementary: business glossary defines what a customer is; technical lineage traces which tables, streams and transformations contain customer-derived fields. Track column-level lineage where practical and manual declarations for unsupported connectors. Discover with schema inspection, approved classifiers and bounded synthetic or authorized samples. Scans are privileged processing: use read-only identities, isolate scan output, redact samples, monitor access and expire scan results. False positives and false negatives require stewardship; a negative classifier result is not proof of absence.

Example inventory:

| Asset | Purpose / owner | Location | Lifecycle | Verification |
|---|---|---|---|---|
| Profile.Contact | Service communication / customer owner | SG cell SQL | Delete when no applicable basis or hold | No accessible value |
| MarketingPreference | Optional campaigns / marketing | SG cell SQL | Stop on withdrawal; retain minimal suppression evidence as justified | No new campaigns |
| PaymentPosting | Accounting / ledger owner | Approved finance region | Approved statutory schedule | Exact signed legs |
| SubjectLink | KYC and rights resolution / compliance | Restricted vault | Separately justified retention | Restricted lookup |
| Redis profile cache | Derived service view / platform | Same cell | Short TTL plus invalidation | Version floor |
| Kafka profile topic | Projection update / integration | Approved cluster | Segment retention and tombstones | Consumer checkpoint plus inventory |
| DLQ | Failed delivery / operations | Approved namespace | Bounded triage and purge | DLQ age and count |
| Restore archive | Recovery / custody | Approved recovery region | Immutable expiry | Restore drill and suppression replay |

Data quality dimensions: completeness, validity, accuracy, consistency, uniqueness, timeliness. Quality does not justify collecting excessive data. Correct at source and emit a minimal revision event; never silently rewrite historical postings. Define data contracts with schema ownership, allowable fields, purpose, compatibility and expiry. A new sink requires registration and deletion capability before activation. Unknown sinks block full completion.

### 2.2 GDPR and Singapore PDPA mapping

References: [GDPR official text](https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/), [Singapore PDPA](https://sso.agc.gov.sg/Act/PDPA2012), [MAS Notice 626 landing page](https://www.mas.gov.sg/regulation/notices/notice-626). Review current operative notices, not superseded PDFs. Banking secrecy (Singapore Banking Act section 47 and applicable exceptions), AML/CFT, sanctions, disputes, tax and other record rules may constrain deletion and disclosure. No universal five- or seven-year retention rule is assumed here; derive the exact record class, trigger and duration from the applicable instrument. A legal hold is scoped and reviewed, not an indefinite blanket exception.

| Topic | GDPR | Singapore PDPA | Control |
|---|---|---|---|
| Basis | Art 6 bases; Art 9 additional conditions where applicable | Consent, deemed consent and statutory exceptions | Approved purpose/basis registry |
| Minimization | Art 5 | Purpose and extent, notification | Minimal DTO and event contracts |
| Design | Art 25 | Protection and accountability obligations | Privacy defaults and reviews |
| Access | Art 15 | s21 and exceptions | Verified request and redacted response |
| Correction | Art 16 | s22 | Source correction and propagation |
| Erasure | Art 17 grounds and exceptions | s25 retention limitation, not identical general erasure right | Class-specific decision |
| Withdrawal | Art 7(3) | s16 subject to law | Stop affected use; assess remaining bases |
| Retention | Art 5(1)(e) | s25 | Trigger-based schedule |
| Transfers | Chapter V | s26 comparable protection requirements | Transfer register and approved safeguards |
| Risk assessment | Art 35 DPIA for qualifying high-risk processing | Accountability and risk-based protection | DPIA/PIA process |
| Breach | Arts 33–34 | Part 6A and regulations | Jurisdiction-specific notification clocks |

GDPR rights requests generally require response within one month; permitted extensions of up to two further months require timely notice and justification. PDPA access/correction procedures generally require a written update within 30 days if unable to respond within that period; verify applicable regulations and exemptions. GDPR supervisory notification for qualifying breaches generally within 72 hours of awareness where feasible; Singapore notifiable breaches require PDPC notification as soon as practicable and no later than three calendar days after determination, with affected-person notification as applicable. Separate determination, awareness, notification and remediation timestamps. These are not interchangeable service-level timers.

Consent must be specific and informed where relied upon, freely given under GDPR and withdrawable. Store purpose, notice version, timestamp, evidence reference, actor, status and revision. Never use marketing consent as the basis for mandatory AML records. Do not automatically switch legal bases after withdrawal to evade rights. A new purpose needs assessment before processing. Consent is not authentication or authorization. Purpose-bound access uses trusted application context and current policy, not a user-supplied arbitrary string.

### 2.3 Residency, sovereignty and cross-border transfer

Residency describes where data is stored or processed; sovereignty concerns applicable jurisdiction and governmental/legal authority. Cross-border access includes remote support, telemetry, identity services, backups, key custody, CDN, vendors and failover, not just primary database location. GDPR Chapter V mechanisms include adequacy, appropriate safeguards such as SCCs and limited derogations, with transfer assessment where required. PDPA requires comparable protection in accordance with prescribed rules. Neither implies a universal prohibition on overseas processing. Maintain recipient, purpose, country, onward transfer, contractual safeguard, risk assessment, expiry and approving owner. Azure region selection alone is insufficient evidence. A failover destination must be approved before incidents; if not, stop affected processing rather than silently export.

```mermaid
flowchart LR
  S[Source region] --> G{Transfer policy}
  G -->|Approved purpose and recipient| E[Authorized destination]
  G -->|Unknown or expired| D[Block and review]
  E --> V[Verify onward transfers and retention]
```

### 2.4 Retention, legal holds and DSAR

Define retention by record type and trigger (account closure, transaction completion, dispute resolution), not last database update. Compute eligibility from all applicable active obligations; apply the latest required minimum date, but also respect maximum permissible retention and resolve conflicts explicitly. Unknown basis or hold status blocks automated destruction, raises a deadline-bound review and restricts unrelated processing. A hold applies to exact record scope, reason, issuer, start, review and release approval. Do not place unrelated optional marketing fields under an account-wide hold merely for convenience. A newly asserted hold cannot resurrect previously lawfully deleted data; record the outcome.

Rights workflow: receive request; authenticate proportionately; resolve subject across tenants and aliases; deduplicate; inventory all relevant processors; evaluate legal exceptions and rights of others; assemble response in isolated storage; redact third-party data; deliver via verified channel; expire export; retain minimal decision evidence. Separate request receipt, approval, execution and completion. Avoid asking for more identity documents than necessary. Do not reveal whether an unrelated account exists. Record partial refusals and retained categories with approved rationale. A request must not itself authorize financial changes.

```mermaid
stateDiagram-v2
  [*] --> Received
  Received --> Verified
  Verified --> Assessed
  Assessed --> Review: Unknown basis or hold
  Review --> Assessed
  Assessed --> Approved: Eligible scope
  Approved --> BlockedWrites
  BlockedWrites --> Propagating
  Propagating --> Propagating: Retry or reconcile
  Propagating --> Completed: All required evidence
  Assessed --> Retained: Approved exception
```

### 2.5 Privacy-preserving transformations

Tokenization replaces identifiers with opaque references; reversible mapping belongs in a separately controlled token vault. Use random purpose-scoped tokens to prevent needless cross-dataset linkage; preserve stable financial IDs where legally required. Pseudonymization separates identifying information from records but remains personal data when linkage is possible. Hashing predictable IDs is not anonymization; keyed HMAC reduces guessing by those without the key but retains linkage and key risk. Encryption protects confidentiality and remains reversible. Masking is a presentation control. Anonymization requires assessment of reasonably likely identification means, auxiliary data, singling out, linkability and inference. Reassess after new releases or external datasets. Do not conduct re-identification against real people without explicit lawful authorization.

k-anonymity groups records by quasi-identifiers; each equivalence class must contain at least k records. A class of 10 all sharing one diagnosis still leaks the diagnosis. l-diversity and t-closeness address some attribute-disclosure issues but do not provide universal privacy guarantees. Generalization and suppression change utility and bias. Use synthetic fixtures to evaluate risk. Differential privacy (DP) constrains how much an output distribution changes when one individual's contribution changes: Pr[M(D) in S] <= exp(epsilon) Pr[M(D') in S] + delta. Specify user-level versus event-level adjacency, bound contribution, choose privacy budget, compose repeated releases and use a vetted library. For sensitivity 1 and epsilon .5, Laplace scale 2 and standard deviation sqrt(8) ≈ 2.83. Ten pure-DP releases at .5 each compose to at most epsilon 5 by basic composition. Never add noise to statutory accounting or reconciliation totals. DP is for separate analytical products, not authoritative financial records. See NIST SP 800-226.

### 2.6 Microsoft Purview, DLP and access governance

As of the retrieved December 2026 Microsoft documentation, Unified Catalog and classic Purview data governance capabilities are being retired; new governance accounts cannot be created and existing capabilities are in maintenance mode through November 12, 2027. See [Unified Catalog](https://learn.microsoft.com/en-us/purview/unified-catalog) and its linked retirement guidance. Do not initiate a new dependency on retiring capabilities. Inventory current integrations, export metadata and lineage through supported mechanisms, preserve classifications and ownership, evaluate supported successor products and test migration completeness. This does not establish retirement of all Microsoft Purview compliance or DLP products. DLP inspects supported channels and applies policy (audit, warn, block); verify coverage, licensing and exceptions. Data Map scanning is not itself universal DLP. Use sensitivity labels, access reviews, restricted exports, managed identities, egress controls, encryption and separate catalogue access. Test actual channels including clipboard, downloads, email, object storage and support tooling where supported. Avoid storing full matched sensitive strings in alerts.

### 2.7 PIA, DPIA and LINDDUN

A PIA records data flows, necessity, alternatives, impacted people, harm, safeguards and residual risk. GDPR Art 35 DPIA is required for qualifying high-risk processing; consult DPO and assess prior consultation obligations if high residual risk remains. Review after new inference, linkage, recipients, regions or scale. LINDDUN complements STRIDE by considering privacy harms from even authorized flows.

| LINDDUN | Example | Mitigation / test |
|---|---|---|
| Linking | Shared marketing and KYC identifiers | Purpose-scoped tokens; no shared join key |
| Identifying | Rare demographics in published report | Suppression and approved privacy evaluation |
| Non-repudiation | Permanent evidence of unrelated behavior | Minimize evidence, scope justified financial audit |
| Detecting | Endpoint reveals existence of customer | Uniform external errors |
| Data disclosure | Raw PII in dead-letter messages | Reference-only events, restricted DLQ |
| Unawareness | Hidden secondary analytics | Notice and purpose registry |
| Non-compliance | Expired retention exception | Automated review and escalation |

Record risk ID, data flow, adverse effect, affected population, likelihood, impact, controls, owner, validation, residual risk, review date. Risk scoring is ordinal, not a measured probability. Hard gates include unauthorized transfer, unbounded retention, deletion of required records and unverified restore. Example DPIA: transaction enrichment for marketing uses optional profile plus payment categories. Alternatives: coarse anonymous aggregate or opt-in limited features. Residual inference risk requires independent review; reject raw transaction exports by default.

### 2.8 Distributed deletion, Kafka, Service Bus and Redis

Delete at authoritative source and atomically increment a monotonic subject revision with a minimal outbox event. Every write and consumer checks current policy/revision; an eventually delivered tombstone alone cannot prevent stale writes. Consumers must serialize their own projection updates against the deletion floor; a cross-service read of the floor followed by an unguarded write has a race. Use local durable tombstone and inbox, revision-aware compare-and-set and reconciliation. For strict no-disclosure after source commit, read current authority in a transactionally coherent boundary or deny until downstream revocation has been verified; an asynchronous cache cannot guarantee instantaneous global deletion. Use an epoch scoped to subject and recovery generation. Never reuse erased subject IDs. Keep suppression evidence minimal and purpose-limited, not forever by default; its retention must cover replay and restore horizons, or old datasets must become unrecoverable/unservable.

```mermaid
sequenceDiagram
  participant S as SQL authority
  participant O as Outbox relay
  participant C as Projection
  participant R as Redis
  S->>S: Block profile and increment revision
  S->>S: Delete optional PII and insert outbox
  O->>C: Delete subject revision 8
  C->>C: Persist tombstone and inbox
  C->>R: Invalidate derived cache
  C-->>S: Verified sink receipt
  O->>C: Delayed update revision 7
  C->>C: Reject obsolete revision
```

Kafka compaction retains latest keyed values eventually; a null value tombstone is a deletion marker, not an immediate physical purge. Segment rolls, cleaning eligibility, consumer lag, tiered storage, backups and tombstone retention all matter. Configure retention for the purpose and verify old segment disappearance; never promise per-message deletion in an append-only topic. Use reference-only events and fetch authorized current data instead. Azure Service Bus TTL is not a complete erasure mechanism: expired messages can dead-letter, and DLQ messages do not honor TTL. Inventory subscriptions, scheduled/deferred messages, DLQs, forwarded entities and external copies; use controlled drain and purge procedures, not destructive namespace-wide deletion for a single request. Stable message ID deduplication has bounded broker windows; durable consumer receipts are separate. Redis TTL, DEL and UNLINK do not remove snapshots, replicas or client memory. UNLINK frees values asynchronously. Use short TTL plus revision gates and authoritative denial, not cache invalidation as sole privacy boundary.

### 2.9 Financial records, immutable backups and regional recovery

Do not embed names, addresses, email or identity documents in immutable financial postings unless legally required and explicitly designed for that lifetime. Keep accounting amounts, currency, accounts, instruction IDs, approvals and external settlement references sufficient to reconstruct required obligations. Even opaque account IDs may be personal data. Retain required linkage in a separate restricted vault where necessary; do not call the remaining dataset anonymous. SQL Ledger provides tamper-evident history with independent digests; never put erasable profile values in ledger history. Corrections to accounting use compensating entries and independent reconciliation, not deletion of valid postings. Cryptographic erasure only applies when all relevant keys and copies are irrecoverable and no retention obligation requires access. Shared keys, cached DEKs, exports and backups undermine that claim.

Immutable backups require documented expiry, access isolation and restore-time suppression. Restore in quarantine; retrieve independently retained current holds, deletion journal, policy and authority epoch; apply current suppression; verify required financial data and exact postings; invalidate caches and rebuild projections; verify permitted regions; then reopen with independent approval. A backup restored to yesterday can reintroduce deleted profiles and revoke newer consent changes. If current journal is unavailable, do not serve restored personal data. A regional traffic switch does not fence the old writer.

```mermaid
flowchart TD
  B[Historical backup] --> Q[Quarantine restore]
  J[Independent current privacy journal] --> Q
  Q --> V[Replay suppression and current holds]
  V --> R[Reconcile financial records]
  R --> F{Current authority verified}
  F -->|Yes| A[Controlled reopening]
  F -->|No| X[Remain isolated]
```

## 03 — Capability comparison matrices

| Mechanism | Reversible | Primary use | Limitation |
|---|---|---|---|
| Random token | With vault | Purpose-scoped linkage | Vault compromise |
| HMAC pseudonym | Not directly | Stable keyed linkage | Key and inference risk |
| AEAD | With key | Confidential fields | Not anonymity |
| Masking | Source remains | Restricted display | Inference and base access |
| Generalization | Usually lossy | Analytical release | Utility and linkage risk |
| k-anonymity | Usually lossy | Equivalence-class analysis | Attribute disclosure |
| Differential privacy | Statistical output | Approved aggregates | Budget and utility tradeoff |
| Physical deletion | Not by normal access | Eligible mutable data | Backups and copies |
| Crypto-erasure | Intended irreversible | Dedicated key scope | Key copies, legal obligations |
| SQL Ledger | Historical integrity | Financial evidence | Cannot prove business correctness |

| Store | Deletion mechanism | Evidence | Caveat |
|---|---|---|---|
| SQL mutable table | Transactional DELETE | Row absence and journal | Log and backups |
| Temporal/history table | Governed history lifecycle | History inspection | Current delete insufficient |
| Redis | UNLINK/DEL and TTL | Key absence, floor | Races, persistence |
| Kafka | Tombstone plus retention | Segment and sink evidence | Eventual compaction |
| Service Bus | Controlled consume/purge | Queue/DLQ inventory | TTL not DLQ expiry |
| Immutable archive | Expiry or authorized key destruction | Inventory and restore test | Holds and dependencies |
| Vendor SaaS | Contractual deletion request | Scoped processor receipt | Subprocessor copies |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Record and purpose inventory] --> B{Required legal or business retention?}
  B -->|Unknown| R[Restrict and seek review]
  B -->|Yes| C[Retain minimum required scope]
  B -->|No| H{Active hold?}
  H -->|Yes| C
  H -->|No| D[Block new writes and delete]
  D --> S{All sinks verified?}
  S -->|No| P[Pending propagation]
  S -->|Yes| E[Record scoped completion]
```

Selection rules: choose separate PII vault when financial records have a longer lifetime than optional profile; use direct SQL transaction for local erasure; durable workflow for multiple processors; separate immutable evidence without payload; use random purpose-specific token rather than universal cross-domain ID; use reviewed DP library only for statistics; choose region isolation if transfer approval is absent. If the requested rights operation conflicts with record obligations, perform field-level assessment rather than blanket refusal. If an export contains another person's information, review/redact rather than return the full joined record. Require a new policy version whenever purpose, recipient or retention changes.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment and scope

Use an isolated SQL Server 2022 developer instance, .NET 10 SDK, Redis test instance, and synthetic identities. Do not expose these examples publicly. Create `PrivacyLab.Api` (web), `PrivacyLab.Tests` (xUnit), add Microsoft.EntityFrameworkCore.SqlServer 10.x, Microsoft.Data.SqlClient, Microsoft.AspNetCore.Authentication.JwtBearer 10.x and StackExchange.Redis. Select approved patched versions and lock dependencies following Guide 10. Use a development secret provider; in Azure use explicit managed identity and restricted SQL users from Guide 07. The core below covers optional contact data only; KYC linkage and required financial facts are separate. The authorized erasure decision is a trusted officer input, not an API user claim. Real legal policy evaluation, rights verification and maker-checker case approval are extensions, not implicit guarantees.

### Lab B — SQL authoritative lifecycle

Run as a lab database owner in a new database. All modifying procedures own their transactions; callers must not use ambient or implicit transactions. The subject row is the serialization point. An erased subject cannot be reactivated by this model. Legal hold in this lab applies to the optional profile scope only. Production holds require separate case IDs and approval evidence.

```sql
CREATE DATABASE PrivacyDecisionLab;
GO
USE PrivacyDecisionLab;
GO
CREATE TABLE dbo.SubjectGate(
 TenantId int NOT NULL, SubjectId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL DEFAULT 0 CHECK(Revision>=0),
 Erased bit NOT NULL DEFAULT 0, Hold bit NOT NULL DEFAULT 0,
 RetainUntil datetime2(3) NOT NULL,
 PRIMARY KEY(TenantId,SubjectId)
);
CREATE TABLE dbo.Profile(
 TenantId int NOT NULL, SubjectId uniqueidentifier NOT NULL,
 Contact nvarchar(320) NOT NULL,
 PRIMARY KEY(TenantId,SubjectId),
 FOREIGN KEY(TenantId,SubjectId) REFERENCES dbo.SubjectGate(TenantId,SubjectId)
);
CREATE TABLE dbo.EraseReceipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SubjectId uniqueidentifier NOT NULL, Revision bigint NOT NULL,
 CompletedLocalUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,RequestId),
 FOREIGN KEY(TenantId,SubjectId) REFERENCES dbo.SubjectGate(TenantId,SubjectId)
);
CREATE TABLE dbo.PrivacyOutbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, SubjectId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL, CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 UNIQUE(TenantId,SubjectId,Revision)
);
CREATE TABLE dbo.RequiredSink(
 SinkId varchar(40) NOT NULL PRIMARY KEY
);
INSERT dbo.RequiredSink VALUES('projection'),('cache');
CREATE TABLE dbo.SinkEvidence(
 EventId uniqueidentifier NOT NULL REFERENCES dbo.PrivacyOutbox(EventId),
 SinkId varchar(40) NOT NULL REFERENCES dbo.RequiredSink(SinkId),
 VerifiedUtc datetime2(3) NULL,
 PRIMARY KEY(EventId,SinkId)
);
GO
CREATE OR ALTER PROCEDURE dbo.WriteProfile
 @TenantId int,@SubjectId uniqueidentifier,@Contact nvarchar(320),@ExpectedRevision bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Invalid transaction context',1;
 BEGIN TRY
  BEGIN TRAN;
  UPDATE dbo.SubjectGate SET Revision=Revision+1
   WHERE TenantId=@TenantId AND SubjectId=@SubjectId AND Erased=0
     AND Hold=0 AND Revision=@ExpectedRevision;
  IF @@ROWCOUNT<>1 THROW 51001,'Profile unavailable or stale',1;
  UPDATE dbo.Profile SET Contact=@Contact WHERE TenantId=@TenantId AND SubjectId=@SubjectId;
  IF @@ROWCOUNT=0 INSERT dbo.Profile VALUES(@TenantId,@SubjectId,@Contact);
  COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.SetHold
 @TenantId int,@SubjectId uniqueidentifier,@Hold bit
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Invalid transaction context',1;
 UPDATE dbo.SubjectGate SET Hold=@Hold, Revision=Revision+1
 WHERE TenantId=@TenantId AND SubjectId=@SubjectId AND Erased=0;
 IF @@ROWCOUNT<>1 THROW 51002,'Subject unavailable',1;
END;
GO
CREATE OR ALTER PROCEDURE dbo.EraseProfile
 @TenantId int,@SubjectId uniqueidentifier,@RequestId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Invalid transaction context',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @rev bigint,@erased bit,@hold bit,@until datetime2(3),@old uniqueidentifier;
  -- Lock request identity, including absence, before subject lock.
  SELECT @old=SubjectId FROM dbo.EraseReceipt WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND RequestId=@RequestId;
  IF @old IS NOT NULL
  BEGIN
   IF @old<>@SubjectId THROW 51003,'Request identity conflict',1;
   COMMIT;
   SELECT Revision FROM dbo.EraseReceipt WHERE TenantId=@TenantId AND RequestId=@RequestId;
   RETURN;
  END;
  SELECT @rev=Revision,@erased=Erased,@hold=Hold,@until=RetainUntil
  FROM dbo.SubjectGate WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND SubjectId=@SubjectId;
  IF @rev IS NULL THROW 51002,'Subject unavailable',1;
  IF @erased=0
  BEGIN
   IF @hold=1 OR @until>SYSUTCDATETIME() THROW 51004,'Retention review required',1;
   SET @rev=@rev+1;
   UPDATE dbo.SubjectGate SET Revision=@rev,Erased=1 WHERE TenantId=@TenantId AND SubjectId=@SubjectId;
   DELETE dbo.Profile WHERE TenantId=@TenantId AND SubjectId=@SubjectId;
   DECLARE @event uniqueidentifier=NEWID();
   INSERT dbo.PrivacyOutbox(EventId,TenantId,SubjectId,Revision) VALUES(@event,@TenantId,@SubjectId,@rev);
   INSERT dbo.SinkEvidence(EventId,SinkId) SELECT @event,SinkId FROM dbo.RequiredSink;
  END;
  INSERT dbo.EraseReceipt(TenantId,RequestId,SubjectId,Revision) VALUES(@TenantId,@RequestId,@SubjectId,@rev);
  COMMIT;
  SELECT @rev AS Revision;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadProfile
 @TenantId int,@SubjectId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 SELECT p.Contact,g.Revision FROM dbo.Profile p JOIN dbo.SubjectGate g
 ON p.TenantId=g.TenantId AND p.SubjectId=g.SubjectId
 WHERE g.TenantId=@TenantId AND g.SubjectId=@SubjectId AND g.Erased=0 AND g.Hold=0;
END;
GO
CREATE ROLE profile_writer;
CREATE ROLE privacy_officer;
CREATE ROLE hold_officer;
GRANT EXECUTE ON dbo.WriteProfile TO profile_writer;
GRANT EXECUTE ON dbo.EraseProfile TO privacy_officer;
GRANT EXECUTE ON dbo.SetHold TO hold_officer;
-- ReadProfile requires additional trusted subject authorization in the API.
CREATE ROLE profile_reader;
GRANT EXECUTE ON dbo.ReadProfile TO profile_reader;
GO
INSERT dbo.SubjectGate(TenantId,SubjectId,RetainUntil)
VALUES(1,'11111111-1111-1111-1111-111111111111','2020-01-01');
EXEC dbo.WriteProfile 1,'11111111-1111-1111-1111-111111111111',N'fixture@example.invalid',0;
```

The required sink set is a snapshot at deletion; onboarding new sinks must backfill current tombstones before enabling processing. No runtime permission to edit sink registry or evidence. Sink receipts must be authenticated and independently verified by a separate evidence service. `CompletedLocalUtc` denotes local transaction only. `ReadProfile` is a statement-level read, not a guarantee that bytes already sent to a client can be recalled. The model intentionally does not allow reads under hold; a dedicated authorized legal evidence path is separate. The `Contact` column should use Guide 06 envelope encryption or Always Encrypted in production; plaintext is synthetic only.

### Lab C — ASP.NET Core rights execution adapter

The following endpoint is a restricted internal execution endpoint, not a public DSAR intake. Configure JWT authentication for a trusted issuer and exact audience using Guide 04. Require an application role granted only to the reviewed privacy executor and a trusted case repository that binds tenant, subject, request and current approval. Do not trust tenant/subject from request body. `IApprovedCaseStore` must enforce case scope, independent approval, expiry and current authorization; the snippet defines its contract but not its backing implementation. For atomic approval revocation, integrate approval state into the SQL transaction; until then this adapter is illustrative only.

```csharp
using Microsoft.Data.SqlClient;
using System.Data;
using Microsoft.AspNetCore.Authorization;

public sealed record ApprovedCase(int TenantId, Guid SubjectId, Guid RequestId);
public interface IApprovedCaseStore
{
    Task<ApprovedCase?> ResolveAsync(Guid caseId,
        System.Security.Claims.ClaimsPrincipal caller, CancellationToken ct);
}
public sealed class ErasureStore(string connectionString)
{
    public async Task<long> ExecuteAsync(ApprovedCase c, CancellationToken ct)
    {
        await using var connection = new SqlConnection(connectionString);
        await connection.OpenAsync(ct);
        await using var command = new SqlCommand("dbo.EraseProfile", connection)
        { CommandType = CommandType.StoredProcedure, CommandTimeout = 15 };
        command.Parameters.Add("@TenantId", SqlDbType.Int).Value = c.TenantId;
        command.Parameters.Add("@SubjectId", SqlDbType.UniqueIdentifier).Value = c.SubjectId;
        command.Parameters.Add("@RequestId", SqlDbType.UniqueIdentifier).Value = c.RequestId;
        return (long)(await command.ExecuteScalarAsync(ct)
            ?? throw new InvalidOperationException("Missing receipt"));
    }
}
// In Program.cs after authentication/authorization registration:
// app.MapPost("/internal/privacy/cases/{caseId:guid}/execute", ...)
// .RequireAuthorization("PrivacyExecutor");
```

Endpoint implementation pattern: resolve case from authenticated caller; deny absent case; invoke store; return 202 with opaque case reference and local-commit state, not personal profile or claim of global deletion. SQL 51004 is review required, 51003 conflict; transport timeout is unknown outcome, recover with same request ID after verifying authorization. Do not expose SQL text, exception stack or identity values. Use `Cache-Control: no-store`, explicit antiforgery for browser-cookie mutations and bounded body size. No `GET` mutation. A service identity is not proof of data subject identity. For public DSAR intake use a distinct authenticated portal, step-up for sensitive disclosure, anti-enumeration and secure export delivery. See Guides 02–05.

### Lab D — EF Core tenant isolation and minimal projection

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class TenantContext(int tenantId)
{
    public int TenantId { get; } = tenantId;
}
public sealed class ProfileRow
{
    public int TenantId { get; set; }
    public Guid SubjectId { get; set; }
    public string Contact { get; set; } = "";
}
public sealed class PrivacyReadDb(DbContextOptions<PrivacyReadDb> options,
    TenantContext tenant) : DbContext(options)
{
    public DbSet<ProfileRow> Profiles => Set<ProfileRow>();
    protected override void OnModelCreating(ModelBuilder b)
    {
        b.Entity<ProfileRow>().ToTable("Profile");
        b.Entity<ProfileRow>().HasKey(x => new { x.TenantId, x.SubjectId });
        b.Entity<ProfileRow>().HasQueryFilter("TenantIsolation",
            x => x.TenantId == tenant.TenantId);
    }
}
```

This model is for an isolated EF mapping experiment only; do not grant base table SELECT to the production profile API. Use `ReadProfile` or a principal-bound RLS view with equivalent authorization. TenantContext comes from validated mapping, never arbitrary header. EF query filters do not enforce purpose, hold, caller ownership or raw SQL access. Avoid pooled DbContext carrying per-request mutable tenant state. In test database grant only the test read identity and assert `IgnoreQueryFilters` demonstrates why DB enforcement is needed. Project only needed fields with `AsNoTracking`; do not serialize entity graphs. No sensitive EF logging in production.

### Lab E — Consent and purpose registry

Use tables PurposePolicy(PurposeId, Revision, BasisCode, Approved, RegionPolicyId, RetentionPolicyId), Consent(TenantId, SubjectId, PurposeId, Revision, Granted, NoticeVersion, EvidenceRef), and PurposeAudit(DecisionId, PurposeId, PolicyRevision, Outcome, RecordedUtc). Key consent by tenant/subject/purpose. Withdrawal updates a row and inserts outbox in one transaction; marketing send checks current permission at send boundary. For a remote provider already accepting a message, record unknown outcome and reconcile; do not claim atomic revocation across providers. Test withdrawal of marketing leaves mandatory accounting intact. No raw notice free text in logs. Retain proof of previous consent only for an approved period. Use separate lawful-basis policy for mandatory processing.

### Lab F — Projection tombstones and Redis

In a separate projection database use a durable `SubjectFloor(TenantId,SubjectId,Revision,Erased)` and `Inbox(EventId,PayloadFingerprint)` with unique keys. Transactionally lock subject floor, reject older revisions, delete projection on erasure and set floor permanently for this lifecycle; never accept updates for erased identity. Deduplicate same event and verify immutable payload; conflicting reuse raises alert. Acknowledge only after commit. Redis is not authoritative. A cache key uses opaque tenant/subject tokens, no emails. Example invalidation:

```csharp
using StackExchange.Redis;
public static class PrivacyCache
{
    public static Task<bool> InvalidateAsync(IDatabase redis, int tenant, Guid subject)
        => redis.KeyDeleteAsync($"profile:{tenant}:{subject:N}");
}
```

A delayed cache fill after deletion can recreate the value. For this design do not cache optional personal data on strict privacy paths; use Redis only for nonpersonal catalogue summaries. If experimenting with PII cache, use same-slot revision floor and atomic Lua compare-and-set, plus source authorization before serving. Redis floor can disappear under eviction or restore, so missing floor means deny/refetch authority, not accept revision zero. Even a successful Redis receipt is only evidence for that cache instance; account for persistence and backups. Test cache unavailable after source deletion: API remains denied without fallback to stale profile.

### Lab G — Kafka and Service Bus reference-only events

Event schema: `{ "eventId": "<uuid>", "tenantId": 1, "subjectId": "<opaque uuid>", "revision": 2, "type": "OptionalProfileErased" }`. Identifiers remain classified personal data if linkable. Configure Kafka test topic `cleanup.policy=compact,delete`, `retention.ms=86400000`, `delete.retention.ms=86400000` as illustrative test settings, not a guarantee of physical deletion after one day. Send keyed tombstone in a compacted projection topic; lifecycle event topic remains separate so consumers have explicit revision. Verify segment cleanup, lag and copies. Service Bus sender uses `ServiceBusClient` with approved `TokenCredential`, `MessageId=eventId`, bounded TTL, and no personal payload. Use PeekLock consumer; complete only after durable inbox/projection commit. Expired or failed messages require DLQ reconciliation. Test duplicate delivery and delayed update, then compare source outbox with all sink receipts. Do not use production namespace or purge unrelated messages.

### Lab H — Legal hold and concurrency

Run separate SQL sessions on fresh synthetic subject. Session A sets hold before B erases: B must receive 51004. Reverse order: erasure commits and later hold cannot recover optional data; legal operations record already-erased scope. Concurrent writes serialize on subject gate and revision; if write precedes erase it is removed; if erase precedes write it fails. Two erasures with same request ID return same receipt; distinct requests against erased subject return same revision with distinct receipts and one outbox. Reuse request ID for other subject must conflict. Deadlocks are possible under contention; retry boundedly with same identity. To inject rollback, in a disposable copy add `THROW` after DELETE before outbox insertion and verify rollback of gate and profile. Remove test modification; never expose fault switch in production.

```sql
EXEC dbo.SetHold 1,'11111111-1111-1111-1111-111111111111',1;
-- Expect review required (run separately).
EXEC dbo.EraseProfile 1,'11111111-1111-1111-1111-111111111111',
 'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
-- Release hold through separate authorized decision in lab.
EXEC dbo.SetHold 1,'11111111-1111-1111-1111-111111111111',0;
EXEC dbo.EraseProfile 1,'11111111-1111-1111-1111-111111111111',
 'aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa';
SELECT * FROM dbo.SubjectGate;
SELECT COUNT(*) AS RemainingProfiles FROM dbo.Profile;
SELECT COUNT(*) AS Events FROM dbo.PrivacyOutbox;
SELECT o.EventId,e.SinkId,e.VerifiedUtc FROM dbo.PrivacyOutbox o
JOIN dbo.SinkEvidence e ON e.EventId=o.EventId;
```

Expected local state: zero profiles, one event, erased gate, two unverified sink rows. Global completion must remain pending. Simulate evidence separately as trusted test owner only, not as public API. In production use authenticated sink identity and immutable scoped receipts; verify current topology and backups before reporting completion.

### Lab I — Tokenization and privacy analytics

Generate random 128-bit opaque tokens using `RandomNumberGenerator.GetBytes(16)` and hex encoding; enforce unique constraint and retry collision. Maintain mapping in separate vault scoped by tenant and purpose, encrypted with versioned KEK. Do not derive from national ID or email. Synthetic table of 12 people distributed among quasi-identifier groups of sizes 2, 4, 6: minimum k=2, suppression of groups below 3 removes 2/12=16.7%. Test l-diversity using fictional category values. For DP use approved library and documented user contribution bound; compute budgets without deploying homemade noise as production protection. Compare aggregate accuracy with ground truth only in isolated restricted environment. Maintain a ledger of budget consumption and reject concurrent queries exceeding budget; SQL transaction or approved DP service must own budget state. No DP on payment ledger totals.

### Lab J — Independent financial reconciliation and SQL Ledger

Reuse Guide 08 financial laboratory and separate ledger evidence lab, not a new money movement implementation. Map a synthetic customer to existing financial account IDs through a restricted link table; optional contact is not part of postings. Run valid maker/checker payment before erasure. Capture independent expected instruction manifest containing request, tenant, amount, currency, source, destination and expected approval; no contact value. After erasure compare exact signed legs (including duplicates/missing rows), receipt, audit, outbox and account balances against manifest; aggregate zero alone misses offsetting errors. Ledger digest verification uses externally retained authentic digest, not freshly generated digest alone. Verify retained required linkage and that optional profile is absent. See [database security](guide-08-database-and-data-security.md) and [distributed reference architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md). Separate databases are not atomic with each other; production integration requires explicit boundary and reconciliation. Never delete valid transactions to satisfy a profile erasure.

### Lab K — Restore quarantine and recovery

Backup synthetic database before erase using approved encryption and restricted storage. Commit erasure, export minimal current suppression journal independently, then restore backup to isolated database name. Do not point production DNS at restored database. Replay independently authenticated current erasure records by tenant/subject; reconcile revision floors and current holds, not merely overwrite with an old backup. For records erased after backup, delete resurrected optional profile and block writes before any customer access. Rebuild cache from allowed current data only. Check required accounting unchanged, keys recoverable and old regional writer fenced. Verify stale event rejection. Backup expiration and immutable retention need independent inventory. This exercise does not implement cross-region replication or external journal trust; simulate with separate protected fixture.

### Lab L — Governance and DLP integration

Create machine-readable catalogue with asset, owner, classification, purpose, region, legal basis reference and deletion adapter. Validate schema on CI; fail release when a personal field lacks owner or lifecycle. Scan synthetic database using approved discovery tooling. For existing Purview installations export supported metadata and compare coverage before transition; use neutral register for new deployment. In approved DLP sandbox use fictional identifiers and verify configured channel blocks or audits, including false-positive handling. Check raw scan results are not logged. Add migration review for new columns, history tables and exports. Use reviewed EF migration scripts, separate DDL identity and expand–contract; verify no new sensitive fields added to immutable events. See Guide 10.

### Lab M — Automated architecture and runtime tests

```csharp
public sealed record Sink(string Name, bool Verified);
public static class CompletionRules
{
    public static bool Complete(IReadOnlySet<string> required,
        IReadOnlyList<Sink> receipts, bool recoveryReview)
    {
        if (required.Count == 0 || !recoveryReview) return false;
        return receipts.Count == required.Count
            && receipts.Select(x => x.Name).Distinct(StringComparer.Ordinal).Count() == receipts.Count
            && receipts.All(x => x.Verified && required.Contains(x.Name));
    }
}
```

Unit-test missing, duplicate, unexpected and unverified receipts. Actual receipts need event/subject/revision binding, evidence authenticity and topology revision. Run real SQL integration tests with Testcontainers where available; EF InMemory cannot validate locking, RLS or SQL procedure semantics. Benchmark synthetic profile reads, deletion batches and cache invalidation; compare p50/p95/p99, SQL log bytes, locks, CPU, sink lag, failure and reconciliation. Use k6 on isolated endpoints with synthetic tokens obtained via test identity provider; no live customer data. Measure baseline, increasing concurrency, retry and cache outage separately; assert no invalid disclosure or financial change. No runtime measurements are claimed.

## 06 — Enterprise banking scenarios

| Scenario | Decision and transaction boundary | Independent verification |
|---|---|---|
| Closed retail account | Delete optional contact when eligible; retain required accounting and KYC scope | Approved retention assessment, exact postings and restricted linkage |
| Corporate customer DSAR | Verify representative authority and individual rights separately | Third-party redaction, authorized delivery, export expiry |
| Marketing withdrawal | Stop campaign purpose and propagate current consent revision | No new provider submission after defined cutoff; reconcile in-flight submissions |
| AML investigation | Scope legal hold to required evidence and record approved basis | Independent review and release date; no unrelated marketing use |
| Fraud model development | Minimize features, evaluate lawful basis and DPIA, separate training data | Feature lineage, model/data retention and approved aggregate utility |
| Open banking | Bound recipient, purpose, scope, duration and transfer jurisdiction | Consent/authorization receipt, revocation and processor obligations |
| International support | Restrict remote query and diagnostic export | Region and recipient audit, contractual safeguards |
| Incorrect beneficiary address | Correct mutable reference data; preserve executed instruction history | Verify revision propagation without modifying valid accounting |
| Immutable backup after erasure | Isolate backup until expiration; suppress erased profile on restore | Restore drill with current deletion journal |
| Bank merger | Inventory inherited data and purposes before migration | Reconcile source and target, hold mapping, new transfer review |
| Insider reporting export | Restrict purpose and projection; monitor approved destination | Export manifest, DLP decision and access review |
| Regional outage | Approved recovery region only; verify current authority and privacy journal | Fencing, current consent and exact financial reconciliation |

### Detailed case: retail closure with outstanding settlement

A synthetic customer has optional contact information, a closed marketing relationship and a pending external settlement instruction. The customer requests erasure. The DPO reviews scope; accounting and settlement evidence may need continued retention. Optional profile erasure and mandatory settlement processing have different legal purposes. Do not infer that withdrawal cancels a payment. Freeze optional profile writes and remove the eligible contact field; preserve the instruction and independent provider references. The relay must not depend on a deleted display name to settle a valid obligation. If provider policy actually requires identity data, determine the minimum legally required subset and retain it in a restricted settlement vault. Do not erase it until applicable obligations permit. Send minimal deletion events to registered optional-data sinks. A processor timeout leaves pending status, not completed. On settlement confirmation, reconcile exact legs and update the retention trigger for the settlement class, not the unrelated marketing field.

### Detailed case: conflicting hold and deletion

A valid litigation hold is registered concurrently with an approved optional profile deletion. Both mutate the same subject lifecycle authority in the lab. In production the hold scope is record-class-specific and an approved hold may need to preserve a snapshot before changing ordinary access. A hold committed first blocks destruction of covered data; an already committed eligible deletion cannot be rolled back by inventing evidence. Escalate chronology and independently retained audit. A hold release does not automatically authorize destruction if another obligation remains. Prevent retention extension without explicit basis and review.

### Detailed case: data warehouse and feature store

The source database erases optional attributes but a warehouse, feature store, offline notebook and model checkpoint retain derived information. Column lineage alone may not capture generated embeddings, materialized features or model memorization. Register these assets, determine whether they remain personal data, restrict use pending assessment, apply deletion/retraining or other approved mitigation where required, and document residual risk. A model deletion obligation is not automatically satisfied by deleting training rows; equally, a trained model is not automatically personal data in every case. Use expert assessment. Validate that new ingestion cannot reintroduce deleted subjects from old snapshots. Separate DP aggregate products from individual decisioning; do not inject DP noise into fraud outcomes or accounting evidence without a separate appropriate design and approval.

## 07 — Performance, security and operations

All figures below are illustrative design calculations, not benchmark observations or service quotas. Use measured workload distributions, including tails, failures, skew and background jobs.

| # | Model | Worked example | Decision |
|---|---|---|---|
| 1 | Optional profile storage | 10M × 512 B = 5.12 GB raw | Budget indexes/log/backups separately |
| 2 | Minimization | remove 200 B × 10M = 2 GB raw | Avoid collecting unjustified fields |
| 3 | Event payload reduction | 5000/s × (1024−128) B = 4.48 MB/s | Use minimal references |
| 4 | Daily event bytes | 5000 × 128 × 86400 = 55.296 GB/day | Bound retention |
| 5 | Three replicas | 55.296 × 3 = 165.888 GB/day raw | Include replication |
| 6 | Seven-day log | 55.296 × 7 × 3 = 1161.216 GB | Model segment overhead |
| 7 | DLQ accumulation | 2/s × 86400 = 172800 messages/day | Alert and triage |
| 8 | Deletion fanout | 100 requests/h × 12 sinks = 1200 actions/h | Per-sink budgets |
| 9 | Little's Law | 20 actions/s × 0.25 s = 5 in flight | Add headroom |
| 10 | Worker capacity | 16 permits / .25 s × .7 = 44.8/s | Validate provider limits |
| 11 | Backlog drain | 12000/(60−20) = 300 s | Spare capacity required |
| 12 | Cache fill race | 120 ms read + 40 ms fill = 160 ms window | Version fence, not TTL |
| 13 | Cache memory | 1M keys × 256 B = 256 MB raw | Include object overhead |
| 14 | Cache expiry | 300 s TTL + 30 s outage does not guarantee 330 s deletion | No strict privacy based on TTL |
| 15 | Tombstone size | 10M × 64 B = 640 MB raw | Retain only replay horizon |
| 16 | Random token collisions | 1e9 tokens: n(n−1)/(2×2^128) ≈ 1.47e−21 | Unique constraint anyway |
| 17 | k-anonymity suppression | 2 of 12 = 16.7% | Evaluate utility and bias |
| 18 | DP count noise | sensitivity 1 / epsilon .5 = scale 2 | Use reviewed library |
| 19 | DP composition | 10 × .5 = epsilon 5 (pure basic composition) | Bound repeated releases |
| 20 | Scan throughput | 600 GB / 100 MB/s = 6000 s = 100 min | Offload and throttle |
| 21 | Scan precision | 90 true positive / 100 flagged = 90% | Review false positives |
| 22 | Scan recall | 90 / (90+10) = 90% | Synthetic truth labels needed |
| 23 | SQL deletion log | 100k rows × assumed 800 B = 80 MB | Measure actual log bytes |
| 24 | Batch throughput | 100k / 500 rows/s = 200 s | Bound locks and log growth |
| 25 | Audit retention | 200/s × 400 B × 86400 × 30 = 207.36 GB | No raw PII in events |
| 26 | DSAR workload | 60 cases/day × 40 min = 40 staff-hours/day | Staff for complexity and deadlines |
| 27 | Export capacity | 200 concurrent × 5 MB = 1 GB raw | Stream and expire artifacts |
| 28 | Restore duration | 600 GB / 150 MB/s = 4000 s = 66.7 min | Restore before replay and reopening |
| 29 | Suppression replay | 240k records / 2000/s = 120 s | Journal availability is critical |
| 30 | Recovery window | 5 min detect + 67 restore + 2 replay + 20 verify + 8 reopen = 102 min | Test actual RTO |
| 31 | Region capacity | 2 cells × 600/s demand; surviving 900/s → 300/s shortfall | Prioritize mandatory workloads |
| 32 | Statistical confidence | zero failures in 3000 independent tests: approximate 95% upper bound 3/3000=.1% | Not proof of absence |

### Observability contract

Record privacy case age, eligible deletion backlog, local commit count, required sink count, verified sink count, oldest pending evidence, retry count, unknown sink count, restore suppression lag, policy revision and hold-review age. Use bounded dimensions such as sink category, outcome and region. Never label metrics by subject ID, case ID, email or account number. Case-specific diagnostics belong in a restricted evidence store with access auditing and expiry; use opaque case handles and prevent cross-purpose linkage. Do not log request body, tokens, DP raw input or full export payload. Trace attributes are data exports too. Use OpenTelemetry filtering at source and collector, not just a downstream masking rule. Monitor collector drops without leaking payloads. Independent audit stores minimum case decision evidence and access history; distinguish operational telemetry from legally required financial evidence.

Example service-level objectives (not legal deadlines): 99% of approved local deletion executions within 10 minutes; 99% of required online sink receipts within 24 hours; zero known unauthorized re-serving after current authority denial; 100% of restore drills pass suppression before access. Track aged exceptions separately and escalate before statutory deadlines. Denominator includes failed/unknown outcomes, not only successful attempts. Never relabel pending as complete to satisfy SLO.

### Runbooks

| Incident | Containment | Verification before closure |
|---|---|---|
| Stale profile served | Disable affected read path, invalidate and fence cache | Current authority denies; incident scope assessed |
| Missing deletion receipt | Stop declaring completion; retry same event ID | Authenticated sink-specific receipt |
| Consumer lag exceeds tombstone horizon | Stop replay and rebuild from current authorized snapshot | No obsolete subject restored |
| DLQ contains PII | Restrict access, preserve necessary evidence, controlled purge | Inventory DLQ and copies |
| Unknown processor | Block transfer and completion | Contract and topology verified |
| Unapproved regional transfer | Stop flow, isolate recipient, notify privacy lead | Applicable notification and recovery assessment |
| Hold conflict | Freeze affected destruction, review chronology | Approved scoped decision |
| Wrong subject erased | Contain writes; investigate authorization; do not restore indiscriminately | Counsel-led recovery and evidence |
| Backup reintroduces profile | Quarantine restore immediately | Current journal replay and independent checks |
| DLP alert | Restrict export path and assess scope | Confirm channel and destination controls |
| Leaked DSAR package | Revoke access and assess download history | Affected-person and regulator assessment |
| Key compromise | Follow Guide 06 rotation/containment | Verify exposure, historical keys and recovery |
| Financial discrepancy | Stop affected financial path, preserve evidence | Exact reconciliation and approved correction |
| Catalogue retirement | Freeze new dependencies, export metadata | Coverage and lineage parity |

## 08 — Best practices and anti-patterns

| Anti-pattern | Replacement |
|---|---|
| Consent for everything | Purpose-specific lawful basis assessment |
| Checkbox equals proof | Versioned notice and evidence |
| Withdrawal deletes accounting | Independent purpose and retention decisions |
| Blanket lifetime hold | Scoped hold with review and release |
| Delete on last-modified date | Record-class trigger and approved schedule |
| Erase subject via arbitrary ID | Verified identity and approved case scope |
| Return full entity graph | Minimal response DTO and third-party redaction |
| Raw email in cache keys | Opaque purpose-scoped references |
| Universal token across datasets | Scoped random token domains |
| Hash national ID and call anonymous | Risk assessment and controlled linkage |
| Encrypt and call anonymous | Treat reversible data as protected personal data |
| k-anonymity as proof | Assess homogeneity, linkage and inference |
| Homemade DP noise | Vetted implementation and budget accounting |
| DP on ledger totals | Separate analytics products |
| Raw PII in outbox | Reference-only events |
| Broker TTL as erasure guarantee | Inventory all copies and verify cleanup |
| Ignore Service Bus DLQ | Bounded triage and purge |
| Kafka tombstone as immediate purge | Verify segment cleaning and downstream copies |
| Redis DEL as global completion | Source guard and sink evidence |
| Missing floor means allow | Fail closed or read current authority |
| Replay old updates blindly | Durable revision/tombstone guard |
| Reuse erased identity | New lifecycle identity |
| Retry with new request ID | Stable operation identity |
| Treat timeout as rollback | Resolve unknown outcome from receipt |
| Mark complete after source DELETE | Track required sink and recovery evidence |
| Log DSAR body | Allowlisted metadata |
| Export PII to test environment | Synthetic fixtures |
| Add contact data to SQL Ledger | Separate erasable profile store |
| Fresh digest proves historical integrity | Independent authentic digest |
| Net-zero postings proves correctness | Exact expected legs and identities |
| Restore directly to production | Quarantine and replay current journal |
| Region selection proves lawful transfer | Recipient and support-access assessment |
| Catalogue classification equals enforcement | Real data-plane controls |
| DLP as universal protection | Verify channels and gaps |
| Use retiring catalogue for new estate | Vendor-neutral register and reviewed successor |
| EF filters as sole isolation | Restricted SQL and resource checks |
| Shared migration/runtime role | Dedicated reviewed deployment identity |
| Infinite audit retention | Evidence-specific justified retention |
| Production scanning without scope | Authorized bounded tests |
| Pass tests equals legal compliance | Counsel/DPO approval plus ongoing evidence |

## 09 — Testing and validation

All tests are proposed; execute only in authorized synthetic environments. Expected outcomes are assertions, not reported results. Record fixture version, policy revision, build digest, actual outcome, evidence location, reviewer and retest date.

| ID | Test | Expected invariant |
|---|---|---|
| V01 | Unauthenticated rights intake | No personal disclosure |
| V02 | Wrong tenant identity | No case resolution |
| V03 | Representative lacks authority | Deny export |
| V04 | Unverified identity | No execution |
| V05 | Expired approval | Block execution |
| V06 | Maker approves own case | Production approval gate denies |
| V07 | Wrong case scope | No unrelated record change |
| V08 | Unknown basis | Review, no automated delete |
| V09 | Active retention period | 51004, profile remains |
| V10 | Active hold | 51004, no outbox |
| V11 | Hold commits before erase | Covered data preserved |
| V12 | Erase commits before hold | No resurrection; record chronology |
| V13 | Eligible local erase | Profile removed and gate erased |
| V14 | Duplicate request | Same revision, one event |
| V15 | Request reused for other subject | Conflict |
| V16 | Two concurrent requests | One deletion event |
| V17 | Write precedes erase | Written profile removed |
| V18 | Write follows erase | Rejected |
| V19 | Stale expected revision | Rejected |
| V20 | Rollback after DELETE | Gate, profile and outbox unchanged |
| V21 | Timeout after commit | Stable request recovers receipt |
| V22 | SQL deadlock | Bounded retry, no duplicate event |
| V23 | Ambient transaction | Rejected |
| V24 | Implicit transactions | Rejected |
| V25 | Direct DELETE as runtime | Permission denied |
| V26 | Reader accesses other tenant | API/resource boundary denies |
| V27 | EF filter bypass test | Demonstrates need for DB authority |
| V28 | Protected property in DTO | Rejected |
| V29 | Third-party DSAR data | Redacted after review |
| V30 | Expired download | Access denied |
| V31 | Marketing withdrawal | No new optional use after guard |
| V32 | Mandatory accounting after withdrawal | Required processing unaffected |
| V33 | Unknown consent revision | Deny optional use |
| V34 | New processing purpose | Requires review |
| V35 | Delayed old update | Consumer rejects tombstoned subject |
| V36 | Duplicate erasure delivery | One sink effect |
| V37 | Conflicting event identity | Alert and reject |
| V38 | Cache invalidation failure | Pending evidence; no stale serving |
| V39 | Cache floor missing | Deny/refetch authority |
| V40 | Delayed cache fill | No stale serving on strict path |
| V41 | Redis restore | Suppression before reuse |
| V42 | Kafka consumer offline | Pending, no false completion |
| V43 | Compaction delayed | Do not claim physical purge |
| V44 | Consumer behind tombstone horizon | Rebuild required |
| V45 | Service Bus TTL expiry | DLQ inspected |
| V46 | DLQ replay | Current authorization and tombstone enforced |
| V47 | Scheduled message after erase | No optional processing |
| V48 | Missing required sink receipt | Not complete |
| V49 | Duplicate receipt | Not complete |
| V50 | Unexpected sink receipt | Not complete |
| V51 | Wrong event revision receipt | Production verifier rejects |
| V52 | Untrusted receipt signer | Production verifier rejects |
| V53 | New sink onboarding | Current tombstones applied first |
| V54 | Empty sink set | Completion rule rejects |
| V55 | Restore before erasure | Quarantine and replay |
| V56 | Journal unavailable | No reopening |
| V57 | Journal stale | No reopening |
| V58 | Old region remains writer | Fencing gate blocks promotion |
| V59 | Unapproved recovery country | Transfer denied |
| V60 | Financial posting before erasure | Exact legs unchanged |
| V61 | Missing financial receipt | Reconciliation fails |
| V62 | Offsetting erroneous legs | Exact reconciliation fails |
| V63 | Untrusted ledger digest | Historical verification fails |
| V64 | Erasable field in immutable schema | Architecture gate fails |
| V65 | Raw PII in broker payload | Contract test fails |
| V66 | Raw PII in metric label | Telemetry test fails |
| V67 | Raw PII in trace body | Telemetry test fails |
| V68 | DLP synthetic identifier export | Configured channel behavior observed |
| V69 | Discovery false negative fixture | Recall measured and remediated |
| V70 | Unclassified new column | Migration gate fails |
| V71 | Token domain collision | Unique constraint and retry |
| V72 | Cross-purpose token lookup | Denied |
| V73 | Small quasi-identifier group | Suppression/generalization review |
| V74 | DP budget exhausted | No new release |
| V75 | Concurrent DP requests | Budget authority prevents overspend |
| V76 | Audit storage unavailable | Defined fail-closed/recovery policy |
| V77 | Slow deletion sink under load | Bounded queue and alert |
| V78 | Processor revocation | No new authorized transfer |
| V79 | Backup expiry under hold | Preserve required scope, review |
| V80 | Catalogue transition | Metadata and ownership parity verified |

### Benchmark protocol

1. Seed reproducible synthetic distribution, including hot tenants, holds and varied profile sizes. Capture dataset and build hash.
2. Warm connections; compare baseline reads and deletion batches separately. Use fixed arrival rate and record coordinated omission risk. Record p50/p95/p99, achieved throughput, queue delay, CPU, SQL log bytes, deadlocks and errors.
3. Vary workers and batch size, not privacy guarantees. Test normal, cache unavailable, broker unavailable, long-lived processor backlog and regional restore. Record failure and retry amplification.
4. Verify post-run exact financial manifest and profile/tombstone invariants. A faster unsafe implementation fails regardless of latency.
5. Report confidence intervals, sample counts, environment and limitations. Do not infer cloud quota or compliance from local results.

## 10 — Production readiness checklist

- [ ] Controller/processor and organisation/intermediary responsibilities documented.
- [ ] DPO and owners identified for every data domain.
- [ ] Purpose and lawful basis approved per record class.
- [ ] Sensitive and special-category conditions reviewed.
- [ ] Notices versioned and accessible.
- [ ] Consent and withdrawal evidence verified.
- [ ] Optional processing disabled by default where appropriate.
- [ ] Data catalogue coverage measured.
- [ ] Column lineage and external sinks registered.
- [ ] Discovery access and output restricted.
- [ ] Data quality checks owned.
- [ ] Purview transition plan approved where applicable.
- [ ] New catalogue dependency supported.
- [ ] Retention triggers and durations legally reviewed.
- [ ] Hold scopes, review and release approved.
- [ ] Unknown legal status blocks automated deletion.
- [ ] DSAR authentication proportionate.
- [ ] Third-party redaction reviewed.
- [ ] Statutory response clocks tracked.
- [ ] Export delivery verified and expiry configured.
- [ ] Tenant mapping trusted.
- [ ] Independent case approval and atomic revocation integrated.
- [ ] SQL roles separated and base tables restricted.
- [ ] Profile writes serialize with erasure.
- [ ] Hold changes serialize with deletion.
- [ ] Request IDs stable and replay conflicts rejected.
- [ ] Local erase and outbox atomic.
- [ ] Sink topology snapshot and onboarding controlled.
- [ ] Sink receipt authenticity verified.
- [ ] Stale-event tombstones durable.
- [ ] Replay horizon and tombstone lifetime aligned.
- [ ] Strict reads do not depend on stale cache.
- [ ] Redis persistence and restore assessed.
- [ ] Kafka retention and compaction verified.
- [ ] Service Bus DLQ and scheduled/deferred inventory maintained.
- [ ] Processor deletion obligations verified.
- [ ] Partial completion represented accurately.
- [ ] Retained evidence scope approved.
- [ ] Financial postings contain no unnecessary PII.
- [ ] Financial linkage independently restricted.
- [ ] SQL Ledger digests independently retained.
- [ ] Exact-effect reconciliation passes.
- [ ] Token vault access reviewed.
- [ ] Anonymization risk assessment approved.
- [ ] DP implementation and budget independently validated.
- [ ] Encryption and key lifecycle verified.
- [ ] DLP channels and gaps tested.
- [ ] Transfer recipient and region approved.
- [ ] Remote administration and telemetry assessed.
- [ ] Backup immutability and expiry documented.
- [ ] Restore quarantine enforced.
- [ ] Current privacy journal recoverable independently.
- [ ] Regional writer fencing verified.
- [ ] Recovery financial and privacy checks pass.
- [ ] Logs, traces and metrics redacted at source.
- [ ] Breach response jurisdiction clocks rehearsed.
- [ ] Secure migrations include privacy schema review.
- [ ] Real-provider negative and concurrency tests passed.
- [ ] Load and fault tests pass security invariants.
- [ ] Residual risk signed and dated by accountable owners.

## 11 — Architecture Decision Record (ADR-SEC-012)

**Status:** Proposed for review; not approved production architecture.

**Context:** Regional banking cells process personal information and immutable financial facts with different purposes and lifetimes. Rights requests, consent withdrawal, holds, distributed copies, failover and evolving regulatory obligations require auditable decisions. A single customer table with cascading deletion would couple privacy lifecycle to financial correctness. A catalogue alone cannot enforce purpose or erasure. Retiring vendor governance capabilities create migration risk.

**Decision:** Adopt purpose-scoped privacy governance and separate mutable personal-data storage from minimal retained financial facts. Maintain independently approved record-class retention and transfer policies. Use SQL lifecycle guards, durable request receipts and outbox, current subject revision and per-sink verified deletion evidence. Deny stale processing; do not represent local deletion as global completion. Keep backup restores quarantined until current privacy journal, financial history and exclusive write ownership are verified. Prefer vendor-neutral metadata and supported catalogue platforms; maintain DLP and access control separately. Use managed identities and approved encryption; keep DP restricted to approved analytical outputs. Financial authority retains maker-checker and exact reconciliation independently.

**Alternatives considered:** Cascade delete all customer records (reject: destroys required obligations); retain everything indefinitely (reject: storage limitation and excess exposure); solely rely on event TTL (reject: no verified downstream erasure); solely encrypt everything (reject: encryption not purpose governance); centrally synchronous global deletion (reject as general solution: cross-store transactions unavailable and outages block all operations; use durable workflow with strict access guards); crypto-erasure for all records (reject: shared keys and retention conflicts); vendor-specific catalogue as sole authority (reject: migration and enforcement gaps).

**Consequences:** More explicit lifecycle metadata, processor onboarding, retained tombstone policy, case review, recovery dependencies and independent audit. Reduced unnecessary sensitive-data replication and lower risk of financial loss from privacy operations. Some deletion cases remain pending until external evidence or retention review completes. Strict reads may be unavailable during authority outage. Financial and privacy operations cannot be assumed atomic across different databases; design reconciliation and fail-closed boundaries.

**Release gates:** All applicable legal and record-class policies approved; complete sink inventory; production case approval integrated atomically; real SQL locking tests; authenticated evidence adapters; restore drills; exact reconciliation; no unsupported catalogue dependency. Revisit on new jurisdictions, purpose, processor, data type, retention rule, recovery region, analytics release or platform retirement.

**Reusable ADR template:** Context; affected data and people; lawful basis and purpose; decision; rejected alternatives; security/privacy/financial consequences; evidence and controls; recovery and retention; owners; expiry/review; acceptance tests; residual risks.

## 12 — Official technical references and handbook integration

Selected sources checked during authoring: GDPR official text, Singapore PDPA, MAS Notice 626 landing page, Microsoft Purview retirement notices, Kafka topic configuration, Service Bus TTL and DLQ, NIST differential privacy. Other links are reference starting points; verify current versions, licensing, jurisdiction and applicability before production. No regulatory certification is claimed.

| Reference | Official source |
|---|---|
| GDPR | https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/ |
| Singapore PDPA | https://sso.agc.gov.sg/Act/PDPA2012 |
| Singapore Banking Act | https://sso.agc.gov.sg/Act/BA1970 |
| MAS Notice 626 | https://www.mas.gov.sg/regulation/notices/notice-626 |
| MAS regulations and guidance | https://www.mas.gov.sg/regulation |
| PDPC | https://www.pdpc.gov.sg/ |
| EDPB | https://www.edpb.europa.eu/ |
| NIST Privacy Framework | https://www.nist.gov/privacy-framework |
| NIST SP 800-226 | https://csrc.nist.gov/pubs/sp/800/226/final |
| NIST SP 800-53 | https://csrc.nist.gov/pubs/sp/800/53/r5/upd1/final |
| LINDDUN | https://linddun.org/ |
| OWASP privacy risks | https://owasp.org/www-project-top-10-privacy-risks/ |
| OWASP ASVS | https://owasp.org/www-project-application-security-verification-standard/ |
| Purview Unified Catalog retirement notice | https://learn.microsoft.com/en-us/purview/unified-catalog |
| Purview Data Map | https://learn.microsoft.com/en-us/purview/data-map |
| Purview governance FAQ | https://learn.microsoft.com/en-us/purview/data-governance-faq |
| Purview DLP | https://learn.microsoft.com/en-us/purview/dlp-learn-about-dlp |
| Purview sensitivity labels | https://learn.microsoft.com/en-us/purview/sensitivity-labels |
| SQL Server Ledger | https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview |
| SQL RLS | https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security |
| Always Encrypted | https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/always-encrypted-database-engine |
| SQL Audit | https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-database-engine |
| SQL temporal tables | https://learn.microsoft.com/en-us/sql/relational-databases/tables/temporal-tables |
| Azure immutable storage | https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview |
| Azure SQL recovery | https://learn.microsoft.com/en-us/azure/azure-sql/database/recovery-using-backups |
| Azure Key Vault | https://learn.microsoft.com/en-us/azure/key-vault/general/overview |
| Azure managed identities | https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview |
| EF Core query filters | https://learn.microsoft.com/en-us/ef/core/querying/filters |
| EF Core migration deployment | https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/applying |
| ASP.NET Core authorization | https://learn.microsoft.com/en-us/aspnet/core/security/authorization/introduction |
| ASP.NET Core data protection | https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/introduction |
| .NET cryptography | https://learn.microsoft.com/en-us/dotnet/standard/security/cryptography-model |
| Redis EXPIRE | https://redis.io/docs/latest/commands/expire/ |
| Redis UNLINK | https://redis.io/docs/latest/commands/unlink/ |
| Redis persistence | https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/ |
| Kafka topic settings | https://kafka.apache.org/43/configuration/topic-configs/ |
| Service Bus expiration | https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-expiration |
| Service Bus DLQ | https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues |
| Service Bus duplicate handling | https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection |
| OpenTelemetry security | https://opentelemetry.io/docs/security/ |
| Testcontainers .NET | https://dotnet.testcontainers.org/ |
| k6 | https://grafana.com/docs/k6/latest/ |

### Handbook cross-references

- [Guide 01 — Threat modeling](guide-01-architecture-and-threat-modeling.md)
- [Guide 02 — Identity](guide-02-identity-and-authentication.md)
- [Guide 03 — Authorization](guide-03-authorization-and-access-control.md)
- [Guide 04 — OAuth/OIDC](guide-04-oauth2-and-openid-connect.md)
- [Guide 05 — Web/API security](guide-05-api-and-web-application-security.md)
- [Guide 06 — Cryptography](guide-06-cryptography-and-key-management.md)
- [Guide 07 — Workload identity](guide-07-secrets-and-workload-identity.md)
- [Guide 08 — Database security](guide-08-database-and-data-security.md)
- [Guide 09 — Zero Trust](guide-09-zero-trust-and-network-security.md)
- [Guide 10 — Supply chain](guide-10-secure-software-supply-chain.md)
- [Guide 11 — Cloud security](guide-11-cloud-and-container-security.md)
- [Distributed DR](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md)
- [Distributed architecture](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md)

**Implementation status:** SQL and C# examples are authored but not executed; .NET SDK, Docker and sqlcmd are unavailable in this environment. The SQL local lifecycle is self-contained, but production case approval, authenticated sink receipts, broker relay/consumer hosts, purpose registry, restore replay, DP service, legal rule engine and financial integration are design extensions. The EF example is a separate mapping exercise, not a production data-plane authorization boundary. No actual cloud resources, legal assessments, DLP scans, benchmarks or customer data were used. The file is a teaching and decision guide, not an audited deployable system.
