# Enterprise Security Monitoring & Incident Response Decision Guide

> Phase 04 — Enterprise Security Engineering Handbook · Guide 13/15 · ADR-SEC-013
> Baseline: 2026-12-12 · C# 14 / .NET 10 / ASP.NET Core / EF Core 10 / SQL Server 2022 compatibility 160 / Redis / Azure Service Bus. Proposed architecture, not a certified deployment.

**Purpose.** Design detection, investigation, containment and recovery as engineering systems, not as a collection of alerts. All labs use synthetic records, isolated infrastructure, explicitly authorized identities and bounded workloads. No production scanning, exploit execution or uncontrolled disruptive tests. Regulatory decisions require counsel, DPO and applicable financial-sector compliance owners. Code is static-reviewed teaching material, not runtime-validated. No knowledge assessment.

## 01 — Core principles and mental models

Security monitoring observes violations of trust assumptions; observability enables investigation of previously unanticipated states from evidence. Neither proves absence of compromise. An event is an observation, an alert a rule evaluation requiring attention, an incident a managed suspected or confirmed adverse event. A financial discrepancy is a business incident even if no security detector fired. Fraud and cyber incidents overlap but have distinct evidence, authority and reporting processes. An unsuccessful attempt is not proof of an intrusion; a successful authentication is not proof of legitimate intent.

### 1.1 Core model

| Concept | Meaning | Engineering consequence |
|---|---|---|
| Telemetry | Operational observations | May be sampled, late, duplicate or absent |
| Security audit | Accountable security activity | Govern retention and integrity independently |
| Financial evidence | Authoritative business facts | Atomic with effect, exact reconciliation |
| Detection | Hypothesis evaluated over evidence | Version rule, inputs and expected outputs |
| Incident | Bounded case of suspected harm | Owner, timeline, severity, decisions |
| Containment | Restrict ongoing harm | Scope, expiration, independent validation |
| Eradication | Remove compromise and its causes | Trusted rebuild, credential replacement |
| Recovery | Restore verified service and authority | Reconcile before reopening |
| Threat intelligence | Contextual information about threats | Source confidence, freshness, relevance |
| IOC | Observable artifact linked to possible compromise | Match with time and provenance, not automatic guilt |
| IOA | Behavior indicative of attack | Correlate actions in context |
| UEBA | User/entity behavioral analytics | Baselines, peer groups, seasonal drift, human review |

Four clocks must not be collapsed: event occurrence, collector observation, durable ingestion, and analyst decision. A fifth clock is legal awareness/assessment; it is not computed from alert creation. Keep UTC plus original offset/clock uncertainty. Assign stable incident and evidence identifiers; correlation identifiers are not authorization. Time order across hosts is uncertain; causal relationships require corroborating records.

### 1.2 Mandatory invariants

| ID | Invariant | Verification |
|---|---|---|
| I01 | Every critical asset has an owner and telemetry contract | Inventory vs observed sources |
| I02 | Missing evidence is Unknown, not Healthy | Stop synthetic heartbeat |
| I03 | Event producer is authenticated and scoped | Wrong producer test |
| I04 | No passwords, tokens, raw payment payloads in routine logs | Canary secret scan |
| I05 | Distinguish observed attempts from committed effects | Lost HTTP response test |
| I06 | Required financial evidence commits atomically | Rollback and crash test |
| I07 | Security evidence is retained independently | Restore with separate custodian |
| I08 | Detection rules versioned and validated | Golden fixture replay |
| I09 | Duplicate observations cannot duplicate containment | Stable action key |
| I10 | Containment cannot grant authority | Negative RBAC test |
| I11 | Freeze persists until governed recovery | Stale automation rejection |
| I12 | Legal clocks recorded independently | Tabletop timeline |
| I13 | Recovery proves exclusive financial ownership | Old writer attempt |
| I14 | Independent reconciliation includes missing effects | Expected manifest comparison |
| I15 | No silent action failure or silent telemetry loss | Dead-letter and gap alerts |

### 1.3 NIST baseline

NIST SP 800-61r3 (final April 2025) integrates incident response into CSF 2.0. Govern, Identify and Protect support readiness; Detect identifies adverse events; Respond manages and mitigates; Recover restores and communicates. Improvement spans the cycle. The familiar operational phases preparation, detection/analysis, containment, eradication, recovery and lessons learned are useful playbook vocabulary, not a claim that the superseded Revision 2 is the current standard. Use [NIST SP 800-61r3](https://doi.org/10.6028/NIST.SP.800-61r3) and [CSF 2.0](https://www.nist.gov/cyberframework).

```mermaid
flowchart LR
 G[Govern Identify Protect] --> D[Detect]
 D --> R[Respond]
 R --> V[Recover]
 V --> G
 D --> L[Continuous improvement]
 R --> L
 V --> L
 L --> G
```

## 02 — Architecture and internal mechanisms

### 2.1 SOC architecture and trust boundaries

```mermaid
flowchart TD
 A[Entra and identity logs] --> C[Authenticated collection]
 B[Endpoint network cloud container] --> C
 P[Application and DB security audit] --> C
 C --> Q[Bounded durable transport]
 Q --> N[Normalize enrich validate]
 N --> S[SIEM detection correlation]
 N --> E[Restricted evidence archive]
 S --> T[SOC triage and case management]
 T --> O[SOAR approved action intent]
 O --> F[Resource containment gate]
 F --> T
 P --> L[Financial audit and outbox]
 L --> R[Independent reconciliation]
 R --> T
 E --> T
```

SOC tiering is a staffing model rather than a technical security boundary. L1 validates signals and severity; L2 investigates across systems; L3 specializes in forensics, threat hunting and engineering. Incident commander owns decisions and cadence; SOC does not own legal conclusions, treasury settlement, platform recovery or customer compensation. Assign a deputy and out-of-band communication. Small teams may combine roles but must preserve independent approval for destructive or widespread actions.

| Function | Owns | Must not do alone |
|---|---|---|
| Detection engineering | Rule code and coverage | Approve own production exceptions |
| SOC analyst | Triage and case evidence | Change financial balances |
| Incident commander | Priorities, scope, action approvals | Bypass financial control |
| Platform/identity responder | Scoped isolation or credential revocation | Erase evidence |
| Forensic custodian | Collection and custody | Alter original evidence |
| DPO/legal/compliance | Notification assessment and holds | Wait for technical certainty to start clocks |
| Financial control | Reconcile and authorize reopening | Accept a green dashboard as proof |
| Communications | Approved customer/public updates | Speculate on attribution |

SIEM aggregates logs, enables queries, schedules detections and correlates cases. SOAR coordinates workflows and action connectors with guarded authority. EDR observes endpoint process, file and identity activity; NDR observes network patterns and metadata (encrypted traffic limits visibility). XDR correlates across supported security domains and may provide response actions. None sees all resources. Cloud control plane and data plane have different sources; management activity does not imply visibility into SQL rows or Redis commands.

### 2.2 Microsoft security operations

Use Microsoft Sentinel for SIEM, cross-source analytics, workbooks, threat intelligence and automation rules. Microsoft Defender XDR provides unified incidents, advanced hunting and supported endpoint/identity/email/cloud-app investigation. Defender for Cloud offers posture recommendations and workload protection subject to plan and coverage. Azure Monitor collects resource/platform metrics and logs, and Log Analytics workspaces expose KQL tables. A diagnostic setting routes supported categories; it is not a blanket capture of every action. Separate workspaces by legal jurisdiction and operational access as needed; cross-workspace querying is not a reason to replicate all raw sensitive records.

Microsoft documents Sentinel availability only in Defender portal after March 31, 2027. Plan migration, verify connector and rule parity, incident grouping, case export, roles, automation and analyst training. Do not assume all Azure portal behavior persists. In Defender, test incident grouping and visibility (not all alert-only workflows map unchanged). See [portal overview](https://learn.microsoft.com/azure/sentinel/microsoft-sentinel-defender-portal) and [transition guidance](https://learn.microsoft.com/en-us/azure/sentinel/move-to-defender).

| Source | Example observations | Gap / defensive design |
|---|---|---|
| Entra sign-in and audit | Authentication outcome, risky identity, consent or role changes | License/category dependent; application current membership separate |
| Defender endpoint | Process lineage, endpoint detection, isolation status | Coverage gaps for unmanaged endpoints |
| VNet flow logs / firewall | Allowed/denied flows, destination | No decrypted application meaning; migrate NSG flow logs per Guide 09 |
| AKS audit and runtime | API mutations, workload identity, runtime alert | Separate control-plane audit and node events |
| Azure Activity | ARM control-plane operations | Not a record of all data access |
| SQL Audit | Logins, permissions, configured object activity | Sensitive statements possible; separate storage |
| Extended Events | Bounded runtime diagnostics | Dropped events and overhead; not durable audit |
| Redis | Connection/auth failures, ACL events where supported, eviction | No authoritative financial history |
| Service Bus | Active/dead-letter counts, errors, runtime audit where supported | Aggregated operations cannot prove exact delivery or settlement |
| ASP.NET Core | Authentication/authorization outcomes, route templates | Framework logs can include paths or exception details |
| Financial SQL | Payment/audit/outbox facts | Does not capture denied requests rolled back |
| Independent settlement | Provider receipts and external manifest | Unknown outcomes need authoritative investigation |

Deploy collectors with distinct identities, private ingress and TLS; never trust client-supplied `tenantId`, severity or source as proof. Normalize after validating producer identity, source sequence where available, schema and size. Preserve original evidence under restricted custody; canonical normalized events are derivative. Quarantine malformed events with safe metadata, not uncontrolled raw payload. Store dead letters with bounded retention and named owner. Backpressure should protect payment capacity; required financial audit uses the same transaction, not best-effort logging. Monitor ingestion lag and dropped records per source; synthetic heartbeat must test end-to-end retrieval, not just process liveness.

### 2.3 Structured event schema

| Field | Type | Policy |
|---|---|---|
| EventId | UUID | Stable per observation across transport retry |
| SchemaVersion | integer | Reject unknown versions to quarantine |
| OccurredUtc / ObservedUtc | UTC timestamps | Keep clock uncertainty separately |
| Source / EventType | bounded enum | Verify producer and allowed event types |
| Outcome / Reason | bounded enum | No free-form exception text |
| ActorRef / TenantRef | scoped pseudonymous identifiers | Restricted join capability; no universal metric labels |
| OperationId | optional opaque business reference | Restricted access; not external bearer credential |
| TraceId | W3C trace identifier | Correlation only; incoming values untrusted |
| PolicyVersion / EntitlementRevision | optional numeric | Server-derived evidence |
| RuleVersion / CollectorVersion | bounded release identifier | Reproducible detection |
| EvidenceRef | opaque restricted pointer | No signed URLs or tokens in logs |

Treat pseudonyms as potentially personal data. Use domain-separated keyed pseudonyms when a controlled join is required, rotate keys with versioning; never hash low-entropy identifiers without a secret and claim anonymity. Do not log request bodies, authorization headers, cookie values, connection strings, SQL parameter values, personal addresses, document contents or raw secrets. Evidence requiring original sensitive data belongs in a separate case-bound vault. Metric label cardinality is limited to finite outcomes, region, service and route class. Actor/payment/case IDs are appropriate only in governed logs or evidence, not metric labels.

```mermaid
sequenceDiagram
 participant A as API
 participant D as SQL authority
 participant O as OTel collector
 participant S as SIEM
 A->>D: Authorized command with stable business ID
 D->>D: Commit postings audit outbox atomically
 D-->>A: Result or acknowledgement loss
 A-->>O: Attempt observation (may be unknown)
 O-->>S: Deduplicated diagnostic event
 D-->>S: Restricted durable audit export
 Note over S: Correlate; never infer commit from HTTP success alone
```

### 2.4 Detection engineering lifecycle

Start from asset and threat model. Express a hypothesis, needed telemetry, adversary behavior, benign analogues and intended action. Define threshold and grouping scope; choose event-time window with delayed-ingestion overlap. Evaluate on labeled synthetic fixtures and authorized historical samples. Measure precision, recall, alert volume and coverage by asset. Review rules as code, sign release, deploy shadow mode, compare outputs, promote gradually and assign rollback owner. Correlation must preserve underlying observations and evidence; never suppress unrelated activity merely because one account is already in a case.

| Rule | Hypothesis | Evidence | ATT&CK mapping where appropriate | Response |
|---|---|---|---|---|
| D01 | Repeated denied financial actions | API authorization outcome | Business-specific, no forced technique | Triage actor and resource scope |
| D02 | Valid account behavior deviates from expected use | Entra plus activity and endpoint | T1078; DET0560 | Investigate current session and privilege |
| D03 | Unexpected entitlement change followed by access | Identity/admin and SQL evidence | T1098 candidate | Verify change ticket; revoke if confirmed |
| D04 | Unusual data export volume | DLP, DB audit, destination metadata | Exfiltration hypothesis, not confirmed | Restrict export, preserve evidence |
| D05 | Ransomware-like file activity | EDR plus file/backup integrity | T1486; DET0215 | Isolate affected assets, preserve evidence |
| D06 | Audit source becomes silent | Heartbeat and ingestion lag | Control degradation, not automatic attack | Investigate pipeline and independent source |
| D07 | Unknown payment result after abnormal auth | API, SQL receipts, identity | Business-specific | Freeze affected authority, reconcile |
| D08 | Unexpected workload identity or image | Admission, deployment and runtime | Context-dependent | Compare approved release, isolate workload |
| D09 | Broker backlog or DLQ spike | Service Bus and outbox metrics | Not necessarily security | Verify causes and settlement obligations |
| D10 | Privileged access outside approved change | PIM, Azure Activity, target audit | T1078 candidate | Validate break-glass/approval record |
| D11 | Redis auth failures plus changed ACL | Cache audit/control plane | Context-dependent | Restrict affected identity, no ledger changes |
| D12 | Missing exact financial legs | SQL and independent expected manifest | Business integrity | Stop promotion and reconcile |

ATT&CK is a behavior taxonomy, not a severity calculator. Use current technique and detection-strategy identifiers; document version and data coverage. A rule mapping alone does not demonstrate detection coverage. Threat intelligence objects require source, observation time, confidence, scope and expiration. A shared cloud IP can produce false associations; do not auto-block a whole network from a single low-confidence IOC. STIX/TAXII can exchange structured intelligence; enforce ingestion trust and expiration. UEBA requires privacy review, interpretable reasons, peer-group baselines and an appeal path for employees. Anomaly scores indicate deviation, not culpability.

### 2.5 Correlation, triage and severity

```mermaid
flowchart TD
 A[Alert with stable fingerprint] --> B{Source healthy and event valid?}
 B -- No --> C[Telemetry quality case]
 B -- Yes --> D[Enrich asset identity change and time]
 D --> E{Corroborated harm or credible exposure?}
 E -- No --> F[Investigate or close with evidence]
 E -- Yes --> G[Incident owner and severity]
 G --> H[Scoped containment proposal]
 H --> I[Verify actual effect]
 I --> J[Eradicate recover reconcile]
```

Deduplicate within rule version, entity and stable event window; avoid collision between tenants. A case grouping key is not the same as an action idempotency key. Use overlap for late events; record watermark and replay horizon. Join identity using trusted directory/object IDs or approved pseudonyms with time validity, not display names. A temporal join is a correlation, not causation. For many-to-many joins deduplicate source events before joining; report distinct operation identities and cap fan-out. For missing telemetry, label the result indeterminate. Never convert absent logs to zero failures.

| Severity (illustrative) | Trigger | Proposed acknowledgment objective | Owner |
|---|---|---|---|
| SEV1 | Credible ongoing financial integrity compromise, widespread critical outage, serious exposure | 5 min | Incident commander + treasury/DPO |
| SEV2 | Confirmed scoped compromise or high-risk suspected harm | 15 min | SOC lead and resource owner |
| SEV3 | Limited suspicious activity with bounded impact | 1 hour | Analyst |
| SEV4 | Low-risk anomaly / control improvement | Next business day | Detection owner |

These are internal example SLOs, not statutory notification deadlines. Escalate based on uncertainty and worst credible impact. Record analyst disposition true positive, benign true positive, false positive, inconclusive; do not classify every uninvestigated alert as false positive. Enrich with change calendar and risk; attacker-controlled comments or evidence text are untrusted. Record incident timestamps, assumptions, scope, affected customers, transactions, services and jurisdictions. Decide containment options by expected harm avoided, business impact, reversibility, legal constraints and evidence preservation.

### 2.6 Response, forensics and evidence custody

Preparation: inventories, contact roster, authority matrix, offline playbooks, emergency communication and clean recovery images. Detection/analysis: establish facts and uncertainty; preserve volatile evidence when safe. Containment: prevent further damage, scope actions and verify resource-side effects. Eradication: trusted rebuild, patch causes, replace credentials and review persistent configuration. Recovery: validate authority, service and financial history. Improvement: blameless review with accountable actions and dates. Safety and stopping active harm may take precedence over capturing volatile data; document tradeoff.

Evidence register fields: evidence ID, case ID, source, acquisition authority, acquisition time, tool/version, original path as restricted metadata, byte count, SHA-256, custody transfer, storage locator, purpose and retention/legal hold. Hash at acquisition and after every copy. Sign a manifest with separately governed signing authority and retain it externally (Guide 06). A hash alone does not prove origin or capture completeness; an attacker controlling capture can fabricate consistent artifacts. Retain immutable originals, use verified working copies, limit examiner access, record each access and export. Store encryption keys separately and test restoration. Never run unknown recovered executables. Use approved forensic specialists for memory/disk capture; avoid ad hoc destructive collection.

```mermaid
flowchart LR
 S[Authorized source] --> A[Acquisition manifest]
 A --> H[Hash and sign manifest]
 H --> W[Independent immutable storage]
 W --> C[Verified working copy]
 C --> I[Investigation]
 I --> R[Case report and custody log]
```

SOAR playbooks should create durable intents rather than assume synchronous connector success. Use action ID, exact target, scope, expected policy revision, expiry, approval, attempt/fence, observed effect and result evidence. For safe idempotent operations read current state and compare desired state; timeouts remain Unknown until verified. Prevent loops where containment alerts trigger the same action repeatedly. Preapprove narrow reversible containment when justified; broad freezes, irreversible actions, destructive changes and recovery need separate authorization. Never grant a responder financial posting permissions. Emergency containment may use a separately authorized break-glass path; reconcile it afterward. Do not let a malicious log line or external threat-intel result instruct an automation engine to execute commands.

### 2.7 Notification and crisis communications

GDPR Article 33: controller notifies competent supervisory authority without undue delay and where feasible within 72 hours after awareness, unless breach unlikely to risk individuals' rights/freedoms. Processor informs controller without undue delay. Article 34 requires communication to individuals without undue delay for likely high risk, subject to exceptions. Document facts, effects and remediation; phased notification is possible where information cannot be supplied at once. Record delay reasons. Source: [GDPR](https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/).

Singapore PDPA Part 6A: assess suspected breach reasonably and expeditiously; significant harm or significant scale (prescribed threshold 500 affected individuals) triggers Commission notification. Under section 26D notify as soon as practicable and no later than three calendar days after the day the notifiable-breach assessment was made. Notify affected individuals as soon as practicable for significant-harm cases subject to statutory exceptions; significant scale alone is not the same individual-notification trigger. Data intermediaries notify the engaging organization without undue delay when applicable. See [PDPA](https://sso.agc.gov.sg/Act/PDPA2012?ProvIds=P16A-) and [notification regulations](https://sso.agc.gov.sg/SL/PDPA2012-S64-2021?WholeDoc=1). Do not equate calendar-day deadline with 72 elapsed hours. Counsel determines applicable threshold, awareness, exceptions and timing.

Singapore financial institutions have independent MAS technology-risk, business continuity and incident reporting duties; consult the current instrument for the institution type via [MAS Cyber Security](https://www.mas.gov.sg/regulation/cyber-security) and [Operational Resilience](https://www.mas.gov.sg/regulation/operational-resilience). Relevant incidents may require much earlier reporting than privacy law; maintain a vetted notification matrix and 24/7 contact path. Do not use an old consultation as binding law or wait for a privacy decision before considering MAS reporting.

| Record | Required content |
|---|---|
| Detection time | UTC plus original timestamp, source and uncertainty |
| Awareness/assessment | Separate legal decision timestamps and owner |
| Known scope | Systems, data categories, estimated affected persons, uncertainty |
| Impact | Availability, confidentiality, financial integrity and obligations |
| Actions | Containment, mitigation and verified results |
| Communication | Regulator/customer/partner recipients, approved version, proof of delivery |
| Next update | Owner, time, outstanding facts |

Use approved communication channels outside affected identity domain if necessary. Provide accurate known facts, actionable customer protection and update commitments; never ask customers for credentials. Separate privileged internal forensic details from public communications. Preserve versions and avoid speculation on attribution. Legal review must not become an excuse for missed deadlines.

### 2.8 Regional banking recovery and financial truth

```mermaid
flowchart TD
 A[Incident freeze] --> B[Preserve independent evidence]
 B --> C[Replace compromised authority]
 C --> D[Restore into quarantine]
 D --> E[Verify keys identities privacy history]
 E --> F[Verify independent old-writer fencing]
 F --> G[Exact financial reconciliation]
 G --> H{All mandatory evidence current?}
 H -- No --> D
 H -- Yes --> I[Approved higher epoch and staged reopen]
```

Routing changes, DNS, network isolation, cluster restart or revoked cloud token do not necessarily terminate established database sessions. Revoke target privileges, validate actual effect and enforce resource-side write epochs. A restored SQL gate cannot independently fence a different primary: require an external verified exclusive ownership mechanism per Distributed Systems Guide 17. Maintain pending, unknown, confirmed and rejected external settlement states; do not release holds or issue new provider IDs while outcome unknown. Keep independent expected instructions and external confirmations, compare exact signed posting legs and amounts, opening and closing balances, unique receipts and outbox/inbox coverage. A cryptographically valid ledger can contain wrong but consistently recorded transactions. Preserve both evidence and financial recovery journal outside compromised scope.

## 03 — Capability comparison matrices

| Capability | SIEM | XDR | EDR | NDR | SOAR |
|---|---|---|---|---|---|
| Broad log query | Strong | Supported sources | Endpoint scope | Network scope | Via connector |
| Endpoint process lineage | Imported | Integrated where supported | Strong | Limited | Orchestrates |
| Network flows | Imported | Supported integration | Partial | Strong | Orchestrates |
| Cross-source incident correlation | Strong | Strong within coverage | Limited | Limited | Case routing |
| Target containment | Connector | Supported actions | Endpoint | Network integration | Governed workflow |
| Financial evidence | Imported restricted facts | Not authoritative | No | No | Not authoritative |

| Storage | Use | Tradeoff |
|---|---|---|
| Log Analytics hot tables | Fast investigation | Ingestion/query cost, privacy |
| Archive/object store | Long-term evidence | Retrieval time, integrity verification |
| SQL transactional audit | Business commit evidence | Write/log overhead and privilege boundary |
| SQL Audit files | Engine security activity | Sensitive statement risk, rollover |
| OTel sampled traces | Causal performance investigation | Sampling and gaps |
| Redis cache | Short-lived derived enrichment | Eviction, failover and stale values |
| SQL Ledger external digest | Historical tamper detection | Does not prove missing expected records |

| Response strategy | Benefit | Risk | Selection |
|---|---|---|---|
| Alert only | No automatic disruption | Slow containment | Weak signal |
| Scoped automatic isolation | Low latency | False-positive impact | Preapproved bounded target |
| Human-approved action | Context and accountability | Delay | High-impact actions |
| Financial freeze | Stops new posting authorization | Availability/settlement backlog | Credible integrity compromise |
| Trusted rebuild | Removes suspect runtime | Recovery time | Confirmed compromise |
| Regional promotion | Restores capacity | Split brain | Independent fencing and reconciliation |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Adverse signal] --> B{Credible ongoing severe harm?}
 B -- Yes --> C[Emergency scoped containment and evidence]
 B -- No --> D[Validate and enrich]
 D --> E{Confirmed or credible incident?}
 E -- No --> F[Document disposition and tune]
 E -- Yes --> C
 C --> G{Financial authority affected?}
 G -- Yes --> H[Freeze scope and reconcile unknown effects]
 G -- No --> I[Verify target containment]
 H --> I
 I --> J[Eradicate and independently verify recovery]
```

Selection rules: use SIEM for cross-system queries; XDR/EDR for supported endpoint investigation; NDR for network context; SOAR for scoped, idempotent action coordination. If source is silent, investigate visibility first. If evidence is sensitive, preserve restricted original and send minimal derived event. If a high-risk operation times out, verify desired state before retry. If a legal trigger is plausible, notify compliance immediately regardless of technical confidence. If recovery cannot prove exclusive authority, keep financial writes closed. Choose measurable controls according to critical assets and threat scenarios rather than vendor feature count.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Environment and reproducibility

Use a disposable SQL Server 2022 Developer instance, .NET 10 patched SDK, isolated Redis and approved test Entra tenant. Use separate test users, never real customer data. Install reviewed exact versions of Microsoft.Data.SqlClient, Microsoft.AspNetCore.Authentication.JwtBearer, Microsoft.EntityFrameworkCore.SqlServer, OpenTelemetry.Extensions.Hosting, OpenTelemetry.Instrumentation.AspNetCore, OpenTelemetry.Exporter.OpenTelemetryProtocol, StackExchange.Redis and xUnit. Follow Guide 10 for package sources and lock files. Create `IncidentLab/Api`, `Tests`, `evidence`, `detections`, `collector`. Use approved local HTTPS and no external exposure. Record OS, SDK, SQL version, package lock hashes, detector versions and environment IDs. Cloud-specific labs require authorized subscription, licenses and connectors. Record cost limits and cleanup.

```bash
dotnet new sln -n IncidentLab
dotnet new web -n Api -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Api Tests
# Add reviewed exact package versions, generate and review lock files first.
dotnet restore --locked-mode
dotnet build -c Release --no-restore
dotnet test -c Release --no-build --no-restore
```

Do not collect real tokens, connection strings or production raw logs. The financial baseline below is copied from the preceding cloud security guide with the database renamed. It is an internal transfer, not external settlement. Reuse the same synthetic maker/checker mapping; no incompatible financial schema is invented. Incident lab adds a freeze gate for new approvals only; broader containment and independent regional fencing are extensions.

### Lab B — Financial application baseline (reused, not a new ledger)

The following blocks are adapted from Guide 11 Lab B, renamed `IncidentFinancialLab`. They establish the application whose security observations and effects must be reconciled. The test identity setup, scope and client allowlists are described in Guide 04 and Guide 05. Configure actual test Entra application IDs and database principals; grant only mapped procedures. The core is an internal transfer lab, not external settlement. Production step-up proof and risk decisions remain separate integration requirements. Cloud deployment and admission controls cannot bypass this financial authorization.

#### B.1 SQL financial authority

Reused SQL core from Guide 04, including mapped wrappers and restricted role. It deliberately serializes membership changes with financial effects. Mapping is immutable in fixture; production mapping changes must share the authoritative serialization boundary. A compromised runtime with procedure access can impersonate a mapped subject, so independently verified transaction proof and workload isolation remain necessary for that threat. Do not grant runtime direct table access. Apply both blocks before assigning role. Replace fixture directory/object IDs with dedicated test registration/user values, retaining internal actor IDs.

```sql
CREATE DATABASE IncidentFinancialLab;
GO
ALTER DATABASE IncidentFinancialLab SET COMPATIBILITY_LEVEL = 160;
GO
USE IncidentFinancialLab;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
 ApprovalLimitMinor bigint NOT NULL DEFAULT 0 CHECK(ApprovalLimitMinor>=0),
 EntitlementRevision bigint NOT NULL DEFAULT 1,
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
 Action varchar(20) NOT NULL, PolicyVersion bigint NULL, EntitlementRevision bigint NULL, OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, PRIMARY KEY(TenantId,PaymentId,EventType));
-- Replace the first two UUIDs with test users' approved internal IDs.
INSERT dbo.Member(TenantId,ActorId,CanMake,CanCheck,Active) VALUES
 (1,'11111111-1111-1111-1111-111111111111',1,1,1),
 (1,'22222222-2222-2222-2222-222222222222',0,1,1),
 (2,'33333333-3333-3333-3333-333333333333',1,1,1);
INSERT dbo.Account VALUES
 (1,1,100000,'11111111-1111-1111-1111-111111111111'),
 (1,2,50000,'22222222-2222-2222-2222-222222222222'),
 (2,1,90000,'33333333-3333-3333-3333-333333333333');
CREATE TABLE dbo.CheckerScope(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL, SourceId int NOT NULL,
 PRIMARY KEY(TenantId,ActorId,SourceId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.PolicyGate(Id int PRIMARY KEY CHECK(Id=1),
 Version bigint NOT NULL, Frozen bit NOT NULL);
INSERT dbo.PolicyGate VALUES(1,1,0);
UPDATE dbo.Member SET ApprovalLimitMinor=50000 WHERE TenantId=1;
INSERT dbo.CheckerScope VALUES
 (1,'22222222-2222-2222-2222-222222222222',1),
 (1,'11111111-1111-1111-1111-111111111111',1);
GO
CREATE OR ALTER PROCEDURE dbo.CreatePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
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
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state varchar(12),
  @version binary(8),@limit bigint,@policy bigint,@revision bigint,@frozen bit,@src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @policy=Version,@frozen=Frozen FROM dbo.PolicyGate WITH(HOLDLOCK) WHERE Id=1;
  IF @policy IS NULL OR @frozen=1 THROW 51002,'Not authorized',1;
  SELECT @limit=ApprovalLimitMinor,@revision=EntitlementRevision FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1;
  IF @limit IS NULL THROW 51002,'Not authorized',1;
  SELECT @maker=MakerId,@checker=CheckerId,@state=State,@version=Version,
    @src=SourceId,@dst=DestinationId,@amount=AmountMinor
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL THROW 51004,'Not found',1;
  IF @maker=@ActorId OR @amount>@limit THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.CheckerScope WITH(HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND SourceId=@src)
    THROW 51002,'Not authorized',1;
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
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action,PolicyVersion,EntitlementRevision)
    VALUES(@TenantId,@PaymentId,@ActorId,'Approved',@policy,@revision);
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
 AND ((m.CanMake=1 AND p.MakerId=@ActorId) OR (m.CanCheck=1 AND EXISTS(SELECT 1 FROM dbo.CheckerScope c WHERE c.TenantId=p.TenantId AND c.ActorId=@ActorId AND c.SourceId=p.SourceId)));
END;
GO
CREATE ROLE payment_api;



-- Production: remove the failure switch from the deployed procedure signature.
-- Provision a separate least-privilege login/user using approved identity tooling.
-- ALTER ROLE payment_api ADD MEMBER [approved_api_user];
```

```sql
USE IncidentFinancialLab;
GO
CREATE TABLE dbo.ExternalIdentity(
 DirectoryId uniqueidentifier NOT NULL, ObjectId uniqueidentifier NOT NULL,
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 PRIMARY KEY(DirectoryId,ObjectId,TenantId),
 UNIQUE(TenantId,ActorId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId));
GO
-- DBA only: replace placeholders with actual test directory/OIDs and keep internal actor IDs unchanged.
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<maker-oid>',1,'11111111-1111-1111-1111-111111111111');
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<checker-oid>',1,'22222222-2222-2222-2222-222222222222');
CREATE OR ALTER PROCEDURE dbo.CreateMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.CreatePayment @TenantId,@actor,@PaymentId,@SourceId,@DestinationId,@AmountMinor;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApproveMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,@ExpectedVersion binary(8)
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ApprovePayment @TenantId,@actor,@PaymentId,@ExpectedVersion;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ReadPayment @TenantId,@actor,@PaymentId;
END;
GO
GRANT EXECUTE ON dbo.CreateMapped TO payment_api;
GRANT EXECUTE ON dbo.ApproveMapped TO payment_api;
GRANT EXECUTE ON dbo.ReadMapped TO payment_api;
GO
-- DBA: separate authorization transaction for revocation, same member row locked by approval.
CREATE OR ALTER PROCEDURE dbo.RevokeMember @TenantId int,@ActorId uniqueidentifier AS
BEGIN
 SET XACT_ABORT ON; SET NOCOUNT ON;
 UPDATE dbo.Member SET Active=0,EntitlementRevision=EntitlementRevision+1
 WHERE TenantId=@TenantId AND ActorId=@ActorId;
END;
GO
```

#### B.2 Hardened ASP.NET Core bearer API

Adapted Guide 04 API with strict JSON contract, small body cap, no-store, safe error mapping, security response headers and bounded concurrency. Use HTTPS endpoint directly; if deployed behind proxy configure forwarded headers only for known proxies before authentication and scheme handling. The code below is a single Program.cs for the bearer API, not the BFF or upload host. .NET 10 System.Text.Json rejects duplicate properties using AllowDuplicateProperties=false; verify this with real HTTP integration tests. Body cap covers this JSON API only, not upload extension. Configure ingress header limits, connection limits and timeouts independently. No HTTP body logging. Do not enable developer exception page. Existing handler maps unknown SQL outcomes conservatively.

```csharp
using System.Data;
using System.Text.Json.Serialization;
using System.Security.Claims;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
b.WebHost.ConfigureKestrel(o => {
    o.Limits.MaxRequestBodySize = 16 * 1024;
    o.Limits.MaxRequestHeadersTotalSize = 16 * 1024;
    o.Limits.RequestHeadersTimeout = TimeSpan.FromSeconds(10);
});
b.Services.ConfigureHttpJsonOptions(o => {
    var j = o.SerializerOptions;
    j.PropertyNameCaseInsensitive = false;
    j.UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow;
    j.AllowDuplicateProperties = false;
    j.NumberHandling = JsonNumberHandling.Strict;
    j.MaxDepth = 8;
});
string Required(string k) => b.Configuration[k] ?? throw new InvalidOperationException(k);
var directory = Guid.Parse(Required("Auth:Directory"));
var issuer = $"https://login.microsoftonline.com/{directory:D}/v2.0";
var audience = Guid.Parse(Required("Auth:Audience")).ToString("D");
var interactive = b.Configuration.GetSection("Auth:InteractiveClients").Get<string[]>()
    ?.Select(Guid.Parse).ToHashSet() ?? throw new InvalidOperationException("InteractiveClients");
if (interactive.Count == 0) throw new InvalidOperationException("No approved client");
var worker = Guid.Parse(Required("Auth:WorkerClient"));
if (interactive.Contains(worker)) throw new InvalidOperationException("Separate workload required");
var cs = Required("ConnectionStrings:Bank");
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = issuer;
    o.Audience = audience;
    o.MapInboundClaims = false;
    o.RequireHttpsMetadata = true;
    o.SaveToken = false;
    o.IncludeErrorDetails = false;
    o.TokenValidationParameters = new TokenValidationParameters
    {
        ValidateIssuer = true, ValidIssuer = issuer,
        ValidateAudience = true, ValidAudience = audience,
        IgnoreTrailingSlashWhenValidatingAudience = false,
        ValidateLifetime = true, RequireExpirationTime = true,
        ValidateIssuerSigningKey = true, RequireSignedTokens = true,
        ClockSkew = TimeSpan.FromSeconds(30),
        ValidAlgorithms = [SecurityAlgorithms.RsaSha256]
    };
});
static bool ClaimGuid(ClaimsPrincipal p, string type, Guid expected) =>
    Guid.TryParse(p.FindFirst(type)?.Value, out var value) && value == expected;
static bool HasScope(ClaimsPrincipal p, string required) =>
    p.FindAll("scp").SelectMany(x => x.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries))
       .Contains(required, StringComparer.Ordinal);
b.Services.AddAuthorization(o =>
{
    foreach (var scope in new[] { "Payments.Read", "Payments.Create", "Payments.Approve" })
        o.AddPolicy(scope, p => p.RequireAuthenticatedUser().RequireAssertion(c =>
            ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
            Guid.TryParse(c.User.FindFirst("oid")?.Value,out _) &&
            Guid.TryParse(c.User.FindFirst("azp")?.Value,out var client) && interactive.Contains(client) &&
            c.User.FindFirst("idtyp")?.Value != "app" && HasScope(c.User,scope)));
    o.AddPolicy("Settlement.Read",p => p.RequireAuthenticatedUser().RequireAssertion(c =>
        ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
        ClaimGuid(c.User,"azp",worker) && c.User.FindFirst("idtyp")?.Value == "app" &&
        !c.User.HasClaim(x=>x.Type=="scp") && c.User.FindAll("roles").Any(x=>x.Value=="Settlement.Read")));
    // Unclassified endpoints deny by default (not merely authenticated).
    o.FallbackPolicy = new AuthorizationPolicyBuilder().RequireAssertion(_=>false).Build();
    o.DefaultPolicy = o.FallbackPolicy;
});
b.Services.AddProblemDetails();
b.Services.AddRateLimiter(o => {
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("db",x=>{x.PermitLimit=12;x.QueueLimit=0;});
});
b.Services.AddSingleton(new Store(cs));
var app=b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.Use(async (ctx,next)=>{
    ctx.Response.Headers.CacheControl="no-store";
    ctx.Response.Headers["X-Content-Type-Options"]="nosniff";
    ctx.Response.Headers["Referrer-Policy"]="no-referrer";
    await next();
});
if (!app.Environment.IsDevelopment()) app.UseHsts();
app.UseHttpsRedirection();
app.UseAuthentication(); app.UseAuthorization(); app.UseRateLimiter();
static Guid ActorObject(ClaimsPrincipal p)=>Guid.Parse(p.FindFirst("oid")!.Value);
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,CreateDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    if(tenant<=0 || id==Guid.Empty || body.SourceId<=0 || body.DestinationId<=0 ||
       body.SourceId==body.DestinationId || body.AmountMinor is <1 or >150000) return Results.BadRequest();
    try { await store.Create(tenant,directory,ActorObject(user),id,body,ct);
      return Results.Accepted($"/tenants/{tenant}/payments/{id}"); }
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Create").RequireRateLimiting("db");
app.MapGet("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    try {var result=await store.Read(tenant,directory,ActorObject(user),id,ct);
      return result is null?Results.NotFound():Results.Ok(result);}
    catch(SqlException e) when(e.Number==51002){return Results.NotFound();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Read").RequireRateLimiting("db");
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}/approve",async (int tenant,Guid id,ApproveDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    byte[] version;
    try {version=Convert.FromBase64String(body.Version??"");}
    catch(FormatException){return Results.BadRequest();}
    if(version.Length!=8) return Results.BadRequest();
    try {await store.Approve(tenant,directory,ActorObject(user),id,version,ct);return Results.NoContent();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Approve").RequireRateLimiting("db");
// Deliberately nonfinancial probe, not a settlement write grant.
app.MapGet("/worker/capability",()=>Results.Ok(new{capability="Settlement.Read"}))
   .RequireAuthorization("Settlement.Read");
app.Run();
static IResult Map(SqlException e)=>e.Number switch
{
    51001=>Results.Problem(statusCode:400,title:"Invalid instruction"),
    51002=>Results.Problem(statusCode:403,title:"Not authorized"),
    51004=>Results.NotFound(),
    51003 or 51005=>Results.Problem(statusCode:409,title:"Payment conflict"),
    _=>Results.Problem(statusCode:503,title:"Outcome not established",
         detail:"Verify the original payment identity before any replay.")
};
public record CreateDto(
    [property:JsonRequired] int SourceId,
    [property:JsonRequired] int DestinationId,
    [property:JsonRequired] long AmountMinor);
public record ApproveDto([property:JsonRequired] string Version);
public record PaymentView(Guid PaymentId,Guid MakerId,int SourceId,int DestinationId,long AmountMinor,string State,byte[] Version);
public sealed class Store(string cs)
{
    static SqlCommand Command(SqlConnection c,string proc,int t,Guid d,Guid actor,Guid id)
    {
        var q=new SqlCommand(proc,c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=t;
        q.Parameters.Add("@DirectoryId",SqlDbType.UniqueIdentifier).Value=d;
        q.Parameters.Add("@ObjectId",SqlDbType.UniqueIdentifier).Value=actor;
        q.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
        return q;
    }
    public async Task Create(int t,Guid d,Guid a,Guid id,CreateDto x,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.CreateMapped",t,d,a,id);
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=x.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=x.DestinationId;
        q.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=x.AmountMinor;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task Approve(int t,Guid d,Guid a,Guid id,byte[] v,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ApproveMapped",t,d,a,id);
        q.Parameters.Add("@ExpectedVersion",SqlDbType.Binary,8).Value=v;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task<PaymentView?> Read(int t,Guid d,Guid a,Guid id,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ReadMapped",t,d,a,id);
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetGuid(1),r.GetInt32(2),r.GetInt32(3),r.GetInt64(4),r.GetString(5),r.GetFieldValue<byte[]>(6)):null;
    }
}
public partial class Program { }
```

The JSON naming policy remains camelCase. Expected create body is `{"sourceId":1,"destinationId":2,"amountMinor":12500}`. Extra fields or duplicate names should return a generic 400; unsupported content type should fail. For approvals version is Base64 from GET; version comparison is authoritative SQL. `Accepted` means a pending instruction exists, not posted or externally settled. A subsequent 403/429/503 does not disprove a prior commit. For invalid token, 401; for scope refusal, 403; hidden read resource, 404. No automatic unsafe HTTP retry. A dedicated API audience and required scope protect against ID-token substitution; test actual issuer claim profiles. App-only capability route is nonfinancial. Add edge/global limits before expensive auth; the local 12-permit limiter is not fleet-wide protection. Safe log configuration must also cover reverse proxy and framework diagnostics; do not infer redaction from this code alone.

#### B.3 EF Core and parameterized access

The core API intentionally uses procedure-only SqlClient. The following is a separate read-side extension using an approved projection and distinct constrained read identity. A tenant filter does not authorize account access; call current resource policy before materializing protected data, or expose a principal-scoped view/procedure. This example demonstrates only parameterization against a synthetic catalogue, not customer statements.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class ProductRow {
 public int TenantId {get;set;} public int Id {get;set;}
 public string Name {get;set;} = "";
 public long PriceMinor {get;set;}
}
public sealed record ProductView(int Id,string Name,long PriceMinor);
public sealed class CatalogDb(DbContextOptions<CatalogDb> options, int tenant):DbContext(options) {
 public DbSet<ProductRow> Products => Set<ProductRow>();
 protected override void OnModelCreating(ModelBuilder m) {
  var e=m.Entity<ProductRow>();e.ToTable("Product");e.HasKey(x=>new{x.TenantId,x.Id});
  e.HasQueryFilter("Tenant",x=>x.TenantId==tenant);
 }
 public Task<List<ProductView>> Search(string term,string order,CancellationToken ct) {
  if(term.Length>64) throw new ArgumentException("Term too long");
  var q=Products.AsNoTracking().Where(x=>x.Name.Contains(term));
  q=order switch {
   "name"=>q.OrderBy(x=>x.Name).ThenBy(x=>x.Id),
   "price"=>q.OrderBy(x=>x.PriceMinor).ThenBy(x=>x.Id),
   _=>throw new ArgumentException("Unsupported order")};
  return q.Take(50).Select(x=>new ProductView(x.Id,x.Name,x.PriceMinor)).ToListAsync(ct);
 }
}
```

Fixture: create `dbo.Product(TenantId int, Id int, Name nvarchar(64), PriceMinor bigint, PRIMARY KEY(TenantId,Id))` in separate DB; seed two tenants. Explicitly construct context with verified tenant, not route value alone. Grant read-only catalogue permissions; no payment ledger access. Inspect SQL generated by `ToQueryString` with synthetic data only, verify parameters and tenant predicate, test unsupported sort and maximum length. For raw SQL use `FromSql` interpolated overload on DbSet or explicit `SqlParameter` with constant statement; do not build raw SQL text by concatenation. Use Guide 03 RLS exercise for independent principal enforcement. Disable sensitive data logging. A compromised app with shared reader can bypass filter; distinct tenant principal/RLS for stronger boundary. Architecture checks prohibit `IgnoreQueryFilters` and raw SQL outside reviewed infrastructure.

### Lab C — Structured security observations and OpenTelemetry

Extend the Lab B Program.cs (do not run a second unauthenticated payment API). Add the following registration before `b.Build()` and insert the middleware after the no-store middleware but before authentication. It observes final status where available, uses only fixed route classes and emits bounded metric labels. ASP.NET Core exception handler can change the response after middleware unwinds; mark thrown paths unknown rather than invent final status. This is diagnostic evidence, not a durable denial audit. Add `using System.Diagnostics; using System.Diagnostics.Metrics; using OpenTelemetry.Trace; using OpenTelemetry.Metrics; using OpenTelemetry.Resources;` and `using OpenTelemetry.Logs;`. Configure `OTEL_EXPORTER_OTLP_ENDPOINT` via trusted deployment configuration; local collector on isolated network, production TLS/auth. Do not add auto HTTP header or body capture.

```csharp
// Before b.Build()
b.Services.AddSingleton<SecuritySignals>();
b.Services.AddOpenTelemetry()
    .ConfigureResource(r => r.AddService("bank.payments"))
    .WithTracing(t => t.AddAspNetCoreInstrumentation()
        .AddSource(SecuritySignals.Name).AddOtlpExporter())
    .WithMetrics(m => m.AddMeter(SecuritySignals.Name).AddOtlpExporter());
b.Logging.AddOpenTelemetry(o => {
    o.IncludeFormattedMessage = false;
    o.IncludeScopes = false;
    o.AddOtlpExporter();
});
// After no-store middleware, before UseAuthentication:
app.Use(async (ctx, next) => {
    var s = ctx.RequestServices.GetRequiredService<SecuritySignals>();
    var route = (ctx.GetEndpoint() as Microsoft.AspNetCore.Routing.RouteEndpoint)
        ?.RoutePattern.RawText switch {
        "/tenants/{tenant:int}/payments/{id:guid}/approve" => "approve",
        "/tenants/{tenant:int}/payments/{id:guid}" when HttpMethods.IsPost(ctx.Request.Method) => "create",
        "/tenants/{tenant:int}/payments/{id:guid}" => "read",
        _ => "other"
    };
    var start = Stopwatch.GetTimestamp();
    var outcome = "unknown";
    try {
        await next();
        outcome = ctx.Response.StatusCode switch {
            401 => "unauthenticated", 403 => "denied", 404 => "hidden_or_missing",
            409 => "conflict", 429 => "limited", 503 => "unavailable_or_unknown",
            >=200 and <300 => "accepted_response", _ => "other"
        };
    } finally {
        s.Record(route,outcome,Stopwatch.GetElapsedTime(start));
    }
});
```

Append the type below after Lab B's type declarations. In minimal hosting, ensure routing precedes this middleware (explicit `app.UseRouting()` if needed, verify endpoint selection in tests). Filter framework categories and configure an explicit logging allowlist at source and collector; the instrumentation above alone cannot ensure privacy. Do not export raw URL path/query or unrestricted exception messages; test actual exported records with synthetic canaries. Use separate restricted domain audit exporter for stable actor and payment references; the middleware intentionally omits them. Trace IDs may originate from caller-controlled headers and must not be used as proof of identity. Resource-side authorization remains in SQL.

```csharp
public sealed class SecuritySignals : IDisposable {
    public const string Name = "Bank.Security";
    private readonly Meter meter = new(Name);
    private readonly ActivitySource source = new(Name);
    private readonly Counter<long> attempts;
    private readonly Histogram<double> duration;
    private readonly ILogger<SecuritySignals> log;
    public SecuritySignals(ILogger<SecuritySignals> log) {
        this.log=log;
        attempts=meter.CreateCounter<long>("bank.security.attempts");
        duration=meter.CreateHistogram<double>("bank.security.duration","s");
    }
    public void Record(string route,string outcome,TimeSpan elapsed) {
        TagList tags = new() { {"route_class",route},{"outcome",outcome} };
        attempts.Add(1,tags); duration.Record(elapsed.TotalSeconds,tags);
        // Do not log request data or exception text. New observation identity per attempt.
        log.LogInformation("SecurityObservation {EventId} {SchemaVersion} {RouteClass} {Outcome}",
            Guid.NewGuid(),1,route,outcome);
        using var a=source.StartActivity("security.observation");
        a?.SetTag("bank.route_class",route); a?.SetTag("bank.outcome",outcome);
    }
    public void Dispose(){source.Dispose();meter.Dispose();}
}
```

`accepted_response` is a transport observation. An accepted creation may be pending; approval 204 may be replay. A 503 can mean no dispatch or a committed operation with lost acknowledgment. Use stable business identity and authoritative read. Test collector outage: requests remain bounded; authoritative financial audit remains in SQL, loss of diagnostic signal is alerted. Required denial audits, if mandated, need separately durable admission/audit path with documented availability behavior. Do not add a distributed synchronous SIEM call inside the payment transaction.

### Lab D — Collector pipeline, trace correlation and EF Core read projection

Use a pinned collector-contrib distribution. The following minimal local pipeline uses OTLP receivers on a dedicated isolated network and a debug exporter for synthetic metrics only. This is not production configuration. For production route logs and traces to approved protected exporters, enable mTLS and authentication, disk-backed bounded queues where supported, backpressure and loss monitoring. Trace/log sanitization must match actual semantic conventions and SDK versions. Do not assume a redaction processor removes everything sensitive. The collector's own telemetry is monitored independently. Guide 16 of Phase 03 contains the complete local observability lab with OTLP, Prometheus, trace propagation and a separate logical consumer.

```yaml
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 127.0.0.1:4317
      http:
        endpoint: 127.0.0.1:4318
processors:
  memory_limiter:
    check_interval: 1s
    limit_mib: 256
    spike_limit_mib: 64
  batch:
    timeout: 1s
exporters:
  debug:
    verbosity: basic
service:
  pipelines:
    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
```

The loopback receiver is for a same-host process only; container network addressing requires explicitly scoped listener and transport security. Logs/traces are not exported by this metrics-only sample; configure those separately before attempting correlation. W3C `traceparent` and `tracestate` propagation through HTTP and messaging should be parsed by SDK; persist validated trace linkage in outbox only when privacy policy permits. Consumer starts a new span or links producer context according to topology. Do not treat trace continuity as transaction authorization. Sample operational traces independently of required security evidence. Preserve original event ID when exporting audit rows across retries. Use event time and source commit evidence in correlations; identity values from an untrusted trace are not authoritative.

Add a constrained EF Core investigator projection in a separate read-only identity and database view. Case authorization must occur before query execution; the example is only a provider-side tenant restriction. The view exposes minimal audit facts, not payment payloads or raw identities. Create the view as DBA, grant SELECT only to a separately provisioned case reader; do not grant access to base tables. `TenantId` itself is restricted metadata. For shared multi-tenant reader compromise, use principal-bound RLS or dedicated tenant readers (Guide 08).

```sql
USE IncidentFinancialLab;
GO
CREATE VIEW dbo.CaseAuditView AS
SELECT AuditId,TenantId,Action,PolicyVersion,EntitlementRevision,OccurredUtc
FROM dbo.SecurityAudit;
GO
CREATE ROLE case_reader;
GRANT SELECT ON dbo.CaseAuditView TO case_reader;
```

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class CaseRow {
 public long AuditId {get;set;} public int TenantId {get;set;}
 public string Action {get;set;}="";
 public long? PolicyVersion {get;set;} public long? EntitlementRevision {get;set;}
 public DateTime OccurredUtc {get;set;}
}
public sealed class CaseDb(DbContextOptions<CaseDb> options,int tenant):DbContext(options) {
 public DbSet<CaseRow> Evidence => Set<CaseRow>();
 protected override void OnModelCreating(ModelBuilder b) {
    var e=b.Entity<CaseRow>();e.ToView("CaseAuditView");e.HasKey(x=>x.AuditId);
    e.HasQueryFilter("Tenant", x=>x.TenantId==tenant);
 }
 public Task<List<CaseRow>> Page(long after, CancellationToken ct) =>
    Evidence.AsNoTracking().Where(x=>x.AuditId>after).OrderBy(x=>x.AuditId)
    .Take(100).ToListAsync(ct);
}
```

Keyset pagination is for interactive browsing, not a reliable commit-order export checkpoint: SQL identity allocation may precede commit and transactions can commit out of order. Durable export requires CDC/commit-aware cursor or transactional outbox claim-and-ack with idempotent sink. Use Guide 16 distributed observability and Guide 06 messaging design. Case reader must not mutate financial data. Use `EnableSensitiveDataLogging(false)` (default) and avoid raw SQL diagnostics with customer data.

### Lab E — KQL detection-as-code and reproducible fixtures

Use a synthetic Log Analytics table `BankSecurity_CL` with columns `TimeGenerated:datetime, EventId:string, OccurredUtc:datetime, TenantRef:string, ActorRef:string, Source:string, EventType:string, Outcome:string, OperationId:string, TraceId:string, RuleInputVersion:int`. Provision custom table and Data Collection Rule / Logs Ingestion API through an approved deployment identity. The C# Lab C emits a smaller diagnostic schema; a separate authenticated normalization/audit adapter must populate these fields using trusted mappings; do not claim the custom table automatically appears from OTLP. For runnable query validation replace table with datatable fixtures below. Use restricted references only.

```kusto
let End = datetime(2026-12-12T08:00:00Z);
let BankSecurity_CL = datatable(TimeGenerated:datetime, EventId:string,
  OccurredUtc:datetime,TenantRef:string,ActorRef:string,Source:string,
  EventType:string,Outcome:string,OperationId:string,TraceId:string,RuleInputVersion:int)
[
 datetime(2026-12-12T07:58:00Z), "e1", datetime(2026-12-12T07:57:00Z), "t1", "a1", "api", "Approval", "denied", "p1", "trace1", 1,
 datetime(2026-12-12T07:58:01Z), "e1", datetime(2026-12-12T07:57:00Z), "t1", "a1", "api", "Approval", "denied", "p1", "trace1", 1,
 datetime(2026-12-12T07:58:05Z), "e2", datetime(2026-12-12T07:57:10Z), "t1", "a1", "api", "Approval", "denied", "p2", "trace2", 1,
 datetime(2026-12-12T07:58:10Z), "e3", datetime(2026-12-12T07:57:20Z), "t1", "a1", "api", "Approval", "denied", "p3", "trace3", 1,
 datetime(2026-12-12T07:58:10Z), "e4", datetime(2026-12-12T07:57:20Z), "t2", "a1", "api", "Approval", "denied", "p4", "trace4", 1
];
BankSecurity_CL
| where TimeGenerated between (End-15m .. End)
| where OccurredUtc between (End-10m .. End)
| where RuleInputVersion == 1 and EventType == "Approval" and Outcome == "denied"
| where isnotempty(ActorRef) and isnotempty(TenantRef) and isnotempty(EventId)
| summarize arg_max(TimeGenerated, *) by TenantRef, Source, EventId
| summarize Attempts=count(), First=min(OccurredUtc), Last=max(OccurredUtc)
    by TenantRef, ActorRef
| where Attempts >= 3
```

Expected one row t1/a1 with 3 attempts, not four (duplicate e1) and not t2. In production use a schedule-defined `End` (e.g. now()), overlap and stable alert grouping; threshold 3 is a toy fixture, not a production anomaly threshold. Detect conflicts in duplicate identity payloads separately (producer contract); arg_max alone can hide contradictory events. In Sentinel configure rule name D01, description, version, query frequency 5 minutes, lookback 15 minutes, severity and custom details. Rule grouping must not accidentally combine unrelated tenants. Do not map pseudonymous IDs to real account entity types unless the mapping is validated. Create incident from alert and test portal behavior. Store query version and test fixture with release hash.

Cross-source correlation example (synthetic normalized schema, not native Sentinel built-in table):

```kusto
let Cutoff=ago(30m);
let Changes=BankSecurity_CL
| where TimeGenerated>Cutoff and EventType=="EntitlementChanged"
| summarize arg_max(TimeGenerated,*) by TenantRef,Source,EventId
| project TenantRef,ActorRef,ChangeTime=OccurredUtc,ChangeId=EventId;
let Attempts=BankSecurity_CL
| where TimeGenerated>Cutoff and EventType=="Approval" and Outcome=="denied"
| summarize arg_max(TimeGenerated,*) by TenantRef,Source,EventId
| project TenantRef,ActorRef,AttemptTime=OccurredUtc,AttemptId=EventId;
Changes
| join kind=inner Attempts on TenantRef,ActorRef
| where AttemptTime between (ChangeTime .. ChangeTime+10m)
| summarize ChangeIds=make_set(ChangeId,50), First=min(AttemptTime),Last=max(AttemptTime)
    by TenantRef,ActorRef,AttemptId
```

This selects time-correlated observations, not proof of malicious change. Production use a bounded workload, restrict scope, handle missing actor mapping and estimate join cardinality. Detect missing sources with an independently maintained expected source inventory:

```kusto
let Expected=datatable(Source:string)["api","sql-audit","identity","bus"];
let Seen=BankSecurity_CL
| where TimeGenerated>ago(15m) and EventType=="Heartbeat"
| summarize LastSeen=max(TimeGenerated) by Source;
Expected | join kind=leftouter Seen on Source
| where isnull(LastSeen) or LastSeen < ago(5m)
| project Source, LastSeen, Status="missing_or_late"
```

Run fixture where one source is absent; ensure exactly that source becomes a visibility incident. In production scope expected inventory to region/cell and verified producers; heartbeat age uses ingestion plus original occurrence age and sequence to prevent stale replay appearing healthy. D01 threshold changes, entity mapping and schedule changes require peer review. Use [Sentinel analytics rules](https://learn.microsoft.com/azure/sentinel/sentinel-analytic-rules-creation), [entity mapping](https://learn.microsoft.com/azure/sentinel/map-data-fields-to-entities), [Defender custom detection](https://learn.microsoft.com/en-us/microsoft-365/security/defender/custom-detection-rules) and [KQL](https://learn.microsoft.com/kusto/query/). Native Defender XDR tables and custom Log Analytics tables differ; adapt validated schema rather than assume all fields exist.

### Lab F — SQL Audit and Extended Events

Use a DBA-approved dedicated file target writable by SQL Server service identity, e.g. `/var/opt/mssql/audit/` on isolated Linux SQL Server. Ensure filesystem ACL, volume limits, encryption and independent export. SQL Audit captures configured events, not arbitrary row history. The following example targets server login failures and database permission/role changes; do not create on production without reviewed audit failure behavior and volume testing. In SQL Server Audit `ON_FAILURE=CONTINUE` allows operations during audit write failure; alert explicitly. For regulated required audit, evaluate FAIL_OPERATION/SHUTDOWN with business owner and failure tests rather than silently choose availability or integrity. Required financial audit remains transactionally written to `SecurityAudit`.

```sql
USE master;
GO
CREATE SERVER AUDIT IncidentLabAudit TO FILE
 (FILEPATH='/var/opt/mssql/audit/', MAXSIZE=128 MB, MAX_ROLLOVER_FILES=8)
 WITH (QUEUE_DELAY=1000, ON_FAILURE=CONTINUE);
ALTER SERVER AUDIT IncidentLabAudit WITH (STATE=ON);
GO
CREATE SERVER AUDIT SPECIFICATION IncidentLabServerSpec FOR SERVER AUDIT IncidentLabAudit
 ADD (FAILED_LOGIN_GROUP) WITH (STATE=ON);
GO
USE IncidentFinancialLab;
GO
CREATE DATABASE AUDIT SPECIFICATION IncidentLabDbSpec FOR SERVER AUDIT IncidentLabAudit
 ADD (DATABASE_PERMISSION_CHANGE_GROUP), ADD (DATABASE_ROLE_MEMBER_CHANGE_GROUP)
 WITH (STATE=ON);
GO
-- Restricted investigator, not application identity. Use approved audit read privileges.
SELECT TOP (100) event_time,action_id,succeeded,database_name
FROM sys.fn_get_audit_file('/var/opt/mssql/audit/*.sqlaudit',DEFAULT,DEFAULT)
ORDER BY event_time DESC;
```

Generate a synthetic permission change using a dedicated lab user and immediately revoke it; inspect audit event. Do not attempt credential guessing. Failed login test uses one known-invalid test credential under explicit authorization. SQL Audit files may include statement text and identifying fields, even if projection above omits them. Restrict raw access and enforce retention/hold. Monitor `sys.dm_server_audit_status`, filesystem usage and export watermark. Rollover deletes old files unless archived; archive before loss and test a full disk in disposable environment only.

Extended Events is complementary runtime telemetry. Use bounded target and narrowly scoped events; no SQL text action in sample. Event payloads can still contain messages, so do not export unreviewed raw data.

```sql
USE master;
GO
CREATE EVENT SESSION IncidentLabErrors ON SERVER
 ADD EVENT sqlserver.error_reported(WHERE ([error_number]=(1205)))
 ADD TARGET package0.event_file(SET filename=N'/var/opt/mssql/audit/incident-errors.xel',
     max_file_size=(16),max_rollover_files=(4))
 WITH (MAX_MEMORY=4096 KB, EVENT_RETENTION_MODE=ALLOW_SINGLE_EVENT_LOSS,
       MAX_DISPATCH_LATENCY=5 SECONDS, STARTUP_STATE=OFF);
ALTER EVENT SESSION IncidentLabErrors ON SERVER STATE=START;
GO
SELECT object_name,file_name,file_offset
FROM sys.fn_xe_file_target_read_file('/var/opt/mssql/audit/incident-errors*.xel',NULL,NULL,NULL);
```

Deadlock error 1205 is not itself a security event. Correlate with authorization, change history and workload contention. Use Guide 12 of SQL execution-plan curriculum and database observability handbook for deadlock/Query Store diagnosis. Cleanup: stop and drop XE session; disable and drop database/server audit specifications before disabling/dropping audit, archive required evidence first. Test audit target write failure, exporter lag, duplicate files, restore and privilege denial.

### Lab G — Redis, Service Bus and cloud telemetry

Use Redis as derived enrichment only. Restrict ACL, TLS, approved clients and network access. `INFO` counters and `ACL LOG` are diagnostic, provider/version/permissions dependent; Redis ACL LOG is bounded and may contain sensitive identifiers. Do not use `MONITOR` routinely in production (payload and overhead risks). Observe auth errors, connected clients, rejected connections, evictions, latency and replication health; compare deltas accounting for restart. Do not infer denied authorization from cache miss. Azure Managed Redis uses supported Azure Monitor metrics/log categories; inspect actual resource capabilities and approved diagnostic settings. Test synthetic cache outage: bounded fallback or unavailable, never a stale financial permit.

Service Bus observe ActiveMessages, DeadletteredMessages, incoming/outgoing and server/user errors, throttling, and runtime audit logs where supported. Exact metric dimensions/categories and plan availability must be verified. Runtime audit logs are aggregated access observations, not per-payment receipts. Use separate sender/receiver identities; stable event IDs, PeekLock and inbox idempotency. For dead-letter review use approved metadata-only projection, do not bulk resubmit unknown financial messages. Inspect delivery count, reason category and business reference; reconcile original outcome before replay.

```csharp
// Optional owned synthetic namespace. Reviewed Azure.Identity and Azure.Messaging.ServiceBus versions.
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Messaging.ServiceBus.Administration;
// In an async worker method, use a separately authorized administration/monitoring identity.
var credential = new ManagedIdentityCredential();
var admin = new ServiceBusAdministrationClient(approvedNamespace, credential);
var props = await admin.GetQueueRuntimePropertiesAsync(approvedQueue, cancellationToken);
long active = props.Value.ActiveMessageCount;
long dead = props.Value.DeadLetterMessageCount;
// Emit finite labels only, no message contents. Prefer Azure Monitor metrics for least privilege.
```

Administration SDK access requires suitable rights; do not grant Data Owner to a runtime merely to collect counters. Prefer native Azure Monitor with monitoring identity. Configure source-specific alert for backlog age (from authoritative outbox timestamps), delivery failure and silent consumer. Counts alone cannot distinguish delayed processing from lost effect. For cloud incidents use Azure Activity, Entra audit and Defender evidence, verify resource ID/time window and independent deployment history. For containers correlate image digest, namespace/service account, admission and runtime evidence (Guide 11); no escape attempts are required. Use controlled benign runtime event fixture and approved detector simulation.

### Lab H — Evidence custody and immutable manifests

The following C# helper hashes an already authorized, isolated synthetic evidence file using bounded streaming memory. Caller supplies approved path from case storage, not HTTP input. Store manifest separately; no sensitive file names in routine telemetry. A production collector must prevent symlink/path substitution, ensure immutable snapshot and verify source authority, capture metadata, sign manifest and record custody. This helper does not implement those guarantees. Use Guide 06 signing and independent custody, and Guide 08 Ledger digest validation.

```csharp
using System.Security.Cryptography;
public sealed record EvidenceManifest(Guid EvidenceId,Guid CaseId,long Bytes,
    string Sha256,DateTimeOffset AcquiredUtc,string ToolVersion);
public static class EvidenceHash {
 public static async Task<EvidenceManifest> Create(Guid caseId,Guid id,string approvedPath,
      CancellationToken ct) {
    await using var fs=new FileStream(approvedPath,FileMode.Open,FileAccess.Read,
        FileShare.Read,65536,FileOptions.Asynchronous|FileOptions.SequentialScan);
    var length=fs.Length;
    var digest=await SHA256.HashDataAsync(fs,ct);
    if(fs.Length!=length || fs.Position!=length) throw new IOException("Evidence changed");
    return new(id,caseId,length,Convert.ToHexString(digest),DateTimeOffset.UtcNow,"lab-v1");
 }
}
```

Test original `hello` fixture, copy and verify same digest; alter benign copy, verify mismatch. Length check is not a complete TOCTOU defense: capture an immutable snapshot or trusted read-only source before hashing. Never infer provenance solely from this digest. Sign a canonical manifest using approved key and store original bytes, manifest, signature and custody log in separate immutable storage. Authorized examiner works from a copy; legal hold controls lifecycle. Document all transfers and verify checksum at each boundary. Forensics acquisition, actual WORM configuration and chain-of-custody signing are implementation extensions.

### Lab I — Authoritative scoped incident containment gate

This extension shares the financial database's `PolicyGate` row already locked by `ApprovePayment`. It demonstrates an idempotent global **approval freeze** (not all reads/creation/settlement). Separate DB principals for responder and recovery authority; caller-supplied case ID is only a reference. An external incident system must independently authorize the request and case scope; the procedure trusts its narrowly scoped executor. Never expose this as a public endpoint. Reopening requires independent recovery role and current policy version. The lab does not implement external approvals or regional fencing. Do not automate widespread production freeze from a single low-confidence alert.

```sql
USE IncidentFinancialLab;
GO
CREATE TABLE dbo.ContainmentReceipt(
 ActionId uniqueidentifier NOT NULL PRIMARY KEY,
 CaseId uniqueidentifier NOT NULL,
 DesiredFrozen bit NOT NULL,
 ExpectedVersion bigint NOT NULL,
 ResultVersion bigint NOT NULL,
 Actor sysname NOT NULL,
 OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
GO
CREATE OR ALTER PROCEDURE dbo.ApplyIncidentGate
 @ActionId uniqueidentifier,@CaseId uniqueidentifier,
 @ExpectedVersion bigint,@DesiredFrozen bit
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51100,'Caller transaction not supported',1;
 IF @ActionId IS NULL OR @CaseId IS NULL OR @ExpectedVersion IS NULL OR @DesiredFrozen IS NULL
    THROW 51101,'Missing action contract',1;
 IF (@DesiredFrozen=1 AND COALESCE(IS_ROLEMEMBER('incident_responder'),0)<>1)
    OR (@DesiredFrozen=0 AND COALESCE(IS_ROLEMEMBER('incident_recovery'),0)<>1)
    THROW 51102,'Action not authorized',1;
 DECLARE @v bigint,@f bit;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @v=Version,@f=Frozen FROM dbo.PolicyGate WITH(UPDLOCK,HOLDLOCK) WHERE Id=1;
  IF @v IS NULL THROW 51103,'Policy missing',1;
  IF EXISTS(SELECT 1 FROM dbo.ContainmentReceipt WHERE ActionId=@ActionId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.ContainmentReceipt WHERE ActionId=@ActionId
     AND CaseId=@CaseId AND DesiredFrozen=@DesiredFrozen AND ExpectedVersion=@ExpectedVersion
     AND Actor=USER_NAME()) THROW 51104,'Action identity conflict',1;
   SELECT ResultVersion,DesiredFrozen,@v AS CurrentVersion,@f AS CurrentFrozen
   FROM dbo.ContainmentReceipt WHERE ActionId=@ActionId;
   COMMIT; RETURN;
  END;
  IF @v<>@ExpectedVersion THROW 51105,'Stale policy',1;
  -- Increment on every accepted action, even if desired state already matches.
  UPDATE dbo.PolicyGate SET Frozen=@DesiredFrozen,Version=Version+1 WHERE Id=1;
  INSERT dbo.ContainmentReceipt(ActionId,CaseId,DesiredFrozen,ExpectedVersion,ResultVersion,Actor)
   VALUES(@ActionId,@CaseId,@DesiredFrozen,@ExpectedVersion,@v+1,USER_NAME());
  COMMIT;
  SELECT @v+1 AS ResultVersion,@DesiredFrozen AS DesiredFrozen,
    @v+1 AS CurrentVersion,@DesiredFrozen AS CurrentFrozen;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
END;
GO
CREATE ROLE incident_responder;
CREATE ROLE incident_recovery;
GRANT EXECUTE ON dbo.ApplyIncidentGate TO incident_responder;
GRANT EXECUTE ON dbo.ApplyIncidentGate TO incident_recovery;
-- Provision different approved users, never assign both roles to the same responder.
-- No base table permissions or payment procedure access for these roles.
```

Role membership checks are database-local and depend on execution context; use distinct direct database users, not `EXECUTE AS OWNER`. Test effective principal and role assignments. SQL owners/sysadmin remain privileged, governed independently. Ownership chaining permits procedure access without direct table grants. Move role creation before procedure if deployment tooling requires resolution; names are evaluated at runtime. Production remove generic unfreeze capability in favor of separately verified recovery proof and enforce distinct maker/checker for high-impact actions. Current state returned on historical replay may differ from original result; verify fresh authoritative state before claiming containment. The replay branch returns a result before commit of its read-only transaction; caller must await complete command success. Network loss can still create Unknown. For actual action execution use parameterized procedure, stable action ID and scoped authenticated connection.

```mermaid
sequenceDiagram
 participant S as SOC case
 participant W as Approved action worker
 participant G as SQL PolicyGate
 participant P as Payment approval
 S->>W: Approved freeze intent and expected revision
 W->>G: ApplyIncidentGate action ID
 G->>G: Serialize gate and receipt
 G-->>W: Result version (or timeout)
 P->>G: Approval checks gate within transaction
 G-->>P: Reject if frozen
 W->>G: Replay same action ID or authorized state read
 G-->>W: Historical receipt and current state
```

### Lab J — Concurrency, unknown outcomes and exact reconciliation

Prepare payment 12500 minor units from tenant 1 account 1 to 2 using approved maker; retrieve rowversion with authorized read. Under checker role call approval. Repeat exact request, verify two postings only. Create another pending payment for freeze tests. Session A (DBA only for deterministic fixture) begins transaction and updates PolicyGate Frozen=1,Version=Version+1; session B checker attempts approval, waits, then fails after A commits. Reverse serialization may allow earlier approval; freeze is not retroactive. For actual receipt test use dedicated responder principal and procedure in Lab I, read version using authorized case operator. Two concurrent same action IDs with same contract create one receipt; different contract conflicts. Unfreeze by distinct recovery principal with stale expected version rejects. Simulate lost acknowledgment by discarding response; replay original action ID with same identity, verify receipt and current state. Actual network fault requires owned fault proxy, not simply discarded response. Reset fixture with authorized recovery only after reconciliation.

Use independent expected manifest (synthetic instruction list created before execution) and opening balances. On quiesced test database or consistent snapshot, run exception queries:

```sql
SELECT p.TenantId,p.PaymentId
FROM dbo.Payment p LEFT JOIN dbo.Posting l
 ON p.TenantId=l.TenantId AND p.PaymentId=l.PaymentId
GROUP BY p.TenantId,p.PaymentId,p.State,p.SourceId,p.DestinationId,p.AmountMinor
HAVING (p.State='Posted' AND (COUNT(l.AccountId)<>2 OR COALESCE(SUM(l.DeltaMinor),0)<>0
 OR SUM(CASE WHEN l.AccountId=p.SourceId AND l.DeltaMinor=-p.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN l.AccountId=p.DestinationId AND l.DeltaMinor=p.AmountMinor THEN 1 ELSE 0 END)<>1))
 OR (p.State='Pending' AND COUNT(l.AccountId)<>0);
SELECT p.TenantId,p.PaymentId FROM dbo.Payment p
WHERE p.State='Posted' AND (
 (SELECT COUNT(*) FROM dbo.SecurityAudit a WHERE a.TenantId=p.TenantId AND a.PaymentId=p.PaymentId AND a.Action='Approved' AND a.ActorId=p.CheckerId)<>1
 OR NOT EXISTS(SELECT 1 FROM dbo.Outbox o WHERE o.TenantId=p.TenantId AND o.PaymentId=p.PaymentId AND o.EventType='PaymentPosted'));
WITH Opening AS (SELECT * FROM (VALUES (1,1,100000),(1,2,50000),(2,1,90000)) v(TenantId,AccountId,OpeningMinor))
SELECT a.TenantId,a.AccountId FROM dbo.Account a
LEFT JOIN Opening b ON a.TenantId=b.TenantId AND a.AccountId=b.AccountId
LEFT JOIN dbo.Posting l ON a.TenantId=l.TenantId AND a.AccountId=l.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,b.OpeningMinor
HAVING b.OpeningMinor IS NULL OR a.BalanceMinor<>b.OpeningMinor+COALESCE(SUM(l.DeltaMinor),0);
```

Additionally compare both directions with the independently held expected manifest (tenant/payment/maker/source/destination/amount/state); missing expected accounts and missing entire instructions are not found by querying existing rows alone. Use FULL OUTER JOIN on stable identity and compare all immutable fields, expected outcomes and provider confirmations where applicable. In fresh single success fixture balance 87500/62500, total 150000; exactly two signed legs -12500/+12500, one Created and one Approved audit and one PaymentPosted outbox. After injected rollback (DBA-only `@InjectFailure=1` in Lab B), pending payment remains but no legs/approval/outbox. Remove fault parameter for production. Audit records that rolled back do not record denied/failed attempts; diagnostic or separate durable security audit covers those. If checker revoked after previous success, 403 replay does not undo earlier effect. Recovery cannot modify historical postings to hide discrepancy; use approved corrective transactions. Financial DB and external settlement are not atomically integrated in this teaching lab.

### Lab K — SOAR intent rules, architecture and concurrency tests

Pure C# gate model for automatic containment eligibility; it does not authorize SQL or cloud API actions. A policy engine must obtain trusted evidence and enforce it at target. Use bounded action classes and separate emergency path. High impact action requires explicit independent approval and resource owner. Avoid automatic recovery on alert closure.

```csharp
public sealed record ActionEvidence(Guid ActionId,Guid CaseId,string Scope,
    long PolicyVersion,DateTimeOffset ExpiresUtc,bool EvidenceVerified,
    bool Approved,bool IndependentChecker,bool HighImpact,bool IsRecovery);
public static class ActionRules {
 public static bool Eligible(ActionEvidence x,long currentVersion,DateTimeOffset now) =>
    x.ActionId!=Guid.Empty && x.CaseId!=Guid.Empty && x.Scope=="approval-freeze" &&
    x.PolicyVersion==currentVersion && x.ExpiresUtc>now && x.EvidenceVerified &&
    x.Approved && (!x.HighImpact || x.IndependentChecker) && !x.IsRecovery;
}
public sealed class ActionRulesTests {
 [Xunit.Fact]
 public void StaleOrUnverifiedEvidenceCannotAuthorize() {
    var now=DateTimeOffset.Parse("2026-12-12T08:00:00Z");
    var x=new ActionEvidence(Guid.NewGuid(),Guid.NewGuid(),"approval-freeze",7,
      now.AddMinutes(5),true,true,true,true,false);
    Xunit.Assert.True(ActionRules.Eligible(x,7,now));
    foreach(var bad in new[]{x with{EvidenceVerified=false},x with{Approved=false},
      x with{IndependentChecker=false},x with{ExpiresUtc=now},x with{IsRecovery=true},
      x with{Scope="all-resources"}})
       Xunit.Assert.False(ActionRules.Eligible(bad,7,now));
    Xunit.Assert.False(ActionRules.Eligible(x,8,now));
 }
 [Xunit.Fact]
 public async Task ManyEvaluationsDoNotChangeAuthority(){
    var now=DateTimeOffset.UtcNow;
    var x=new ActionEvidence(Guid.NewGuid(),Guid.NewGuid(),"approval-freeze",7,
      now.AddMinutes(1),true,true,true,true,false);
    var results=await Task.WhenAll(Enumerable.Range(0,32).Select(_=>Task.Run(()=>ActionRules.Eligible(x,8,now))));
    Xunit.Assert.All(results,r=>Xunit.Assert.False(r));
 }
}
```

Real concurrency tests must exercise SQL Lab I, not only this pure function. Architecture tests inspect role permissions using actual identities, check no responder posting capability, no runtime gate UPDATE, no unauthenticated action endpoints, no raw secret logging, no direct business writes outside reviewed procedures. Test detector input and output schema, rule version pinning, action identity and unknown outcome retry. Use dry-run in Sentinel automation rules/playbooks with synthetic incident, Logic Apps managed identity and scoped target permissions. Production action orchestration (durable action claim, signed approvals, effect verification, per-target permissions, throttling and dead-letter recovery) remains an extension; do not connect sample to production SOAR.

### Lab L — Incident tabletop and regional recovery

Use a scenario of synthetic compromised checker identity. Record discovery, decision and notification clocks separately. Revoke test membership in SQL with `RevokeMember`; verify old token cannot authorize approval, including already-open connection. Freeze new approvals if integrity scope uncertain using separate responder. Preserve relevant audit and identity evidence and restrict egress. Compare expected financial manifest and provider confirmations. Restore lab backup to quarantined database, verify keys, current membership and privacy journal per Guide 12. Simulate stale writer with controlled test principal; reject through independent fencing architecture from Distributed Guide 17 (not implemented across databases here). Use trusted replacement build digest from Guide 10. Obtain independent recovery authorization, validate current gate version and reopen scoped traffic. Record exact unresolved payments and owners. No actual ransomware or malware needed: inject synthetic alert, benign file integrity change, unavailable dependency or controlled process termination on own lab.

### Lab M — Benchmarking and fault injection

Baseline vs instrumented vs collector outage vs freeze/recovery; fixed hardware, same dataset, build digest and workload. Warm caches, run multiple repetitions, record p50/p95/p99, CPU, allocations, SQL log bytes/sec, locks, connections, event drops, detection lag and action outcome. Use k6 only against owned isolated HTTPS endpoint and authorized test token obtained through approved flow; never print token. Use read-only requests by default; write tests require deterministic seed/reset and independent reconciliation. BenchmarkDotNet for event serialization/hash overhead with synthetic bytes; exclude I/O from CPU microbenchmarks and measure storage separately. Record confidence and variance, not just best run. Stop on unexpected external traffic, leaked secret, financial discrepancy or budget exceeded. Do not call a simulation an executed benchmark.

```csharp
// Separate BenchmarkDotNet project; reviewed exact package version.
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using System.Security.Cryptography;
BenchmarkRunner.Run<HashBench>();
[MemoryDiagnoser]
public class HashBench {
 [Params(1024,65536)] public int Size {get;set;}
 private byte[] data=[];
 [GlobalSetup] public void Setup()=>data=new byte[Size];
 [Benchmark] public byte[] Digest()=>SHA256.HashData(data);
}
```

Measure collector lag using stable synthetic heartbeat identity and independently measured emission time. Test duplicate delivery, delayed events, missing source, collector memory pressure, log storage write failure, expired intelligence, false alert burst, disconnected action worker, stale policy, SQL deadlock, network timeout, revoked identity, Redis outage and broker backlog. For each define maximum scope, expected safe result, rollback and evidence. No attack execution or live third-party targets.

## 06 — Enterprise banking scenarios

| Scenario | Detection and validation | Containment | Recovery evidence |
|---|---|---|---|
| Compromised corporate checker | Unusual sign-in + unexpected approval attempt + current membership | Revoke specific member; freeze approvals if wider scope unknown | Exact payment manifest, old-session denial, renewed assurance |
| Leaked settlement credential | Secret scanner report, provider usage log, credential identity | Revoke at provider, isolate worker, replace credential | Original provider outcome, replacement permission test |
| Ransomware affecting operations | EDR and abnormal benign simulated file changes; backup availability | Isolate affected endpoints, protect backup authority | Trusted rebuild, restore verified immutable backup, reconcile |
| Insider data export | SQL audit, DLP, approved export registry, authorization history | Restrict export and preserve evidence | Confirm data categories, recipients and legal assessment |
| Compromised cloud administrator | Unexpected role grant or infrastructure change | Restrict principal and sessions, preserve activity logs | Trusted configuration diff, independent identity and network checks |
| Unexpected container process | Runtime alert, image digest, node identity and admission history | Isolate workload or node according to scope | Rebuild from approved digest; verify neighboring workloads |
| Broker DLQ surge | Backlog age, errors and stable message identity | Stop unsafe resubmission, restrict affected consumer | Durable inbox/receipt and external settlement status |
| Cache authorization anomaly | Stale revision, ACL changes, unusual denied requests | Bypass eligible cache with bounded fallback, revoke cache identity | SQL denies obsolete grant, cache rebuilt |
| Regional control-plane outage | Loss of telemetry, control-plane errors, financial lag | Keep suspect writer fenced; use independent incident channel | Verified exclusive ownership, history, keys and privacy suppression |
| Duplicate payment allegation | Customer report and independent expected instruction | Hold further risky processing, do not erase postings | Exact business identity, debit and credit, provider receipt |

### Worked scenario: compromised checker and lost acknowledgement

At 08:00 UTC a synthetic checker submits an approval for SGD 125. At 08:00:02 the API sees a connection interruption. At 08:01 SOC receives a corroborating suspicious-identity alert. At 08:02 incident commander approves a scoped financial approval freeze. At 08:03 SQL confirms a new gate version; at 08:04 membership is revoked. The response timeline does not prove whether the 08:00 instruction committed. Read the original payment using a separate authorized investigator, compare row state, exact two postings, approval audit, outbox and independent expected manifest. If posted, preserve the record and investigate legitimacy; if pending, do not retry under revoked authority. If the external rail was involved, its stable reference and definitive outcome are required before any release or capture. Reopen only after distinct recovery authority verifies case scope and current policy. One 403 or timeout cannot establish prior rollback. The lab's freeze blocks approval, not all financial operation types; production inventory must identify all paths including jobs, direct administration and external dispatch.

### Worked scenario: legal clocks and evidence uncertainty

A hypothetical controller becomes aware of a qualifying personal-data breach on 12 December 2026 at 10:00 UTC. The ordinary GDPR 72-hour reference point is 15 December at 10:00 UTC, but notification should occur earlier where feasible. A Singapore organization assesses a separate incident as notifiable on 12 December Singapore time. The three-calendar-day outer limit is 15 December Singapore time, not necessarily 72 hours after assessment. Determine applicability, record decision time and submit as soon as practicable. MAS assessment is independent and may trigger a substantially earlier report; use current institution-specific instrument. These examples do not decide actual reportability. Preserve evidence without unnecessarily copying personal data across jurisdictions. Record estimated scope and uncertainty; update notifications when facts change.

### Operating model for shared and regional services

A central SOC may correlate pseudonymous regional references, while restricted raw evidence remains in approved locations. Independent audit custody should not share the same compromised identity or infrastructure authority as the application. Regional teams retain offline runbooks and contact rosters. Test simultaneous identity provider outage and primary-region failure. If the SOC workspace is unavailable, use alternate incident channels and durable local evidence; do not assume a lack of alerts indicates safety. The disaster recovery exercise must include data protection obligations from Guide 12 and supply-chain trust from Guide 10. Track customer obligations in a separate recovery manifest, not solely in the restored database.

## 07 — Performance, security and operations

### 7.1 Metric definitions and denominators

Define observation population and time horizon. MTTD is mean time from defined incident onset (often estimated) to detection; mean time to acknowledge (MTTA) from detection to ownership; MTTC from detection or onset to verified containment (state which); MTTR may mean response, remediation, repair or recovery, so label endpoints explicitly. Report median and p95, censored open cases, severity split and count. Unknown onset is unknown, not zero. Use time-to-event analysis where appropriate for unresolved cases. Track false-negative rate only against labeled fixtures or independently identified incidents; real recall is generally unobservable. ATT&CK coverage denominator is scoped relevant behaviors with evidence and exercised tests, not every technique in the taxonomy. Track asset/source coverage separately. A source can emit heartbeat while dropping events; combine sequence gaps, ingest counts and synthetic probes.

### 7.2 Worked calculations (hypothetical, not provider quotas or measured benchmarks)

| ID | Question / assumptions | Calculation and result | Design implication |
|---|---|---|---|
| C01 | 3,000 events/s, 700 bytes/event | 3,000×700=2.1 MB/s; ×86,400=181.44 GB/day | Budget raw ingestion before indexing |
| C02 | C01, 30 days, 2 copies | 181.44×30×2=10,886.4 GB = 10.8864 TB | Archive copies cost; retention approval |
| C03 | 4:1 compression of C02 | 10.8864/4=2.7216 TB | Measure real compression and metadata |
| C04 | 20% of source events qualify for hot tier | 181.44×0.2=36.288 GB/day | Preserve required evidence elsewhere |
| C05 | 4,000 events/s, 15-min outage | 4,000×900=3.6M events | Durable queue and retention |
| C06 | C05 with 700-byte events | 3.6M×700=2.52 GB raw | Add queue overhead and headroom |
| C07 | Recovery consumes 7,000/s, arrival 4,000/s | 3.6M/(7,000−4,000)=1,200 s =20 min | Ensure net drain positive |
| C08 | 10,000/s, 0.08 ms CPU/event | 10,000×0.08/1,000=0.8 core; at 65% target ceil(0.8/0.65)=2 cores | Measure parsing and enrichment separately |
| C09 | 800/s, mean enrichment latency 20 ms | Little's Law: 800×0.02=16 in flight | At 70% target ceil(16/0.7)=23 permits |
| C10 | 90% cache hit, 800 enrichment requests/s | 80 misses/s; cache loss 800/s, 10× | Bound fallback and circuit breaker |
| C11 | 60 sources, heartbeat 30s | 2 events/s | Separate from traffic-based source checks |
| C12 | Detection every 5 min, ingestion p95 2 min | Nominal worst schedule wait 5 min + 2 min illustrative =7 min | Not a guaranteed p95 sum; measure distribution |
| C13 | 500 alerts/day, 12 min average triage | 6,000 min=100 analyst-hours/day | At 6 productive hours/analyst need ceil(100/6)=17 analyst-shifts/day |
| C14 | 150 alerts/day after reviewed grouping, 12 min each | 30 hours/day; 5 six-hour shifts | Confirm no missed cases |
| C15 | 40 TP, 60 FP, 10 FN labeled fixture | Precision=40/100=40%; recall=40/50=80% | Tune using expected loss and scope |
| C16 | Same C15 | F1=2×0.4×0.8/(1.2)=0.5333 | F1 alone hides severity |
| C17 | 1M observations, prevalence 0.01%, TPR 90%, FPR 0.1% | 90 TP; ~999.9 FP; precision ≈8.26% | Rare event base-rate challenge |
| C18 | 18 of 24 scoped behavior scenarios detected | 75% tested coverage | Track quality and gaps, not universal coverage |
| C19 | 92 of 100 critical assets actively reporting | 92% source asset coverage | Eight unobserved assets require action |
| C20 | Detection lags 2,4,6,20 min | Mean=8 min; median=5 min | Small sample, report count and tail |
| C21 | Acknowledge 3 min, investigate 12, execute 5, verify 10 after alert | Verified containment 30 min after alert | Track intervals separately |
| C22 | 80 alerts/hour, 2% approved for action | 1.6 actions/hour mean | Bound burst and action budget |
| C23 | 1,000 repeated events for one stable action | 1 durable intent, 999 duplicate deliveries | Verify target-side idempotency |
| C24 | 20% traces sampled, 5M/day | 1M traces/day expected | Required audit independent of sampling |
| C25 | 10k actor IDs ×20 routes ×5 outcomes | 1M possible metric series vs 100 route/outcome pairs | Never label metrics with actor IDs |
| C26 | Audit file 128 MiB ×8 rollover files | ~1 GiB rollover allocation plus active-file semantics | Verify exact target retention and export |
| C27 | Audit write 2 MiB/s; 1 GiB space | ~512 seconds without drain | Trigger before exhaustion |
| C28 | Hashing 500 MB/s, 60 GB evidence | 60,000/500=120 s idealized | Read bandwidth and storage verify separate |
| C29 | 50 GB evidence, two transfers at 200 Mbps | 50×8,000/200×2=4,000s≈66.7 min | Preserve custody and privacy; transfers may dominate |
| C30 | 600 GB backup, 150 MB/s effective restore | 600,000/150=4,000s≈66.7 min | Add log replay and independent validation |
| C31 | 5 min detect + 15 isolate + 20 keys/identity + 67 restore + 30 reconcile + 10 reopen | 147 min if sequential | Parallelize safe steps only; verify RTO |
| C32 | 300 payments/s, 20s replication exposure | Up to 6,000 attempted instructions during window | Not count of lost committed effects; reconcile actual receipts |
| C33 | 3% retries on 2,000 requests/s, one retry | 2,060 requests/s | Retry budget and stable request identity |
| C34 | 8 workers, 250 ms mean action, 70% target | 8/0.25×0.7=22.4/s | Bound provider quotas and destructive action scope |
| C35 | 20 independently validated incidents, 19 resolved within target | 95% observed attainment | Include unresolved cases and severity |
| C36 | 0 misses in 300 independent representative synthetic trials | Approx 95% upper miss probability 3/300=1% | Assumptions matter; no claim of absolute security |

### 7.3 Operational SLO and dashboards

Illustrative service objectives: 99.9% expected critical-source heartbeat windows available; p95 event-to-query delay ≤120 s for critical sources; zero missing committed audit rows when compared with independent fixture; SEV1 acknowledgment ≤5 min; verified containment within incident-specific target; zero unapproved automated high-impact actions; zero unexplained financial discrepancies before recovery. These are proposed targets, not observations. Use error budgets for operational telemetry, not permission to lose required financial evidence. Maintain per-source ingest lag, sequence gaps, queue saturation, collector drops, exporter retries, audit target failures, case age, severity, action latency, unknown outcomes, reconciliation exceptions and recovery readiness. Preserve high-cardinality IDs in restricted case logs only. Use histogram buckets suitable for seconds/minutes rather than averaging p95 across instances. Independently measure event occurrence skew and clock sync.

### 7.4 Incident playbooks and stop criteria

| Runbook | Trigger | Immediate bounded action | Verification / escalation / recovery |
|---|---|---|---|
| R01 Identity compromise | Corroborated anomalous sign-in and risky action | Preserve logs; disable affected membership/session and restrict access | Verify target denial, review role and consent changes, re-enroll appropriately |
| R02 Credential leak | Valid credential exposure reported | Restrict/revoke at target and provision replacement | Confirm old connections cannot act, rotate dependent keys if needed, review usage |
| R03 Ransomware | Credible EDR alert or file integrity damage | Isolate affected systems, secure backup and evidence authorities | Specialist forensics, trusted rebuild, verified restoration, no blind deletion |
| R04 Data breach | Credible unauthorized disclosure | Stop export, restrict affected identity, preserve evidence | DPO/legal assess notification and scope, mitigate customer harm |
| R05 Insider misuse | Corroborated unauthorized data access | Scoped restrictions with HR/legal, retain evidence | Verify authorized purpose and account actions; avoid unsupported attribution |
| R06 Cloud configuration drift | Unexpected public exposure or excessive role | Restore approved configuration through governed change | Verify actual effective permissions/routes and historical exposure |
| R07 Container incident | Runtime alert or unexpected workload | Isolate affected workload/node as required | Compare trusted digest, replace compromised node, verify adjacent workloads |
| R08 Audit silence | Heartbeat missing, audit disabled or disk full | Preserve source, switch approved collection, alert owner | Confirm actual audit gap; reconcile required facts, escalate regulated loss |
| R09 Redis compromise | Abnormal ACL/auth or stale decision | Restrict cache identity, bound fallback | Verify SQL remains authoritative, rebuild cache from safe sources |
| R10 Service Bus anomaly | DLQ spike, unauthorized sender, backlog | Restrict sender/consumer, preserve message metadata | Reconcile each business identity before controlled redelivery |
| R11 Fraud / payment anomaly | Wrong account, amount, duplicate or missing effect | Freeze affected approval scope and isolate actor | Independent manifest and settlement evidence; approved correction only |
| R12 Unknown containment | SOAR timeout or connector ambiguous result | Stop automatic escalation loop; retain action ID | Read target state, replay same intent only if appropriate |
| R13 False-positive storm | Alert rate exceeds triage capacity | Prioritize critical sources, reviewed temporary suppression | Verify suppressed sample and expiry; preserve raw evidence |
| R14 Regional failure | Primary unavailable or suspect | Keep writes closed until exclusive authority proven | Independent fence, recovery epoch, history and privacy replay |
| R15 Evidence integrity mismatch | Digest, custody or manifest discrepancy | Isolate evidence, preserve both copies | Independent specialist review, do not overwrite originals |
| R16 Regulatory clock | Credible reportable event | Notify DPO/legal/compliance and incident commander immediately | Record deadlines, approved notification versions and delivery receipts |

Each runbook needs named owner, backup owner, preconditions, approved permissions, maximum scope/duration, manual override, verification query, communication path, and rollback/recovery steps. Incident command keeps an action journal with stable IDs, expected effects, actual results and uncertainty. A freeze is not proof every path is stopped; verify alternate clients, jobs and direct administration. Stop experiments on unexpected impact, privacy leakage, unauthorized external traffic, missing evidence or unexplained financial mismatch. Use synthetic signals rather than destructive malware tests. Tabletop exercise must include unavailable SIEM and unavailable identity provider, not merely successful tool integration.

## 08 — Best practices and anti-patterns

| ID | Anti-pattern | Better engineering decision |
|---|---|---|
| A01 | Logging all request/response bodies | Allowlisted structured events |
| A02 | Treating bearer token as correlation ID | Use independent opaque observation ID |
| A03 | Actor ID as metric label | Finite dimensions; restricted logs |
| A04 | Trusting caller's tenant field | Bind producer and verified mapping |
| A05 | Assuming no logs means no attack | Source heartbeat and gap detection |
| A06 | Sampling mandatory audit | Durable complete required audit |
| A07 | SIEM call inside financial transaction | Transactional audit plus async export |
| A08 | Counting HTTP success as posting | Authoritative payment facts |
| A09 | Counting retry as new incident effect | Stable event/action identity |
| A10 | Joining identities by email | Immutable directory/object mapping |
| A11 | Correlation equals causation | Corroborating evidence and uncertainty |
| A12 | Mapping all ATT&CK techniques blindly | Scoped tested behavior coverage |
| A13 | Permanent IOC block | Confidence, scope and expiry |
| A14 | Treating UEBA score as guilt | Human review and benign baseline |
| A15 | Using alert count as success metric | Precision, timeliness and outcome |
| A16 | Ignoring false negatives | Independent labeled fixtures |
| A17 | Averaging percentiles | Merge compatible histograms or raw samples |
| A18 | Counting unresolved cases as zero MTTR | Report censoring and backlog |
| A19 | Suppressing all alerts for a case | Narrow time-bound grouping |
| A20 | Dropping malformed data silently | Quarantine and quality alarm |
| A21 | Debug exporter on production payloads | Protected allowlisted exporter |
| A22 | Unlimited collector memory queue | Bound queues and alert loss |
| A23 | One admin owns all evidence | Independent custodian and storage |
| A24 | Hash alone proves authenticity | Signed acquisition manifest and custody |
| A25 | Editing original evidence | Verified working copies |
| A26 | Closing incident on connector 200 | Verify actual resource state |
| A27 | Retrying containment with new ID | Stable exact intent and receipt |
| A28 | Automatic unfreeze after timer | Separate recovery approval |
| A29 | Alert text interpreted as instructions | Treat all event fields as untrusted data |
| A30 | SOAR principal has global admin | Scoped action-specific identity |
| A31 | Financial responder posts correction freely | Independent approved corrective workflow |
| A32 | Rotating secret without session containment | Verify target-side revocation and pool draining |
| A33 | Deleting suspected malware before preservation | Specialist evidence and safety decision |
| A34 | Restoring old DB directly to production | Quarantine and current journals |
| A35 | DNS switch proves writer fencing | Independent resource enforcement |
| A36 | Zero-sum ledger proves completeness | Independent expected manifest and exact legs |
| A37 | Dead-letter replay by bulk tool | Verify individual original outcome |
| A38 | Waiting for full forensics to notify | Assess statutory clocks promptly |
| A39 | Using same legal clock for all regimes | Separate awareness, assessment and instrument |
| A40 | Treating Azure management logs as full data-plane audit | Explicit source capability matrix |
| A41 | Assuming SQL XE never loses events | Bound and monitor event loss |
| A42 | Rollover treated as archival | Independent archive before deletion |
| A43 | Azure portal-only SOC strategy | Plan Defender portal transition |
| A44 | Unreviewed detector auto-release | Versioned rules and staged promotion |
| A45 | Running live destructive security tests | Isolated synthetic fixtures and abort criteria |
| A46 | Privacy erasure of held evidence without review | Scoped hold and lawful retention |

## 09 — Testing and validation

All entries below are proposed verification scenarios, not executed tests. For each run record fixture/build identity, environment, tester, expected result, actual result, artifact hash and independent review. Use real SQL transactions for database races; real cloud permissions for integration controls. Synthetic detection fixtures are not proof of operational coverage. No knowledge assessment.

| ID | Domain | Scenario | Expected evidence/result |
|---|---|---|---|
| V01 | Event contract | Missing event identity | Quarantine; quality alert |
| V02 | Event contract | Unsupported schema | No detector input until reviewed |
| V03 | Event contract | Unapproved source | Reject before trusted normalization |
| V04 | Event contract | Wrong tenant mapping | No cross-tenant correlation |
| V05 | Event contract | Duplicate exact event | One normalized observation |
| V06 | Event contract | Conflicting duplicate | Integrity alert; no silent overwrite |
| V07 | Event contract | Oversized event | Bounded rejection |
| V08 | Event contract | Sensitive field canary | Absent from routine exports |
| V09 | Telemetry transport | Collector offline | Bounded queue or explicit loss signal |
| V10 | Telemetry transport | Exporter unavailable | Bounded retry; no infinite buffer |
| V11 | Telemetry transport | Late event | Overlapping rule window sees event |
| V12 | Telemetry transport | Out-of-order event | Preserve event and ingest time |
| V13 | Telemetry transport | Clock drift | Quality warning; uncertain ordering |
| V14 | Telemetry transport | Heartbeat absent | Missing source case |
| V15 | Telemetry transport | Replay stale heartbeat | Does not mark source healthy |
| V16 | Telemetry transport | Audit export duplicate | Stable source identity deduplicates |
| V17 | Detection and SOC | D01 fixture duplicate | Three attempts for t1 only |
| V18 | Detection and SOC | Benign denied request | No threshold alert |
| V19 | Detection and SOC | Different tenant same actor reference | Separate cases |
| V20 | Detection and SOC | Entitlement change then denial | Correlation candidate only |
| V21 | Detection and SOC | Missing identity mapping | Unknown, not trusted join |
| V22 | Detection and SOC | Expired IOC | No automatic block |
| V23 | Detection and SOC | Unexpected benign UEBA event | Analyst may disposition benign |
| V24 | Detection and SOC | Rule revision rollback | Known verified prior behavior |
| V25 | Detection and SOC | Alert storm | Critical triage preserved |
| V26 | Detection and SOC | Suppression expires | Rule resumes |
| V27 | Detection and SOC | Entity mapping unsupported | Configuration validation fails |
| V28 | Detection and SOC | Missing critical asset | Coverage gap assigned |
| V29 | Financial SQL | Maker creates pending | Created audit; zero postings |
| V30 | Financial SQL | Maker self-approves | Denied; no postings |
| V31 | Financial SQL | Wrong tenant approval | No cross-tenant effect |
| V32 | Financial SQL | Exceeds checker limit | Denied |
| V33 | Financial SQL | Missing checker scope | Denied |
| V34 | Financial SQL | Exact concurrent approval | One committed posting pair |
| V35 | Financial SQL | Changed payment identity payload | Conflict |
| V36 | Financial SQL | Revoked member with valid token | Denied at resource |
| V37 | Financial SQL | Frozen policy | New approval denied |
| V38 | Financial SQL | Approval commits before freeze | Earlier effect retained and reconciled |
| V39 | Financial SQL | Freeze commits before approval | Approval rejects |
| V40 | Financial SQL | Injected rollback | No partial posting or audit |
| V41 | Financial SQL | Lost response after commit | Original identity read/replay; one effect |
| V42 | Financial SQL | Wrong posting direction fixture | Exception query detects |
| V43 | Financial SQL | Missing whole payment fixture | Independent manifest detects |
| V44 | Financial SQL | Missing outbox fixture | Reconciliation detects |
| V45 | Containment gate | Runtime executes gate | Permission denied |
| V46 | Containment gate | Responder attempts unfreeze | Denied |
| V47 | Containment gate | Recovery principal attempts freeze | Denied |
| V48 | Containment gate | Responder attempts financial posting | Permission denied |
| V49 | Containment gate | Concurrent identical action | One containment receipt |
| V50 | Containment gate | Action ID changed contract | Conflict |
| V51 | Containment gate | Stale expected revision | Reject |
| V52 | Containment gate | Expired action evidence | Model rejects |
| V53 | Containment gate | High impact no independent approval | Model rejects |
| V54 | Containment gate | Timeout after action commit | Replay original contract/current state |
| V55 | Containment gate | Replay old freeze after reopen | Historical receipt does not refreeze |
| V56 | Containment gate | Alert closes | No automatic reopen |
| V57 | Evidence and privacy | Hash copied synthetic original | Matches manifest |
| V58 | Evidence and privacy | Changed working copy | Mismatch |
| V59 | Evidence and privacy | Original inaccessible | Case records acquisition gap |
| V60 | Evidence and privacy | Unauthorized case reader | Permission denied |
| V61 | Evidence and privacy | Raw log canary secret | Restricted or removed per policy |
| V62 | Evidence and privacy | Legal hold | Evidence preserved per scope |
| V63 | Evidence and privacy | Custody transfer missing | Completeness check fails |
| V64 | Evidence and privacy | Restore historical privacy state | Suppression applied before access |
| V65 | Infrastructure and recovery | SQL Audit file full | Configured failure behavior and alarm |
| V66 | Infrastructure and recovery | XE event loss | Loss visible; no audit claim |
| V67 | Infrastructure and recovery | Redis outage | Bounded fallback; no stale permit |
| V68 | Infrastructure and recovery | Redis obsolete ACL | Target-side denial verified |
| V69 | Infrastructure and recovery | Service Bus duplicate delivery | One inbox effect |
| V70 | Infrastructure and recovery | DLQ unknown payment | No automatic new payment |
| V71 | Infrastructure and recovery | Unavailable SIEM | Independent incident channel works |
| V72 | Infrastructure and recovery | Unexpected image digest | Admission/runtime case |
| V73 | Infrastructure and recovery | Revoked workload active connection | Current resource guard blocks obsolete writer |
| V74 | Infrastructure and recovery | Old region still writable | Promotion blocked |
| V75 | Infrastructure and recovery | Missing restore key | Recovery blocked |
| V76 | Infrastructure and recovery | Historical financial mismatch | Reopen blocked |
| V77 | Infrastructure and recovery | Telemetry outage during failover | Independent required evidence retained |
| V78 | Infrastructure and recovery | Independent recovery authorization absent | No reopen |
| V79 | Operational and legal | GDPR awareness recorded | Separate 72-hour reference and counsel review |
| V80 | Operational and legal | PDPA assessment recorded | Calendar-day deadline and DPO review |
| V81 | Operational and legal | MAS trigger plausible | Separate immediate compliance escalation |
| V82 | Operational and legal | Uncertain affected population | Record estimate and update |
| V83 | Operational and legal | Containment scope exceeded | Abort and incident escalation |
| V84 | Operational and legal | Synthetic load baseline vs instrumented | Report latency CPU and drops |
| V85 | Operational and legal | Recovery queue backlog | Measure net drain and bounds |
| V86 | Operational and legal | Open case at period end | Report censoring and unresolved count |

Total: 86 proposed scenarios. Assign test owner, environment, evidence location and remediation owner for each.

## 10 — Production readiness checklist

Every applicable gate requires independently reviewable evidence, owner, date, version and expiry. A checked box is not itself evidence. Hard financial and privacy gates cannot be waived by a dashboard or generic risk exception.

### Governance and people
- [ ] Critical asset and data inventory approved.
- [ ] Incident commander, deputy and resource owners named.
- [ ] SOC role matrix and privileged-access limits tested.
- [ ] Independent evidence custodian identified.
- [ ] Financial control and treasury escalation contacts verified.
- [ ] DPO, legal and regulatory reporting contacts verified.
- [ ] Out-of-band communication tested.
- [ ] Severity and response objectives approved.
- [ ] Tabletop exercises include identity and monitoring outage.
- [ ] Incident review and improvement ownership assigned.

### Telemetry and detection
- [ ] All critical sources registered with coverage contract.
- [ ] Source producer authentication and schema enforcement verified.
- [ ] UTC synchronization and uncertainty tracked.
- [ ] Occurrence, ingestion and decision clocks distinct.
- [ ] Stable event identities and conflict detection verified.
- [ ] Bounded transport, retry and dead-letter policies tested.
- [ ] End-to-end heartbeat and gap alarms tested.
- [ ] Source silence cannot appear healthy.
- [ ] Sensitive-data allowlists validated on actual exports.
- [ ] Metric cardinality bounded.
- [ ] Required financial audit independent of sampling.
- [ ] Detection rules versioned and peer-reviewed.
- [ ] Golden fixture replay passes.
- [ ] False-positive and coverage denominators documented.
- [ ] Late event windows and grouping tested.
- [ ] Threat intelligence provenance and expiration governed.
- [ ] UEBA privacy and human-review policy approved.
- [ ] Sentinel Defender portal migration and rule parity reviewed.

### Response and evidence
- [ ] Action identities stable and scoped.
- [ ] Automation uses action-specific least privilege.
- [ ] High-impact action independently approved.
- [ ] Emergency containment authority and review defined.
- [ ] Action timeouts represented as unknown until verified.
- [ ] No auto-recovery from alert closure.
- [ ] Action expiry and stale-version guard enforced at target.
- [ ] Responder cannot execute financial posting.
- [ ] Recovery authorization separated from containment.
- [ ] Original evidence immutable and protected.
- [ ] Acquisition manifest and signing custody independently verified.
- [ ] Working-copy hash validation tested.
- [ ] Case access and export audited.
- [ ] Evidence retention and legal-hold policy approved.
- [ ] Cross-border evidence transfer approved.

### Financial integrity and recovery
- [ ] Current maker/checker membership checked transactionally.
- [ ] Exact limits and source-account scopes checked.
- [ ] Approval freeze serialization tested.
- [ ] All alternative financial paths inventoried and contained.
- [ ] Existing authenticated sessions considered during revocation.
- [ ] Duplicate and rollback tests produce correct effects.
- [ ] Unknown outcomes recover original business identities.
- [ ] External provider outcomes reconciled where applicable.
- [ ] Independent expected instruction manifest retained.
- [ ] Exact signed posting legs and opening/closing balances verified.
- [ ] Audit/outbox completeness verified.
- [ ] Trusted replacement build and configuration verified.
- [ ] Restore keys and evidence dependencies tested.
- [ ] Current privacy and entitlement journals replayed.
- [ ] Independent old-writer fencing verified.
- [ ] Regional recovery epoch enforced at resource.
- [ ] Controlled reopening independently approved.
- [ ] Recovery and notification clocks captured separately.
- [ ] Actual GDPR/PDPA/MAS applicability assessed by owners.
- [ ] Benchmarks document hardware, workload, p95/p99 and drops.
- [ ] Incident backlog and unresolved cases reported.
- [ ] Critical detection and financial recovery gaps block release.

## 11 — Architecture Decision Record — ADR-SEC-013

**Title:** Adopt evidence-driven security operations with scoped containment and independent financial recovery. **Status:** Proposed. **Date:** 2026-12-12. **Owners:** Security architecture, SOC, platform, financial control, DPO/compliance. **Context:** Banking workloads span Azure identity, Kubernetes and managed services, SQL financial authority, Redis and asynchronous messaging. Preventive controls may fail; central dashboards can be compromised or incomplete. A response action can itself cause business harm.

**Decision:** Use a vendor-neutral normalized event contract and independent protected audit custody, Microsoft Sentinel/Defender XDR as strategic SOC integration where supported, Azure Monitor and OTel for complementary telemetry, detection-as-code with tested evidence, durable action IDs, scoped response identities and separately authorized recovery. Require target-side financial authorization and freeze/version guards. Keep required business evidence atomic with financial effects. Treat diagnostic telemetry as potentially incomplete; never infer financial effect from HTTP or messaging metrics alone. Use independently verified expected instruction manifests, external settlement status, privacy history and exclusive financial ownership before regional reopening.

| Alternative | Benefit | Rejection / conditional adoption |
|---|---|---|
| Central SIEM as sole audit store | Operational simplicity | Cannot guarantee transactional completeness or independent custody |
| EDR/XDR only | Strong supported endpoint coverage | Insufficient custom application, database and business coverage |
| Fully automatic containment and recovery | Low latency | Risk of broad false-positive harm and unauthorized reopening; allow bounded preapproved containment only |
| Application logs only | Low setup effort | Weak evidence across identity, infrastructure and SQL authority |
| Synchronous external audit on every payment | Immediate external write attempt | Cross-system failure/latency and atomicity problems; transactional evidence plus durable export preferred |
| Regional independent SOC with no shared coordination | Residency isolation | Coordination gaps; use scoped central correlation and local protected evidence |

**Consequences:** Additional storage, identity, engineering and review cost. More explicit visibility gaps and recovery gates may reduce availability during credible integrity incidents. Benefits include accountable decisions, reduced stale-authority risk, reproducible detections and demonstrable financial correctness. Do not claim regulatory certification from this ADR. Revisit after new jurisdiction, material identity change, detector/portal migration, severe incident, change in financial settlement architecture, audit retention change or failed recovery exercise.

**Acceptance evidence:** V01 onward applicable tests with actual results, independently reviewed source coverage, detector quality report, approved automation role inventory, evidence restore and custody verification, representative financial race/failure tests, exact reconciliation and current legal notification matrix. Production requires real provider and cross-region tests.

**ADR template:** Title; status/date; context and constraints; options and threat tradeoffs; chosen architecture; control ownership; expected evidence; failure behavior; rollout/rollback; exceptions with expiry; review triggers; unresolved risks.

## 12 — Official technical references and handbook integration

Selected NIST, Microsoft, MITRE, GDPR, Singapore statute and MAS sources were retrieved for this edition. Remaining official documentation links are supplementary reading, not a claim that every page or configuration was runtime validated. Review product version, licensing, region and applicable regulation before use.

### Standards, incident response and regulation

- NIST SP 800-61r3 final: https://csrc.nist.gov/pubs/sp/800/61/r3/final
- NIST CSF 2.0: https://www.nist.gov/cyberframework
- NIST incident response project: https://csrc.nist.gov/projects/incident-response
- NIST SP 800-86 forensic techniques: https://csrc.nist.gov/pubs/sp/800/86/final
- NIST SP 800-92 log management: https://csrc.nist.gov/pubs/sp/800/92/final
- NIST SP 800-207 Zero Trust: https://csrc.nist.gov/pubs/sp/800/207/final
- CISA stop ransomware: https://www.cisa.gov/stopransomware
- GDPR official text: https://eur-lex.europa.eu/eli/reg/2016/679/oj/eng/
- Singapore PDPA Part 6A: https://sso.agc.gov.sg/Act/PDPA2012?ProvIds=P16A-
- Singapore breach notification regulations: https://sso.agc.gov.sg/SL/PDPA2012-S64-2021?WholeDoc=1
- PDPC: https://www.pdpc.gov.sg/
- MAS Cyber Security and applicable notices: https://www.mas.gov.sg/regulation/cyber-security
- MAS operational resilience: https://www.mas.gov.sg/regulation/operational-resilience
- MITRE ATT&CK enterprise: https://attack.mitre.org/matrices/enterprise/
- MITRE detection strategies: https://attack.mitre.org/detectionstrategies/
- MITRE valid account abuse detection: https://attack.mitre.org/detectionstrategies/DET0560/
- MITRE file encryption detection: https://attack.mitre.org/detectionstrategies/DET0215/
- OASIS STIX/TAXII: https://oasis-open.github.io/cti-documentation/
- OWASP logging guidance: https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html
- W3C trace context: https://www.w3.org/TR/trace-context/

### Microsoft security and monitoring

- Sentinel overview: https://learn.microsoft.com/azure/sentinel/overview
- Sentinel Defender portal: https://learn.microsoft.com/azure/sentinel/microsoft-sentinel-defender-portal
- Sentinel transition: https://learn.microsoft.com/en-us/azure/sentinel/move-to-defender
- Sentinel analytics rules: https://learn.microsoft.com/azure/sentinel/sentinel-analytic-rules-creation
- Sentinel entity mapping: https://learn.microsoft.com/azure/sentinel/map-data-fields-to-entities
- Sentinel threat indicators: https://learn.microsoft.com/azure/sentinel/use-threat-indicators-in-analytics-rules
- Sentinel automation: https://learn.microsoft.com/azure/sentinel/automation/automation-rules
- Defender XDR: https://learn.microsoft.com/en-us/defender-xdr/
- Defender custom detections: https://learn.microsoft.com/en-us/microsoft-365/security/defender/custom-detection-rules
- Defender for Cloud: https://learn.microsoft.com/azure/defender-for-cloud/
- Azure Monitor: https://learn.microsoft.com/azure/azure-monitor/overview
- Azure Monitor logs: https://learn.microsoft.com/azure/azure-monitor/logs/data-platform-logs
- Logs ingestion API: https://learn.microsoft.com/azure/azure-monitor/logs/logs-ingestion-api-overview
- Kusto query language: https://learn.microsoft.com/kusto/query/
- Entra monitoring: https://learn.microsoft.com/entra/identity/monitoring-health/
- Azure Activity log: https://learn.microsoft.com/azure/azure-monitor/essentials/activity-log
- VNet flow logs: https://learn.microsoft.com/azure/network-watcher/vnet-flow-logs-overview
- Service Bus monitoring: https://learn.microsoft.com/en-us/azure/service-bus-messaging/monitor-service-bus
- Service Bus monitoring reference: https://learn.microsoft.com/en-us/azure/service-bus-messaging/monitor-service-bus-reference
- Azure Managed Redis configuration: https://learn.microsoft.com/en-us/azure/redis/configure
- Azure immutable storage: https://learn.microsoft.com/azure/storage/blobs/immutable-storage-overview

### Database, implementation and observability

- SQL Server Audit: https://learn.microsoft.com/sql/relational-databases/security/auditing/sql-server-audit-database-engine
- Audit records: https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-records
- Audit action groups: https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/sql-server-audit-action-groups-and-actions
- Create audit specification: https://learn.microsoft.com/en-us/sql/relational-databases/security/auditing/create-a-server-audit-and-database-audit-specification
- Extended Events: https://learn.microsoft.com/sql/relational-databases/extended-events/extended-events
- SQL Ledger: https://learn.microsoft.com/sql/relational-databases/security/ledger/ledger-overview
- EF Core global query filters: https://learn.microsoft.com/ef/core/querying/filters
- ASP.NET Core: https://learn.microsoft.com/aspnet/core/
- Azure Identity: https://learn.microsoft.com/dotnet/api/azure.identity
- OpenTelemetry Collector: https://opentelemetry.io/docs/collector/
- OTel sensitive data: https://opentelemetry.io/docs/security/handling-sensitive-data/
- OTel Collector configuration: https://opentelemetry.io/docs/security/config-best-practices/
- OTel Collector hosting: https://opentelemetry.io/docs/security/hosting-best-practices/
- OTel .NET: https://opentelemetry.io/docs/languages/dotnet/
- Redis INFO: https://redis.io/docs/latest/commands/info/
- Redis ACL LOG: https://redis.io/docs/latest/commands/acl-log/
- Kubernetes auditing: https://kubernetes.io/docs/tasks/debug/debug-cluster/audit/
- Falco: https://falco.org/docs/
- BenchmarkDotNet: https://benchmarkdotnet.org/
- k6: https://grafana.com/docs/k6/latest/

### Handbook dependencies

- [Security Architecture Threat Modeling Decision Guide](guide-01-architecture-and-threat-modeling.md)
- [Security Identity Authentication Decision Guide](guide-02-identity-and-authentication.md)
- [Security Authorization Access Control Decision Guide](guide-03-authorization-and-access-control.md)
- [Security Oauth2 Openid Connect Decision Guide](guide-04-oauth2-and-openid-connect.md)
- [Security Api Web Application Security Decision Guide](guide-05-api-and-web-application-security.md)
- [Security Cryptography Key Management Decision Guide](guide-06-cryptography-and-key-management.md)
- [Security Secrets Workload Identity Decision Guide](guide-07-secrets-and-workload-identity.md)
- [Security Database Data Security Decision Guide](guide-08-database-and-data-security.md)
- [Security Zero Trust Network Security Decision Guide](guide-09-zero-trust-and-network-security.md)
- [Security Secure Software Supply Chain Decision Guide](guide-10-secure-software-supply-chain.md)
- [Security Cloud Container Security Decision Guide](guide-11-cloud-and-container-security.md)
- [Security Privacy Data Governance Decision Guide](guide-12-privacy-and-data-governance.md)
- [Distributed Observability Troubleshooting Decision Guide](../../system-design/distributed-systems/decision-guides/observability-and-troubleshooting.md)
- [Distributed Messaging Event Driven Architecture Decision Guide](../../system-design/distributed-systems/decision-guides/messaging-and-event-driven-architecture.md)
- [Distributed Multi Region Architecture Disaster Recovery Decision Guide](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md)
- [Distributed Workflow Orchestration State Machines Decision Guide](../../system-design/distributed-systems/decision-guides/workflow-orchestration-and-state-machines.md)
- [Sql Server Database Observability Troubleshooting Decision Guide](../../databases/sql-server/database-observability-troubleshooting.md)

### Verification status and limitations

Static document checks only: section numbering, balanced fences, laboratory headings and relative handbook paths. No .NET SDK, Docker or sqlcmd was available in the authoring environment. SQL execution, C# compilation, KQL execution, collector configuration, Mermaid rendering, cloud deployment and performance benchmarks have not been performed. The core payment lab is reused from Guide 11; the added gate serializes **new approval** authorization only and trusts narrowly scoped database identities. The C# eligibility model is not connected to an authenticated SOAR workflow; actual independent approval proof, external case authority, target action worker, durable telemetry normalization/export, original evidence signing and custody, cloud integrations, complete denial audit, external settlement and independent regional fencing require further implementation and verification. The local collector example is metrics-only. The EF projection is not a reliable audit export cursor or independent database tenant security boundary. No real incident, regulatory submission, resource freeze or security test has been performed.
