# Guide 14 — Infrastructure CI/CD & Change Control Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.14 of 15 | ADR-CLOUD-014**  
**Baseline:** 16 December 2026. **Status:** proposed design and laboratory workbook; selected official documentation reviewed; no cloud execution or approval.

## 01 — Core principles and mental models

### 1.1 Objective and inherited architecture

The [master roadmap](enterprise-engineering-master-roadmap.md) requires testing a reviewed infrastructure change pipeline. This guide is the integration layer between design intent and actual infrastructure state. It is not a declaration that the previous thirteen guides' acceptance gates have passed. Use only authorized isolated synthetic banking environments. The [Phase 04 integration review](phase-04-security-engineering-integration-review.md) remains the source of security debt and business invariants.

| Prior ADR | Contract retained by Guide 14 |
|---|---|
| [001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first, ACA default candidate, SQL MI compatibility assessment and SQL VM fallback |
| [002](cloud-landing-zones-governance-decision-guide.md) | Governed environment subscriptions; separate production/nonproduction connectivity and fenced DR |
| [003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary; Terraform owns independent scope and state; no dual ownership |
| [004](cloud-networking-decision-guide.md) | Private DNS and endpoints; verified permitted and denied routes |
| [005](cloud-identity-iam-decision-guide.md) | Separate deployment, grant, runtime, remediation and assurance identities |
| [006](cloud-compute-architecture-decision-guide.md) | Measured hosting comparison; dependency and rollout budgets |
| [007](cloud-container-engineering-decision-guide.md) | Locked dependencies, signed digest, SBOM, provenance, restricted execution |
| [008](cloud-kubernetes-fundamentals-decision-guide.md) | Declarative controller ownership; local fixtures not Azure proof |
| [009](cloud-kubernetes-production-architecture-decision-guide.md) | Conditional private AKS, controlled drains and upgrades, multi-zone capacity |
| [010](cloud-data-platforms-decision-guide.md) | SQL authority, derived Redis, durable Service Bus obligations, protected evidence |
| [011](cloud-resilience-multi-region-decision-guide.md) | Active-passive financial writer; independent exclusion and recovery reconciliation |
| [012](cloud-observability-decision-guide.md) | Operational signals separated from durable evidence; unknown is not healthy |
| [013](cloud-cost-capacity-engineering-decision-guide.md) | P13 exclusive cost buckets and scenario-specific capacity gates |

Evidence language: V-DOC = inspected handbook; V-REF = limited official documentation check; P = proposed design/calculation; U = unknown; E = actually executed with attributable results; A = independently approved. No E or A is asserted for Azure, pipeline or financial tests here. Local static checks are reported separately. No knowledge assessment.

### 1.2 CI, delivery and deployment

Continuous integration merges small changes frequently and validates them on isolated builders. Continuous delivery produces a reproducible, promotable release with a controlled decision to deploy. Continuous deployment automatically promotes qualifying changes; it is inappropriate to interpret this as permission to bypass independently controlled high-risk financial changes. Infrastructure is declarative where possible, but creation, replacement, migration and retirement still produce real side effects. A successful API response is not a successful business release.

Desired state is reviewed configuration; observed state is what provider APIs and runtime probes actually show. A plan is a prediction under specific inputs. A release is a specific immutable artifact plus environment parameters, policy version and approval. Evidence is a record of what happened, including failure and unknown outcomes. Treat these as separate records. Reconciliation should be explicit about ownership, not an unconditional attempt to undo any change.

```mermaid
flowchart LR
 S[Reviewed source] --> B[Build and validate]
 B --> P[Preview target]
 P --> A[Independent approval]
 A --> D[Scoped deployment]
 D --> V[Runtime verification]
 V --> R[Independent reconciliation]
 R --> E[Protected evidence]
 V -->|failure| I[Stop and investigate]
 I --> P
 E --> F[Drift and cost review]
 F --> S
```

### 1.3 Source control and release unit

Prefer trunk-based development with short-lived branches, small changes and feature flags where safe. Long-lived environment branches create divergent infrastructure and obscure whether a production artifact was exercised in test. Release branches are acceptable for explicitly maintained versions; merge fixes back, retain provenance, and never let a hotfix disappear from desired state. Protect trunk and deployment branches with required checks, independent reviews, signed commits where required, restricted force pushes and deletion, and branch protection/rulesets administered separately. CODEOWNERS routes reviews but is not itself an enforcement control: configure required code-owner review and prevent unapproved bypass. Protect workflow files, policy definitions, identity grants, SQL migrations, dependency locks and approval validators as security-critical paths.

The release unit is an immutable manifest: commit SHA, source tree digest, compiled ARM template SHA-256, resolved module versions, toolchain image digest, nonsecret parameter artifact digest, policy bundle digest, target scope and subscription/tenant, workload image digest, schema compatibility interval, plan digest or what-if evidence digest, change ticket, approval expiry, recovery protocol, and evidence schema version. Secrets are referenced via separately approved Key Vault mechanisms, not placed in artifacts. Environment-specific configuration is promoted under its own review; rebuilding a container for prod breaks build-once provenance. A hash establishes integrity relative to a trusted expected hash, not provenance or authorization; sign the manifest and bind independent approval to it.

### 1.4 Change classification and ownership

| Class | Example | Required decision |
|---|---|---|
| Standard | Preapproved bounded nonprod tag adjustment | Exact runbook and scope, traceable execution; no broad exemption |
| Normal low | Add metric alert to a known workspace | Code owner review, preview, owner validation |
| Normal high | Firewall route, SQL tier, Kubernetes upgrade, production migration | Independent security/platform/business assessment as applicable, rehearsed recovery, cost and capacity gates |
| Critical | Privileged role grant, destructive data operation, writer promotion, weakening audit | Separate grant/recovery authority and independent approval; fail closed |
| Emergency | Restore availability or contain compromised identity | Incident commander authorizes bounded action; independent approval where required; time-limited access; retrospective reconciliation |

Change advisory processes should focus on risk, dependencies and accountability, not a ritual meeting for every commit. Release calendars prevent conflicting changes to shared hubs, SQL, identity, broker or evidence. Maintenance windows constrain scheduling; they do not grant permissions or guarantee completion. Freeze periods have scoped emergency exception procedures. Maker/checker means distinct actors with current entitlement, not merely two log entries or a pipeline environment named 'approval'. A change maker cannot approve their own critical change or alter the approval service.

## 02 — Architecture and internal mechanisms

### 2.1 Delivery trust boundaries

```mermaid
flowchart TB
 subgraph Untrusted
 PR[Pull request / fork]
 end
 subgraph Build[Trusted build domain]
 CI[Read-only validation runner]
 ART[Signed release manifest]
 end
 subgraph Gov[Independent governance]
 AP[Approval authority]
 LOCK[Target lease and change registry]
 AUD[Evidence custodian]
 end
 subgraph Deploy[Private deployment domain]
 FED[Entra federation]
 RUN[Ephemeral scoped runner]
 ARM[ARM or Terraform provider]
 end
 subgraph Target[Isolated environment]
 APP[ACA / conditional AKS]
 DATA[SQL / Redis / Bus]
 end
 PR --> CI --> ART --> AP --> LOCK --> RUN
 FED --> RUN --> ARM --> APP
 ARM --> DATA
 APP --> AUD
 DATA --> AUD
 LOCK --> AUD
```

Untrusted PR validation has no Azure write credentials, no production runner, no secrets and no access to private evidence. Do not execute PR-controlled code under `pull_request_target` with privileged credentials; do not download and execute untrusted artifacts in privileged workflows. Use approved ephemeral runners in private subnets for private SQL, ACR, AKS and state access. Runner outbound access remains restricted to required GitHub/ADO/Entra/ARM and service endpoints; private ingress is not required for every agent. Destroy runner after job, disable shared persistent workspaces, isolate build and deployment pools, patch base images, restrict artifact access. Separate subscriptions and identity scopes for dev/test/UAT, staging, prod, DR; no automatic prod-to-nonprod network transit.

### 2.2 ARM and Bicep

ARM authenticates caller, authorizes deployment and resource operations, evaluates template parameters and expressions, resolves dependencies and dispatches resource provider requests. Providers may perform asynchronous long-running operations and return retry guidance. Independent graph vertices can be deployed concurrently; implicit dependencies arise from symbolic references, explicit dependsOn is for real dependencies not arbitrary ordering. Completion means provider operations returned success; actual DNS propagation, identity grants, data-plane reachability and financial behavior require follow-up. ARM is not a cross-resource ACID transaction. Failure may leave resources created or partially configured.

Bicep compiles to ARM JSON. Pin CLI version and module versions; use `bicep build`, linter configuration, template validation and `what-if`. Compile once in trusted build, record hashes and never silently restore modules at deploy time. Azure Verified Modules are reviewed starting points, not blanket compliance. Pin exact version and inspect transitive resources, default public access, role assignments, diagnostics and destructive update behavior. Private Bicep registry uses OCI artifacts in ACR; control publisher and pull identities, version immutability and access. Template Specs are ARM template resources with versioned content and RBAC; record exact version and independently hash retrieved content. Do not allow mutable `latest` dependencies.

| Scope | Typical delivery root | Approval and identity |
|---|---|---|
| Management group | Policy initiative, hierarchy | Central governance principal, restricted grants |
| Subscription | Resource groups, subscription policy | Subscription-scoped platform principal |
| Resource group | Workload/data components | Specific workload deployer, no unrestricted grants |
| Tenant | Selected directory-wide ARM resources | Exceptional central authority; not general app pipeline |

Register resource providers through platform bootstrap, verify supported API versions, region/SKU/quota, resource name uniqueness, dependencies and private DNS. Deployment names include change ID and run ID; capture ARM deployment correlation ID and operations. Never log secure outputs or parameter contents. Retry only known transient outcomes with bounded exponential jitter and provider Retry-After; inspect operation status before resubmission after an ambiguous timeout. Use target-scope lock and resource ownership registry; ARM deployment names are not global locks.

```mermaid
sequenceDiagram
 participant C as Trusted CI
 participant P as ARM preview
 participant A as Approval service
 participant L as Target lock
 participant D as ARM deployment
 participant V as Independent verifier
 C->>P: Compiled JSON and target parameters
 P-->>C: What-if and diagnostics
 C->>A: Bind hashes and risk assessment
 A-->>C: Approval with expiry
 C->>L: Acquire scoped lease
 C->>P: Repeat preview under lock
 alt Changed or unknown impact
 C->>A: Stop and re-review
 else Equivalent reviewed impact
 C->>D: Deploy same JSON and parameters
 D-->>C: Operations and correlation ID
 C->>V: Verify target and business gates
 end
 C->>L: Release after terminal state or quarantine
```

V-REF: [ARM what-if guidance](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/validation-deployment-gates) explicitly distinguishes preview from an executable saved plan. What-if can return noise, incomplete analysis, unsupported resource behavior or unresolved values. Review all create/modify/delete/ignore/unknown effects and diagnostics; treat unsupported analysis as U, not no change. Some what-if permissions overlap deploy permissions; do not market a preview principal as read-only without checking actual actions and denied write tests. A preview job with write-capable credentials must be governed as such. Normalize only explicitly documented benign nondeterminism; keep raw protected outputs. Fresh preview is necessary but not sufficient: external actors and provider races can change target after preview. Lock coordination plus policy and postconditions mitigate this; no atomic preview/apply guarantee.

Incremental ARM deployment normally does not delete omitted resources; properties supplied by a redeployed template can still be reset or changed. Do not use complete mode as a general cleanup method. Deployment stacks track managed resources and allow configured detach/delete behavior and deny settings. Review `actionOnUnmanage`, resource ownership transfer, child scope, locks, role assignments and delete semantics before using a stack. Documentation currently conflicts: [stack preview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks-what-if) describes support, while [known issues](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks-known-issues) still lists it as unsupported. Verify CLI/API and scope in disposable lab; default to explicit retirement rather than relying on unverified preview support.

### 2.3 Terraform execution and state

Terraform loads configuration, provider schemas, state and observed resources, constructs dependency graph and computes changes. `fmt -check` is style, `validate` is internal configuration consistency, `plan` predicts changes. Plan -out persists an execution plan; applying that exact file is different from running apply with no plan (which creates a new plan). Provider lock file pins selected provider checksums; module version pinning is separate. Use `init -lockfile=readonly` in CI, versioned modules, verified provider downloads, pinned Terraform binary and dedicated working directory. Saved plans and `show -json` may include cleartext sensitive values (V-REF [plan](https://developer.hashicorp.com/terraform/cli/commands/plan)); store encrypted with tight ACL, short retention, do not attach raw JSON to general PR comments. No credentials embedded in backend config.

```mermaid
flowchart LR
 C[Reviewed HCL and locks] --> P[Terraform plan]
 S[(Private Azure Blob state)] <-->|Lease and refresh| P
 P --> F[Encrypted saved plan]
 F --> A[Independent approval]
 A --> X[Exact plan apply]
 X <-->|State lock and update| S
 X --> R[Provider resource operations]
 R --> V[Postconditions and inventory]
 V --> E[Evidence]
```

AzureRM backend uses storage data-plane authentication and native locking (V-REF [backend](https://developer.hashicorp.com/terraform/language/backend/azurerm)). Separate state per environment and ownership root; state access itself is privileged. Private endpoint/DNS, Entra auth, scoped Blob Data Contributor where appropriate, encryption, soft delete/versioning and restricted backups; verify backend recovery. A backend lease protects one state object, not all cloud resources or pipelines. Never use `-lock=false` as routine. A saved plan can become stale; Terraform detects some state changes but cannot guarantee all out-of-band changes are reflected. Enforce short approval TTL, target lease, inventory checks and no intervening mutation; replan/reapprove when stale or uncertain. No auto-approve for high-risk destructive changes. Applying a saved plan performs the plan without interactive approval, so the external approval boundary is essential.

| Operation | Correct usage | Failure risk |
|---|---|---|
| refresh-only plan | Review observed changes before recording them in state | Does not reconcile desired infrastructure by itself |
| import block | Adopt identified resource after ownership and configuration review | Incorrect address or dual ownership |
| moved block | Preserve address relationship when refactoring | Unexpected replacement if mapping incomplete |
| prevent_destroy | Guard configuration against some destructive plans | Removing config can remove guard; not a legal hold |
| state migration | Freeze writes, backup/version, verify lineage and serial, reinitialize | Two active backends or secrets exposure |
| failed apply | Inspect provider operations, state and real inventory, replan | Blind retry or state rollback may duplicate effects |
| force-unlock | Only after proving no active owner, documented incident approval | Concurrent writes and corruption |
| destroy plan | Explicit isolated retirement approval with dependency inventory | Irreversible data/evidence deletion |

Never restore an old state file merely to 'rollback' actual resources. State describes mappings; changing it cannot reverse provider effects. Use documented state recovery with independent backup verification and actual inventory. Do not migrate Bicep-owned resources into Terraform while Bicep still owns them. Handoff includes freeze, source removal/detach without deletion, inventory, import, no-op plan, ownership registry update and fresh approvals.

### 2.4 Federation, GitHub Actions and Azure DevOps

```mermaid
sequenceDiagram
 participant J as Approved job
 participant O as CI OIDC issuer
 participant E as Microsoft Entra
 participant A as ARM
 J->>O: Request short-lived assertion
 O-->>J: Signed issuer subject audience claims
 J->>E: Exchange assertion for Azure access token
 E->>E: Match federated identity credential
 E-->>J: Scoped token
 J->>A: Authorized operation
 A-->>J: Result or denial
```

Federation removes stored long-lived client secrets, not privilege. Bind issuer, subject and audience to exact repo/environment or ADO service connection. For GitHub environment jobs the default subject includes environment, not branch; protect the environment's deployment branches and required reviewers, prevent self-review where supported, restrict bypass and verify feature licensing. GitHub job `id-token: write` allows requesting an OIDC token, not writing Azure resources. Set `contents: read` and minimum permissions; grant id-token only to trusted jobs. Pin all actions by reviewed full commit SHA; reusable workflows `workflow_call` accept typed inputs and explicitly scoped secrets, composite actions package steps not independent security boundaries. Central templates must be pinned and protected, not allow arbitrary shell input. `concurrency` serializes matching groups within its supported scope; not a durable FIFO or cross-repo global lock. ADO stages/jobs/tasks use federated ARM service connections scoped to resource group/subscription as required; do not grant all pipelines access. Environment checks, branch control, required template, business hours and exclusive lock are administered by resource owners outside YAML (V-REF). Choose sequential lock behavior where every approved change must be processed; revalidate when lock acquired. Both platforms require independent target-level coordination for human and cross-tool changes.

### 2.5 Policy and supply-chain enforcement

Azure Policy evaluates Azure resources according to definitions and initiatives. Audit reports noncompliance; deny blocks matching requests; deployIfNotExists/modify may require remediation identities and existing-resource remediation. Policy is not a substitute for Azure RBAC or application auth. Use audit then pilot then deny; exemptions scoped, justified, approved, expiring, monitored and excluded from claims of passed controls. OPA/Rego evaluates normalized artifacts; Checkov and Trivy provide static configuration findings, not exhaustive proofs. Scan source, compiled ARM, Terraform plan-derived normalized impact, rendered Helm/Kustomize, dependencies, secrets and container artifacts. Pin tools and policy bundle; store scan database/version and exceptions. A clean scan is not proof of exploit absence. Use SBOM (SPDX/CycloneDX), provenance and digest signing via approved Cosign/Notation trust roots; verify signer identity/issuer, digest, builder and freshness before deployment. Signature presence does not demonstrate verification or enforce runtime admission. Do not depend on preview AKS Image Integrity as approved production enforcement (recheck support). Separate signing authority, builder and release approver; protect trusted builders and artifact manifests.

### 2.6 Progressive delivery and schema compatibility

```mermaid
flowchart LR
 A[Sandbox] --> B[Dev/test]
 B --> C[UAT synthetic]
 C --> D[Staging prod-grade]
 D --> E[Primary region small ring]
 E --> F[Primary expansion]
 F --> G[Standby compatible update]
 E -->|gate fails| H[Stop / compatible rollback]
 H --> I[Investigate / roll forward]
```

Choose order according to dependency and recovery compatibility: standby first can be safer for a compatible stateless change if it preserves ready recovery; do not update both failure domains simultaneously. ACA multiple revisions allow controlled traffic weights and labels; single revision mode is not a canary mechanism. App Service slots allow warm-up and swap, but slot-specific settings, identity and private networking require explicit tests. AKS Deployment rolling update controls Pod surge/unavailable; separate node upgrade surge, PDB and topology constraints. GitOps Flux or Argo CD owns application manifests; pipeline promotes signed digest via reviewed Git update, not concurrent kubectl mutations to managed fields. Helm renders templates, Kustomize overlays environment differences; validate rendered objects and admission before apply. Rollback restores compatible application revision, not committed SQL effects, consumed messages, deleted resources or regional authority. Forward-fix or rebuild where rollback unsafe.

```mermaid
sequenceDiagram
 participant M as Migration authority
 participant S as SQL
 participant O as Old application
 participant N as New application
 M->>S: Expand compatible schema
 O->>S: Existing reads/writes
 N->>S: Compatible reads/writes
 M->>S: Bounded checkpointed backfill
 M->>S: Validate data and reconcile
 Note over O,N: Rollback window remains open
 M->>S: Contract only after old versions retired and separate approval
```

EF Core migrations generate reviewed SQL scripts or migration bundles; do not run automatic migration from application startup with runtime identity. SQL migration principal scoped to approved objects and window. Use canonical SQL Server 2022 compatibility 160 fixture, verify SQL MI differences. Expand with additive nullable fields or new tables, dual-compatible code, idempotent bounded backfill with progress table, short transactions, log space/throughput and lock monitoring. Avoid naive whole-table UPDATE in production. Backfill progress must survive restarts; validate old/new behavior, counts, constraints and independent financial reconciliation. Contract destructive columns only when no active/rollback reader needs them, after recovery drill, evidence retention and independent approval. A schema migration can be irreversible; backup restoration may lose subsequent committed transactions and must never create a second writer. Keep tenant authorization, maker/checker, durable idempotency and outbox/inbox inside transaction boundary. A DDL lock or deployment lease is not regional writer fencing.

## 03 — Capability comparison matrices

| Capability | Bicep/ARM | Terraform | Decision |
|---|---|---|---|
| Target model | Azure-native ARM | Provider-based graph | Bicep default |
| State | Provider observed resources/deployment history; stacks tracking | Explicit state mapping | Separate ownership |
| Preview | What-if, incomplete possible | Saved plan under state assumptions | Different approval contracts |
| Apply | Compiled template + parameters | Exact saved plan | Immutable reviewed inputs |
| Drift | What-if, ARG, policy, probes | Refresh/plan plus inventory | Never rely on one signal |
| Deletion | Explicit retirement/stacks | Planned destroy/replacement | Separate critical gate |
| Secrets | Secure parameters/references; outputs still risky | State/plan may contain values | Protected artifacts |
| Refactor | Symbolic/module changes can alter resource IDs | moved/import blocks | Review identity changes |
| Multi-cloud | Azure-focused | Multiple providers | No dual ownership |

| Capability | GitHub Actions | Azure DevOps Pipelines |
|---|---|---|
| Reuse | Reusable workflows/composite actions | YAML templates/extends |
| Federation | OIDC repo/environment claims | WIF service connection |
| Approval | Protected environments and rules | Resource-owner checks outside YAML |
| Concurrency | Group cancellation/serialization semantics | Exclusive lock checks, lockBehavior |
| Agents | Hosted or isolated ephemeral self-hosted | Hosted or private agent pools |
| Artifact | Workflow artifacts/attestations | Pipeline artifacts, external signatures |
| Policy | Rulesets, code owners, external gates | Branch policies, required templates, checks |
| Governance risk | Workflow injection, environment bypass | Service connection sharing, check bypass |
| Preference | Primary established platform | Alternative for enterprise ADO governance |

| Change | Mandatory tests | Approval authority |
|---|---|---|
| Network/Private DNS | DNS, TLS, allowed and denied path, route symmetry | Network/security owners |
| Runtime scale | CPU/memory, zone-loss, SQL pools, cost and SLO | Workload/data/FinOps |
| SQL schema | Old/new compatibility, locking, log headroom, ledger invariants | DBA/business/security |
| RBAC grant | Effective access, escalation paths, negative operations | Independent grant principal |
| DR writer | Former writer exclusion, epoch, acknowledged outcome comparison | Incident/business recovery authority |
| Evidence lifecycle | WORM, retention, completeness, privacy/legal hold | Independent custodian/legal |
| Retirement | Dependency inventory, backup/export, residual billing | Resource owner plus risk |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 Q[Change submitted] --> X{One accountable owner and scope?}
 X -->|No| S[Stop and resolve ownership]
 X -->|Yes| H{Destructive privileged financial or assurance impact?}
 H -->|Yes| C[Critical review and recovery rehearsal]
 H -->|No| N[Classify normal or standard]
 C --> P[Build immutable release]
 N --> P
 P --> V{Preview complete and evidence fresh?}
 V -->|No| S
 V -->|Yes| A{Independent approval and gates?}
 A -->|No| S
 A -->|Yes| D[Lock and deploy]
 D --> T{Runtime and reconciliation pass?}
 T -->|Yes| E[Record acceptance]
 T -->|No| F[Freeze and recover]
```

Decision order: mandatory safety > scope ownership > compatibility > recovery > capacity > cost > delivery convenience. Any unknown mandatory gate blocks promotion. Do not use aggregate risk score to override a missing financial invariant. For a failed release, first distinguish an unknown provider outcome from confirmed failure; query deployment operations and actual resources. For compatible stateless regression, roll back to prior verified digest if schema permits. For irreversible data/schema changes, stop admission and use reviewed roll-forward or quarantined recovery. For unsafe identity or routing change, contain first, then reconcile desired state. Never switch financial region solely because health probe fails.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository contract and sandbox safety

```text
infra/platform/{management-group,subscription,hub,policy}/
infra/workload/{network,identity,compute,data,monitoring}/
infra/modules/{tags,diagnostics,private-endpoint,grant}/
infra/parameters/{dev,test,uat,stage,prod,dr}/
terraform-lab/{main.tf,versions.tf,.terraform.lock.hcl,backend.hcl}/
apps/{payment-api,relay,settlement,reconciliation}/
db/{expand,backfill,contract,verification}/
policy/{rego,tests,exceptions}/
.github/workflows/{validate,release,deploy-reusable}.yml
pipelines/{azure-pipelines,templates}/
release/{manifest,approval-contract,capacity-contract}/
evidence/{schema,validator,runbooks}/
```

This is a blueprint, not an existing complete repository. Commands are proposed and unexecuted unless explicitly labeled. Use a pre-vended disposable sandbox resource group, test tenant/subscription, synthetic data, cost budget and expiry tag. Confirm context (`az account show`, `kubectl config current-context`, Terraform backend key); no production credentials on local machine. Record exact tool versions and checksums before run. A denied request must be evaluated at the intended control boundary, not considered passed because DNS failed or credentials were missing. Retain redacted artifacts under independent custody. Cleanup only explicitly inventoried sandbox resources; never delete shared backend, legal hold or protected evidence.

### 5.2 Minimal Bicep module: private-first evidence staging account

This is a bounded provisioning example for nonproduction, not the entire production platform. A network owner supplies private endpoints and approved DNS separately; without them data-plane access is intentionally unavailable. Evidence staging is not independent immutable custody. Use a separate custodian account with approved retention/legal hold design.

```bicep
// modules/staging-storage.bicep
param name string
param location string = resourceGroup().location
param tags object
resource account 'Microsoft.Storage/storageAccounts@2023-05-01' = {
  name: name
  location: location
  tags: tags
  sku: { name: 'Standard_LRS' }
  kind: 'StorageV2'
  properties: {
    allowBlobPublicAccess: false
    allowSharedKeyAccess: false
    publicNetworkAccess: 'Disabled'
    supportsHttpsTrafficOnly: true
    minimumTlsVersion: 'TLS1_2'
    networkAcls: { defaultAction: 'Deny', bypass: 'None' }
  }
}
output accountId string = account.id
```

```bicep
// main.bicep
param name string
param owner string
param changeId string
param expiresOn string
module staging './modules/staging-storage.bicep' = {
  name: 'staging'
  params: {
    name: name
    tags: { environment: 'sandbox', owner: owner, changeId: changeId, expiresOn: expiresOn }
  }
}
```

```bash
# Authorized sandbox only; variables supplied by trusted release controller.
set -euo pipefail
: "${LAB_RG:?}" "${LAB_SUB:?}" "${CHANGE_ID:?}"
test "$(az account show --query id -o tsv)" = "$LAB_SUB"
case "$LAB_RG" in rg-bank-bicep-lab-*) ;; *) exit 2;; esac
az bicep build --file main.bicep --outfile main.json
sha256sum main.json params.json > release.sha256
az deployment group validate -g "$LAB_RG" -f main.json -p @params.json --only-show-errors
az deployment group what-if -g "$LAB_RG" -f main.json -p @params.json --no-pretty-print > preview.json
# STOP: independent review, signed approval, protected target lease, fresh preview.
# Separate trusted release stage verifies authorization, hashes and normalized impact.
sha256sum -c release.sha256
az deployment group create -g "$LAB_RG" -n "$CHANGE_ID" -f main.json -p @params.json --mode Incremental --only-show-errors
az deployment operation group list -g "$LAB_RG" -n "$CHANGE_ID" -o json > operations.json
```

This shell is a sequence of excerpts: the STOP boundary must be implemented as separate jobs, not left as a comment in a runnable deployment script. Actual identity authorization and lease service are prerequisites. Keep raw deployment output private and sanitize before attaching evidence. Test unsupported what-if and changed parameter hashes, scope mismatch, public network denial, unauthorized role assignment and unexpected delete. Deploy only if reviewed intent is still equivalent. For the platform, use separate roots for management groups, subscriptions, environment hubs, private DNS, app resources, data, monitoring, role grants and protected evidence. Deployment stack detach/delete is a separate retirement lab.

### 5.3 Independently owned Terraform laboratory

```hcl
terraform {
  required_version = "~> 1.10.0" # illustrative compatibility pin; approve exact binary separately
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
  backend "azurerm" {}
}
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
variable "subscription_id" { type = string }
variable "lab_rg" { type = string }
variable "location" { type = string }
resource "azurerm_virtual_network" "lab" {
  name = "vnet-bank-tf-lab"
  resource_group_name = var.lab_rg
  location = var.location
  address_space = ["10.71.0.0/16"]
  tags = { environment = "sandbox", ownership = "terraform-lab" }
}
```

Supply `ARM_SUBSCRIPTION_ID` matching the verified `subscription_id`; exact provider selected in committed `.terraform.lock.hcl`. Backend config contains nonsecret account/container/key identifiers, `use_azuread_auth = true` and appropriate OIDC settings; token via environment or platform federation, not HCL. Private state account pre-vended separately. Scope guard: `rg-bank-tf-lab-*`; no Bicep-owned resources or peering. No state files or plan in Git.

```bash
terraform fmt -check -recursive
terraform init -lockfile=readonly -backend-config=backend.hcl
terraform validate
# Use explicit exit-code handling: 0 no changes, 2 changes, 1 failure.
set +e
terraform plan -detailed-exitcode -lock-timeout=60s -out=review.tfplan -var-file=lab.tfvars
rc=$?
set -e
case "$rc" in 0|2) ;; *) exit "$rc";; esac
sha256sum review.tfplan > plan.sha256
# Protected workspace: JSON can contain secrets.
terraform show -json review.tfplan > private-plan.json
# Independent approver binds hash, state/target, expiry and risk to release.
# In separate protected job with lease and freshness verification:
sha256sum -c plan.sha256
terraform apply -lock-timeout=60s review.tfplan
```

Do not replan after approval and then apply the new file without reapproval. Use short TTL and external target lock; if resource changes externally, discard and replan. Exercise moved/import blocks with a separate VNet fixture, refresh-only plan, state backup restore into quarantine, stale-plan rejection and controlled destroy plan. `terraform plan -destroy -out=retire.tfplan` requires explicit new approval and data/evidence dependency check. Backend remains. A state lease is not the release lock.

### 5.4 CI workflows (illustrative integration contracts)

GitHub reusable deployment job below deliberately uses placeholder full SHAs that must be replaced with verified commits; no ready-to-run claim. Environment protection configured independently. Trusted scripts must verify signed manifest, target lock, approval TTL and artifact hashes, fail closed on unavailable gate service; these are interface contracts, not implemented by the example. Preview write-capable job must use appropriate protected environment even if named preview.

```yaml
name: validate
on: [pull_request]
permissions:
  contents: read
jobs:
  static:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@REPLACE_WITH_REVIEWED_40_HEX_SHA
      - run: ./ci/static-validate.sh
```

```yaml
name: deploy-reusable
on:
  workflow_call:
    inputs:
      release_id:
        required: true
        type: string
permissions: {}
jobs:
  deploy:
    environment: sandbox-bicep
    runs-on: [self-hosted, linux, private-sandbox-deploy]
    permissions:
      contents: read
      id-token: write
    concurrency:
      group: bank-sandbox-bicep
      cancel-in-progress: false
    steps:
      - uses: actions/checkout@REPLACE_WITH_REVIEWED_40_HEX_SHA
      - uses: azure/login@REPLACE_WITH_REVIEWED_40_HEX_SHA
        with:
          client-id: ${{ vars.AZURE_CLIENT_ID }}
          tenant-id: ${{ vars.AZURE_TENANT_ID }}
          subscription-id: ${{ vars.AZURE_SUBSCRIPTION_ID }}
      - name: Verify and deploy reviewed release
        env:
          RELEASE_ID: ${{ inputs.release_id }}
        run: ./ci/verify-lock-deploy.sh
```

Caller uses `uses: org/trusted/.github/workflows/deploy-reusable.yml@<verified SHA>` with immutable release ID, only from protected branch. Do not use interpolated untrusted text directly in shell; validate identifier syntax and fetch from allowlisted artifact service. Environment variables are not proof of identity; test token subject/audience and denied target scopes. Concurrency only covers jobs matching group; external lease service owns target and checks all writers including humans and ADO. Lease loss during ARM long-running operation means quarantine, not immediately starting another deployment. Approval service is separately governed; job cannot mint its own approval. `CODEOWNERS` example: `/infra/ @platform-reviewers`, `/.github/workflows/ @delivery-security`, `/db/ @database-reviewers`, `/policy/ @security-policy`; verify team existence and enforcement.

ADO alternative uses a private ephemeral pool, exact approved service connection, external environment checks and artifact verification. YAML cannot grant itself approval. Configure required template, branch control, approval and exclusive lock externally. Do not run both delivery systems for same target.

```yaml
trigger: none
lockBehavior: sequential
stages:
  - stage: Deploy
    jobs:
      - deployment: Sandbox
        environment: bank-sandbox-bicep
        pool:
          name: private-sandbox-ephemeral
        strategy:
          runOnce:
            deploy:
              steps:
                - checkout: self
                - task: AzureCLI@2
                  inputs:
                    azureSubscription: bank-sandbox-wif
                    scriptType: bash
                    scriptLocation: scriptPath
                    scriptPath: ci/verify-lock-deploy.sh
```

ADO task version is major-version reference, not equivalent to SHA pinning; govern task publisher, version availability, agent image and required templates. Download exact pipeline artifact by trusted run ID and validate manifest; no arbitrary artifact from untrusted PR. Use workload identity federation rather than secret service principal; Key Vault only for unavoidable runtime secrets, not pipeline passwords. Restrict secure variable access and avoid echo. Separate grant pipeline and remediation identities. Independent recovery authority cannot be invoked by normal CI.

### 5.5 Policy-as-code and artifact evidence

```rego
package bank.release
import rego.v1

default allow := false
allow if {
  input.environment == "sandbox"
  input.scope_verified == true
  input.approval_verified == true
  input.preview_complete == true
  input.unknown_changes == 0
  count(input.destructive_changes) == 0
  input.public_access_enabled == false
  input.financial_writer_activation == false
  input.privileged_grant == false
  input.capacity_gate == "pass"
}
```

This Rego policy consumes normalized trusted facts, not raw self-reported job booleans. Validate input schema and derive evidence from authenticated services; fail closed on unknown/missing fields. Separate critical change policy routes destructive or privileged actions to a separate authority, never simply flips flags. Test allow fixture and denied missing field, wrong scope, unapproved changes, public access, grants, writer activation. Use `opa test policy/`, `checkov -d infra/`, `trivy config infra/` in pinned tool images; verify versions and rule coverage (Bicep support may differ; scan compiled ARM as needed). Archive findings and scanner version; redact secrets. For images: `cosign verify --certificate-identity <approved identity> --certificate-oidc-issuer <approved issuer> registry/repo@sha256:<digest>` or approved Notation trust policy. Verify SBOM/provenance attestations against exact digest; do not accept arbitrary signer. Sign release manifest using approved separate key; require trusted signature and independent approval binding. Raw Terraform plan JSON must not leave restricted workspace.

```json
{
  "schema": 1,
  "release_id": "LAB-014-001",
  "environment": "sandbox",
  "target_scope": "PRE_VENDED_LAB_RESOURCE_ID",
  "artifact_sha256": "REPLACE_WITH_ACTUAL_HASH",
  "preview_sha256": "REPLACE_WITH_ACTUAL_HASH",
  "policy_sha256": "REPLACE_WITH_ACTUAL_HASH",
  "approval_id": null,
  "approved_until_utc": null,
  "runtime_result": "NOT_EXECUTED",
  "financial_result": "NOT_EXECUTED",
  "custody_receipt": null
}
```

### 5.6 Database migration fixture

```sql
-- Illustrative synthetic table only; run with approved migration identity.
-- Precondition: dbo.PaymentInstruction fixture exists and compatibility is verified.
SET XACT_ABORT ON;
BEGIN TRANSACTION;
IF COL_LENGTH('dbo.PaymentInstruction','ProcessingNoteVersion') IS NULL
    ALTER TABLE dbo.PaymentInstruction ADD ProcessingNoteVersion int NULL;
COMMIT;
-- Backfill in small independently committed batches; repeat until no rows remain.
-- In actual schema use deterministic keyset and durable checkpoint; no financial fields changed.
UPDATE TOP (500) dbo.PaymentInstruction
SET ProcessingNoteVersion = 1
WHERE ProcessingNoteVersion IS NULL;
```

Test old API ignoring new nullable column, new API handling null, interrupted backfill restart, lock waits/log generation, migration identity allowed DDL and runtime identity denied DDL. Check column type if already exists; existence alone does not prove compatible migration. No ledger amount mutation. Use `dotnet ef migrations script --idempotent` or reviewed migration bundle with exact SDK/package lock; compare script to expected DDL. EF Core retry execution strategy must handle ambiguous commits via durable idempotency and verification, not replay side effects blindly. SQL MI restore target isolated; old writer remains fenced before promotion. Schema contraction separately approved after rollback window and reconciliation. Testcontainers SQL Server fixture validates selected engine behavior, not MI service compatibility. Use xUnit separate tests for same idempotency key/hash returns same outcome, different hash conflict, tenant denial, maker/checker race, direct DML denial, outbox/inbox duplicates and stale epoch denial. Independent reconciler reads committed ledger and external receipts, not HTTP success alone.

### 5.7 C# change marker and query contracts

```csharp
// .NET 10 teaching excerpt; use OpenTelemetry SDK/exporter and approved resource attributes.
using System.Diagnostics;
using System.Diagnostics.Metrics;
static class ReleaseSignals
{
    public static readonly ActivitySource Activity = new("Bank.Release");
    public static readonly Meter Meter = new("Bank.Release");
    public static readonly Counter<long> Accepted = Meter.CreateCounter<long>("bank.release.accepted");
    public static void Record(string environment, string ring)
    {
        // Environment and ring must come from finite allowlists.
        Accepted.Add(1, new KeyValuePair<string,object?>("environment", environment),
                         new KeyValuePair<string,object?>("ring", ring));
    }
}
```

Emit change ID, manifest hash and operation correlation in restricted structured events, not high-cardinality metric labels. Never put account/customer IDs, token, connection strings or payment payload into traces. Use deterministic ManagedIdentityCredential for ACA and WorkloadIdentityCredential for AKS, scoped SqlClient Entra authentication, long-lived StackExchange.Redis with token renewal, ServiceBusClient and BlobServiceClient with target grants. Verify separate migration/runtime/outbox/reconciliation identities. OpenTelemetry spans link HTTP → SQL → outbox → Service Bus consumer; financial evidence is separate and unsampled. Azure Monitor, Log Analytics and Application Insights resource schemas must be confirmed; the following uses custom teaching tables, not guaranteed built-ins.

```kusto
let changes = BankChange_CL
| where TimeGenerated > ago(7d)
| project ChangeId, ScopeId, ChangeTime=TimeGenerated, ReleaseDigest;
BankServiceInterval_CL
| where TimeGenerated > ago(7d)
| join kind=inner changes on ScopeId
| where TimeGenerated between (ChangeTime-30m .. ChangeTime+60m)
| extend OffsetMinutes=datetime_diff('minute',TimeGenerated,ChangeTime)
| summarize Eligible=sum(Eligible), Failed=sum(Failed), PoolWaitMs=max(PoolWaitMs) by ChangeId, bin(OffsetMinutes,5)
```

Time correlation is not causation. Compare control ring, workload mix, deployment revision and infrastructure signals. Aggregate histogram buckets, not averages of p95. Example normalized Prometheus names require instrumentation mapping:

```promql
sum(rate(bank_http_eligible_total[5m])) by (environment, ring)
sum(rate(bank_http_failed_total[5m])) / sum(rate(bank_http_eligible_total[5m]))
histogram_quantile(0.95, sum by (le, ring) (rate(bank_http_duration_seconds_bucket[5m])))
max(bank_outbox_oldest_age_seconds) by (environment)
```

Use independent health probes and missing-signal alarms; zero eligible traffic is unknown, not 100% success. BenchmarkDotNet for isolated pure CPU operation; k6 open-arrival load for synthetic API with idempotency keys and authorized test users; xUnit/Testcontainers for transaction and integration contracts. Separate fixture load from production. Evidence includes offered, accepted, committed, independently reconciled counts, p95/p99, downstream wait, release hash and failure injections. No claim these snippets compile or run.

### 5.8 Integrated release protocol

1. Establish authorized sandbox, synthetic tenant, approved budget, baseline inventory and independent evidence location; pin tool versions and identities.
2. Open PR for private staging storage or harmless tag change. Verify branch policy, CODEOWNERS, independent review, tests and denial of untrusted privileged runner access.
3. Compile Bicep or create Terraform plan in separately owned lab. Scan, normalize impact, validate target and cost/capacity envelope. Capture protected raw results and signed release manifest.
4. Obtain independent approval tied to exact artifact, target, scope and expiry. Acquire target lease; repeat Bicep preview or validate Terraform plan freshness. Changed impact returns to review.
5. Deploy with federated sandbox principal, record provider operations, poll terminal state. Verify resource properties, private DNS/TLS, authorized data action and explicit denied public/privileged/cross-environment action.
6. Deploy compatible synthetic application change in controlled ring. Record release marker, offered and reconciled outcomes. Inject bounded failure (e.g. invalid readiness fixture), halt expansion, restore compatible digest or roll forward under new approval.
7. Introduce approved harmless manual tag drift; detect it, classify as authorized emergency or unauthorized, review correction. Never auto-remediate financial writer or destructive changes.
8. Validate post-change capacity, cost forecast and independent reconciliation, preserve evidence with hashes, signature, approver and custody receipt. Only close change after independently verified gates. Cleanup separately approved inventory and reconcile actual spend if available.

### 5.9 Laboratory catalog

All entries below are P / NOT_EXECUTED. Common prerequisites: approved isolated scope, versioned synthetic fixtures, separate test and deployment identities, evidence store, expiry and budget. For each lab record run ID, UTC timestamps, exact source and tool versions, target, inputs, expected/observed outcome, positive and negative control, raw protected evidence hash, independent verifier and cleanup receipt. If a prerequisite is unavailable, record BLOCKED rather than passing. Labs that need real Azure services incur charges; obtain budget and permission first. Do not reuse production credentials, financial data or actual customer identifiers.

| ID | Laboratory procedure | Expected evidence and cleanup |
|---|---|---|
| L01 | Create isolated repo and protected trunk; attempt direct push using contributor account | Denied push and reviewed merge; remove test accounts |
| L02 | Add CODEOWNERS to infra, policy, workflow and DB paths; change each path | Required reviewer enforced; self-approval denial; revert test PR |
| L03 | Trigger fork PR validation with synthetic secret marker | No cloud token or private runner; delete fixture |
| L04 | Pin tool image, action SHA and module version; rebuild from clean runner | Compare compiled artifacts/hashes; explain nondeterminism; remove runners |
| L05 | Introduce invalid Bicep types and insecure public-access value | Compile/lint or policy denies; revert |
| L06 | Deploy bounded Bicep storage module in lab | Private-only desired property and actual inventory; approved retirement |
| L07 | Generate ARM what-if with supported and unresolved values | Raw diagnostics, unknown blocks release; no deployment |
| L08 | Change target tag between review and deploy | Fresh preview mismatch, new review required; revert tag |
| L09 | Attempt Bicep deployment with wrong subscription/RG | Target guard plus actual RBAC denial; no mutation |
| L10 | Exercise nested deployment dependency graph and provider operation polling | Dependency and terminal status timestamps; retire lab objects |
| L11 | Throttle synthetic ARM client/mock and inject timeout | Bounded retries, operation lookup, no duplicate submission |
| L12 | Test stack detach vs delete on disposable tagged resource | Actual inventory and stack operations, version support; clean only owned resources |
| L13 | Provision separate Terraform state backend via owner | Entra auth, private endpoint, backup/version and deny external access; retain backend |
| L14 | Run fmt, init readonly, validate and plan with exact locks | Exit codes, provider checksums, encrypted plan hash; discard plan on expiry |
| L15 | Apply reviewed exact saved plan in TF-only scope | Hash, state serial, actual VNet and role scope; approved destroy later |
| L16 | Tamper plan bytes or substitute another plan | Signature/hash gate rejects; delete tampered copies |
| L17 | Competing Terraform process attempts state write | Lease/lock contention; no force unlock; release test lock |
| L18 | Modify lab resource outside Terraform after plan | Detect drift, invalidate review and replan; restore reviewed config |
| L19 | Move resource address with moved block, import separate fixture | No unintended replacement and explicit ownership; retire fixture |
| L20 | Simulate failed apply and restore state version into isolated location | Inventory/state comparison; do not apply old state to live target |
| L21 | Review and execute separately approved destroy plan | No shared backend deletion; final resource and billing inventory |
| L22 | Configure GitHub OIDC for sandbox environment | Exact issuer/subject/audience and successful bounded ARM action |
| L23 | Request token from wrong repository/environment | Federation or target authorization denial; revoke test credential |
| L24 | Exercise environment reviewer, branch restrictions and concurrency | Self-review/branch denial; observe cancellation semantics; clear jobs |
| L25 | Run private ephemeral runner with ACR/DNS reachability | Approved paths, blocked prod/nonprod routes, runner disposal receipt |
| L26 | Configure ADO WIF service connection and independent checks | Approved sandbox deployment only; disable unused connection |
| L27 | Try unauthorized ADO pipeline and competing deployment | Service connection denial and exclusive lock behavior; clear jobs |
| L28 | Apply Azure Policy audit then deny in lab | Noncompliant resource blocked, exemption expiry tested; remove assignment safely |
| L29 | Test Rego policy input omissions and privilege flags | Negative cases deny; preserve policy test output |
| L30 | Run pinned Checkov/Trivy/secret scan on synthetic fixtures | Known unsafe config detected; no real secret; remove fixture |
| L31 | Build and sign synthetic .NET image; verify SBOM and provenance | Correct digest accepted, wrong signer/digest rejected; retire test tags |
| L32 | Tamper release manifest and approval binding | Reject hash/scope/expiry mismatch; no target mutation |
| L33 | Roll out ACA canary with healthy and unhealthy revisions | Weight and readiness evidence, stop on failure; restore compatible revision |
| L34 | Exercise App Service slot configuration and swap in lab | Identity/network compatibility; verify old slot rollback; cleanup |
| L35 | Render Helm/Kustomize and reconcile via one GitOps controller | Ownership and digest checked; manual drift detected; remove lab manifests |
| L36 | AKS controlled rollout and node drain under approved workload | PDB/placement, peak capacity, no forced deletion; uncordon after verification |
| L37 | Validate additive SQL migration in SQL Server Testcontainers | Old/new compatibility and runtime DDL denial; dispose DB |
| L38 | Interrupt bounded backfill and resume from checkpoint | No changed ledger amounts, no duplicate work; reset fixture |
| L39 | Simulate ambiguous commit and duplicate message delivery | Durable outcome and atomic inbox/business effect; reconcile fixture |
| L40 | Attempt cross-tenant access, self-approval and stale epoch | Denial at SQL boundary; independent ledger checks |
| L41 | Run P13 peak/stress and surge admission gates | CPU, pool wait, capacity constraints and explicit degradation decision |
| L42 | Inject Redis outage in lab and cap fallback | Financial commands protected, excess reads shed; restore cache generation |
| L43 | Seed backlog and recover under concurrent arrivals | Unique completions, oldest age and drain duration; reconcile all messages |
| L44 | Simulate SQL recovery and regional promotion approval | Former writer exclusion proof or promotion blocked; no dual writer |
| L45 | Calculate change cost delta and compare billing export if available | Explicit rate/quantity/source scope and variance; no realized savings claim |
| L46 | Test telemetry budget, missing signal and redaction | Unknown blocks release, no PII/secrets; remove synthetic markers |
| L47 | Inject authorized harmless emergency drift and reconcile | Incident authority, expiry, PR and independent review; restore target |
| L48 | Exercise evidence custodian denial and retention lifecycle | Runtime/deployer cannot delete evidence; test only unlocked fixture |
| L49 | Controlled failed deployment recovery with compatible prior digest | Measured stage timestamps, reconciliation and root cause; restore fixture |
| L50 | Execute integrated protocol 5.8, independent acceptance and retirement | Complete control-test-evidence links or explicit blocked status; residual spend review |

## 06 — Enterprise banking scenarios

### 6.1 Target environment and single financial authority

Primary candidate Southeast Asia, recovery geography unresolved until residency, supplier terms, service capability and quota verified. Separate production and nonproduction hubs, recovery independently fenced. Customer/CIAM and workforce identities distinct; deployment, grant, policy remediation, runtime, registry pull and independent evidence principals separate by environment. ACA stateless API and continuous workers preferred unless AKS-specific needs justify separate equivalent-cost alternative. Independent reconciliation ACA Jobs or justified AKS Jobs. SQL MI candidate after canonical SQL Server 2022 compatibility assessment; SQL VM fallback. Redis derived read state only; Service Bus Premium candidate for durable obligations plus SQL outbox; protected Blob audit evidence in separate custody. Use APIM/WAF where justified, private endpoint DNS and independently tested data-plane auth. Bicep primary root per owner, Terraform alternative only separate sandbox. Deploy versioned artifacts from private ACR with signatures and approved immutable digests. Migration authority not runtime; reconciliation read-only against financial authority. No regional traffic flip can independently activate a writer.

```mermaid
flowchart TB
 P[Platform landing zones] --> N[Separate environment hubs and DNS]
 N --> W[Workload landing zones]
 W --> A[ACA API / conditional AKS]
 A --> S[(SQL single financial authority)]
 A --> C[(Redis derived cache)]
 S --> O[Outbox relay]
 O --> B[Service Bus]
 B --> T[Settlement worker]
 T --> S
 S --> R[Independent reconciler]
 R --> E[(Protected evidence custody)]
 D[Recovery region fenced] -.-> S
 G[Independent grant and recovery authority] --> D
```

### 6.2 Scenario A: payment API revision and database expansion

A new reporting field is requested. Classify normal-high because DB and API compatibility are involved. Build .NET 10 image from locked dependencies, test old/new schemas and current tenant entitlements; approve SQL expand independently. Check 24 warm replica requirement, rollout overlap, connection budget and log rate before new migration. Run migration with bounded lock timeout, verify schema fingerprint and independent reconciliation. Canary uses same durable idempotency and SQL authority; 5% traffic is proposed initial ring, not safety proof. Compare request mix and confidence interval, synthetic transactions and unique outcomes. If p95 rises or missing evidence, halt. Roll back application only if old schema still supported. Contract in separate future change. Do not restore old DB as routine rollback, because it could discard acknowledged transactions.

### 6.3 Scenario B: private DNS and network route change

Changing a private zone link or firewall route can break SQL, Service Bus or ACR for both regions if shared. Map DNS resolution, UDR/peering, identity and management access dependencies. Validate change in independent nonprod hub. Capture before/after private FQDN resolution, effective routes, TLS hostname, target auth and explicit denied public access. Apply one production scope at a time, with separate recovery paths and rollback record. A successful ARM deployment does not imply app clients have refreshed DNS or reconnected. If route failure prevents telemetry, use independent probe and quarantine; don't infer recovery from missing metrics.

### 6.4 Scenario C: AKS upgrade and capacity

AKS only when justified. Check version skew, deprecated APIs, add-on support, node image, surge nodes, subnet/Overlay capacity, PDB and placement. Never bypass PDB merely to finish window. Provider-initiated upgrade exceptions may exist; design capacity and alerts rather than rely on PDB absolute guarantees. Controlled cordon/drain on approved node; measure application and database pool surge, image pull and rescheduling; ensure financial workers stop accepting new work and finish or abandon safely. Broker lock loss must lead to idempotent retry, not duplicate settlement. If rollout stalls, stop next batch and evaluate recovery; a cluster downgrade may be unsupported, replacement/forward-fix required. Keep ACA fallback as alternative design, not automatically deploy second active financial fleet.

### 6.5 Scenario D: emergency identity containment

Compromised runtime identity: incident commander records scope and current grants, closes affected financial admission if needed, removes/restricts identity and egress under approved incident plan. Token expiry and service-side cache mean revocation is not instantly effective; test actual denied data-plane operations and old client sessions. Rotate affected keys/secrets and rebuild from verified digest. Preserve logs/evidence in independent account; do not destroy compromised evidence. Reconcile emergency changes to Git with independent review, expire temporary roles, confirm grants and access. No routine deployer may grant itself privilege.

### 6.6 Scenario E: regional recovery and schema changes

Do not deploy both regions together. A schema contract change must not break standby version or failback. Incident recovery uses former writer exclusion, approved epoch and transaction-local guard; replicated epoch alone does not exclude independent old writer. Reconcile acknowledged commands, idempotency records, ledger, outbox/inbox, external ambiguous settlements and privacy receipts. If exclusion unprovable, keep financial writes blocked. SQL failover group planned versus forced operations have different loss risk; independent business approval for potential data loss. Cache generation rebuild, broker replay, private DNS and identity verification precede resumed traffic. CI pipeline lease is not writer authority. Capture RTO to verified business resumption, RPO from independent acknowledged outcomes, not just service replication lag.

### 6.7 Scenario F: evidence retirement and privacy

A request to retire a lab or old environment must inventory backups, replication, legal holds, signed manifests, archived plans and state. Separate data retention from operational telemetry; do not apply broad deletion to immutable evidence. Confirm financial and regulatory retention with accountable owner. Use independently authorized export and restore proof where required, prevent reappearance of deleted data through restore/replay, record sink receipts. Retire compute/network after dependency checks, then state mappings, finally eligible storage under retention policy. Reconcile Azure Cost Management charges after billing delay. No claim of legal compliance merely from WORM or private access.

## 07 — Performance, security and operations

### 7.1 P13 baseline and capacity gate workbook

All numerical values in this section are illustrative P, taken or derived from Guide 13; no actual pricing or measured capacity. Keep accounting, peak and stress distinct. Monthly 30m eligible requests, 3m independently reconciled payments, S$27,807.46768 exclusive consolidated cost, peak 1,200 rps (20% offered writes =240/s), stress 2,000 rps, CPU demand 4 ms/request, 0.5 effective CPU per process, 65% target utilization. Prior 600-rps scenario and 31.68m requests/day telemetry stress are distinct, not sustained monthly accounting demand. ACA baseline and AKS alternative costs are mutually exclusive; actual regional service capacity and distribution unknown.

| Gate | Proposed pre-change test | Required post-change evidence / stop condition |
|---|---|---|
| Peak CPU | 1,200×.004=4.8 CPU; ceil(4.8/.325)=15 steady | Measured CPU demand, p95, throttling, downstream waits |
| Strict zone loss | 3×ceil(15/2)=24 warm replicas; 16 survive, 1,300 modeled rps | Actual supported zone placement and failure load; HPA max 18 alone fails (975 rps surviving) |
| Stress | 2,000×.004=8 CPU; 25 steady; 39 balanced for strict zone loss | Explicit stress contract; do not assume same SLO or permit unlimited scaling |
| Application rollout | 24 steady + ceil(25% surge)=6 +3 terminating=33 | Actual old/new concurrent processes, SQL pools, quota, IP and memory |
| SQL pool | 33×4+16×5+4×5+40=272 of 300 | 9.33% free <20%; stop unless 239 allocation (API pool 3) validated or 340 safe capacity demonstrated |
| Cache outage | 960 reads/s vs 250 safe fallback; excess 710/s | Bound fallback admission, preserve SQL command budget; measure p95 and correctness |
| Broker backlog | 66k/(350−240)=600s ideal drain | Unique durable completions; unresolved external effects, retry and lock losses; stop if net ≤0 |
| Restore | 600 GiB at 100 MiB/s +55min=157.4 min | 120min target requires ≥157.54 MiB/s or alternative recovery; earlier 60min target unresolved, business owner decides stricter objective |
| Business RPO | Illustrative 78s vs proposed 60s; earlier 5min not substituted silently | Independent acknowledged outcomes and recovered state; unresolved loss blocks release |
| Common-mode risk | Shared identity, DNS, registry, pipelines, evidence | Independent probes and recovery access; no simultaneous correlated change |
| Telemetry | 468k worst-case series, 40.4352B samples/month vs 50m budget | Actual active series, billable samples, coverage and loss; no blind sampling of financial evidence |
| Cost | S$27,807.47/month; 3m reconciled | Actual/effective bill, exclusive scopes, denominator cohort; no unapproved capacity cut |

SQL connection example assumes one pool per process. Pool keys may multiply due to credentials, connection strings or tenant configuration. Include overlapping versions, standby read-only validation, DBA and migration sessions. Pool cap 3 may increase acquisition waits; test hold time: by Little's Law, 240 writes/s ×0.08s mean hold=19.2 active connections for that write path alone; reads, locks and retries add demand. Queueing near saturation is nonlinear. Capacity envelope 300 is hypothetical safe capacity, not vendor maximum. To maintain 20% headroom with 272 allocation need 340 safe connections; reducing to 239 leaves 61/300=20.33%. Do not increase pool without evidence that DB CPU, log and I/O support it. At stress 39 warm, 10 surge, 3 terminating =52 API processes; pool 3 adds 156 connections; plus 140 other=296, not 20% headroom on 300. Require safe envelope ≥370 or revised measured budgets and degradation contract. This is a newly derived P14 stress conflict.

Node and IP capacity: for conditional AKS example from Guide 09, 30 user +6 system +6 user surge +1 system surge +4 repair/growth =47 nodes; /18 Overlay yields 64 /24 blocks, leaves17, but node subnet capacity and actual quotas separately verified. Pod density example node 8 vCPU, 32 GiB minus system/headroom 2 vCPU/8 GiB =>6 CPU/24 GiB; request .5 CPU and1 GiB gives min(12,24,45)=12 homogeneous Pods, ignoring mixed scheduling constraints. 33 overlapping API Pods alone require at least3 nodes without topology; 3-zone placement plus surviving capacity/other workloads may require more. Node surge does not equal Pod surge. Check both against actual allocatable, zones, DaemonSets, ephemeral storage, image pull bandwidth and family quotas.

### 7.2 Deployment performance and critical path

Example reviewed pipeline stages (minutes): build/lint 4; scan 6; test 12; preview 8; approval wait 30; acquire/refresh 5; provider deploy 15; runtime verify 10; reconciliation 8; protected evidence 2. If scan and test run concurrently after build, critical path 4+max(6,12)+8+30+5+15+10+8+2=94min versus 100min serial. Approval wait counts in end-to-end lead time, not provider execution. Do not shorten independent review by weakening it. Use timestamped state transitions, monotonic local durations and UTC cross-system clocks with skew allowance. Track queue wait separately from runner compute. Provider throttling: 900 API operations at hypothetical safe 15 requests/s yields ≥60s lower bound, excluding long-running dependencies/retries. Eight concurrent workers each sending 3/s would demand 24/s; throttle centrally below safe rate. Retry budget max 10% of original requests in time window implies 90 additional attempts, not 3 retries per operation independent of aggregate demand. Follow provider Retry-After and rate limits, no blanket fixed 15/s claim.

Pipeline concurrency: arrival 6 reviewed changes/hour, each target lease held 20min → 2 concurrent independent targets needed on average (Little's Law). One shared target can service only 3/h, so queue grows 3/h; no runner count fixes shared resource conflict. For 4 independent targets and 20min mean hold, ideal capacity 12/h; real dependency conflicts and variance reduce it. Do not parallelize changes to shared DNS/SQL/evidence unless ownership graph shows isolation. Lock TTL must handle renewals and long-running operations; expired lease while operation unknown creates quarantine. Independently reconcile provider terminal status before new owner. No claim target lock is distributed consensus implementation.

### 7.3 Rollout and recovery time budgets

Canary 5% of 1,200 rps =60 offered rps. Over 10min ~36k requests, not 36k unique payments; measure distinct eligible outcomes and compare control traffic. Even zero failures in n independent trials has approximate upper 95% bound 3/n; for 36k ~0.0083%, but independence and mix may fail. Rare financial integrity failure requires invariant-based tests, not statistical tolerance. Example recovery time budget 3min detect +4 decide +5 stop traffic +8 compatible rollback +10 validate/reconcile =30min. If schema contract has already broken old version, rollback path invalid; 55min other stages +102.4 restore =157.4min, cannot claim 30min recovery. Use alternate roll-forward or warm standby only with verified writer exclusion. Distinguish failed deployment recovery time from incident service RTO and full restoration. SQL backup restores into quarantined scope and cannot silently replace committed ledger.

### 7.4 Cost-aware change gates and unit economics

Use P13 exclusive buckets, do not sum Guide 01–12 totals. Example change C14 increases ACA warm compute by S$600/month, observability by S$120, reduces redundant nonprod compute by S$200: delta +520; revised S$28,327.46768, +1.87%; unit cost at 3m =S$0.009442489; prior S$0.009269156. If independent denominator falls to 2.4m, cost/unit becomes S$0.0118031, not saving. One-time migration S$1,500 plus 12×520 =S$7,740 first-year incremental. Hypothetical 20% reduction of avoidable S$2,200 compute =440/month, but cannot count unverified or overlapping optimization. Compare rate, quantity, scope, currency, amortized commitment and actual invoice. Budget alert is notification, not hard spending cap; enforce separate approval/quota controls and cleanup. Cost delta gate includes primary, nonprod, standby, storage, licensing, network, telemetry, evidence, labor and transition. Estimate billable telemetry from actual active series/sample count; 50m/month at 30s scrape implies ~579 average series, conflicting with full 468k scenario. Keep coverage, reduce unbounded labels, reassess explicit budget. Never sacrifice audit completeness or financial reconciliation to pass cost gate.

### 7.5 Delivery metrics and risk analysis

DORA current five metrics (V-REF [official guide](https://dora.dev/guides/dora-metrics/)): change lead time, deployment frequency, failed deployment recovery time, change fail rate, deployment rework rate. Define cohort and service scope. Example monthly 40 prod deployments, 4 requiring immediate intervention, 3 unplanned deployments caused by production incidents: change fail rate 10%; deployment rework rate 7.5% if denominator and classification match DORA definition; 40/30=1.33/day. Lead time median from commit to production, not PR creation to test. Failed recovery durations 15,25,40,90min → median32.5min; report tail and sample size. Do not count sandbox builds as production deployments. Do not game metrics by splitting harmless commits or hiding emergency changes. Track policy denials, approval age, stale previews, drift age, mean queue wait, recovery evidence freshness, unresolved financial obligations. Risk matrix example likelihood 3/5×impact 5/5=15/25, route to critical review; ordinal product is prioritization heuristic, not expected loss. Example expected outage impact: 0.1 modeled failure probability × 2h × S$12k/h=S$2,400; excludes regulatory/reputation and integrity losses. Mandatory gates trump cost/risk scores.

### 7.6 Drift, incident command and evidence lifecycle

```mermaid
flowchart TD
 A[Scheduled read-only inventory / preview] --> B{Difference?}
 B -->|No observed diff| C[Record freshness and coverage]
 B -->|Yes or unknown| D[Classify owner and severity]
 D --> E{Emergency or unauthorized?}
 E -->|Yes| F[Contain / incident record / preserve evidence]
 E -->|No| G[Review desired-state change]
 F --> G
 G --> H[Approved plan and remediation]
 H --> I[Postconditions and evidence]
```

Use scheduled ARM what-if where permissions safely governed, Terraform plan (with controlled state access), Azure Resource Graph inventory, Activity Log, Azure Policy compliance and GitOps drift; compare desired artifact fingerprint with observed version. ARG may be eventually consistent; Activity Log is control plane, not every SQL or data-plane event. Missing data is unknown. Reconcile configuration owner and emergency changes; avoid automated remediation of financial schema, role grants, network routes, writer activation or protected evidence. Remediation identities limited to explicit policy. Drift detection must not run arbitrary untrusted code or expose Terraform state. In incidents freeze conflicting releases, assign incident commander and business/DB/security roles, capture original change/time/provider operations, verify last good compatible state. Keep customer impact and communications separate from technical logs. Post-incident review explains contributing factors, controls missed and action owners; no blame metric.

Protected evidence manifest maps `control_id → test_id → run_id → artifact hash → outcome → independent verifier → custody receipt`. Raw logs/plan files may contain sensitive information; segregate, encrypt and redact exports before sharing, retention and access reviewed by custodian. Hash alone is not authenticity; verify signer and trust anchor, protect independent time and custody receipt. Audit evidence cannot be sampled like traces. No deployer may delete or alter protected evidence. Regulatory applicability: MAS TRM, business continuity, outsourcing/supplier requirements and Singapore PDPA require institution-specific legal and risk review; document data classification, location, access, purpose, retention, exceptions and breach handling. Do not claim compliance from pipeline settings. Test evidence export, restore, privacy replay and legal hold before retirement.

## 08 — Best practices and anti-patterns

| Anti-pattern | Correct engineering practice |
|---|---|
| Treat what-if as apply artifact | Hash compiled template/params, fresh preview under lease, postconditions |
| Plan after approval and auto-apply | Bind exact saved plan; reapprove if changed |
| Use raw Terraform plan in PR | Restricted encrypted artifacts and sanitized summary |
| Share state and identity across environments | Separate backend keys, scopes and roles; deny cross-env |
| Execute untrusted PR on private deploy runner | Isolated no-secret runner; protected trusted job |
| OIDC means no privilege risk | Exact federation plus scoped RBAC and negative tests |
| CODEOWNERS alone equals approval | Enforced branch/environment checks and independent governance |
| Cancel active deployment to clear concurrency | Inspect provider status; quarantine unknown outcome |
| Both GitOps and CI mutate same field | One desired-state owner per field/resource |
| Delete orphan automatically | Dependency/retention/ownership review and separate retirement |
| Runtime executes EF migrations | Separate migration identity and reviewed compatibility |
| Roll back SQL by restoring old database | Quarantine, reconcile, preserve acknowledged effects and fence |
| PDB guarantees no outages | Measure involuntary loss and maintenance exceptions |
| HPA maximum implies available capacity | Verify warm replicas, topology, surge and dependency limits |
| Approve based on green dashboards | Fresh independent telemetry and durable financial checks |
| Sum prior guide cost estimates | Exclusive P13 buckets and actual billing reconciliation |
| Use sampled traces as financial evidence | Durable records and independent receipts |
| Emergency change exempt forever | Bounded authority, expiry, evidence and retrospective review |
| Treat policy exemption as passing | Explicit exception risk and expiry; mandatory control still open |
| Release lock equals financial fence | Separate durable exclusive writer authority |

## 09 — Testing and validation

### 9.1 Test methodology

Every test uses approved synthetic fixtures and explicit expected boundary. Capture both accepted and denied behavior, before/after inventory, exact version, independent verifier and evidence pointer. Run unit and policy tests before cloud plan, then cloud validation, sandbox apply, staged end-to-end verification and failure recovery. Static checks do not substitute for API schema validation or actual authorization. Negative tests must distinguish intended denial from unrelated errors. Financial acceptance is all-or-nothing for integrity violations: zero unexpected effects and no unresolved duplicate/missing acknowledged transactions. If a test cannot run, mark U/BLOCKED. No test below is claimed executed.

| ID | Control | Test action | Expected result | Status |
|---|---|---|---|---|
| T-001 | Source protection | Direct push and required review | Denied direct push; independent approved merge | NOT_EXECUTED |
| T-002 | Workflow protection | Modify deployment workflow | Required security reviewer; unauthorized change blocked | NOT_EXECUTED |
| T-003 | Untrusted fork | Try accessing cloud token/private runner | No token or private connectivity | NOT_EXECUTED |
| T-004 | Artifact provenance | Substitute unsigned artifact | Rejected by trusted verification | NOT_EXECUTED |
| T-005 | Tool lock | Modify provider checksum | Init/build fails or new review | NOT_EXECUTED |
| T-006 | Bicep compile | Invalid property/type fixture | Compiler rejects | NOT_EXECUTED |
| T-007 | Bicep parameters | Unexpected scope or invalid value | Validation rejects | NOT_EXECUTED |
| T-008 | What-if unknown | Unresolved impact fixture | Unknown blocks approval | NOT_EXECUTED |
| T-009 | Preview drift | Modify resource after review | New preview and reapproval | NOT_EXECUTED |
| T-010 | ARM scope | Use wrong subscription | Guard and authorization deny | NOT_EXECUTED |
| T-011 | ARM operations | Simulate partial failure | Inventory confirms actual state; no blind retry | NOT_EXECUTED |
| T-012 | ARM throttle | Inject 429 and ambiguous timeout | Bounded retry/status lookup | NOT_EXECUTED |
| T-013 | Stack retirement | Remove disposable managed object | Reviewed detach/delete exact outcome | NOT_EXECUTED |
| T-014 | TF backend | Try public or wrong principal access | Backend denial | NOT_EXECUTED |
| T-015 | TF locks | Concurrent state mutation | Second writer blocked | NOT_EXECUTED |
| T-016 | TF plan | Swap saved plan bytes | Integrity check blocks | NOT_EXECUTED |
| T-017 | TF plan freshness | Intervening state/resource change | Discard stale review | NOT_EXECUTED |
| T-018 | TF state | Recover version in isolated backend | Lineage/inventory verified; no live mutation | NOT_EXECUTED |
| T-019 | TF move/import | Refactor known fixture | No unapproved replacement | NOT_EXECUTED |
| T-020 | TF destroy | Attempt without retirement approval | Blocked | NOT_EXECUTED |
| T-021 | GitHub OIDC | Wrong repo/environment claim | Federation denied | NOT_EXECUTED |
| T-022 | GitHub environment | Self-review or wrong branch | Protected deployment blocked | NOT_EXECUTED |
| T-023 | Runner isolation | Try prod access from sandbox | Denied at network and RBAC boundaries | NOT_EXECUTED |
| T-024 | ADO WIF | Unauthorized pipeline service connection | Access denied | NOT_EXECUTED |
| T-025 | ADO lock | Two jobs same target | Controlled serialization and fresh review | NOT_EXECUTED |
| T-026 | Cross-tool lock | Competing human/CI change | Conflict detected or quarantined | NOT_EXECUTED |
| T-027 | Privilege | Deploy principal attempts role grant | Denied | NOT_EXECUTED |
| T-028 | Remediation | Policy identity attempts unrelated operation | Denied | NOT_EXECUTED |
| T-029 | Azure Policy | Public resource fixture | Deny enforcement verified | NOT_EXECUTED |
| T-030 | Exemption | Expired exception | No unapproved bypass | NOT_EXECUTED |
| T-031 | Rego | Missing input and destructive flag | Fail closed | NOT_EXECUTED |
| T-032 | Scanner | Known synthetic unsafe config | Finding produced | NOT_EXECUTED |
| T-033 | Secret handling | Synthetic marker in artifact/log | Detected and redacted | NOT_EXECUTED |
| T-034 | Signature | Wrong digest or signer | Denied | NOT_EXECUTED |
| T-035 | Approval binding | Wrong scope/expiry/manifest | Rejected | NOT_EXECUTED |
| T-036 | ACA rollout | Unhealthy canary | Stop expansion and compatible rollback | NOT_EXECUTED |
| T-037 | App Service slot | Incorrect slot-specific settings | Gate blocks swap | NOT_EXECUTED |
| T-038 | GitOps ownership | Manual mutation of managed field | Drift detected and reviewed | NOT_EXECUTED |
| T-039 | AKS drain | Disruption allowance exhausted | Drain blocks; no force bypass | NOT_EXECUTED |
| T-040 | Upgrade | Unsupported API or unavailable quota | Stop before rollout | NOT_EXECUTED |
| T-041 | SQL migration | Old/new schema compatibility | Both versions correct | NOT_EXECUTED |
| T-042 | SQL privilege | Runtime DDL or direct ledger DML | Denied | NOT_EXECUTED |
| T-043 | Backfill | Interrupt and restart | Idempotent checkpointed progress | NOT_EXECUTED |
| T-044 | Maker-checker | Self approval/racing checker | Exactly authorized effect | NOT_EXECUTED |
| T-045 | Tenant isolation | Cross-tenant synthetic actor | Denied at transaction boundary | NOT_EXECUTED |
| T-046 | Idempotency | Same key different request hash | Conflict; no new effect | NOT_EXECUTED |
| T-047 | Outbox/inbox | Crash between commit and broker ack | No duplicate durable effect | NOT_EXECUTED |
| T-048 | Writer fencing | Former writer reachable/unknown | Promotion blocked | NOT_EXECUTED |
| T-049 | Zone capacity | Lose one simulated scheduling zone | Measured SLO or explicit degradation | NOT_EXECUTED |
| T-050 | SQL pool | Surge and competing pool keys | Headroom and wait gate | NOT_EXECUTED |
| T-051 | Cache outage | 960/s modeled read load | Bounded fallback and command protection | NOT_EXECUTED |
| T-052 | Broker recovery | Backlog under new arrivals | Unique completion and age measured | NOT_EXECUTED |
| T-053 | Recovery | Isolated restore and reconciled failback | Business RTO/RPO evidence | NOT_EXECUTED |
| T-054 | Cost delta | Exceed proposed budget or invalid allocation | Independent approval or blocked | NOT_EXECUTED |
| T-055 | Telemetry | Missing signal and cardinality overload | Unknown blocks; loss visible | NOT_EXECUTED |
| T-056 | Change correlation | Compare control ring with release | Version/time/scope attributable | NOT_EXECUTED |
| T-057 | Drift | Authorized manual tag change | Classified and reviewed reconciliation | NOT_EXECUTED |
| T-058 | Emergency | Temporary privileged grant | Expiry and negative access verified | NOT_EXECUTED |
| T-059 | Custody | Deployer tries evidence deletion | Denied; signature and receipt verified | NOT_EXECUTED |
| T-060 | Integrated acceptance | Full reviewed sandbox pipeline | All mandatory gates and financial checks or blocked | NOT_EXECUTED |

### 9.2 Runnable local arithmetic and evidence-shape fixture

The following pure Python fixture checks numerical assumptions and demonstrates strict manifest binding and expiry shape checks. It does **not** authenticate a real approval, verify cryptographic signatures, prove cloud access, or authorize deployments. In production use a separately governed signature verifier, immutable approval record, trusted clock, scope inventory and target lock. The example deliberately uses synthetic bytes and identifiers; no real credentials.

```python
from decimal import Decimal as D
from math import ceil
from hashlib import sha256
from datetime import datetime, timezone, timedelta

baseline = D('27807.46768')
assert baseline + D(600) + D(120) - D(200) == D('28327.46768')
steady = ceil(1200 * .004 / .325)
assert steady == 15
assert 3 * ceil(steady / 2) == 24
assert 24 + ceil(24 * .25) + 3 == 33
assert 33*4 + 16*5 + 4*5 + 40 == 272
assert 33*3 + 16*5 + 4*5 + 40 == 239
assert ceil(272 / .8) == 340
assert ceil((52*3 + 140) / .8) == 370
assert 66000 / (350-240) == 600
assert abs(600*1024/100/60+55-157.4) < 1e-9
assert abs(600*1024/(65*60)-157.53846153846155) < 1e-9
assert 468000*86400//30*30 == 40435200000
assert 4+max(6,12)+8+30+5+15+10+8+2 == 94
assert 4+6+12+8+30+5+15+10+8+2 == 100

# Shape validation only: trusted record assumed already authenticated.
def matches(artifact, scope, record, now):
    return (record.get('digest') == sha256(artifact).hexdigest()
            and record.get('scope') == scope
            and record.get('maker') and record.get('checker')
            and record['maker'] != record['checker']
            and record.get('expires', now) > now)

now = datetime(2026,12,16,tzinfo=timezone.utc)
blob = b'synthetic compiled template'
record = dict(digest=sha256(blob).hexdigest(), scope='sandbox-a',
              maker='actor-1', checker='actor-2', expires=now+timedelta(minutes=10))
assert matches(blob,'sandbox-a',record,now)
assert not matches(blob+b'x','sandbox-a',record,now)
assert not matches(blob,'sandbox-b',record,now)
assert not matches(blob,'sandbox-a',record,now+timedelta(minutes=11))
assert not matches(blob,'sandbox-a',{**record,'checker':'actor-1'},now)
print('PASS: illustrative arithmetic and synthetic binding checks only')
```

## 10 — Production readiness checklist

All gates remain unchecked. Each requires owner, applicable target scope, test and evidence URI, timestamp/freshness, independent reviewer and explicit approval. Unknown and expired evidence do not pass. Critical exceptions cannot override financial integrity or nonwaivable regulatory obligations. Record reason and expiry for valid scoped exceptions.

- [ ] G-001 Roadmap scope and prior ADRs reviewed.
- [ ] G-002 Phase 04 unresolved risks and debt linked.
- [ ] G-003 Resource ownership registry complete.
- [ ] G-004 Environment subscriptions and hub isolation verified.
- [ ] G-005 Change class and accountable owners assigned.
- [ ] G-006 Protected trunk and required checks configured.
- [ ] G-007 CODEOWNERS independent review enforced.
- [ ] G-008 Workflow changes independently protected.
- [ ] G-009 Tool and provider versions locked.
- [ ] G-010 Module and artifact versions immutable.
- [ ] G-011 Untrusted PR runner isolated.
- [ ] G-012 Private runner lifecycle and egress verified.
- [ ] G-013 Federation issuer subject audience checked.
- [ ] G-014 Deployment RBAC and negative tests verified.
- [ ] G-015 Grant and remediation identities separate.
- [ ] G-016 Runtime and reconciliation identities separate.
- [ ] G-017 Bicep compile lint and validation passed.
- [ ] G-018 What-if complete or unknown explicitly resolved.
- [ ] G-019 Fresh preview and artifact hashes bound.
- [ ] G-020 ARM scope dependency and quota checks complete.
- [ ] G-021 Deployment stack retirement semantics validated.
- [ ] G-022 Terraform state privacy and backup verified.
- [ ] G-023 Terraform state locks verified.
- [ ] G-024 Exact saved plan and freshness verified.
- [ ] G-025 Import/move/state recovery reviewed.
- [ ] G-026 No Bicep/Terraform dual ownership.
- [ ] G-027 GitHub environment and branch controls tested.
- [ ] G-028 ADO checks and service connection scopes tested if used.
- [ ] G-029 Cross-tool target locking and unknown operation quarantine tested.
- [ ] G-030 Policy audit/deny/remediation coverage verified.
- [ ] G-031 Exceptions scoped expiring and independently approved.
- [ ] G-032 Scans and dependency lock evidence retained.
- [ ] G-033 SBOM provenance and signer verification complete.
- [ ] G-034 Admission policy failure behavior tested.
- [ ] G-035 Progressive rollout ring and health gates rehearsed.
- [ ] G-036 Compatible application rollback verified.
- [ ] G-037 AKS drain/upgrade capacity validated if applicable.
- [ ] G-038 Schema expand-contract and old/new compatibility proven.
- [ ] G-039 Migration identity separated and runtime DDL denied.
- [ ] G-040 Backfill checkpoint lock and log budget verified.
- [ ] G-041 Financial invariants independently reconciled.
- [ ] G-042 Tenant and maker-checker denial proven.
- [ ] G-043 Durable idempotency outbox/inbox verified.
- [ ] G-044 Former writer exclusion and epoch authorization proven.
- [ ] G-045 P13 peak and stress contracts approved.
- [ ] G-046 Zone-loss warm capacity and actual placement tested.
- [ ] G-047 SQL connection and surge headroom verified.
- [ ] G-048 Cache-loss fallback and command capacity validated.
- [ ] G-049 Broker backlog and unique completion measured.
- [ ] G-050 RTO/RPO and restore or standby path validated.
- [ ] G-051 Common-mode dependencies and independent recovery tested.
- [ ] G-052 Cost delta forecast and billing reconciliation plan approved.
- [ ] G-053 Telemetry volume/cardinality and freshness gates verified.
- [ ] G-054 Audit evidence independent custody and retention tested.
- [ ] G-055 Drift detection and emergency reconciliation tested.
- [ ] G-056 Retirement and residual spend plan verified.
- [ ] G-057 MAS/PDPA/supplier applicability reviewed.
- [ ] G-058 Incident runbooks and recovery drills evidenced.
- [ ] G-059 No unresolved critical failure or unknown mandatory control.
- [ ] G-060 Independent platform security risk and business acceptance recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-014

**Title:** Reviewed, artifact-bound infrastructure delivery and independent change assurance for the private-networked banking cell.

**Status:** Proposed, not production approved. Owners: platform engineering, workload owners, database owner and enterprise architecture; independent security/risk, business, finance, grant and evidence authorities as applicable.

**Context:** ADR-CLOUD-001–013 establish managed-service-first Azure, isolated landing zones, Bicep and separate Terraform ownership, private networking, separate identities, measured compute, trusted containers, conditional Kubernetes, SQL authority and regional recovery, observability and P13 cost/capacity. The master roadmap requires a reviewed change pipeline. Prior lab and assurance obligations remain open. P13 is a proposal, not actual billing or production capacity.

**Decision:** Use Bicep as primary, build immutable compiled ARM artifacts and approved parameters, capture what-if diagnostics, re-preview under coordinated target lease before deploying reviewed inputs. Terraform owns separate authorized scope/state; apply exact reviewed saved plan with encrypted storage, freshness and lock checks. GitHub Actions primary with exact federated claims, protected environments, private ephemeral runners and SHA-pinned actions; Azure DevOps alternative with independently administered checks and WIF, never a second writer for same target. Separate ordinary deployment, privileged grants, remediation, SQL migration, runtime, reconciliation and evidence custody. Enforce policy and artifact verification; bind independent approval to exact scope, digest, risk, expiry and gate evidence. Require separate critical approval for destructive operations, privileged grants, financial schema migrations, writer activation and weakened assurance. Validate before/after network and identity boundaries, compatibility, P13 capacity and cost, SLO and independent financial outcomes. Preserve SQL authority and transaction-local authorization, tenant separation, maker-checker, durable idempotency, outbox/inbox, reconciliation and exclusive writer fencing. Use progressive rollout and compatible rollback/roll-forward; no blind infra/SQL restore. Continuous drift review and independently protected evidence.

**Alternatives:** Terraform primary for Azure-native platform (viable with ownership/state expertise, not selected under ADR-003); Azure DevOps primary (viable for governance, no duplicate pipelines); unmanaged manual deployments (rejected except bounded audited emergency procedure); full automatic production continuous deployment (rejected for critical changes); blanket CAB for every low-risk edit (unnecessary friction; use risk classification); GitOps owns all infrastructure (not chosen for ARM platform boundaries). No alternative can waive integrity or security gates.

**Consequences:** Additional engineering for artifact signing, approval service, target lock, isolated agents, state governance, independent telemetry and reconciliation; longer lead time for high-risk changes; less ambiguity about scope and evidence. Some changes require explicit downtime or recovery rather than rollback. Deployment stack what-if support must be tested in actual toolchain; conflicting docs noted. Cost of control plane and labor must be reconciled with P13, not silently added or assumed free. Failure to verify capacity or writer exclusion blocks release even if CI is green.

**Review triggers:** New Azure/Bicep/Terraform semantics, provider API deprecation, GitHub/ADO governance/licensing changes, identity compromise, unauthorized drift, failed release, changed workload/region/SQL compatibility, capacity or cost forecast breach, new legal/supplier obligations, failure of reconciliation or RTO/RPO test. Review at least per material architecture change; cadence approved by owner. Evidence requirements: signed release manifest, preview/plan, policy tests, approvals, target lease, provider operations, actual inventory, independent runtime and financial tests, measured cost/capacity where available, incident and custody records. No approvals or runtime results generated by this guide.

## 12 — Official references and further reading

Selected references marked V-REF were located and limited relevant claims checked during authoring. Other entries are technical starting points (P-ref), not exhaustively version/license/URL verified. Recheck specific feature availability, API versions, security support and regulatory applicability before execution. Do not infer runtime success from documentation.

- R-001 [V-REF] [Bicep validation and deployment gates](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/validation-deployment-gates).
- R-002 [V-REF] [ARM what-if](https://learn.microsoft.com/en-us/azure/azure-resource-manager/templates/deploy-what-if).
- R-003 [V-REF] [Bicep what-if](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deploy-what-if).
- R-004 [V-REF] [Deployment stack what-if](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks-what-if).
- R-005 [V-REF] [Deployment stack known issues](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks-known-issues).
- R-006 [V-REF] [ARM deployment modes](https://learn.microsoft.com/en-us/azure/azure-resource-manager/templates/deployment-modes).
- R-007 [V-REF] [Well-Architected IaC](https://learn.microsoft.com/en-us/azure/well-architected/operational-excellence/infrastructure-as-code-design).
- R-008 [V-REF] [Terraform plan](https://developer.hashicorp.com/terraform/cli/commands/plan).
- R-009 [V-REF] [Terraform AzureRM backend](https://developer.hashicorp.com/terraform/language/backend/azurerm).
- R-010 [V-REF] [Terraform state locking](https://developer.hashicorp.com/terraform/language/state/locking).
- R-011 [V-REF] [Terraform sensitive data](https://developer.hashicorp.com/terraform/language/manage-sensitive-data).
- R-012 [V-REF] [Terraform backend configuration](https://developer.hashicorp.com/terraform/language/backend).
- R-013 [V-REF] [Terraform state](https://developer.hashicorp.com/terraform/language/state).
- R-014 [V-REF] [Azure DevOps approvals and checks](https://learn.microsoft.com/en-us/azure/devops/pipelines/process/approvals?view=azure-devops).
- R-015 [V-REF] [CAF DevOps security](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/considerations/security-considerations-overview).
- R-016 [V-REF] [DORA metrics](https://dora.dev/guides/dora-metrics/).
- R-017 [V-REF] [DORA metric history](https://dora.dev/insights/dora-metrics-history/).
- R-018 [P-ref] [Bicep overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview).
- R-019 [P-ref] [Bicep modules](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/modules).
- R-020 [P-ref] [Bicep linter](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/linter).
- R-021 [P-ref] [Azure Verified Modules](https://azure.github.io/Azure-Verified-Modules/).
- R-022 [P-ref] [Template Specs](https://learn.microsoft.com/en-us/azure/azure-resource-manager/templates/template-specs).
- R-023 [P-ref] [Deployment stacks](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks).
- R-024 [P-ref] [ARM throttling](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/request-limits-and-throttling).
- R-025 [P-ref] [ARM deployment history](https://learn.microsoft.com/en-us/azure/azure-resource-manager/templates/deployment-history).
- R-026 [P-ref] [Terraform apply](https://developer.hashicorp.com/terraform/cli/commands/apply).
- R-027 [P-ref] [Terraform dependency lock](https://developer.hashicorp.com/terraform/language/files/dependency-lock).
- R-028 [P-ref] [Terraform import](https://developer.hashicorp.com/terraform/language/import).
- R-029 [P-ref] [Terraform refactoring](https://developer.hashicorp.com/terraform/language/modules/develop/refactoring).
- R-030 [P-ref] [Terraform lifecycle](https://developer.hashicorp.com/terraform/language/meta-arguments/lifecycle).
- R-031 [P-ref] [GitHub Actions docs](https://docs.github.com/en/actions).
- R-032 [P-ref] [GitHub Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure).
- R-033 [P-ref] [GitHub workflow syntax](https://docs.github.com/en/actions/writing-workflows/workflow-syntax-for-github-actions).
- R-034 [P-ref] [GitHub environments](https://docs.github.com/en/actions/deployment/targeting-different-environments/managing-environments-for-deployment).
- R-035 [P-ref] [GitHub CODEOWNERS](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-code-owners).
- R-036 [P-ref] [Azure Pipelines](https://learn.microsoft.com/en-us/azure/devops/pipelines/).
- R-037 [P-ref] [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/library/service-endpoints).
- R-038 [P-ref] [Entra workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation).
- R-039 [P-ref] [Azure RBAC](https://learn.microsoft.com/en-us/azure/role-based-access-control/overview).
- R-040 [P-ref] [Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/overview).
- R-041 [P-ref] [Policy exemptions](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/exemption-structure).
- R-042 [P-ref] [OPA](https://www.openpolicyagent.org/docs/).
- R-043 [P-ref] [Checkov](https://www.checkov.io/).
- R-044 [P-ref] [Trivy](https://trivy.dev/).
- R-045 [P-ref] [SLSA](https://slsa.dev/).
- R-046 [P-ref] [Sigstore](https://docs.sigstore.dev/).
- R-047 [P-ref] [Notation](https://notaryproject.dev/).
- R-048 [P-ref] [ACR](https://learn.microsoft.com/en-us/azure/container-registry/).
- R-049 [P-ref] [ACA revisions](https://learn.microsoft.com/en-us/azure/container-apps/revisions).
- R-050 [P-ref] [App Service slots](https://learn.microsoft.com/en-us/azure/app-service/deploy-staging-slots).
- R-051 [P-ref] [Kubernetes deployments](https://kubernetes.io/docs/concepts/workloads/controllers/deployment/).
- R-052 [P-ref] [Kubernetes disruptions](https://kubernetes.io/docs/concepts/workloads/pods/disruptions/).
- R-053 [P-ref] [AKS upgrades](https://learn.microsoft.com/en-us/azure/aks/upgrade-cluster).
- R-054 [P-ref] [Flux](https://fluxcd.io/flux/).
- R-055 [P-ref] [Argo CD](https://argo-cd.readthedocs.io/).
- R-056 [P-ref] [Helm](https://helm.sh/docs/).
- R-057 [P-ref] [Kustomize](https://kubernetes.io/docs/tasks/manage-kubernetes-objects/kustomization/).
- R-058 [P-ref] [EF Core migration applying](https://learn.microsoft.com/en-us/ef/core/managing-schemas/migrations/applying).
- R-059 [P-ref] [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency).
- R-060 [P-ref] [SQL MI](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/).
- R-061 [P-ref] [SQL Server](https://learn.microsoft.com/en-us/sql/sql-server/).
- R-062 [P-ref] [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/).
- R-063 [P-ref] [KQL](https://learn.microsoft.com/en-us/kusto/query/).
- R-064 [P-ref] [Prometheus](https://prometheus.io/docs/prometheus/latest/querying/basics/).
- R-065 [P-ref] [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/).
- R-066 [P-ref] [Cost Management](https://learn.microsoft.com/en-us/azure/cost-management-billing/).
- R-067 [P-ref] [FOCUS](https://focus.finops.org/).
- R-068 [P-ref] [FinOps Framework](https://www.finops.org/framework/).
- R-069 [P-ref] [Azure Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/).
- R-070 [P-ref] [Azure Blob immutable storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview).
- R-071 [P-ref] [MAS regulation](https://www.mas.gov.sg/regulation).
- R-072 [P-ref] [Singapore PDPC](https://www.pdpc.gov.sg/).

### Recommended next step — Guide 15: Enterprise Cloud Reference Architecture

Create `cloud-reference-architecture-decision-guide.md` (confirm canonical roadmap naming when authoring), ADR-CLOUD-015, using all thirteen prior design decisions plus ADR-CLOUD-014. Integrate reproducible private-networked banking deployment: landing zones, separate hubs and identities, ACA preferred and AKS conditional, immutable artifacts, SQL MI compatibility/VM fallback, Redis derived cache, Service Bus durable obligations, evidence custody, active-passive recovery, observability, P13 cost and capacity and reviewed delivery. Include repository and module ownership map, ordered deployment/retirement, interface contracts, consolidated ADR and risk register, traceability matrix, end-to-end labs and actual evidence gaps. Address 24 warm replicas, stress 39, SQL pool headroom including surge, bounded cache fallback, backlog, RTO/RPO and telemetry cardinality. Do not claim production approval or execution; Phase 05 integration review should separately audit actual 15-guide corpus and capstone evidence.
