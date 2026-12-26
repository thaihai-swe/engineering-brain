# Guide 11 — Technology Portfolio & Lifecycle
Phase 07 | 07.11 | M3 Production Integration | ADR-ARCH-011 | 2026-12-25

## 01 — Core principles and mental models

V-DOC denotes source text, V-REF selected vendor findings, P proposal, I illustrative arithmetic, S static validation, E executed local checks, U unknown, A independent approval (none). The roadmap objective is a technology lifecycle and exit plan. A technology inventory records actual instances, packages, versions, owners and environments; a landscape groups capabilities; a reference model describes roles; an approved catalog specifies permitted choices. A portfolio connects these to business value, cost, risk and retirement. The proposed catalog is not an observed inventory.

A capability is what the bank needs (durable settlement delivery); a product is a possible implementation (Service Bus). Rationalization removes redundant products only after checking capability and isolation needs. Consolidation can reduce operational cognitive load but increase common-mode failure and supplier concentration. Technology strategy allocates investment to capabilities, not fashionable products.

| Dimension | Meaning | Independent evidence |
|---|---|---|
| Lifecycle | Experiment, evaluate, adopt, maintain, modernize, deprecate, retire | Owner and transition record |
| Vendor support | Version, patch, edition, entitlement and dates | Vendor policy and contract |
| Enterprise approval | Proposed, conditional, approved, restricted, prohibited | Delegated decision and scope |
| ADR | Contextual architectural choice | Versioned rationale |
| Implementation | Observed deployed artifact | Inventory and runtime probe |
| Assurance | Control effectiveness | Independent test evidence |
| Readiness | Scope-specific permission to operate | Release authority |

LTS is a servicing policy, not an assurance rating. End of mainstream support may differ from end of extended support; paid extended security updates are separate and require entitlement. Deprecation warns of future withdrawal; retirement removes a capability or service. Never infer a managed service deadline from an underlying engine's lifecycle. A supported package may still have a known vulnerability. Semantic versioning is a compatibility convention, not proof of semantic equivalence. Patch, minor and major upgrades all require risk-based testing.

Technology Radar: Adopt means recommended for defined scope; Trial means bounded use with evidence; Assess means investigate; Hold means discourage new adoption. These are proposed dispositions here, not approvals. TIME classifies application investment: Tolerate stable low-return assets, Invest high-value healthy assets, Migrate valuable but risky assets, Eliminate redundant low-value assets. Radar and TIME are orthogonal. Technology debt is obsolete choices; dependency debt is unmaintained libraries; maintenance debt is deferred patching; architectural debt is structural compromise. Track each with cost, owner, impact and retirement trigger.

## 02 — Architecture and internal mechanisms

```mermaid
flowchart LR
 B[Customer BFF] --> C[Modular financial core]
 C --> S[SQL authority]
 C --> R[Derived Redis]
 S --> O[Outbox relay]
 O --> Q[Service Bus]
 Q --> W[Settlement worker]
 W --> P[External provider]
 S --> X[Independent reconciliation]
 P --> X
 X --> E[Protected evidence custody]
```

The core retains SQL transaction-local current grants, tenant scope, distinct maker/checker, revision-bound proof, immutable balanced journal, durable idempotency, atomic audit/outbox. Settlement inbox and local effect commit atomically; external uncertainty remains pending until independently resolved. Redis, broker, provider and telemetry cannot post financial journals. Exclusive regional writer fencing precedes activation; a copied epoch row is not a global fence. Private paths and independent custody survive migration.

```mermaid
stateDiagram-v2
 [*] --> Experiment
 Experiment --> Evaluation
 Evaluation --> Adoption: independent approval
 Adoption --> Maintenance
 Maintenance --> Modernization
 Modernization --> Evaluation
 Maintenance --> Deprecated
 Deprecated --> Retired: verified exit
 Evaluation --> Retired: reject
```

Portfolio council owns standards and investment priorities; domain owners own business impact; technology stewards maintain exact versions and lifecycle evidence; platform teams implement shared capabilities; procurement verifies licenses and exit clauses; security and financial control independently verify risk and invariants. Architecture board reviews cross-domain change, not every patch. Advice process consults affected owners before a delegated decision. STD-024 deviations require bounded EX workflow; no exception to financial authority or statutory obligations.

Inventory graph distinguishes build dependencies (SDK, compiler, CI actions), runtime packages (EF, driver), infrastructure (private DNS, network, key store), platform (ACA/AKS), external supplier and transitive dependencies. A software bill of materials (SBOM) records component identity and dependency edges; it is not a live resource inventory. Pin package versions and image digests; resolve transitive graph and compare lockfile, SBOM and deployed digest. Track license expressions and vulnerability advisories separately. Shared build tooling can be a critical supply-chain dependency even if absent at runtime.

## 03 — Capability comparison matrices

All rows are candidates; no observed deployed versions. Standard-derived links are preliminary, not complete semantic mappings. Full per-technology records and lifecycle events are in companion JSON.

| ID | Technology | Candidate | Radar | Capability | Standards |
|---|---|---|---|---|---|

| TECH-001 | C# 14 | 14 | Trial | Compiler and language compatibility | STD-024 |

| TECH-002 | .NET 10 | 10 | Trial | Runtime and SDK | STD-024 |

| TECH-003 | ASP.NET Core | 10 | Trial | HTTP hosting | STD-024 |

| TECH-004 | EF Core | 10 | Trial | Query and migration mapping | STD-024 |

| TECH-005 | Microsoft.Data.SqlClient | Unresolved | Trial | SQL transport and authentication | STD-024 |

| TECH-006 | SQL Server | 2022 | Trial | Financial procedures and local lab | STD-001, STD-024 |

| TECH-007 | Azure SQL Managed Instance | Unresolved | Trial | Candidate managed authority | STD-001, STD-024 |

| TECH-008 | SQL Server on Azure VMs | 2022 | Assess | Conditional compatibility fallback | STD-001, STD-024 |

| TECH-009 | Azure Managed Redis | Unresolved | Trial | Derived projection | STD-020, STD-024 |

| TECH-010 | Azure Service Bus | Unresolved | Trial | Durable transport | STD-007, STD-024 |

| TECH-011 | Azure Container Apps | Unresolved | Trial | Default workload hosting candidate | STD-025, STD-024 |

| TECH-012 | AKS | Unresolved | Assess | Conditional orchestration | STD-025, STD-024 |

| TECH-013 | Microsoft Entra ID | Unresolved | Trial | Workload and workforce identity | STD-011, STD-024 |

| TECH-014 | Azure Key Vault | Unresolved | Trial | Key custody | STD-012, STD-024 |

| TECH-015 | Microsoft Purview | Unresolved | Assess | Metadata discovery | STD-015, STD-024 |

| TECH-016 | Azure Blob Storage | Unresolved | Trial | Protected evidence candidate | STD-013, STD-024 |

| TECH-017 | OpenTelemetry | Unresolved | Trial | Instrumentation | STD-019, STD-024 |

| TECH-018 | Azure Monitor | Unresolved | Trial | Operational signals | STD-019, STD-024 |

| TECH-019 | Bicep | Unresolved | Trial | Primary resource declarations | STD-022, STD-024 |

| TECH-020 | Terraform | Unresolved | Assess | Separate ownership alternative | STD-022, STD-024 |

| TECH-021 | GitHub Actions | Unresolved | Trial | Federated pipeline candidate | STD-023, STD-024 |

| TECH-022 | Azure DevOps | Unresolved | Assess | Alternative pipeline | STD-023, STD-024 |

| TECH-023 | Python | Unresolved | Trial | Catalog validation | STD-024 |

| TECH-024 | JSON Schema | Unresolved | Trial | Structural schema | STD-014, STD-024 |

| TECH-025 | OPA/Rego | Unresolved | Assess | Policy evaluation | STD-023, STD-024 |

| TECH-026 | xUnit | Unresolved | Trial | Invariant test harness | STD-024 |

| TECH-027 | Testcontainers | Unresolved | Trial | Isolated database fixtures | STD-024 |

| TECH-028 | NetArchTest | Unresolved | Trial | Dependency rules | STD-024 |

| TECH-029 | ArchUnitNET | Unresolved | Assess | Alternative dependency rules | STD-024 |

| TECH-030 | BenchmarkDotNet | Unresolved | Trial | Microbenchmarks | STD-020, STD-024 |

| TECH-031 | k6 | Unresolved | Trial | End-to-end load generation | STD-020, STD-024 |

| TECH-032 | External settlement provider | Unresolved | Assess | External outcome claims | STD-028, STD-024 |

| TECH-033 | Azure Cache for Redis | Unresolved | Hold | Legacy migration scenario only | STD-024 |

| Selection dimension | Weight (I) | Evidence |
|---|---:|---|
| Architectural fit and functional suitability | 25 | Required feature and invariant tests |
| Security and reliability | 25 | Threat, fault and recovery tests |
| Performance and scalability | 15 | Admitted workload measurements |
| Interoperability and maintainability | 10 | Compatibility and change impact |
| Skills, developer experience, operational complexity | 10 | On-call drill and delivery data |
| Ecosystem, supplier viability, licensing, TCO and exit | 15 | Contract and cost model |

Mandatory constraints precede scoring. A candidate failing one financial invariant is excluded, even with lower cost. Example I: MI ratings 4,4,4,4,4,3 yield 3.85/5; VM ratings 5,4,3,4,2,3 yield 3.75/5. Neither is accepted. If compatibility is a mandatory missing feature, MI is excluded rather than downweighted. Reweight fit to 35 and operations to 0: MI stays 3.85, VM rises to 4.05. Ratings are assumptions, not measurements.

| Portfolio item | TIME candidate | Rationale |
|---|---|---|
| Modular core | Invest | Financial differentiation |
| Compatible legacy provider adapter | Tolerate temporarily | Stable boundary pending migration |
| Legacy Redis service if found | Migrate | Vendor retirement |
| Duplicate telemetry exporters | Eliminate after proof | Avoid duplicate cost and signals |
| AKS | Assess separately | Only if workload justifies complexity |

| Compatibility pair | Required evidence |
|---|---|
| C# 14 / SDK / .NET 10 | Compiler target, runtime image, reproducible build |
| ASP.NET Core / EF Core / SqlClient | Exact package matrix, SQL translation, token renewal |
| SQL Server 2022 / MI / VM | Feature inventory, collation, compatibility level, plans, backup and recovery |
| Redis client / Managed Redis | Cluster slots, TLS, identity, TTL, generation rebuild |
| Service Bus SDK / contract | Lock renewal, duplicate handling, DLQ, replay |
| AKS / Kubernetes / CNI / CSI | Supported version and region, API removals, node image, upgrade surge |
| Bicep / Terraform | Resource ownership, provider API versions, state transfer |
| OTel / Monitor | Export protocol, sampling, cardinality, private endpoints |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Inventory exact versions and dependencies] --> B{Mandatory constraints satisfied?}
 B -- No or unknown --> C[Reject or investigate]
 B -- Yes --> D{Supported through migration window?}
 D -- No --> E[Contain and plan replacement]
 D -- Yes --> F[Score fit cost and exit]
 F --> G{Independent evidence sufficient?}
 G -- No --> H[Bounded trial]
 G -- Yes --> I[Scoped approval]
```

Rehost moves unchanged software; replatform changes hosting; refactor changes internals; rearchitect changes boundaries; rebuild replaces implementation; replace adopts a different product; retain accepts a supported baseline; retire removes a capability after dependency and retention checks. Choose smallest reversible change that satisfies mandatory constraints. Sequence dependency upgrades from compatibility prerequisites to consumers, using branch by abstraction for providers and strangler fig for eligible modules. Expand schema first, migrate tolerant consumers, backfill and reconcile, contract only after replay and rollback windows. Parallel run must not create two financial writers. Rollback of application binaries is not rollback of committed financial effects.

Supplier exit: inventory data and keys, contractual export rights, formats, transfer limits, alternate provider, private network and identity, replay/checkpoint semantics, independently reconcile, fence old authority, activate new authority, revoke credentials, retain legal evidence, verify deletion or hold. Cloud portability is not binary: SQL dialect, identity, network, broker ordering, operational skills and data egress all impose switching costs. Test exit using synthetic records and independently compare outcomes. Supplier concentration is correlated risk, not simply number of vendors.

## 05 — Practical implementation examples and integrated laboratories

Use .NET 10/C# 14 candidate, ASP.NET Core, EF Core and Microsoft.Data.SqlClient; exact package versions must be selected from supported compatible releases. Central package management and locked restore are candidate controls. Do not copy placeholders into production.

```xml
<Project>
  <PropertyGroup>
    <ManagePackageVersionsCentrally>true</ManagePackageVersionsCentrally>
    <RestorePackagesWithLockFile>true</RestorePackagesWithLockFile>
  </PropertyGroup>
  <!-- PackageVersion entries generated from reviewed exact versions -->
</Project>
```

```bash
dotnet restore --locked-mode
dotnet list package --include-transitive --format json > packages.json
dotnet list package --vulnerable --include-transitive
# Archive tool version, lockfile, package inventory and artifact digest.
```

A minimal illustrative CycloneDX-shaped fragment (not a complete validated SBOM):
```json
{"bomFormat":"CycloneDX","specVersion":"1.6","version":1,"components":[{"type":"library","name":"example-adapter","version":"1.0.0","bom-ref":"adapter"}],"dependencies":[{"ref":"adapter","dependsOn":[]}]}
```

```python
# Compare observed inventory to approved exact versions; absence is unknown.
def drift(observed, approved):
    return {k: (observed.get(k), v) for k,v in approved.items()
            if observed.get(k) != v}
```

```rego
package portfolio
import rego.v1
deny contains "unverified support" if {
  input.support_verified != true
}
deny contains "unapproved artifact" if {
  input.artifact_digest != input.approval.artifact_digest
}
```

Rego checks supplied claims only; trusted evidence verification is external. GitHub Actions and Azure DevOps should use pinned reviewed actions/tasks, isolated trusted runners, federated identities, locked restore, SBOM, vulnerability scan, tests and independent environment checks. A candidate pipeline excerpt:
```yaml
steps:
  - run: dotnet restore --locked-mode
  - run: dotnet test --no-restore
  - run: python validate-technology-portfolio.py technology-portfolio-catalog.json technology-lifecycle-modernization-register.json
```
Azure DevOps equivalent uses script steps and independently configured environment checks; neither YAML alone enforces separation of duties. Evidence manifest: artifact digest, source commit, exact versions, environment, test fixture, raw output digest, timestamps, verifier identity, scope and expiry. Never accept a self-authored `approved:true`.

JSON Schema fragment for observed version (unknown is null):
```json
{"type":"object","required":["id","observed_version"],"properties":{"id":{"pattern":"^TECH-[0-9]{3}$","type":"string"},"observed_version":{"type":["string","null"]}}}
```

Labs below are authored plans, not executed tests. Use synthetic tenants and isolated environments. Stop on invariant violation, unexplained effects, capacity breach or missing evidence.

### Lab TECH-001 — C# 14
Setup: inventory candidate and exact dependencies for Compiler and language compatibility; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-002 — .NET 10
Setup: inventory candidate and exact dependencies for Runtime and SDK; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-003 — ASP.NET Core
Setup: inventory candidate and exact dependencies for HTTP hosting; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-004 — EF Core
Setup: inventory candidate and exact dependencies for Query and migration mapping; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-005 — Microsoft.Data.SqlClient
Setup: inventory candidate and exact dependencies for SQL transport and authentication; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-006 — SQL Server
Setup: inventory candidate and exact dependencies for Financial procedures and local lab; capture version, digest, owner and applicable STD-001, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF03, FFC-05 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-007 — Azure SQL Managed Instance
Setup: inventory candidate and exact dependencies for Candidate managed authority; capture version, digest, owner and applicable STD-001, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF03, FFC-05 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-008 — SQL Server on Azure VMs
Setup: inventory candidate and exact dependencies for Conditional compatibility fallback; capture version, digest, owner and applicable STD-001, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF03, FFC-05 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-009 — Azure Managed Redis
Setup: inventory candidate and exact dependencies for Derived projection; capture version, digest, owner and applicable STD-020, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF05, FFC-13 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-010 — Azure Service Bus
Setup: inventory candidate and exact dependencies for Durable transport; capture version, digest, owner and applicable STD-007, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF03, FFC-09 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-011 — Azure Container Apps
Setup: inventory candidate and exact dependencies for Default workload hosting candidate; capture version, digest, owner and applicable STD-025, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF05, FFC-14 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-012 — AKS
Setup: inventory candidate and exact dependencies for Conditional orchestration; capture version, digest, owner and applicable STD-025, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF05, FFC-14 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-013 — Microsoft Entra ID
Setup: inventory candidate and exact dependencies for Workload and workforce identity; capture version, digest, owner and applicable STD-011, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF10, FFC-12 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-014 — Azure Key Vault
Setup: inventory candidate and exact dependencies for Key custody; capture version, digest, owner and applicable STD-012, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF10, FFC-12 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-015 — Microsoft Purview
Setup: inventory candidate and exact dependencies for Metadata discovery; capture version, digest, owner and applicable STD-015, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF12, FFC-18 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-016 — Azure Blob Storage
Setup: inventory candidate and exact dependencies for Protected evidence candidate; capture version, digest, owner and applicable STD-013, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF12, FFC-10 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-017 — OpenTelemetry
Setup: inventory candidate and exact dependencies for Instrumentation; capture version, digest, owner and applicable STD-019, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF08, FFC-17 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-018 — Azure Monitor
Setup: inventory candidate and exact dependencies for Operational signals; capture version, digest, owner and applicable STD-019, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF08, FFC-17 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-019 — Bicep
Setup: inventory candidate and exact dependencies for Primary resource declarations; capture version, digest, owner and applicable STD-022, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF10, FFC-20 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-020 — Terraform
Setup: inventory candidate and exact dependencies for Separate ownership alternative; capture version, digest, owner and applicable STD-022, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF10, FFC-20 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-021 — GitHub Actions
Setup: inventory candidate and exact dependencies for Federated pipeline candidate; capture version, digest, owner and applicable STD-023, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF07, FFC-21 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-022 — Azure DevOps
Setup: inventory candidate and exact dependencies for Alternative pipeline; capture version, digest, owner and applicable STD-023, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF07, FFC-21 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-023 — Python
Setup: inventory candidate and exact dependencies for Catalog validation; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-024 — JSON Schema
Setup: inventory candidate and exact dependencies for Structural schema; capture version, digest, owner and applicable STD-014, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF02, FFC-04 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-025 — OPA/Rego
Setup: inventory candidate and exact dependencies for Policy evaluation; capture version, digest, owner and applicable STD-023, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF07, FFC-21 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-026 — xUnit
Setup: inventory candidate and exact dependencies for Invariant test harness; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-027 — Testcontainers
Setup: inventory candidate and exact dependencies for Isolated database fixtures; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-028 — NetArchTest
Setup: inventory candidate and exact dependencies for Dependency rules; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-029 — ArchUnitNET
Setup: inventory candidate and exact dependencies for Alternative dependency rules; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-030 — BenchmarkDotNet
Setup: inventory candidate and exact dependencies for Microbenchmarks; capture version, digest, owner and applicable STD-020, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF05, FFC-13 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-031 — k6
Setup: inventory candidate and exact dependencies for End-to-end load generation; capture version, digest, owner and applicable STD-020, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF05, FFC-13 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-032 — External settlement provider
Setup: inventory candidate and exact dependencies for External outcome claims; capture version, digest, owner and applicable STD-028, STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF12, FFC-10 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

### Lab TECH-033 — Azure Cache for Redis
Setup: inventory candidate and exact dependencies for Legacy migration scenario only; capture version, digest, owner and applicable STD-024. Exercise: stage a compatible upgrade or replacement; compare baseline and candidate behavior, inject dependency failure and exercise rollback boundary. Verify applicable fitness functions FF01, FFC-01 and preserve financial authority. Evidence: raw results, compatibility matrix, measured resource delta, supplier support scope and independent review. Status NOT_EXECUTED.

## 06 — Enterprise banking scenarios

Runtime upgrade: pin SDK and runtime separately, restore locked packages, build immutable image, compare serialization and authentication, execute xUnit/Testcontainers financial races and k6 admitted workload; canary only compatible schema. EF Core upgrade: inspect generated SQL, parameter types, transaction boundaries, retry execution strategy and query plans; unknown commit outcome uses durable idempotency, not blind replay. SQL engine upgrade: restore isolated copy, compare compatibility levels, Query Store plans, grants, ledger invariants and recovery; do not downgrade via unverified backup restore. MI versus VM: verify required SQL features, region, private connectivity, failover, patch ownership, licensing and RPO/RTO; VM fallback requires operating capability.

Redis migration: create derived projection generation, warm from SQL, verify version and tenant scope, cap fallback at 250 reads/s, switch only after freshness checks; never copy cache as financial authority. Service Bus evolution: retain EventId and obligation semantics, tolerate additive fields only after consumer tests, drain and reconcile old subscription before retirement. ACA versus AKS: use ACA candidate unless measured scheduling, isolation or workload needs justify AKS; verify zone placement, node upgrades, PDB and surge capacity. Kubernetes upgrade: check removed APIs, CNI/CSI, admission, node pools, PDB, workload identity and rollback limitations; managed control plane downgrade may not be supported.

IaC ownership transfer: freeze old writer, export/import state or adopt resources, compare plans, prove one owner, independently approve before new writes. Observability migration: dual export only in bounded trial, avoid double counting, compare unsampled SLI and evidence completeness; no telemetry-based writer promotion. Provider replacement: branch by abstraction, stable obligation reference, independently compare statements, ambiguous outcomes remain pending; route new obligations only after approved boundary, never duplicate existing obligations. Privacy restore: quarantine restored data, replay deletion/hold receipts, validate historical key access and independent reconciliation before release.

## 07 — Performance, security and operations

Inherited illustrative P13–P15 assumptions: 1,200 peak and 2,000 stress rps, 30m eligible requests and 3m independently reconciled transactions/month; 240 writes/s peak. CPU 4ms/request, .5 core replica at 65% =81.25 rps; 24/39 balanced replicas, 33/52 rollout processes. Stress allocation 52×3+140=296; 20% reserve requires 370 validated connections. Pool cap is not engine capacity. Extra 12 processes×3 adds36; required envelope 415. Cache 960 reads/s, 90% hit gives96 misses; outage fallback250, shed/degrade710, preserve writes. Queue 66,000/(350−240)=600s; 60s startup adds14,400 arrivals, total790.9s. Two subscriptions at 2KiB×240/s yield 480KiB/s ingress, 960KiB/s egress. Recovery warm path 53min modeled; isolated 600GiB restore at100MiB/s takes102.4min transfer alone, full157.4min; 30/60/120min objectives unresolved. RPO example78s exceeds candidate60s. Exclusive writer fencing is non-negotiable. Telemetry stress 36,000 label combinations×13 series=468,000 series; 30s scrape ~40.4352b samples/month. All modeled, not measured.

| Model (I unless stated) | Formula and result |
|---|---|
| Baseline monthly | S$27,807.46768; no new quote |
| Three-year TCO | 36×27,807.46768+18,000 transition = S$1,019,068.83648 |
| Unit cost | 27,807.46768/3m = S$0.009269 per reconciled payment |
| Upgrade labor | 80h×120 = S$9,600 |
| Extended support scenario | 12×500 = S$6,000 hypothetical, not vendor pricing |
| Migration overlap | 2 months×2,000 = S$4,000 incremental |
| Modernization cost | 9,600+4,000+3,000 verification = S$16,600 |
| Opportunity cost | 80h×100 = S$8,000 alternative value, avoid double count with labor |
| Cost of delay | 3 months×1,200 foregone net benefit = S$3,600 |
| Supplier exit | 120h×120+2,000 transfer+4,000 overlap = S$20,400 |
| Dependency backlog | 40 pending + 12 arrivals − 10 completions =42 next month |
| Obsolescence exposure | 4 workloads×30 days =120 workload-days, not loss |
| Debt carrying cost | 12h/month×100 = S$1,200/month |
| Risk-adjusted modernization | 0.1×50,000−0.04×50,000 = S$3,000 annual expected loss reduction, speculative |
| Consolidation | 2,000 savings−800 added operations = S$1,200/month; 16,600/1,200=13.83 months simple payback |
| Extraction economics inherited | 18,000/(3,000−2,340)=27.27 months |

Do not sum overlapping scenarios. Compare discounted cash flows for investment decisions, include taxes, licensing, exit, uncertainty and residual risk. No economic gain permits financial integrity violation. Track support exposure by actual affected instance-days and criticality, not number of catalog entries. Unknown inventory is an explicit denominator gap.

## 08 — Best practices and anti-patterns

Prefer capability-based inventory, exact versions, explicit ownership, independent support evidence, pinned dependencies, reproducible builds, bounded trials, compatibility windows, tested exit, and review on advisory, contract change, vulnerability, SKU retirement or failed fitness. Avoid latest-tag deployments, blanket approvals, treating LTS as secure, universal platform mandates, counting unobserved assets as compliant, shared credentials, indefinite exceptions, unsupported downgrade, simultaneous IaC ownership and dual financial writers. Distinguish license obligations from procurement estimates. Keep technology policy and runtime conformance separate.

## 09 — Testing and validation

Actual local command: `python validate-technology-portfolio.py technology-portfolio-catalog.json technology-lifecycle-modernization-register.json`. E: structural diagnostics empty, 14 negative fixtures and 5 arithmetic assertions passed. Initial graph failed due to a modeled compiler/runtime cycle; corrected new catalog only by removing language-to-runtime edge (runtime depends on language toolchain in this simplified graph). Graph edges are untyped candidate prerequisites, not complete SBOM. No external dependency inventory or actual deployed version observed. Validator checks date syntax and fixed review date, not vendor entitlement or cryptographic approvals; all approval claims rejected. Critical dependency resolution and semantic compatibility remain release blockers. No C# compilation, SQL, cloud, Rego, benchmark, rendering or runtime testing performed. Weighted scoring shown manually, not executed. Source files hashed; targeted inspection of Guide10, inherited indexes and prior limitations, not exhaustive review of all guides.

| Evidence layer | Method | Status |
|---|---|---|
| Structural | Python identifiers, graph, dates | E limited |
| Architecture | NetArchTest or ArchUnitNET dependency rules | Not executed |
| Financial | xUnit/Testcontainers concurrency and unknown commit | Not executed |
| Performance | BenchmarkDotNet microbenchmarks; k6 end-to-end | Not executed |
| Cloud | Private path, identity, zone and recovery drills | Not executed |
| Assurance | Independent evidence digest and approval | Unavailable |

Preserved inherited identifiers by copied index, not full semantic traceability. Guide09/10 known omissions: detailed decision array 35 records despite expanded index; CRQ09 missing from older array, restored in Guide10 derived index. Preliminary standards mappings, incomplete exception lifecycle and absent trusted verifier remain. CRQ-11-01: reconcile detailed decision records and technology mappings with owners. CRQ-11-02: obtain actual inventory, vendor entitlement, compatibility and tested exit evidence. D01–D16 and GAP-A01–A13 remain open. All CRQ06–10 retained. No original files changed.

## 10 — Production readiness checklist

- [ ] Inventory exact deployed versions, dependencies, licenses, owners, environments and artifact digests.
- [ ] Verify vendor support and patch qualification, regional service availability, supplier contract and deadlines.
- [ ] Establish compatibility matrix, upgrade sequence, rollback limitations and exit rehearsal.
- [ ] Execute mandatory financial and security fitness tests, independent reconciliation and fencing.
- [ ] Validate capacity, zone loss, cache fallback, queue recovery and approved RTO/RPO.
- [ ] Verify private connectivity, identity, key recovery, retention and privacy restore.
- [ ] Confirm SBOM, vulnerability remediation, provenance and independently approved release scope.
- [ ] Resolve inherited debt, gaps and change requests; verify exception eligibility and expiry.
- [ ] Approve cost and supplier exposure with actual quotes and independently reconciled denominator.
- [ ] Obtain independent acceptance; unknown evidence blocks release.

## 11 — Architecture Decision Record

ADR-ARCH-011 — Versioned technology portfolio and evidence-gated lifecycle management. PROPOSED. Context: candidate banking architecture lacks observed inventory and complete support/exit evidence. Drivers: supported dependencies, compatibility, supplier resilience, financial integrity and accountable cost. Alternatives: ad hoc upgrades (rejected), uniform forced stack (rejected), governed capability portfolio with delegated bounded trials (preferred). Decision: maintain exact inventory and separate support/approval/lifecycle states; use ACA default candidate, conditional AKS, MI evaluation with VM fallback, derived Managed Redis, Service Bus and independently governed evidence. Upgrade or retire only after compatibility, financial invariants, capacity, recovery, exit and independent approval. Consequences: inventory and review overhead, earlier obsolescence detection, bounded migration risk. Owner: technology council and domain owners proposed. Review triggers: support notice, vulnerability, contract change, failed test, cost variance, supplier exit. No supersession or approval.

## 12 — Official references and further reading

V-REF checked 2026-12-25: [.NET support policy](https://dotnet.microsoft.com/en-us/platform/support/policy), source updated 2026-12-08: .NET 10 LTS ends 2028-11-14; exact package support and patch deployment unknown. [SQL Server 2022 lifecycle](https://learn.microsoft.com/en-us/lifecycle/products/sql-server-2022): mainstream 2028-01-12, extended 2033-01-12, Pacific time; VM OS and CU separate. [Redis retirement FAQ](https://learn.microsoft.com/en-us/azure/azure-cache-for-redis/retirement-faq): Basic/Standard/Premium retirement 2028-09-30; other tiers not verified. No assumed deployment. Remaining products' exact support status unknown; review date 2027-01-25 is a proposed internal checkpoint, not vendor deadline.

Reference pointers not newly verified: [EF Core](https://learn.microsoft.com/ef/core/), [AKS supported versions](https://learn.microsoft.com/azure/aks/supported-kubernetes-versions), [SQL MI](https://learn.microsoft.com/azure/azure-sql/managed-instance/), [Service Bus](https://learn.microsoft.com/azure/service-bus-messaging/), [ACA](https://learn.microsoft.com/azure/container-apps/), [CycloneDX](https://cyclonedx.org/), [SemVer](https://semver.org/), [Technology Radar](https://www.thoughtworks.com/radar), [OpenTelemetry](https://opentelemetry.io/docs/), [OPA](https://www.openpolicyagent.org/docs/), [Terraform](https://developer.hashicorp.com/terraform), [Bicep](https://learn.microsoft.com/azure/azure-resource-manager/bicep/), [GitHub Actions](https://docs.github.com/actions), [Azure DevOps](https://learn.microsoft.com/azure/devops/), [JSON Schema](https://json-schema.org/), [MAS TRM](https://www.mas.gov.sg/regulation/guidelines/technology-risk-management-guidelines). Legal applicability and compliance unverified.

Next: Guide 12 — Architecture Risk & Compliance Evidence. Consolidate risk, control, test, evidence and accountable acceptance; distinguish design effectiveness, operating effectiveness, regulatory applicability and independent assurance. Preserve all open debt and lifecycle risks. No knowledge assessment.
