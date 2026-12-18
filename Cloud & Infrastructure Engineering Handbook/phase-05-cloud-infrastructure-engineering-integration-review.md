# Phase 05 — Cloud & Infrastructure Engineering Integration Review & Capstone

Baseline: 17 December 2026. **Authored audit; implementation acceptance pending.** V-DOC = observed source; S = local static check; P = proposed; U = unknown; E = executed runtime test; A = independent approval. No cloud E or A.

## 01 — Core principles and mental models

The roadmap requires reproducible secure infrastructure and cloud deployment, culminating in a private-networked banking environment. Authoring is not execution. Financial authority, current tenant authorization, distinct maker/checker, durable idempotency, atomic journal/outbox, independent reconciliation and exclusive writer fencing are hard gates. No real customer data or credentials.

### Source inventory (S)

Counts are lexical: numbered top-level headings, opening fences, Mermaid fences, table-row lab/test/gate identifiers and reference URLs; counts are not coverage proof. SHA-256 identifies exact input bytes.

| Source | Bytes | Lines | Sections | Fences / Mermaid | Lab / test / gate rows | URLs | SHA-256 |
|---|---:|---:|---:|---|---|---:|---|
| cloud-architecture-fundamentals-decision-guide.md | 88005 | 993 | 12 | 20 / 9 | 0 / 32 / 0 | 40 | `190ce5f9173bf02ac32d39893bd63e6028623e168a141cb1ff0c8c4617555d31` |
| cloud-landing-zones-governance-decision-guide.md | 81966 | 926 | 12 | 19 / 7 | 22 / 0 / 0 | 50 | `2ef07af0395ae2667ba6357839947fffa3f93f42dfc81afbbae19e759d2049db` |
| cloud-infrastructure-as-code-decision-guide.md | 113793 | 1416 | 12 | 32 / 9 | 28 / 0 / 0 | 60 | `f7e335293abd6983985dc345fb6c4dbe7f70213473d2b19d14e65f62a6696c2d` |
| cloud-networking-decision-guide.md | 103785 | 1198 | 12 | 22 / 9 | 30 / 0 / 0 | 62 | `449462ce83bf82b3656a8dbc7f7c46edb021648210270c47b21185fd971753b2` |
| cloud-identity-iam-decision-guide.md | 101953 | 1065 | 12 | 24 / 7 | 34 / 0 / 0 | 66 | `bf1312bc2d7d5d798a06b65f545b2f059c3d2473f416a20e17135bd93f3d307b` |
| cloud-compute-architecture-decision-guide.md | 100540 | 1103 | 12 | 22 / 10 | 36 / 0 / 0 | 64 | `3d37c3ab84bcee2b6058e822e95eed53827731278dc1703ce04d1e99a6cc2dd7` |
| cloud-container-engineering-decision-guide.md | 130033 | 1403 | 12 | 34 / 13 | 0 / 0 / 0 | 73 | `19bb96ca513c45d1eb7c1624de464461130b767b459ee78d783da31a0a386070` |
| cloud-kubernetes-fundamentals-decision-guide.md | 137967 | 1800 | 12 | 45 / 13 | 43 / 0 / 0 | 71 | `f9408aa29f9def5383c23c0128cb65164937168013eb777e16d22b35d0c5f807` |
| cloud-kubernetes-production-architecture-decision-guide.md | 109517 | 1414 | 12 | 31 / 11 | 50 / 0 / 0 | 73 | `441b6533869dc2cf8669cb59c4eed8daef79cebd6265cd50dfd38693b1139af6` |
| cloud-data-platforms-decision-guide.md | 114133 | 1237 | 12 | 26 / 12 | 50 / 64 / 0 | 74 | `ffee9f0c3840722a16d0af4369a59605b83a4764abdda8869f39e33b246c14fc` |
| cloud-resilience-multi-region-decision-guide.md | 101842 | 1004 | 12 | 16 / 9 | 50 / 64 / 0 | 72 | `c6ef9af96de61affa061ef98345e5637c54e899c22528bc08aaa91c95f986af4` |
| cloud-observability-decision-guide.md | 135088 | 1378 | 12 | 37 / 8 | 50 / 60 / 0 | 74 | `e04ad458ca6491688a270cac777513733e99af8fd3f3a860f874728ec39d8bfc` |
| cloud-cost-capacity-engineering-decision-guide.md | 105872 | 1061 | 12 | 21 / 8 | 50 / 60 / 0 | 73 | `ec843a73057832dcb890e9a0420a449fb9f4b7ceb988c43f36f4d97ea87eae81` |
| cloud-infrastructure-cicd-change-control-decision-guide.md | 102928 | 1087 | 12 | 26 / 10 | 50 / 60 / 0 | 72 | `5495e9cc14a9883f454d06b6f8b48d05e76ddd117306cbc92afb9e6047ffba48` |
| cloud-reference-architecture-decision-guide.md | 84915 | 1029 | 12 | 24 / 11 | 32 / 0 / 0 | 31 | `5f8a9ffa5379ba503e9a0b12df3526bd3c961d656b10f3714eaf38db777154a6` |
| phase-04-security-engineering-integration-review.md | 93872 | 1608 | 12 | 19 / 7 | 0 / 0 / 0 | 41 | `82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7` |
| enterprise-engineering-master-roadmap.md | 42980 | 619 | 0 | 1 / 1 | 0 / 0 / 0 | 17 | `973401a4ff2a67830156c498e188694ebd3b407095356cdcdf26442c841cc446` |

All 15 guides passed ordered heading and even fence-count assertions. This is not a Markdown parser or semantic review of every example. Roadmap status is stale relative to authored corpus.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart TD
  Customer --> WAF --> APIM --> BFF --> API
  Workforce --> API
  API --> SQL[Single SQL authority]
  API --> Redis[Derived cache]
  SQL --> Relay --> Bus --> Worker --> Provider
  SQL --> Recon[Independent reconciliation]
  Provider --> Recon --> Evidence[Protected evidence]
  SQL -. replication .-> DR[Fenced recovery SQL]
```

### Decision register — source ADR excerpts

The following are actual ADR sections, retained as evidence rather than new approvals. The integration disposition for every ADR is conditional adoption; review on failed acceptance, changed dependency or changed legal scope.

#### ADR-CLOUD-001 — cloud-architecture-fundamentals-decision-guide.md, line 898

**Title:** Select a managed-service-first Azure deployment model for the synthetic banking cell, with explicit compatibility and recovery exceptions.

**Status:** Proposed; neither production approved nor deployed.  
**Decision owners:** Enterprise architecture, platform engineering, database owner, business service owner; independent review by security/risk, finance and legal where applicable.

**Context:** The Phase 04 banking design requires transaction-local authorization, one financial authority, durable obligations, tenant separation, private connectivity and verifiable recovery. Phase 05 must provision a reproducible environment without duplicating the application. Candidate public-cloud infrastructure must meet approved residency, supplier, audit, cost and exit constraints.

**Decision:** Prefer a private-networked Azure landing zone and managed PaaS where compatibility permits. ACA for stateless containerized API/BFF; App Service as benchmark alternative. Use AKS only for justified worker/policy exercises, otherwise ACA jobs/workers. Evaluate SQL MI against canonical SQL Server 2022 baseline and use SQL VM if necessary; do not assume SQL DB equivalence. Evaluate Azure Managed Redis, Service Bus and Key Vault with private connectivity, managed/workload identity and per-service roles. Prefer Bicep for Azure-native IaC; separate Terraform lab for portability learning. GitHub Actions with OIDC federation is proposed primary pipeline; Azure DevOps is an alternative. Use OpenTelemetry plus Azure Monitor/Sentinel with separate protected audit. Choose primary and recovery SKU/regions only after current evidence and legal approval. No dual writers.

| Alternative | Benefits | Reasons not selected as default |
|---|---|---|
| VM-centric | Full guest and instance control | Patch, hardening, recovery and labor burden |
| App Service only | Simple HTTP hosting | May be sufficient; compare container/event requirements |
| AKS everywhere | Rich Kubernetes API and policies | Cluster burden without demonstrated requirement |
| Fully serverless Functions | Event-triggered scaling | Not universal fit for sustained API and complex domain workload |
| Hybrid | Retain legacy dependencies | WAN and operational coupling; use when required |
| Multi-cloud active-active | Potential provider diversification | High semantic/operational complexity, financial fencing risk |
| On-prem | Existing investment and control | Slower elasticity/provisioning in scenario; compare actual TCO |

**Consequences:** Reduced guest management for selected PaaS, increased dependency on service APIs, quota, vendor contracts and control planes. Need managed service compatibility testing, private DNS and data-plane authorization, vendor exit test, telemetry allocation and operational training. Keep SQL financial invariants independent of hosting. No implicit conclusion that PaaS is cheaper: hypothetical 36-month TCO shows near parity with on-prem.

**Review triggers:** feature retirement or tier change; new regulation or outsourcing terms; region/zone availability change; failed compatibility or recovery test; measured p95 or error budget breach; cost forecast deviates >20% (proposed trigger); sustained AKS operating burden; concentration risk change; Phase 04 critical debt closure or new control failure. Reopen decision rather than silently changing architecture.

**Acceptance:** L01–L18 completed as applicable, T01–T32 evidence recorded, mandatory gates G01–G32 addressed and independently accepted. No production deployment authorized by this ADR alone. Rollback plan includes schema compatibility, old writer fencing and forward recovery of financial state, not restoring outdated committed ledger to hide failure.

#### ADR-CLOUD-002 — cloud-landing-zones-governance-decision-guide.md, line 843

**Title:** Federated workload autonomy within centrally governed and isolated Azure landing zones.  
**Status:** Proposed; design authored, not deployed or approved.  
**Context:** ADR-CLOUD-001 selects managed-service-first Azure subject to compatibility, legal and operational evidence. Phase 04 demands financial authority, isolation, independent assurance and recovery. A flat shared subscription undermines environment boundaries; overcentralized operations delay safe delivery.  
**Decision:** One workforce tenant by default with separate customer identity trust; shallow management hierarchy organized by policy archetype; dedicated environment subscriptions for the banking cell; distinct prod/nonprod connectivity, private data paths, scoped runtime/deployment/remediation identities; production-grade staging and DR with no live writer; centrally versioned policy, evidence and vending; delegated workload ownership. Bicep primary, Terraform separate comparison lab, GitHub Actions OIDC primary, Azure DevOps alternative. Select regions/SKUs and shared service placement only after current availability, cost, compatibility, legal and resilience evidence. No standing broad privilege or self-approved exceptions.  
**Alternatives:** Flat subscription (low setup, high blast radius); fully separate tenants (stronger administrative boundary, greater lifecycle complexity); unrestricted team-owned subscriptions (autonomy, inconsistent controls); centralized all-change platform (consistency, throughput bottleneck); Virtual WAN first (potential transit scale, premature complexity).  
**Consequences:** Additional subscriptions, identities, DNS/firewall ownership, evidence and shared cost allocation. Better scope and responsibility separation, but inherited privileges and common dependencies still require testing. Policy rollout and central service failures require controlled recovery. Preserve SQL financial invariants regardless of environment.  
**Acceptance:** L01–L22, TS-001–040 and mandatory G-001–044 with actual evidence; institution-specific obligations approved; Phase 04 blocking debt not silently closed.  
**Review triggers:** new geography/tenant, new regulated service, acquisition, quota constraints, policy/provider change, identity compromise, material supplier change, repeated drift, failed recovery or cost variance.  
**Owners:** enterprise architecture, platform, network, identity, payments and security/risk; finance and legal/privacy consulted; independent assurance required. Actual signatures pending.

#### ADR-CLOUD-003 — cloud-infrastructure-as-code-decision-guide.md, line 1308

**Title:** Bicep-first Azure infrastructure delivery with independently owned Terraform alternative, explicit state custody and governed changes.

**Status:** Proposed; authored and selected documentation reviewed; not deployed or approved.

**Context:** ADR-CLOUD-001 prefers managed services subject to compatibility and risk evidence. ADR-CLOUD-002 defines governed environment subscriptions, platform vs workload ownership, distinct identities and centralized evidence. The Phase 04 capstone requires one financial authority, durable idempotency, tenant isolation, maker-checker, independent reconciliation, controlled keys and regional write fencing. IaC must encode these boundaries without creating new application or financial state machines.

**Decision:** Use Bicep for Azure-native platform/application roots with versioned modules, approved parameters, resource ownership registry and scope-specific federated delivery identities. Use Terraform in a separately owned authorized sandbox with private Azure Storage backend, state locking, environment/component isolation, pinned providers/modules and saved plans. No resource is managed by both tools. Shared objects are referenced through documented nonsecret contracts. Prefer Azure Verified Modules after checking versions and defaults, with thin bank-specific wrappers. Use incremental ARM deployment by default, explicit reviewed retirement or carefully tested stacks for deletion; treat what-if as preview, not immutable execution plan. Independent approval and artifact digest, policy checks, re-preview/replan on change, runtime probes and protected evidence are mandatory. Separate infrastructure, application and database migration lifecycles. GitHub Actions OIDC primary; Azure DevOps federation as an alternate noncompeting pipeline. No deployment may bypass financial writer fencing or mandatory security controls.

| Alternative | Trade-off | Disposition |
|---|---|---|
| ARM JSON only | Native but verbose and less maintainable | Retain generated artifact, prefer Bicep source |
| Terraform primary everywhere | Multi-provider workflow and strong state management, extra custody burden | Valid alternative if future provider needs justify |
| Manual portal/scripts | Quick initial changes, weak repeatability | Emergency authorized changes only, reconcile intent |
| Dual Bicep/Terraform ownership | Conflicting controllers and deletion risks | Reject |
| Single all-environment root | Fewer files, broad authority and blast radius | Reject |
| Fully automated apply from PR | Fast changes, insufficient trust and destructive review | Reject for protected environments |

**Consequences:** More module contracts, separately owned roots, protected artifacts, independent verification and state recovery procedures. Increased upfront governance but reduced unmanaged change and cross-environment risk. Provider upgrades, API deprecations, preview limitations and toolchain availability remain risks. Terraform alternative teaches portability of workflow, not equivalent service semantics. Cost and capacity must be checked for replacement and surge. State and evidence are sensitive operational assets.

**Acceptance:** Execute L01–L28 as applicable; pass TS-001–048 mandatory tests and G-001–048 gates for scope; prove two reproducible sandbox cycles; independently reconcile cleanup and charges; demonstrate denied cross-environment access; preserve financial invariants. If an expensive production-like component is not deployed, mark that acceptance evidence pending, not waived. No production approval by document completion.

**Review triggers:** new provider/cloud, major compiler/provider/module upgrade, deployment stack behavior change, state loss, identity compromise, cross-environment access incident, repeated drift, significant cost deviation, regulatory or supplier change, financial reconciliation failure, or recovery topology change.

**Owners:** enterprise architecture, platform engineering, application delivery, network, identity, data, security and FinOps; independent assurance and business risk approval required. Actual signatures pending.

#### ADR-CLOUD-004 — cloud-networking-decision-guide.md, line 1088

**Title:** Environment-isolated hub-and-spoke banking connectivity with private data paths, explicit routing and independently verified authorization.

**Status:** Proposed; authored and selected official references checked; not deployed, tested or independently approved.

**Context:** ADR-CLOUD-001 selects managed-service-first Azure; ADR-CLOUD-002 establishes governed environment subscriptions and separate connectivity; ADR-CLOUD-003 specifies Bicep primary and independent Terraform lab. Phase 04 requires financial authority, isolation, durable idempotency, reconciliation and writer fencing. Public customer ingress is necessary but public data access is not. Hybrid links may be required by approved bank/supplier dependencies. Regions, tiers and regulatory applicability are not settled.

**Decision:** Use distinct production/nonproduction connectivity hubs or equivalent independently enforced routing domains, production-grade staging and DR, IPAM-managed nonoverlapping prefixes, reviewed peering/UDR/BGP, approved WAF/APIM ingress, centrally controlled egress via supported firewall design, private endpoints/native private paths with environment-specific DNS, explicit public access restrictions, and least-privilege workload identity. Prefer ACA internal workload-profile environment for API; AKS Overlay only when justified and compatible. Use SQL MI dedicated subnet after compatibility/intent-policy validation, SQL VM fallback if necessary. Keep Redis derived only, Service Bus durable obligations, Key Vault managed custody, ACR digest pulls and protected OTel/Monitor audit paths. No dual writer. Use Bicep modules under approved owners, separate Terraform sandbox and independently verified path matrix. Use VNet flow logs for new designs. Validate actual source network, DNS, effective route, TLS, target authorization and application invariants.

| Alternative | Benefit | Reason not default |
|---|---|---|
| Flat VNet | Simple | Weak environment isolation and shared blast radius |
| Virtual WAN first | Managed transit at scale | More complexity/cost before justified multi-site need |
| Public PaaS endpoints with firewall | Simpler DNS | Public surface and exception burden |
| NVA everywhere | Custom features | Guest operations and HA complexity |
| AKS flat networking everywhere | Routable pod addresses | IP demand and unnecessary cluster burden |
| Global active-active writes | Lower regional latency potential | Financial fencing and consistency risks |

**Consequences:** Additional DNS, routing, firewall, endpoint and identity ownership; higher fixed network cost; stronger explicit path boundaries but not automatic isolation. Shared identity, DNS, telemetry and provider control planes remain common-mode risks. Service compatibility and current limits must be verified. Policy changes may disrupt managed dependencies; use progressive changes and negative tests. Retain independent reconciliation and local transaction authority.

**Acceptance:** L01–L30, TS-001–050 and mandatory G-001–048 actual evidence; independent approval and applicability assessment; no open blocking Phase 04 debt hidden by cloud deployment. Mandatory cross-environment deny and financial invariant tests must pass. Cost and availability targets need measured evidence.

**Review triggers:** new region/tenant/supplier, CIDR overlap, service tier change, significant traffic increase, SNAT/latency saturation, new IPv6 requirements, identity or DNS incident, firewall rule drift, failed recovery, regulatory or provider feature change.

**Owners:** platform/network architecture, workload teams, identity/security, database and financial control, FinOps, independent risk/compliance. Approval signatures pending.

#### ADR-CLOUD-005 — cloud-identity-iam-decision-guide.md, line 961

**Title:** Environment-specific, responsibility-bound cloud identities with deterministic secretless authentication and independently verified least privilege.

**Status:** Proposed; authored design with selected reference checks; not deployed, tested or approved.

**Context:** ADR-CLOUD-001 selects managed-service-first Azure; ADR-CLOUD-002 defines governed environment subscriptions; ADR-CLOUD-003 establishes Bicep primary and independently owned Terraform alternative; ADR-CLOUD-004 defines private connectivity and explicit denied routes. Phase 04 requires current transaction authorization, tenant isolation, distinct maker/checker, one SQL financial authority, durable outbox and reconciliation. Reachability and token validity do not establish business authority. Cloud identity must remain recoverable, attributable and independently testable.

**Decision:** One workforce tenant by default, distinct customer identity trust; explicit token profiles and durable actor mapping. Separate human, platform, deployment, grant, remediation, runtime, monitoring and reconciliation identities by responsibility and environment. Use MI on supported Azure hosts (UAMI for stable lifecycle where justified, SMI for parent-bound), AKS workload identity with exact federation, GitHub OIDC primary and Azure DevOps alternative. Use deterministic production Azure Identity credentials and service-specific target grants, not broad ARM roles. Separate SQL procedure execution from DDL and administrative rights. Use Entra Redis auth with token renewal, Service Bus sender/receiver separation and ACR role mode-aware repository access. Govern human privileges via PIM, CA, reviews and tested emergency access. Centralize protected evidence, not financial authorization. Bicep role modules and separate Terraform lab follow ownership registry. Keep no dual writer in DR; prove target permissions without enabling write authority.

| Alternative | Advantage | Reason not default |
|---|---|---|
| Shared service principal with secret | Broad legacy compatibility | Long-lived credential and shared blast radius |
| One UAMI for all environments | Easy onboarding | Weak isolation, poor attribution |
| Default credential chain in production | Convenience | Unintended identity fallback |
| Broad Contributor runtime | Fast initial integration | Excess ARM/indirect privilege |
| Central authorization service as sole financial authority | Uniform policy | Race with current SQL state and common-mode failure |
| Separate workforce tenant per environment | Strong administrative boundary | Complexity without demonstrated need; revisit if required |

**Consequences:** More principals, role assignments, reviews, federation configuration and service-specific tests. Reduced shared credential risk and clearer audit attribution. Token acquisition/renewal, role propagation, emergency access and licensing need operational ownership. Indirect privilege via workload deployment remains a critical threat. No static proof of regulatory compliance.

**Acceptance:** L01–L34, TS-001–054 and mandatory G-001–052 with actual evidence, approved supplier/regulatory applicability and open Phase 04 blockers addressed. Independent security and financial control signoff. Review after identity/provider/SDK change, new service or tenant, entitlement change, unexpected grant drift, compromise, failed recovery, role mode change or major cost variance. Owners: IAM platform, workload owners, database owner, SOC, payments, independent risk; actual signatures pending.

#### ADR-CLOUD-006 — cloud-compute-architecture-decision-guide.md, line 1000

**Title:** Managed-service-first compute placement with measured workload capacity, bounded dependency concurrency and evidence-driven release.

**Status:** Proposed; documentation and selected references reviewed; runtime benchmark, deployment and independent approval pending.

**Context:** ADR-CLOUD-001–005 establish managed-service-first architecture, environment isolation, Bicep ownership, private routes and narrowly scoped identities. The banking capstone requires durable SQL authority and financial invariants across all compute hosts. Compute choice must account for operational cost, workload lifecycle, regional capacity and failure behavior rather than product preference.

**Decision:** Prefer ACA for stateless API/BFF and continuous workers, subject to controlled comparison with App Service, AKS and VMSS. Use ACA Jobs for bounded scheduled reconciliation/reporting, Functions for suitable event handlers/durable workflows, and AKS only for demonstrated orchestration or placement needs. Use VMs for justified guest-level compatibility. Keep independent reconciliation separate from posting authority. Select minimum warm replicas, resource requests/limits, maximum scale and downstream connection/concurrency budgets jointly. Deploy immutable signed artifacts using scoped identities and Bicep; Terraform only in separately owned lab. Use progressive rollout, compatible schema changes, bounded shutdown and independently verified financial recovery. Do not approve a candidate on hypothetical score or cost alone.

**Alternatives:** App Service first (simple HTTP hosting, plan coupling and event scaling differences); AKS first (rich orchestration, higher operational burden); VMSS first (guest control, patch and recovery burden); Functions everywhere (event-oriented execution and hosting limits). All remain viable conditional alternatives; comparative runtime evidence is pending.

**Consequences:** Reduced guest operations for chosen managed platforms, increased reliance on service-specific scale, revision, identity and network contracts. Need measured warm/cold capacity, regional quota, dependency budgets, controlled release and exit testing. May retain multiple platforms only where workload requirements justify complexity. Costs remain illustrative until billing evidence exists.

**Acceptance:** L01–L36 and applicable TS-001–054 and G-001–050 with actual evidence. Hard financial/security gates cannot be waived by higher weighted score. No dual writer. Phase 04 blocking debt remains open until verified. Business owner, platform, database, security, finance and independent risk reviewers must approve the result.

**Review triggers:** material traffic or latency changes, runtime/SKU retirement, new hosting capabilities, quota or regional capacity constraints, failed recovery, excessive cost variance, security incident, repeated throttling or dependency saturation, new regulatory obligations.

#### ADR-CLOUD-007 — cloud-container-engineering-decision-guide.md, line 1294

**Title:** Reproducible, digest-bound .NET container artifacts with restricted runtime and independent continuous supply-chain assurance.

**Status:** Proposed; documentation authored, selected official claims checked; no deployment, build, scan, signature verification, benchmark or approval performed.

**Context:** ADR-CLOUD-001–006 define managed-service-first hosting, environment isolation, Bicep primary ownership, private networking, scoped secretless identity and workload placement. The Phase 04 banking cell requires one financial authority, tenant isolation, maker-checker, durable outbox/inbox, idempotency, independent reconciliation and writer fencing. Container packaging must support those contracts, not replace them. Reproducible build and artifact integrity are necessary but do not prove financial correctness or runtime security.

**Decision:** Build separate API, relay, settlement, reconciliation and reporting artifacts from canonical repository with approved .NET 10/C# 14 SDK, locked dependencies, pinned base/platform digests and trusted BuildKit multi-stage builds. Prefer conventional glibc ASP.NET runtime as compatibility baseline; evaluate chiseled/minimal alternatives using tests and actual performance. Use numeric non-root, restricted capabilities, read-only filesystem where supported, bounded resources, controlled writable paths and graceful shutdown. Generate per-platform SBOM/scans, trusted provenance and signatures; independently verify exact digest and signer before promotion and continuously reassess deployed inventory. Use private ACR with repository-scoped roles appropriate to registry mode, distinct pull/build/runtime/deployment/grant identities and protected retention of active/rollback digests. Prefer ACA for API/workers and bounded ACA Jobs, AKS only when justified; apply supported runtime and admission controls without assuming parity. Use Bicep primary; Terraform alternative only in distinct ownership scope. Preserve financial invariants across rollout, rollback, outage and recovery. Do not approve preview-only controls as production enforcement without explicit supported alternative or risk decision.

**Alternatives:** (1) per-environment rebuilds: simple customization but weak artifact equivalence; (2) SDK container publishing: viable for simpler supported projects, evaluate policy controls; (3) all chiseled/Alpine: smaller footprint but unproven compatibility; (4) VM-only hosting: guest control but higher operations; (5) AKS everywhere: richer admission and scheduling but higher complexity; (6) mutable tag rollout: convenient but cannot bind exact evidence; (7) scanner-only assurance: misses signer, provenance and runtime/financial behavior.

**Consequences:** Additional trusted builder, registry, scan, signature, independent verifier and evidence operations; need patch cadence, protected caches, role separation, registry availability and retention controls. Minimal images may require separate diagnostics. Strict reproducibility requires toolchain and timestamp control, not merely lock files. Runtime hosting constraints must be tested by service and SKU. Costs and performance remain measured decisions.

**Acceptance:** Execute L01–L38, relevant TS-001–060 and mandatory G-001–054, with artifact/environment-bound evidence. Run controlled native benchmark and financial regression; approve supplier/legal requirements and resolve applicable Phase 04 blockers. No hypothetical score or successful build alone establishes acceptance.

**Review triggers:** SDK/base/support change; new architecture/RID; CVE or compromised builder/signer; registry role mode/region change; runtime or admission feature change; failed rollback, memory/throttling regression, policy exception expiry, supplier or regulatory change. Owners: application, platform, security, identity, data, financial control and independent assurance; actual signoffs pending.

#### ADR-CLOUD-008 — cloud-kubernetes-fundamentals-decision-guide.md, line 1689

**Title:** Conditional Kubernetes adoption using declarative, restricted and independently verified workload orchestration.

**Status:** Proposed; selected official reference checks and authored workbook; runtime execution and independent approval pending.

**Context:** Prior ADRs select managed-service-first Azure, governed environments, Bicep ownership, private networking, scoped identities, measured compute and reproducible signed images. Kubernetes provides scheduling, API extensibility, policy and reconciliation but increases platform responsibility. Phase 04 financial authority, tenant authorization, maker-checker, idempotency, outbox/inbox, independent reconciliation and writer fencing remain invariant. The roadmap requires healthy rollout and tested recovery, not migration of all workloads.

**Decision:** Establish local Kubernetes learning/CI fixture using pinned kind or equivalent; prove real AKS integrations only in separately approved private cluster. Use Deployment for stateless API/continuous workers and Job/CronJob for bounded independent reconciliation/reporting. Keep ACA as preferred API candidate unless measured Kubernetes requirements justify change. Use managed SQL MI/SQL VM compatibility path, Redis derived cache and Service Bus durable obligations. Separate environment clusters/subscriptions, system/user pools where justified, approved Azure CNI Overlay and enforcing network policy, scoped Entra Kubernetes access, kubelet registry identity and per-workload federation. Require restricted PSA, additional digest/signature policy, nonroot, bounded resources, explicit readiness and graceful shutdown. Use SSA field ownership and controlled rollout, compatible schemas, durable run keys and independent evidence. Bicep primary; Terraform separately owned laboratory. Guide 09 addresses production node drain, upgrades, governance and multi-zone operations.

| Alternative | Benefit | Reason not default |
|---|---|---|
| ACA only | Lower orchestration burden | May not meet demonstrated Kubernetes-specific requirements |
| AKS everywhere | Unified Kubernetes API | Increased operations, upgrade and failure burden |
| Self-managed Kubernetes on VMs | Full control | Control-plane/etcd/security responsibility not justified by baseline |
| Local cluster as cloud proof | Cheap experiments | Cannot prove Azure integrations or cloud failure domains |
| Stateful ledger in cluster | Portable manifests | Data authority/recovery complexity without demonstrated need |

**Consequences:** Additional learning and operational workload, API and add-on lifecycle, resource/IP sizing, admission dependency availability, identity and network verification. Improved workload lifecycle control where needed. Avoid duplicate financial authorities and unnecessary orchestration. No hypothetical architecture score overrides mandatory gates.

**Acceptance:** L01–L43, TS-001–066 and G-001–056 with actual evidence appropriate to adopted scope, approved cost and operational staffing, independent financial/security approval and tracked unresolved Phase 04 backlog. No production acceptance on documentation alone.

**Review triggers:** new Kubernetes-specific requirement, workload SLO/cost regression, CNI/version support change, cluster identity compromise, failed recovery, material supplier/regulatory change, new region, or ACA capability change. Decision owners: platform, payments, security/risk, database, network, finance and independent reconciliation; signatures pending.

#### ADR-CLOUD-009 — cloud-kubernetes-production-architecture-decision-guide.md, line 1309

**Title:** Conditional private multi-zone AKS architecture with governed lifecycle, bounded scaling and independently verified financial recovery.

**Status:** Proposed; authored and selected official documentation checked. No cluster provisioning, drain, upgrade, deployment, financial test or independent approval performed.

**Context:** ADR-CLOUD-001–008 establish managed-service-first Azure, governed environment isolation, Bicep primary, private connectivity, scoped identity, measured compute, trusted containers and conditional Kubernetes adoption. The roadmap calls for controlled rollout and node drain. The banking capstone requires one durable SQL financial authority, current transaction authorization, maker-checker, tenant separation, durable idempotency, outbox/inbox, independent reconciliation and exclusive writer fencing. Kubernetes recovery is not a substitute for financial recovery.

**Decision:** Retain ACA for workloads not requiring Kubernetes capabilities. Where justified, choose private AKS with separately scoped environments, managed Entra access, local account restrictions, isolated system/user pools, approved multi-zone placement, Overlay/Cilium where compatible, private registry and data services, deterministic workload identity, restricted admission and independent signature verification. Manage infrastructure with Bicep and separately owned Terraform laboratory; application delivery via one approved GitOps controller and immutable digest promotion. Establish capacity budgets across Pod/node surge, zone loss, IPAM, SQL, broker, storage and registry. Use PDB, controlled eviction, maintenance windows, staged upgrades, compatible rollout/rollback and tested replacement. Monitor workload SLO, policy health and independent financial invariants. No active dual writer.

**Alternatives:** ACA-first without AKS (preferred where sufficient); shared cluster (lower cost, weaker blast-radius isolation); self-managed Kubernetes on VMs (higher responsibility); multi-cluster per workload (stronger isolation, greater cost and complexity); service mesh everywhere (additional control and operational dependency). Select only when measured requirements justify.

**Consequences:** Increased platform staffing and change management; separate pool, quota, policy and evidence ownership; need verified regional availability, managed service compatibility, private runner, storage recovery and recurring testing. PDB cannot guarantee uninterrupted platform operations. The illustrative HPA/SQL/zone-loss worksheet exposes capacity mismatches that must be resolved before approval. No empirical platform winner established.

**Acceptance:** L01–L50, TS-001–064 and all mandatory gates with executed evidence, actual costs and independent approval. Resolve Phase 04 blocking debt. **Owners:** platform, network, identity, application, database, financial control, security/risk and operations; actual signatures pending. **Review triggers:** changed AKS tier/version, new region, policy/identity incident, failed upgrade, new workload, capacity/cost variance, security requirement, supplier change or failed recovery.

#### ADR-CLOUD-010 — cloud-data-platforms-decision-guide.md, line 1132

**Title:** Private managed banking data platforms with explicit authority, bounded dependencies and independently verified recovery.

**Status:** Proposed; selected documentation checks completed; infrastructure, application tests, benchmark, restore and approvals not performed.

**Context:** ADR-CLOUD-001–009 define managed-service-first Azure, isolated landing zones, Bicep ownership, private network, least privilege, compute budgets, reproducible containers and conditional AKS. Phase 04 requires one SQL financial authority, current tenant entitlements, distinct maker/checker, durable idempotency, outbox/inbox, independent reconciliation and exclusive writer fencing. Guide 09 highlights connection budget and zone-loss mismatch. The roadmap requires deployment of private managed data dependencies.

**Decision:** Evaluate SQL MI against canonical SQL Server 2022 baseline using actual compatibility, security, performance and restore tests; retain SQL VM fallback. Use Azure Managed Redis for derived read views only, with Entra token renewal, TTL/version semantics and bounded SQL fallback. Use Service Bus Premium for private durable obligations, with transactional outbox/inbox, stable IDs, peek-lock, scoped sender/receiver and controlled replay. Use separate protected Blob Storage for redacted evidence, independently signed manifests and approved WORM/hold policy. Use Bicep primary and independently owned Terraform lab, separate grant/migration/runtime/reconciliation identities, private endpoints/native MI paths and independently verified denial. Coordinate replica, connection, cache, broker and storage budgets. No promotion without exclusive durable writer fence and independent reconciliation.

**Alternatives:** SQL Database for compatible database-centric greenfield workload; SQL VM for required engine/OS features; PostgreSQL/Cosmos DB for separately justified workloads rather than transparent replacement; Queue Storage for simpler obligations without required Service Bus features; no cache when cost/failure trade-off is unfavorable; mutable logs only rejected for protected evidence. ACA remains preferred where AKS complexity not justified.

**Consequences:** Lower guest operations with managed services but service-specific limits, migration differences, identity and recovery contracts. Premium broker/private network and independent evidence cost more than minimal public shared designs. Bounded degraded behavior may reject requests rather than risk incorrect financial effects. Need measured capacity, compatibility, legal applicability, supplier exit and operational staffing.

**Owners:** database and application owners; platform/network/identity engineering; independent reconciliation; security/risk/compliance and business owner; finance for actual cost. Review on SKU/region/version changes, failed invariant or SLO, connection budget breach, data residency/retention changes, new supplier dependencies, failed restore, material cost deviation or Phase 05 integration review. Pending acceptance: all mandatory tests and gates above; carry forward D02–D16 and Guide 09 capacity gap.

#### ADR-CLOUD-011 — cloud-resilience-multi-region-decision-guide.md, line 901

**Title:** Active-passive financial authority with warm regional standby, independent fencing and business-level recovery evidence.

**Status:** Proposed. Selected reference checks and authored workbook only; no drill or approval executed.

**Context:** The Phase 04 banking capstone and ADR-CLOUD-001–010 require one SQL financial authority, transaction-local tenant entitlements, separate maker/checker, durable idempotency, transactional outbox/inbox, independent reconciliation, private connectivity, protected evidence and scoped identities. Guide 09/10 illustrative capacity and recovery gaps remain unresolved until measured. Roadmap requires nonproduction recovery drill.

**Decision:** Prefer region-isolated warm standby with prevalidated network, identity, keys, signed artifacts and SQL MI failover group where compatibility and residency permit; SQL VM AG or tested restore fallback if needed. Prefer customer-managed planned failover in drills. No independently writable restored copy until exclusive former-writer exclusion is verified. Use transaction-local monotonic epoch guard conditional on provider/external exclusivity, separate approval, independent receipts and controlled reopening. Redis is reconstructable, Service Bus data replication or durable outbox replay must reconcile actual obligations, protected evidence has independent manifest and privacy replay. Keep ACA primary candidate, AKS conditional. Size against zone loss, surge, pool and queue limits jointly. Adopt bounded retries, graceful degradation, independent regional observation, staged releases and explicit failback. Select warm versus hot after BIA and measured recovery, not hypothetical costs alone.

**Alternatives:** Backup-only/cold (restore delay, capacity uncertainty); hot standby (more ready capacity and cost); active-active stateless/read-only (useful only with appropriate freshness); active-active financial partitioning (requires proven disjoint authority and cross-cell protocol); multi-primary eventual ledger merge (rejected for this workload). Multi-cloud not selected by default because independent operations, data portability and common-mode risks require separate evidence.

**Consequences:** Additional standby expense, replicated data governance, complex recovery approval, independent reconciliation workload and potential unavailability when authority uncertain. Lower expected recovery time is a hypothesis, not a guarantee. A forced transition may lose acknowledged data and must be treated as exceptional. Operational team must keep standby current without simultaneous risky change. Provider service SLA cannot substitute for business SLO.

**Review triggers:** Region/SKU or provider feature change, measured RTO/RPO miss, SQL compatibility change, new legal/residency constraint, significant growth or cost variance, supplier concentration, incident or near miss, change in financial authority model. Owners: business service owner, platform and data architecture, security/risk, legal/compliance, independent reconciliation. No unresolved mandatory gate may be marked accepted by authoring this ADR.

#### ADR-CLOUD-012 — cloud-observability-decision-guide.md, line 1275

**Title:** Regional, correlated cloud observability with bounded telemetry and independent financial assurance.

**Status:** Proposed; selected documentation reviewed; no deployment, instrumentation, security testing, benchmarking or independent approval performed.

**Context:** ADR-CLOUD-001–011 establish managed-service-first hosting, isolated environments, reproducible IaC, private paths, scoped identities, trusted artifacts, conditional AKS, separate data authority and active-passive financial recovery. Guide 12 must correlate infrastructure and application latency while preventing sampled telemetry from being mistaken for financial evidence.

**Decision:** Use Azure Monitor native signals, workspace-based Application Insights and Log Analytics, OpenTelemetry instrumentation, Managed Prometheus and Grafana where justified. Prefer supported direct distro for simple ACA; deploy regional Collector gateways only where policy, routing or scaling requires them. Separate operational metrics/logs/traces from independently protected financial evidence. Enforce source allowlists, bounded dimensions, measured sampling, freshness checks, private paths and scoped reader/ingestion identities. Keep one export owner per signal. Define SLOs from eligible populations and independent outcome counts, with financial integrity as a hard gate. Validate inherited capacity and recovery gaps through matched experiments and Guide 11 drills. Use Bicep primary, separately owned Terraform alternative, federated delivery and independent evidence approval.

**Alternatives:** Central shared monitoring gateway (simpler operations but common-mode and cross-environment exposure); vendor-only agent (simpler setup but portability and schema coupling); self-hosted full observability stack (greater control but operating burden); full unsampled traces (high cost and privacy exposure). None can replace durable audit and financial reconciliation.

**Consequences:** Additional instrumentation ownership, schema management, access reviews and cost budget. Collector routing, exporter support, private connectivity, data residency and actual retention must be verified. Lower diagnostic cost may reduce trace completeness; mandatory audit and unsampled SLI contracts remain separate. Monitoring failure is explicit unknown, not permission to resume financial traffic. No automatic writer promotion from alerts.

**Review triggers:** New region or supplier, changes in data residency, SDK/Collector or Azure API versions, new telemetry category, security incident, SLO breach, cardinality growth, >20% cost variance, recovery failure, financial discrepancy, or new Kubernetes requirement. Owners: platform, application, data engineering and SRE; independent security, risk, finance and business acceptance.

#### ADR-CLOUD-013 — cloud-cost-capacity-engineering-decision-guide.md, line 964

**Title:** Reconciled cost ledger and SLO-constrained capacity engineering for the synthetic banking cell.

**Status:** Proposed; prior-guide source inspection and selected official references checked; actual utilization, billing and production acceptance pending.

**Context:** Prior guides contain independent illustrative cost estimates with overlapping services and differing demand. Summing them produces invalid TCO. Guide 09 zone-loss/SQL pool gap, Guide 10 cache/backlog/restore gap, Guide 11 common-mode and recovery gap, and Guide 12 telemetry volume/cardinality mismatch remain open. The roadmap requires estimate and measure cost per transaction; only illustrative estimation and local arithmetic can be established in this environment.

**Decision:** Adopt exclusive monthly P13 cost buckets covering production, nonprod, warm DR, labor, security/evidence and support. Separate peak 1,200 rps and stress 2,000 rps from monthly 30m eligible requests/3m independently reconciled payments. Preserve Guide 12 high-volume telemetry as stress envelope. Prefer ACA where sufficient; AKS is a separate equivalent-cost candidate. SQL MI conditional on compatibility, SQL VM fallback. Keep SQL as single financial authority with transaction-local authorization, tenant isolation, maker-checker, durable idempotency, outbox/inbox, independent reconciliation and exclusive regional fencing. Require private connectivity, separate identities and protected evidence. Use actual/FOCUS exports for invoice and effective allocation views, explicit allocation rules, independent cohort denominator, approved rate inputs, hourly commitment replay, tested capacity and controlled change. Do not buy commitments or reduce critical resources until actual evidence supports it.

**Alternatives:** (a) sum existing guide estimates — rejected due to scope overlap; (b) minimize raw cloud bill — rejected due to omitted staffing, risk and correctness; (c) adopt AKS everywhere — conditional only where measured need justifies it; (d) cold DR — cheaper but may violate recovery objectives; (e) sampled telemetry denominator — rejected because not authoritative; (f) retain current cost without optimization — valid counterfactual until evidence supports change.

**Consequences:** Requires finance-owned export reconciliation, historical ownership inventory, explicit shared allocation, independent financial counts, workload benchmarks and operational staffing. Some extra measurement cost is justified by control integrity. Modeled budget may increase when worker, regional, telemetry or recovery constraints are validated. No claim that proposed budget funds actual production capacity.

**Review triggers:** Demand mix/volume changes, new region/SKU/commitment, license change, billing schema or allocation change, SLO/RTO/RPO change, pool/telemetry saturation, service migration, supplier risk, incident or material forecast variance. Reassess at least quarterly and before any irreversible commitment. Guide 14 must bind approved capacity/cost budgets and evidence to change artifacts. Guide 15 consolidates and resolves outstanding integration assumptions.

#### ADR-CLOUD-014 — cloud-infrastructure-cicd-change-control-decision-guide.md, line 992

**Title:** Reviewed, artifact-bound infrastructure delivery and independent change assurance for the private-networked banking cell.

**Status:** Proposed, not production approved. Owners: platform engineering, workload owners, database owner and enterprise architecture; independent security/risk, business, finance, grant and evidence authorities as applicable.

**Context:** ADR-CLOUD-001–013 establish managed-service-first Azure, isolated landing zones, Bicep and separate Terraform ownership, private networking, separate identities, measured compute, trusted containers, conditional Kubernetes, SQL authority and regional recovery, observability and P13 cost/capacity. The master roadmap requires a reviewed change pipeline. Prior lab and assurance obligations remain open. P13 is a proposal, not actual billing or production capacity.

**Decision:** Use Bicep as primary, build immutable compiled ARM artifacts and approved parameters, capture what-if diagnostics, re-preview under coordinated target lease before deploying reviewed inputs. Terraform owns separate authorized scope/state; apply exact reviewed saved plan with encrypted storage, freshness and lock checks. GitHub Actions primary with exact federated claims, protected environments, private ephemeral runners and SHA-pinned actions; Azure DevOps alternative with independently administered checks and WIF, never a second writer for same target. Separate ordinary deployment, privileged grants, remediation, SQL migration, runtime, reconciliation and evidence custody. Enforce policy and artifact verification; bind independent approval to exact scope, digest, risk, expiry and gate evidence. Require separate critical approval for destructive operations, privileged grants, financial schema migrations, writer activation and weakened assurance. Validate before/after network and identity boundaries, compatibility, P13 capacity and cost, SLO and independent financial outcomes. Preserve SQL authority and transaction-local authorization, tenant separation, maker-checker, durable idempotency, outbox/inbox, reconciliation and exclusive writer fencing. Use progressive rollout and compatible rollback/roll-forward; no blind infra/SQL restore. Continuous drift review and independently protected evidence.

**Alternatives:** Terraform primary for Azure-native platform (viable with ownership/state expertise, not selected under ADR-003); Azure DevOps primary (viable for governance, no duplicate pipelines); unmanaged manual deployments (rejected except bounded audited emergency procedure); full automatic production continuous deployment (rejected for critical changes); blanket CAB for every low-risk edit (unnecessary friction; use risk classification); GitOps owns all infrastructure (not chosen for ARM platform boundaries). No alternative can waive integrity or security gates.

**Consequences:** Additional engineering for artifact signing, approval service, target lock, isolated agents, state governance, independent telemetry and reconciliation; longer lead time for high-risk changes; less ambiguity about scope and evidence. Some changes require explicit downtime or recovery rather than rollback. Deployment stack what-if support must be tested in actual toolchain; conflicting docs noted. Cost of control plane and labor must be reconciled with P13, not silently added or assumed free. Failure to verify capacity or writer exclusion blocks release even if CI is green.

**Review triggers:** New Azure/Bicep/Terraform semantics, provider API deprecation, GitHub/ADO governance/licensing changes, identity compromise, unauthorized drift, failed release, changed workload/region/SQL compatibility, capacity or cost forecast breach, new legal/supplier obligations, failure of reconciliation or RTO/RPO test. Review at least per material architecture change; cadence approved by owner. Evidence requirements: signed release manifest, preview/plan, policy tests, approvals, target lease, provider operations, actual inventory, independent runtime and financial tests, measured cost/capacity where available, incident and custody records. No approvals or runtime results generated by this guide.

#### ADR-CLOUD-015 — cloud-reference-architecture-decision-guide.md, line 970

**Status:** Proposed; authored integration, not production approved. **Context:** fourteen previous decisions provide design contracts, but capacity, recovery, implementation and assurance gaps remain. **Decision:** adopt a private-networked managed-service-first Azure banking cell with ACA default candidate, conditional AKS, SQL MI compatibility gate and SQL VM fallback; single SQL financial authority; derived Redis; durable Bus obligations; independent reconciliation and protected evidence. Separate routing and identity domains, warm fenced DR candidate, Bicep primary and independent Terraform ownership, trusted digest delivery and independent approval. P13/P14 budgets retained as illustrative, all gaps open. No dual writer or unsafe degraded authorization. **Alternatives:** VM-centric, AKS-first, SQL DB-first, cold or hot DR, hybrid and multi-cloud; select only with measured evidence and legal/cost acceptance. **Consequences:** fixed standby/network/evidence cost, managed service dependence, additional independent governance and operational complexity; simplify where controls and requirements allow. **Review triggers:** compatibility failure, region/SKU change, RTO/RPO miss, cost variance, financial discrepancy, security incident, legal change or new workload. **Owners:** architecture, platform, payments, DBA, security, SRE, finance, recovery, independent risk and legal. No production approval until hard gates pass.

| ADR | Consolidated contract | Status |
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

### Ownership, identity and connectivity contracts (P)

| Owner | Target | Allowed | Denied / evidence |
|---|---|---|---|
| Platform | prod/nonprod/DR hubs | scoped Bicep network changes | workload pipeline cannot alter routes; effective route probe |
| Identity | grant scope | approved role assignment | runtime cannot grant itself; negative ARM test |
| API | SQL private endpoint/native MI | execute approved procedures | direct ledger DML, other tenant and DR writes denied |
| Relay | SQL outbox and Bus | lease CAS, send | receive/admin denied |
| Worker | Bus and SQL inbox | receive and atomic business effect | no grant or ledger mutation outside procedure |
| Reconciler | SQL/provider receipts | read and compare | cannot post or alter evidence |
| Evidence custodian | protected Blob | independent retention and signature checks | app cannot delete or approve own evidence |
| Registry pull | ACR | approved digest pull | push/delete denied |
| Migration | SQL schema | approved expand-contract | runtime DDL denied |
| Terraform lab | separate RG/state | own resources only | prod and Bicep resources denied |

Production and nonproduction hubs must not share implicit transit; DR connectivity independent and writer disabled. Customer CIAM and workforce issuer profiles distinct; validate audience, issuer, subject mapping and current grant in transaction. Private DNS resolution, TCP, TLS and data-plane authorization each require positive and negative probes. A resource group is not a trust boundary.

## 03 — Capability comparison matrices

| Decision | Preferred | Alternative | Acceptance discriminator |
|---|---|---|---|
| Compute | ACA | App Service, Functions, AKS, VM | measured capacity, lifecycle, cost, isolation |
| Database | MI candidate | SQL VM; SQL DB for compatible workload | SQL 2022 comp160 feature and recovery suite |
| IaC | Bicep | separate Terraform | single owner, reproducible change |
| DR | warm active-passive | cold/hot; disjoint authority only for active-active | business RTO/RPO and exclusive writer |
| Evidence | separate immutable Blob | approved equivalent | independent retention, signatures and completeness |
| Telemetry | OTel + Azure Monitor | managed Prometheus/Grafana when justified | coverage, cardinality, cost, privacy |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Approved sandbox] --> B{Compatibility and isolation pass?}
 B -- No --> X[Block and remediate]
 B -- Yes --> C{Capacity and financial tests pass?}
 C -- No --> X
 C -- Yes --> D{Recovery and independent evidence pass?}
 D -- No --> X
 D -- Yes --> E[Independent acceptance review]
```

### IPAM reconciliation

**Guide 4 source excerpts:**

- Line 159: Assume organization reserves 10.40.0.0/14 after confirming no collisions with all connected networks. Use 10.40.0.0/16 production primary, 10.41.0.0/16 nonproduction, 10.42.0.0/16 recovery, 10.43.0.0/16 reserved. Production hub 10.40.0.0/22; production workload spoke 10.40.4.0/22. Nonproduction hub 10.41.0.0/22; dev, test, UAT 10.41.4.0/22, 10.41.8.0/22, 10.41.12.0/22; stage uses separate production-grade 10.40.8.0/22 with synthetic data and no production entitlement. DR hub 10.42.0.0/22 and workload 10.42.4.0/22. Sandbox uses independently assigned nonpeered CIDR, not a slice casually reused. Reserve pod/service ranges separately; no overlap with connected network routes.

**Guide 15 source excerpts:**

- Line 135: Guide 04 reserved 10.40.8.0/22 for staging; supersede that illustrative placement with 10.41.8.0/22 to avoid ambiguity with live routing. This is a proposed change, not deployed renumbering. Prod spoke fully allocated; expansion requires additional IPAM prefix. Azure ordinary subnet usable count = 2^(32-prefix)−5, before service-specific overhead. Conditional Overlay pod CIDRs 172.20/16 prod, 172.21/16 nonprod, 172.22/16 DR; reserve separate nonoverlapping service ranges 172.28.0.0/20, 172.28.16.0/20, 172.28.32.0/20. Verify actual enterprise routes and service constraints.

S: four /16 domains are pairwise disjoint; proposed staging /22 is contained in nonprod. This does not verify enterprise IPAM or routing. Prod spoke 10.40.4.0/22 is fully allocated; ordinary subnet usable capacity subtracts five per subnet, before service-specific constraints. Validate MI delegation, ACA infrastructure subnet, firewall and gateway reserved ranges, overlay Pod and service CIDRs against actual connected routes.

## 05 — Practical implementation examples and laboratories

### Canonical repository (P; not created)

```text
bank/
  infra/bicep/{platform,network,identity,data,compute,observability,dr}/
  labs/terraform/{backend,network}/
  environments/{dev,test,stage,prod,dr}/
  src/{Bff,Payments,Relay,Settlement,Reconciliation,Reporting}/
  db/{schema,procedures,migrations,fixtures}/
  tests/{Unit,Integration,Authorization,Recovery,Load}/
  contracts/{identity,network,capacity,evidence,release}/
  delivery/{github,azure-devops,policy}/
  ops/{runbooks,dashboards,retirement}/
  evidence/{schemas,verification}/
```

Pin .NET 10 SDK/C#14, EF Core and Azure SDK dependencies using lock files; pin SQL Server 2022 fixture digest and compatibility 160, Bicep CLI/modules/API versions, Terraform CLI/providers and remote state, Kubernetes versions and images. Exact versions remain U until compatibility matrix is approved. BuildKit, SBOM, provenance, Cosign/Notation and digest promotion require independent verification. Use xUnit/Testcontainers for SQL and authorization, BenchmarkDotNet for isolated CPU, k6 for open-loop load; no local benchmark substitutes for Azure acceptance.

| Module | Inputs | Outputs / ownership |
|---|---|---|
| Landing zone | subscription IDs, policy version | scoped environment IDs / platform |
| Network | IPAM, routes, DNS views | subnet IDs, resolver / network |
| Identity | target scope, issuer subject | principal IDs / identity |
| Data | subnet, SKU, retention | private FQDN, resource IDs / DBA |
| Compute | digest, identities, budgets | revision, endpoints / workload |
| Observability | source registry, retention | workspace IDs / SRE |
| Recovery | region, fence contract | standby resources / recovery |

```mermaid
flowchart LR
 Scope --> Network --> Data --> Compute --> Tests --> Review
 Scope --> Identity --> Data
 Build --> Compute
 Identity --> Evidence --> Review
```

Deployment: authorize scope and spend; provision governance; network and DNS; identities and grants; data; build and verify artifact; migrate compatible schema; deploy disabled admission; run tests; independent acceptance. GitHub OIDC or Azure DevOps federation, not two competing writers. Bicep what-if is not immutable saved plan; Terraform saved plan belongs to separate state. Target lock, approval and signature verification must be implemented before privileged deployment.

### Financial transaction contract

```sql
-- Illustrative transaction boundary, not a complete stored procedure.
SET XACT_ABORT ON;
BEGIN TRAN;
-- Lock and verify current writer epoch, tenant, grants, approval revision.
-- Check durable idempotency key and request hash.
-- Atomically insert balanced journal, audit and outbox.
-- Consume single-use approval and commit.
COMMIT;
```

Do not execute this placeholder as a payment procedure. C# uses Azure.Identity and Microsoft.Data.SqlClient with bounded pools, EF Core for compatible access, StackExchange.Redis for derived views, Azure.Messaging.ServiceBus for peek-lock processing, Azure.Storage.Blobs for independent evidence. External settlement ambiguity requires provider query/reconciliation, not blind retry.

## 06 — Enterprise banking scenarios

| Scenario | Expected safe behavior | Independent evidence |
|---|---|---|
| Duplicate request | same hash returns original outcome; changed hash rejected | journal and idempotency comparison |
| Revoked checker | deny at transaction time | grant revision and no effect |
| Cache outage | bounded fallback, reserve write capacity | admitted/shed read rates and ledger |
| Broker outage | retain durable obligations | outbox age and unique completions |
| Ambiguous provider response | quarantine and reconcile | provider receipt vs SQL |
| Region partition | former writer excluded before promotion | denied former writer probe and epoch evidence |
| Compromised release | suspend both region promotion paths | digest, signature and target inventory |
| Restore with privacy deletion | quarantine and replay approved deletion receipts | independent privacy and financial reconciliation |

## 07 — Performance, security and operations

### Independent arithmetic (S, not measured)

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

| Model | Recomputed | Expected |
|---|---:|---:|
| CPU per replica | 81.25 | 81.25 |
| Peak steady | 15 | 15 |
| Stress steady | 25 | 25 |
| Peak balanced | 24 | 24 |
| Stress balanced | 39 | 39 |
| Peak rollout | 33 | 33 |
| Stress rollout | 52 | 52 |
| Original SQL | 272 | 272 |
| Peak alternative SQL | 239 | 239 |
| Stress SQL | 296 | 296 |
| Stress safe envelope | 370 | 370 |
| Cache shed | 710 | 710 |
| Queue drain seconds | 600 | 600 |
| Restore minutes | 157.4 | 157.4 |
| RPO excess seconds | 18 | 18 |
| Common-mode downtime minutes | 21.6432 | 21.6432 |
| SQL log MiB/s | 7.5 | 7.5 |
| SQL IOPS | 6,720 | 6,720 |
| Redis modeled MB | 839.286 | 839.286 |
| Peak network Mbit/s | 76.6771 | 76.6771 |
| Prometheus series | 468,000 | 468,000 |
| Prometheus samples/month | 4.04352e+10 | 4.04352e+10 |

Peak SQL headroom 20.33% with cap 3, only 9.33% with cap 4; stress 1.33%. Pool keys multiply by process, identity and connection string; actual SQL throughput may fail earlier. Cache minimum hit ratio 1−250/960=73.96%; reserve command capacity. Queue drain assumes constant unique completion rate and no startup delay. Restore needs 600×1024/(65×60)=157.54 MiB/s for 120-minute objective; warm path 53 minutes is only a model. Earlier 30/60-minute objectives require BIA; no silent relaxation. Business RPO includes acknowledged outcomes, not replication lag alone. Common-mode risk exceeds 21.6-minute 99.95% budget before switching.

Telemetry stress 950.4m requests/month vs accounting 30m: sampled traces 256.608 vs 8.1 GB; total ingestion 433.632 vs 129.9 GB assuming scaled app logs and fixed native diagnostics. C09 stress 1997.46768 vs alternative 1013.376 SGD; difference 984.09168 is not savings. 50m samples/month permits only 578.7 average series at 30s scrape; worst case 40.4352b samples is not compatible. Bound labels, measure active series and billing, never sample mandatory evidence.

### SLO and runbook catalog (P)

| SLO | Proposed threshold | Runbook / measurement |
|---|---|---|
| Availability | 99.95% candidate | eligible requests, missing telemetry unknown; incident command |
| Latency | p95 250ms candidate | open-loop offered/admitted load; SQL waits and trace |
| Financial integrity | zero unexplained effects | stop admission, independent reconciliation |
| RTO/RPO | unresolved 30/60/120min; 60s RPO candidate | fence, restore, reconcile, controlled resume |
| Cache fallback | <=250 reads/s | shed optional reads, rebuild |
| SQL reserve | >=20% modeled safe envelope | block rollout, measure pool waits |
| Evidence | complete required receipts | quarantine release, verify signed manifest |

## 08 — Best practices and anti-patterns

### Static duplication and link findings


Unresolved local Markdown filename references: 0 occurrences (only relative .md targets, not anchors or external URLs).

Exact duplicate detection misses semantic clones; consolidate transaction, identity and release contracts in one buildable repo. Do not infer that identical snippets are incorrect. Avoid dual IaC ownership, dual writers, global shared pipeline promotion, treating DNS failover as fencing, treating cache as authorization, and using sampled traces as audit.

### Inherited Phase 04 debt (original identifiers and priorities)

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

All remain open.

## 09 — Testing and validation

### Inherited threat-control-test-evidence register (V-DOC)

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

All inherited evidence remains pending.

### Integrated acceptance protocol (P)

| ID | Lab | Acceptance evidence |
|---|---|---|
| CAP-01 | Sandbox | approved synthetic scope, budget, expiry and owner; pending |
| CAP-02 | Landing zone | policy and cross-environment denied operations; pending |
| CAP-03 | Network | DNS/TCP/TLS positive and negative routes; pending |
| CAP-04 | Identity | scoped grants, wrong issuer and revoked principal denied; pending |
| CAP-05 | Data | MI compatibility and private dependency tests; pending |
| CAP-06 | Artifact | verified digest, SBOM, provenance and signature; pending |
| CAP-07 | Rollout | ready revision and measured surge; pending |
| CAP-08 | Financial | balanced journal, tenant and maker-checker negative cases; pending |
| CAP-09 | Idempotency | duplicate request/message no duplicate effect; pending |
| CAP-10 | Settlement | ambiguous response independently reconciled; pending |
| CAP-11 | Cache | fallback <=250/s and preserved command capacity; pending |
| CAP-12 | SQL | measured safe envelope and pool wait; pending |
| CAP-13 | Queue | unique completions and backlog drain; pending |
| CAP-14 | Zone | balanced surviving capacity under failure; pending |
| CAP-15 | Change | independent approval and target lock, drift check; pending |
| CAP-16 | Telemetry | trace correlation, missing source unknown, redaction; pending |
| CAP-17 | Cost | invoice allocation and denominator reconciliation; pending |
| CAP-18 | Restore | integrity and privacy receipts; pending |
| CAP-19 | Region | former writer denied, measured RTO/RPO and failback; pending |
| CAP-20 | Evidence/retire | signed manifest and authorized deletion excluding holds; pending |

### Actual local validation

Python 3.13.5; command `python /tmp/audit.py`. Read all source bytes; assertions on headings, fence parity, selected arithmetic and IPAM. JSON parsing results below; YAML, C#, SQL, Bicep, Terraform and Mermaid not compiled/rendered. No cloud access or independent approval.

- cloud-landing-zones-governance-decision-guide.md / JSON / pass
- cloud-landing-zones-governance-decision-guide.md / JSON / pass
- cloud-landing-zones-governance-decision-guide.md / JSON / pass
- cloud-infrastructure-as-code-decision-guide.md / JSON / pass
- cloud-networking-decision-guide.md / JSON / pass
- cloud-identity-iam-decision-guide.md / JSON / pass
- cloud-compute-architecture-decision-guide.md / JSON / pass
- cloud-compute-architecture-decision-guide.md / JSON / pass
- cloud-container-engineering-decision-guide.md / JSON / pass
- cloud-kubernetes-fundamentals-decision-guide.md / JSON / pass
- cloud-kubernetes-production-architecture-decision-guide.md / JSON / pass
- cloud-resilience-multi-region-decision-guide.md / JSON / pass
- cloud-observability-decision-guide.md / JSON / pass
- cloud-observability-decision-guide.md / JSON / pass
- cloud-observability-decision-guide.md / JSON / pass
- cloud-cost-capacity-engineering-decision-guide.md / JSON / pass
- cloud-infrastructure-cicd-change-control-decision-guide.md / JSON / pass
- phase-04-security-engineering-integration-review.md / JSON / pass

Tool discovery: az: not found, dotnet: not found, terraform: not found, bicep: not found, mmdc: not found, k6: not found, docker: not found

## 10 — Production readiness checklist

Every CAP test above must pass on the same attributable release and target.

| Priority | Gap | Closure criterion | Owner |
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

Retirement: freeze admission; reconcile outstanding obligations; export independently verified evidence; obtain retention/legal approval; revoke identities and routes; delete only owned resources via reviewed change; verify inventory and billing closure. Never delete legal holds, financial records or shared state merely to clean up a lab.

## 11 — Architecture Decision Record

ADR-CLOUD-015 remains proposed. Integration disposition: accept as design baseline for isolated implementation only, not production. Alternatives are VM-centric, AKS-first or alternate database only after compatibility, capacity and risk evidence. Consequences include standby cost, independent custody and operational complexity. Review after each failed CAP gate or changed legal/region/SKU condition. P0 items block production and should be implemented before claiming Phase 05 exit; Phase 06 study may proceed in parallel without claiming acceptance.

## 12 — Official references and further reading

Reference pointers inherited from source corpus; not independently fetched or URL-verified in this run.

- https://learn.microsoft.com/azure/cloud-adoption-framework/
- https://learn.microsoft.com/azure/well-architected/
- https://learn.microsoft.com/azure/azure-sql/managed-instance/
- https://learn.microsoft.com/azure/container-apps/
- https://kubernetes.io/docs/
- https://developer.hashicorp.com/terraform/docs
- https://docs.github.com/actions
- https://opentelemetry.io/docs/
- https://focus.finops.org/
- https://www.mas.gov.sg/
- https://www.pdpc.gov.sg/

### Exit assessment

15/15 guides authored and structurally inspected. Semantic review is targeted, not exhaustive; all CAP tests, cloud provisioning, actual financial correctness, legal applicability and independent approvals remain pending. No original guide modified. Next: Phase 06 Guide 01 — Platform Engineering Fundamentals (actual roadmap 06.01), internal developer platforms, product thinking and golden paths; define developer personas and platform outcomes. No knowledge assessment.
