# Guide 15 — Enterprise Cloud Reference Architecture Decision Guide
**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.15/15 | ADR-CLOUD-015**  
**Baseline:** 17 December 2026. **Status:** proposed integration blueprint; no cloud execution or independent approval.

## 01 — Core principles and mental models

### 1.1 Mission and evidence boundary
Build a reproducible private-networked synthetic Singapore banking cell, not a new payment system. Private networking is not dedicated physical infrastructure. The master roadmap requires a governed reference architecture and reproducible deployment evidence; this guide supplies the design and acceptance protocol, not that evidence. All fourteen mounted guides, the Phase 04 integration review and the master roadmap are source inputs. The integration review that follows must perform a deeper semantic and implementation audit. V-DOC denotes inspected source; V-REF limited current official documentation support; P proposed; I illustrative arithmetic; S static check; E executed test with attributable results; U unknown; A independent approval. No cloud E or A is asserted. All examples are excerpts unless explicitly identified as standalone. No real customer data, production credentials or destructive production commands in labs.

### 1.2 Architecture drivers and quality scenarios

| ID | Requirement | Acceptance scenario | Owner |
|---|---|---|---|
| BR01 | Accept authorized SGD payments exactly once in financial effect | Duplicate request returns same durable result; changed payload conflicts | Payments |
| BR02 | Independent approval and tenant boundaries | Self approval, revoked grant and cross tenant access produce no effect | Security |
| BR03 | Durable obligations | Every committed payment has outbox and independent settlement disposition | Operations |
| BR04 | Regional continuity | Former writer excluded before new writer admits work | Recovery |
| BR05 | Accountable expenditure | Exclusive billed cost / independently reconciled payments | Finance |
| BR06 | Reproducible release | Exact source, digest, target and independent approval bound | Platform |
| BR07 | Privacy and evidence | Restore quarantined until deletion obligations and retention reviewed | Privacy |

Quality attributes are evaluated under specified stimuli, environments and responses: peak traffic during a zone failure; expired credentials during an authorized network path; broker outage while SQL remains healthy; regional outage with uncertain former writer; compromised builder; telemetry outage; destructive schema change. Measure response at business boundary, not only HTTP success. Security and financial correctness are hard gates, never weighted away. Availability is not permission to acknowledge an uncommitted payment. A 202 response means durable acceptance only when that contract is actually implemented; never count it as settled.

### 1.3 Source inventory and decision lineage (V-DOC)
The following fingerprints identify the inspected corpus, not signatures or approvals.

| Source | Bytes | SHA-256 |
|---|---|---|
| [cloud-architecture-fundamentals-decision-guide.md](cloud-architecture-fundamentals-decision-guide.md) | 88005 | 190ce5f9173bf02ac32d39893bd63e6028623e168a141cb1ff0c8c4617555d31 |
| [cloud-compute-architecture-decision-guide.md](cloud-compute-architecture-decision-guide.md) | 100540 | 3d37c3ab84bcee2b6058e822e95eed53827731278dc1703ce04d1e99a6cc2dd7 |
| [cloud-container-engineering-decision-guide.md](cloud-container-engineering-decision-guide.md) | 130033 | 19bb96ca513c45d1eb7c1624de464461130b767b459ee78d783da31a0a386070 |
| [cloud-cost-capacity-engineering-decision-guide.md](cloud-cost-capacity-engineering-decision-guide.md) | 105872 | ec843a73057832dcb890e9a0420a449fb9f4b7ceb988c43f36f4d97ea87eae81 |
| [cloud-data-platforms-decision-guide.md](cloud-data-platforms-decision-guide.md) | 114133 | ffee9f0c3840722a16d0af4369a59605b83a4764abdda8869f39e33b246c14fc |
| [cloud-identity-iam-decision-guide.md](cloud-identity-iam-decision-guide.md) | 101953 | bf1312bc2d7d5d798a06b65f545b2f059c3d2473f416a20e17135bd93f3d307b |
| [cloud-infrastructure-as-code-decision-guide.md](cloud-infrastructure-as-code-decision-guide.md) | 113793 | f7e335293abd6983985dc345fb6c4dbe7f70213473d2b19d14e65f62a6696c2d |
| [cloud-infrastructure-cicd-change-control-decision-guide.md](cloud-infrastructure-cicd-change-control-decision-guide.md) | 102928 | 5495e9cc14a9883f454d06b6f8b48d05e76ddd117306cbc92afb9e6047ffba48 |
| [cloud-kubernetes-fundamentals-decision-guide.md](cloud-kubernetes-fundamentals-decision-guide.md) | 137967 | f9408aa29f9def5383c23c0128cb65164937168013eb777e16d22b35d0c5f807 |
| [cloud-kubernetes-production-architecture-decision-guide.md](cloud-kubernetes-production-architecture-decision-guide.md) | 109517 | 441b6533869dc2cf8669cb59c4eed8daef79cebd6265cd50dfd38693b1139af6 |
| [cloud-landing-zones-governance-decision-guide.md](cloud-landing-zones-governance-decision-guide.md) | 81966 | 2ef07af0395ae2667ba6357839947fffa3f93f42dfc81afbbae19e759d2049db |
| [cloud-networking-decision-guide.md](cloud-networking-decision-guide.md) | 103785 | 449462ce83bf82b3656a8dbc7f7c46edb021648210270c47b21185fd971753b2 |
| [cloud-observability-decision-guide.md](cloud-observability-decision-guide.md) | 135088 | e04ad458ca6491688a270cac777513733e99af8fd3f3a860f874728ec39d8bfc |
| [cloud-resilience-multi-region-decision-guide.md](cloud-resilience-multi-region-decision-guide.md) | 101842 | c6ef9af96de61affa061ef98345e5637c54e899c22528bc08aaa91c95f986af4 |
| phase-04-security-engineering-integration-review.md | 93872 | 82e94a5e1befa0dfa2fa3b07bbe5a5c2a36af9de0686b1004b42a782f4a9d9e7 |

## 02 — Architecture and internal mechanisms
### 2.1 C4 context and containers (P)
```mermaid
flowchart LR
 C[Customer] --> B[Customer BFF]
 W[Workforce maker and checker] --> P[Payments cell]
 B --> P
 P --> X[External settlement provider]
 P --> R[Independent reconciliation]
 R --> E[Independent evidence custody]
 I[Entra workforce and customer trust] --> B
 I --> P
```
```mermaid
flowchart TB
 W[WAF and APIM] --> B[BFF]
 B --> A[Payment API]
 A --> S[(SQL primary)]
 A --> C[(Derived Redis)]
 S --> O[Continuous outbox relay]
 O --> Q[Service Bus]
 Q --> T[Settlement worker]
 T --> S
 T --> X[External provider]
 S --> R[Independent reconciliation job]
 X --> R
 R --> E[(Protected evidence)]
 S --> J[Read-only reporting]
```
Component boundary: API validates issuer, audience, lifetime and token profile; maps issuer/subject to internal ActorId and BusinessTenantId; authorizes resource access; passes validated identity and canonical request hash to a transaction-local procedure. Application does not grant itself posting rights by accepting tenant headers. SQL verifies current grants, maker/checker separation, approval revision, single-use proof, active writer epoch, funds and balanced journal. Outbox and required audit commit atomically. A separate reporting model may lag; it cannot approve payments.

### 2.2 Landing zones and ownership
```mermaid
flowchart TD
 T[Workforce tenant] --> M[Bank management group]
 M --> P[Platform]
 M --> L[Landing zones]
 M --> S[Sandbox]
 M --> D[Decommissioned]
 P --> N[Connectivity subscriptions]
 P --> O[Management subscription]
 P --> E[Independent security evidence subscription]
 L --> NP[Nonproduction archetype]
 L --> PR[Production archetype]
 NP --> DEV[Dev test UAT subscriptions]
 PR --> ST[Staging subscription synthetic data]
 PR --> PROD[Production subscription]
 PR --> DR[Recovery subscription]
```
One workforce tenant is default, not one trust domain for customers. Entra External ID or approved CIAM separate trust; B2B workforce collaboration explicitly governed. Staging inherits production-grade policy but uses nonproduction routing and synthetic data. No implicit transit through hub peering. Platform owns shared connectivity, policy and monitoring; application teams own workload resources within vended scope; grant pipeline owns role assignments; DBA owns schema; security evidence custodian independent. Policy audit then pilot/remediate then deny, with time-limited exceptions and explicit compensating controls. Azure Policy evaluates resource configuration, RBAC grants actions; neither replaces data-plane authorization. PIM eligible grants, MFA, Conditional Access, emergency accounts with independent alerts and periodic tests; no standing broad Owner. Administrative units are not subscription boundaries.

### 2.3 Network deployment and IPAM
```mermaid
flowchart LR
 U[Public customer] --> W[Approved WAF edge]
 W --> G[APIM private backend path]
 subgraph PROD[Production routing domain]
 G --> A[Internal ACA]
 A --> S[SQL MI native private path]
 A --> PE[Private endpoints]
 PE --> D[Redis Bus Vault ACR Storage]
 A --> F[Firewall approved egress]
 DNS[Private DNS and resolver] --> A
 end
 subgraph DR[Independent recovery domain]
 DA[Warm compute fenced] --> DS[SQL secondary]
 DD[Regional DNS and endpoints] --> DA
 end
 S -. approved replication .-> DS
 subgraph NP[Nonproduction domain]
 N[Synthetic staging and test]
 end
```
Primary Southeast Asia candidate only; recovery region U pending legal, residency, quota, feature and capacity evidence. Public ingress uses one justified WAF tier (Front Door for global edge or Application Gateway for regional ingress) and APIM only if API policy requirements justify it; do not assume arbitrary tier supports private origin. Validate actual path including origin bypass denial. ExpressRoute/VPN only for approved hybrid dependency; explicit BGP prefixes, no default transitive access. Azure Firewall, UDR, NSG and private DNS must respect managed service intent policies; private endpoints do not automatically disable public access. Separate resolver views, approved forwarding, no prod zone links to nonprod. Validate DNS, effective route, TCP, TLS, target identity and business authorization separately.

| Scope | CIDR | Purpose |
|---|---|---|
| Organization | 10.40.0.0/14 | IPAM candidate |
| Prod hub | 10.40.0.0/22 | Firewall, gateway, resolver |
| Prod spoke | 10.40.4.0/22 | Workloads |
| ACA | 10.40.4.0/24 | Dedicated |
| AKS nodes | 10.40.5.0/24 | Conditional |
| SQL MI | 10.40.6.0/25 | Delegated |
| Private endpoints | 10.40.6.128/26 | Per service |
| APIM | 10.40.6.192/26 | Tier verification |
| App Gateway | 10.40.7.0/24 | Conditional |
| Nonprod | 10.41.0.0/16 | Separate hub; stage moved here |
| Recovery | 10.42.0.0/16 | Independent routing |
| Reserve | 10.43.0.0/16 | Future growth |

Guide 04 reserved 10.40.8.0/22 for staging; supersede that illustrative placement with 10.41.8.0/22 to avoid ambiguity with live routing. This is a proposed change, not deployed renumbering. Prod spoke fully allocated; expansion requires additional IPAM prefix. Azure ordinary subnet usable count = 2^(32-prefix)−5, before service-specific overhead. Conditional Overlay pod CIDRs 172.20/16 prod, 172.21/16 nonprod, 172.22/16 DR; reserve separate nonoverlapping service ranges 172.28.0.0/20, 172.28.16.0/20, 172.28.32.0/20. Verify actual enterprise routes and service constraints.

| Source | Destination | Protocol / boundary | Denied control |
|---|---|---|---|
| Public | WAF | HTTPS 443 | Direct origin |
| APIM | ACA ingress | TLS and backend audience | Wrong audience |
| API | SQL MI | TLS SQL native path; scoped proc | Direct table update |
| API | Redis | TLS service endpoint | Cross-env cache |
| Relay | Bus | AMQP TLS 5671 or approved HTTPS transport | Receive role |
| Worker | Bus / SQL | Receive and scoped procedure | Send unrelated entity |
| Worker | Provider | Approved TLS egress | Unapproved destination |
| Reconciler | SQL / provider / evidence | Read-only plus evidence append | Posting |
| Runner | ARM / private target | OIDC and approved routes | Other environment |
| Nonprod | Prod | None | Positive-control listener then denied path |

### 2.4 Identity trust and data authority
```mermaid
flowchart LR
 GH[Protected GitHub environment] --> F[Entra federated credential]
 F --> D[Scoped deploy principal]
 D --> ARM[ARM scope]
 A[ACA runtime identity] --> TOK[Entra token]
 TOK --> SQL[SQL database principal]
 TOK --> BUS[Bus data role]
 K[AKS service account] --> O[OIDC issuer]
 O --> F2[Separate workload federation]
 F2 --> KV[Scoped vault access]
```
Federated credentials match issuer, subject and audience exactly; deployment, grant, migration and runtime principals differ per environment. Managed identity tokens are cached by supported SDK; reuse clients, no tokens in logs. For AKS use service account federation and separate kubelet registry pull identity; ACA registry identity separate from application identity. Entra object IDs differ from client IDs; use principal object ID for role assignments. Target SQL database roles are separate from ARM RBAC. Key rotation and revocation tests must account for token lifetime and existing connections.

| Identity | Allow | Explicit deny |
|---|---|---|
| Customer | BFF session only | No ARM or SQL |
| Workforce maker/checker | Distinct current business grants | No self approval |
| API | Execute payment procedures; derived cache | No DDL, no direct journal writes |
| Relay | Lease/CAS outbox; Bus sender | No receiver or posting |
| Settlement | Bus receiver; inbox/settlement procedure | No generic ledger DML |
| Reconciliation | Read authoritative records and provider receipts; evidence append | No posting or writer activation |
| Reporting | Read-only projection | No financial writes |
| Registry pull | Repository reader appropriate to registry mode | No push |
| Builder | Scoped push | No deployment or approval |
| Deploy | Own environment resource operations | No grants or migration |
| Grant | Approved role assignment scope | No self approval |
| Migration | Reviewed schema changes | No routine API role |
| Remediation | Specific policy remediation | No unrestricted contributor |
| SOC | Read diagnostics | No evidence deletion |
| Custodian | Protected retention and receipt verification | No payment writes |
| Recovery | Approved transition operations | No unilateral activation |

| Data | Authority | Recovery |
|---|---|---|
| SQL journal, grants, approval, idempotency | Single writable SQL authority | Failover or quarantined restore; reconcile |
| Redis | Derived cache only | Rebuild, bounded fallback |
| Service Bus | Transport of durable obligations | Reconcile against SQL outbox/inbox |
| Provider | External settlement outcome | Query independently on ambiguity |
| Blob evidence | Independent receipt custody | Verify manifests, legal hold, privacy replay |
| Telemetry | Operational diagnosis | Unknown on missing data, not financial truth |

### 2.5 Financial sequence and regional fencing
```mermaid
sequenceDiagram
 participant U as Caller
 participant A as API
 participant S as SQL authority
 participant O as Relay
 participant B as Bus
 participant W as Worker
 participant R as Reconciler
 U->>A: Idempotency key and approved revision
 A->>S: Scoped procedure with actor and epoch
 Note over S: Current grant, tenant, distinct checker, funds, hash
 S->>S: Journal + audit + outbox + result atomically
 S-->>A: Durable result
 A-->>U: Committed result
 O->>S: Lease with CAS token
 O->>B: Stable EventId
 B-->>O: Broker acknowledgement
 O->>S: Mark sent if lease matches
 B->>W: Peek-lock delivery
 W->>S: Inbox and local effect in one transaction
 W->>B: Complete after commit
 R->>S: Independent read and expected manifest
```
External settlement cannot be atomically committed with SQL; persist intent, use provider idempotency if supported, query outcome after timeout, quarantine unresolved ambiguity rather than blind retry. Duplicate broker delivery is normal. Use exact integer minor units, balanced journal entries and separate reversal journals. No overdraft, no mutation of committed journal, no cross-tenant reference. SQL ledger feature evaluation is separate from double-entry accounting and does not by itself prove integrity.
```mermaid
stateDiagram-v2
 [*] --> PrimaryActive
 PrimaryActive --> Frozen: Incident and stop admission
 Frozen --> ExclusionUnknown
 ExclusionUnknown --> ExclusionUnknown: No proof remain closed
 ExclusionUnknown --> FormerWriterExcluded: Independent evidence
 FormerWriterExcluded --> RecoveryQuarantine: Promote or restore
 RecoveryQuarantine --> Reconciled: Validate acknowledged cohort and obligations
 Reconciled --> StandbyActive: Independent approval and new epoch
 StandbyActive --> Frozen: Controlled failback
```
A monotonic epoch in SQL guards transactions only within a single authoritative database; two independently writable copies can each accept their own epoch. Require provider-enforced exclusivity or independent fencing of former compute, credentials and data-plane writer before activation. DNS switch, Redis lock, lease expiry or operator assertion alone insufficient. Customer-managed SQL MI failover group candidate: planned synchronized failover avoids data loss; forced asynchronous failover can lose data (V-REF R01–02). Forced transition is exceptional, requires explicit business/risk decision and reconciliation. Do not reopen while exclusion or acknowledged cohort unknown.

### 2.6 Compute and data placement
ACA internal workload-profile environment, API/BFF and continuous relay/settlement separate apps and identities; ACA Jobs for bounded reconciliation/reporting. No scale-to-zero for continuous financial relay unless proven wakeup and age objectives. Minimum warm capacity, readiness, liveness, startup probes, graceful shutdown and bounded concurrency. AKS only for proven scheduling/admission/mesh needs; private control plane, Entra auth, local accounts restricted, separate system/user pools, multi-zone placement, Cilium/Overlay compatibility checks, Restricted PSS, signed image admission, PDB and controlled drains. PDB limits voluntary disruption, not zone failure. App Service benchmark alternative, Functions for appropriate event or durable workflows, VMs for guest/SQL compatibility. Avoid simultaneous platform adoption without measured benefit.
SQL MI evaluate SQL Server 2022 compatibility level 160, instance features, SQL Agent, cross-database behavior, collation, CLR/linked servers, backup restore, log limits, Entra principals and network behavior. SQL VM fallback retains guest patch/HA duties; SQL DB only after feature and semantic assessment. Query Store and actual plans, waits and log rate guide sizing. Redis Entra token renewal, multiplexed connection, TTL jitter, cache-aside, coalescing and bounded miss budget. Bus Premium candidate for private paths, measure MU, sessions, lock renewal, DLQ, prefetch and concurrency. Storage private endpoints, Entra data roles, immutable evidence retention/legal holds subject to approved privacy policy; no public shared-key access where supported and validated. Key Vault CMK rotation and historical key restore tested independently. No production retention duration inferred from law.

### 2.7 Observability and delivery topology
```mermaid
flowchart LR
 A[Regional apps and SQL diagnostics] --> O[OTel or supported Azure distro]
 O --> M[Regional Monitor and App Insights]
 K[Conditional AKS] --> P[Managed Prometheus]
 P --> G[Grafana]
 M --> S[SRE and SOC]
 R[Independent reconciliation] --> E[Protected evidence custody]
 S -. correlation IDs only .-> E
```
One export owner per signal; no duplicate SDK/collector export. Regional collector only if justified. Bounded labels, redaction at source, no account IDs, tokens or raw payment payloads in traces. Unsampled eligible request counters and independent financial counts separate from sampled traces. Monitor missingness, freshness and dropped data; no automatic writer promotion. Sentinel/Defender complementary, not a replacement for durable audit.
```mermaid
flowchart TD
 C[Reviewed source] --> B[Trusted build and scan]
 B --> A[Digest SBOM provenance signature]
 A --> V[Independent verification]
 V --> P[Compiled template and what-if or saved plan]
 P --> R[Independent target-bound approval]
 R --> L[Target lock and fresh assessment]
 L --> D[Federated private deployment]
 D --> H[Runtime and capacity probes]
 H --> F[Independent financial reconciliation]
 F --> E[Protected evidence receipt]
```
Bicep primary; Terraform independent scope/state only. What-if is advisory preview, not immutable execution plan. Terraform saved plan sensitive (V-REF R03). Protected branches, CODEOWNERS, verified action SHAs, isolated ephemeral private runners, no untrusted PR credentials. GitHub Actions primary, Azure DevOps alternate with external approvals/checks. Approval binds target, digest, risk, expiry, preview and independent reviewer; privileged grants, destructive changes, migrations, writer activation separate. Target lock spans shared dependencies, not just workflow name. Unknown diff or stale approval fails closed. Roll-forward if schema no longer compatible; no database rewind as ordinary rollback.

## 03 — Capability comparison matrices

| Choice | Default / alternative | Selection evidence | Reject if |
|---|---|---|---|
| ACA vs App Service | ACA candidate | Same digest, load, private path and cost | Fails warm capacity or controls |
| AKS | Conditional | Unique policy/scheduling requirement and operations staffing | No measured benefit |
| VM | Compatibility fallback | Guest or instance feature required | Unmanaged patch/recovery |
| SQL MI vs VM | MI candidate | Feature and financial regression, restore and log throughput | Compatibility or recovery fails |
| SQL DB | Conditional | Database-level semantics sufficient | Instance feature dependency |
| Redis | Derived | Measured hit/latency and bounded outage | Authority or unsafe fallback |
| Bus Premium | Candidate | Private path, MU and replay test | Unreconciled obligations |
| Bicep vs Terraform | Bicep primary | Ownership and deployment evidence | Dual resource ownership |
| Warm vs hot DR | Warm candidate | Measured end-to-end recovery | RTO or RPO miss |
| Direct distro vs Collector | Direct simple ACA | Coverage, privacy, cost | Duplicate export or missing signals |

## 04 — Decision trees and selection criteria
```mermaid
flowchart TD
 A[Financial invariant or legal gate fails?] -->|Yes| X[Stop and remediate]
 A -->|No| B[Managed candidate compatible?]
 B -->|No| V[Evaluate SQL VM or justified compute fallback]
 B -->|Yes| C[ACA meets measured capacity and controls?]
 C -->|No| K[Compare App Service or conditional AKS]
 C -->|Yes| D[Warm DR meets business recovery?]
 D -->|No| H[Evaluate hot standby or redesign]
 D -->|Yes| E[Cost and independent evidence accepted?]
 E -->|No| X
 E -->|Yes| F[Request independent approval]
```
Use hard gates before weighted scoring. Compare eligible candidates using compatibility 25%, security 25%, recovery 20%, operations 15%, cost 15% (P). Score 1–5 only from evidence; unknown is not a zero or an assumed pass. Document decision owner, expiry, alternative and reversal cost. No candidate currently has sufficient executed evidence to score production acceptance.

## 05 — Practical implementation examples and integrated laboratories
### 5.1 Proposed repository and ownership
```text
bank-cloud/
  docs/adr/001-015.md
  contracts/{environment,identity,network,release,evidence}.schema.json
  infra/bicep/{platform,landing-zone,network,identity,data,compute,observability,recovery}/
  infra/roots/{platform,nonprod,prod,dr,evidence}/
  infra/terraform-independent/{backend,network-lab}/
  environments/{dev,test,uat,stage,prod,dr}/
  src/{Bff,Payments,Relay,Settlement,Reconciliation,Reporting}/
  database/{schema,procedures,migrations,verification}/
  containers/{Dockerfile,.dockerignore}/
  deploy/{aca,aks-conditional,helm,kustomize}/
  tests/{unit,integration,contract,security,load,recovery}/
  policy/{rego,azure,admission}/
  .github/workflows/
  pipelines/azure-devops/
  ops/{runbooks,dashboards,alerts}/
  evidence/{schemas,synthetic-fixtures}/
```
This is a proposed structure, not files delivered. Names: `rg-bank-{env}-{regioncode}-{purpose}`, `id-bank-{env}-{workload}`, `vnet-bank-{env}-{regioncode}`; globally unique storage/registry names use lowercase alphanumeric suffix from approved deterministic inventory, obey service length constraints. Tags owner, environment, costCenter, dataClass, service, expiry (lab only), release; no secrets. Environment contract includes subscription/tenant IDs, region, CIDRs, approved SKU/API versions, identity IDs, DNS links, artifact digest, capacity and recovery budgets; secrets never in parameters. Region code is approved mapping, not assumed availability.

| Module | Inputs | Outputs | Owner |
|---|---|---|---|
| Governance | Management group, subscription IDs | Policy assignment IDs | Platform governance |
| Network | IPAM, region, routing domain | Subnet IDs, resolver IDs | Connectivity |
| Identity | Environment, workload list | Principal/client IDs | Identity team |
| Grant | Principal ID, role ID, target | Assignment ID | Independent grant team |
| Data | Subnet IDs, tier, keys, retention | Private FQDN, resource IDs | Data platform |
| Registry | Private subnet, retention | Registry endpoint, repository policy | Supply chain |
| Compute | Subnet, identity, digest, limits | App IDs, internal FQDN | Application platform |
| Observability | Resource IDs, budgets | Workspace/DCR IDs | SRE |
| Recovery | Primary IDs, DR contracts | Standby endpoints, replication status | Recovery |
| Evidence | Retention, custodian, encryption | Write endpoint, receipt contract | Independent custody |

```mermaid
flowchart TD
 G[Governance and vended scopes] --> N[Network and DNS]
 G --> I[Identities]
 N --> D[Data and registry]
 I --> D
 D --> R[Scoped grants and SQL principals]
 R --> C[Compute with signed digest]
 C --> O[Observability and probes]
 D --> DR[Standby dependencies]
 O --> T[Acceptance tests]
 DR --> T
 T --> E[Independent evidence]
```
Bootstrap evidence and monitoring before workload deployment; DAG shows dependencies, not permission to postpone audit. Separate roots per owner, use explicit outputs or approved inventory, no secret outputs. Stage promotion uses identical digest with environment-specific config. Deploy DR in fenced mode. Apply no resource retirement until dependency and retention review.

### 5.2 Bicep module excerpt — identity and scoped storage grant
```bicep
// identity.bicep, resource group scope; grant module executed separately
param name string
param location string = resourceGroup().location
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = {
  name: name
  location: location
}
output principalId string = identity.properties.principalId
output clientId string = identity.properties.clientId
output resourceId string = identity.id
```
```bicep
// grant-container.bicep: existing account and container; approved grant principal only
param accountName string
param containerName string
param principalId string
param approvedRoleDefinitionId string
resource account 'Microsoft.Storage/storageAccounts@2023-05-01' existing = { name: accountName }
resource service 'Microsoft.Storage/storageAccounts/blobServices@2023-05-01' existing = {
  parent: account
  name: 'default'
}
resource container 'Microsoft.Storage/storageAccounts/blobServices/containers@2023-05-01' existing = {
  parent: service
  name: containerName
}
resource grant 'Microsoft.Authorization/roleAssignments@2022-04-01' = {
  name: guid(container.id, principalId, approvedRoleDefinitionId)
  scope: container
  properties: {
    principalId: principalId
    principalType: 'ServicePrincipal'
    roleDefinitionId: approvedRoleDefinitionId
  }
}
```
Role ID must be full approved resource ID; verify actual permissions, do not assume contributor is append-only. Use immutable policy and independent custody for evidence. Modules are illustrative, not compiled. For data module use approved AVM version and service-specific private connectivity, public restrictions, backup/zone/CMK parameters; do not invent universal private endpoint subresource names. Validate SQL MI subnet intent policy and failover group prerequisites before provisioning. Compile, lint, validate, preview, hash exact inputs; re-preview under lock and reapprove changed scope.

### 5.3 Independent Terraform laboratory
```hcl
terraform {
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
  backend "azurerm" {}
}
provider "azurerm" { features {} }
variable "resource_group_name" { type = string }
variable "location" { type = string }
resource "azurerm_virtual_network" "lab" {
  name = "vnet-bank-tf-isolated"
  location = var.location
  resource_group_name = var.resource_group_name
  address_space = ["10.91.0.0/24"]
}
```
Pre-vended isolated RG, private state backend with Entra access, separate key and principal, no peering to Bicep networks. Pin actual CLI/provider via reviewed lock file and module versions before execution. `terraform init -backend-config=approved.hcl`; `terraform fmt -check`; `terraform validate`; `terraform plan -out=review.tfplan`; protect plan and JSON; independently approve hash, target and freshness; apply exact saved plan only under lock. Never use force-unlock without proving no active writer. Destroy only reviewed owned resources, preserve backend/evidence.

### 5.4 Runtime and container excerpts
```dockerfile
# Replace digest placeholders with approved platform-specific digests before building.
FROM mcr.microsoft.com/dotnet/sdk:10.0@sha256:<sdk-digest> AS build
WORKDIR /src
COPY . .
RUN dotnet restore src/Payments/Payments.csproj --locked-mode
RUN dotnet publish src/Payments/Payments.csproj -c Release --no-restore -o /out
FROM mcr.microsoft.com/dotnet/aspnet:10.0@sha256:<runtime-digest>
WORKDIR /app
COPY --from=build /out .
USER 1654
ENV ASPNETCORE_HTTP_PORTS=8080
EXPOSE 8080
ENTRYPOINT ["dotnet","Payments.dll"]
```
Use .dockerignore excluding secrets, git, bin/obj; verify numeric user in chosen image. BuildKit secret mounts for private feeds, never ARG secrets. Locked dependencies, pinned SDK, base digests and toolchain; per-platform SBOM, Trivy scan, trusted provenance and Cosign or Notation signature. Independently verify signer identity and exact digest before promotion. Reproducibility requires timestamp/toolchain control and comparison of builds, not just a Dockerfile.
```csharp
// .NET 10 excerpt: explicit managed identity for ACA, separate workload identity for AKS.
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Storage.Blobs;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
var builder = WebApplication.CreateBuilder(args);
var clientId = builder.Configuration["Identity:ClientId"]
    ?? throw new InvalidOperationException("Missing identity");
var credential = new ManagedIdentityCredential(ManagedIdentityId.FromUserAssignedClientId(clientId));
builder.Services.AddSingleton(new ServiceBusClient(
    builder.Configuration["Bus:Namespace"]!, credential));
builder.Services.AddSingleton(new BlobServiceClient(
    new Uri(builder.Configuration["Evidence:Endpoint"]!), credential));
// Register only clients appropriate to this workload; API must not have evidence custody rights.
// SQL connection string: Encrypt=True;TrustServerCertificate=False;
// Authentication=Active Directory Managed Identity;User Id=<client-id>;Max Pool Size=3;
// EF Core context pooling is not SQL connection pooling.
```
Use Microsoft.Identity.Web/JWT bearer validation with explicit trusted issuer/audience/profile; derive actor mapping from validated claims and current database grants. StackExchange.Redis singleton multiplexer with supported Entra token renewal integration, not manual static access token; bound reconnect and fallback. Service Bus processor concurrency bounded by SQL/provider budgets, complete after durable commit, renew locks within bounded processing. Azure.Identity WorkloadIdentityCredential for AKS, developer credentials only in isolated local environment. No retry of ambiguous payment commit without same durable idempotency key. SQL connection pool keys include connection string/credential distinctions; measure actual pools.

### 5.5 Transaction guard excerpt
```sql
-- Illustrative fragment inside reviewed posting procedure; not a complete procedure.
SET XACT_ABORT ON;
BEGIN TRAN;
-- WriterEpoch row locked in same transaction; external exclusivity is a prerequisite.
IF NOT EXISTS (SELECT 1 FROM dbo.WriterEpoch WITH (UPDLOCK,HOLDLOCK)
               WHERE CellId=@CellId AND Epoch=@Epoch AND IsFrozen=0)
    THROW 51000, 'Writer not authorized', 1;
-- Resolve tenant-scoped idempotency with unique constraint and canonical hash.
-- Revalidate current grants, distinct maker/checker, approval revision and single-use proof.
-- Lock accounts in deterministic order; validate funds and exact integer minor units.
-- Insert balanced journal, mandatory audit, stable EventId outbox and durable result.
-- Consume approval proof atomically; return same result for same key/hash.
COMMIT;
```
Do not execute this fragment as a payment procedure: missing schema, authorization, error handling and financial effects. Production runtime receives EXECUTE on reviewed procedures only, not db_owner. Migration identity separate. Expand nullable column first, deploy compatible code, bounded resumable backfill, verify all versions and reconciliation, contract separately approved. SQL Server Testcontainers local baseline comp160 does not establish MI compatibility.

### 5.6 Conditional AKS workload excerpt
```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: payments
  namespace: bank-lab
spec:
  replicas: 24
  selector:
    matchLabels: {app: payments}
  strategy:
    rollingUpdate: {maxSurge: 25%, maxUnavailable: 0}
  template:
    metadata:
      labels: {app: payments, azure.workload.identity/use: "true"}
    spec:
      serviceAccountName: payments
      terminationGracePeriodSeconds: 60
      securityContext:
        runAsNonRoot: true
        seccompProfile: {type: RuntimeDefault}
      topologySpreadConstraints:
      - maxSkew: 1
        topologyKey: topology.kubernetes.io/zone
        whenUnsatisfiable: DoNotSchedule
        labelSelector:
          matchLabels: {app: payments}
      containers:
      - name: api
        image: registry.example/payments@sha256:REPLACE
        ports: [{containerPort: 8080}]
        resources:
          requests: {cpu: 500m, memory: 1Gi}
          limits: {cpu: "1", memory: 2Gi}
        securityContext:
          allowPrivilegeEscalation: false
          readOnlyRootFilesystem: true
          capabilities: {drop: [ALL]}
        readinessProbe:
          httpGet: {path: /ready, port: 8080}
        livenessProbe:
          httpGet: {path: /live, port: 8080}
        startupProbe:
          httpGet: {path: /live, port: 8080}
          failureThreshold: 30
          periodSeconds: 2
        volumeMounts: [{name: tmp, mountPath: /tmp}]
      volumes: [{name: tmp, emptyDir: {sizeLimit: 128Mi}}]
```
Namespace, service account federation, Service, PDB, NetworkPolicy, signed admission and image are prerequisites; not a deployable manifest set. Use PDB minAvailable 16 as illustrative peak floor; test voluntary drain, actual zone distribution and replacement capacity. Topology constraints may block recovery scheduling; test behavior after zone loss. Helm/Kustomize overlays must preserve immutable digest and policy, GitOps owns application resources only. ACA equivalent revision settings require actual platform placement evidence, not Kubernetes YAML assumptions.

### 5.7 Delivery workflow excerpts
```yaml
# GitHub Actions skeleton; replace SHA placeholders, implement approval verifier and lock.
name: reviewed-infra
on: workflow_dispatch
permissions: {contents: read, id-token: write}
concurrency:
  group: bank-lab-infra
  cancel-in-progress: false
jobs:
  deploy:
    environment: bank-lab-reviewed
    runs-on: [self-hosted, ephemeral, private-lab]
    steps:
    - uses: actions/checkout@REPLACE_WITH_VERIFIED_SHA
    - uses: azure/login@REPLACE_WITH_VERIFIED_SHA
      with:
        client-id: ${{ vars.CLIENT_ID }}
        tenant-id: ${{ vars.TENANT_ID }}
        subscription-id: ${{ vars.SUBSCRIPTION_ID }}
    - run: ./ops/verify-approved-artifact-and-acquire-lock.sh
    - run: ./ops/preview-and-deploy-reviewed-template.sh
    - run: ./ops/verify-and-record-evidence.sh
```
```yaml
# Azure DevOps alternate, external environment approvals and checks required.
stages:
- stage: DeployLab
  jobs:
  - deployment: ReviewedChange
    environment: bank-lab-reviewed
    pool: private-ephemeral-lab
    strategy:
      runOnce:
        deploy:
          steps:
          - checkout: self
          - task: AzureCLI@2
            inputs:
              azureSubscription: bank-lab-federated
              scriptType: bash
              scriptLocation: inlineScript
              inlineScript: |
                ./ops/verify-approved-artifact-and-acquire-lock.sh
                ./ops/preview-and-deploy-reviewed-template.sh
                ./ops/verify-and-record-evidence.sh
```
Scripts are unimplemented contracts, not runnable pipeline. Lock release must be guaranteed with owner token and recovery procedure, even after cancellation; lock expiry cannot permit overlapping uncertain operations. Use separate read-only preview and scoped deployment identities. Verify external approval signature and trust root, reviewer independence, target and digest, nonce, expiry and replay prevention. Checkov `checkov -d infra`; Trivy `trivy config infra`; scan image by digest, generate SBOM, verify signature with approved issuer/identity; OPA policy denies absent digest or unknown approval. Scanner findings need reviewed exceptions and expiry, not blanket bypass. Protect plans, logs and evidence from secret leakage.

### 5.8 Operational queries
```kusto
// Workspace schema example; validate actual table and fields.
AppRequests
| where TimeGenerated > ago(30m)
| summarize Requests=sum(ItemCount), P95=percentile(DurationMs,95) by bin(TimeGenerated,5m), AppRoleName
```
Sampled percentile is diagnostic, not unsampled SLI. Correlate deployment IDs, dependency spans and SQL waits without customer identifiers.
```promql
sum(rate(bank_eligible_requests_total[5m]))
# Separate unsampled good outcomes; denominator zero or missing => unknown.
sum(rate(bank_good_requests_total[5m])) / sum(rate(bank_eligible_requests_total[5m]))
```
### 5.9 Reproducible laboratory protocol
Each lab uses isolated synthetic environment, fixed seed, versioned artifact and target IDs, positive control before negative test, explicit abort conditions, timestamped raw output, independent review and cleanup. Do not run destructive or failover tests without authorized scope and cost ceiling. All labs below are P/U, not executed.

| Lab | Action | Expected evidence (pending) |
|---|---|---|
| L01 | Vending — Deploy management scope and policy pilot | Inventory and denied public resource |
| L02 | IPAM — Validate nonoverlap and service subnet constraints | Approved IPAM export |
| L03 | DNS — Resolve private endpoints from authorized runner | DNS/TLS output; public path denied |
| L04 | Identity — Federate environment principal | Wrong subject and wrong target denied |
| L05 | Grants — Create scoped SQL and Bus principals | Allowed proc/send; forbidden DDL/receive |
| L06 | Data — Provision MI candidate, Redis, Bus, storage | Private resource inventory and connectivity |
| L07 | Compatibility — Restore synthetic SQL baseline | Feature and financial regression report |
| L08 | Build — Lock and build twice | Digest comparison, SBOM, provenance |
| L09 | Admission — Verify trusted artifact | Tampered and unsigned digest denied |
| L10 | Rollout — Deploy ACA revision | Readiness and compatible rollback |
| L11 | AKS alternative — Deploy conditional cluster workload | Placement, PDB drain, admission evidence |
| L12 | Posting — Run xUnit/Testcontainers financial fixture | Balanced journal, tenant and approval checks |
| L13 | Idempotency — Repeat same key and changed hash | One effect, conflict for changed hash |
| L14 | Outbox — Crash after broker send before mark | Stable EventId, duplicate delivery no extra effect |
| L15 | Inbox — Crash after commit before complete | One local effect |
| L16 | External ambiguity — Inject provider timeout after effect | Independent query, no blind retry |
| L17 | Cache — Disable derived cache | Fallback cap and protected writes |
| L18 | Peak — k6 1200 rps matched mix | Latency, error and capacity measurements |
| L19 | Stress — k6 2000 rps approved scenario | Explicit admission and pool budgets |
| L20 | Zone loss — Authorized failure simulation | Surviving placement and throughput |
| L21 | Surge — Rollout with terminating overlap | Actual processes and connection pools |
| L22 | Queue — Seed 66000 obligations | Unique completion rate and age |
| L23 | Restore — Restore 600 GiB representative synthetic data | Critical path and reconciliation |
| L24 | Fencing — Simulate unreachable former writer | No activation without proof |
| L25 | Regional recovery — Customer-managed planned drill | Business RTO/RPO and receipts |
| L26 | Telemetry — Disable optional exporter | Missingness alert; audit intact |
| L27 | Cardinality — Inject bounded label expansion | Active series and billed samples |
| L28 | Cost — Export actual cost after lag | Exclusive allocation and reconciled denominator |
| L29 | Change — Reviewed Bicep preview or Terraform plan | Approval binding and denied stale artifact |
| L30 | Drift — Authorized manual synthetic change | Detect and reconcile independently |
| L31 | Privacy — Quarantine restored deleted fixture | Deletion replay and retention receipt |
| L32 | Retirement — Review dependency graph and legal holds | No residual unauthorized resources/billing |

## 06 — Enterprise banking scenarios
### 6.1 Normal payment and ambiguous acknowledgement
A customer submits payment, maker/checker approval is revision-bound and consumed once. If HTTP response is lost after SQL commit, retry same canonical hash/key and return stored result. If payload differs reject; if grant revoked before transaction reject. Relay can duplicate transport, worker must not duplicate local effect. Provider timeout after settlement requires outcome query and independent reconciliation. Evidence: expected manifest generated outside system under test, journal sum zero per currency, no extra effect, outbox/inbox and provider receipt matched.
### 6.2 Zone loss during rollout
Freeze nonessential releases, inspect surviving replicas and SQL pool occupancy. 24 balanced replicas at peak may meet modeled throughput only if actual placement and per-replica service demand hold. Stress plus rollout exceeds proposed connection headroom. Do not add replicas blindly; reject/defer rollout or explicitly validate a larger safe envelope. Protect posting and reconciliation budgets before optional reads.
### 6.3 Regional outage and former writer uncertainty
Incident commander freezes admission, independently verifies former writer exclusion, checks replication and provider obligations, chooses planned failover or exceptional forced path. Restore remains quarantined until privacy replay and independent expected manifest comparison. If exclusion unknown, remain unavailable rather than split financial authority. Failback is another governed transition, not automatic DNS reversal.
### 6.4 Compromised build or identity
Revoke affected federation/grants, isolate runner and target, preserve logs, identify deployed digests, rotate affected credentials/keys and assess existing tokens/connections. Roll forward trusted digest only after independent verification and schema compatibility. Reconcile financial effects, assess legal notification with compliance. Do not erase evidence to reduce cost.
### 6.5 Supplier exit
Export SQL schema/data and journal verification, provider receipts, stable event contracts, OCI images and evidence manifests in portable formats. Test restore to SQL VM fallback and independently verify outcomes. Document egress, licensing, retention, key custody, service termination and deletion receipts. No assumption that managed Redis or Bus state alone can reconstruct financial history.

## 07 — Performance, security and operations
### 7.1 Unified P13/P14 baseline and explicit gap decisions (I/P)
P13 cost accounting scenario: 30 million eligible requests/month, 3 million independently reconciled transactions/month. Peak 1200 rps and stress 2000 rps are load profiles, not monthly averages. CPU service demand 4ms/request, effective .5 vCPU at 65% target = .325 CPU-seconds/s per replica; 81.25 rps/replica. Peak steady ceil(1200/81.25)=15; balanced three-zone provision 24 leaves 16 after one zone loss (1300 rps). Stress steady 25; 39 leaves 26 (2112.5 rps). ACA placement not guaranteed by arithmetic. Little's Law at mean 150ms gives 180 concurrent peak and 300 stress; p95 is not mean. 25% surge plus three terminating processes gives 33 and 52. 140 other connections = 80 settlement +20 relay +40 operations/reconciliation. Original 33×4+140=272 (9.33% free); alternative 33×3+140=239 (20.33%). Stress 52×3+140=296 (1.33%). Required safe envelope ceil(296/.8)=370. Proposed default: no stress rollout under 300 envelope; benchmark cap 3 and verify larger envelope or explicit approved stress admission contract. Do not silently relax 20% headroom.

| Gap | Inherited conflict | Proposed measurable acceptance | Owner |
|---|---|---|---|
| GAP01 | Peak zone loss 24 | Actual placement and 1200 rps after one zone loss; no financial mismatch | Platform |
| GAP02 | Stress zone loss 39 | 2000 rps after one zone loss or approved explicit admission contract | Business/platform |
| GAP03 | 33/52 rollout processes | Measure terminating overlap and all pool keys | Release |
| GAP04 | 272/300 original allocation | Reject; prove <=240 or safe envelope >=340 | DBA |
| GAP05 | 239/300 alternative | Prove cap 3 with pool wait, p95 and throughput | DBA |
| GAP06 | 296/300 stress rollout | Block until >=370 safe or independently approved alternative | DBA/release |
| GAP07 | 960 reads/s vs 250 fallback | Cap fallback 250/s; shed/defer 710/s, preserve financial path | Payments |
| GAP08 | 66000 backlog | 350 unique completions/s vs 240 arrivals/s; ideal 600s, measure actual | Settlement |
| GAP09 | 157.4 min restore vs 120 | Test >=157.54 MiB/s effective or warm recovery; restore remains fallback | DBA |
| GAP10 | Earlier 30/60 min objectives | Business owner reconcile scope; no relaxation by authoring | Risk/business |
| GAP11 | 78s business RPO vs 60s | Measure acknowledged cohort, <=60s plus zero unexplained effects | Recovery |
| GAP12 | Common-mode failure | Exercise identity, DNS, registry, policy and telemetry shared outage | SRE |
| GAP13 | Telemetry scope and cardinality | Separate accounting/stress, measure active series and coverage | SRE/finance |
| GAP14 | Approval/lock/verifier missing | Implement cryptographic binding, concurrency and replay negative tests | Release/security |

### 7.2 Dependency sizing and recovery math
At 240 write TPS ×32 KiB log =7.5 MiB/s; 30% allowance 9.75 MiB/s, excludes other writes until measured. 8 physical reads+4 writes per transaction =2880 IOPS, 22.5 MiB/s at 8 KiB; distinguish logical from physical IO. Data growth 3m×12 KiB×1.5=51.5 GiB/month. Measure log flush bytes, WRITELOG, Query Store, storage stalls, pool wait, actual service tier. Redis 500k×780 bytes×1.25+100m=587.5m bytes; at 70% utilization 839.3m bytes usable, before replica/tier reserves. 960 eligible reads/s requires hit ratio >=73.96% for 250 fallback; 90% gives 96 misses/s. Cache outage shed/defer 710/s, never use stale cache for authorization or balance. Broker 240×4 KiB=.9375 MiB/s ingress plus delivery/replication; 66000/(350−240)=600s ideal; 60s scale delay with zero completions adds 14400, total 790.9s. If completion <= arrival no finite recovery. Measure unique outcomes not broker attempts. Network peak 1200×6 KiB×8=58.98 Mbit/s, stress 98.30; 30% margin 76.68/127.80, excludes replication and telemetry. Evidence 3m×2×1.5 KiB×1.2=10.30 GiB/month; retention and legal hold approved separately.
Conditional AKS node 8 CPU/32 GiB less reserve 2/8 gives 6 CPU/24 GiB; .5 CPU/1 GiB pod =>12 per node CPU-bound before topology, system and other workloads. 47 nodes including upgrade/repair need 47 Overlay /24 blocks; /18 gives 64, /19 only 32. Validate node subnet, quota and actual allocatable. Memory example 2 GiB limit, 1840 MiB modeled use leaves 208; measure native and GC heap, RSS, cgroup OOM and throttling. No cloud capacity assumed from local benchmark.
Restore 600 GiB at100 MiB/s =102.4min plus55 other stages=157.4; target120 leaves65min, required157.54 MiB/s. Warm path modeled53min, not measured. Earlier stricter objectives 30/60min must be resolved by BIA; use stricter applicable gate until approved. Business RTO starts at disruption and ends at independently reconciled safe service, not SQL online. Business RPO compares acknowledged cohort to recovered outcomes; 78s exceeds60s by18s. Missing/duplicate effects remain hard gate even if time target met. Two independent regional failures q=.001 gives q²=.000001; common-mode c=.0005 yields failure c+(1−c)q²=.0005009995, ~21.64min/30d, exceeding 99.95% time budget21.6min. No SLA multiplication as production guarantee.

### 7.3 Cost baseline (I, SGD/month)

| Bucket | Scope | SGD |
|---|---|---|
| C01 | Primary compute | 2,200 |
| C02 | SQL compute/license | 2,400 |
| C03 | SQL storage/backup | 650 |
| C04 | Redis | 480 |
| C05 | Bus | 720 |
| C06 | Ingress/network | 1,800 |
| C07 | Registry/CI | 560 |
| C08 | Identity | 2,120 |
| C09 | Operational telemetry | 1,997.46768 |
| C10 | Evidence | 180 |
| C11 | Security tools | 400 |
| C12 | Operations labor | 4,800 |
| C13 | Independent review | 1,200 |
| C14 | Nonprod incremental | 3,000 |
| C15 | Warm DR incremental | 4,800 |
| C16 | Supplier support | 500 |

Total S$27,807.46768; /3m = S$0.00926916 per reconciled transaction; /30m = S$0.000926916 per eligible request (different denominator). Annual 333,689.61 before changes. C01 24×730×.10=1752 leaves448 for workers, not verified sufficient. C09 stress telemetry 1997.46768 vs accounting 1013.376 difference984.09168 modeled, not realized. C14/C15 incremental only; do not double count shared labor or meters. Use FOCUS actual and amortized cost separately, map resource IDs to owners, reconcile credits, commitments, taxes, currency, unallocated and billing lag. Azure Hybrid Benefit eligibility and reservations/savings plans require actual terms and stable measured demand. Spot only interruptible nonfinancial jobs. Example change +600 compute +120 telemetry −200 reduction =+520/month; new total28327.46768, +6240/year before transition. Pre/post gates require independent finance review of delta and actual invoice reconciliation. No approved budget or actual price quote.
Telemetry stress 31.68m requests/day ×6 spans×450 bytes×10%×30=256.608 GB traces; logs57.024+native120=433.632 GB. Accounting 30m/month gives8.1 GB traces,1.8 logs,120 native=129.9 GB. Distinguish scope, retention, included ingestion and billable bytes. Worst-case histogram 5 services×2 regions×3 env×20 routes×6 outcomes×10 instances×13 series=468000; 30s scrape gives40.4352 billion samples/month. 50m sample budget implies <=578.7 average active series. Do not assume all combinations active or budget sufficient; measure, aggregate bounded labels, revise budget if coverage requires. Mandatory audit unsampled. Collector outage buffer 5MB/s×600s=3GB, 2× reserve6GB; export8MB/s net3 gives1000s drain.

### 7.4 SLO catalog and benchmark protocol

| SLI | Proposed objective | Measurement | Failure action |
|---|---|---|---|
| Eligible API availability | 99.95% | Unsampled eligible good/total, defined exclusions | Burn-rate alert, freeze risky change |
| Latency | p95 <=250ms | Client-side matched cohort | Investigate dependency waits |
| Financial correctness | Zero unexplained effects | Independent journal/provider manifest | Freeze posting |
| Peak zone loss | 1200 rps | Actual surviving placement and mix | Block release |
| SQL headroom | >=20% | All process/pool keys plus reserves | Block surge |
| Cache fallback | <=250/s | DB admission counter | Shed optional reads |
| Backlog | 600s ideal target pending owner | Unique completions and oldest obligation | Throttle arrivals/escalate |
| Business RTO | Earlier stricter scope pending BIA | Disruption to safe reconciled reopening | Remain closed if unsafe |
| Business RPO | <=60s candidate | Acknowledged cohort vs recovered | Escalate missing effects |
| Evidence | 100% mandatory receipt coverage | Independent expected manifest | No acceptance |
| Telemetry freshness | Proposed <=2 scrape intervals | Missingness and export lag | Unknown not healthy |

Benchmark methodology: pin artifact, SKU, region, data seed, schema, request mix, concurrency, duration, warmup and client placement. Run matched baseline and candidate at 1200 and 2000 rps with k6 arrival-rate executor, report offered/achieved/dropped iterations, p50/p95/p99, errors, CPU, memory, pool wait, SQL log, Redis hit, Bus age and reconciliation. Repeat runs, report distribution and uncertainty, avoid coordinated omission. BenchmarkDotNet for isolated CPU/allocation microbenchmarks, not cloud throughput. xUnit and Testcontainers for financial semantics; actual managed service tests separately. No production load or chaos without explicit authorization and abort thresholds. Stop on financial discrepancy, uncontrolled resource growth, privacy leak, lost fencing or cost ceiling.

### 7.5 Operational runbooks

| Runbook | Trigger | Actions | Exit evidence |
|---|---|---|---|
| SQL saturation | Pool wait/log governance/commit latency | Freeze rollout, bound admission, inspect waits and plans; never clear production caches | Measured safe throughput and independent reconciliation |
| Redis outage | Miss surge/token or TLS failure | Open bounded fallback, shed optional reads, rebuild cache | Fallback <=250/s and no stale authority |
| Bus backlog | Oldest obligation/DLQ/lock loss | Inspect unique completion and downstream cap; quarantine poison | Reconciled obligations and age recovered |
| Regional outage | Independent health and writer uncertainty | Freeze, prove exclusion, recover dependencies, reconcile, approve epoch | Safe business reopening, measured RTO/RPO |
| Telemetry outage | Missing signals or exporter drops | Mark unknown, preserve audit, use independent probes | Coverage and freshness restored |
| Failed release | Health or capacity gate fails | Stop traffic shift, compatible rollback or roll-forward under approval | Exact digest and financial effects verified |
| Identity compromise | Unexpected grants/sign-ins | Contain identity and sessions, preserve evidence, rotate and review | Denied compromised path, independent review |
| Privacy restore | Deleted fixture reappears | Quarantine, replay deletion obligations and legal holds | Independent privacy receipt |
| Retirement | Approved service exit | Freeze, drain, reconcile, export, verify dependencies/holds, remove owned resources | Residual billing and access checked |

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mechanism | Required alternative |
|---|---|---|
| Redis as balance authority | Eviction/staleness | SQL transaction |
| Two regional writers with local epoch | Split-brain | Independent exclusion |
| Public endpoint plus password | Network and credential exposure | Private path plus scoped identity |
| Shared deploy/runtime identity | Privilege escalation | Distinct principals |
| Mutable image tags | Unbound evidence | Digest promotion |
| Bicep and Terraform same resource | Conflicting ownership | Separate roots |
| Restore as rollback | Lost acknowledged effects | Compatible rollback or roll-forward |
| Unlimited retries | Amplification | Bounded jitter and durable idempotency |
| Sampled audit | Missing mandatory evidence | Independent unsampled custody |
| Cost per HTTP 200 | Wrong financial denominator | Reconciled transactions |
| PDB as zone guarantee | Involuntary disruption | Measured topology and capacity |
| Assume legal compliance from policy | Applicability unknown | Entity-specific legal review |

### 8.1 Consolidated risk and debt
The Phase 04 debt register remains open; source rows below retain original identifiers and priorities. This is not a closure audit.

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

| Risk | Impact | Mitigation / owner | Residual status |
|---|---|---|---|
| RISK01 | Peak zone loss 24 | Actual placement and 1200 rps after one zone loss; no financial mismatch / Platform | Open; no executed evidence |
| RISK02 | Stress zone loss 39 | 2000 rps after one zone loss or approved explicit admission contract / Business/platform | Open; no executed evidence |
| RISK03 | 33/52 rollout processes | Measure terminating overlap and all pool keys / Release | Open; no executed evidence |
| RISK04 | 272/300 original allocation | Reject; prove <=240 or safe envelope >=340 / DBA | Open; no executed evidence |
| RISK05 | 239/300 alternative | Prove cap 3 with pool wait, p95 and throughput / DBA | Open; no executed evidence |
| RISK06 | 296/300 stress rollout | Block until >=370 safe or independently approved alternative / DBA/release | Open; no executed evidence |
| RISK07 | 960 reads/s vs 250 fallback | Cap fallback 250/s; shed/defer 710/s, preserve financial path / Payments | Open; no executed evidence |
| RISK08 | 66000 backlog | 350 unique completions/s vs 240 arrivals/s; ideal 600s, measure actual / Settlement | Open; no executed evidence |
| RISK09 | 157.4 min restore vs 120 | Test >=157.54 MiB/s effective or warm recovery; restore remains fallback / DBA | Open; no executed evidence |
| RISK10 | Earlier 30/60 min objectives | Business owner reconcile scope; no relaxation by authoring / Risk/business | Open; no executed evidence |
| RISK11 | 78s business RPO vs 60s | Measure acknowledged cohort, <=60s plus zero unexplained effects / Recovery | Open; no executed evidence |
| RISK12 | Common-mode failure | Exercise identity, DNS, registry, policy and telemetry shared outage / SRE | Open; no executed evidence |
| RISK13 | Telemetry scope and cardinality | Separate accounting/stress, measure active series and coverage / SRE/finance | Open; no executed evidence |
| RISK14 | Approval/lock/verifier missing | Implement cryptographic binding, concurrency and replay negative tests / Release/security | Open; no executed evidence |

Regulatory governance: MAS TRM, applicable BCM/outsourcing notices and Singapore PDPA require institution-specific applicability, supplier and cross-border assessment, access controls, incident notification and retention decisions. Do not infer universal mandatory RTO or retention duration. Legal/risk owner signs obligation-to-control mapping, including subcontractors, audit access, exit, data location and notification. Privacy deletion and WORM retention may conflict; minimize evidence personal data and obtain approved legal hold/retention resolution. No compliance certification.

## 09 — Testing and validation
### 9.1 Fitness functions and traceability
All acceptance tests are pending. Preserve Phase 04 CT identifiers; use P15 test IDs distinct from earlier guide TS IDs. The following maps inherited control catalog to integration acceptance; actual test implementation and receipts still required.

| Threat | Control | Source guide | Test | Evidence | Owner |
|---|---|---|---|---|---|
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

| P15 test | Fitness function / expected evidence | Owner | Status |
|---|---|---|---|
| P15-T001 | Vending; Inventory and denied public resource | Independent reviewer + lab owner | Pending |
| P15-T002 | IPAM; Approved IPAM export | Independent reviewer + lab owner | Pending |
| P15-T003 | DNS; DNS/TLS output; public path denied | Independent reviewer + lab owner | Pending |
| P15-T004 | Identity; Wrong subject and wrong target denied | Independent reviewer + lab owner | Pending |
| P15-T005 | Grants; Allowed proc/send; forbidden DDL/receive | Independent reviewer + lab owner | Pending |
| P15-T006 | Data; Private resource inventory and connectivity | Independent reviewer + lab owner | Pending |
| P15-T007 | Compatibility; Feature and financial regression report | Independent reviewer + lab owner | Pending |
| P15-T008 | Build; Digest comparison, SBOM, provenance | Independent reviewer + lab owner | Pending |
| P15-T009 | Admission; Tampered and unsigned digest denied | Independent reviewer + lab owner | Pending |
| P15-T010 | Rollout; Readiness and compatible rollback | Independent reviewer + lab owner | Pending |
| P15-T011 | AKS alternative; Placement, PDB drain, admission evidence | Independent reviewer + lab owner | Pending |
| P15-T012 | Posting; Balanced journal, tenant and approval checks | Independent reviewer + lab owner | Pending |
| P15-T013 | Idempotency; One effect, conflict for changed hash | Independent reviewer + lab owner | Pending |
| P15-T014 | Outbox; Stable EventId, duplicate delivery no extra effect | Independent reviewer + lab owner | Pending |
| P15-T015 | Inbox; One local effect | Independent reviewer + lab owner | Pending |
| P15-T016 | External ambiguity; Independent query, no blind retry | Independent reviewer + lab owner | Pending |
| P15-T017 | Cache; Fallback cap and protected writes | Independent reviewer + lab owner | Pending |
| P15-T018 | Peak; Latency, error and capacity measurements | Independent reviewer + lab owner | Pending |
| P15-T019 | Stress; Explicit admission and pool budgets | Independent reviewer + lab owner | Pending |
| P15-T020 | Zone loss; Surviving placement and throughput | Independent reviewer + lab owner | Pending |
| P15-T021 | Surge; Actual processes and connection pools | Independent reviewer + lab owner | Pending |
| P15-T022 | Queue; Unique completion rate and age | Independent reviewer + lab owner | Pending |
| P15-T023 | Restore; Critical path and reconciliation | Independent reviewer + lab owner | Pending |
| P15-T024 | Fencing; No activation without proof | Independent reviewer + lab owner | Pending |
| P15-T025 | Regional recovery; Business RTO/RPO and receipts | Independent reviewer + lab owner | Pending |
| P15-T026 | Telemetry; Missingness alert; audit intact | Independent reviewer + lab owner | Pending |
| P15-T027 | Cardinality; Active series and billed samples | Independent reviewer + lab owner | Pending |
| P15-T028 | Cost; Exclusive allocation and reconciled denominator | Independent reviewer + lab owner | Pending |
| P15-T029 | Change; Approval binding and denied stale artifact | Independent reviewer + lab owner | Pending |
| P15-T030 | Drift; Detect and reconcile independently | Independent reviewer + lab owner | Pending |
| P15-T031 | Privacy; Deletion replay and retention receipt | Independent reviewer + lab owner | Pending |
| P15-T032 | Retirement; No residual unauthorized resources/billing | Independent reviewer + lab owner | Pending |
| P15-T033 | Actual placement and 1200 rps after one zone loss; no financial mismatch | Platform | Pending |
| P15-T034 | 2000 rps after one zone loss or approved explicit admission contract | Business/platform | Pending |
| P15-T035 | Measure terminating overlap and all pool keys | Release | Pending |
| P15-T036 | Reject; prove <=240 or safe envelope >=340 | DBA | Pending |
| P15-T037 | Prove cap 3 with pool wait, p95 and throughput | DBA | Pending |
| P15-T038 | Block until >=370 safe or independently approved alternative | DBA/release | Pending |
| P15-T039 | Cap fallback 250/s; shed/defer 710/s, preserve financial path | Payments | Pending |
| P15-T040 | 350 unique completions/s vs 240 arrivals/s; ideal 600s, measure actual | Settlement | Pending |
| P15-T041 | Test >=157.54 MiB/s effective or warm recovery; restore remains fallback | DBA | Pending |
| P15-T042 | Business owner reconcile scope; no relaxation by authoring | Risk/business | Pending |
| P15-T043 | Measure acknowledged cohort, <=60s plus zero unexplained effects | Recovery | Pending |
| P15-T044 | Exercise identity, DNS, registry, policy and telemetry shared outage | SRE | Pending |
| P15-T045 | Separate accounting/stress, measure active series and coverage | SRE/finance | Pending |
| P15-T046 | Implement cryptographic binding, concurrency and replay negative tests | Release/security | Pending |

### 9.2 Standalone local arithmetic fixture
```python
from math import ceil
from ipaddress import ip_network
cost = sum([2200,2400,650,480,720,1800,560,2120,1997.46768,180,400,4800,1200,3000,4800,500])
assert abs(cost-27807.46768)<1e-6
assert ceil(1200/81.25/2)*3 == 24
assert ceil(2000/81.25/2)*3 == 39
assert 24+ceil(24*.25)+3 == 33
assert 39+ceil(39*.25)+3 == 52
assert 33*4+140 == 272 and 33*3+140 == 239
assert 52*3+140 == 296 and ceil(296/.8)==370
assert 66000/(350-240)==600
assert abs(600*1024/100/60+55-157.4)<1e-8
assert not ip_network('10.40.0.0/16').overlaps(ip_network('10.41.0.0/16'))
print('Illustrative arithmetic passed; no cloud or financial test executed')
```
Evidence manifest schema contract: run ID, environment, source commit, artifact digest, infrastructure template/plan hash, approval ID and signature, lock owner, test ID, expected and observed result, UTC timestamps, raw artifact hashes, tool versions, independent reviewer and custody receipt. Hash alone proves neither authenticity nor independent approval. Verify signature against approved trust root, identity and target, freshness, nonce and replay; fail closed on missing evidence. Keep raw outputs protected and redact sensitive values. A test marked expected pass is not an observed pass. Local fixture execution is limited to arithmetic and IPAM, not financial correctness.

## 10 — Production readiness checklist

- [ ] P15-G001 — Vending: independently verify inventory and denied public resource.

- [ ] P15-G002 — IPAM: independently verify approved ipam export.

- [ ] P15-G003 — DNS: independently verify dns/tls output; public path denied.

- [ ] P15-G004 — Identity: independently verify wrong subject and wrong target denied.

- [ ] P15-G005 — Grants: independently verify allowed proc/send; forbidden ddl/receive.

- [ ] P15-G006 — Data: independently verify private resource inventory and connectivity.

- [ ] P15-G007 — Compatibility: independently verify feature and financial regression report.

- [ ] P15-G008 — Build: independently verify digest comparison, sbom, provenance.

- [ ] P15-G009 — Admission: independently verify tampered and unsigned digest denied.

- [ ] P15-G010 — Rollout: independently verify readiness and compatible rollback.

- [ ] P15-G011 — AKS alternative: independently verify placement, pdb drain, admission evidence.

- [ ] P15-G012 — Posting: independently verify balanced journal, tenant and approval checks.

- [ ] P15-G013 — Idempotency: independently verify one effect, conflict for changed hash.

- [ ] P15-G014 — Outbox: independently verify stable eventid, duplicate delivery no extra effect.

- [ ] P15-G015 — Inbox: independently verify one local effect.

- [ ] P15-G016 — External ambiguity: independently verify independent query, no blind retry.

- [ ] P15-G017 — Cache: independently verify fallback cap and protected writes.

- [ ] P15-G018 — Peak: independently verify latency, error and capacity measurements.

- [ ] P15-G019 — Stress: independently verify explicit admission and pool budgets.

- [ ] P15-G020 — Zone loss: independently verify surviving placement and throughput.

- [ ] P15-G021 — Surge: independently verify actual processes and connection pools.

- [ ] P15-G022 — Queue: independently verify unique completion rate and age.

- [ ] P15-G023 — Restore: independently verify critical path and reconciliation.

- [ ] P15-G024 — Fencing: independently verify no activation without proof.

- [ ] P15-G025 — Regional recovery: independently verify business rto/rpo and receipts.

- [ ] P15-G026 — Telemetry: independently verify missingness alert; audit intact.

- [ ] P15-G027 — Cardinality: independently verify active series and billed samples.

- [ ] P15-G028 — Cost: independently verify exclusive allocation and reconciled denominator.

- [ ] P15-G029 — Change: independently verify approval binding and denied stale artifact.

- [ ] P15-G030 — Drift: independently verify detect and reconcile independently.

- [ ] P15-G031 — Privacy: independently verify deletion replay and retention receipt.

- [ ] P15-G032 — Retirement: independently verify no residual unauthorized resources/billing.

- [ ] P15-G033 — GAP01: Actual placement and 1200 rps after one zone loss; no financial mismatch.

- [ ] P15-G034 — GAP02: 2000 rps after one zone loss or approved explicit admission contract.

- [ ] P15-G035 — GAP03: Measure terminating overlap and all pool keys.

- [ ] P15-G036 — GAP04: Reject; prove <=240 or safe envelope >=340.

- [ ] P15-G037 — GAP05: Prove cap 3 with pool wait, p95 and throughput.

- [ ] P15-G038 — GAP06: Block until >=370 safe or independently approved alternative.

- [ ] P15-G039 — GAP07: Cap fallback 250/s; shed/defer 710/s, preserve financial path.

- [ ] P15-G040 — GAP08: 350 unique completions/s vs 240 arrivals/s; ideal 600s, measure actual.

- [ ] P15-G041 — GAP09: Test >=157.54 MiB/s effective or warm recovery; restore remains fallback.

- [ ] P15-G042 — GAP10: Business owner reconcile scope; no relaxation by authoring.

- [ ] P15-G043 — GAP11: Measure acknowledged cohort, <=60s plus zero unexplained effects.

- [ ] P15-G044 — GAP12: Exercise identity, DNS, registry, policy and telemetry shared outage.

- [ ] P15-G045 — GAP13: Separate accounting/stress, measure active series and coverage.

- [ ] P15-G046 — GAP14: Implement cryptographic binding, concurrency and replay negative tests.

- [ ] All Phase 04 P0 debt closed with evidence or explicit nonproduction-only scope; no mandatory control waived.
- [ ] Business, security, risk, data, platform, finance and legal owners independently approve applicable acceptance.
- [ ] Complete repository compiled, deployed and tested from clean environment with pinned toolchain.
- [ ] Recovery and exit tested, protected evidence custody independently verified.

## 11 — Architecture Decision Record — ADR-CLOUD-015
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

## 12 — Official references and further reading
Selected current documentation checks R01–03 support only the specific claims cited above. Other links are official starting pointers, not freshly verified in full. Verify exact versions, tier, region, licensing and regulatory applicability before implementation.

| Ref | Topic | Status |
|---|---|---|
| R01 | [SQL MI disaster recovery](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/disaster-recovery-guidance) | V-REF |
| R02 | [SQL MI reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-sql-managed-instance) | V-REF |
| R03 | [Terraform plan](https://developer.hashicorp.com/terraform/cli/commands/plan) | V-REF |
| R04 | [Azure architecture](https://learn.microsoft.com/en-us/azure/architecture/) | Pointer |
| R05 | [Well-Architected](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |
| R06 | [Landing zones](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/landing-zone/) | Pointer |
| R07 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/) | Pointer |
| R08 | [Azure networking](https://learn.microsoft.com/en-us/azure/networking/) | Pointer |
| R09 | [Entra](https://learn.microsoft.com/en-us/entra/) | Pointer |
| R10 | [Azure RBAC](https://learn.microsoft.com/en-us/azure/role-based-access-control/) | Pointer |
| R11 | [ACA](https://learn.microsoft.com/en-us/azure/container-apps/) | Pointer |
| R12 | [AKS](https://learn.microsoft.com/en-us/azure/aks/) | Pointer |
| R13 | [Kubernetes](https://kubernetes.io/docs/) | Pointer |
| R14 | [SQL MI](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/) | Pointer |
| R15 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R16 | [Service Bus](https://learn.microsoft.com/en-us/azure/service-bus-messaging/) | Pointer |
| R17 | [Storage](https://learn.microsoft.com/en-us/azure/storage/) | Pointer |
| R18 | [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/) | Pointer |
| R19 | [OpenTelemetry](https://opentelemetry.io/docs/) | Pointer |
| R20 | [GitHub Actions](https://docs.github.com/en/actions) | Pointer |
| R21 | [Azure Pipelines](https://learn.microsoft.com/en-us/azure/devops/pipelines/) | Pointer |
| R22 | [FinOps](https://www.finops.org/framework/) | Pointer |
| R23 | [FOCUS](https://focus.finops.org/) | Pointer |
| R24 | [MAS](https://www.mas.gov.sg/regulation) | Pointer |
| R25 | [PDPC](https://www.pdpc.gov.sg/) | Pointer |
| R26 | [C4](https://c4model.com/) | Pointer |
| R27 | [Sigstore](https://docs.sigstore.dev/) | Pointer |
| R28 | [OPA](https://www.openpolicyagent.org/docs/) | Pointer |
| R29 | [Trivy](https://trivy.dev/) | Pointer |
| R30 | [k6](https://grafana.com/docs/k6/) | Pointer |
| R31 | [Testcontainers](https://dotnet.testcontainers.org/) | Pointer |

### Next step — Phase 05 Integration Review & Capstone
Inspect all actual fifteen guide files and master roadmap, hash corpus, audit ADR consistency, naming, IPAM, permissions, source code, references and all open gaps. Consolidate control-to-test-to-evidence catalog and risk register, implement a single buildable synthetic banking repository, execute isolated nonproduction acceptance protocol with independent evidence, and record actual results and blockers. Do not begin Phase 06 assuming production readiness. No knowledge assessment.
