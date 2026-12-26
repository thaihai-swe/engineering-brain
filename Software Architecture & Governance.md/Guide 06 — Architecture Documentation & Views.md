# Guide 06 — Architecture Documentation & Views
Phase 07 | M2 | ADR-ARCH-006 | Proposed baseline

Roadmap objective: document a consistent architecture model. This guide is a design description for a synthetic banking cell, not an inventory of deployed resources. Evidence labels: O = observed source content; P = proposed; I = illustrative; S = static check; E = actually executed local check; U = unknown; A = independent approval (none established). References are pointers, not newly verified normative text.

## 01 — Core principles and mental models
Architecture is the significant organization and evolution of a system; an architecture description is an artifact expressing that architecture. A stakeholder has interests in the system; a concern is an interest such as confidentiality or recovery; a viewpoint specifies conventions for constructing and interpreting a view; a view applies those conventions to the system; a model is a representation within a view; a model kind defines conventions for that representation. ISO/IEC/IEEE 42010:2022 provides the architecture-description conceptual framework, including rationale and correspondence. This guide uses these concepts without claiming standards conformance. A correspondence rule constrains relationships between description elements, e.g. a context's primary allocation must agree with the component allocation of its requirement. A diagram is only one presentation of a model.

A conceptual view explains business concepts without technology; logical views describe responsibilities and interfaces; physical views allocate them to actual or proposed infrastructure. Functional decomposition describes what is done, module views static code structure, component-and-connector views runtime interactions, allocation views mapping to teams, hosts or files. A deployment unit is not necessarily a bounded context. SQL authority is a consistency boundary, not a reason to share all models. C4 containers are execution or data-storage boundaries, not necessarily Docker containers. A managed database may be a C4 container; an individual class is not.

Lifecycle: discover stakeholders → select concerns → define viewpoints → model elements and relationships → generate views → review correspondence → bind evidence and approval → publish baseline → detect drift → revise. Record current state only from observed inventory; target is intent; transition is a sequence of controlled changes. Do not draw an aspirational architecture as current state.

| Concern | Question | Appropriate representation |

|---|---|---|

| Business | Which capability creates value? | Capability hierarchy and value stream |

| Engineering | Which code may depend on what? | Module graph and package diagram |

| Financial control | What commits together? | Transaction and authority views |

| Security | Who can act across which boundary? | Trust and identity views |

| Operations | What fails and how is it recovered? | Deployment, dependency and recovery views |

| Governance | Why was a decision made? | ADR graph and evidence trace |

Documentation is a product: identify audience, owner, review trigger, classification, accessible text alternative and discoverable index. Use stable IDs instead of labels as keys; labels can change. A relationship must have direction and semantics; dependency, data flow, ownership and deployment are distinct. Avoid universal arrows labelled “uses”. Keep diagrams scoped; never put credentials, real customer identifiers or exploitable production details into public docs.

## 02 — Architecture and internal mechanisms

### Source baseline and provenance (O)
The following twelve files were accessed locally; fingerprints identify bytes, not correctness. Inspection focused on roadmap, catalog schemas, component rows, ADR and integration-review dispositions; no exhaustive semantic audit.

- `architecture-fundamentals-quality-attributes-decision-guide.md` — `4e476f7a3796ddffc76bf6df5f692c041265e1182bc6ed99d929d1e97289bc58`
- `requirements-architecture-traceability-decision-guide.md` — `2cbfa8921ba4eec33f4b38c2851bda05a7fe2ee69275f3c5aed21c75c62cfdf7`
- `architecture-styles-system-decomposition-decision-guide.md` — `f881321b0cf7c13645ee6c3ad49313639bd3d8b235f2bf592a6a7516e23b16a0`
- `domain-context-mapping-decision-guide.md` — `f4195ba310c92c6f2e5fcb4c8b90c399977b1405ff26e65988526febe3857f9a`
- `architecture-decision-records-decision-guide.md` — `3af793f36e495afee9fd3a22baca433981e2fb89ad0d318a925310a615f63d3d`
- `requirements-traceability-catalog.json` — `855fc1f38cd0da16b18e62318e0c439010fb93b03b4380efc4db327793345fd3`
- `architecture-decomposition-model.json` — `f55f284f5e6958ec920adea8c5c8b825b1e1e2fa23117c6015d739b2910cb3a6`
- `domain-context-catalog.json` — `092bcedcbc3b7c1b45bfff9c961b296bfdf1a304a1139c6ad5456babfe0f3522`
- `architecture-decision-register.json` — `8c7e63d557e77658996f90cd71a46c4c544057dd6f0355df584812e5e9036339`
- `review-inputs/enterprise-engineering-master-roadmap.md` — `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`
- `phase-04-security-engineering-integration-review.md` — `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`
- `phase-05-cloud-infrastructure-engineering-integration-review.md` — `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

Guide 05 preserves 35 source ADRs but explicitly has partial mappings, imported versions and proposed owners; these are not evidence of historical acceptance. Guide 02 contains repeated ADR references; retain original arrays and propose a reviewed normalization change. The Phase 04 integration ADR-SEC-INT-001 is an additional proposed integration decision, not one of the fifteen guide ADRs. Phase 05 integration retains ADR-CLOUD-015 as proposed. Phase 06 status unknown. No inherited debt is closed.

### Canonical model and view pipeline
```mermaid
flowchart LR
  A[Source catalogs] --> B[Versioned canonical model]
  B --> C[Typed graph validator]
  C --> D[Generated views]
  D --> E[Stakeholder review]
  E --> F[Evidence bound approval]
  F -. change request .-> B
```
Model IDs are stable across views. Preserve original requirements, context and decision objects; do not infer missing links from similar names. The companion JSON contains typed elements, relationships, source hashes, original catalogs and primary allocations. Human-authored rationale remains in ADR records. New model elements are proposed. The model is a logical description, not a full infrastructure resource inventory. A view may omit elements intentionally but cannot include an edge whose endpoint is absent.

### Stakeholder-concern-viewpoint catalog
Each row has a stable stakeholder, concern, viewpoint and view ID. Model kind is typed graph except the decision graph. Required elements and relationships are in the JSON; all views require owner review after source, contract or deployment change, with runtime evidence pending.

| Stakeholder | Concern | Viewpoint | View | Owner | Concern text |

|---|---|---|---|---|---|

| SH-01 | CONC-01 | VP-01 | VIEW-01 Landscape | Enterprise architect | System scope and external actors |

| SH-02 | CONC-02 | VP-02 | VIEW-02 Capability and value stream | Business owner | Payment value and accountability |

| SH-03 | CONC-03 | VP-03 | VIEW-03 C4 context | Solution architect | External interfaces |

| SH-04 | CONC-04 | VP-04 | VIEW-04 C4 container | Solution architect | Execution and storage boundaries |

| SH-05 | CONC-05 | VP-05 | VIEW-05 C4 core component | Payments | Internal responsibilities |

| SH-06 | CONC-06 | VP-06 | VIEW-06 Module dependency | Engineering | Dependency inversion |

| SH-07 | CONC-07 | VP-07 | VIEW-07 Bounded context | Domain owners | Semantic ownership |

| SH-08 | CONC-08 | VP-08 | VIEW-08 Payment sequence | Payments | Approval and posting order |

| SH-09 | CONC-09 | VP-09 | VIEW-09 Atomic transaction | DBA | Financial integrity |

| SH-10 | CONC-10 | VP-10 | VIEW-10 Integration | Integration | Durable obligations |

| SH-11 | CONC-11 | VP-11 | VIEW-11 Data authority | Data steward | Authoritative versus derived |

| SH-12 | CONC-12 | VP-12 | VIEW-12 Identity and trust | Security | Least privilege |

| SH-13 | CONC-13 | VP-13 | VIEW-13 Private network | Network | Private routes and DNS |

| SH-14 | CONC-14 | VP-14 | VIEW-14 Deployment | Platform | Hosting and alternatives |

| SH-15 | CONC-15 | VP-15 | VIEW-15 Recovery | Recovery | Exclusive writer |

| SH-16 | CONC-16 | VP-16 | VIEW-16 Reconciliation | Financial control | Independent evidence |

| SH-17 | CONC-17 | VP-17 | VIEW-17 Operations | SRE | Telemetry and dependencies |

| SH-18 | CONC-18 | VP-18 | VIEW-18 Release | Platform | Independent promotion |

| SH-19 | CONC-19 | VP-19 | VIEW-19 Decision dependencies | Architecture governance | Rationale and impact |

| SH-20 | CONC-20 | VP-20 | VIEW-20 Transition | Architecture governance | Unknown current state and target |

### Cross-view correspondence rules

| Rule | Check | Evidence |

|---|---|---|

| CR-01 | Primary requirement component equals context component | Catalog comparison; semantic allocation review still needed |

| CR-02 | Exactly one target deployment allocation per component | Logical allocation only; conditional AKS is alternative |

| CR-03 | CMP-03 alone owns financial authority | Typed edge check; actual SQL grants and fencing require tests |

| Proposed CR-04 | Every integration contract has producer and consumer fixtures | Contract execution pending |

| Proposed CR-05 | Every physical node maps to inventory and region | No inventory supplied |

| Proposed CR-06 | Every release approval binds model digest, artifact, target and expiry | Trusted verifier pending |

### Architecture element catalog

| ID | Name | Kind | Owner / allocation |

|---|---|---|---|

| CMP-01 | BFF | component | Channel team |

| CMP-02 | Core | component | Payments |

| CMP-03 | SQL | component | DBA/Payments |

| CMP-04 | Redis | component | Payments |

| CMP-05 | Relay | component | Integration |

| CMP-06 | Bus | component | Integration |

| CMP-07 | Settlement | component | Settlement |

| CMP-08 | Reconciliation | component | Financial control |

| CMP-09 | Evidence | component | Audit |

| CMP-10 | Platform | component | Platform |

| CMP-11 | Recovery | component | Recovery |

| CMP-12 | Observability | component | SRE |

| BC-01 | Customer identity | context | Channel identity |

| BC-02 | Accounts | context | Payments |

| BC-03 | Payment initiation | context | Payments |

| BC-04 | Approval | context | Payments control |

| BC-05 | Posting and ledger | context | Payments |

| BC-06 | Balance projection | context | Payments |

| BC-07 | Integration relay | context | Integration |

| BC-08 | Transport | context | Integration |

| BC-09 | Settlement | context | Settlement |

| BC-10 | Reconciliation | context | Financial control |

| BC-11 | Audit custody | context | Audit |

| BC-12 | Fraud and risk | context | Risk |

| BC-13 | Notifications | context | Integration |

| BC-14 | Reporting | context | Payments reporting |

| BC-15 | Privacy lifecycle | context | Privacy control |

| BC-16 | Operational governance | context | Platform |

| BC-17 | Regional recovery | context | Recovery |

| BC-18 | Observability | context | SRE |

| IC-01 | CreateIntent | contract | Proposed; review |

| IC-02 | ApproveRevision | contract | Proposed; review |

| IC-03 | PostApproved | contract | Proposed; review |

| IC-04 | FundsCheck | contract | Proposed; review |

| IC-05 | BalanceChanged | contract | Proposed; review |

| IC-06 | CommittedObligation | contract | Proposed; review |

| IC-07 | PublishObligation | contract | Proposed; review |

| IC-08 | SettlementRequested | contract | Proposed; review |

| IC-09 | ProviderOutcome | contract | Proposed; review |

| IC-10 | JournalReceipt | contract | Proposed; review |

| IC-11 | ReconciliationManifest | contract | Proposed; review |

| IC-12 | RiskPolicyRevision | contract | Proposed; review |

| IC-13 | NotificationRequested | contract | Proposed; review |

| IC-14 | ReportingSnapshot | contract | Proposed; review |

| IC-15 | PrivacyGate | contract | Proposed; review |

| IC-16 | RecoveryApproval | contract | Proposed; review |

| IC-17 | WriterEpoch | contract | Proposed; review |

| IC-18 | ReleaseTelemetry | contract | Proposed; review |

| SYS-01 | Banking payment cell | system | Proposed; review |

| ACT-01 | Customer | actor | Proposed; review |

| ACT-02 | Checker | actor | Proposed; review |

| ACT-03 | External provider | actor | Proposed; review |

| ACT-04 | Independent financial control | actor | Proposed; review |

| MOD-01 | Intake | module | Proposed; review |

| MOD-02 | Approval | module | Proposed; review |

| MOD-03 | Posting port | module | Proposed; review |

| MOD-04 | SQL adapter | module | Proposed; review |

| DS-01 | Authoritative SQL journal | store | Proposed; review |

| DS-02 | Derived cache | store | Proposed; review |

| DS-03 | Protected evidence | store | Proposed; review |

| TB-01 | Channel trust | boundary | Proposed; review |

| TB-02 | Private workload trust | boundary | Proposed; review |

| TB-03 | Independent custody | boundary | Proposed; review |

| ID-01 | Core principal | identity | Proposed; review |

| ID-02 | Reconciliation principal | identity | Proposed; review |

| ID-03 | Delivery principal | identity | Proposed; review |

| INF-01 | Private hub/spoke and DNS | infrastructure | Proposed; review |

| INF-02 | Entra ID | infrastructure | Proposed; review |

| INF-03 | Key Vault | infrastructure | Proposed; review |

| INF-04 | External exclusive writer authority | infrastructure | Proposed; review |

| INF-05 | Fenced standby | infrastructure | Proposed; review |

| INF-06 | Artifact registry | infrastructure | Proposed; review |

| INF-07 | ACA environment | infrastructure | Proposed; review |

| INF-08 | Conditional AKS alternative | infrastructure | Proposed; review |

| DU-01 | BFF | deployment | CMP-01 |

| DU-02 | Core | deployment | CMP-02 |

| DU-03 | SQL MI or VM | deployment | CMP-03 |

| DU-04 | Managed Redis | deployment | CMP-04 |

| DU-05 | Relay | deployment | CMP-05 |

| DU-06 | Service Bus | deployment | CMP-06 |

| DU-07 | Worker | deployment | CMP-07 |

| DU-08 | Reconciler | deployment | CMP-08 |

| DU-09 | Protected Storage | deployment | CMP-09 |

| DU-10 | Platform | deployment | CMP-10 |

| DU-11 | Recovery | deployment | CMP-11 |

| DU-12 | Monitor | deployment | CMP-12 |

### Relationship catalog

| ID | Source | Target | Semantics |

|---|---|---|---|

| AR-001 | CMP-01 | CMP-02 | depends_on |

| AR-002 | CMP-02 | CMP-03 | depends_on |

| AR-003 | CMP-02 | CMP-04 | depends_on |

| AR-004 | CMP-05 | CMP-03 | depends_on |

| AR-005 | CMP-05 | CMP-06 | depends_on |

| AR-006 | CMP-07 | CMP-03 | depends_on |

| AR-007 | CMP-07 | CMP-06 | depends_on |

| AR-008 | CMP-08 | CMP-03 | depends_on |

| AR-009 | CMP-08 | CMP-09 | depends_on |

| AR-010 | CMP-11 | CMP-03 | depends_on |

| AR-011 | BC-01 | CMP-01 | allocated_to |

| AR-012 | BC-02 | CMP-03 | allocated_to |

| AR-013 | BC-03 | CMP-02 | allocated_to |

| AR-014 | BC-04 | CMP-03 | allocated_to |

| AR-015 | BC-05 | CMP-03 | allocated_to |

| AR-016 | BC-06 | CMP-04 | allocated_to |

| AR-017 | BC-07 | CMP-05 | allocated_to |

| AR-018 | BC-08 | CMP-06 | allocated_to |

| AR-019 | BC-09 | CMP-07 | allocated_to |

| AR-020 | BC-10 | CMP-08 | allocated_to |

| AR-021 | BC-11 | CMP-09 | allocated_to |

| AR-022 | BC-12 | CMP-02 | allocated_to |

| AR-023 | BC-13 | CMP-06 | allocated_to |

| AR-024 | BC-14 | CMP-04 | allocated_to |

| AR-025 | BC-15 | CMP-11 | allocated_to |

| AR-026 | BC-16 | CMP-10 | allocated_to |

| AR-027 | BC-17 | CMP-11 | allocated_to |

| AR-028 | BC-18 | CMP-12 | allocated_to |

| REL-01 | BC-01 | BC-03 | context_information |

| REL-02 | BC-03 | BC-04 | context_information |

| REL-03 | BC-04 | BC-05 | context_information |

| REL-04 | BC-02 | BC-05 | context_information |

| REL-05 | BC-05 | BC-06 | context_information |

| REL-06 | BC-05 | BC-07 | context_information |

| REL-07 | BC-07 | BC-08 | context_information |

| REL-08 | BC-08 | BC-09 | context_information |

| REL-09 | BC-09 | BC-10 | context_information |

| REL-10 | BC-05 | BC-10 | context_information |

| REL-11 | BC-10 | BC-11 | context_information |

| REL-12 | BC-12 | BC-05 | context_information |

| REL-13 | BC-08 | BC-13 | context_information |

| REL-14 | BC-06 | BC-14 | context_information |

| REL-15 | BC-15 | BC-17 | context_information |

| REL-16 | BC-16 | BC-17 | context_information |

| REL-17 | BC-17 | BC-05 | context_information |

| REL-18 | BC-16 | BC-18 | context_information |

| AR-047 | CMP-01 | DU-01 | deployed_as |

| AR-048 | CMP-02 | DU-02 | deployed_as |

| AR-049 | CMP-03 | DU-03 | deployed_as |

| AR-050 | CMP-04 | DU-04 | deployed_as |

| AR-051 | CMP-05 | DU-05 | deployed_as |

| AR-052 | CMP-06 | DU-06 | deployed_as |

| AR-053 | CMP-07 | DU-07 | deployed_as |

| AR-054 | CMP-08 | DU-08 | deployed_as |

| AR-055 | CMP-09 | DU-09 | deployed_as |

| AR-056 | CMP-10 | DU-10 | deployed_as |

| AR-057 | CMP-11 | DU-11 | deployed_as |

| AR-058 | CMP-12 | DU-12 | deployed_as |

| AR-059 | ACT-01 | CMP-01 | request |

| AR-060 | ACT-02 | CMP-01 | approval |

| AR-061 | CMP-03 | DS-01 | financial_authority |

| AR-062 | CMP-04 | DS-02 | derived_projection |

| AR-063 | CMP-09 | DS-03 | custody |

| AR-064 | CMP-07 | ACT-03 | provider_call |

| AR-065 | ACT-04 | CMP-08 | review |

| AR-066 | CMP-11 | INF-04 | fence |

| AR-067 | INF-04 | INF-05 | exclusive_activation |

| AR-068 | ID-01 | CMP-02 | identity |

| AR-069 | ID-02 | CMP-08 | identity |

| AR-070 | ID-03 | CMP-10 | identity |

| AR-071 | MOD-01 | MOD-02 | local_call |

| AR-072 | MOD-02 | MOD-03 | local_call |

| AR-073 | MOD-04 | MOD-03 | implements |

| AR-074 | MOD-04 | CMP-03 | procedure_call |

| AR-075 | CMP-10 | INF-06 | promotion |

| AR-076 | CMP-10 | INF-01 | provision |

| AR-077 | CMP-02 | INF-07 | host_candidate |

| AR-078 | CMP-07 | INF-08 | conditional_alternative |

| AR-079 | CMP-01 | INF-02 | token_validation |

| AR-080 | CMP-02 | INF-03 | key_access |

## 03 — Capability comparison matrices

| Framework / notation | Primary use | Strength | Limitation |

|---|---|---|---|

| ISO 42010 | Description concepts and correspondence | Stakeholder concerns and rationale | Not a diagram notation |

| 4+1 | Logical, process, development, physical plus scenarios | Multiple complementary perspectives | Needs explicit modern security/data views |

| SEI Views and Beyond | Module, C&C, allocation and supporting documentation | Rich relationship semantics | Requires tailoring |

| C4 | Context, container, component, code | Accessible progressive zoom | Not complete governance or transaction semantics |

| UML | Behavioral and structural models | Precise state and interaction representation | Can be verbose |

| ArchiMate | Enterprise business/application/technology relationships | Cross-layer portfolio | Learning and tooling overhead |

| arc42 | Documentation structure | Rationale, risks, quality and runtime in one template | Not a canonical graph schema |

| ADL | Formal architecture syntax/semantics | Analysis of defined properties | Tool-specific expressiveness |

| Mermaid | Lightweight text diagrams | Easy Markdown integration | Layout and syntax vary by renderer |

| PlantUML | UML and deployment | Rich diagram vocabulary | Rendering dependencies |

| Structurizr DSL | C4 model and generated views | Reuse elements and relationships | Requires model discipline and toolchain |

| UML diagram | Use when | Avoid when |

|---|---|---|

| Component | Interfaces and responsibilities matter | Context alone suffices |

| Package | Static dependency enforcement | Showing runtime call order |

| Class | Aggregate/value object semantics | Documenting every DTO |

| Sequence | Ordering, failure and transaction interactions | Static ownership only |

| Activity | Branches, parallel business steps | Simple linear flow |

| State machine | Legal transitions and guards | Stateless query |

| Deployment | Execution nodes, network and failure domains | Pure domain discussion |

Enterprise architecture links business capability and value streams to applications, data and technology. Use ArchiMate concepts where cross-portfolio dependencies matter; avoid forcing all runtime sequences into enterprise notation. C4 landscape shows multiple systems; context zooms to one system; container zooms to deployable/runtime or storage units; component zooms inside one container; code view is optional and useful only for complex implementation. Dynamic diagrams describe selected interactions; deployment diagrams map instances to nodes and environments.

## 04 — Decision trees and selection criteria
```mermaid
flowchart TD
 A[What decision must the audience make?] --> B{Business scope?}
 B -->|Yes| C[Landscape or capability map]
 B -->|No| D{Runtime behavior?}
 D -->|Yes| E[Sequence or state machine]
 D -->|No| F{Physical allocation?}
 F -->|Yes| G[Deployment and trust view]
 F -->|No| H[Module or component view]
 C --> I[Link stable IDs and rationale]
 E --> I
 G --> I
 H --> I
 I --> J[Check correspondence and review]
```
Choose the least detailed view that answers the concern. A financial control reviewer needs commit and reconciliation evidence, not every class. A network reviewer needs routes, DNS and endpoint policy, not a domain class diagram. If a view introduces a new element, register it first; if an existing ID changes meaning, open a versioned change request. A new diagram is not approval to deploy a new service.

## 05 — Practical implementation examples and integrated laboratories

### Twenty-view architecture portfolio (P)
The following generated graph projections are deliberately compact. Edges represent the typed relationships shown, not inferred network routes. The additional behavioral diagrams in section 06 specify ordering and failure semantics. All views are proposed; current physical state is unknown.

#### VIEW-01 — Landscape

Concern: System scope and external actors. Owner: Enterprise architect.

```mermaid
flowchart LR
  SYS_01["SYS-01 Banking payment cell"]
  ACT_01["ACT-01 Customer"]
  ACT_02["ACT-02 Checker"]
  ACT_03["ACT-03 External provider"]
  ACT_04["ACT-04 Independent financial control"]
  CMP_01["CMP-01 BFF"]
  CMP_07["CMP-07 Settlement"]
  CMP_08["CMP-08 Reconciliation"]
  ACT_01 -->|request| CMP_01
  ACT_02 -->|approval| CMP_01
  CMP_07 -->|provider_call| ACT_03
  ACT_04 -->|review| CMP_08
```

#### VIEW-02 — Capability and value stream

Concern: Payment value and accountability. Owner: Business owner.

```mermaid
flowchart LR
  BC_03["BC-03 Payment initiation"]
  BC_04["BC-04 Approval"]
  BC_05["BC-05 Posting and ledger"]
  BC_09["BC-09 Settlement"]
  BC_10["BC-10 Reconciliation"]
  BC_03 -->|context_information| BC_04
  BC_04 -->|context_information| BC_05
  BC_09 -->|context_information| BC_10
  BC_05 -->|context_information| BC_10
```

#### VIEW-03 — C4 context

Concern: External interfaces. Owner: Solution architect.

```mermaid
flowchart LR
  ACT_01["ACT-01 Customer"]
  ACT_02["ACT-02 Checker"]
  ACT_03["ACT-03 External provider"]
  ACT_04["ACT-04 Independent financial control"]
  SYS_01["SYS-01 Banking payment cell"]
  CMP_01["CMP-01 BFF"]
  CMP_07["CMP-07 Settlement"]
  CMP_08["CMP-08 Reconciliation"]
  ACT_01 -->|request| CMP_01
  ACT_02 -->|approval| CMP_01
  CMP_07 -->|provider_call| ACT_03
  ACT_04 -->|review| CMP_08
```

#### VIEW-04 — C4 container

Concern: Execution and storage boundaries. Owner: Solution architect.

```mermaid
flowchart LR
  CMP_01["CMP-01 BFF"]
  CMP_02["CMP-02 Core"]
  CMP_03["CMP-03 SQL"]
  CMP_04["CMP-04 Redis"]
  CMP_05["CMP-05 Relay"]
  CMP_06["CMP-06 Bus"]
  CMP_07["CMP-07 Settlement"]
  CMP_08["CMP-08 Reconciliation"]
  CMP_09["CMP-09 Evidence"]
  CMP_10["CMP-10 Platform"]
  CMP_11["CMP-11 Recovery"]
  CMP_12["CMP-12 Observability"]
  CMP_01 -->|depends_on| CMP_02
  CMP_02 -->|depends_on| CMP_03
  CMP_02 -->|depends_on| CMP_04
  CMP_05 -->|depends_on| CMP_03
  CMP_05 -->|depends_on| CMP_06
  CMP_07 -->|depends_on| CMP_03
  CMP_07 -->|depends_on| CMP_06
  CMP_08 -->|depends_on| CMP_03
  CMP_08 -->|depends_on| CMP_09
  CMP_11 -->|depends_on| CMP_03
```

#### VIEW-05 — C4 core component

Concern: Internal responsibilities. Owner: Payments.

```mermaid
flowchart LR
  CMP_02["CMP-02 Core"]
  MOD_01["MOD-01 Intake"]
  MOD_02["MOD-02 Approval"]
  MOD_03["MOD-03 Posting port"]
  MOD_04["MOD-04 SQL adapter"]
  CMP_03["CMP-03 SQL"]
  CMP_02 -->|depends_on| CMP_03
  MOD_01 -->|local_call| MOD_02
  MOD_02 -->|local_call| MOD_03
  MOD_04 -->|implements| MOD_03
  MOD_04 -->|procedure_call| CMP_03
```

#### VIEW-06 — Module dependency

Concern: Dependency inversion. Owner: Engineering.

```mermaid
flowchart LR
  MOD_01["MOD-01 Intake"]
  MOD_02["MOD-02 Approval"]
  MOD_03["MOD-03 Posting port"]
  MOD_04["MOD-04 SQL adapter"]
  CMP_03["CMP-03 SQL"]
  MOD_01 -->|local_call| MOD_02
  MOD_02 -->|local_call| MOD_03
  MOD_04 -->|implements| MOD_03
  MOD_04 -->|procedure_call| CMP_03
```

#### VIEW-07 — Bounded context

Concern: Semantic ownership. Owner: Domain owners.

```mermaid
flowchart LR
  BC_01["BC-01 Customer identity"]
  BC_02["BC-02 Accounts"]
  BC_03["BC-03 Payment initiation"]
  BC_04["BC-04 Approval"]
  BC_05["BC-05 Posting and ledger"]
  BC_06["BC-06 Balance projection"]
  BC_07["BC-07 Integration relay"]
  BC_08["BC-08 Transport"]
  BC_09["BC-09 Settlement"]
  BC_10["BC-10 Reconciliation"]
  BC_11["BC-11 Audit custody"]
  BC_12["BC-12 Fraud and risk"]
  BC_13["BC-13 Notifications"]
  BC_14["BC-14 Reporting"]
  BC_15["BC-15 Privacy lifecycle"]
  BC_16["BC-16 Operational governance"]
  BC_17["BC-17 Regional recovery"]
  BC_18["BC-18 Observability"]
  BC_01 -->|context_information| BC_03
  BC_03 -->|context_information| BC_04
  BC_04 -->|context_information| BC_05
  BC_02 -->|context_information| BC_05
  BC_05 -->|context_information| BC_06
  BC_05 -->|context_information| BC_07
  BC_07 -->|context_information| BC_08
  BC_08 -->|context_information| BC_09
  BC_09 -->|context_information| BC_10
  BC_05 -->|context_information| BC_10
  BC_10 -->|context_information| BC_11
  BC_12 -->|context_information| BC_05
  BC_08 -->|context_information| BC_13
  BC_06 -->|context_information| BC_14
  BC_15 -->|context_information| BC_17
  BC_16 -->|context_information| BC_17
  BC_17 -->|context_information| BC_05
  BC_16 -->|context_information| BC_18
```

#### VIEW-08 — Payment sequence

Concern: Approval and posting order. Owner: Payments.

```mermaid
flowchart LR
  ACT_01["ACT-01 Customer"]
  ACT_02["ACT-02 Checker"]
  CMP_01["CMP-01 BFF"]
  CMP_02["CMP-02 Core"]
  CMP_03["CMP-03 SQL"]
  CMP_01 -->|depends_on| CMP_02
  CMP_02 -->|depends_on| CMP_03
  ACT_01 -->|request| CMP_01
  ACT_02 -->|approval| CMP_01
```

#### VIEW-09 — Atomic transaction

Concern: Financial integrity. Owner: DBA.

```mermaid
flowchart LR
  CMP_02["CMP-02 Core"]
  CMP_03["CMP-03 SQL"]
  DS_01["DS-01 Authoritative SQL journal"]
  CMP_02 -->|depends_on| CMP_03
  CMP_03 -->|financial_authority| DS_01
```

#### VIEW-10 — Integration

Concern: Durable obligations. Owner: Integration.

```mermaid
flowchart LR
  CMP_03["CMP-03 SQL"]
  CMP_05["CMP-05 Relay"]
  CMP_06["CMP-06 Bus"]
  CMP_07["CMP-07 Settlement"]
  ACT_03["ACT-03 External provider"]
  CMP_05 -->|depends_on| CMP_03
  CMP_05 -->|depends_on| CMP_06
  CMP_07 -->|depends_on| CMP_03
  CMP_07 -->|depends_on| CMP_06
  CMP_07 -->|provider_call| ACT_03
```

#### VIEW-11 — Data authority

Concern: Authoritative versus derived. Owner: Data steward.

```mermaid
flowchart LR
  CMP_03["CMP-03 SQL"]
  DS_01["DS-01 Authoritative SQL journal"]
  CMP_04["CMP-04 Redis"]
  DS_02["DS-02 Derived cache"]
  CMP_09["CMP-09 Evidence"]
  DS_03["DS-03 Protected evidence"]
  CMP_03 -->|financial_authority| DS_01
  CMP_04 -->|derived_projection| DS_02
  CMP_09 -->|custody| DS_03
```

#### VIEW-12 — Identity and trust

Concern: Least privilege. Owner: Security.

```mermaid
flowchart LR
  ID_01["ID-01 Core principal"]
  ID_02["ID-02 Reconciliation principal"]
  ID_03["ID-03 Delivery principal"]
  CMP_01["CMP-01 BFF"]
  CMP_02["CMP-02 Core"]
  CMP_08["CMP-08 Reconciliation"]
  CMP_10["CMP-10 Platform"]
  INF_02["INF-02 Entra ID"]
  INF_03["INF-03 Key Vault"]
  TB_01["TB-01 Channel trust"]
  TB_02["TB-02 Private workload trust"]
  TB_03["TB-03 Independent custody"]
  CMP_01 -->|depends_on| CMP_02
  ID_01 -->|identity| CMP_02
  ID_02 -->|identity| CMP_08
  ID_03 -->|identity| CMP_10
  CMP_01 -->|token_validation| INF_02
  CMP_02 -->|key_access| INF_03
```

#### VIEW-13 — Private network

Concern: Private routes and DNS. Owner: Network.

```mermaid
flowchart LR
  INF_01["INF-01 Private hub/spoke and DNS"]
  CMP_10["CMP-10 Platform"]
  CMP_02["CMP-02 Core"]
  CMP_03["CMP-03 SQL"]
  CMP_04["CMP-04 Redis"]
  CMP_06["CMP-06 Bus"]
  CMP_02 -->|depends_on| CMP_03
  CMP_02 -->|depends_on| CMP_04
  CMP_10 -->|provision| INF_01
```

#### VIEW-14 — Deployment

Concern: Hosting and alternatives. Owner: Platform.

```mermaid
flowchart LR
  CMP_02["CMP-02 Core"]
  CMP_07["CMP-07 Settlement"]
  INF_07["INF-07 ACA environment"]
  INF_08["INF-08 Conditional AKS alternative"]
  DU_01["DU-01 BFF"]
  DU_02["DU-02 Core"]
  DU_03["DU-03 SQL MI or VM"]
  DU_04["DU-04 Managed Redis"]
  DU_05["DU-05 Relay"]
  DU_06["DU-06 Service Bus"]
  DU_07["DU-07 Worker"]
  DU_08["DU-08 Reconciler"]
  DU_09["DU-09 Protected Storage"]
  DU_10["DU-10 Platform"]
  DU_11["DU-11 Recovery"]
  DU_12["DU-12 Monitor"]
  CMP_02 -->|deployed_as| DU_02
  CMP_07 -->|deployed_as| DU_07
  CMP_02 -->|host_candidate| INF_07
  CMP_07 -->|conditional_alternative| INF_08
```

#### VIEW-15 — Recovery

Concern: Exclusive writer. Owner: Recovery.

```mermaid
flowchart LR
  CMP_11["CMP-11 Recovery"]
  CMP_03["CMP-03 SQL"]
  INF_04["INF-04 External exclusive writer authority"]
  INF_05["INF-05 Fenced standby"]
  CMP_11 -->|depends_on| CMP_03
  CMP_11 -->|fence| INF_04
  INF_04 -->|exclusive_activation| INF_05
```

#### VIEW-16 — Reconciliation

Concern: Independent evidence. Owner: Financial control.

```mermaid
flowchart LR
  ACT_04["ACT-04 Independent financial control"]
  CMP_08["CMP-08 Reconciliation"]
  CMP_03["CMP-03 SQL"]
  CMP_09["CMP-09 Evidence"]
  DS_03["DS-03 Protected evidence"]
  CMP_08 -->|depends_on| CMP_03
  CMP_08 -->|depends_on| CMP_09
  CMP_09 -->|custody| DS_03
  ACT_04 -->|review| CMP_08
```

#### VIEW-17 — Operations

Concern: Telemetry and dependencies. Owner: SRE.

```mermaid
flowchart LR
  CMP_12["CMP-12 Observability"]
  CMP_02["CMP-02 Core"]
  CMP_03["CMP-03 SQL"]
  CMP_06["CMP-06 Bus"]
  CMP_02 -->|depends_on| CMP_03
```

#### VIEW-18 — Release

Concern: Independent promotion. Owner: Platform.

```mermaid
flowchart LR
  ID_03["ID-03 Delivery principal"]
  CMP_10["CMP-10 Platform"]
  INF_06["INF-06 Artifact registry"]
  INF_01["INF-01 Private hub/spoke and DNS"]
  ID_03 -->|identity| CMP_10
  CMP_10 -->|promotion| INF_06
  CMP_10 -->|provision| INF_01
```

#### VIEW-19 — Decision dependencies

Concern: Rationale and impact. Owner: Architecture governance.

```mermaid
flowchart TD
  ADR_ARCH_001["ADR-ARCH-001"]
  ADR_ARCH_002["ADR-ARCH-002"]
  ADR_ARCH_002 --> ADR_ARCH_001
  ADR_ARCH_003["ADR-ARCH-003"]
  ADR_ARCH_003 --> ADR_ARCH_001
  ADR_ARCH_003 --> ADR_ARCH_002
  ADR_ARCH_003 --> ADR_CLOUD_001
  ADR_ARCH_003 --> ADR_CLOUD_006
  ADR_ARCH_003 --> ADR_CLOUD_007
  ADR_ARCH_003 --> ADR_CLOUD_013
  ADR_ARCH_003 --> ADR_CLOUD_010
  ADR_ARCH_003 --> ADR_CLOUD_005
  ADR_ARCH_003 --> ADR_CLOUD_003
  ADR_ARCH_003 --> ADR_CLOUD_014
  ADR_ARCH_003 --> ADR_CLOUD_008
  ADR_ARCH_003 --> ADR_CLOUD_009
  ADR_ARCH_003 --> ADR_CLOUD_002
  ADR_ARCH_003 --> ADR_CLOUD_004
  ADR_ARCH_003 --> ADR_CLOUD_012
  ADR_ARCH_003 --> ADR_CLOUD_015
  ADR_ARCH_003 --> ADR_CLOUD_011
  ADR_ARCH_004["ADR-ARCH-004"]
  ADR_ARCH_004 --> ADR_ARCH_002
  ADR_ARCH_004 --> ADR_ARCH_003
  ADR_ARCH_005["ADR-ARCH-005"]
  ADR_ARCH_005 --> ADR_ARCH_001
  ADR_ARCH_005 --> ADR_ARCH_002
  ADR_ARCH_005 --> ADR_ARCH_003
  ADR_ARCH_005 --> ADR_ARCH_004
  ADR_CLOUD_001["ADR-CLOUD-001"]
  ADR_CLOUD_002["ADR-CLOUD-002"]
  ADR_CLOUD_003["ADR-CLOUD-003"]
  ADR_CLOUD_004["ADR-CLOUD-004"]
  ADR_CLOUD_005["ADR-CLOUD-005"]
  ADR_CLOUD_006["ADR-CLOUD-006"]
  ADR_CLOUD_007["ADR-CLOUD-007"]
  ADR_CLOUD_008["ADR-CLOUD-008"]
  ADR_CLOUD_009["ADR-CLOUD-009"]
  ADR_CLOUD_010["ADR-CLOUD-010"]
  ADR_CLOUD_011["ADR-CLOUD-011"]
  ADR_CLOUD_012["ADR-CLOUD-012"]
  ADR_CLOUD_013["ADR-CLOUD-013"]
  ADR_CLOUD_014["ADR-CLOUD-014"]
  ADR_CLOUD_015["ADR-CLOUD-015"]
  ADR_SEC_001["ADR-SEC-001"]
  ADR_SEC_002["ADR-SEC-002"]
  ADR_SEC_003["ADR-SEC-003"]
  ADR_SEC_004["ADR-SEC-004"]
  ADR_SEC_005["ADR-SEC-005"]
  ADR_SEC_006["ADR-SEC-006"]
  ADR_SEC_007["ADR-SEC-007"]
  ADR_SEC_008["ADR-SEC-008"]
  ADR_SEC_009["ADR-SEC-009"]
  ADR_SEC_010["ADR-SEC-010"]
  ADR_SEC_011["ADR-SEC-011"]
  ADR_SEC_012["ADR-SEC-012"]
  ADR_SEC_013["ADR-SEC-013"]
  ADR_SEC_014["ADR-SEC-014"]
  ADR_SEC_015["ADR-SEC-015"]
```

#### VIEW-20 — Transition

Concern: Unknown current state and target. Owner: Architecture governance.

```mermaid
flowchart LR
  SYS_01["SYS-01 Banking payment cell"]
  CMP_10["CMP-10 Platform"]
  INF_07["INF-07 ACA environment"]
  INF_05["INF-05 Fenced standby"]
```

### Notation and repository examples
PlantUML sequence excerpt (not rendered):
```plantuml
@startuml
actor Checker
participant Core
 database SQL
Checker -> Core: Approve revision
Core -> SQL: Execute scoped procedure
SQL --> Core: Durable receipt or explicit rejection
Core --> Checker: Outcome
@enduml
```
Structurizr DSL excerpt (not compiled):
```text
workspace "Banking" "Proposed" {
 model {
  customer = person "Customer"
  bank = softwareSystem "Banking cell" {
   core = container "Financial core" "Payment commands" ".NET 10"
   sql = container "SQL authority" "Journal and grants" "SQL Server"
  }
  customer -> core "Submit payment" "HTTPS"
  core -> sql "Scoped procedure" "TDS/TLS"
 }
 views {
  container bank "Containers" { include *; autoLayout lr }
 }
}
```
The DSL is illustrative; production generation must use stable identifiers, escaping and validated syntax. arc42 outline: introduction/goals; constraints; context/scope; solution strategy; building blocks; runtime; deployment; cross-cutting concepts; decisions; quality requirements; risks/debt; glossary. Link canonical IDs rather than duplicating catalog rows.

Repository layout: `model/architecture.json`, `schemas/model.schema.json`, `views/generated/`, `adr/`, `tests/`, `evidence/manifest.json`, `CODEOWNERS`. Generated files must not be hand edited. YAML can be a human-friendly input only if round-trip semantics are defined; JSON is the canonical interchange here. Minimal schema excerpt (not exhaustive):
```json
{"$schema":"https://json-schema.org/draft/2020-12/schema","type":"object","required":["version","elements","relationships","views"],"properties":{"elements":{"type":"array","items":{"type":"object","required":["id","name","kind","status"]}},"relationships":{"type":"array","items":{"type":"object","required":["id","source","target","kind"]}}}}
```
JSON Schema validates shape; graph checks validate referential rules. Neither proves semantic correctness. A generator can iterate view element IDs and edge IDs, resolve labels from the model and emit Mermaid; use a trusted escaping routine before rendering untrusted labels. Bind generated output to model SHA-256 and generator version. GitHub Actions or Azure DevOps should run the validator, compare generated outputs, require independent review and publish only immutable artifacts. Example CI step: `python3 validate-architecture-description.py`; a successful structural check must not authorize release. Require pinned actions, protected environments and externally governed approval.

### Integrated laboratories

- LAB-01: Reproduce Landscape from the JSON view selection. Inspect system scope and external actors, verify IDs and relationship semantics with Enterprise architect, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-02: Reproduce Capability and value stream from the JSON view selection. Inspect payment value and accountability, verify IDs and relationship semantics with Business owner, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-03: Reproduce C4 context from the JSON view selection. Inspect external interfaces, verify IDs and relationship semantics with Solution architect, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-04: Reproduce C4 container from the JSON view selection. Inspect execution and storage boundaries, verify IDs and relationship semantics with Solution architect, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-05: Reproduce C4 core component from the JSON view selection. Inspect internal responsibilities, verify IDs and relationship semantics with Payments, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-06: Reproduce Module dependency from the JSON view selection. Inspect dependency inversion, verify IDs and relationship semantics with Engineering, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-07: Reproduce Bounded context from the JSON view selection. Inspect semantic ownership, verify IDs and relationship semantics with Domain owners, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-08: Reproduce Payment sequence from the JSON view selection. Inspect approval and posting order, verify IDs and relationship semantics with Payments, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-09: Reproduce Atomic transaction from the JSON view selection. Inspect financial integrity, verify IDs and relationship semantics with DBA, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-10: Reproduce Integration from the JSON view selection. Inspect durable obligations, verify IDs and relationship semantics with Integration, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-11: Reproduce Data authority from the JSON view selection. Inspect authoritative versus derived, verify IDs and relationship semantics with Data steward, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-12: Reproduce Identity and trust from the JSON view selection. Inspect least privilege, verify IDs and relationship semantics with Security, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-13: Reproduce Private network from the JSON view selection. Inspect private routes and dns, verify IDs and relationship semantics with Network, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-14: Reproduce Deployment from the JSON view selection. Inspect hosting and alternatives, verify IDs and relationship semantics with Platform, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-15: Reproduce Recovery from the JSON view selection. Inspect exclusive writer, verify IDs and relationship semantics with Recovery, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-16: Reproduce Reconciliation from the JSON view selection. Inspect independent evidence, verify IDs and relationship semantics with Financial control, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-17: Reproduce Operations from the JSON view selection. Inspect telemetry and dependencies, verify IDs and relationship semantics with SRE, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-18: Reproduce Release from the JSON view selection. Inspect independent promotion, verify IDs and relationship semantics with Platform, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-19: Reproduce Decision dependencies from the JSON view selection. Inspect rationale and impact, verify IDs and relationship semantics with Architecture governance, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.
- LAB-20: Reproduce Transition from the JSON view selection. Inspect unknown current state and target, verify IDs and relationship semantics with Architecture governance, record model digest and reviewer disposition. Negative fixture: remove a required element or alter an edge and confirm rejection. Expected evidence: reviewed view and test transcript; full lab not executed.

## 06 — Enterprise banking scenarios

### Payment sequence and atomic boundary
```mermaid
sequenceDiagram
 actor Maker
 actor Checker
 participant BFF
 participant Core
 participant SQL
 Maker->>BFF: Submit intent and idempotency key
 BFF->>Core: Tenant scoped request
 Core->>SQL: Create intent
 Checker->>BFF: Approve exact revision
 BFF->>Core: Approval command
 Core->>SQL: Validate current checker and revision
 Core->>SQL: Post via scoped procedure
 Note over SQL: One transaction: current grants, fence, proof, journal, balance, audit, outbox, receipt
 SQL-->>Core: Commit receipt or rejection
 Core-->>BFF: Explicit outcome
```
No remote call inside the financial transaction. SQL revalidates current grants, tenant and revision; maker and checker differ; approval proof consumed once; idempotency same key/same hash returns original receipt, changed hash rejects. Ledger entries immutable; reversal is a new balanced journal. Transaction-local epoch check is not a global fence. SQL authority remains exclusive even if two copies exist. C# 14/.NET 10 ASP.NET Core exposes a command port; EF Core may query projections, Microsoft.Data.SqlClient executes the authoritative procedure. Do not implement financial posting as independent SaveChanges calls. Example interface only:
```csharp
public interface IPostingPort
{
    Task<PostingReceipt> PostAsync(PostingCommand command, CancellationToken ct);
}
public sealed record PostingCommand(Guid TenantId, Guid ActorId, Guid IntentId, long Revision, string RequestKey, string RequestHash);
public sealed record PostingReceipt(Guid JournalId, long Epoch);
```
The adapter must bind typed parameters, enforce timeout and reconcile ambiguous commit before retry; interface does not prove authorization. SQL Server local baseline and Azure SQL Managed Instance candidate require compatibility and concurrency tests; SQL VM fallback remains conditional.

### Durable integration and independent control
```mermaid
sequenceDiagram
 participant SQL
 participant Relay
 participant Bus
 participant Settlement
 participant Provider
 participant Recon
 participant Evidence
 Relay->>SQL: Lease committed outbox with CAS
 Relay->>Bus: Publish stable EventId
 Bus->>Settlement: At least once delivery
 Settlement->>SQL: Inbox and obligation effect atomically
 Settlement->>Provider: Stable provider operation identity
 alt Ambiguous outcome
 Settlement->>SQL: Record Unknown
 Recon->>Provider: Independent status inquiry
 else Confirmed outcome
 Settlement->>SQL: Record provider receipt
 end
 Recon->>SQL: Compare independent expected and actual receipts
 Recon->>Evidence: Append signed manifest via scoped custody
```
Broker duplicate detection is bounded, not durable financial idempotency. Provider confirmation differs from internal posting. Reconciliation cannot write ledger or approve its own evidence. Redis is derived only; stale projections cannot authorize posting. Separate audit custody from operational telemetry.

### Regional recovery
```mermaid
flowchart TD
 A[Primary writer] --> B[Freeze and drain]
 B --> C{Independent former writer exclusion?}
 C -->|No| D[Remain closed]
 C -->|Yes| E[Validate standby and new epoch]
 E --> F[Reconcile receipts and privacy lifecycle]
 F --> G{Independent approval?}
 G -->|No| D
 G -->|Yes| H[Canary then controlled reopen]
```
Failback is another migration with a higher epoch. A copied epoch row in two writable databases cannot fence a former writer. Recovery must validate keys, identities, private routes, provider obligations and independent receipts before reopening. RTO is business recovery, not SQL online time.

### Network and deployment narrative
Separate production/nonproduction hubs and routing domains; private endpoints/native SQL MI paths, private DNS, explicit public access restrictions and scoped identities. Entra ID maps issuer/subject to internal actor and business tenant. Key Vault uses separate workload identity; no secrets in diagrams. ACA is preferred candidate for BFF/core and workers; AKS only for justified workloads, not additive by default. Bicep primary; Terraform independently owned sandbox, never dual resource ownership. Staging address relocation to nonprod is proposed; verify actual IPAM. OpenTelemetry operational signals are derived; protected audit is separate. GitHub Actions OIDC or Azure DevOps WIF uses scoped deployment identity, immutable artifact digest, independent approval, target lock and fresh plan/what-if. Deployment lock is not financial writer fencing.

### Current / target / transition

| State | Evidence | Disposition |

|---|---|---|

| Current deployed inventory | Not supplied | Unknown; do not label target as current |

| Target | Phase 04/05/07 proposed records | Cohesive financial core and independent workloads |

| Transition 1 | Proposed | Inventory and reconcile actual routes, grants and resources |

| Transition 2 | Proposed | Compile canonical repo, isolated synthetic tests |

| Transition 3 | Proposed | Capacity, failover, privacy and reconciliation drills |

| Transition 4 | Proposed | Independent review and bounded canary only after gates |

## 07 — Performance, security and operations
All values below are inherited illustrative models, not measurements or approved objectives. Annotate the applicable views with these assumptions rather than hiding them in diagram labels.

| View | Model | Implication |

|---|---|---|

| Payment sequence | 1200 peak / 2000 stress rps; p95 250 ms proposed | Measure end-to-end including queue and SQL; no addition of percentiles as proof |

| Deployment | 24/39 balanced warm replicas; 33/52 rollout processes | Zone placement and surge must be tested |

| SQL authority | 239/300 peak reduced-pool model; 296/300 stress | 296/.8=370 modeled safe envelope; actual hold times unknown |

| Cache | 960 eligible reads/s, fallback 250/s | Shed/degrade 710/s while preserving writes |

| Integration | 66000 backlog, arrivals 240/s, capacity 350/s | 66000/(350−240)=600 s ideal drain; downstream bottleneck matters |

| Recovery | 157.4 min restore model; RPO 78 s | Conflicts with 120 min / 60 s examples; BIA unresolved |

| Operations | 468000 possible histogram series, 30 s scrape | 40.4352 billion samples/30 days; distinct from 50m budget |

| Finance | SGD 27807.46768/month, 30m requests, 3m reconciled payments | SGD .00926916/reconciled payment; no actual invoice |

Capacity annotations are scenario-specific: peak 1200×4ms=4.8 CPU cores, stress 8 cores; at .5 core per replica and 65% utilization, ceil(4.8/.325)=15 steady, ceil(8/.325)=25. Balanced three-zone capacity needs 24 and 39 respectively for instantaneous zone loss. Actual ACA or AKS placement and service-specific sizing are unverified. Independent serial availability example .9995×.9999×.9995≈99.8900%, not a service guarantee; common-mode failures invalidate independence. Telemetry cardinality must not include tenant, payment or customer IDs in metric labels. Use redacted traces and independent unsampled financial evidence.

## 08 — Best practices and anti-patterns

| Anti-pattern | Correction |

|---|---|

| Diagram-only architecture | Typed model plus rationale and evidence |

| One giant diagram | Concern-specific views with consistent IDs |

| C4 container equals Docker | Describe execution/storage boundary |

| Context equals service | Separate semantic and deployment allocations |

| Shared arrows for every relationship | Explicit dependency, flow, authority and allocation types |

| Target shown as deployed | State label and inventory evidence |

| SQL and Redis both authoritative | SQL alone financial authority |

| Two regional writers shown active | External exclusive fence and explicit standby |

| Observability treated as audit | Independent protected evidence custody |

| Green CI treated as approval | Evidence-bound independent decision |

| Duplicated hand-edited views | Generate from canonical model |

| Stale ADR mappings silently repaired | Versioned reviewed change request |

## 09 — Testing and validation
Local command: `python3 validate-architecture-description.py`. E: structural diagnostics empty; eleven negative fixtures passed; zero primary component/context allocation mismatches in supplied catalog. This is not proof of complete semantic correspondence. The validator checks selected edge types and required references, not arbitrary financial authority encoded in prose, actual compiled dependencies or runtime permissions. It does not validate every source hash at runtime, cryptographic approval, JSON Schema conformance, all contract schemas or diagram syntax. No Mermaid, PlantUML or Structurizr executable found on PATH; no rendering performed. C#, SQL, Bicep, Terraform and cloud execution not performed.

| Test | Expected evidence | Status |

|---|---|---|

| Duplicate element | Negative fixture rejects | E |

| Invalid endpoint | Negative fixture rejects | E |

| Missing component/context allocation | Negative fixtures reject | E |

| Missing contract | Negative fixture rejects | E |

| Missing view/concern | Negative fixtures reject | E |

| Forbidden financial authority | Negative fixture rejects | E |

| Contradictory deployment | Negative fixture rejects | E |

| Missing view element/correspondence | Negative fixtures reject | E |

| Actual dependency graph | Compiled NetArchTest or ArchUnitNET results | U |

| Financial atomicity | xUnit/Testcontainers SQL fault and concurrency tests | U |

| Contract compatibility | Producer/consumer fixtures | U |

| Recovery and network | Independent drill receipts | U |

| Performance | k6/BenchmarkDotNet results and workload manifest | U |

### Requirement traceability projection
Original requirement IDs and original ADR/control arrays are retained in JSON. The following is a primary allocation projection, not exhaustive coverage.

| Requirement | Component | Context | Test | Evidence requirement |

|---|---|---|---|---|

| BR-01 | CMP-08 | BC-10 | RT-BR-01 | Expected versus actual manifest |

| BR-02 | CMP-02 | BC-03 | RT-BR-02 | Approved SLI definition |

| BR-03 | CMP-10 | BC-16 | RT-BR-03 | Independent decision receipt |

| FR-01 | CMP-02 | BC-03 | RT-FR-01 | Intent manifest |

| FR-02 | CMP-03 | BC-04 | RT-FR-02 | Approval and journal assertions |

| FR-03 | CMP-03 | BC-05 | RT-FR-03 | Independent SQL snapshot |

| FR-04 | CMP-03 | BC-02 | RT-FR-04 | Expected ID manifest |

| FR-05 | CMP-05 | BC-07 | RT-FR-05 | Broker and SQL receipts |

| FR-06 | CMP-07 | BC-09 | RT-FR-06 | Independent provider statement |

| FR-07 | CMP-03 | BC-05 | RT-FR-07 | Before/after journal digest |

| FR-08 | CMP-11 | BC-17 | RT-FR-08 | Independent exclusion proof |

| CON-01 | CMP-03 | BC-02 | RT-CON-01 | Authority matrix |

| CON-02 | CMP-10 | BC-16 | RT-CON-02 | DNS TCP TLS and grant report |

| CON-03 | CMP-10 | BC-16 | RT-CON-03 | Ownership manifest |

| CON-04 | CMP-09 | BC-11 | RT-CON-04 | Custody receipts |

| IF-01 | CMP-01 | BC-01 | RT-IF-01 | Version matrix |

| IF-02 | CMP-06 | BC-08 | RT-IF-02 | Consumer receipts |

| IF-03 | CMP-07 | BC-09 | RT-IF-03 | Provider receipt |

| DATA-01 | CMP-03 | BC-05 | RT-DATA-01 | Independent query results |

| DATA-02 | CMP-11 | BC-15 | RT-DATA-02 | Receipt inventory |

| DATA-03 | CMP-11 | BC-15 | RT-DATA-03 | Key version transcript |

| OPS-01 | CMP-10 | BC-16 | RT-OPS-01 | Signed promotion receipt |

| OPS-02 | CMP-12 | BC-18 | RT-OPS-02 | Alert timeline |

| OPS-03 | CMP-10 | BC-16 | RT-OPS-03 | Applicability decision |

| OPS-04 | CMP-10 | BC-16 | RT-OPS-04 | Raw workload results |

| ASM-01 | CMP-10 | BC-16 | RT-ASM-01 | Approved assumption record |

| ASM-02 | CMP-10 | BC-16 | RT-ASM-02 | Approved assumption record |

| ASM-03 | CMP-10 | BC-16 | RT-ASM-03 | Approved assumption record |

| QR-01 | CMP-02 | BC-03 | RT-QR-01 | Open-loop k6 / raw histogram and outcome counts |

| QR-02 | CMP-02 | BC-03 | RT-QR-02 | Stress run / offered vs admitted and SQL waits |

| QR-03 | CMP-03 | BC-02 | RT-QR-03 | Connection inventory and load report |

| QR-04 | CMP-04 | BC-06 | RT-QR-04 | Fault run / SQL and rejection counters |

| QR-05 | CMP-10 | BC-16 | RT-QR-05 | Zone drill / placement and latency |

| QR-06 | CMP-07 | BC-09 | RT-QR-06 | Independent obligation manifest |

| QR-07 | CMP-11 | BC-15 | RT-QR-07 | Timed recovery and reconciliation report |

| QR-08 | CMP-11 | BC-15 | RT-QR-08 | Expected versus recovered ID manifest |

| QR-09 | CMP-03 | BC-02 | RT-QR-09 | Race tests and journal assertions |

| QR-10 | CMP-03 | BC-02 | RT-QR-10 | Positive and negative principal tests |

| QR-11 | CMP-03 | BC-04 | RT-QR-11 | Race and replay tests |

| QR-12 | CMP-03 | BC-02 | RT-QR-12 | Concurrent replay and expected manifest |

| QR-13 | CMP-03 | BC-05 | RT-QR-13 | Independent queries and fault injection |

| QR-14 | CMP-11 | BC-17 | RT-QR-14 | Independent former-writer exclusion test |

| QR-15 | CMP-02 | BC-03 | RT-QR-15 | Diff and dependency report |

| QR-16 | CMP-06 | BC-08 | RT-QR-16 | Version matrix contract tests |

| QR-17 | CMP-10 | BC-16 | RT-QR-17 | Seeded test logs |

| QR-18 | CMP-10 | BC-16 | RT-QR-18 | Independent verification manifest |

| QR-19 | CMP-12 | BC-18 | RT-QR-19 | Incident timeline and trace IDs |

| QR-20 | CMP-12 | BC-18 | RT-QR-20 | Sink scan and source inventory |

| QR-21 | CMP-09 | BC-11 | RT-QR-21 | Failure drill and receipt manifest |

| QR-22 | CMP-10 | BC-16 | RT-QR-22 | Actual and amortized ledger separately |

| QR-23 | CMP-01 | BC-01 | RT-QR-23 | Manual and automated accessibility report |

| QR-24 | CMP-11 | BC-15 | RT-QR-24 | Independent restore receipts |

| QR-25 | CMP-08 | BC-10 | RT-QR-25 | Provider and SQL reconciliation |

| QR-26 | CMP-10 | BC-16 | RT-QR-26 | Release timeline and invariant tests |

| QR-27 | CMP-10 | BC-16 | RT-QR-27 | DNS TCP TLS and authorization reports |

| QR-28 | CMP-12 | BC-18 | RT-QR-28 | Series inventory and billing export |

| QR-29 | CMP-03 | BC-02 | RT-QR-29 | Feature matrix and integration results |

| QR-30 | CMP-10 | BC-16 | RT-QR-30 | Independent negative tests |

| QR-31 | CMP-10 | BC-16 | RT-QR-31 | Meter and emissions-factor provenance |

| QR-32 | CMP-11 | BC-15 | RT-QR-32 | Rotation and restore transcript |

| SEC-001 | CMP-10 | BC-16 | RT-SEC-001 | EV-001: Reviewed model (pending) |

| SEC-002 | CMP-01 | BC-01 | RT-SEC-002 | EV-002: Issuer and API logs (pending) |

| SEC-003 | CMP-03 | BC-02 | RT-SEC-003 | EV-003: SQL and API tests (pending) |

| SEC-004 | CMP-03 | BC-04 | RT-SEC-004 | EV-004: Journal assertions (pending) |

| SEC-005 | CMP-01 | BC-01 | RT-SEC-005 | EV-005: Issuer test report (pending) |

| SEC-006 | CMP-01 | BC-01 | RT-SEC-006 | EV-006: Browser test report (pending) |

| SEC-007 | CMP-02 | BC-03 | RT-SEC-007 | EV-007: API test results (pending) |

| SEC-008 | CMP-10 | BC-16 | RT-SEC-008 | EV-008: Network evidence (pending) |

| SEC-009 | CMP-10 | BC-16 | RT-SEC-009 | EV-009: Crypto test report (pending) |

| SEC-010 | CMP-11 | BC-15 | RT-SEC-010 | EV-010: Restore transcript (pending) |

| SEC-011 | CMP-10 | BC-16 | RT-SEC-011 | EV-011: Resource logs (pending) |

| SEC-012 | CMP-03 | BC-02 | RT-SEC-012 | EV-012: SQL principal test (pending) |

| SEC-013 | CMP-10 | BC-16 | RT-SEC-013 | EV-013: Connectivity matrix (pending) |

| SEC-014 | CMP-10 | BC-16 | RT-SEC-014 | EV-014: Signature verification (pending) |

| SEC-015 | CMP-10 | BC-16 | RT-SEC-015 | EV-015: Admission logs (pending) |

| SEC-016 | CMP-11 | BC-15 | RT-SEC-016 | EV-016: Lifecycle evidence (pending) |

| SEC-017 | CMP-09 | BC-11 | RT-SEC-017 | EV-017: Audit manifest (pending) |

| SEC-018 | CMP-12 | BC-18 | RT-SEC-018 | EV-018: Alert timeline (pending) |

| SEC-019 | CMP-11 | BC-15 | RT-SEC-019 | EV-019: Action audit (pending) |

| SEC-020 | CMP-10 | BC-16 | RT-SEC-020 | EV-020: Signed CI manifest (pending) |

| SEC-021 | CMP-10 | BC-16 | RT-SEC-021 | EV-021: Release decision (pending) |

| SEC-022 | CMP-03 | BC-02 | RT-SEC-022 | EV-022: SQL race results (pending) |

| SEC-023 | CMP-05 | BC-07 | RT-SEC-023 | EV-023: Broker and SQL evidence (pending) |

| SEC-024 | CMP-04 | BC-06 | RT-SEC-024 | EV-024: Cache fault test (pending) |

| SEC-025 | CMP-11 | BC-15 | RT-SEC-025 | EV-025: Recovery evidence (pending) |

| SEC-026 | CMP-03 | BC-02 | RT-SEC-026 | EV-026: Independent query (pending) |

| SEC-027 | CMP-08 | BC-10 | RT-SEC-027 | EV-027: Provider simulator log (pending) |

| SEC-028 | CMP-12 | BC-18 | RT-SEC-028 | EV-028: Redaction report (pending) |

| SEC-029 | CMP-10 | BC-16 | RT-SEC-029 | EV-029: SBOM and review (pending) |

| SEC-030 | CMP-02 | BC-03 | RT-SEC-030 | EV-030: Load report (pending) |

### Inherited identifiers (O; unchanged)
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

## 10 — Production readiness checklist
- [ ] Domain experts approve semantics and context boundaries.
- [ ] Stakeholders approve concerns and viewpoint coverage.
- [ ] Actual inventory and deployment mapping independently verified.
- [ ] Every integration contract has compatible producer/consumer evidence.
- [ ] SQL financial invariants, current grants, tenant and maker-checker tests executed.
- [ ] Exclusive former-writer exclusion independently demonstrated.
- [ ] Settlement ambiguity and independent reconciliation verified.
- [ ] Private network, DNS, TLS and negative authorization verified separately.
- [ ] Capacity, cache fallback, backlog and recovery targets measured and approved.
- [ ] Evidence custody, privacy restore and telemetry scope validated.
- [ ] Model and artifact digest bound to trusted independent approval.
- [ ] D01–D16 and GAP-A01–A13 reviewed; no silent closure.
- [ ] Diagram rendering, accessibility and classification reviewed.
- [ ] Documentation drift and source change monitoring established.

## 11 — Architecture Decision Record — ADR-ARCH-006
Status: Proposed. Owner: architecture governance lead (candidate). Scope: synthetic banking architecture description. Context: Guides 01–05 provide proposed requirements, components, contexts and partial ADR mappings; disconnected diagrams risk contradictions. Decision: maintain a versioned typed canonical model with stakeholder-specific views, explicit correspondence rules, generated projections and human-authored rationale. Preserve inherited identifiers and source hashes; record unresolved mappings rather than inventing links. Alternatives: independent hand-authored diagrams (low startup cost, high drift), commercial EA repository (potential portfolio integration, licensing and migration), canonical model with generated views (preferred, requires tooling and ownership). Consequences: repeatable views and impact analysis, additional model governance and renderer validation. Dependencies: ADR-ARCH-001–005 and inherited security/cloud decisions. Review triggers: changed source digest, contract, ownership, deployment, failed correspondence or recovery gate. Verification: local structural fixtures only. Independent approval, implementation and production readiness pending. No supersession claimed.

Proposed change requests: CRQ-06-01 normalize duplicate ADR references in Guide 02 through versioned review; CRQ-06-02 complete Guide 05 structured security ADR mappings with source owners; CRQ-06-03 add observed infrastructure inventory and explicit trust/identity allocations after authorized discovery; CRQ-06-04 review all twenty viewpoints with domain experts and render diagrams. These are proposals, not changes to source files.

## 12 — Official references and further reading
Reference pointers (not newly retrieved):
- ISO/IEC/IEEE 42010:2022 — https://www.iso.org/standard/74393.html
- C4 Model — https://c4model.com/
- SEI Views and Beyond — https://www.sei.cmu.edu/
- Kruchten 4+1 — https://www.cs.ubc.ca/~gregor/teaching/papers/4+1view-architecture.pdf
- OMG UML — https://www.omg.org/spec/UML/
- ArchiMate — https://www.opengroup.org/archimate-forum
- arc42 — https://arc42.org/
- Mermaid — https://mermaid.js.org/
- PlantUML — https://plantuml.com/
- Structurizr DSL — https://docs.structurizr.com/dsl
- JSON Schema — https://json-schema.org/
- Azure Architecture Center — https://learn.microsoft.com/azure/architecture/
- Azure Well-Architected Framework — https://learn.microsoft.com/azure/well-architected/
- .NET architecture — https://learn.microsoft.com/dotnet/architecture/
- OpenTelemetry — https://opentelemetry.io/docs/
- GitHub Actions — https://docs.github.com/actions
- Azure DevOps — https://learn.microsoft.com/azure/devops/
