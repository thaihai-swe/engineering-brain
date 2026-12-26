# Guide 01 — Architecture Fundamentals & Quality Attributes

**Phase 07 — Software Architecture & Governance Handbook | 07.01/15 | ADR-ARCH-001**  
**Baseline:** 24 December 2026. **Status:** proposed architecture and laboratory workbook; no production acceptance.

## 01 — Core principles and mental models

### 1.1 Purpose and evidence discipline

The master roadmap calls for measurable banking quality attribute scenarios, not a pattern catalog alone. This guide begins the Governed Enterprise Banking Architecture Portfolio. It inherits the Phase 04 defense-in-depth banking capstone and Phase 05 Reproducible Private-Networked Banking Environment. Phase 06 is not an established implementation dependency: platform capabilities must be verified independently before use.

| Label | Meaning |
|---|---|
| V-DOC | Observed in the actual local source document |
| V-REF | Selected public official documentation checked during authoring |
| P | Proposed design, target or experiment |
| S | Local static or arithmetic validation |
| E | Executed test with attributable runtime evidence |
| U | Unknown or missing evidence |
| A | Accountable independent approval |

The following source files were opened locally; their hashes identify the snapshots, not their correctness. The review is targeted to inherited architecture, controls, debt and numerical models, not a fresh exhaustive audit of every prior guide.

- `enterprise-engineering-master-roadmap.md` — SHA-256 `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446`

- `phase-04-security-engineering-integration-review.md` — SHA-256 `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7`

- `phase-05-cloud-infrastructure-engineering-integration-review.md` — SHA-256 `7b5dc82d122f53b674bf0fd520697b8c1a1951a996db826b32085e17ae10ec12`

### 1.2 What architecture means

Architecture concerns the significant structures and relationships of an entity, its environment and the principles governing its evolution. Significance is contextual: changing a class name may be cheap; changing who can commit money, how a region is fenced, or the ownership of a database is costly and risky. An architecture description is a representation, not the running system. A diagram can be internally consistent while the deployed system violates it. Design covers all decisions about implementation; architecture focuses on those with systemic consequences, broad stakeholder impact or difficult reversibility. The boundary is not a fixed abstraction level.

Architecture is a hypothesis about how structure produces outcomes. A private endpoint does not prove authorization; a queue does not prove exactly-once business effects; a redundant region does not prove recoverability. Each hypothesis needs an observable response under a specified stimulus. Functional requirements specify behavior (approve an instruction); quality requirements constrain how well it behaves (latency, integrity, recovery); constraints restrict solution space (SQL authority, residency, independent approval). Assumptions are falsifiable propositions, risks are uncertain adverse outcomes, decisions select alternatives with rationale, and trade-offs exchange one desirable property for another. An architecturally significant requirement (ASR) changes decomposition, dependencies, data authority, deployment, trust, or major cost. A functional requirement such as atomic posting can be more significant than a nonfunctional one.

| Driver | Banking example | Consequence if ignored |
|---|---|---|
| Business | Accurate settlement and customer trust | Loss despite healthy HTTP responses |
| Technical | SQL log throughput and connection envelope | Saturation despite more API replicas |
| Regulatory | Applicable retention and access obligations | Unlawful disclosure or deletion |
| Organizational | Independent financial control and team ownership | Self-approval and coordination bottlenecks |
| Economic | Reconciled transaction unit cost | Optimizing a proxy rather than value |
| Evolution | Compatible payment contract changes | Coordinated release of unrelated modules |

### 1.3 Architecture disciplines and abstraction

| Discipline | Primary concern | Banking deliverable |
|---|---|---|
| Software | Code and runtime structures | Payment module dependency rules |
| System | Software, people, hardware, procedures | End-to-end settlement and incident workflow |
| Application | One application lifecycle and boundaries | Payment API/BFF design |
| Solution | Cross-system realization of a business outcome | Payment onboarding and settlement solution |
| Enterprise | Portfolio, capabilities and strategy | Capability map, target states and governance |
| Data | Meaning, ownership, lineage and retention | Ledger authority and reporting contracts |
| Integration | Contracts and delivery semantics | Outbox, inbox and provider reconciliation |
| Security | Trust, threat and assurance | Tenant and actor authorization model |
| Cloud | Managed services, region and tenancy | Azure landing zone and regional stamps |
| Infrastructure | Network, compute, storage and configuration | Bicep modules and private DNS |
| Platform | Reusable delivery and operational capabilities | Approved golden path and evidence contract |

Conceptual architecture names capabilities and relationships without choosing a runtime. Logical architecture allocates responsibilities and interfaces; physical architecture chooses resources and deployment. Runtime architecture shows interacting instances and failure paths; deployment architecture maps them onto zones, networks and identities. These are complementary, not sequential documents that become obsolete after implementation.

```mermaid
flowchart TD
 B[Business outcomes] --> C[Conceptual capabilities]
 C --> L[Logical modules and contracts]
 L --> R[Runtime processes and messages]
 R --> P[Physical deployment and identities]
 P --> E[Measured evidence]
 E --> B
```

### 1.4 Principles and lifecycle

Separate concerns by reasons to change; hide volatile implementation choices behind meaningful contracts. Cohesion measures how strongly responsibilities belong together; coupling includes compile-time references, runtime availability, shared schema, timing, release coordination and organizational dependencies. Encapsulation is enforced access, not just a namespace. Dependency inversion lets policy depend on abstractions rather than infrastructure details; it does not eliminate runtime dependencies. Prefer stable domain contracts, explicit versioning and extension points justified by observed change. Reversibility depends on data migration, external contracts and operational switching, not merely Git revert. Evolvability is the ability to change safely with bounded effort. Conway's Law suggests communication structures influence system structures; use cross-functional ownership and deliberate interaction modes, not arbitrary team-per-service mapping.

Lifecycle: discover stakeholders and drivers; establish current state; formulate scenarios; identify constraints and candidate tactics; evaluate alternatives; record ADRs; implement thin vertical slices; verify fitness functions; observe runtime outcomes; review on changed assumptions; retire obsolete decisions and resources. Minimum viable architecture means enough structure to prove critical risks, not omission of financial controls. An incremental design may postpone optional reporting but cannot postpone tenant isolation for real data.

### 1.5 Inherited decisions and non-negotiable invariants (V-DOC)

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

The following Phase 04 invariants remain mandatory: exact signed minor-unit arithmetic and balanced journals per currency; immutable intent and distinct currently authorized maker/checker; durable idempotency with request hash binding; tenant-scoped foreign keys and access; no concurrent overdraft; atomic journal, mandatory audit and outbox; acknowledgment only after commit; inbox and local effect atomic; external settlement uncertainty explicit; independent exclusive regional writer ownership and reconciliation; reversals as new journals; retention and privacy recovery governed by record class. No score or error budget may compensate for violating these constraints. SQL Server 2022 compatibility 160 is the local baseline; Azure SQL MI compatibility remains conditional, SQL VM fallback. ACA is preferred; AKS only with measured justification. Redis is derived, Service Bus durable obligations, independent protected evidence distinct from sampled telemetry. Bicep owns Azure resources; Terraform labs own separate state and scope.

## 02 — Architecture and internal mechanisms

### 2.1 Structures, views and correspondence

Module structures describe static code units and allowed dependencies. Component-and-connector structures describe runtime processes, calls, messages and synchronization. Allocation structures map software to infrastructure, repositories and teams. A module is not necessarily a process; a process may host several modules. A bounded context is a semantic boundary, not necessarily a microservice. A database schema is not automatically a security boundary. Use stable IDs across diagrams to prevent ambiguous names.

ISO/IEC/IEEE 42010:2022 (R01) concerns architecture descriptions, distinguishes architecture from its description and addresses viewpoints and model kinds; it does not prescribe a particular notation or development method. The following is an engineering interpretation, not a clause-by-clause conformance assessment. Stakeholders have concerns; viewpoints specify conventions for addressing concerns; views apply those conventions to the entity; models and model kinds specify representations and rules. Correspondence rules express consistency across description elements; rationale records why decisions were taken. A model may serve multiple concerns; a view is not simply a screenshot. C4 is a useful complementary notation, not proof of 42010 conformance.

| Stakeholder | Concern | Viewpoint / model | Correspondence rule |
|---|---|---|---|
| Customer | Correct and timely payment | Context, journey | Every acknowledgment has defined semantics |
| Financial control | No unauthorized or missing effect | Transaction sequence, data authority | Every posting path reaches same authority |
| DBA | Locking, capacity, recovery | Data and deployment | Every writer maps to scoped principal |
| Security | Trust and isolation | DFD, identity | Every sensitive edge has authorization and classification |
| SRE | Failure and recovery | Runtime and deployment | Each dependency has timeout, owner and failure mode |
| Engineering | Change localization | Module graph | No forbidden references or cycles |
| Finance | Unit economics | Allocation model | Each meter allocated once |
| Risk | Evidence and exceptions | Assurance case | Every mandatory requirement has test and evidence owner |

```mermaid
flowchart LR
 subgraph Modules
 D[Domain] --> K[Domain contracts]
 A[Application] --> D
 I[Infrastructure] --> A
 H[Host composition] --> I
 H --> A
 end
 subgraph Runtime
 API[API process] --> SQL[(SQL authority)]
 Relay[Relay] --> SQL
 Relay --> Bus[Service Bus]
 Bus --> Worker[Settlement worker]
 end
 H -. allocated to .-> API
```

```mermaid
flowchart LR
 Customer --> BFF
 Operator --> API
 BFF --> API
 API --> SQL[(Ledger and authorization)]
 API --> Cache[(Derived Redis)]
 SQL --> Relay
 Relay --> Bus
 Bus --> Settlement
 Settlement --> Provider[External provider]
 SQL --> Recon[Independent reconciliation]
 Provider --> Recon
 Recon --> Evidence[Protected evidence]
```

Deployment view: private ACA environment hosts API and continuous workers, separate identities and resource budgets; scheduled reconciliation/reporting jobs have separate grants; approved ingress WAF/APIM, private data paths and DNS; recovery stamp warm but financially fenced. A shared process must not collapse independently required trust boundaries. Reporting reads approved projections, never writes ledger. Reconciliation must be independently owned even if code is in same repository. See inherited ADRs for regional and network decisions.

### 2.2 Quality model and vocabulary

ISO/IEC 25010:2023 (R02) defines nine product quality characteristics. The 2011 edition is withdrawn; do not mix its top-level usability and portability labels with the 2023 taxonomy. The following mapping is explanatory rather than a complete normative subcharacteristic list. Quality in use is addressed separately in ISO/IEC 25019; real user outcomes require context-of-use measurement.

| 2023 characteristic | Engineering interpretation and example |
|---|---|
| Functional suitability | Correct, complete, appropriate payment behavior |
| Performance efficiency | Time behavior, resource use, capacity |
| Compatibility | Coexistence and interoperability with provider contracts |
| Interaction capability | Inclusive, understandable, error-resistant customer and operator workflows |
| Reliability | Availability, fault tolerance, recovery and faultlessness |
| Security | Confidentiality, integrity, authenticity, accountability and resistance |
| Maintainability | Modularity, analyzability, modifiability, testability and reuse |
| Flexibility | Adaptability, scalability, installability and replaceability |
| Safety | Operational constraints, hazard detection and fail-safe behavior |

Accessibility and usability remain important engineering goals, not separate 2023 top-level labels. Portability is a practical concern under flexibility. Elasticity concerns dynamic resource adjustment, unlike scalability which concerns sustainable capacity under growth. Deployability, resilience, observability, operability, privacy, sustainability and cost efficiency are cross-cutting engineering attributes; do not claim they are all named ISO top-level characteristics. Data integrity spans correctness and security; safety in banking includes preventing harmful outcomes, but financial integrity is not a substitute for a formal safety assessment. Privacy requires purpose limitation and lifecycle controls, not merely encryption. Sustainability requires a defined measurement boundary, energy/carbon factors and useful work denominator; cost is not a carbon proxy.

### 2.3 Six-part quality attribute scenario

A general scenario describes a reusable class of stimulus; a concrete scenario fixes workload, environment, artifact and threshold. Example: during peak traffic, an authorized client submits a valid instruction; the API admits it within budget, commits atomically and returns a truthful status; p95 <=250 ms for the defined eligible population, zero false posted acknowledgments. A rejected overload request must not be silently excluded from availability. Separate request latency from asynchronous settlement completion. A scenario is not a tactic: the scenario states the outcome; tactics are mechanisms to achieve it.

```mermaid
flowchart LR
 S[Source] --> X[Stimulus]
 X --> A[Artifact in environment]
 A --> R[Response]
 R --> M[Response measure]
 M --> E[Evidence and owner]
```

Utility tree: rank business importance and implementation difficulty independently (H/M/L). Hard constraints sit outside weighted preference scoring. Use QAW with stakeholders to elicit, consolidate, vote and refine scenarios; document dissent and unresolved targets. ADD iteratively selects drivers, decomposes, chooses tactics/patterns, allocates responsibilities and evaluates residual requirements. ATAM evaluates architecture against scenarios, identifies sensitivity points, trade-off points, risks and non-risks under assumptions; a non-risk is not a universal safety guarantee. CBAM compares expected utility improvement and cost under uncertainty; it cannot authorize violating a mandatory control. This is a lightweight teaching application, not a certified SEI workshop.

```mermaid
flowchart TD
 U[Utility] --> P[Performance H/H]
 U --> R[Reliability H/H]
 U --> M[Modifiability H/M]
 U --> O[Operability H/M]
 P --> Q1[QA-01 peak latency]
 R --> Q2[QA-05 zone loss]
 R --> Q3[QA-07 recovery]
 M --> Q4[QA-15 change localization]
 O --> Q5[QA-19 telemetry]
 H[Hard constraints] --> I[Financial integrity and authorization]
 H --> F[Exclusive writer and evidence]
```

### 2.4 Consolidated scenario catalog (P)

All targets below are proposed or inherited illustrative targets; no accountable approval or runtime result. Each row contains source/stimulus, environment/artifact, response and measure, tactic, conflict, verification and evidence. Owner is accountable for refining the requirement; independent QA or financial control reviews evidence. IDs remain stable in Guide 02.

| ID / owner / justification | Source and stimulus | Environment / artifact | Response and measurable criterion | Tactic / conflict | Verification / evidence |
|---|---|---|---|---|---|

| QA-01 — Product / customer latency | Client sends valid request | Peak 1200 rps / API | p95 <=250 ms; report p99, rejects and timeouts | Bounded work / cost | Open-loop k6 / raw histogram and outcome counts |

| QA-02 — SRE / growth | Load generator offers 2000 rps | Stress / API and SQL | No unbounded queue; explicit admission contract; zero false commits | Bulkhead / availability | Stress run / offered vs admitted and SQL waits |

| QA-03 — DBA / reserve | Release controller adds replicas | Peak and stress rollout / SQL | At least 20% validated safe connection reserve; measure pool wait | Pool cap / latency | Connection inventory and load report |

| QA-04 — Payments / dependency loss | Redis becomes unavailable | Peak / read path | Fallback <=250 reads/s; preserve writes; excess explicitly shed | Admission / read availability | Fault run / SQL and rejection counters |

| QA-05 — SRE / zone resilience | One zone lost | Peak and stress / compute | Surviving capacity meets admitted contract; 24/39 balanced candidate | Warm replicas / cost | Zone drill / placement and latency |

| QA-06 — Integration / timely obligations | Broker backlog 66000 | Recovery / worker and provider | Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup | Parallelism / provider limits | Independent obligation manifest |

| QA-07 — Business continuity / outage | Primary region unavailable | DR / full payment chain | Measure 30/60/120 min candidates; unresolved target blocks approval | Warm standby / cost | Timed recovery and reconciliation report |

| QA-08 — Financial control / loss | Forced failover | DR / acknowledged outcomes | Measure business RPO against 60 s candidate; no unexplained effects | Replication and receipts / latency | Expected versus recovered ID manifest |

| QA-09 — Identity / revoked access | Administrator revokes grant | Concurrent approval / SQL | Zero unauthorized commits after revocation serialization point | Transactional grant check / contention | Race tests and journal assertions |

| QA-10 — Security / tenant isolation | Actor requests other tenant | Normal and stale cache / API SQL | Zero cross-tenant reads or effects | Composite keys and authorization / complexity | Positive and negative principal tests |

| QA-11 — Financial control / segregation | Maker attempts own approval | Normal and concurrent / posting | Zero self-approved journals; revision-bound proof | Current checker guard / latency | Race and replay tests |

| QA-12 — Payments / duplicate prevention | Client retries same ID or altered hash | Timeout and restart / SQL | One effect for same hash; changed hash rejected | Durable idempotency / storage | Concurrent replay and expected manifest |

| QA-13 — Financial control / accounting | Concurrent debits and crash | Posting transaction | Zero unbalanced journals, overdrafts, missing mandatory audit/outbox | Atomic SQL / contention | Independent queries and fault injection |

| QA-14 — Recovery / split brain | Old writer resumes | Failover / both regions | Zero old-writer commits; no new writer before exclusion proof | External fence and epoch / RTO | Independent former-writer exclusion test |

| QA-15 — Engineering / change cost | Developer changes fee rule | Normal release / modules | Only fee and posting contract owners touched; <=2 production modules candidate | Information hiding / abstraction | Diff and dependency report |

| QA-16 — Integration / compatibility | Provider adds optional field | Mixed versions / event contract | All supported consumers parse; no semantic change to existing fields | Expand-contract / maintenance | Version matrix contract tests |

| QA-17 — QA / reproducibility | Test runner repeats fixture | Isolated SQL / test suite | Same seed yields same invariant outcomes in 10 runs | Deterministic clocks / realism | Seeded test logs |

| QA-18 — Supply chain / trust | Modified image presented | Promotion / release gate | Zero unverified digest promotions | Signature and provenance / lead time | Independent verification manifest |

| QA-19 — SRE / diagnosis | Injected SQL delay | Peak / telemetry | Identify affected dependency within 5 min candidate; missing signal unknown | Correlation / telemetry cost | Incident timeline and trace IDs |

| QA-20 — Privacy / confidentiality | Sensitive synthetic marker emitted | All sinks / telemetry | Zero marker or token in exported logs/traces | Allowlist / diagnostic detail | Sink scan and source inventory |

| QA-21 — Audit / accountability | Evidence sink fails | Posting and release / audit | Mandatory atomic audit retained; promotion quarantined until complete receipts | Separate custody / availability | Failure drill and receipt manifest |

| QA-22 — Finance / affordability | Monthly cost export arrives | Accounting / all 16 buckets | 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID | Allocation / operational effort | Actual and amortized ledger separately |

| QA-23 — Accessibility / inclusion | Keyboard-only operator approves | BFF / workflow | All critical steps keyboard operable; no inaccessible blocker in agreed test set | Accessible interaction / UI effort | Manual and automated accessibility report |

| QA-24 — Privacy / restore | Old backup restored | Quarantine / data sinks | All applicable deletion/hold receipts reconciled before release | Privacy replay / RTO | Independent restore receipts |

| QA-25 — Integration / ambiguous settlement | Provider times out after effect | Worker / provider simulator | No blind duplicate payment; unresolved outcome stays pending | Stable reference / completion latency | Provider and SQL reconciliation |

| QA-26 — Platform / deployment | New revision fails health | Canary / ACA | No unauthorized effect; compatible rollback or forward; measure recovery | Progressive delivery / cost | Release timeline and invariant tests |

| QA-27 — Security / network isolation | Nonprod identity attempts prod path | Separate hubs / private endpoint | Zero forbidden routes and target grants; healthy positive control | Segmentation / convenience | DNS TCP TLS and authorization reports |

| QA-28 — SRE / cardinality | New unbounded metric label | Telemetry pipeline | Reject tenant/payment IDs as labels; measure active series against approved budget | Bounded labels / detail | Series inventory and billing export |

| QA-29 — Architecture / portability | DB target changes | SQL MI compatibility lab | All required SQL features and financial tests pass before migration | Compatibility adapter / complexity | Feature matrix and integration results |

| QA-30 — Risk / governance | Expired approval reused | Deployment gate | Zero stale or mismatched manifest promotions | Digest scope expiry binding / speed | Independent negative tests |

| QA-31 — Sustainability / resource use | Demand falls | Compute / idle period | Report energy estimate per reconciled transaction with method and uncertainty; target unresolved | Scale down / warm capacity | Meter and emissions-factor provenance |

| QA-32 — Operations / key recovery | Historical key needed | Restore / Key Vault and backup | Authorized decrypt succeeds; unauthorized use denied | Versioned custody / complexity | Rotation and restore transcript |

## 03 — Capability comparison matrices

### 3.1 Styles are orthogonal dimensions

Layered, clean and hexagonal architectures primarily organize dependencies; modular monolith and microservices describe deployment/decomposition; event-driven and CQRS describe interaction and read/write separation; serverless describes execution/operations. They can coexist. Distributed systems introduce partial failure, clocks, retries and consistency boundaries regardless of marketing label.

| Style | Strength | Quality cost | Appropriate use / rejection criterion |
|---|---|---|---|
| Layered | Familiar separation | Horizontal change amplification | Simple CRUD; reject bypassed domain rules |
| Clean | Policy independent of frameworks | Indirection and mapping | Complex domain; avoid interfaces for every trivial class |
| Hexagonal | Explicit ports/adapters | Adapter contract maintenance | Provider integration and test substitution |
| Modular monolith | Local calls, simpler atomicity | Shared deployment and failure domain | Cohesive financial core; enforce module boundaries |
| Microservices | Independent release and scaling | Network latency, consistency, operations | Independently owned capability with proven need |
| Event-driven | Temporal decoupling and buffering | Duplicates, lag, schema evolution | Durable settlement obligations, not synchronous authorization |
| CQRS | Independent read optimization | Projection staleness and complexity | Derived reporting; no authoritative cached grants |
| Serverless | Managed execution and elasticity | Cold starts, quotas, lifecycle limits | Bounded jobs with measured behavior |
| Distributed systems | Isolation and independent capacity | Partial failure, coordination and fencing | Explicit failure and authority contracts |

### 3.2 Tactic catalog

| Attribute | Tactic and mechanism | Sensitivity / trade-off | Scenario |
|---|---|---|---|
| Performance | Reduce demand through indexed queries, projection and batching | Batch size increases wait and lock duration | QA-01,03 |
| Performance | Bound concurrency, allocate CPU, pool connections | Pool cap controls queueing and database saturation | QA-02,03 |
| Performance | Cache derived views, asynchronous noncritical work | Staleness and backlog; never cache grants as authority | QA-04,06 |
| Availability | Detect faults with probes, heartbeat and synthetic transaction | False positives may trigger disruption | QA-05,19 |
| Availability | Prevent faults via isolation, quotas, compatible changes | Extra resources and coordination | QA-05,26 |
| Availability | Recover through redundancy, replication, restore and fencing | Common-mode and data-loss exposure | QA-07,08,14 |
| Availability | Circuit breaker, timeout, retry budget and bulkhead | Rejections and delayed recovery | QA-02,04 |
| Security | Authenticate issuer/audience, authorize resource at commit | Token and grant checks add latency | QA-09,10,11 |
| Security | Least privilege, private paths, encryption, threat model | Key recovery and operational overhead | QA-27,32 |
| Security | Atomic audit, independent evidence and secure defaults | Storage and fail-safe availability | QA-21,30 |
| Modifiability | Localize change with cohesive modules and stable ports | Abstraction can obscure simple behavior | QA-15 |
| Modifiability | Interface segregation, compatible versioning, feature isolation | Multiple versions and migration debt | QA-16,29 |
| Testability | Substitute dependencies, inject clocks, isolate fixtures | Fake behavior may diverge from real services | QA-17 |
| Testability | Controllability, fault injection, contract/property tests | Test infrastructure cost | QA-12,13,25 |
| Operability | Correlated traces, bounded labels and runbooks | Sampling hides rare events | QA-19,20,28 |

## 04 — Decision trees and selection criteria

### 4.1 Evaluate hard gates before preference

```mermaid
flowchart TD
 A[Candidate design] --> B{Financial and security constraints satisfied by design?}
 B -- No --> X[Reject or redesign]
 B -- Yes --> C{Evidence available for critical scenarios?}
 C -- No --> D[Prototype in isolated sandbox]
 D --> C
 C -- Yes --> E{Independent release or scaling benefit demonstrated?}
 E -- No --> F[Prefer cohesive modular core]
 E -- Yes --> G[Extract bounded capability]
 F --> H[Review cost and residual risk]
 G --> H
 H --> I[Independent decision and review trigger]
```

Compare A: modular payment core with separate BFF, relay, settlement and independent reconciliation processes; B: distributed payment intake, authorization orchestration and posting services, still one SQL posting authority, separate identities, and no remote authorization result substituted for transactional current-grant validation. Both must preserve Phase 04 constraints. A is not a single privileged process for all duties. B cannot split the ledger transaction across independently writable databases. If a candidate requires eventual consistency for the financial invariant, reject it before scoring.

| Criterion | Weight | A score 1–5 | B score 1–5 | Reason / evidence needed |
|---|---:|---:|---:|---|
| Latency | 15 | 4 | 3 | Remote hops and serialization; benchmark |
| Security | 15 | 4 | 3 | More identities and trust edges; negative tests |
| Financial correctness | 20 | 5 | 4 | Local transaction boundary easier to reason about; hard gate remains |
| Availability | 15 | 3 | 4 | Isolation potential vs serial dependencies; fault drill |
| Modifiability | 10 | 4 | 4 | Depends on actual change patterns |
| Operational simplicity | 10 | 5 | 2 | More deployment and telemetry surfaces |
| Deployment independence | 5 | 2 | 5 | Contract and team ownership required |
| Cost | 5 | 4 | 2 | Incremental compute, network, staffing |
| Organization fit | 5 | 4 | 3 | Current team autonomy unverified |

Scores are illustrative judgments, not measurements. Weighted A=4.05, B=3.40 (recalculated below); changing weights may reverse preference. No score establishes compliance. Sensitivity: SQL pool size affects throughput and availability; batch size affects efficiency and latency; synchronous calls affect consistency and failure propagation. Trade-off: warm replicas improve immediate capacity but increase cost; independent evidence increases storage and release time but is mandatory. Risk: unimplemented fence and release lock. Conditional non-risk: adding an optional reporting field may be low risk if contract tests and independent read-only grants pass; currently unknown.

### 4.2 Economics and reversibility

TCO includes compute, storage, network, licenses, staff, assurance, migration, DR, support and exit. Opportunity cost is value forgone by choosing a design; cost of delay is lost value per time, not automatically revenue. Build versus buy compares capability fit, integration, supplier risk, exit and lifecycle. A managed service reduces some operational duties but not application responsibility. Minimum viable architecture should first prove the high-risk vertical slice. Reversible choices (internal adapter implementation) can use lightweight ADRs; irreversible data migrations, external contracts and writer activation require stronger evidence and independent review.

Illustration: extraction costs SGD60k once plus SGD4k/month; expected avoided coordination cost SGD7k/month yields net SGD3k/month, simple break-even 20 months, ignoring discounting and uncertainty. If avoided cost is SGD3k/month, there is no positive payback. CBAM-style utility improvement 12 points for SGD60k versus 8 for SGD20k gives 0.2 versus 0.4 points per SGD1k, but utility estimates and mandatory gates dominate. Do not interpret this as a real investment decision.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Proposed repository and boundary contracts

```text
banking/
  src/Payments.Domain/            # money, intent, invariants
  src/Payments.Application/       # use cases and ports
  src/Payments.Infrastructure/    # SQL, Redis, Service Bus adapters
  src/Payments.Api/               # composition and HTTP
  src/Customer.Bff/
  src/Outbox.Relay/
  src/Settlement.Worker/
  src/Reconciliation.Job/        # independently owned identity and release
  db/migrations/                  # separate migration principal
  tests/Architecture/
  tests/Integration/
  tests/Contracts/
  tests/Properties/
  tests/Performance/
  infra/bicep/                    # canonical Azure ownership
  labs/terraform/                 # separate state and resources
  architecture/scenarios/         # QA identifiers and evidence contracts
  architecture/adr/
  evidence/manifests/             # redacted pointers, not credentials
```

C# 14/.NET 10 candidate; pin exact supported SDK and package versions after compatibility review, commit global.json and NuGet lock files, restore locked mode. SQL Server 2022 compatibility 160 local; test actual MI target separately. Use ASP.NET Core, EF Core and Microsoft.Data.SqlClient; Azure.Identity for managed identities; StackExchange.Redis and Azure.Messaging.ServiceBus for derived reads and obligations. Azure Key Vault for approved keys; OTel for operational telemetry. ACA primary, AKS conditional. Bicep and independent Terraform labs must never own same resource. Examples below are excerpts, not a complete buildable repository. No production data or credentials.

```csharp
// Domain: exact minor units; no floating-point arithmetic.
public readonly record struct Money(long Minor, string Currency)
{
    public Money Add(Money other) => Currency == other.Currency
        ? new(checked(Minor + other.Minor), Currency)
        : throw new InvalidOperationException("Currency mismatch");
}
public sealed record PostingCommand(Guid TenantId, Guid PaymentId,
    Guid ActorId, long Revision, long WriterEpoch, string RequestHash);
public interface IPostingAuthority
{
    Task<PostingResult> PostAsync(PostingCommand command, CancellationToken ct);
}
public sealed record PostingResult(Guid JournalId, string Status);
```

The port does not authorize itself. Actor and tenant are resolved from validated identity and internal mapping, not trusted from a request body. SQL procedure must recheck current grants, distinct maker/checker, revision proof, idempotency, exclusive epoch, available balance and atomic audit/outbox. The external fence is a prerequisite; an epoch row in two writable databases cannot establish global exclusion. Return committed status only after SQL confirms it; ambiguous timeout must be queried by stable request ID.

```csharp
// Infrastructure excerpt: scoped stored procedure, no direct table DML.
await using var connection = new Microsoft.Data.SqlClient.SqlConnection(connectionString);
await connection.OpenAsync(ct);
await using var command = connection.CreateCommand();
command.CommandType = System.Data.CommandType.StoredProcedure;
command.CommandText = "bank.PostApprovedPayment";
command.Parameters.Add("@TenantId", System.Data.SqlDbType.UniqueIdentifier).Value = request.TenantId;
command.Parameters.Add("@PaymentId", System.Data.SqlDbType.UniqueIdentifier).Value = request.PaymentId;
command.Parameters.Add("@ActorId", System.Data.SqlDbType.UniqueIdentifier).Value = request.ActorId;
command.Parameters.Add("@Revision", System.Data.SqlDbType.BigInt).Value = request.Revision;
command.Parameters.Add("@WriterEpoch", System.Data.SqlDbType.BigInt).Value = request.WriterEpoch;
command.Parameters.Add("@RequestHash", System.Data.SqlDbType.VarChar, 64).Value = request.RequestHash;
// Procedure and result mapping are separate unimplemented contracts.
// Do not retry ambiguous execution blindly; query durable outcome.
```

Use EF Core for approved query projections and migrations with separate credentials. DbContext is scoped, not thread-safe. Pooling DbContext is distinct from SQL connection pooling; ensure tenant state cannot leak between contexts. No migration on runtime startup. For derived cache fallback, a process-local semaphore limits concurrent work but does not enforce global 250 reads/s; combine per-replica budgets with a globally coordinated admission contract and conservative fail-closed behavior. Reserve SQL capacity for writes.

```csharp
// xUnit + NetArchTest example; requires project references and packages.
[Fact]
public void Domain_must_not_depend_on_infrastructure()
{
    var result = NetArchTest.Rules.Types.InAssembly(typeof(Money).Assembly)
        .ShouldNot().HaveDependencyOnAny("Payments.Infrastructure", "Microsoft.EntityFrameworkCore", "Azure.Messaging.ServiceBus")
        .GetResult();
    Assert.True(result.IsSuccessful);
}
```

Namespace rules alone cannot detect dynamic calls, SQL grants, reflection or shared database coupling. Add project-reference DAG checks, runtime identity tests, migration compatibility tests and independent deployment evidence. Use ArchUnitNET as an alternative, not duplicate mandatory tooling.

```sql
-- Read-only diagnostic; does not prove completeness or authorization.
SELECT TenantId, JournalId, Currency,
       SUM(CAST(SignedMinor AS decimal(38,0))) AS NetMinor
FROM bank.Entry
GROUP BY TenantId, JournalId, Currency
HAVING SUM(CAST(SignedMinor AS decimal(38,0))) <> 0;
```

Independently compare expected instruction IDs, amount, currency and provider reference in both directions; detect missing and orphan journals. Property-based tests generate concurrent intents, retries, revocations and failures; assert zero invariant violations and retain failing seed. Testcontainers SQL Server fixture should use pinned image digest, synthetic seed, isolated network and teardown; local SQL is not MI compatibility proof. BenchmarkDotNet measures isolated pure functions or adapters with controlled warmup and allocations, not end-to-end cloud capacity. k6 open-loop arrival-rate test avoids coordinated omission; record dropped iterations, actual offered rate, timeouts, response semantics and server-side outcomes.

```javascript
// k6 excerpt: approved synthetic read endpoint only, no real payment creation.
import http from 'k6/http';
import { check } from 'k6';
export const options = { scenarios: { peak: { executor: 'constant-arrival-rate', rate: 1200, timeUnit: '1s', duration: '5m', preAllocatedVUs: 300, maxVUs: 1000 } }, thresholds: { http_req_duration: ['p(95)<250'], dropped_iterations: ['count==0'] } };
export default function () {
  const r = http.get(`${__ENV.LAB_BASE_URL}/synthetic/read`);
  check(r, {'expected response': x => x.status === 200});
}
```

The read-only smoke test cannot establish the mixed 20% write workload. Add approved synthetic posting fixtures and independent reconciliation before making financial throughput claims. Abort on invariant breach, unexpected external destination, cost limit or unsafe saturation. Record digest, environment, time, workload seed and reviewer.

### 5.2 Integrated laboratory catalog

Each lab is pending; use isolated authorized synthetic environments, positive controls before negative tests, capture exact commands and versions, and remove resources after evidence retention approval.

| Lab | Procedure | Expected evidence / stop condition |
|---|---|---|

| L01 | Product / customer latency: inject Client sends valid request in Peak 1200 rps / API; capture baseline then repeat with tactic | p95 <=250 ms; report p99, rejects and timeouts; Open-loop k6 / raw histogram and outcome counts; stop on invariant breach or unsafe scope |

| L02 | SRE / growth: inject Load generator offers 2000 rps in Stress / API and SQL; capture baseline then repeat with tactic | No unbounded queue; explicit admission contract; zero false commits; Stress run / offered vs admitted and SQL waits; stop on invariant breach or unsafe scope |

| L03 | DBA / reserve: inject Release controller adds replicas in Peak and stress rollout / SQL; capture baseline then repeat with tactic | At least 20% validated safe connection reserve; measure pool wait; Connection inventory and load report; stop on invariant breach or unsafe scope |

| L04 | Payments / dependency loss: inject Redis becomes unavailable in Peak / read path; capture baseline then repeat with tactic | Fallback <=250 reads/s; preserve writes; excess explicitly shed; Fault run / SQL and rejection counters; stop on invariant breach or unsafe scope |

| L05 | SRE / zone resilience: inject One zone lost in Peak and stress / compute; capture baseline then repeat with tactic | Surviving capacity meets admitted contract; 24/39 balanced candidate; Zone drill / placement and latency; stop on invariant breach or unsafe scope |

| L06 | Integration / timely obligations: inject Broker backlog 66000 in Recovery / worker and provider; capture baseline then repeat with tactic | Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup; Independent obligation manifest; stop on invariant breach or unsafe scope |

| L07 | Business continuity / outage: inject Primary region unavailable in DR / full payment chain; capture baseline then repeat with tactic | Measure 30/60/120 min candidates; unresolved target blocks approval; Timed recovery and reconciliation report; stop on invariant breach or unsafe scope |

| L08 | Financial control / loss: inject Forced failover in DR / acknowledged outcomes; capture baseline then repeat with tactic | Measure business RPO against 60 s candidate; no unexplained effects; Expected versus recovered ID manifest; stop on invariant breach or unsafe scope |

| L09 | Identity / revoked access: inject Administrator revokes grant in Concurrent approval / SQL; capture baseline then repeat with tactic | Zero unauthorized commits after revocation serialization point; Race tests and journal assertions; stop on invariant breach or unsafe scope |

| L10 | Security / tenant isolation: inject Actor requests other tenant in Normal and stale cache / API SQL; capture baseline then repeat with tactic | Zero cross-tenant reads or effects; Positive and negative principal tests; stop on invariant breach or unsafe scope |

| L11 | Financial control / segregation: inject Maker attempts own approval in Normal and concurrent / posting; capture baseline then repeat with tactic | Zero self-approved journals; revision-bound proof; Race and replay tests; stop on invariant breach or unsafe scope |

| L12 | Payments / duplicate prevention: inject Client retries same ID or altered hash in Timeout and restart / SQL; capture baseline then repeat with tactic | One effect for same hash; changed hash rejected; Concurrent replay and expected manifest; stop on invariant breach or unsafe scope |

| L13 | Financial control / accounting: inject Concurrent debits and crash in Posting transaction; capture baseline then repeat with tactic | Zero unbalanced journals, overdrafts, missing mandatory audit/outbox; Independent queries and fault injection; stop on invariant breach or unsafe scope |

| L14 | Recovery / split brain: inject Old writer resumes in Failover / both regions; capture baseline then repeat with tactic | Zero old-writer commits; no new writer before exclusion proof; Independent former-writer exclusion test; stop on invariant breach or unsafe scope |

| L15 | Engineering / change cost: inject Developer changes fee rule in Normal release / modules; capture baseline then repeat with tactic | Only fee and posting contract owners touched; <=2 production modules candidate; Diff and dependency report; stop on invariant breach or unsafe scope |

| L16 | Integration / compatibility: inject Provider adds optional field in Mixed versions / event contract; capture baseline then repeat with tactic | All supported consumers parse; no semantic change to existing fields; Version matrix contract tests; stop on invariant breach or unsafe scope |

| L17 | QA / reproducibility: inject Test runner repeats fixture in Isolated SQL / test suite; capture baseline then repeat with tactic | Same seed yields same invariant outcomes in 10 runs; Seeded test logs; stop on invariant breach or unsafe scope |

| L18 | Supply chain / trust: inject Modified image presented in Promotion / release gate; capture baseline then repeat with tactic | Zero unverified digest promotions; Independent verification manifest; stop on invariant breach or unsafe scope |

| L19 | SRE / diagnosis: inject Injected SQL delay in Peak / telemetry; capture baseline then repeat with tactic | Identify affected dependency within 5 min candidate; missing signal unknown; Incident timeline and trace IDs; stop on invariant breach or unsafe scope |

| L20 | Privacy / confidentiality: inject Sensitive synthetic marker emitted in All sinks / telemetry; capture baseline then repeat with tactic | Zero marker or token in exported logs/traces; Sink scan and source inventory; stop on invariant breach or unsafe scope |

| L21 | Audit / accountability: inject Evidence sink fails in Posting and release / audit; capture baseline then repeat with tactic | Mandatory atomic audit retained; promotion quarantined until complete receipts; Failure drill and receipt manifest; stop on invariant breach or unsafe scope |

| L22 | Finance / affordability: inject Monthly cost export arrives in Accounting / all 16 buckets; capture baseline then repeat with tactic | 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID; Actual and amortized ledger separately; stop on invariant breach or unsafe scope |

| L23 | Accessibility / inclusion: inject Keyboard-only operator approves in BFF / workflow; capture baseline then repeat with tactic | All critical steps keyboard operable; no inaccessible blocker in agreed test set; Manual and automated accessibility report; stop on invariant breach or unsafe scope |

| L24 | Privacy / restore: inject Old backup restored in Quarantine / data sinks; capture baseline then repeat with tactic | All applicable deletion/hold receipts reconciled before release; Independent restore receipts; stop on invariant breach or unsafe scope |

| L25 | Integration / ambiguous settlement: inject Provider times out after effect in Worker / provider simulator; capture baseline then repeat with tactic | No blind duplicate payment; unresolved outcome stays pending; Provider and SQL reconciliation; stop on invariant breach or unsafe scope |

| L26 | Platform / deployment: inject New revision fails health in Canary / ACA; capture baseline then repeat with tactic | No unauthorized effect; compatible rollback or forward; measure recovery; Release timeline and invariant tests; stop on invariant breach or unsafe scope |

| L27 | Security / network isolation: inject Nonprod identity attempts prod path in Separate hubs / private endpoint; capture baseline then repeat with tactic | Zero forbidden routes and target grants; healthy positive control; DNS TCP TLS and authorization reports; stop on invariant breach or unsafe scope |

| L28 | SRE / cardinality: inject New unbounded metric label in Telemetry pipeline; capture baseline then repeat with tactic | Reject tenant/payment IDs as labels; measure active series against approved budget; Series inventory and billing export; stop on invariant breach or unsafe scope |

| L29 | Architecture / portability: inject DB target changes in SQL MI compatibility lab; capture baseline then repeat with tactic | All required SQL features and financial tests pass before migration; Feature matrix and integration results; stop on invariant breach or unsafe scope |

| L30 | Risk / governance: inject Expired approval reused in Deployment gate; capture baseline then repeat with tactic | Zero stale or mismatched manifest promotions; Independent negative tests; stop on invariant breach or unsafe scope |

| L31 | Sustainability / resource use: inject Demand falls in Compute / idle period; capture baseline then repeat with tactic | Report energy estimate per reconciled transaction with method and uncertainty; target unresolved; Meter and emissions-factor provenance; stop on invariant breach or unsafe scope |

| L32 | Operations / key recovery: inject Historical key needed in Restore / Key Vault and backup; capture baseline then repeat with tactic | Authorized decrypt succeeds; unauthorized use denied; Rotation and restore transcript; stop on invariant breach or unsafe scope |

## 06 — Enterprise banking scenarios

### 6.1 Payment posting and settlement

```mermaid
sequenceDiagram
 participant C as Authorized client
 participant A as Payment API
 participant S as SQL authority
 participant R as Outbox relay
 participant B as Service Bus
 participant W as Settlement worker
 participant P as Provider
 participant I as Independent reconciliation
 C->>A: Stable request identity
 A->>S: Current actor, intent, revision, epoch
 Note over S: Transactional grant and maker-checker checks
 Note over S: Journal + audit + outbox commit atomically
 S-->>A: Committed outcome
 A-->>C: Truthful posted status
 R->>S: Lease pending obligation
 R->>B: Stable EventId
 B->>W: At-least-once delivery
 W->>P: Stable provider reference
 P-->>W: Outcome or ambiguity
 W->>S: Record local outcome with inbox
 I->>S: Read expected and actual facts
 I->>P: Independent outcome inquiry
```

The sequence abstracts the external call state machine: persist an attempt/reference before the call, query provider after ambiguity, and never treat a broker acknowledgment as proof of settlement. Inbox atomicity covers local effects, not an external provider transaction. A relay crash after send before marking completion may duplicate delivery; durable consumer idempotency handles it. Broker duplicate detection is time bounded. Distinguish accepted, posted, settled, rejected and pending statuses. Do not return posted for an unknown SQL outcome.

### 6.2 Architecture evaluation walkthrough

A fee rule change should touch the fee policy and its explicit posting contract, not every API and worker. Compare actual Git diffs, test failures and coordinated deployment count for A and B. A customer read spike should scale read projections without changing ledger authority. Compare both candidates at identical workload, SQL capacity, evidence requirements and regional redundancy; a cheaper candidate that omits DR is not comparable. A revoked checker with stale Redis must be denied by the current transactional grant. A region partition must not cause two writers; isolate the former writer independently before activating a higher epoch. If exclusion cannot be established, remain unavailable rather than violate integrity.

### 6.3 Inherited control traceability (V-DOC)

The following original identifiers are retained from Phase 05 section 09, which carries Phase 04 controls. They are not newly verified. Scenario coverage supplements rather than replaces original tests.

| Threat | Risk | Control | Guide | Test | Evidence | Owner |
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

All inherited evidence remains pending. QA-09–14 and QA-25 address core financial risks; QA-18/30 address release assurance; QA-20/24 address privacy; QA-27/32 address network and key controls. Original TS/EV identifiers remain canonical.

## 07 — Performance, security and operations

### 7.1 Capacity and latency mechanics

Throughput is completed useful work per unit time; offered, admitted and completed rates differ under overload. Latency is elapsed response time, not CPU service demand. Little's Law L=λW applies to a stable system with consistent boundaries: 1200 requests/s × 0.15 s mean =180 in-flight requests; p95 cannot replace mean. CPU demand 1200×0.004=4.8 cores, stress 8 cores. At 0.5 CPU per replica and 65% target, effective 0.325 cores or 81.25 rps. Ceiling yields 15 and 25 steady replicas. Three equally balanced zones with one lost require 3×ceil(steady/2)=24 and 39. This assumes placement, independent zone capacity and linear scaling; validate actual ACA behavior or conditional AKS scheduling. Autoscaling maximum alone does not ensure warm capacity. With 25% surge and three terminating processes, 33 and 52 processes overlap.

SQL other workloads allocate 140 connections. Peak cap4 gives 33×4+140=272, reserve 9.33% of 300; cap3 gives 239, reserve 20.33%; stress cap3 gives 296, reserve 1.33%; safe envelope ceil(296/0.8)=370. Pool keys multiply by identity and connection string. A smaller pool may increase queueing and violate latency; 24×3=72 steady API connections cannot support 120 concurrent SQL holds if all 1200 requests hold a connection for 100 ms. Measure hold time, pool waits, log rate, locks and CPU before selecting. Model SQL log 240 writes/s ×32 KiB=7.5 MiB/s, plus 30% =9.75; IOPS 960×6+240×4=6720, not a provisioned SKU guarantee.

M/M/1 illustration with service rate 100/s: mean system time 1/(μ−λ), at 70/s 33.3 ms, at 95/s 200 ms. Real traffic is bursty and multi-server; do not use this as a tail-latency prediction. Amdahl's Law with serial fraction 0.1 and 8 workers gives 4.706× maximum modeled speedup. Batching lowers per-item overhead but adds fill time; caching lowers demand but adds invalidation and failure amplification. Latency budget example 250 ms: ingress 25, API 35, SQL 100, dependency 40, reserve 50. These are allocations, not sums of independently measured p95s; measure end-to-end distribution and critical path. Three independent calls each 99% within threshold give 97.03% all within threshold, illustrating tail amplification, not a latency percentile formula.

### 7.2 Overload, availability and recovery

Cache-loss read demand 960/s versus 250/s fallback leaves 710/s to shed/defer. Minimum hit ratio 1−250/960=73.96%; protect 240 writes/s separately. Queue 66000/(350−240)=600 seconds ideal drain; 60 s zero-completion startup adds 14400 obligations and total 790.91 s. If unique completions <= arrivals, drain is unbounded. Measure provider quotas and duplicates, not broker deliveries. Retry budget 10% of 1200 originals allows 120 extra/s; nested three layers with three attempts can amplify 27×. Set one retry owner, deadline propagation, jitter and circuit breaker; never retry an ambiguous financial effect without durable outcome lookup. Bulkheads reserve resources per workload, timeouts bound waiting, admission control prevents queue growth. Graceful degradation cannot relax authorization or audit.

99.95% over 30 days gives 21.6 minutes time budget; request-based SLO with 30m eligible requests allows 15000 bad outcomes if same objective, not interchangeable with time budget. Define denominator, exclusions, status semantics and missing telemetry. For independent serial API 99.95%, SQL 99.99%, gateway 99.95%, product 99.890035% approximately 47.5 min downtime. Common-mode model with c=.0005 and conditional independent regional unavailability q=.001 gives c+(1−c)q²=.0005009995, 21.6432 min before switching. Shared DNS, identity, control plane, registry, keys and operator error invalidate naive independence. Separate recovery tests and failure domains, not merely replicas.

Restore 600 GiB at 100 MiB/s takes 102.4 min transfer lower bound; fixed stages 55 min =>157.4 min, misses 120 by 37.4. Required ideal transfer rate 600×1024/(65×60)=157.54 MiB/s. Warm critical path model 53 min is not measured. Earlier 30/60 min objectives require business impact analysis; no silent relaxation. RPO example 78 s vs 60 s misses by 18; at 240 writes/s 18720 potential instructions in interval, not actual missing effects. Business RPO must reconcile independently acknowledged IDs and external outcomes. RTO ends at safe business reopening, not database online. Failback is another controlled migration with higher epoch and former writer exclusion.

### 7.3 Cost, telemetry and measurement

| Bucket | Description | SGD/month |
|---|---|---:|
| C01 | Primary API/workers compute | 2,200.00000 |
| C02 | SQL primary compute/license | 2,400.00000 |
| C03 | SQL primary storage/backup | 650.00000 |
| C04 | Redis primary | 480.00000 |
| C05 | Service Bus primary | 720.00000 |
| C06 | Primary/shared ingress and network | 1,800.00000 |
| C07 | Registry and CI | 560.00000 |
| C08 | Identity license | 2,120.00000 |
| C09 | Operational telemetry platform | 1,997.46768 |
| C10 | Protected evidence | 180.00000 |
| C11 | Security tools | 400.00000 |
| C12 | Primary/shared operations | 4,800.00000 |
| C13 | Independent review | 1,200.00000 |
| C14 | Nonprod incremental | 3,000.00000 |
| C15 | Warm DR incremental | 4,800.00000 |
| C16 | Supplier support | 500.00000 |

Total 27,807.46768; annual 333,689.61216; per 30m eligible requests 0.000926916; per 3m independently reconciled transactions 0.009269156. Actual vs amortized cost must be separate; allocate shared meters once, reconcile to invoice, include incremental DR/nonprod and independently reviewed labor. No savings claim.

P13 accounting: 30m eligible requests/month, 3m independently reconciled transactions, peak 1200 rps and stress 2000 rps are separate load scenarios. P12 telemetry stress 950.4m requests/month is not the accounting denominator. 20% offered writes at peak does not imply 20% monthly reconciled unique transactions. P13 cost 27807.46768 SGD/month; P14 hypothetical delta +520 gives 28327.46768, not a new approved baseline. Three years P13 +18000 transition/exit =1019068.83648. Actual vs amortized views separate, allocate each meter once. No actual savings or budget approval.

Telemetry cardinality 5 services×2 regions×3 environments×20 routes×6 outcomes×10 replicas=36000 combinations; classic histogram 13 series each =>468000 series; 30s scrape over 30d gives 40.4352 billion samples. 50m sample budget permits ~579 average series, not compatible with worst-case. Remove unbounded labels, measure active series, retain unsampled bounded SLI counters and independent mandatory evidence. Sampling operational traces is not sampling financial audit. P13 alternative ingestion 129.9 GB versus stress 433.632 GB; C09 1013.376 vs 1997.46768 SGD, difference not realized savings. Network peak 1200×6 KiB×8×1.3=76.677 Mbit/s; Redis model 839.286 MB includes assumed overhead and headroom; measure actual object size, skew and failover. Do not assume serialized bytes equal billed bytes.

### 7.4 Fitness functions and operations

Fitness functions are automated or repeatable checks of architectural properties. They must bind to a specific artifact and environment; a passing namespace test cannot prove financial correctness. Hard gates fail closed; soft thresholds trigger review. Missing data is unknown, not pass. Operational runbooks define detection, owner, mitigation, abort, evidence and restoration; independent approval for writer activation and privileged changes.

| Fitness ID | Scenario | Check | Frequency / evidence |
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

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Corrective action |
|---|---|---|
| Architecture by fashion | Pattern chosen before drivers | Scenario-first evaluation |
| Diagram-only governance | Runtime drift invisible | Correspondence and fitness checks |
| Distributed monolith | Coordinated release and remote calls | Cohesive ownership and contract tests |
| Shared database as integration API | Hidden coupling and privilege bypass | Scoped authority and explicit contracts |
| Cache as authorization | Stale grants | Transaction-local SQL check |
| Exactly-once marketing | Duplicate external effect | Durable idempotency and reconciliation |
| Availability at any cost | Split brain or missing audit | Fail-safe hard constraints |
| Average-only benchmark | Tail and overload hidden | Offered/admitted/completed distributions |
| Unlimited retry | Cascading failure | Deadline and retry budget |
| Architecture test theater | Static pass mistaken for runtime proof | Independent positive/negative evidence |
| Premature abstraction | Unnecessary complexity | Localize observed volatility |
| Big-bang migration | Irreversible blast radius | Expand-contract and canary |
| Cost per HTTP 200 | Wrong value denominator | Independently reconciled transaction |
| Sampling mandatory audit | Missing evidence | Separate protected custody |

### 8.1 Inherited debt register (V-DOC)

| ID | Source | Gap | Priority | Owner | Closure criterion |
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

All sixteen items remain open. Additional Phase 05 blockers: zone capacity, rollout overlap, SQL reserve, cache fallback, broker recovery, conflicting RTO, RPO, common-mode failure, telemetry scope/cardinality, and unimplemented approval/target-lock/cryptographic verification. P15 staging IPAM proposal 10.41.8.0/22 instead of 10.40.8.0/22 remains a proposed correction, not deployed. Guide 01 does not supersede these decisions. Prioritize financial integrity and release assurance before optional decomposition.

## 09 — Testing and validation

### 9.1 Reproducible verification protocol

Define scenario, fixture, immutable digest, environment, identity, workload seed, expected independent manifest, positive control, fault, stop condition and reviewer before running. Use Testcontainers for local SQL integration, xUnit for invariants, contract tests for version compatibility, BenchmarkDotNet for microbenchmarks, k6 for open-loop workload and controlled nonproduction Azure drills for actual service behavior. Record tool versions, commands, raw outcomes and confidence intervals. Run baseline, warmup, steady state, stress, dependency loss, recovery and repeated trials. Compare candidates with identical data distribution, workload, infrastructure budget, security controls and evidence. Never load-test production without separate authorization. Zero observed violations is not proof of impossibility; rule of three gives approximate upper 95% rate 3/n only for independent Bernoulli trials with zero failures, not a guarantee for correlated financial faults.

| Test | Scenario | Acceptance evidence |
|---|---|---|

| T01 | QA-01 | p95 <=250 ms; report p99, rejects and timeouts; Open-loop k6 / raw histogram and outcome counts — NOT_EXECUTED |

| T02 | QA-02 | No unbounded queue; explicit admission contract; zero false commits; Stress run / offered vs admitted and SQL waits — NOT_EXECUTED |

| T03 | QA-03 | At least 20% validated safe connection reserve; measure pool wait; Connection inventory and load report — NOT_EXECUTED |

| T04 | QA-04 | Fallback <=250 reads/s; preserve writes; excess explicitly shed; Fault run / SQL and rejection counters — NOT_EXECUTED |

| T05 | QA-05 | Surviving capacity meets admitted contract; 24/39 balanced candidate; Zone drill / placement and latency — NOT_EXECUTED |

| T06 | QA-06 | Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup; Independent obligation manifest — NOT_EXECUTED |

| T07 | QA-07 | Measure 30/60/120 min candidates; unresolved target blocks approval; Timed recovery and reconciliation report — NOT_EXECUTED |

| T08 | QA-08 | Measure business RPO against 60 s candidate; no unexplained effects; Expected versus recovered ID manifest — NOT_EXECUTED |

| T09 | QA-09 | Zero unauthorized commits after revocation serialization point; Race tests and journal assertions — NOT_EXECUTED |

| T10 | QA-10 | Zero cross-tenant reads or effects; Positive and negative principal tests — NOT_EXECUTED |

| T11 | QA-11 | Zero self-approved journals; revision-bound proof; Race and replay tests — NOT_EXECUTED |

| T12 | QA-12 | One effect for same hash; changed hash rejected; Concurrent replay and expected manifest — NOT_EXECUTED |

| T13 | QA-13 | Zero unbalanced journals, overdrafts, missing mandatory audit/outbox; Independent queries and fault injection — NOT_EXECUTED |

| T14 | QA-14 | Zero old-writer commits; no new writer before exclusion proof; Independent former-writer exclusion test — NOT_EXECUTED |

| T15 | QA-15 | Only fee and posting contract owners touched; <=2 production modules candidate; Diff and dependency report — NOT_EXECUTED |

| T16 | QA-16 | All supported consumers parse; no semantic change to existing fields; Version matrix contract tests — NOT_EXECUTED |

| T17 | QA-17 | Same seed yields same invariant outcomes in 10 runs; Seeded test logs — NOT_EXECUTED |

| T18 | QA-18 | Zero unverified digest promotions; Independent verification manifest — NOT_EXECUTED |

| T19 | QA-19 | Identify affected dependency within 5 min candidate; missing signal unknown; Incident timeline and trace IDs — NOT_EXECUTED |

| T20 | QA-20 | Zero marker or token in exported logs/traces; Sink scan and source inventory — NOT_EXECUTED |

| T21 | QA-21 | Mandatory atomic audit retained; promotion quarantined until complete receipts; Failure drill and receipt manifest — NOT_EXECUTED |

| T22 | QA-22 | 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID; Actual and amortized ledger separately — NOT_EXECUTED |

| T23 | QA-23 | All critical steps keyboard operable; no inaccessible blocker in agreed test set; Manual and automated accessibility report — NOT_EXECUTED |

| T24 | QA-24 | All applicable deletion/hold receipts reconciled before release; Independent restore receipts — NOT_EXECUTED |

| T25 | QA-25 | No blind duplicate payment; unresolved outcome stays pending; Provider and SQL reconciliation — NOT_EXECUTED |

| T26 | QA-26 | No unauthorized effect; compatible rollback or forward; measure recovery; Release timeline and invariant tests — NOT_EXECUTED |

| T27 | QA-27 | Zero forbidden routes and target grants; healthy positive control; DNS TCP TLS and authorization reports — NOT_EXECUTED |

| T28 | QA-28 | Reject tenant/payment IDs as labels; measure active series against approved budget; Series inventory and billing export — NOT_EXECUTED |

| T29 | QA-29 | All required SQL features and financial tests pass before migration; Feature matrix and integration results — NOT_EXECUTED |

| T30 | QA-30 | Zero stale or mismatched manifest promotions; Independent negative tests — NOT_EXECUTED |

| T31 | QA-31 | Report energy estimate per reconciled transaction with method and uncertainty; target unresolved; Meter and emissions-factor provenance — NOT_EXECUTED |

| T32 | QA-32 | Authorized decrypt succeeds; unauthorized use denied; Rotation and restore transcript — NOT_EXECUTED |

### 9.2 Local arithmetic fixture (Python 3, standard library)

```python
from decimal import Decimal as D
from math import ceil, isclose
cost = sum(map(D, ['2200','2400','650','480','720','1800','560','2120','1997.46768','180','400','4800','1200','3000','4800','500']))
assert cost == D('27807.46768')
assert cost*36+D('18000') == D('1019068.83648')
for rps, steady, warm, overlap in [(1200,15,24,33),(2000,25,39,52)]:
    assert ceil(rps*.004/(.5*.65)) == steady
    assert 3*ceil(steady/2) == warm
    assert warm+ceil(warm*.25)+3 == overlap
assert 33*4+140 == 272
assert 33*3+140 == 239
assert 52*3+140 == 296
assert ceil(296/.8) == 370
assert 960-250 == 710
assert 66000/(350-240) == 600
assert isclose(55+600*1024/100/60,157.4)
assert 78-60 == 18
assert isclose((.0005+(1-.0005)*.001**2)*43200,21.6431784)
assert 5*2*3*20*6*10*13 == 468000
assert 468000*86400//30*30 == 40435200000
weights=[15,15,20,15,10,10,5,5,5]
a=[4,4,5,3,4,5,2,4,4]
b=[3,3,4,4,4,2,5,2,3]
print('Weighted scores',sum(w*s for w,s in zip(weights,a))/100,sum(w*s for w,s in zip(weights,b))/100)
print('Arithmetic fixture passed')
```

### 9.3 Evidence schema (proposed)

```json
{"scenario":"QA-13","test":"T13","artifactDigest":null,"environment":"synthetic-nonprod","status":"NOT_EXECUTED","expectedManifestDigest":null,"observedEvidence":[],"reviewer":null,"approval":null}
```

A digest identifies bytes, not authenticity; independent cryptographic verification, trusted signer, scope, freshness and custody are unimplemented contracts. No approval is inferred from a JSON field. Record failures and missing evidence explicitly.

## 10 — Production readiness checklist

All gates below remain pending. A proposed threshold or static arithmetic pass is not runtime acceptance.

- [ ] G01 / QA-01 — Product / customer latency: p95 <=250 ms; report p99, rejects and timeouts. Independent evidence: Open-loop k6 / raw histogram and outcome counts.

- [ ] G02 / QA-02 — SRE / growth: No unbounded queue; explicit admission contract; zero false commits. Independent evidence: Stress run / offered vs admitted and SQL waits.

- [ ] G03 / QA-03 — DBA / reserve: At least 20% validated safe connection reserve; measure pool wait. Independent evidence: Connection inventory and load report.

- [ ] G04 / QA-04 — Payments / dependency loss: Fallback <=250 reads/s; preserve writes; excess explicitly shed. Independent evidence: Fault run / SQL and rejection counters.

- [ ] G05 / QA-05 — SRE / zone resilience: Surviving capacity meets admitted contract; 24/39 balanced candidate. Independent evidence: Zone drill / placement and latency.

- [ ] G06 / QA-06 — Integration / timely obligations: Drain within 600 s ideal target at 350 unique/s and 240 arrivals/s; measure startup. Independent evidence: Independent obligation manifest.

- [ ] G07 / QA-07 — Business continuity / outage: Measure 30/60/120 min candidates; unresolved target blocks approval. Independent evidence: Timed recovery and reconciliation report.

- [ ] G08 / QA-08 — Financial control / loss: Measure business RPO against 60 s candidate; no unexplained effects. Independent evidence: Expected versus recovered ID manifest.

- [ ] G09 / QA-09 — Identity / revoked access: Zero unauthorized commits after revocation serialization point. Independent evidence: Race tests and journal assertions.

- [ ] G10 / QA-10 — Security / tenant isolation: Zero cross-tenant reads or effects. Independent evidence: Positive and negative principal tests.

- [ ] G11 / QA-11 — Financial control / segregation: Zero self-approved journals; revision-bound proof. Independent evidence: Race and replay tests.

- [ ] G12 / QA-12 — Payments / duplicate prevention: One effect for same hash; changed hash rejected. Independent evidence: Concurrent replay and expected manifest.

- [ ] G13 / QA-13 — Financial control / accounting: Zero unbalanced journals, overdrafts, missing mandatory audit/outbox. Independent evidence: Independent queries and fault injection.

- [ ] G14 / QA-14 — Recovery / split brain: Zero old-writer commits; no new writer before exclusion proof. Independent evidence: Independent former-writer exclusion test.

- [ ] G15 / QA-15 — Engineering / change cost: Only fee and posting contract owners touched; <=2 production modules candidate. Independent evidence: Diff and dependency report.

- [ ] G16 / QA-16 — Integration / compatibility: All supported consumers parse; no semantic change to existing fields. Independent evidence: Version matrix contract tests.

- [ ] G17 / QA-17 — QA / reproducibility: Same seed yields same invariant outcomes in 10 runs. Independent evidence: Seeded test logs.

- [ ] G18 / QA-18 — Supply chain / trust: Zero unverified digest promotions. Independent evidence: Independent verification manifest.

- [ ] G19 / QA-19 — SRE / diagnosis: Identify affected dependency within 5 min candidate; missing signal unknown. Independent evidence: Incident timeline and trace IDs.

- [ ] G20 / QA-20 — Privacy / confidentiality: Zero marker or token in exported logs/traces. Independent evidence: Sink scan and source inventory.

- [ ] G21 / QA-21 — Audit / accountability: Mandatory atomic audit retained; promotion quarantined until complete receipts. Independent evidence: Failure drill and receipt manifest.

- [ ] G22 / QA-22 — Finance / affordability: 100% invoice bridge or explicit unresolved variance; unit cost per reconciled ID. Independent evidence: Actual and amortized ledger separately.

- [ ] G23 / QA-23 — Accessibility / inclusion: All critical steps keyboard operable; no inaccessible blocker in agreed test set. Independent evidence: Manual and automated accessibility report.

- [ ] G24 / QA-24 — Privacy / restore: All applicable deletion/hold receipts reconciled before release. Independent evidence: Independent restore receipts.

- [ ] G25 / QA-25 — Integration / ambiguous settlement: No blind duplicate payment; unresolved outcome stays pending. Independent evidence: Provider and SQL reconciliation.

- [ ] G26 / QA-26 — Platform / deployment: No unauthorized effect; compatible rollback or forward; measure recovery. Independent evidence: Release timeline and invariant tests.

- [ ] G27 / QA-27 — Security / network isolation: Zero forbidden routes and target grants; healthy positive control. Independent evidence: DNS TCP TLS and authorization reports.

- [ ] G28 / QA-28 — SRE / cardinality: Reject tenant/payment IDs as labels; measure active series against approved budget. Independent evidence: Series inventory and billing export.

- [ ] G29 / QA-29 — Architecture / portability: All required SQL features and financial tests pass before migration. Independent evidence: Feature matrix and integration results.

- [ ] G30 / QA-30 — Risk / governance: Zero stale or mismatched manifest promotions. Independent evidence: Independent negative tests.

- [ ] G31 / QA-31 — Sustainability / resource use: Report energy estimate per reconciled transaction with method and uncertainty; target unresolved. Independent evidence: Meter and emissions-factor provenance.

- [ ] G32 / QA-32 — Operations / key recovery: Authorized decrypt succeeds; unauthorized use denied. Independent evidence: Rotation and restore transcript.

- [ ] All original CT-001–030 tests and evidence reviewed; D01–D16 remain tracked.
- [ ] Actual business owners reconcile 30/60/120-minute recovery targets and RPO.
- [ ] Release approval, target lease and cryptographic verifier implemented and independently tested.
- [ ] Canonical repository builds with pinned tools; actual MI compatibility and service-specific networking validated.
- [ ] Applicable regulatory obligations and record classes approved by accountable compliance owners.
- [ ] No unresolved mandatory integrity, authorization, privacy or fencing blocker at release.

## 11 — Architecture Decision Record — ADR-ARCH-001

**Title:** Scenario-driven architecture with a cohesive financial core and evidence-based extraction. **Status:** Proposed. **Context:** Phase 04/05 require one financial authority, independent duties and private recoverable deployment. Phase 06 acceptance unknown. Current workload and costs are illustrative. **Decision:** use quality attribute scenarios and hard constraints before weighted evaluation; prefer a modular payment core with separate independently scoped BFF, relay, settlement and reconciliation workloads; extract services only after demonstrating independent change or scaling benefit without weakening invariants. Use clean/hexagonal dependency direction where it localizes real volatility. Maintain SQL transaction authority, current grants, durable idempotency, audit/outbox, external reconciliation and exclusive writer fencing. ACA candidate and conditional AKS unchanged. **Alternatives:** distributed intake/orchestration/posting with one authority; single undifferentiated application rejected where independent duties collapse; independently writable ledger services rejected for this workload. **Consequences:** simpler local consistency and fewer network hops, shared core release and failure domain, need strict module rules and resource isolation. **Risks:** SQL saturation, common-mode failures, unimplemented assurance and fence, recovery objectives unresolved. **Review triggers:** measured change amplification, independent team ownership, load envelope breach, new legal constraint, provider incompatibility or material cost shift. **Evidence:** QA-01–32, FF01–12, original CT/TS/EV and Phase 05 gates. **Approval:** none; business, architecture, financial control, security and operations must review. This ADR does not close inherited debt or approve a production architecture.

## 12 — Official references and further reading

V-REF denotes limited public catalog verification on 24 December 2026, not full standards text or conformance. Other entries are official starting pointers, not individually retrieved or version-validated in this run.

| ID | Reference | Status |
|---|---|---|
| R01 | [ISO/IEC/IEEE 42010:2022](https://www.iso.org/standard/74393.html) | V-REF: scope and edition |
| R02 | [ISO/IEC 25010:2023](https://www.iso.org/standard/78176.html) | V-REF: nine-characteristic model and edition |
| R03 | [ISO standards catalog](https://www.iso.org/standards.html) — ISO/IEC 25019 quality in use | Pointer |
| R04 | [SEI architecture research](https://www.sei.cmu.edu/) — QAW, ADD, ATAM, CBAM | Pointer |
| R05 | [C4 model](https://c4model.com/) | Pointer |
| R06 | [Microsoft Azure Architecture Center](https://learn.microsoft.com/en-us/azure/architecture/) | Pointer |
| R07 | [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |
| R08 | [Azure Cloud Adoption Framework](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/) | Pointer |
| R09 | [.NET architecture guides](https://learn.microsoft.com/en-us/dotnet/architecture/) | Pointer |
| R10 | [C# documentation](https://learn.microsoft.com/en-us/dotnet/csharp/) | Pointer |
| R11 | [ASP.NET Core](https://learn.microsoft.com/en-us/aspnet/core/) | Pointer |
| R12 | [EF Core](https://learn.microsoft.com/en-us/ef/core/) | Pointer |
| R13 | [SQL Server](https://learn.microsoft.com/en-us/sql/) | Pointer |
| R14 | [Azure SQL Managed Instance](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/) | Pointer |
| R15 | [Azure Container Apps](https://learn.microsoft.com/en-us/azure/container-apps/) | Pointer |
| R16 | [AKS](https://learn.microsoft.com/en-us/azure/aks/) | Pointer |
| R17 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R18 | [Service Bus](https://learn.microsoft.com/en-us/azure/service-bus-messaging/) | Pointer |
| R19 | [Microsoft Entra](https://learn.microsoft.com/en-us/entra/) | Pointer |
| R20 | [Key Vault](https://learn.microsoft.com/en-us/azure/key-vault/) | Pointer |
| R21 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/) | Pointer |
| R22 | [Terraform](https://developer.hashicorp.com/terraform/docs) | Pointer |
| R23 | [OpenTelemetry](https://opentelemetry.io/docs/) | Pointer |
| R24 | [xUnit](https://xunit.net/) | Pointer |
| R25 | [Testcontainers for .NET](https://dotnet.testcontainers.org/) | Pointer |
| R26 | [NetArchTest](https://github.com/BenMorris/NetArchTest) | Pointer |
| R27 | [ArchUnitNET](https://github.com/TNG/ArchUnitNET) | Pointer |
| R28 | [BenchmarkDotNet](https://benchmarkdotnet.org/) | Pointer |
| R29 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R30 | [Google SRE books](https://sre.google/books/) | Pointer |
| R31 | [Team Topologies](https://teamtopologies.com/) | Pointer |
| R32 | [FinOps Foundation](https://www.finops.org/) | Pointer |
| R33 | [MAS](https://www.mas.gov.sg/) | Pointer; entity-specific applicability unresolved |
| R34 | [PDPC Singapore](https://www.pdpc.gov.sg/) | Pointer; legal review required |
| R35 | [WCAG 2.2](https://www.w3.org/TR/WCAG22/) | Pointer |

### Next guide

Guide 02 — Requirements & Architecture Traceability (`requirements-architecture-traceability-decision-guide.md`): turn QA-01–QA-32 scenarios into a versioned requirements baseline, map business drivers and ASRs to architecture elements, ADRs, controls, tests and independently verifiable evidence; preserve original Phase 04/05 identifiers and unresolved targets. No knowledge assessment.

### Local validation record

Python 3.13.5 executed the embedded arithmetic fixture successfully; JSON example parsed; ordered 12 headings, paired fences and 32 scenario rows checked. Weighted scores independently recalculated. No C# compilation, SQL execution, cloud provisioning, benchmark, security or recovery test, Mermaid rendering, full reference audit or independent approval. `dotnet` available: False. Source documents unchanged.
