# Guide 07.03 — Architecture Styles & System Decomposition
Phase 07 — Software Architecture & Governance Handbook | ADR-ARCH-003 | 25 December 2026

**Status: proposed architecture, not production acceptance.** Roadmap practical evidence: evaluate competing decompositions. V-DOC = observed source; V-REF = independently retrieved documentation (none newly retrieved here); P = proposed; I = illustrative model; S = static check; E = actually executed test (scope stated); U = unknown; A = independent approval (none). No knowledge assessment.

## 01 — Core principles and mental models

Architecture style is a family of systems constrained by permitted elements, relationships and interactions. A pattern is a reusable solution to a recurring problem in context; a tactic is a design decision intended to influence a quality response. A constraint limits feasible choices; a characteristic describes a property such as deployability. Choosing a style does not establish its quality. A monolith can be modular or tangled; a microservice can be tightly coupled to other services. Architecture is the set of consequential structures, not a folder naming convention.

### Source baseline (V-DOC)
Targeted inspection of actual source files, including roadmap sequence, ADR sections, scenario/control/debt tables, capacity reconciliation and machine-readable requirements. Fingerprints identify exact bytes, not correctness. Phase 06 acceptance remains unknown.

| Source | Bytes | SHA-256 |
|---|---:|---|

| architecture-fundamentals-quality-attributes-decision-guide.md | 90851 | `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58` |

| requirements-architecture-traceability-decision-guide.md | 151083 | `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7` |

| requirements-traceability-catalog.json | 181632 | `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3` |

| review-inputs/enterprise-engineering-master-roadmap.md | 42980 | `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446` |

| phase-04-security-engineering-integration-review.md | 93872 | `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7` |

| phase-05-cloud-infrastructure-engineering-integration-review.md | 84555 | `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12` |

ADR-ARCH-001 prefers a cohesive modular payment core with independently scoped BFF, relay, settlement and reconciliation; ADR-ARCH-002 requires canonical versioned requirements and evidence-bound acceptance. This guide refines, not supersedes, them. The original 90 requirements remain unchanged. Source catalog contains repeated ADR references in some arrays (e.g. BR-01); treat graph edges as sets in generated views, propose normalization through change control rather than silently rewriting the baseline.

### Decomposition axes
| Axis | Question | Boundary / evidence |
|---|---|---|
| Functional | What steps perform a use case? | Intake, approve, post; sequence tests |
| Domain | Which language and invariants belong together? | Payment intent and journal; domain model |
| Business capability | What outcome does the business own? | Payments vs reconciliation; capability owner |
| Technical | What technical responsibility varies? | HTTP adapter, SQL adapter; dependency graph |
| Data | Who may change authoritative facts? | SQL journal procedure; denied DML |
| Deployment | What can be released independently? | Immutable image and release contract |
| Runtime | What communicates or shares resources? | Process, thread, pool, queue; trace |
| Organizational | Who changes and operates it? | Accountable team, on-call, budget |
| Trust | Where is identity re-established? | Issuer, workload, tenant, SQL grant |
| Consistency | Which effects must be atomic? | Journal, audit, idempotency, outbox |
| Failure isolation | What can fail without harming others? | Bulkhead, quota, separate worker; fault drill |

A component is a unit of responsibility; a module is an encapsulated code boundary; a service exposes a contract across a runtime boundary; a deployment unit is an independently promoted artifact. They need not map one-to-one. A bounded context is a semantic boundary, not necessarily a service. An aggregate protects invariants through its root; financial constraints spanning accounts may require a larger SQL transaction than one object aggregate. Do not use an aggregate rule to justify eventual debit/credit consistency. A transaction boundary defines atomic commit; a consistency boundary defines which facts must agree and when. A trust boundary requires explicit authorization even within a private network. Ownership includes operational and data stewardship, not merely repository access.

```mermaid
flowchart TD
 B[Business capabilities] --> D[Domain contexts]
 D --> M[Modules and contracts]
 M --> U[Deployment units]
 U --> R[Runtime and failure domains]
 D --> T[Invariants and transactions]
 T --> S[SQL financial authority]
 O[Team ownership] --> M
 O --> U
```

### Coupling and cohesion
Cohesion means responsibilities change for related reasons. Coupling measures dependence, not simply number of calls. Information hiding exposes stable behavior while concealing representation. Encapsulation prevents unauthorized manipulation of state. Dependency inversion makes policy depend on abstractions owned by policy, not on SQL/HTTP implementation. Interface segregation avoids clients depending on irrelevant operations. A module may be cohesive yet have high incoming dependencies; stability is a consequence of who depends on it, not an instruction never to change it.

| Coupling | Example | Mitigation / residual risk |
|---|---|---|
| Static | Project references infrastructure | Port and composition root; verify build graph |
| Dynamic | HTTP dependency required at runtime | Deadline, fallback where safe; trace critical path |
| Temporal | Both services must be online | Durable asynchronous obligation; eventual status |
| Spatial | Hardcoded host address | Discovery and private DNS; shared DNS failure |
| Semantic | Both interpret payment state differently | Versioned state machine and contract examples |
| Shared data | Multiple services mutate same tables | Single procedure authority, read projections |
| Change | One feature changes five repos | Co-locate invariant, measure co-change |
| Connascence | Two parties must agree on a property | Explicit types, units, schema, tests |

Connascence of name/type/meaning/position/algorithm is often static; execution order, timing, values and identity are dynamic. Prefer weaker forms across distant boundaries, but measure actual change and correctness. For example integer amount without currency and scale is connascence of meaning; a shared DTO cannot solve it. An implicit approval-before-post ordering is dangerous unless enforced by SQL state transition. Change amplification = affected independently owned units per business change; measure over a representative period, distinguish legitimate coordinated regulatory changes from accidental coupling.

Afferent coupling Ca = distinct incoming package dependencies; efferent Ce = outgoing. Instability I = Ce/(Ca+Ce); abstractness A = abstract types/total types; normalized distance D = |A+I−1|. Undefined for zero denominator, not zero by convention. These are structural indicators, not quality scores. A stable concrete financial domain can be intentionally concrete; avoid inventing abstractions merely to improve D. Strongly connected components reveal cycles; a cycle in project references is different from a cyclic asynchronous business workflow. Model workflow termination separately.

### Decomposition heuristics
Start with capability outcomes and domain language; identify invariant and authority, then transaction, trust, ownership and failure boundaries. Group behavior that changes together. Keep remote boundaries coarse-grained; avoid splitting a single business command into synchronous getter/setter calls. Extract when a measured bottleneck or independently owned change warrants it. Conway's Law predicts communication structures influence design; inverse Conway maneuver aligns team boundaries to desired architecture. Team Topologies: stream-aligned teams own outcomes, platform teams provide self-service, enabling teams coach, complicated-subsystem teams own specialized complexity. Collaboration is temporary for discovery; X-as-a-service needs a stable contract; facilitation transfers capability. Independent deployment requires backward-compatible contracts and no lockstep database migration, not just separate containers.

## 02 — Architecture and internal mechanisms

### Styles by abstraction level
| Style | Mechanism | Benefits | Costs and selection criteria |
|---|---|---|---|
| Monolith | One deployable process/artifact (replicable) | Local calls and simple release | Shared failure and rollout; choose for cohesive invariants |
| Layered | Presentation/application/domain/data responsibilities | Familiar dependency organization | Horizontal changes cross layers; enforce direction |
| N-tier | Physical tiers separated by network | Independent infrastructure scaling | Network failure; layers need not be tiers |
| Modular monolith | Encapsulated capability modules in one deployable | Local atomicity and clear ownership | Boundary erosion without enforcement |
| Clean | Policy inside, details outside | Testable use cases | Excess ports if no real volatility |
| Onion | Domain center, dependencies inward | Domain isolation | Mapping and composition overhead |
| Hexagonal | Inbound/outbound ports and adapters | Replace transport/storage | Port contracts must express semantics |
| Vertical slice | Group code by use case | Localized feature changes | Duplication or inconsistent shared invariants |
| Microkernel | Stable core and extension interface | Controlled variability | Plugin trust, versioning and resource isolation |
| Plugin | Dynamically or statically loaded extension | Optional features | In-process plugin is not a sandbox |
| SOA | Contracted enterprise services | Integration across domains | Governance/broker complexity |
| Microservices | Independently deployable capability services | Independent scaling and release | Distributed consistency, on-call and contract cost |
| Event-driven | Producers publish facts, consumers react | Temporal decoupling | Duplicate, ordering, lag and schema evolution |
| Event notification | Minimal event signals change | Small payload | Consumer callback creates dependency |
| Event-carried state transfer | Event contains needed projection fields | Fewer callbacks | Staleness, privacy and versioning |
| Event sourcing | Authoritative state reconstructed from event history | Temporal history | Replay, schema evolution, snapshots; not synonymous with audit |
| CQRS | Separate command/query models | Read optimization | Projection lag; can use one DB |
| Pipes and filters | Staged transformations | Composable processing | Backpressure and intermediate state |
| Broker | Mediated message routing | Decoupled addressing | Broker availability and delivery semantics |
| Space-based | Distributed in-memory processing/partitioning | High parallel throughput | Persistence/consistency risk; not ledger authority |
| Serverless | Managed invocation and scaling | Less host operation | Cold starts, limits, idempotency, cost variability |
| Cell-based | Independent bounded workload cells | Blast-radius containment | Routing, duplication, cross-cell invariants |
| Distributed system | Networked components with partial failure | Geographic and workload separation | No global clock/atomicity by default |

These are not one mutually exclusive taxonomy. Deployment choices (monolith/services/cells), internal dependency patterns (clean/onion/hexagonal), use-case organization (vertical slice), interaction (broker/event-driven), state model (event sourcing/CQRS) and hosting (serverless) can be composed. Event sourcing is not required for transactional outbox; SQL journal remains authoritative. A cell may host a modular monolith. A shared financial account cannot be assigned to two independently writable cells without a different approved consistency model.

```mermaid
flowchart LR
 HTTP[HTTP adapter] --> PORT[Inbound port]
 PORT --> USE[Use case]
 USE --> DOM[Domain rules]
 USE --> OUT[Outbound port]
 SQL[SQL adapter] -. implements .-> OUT
 ROOT[Composition root] --> SQL
 ROOT --> HTTP
```

### Runtime semantics and architectural quantum
An architectural quantum is a cohesive independently deployable unit with the dependencies required for its behavior. Count runtime dependencies as well as artifacts: separate intake and posting images that require synchronous availability of the same SQL and coordinated schema may form a coupled operational quantum. Independent scaling is constrained by the shared bottleneck. Measure actual deployment coordination, data coupling, critical path and failure domain. Do not claim that each container is a quantum.

```mermaid
flowchart LR
 BFF --> CORE[Payment core]
 CORE --> SQL[(SQL authority)]
 RELAY[Outbox relay] --> SQL
 RELAY --> BUS[Service Bus]
 BUS --> WORK[Settlement worker]
 WORK --> PROVIDER[External provider]
 WORK --> SQL
 REC[Independent reconciler] --> SQL
 REC --> PROVIDER
 REC --> EVID[Protected evidence]
 CORE -. derived reads .-> REDIS[Redis]
```

SQL owns payment intent, current grants, journal, idempotency, audit and outbox. Relay leases and publishes stable EventId; duplicate publish is expected after crash. Consumer inbox and local effect commit together; external provider effect cannot be made atomic by SQL transaction or broker transaction. Persist obligation and stable provider reference before sending; on ambiguous timeout retain pending state and query/reconcile independently. Never retry with a new reference just to obtain success. Reconciliation cannot post; correction is a separately authorized reversal or adjustment. Cache is derived and cannot authorize. Regional epoch checks are transaction-local stale-client guards, not global writer exclusion; establish exclusive authority outside copied SQL state before promotion. Private network is not authentication. Each workload has its own identity and narrowly scoped permission.

### Transaction and consistency boundaries
```mermaid
sequenceDiagram
 participant C as Core
 participant S as SQL authority
 participant R as Relay
 participant B as Bus
 participant W as Worker
 C->>S: Execute posting with actor, revision, hash, epoch
 Note over S: Current grants + maker/checker + balance + journal + audit + outbox in one transaction
 S-->>C: Committed receipt or rejection
 R->>S: Lease committed outbox row
 R->>B: Publish stable EventId
 B->>W: At least once delivery
 W->>S: Inbox + local obligation transition
 Note over W,S: External settlement is separate and may be ambiguous
```

A saga coordinates local transactions with compensations; compensation is a new business effect, not rollback of history. Two-phase commit requires participating resource managers and coordinator, adds blocking and recovery dependencies, and cannot be assumed supported by arbitrary cloud services or external provider. For this workload prefer one SQL transaction for financial effects and durable asynchronous integration for obligations. Preserve immutable journal entries; reversals reference original journal and obey current authorization. Use integer minor units with explicit currency and overflow checks. No cross-tenant joins without composite tenant keys and authorization.

### Inherited source identifiers (V-DOC; all evidence pending)

The following source rows are retained verbatim; original priorities and identifiers are not reinterpreted.

| Threat | Concern | Control | Guide | Test | Evidence | Owner |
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

| Debt | Source | Gap | Priority | Owner | Closure |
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

| Priority | Cloud gap | Closure | Owner |
|---|---|---|---|

| P0 | GAP-A01: Writer fencing and settlement | partition drill excludes former writer; no unexplained effects | Recovery |

| P0 | GAP-A02: Transaction-local authorization | real issuer, revoked grant, tenant and approval tests | Payments |

| P0 | GAP-A03: Release assurance | implemented target lock, approval and signature verification | Platform |

| P0 | GAP-A04: Recovery objectives | BIA signed; measured RTO/RPO and privacy restore | Business/DBA |

| P0 | GAP-A05: SQL capacity | stress 370 safe envelope or approved bounded admission; measured | DBA |

| P0 | GAP-A06: Zone loss | 24/39 balanced capacity and 33/52 overlap measured | Compute |

| P0 | GAP-A07: Cache and queue | 250/s fallback and unique obligation recovery | Payments |

| P0 | GAP-A08: Common-mode and evidence | independent dependency failure drills; no missing audit | SRE |

| P1 | GAP-A09: Telemetry scope | measured series and billed bytes with coverage | SRE/Finance |

| P1 | GAP-A10: IPAM staging | approved nonprod route and address inventory | Network |

| P1 | GAP-A11: Canonical repo | compile and integration tests pinned artifacts | Engineering |

| P1 | GAP-A12: Cost | sixteen buckets reconciled and owner approved | Finance |

| P2 | GAP-A13: Documentation | anchor and semantic clone review | Docs |

| ADR | Source decision | Status |
|---|---|---|

| ADR-CLOUD-001 | Managed-service-first Azure; ACA candidate; MI/VM compatibility | Proposed; execution pending |

| ADR-CLOUD-002 | Governed subscriptions and separate routing domains | Proposed; execution pending |

| ADR-CLOUD-003 | Bicep primary; independently owned Terraform | Proposed; execution pending |

| ADR-CLOUD-004 | Private DNS/routes and explicit denial | Proposed; execution pending |

| ADR-CLOUD-005 | Separate scoped identities and grants | Proposed; execution pending |

| ADR-CLOUD-006 | Measured compute placement and dependency budgets | Proposed; execution pending |

| ADR-CLOUD-007 | Digest-bound reproducible artifacts | Proposed; execution pending |

| ADR-CLOUD-008 | Declarative Kubernetes laboratory, not cloud proof | Proposed; execution pending |

| ADR-CLOUD-009 | Conditional private production AKS | Proposed; execution pending |

| ADR-CLOUD-010 | SQL authority, Redis derived, Bus durable, evidence protected | Proposed; execution pending |

| ADR-CLOUD-011 | Active-passive fenced recovery | Proposed; execution pending |

| ADR-CLOUD-012 | Regional bounded observability and independent evidence | Proposed; execution pending |

| ADR-CLOUD-013 | Exclusive P13 cost/capacity model | Proposed; execution pending |

| ADR-CLOUD-014 | Reviewed change artifacts, locks and independent approval | Proposed; execution pending |

| ADR-CLOUD-015 | Integrated reference architecture with explicit unresolved gates | Proposed; execution pending |

| Fitness function | QA | Contract | Cadence/evidence |
|---|---|---|---|

| FF01 | QA-15 | Project dependency DAG and forbidden references | Every PR / graph |

| FF02 | QA-16 | Backward contract compatibility | Every contract change / version matrix |

| FF03 | QA-09–13 | SQL race, authorization and invariant tests | Every release / independent expected manifest |

| FF04 | QA-14 | Former writer exclusion and stale epoch rejection | Recovery drill / external fence evidence |

| FF05 | QA-03 | Pool envelope with surge and termination | Every sizing change / measured safe capacity |

| FF06 | QA-04,06 | Cache loss and unique backlog drain | Dependency change / fault report |

| FF07 | QA-18,30 | Digest, scope, expiry, independent approval and lock | Every promotion / signed receipt |

| FF08 | QA-20,28 | Sensitive field and label policy | Every telemetry change / sink report |

| FF09 | QA-22 | Exclusive cost buckets and invoice bridge | Monthly / finance review |

| FF10 | QA-27 | Allowed and denied network and identity paths | Every network/grant change / probes |

| FF11 | QA-07,08,24 | Timed recovery and privacy replay | Approved drill / independent reconciliation |

| FF12 | QA-19,21 | Telemetry gap and evidence custody | Release and incident drill / receipt inventory |

## 03 — Capability comparison matrices

### Candidate decompositions (P)
| Candidate | Deployment and authority | Mandatory design screen | Main risk |
|---|---|---|---|
| A | Traditional layered monolith, all duties in one runtime | Reject as specified: independent reconciliation/custody collapse; could redesign | Broad privilege and change scope |
| B | Cohesive modular monolith, clean/hexagonal core | Conditional: separate independent duties required; B alone not sufficient | Shared release and failure domain |
| C | Modular core plus separate BFF, relay, settlement, reconciliation and custody | Eligible for design comparison; no executed gates | SQL common bottleneck, multiple workload contracts |
| D | Distributed intake, authorization orchestration and posting; one SQL authority; separate support | Eligible only if posting rechecks current grants and all effects atomic | Synchronous latency and trust, extra pools |
| E | Independently writable distributed financial services for same accounts | Reject: no single authority or exclusive writer guarantee | Split brain and non-atomic financial effects |

B may be evaluated as a core design but cannot be selected as full system until independent duties are added (then effectively C). A/E not ranked. Scores below are illustrative engineering judgments, not evidence. Hard gates cannot be traded for a higher score.

| Criterion | Weight | B (conditional) | C | D | Rationale |
|---|---:|---:|---:|---:|---|

| Financial correctness | 15 | 5 | 5 | 4 | Local transaction; D must recheck across network |

| Security | 12 | 3 | 5 | 3 | C scoped identities; D more trust boundaries |

| Performance | 10 | 5 | 4 | 3 | Local calls vs remote hops |

| Availability | 8 | 3 | 4 | 3 | Support isolation; shared SQL remains |

| Modifiability | 8 | 4 | 4 | 4 | Domain boundaries matter more than process |

| Deployment independence | 7 | 2 | 4 | 5 | D independently released if contracts hold |

| Scalability | 7 | 3 | 4 | 5 | D fine-grained scaling but SQL bound |

| Operational simplicity | 8 | 5 | 4 | 2 | More endpoints, identities, on-call |

| Failure isolation | 6 | 2 | 4 | 4 | C separates worker faults |

| Organizational ownership | 5 | 3 | 4 | 4 | C aligns current assumed team shape |

| Infrastructure cost | 5 | 5 | 4 | 2 | D duplicated minimum capacity |

| Migration risk | 5 | 4 | 4 | 2 | D more transitions |

| Independent evidence | 4 | 2 | 5 | 4 | C custody separated |

Weighted scores B=3.72, C=4.31, D=3.48. C preferred among eligible designs. Weights sum 100. Scores on 1–5 ordinal scale are discussion aids; no claim of cardinal utility.

### Sensitivity and extraction economics
Vary deployment independence and scalability weights together while holding others constant and renormalizing. D gains one point per unit weight on each relative to C. Determine break-even from weighted difference, not a visual impression. Reassess scores with measured evidence; changing team shape may change both weights and scores. Even if D wins, mandatory gates still apply.

| Boundary | C authority | D authority | Prohibited |
|---|---|---|---|
| Payment command | Core procedure | Posting procedure | Intake direct journal writes |
| Authorization | Current SQL grants | Current SQL grants at commit | Remote allow response treated as permanent proof |
| Read view | Derived Redis/SQL | Derived Redis/SQL | Cache grants or balances as authority |
| Integration | SQL outbox, Bus transport | Same | Broker as journal |
| Settlement | Provider receipt + SQL obligation | Same | Blind retry after uncertain outcome |
| Evidence | Independent custodian | Same | Runtime approving/deleting own evidence |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify capability and invariant] --> B{Atomic financial effect?}
 B -->|Yes| C[Keep one SQL authority and transaction]
 B -->|No| D[Consider separate workload]
 C --> E{Measured independent scaling or change need?}
 D --> E
 E -->|No| F[Keep module or existing workload]
 E -->|Yes| G{Contract, owner, capacity and fault evidence?}
 G -->|No| H[Prototype and measure]
 G -->|Yes| I{All mandatory gates satisfied?}
 I -->|No| H
 I -->|Yes| J[Reviewed incremental extraction]
```

Proposed extraction thresholds (not approved): observe at least 8 weeks of representative changes; >30% of core releases attributable solely to candidate module, or >2x independently varying resource demand with demonstrable savings; at least 90% of candidate changes require no coordinated schema/API release; named owner/on-call and independent budget; p95 and p99 within approved budgets at peak/stress, failure and rollout; no forbidden references, compatible N/N−1 contracts; zero financial/security invariant violations in approved negative suite; positive risk-adjusted business case. Thresholds are hypotheses, not automatic triggers. A security boundary may require extraction regardless of economics. If evidence is missing, keep proposed C and run isolated experiments.

### Migration sequencing
Strangler fig routes a selected capability through a stable facade to new implementation; branch by abstraction introduces a port and switches adapter behind it. Expand-contract: add compatible schema, deploy tolerant readers/writers, backfill with deterministic checkpoints, verify independently, then retire old fields only after rollback window and consumers confirmed. Parallel run compares outputs without duplicate side effects; shadow traffic must be synthetic or approved redacted read-only, no external settlement or ledger mutation. Reversible routing changes do not reverse financial transactions. A migration that changes authority needs independent fencing and reconciliation, not a feature flag alone.

## 05 — Practical implementation examples and integrated laboratories

### Proposed repository and ownership
```text
bank/
  src/Payment.Domain/                 # invariants, value objects
  src/Payment.Application/            # use cases and owned ports
  src/Payment.Sql/                    # procedure adapter, EF read models
  src/Payment.Api/                    # composition root
  src/Bank.Bff/                       # session, CSRF, API client
  src/Bank.Relay/                     # outbox lease/publish
  src/Bank.Settlement/                # provider obligation state machine
  src/Bank.Reconciliation/            # independent read-only comparison
  contracts/                          # OpenAPI, event schemas, provider semantics
  db/                                 # versioned procedures, grants, migration
  infra/bicep/                        # platform/application roots
  labs/terraform/                     # separate RG/state/identity
  tests/Architecture/                 # project graph and compiled assembly checks
  tests/Integration/                  # xUnit + Testcontainers SQL
  tests/Contracts/                    # mixed-version fixtures
  tests/Performance/                  # k6, BenchmarkDotNet
  assurance/                          # independent manifest contracts
```

C# 14/.NET 10 target `net10.0`; pin SDK, NuGet lock, base image digest and SQL engine version in real repo. No actual package versions verified here. SQL Server local compatibility baseline and Azure SQL MI candidate; SQL VM fallback after compatibility evidence. ACA preferred; conditional AKS only justified. Bicep primary; Terraform independent sandbox only. Entra workload identities, Key Vault, private DNS, ACR digest, Azure Monitor/OpenTelemetry. GitHub Actions or Azure DevOps with independent approval and target lock. No production secret in repo.

### Modular core excerpts (P, not compiled)
```csharp
namespace Payment.Domain;
public readonly record struct Money(long Minor, string Currency);
public sealed record PostCommand(Guid TenantId, Guid IntentId, Guid ActorId,
    long Revision, long Epoch, string RequestHash, string IdempotencyKey);
public sealed record PostReceipt(Guid JournalId, string Status);
public interface IPostingPort
{
    Task<PostReceipt> PostAsync(PostCommand command, CancellationToken ct);
}
```

ActorId and TenantId are resolved from validated issuer/subject and authorized resource context, never trusted from client DTO. Domain command is internal. Hash canonicalization must bind tenant, operation, intent, revision and semantic payload; define exact canonical bytes and version. Approval proof is revision-bound, single-use and current. A port cannot enforce authorization by itself.

```csharp
namespace Payment.Application;
using Payment.Domain;
public sealed class PostingUseCase(IPostingPort port)
{
    public Task<PostReceipt> ExecuteAsync(PostCommand command, CancellationToken ct)
        => port.PostAsync(command, ct);
}
```

```csharp
// Payment.Sql: excerpt, procedure contract must be implemented and tested.
using Microsoft.Data.SqlClient;
using System.Data;
using Payment.Domain;
public sealed class SqlPostingPort(string connectionString) : IPostingPort
{
    public async Task<PostReceipt> PostAsync(PostCommand c, CancellationToken ct)
    {
        await using var cn = new SqlConnection(connectionString);
        await cn.OpenAsync(ct);
        await using var cmd = new SqlCommand("pay.PostApprovedIntent", cn)
            { CommandType = CommandType.StoredProcedure, CommandTimeout = 5 };
        cmd.Parameters.Add("@TenantId", SqlDbType.UniqueIdentifier).Value = c.TenantId;
        cmd.Parameters.Add("@IntentId", SqlDbType.UniqueIdentifier).Value = c.IntentId;
        cmd.Parameters.Add("@ActorId", SqlDbType.UniqueIdentifier).Value = c.ActorId;
        cmd.Parameters.Add("@Revision", SqlDbType.BigInt).Value = c.Revision;
        cmd.Parameters.Add("@Epoch", SqlDbType.BigInt).Value = c.Epoch;
        cmd.Parameters.Add("@RequestHash", SqlDbType.VarChar, 64).Value = c.RequestHash;
        cmd.Parameters.Add("@IdempotencyKey", SqlDbType.NVarChar, 128).Value = c.IdempotencyKey;
        await using var reader = await cmd.ExecuteReaderAsync(ct);
        if (!await reader.ReadAsync(ct)) throw new InvalidOperationException("Missing receipt");
        return new(reader.GetGuid(0), reader.GetString(1));
    }
}
```

Use managed identity through supported SqlClient authentication, private endpoint/native MI path and validated TLS. A timeout or cancellation after dispatch is an unknown outcome, not a rollback guarantee. Client queries durable receipt or retries same key/hash under current authorization; no blind new key. EF Core read models use no tracking, tenant filters plus explicit resource authorization; filters alone are not a security boundary. Do not enable generic retry around non-idempotent external effects.

### SQL transaction contract (pseudocode, deliberately not deployable)
```text
BEGIN TRANSACTION with XACT_ABORT ON and approved locking strategy
  serialize against freeze/epoch transition and concurrent intent/key
  verify current actor grant, tenant, revision, distinct maker/checker, proof
  if existing idempotency key: require same hash and authorized receipt access
  verify balance, currency, amount and state transition
  insert immutable balanced journal and entries; update authorized balance
  consume proof; insert durable receipt, mandatory audit and outbox EventId
COMMIT
on error: rollback; no external call inside transaction
```

SQL procedure-only grants; direct DML denied. Design lock order and unique constraints for tenant+intent and tenant+operation+key. Prove revocation race semantics: either posting linearizes before revocation or sees revoked grant; no stale precheck. Test deadlocks, retries, rollback and overflow. This contract does not implement the full procedure or global fence.

### Distributed alternative D: contract, not remote authorization oracle
```csharp
// Intake client excerpt: propagate stable key; no automatic blind retries.
using System.Net.Http.Json;
public sealed record IntakeRequest(Guid IntentId, long Revision);
public sealed class PostingClient(HttpClient http)
{
    public async Task<HttpResponseMessage> SubmitAsync(IntakeRequest body,
        string idempotencyKey, CancellationToken ct)
    {
        using var request = new HttpRequestMessage(HttpMethod.Post, "v1/posting");
        request.Headers.Add("Idempotency-Key", idempotencyKey);
        request.Content = JsonContent.Create(body);
        return await http.SendAsync(request, ct);
    }
}
```

Caller disposes response. Configure typed HttpClient with bounded connections, deadline, no redirects, validated service audience and scoped token. Actor delegation must be verified and mapped to current SQL grant at posting; workload identity alone is not customer authority. Authorization orchestration may preflight UX, but posting rechecks. Contract returns committed receipt, rejected or unknown/pending; HTTP 202 does not mean posted. Define versioned error semantics and polling authorization. Never pass raw bearer token to logs or Bus.

### Integration event and independent reconciliation contracts
```json
{"schemaVersion":1,"eventType":"PaymentPosted","eventId":"00000000-0000-4000-8000-000000000001","tenantId":"synthetic-tenant","journalId":"00000000-0000-4000-8000-000000000002","occurredAt":"2026-12-25T00:00:00Z","currency":"SGD","amountMinor":1000}
```

Illustrative synthetic event, not full schema. Minimize payload; tenant identifier and amount require classification. Domain events internal to use case may be synchronous; integration event becomes externally visible only after commit. Relay uses lease compare-and-set with expiry and stable EventId, then sends and records outcome; crash after send creates duplicate. Azure.Messaging.ServiceBus peek-lock consumer commits inbox plus local effect before completion; lock expiry and redelivery are expected. Use separate sender/receiver identities. Provider obligation uses stable reference and independent expected manifest. Reconciler reads journal, obligation and provider receipts with read-only scoped identity; independent custodian verifies completeness, signs manifest and protects storage. No reconciliation worker ledger DML. Redis via StackExchange.Redis is derived, versioned and bounded; token renewal and outage admission measured. Key Vault access separate from grant operator.

### Architecture tests (excerpts)
```csharp
using NetArchTest.Rules;
using Xunit;
public sealed class BoundaryTests
{
    [Fact]
    public void Domain_does_not_depend_on_adapters()
    {
        var result = Types.InAssembly(typeof(Payment.Domain.Money).Assembly)
            .ShouldNot().HaveDependencyOnAny("Payment.Sql", "Payment.Api",
                "Microsoft.EntityFrameworkCore", "Microsoft.Data.SqlClient")
            .GetResult();
        Assert.True(result.IsSuccessful);
    }
}
```

Verify actual library API/version before compiling. Assembly tests cannot see all reflection, dynamic SQL or runtime network calls; complement with project graph, SQL permission tests and runtime probes. Testcontainers SQL local image must be digest-pinned and licensed; run actual MI compatibility tests separately. Contract tests run old/new producer and consumer matrix, reject missing required fields, incompatible enum semantics and amount-unit changes. BenchmarkDotNet measures local mapping overhead, not distributed p95. k6 open-loop constant-arrival-rate reports offered, admitted, rejected, dropped iterations, latency and independent receipts; never target real banking endpoints.

### Proposed decomposition catalog (P)

Dependencies below are required logical access relationships, not a full runtime call graph. Platform provisioning edges are separate.

| ID | Component | Capability | Owner | Interface | Data authority | Trust | Transaction | Dependencies | Deployment |
|---|---|---|---|---|---|---|---|---|---|

| CMP-01 | BFF | Customer interaction | Channel team | HTTPS API | No financial writes | Customer/workload boundary | None | CMP-02 | BFF |

| CMP-02 | Core | Payment intake, approval, posting | Payments | Posting port | Procedure execution | Workload/SQL | Atomic SQL posting | CMP-03,CMP-04 | Core |

| CMP-03 | SQL | Financial authority | DBA/Payments | Versioned procedures | Authoritative journal/grants/outbox | SQL principal | Atomic journal/audit/outbox |  | SQL MI or VM |

| CMP-04 | Redis | Derived reads | Payments | Cache projection | Derived only | Private cache identity | None |  | Managed Redis |

| CMP-05 | Relay | Publish committed obligations | Integration | Outbox lease, Bus send | Outbox lease only | Sender identity | Lease CAS | CMP-03,CMP-06 | Relay |

| CMP-06 | Bus | Durable transport | Integration | Versioned events | Transport only | Sender/receiver scope | Broker local |  | Service Bus |

| CMP-07 | Settlement | External obligation | Settlement | Provider API, inbox | Obligation procedure only | Receiver/provider identity | Inbox + local effect | CMP-03,CMP-06 | Worker |

| CMP-08 | Reconciliation | Independent financial comparison | Financial control | Read receipts | Read-only | Independent identity | None | CMP-03,CMP-09 | Reconciler |

| CMP-09 | Evidence | Protected custody | Audit | Manifest | Independent evidence | Custodian identity | Evidence append |  | Protected Storage |

| CMP-10 | Platform | Private infrastructure and release | Platform | Bicep/CI contracts | Infrastructure only | Delivery identity | Target lock (not financial fence) |  | Platform |

| CMP-11 | Recovery | Exclusive writer transition | Recovery | Fence contract | External authority | Dual approval | Epoch transition | CMP-03 | Recovery |

| CMP-12 | Observability | Telemetry and SLI | SRE | OTel/Monitor | Derived telemetry | Scoped ingest/query | None |  | Monitor |

### Requirement allocation overlay (P)
Every original requirement has a primary proposed accountable component below; secondary allocations remain necessary for end-to-end verification. D splits CMP-02 into intake, orchestration and posting; FR-01 moves to intake, FR-02 preflight to orchestration but authoritative approval remains SQL, FR-03/04 to posting/SQL; all other allocations retained until reviewed. No baseline mutation. Each row preserves source test ID, controls and ADR references (deduplicated display only); QA mapping for QR follows original scenario numbering. Evidence text comes from source catalog, not new execution. All status proposed/pending.

| Requirement | Primary C allocation | D allocation | QA | Controls | ADRs | Test | Evidence requirement |
|---|---|---|---|---|---|---|---|

| BR-01 | CMP-08 | CMP-08 | See source graph | CT-026, CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-BR-01 | Expected versus actual manifest |

| BR-02 | CMP-02 | D-Posting | See source graph | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-BR-02 | Approved SLI definition |

| BR-03 | CMP-10 | CMP-10 | See source graph | CT-020, CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-BR-03 | Independent decision receipt |

| FR-01 | CMP-02 | D-Intake | See source graph | CT-003, CT-007 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-01 | Intent manifest |

| FR-02 | CMP-03 | D-Orchestration + CMP-03 | See source graph | CT-004, CT-002 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-02 | Approval and journal assertions |

| FR-03 | CMP-03 | D-Posting + CMP-03 | See source graph | CT-012, CT-017, CT-026 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-03 | Independent SQL snapshot |

| FR-04 | CMP-03 | D-Posting + CMP-03 | See source graph | CT-022 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-04 | Expected ID manifest |

| FR-05 | CMP-05 | CMP-05 | See source graph | CT-023 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-05 | Broker and SQL receipts |

| FR-06 | CMP-07 | CMP-07 | See source graph | CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-06 | Independent provider statement |

| FR-07 | CMP-03 | CMP-03 | See source graph | CT-026, CT-012 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-07 | Before/after journal digest |

| FR-08 | CMP-11 | CMP-11 | See source graph | CT-025 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-FR-08 | Independent exclusion proof |

| CON-01 | CMP-03 | CMP-03 | See source graph | CT-024, CT-026 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-CON-01 | Authority matrix |

| CON-02 | CMP-10 | CMP-10 | See source graph | CT-013, CT-011 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-CON-02 | DNS TCP TLS and grant report |

| CON-03 | CMP-10 | CMP-10 | See source graph | CT-020 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-CON-03 | Ownership manifest |

| CON-04 | CMP-09 | CMP-09 | See source graph | CT-017, CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-CON-04 | Custody receipts |

| IF-01 | CMP-01 | CMP-01 | See source graph | CT-022, CT-007 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-IF-01 | Version matrix |

| IF-02 | CMP-06 | CMP-06 | See source graph | CT-023 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-IF-02 | Consumer receipts |

| IF-03 | CMP-07 | CMP-07 | See source graph | CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-IF-03 | Provider receipt |

| DATA-01 | CMP-03 | CMP-03 | See source graph | CT-026, CT-003 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-DATA-01 | Independent query results |

| DATA-02 | CMP-11 | CMP-11 | See source graph | CT-016 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-DATA-02 | Receipt inventory |

| DATA-03 | CMP-11 | CMP-11 | See source graph | CT-009, CT-010 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-DATA-03 | Key version transcript |

| OPS-01 | CMP-10 | CMP-10 | See source graph | CT-014, CT-020, CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-OPS-01 | Signed promotion receipt |

| OPS-02 | CMP-12 | CMP-12 | See source graph | CT-018, CT-028 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-OPS-02 | Alert timeline |

| OPS-03 | CMP-10 | CMP-10 | See source graph | CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-OPS-03 | Applicability decision |

| OPS-04 | CMP-10 | CMP-10 | See source graph | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-OPS-04 | Raw workload results |

| ASM-01 | CMP-10 | CMP-10 | See source graph | — | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-ASM-01 | Approved assumption record |

| ASM-02 | CMP-10 | CMP-10 | See source graph | — | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-ASM-02 | Approved assumption record |

| ASM-03 | CMP-10 | CMP-10 | See source graph | — | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-ASM-03 | Approved assumption record |

| QR-01 | CMP-02 | D-Posting | QA-01 | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-01 | Open-loop k6 / raw histogram and outcome counts |

| QR-02 | CMP-02 | D-Posting | QA-02 | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-02 | Stress run / offered vs admitted and SQL waits |

| QR-03 | CMP-03 | CMP-03 | QA-03 | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-03 | Connection inventory and load report |

| QR-04 | CMP-04 | CMP-04 | QA-04 | CT-024, CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-04 | Fault run / SQL and rejection counters |

| QR-05 | CMP-10 | CMP-10 | QA-05 | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-05 | Zone drill / placement and latency |

| QR-06 | CMP-07 | CMP-07 | QA-06 | CT-023, CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-06 | Independent obligation manifest |

| QR-07 | CMP-11 | CMP-11 | QA-07 | CT-025 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-07 | Timed recovery and reconciliation report |

| QR-08 | CMP-11 | CMP-11 | QA-08 | CT-025, CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-08 | Expected versus recovered ID manifest |

| QR-09 | CMP-03 | CMP-03 | QA-09 | CT-002, CT-004 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-09 | Race tests and journal assertions |

| QR-10 | CMP-03 | CMP-03 | QA-10 | CT-003 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-10 | Positive and negative principal tests |

| QR-11 | CMP-03 | CMP-03 | QA-11 | CT-004 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-11 | Race and replay tests |

| QR-12 | CMP-03 | CMP-03 | QA-12 | CT-022 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-12 | Concurrent replay and expected manifest |

| QR-13 | CMP-03 | CMP-03 | QA-13 | CT-017, CT-026 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-13 | Independent queries and fault injection |

| QR-14 | CMP-11 | CMP-11 | QA-14 | CT-025 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-14 | Independent former-writer exclusion test |

| QR-15 | CMP-02 | D-Posting | QA-15 | CT-020 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-15 | Diff and dependency report |

| QR-16 | CMP-06 | CMP-06 | QA-16 | CT-023 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-16 | Version matrix contract tests |

| QR-17 | CMP-10 | CMP-10 | QA-17 | CT-020 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-17 | Seeded test logs |

| QR-18 | CMP-10 | CMP-10 | QA-18 | CT-014, CT-029 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-18 | Independent verification manifest |

| QR-19 | CMP-12 | CMP-12 | QA-19 | CT-018 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-19 | Incident timeline and trace IDs |

| QR-20 | CMP-12 | CMP-12 | QA-20 | CT-028 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-20 | Sink scan and source inventory |

| QR-21 | CMP-09 | CMP-09 | QA-21 | CT-017 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-21 | Failure drill and receipt manifest |

| QR-22 | CMP-10 | CMP-10 | QA-22 | CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-22 | Actual and amortized ledger separately |

| QR-23 | CMP-01 | CMP-01 | QA-23 | CT-007 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-23 | Manual and automated accessibility report |

| QR-24 | CMP-11 | CMP-11 | QA-24 | CT-016 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-24 | Independent restore receipts |

| QR-25 | CMP-08 | CMP-08 | QA-25 | CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-25 | Provider and SQL reconciliation |

| QR-26 | CMP-10 | CMP-10 | QA-26 | CT-020 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-26 | Release timeline and invariant tests |

| QR-27 | CMP-10 | CMP-10 | QA-27 | CT-011, CT-013 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-27 | DNS TCP TLS and authorization reports |

| QR-28 | CMP-12 | CMP-12 | QA-28 | CT-028, CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-28 | Series inventory and billing export |

| QR-29 | CMP-03 | CMP-03 | QA-29 | CT-012, CT-026 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-29 | Feature matrix and integration results |

| QR-30 | CMP-10 | CMP-10 | QA-30 | CT-021, CT-014 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-30 | Independent negative tests |

| QR-31 | CMP-10 | CMP-10 | QA-31 | — | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-31 | Meter and emissions-factor provenance |

| QR-32 | CMP-11 | CMP-11 | QA-32 | CT-009, CT-010 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-QR-32 | Rotation and restore transcript |

| SEC-001 | CMP-10 | CMP-10 | See source graph | CT-001 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-001 | EV-001: Reviewed model (pending) |

| SEC-002 | CMP-01 | CMP-01 | See source graph | CT-002 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-002 | EV-002: Issuer and API logs (pending) |

| SEC-003 | CMP-03 | CMP-03 | See source graph | CT-003 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-003 | EV-003: SQL and API tests (pending) |

| SEC-004 | CMP-03 | CMP-03 | See source graph | CT-004 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-004 | EV-004: Journal assertions (pending) |

| SEC-005 | CMP-01 | CMP-01 | See source graph | CT-005 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-005 | EV-005: Issuer test report (pending) |

| SEC-006 | CMP-01 | CMP-01 | See source graph | CT-006 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-006 | EV-006: Browser test report (pending) |

| SEC-007 | CMP-02 | D-Posting | See source graph | CT-007 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-007 | EV-007: API test results (pending) |

| SEC-008 | CMP-10 | CMP-10 | See source graph | CT-008 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-008 | EV-008: Network evidence (pending) |

| SEC-009 | CMP-10 | CMP-10 | See source graph | CT-009 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-009 | EV-009: Crypto test report (pending) |

| SEC-010 | CMP-11 | CMP-11 | See source graph | CT-010 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-010 | EV-010: Restore transcript (pending) |

| SEC-011 | CMP-10 | CMP-10 | See source graph | CT-011 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-011 | EV-011: Resource logs (pending) |

| SEC-012 | CMP-03 | CMP-03 | See source graph | CT-012 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-012 | EV-012: SQL principal test (pending) |

| SEC-013 | CMP-10 | CMP-10 | See source graph | CT-013 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-013 | EV-013: Connectivity matrix (pending) |

| SEC-014 | CMP-10 | CMP-10 | See source graph | CT-014 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-014 | EV-014: Signature verification (pending) |

| SEC-015 | CMP-10 | CMP-10 | See source graph | CT-015 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-015 | EV-015: Admission logs (pending) |

| SEC-016 | CMP-11 | CMP-11 | See source graph | CT-016 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-016 | EV-016: Lifecycle evidence (pending) |

| SEC-017 | CMP-09 | CMP-09 | See source graph | CT-017 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-017 | EV-017: Audit manifest (pending) |

| SEC-018 | CMP-12 | CMP-12 | See source graph | CT-018 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-018 | EV-018: Alert timeline (pending) |

| SEC-019 | CMP-11 | CMP-11 | See source graph | CT-019 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-019 | EV-019: Action audit (pending) |

| SEC-020 | CMP-10 | CMP-10 | See source graph | CT-020 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-020 | EV-020: Signed CI manifest (pending) |

| SEC-021 | CMP-10 | CMP-10 | See source graph | CT-021 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-021 | EV-021: Release decision (pending) |

| SEC-022 | CMP-03 | CMP-03 | See source graph | CT-022 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-022 | EV-022: SQL race results (pending) |

| SEC-023 | CMP-05 | CMP-05 | See source graph | CT-023 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-023 | EV-023: Broker and SQL evidence (pending) |

| SEC-024 | CMP-04 | CMP-04 | See source graph | CT-024 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-024 | EV-024: Cache fault test (pending) |

| SEC-025 | CMP-11 | CMP-11 | See source graph | CT-025 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-025 | EV-025: Recovery evidence (pending) |

| SEC-026 | CMP-03 | CMP-03 | See source graph | CT-026 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-026 | EV-026: Independent query (pending) |

| SEC-027 | CMP-08 | CMP-08 | See source graph | CT-027 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-027 | EV-027: Provider simulator log (pending) |

| SEC-028 | CMP-12 | CMP-12 | See source graph | CT-028 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-028 | EV-028: Redaction report (pending) |

| SEC-029 | CMP-10 | CMP-10 | See source graph | CT-029 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-029 | EV-029: SBOM and review (pending) |

| SEC-030 | CMP-02 | D-Posting | See source graph | CT-030 | ADR-ARCH-001, ADR-CLOUD-010, ADR-CLOUD-011, ADR-CLOUD-002, ADR-CLOUD-004, ADR-CLOUD-005, ADR-CLOUD-003, ADR-CLOUD-007, ADR-CLOUD-014, ADR-CLOUD-012, ADR-CLOUD-006, ADR-CLOUD-009, ADR-CLOUD-013, ADR-ARCH-003 | RT-SEC-030 | EV-030: Load report (pending) |

Proposed change request CR-ARCH-003-01: add typed allocation edges to candidate-specific components and ADR-ARCH-003, without changing requirement text or original IDs. Baseline hash above; owner architecture, reviewers product/financial control/security; verify graph, impact and acceptance coverage before approval. CR-ARCH-003-02: normalize duplicate ADR edges in generated view; preserve source bytes until approved. Neither approved.

## 06 — Enterprise banking scenarios

### Scenario A: concurrent approval and posting
Maker creates intent, checker approves revision, posting transaction rechecks current grants and proof. Two concurrent requests with same key/hash produce one journal and authorized receipt; same key/different hash rejected. Revoke grant concurrently and verify linearization. Test separate tenants with same external intent identifier. Compare C local calls to D remote orchestration; neither may bypass SQL checks. Independent expected manifest lists intended journal, entries, audit and outbox; compare actual committed effects, not HTTP status alone.

### Scenario B: provider timeout and duplicate delivery
Relay crashes after send before mark; duplicate EventId delivered. Worker persists obligation and inbox, sends stable provider reference. Provider commits but response lost. Worker records unknown/pending, queries provider by reference and independent reconciler compares receipt. Do not send new reference. If provider lacks safe lookup/idempotency, escalate to controlled manual reconciliation; no claim of exactly-once external effect. Test broker lock expiry, worker restart and replay after duplicate detection window.

### Scenario C: cache loss and overload
At 960 eligible reads/s, Redis outage causes all reads to miss. Admit at most 250/s fallback, shed 710/s explicitly; preserve 240 writes/s in peak model. Separate read and write bulkheads and pool budgets. C can isolate worker processes but shared SQL still needs resource control. D may amplify calls; measure downstream operations per admitted request. No stale cache authorization. Recovery rebuilds projections from authority with generation/version checks.

### Scenario D: regional recovery
Freeze admission and serialize in-flight transactions; independently establish former writer exclusion; validate private connectivity, identity, keys, digest and recovered SQL; reconcile acknowledged IDs and provider receipts, replay privacy obligations in quarantine, activate higher epoch and canary. Failback is another controlled migration, not DNS reversal. RTO includes full business recovery. RPO measures acknowledged outcomes, not just log lag. All recovery objectives remain unresolved.

### Scenario E: service extraction
Extract notification projection first (non-authoritative, asynchronous). Shadow read-only outputs against expected fixture, verify schema compatibility, bounded queue and privacy. Then canary routing under reviewed digest/target lock. Do not extract posting authority or introduce independent ledger writers. Rollback routing only if schema compatible; financial corrections are separately approved new effects.

## 07 — Performance, security and operations

### Inherited P13–P15 model (I; source Phase05 §07)
| Model | Calculation / result | Interpretation |
|---|---|---|
| Demand | 30m eligible requests/month, 3m reconciled payments/month; 1200 peak, 2000 stress rps | Peak mix 20% offered writes, not monthly mix |
| CPU | 4ms/request, .5 core × .65 = .325 core effective; 81.25 rps/replica | Not benchmark |
| Steady | ceil(1200/81.25)=15; ceil(2000/81.25)=25 | No zone loss |
| Zone | 3×ceil(steady/2)=24/39 | Balanced warm placement, one zone loss |
| Rollout | 24+6+3=33; 39+10+3=52 | 25% surge rounded up + terminating |
| SQL | 33×4+140=272; 33×3+140=239; 52×3+140=296 | 140=80 settlement+20 relay+40 ops |
| Reserve | 296/.8=370 safe envelope | Not engine max; measure throughput and waits |
| Cache | 960−250=710 shed; min hit 1−250/960=73.96% | Preserve writes |
| Queue | 66000/(350−240)=600s | Unique completions, constant rates, no startup |
| Restore | 600GiB×1024/100MiB/s/60 +55=157.4min | Misses 120; 30/60 earlier unresolved |
| RPO | 78s vs 60s proposed | 18s gap |
| Log | 240×32KiB=7.5MiB/s; 30% reserve 9.75 | Measure log rate governance |
| IOPS | 960×6+240×4=6720 | G10 model; not write-only 2880 |
| Network | 1200×6KiB×8×1.3=76.677 Mbit/s | Decimal Mbit, excludes other traffic |
| Redis | (500k×780B×1.25+100MB)/.7=839.286MB | Decimal MB, skew/overhead unmeasured |
| Telemetry | 468k series×86400/30×30=40.4352b samples/month | Conflicts with 50m budget; <=578.7 avg series |
| Cost | S$27,807.46768/month /3m = .009269156 SGD/payment | Exclusive buckets; not bill |

Phase05 common-mode model q=.001 independent regional unavailability, c=.0005 common-mode: c+(1−c)q²=.0005009995; 21.6432 min/30d before switching, exceeds 21.6min candidate 99.95% time budget. Shared identity, DNS, deployment, SQL and provider may dominate. Do not multiply dependent availability as independent. Request-based SLO distinct from time-based illustration.

### New decomposition-specific models (I, separate assumptions)
Latency budget C: gateway/BFF 30ms, core CPU/queue 35ms, SQL 100ms, serialization/network 25ms, reserve 60ms =250ms. D adds two synchronous hops at 15ms each and 10ms orchestration, reducing reserve to20ms if other terms unchanged. These are budgets, not sum of measured p95s; correlated tails require end-to-end distribution. Parallel fan-out latency max, not sum; if independent probability each of 5 calls finishes within threshold .99, all finish .99^5=.95099. Little's Law L=λW: 1200×.1=120 average in-flight SQL operations if every request holds connection 100ms; 24×3=72 pool slots insufficient under that assumption. At 490/s fallback+write, average49; tails still need measurement.

Availability illustration C: gateway .9995 × core .9995 × SQL .9999 = .998900349975; D adds two .9995 synchronous dependencies -> .997901699125 approximately. Independence and no fallback assumed; not SLA. Async worker availability affects settlement completion SLO, not necessarily intake success. Acknowledgment semantics must be explicit.

Network amplification D: two extra calls × 4KiB round-trip ×1200/s =78.6432 Mbit/s incremental, stress131.072 Mbit/s; add TLS/header overhead and retry separately. Three layers each 3 total attempts yield worst 27 attempts per original; at1200/s theoretical32400/s. Use one retry owner, stable idempotency and bounded 10% extra budget (1320/s), not nested retries. Timeouts consume resources; cancellation may not stop remote work.

D resource model: assume extra 1ms CPU/request across orchestration; total 5ms vs4ms, peak6 cores/stress10 cores before reserve. If same .325 effective core per replica and pooled equivalent capacity, ceil=19/31 steady; balanced30/48. Actual separate services require per-service sizing and may round up more. Do not substitute aggregate equivalent replicas for placement proof. D extra pools example 12 intake +12 orchestration processes ×2 SQL connections each =48 extra; C stress296+48=344; required envelope430 at20% reserve. Prefer no direct SQL pool for orchestration if not needed; if it needs reads, scoped view and explicit budget. Count pool keys, rollout, terminating processes and regional overlap. Measure SQL CPU, log, I/O, lock waits, connection hold and rejection before increasing cap.

Queueing M/M/1 illustration service100/s, arrival70/s => mean system time1/(100−70)=33.3ms; arrival95 =>200ms. Not real SQL queue model. Queue drain at 350 unique/s and240 arrivals/s takes600s; 60s no-completion startup adds14400 backlog, total 60+80400/110=790.9s. Five-minute drain without startup needs460 unique/s. Provider cap200 means backlog grows40/s. Separate relay and worker scaling from provider rate.

### Cost and change economics
P13 exclusive baseline is not a decomposition-specific bill. New D delta scenario: extra compute S$600, network S$180, telemetry S$120, operations 12h×100=S$1200, independent review 2h×120=S$240; total S$2340/month, revised S$30,147.46768, unit .010049156/payment. No overlap assumed; reconcile C01/C06/C09/C12/C13 and actual invoice before adoption. P14 separate release delta S$520 not automatically added. If extraction saves 30 engineering hours/month at S$100/h, gross S$3000, net S$660/month; one-time migration S$18000 yields 27.27 months simple payback. If only 15h saved, net negative S$840/month. Include opportunity cost, incident risk, decommissioning and discounting in real decision. Change amplification example 20 changes affecting 50 independently owned units =2.5 units/change; target reduction to1.5 requires 30 total unit touches. Count actual PR/release coordination, not LOC. Cost of delay S$5000/week ×4 weeks =S$20000 illustrative; not a justification to waive controls.

### Security and operational boundaries
| Workload | Allowed | Explicit denial |
|---|---|---|
| BFF | Core API, session | SQL journal DML, Bus admin |
| Core | Approved SQL procedures, derived cache | Direct DML, grant management |
| Relay | Outbox lease and Bus send | Receive/admin, journal mutation |
| Settlement | Bus receive, obligation procedure, approved provider | Arbitrary egress, ledger direct writes |
| Reconciler | Read SQL/provider receipts, submit evidence | Posting, modifying receipts |
| Custodian | Verify and retain evidence | Runtime self-approval |
| Delivery | Scoped Bicep target | Financial writer activation |
| Terraform lab | Own state/RG | Bicep-owned/prod resources |

Private prod/nonprod/DR routing, staging IPAM correction pending. Verify DNS/TCP/TLS/authorization separately. A service mesh cannot prove business authorization. Bound telemetry labels (no tenant/payment ID metric labels); trace correlation with redaction; mandatory audit unsampled and independent. Source Phase05 telemetry stress 950.4m requests/month differs from 30m accounting model; sampled traces256.608 vs8.1GB, total ingestion433.632 vs129.9GB. Do not claim savings without measured coverage and invoice.

## 08 — Best practices and anti-patterns
| Anti-pattern | Failure mechanism | Corrective action / evidence |
|---|---|---|
| Distributed monolith | Lockstep releases and synchronous dependency chain | Co-locate or version contracts; measure coordination |
| Shared database coupling | Cross-service table writes | Procedure authority and owned schemas; denied DML |
| Chatty services | Per-field remote calls | Coarse command; trace call count |
| Cyclic service dependencies | Cascading timeout and release cycle | Break via ownership or durable event; DAG check |
| Anemic services | CRUD wrappers around shared rules | Behavior and invariant ownership |
| Premature microservices | Complexity before measured need | Modular core, extraction trigger |
| Nanoservices | Tiny responsibility with disproportionate overhead | Merge cohesive capabilities |
| Excessive abstraction | Indirection without variation | Simplify ports; measure change |
| Inappropriate shared library | Shared domain model forces coordinated upgrades | Stable contracts; small technical utilities |
| Event spaghetti | Hidden workflows and cyclic reactions | Explicit state machine, correlation, termination |
| Shared ownership | Nobody accountable for failures | One owner per capability, independent review |
| Accidental distributed transaction | Remote call inside SQL transaction | Durable obligation after commit |
| Cache as authority | Stale authorization or balance | SQL current grants and bounded fallback |
| Dual writer migration | Split brain | Exclusive external fence, independent reconciliation |
| Evidence by assertion | Self-reported success | Expected manifest and independent custody |

All D01–D16 and GAP-A01–13 remain open. Phase06 implementation unknown. Do not infer that this proposed decomposition resolves capacity, privacy, security or regulatory gaps.

## 09 — Testing and validation

### Executed local fixture (E, limited to synthetic graph and arithmetic)

Companion files: `architecture-decomposition-model.json`, `validate-architecture-decomposition.py`, existing `requirements-traceability-catalog.json`. Place together. Python 3.13.5. Command: `python validate-architecture-decomposition.py`.

```python
import json, math, sys, copy
from pathlib import Path
from decimal import Decimal
base=Path(__file__).parent
m=json.loads((base/'architecture-decomposition-model.json').read_text())
r=json.loads((base/'requirements-traceability-catalog.json').read_text())
def validate(m):
    ids=[x['id'] for x in m['components']]
    assert len(ids)==len(set(ids)), 'duplicate component'
    graph={x['id']:x['dependencies'] for x in m['components']}
    assert set(m['allocations'])=={x['id'] for x in r['requirements']}, 'allocation coverage'
    assert set(m['allocations'].values())<=set(ids), 'unknown allocation'
    forbidden={('CMP-01','CMP-03'),('CMP-08','CMP-02'),('CMP-04','CMP-03')}
    active=set(); done=set()
    def visit(x):
        assert x not in active, 'cycle'
        if x in done:return
        active.add(x)
        for y in graph[x]:
            assert y in graph, 'unknown dependency'
            assert (x,y) not in forbidden, 'forbidden dependency'
            visit(y)
        active.remove(x);done.add(x)
    for x in graph:visit(x)
    return graph
g=validate(m)
for mutation in ('cycle','forbidden','unknown','orphan','duplicate'):
    bad=copy.deepcopy(m)
    if mutation=='cycle':bad['components'][2]['dependencies'].append('CMP-02')
    elif mutation=='forbidden':bad['components'][0]['dependencies'].append('CMP-03')
    elif mutation=='unknown':bad['components'][0]['dependencies'].append('MISSING')
    elif mutation=='orphan':bad['allocations'].pop('FR-01')
    else:bad['components'].append(bad['components'][0])
    try:validate(bad)
    except AssertionError as e:print('negative',mutation,'PASS',e)
    else:raise AssertionError('mutation accepted '+mutation)
for x,edges in g.items():
    ca=sum(x in ys for ys in g.values());ce=len(set(edges));i=ce/(ca+ce) if ca+ce else None
    print(x,'Ca',ca,'Ce',ce,'I',i)
w=sum(x[1] for x in m['criteria']);assert w==100
scores=[sum(x[1]*x[i] for x in m['criteria'])/w for i in (2,3,4)]
print('B,C,D',scores)
assert scores[1]>scores[2]
diff=sum(x[1]*(x[3]-x[4]) for x in m['criteria']);print('equal additional weight per extraction criterion',diff/2)
for rate,steady,zone,roll in [(1200,15,24,33),(2000,25,39,52)]:
    assert math.ceil(rate/81.25)==steady
    assert 3*math.ceil(steady/2)==zone
    assert zone+math.ceil(zone*.25)+3==roll
assert (33*4+140,33*3+140,52*3+140)==(272,239,296)
assert math.ceil(296/.8)==370 and math.ceil(344/.8)==430
assert 66000/(350-240)==600 and 960-250==710
assert abs(600*1024/100/60+55-157.4)<1e-9
assert 468000*86400//30*30==40435200000
assert Decimal('27807.46768')+Decimal(2340)==Decimal('30147.46768')
print('availability C,D',.9995**2*.9999,.9995**4*.9999)
print('PASS: proposed graph, five negative fixtures, weighted scores and selected arithmetic; no runtime proof')
```

Actual stdout:
```text
negative cycle PASS cycle
negative forbidden PASS forbidden dependency
negative unknown PASS unknown dependency
negative orphan PASS allocation coverage
negative duplicate PASS duplicate component
CMP-01 Ca 0 Ce 1 I 1.0
CMP-02 Ca 1 Ce 2 I 0.6666666666666666
CMP-03 Ca 5 Ce 0 I 0.0
CMP-04 Ca 1 Ce 0 I 0.0
CMP-05 Ca 0 Ce 2 I 1.0
CMP-06 Ca 2 Ce 0 I 0.0
CMP-07 Ca 0 Ce 2 I 1.0
CMP-08 Ca 0 Ce 2 I 1.0
CMP-09 Ca 1 Ce 0 I 0.0
CMP-10 Ca 0 Ce 0 I None
CMP-11 Ca 0 Ce 1 I 1.0
CMP-12 Ca 0 Ce 0 I None
B,C,D [3.72, 4.31, 3.48]
equal additional weight per extraction criterion 41.5
availability C,D 0.9989003499750001 0.9979016993501126
PASS: proposed graph, five negative fixtures, weighted scores and selected arithmetic; no runtime proof
```

Ca/Ce here count declared logical access edges, not compiled package dependencies; abstractness cannot be measured without compiled types. Example package Ca=6, Ce=2, abstract types2/8 => I=.25, A=.25, D=.5. Runtime graph excludes platform provisioning and external provider edges; graph passing does not prove runtime acyclicity. Contract compatibility needs semantic fixtures; a JSON schema check alone cannot establish it.

### Integrated laboratories and acceptance tests (P, not executed)
Each lab uses authorized synthetic sandbox, pinned artifacts, independent expected manifest and explicit cleanup. Record artifact digest, baseline hash, target, tool versions, start/end, actual observations, failures and independent reviewer. Never use production credentials or real customer data.
| Lab / test | Procedure | Acceptance / evidence |
|---|---|---|

| L03-01 / T03-01 | Capability mapping: Map payment and reconciliation language to modules and owners | No unowned capability; reviewed context map |

| L03-02 / T03-02 | Project graph: Build project references and inject forbidden domain adapter reference | FF01 rejects mutation; build log |

| L03-03 / T03-03 | Cycle: Introduce synthetic project cycle | FF01 rejects cycle; graph |

| L03-04 / T03-04 | Contract versions: Run N/N−1 event and API matrix | FF02 compatible semantics; report |

| L03-05 / T03-05 | Approval race: Concurrent maker/checker and revocation | FF03 zero unauthorized commits; SQL receipts |

| L03-06 / T03-06 | Tenant isolation: Same intent ID across tenants, wrong actor | Zero cross-tenant effects; TS-003 |

| L03-07 / T03-07 | Idempotency: Same key/hash and changed hash concurrently | One journal; TS-022 |

| L03-08 / T03-08 | Atomic rollback: Fault before audit/outbox insert | No partial journal; TS-017 |

| L03-09 / T03-09 | Relay crash: Crash after publish before mark | Stable EventId; TS-023 |

| L03-10 / T03-10 | Inbox duplicate: Redeliver after lock expiry | One local effect; TS-023 |

| L03-11 / T03-11 | Provider ambiguity: Provider commits then timeout | Pending until reconciled; TS-027 |

| L03-12 / T03-12 | Cache outage: Offer 960 reads/s plus writes | <=250 fallback; FF06 |

| L03-13 / T03-13 | SQL saturation: Peak/stress and overlap | FF05 >=20% measured reserve or block |

| L03-14 / T03-14 | Zone loss: Remove one zone in authorized drill | QA-05 admitted contract; placement report |

| L03-15 / T03-15 | Queue drain: Seed 66000 obligations, measure unique completions | QA-06 measured drain and provider cap |

| L03-16 / T03-16 | Latency comparison: C vs D identical offered load and data | QA-01 end-to-end p95/p99 and rejects |

| L03-17 / T03-17 | Retry amplification: Inject timeout and count downstream calls | Bounded retry budget; no duplicate effects |

| L03-18 / T03-18 | Private access: Positive/negative DNS TCP TLS and identity probes | FF10 allowed/denied evidence |

| L03-19 / T03-19 | Artifact promotion: Wrong digest/expired approval | FF07 blocks; independent receipt |

| L03-20 / T03-20 | Telemetry: Inject sensitive field and high cardinality | FF08 policy rejects; sink report |

| L03-21 / T03-21 | Evidence outage: Disable diagnostic export and mandatory audit separately | FF12 no false acceptance |

| L03-22 / T03-22 | Recovery: Restore quarantine and privacy replay | FF11 receipts and measured RTO/RPO |

| L03-23 / T03-23 | Writer fence: Partition former region and attempt stale commit | FF04 zero former-writer commits |

| L03-24 / T03-24 | Cost bridge: Reconcile exclusive cost buckets | FF09 invoice and denominator |

| L03-25 / T03-25 | Extraction canary: Shadow read-only projection and route canary | No side effects; compatible rollback |

| L03-26 / T03-26 | Reconciliation custody: Attempt posting with reconciler identity | Denied; independent manifest |

| L03-27 / T03-27 | Retirement: Remove old route after compatibility window | No orphan obligations; approved cleanup |

### Evidence contract
```json
{"testId":"T03-05","baselineHash":"PENDING","artifactDigest":"PENDING","target":"synthetic-sandbox","status":"NOT_EXECUTED","expectedManifest":"PENDING","actualManifest":"PENDING","independentVerifier":"PENDING","approval":"PENDING"}
```

Do not set PASS from an authored test. Actual Python fixture above does not execute banking tests, verify cryptographic signatures, prove schema compatibility or validate cloud permissions. No dotnet, az, terraform or mmdc found on PATH during check; no compilation, deployment, Mermaid rendering, performance or recovery test. External references not retrieved in this turn. Source inspection targeted, not exhaustive semantic audit.

## 10 — Production readiness checklist

- [ ] G03-01 — Capability mapping: No unowned capability; reviewed context map. Independent acceptance pending.

- [ ] G03-02 — Project graph: FF01 rejects mutation; build log. Independent acceptance pending.

- [ ] G03-03 — Cycle: FF01 rejects cycle; graph. Independent acceptance pending.

- [ ] G03-04 — Contract versions: FF02 compatible semantics; report. Independent acceptance pending.

- [ ] G03-05 — Approval race: FF03 zero unauthorized commits; SQL receipts. Independent acceptance pending.

- [ ] G03-06 — Tenant isolation: Zero cross-tenant effects; TS-003. Independent acceptance pending.

- [ ] G03-07 — Idempotency: One journal; TS-022. Independent acceptance pending.

- [ ] G03-08 — Atomic rollback: No partial journal; TS-017. Independent acceptance pending.

- [ ] G03-09 — Relay crash: Stable EventId; TS-023. Independent acceptance pending.

- [ ] G03-10 — Inbox duplicate: One local effect; TS-023. Independent acceptance pending.

- [ ] G03-11 — Provider ambiguity: Pending until reconciled; TS-027. Independent acceptance pending.

- [ ] G03-12 — Cache outage: <=250 fallback; FF06. Independent acceptance pending.

- [ ] G03-13 — SQL saturation: FF05 >=20% measured reserve or block. Independent acceptance pending.

- [ ] G03-14 — Zone loss: QA-05 admitted contract; placement report. Independent acceptance pending.

- [ ] G03-15 — Queue drain: QA-06 measured drain and provider cap. Independent acceptance pending.

- [ ] G03-16 — Latency comparison: QA-01 end-to-end p95/p99 and rejects. Independent acceptance pending.

- [ ] G03-17 — Retry amplification: Bounded retry budget; no duplicate effects. Independent acceptance pending.

- [ ] G03-18 — Private access: FF10 allowed/denied evidence. Independent acceptance pending.

- [ ] G03-19 — Artifact promotion: FF07 blocks; independent receipt. Independent acceptance pending.

- [ ] G03-20 — Telemetry: FF08 policy rejects; sink report. Independent acceptance pending.

- [ ] G03-21 — Evidence outage: FF12 no false acceptance. Independent acceptance pending.

- [ ] G03-22 — Recovery: FF11 receipts and measured RTO/RPO. Independent acceptance pending.

- [ ] G03-23 — Writer fence: FF04 zero former-writer commits. Independent acceptance pending.

- [ ] G03-24 — Cost bridge: FF09 invoice and denominator. Independent acceptance pending.

- [ ] G03-25 — Extraction canary: No side effects; compatible rollback. Independent acceptance pending.

- [ ] G03-26 — Reconciliation custody: Denied; independent manifest. Independent acceptance pending.

- [ ] G03-27 — Retirement: No orphan obligations; approved cleanup. Independent acceptance pending.

- [ ] G03-28 — All original D01–D16 and GAP-A01–13 assessed and closed only with approved evidence or governed exception where permissible.
- [ ] G03-29 — Canonical requirement overlay approved through ADR-ARCH-002; no orphan tests or stale approvals.
- [ ] G03-30 — BIA resolves 30/60/120-minute RTO and 60-second RPO; actual full business recovery measured.
- [ ] G03-31 — Legal scope, privacy and regulatory obligations independently determined.
- [ ] G03-32 — Extraction economics measured, accountable owner and on-call approved.

## 11 — Architecture Decision Record — ADR-ARCH-003

**Title:** Capability-aligned modular financial core with evidence-gated service extraction. **Status:** Proposed. **Context:** ADR-ARCH-001/002, 90 proposed requirements, inherited Phase04/05 controls and unresolved capacity/recovery gaps. **Decision:** select C as candidate reference decomposition; internal clean/hexagonal modules and vertical slices where useful, independently scoped BFF/relay/settlement/reconciliation/custody, SQL authority and atomic transaction, derived Redis, durable Bus, private identity and fenced recovery. D is conditional alternative only after measured extraction benefit and mandatory gates. A/B alone insufficient independent duties; E rejected for same financial authority. **Consequences:** fewer synchronous hops and simpler financial transaction, shared core release and SQL failure domain, need explicit module fitness functions and worker isolation. **Risks:** boundary erosion, SQL saturation, common-mode outage, unimplemented fence/approval/verification, ambiguous settlement, privacy restore. **Dependencies:** ADR-ARCH-001/002 and ADR-CLOUD-001–015; CT-001–030, QA-01–32, FF01–12; all inherited debt open. **Review triggers:** sustained change amplification, scaling asymmetry, ownership change, failed quality scenario, provider/contract change, legal constraint or measured cost. **Evidence:** local graph and arithmetic fixture only; L03/T03/G03 acceptance pending. **Approval:** none; architecture, product, financial control, security, DBA, SRE and independent risk review required. No production acceptance.

## 12 — Official references and further reading

Pointers only; not newly retrieved or version-verified. Consult actual applicable versions and licensing before implementation.

| Topic | Reference |
|---|---|
| Architecture description | https://www.iso.org/standard/74393.html |
| Product quality | https://www.iso.org/standard/78176.html |
| Architecture styles | https://learn.microsoft.com/en-us/azure/architecture/guide/architecture-styles/ |
| Architecture patterns | https://learn.microsoft.com/en-us/azure/architecture/patterns/ |
| DDD and microservices | https://learn.microsoft.com/en-us/dotnet/architecture/microservices/ |
| .NET architecture | https://learn.microsoft.com/en-us/dotnet/architecture/ |
| C4 | https://c4model.com/ |
| Team Topologies | https://teamtopologies.com/ |
| SEI architecture | https://www.sei.cmu.edu/ |
| CQRS | https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs |
| Saga | https://learn.microsoft.com/en-us/azure/architecture/patterns/saga |
| Strangler fig | https://learn.microsoft.com/en-us/azure/architecture/patterns/strangler-fig |
| SQL transactions | https://learn.microsoft.com/en-us/sql/t-sql/language-elements/transactions-transact-sql |
| SQL MI | https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/ |
| SqlClient | https://learn.microsoft.com/en-us/sql/connect/ado-net/ |
| EF Core | https://learn.microsoft.com/en-us/ef/core/ |
| Service Bus | https://learn.microsoft.com/en-us/azure/service-bus-messaging/ |
| Azure Managed Redis | https://learn.microsoft.com/en-us/azure/redis/ |
| ACA | https://learn.microsoft.com/en-us/azure/container-apps/ |
| AKS | https://learn.microsoft.com/en-us/azure/aks/ |
| Entra | https://learn.microsoft.com/en-us/entra/ |
| Key Vault | https://learn.microsoft.com/en-us/azure/key-vault/ |
| Bicep | https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/ |
| Terraform | https://developer.hashicorp.com/terraform/docs |
| OpenTelemetry | https://opentelemetry.io/docs/ |
| NetArchTest | https://github.com/BenMorris/NetArchTest |
| xUnit | https://xunit.net/ |
| Testcontainers | https://dotnet.testcontainers.org/ |
| BenchmarkDotNet | https://benchmarkdotnet.org/ |
| k6 | https://grafana.com/docs/k6/latest/ |
| SRE | https://sre.google/books/ |

### Next guide — 07.04 Domain & Context Mapping
Roadmap practical objective: create a context map and integration contracts. Reuse this proposed component overlay and actual Guide02 catalog; distinguish bounded context, aggregate, module and deployment unit. Define upstream/downstream relationships, published language, anti-corruption layers, context ownership, payment/ledger/settlement/reconciliation semantics, contract evolution and independent evidence. Preserve all inherited IDs and open gaps. ADR-ARCH-004 proposed. No knowledge assessment.
