# Guide 07.04 — Domain & Context Mapping

Phase 07 — Software Architecture & Governance | ADR-ARCH-004 | Proposed baseline v1

## 01 — Core principles and mental models

**Roadmap objective:** Create a context map and integration contracts. The source roadmap places this guide in architecture foundations. V-DOC means observed source text; P proposed; I illustrative; S static check; E executed local test; U unknown; A independently approved. No A evidence is available. Phase 06 implementation is unverified.

Strategic DDD separates the problem space (business capabilities, rules and competitive needs) from the solution space (models and software boundaries). A domain is the area of business knowledge; a subdomain is a coherent part of that problem. Core domains differentiate the business or protect its critical value; supporting domains enable it; generic domains solve broadly shared problems. Classification is contextual: settlement may be core for a payments bank but generic for another business. A capability describes what the business can do, not its organizational chart or implementation. A value stream describes how value flows through capabilities. A process describes steps and decisions. A bounded context defines where a model and its ubiquitous language are valid. A module is a code boundary; a component is an architectural responsibility; a deployment unit is a release/runtime boundary; a microservice is an independently deployable service with explicit ownership. None is automatically equivalent to a context. An aggregate is a consistency boundary for domain behavior, not a synonym for a service or a database. A trust boundary changes the assumptions about identity and authority; an ownership boundary assigns accountable decision rights; a failure boundary limits propagation only if resources and dependencies actually isolate it.

Domain experts and engineers jointly discover rules by discussing concrete examples, not by extracting nouns from a requirements document. Begin with a business outcome, map capabilities, walk a real payment journey, identify decisions and exceptions, then test vocabulary against counterexamples. Event storming uses past-tense business events, commands, actors, policies and hotspots; it does not mandate event sourcing. Domain storytelling traces actors and work objects in sequence. Example mapping separates rules, examples and unanswered questions. Record disagreements as hypotheses, assign owners, and replay examples after model changes. Ubiquitous language lives in conversations, tests, APIs and code; it evolves with the domain. A glossary without executable examples is weak evidence.

### Source baseline (V-DOC; targeted inspection)

- `architecture-fundamentals-quality-attributes-decision-guide.md` — SHA-256 `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `requirements-architecture-traceability-decision-guide.md` — SHA-256 `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `architecture-styles-system-decomposition-decision-guide.md` — SHA-256 `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `requirements-traceability-catalog.json` — SHA-256 `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `architecture-decomposition-model.json` — SHA-256 `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `review-inputs/enterprise-engineering-master-roadmap.md` — SHA-256 `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`
- `phase-04-security-engineering-integration-review.md` — SHA-256 `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — SHA-256 `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

The actual Guide 03 component table identifies CMP-03 as SQL authority, CMP-08 as read-only reconciliation and CMP-09 as independent custody. Phase 04 §2.4 separates instruction and settlement status and requires revision-bound proof, current grants and exclusive writer fencing. Phase 05 §05 explicitly labels its SQL transaction excerpt incomplete. Guide 02 catalog contains 90 proposed requirements. Preserve ADR-ARCH-001–003, QA-01–32, FF01–12, CT-001–030, TH-001–030, TS-001–030, EV-001–030, D01–D16, ADR-CLOUD-001–015 and GAP-A01–A13 as inherited identifiers; no closure or approval is inferred. The new overlay is not a replacement for those registers. Source inspection is targeted, not a full semantic audit.

## 02 — Architecture and internal mechanisms

### Capability and context discovery
```mermaid
flowchart TD
 Bank --> Channels
 Bank --> FinancialCore
 Bank --> FinancialControl
 Bank --> Governance
 FinancialCore --> Accounts
 FinancialCore --> Intent
 FinancialCore --> Approval
 FinancialCore --> Ledger
 FinancialCore --> Settlement
 FinancialControl --> Reconciliation
 FinancialControl --> Evidence
 Governance --> Privacy
 Governance --> Recovery
```

A proposed payment value stream: identify customer → capture intent → validate → approve exact revision → post journal → publish committed obligation → settle externally → reconcile independently → retain evidence. The customer receives a truthful status, not a promise of settlement when only posting occurred. Workshops must include treasury, accounting, operations, security, privacy and customer service. Ask who can reject, correct, reverse or certify each step; record timing and data residency constraints separately.

### Tactical DDD
Entities have identity across changes; value objects compare by value and validate construction. Aggregate roots mediate state changes and enforce invariants; domain services express domain operations that do not naturally belong to one entity. Application services coordinate use cases, transactions and ports; repositories load and persist aggregates, factories establish valid initial state, specifications express composable predicates. Domain events describe facts within a model; integration events are intentionally published, versioned contracts after commit. A domain event is not automatically durable. A financial journal spans entries and may require locking multiple accounts and grants; the conventional one-aggregate-per-transaction heuristic must not override the inherited atomic financial invariant. Use a shared SQL transaction and explicit procedure contract rather than eventual consistency for debit/credit and authorization.

### Proposed bounded context catalog
The context IDs below are new. Component allocations retain Guide 03 identifiers; notifications and reporting are candidate capabilities, not newly approved workloads. Context ownership names are proposed roles, not staffing assignments. The machine-readable catalog contains the complete primary requirement allocation overlay, inherited test IDs, evidence expectations and ADR links. Primary allocation is not exhaustive semantic coverage.

| Context | Classification | Component | Owner | Language | Authority | Transaction | Invariant |
|---|---|---|---|---|---|---|---|

| BC-01 | generic | CMP-01 | Channel identity | Subject, ActorId, BusinessTenantId | Identity mapping only | Identity mapping transaction | Issuer and subject mapped explicitly; never infer tenant from token alone |
| BC-02 | core | CMP-03 | Payments | Account, currency, available funds | Account master and authoritative funds in SQL | Shared financial SQL transaction | Tenant and currency keys; no overdraft |
| BC-03 | core | CMP-02 | Payments | Intent, revision, request hash | Intent via SQL procedure | Shared financial SQL transaction | Same tenant/key/hash yields same intent; changed hash conflicts |
| BC-04 | core | CMP-03 | Payments control | Checker, grant, proof, revision | Current grants and approval in SQL | Shared financial SQL transaction | Distinct maker/checker; proof single-use and revision bound |
| BC-05 | core | CMP-03 | Payments | Journal, entry, reversal, posting | SQL journal and balances | Shared financial SQL transaction | Balanced per currency; append-only correction; atomic audit/outbox |
| BC-06 | supporting | CMP-04 | Payments | View, generation, freshness | Derived only | Projection update only | Never authorize funds from cache |
| BC-07 | supporting | CMP-05 | Integration | EventId, lease, publication | Outbox lease only | Lease transaction | Stable EventId; compare-and-set lease |
| BC-08 | generic | CMP-06 | Integration | Envelope, delivery, lock | Transport only | Broker local | At least once; no financial authority |
| BC-09 | core | CMP-07 | Settlement | Obligation, provider reference, outcome | Scoped SQL obligation and inbox | Inbox and local obligation effect | Ambiguity remains pending; no blind resend |
| BC-10 | core | CMP-08 | Financial control | Expected receipt, discrepancy, match | Independent comparison; read-only ledger | Independent comparison run | No self-certified settlement or ledger mutation |
| BC-11 | supporting | CMP-09 | Audit | Manifest, retention, receipt | Independent evidence | Protected append | Workload cannot delete or approve evidence |
| BC-12 | supporting | CMP-02 | Risk | Risk assessment, policy revision | Risk policy input; SQL checks current policy | Shared financial SQL transaction for enforcement | No stale risk decision grants posting |
| BC-13 | supporting | CMP-06 | Integration | Notice, delivery status | Derived notification only | Candidate consumer; new deployment requires change | No payment status authority |
| BC-14 | supporting | CMP-04 | Payments reporting | As-of balance, reporting period | Derived reporting only | Candidate projection; new deployment requires change | Explicit watermark; never source of funds |
| BC-15 | supporting | CMP-11 | Privacy control | Hold, deletion receipt, quarantine | Privacy receipts and restore gate | Recovery gate | Restore quarantined until applicable receipts reconcile |
| BC-16 | generic | CMP-10 | Platform | Release, digest, target lease | Infrastructure and release metadata | Target lease, not financial fence | Independent approval bound to scope and digest |
| BC-17 | supporting | CMP-11 | Recovery | Writer epoch, exclusion, promotion | External exclusive authority plus SQL epoch | External fence and local epoch transition | Former writer excluded before promotion |
| BC-18 | generic | CMP-12 | SRE | SLI, signal, freshness | Derived telemetry | Telemetry ingestion | Missing signal unknown; no promotion from telemetry |

### Context modeling workbook

#### BC-01 — Customer identity

Proposed responsibility: Identity mapping only. Language: Subject, ActorId, BusinessTenantId. Accountable role: Channel identity. Boundary: Identity mapping transaction. Invariant: Issuer and subject mapped explicitly; never infer tenant from token alone. Component allocation: `CMP-01`. Candidate model vocabulary (not all terms are entities): Subject, ActorId, BusinessTenantId. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: IF-01, QR-23, SEC-002, SEC-005, SEC-006. Tests: RT-IF-01, RT-QR-23, RT-SEC-002, RT-SEC-005, RT-SEC-006. Controls: CT-002, CT-005, CT-006, CT-007, CT-022. Evidence: Version matrix; Manual and automated accessibility report; EV-002: Issuer and API logs (pending); EV-005: Issuer test report (pending); EV-006: Browser test report (pending). No execution or acceptance claimed.

#### BC-02 — Accounts

Proposed responsibility: Account master and authoritative funds in SQL. Language: Account, currency, available funds. Accountable role: Payments. Boundary: Shared financial SQL transaction. Invariant: Tenant and currency keys; no overdraft. Component allocation: `CMP-03`. Candidate model vocabulary (not all terms are entities): Account, currency, available funds. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-04, CON-01, QR-03, QR-09, QR-10, QR-12, QR-29, SEC-003, SEC-012, SEC-022, SEC-026. Tests: RT-FR-04, RT-CON-01, RT-QR-03, RT-QR-09, RT-QR-10, RT-QR-12, RT-QR-29, RT-SEC-003, RT-SEC-012, RT-SEC-022, RT-SEC-026. Controls: CT-002, CT-003, CT-004, CT-012, CT-022, CT-024, CT-026, CT-030. Evidence: Expected ID manifest; Authority matrix; Connection inventory and load report; Race tests and journal assertions; Positive and negative principal tests; Concurrent replay and expected manifest; Feature matrix and integration results; EV-003: SQL and API tests (pending); EV-012: SQL principal test (pending); EV-022: SQL race results (pending); EV-026: Independent query (pending). No execution or acceptance claimed.

#### BC-03 — Payment initiation

Proposed responsibility: Intent via SQL procedure. Language: Intent, revision, request hash. Accountable role: Payments. Boundary: Shared financial SQL transaction. Invariant: Same tenant/key/hash yields same intent; changed hash conflicts. Component allocation: `CMP-02`. Candidate model vocabulary (not all terms are entities): Intent, revision, request hash. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: BR-02, FR-01, QR-01, QR-02, QR-15, SEC-007, SEC-030. Tests: RT-BR-02, RT-FR-01, RT-QR-01, RT-QR-02, RT-QR-15, RT-SEC-007, RT-SEC-030. Controls: CT-003, CT-007, CT-020, CT-030. Evidence: Approved SLI definition; Intent manifest; Open-loop k6 / raw histogram and outcome counts; Stress run / offered vs admitted and SQL waits; Diff and dependency report; EV-007: API test results (pending); EV-030: Load report (pending). No execution or acceptance claimed.

#### BC-04 — Approval

Proposed responsibility: Current grants and approval in SQL. Language: Checker, grant, proof, revision. Accountable role: Payments control. Boundary: Shared financial SQL transaction. Invariant: Distinct maker/checker; proof single-use and revision bound. Component allocation: `CMP-03`. Candidate model vocabulary (not all terms are entities): Checker, grant, proof, revision. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-02, QR-11, SEC-004. Tests: RT-FR-02, RT-QR-11, RT-SEC-004. Controls: CT-002, CT-004. Evidence: Approval and journal assertions; Race and replay tests; EV-004: Journal assertions (pending). No execution or acceptance claimed.

#### BC-05 — Posting and ledger

Proposed responsibility: SQL journal and balances. Language: Journal, entry, reversal, posting. Accountable role: Payments. Boundary: Shared financial SQL transaction. Invariant: Balanced per currency; append-only correction; atomic audit/outbox. Component allocation: `CMP-03`. Candidate model vocabulary (not all terms are entities): Journal, entry, reversal, posting. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-03, FR-07, DATA-01, QR-13. Tests: RT-FR-03, RT-FR-07, RT-DATA-01, RT-QR-13. Controls: CT-003, CT-012, CT-017, CT-026. Evidence: Independent SQL snapshot; Before/after journal digest; Independent query results; Independent queries and fault injection. No execution or acceptance claimed.

#### BC-06 — Balance projection

Proposed responsibility: Derived only. Language: View, generation, freshness. Accountable role: Payments. Boundary: Projection update only. Invariant: Never authorize funds from cache. Component allocation: `CMP-04`. Candidate model vocabulary (not all terms are entities): View, generation, freshness. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: QR-04, SEC-024. Tests: RT-QR-04, RT-SEC-024. Controls: CT-024, CT-030. Evidence: Fault run / SQL and rejection counters; EV-024: Cache fault test (pending). No execution or acceptance claimed.

#### BC-07 — Integration relay

Proposed responsibility: Outbox lease only. Language: EventId, lease, publication. Accountable role: Integration. Boundary: Lease transaction. Invariant: Stable EventId; compare-and-set lease. Component allocation: `CMP-05`. Candidate model vocabulary (not all terms are entities): EventId, lease, publication. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-05, SEC-023. Tests: RT-FR-05, RT-SEC-023. Controls: CT-023. Evidence: Broker and SQL receipts; EV-023: Broker and SQL evidence (pending). No execution or acceptance claimed.

#### BC-08 — Transport

Proposed responsibility: Transport only. Language: Envelope, delivery, lock. Accountable role: Integration. Boundary: Broker local. Invariant: At least once; no financial authority. Component allocation: `CMP-06`. Candidate model vocabulary (not all terms are entities): Envelope, delivery, lock. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: IF-02, QR-16. Tests: RT-IF-02, RT-QR-16. Controls: CT-023. Evidence: Consumer receipts; Version matrix contract tests. No execution or acceptance claimed.

#### BC-09 — Settlement

Proposed responsibility: Scoped SQL obligation and inbox. Language: Obligation, provider reference, outcome. Accountable role: Settlement. Boundary: Inbox and local obligation effect. Invariant: Ambiguity remains pending; no blind resend. Component allocation: `CMP-07`. Candidate model vocabulary (not all terms are entities): Obligation, provider reference, outcome. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-06, IF-03, QR-06. Tests: RT-FR-06, RT-IF-03, RT-QR-06. Controls: CT-023, CT-027. Evidence: Independent provider statement; Provider receipt; Independent obligation manifest. No execution or acceptance claimed.

#### BC-10 — Reconciliation

Proposed responsibility: Independent comparison; read-only ledger. Language: Expected receipt, discrepancy, match. Accountable role: Financial control. Boundary: Independent comparison run. Invariant: No self-certified settlement or ledger mutation. Component allocation: `CMP-08`. Candidate model vocabulary (not all terms are entities): Expected receipt, discrepancy, match. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: BR-01, QR-25, SEC-027. Tests: RT-BR-01, RT-QR-25, RT-SEC-027. Controls: CT-026, CT-027. Evidence: Expected versus actual manifest; Provider and SQL reconciliation; EV-027: Provider simulator log (pending). No execution or acceptance claimed.

#### BC-11 — Audit custody

Proposed responsibility: Independent evidence. Language: Manifest, retention, receipt. Accountable role: Audit. Boundary: Protected append. Invariant: Workload cannot delete or approve evidence. Component allocation: `CMP-09`. Candidate model vocabulary (not all terms are entities): Manifest, retention, receipt. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: CON-04, QR-21, SEC-017. Tests: RT-CON-04, RT-QR-21, RT-SEC-017. Controls: CT-017, CT-021. Evidence: Custody receipts; Failure drill and receipt manifest; EV-017: Audit manifest (pending). No execution or acceptance claimed.

#### BC-12 — Fraud and risk

Proposed responsibility: Risk policy input; SQL checks current policy. Language: Risk assessment, policy revision. Accountable role: Risk. Boundary: Shared financial SQL transaction for enforcement. Invariant: No stale risk decision grants posting. Component allocation: `CMP-02`. Candidate model vocabulary (not all terms are entities): Risk assessment, policy revision. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: none; supporting candidate, coverage review required. Tests: new tests require versioned change request. Controls: not yet allocated. Evidence: pending allocation. No execution or acceptance claimed.

#### BC-13 — Notifications

Proposed responsibility: Derived notification only. Language: Notice, delivery status. Accountable role: Integration. Boundary: Candidate consumer; new deployment requires change. Invariant: No payment status authority. Component allocation: `CMP-06`. Candidate model vocabulary (not all terms are entities): Notice, delivery status. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: none; supporting candidate, coverage review required. Tests: new tests require versioned change request. Controls: not yet allocated. Evidence: pending allocation. No execution or acceptance claimed.

#### BC-14 — Reporting

Proposed responsibility: Derived reporting only. Language: As-of balance, reporting period. Accountable role: Payments reporting. Boundary: Candidate projection; new deployment requires change. Invariant: Explicit watermark; never source of funds. Component allocation: `CMP-04`. Candidate model vocabulary (not all terms are entities): As-of balance, reporting period. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: none; supporting candidate, coverage review required. Tests: new tests require versioned change request. Controls: not yet allocated. Evidence: pending allocation. No execution or acceptance claimed.

#### BC-15 — Privacy lifecycle

Proposed responsibility: Privacy receipts and restore gate. Language: Hold, deletion receipt, quarantine. Accountable role: Privacy control. Boundary: Recovery gate. Invariant: Restore quarantined until applicable receipts reconcile. Component allocation: `CMP-11`. Candidate model vocabulary (not all terms are entities): Hold, deletion receipt, quarantine. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: DATA-02, DATA-03, QR-07, QR-08, QR-24, QR-32, SEC-010, SEC-016, SEC-019, SEC-025. Tests: RT-DATA-02, RT-DATA-03, RT-QR-07, RT-QR-08, RT-QR-24, RT-QR-32, RT-SEC-010, RT-SEC-016, RT-SEC-019, RT-SEC-025. Controls: CT-009, CT-010, CT-016, CT-019, CT-025, CT-027. Evidence: Receipt inventory; Key version transcript; Timed recovery and reconciliation report; Expected versus recovered ID manifest; Independent restore receipts; Rotation and restore transcript; EV-010: Restore transcript (pending); EV-016: Lifecycle evidence (pending); EV-019: Action audit (pending); EV-025: Recovery evidence (pending). No execution or acceptance claimed.

#### BC-16 — Operational governance

Proposed responsibility: Infrastructure and release metadata. Language: Release, digest, target lease. Accountable role: Platform. Boundary: Target lease, not financial fence. Invariant: Independent approval bound to scope and digest. Component allocation: `CMP-10`. Candidate model vocabulary (not all terms are entities): Release, digest, target lease. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: BR-03, CON-02, CON-03, OPS-01, OPS-03, OPS-04, ASM-01, ASM-02, ASM-03, QR-05, QR-17, QR-18, QR-22, QR-26, QR-27, QR-30, QR-31, SEC-001, SEC-008, SEC-009, SEC-011, SEC-013, SEC-014, SEC-015, SEC-020, SEC-021, SEC-029. Tests: RT-BR-03, RT-CON-02, RT-CON-03, RT-OPS-01, RT-OPS-03, RT-OPS-04, RT-ASM-01, RT-ASM-02, RT-ASM-03, RT-QR-05, RT-QR-17, RT-QR-18, RT-QR-22, RT-QR-26, RT-QR-27, RT-QR-30, RT-QR-31, RT-SEC-001, RT-SEC-008, RT-SEC-009, RT-SEC-011, RT-SEC-013, RT-SEC-014, RT-SEC-015, RT-SEC-020, RT-SEC-021, RT-SEC-029. Controls: CT-001, CT-008, CT-009, CT-011, CT-013, CT-014, CT-015, CT-020, CT-021, CT-029, CT-030. Evidence: Independent decision receipt; DNS TCP TLS and grant report; Ownership manifest; Signed promotion receipt; Applicability decision; Raw workload results; Approved assumption record; Approved assumption record; Approved assumption record; Zone drill / placement and latency; Seeded test logs; Independent verification manifest; Actual and amortized ledger separately; Release timeline and invariant tests; DNS TCP TLS and authorization reports; Independent negative tests; Meter and emissions-factor provenance; EV-001: Reviewed model (pending); EV-008: Network evidence (pending); EV-009: Crypto test report (pending); EV-011: Resource logs (pending); EV-013: Connectivity matrix (pending); EV-014: Signature verification (pending); EV-015: Admission logs (pending); EV-020: Signed CI manifest (pending); EV-021: Release decision (pending); EV-029: SBOM and review (pending). No execution or acceptance claimed.

#### BC-17 — Regional recovery

Proposed responsibility: External exclusive authority plus SQL epoch. Language: Writer epoch, exclusion, promotion. Accountable role: Recovery. Boundary: External fence and local epoch transition. Invariant: Former writer excluded before promotion. Component allocation: `CMP-11`. Candidate model vocabulary (not all terms are entities): Writer epoch, exclusion, promotion. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: FR-08, QR-14. Tests: RT-FR-08, RT-QR-14. Controls: CT-025. Evidence: Independent exclusion proof; Independent former-writer exclusion test. No execution or acceptance claimed.

#### BC-18 — Observability

Proposed responsibility: Derived telemetry. Language: SLI, signal, freshness. Accountable role: SRE. Boundary: Telemetry ingestion. Invariant: Missing signal unknown; no promotion from telemetry. Component allocation: `CMP-12`. Candidate model vocabulary (not all terms are entities): SLI, signal, freshness. Validate tenant and identity at the authoritative boundary, not merely at the caller. Primary inherited requirements: OPS-02, QR-19, QR-20, QR-28, SEC-018, SEC-028. Tests: RT-OPS-02, RT-QR-19, RT-QR-20, RT-QR-28, RT-SEC-018, RT-SEC-028. Controls: CT-018, CT-028, CT-030. Evidence: Alert timeline; Incident timeline and trace IDs; Sink scan and source inventory; Series inventory and billing export; EV-018: Alert timeline (pending); EV-028: Redaction report (pending). No execution or acceptance claimed.

## 03 — Capability comparison matrices

| Pattern | Meaning | Appropriate use | Risk |
|---|---|---|---|
| Partnership | Coordinated evolution by peers | Approval and posting share invariant | Joint release burden |
| Shared kernel | Explicitly co-owned small model | Currency and tenant-key semantics | Uncontrolled shared library |
| Customer-supplier | Downstream needs negotiated with upstream | Journal receipt API | Unfunded consumer needs |
| Conformist | Downstream accepts upstream model | Commodity integration with little leverage | Semantic leakage |
| Anti-corruption layer | Translate foreign semantics | Provider outcome to obligation state | Translation defects |
| Open host service | Stable public integration protocol | Broker-facing API | Compatibility burden |
| Published language | Explicit shared wire vocabulary | Versioned settlement event | Universal domain model temptation |
| Separate ways | No integration needed | Unrelated administrative capability | Duplicate effort |
| Big ball of mud | Uncontrolled semantic boundaries | Diagnose legacy, not target | Unpredictable changes |

Upstream/downstream describes model influence, not necessarily request direction. A query may travel downstream-to-upstream; events may flow the other way. Patterns can coexist. Partnership and shared kernel require coordinated ownership; published language does not imply shared persistence. The following proposed relationships describe information supply, not a runtime call graph.

| Relationship | Upstream | Downstream | Pattern | Contract |
|---|---|---|---|---|

| REL-01 | BC-01 | BC-03 | customer-supplier | IC-01 |
| REL-02 | BC-03 | BC-04 | partnership | IC-02 |
| REL-03 | BC-04 | BC-05 | partnership | IC-03 |
| REL-04 | BC-02 | BC-05 | shared kernel | IC-04 |
| REL-05 | BC-05 | BC-06 | published language | IC-05 |
| REL-06 | BC-05 | BC-07 | customer-supplier | IC-06 |
| REL-07 | BC-07 | BC-08 | open host service | IC-07 |
| REL-08 | BC-08 | BC-09 | published language | IC-08 |
| REL-09 | BC-09 | BC-10 | anti-corruption layer | IC-09 |
| REL-10 | BC-05 | BC-10 | customer-supplier | IC-10 |
| REL-11 | BC-10 | BC-11 | published language | IC-11 |
| REL-12 | BC-12 | BC-05 | customer-supplier | IC-12 |
| REL-13 | BC-08 | BC-13 | published language | IC-13 |
| REL-14 | BC-06 | BC-14 | published language | IC-14 |
| REL-15 | BC-15 | BC-17 | customer-supplier | IC-15 |
| REL-16 | BC-16 | BC-17 | customer-supplier | IC-16 |
| REL-17 | BC-17 | BC-05 | customer-supplier | IC-17 |
| REL-18 | BC-16 | BC-18 | open host service | IC-18 |

```mermaid
flowchart LR
 Identity --> Intent --> Approval --> Ledger
 Accounts --> Ledger
 Risk --> Ledger
 Ledger --> Relay --> Bus --> Settlement
 Ledger --> Reconciliation
 Settlement --> Reconciliation --> Evidence
 Ledger --> Balance --> Reporting
 Privacy --> Recovery --> Ledger
```

| Term | Financial core | Other context interpretation |
|---|---|---|
| Payment | Intent or posted instruction, explicitly qualified | Channel request; settlement obligation |
| Transaction | Atomic SQL unit or journal, explicitly qualified | Provider reference or delivery attempt |
| Account | Tenant-scoped accounting account | Customer login account |
| Balance | Authoritative available funds | As-of projection with watermark |
| Approval | Current distinct checker proof for revision | Release approval bound to artifact |
| Settlement | External obligation outcome | Not synonymous with internal posting |
| Reconciliation | Independent comparison of expected and observed effects | Not a worker success flag |
| Customer | Business party mapped to tenant and actor | Identity provider subject |
| Financial event | Committed business fact | Transport envelope is not proof of effect |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Candidate boundary] --> B{Shared atomic invariant?}
 B -->|Yes| C[Keep transaction authority cohesive]
 B -->|No| D{Distinct language or ownership?}
 D -->|No| E[Keep module or capability]
 D -->|Yes| F[Define bounded context and contract]
 F --> G{Measured isolation or deployment benefit?}
 G -->|No| H[Co-locate with explicit boundary]
 G -->|Yes| I[Evaluate extraction and independent evidence]
```

Use a context boundary when vocabulary, rules, lifecycle or authority diverges. Use a deployment boundary only when independent scaling, release cadence, isolation or regulatory separation is justified. Never use a distributed saga to replace the atomic journal. Sagas coordinate long-running obligations; compensation is a new business effect, not rollback of an external action. For provider integration, choose an ACL if semantics differ; prefer a published language for multiple consumers; choose separate ways if integration creates no value. Evaluate consumer compatibility, operational ownership and data exposure before approving a relationship. Changes to existing requirement IDs or component allocations require a Guide 02 change request with impact, new version, tests, evidence and independent approval.

## 05 — Practical implementation examples and integrated laboratories

### Contract catalog (P)
Each contract is a candidate minimum vocabulary, not a complete API schema. The companion JSON carries version, fields, ownership, delivery, translation, authorization, idempotency, error semantics, compatibility, tests and evidence. Commands request actions; queries request observations; events state facts. A synchronous timeout can mean an effect committed. Return explicit pending/conflict outcomes and reconcile before retry. At-least-once delivery requires durable consumer deduplication with the effect in one transaction. Ordering is scoped to aggregate/partition and version; reject stale transitions or quarantine gaps. Replay must distinguish projection rebuilding from external side effects. Never republish a new EventId merely because delivery failed.

| Contract | Name | Producer → consumer | Mode | Required vocabulary | Test |
|---|---|---|---|---|---|

| IC-01 | CreateIntent | BC-01 → BC-03 | sync | TenantId, ActorId, RequestKey, Hash | DCT-01 |
| IC-02 | ApproveRevision | BC-03 → BC-04 | local | TenantId, IntentId, Revision, Hash | DCT-02 |
| IC-03 | PostApproved | BC-04 → BC-05 | local | TenantId, IntentId, Revision, ProofId | DCT-03 |
| IC-04 | FundsCheck | BC-02 → BC-05 | local | TenantId, AccountId, Currency, MinorUnits | DCT-04 |
| IC-05 | BalanceChanged | BC-05 → BC-06 | async | EventId, TenantId, AccountId, Version | DCT-05 |
| IC-06 | CommittedObligation | BC-05 → BC-07 | poll | EventId, TenantId, ObligationId | DCT-06 |
| IC-07 | PublishObligation | BC-07 → BC-08 | async | EventId, TenantId, ObligationId | DCT-07 |
| IC-08 | SettlementRequested | BC-08 → BC-09 | async | EventId, TenantId, ObligationId | DCT-08 |
| IC-09 | ProviderOutcome | BC-09 → BC-10 | query | TenantId, ObligationId, ProviderReference | DCT-09 |
| IC-10 | JournalReceipt | BC-05 → BC-10 | query | TenantId, JournalId, Hash | DCT-10 |
| IC-11 | ReconciliationManifest | BC-10 → BC-11 | append | RunId, Digest, Scope | DCT-11 |
| IC-12 | RiskPolicyRevision | BC-12 → BC-05 | local | TenantId, PolicyVersion | DCT-12 |
| IC-13 | NotificationRequested | BC-08 → BC-13 | async | EventId, TenantId, NoticeId | DCT-13 |
| IC-14 | ReportingSnapshot | BC-06 → BC-14 | query | TenantId, Watermark | DCT-14 |
| IC-15 | PrivacyGate | BC-15 → BC-17 | query | Scope, ReceiptDigest | DCT-15 |
| IC-16 | RecoveryApproval | BC-16 → BC-17 | query | Scope, Digest, Expiry | DCT-16 |
| IC-17 | WriterEpoch | BC-17 → BC-05 | local | Scope, Epoch | DCT-17 |
| IC-18 | ReleaseTelemetry | BC-16 → BC-18 | async | ReleaseId, Outcome | DCT-18 |

### C# 14 / .NET 10 excerpts (P, not compiled)
```csharp
public readonly record struct TenantId(Guid Value);
public readonly record struct Money(long MinorUnits, string Currency)
{
    public Money Add(Money other) => Currency == other.Currency
        ? new(checked(MinorUnits + other.MinorUnits), Currency)
        : throw new InvalidOperationException("Currency mismatch");
}
public sealed record PaymentIntent(TenantId Tenant, Guid Id, int Revision,
    Money Amount, string CanonicalHash, Guid Maker);
public sealed record ApprovalProof(Guid ProofId, Guid Checker, int Revision,
    string CanonicalHash);
public sealed record PostApproved(TenantId Tenant, Guid IntentId, int Revision,
    Guid ProofId, string RequestKey, long Epoch);
public interface IPostingPort
{
    Task<PostResult> PostAsync(PostApproved command, CancellationToken ct);
}
public sealed record PostResult(Guid? JournalId, string Status);
```
Money construction still needs approved currency registry, positive payment amount and range validation. Signed ledger entries are different from payment amounts. Do not accept caller-provided actor or epoch as authoritative; derive actor from validated identity and verify current authority in SQL. ASP.NET Core endpoint authenticates, maps issuer/subject, validates request shape and calls the posting port; Microsoft.Data.SqlClient executes a scoped stored procedure with typed parameters and bounded connection pool. EF Core can implement compatible read models, but do not split the posting transaction across independently committed DbContexts.

```csharp
// ACL: provider vocabulary must not become the ledger vocabulary.
public sealed record ProviderReply(string Reference, string Code);
public enum ObligationObservation { Confirmed, Rejected, Unknown }
public static ObligationObservation Translate(ProviderReply r) => r.Code switch
{
    "CONFIRMED" => ObligationObservation.Confirmed,
    "REJECTED" => ObligationObservation.Rejected,
    _ => ObligationObservation.Unknown
};
```
Codes are invented fixtures, not a provider specification. A confirmed response is an observation, not independent reconciliation; verify authenticity, amount, currency, tenant, stable reference and expected obligation. Unknown means no blind resend.

```json
{"eventId":"fixture-001","schemaVersion":"1.0","tenantId":"synthetic-tenant","obligationId":"fixture-obligation","eventType":"SettlementRequested"}
```

```sql
-- Contract pseudocode only; NOT a runnable posting procedure.
-- Begin transaction; acquire ordered locks / equivalent serializable protocol.
-- Verify exclusive external writer authority and local epoch, freeze, current grants.
-- Verify tenant/account/currency, maker != checker, exact revision and hash.
-- Check durable idempotency; return existing effect for identical authorized replay.
-- Verify sufficient funds; insert balanced immutable journal and update balances.
-- Consume approval proof; append audit and stable outbox event atomically.
-- Commit; on error rollback; uncertain commit resolved by durable request identity.
```

### Integration and infrastructure
Deploy BFF and cohesive core on Azure Container Apps; use conditional AKS only after justified isolation/capacity evidence. SQL Server local baseline and Azure SQL Managed Instance compatibility evaluation remain separate. Azure Managed Redis holds derived projections; Service Bus transports committed obligations with scoped sender/receiver identities. Microsoft Entra ID maps workforce/customer identity separately; Key Vault provides scoped secrets/keys. Bicep owns Azure resources by default; Terraform owns only independently scoped resources. OpenTelemetry uses bounded context/operation labels, not tenant, payment or account identifiers. Protected evidence custody is separate from operational logs. No new deployment is implied by this model.

## 06 — Enterprise banking scenarios

```mermaid
stateDiagram-v2
 [*] --> Draft
 Draft --> PendingApproval
 PendingApproval --> Approved
 PendingApproval --> Rejected
 Approved --> PendingApproval: new revision invalidates proof
 Approved --> Posted: atomic SQL commit
 Posted --> [*]
```

```mermaid
stateDiagram-v2
 [*] --> Pending
 Pending --> Submitted
 Submitted --> Unknown: timeout
 Submitted --> Confirmed: verified outcome
 Submitted --> Rejected: verified outcome
 Unknown --> Confirmed: independent query
 Unknown --> Rejected: independent query
 Confirmed --> Reconciled: independent comparison
```

Payment intent and settlement obligation are separate state machines. Posting consumes the proof exactly once. Reversal is a separately authorized new balanced journal linked to the original; original entries are unchanged. If a maker edits amount after approval, the revision/hash changes and the old proof fails. If two checkers race, the SQL transaction serializes proof consumption. If the client loses the commit response, a same-key same-hash authorized retry returns the existing effect; a changed hash conflicts. If provider submission times out after the provider executed it, mark unknown, query independently, compare reference and amount, and escalate discrepancies. Reconciliation must use independent expected receipts, not only data emitted by the worker being checked. If a region fails, quarantine restore, reconcile privacy and financial receipts, establish former-writer exclusion independently, then activate a higher epoch. A copied epoch row cannot establish global fencing.

```mermaid
sequenceDiagram
 participant C as Core
 participant S as SQL authority
 participant R as Relay
 participant B as Bus
 participant W as Settlement
 participant I as Independent control
 C->>S: Post exact approved revision
 S-->>C: Commit journal audit outbox
 R->>S: Lease committed event
 R->>B: Stable EventId
 B->>W: At least once
 W->>S: Inbox and local obligation effect
 I->>S: Read journal receipts
 I->>W: Compare independent provider receipt
```

## 07 — Performance, security and operations

Inherited illustrative P13–P15: peak 1,200 rps, stress 2,000 rps, 30m eligible requests and 3m independently reconciled payments/month; 24/39 balanced warm replicas, 33/52 rollout processes. SQL stress 296/300 modeled connections; 370 needed for 20% reserve. A context boundary does not add capacity; a separate deployment adds pools and overlap. With 52 processes and one extra connection per process, 348 connections require 435 envelope at 80% utilization. Measure pool keys, hold times and tail latency. Cache-loss fallback 250 of 960 reads/s sheds 710; never use stale balance for authorization. Queue backlog 66,000 with 350/s service and 240/s arrivals drains in 600s ideal; an additional consumer sharing the same bottleneck can reduce service capacity. At 300/s drain becomes 1,100s. An extra 2 KiB event at 240/s adds 480 KiB/s ingress, before fanout, overhead and retries. These are new illustrative sensitivity calculations, not measured values.

Two sequential remote calls each with 8 ms mean add 16 ms mean under the same workload; p95 values cannot simply be summed to infer end-to-end p95. Three independent 99.95% synchronous dependencies yield 99.850075% combined availability; shared failures invalidate independence. Keep current authorization local to SQL. Inherited restore 157.4 minutes and RPO 78 seconds miss illustrative 120-minute/60-second objectives; stricter earlier objectives remain unresolved. Do not approve recovery based on context diagrams. Inherited monthly S$27,807.46768 cost is illustrative; adding a candidate consumer at S$300/month would produce S$28,107.46768, not a quote. Telemetry cardinality grows multiplicatively: adding 18 context labels to a metric with 2,000 otherwise valid combinations gives at most 36,000 combinations if all occur; use bounded labels and measured series counts. Do not attach sensitive identifiers.

Team Topologies: stream-aligned Payments owns cohesive financial core; Settlement owns provider integration; Financial Control independently reconciles; platform team offers private delivery capabilities; enabling team assists modeling and testing; complicated-subsystem team may own specialized accounting algorithms if justified. Collaboration is temporary discovery, X-as-a-service uses explicit contracts, facilitation transfers capability. Conway's Law predicts communication structure influence, not a requirement to split transactions. RACI: Payments responsible for posting, accountable business owner approves policy, Security and Financial Control consulted, Operations informed; Financial Control accountable for independent reconciliation, Audit accountable for evidence custody; no workload self-approves its own release or evidence. Roles require actual organizational approval.

## 08 — Best practices and anti-patterns

Avoid universal Customer/Payment classes, shared mutable tables across unrelated services, remote authorization oracles, generic event envelopes without semantics, event spaghetti, dual writers, shared credentials, synchronous chains without budgets, and self-certified reconciliation. Prefer explicit translation, small shared kernels, versioned contracts, immutable facts, tenant-scoped identity, positive and negative authorization tests, bounded retries, separate evidence custody and reversible migration. Keep source catalogs immutable; propose versioned overlays. Candidate reporting and notification contexts need explicit deployment, ownership and evidence review before extraction. All D01–D16 and GAP-A01–A13 remain open.

## 09 — Testing and validation

Use xUnit for value-object and state transition tests; Testcontainers with SQL Server for concurrent proof consumption, atomic rollback and tenant isolation; NetArchTest or ArchUnitNET for forbidden references; consumer-driven contract tests for schema and semantic compatibility; BenchmarkDotNet for isolated translation overhead; k6 for end-to-end load with independently reconciled effects. None of these runtime tests was executed. The Python companion checks only the logical overlay and selected negative fixtures; it does not establish actual dependencies, schema semantics, authorization or release acceptance.

| Lab | Exercise | Expected evidence (pending) |
|---|---|---|

| LAB-01 | Model Customer identity; exercise Issuer and subject mapped explicitly; never infer tenant from token alone | Positive control, negative fixture, scoped receipt, independent review |
| LAB-02 | Model Accounts; exercise Tenant and currency keys; no overdraft | Positive control, negative fixture, scoped receipt, independent review |
| LAB-03 | Model Payment initiation; exercise Same tenant/key/hash yields same intent; changed hash conflicts | Positive control, negative fixture, scoped receipt, independent review |
| LAB-04 | Model Approval; exercise Distinct maker/checker; proof single-use and revision bound | Positive control, negative fixture, scoped receipt, independent review |
| LAB-05 | Model Posting and ledger; exercise Balanced per currency; append-only correction; atomic audit/outbox | Positive control, negative fixture, scoped receipt, independent review |
| LAB-06 | Model Balance projection; exercise Never authorize funds from cache | Positive control, negative fixture, scoped receipt, independent review |
| LAB-07 | Model Integration relay; exercise Stable EventId; compare-and-set lease | Positive control, negative fixture, scoped receipt, independent review |
| LAB-08 | Model Transport; exercise At least once; no financial authority | Positive control, negative fixture, scoped receipt, independent review |
| LAB-09 | Model Settlement; exercise Ambiguity remains pending; no blind resend | Positive control, negative fixture, scoped receipt, independent review |
| LAB-10 | Model Reconciliation; exercise No self-certified settlement or ledger mutation | Positive control, negative fixture, scoped receipt, independent review |
| LAB-11 | Model Audit custody; exercise Workload cannot delete or approve evidence | Positive control, negative fixture, scoped receipt, independent review |
| LAB-12 | Model Fraud and risk; exercise No stale risk decision grants posting | Positive control, negative fixture, scoped receipt, independent review |
| LAB-13 | Model Notifications; exercise No payment status authority | Positive control, negative fixture, scoped receipt, independent review |
| LAB-14 | Model Reporting; exercise Explicit watermark; never source of funds | Positive control, negative fixture, scoped receipt, independent review |
| LAB-15 | Model Privacy lifecycle; exercise Restore quarantined until applicable receipts reconcile | Positive control, negative fixture, scoped receipt, independent review |
| LAB-16 | Model Operational governance; exercise Independent approval bound to scope and digest | Positive control, negative fixture, scoped receipt, independent review |
| LAB-17 | Model Regional recovery; exercise Former writer excluded before promotion | Positive control, negative fixture, scoped receipt, independent review |
| LAB-18 | Model Observability; exercise Missing signal unknown; no promotion from telemetry | Positive control, negative fixture, scoped receipt, independent review |

### Actual local execution (E)

`python /mnt/data/validate-domain-context.py`

```text
Baseline: structural checks passed
duplicate ['duplicate identifier']
owner ['missing owner']
relationship ['invalid relationship', 'missing or mismatched contract']
contract ['missing or mismatched contract']
allocation ['unallocated requirement']
authority ['forbidden authority']
dependency ['missing or mismatched contract', 'prohibited dependency']
required-field removal rejected
No runtime or release assurance established.
```

Compatibility fixture detects removal/type change of required fields and conservatively rejects additions to required fields; optional fields, semantic compatibility, schema evolution and runtime behavior need separate tests. Relationship graph checks endpoints and one explicit prohibited edge, not all possible dependency policies.

## 10 — Production readiness checklist

- [ ] Business experts validate capability map and terminology.
- [ ] Context owners and independent control roles approved.
- [ ] All primary and secondary requirement allocations reviewed for semantic completeness.
- [ ] Contract schemas, compatibility and negative tests executed.
- [ ] Current grants, tenant keys, maker-checker and journal invariants proven under concurrency.
- [ ] Durable idempotency and outbox/inbox crash tests executed.
- [ ] Provider ambiguity and independent reconciliation demonstrated.
- [ ] Private connectivity and least privilege verified with positive controls.
- [ ] Exclusive regional writer fence and recovery objectives verified.
- [ ] Privacy receipts, key recovery and evidence custody verified.
- [ ] Capacity, cost and telemetry models replaced by measured evidence.
- [ ] All inherited mandatory debt resolved or independently governed without weakening invariants.
- [ ] Artifact, baseline, scope and independent approval bound before release.

## 11 — Architecture Decision Record — ADR-ARCH-004

Status: proposed. Context: Guide 03 selects a cohesive financial core with independently scoped supporting workloads; Guide 02 supplies the canonical requirements baseline. Decision: use explicit strategic bounded contexts and versioned published contracts while preserving one atomic SQL financial authority. Contexts may co-locate; independent deployment is a separate evidence-gated decision. Alternatives: universal enterprise model (rejected for semantic coupling), one service per context (rejected as default due to distributed transaction and operational risk), unstructured shared modules (rejected for unclear ownership). Consequences: explicit translations, context-specific vocabulary, shared transaction contract, independent reconciliation, contract lifecycle and ownership overhead. Review triggers: measured deployment bottleneck, new regulatory scope, changed financial invariant, provider contract change, ownership change or incompatible schema. No prior ADR superseded; no approval claimed.

## 12 — Official references and further reading

Reference pointers (not newly retrieved or exhaustively verified):

- Eric Evans, Domain-Driven Design reference: https://www.domainlanguage.com/ddd/reference/
- Microsoft domain analysis: https://learn.microsoft.com/azure/architecture/microservices/model/domain-analysis
- Microsoft tactical DDD: https://learn.microsoft.com/azure/architecture/microservices/model/tactical-ddd
- Azure anti-corruption layer: https://learn.microsoft.com/azure/architecture/patterns/anti-corruption-layer
- Azure saga: https://learn.microsoft.com/azure/architecture/patterns/saga
- Team Topologies: https://teamtopologies.com/
- EventStorming: https://www.eventstorming.com/
- EF Core transactions: https://learn.microsoft.com/ef/core/saving/transactions
- Azure Service Bus: https://learn.microsoft.com/azure/service-bus-messaging/
- SQL Server documentation: https://learn.microsoft.com/sql/
- OpenTelemetry: https://opentelemetry.io/docs/
- JSON Schema: https://json-schema.org/
- Pact: https://docs.pact.io/
- Testcontainers: https://dotnet.testcontainers.org/
- xUnit: https://xunit.net/
- k6: https://grafana.com/docs/k6/
- BenchmarkDotNet: https://benchmarkdotnet.org/

### Next guide — 07.05 Architecture Decision Records

Create `architecture-decision-records-decision-guide.md` with ADR-ARCH-005. Cover decision lifecycle, context, alternatives, constraints, rationale, consequences, supersession, review triggers, decision ownership, MADR, decision logs, evidence binding, architecture governance and ADR-as-code. Inspect actual Guides 01–04, canonical requirements, decomposition and context catalogs and Phase 04/05 integration reviews. Preserve original IDs and open debt; build a machine-readable decision register and validate references, supersession cycles, stale approvals and evidence. No knowledge assessment.
