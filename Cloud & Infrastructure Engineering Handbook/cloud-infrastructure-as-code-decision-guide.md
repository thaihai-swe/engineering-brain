# Guide 03 — Infrastructure as Code Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.03 of 15 | ADR-CLOUD-003**  
**Baseline:** 13 December 2026. **Status:** authored reference architecture and laboratory workbook; deployment and independent approval pending.

## 01 — Core principles and mental models

### 1.1 Purpose and inherited constraints

The [enterprise engineering master roadmap](enterprise-engineering-master-roadmap.md) requires a reproducible plan, deployment and destruction in a sandbox. [ADR-CLOUD-001](cloud-architecture-fundamentals-decision-guide.md) selects managed-service-first Azure; [ADR-CLOUD-002](cloud-landing-zones-governance-decision-guide.md) establishes separately governed environment subscriptions and deployment identities. The [Phase 04 integration review](phase-04-security-engineering-integration-review.md) defines the banking cell: SQL is the financial authority, authorization is transaction-local, maker and checker differ, durable idempotency and outbox/inbox are mandatory, and independent reconciliation and regional writer fencing survive infrastructure changes. D02–D16 remain open as applicable. No infrastructure template closes these obligations by itself.

| Evidence label | Meaning |
|---|---|
| V-DOC | Observed in retrieved roadmap or prior guide |
| V-REF | Limited claim checked against official documentation during authoring |
| P | Proposed design, assumption, threshold or laboratory |
| U | Unknown or not verified |
| E | Executed result bound to artifact and environment; none here |
| A | Independent approval; none here |

All snippets, prices, quotas, service versions and thresholds are proposed unless explicitly identified otherwise. Use only synthetic data, dedicated authorized sandbox subscriptions, approved spend and a designated cleanup owner. Never deploy the whole banking target architecture merely to learn syntax.

### 1.2 What IaC actually controls

Infrastructure as Code (IaC) encodes infrastructure intent in versioned, reviewable artifacts. It is not just a script to create servers. It includes identities, policy, networks, dependencies, resource lifecycle and evidence. A controller compares desired configuration to observed state, performs authorized actions, and verifies effects. The provider remains the authority for actual resources; Git is the authority for approved intent, not for live facts.

```mermaid
flowchart LR
  G[Git desired configuration] --> C[Compile or plan]
  O[Observed cloud resources] --> C
  S[Terraform state where applicable] --> C
  C --> R[Independent review]
  R --> A[Authorized apply]
  A --> O
  O --> V[Independent verification]
  V --> D[Drift and evidence]
  D --> G
```

| Concept | Definition | Banking consequence |
|---|---|---|
| Declarative | Describe the desired end state | Specify private network and identity requirements, not just create calls |
| Imperative | Specify a sequence of actions | Useful for migration orchestration and controlled recovery |
| Idempotency | Reapplying the same intent causes no unintended additional effect | No duplicate resource or role assignment; not a guarantee of zero API calls |
| Convergence | Repeated reconciliation approaches desired state | May fail due to policy, capacity, provider defaults or conflicting controllers |
| Immutable infrastructure | Replace an instance with a versioned equivalent instead of patching it in place | Suitable for stateless API revisions; never casually replace a ledger |
| Configuration management | Manage software/configuration inside or alongside provisioned resources | Guest patching, app settings, Kubernetes configuration; separate ownership |
| Drift | Actual resource configuration differs from approved intent | Classify authorized emergency change, provider normalization, or unauthorized change |
| Dependency graph | Directed relationships determining operation order | Identity before role assignment; private endpoint and DNS before readiness |
| Reconciliation | Compare intent, state and observed resources and choose corrective action | No automatic destructive correction for a production ledger |

Declarative does not mean reversible, atomic, or continuously enforced. ARM deployments and Terraform applies may partially succeed. A successful plan says nothing about available capacity at apply time. Azure Policy can enforce some resource properties, not all runtime behaviors. GitOps is a reconciliation operating model; IaC may be run on demand instead.

### 1.3 Three separate state machines

| State machine | Authoritative record | Failure handling |
|---|---|---|
| Infrastructure | ARM resource state, approved desired configuration; Terraform mappings where used | Refresh/inspect, reconcile, replan |
| Application release | Signed image digest, configuration, schema compatibility, release record | Traffic shift or roll forward |
| Financial transaction | SQL ledger, durable payment status and outbox | Retry with idempotency, reversal entries, independent reconciliation |

Never use `terraform destroy`, ARM redeployment, database restore or application rollback as a substitute for financial reversal. A restore can remove committed payments; it must be part of an approved recovery procedure with external reconciliation and single-writer fencing.

## 02 — Architecture and internal mechanisms

### 2.1 ARM and Bicep execution model

Bicep is a domain-specific language that compiles to ARM JSON. ARM receives a deployment at a specific scope, resolves expressions and nested deployments, checks access and policy, and dispatches resource operations to resource providers. Providers execute asynchronous provisioning and report state. The CLI is a client, not the infrastructure controller. An ARM resource ID encodes scope, provider namespace, type and name. The resource API version is separate from Bicep compiler version, Azure CLI version, service runtime version and module version.

```mermaid
sequenceDiagram
  participant Dev as Engineer
  participant CI as CI runner
  participant ARM as ARM deployment service
  participant P as Policy and authorization
  participant RP as Resource provider
  Dev->>CI: Commit Bicep and parameters
  CI->>CI: Restore pinned modules and compile
  CI->>ARM: Validate and what-if
  ARM->>P: Check request and scope
  ARM-->>CI: Preview and diagnostics
  Note over CI: Independent approval and fresh preview
  CI->>ARM: Submit approved compiled artifact
  ARM->>P: Authorize and enforce policy
  ARM->>RP: Provision resources by graph
  RP-->>ARM: Operation status
  ARM-->>CI: Deployment result
  CI->>RP: Independent configuration and runtime probes
```

**V-REF:** ordinary ARM incremental deployment does not delete resources merely because they disappear from the template. However, redeploying a resource can reset properties omitted from its declaration; incremental is not a generic patch operation. Complete mode has destructive semantics and should not be the default; Microsoft directs users toward deployment stacks for managed deletion (R04). What-if requires deployment permissions and can leave resources unanalysed or show noise (R03). Never grant standing broad write access merely for previews: use isolated, time-bounded preview permissions and approved runner controls.

| Scope | Bicep targetScope | Example ownership | Deployment command family |
|---|---|---|---|
| Tenant | tenant | management group bootstrap | `az deployment tenant` |
| Management group | managementGroup | policy definitions and assignments | `az deployment mg` |
| Subscription | subscription | RG vending, subscription policy | `az deployment sub` |
| Resource group | resourceGroup (default) | banking application components | `az deployment group` |

A higher scope deployment requires its own authorization and, for tenant/subscription/management group deployments, a deployment metadata location. A module can deploy to another supported scope when explicitly targeted and authorized. `existing` references an object without deploying it; it is not an ownership claim. A module is a nested deployment with inputs and outputs; do not embed secrets in outputs. Use stable module deployment names or unique run-specific names where concurrent deployments could conflict. Scope changes and resource relocation require explicit migration review, not only changing a variable.

### 2.2 Bicep language engineering

| Feature | Use | Failure mode |
|---|---|---|
| Parameters and decorators | environment, region, validated SKU choices; `@secure()` for secret inputs | Secure parameters do not protect every downstream log or resource property |
| Variables | derived names, stable tags, shared expressions | Unstable random names cause duplicate resources |
| Symbolic names | refer to typed resources and module outputs | Symbol name is not the Azure resource name |
| Existing resources | use externally owned identity, hub or vault | Missing resource or denied read fails resolution |
| Outputs | expose nonsecret IDs and endpoints | Output secrets leak through deployment history |
| Conditions | omit optional components | Omission does not automatically delete existing resources |
| Loops | repeat subnets or instances over configuration | Index-based names can cause churn when list reordered |
| Implicit dependency | resource symbol or output used by dependent resource | ID strings alone may not establish the intended dependency |
| Explicit dependsOn | dependency not otherwise inferable | Unnecessary edges serialize independent work |
| Modules | isolate reusable contracts and versioning | Broad monolithic modules increase blast radius |

ARM template snippets may be generated with `bicep build`; source review should focus on Bicep but policy scans may inspect both generated JSON and source. A minimal conceptual ARM template structure is `$schema`, `contentVersion`, `parameters`, `variables`, `resources`, `outputs`. The resource provider's schema determines accepted properties; a compiler success does not mean service acceptance.

### 2.3 Module distribution and deployment stacks

Bicep supports local modules, registry modules (OCI artifacts in ACR), and template specs. Azure Verified Modules (AVM) are curated reusable modules with published contracts; use exact verified versions and inspect defaults, supported regions and identity assumptions. Do not assume the label makes a module compliant for a bank. An organization-specific wrapper should enforce naming, permitted SKUs, privacy and evidence requirements without duplicating every AVM property. Registry tags can be movable: use controlled immutable release tags, record resolved artifact digests and restrict publishing. Template specs store versioned ARM templates as Azure resources, with Azure RBAC distribution. Deployment history is useful but has retention/size constraints and is not immutable audit custody.

Deployment stacks track managed resource collections and have explicit behavior when resources become unmanaged (detach/delete variants) plus optional deny settings. Treat a stack change as a lifecycle event: record owned IDs, deny settings, exclusions, and unmanage action. Do not combine stack and Terraform ownership. Official sources currently include a dedicated stack what-if page and a known-issues page whose wording about support differs (R05–R07); verify actual installed CLI/API capability and test against a disposable stack before relying on that preview. Default to detach when adoption/removal is uncertain; never enable delete-all for shared or financial state without explicit migration and independently reviewed destructive inventory.

### 2.4 Terraform architecture

Terraform Core parses HCL, loads modules and provider plugins, constructs a graph, refreshes observed objects, compares configuration to state and provider schemas, and produces a plan. The apply engine calls providers and records updated resource mappings. The provider plugin translates operations to APIs; provider schema changes may alter defaults, replacement rules and state shape. HCL variables, locals, data sources, resources, outputs, expressions, `for_each` and `count` define configuration. `for_each` with stable keys often reduces address churn compared with index-based `count`.

```mermaid
flowchart TD
  H[HCL and input variables] --> T[Terraform Core]
  M[Pinned modules] --> T
  L[Provider lock file] --> T
  T <--> B[Remote state backend and lock]
  T <--> P[AzureRM or AzAPI provider]
  P <--> A[Azure resource APIs]
  T --> F[Saved plan]
  F --> R[Review and approval]
  R --> T
```

Provider constraints restrict acceptable versions; `.terraform.lock.hcl` records selected provider versions and checksums. It does not pin remote module versions or Terraform CLI itself. Pin the CLI in the runner, pin registry module versions or Git commit IDs, and use `terraform init -lockfile=readonly` for reviewed releases. Upgrade through a dedicated pull request; review provider release notes, run state migration tests and replan. AzureRM is a higher-level Azure provider; AzAPI exposes ARM resource APIs where needed, with different schema and drift behavior. Do not use both for the same property unless documented and independently tested ownership boundaries exist.

### 2.5 Terraform state is sensitive operational data

State maps resource addresses to remote IDs and cached attributes. It includes lineage and serial metadata. Local state is acceptable only for disposable, single-operator teaching fixtures with no secret inputs and protected disks; production-like labs use remote state. Marking outputs `sensitive` redacts some display, not storage. State, plan files, `terraform show -json`, crash logs and backups can contain credentials or sensitive attributes. Treat all as restricted. Do not commit them to Git or upload them to unrestricted CI artifacts.

**V-REF:** the AzureRM backend uses Azure Blob native locking and consistency features (R15); backend credentials provided directly in configuration can be persisted in local metadata and plans. Use Entra authentication, federated OIDC or managed identity, scoped blob data roles, private access, encryption, versioning and recovery controls. Backend identity is distinct from infrastructure provider authorization. A state lock serializes cooperating writers for that state; it is not a global cloud-resource lock or protection from portal changes. Never use `-lock=false` for convenience. Force-unlock only after proving the recorded lock is abandoned, confirming ownership and recording recovery approval (R16).

```mermaid
sequenceDiagram
  participant Job as Deployment runner
  participant ID as Entra federated identity
  participant Blob as Private state container
  participant ARM as Azure ARM
  Job->>ID: Exchange OIDC assertion
  ID-->>Job: Scoped access token
  Job->>Blob: Acquire lease for state
  Job->>Blob: Read state and serial
  Job->>ARM: Refresh and apply approved changes
  ARM-->>Job: Resource results
  Job->>Blob: Persist updated state
  Job->>Blob: Release lease
  Note over Blob: Versioned backups and separate recovery permissions
```

Separate storage accounts or containers, credentials and network paths for prod/nonprod. Use distinct root configurations and backend keys by environment and component; CLI workspaces alone are not a security boundary. A workspace shares backend configuration and often credentials. Avoid cross-environment `terraform_remote_state` reads because access to outputs may also entail access to the full sensitive state. Publish minimal approved nonsecret contracts to a dedicated registry or parameter catalog instead.

### 2.6 Resource dependency graph for the banking cell (P)

```mermaid
flowchart TD
  MG[Platform policy and hierarchy] --> SUB[Environment subscription]
  SUB --> RG[Resource groups]
  RG --> NET[Spoke and delegated subnets]
  RG --> ID[Workload identities]
  RG --> OBS[Monitoring and protected audit]
  NET --> DNS[Private DNS links]
  NET --> DB[SQL MI or SQL VM]
  NET --> KV[Key Vault private connectivity]
  NET --> CACHE[Azure Managed Redis]
  NET --> SB[Service Bus]
  RG --> ACR[Container Registry]
  ID --> RB[Scoped resource roles]
  KV --> RB
  SB --> RB
  ACR --> RB
  DNS --> API[ACA API and BFF]
  RB --> API
  DB --> API
  CACHE --> API
  SB --> WK[ACA jobs or justified AKS workers]
  RB --> WK
  OBS --> API
  OBS --> WK
  API --> APIM[APIM ingress integration]
```

Edges here represent readiness or ownership prerequisites, not necessarily ARM `dependsOn` edges. SQL MI uses a dedicated delegated subnet and service-specific networking; do not use a generic private endpoint recipe for every service. Key Vault data access, ACR pulls, Service Bus roles, Redis data access and SQL database principals require distinct authorization. RBAC propagation, DNS convergence and readiness are asynchronous and need bounded probes. Terraform and Bicep cannot guarantee business readiness simply by creating resources.

### 2.7 Ownership, scope and trust boundary

```mermaid
flowchart LR
  subgraph PL[Platform subscription and privileged pipeline]
    P[Policy and vending]
    H[Hub and DNS ownership]
  end
  subgraph DEV[Development subscription]
    D[Bicep dev root and dev identity]
  end
  subgraph TEST[Testing subscription]
    T[Bicep test root and test identity]
  end
  subgraph PROD[Production subscription]
    R[Bicep prod root and prod identity]
  end
  subgraph ALT[Separate sandbox subscription]
    F[Terraform root and alternative identity]
    S[(Private Terraform state)]
    F --> S
  end
  P --> D
  P --> T
  P --> R
  P --> F
  H --> D
  H --> T
  H --> R
  E[Independent evidence collector] --> D
  E --> T
  E --> R
  E --> F
```

| Root | Owner | Scope | Not allowed |
|---|---|---|---|
| Tenant/platform bootstrap | Platform identity team | Tenant and management group | Workload data reads |
| Subscription vending | Platform team | Approved management group and subscriptions | Customer data access |
| Network/DNS | Network team | Connectivity and approved spoke links | Ledger writes |
| Workload infrastructure | Application delivery identity | One environment RG/subscription as needed | Policy exemptions, role self-grant, other environments |
| Role assignments | Separate privileged pipeline | Explicit target roles and principals | Broad uncontrolled privilege escalation |
| Runtime | API/worker identity | Required resource data plane | ARM changes, state access |
| Terraform alternative | Lab team | Separate sandbox scope and state | Any Bicep-managed resource |
| Assurance | Independent read-only verifier | Inventory, logs, approved evidence | Deployment, state mutation, financial effects |

## 03 — Capability comparison matrices

### 3.1 Bicep vs Terraform vs ARM JSON

| Dimension | Bicep | Terraform | ARM JSON |
|---|---|---|---|
| Target | Azure-native ARM | Many providers | Azure-native ARM |
| Resource inventory ownership | ARM deployment; optional stacks track resources | Explicit state mappings | ARM deployment; optional stacks |
| State file | No separate user-managed Terraform-style state | Required, protect and recover | No separate Terraform-style state |
| Preview | what-if; incomplete analysis possible | plan; unknown values possible; saved plan | what-if |
| Delete | Explicit delete, stacks; complete mode risks | Planned destroy/removal/replacement | Explicit delete, stacks; complete mode risks |
| Import | Declare matching resource or reference existing; verify ownership | import block or CLI maps existing ID | Declare matching resource |
| Refactor | Symbol/module changes can preserve actual IDs | moved blocks preserve address mappings | Preserve resource IDs |
| Versioning | Compiler, API versions, modules | CLI, providers, modules, state schema | API versions and template artifact |
| Policy | ARM native evaluation | ARM evaluation plus plan checks | ARM native evaluation |
| Portability | Azure-specific | Shared workflow, not identical service semantics | Azure-specific |
| Collaboration | CI scope serialization and ARM operations | Backend state locking plus CI serialization | CI scope serialization |
| Operational risk | Preview noise, omitted properties, stacks deletion | State loss, replacement, stale plan, provider drift | Verbosity and same ARM risks |

### 3.2 Scope and modularity choices

| Choice | Benefit | Cost or risk | Recommendation |
|---|---|---|---|
| One giant root | Simple invocation | Large permissions, broad failure and change blast radius | Reject for banking |
| Root per ownership boundary | Smaller change scope | More contracts and orchestration | Prefer |
| Module per single resource | Fine reuse | Excess boilerplate and unclear composition | Use when stable resource contract merits it |
| Module per capability | Cohesive API, related settings and tests | Hidden defaults if too opaque | Prefer network, database, compute, observability capabilities |
| Shared global backend | Lower setup | Common-mode failure and broad access | Avoid across trust boundaries |
| Per-environment/component state | Isolation and parallelism | Dependency contract coordination | Prefer |
| CLI workspace per environment | Quick duplication | Shared credential/backend risk | Only same-trust disposable variants |
| One tool per resource | Clear ownership | Migration process required | Mandatory |

### 3.3 Change mechanisms

| Operation | Bicep | Terraform | Important caution |
|---|---|---|---|
| Create/update | incremental deployment | plan/apply | Partial success possible |
| Observe drift | what-if + Resource Graph + direct GET | plan/refresh-only | Preview can miss unmanaged assets |
| Adopt existing | matching declaration, explicit inventory, review | import block + plan | Adoption is not schema/data migration |
| Rename logical symbol | preserve Azure name and scope | moved block | Actual resource name change may replace resource |
| Retire | reviewed explicit deletion or stack unmanage | destroy plan or remove resource | Check dependencies, holds, backups |
| Recover failed run | inspect operations; reapply corrected intent | inspect state and actual resource; replan | Never blindly rerun stale plan |
| Roll back code | redeploy compatible prior version | new plan of prior compatible config | Not rollback of data or irreversible operations |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[New infrastructure requirement] --> B{Mandatory scope and security gates passed?}
  B -- No --> X[Stop and resolve ownership or risk]
  B -- Yes --> C{Azure native only?}
  C -- Yes --> D[Bicep primary]
  C -- No --> E{Multi-provider need and state custody approved?}
  E -- Yes --> F[Terraform with explicit ownership]
  E -- No --> X
  D --> G{Existing resource?}
  F --> G
  G -- Yes --> H[Inventory and brownfield adoption review]
  G -- No --> I[New sandbox plan]
  H --> J[Plan and review]
  I --> J
  J --> K{Destructive or unknown changes?}
  K -- Yes --> L[Escalate and prove migration or stop]
  K -- No --> M[Approve and apply]
  L --> J
  M --> N[Independent verification]
```

Mandatory gates override scoring: legal geography, data retention, existing financial authority, scoped identity, private path, single owner, recovery and acceptable cost. Example weighted score (P, 1–5): Azure integration 30%, operational ownership 25%, multi-provider need 10%, preview/review 15%, skills 10%, recovery 10%. Bicep scores 5,5,2,3,4,4   = 4.20; Terraform scores 4,3,5,5,3,3 = 3.80. These are scenario assumptions, not benchmark results; change weights if multi-provider requirements are real. Both tools can fail mandatory gates. No score justifies dual management.

### 4.1 State and deletion decision

Before applying, identify whether the change affects a financial authority, key custody, identity or DNS path, and whether replacement is actually required. If stateless, use a new revision and traffic verification; if stateful, design migration, backup verification, restore and cutover. Reject unknown preview changes on protected resources. Deletion is a separate approved action with an inventory of all descendants and references. A deletion lock is useful but not a backup, does not protect data-plane deletes and may be removed by a sufficiently privileged actor.

### 4.2 Change classification (P)

| Class | Example | Review |
|---|---|---|
| C1 additive | new nonprivileged diagnostic metric | peer and policy checks |
| C2 configuration | ACA replica limit, DNS link | owner, cost and dependency review |
| C3 security boundary | role, private endpoint, policy exemption | security plus platform approval, negative tests |
| C4 financial state | SQL failover, schema or ledger resource replacement | business/data/risk approval, reconciliation and recovery rehearsal |
| C5 retirement | resource group or subscription removal | legal hold, evidence retention, dependent owners and independent approval |

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository blueprint (P)

The following is a proposed repository, not a delivered executable repository. Only the minimal laboratory files below are fully shown; named production modules require service-specific implementation and review in later guides. Keep one canonical capstone source rather than copying financial transaction code into every guide.

```text
banking-platform/
  src/Payments.Api/                 # .NET 10 / C# 14
  src/Payments.Domain/
  src/Payments.Persistence/         # EF Core 10 and SQL contracts
  src/Outbox.Worker/
  src/Reconciliation.Worker/
  tests/Integration/                # xUnit + Testcontainers
  infra/
    bicep/
      roots/platform/{tenant,management,connectivity}.bicep
      roots/vending/main.bicep
      roots/application/main.bicep
      modules/{platform-landing-zone,application-landing-zone}/
      modules/{network,private-dns,managed-identity,role-assignment}/
      modules/{sql-mi,sql-vm,redis,service-bus,key-vault}/
      modules/{acr,aca,aks,apim,monitoring,policy}/
      parameters/{dev,test,uat,stage,prod,dr}.bicepparam
      labs/minimal/{main.bicep,network.bicep}
    terraform-alternative/
      bootstrap/                    # separately owned backend
      modules/network/
      environments/sandbox/         # never same RG as Bicep
      tests/
    policy/{azure-policy,rego}/
    scripts/{inventory,verify,cleanup}/
  .github/workflows/{preview,deploy,drift}.yml
  pipelines/azure-devops.yml         # alternative, not competing writer
  evidence/schemas/                 # schemas only, no raw secrets or state
  docs/adr/ADR-CLOUD-003.md
```

| Module contract | Input | Output (nonsecret) | Owner / acceptance |
|---|---|---|---|
| Platform landing zone | management scope, archetypes | policy assignment IDs | platform; inheritance tested |
| Application landing zone | subscription, environment, owner | RG IDs | vending; cross-env denial |
| Network | CIDR registry, subnet/delegation list | subnet IDs | network; nonoverlap and route tests |
| Private DNS | existing zone IDs, approved link targets | link IDs | network; private resolution |
| Managed identity | workload name, environment | principal/client/resource ID | identity; separate identity per workload |
| Role assignment | approved role ID, principal, target | role assignment ID | privileged pipeline; no wildcard escalation |
| SQL MI / SQL VM | compatibility decision, subnet, SKU, backup policy | endpoint, resource ID | DBA; restore and financial invariants |
| Azure Managed Redis | capacity, topology, identity mode | endpoint and resource ID | data platform; no authoritative data |
| Service Bus | namespace tier, queue/topic contract | namespace and entity IDs | integration; replay and dedupe |
| Key Vault | retention, RBAC, networking | vault URI | security; rotate and recover |
| ACR | approved SKU, access path | registry login server | supply chain; digest verification |
| ACA | environment, image digest, identities, scale limits | app ID and ingress hostname | workload; revision tests |
| AKS | justified use, network, identity, admission | cluster ID | platform; isolation and upgrades |
| APIM | gateway topology and approved tier | gateway endpoint | API platform; auth and routing |
| Monitoring | workspace, diagnostics, audit destination | destination IDs | SOC; receipt and redaction tests |
| Policy | versioned controls, scope and effect | assignment IDs | governance; denial and exemptions |

### 5.2 Minimal Bicep sandbox: complete teaching fixture (unexecuted)

The following creates only a VNet/subnet and user-assigned managed identity in an existing dedicated resource group. No public endpoint, database, Kubernetes cluster or paid gateway is needed. Verify current API versions and policy, allowed CIDRs and region with the sandbox owner. CIDR examples are documentation inputs, not production allocations. Save blocks under the exact filenames; bootstrap the resource group through authorized vending. Never use an existing shared RG for cleanup.

`network.bicep`:

```bicep
param name string
param location string
param addressPrefix string
param subnetPrefix string
param tags object

resource vnet 'Microsoft.Network/virtualNetworks@2023-11-01' = {
  name: name
  location: location
  tags: tags
  properties: {
    addressSpace: {
      addressPrefixes: [addressPrefix]
    }
    subnets: [
      {
        name: 'workload'
        properties: {
          addressPrefix: subnetPrefix
        }
      }
    ]
  }
}
output vnetId string = vnet.id
output subnetId string = resourceId('Microsoft.Network/virtualNetworks/subnets', vnet.name, 'workload')
```

`main.bicep`:

```bicep
targetScope = 'resourceGroup'
@minLength(3)
@maxLength(24)
param prefix string
param location string = resourceGroup().location
@allowed(['sandbox'])
param environment string = 'sandbox'
param owner string
param expiresOn string
param addressPrefix string = '10.70.0.0/16'
param subnetPrefix string = '10.70.1.0/24'
var tags = {
  Environment: environment
  Owner: owner
  ExpiresOn: expiresOn
  ManagedBy: 'bicep'
}
module network './network.bicep' = {
  name: '${prefix}-network'
  params: {
    name: '${prefix}-vnet'
    location: location
    addressPrefix: addressPrefix
    subnetPrefix: subnetPrefix
    tags: tags
  }
}
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = {
  name: '${prefix}-api-id'
  location: location
  tags: tags
}
output vnetId string = network.outputs.vnetId
output subnetId string = network.outputs.subnetId
output principalId string = identity.properties.principalId
output clientId string = identity.properties.clientId
```

`lab.bicepparam` (replace placeholders with approved, nonsecret values; date not automatically enforced):

```bicep
using './main.bicep'
param prefix = 'bankbiceplab'
param owner = 'approved-lab-owner'
param expiresOn = '2026-12-20'
param environment = 'sandbox'
```

Example language constructs, independent snippet (not part of minimal root):

```bicep
param createIdentities bool = true
param roles array = ['api', 'relay']
resource workloadIds 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = [for role in roles: if (createIdentities) {
  name: 'bank-lab-${role}'
  location: resourceGroup().location
}]
param sharedVaultName string
param sharedVaultRg string
param sharedVaultSub string
resource sharedVault 'Microsoft.KeyVault/vaults@2023-07-01' existing = {
  name: sharedVaultName
  scope: resourceGroup(sharedVaultSub, sharedVaultRg)
}
output vaultResourceId string = sharedVault.id
```

A conditional resource reference must be guarded when it might not exist. The `existing` vault is read-only by this module; no vault keys or secrets in outputs. The array declares one resource per role and stable resource names. For production, validate allowed role names and enforce ownership.

### 5.3 Bicep sandbox workflow — plan, deploy, validate, destroy

Use Bash on an approved workstation or controlled runner. Replace variables with values provisioned by platform vending. An independent approval is required after preview and before deployment; do not run all blocks unattended. The sample checks subscription and lab group, but ownership tags are not authorization. Verify actual identity, scope, inventory, and budget out of band. `az login` is for an authorized interactive lab only; CI uses federation. No production subscription allowed.

```bash
set -euo pipefail
: "${LAB_SUB:?approved sandbox subscription GUID required}"
: "${LAB_RG:?dedicated empty Bicep sandbox resource group required}"
: "${LAB_TENANT:?approved tenant GUID required}"
[[ "$LAB_RG" == rg-bank-bicep-lab-* ]] || exit 1
az account set --subscription "$LAB_SUB"
[[ "$(az account show --query id -o tsv)" == "$LAB_SUB" ]] || exit 1
[[ "$(az account show --query tenantId -o tsv)" == "$LAB_TENANT" ]] || exit 1
az group show -n "$LAB_RG" --query '{id:id,tags:tags}' -o json
az resource list -g "$LAB_RG" -o table
az bicep version
az bicep build --file main.bicep --outfile main.json
az bicep build-params --file lab.bicepparam --outfile lab.parameters.json
az deployment group validate -g "$LAB_RG" --template-file main.json \
  --parameters @lab.parameters.json
az deployment group what-if -g "$LAB_RG" --template-file main.json \
  --parameters @lab.parameters.json
sha256sum main.json lab.parameters.json
```

Capture preview and diagnostics in restricted evidence storage, including target scope, compiler version, commit, parameter digest and approver. Stop on Delete, unexplained Modify, unsupported analysis or unexpected resources. Re-run preview just before deployment; compare to approved intent. Bicep does not apply a saved immutable what-if operation. Apply the same compiled artifact and parameters; reconcile changes since review. In the following blocks run the same shell scope checks again when starting a new session.

```bash
# After independent approval and renewed scope / preview verification:
az deployment group create -g "$LAB_RG" -n bank-iac-lab \
  --mode Incremental --template-file main.json --parameters @lab.parameters.json
az deployment group show -g "$LAB_RG" -n bank-iac-lab \
  --query properties.provisioningState -o tsv
az network vnet show -g "$LAB_RG" -n bankbiceplab-vnet \
  --query '{id:id,cidr:addressSpace.addressPrefixes,subnets:subnets[].name}' -o json
az identity show -g "$LAB_RG" -n bankbiceplab-api-id \
  --query '{id:id,principalId:principalId}' -o json
az deployment group what-if -g "$LAB_RG" --template-file main.json \
  --parameters @lab.parameters.json
```

Expected: VNet and subnet exist; identity has a principal; second preview contains no unexplained changes. A deployment success response is not sufficient: compare inventory against the expected resource IDs, policy results, scope and tags. For a negative test, use a separate nonprivileged lab principal and attempt a harmless read of a known, authorized-to-test resource in a different sandbox; expect denied access. Do not attempt unauthorized access to a real production resource.

Cleanup is a separate approved step, not part of the normal apply. First export approved nonsecret evidence, inventory all resources, check dependencies and holds, confirm exclusive ownership and no shared resources. Delete only the dedicated lab RG through the platform process, or manually after confirming the entire RG is disposable. This sample intentionally requires an explicit per-run confirmation value.

```bash
# Dedicated lab only; never run against a shared/production RG.
[[ "$LAB_RG" == rg-bank-bicep-lab-* ]] || exit 1
[[ "$(az account show --query id -o tsv)" == "$LAB_SUB" ]] || exit 1
[[ "$(az account show --query tenantId -o tsv)" == "$LAB_TENANT" ]] || exit 1
az resource list -g "$LAB_RG" -o table
read -r -p "Type exact disposable group name after cleanup approval: " confirm
[[ "$confirm" == "$LAB_RG" ]] || exit 1
az group delete -n "$LAB_RG" --yes
az group exists -n "$LAB_RG"  # expected false after successful deletion
```

A false RG existence result is not complete billing reconciliation: verify retained external diagnostics, soft-deleted resources, shared backend resources and delayed usage charges. No actual commands were run in this authoring session.

### 5.4 Terraform alternative sandbox — independently owned fixture

Use a different subscription where possible, and always a different pre-vended resource group, identity, root and state key. The fixture creates a VNet and subnet; the backend is bootstrapped separately by the platform team. The Terraform version range and AzureRM major version below are illustrative constraints, not a verified latest version. Resolve supported exact versions before execution, commit the generated provider lock file, and pin the CI image. AzureRM 4 requires a subscription ID; provider registration must be handled through the platform, not a broad privilege grant to the workload pipeline. Check supported provider registration settings for the chosen version.

`versions.tf`:

```hcl
terraform {
  required_version = ">= 1.7, < 2.0"
  required_providers {
    azurerm = {
      source  = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
  backend "azurerm" {}
}
provider "azurerm" {
  features {}
  subscription_id                 = var.subscription_id
  resource_provider_registrations = "none"
}
variable "subscription_id" { type = string }
variable "resource_group_name" {
  type = string
  validation {
    condition     = startswith(var.resource_group_name, "rg-bank-tf-lab-")
    error_message = "Use the separately approved Terraform lab group."
  }
}
variable "owner" { type = string }
variable "expires_on" { type = string }
```

`main.tf`:

```hcl
data "azurerm_resource_group" "lab" {
  name = var.resource_group_name
}
module "network" {
  source              = "../../modules/network"
  resource_group_name = data.azurerm_resource_group.lab.name
  location            = data.azurerm_resource_group.lab.location
  name                = "banktflab-vnet"
  address_prefix      = "10.71.0.0/16"
  subnet_prefix       = "10.71.1.0/24"
  tags = {
    Environment = "sandbox"
    ManagedBy   = "terraform"
    Owner       = var.owner
    ExpiresOn   = var.expires_on
  }
}
output "subnet_id" { value = module.network.subnet_id }
```

`modules/network/main.tf`:

```hcl
variable "resource_group_name" { type = string }
variable "location" { type = string }
variable "name" { type = string }
variable "address_prefix" { type = string }
variable "subnet_prefix" { type = string }
variable "tags" { type = map(string) }
resource "azurerm_virtual_network" "this" {
  name                = var.name
  resource_group_name = var.resource_group_name
  location            = var.location
  address_space       = [var.address_prefix]
  tags                = var.tags
}
resource "azurerm_subnet" "workload" {
  name                 = "workload"
  resource_group_name  = var.resource_group_name
  virtual_network_name = azurerm_virtual_network.this.name
  address_prefixes     = [var.subnet_prefix]
}
output "subnet_id" { value = azurerm_subnet.workload.id }
```

The subnet reference creates the implicit dependency. Do not also define that same subnet inline in the VNet. Avoid explicit `depends_on` on an entire module unless a hidden dependency warrants the added ordering. Production code validates CIDR containment and nonoverlap against the platform registry.

`backend.hcl` (nonsecret identifiers only; substitute approved values; platform owns the storage account and container):

```hcl
storage_account_name = "<approved-storage-account>"
container_name       = "tfstate-sandbox"
key                  = "banking/network/lab-unique.tfstate"
use_azuread_auth     = true
```

For an interactive authorized lab, use `ARM_USE_CLI=true` and the approved Azure CLI session. For CI, use `ARM_USE_OIDC=true` and the appropriate federated environment variables; do not place client secrets or access keys into backend config. Configure backend and provider identity for the selected authentication mechanism; the runner needs network access to the private blob endpoint, appropriate DNS, token acquisition and scoped Storage Blob Data Contributor on the specific state container (plus only necessary discovery permissions). The backend storage account may reside in a distinct approved subscription; configure discovery inputs if required. Do not disable firewall controls to make a hosted runner work.

### 5.5 Terraform workflow and approval boundaries

Run in `environments/sandbox` with the approved backend configuration. Provision the backend and dedicated empty RG through separate platform ownership. The lab identity must have no Bicep scope permissions. The file `sandbox.tfvars` must contain the approved owner and expiration; the authorized subscription and RG are passed explicitly. Protect every output file including plans. A saved plan is not a signature; bind it to commit, provider lock, environment, target subscription and independent approval using your controlled evidence process. Local terminal example assumes a secure disk, restricted directory and short-lived credentials.

```bash
set -euo pipefail
umask 077
: "${TF_LAB_SUB:?approved separate Terraform sandbox subscription}"
: "${TF_LAB_RG:?approved dedicated Terraform resource group}"
: "${LAB_TENANT:?approved tenant}"
[[ "$TF_LAB_RG" == rg-bank-tf-lab-* ]] || exit 1
az account set --subscription "$TF_LAB_SUB"
[[ "$(az account show --query id -o tsv)" == "$TF_LAB_SUB" ]] || exit 1
[[ "$(az account show --query tenantId -o tsv)" == "$LAB_TENANT" ]] || exit 1
az resource list -g "$TF_LAB_RG" -o table
export ARM_USE_CLI=true
export ARM_SUBSCRIPTION_ID="$TF_LAB_SUB"
export TF_VAR_subscription_id="$TF_LAB_SUB"
export TF_VAR_resource_group_name="$TF_LAB_RG"
terraform version
terraform fmt -check -recursive
# First-time provider selection: review and commit .terraform.lock.hcl.
terraform init -backend-config=backend.hcl
terraform validate
terraform plan -lock-timeout=5m -out=lab.plan \
  -var-file=sandbox.tfvars -var="subscription_id=$TF_LAB_SUB" \
  -var="resource_group_name=$TF_LAB_RG"
terraform show -no-color lab.plan
sha256sum lab.plan .terraform.lock.hcl
```

For subsequent releases use `terraform init -lockfile=readonly -backend-config=backend.hcl`. Explicit `-var` arguments after the variable file are preferred to avoid later override; ensure that `sandbox.tfvars` contains only `owner` and `expires_on` (or move explicit `-var` arguments last). Inspect the actual planned resource IDs/scope, not only variable values. Never accept a plan generated with an unexpected provider configuration, account, state lineage, workspace or dependency version. The first plan should show two additions and no deletions in an empty dedicated scope; provider-specific read operations may also appear.

```bash
# After independent approval, digest verification and unchanged scope:
terraform apply -lock-timeout=5m lab.plan
terraform output -json
az network vnet show -g "$TF_LAB_RG" -n banktflab-vnet \
  --query '{id:id,cidrs:addressSpace.addressPrefixes}' -o json
# Exit codes: 0 no changes, 2 changes, 1 error; handle explicitly.
set +e
terraform plan -detailed-exitcode -lock-timeout=5m \
  -var-file=sandbox.tfvars -var="subscription_id=$TF_LAB_SUB" \
  -var="resource_group_name=$TF_LAB_RG"
rc=$?
set -e
case "$rc" in
  0) echo 'No planned changes; verify observed state independently.' ;;
  2) echo 'Drift or configuration differences; review required.'; exit 2 ;;
  *) echo 'Plan failed; investigate.'; exit 1 ;;
esac
```

Cleanup after export of approved nonsecret evidence, legal hold check, dependency inventory, and independent approval:

```bash
terraform state list
terraform plan -destroy -lock-timeout=5m -out=cleanup.plan \
  -var-file=sandbox.tfvars -var="subscription_id=$TF_LAB_SUB" \
  -var="resource_group_name=$TF_LAB_RG"
terraform show -no-color cleanup.plan
sha256sum cleanup.plan
# Separate approved step, after verifying exact disposable resources:
terraform apply -lock-timeout=5m cleanup.plan
terraform state list
az resource list -g "$TF_LAB_RG" -o table
```

Expected: managed resources removed, state still exists with no managed resource entries (data sources may remain depending on behavior). The pre-vended RG and shared backend remain owned by platform. Do not destroy the state store with the root whose state it contains. Retire state versions through an approved retention process after reconciliation; do not erase forensic evidence or backups automatically.

### 5.6 Lifecycle, imports and brownfield migration

| Terraform construct | Appropriate use | Risk and mitigation |
|---|---|---|
| `create_before_destroy` | Stateless resource replacement with concurrent capacity | Names, quota and dependencies may block coexistence; never create dual financial writers |
| `prevent_destroy` | Explicit guard on protected resource | Removing configuration can remove the guard; not a cloud deletion protection |
| `ignore_changes` | Narrow documented external ownership of a property | Can conceal security drift; forbid on private access, IAM or encryption without approval |
| `replace_triggered_by` | Replace dependent object when specified resource changes | Cascading replacements; examine graph and costs |
| `import` block | Adopt remote object into one state address | Configuration must match intended actual properties |
| `moved` block | Rename/refactor address without replacement | Does not rename Azure object; test migration from every supported module version |
| `-refresh-only` | Review and record observed changes in state | Does not remediate configuration or approve unauthorized drift |

Illustrative alternatives, not to be inserted together into the minimum fixture:

```hcl
# If renaming an already managed resource address:
moved {
  from = azurerm_virtual_network.old
  to   = azurerm_virtual_network.this
}
# Separately, for adoption of a resource not managed elsewhere:
import {
  to = azurerm_virtual_network.this
  id = "/subscriptions/<lab-sub>/resourceGroups/<lab-rg>/providers/Microsoft.Network/virtualNetworks/<lab-vnet>"
}
```

For a real adoption, first freeze writers and identify resource owners and existing references, export configuration and backups, establish desired config and tests, then transfer ownership with an explicit non-destructive detach/import procedure. Do not import an object still tracked by another Terraform state or an active deployment stack. Bicep adoption is declaring a resource with matching name, scope, type and complete intended properties; `existing` is only reference, not adoption. An inventory export is a starting point, not a faithful reconstruction of every configuration. After import, require a reviewed no-op or explicitly approved change plan. Never use state surgery merely to make a plan green. `terraform state rm` forgets an object rather than deleting it; authorized migration must prove the object remains and the destination owner is correct.

### 5.7 Separate authorization module (illustrative)

Role assignments are not ordinary application deployment. Separate privileged pipeline with preapproved principal, role and scope; use Azure RBAC conditions where supported, no broad User Access Administrator grant to runtime identities. This module assumes the vault already exists and is configured for Azure RBAC. `roleDefinitionGuid` must be an independently reviewed built-in/custom role ID suitable for the target; do not let arbitrary application inputs select privilege. Deterministic name prevents redundant assignment for the same tuple.

```bicep
param vaultName string
param principalId string
param roleDefinitionGuid string
resource vault 'Microsoft.KeyVault/vaults@2023-07-01' existing = {
  name: vaultName
}
var roleId = subscriptionResourceId('Microsoft.Authorization/roleDefinitions', roleDefinitionGuid)
resource grant 'Microsoft.Authorization/roleAssignments@2022-04-01' = {
  name: guid(vault.id, principalId, roleId)
  scope: vault
  properties: {
    principalId: principalId
    principalType: 'ServicePrincipal'
    roleDefinitionId: roleId
  }
}
output assignmentId string = grant.id
```

Resource scopes and custom role assignable scopes may differ. A role assignment success is not proof of immediately available data-plane access. Test allowed operation and denied sibling vault access with a bounded retry for propagation; don't silently increase privilege when a probe fails.

### 5.8 Policy as code and static analysis

Use Azure Policy for authoritative ARM-time enforcement and continuous posture evaluation; use OPA/Rego, Checkov and Trivy earlier in delivery. A static check cannot guarantee runtime private connectivity or effective authorization. Build policy tests from compliant and noncompliant fixtures, test inherited scope, effect and exemption, record exact policy definition/version, assignment ID, scanner version and rule-set digest. Deny public endpoints using service-specific aliases validated against resource provider schemas; do not assume one property controls every public path.

Example Rego v1 guard on a normalized plan contract generated by a trusted parser, not directly a raw Terraform or ARM schema. Fail closed if schema or actions are unknown. The parser must preserve deletes, replacements and unsupported/unknown preview analysis. This guard is supplemental to actual policy and approval, not sufficient by itself.

```rego
package banking.iac
import rego.v1

default allow := false
allow if {
  input.schema == "bank-iac-plan/v1"
  input.complete == true
  input.target_environment == input.approved_environment
  count(deny) == 0
}
deny contains "changes missing or invalid" if {
  not is_array(input.changes)
}
deny contains msg if {
  some change in input.changes
  not change.owner_verified == true
  msg := sprintf("unverified resource ownership: %v", [change.id])
}
deny contains msg if {
  some change in input.changes
  not change.action in {"create", "update", "no-op"}
  msg := sprintf("destructive or unknown action: %v", [change.id])
}
```

A separate migration/retirement policy and approval path handles destructive changes; never change input flags to bypass this rule. The `complete` flag must be determined from trustworthy analysis; Bicep what-if may not provide exhaustive prediction. For scans, pin versions and rules and record suppression reasons/expiry. Examples (unexecuted): `checkov -d infra/`, `trivy config infra/`, `opa test policy/rego/`. Review supported scanner file formats; scan compiled ARM and Terraform source/plan as appropriate. Treat raw plans as restricted and avoid publishing their JSON contents in CI logs. Scan secrets separately. Test scanners with known intentionally noncompliant synthetic fixtures, not only clean templates.

### 5.9 GitHub Actions and Azure DevOps delivery design

Federated credentials bind issuer, subject and audience to an approved workload. GitHub environment-specific subjects can bind a protected production environment, but the environment protection rules must actually require reviewers and restrict branches. Azure DevOps ARM service connections can use workload identity federation; authorize only specific pipelines and avoid granting access to every pipeline. OIDC eliminates persistent client secrets, not all privilege escalation or token theft risks. Secure runners, short token life, restricted egress, least privilege, no untrusted PR code with deployment credentials, and separate deployment identities remain mandatory.

```mermaid
flowchart LR
  PR[Untrusted pull request] --> ST[No cloud credential static checks]
  ST --> M[Protected merge]
  M --> P[Scoped preview on trusted runner]
  P --> EV[Restricted plan and digest]
  EV --> R[Independent reviewer]
  R --> A[Protected apply environment]
  A --> V[Independent runtime probes]
  V --> I[Immutable evidence custody]
  V --> D[Drift monitoring]
```

Illustrative workflow skeleton. Replace every action placeholder with a verified full commit SHA before use. Azure CLI/compiler must be pinned in the trusted runner image. Actual environment protection, OIDC trust, restricted evidence upload and preview comparison are prerequisites; no production apply is enabled by this excerpt.

```yaml
name: banking-bicep-preview
on:
  workflow_dispatch:
permissions:
  contents: read
jobs:
  preview:
    environment: sandbox-preview
    runs-on: [self-hosted, linux, banking-sandbox]
    permissions:
      contents: read
      id-token: write
    concurrency:
      group: bank-bicep-sandbox-network
      cancel-in-progress: false
    steps:
      - uses: actions/checkout@REPLACE_WITH_VERIFIED_FULL_SHA
      - uses: azure/login@REPLACE_WITH_VERIFIED_FULL_SHA
        with:
          client-id: ${{ vars.AZURE_CLIENT_ID }}
          tenant-id: ${{ vars.AZURE_TENANT_ID }}
          subscription-id: ${{ vars.AZURE_SUBSCRIPTION_ID }}
      - name: Build and preview
        working-directory: infra/bicep/labs/minimal
        env:
          LAB_RG: ${{ vars.LAB_RG }}
          LAB_SUB: ${{ vars.AZURE_SUBSCRIPTION_ID }}
        run: |
          set -euo pipefail
          [[ "$LAB_RG" == rg-bank-bicep-lab-* ]]
          [[ "$(az account show --query id -o tsv)" == "$LAB_SUB" ]]
          az bicep build --file main.bicep --outfile main.json
          az bicep build-params --file lab.bicepparam --outfile lab.parameters.json
          az deployment group what-if -g "$LAB_RG" --template-file main.json --parameters @lab.parameters.json
          sha256sum main.json lab.parameters.json
```

For production, do not print full previews containing sensitive data to broad CI logs. Store restricted artifacts, record digest and sanitized change summary. The deployment job runs in a distinct protected environment, downloads only the exact approved artifacts, validates digest/signature and target scope, checks policy and freshness, and applies under a separate identity. Terraform applies the reviewed saved plan using the same pinned provider versions; reject stale plans, changed state or target mismatch. Both tools must serialize conflicting operations per ownership scope, beyond CI repository-local concurrency when multiple repos share a scope. GitHub concurrency is not a distributed cross-repository lock. Do not cancel in-flight applies unless a controlled recovery procedure exists.

Azure DevOps equivalent (illustrative preview stage only; agent image and connection must be configured):

```yaml
stages:
- stage: Preview
  jobs:
  - job: Plan
    pool: BankingSandboxAgents
    steps:
    - task: AzureCLI@2
      inputs:
        azureSubscription: 'bank-sandbox-preview-federated'
        scriptType: bash
        scriptLocation: inlineScript
        inlineScript: |
          set -euo pipefail
          cd infra/bicep/labs/minimal
          az bicep build --file main.bicep --outfile main.json
          az bicep build-params --file lab.bicepparam --outfile lab.parameters.json
          az deployment group what-if -g rg-bank-bicep-lab-example --template-file main.json --parameters @lab.parameters.json
```

Use environment checks, approvals and exclusive locks configured outside editable YAML. Enforce explicit subscription/tenant guards and secure preview storage as in the Bash workflow. Never run both delivery systems against the same root simultaneously. Runner hardening: ephemeral images, restricted network paths, no persistent credential caches, clean workspaces, audited package downloads, pinned dependencies and separate trust tiers for PRs and release jobs.

### 5.10 Application contract: C# 14 and .NET 10

Infrastructure exposes only nonsecret configuration contracts. The runtime identity obtains tokens directly; the deployment principal never becomes the API principal. The following ASP.NET Core fragment illustrates Service Bus and SQL identity wiring, not a full payment implementation. Install compatible reviewed versions of Azure.Identity, Azure.Messaging.ServiceBus, Microsoft.Data.SqlClient and Microsoft.EntityFrameworkCore.SqlServer; pin them in the canonical repository. In ACA with user-assigned identity, configure its client ID and assign that identity to the app; AKS workload identity uses federated service account configuration and an appropriate credential chain. The SQL endpoint must support the chosen Entra auth mode and a scoped database principal. Do not assume MI compatibility until tested.

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Microsoft.EntityFrameworkCore;

var builder = WebApplication.CreateBuilder(args);
var clientId = builder.Configuration["Identity:ClientId"]
    ?? throw new InvalidOperationException("Missing workload identity");
var sbNamespace = builder.Configuration["Messaging:Namespace"]
    ?? throw new InvalidOperationException("Missing messaging namespace");
var sql = builder.Configuration.GetConnectionString("Banking")
    ?? throw new InvalidOperationException("Missing SQL endpoint configuration");
// ACA-specific user-assigned managed identity example.
var credential = new ManagedIdentityCredential(clientId);
builder.Services.AddSingleton(_ => new ServiceBusClient(sbNamespace, credential));
builder.Services.AddDbContext<BankingDbContext>(o => o.UseSqlServer(sql));
// Canonical authentication, authorization and OpenTelemetry registration omitted.
var app = builder.Build();
app.MapGet("/health/live", () => Results.Ok());
app.Run();
// BankingDbContext is supplied by the canonical capstone repository.
```

Example nonsecret SQL connection string shape: `Server=tcp:<approved-private-sql-fqdn>,1433;Database=Banking;Authentication=Active Directory Managed Identity;User Id=<user-assigned-client-id>;Encrypt=True;TrustServerCertificate=False;` Verify the actual SQL MI port, DNS and driver authentication support. Never disable TLS validation to fix private DNS. Use separate migration identity, not runtime DDL permission. For Azure Managed Redis, test supported Entra auth and token refresh with the chosen client; retain bounded SQL fallback, never cache financial authority. For Key Vault, use scoped `SecretClient` or key operations as appropriate; avoid fetching secrets during every request. Emit OpenTelemetry resource attributes for environment, service and deployment version; do not emit credentials, full connection strings, tokens or raw payment details. Liveness does not require every downstream service; separate readiness and deep synthetic tests to avoid restart storms.

### 5.11 Infrastructure tests and evidence format

Layer checks: formatting/compilation, module contract tests, policy fixtures, plan invariants, isolated deployment, direct cloud API queries, denied-path and identity tests, application integration (xUnit and Testcontainers), recovery exercises, independent approval. Testcontainers verifies local SQL/application invariants, not Azure SQL MI identity, subnet delegation or platform SLA. Run provider mock tests where supported, then real sandbox tests; mocks cannot prove provider behavior. Terraform `test` may create real resources depending on test command/provider configuration; run with explicit cost and cleanup approval.

```hcl
# Example module test (Terraform 1.7+ mock support; verify version).
mock_provider "azurerm" {}
run "network_contract" {
  command = plan
  variables {
    resource_group_name = "rg-bank-tf-lab-test"
    location            = "southeastasia"
    name                = "bank-test-vnet"
    address_prefix      = "10.71.0.0/16"
    subnet_prefix       = "10.71.1.0/24"
    tags                = { Environment = "sandbox" }
  }
  assert {
    condition     = azurerm_virtual_network.this.address_space[0] == "10.71.0.0/16"
    error_message = "Unexpected virtual network CIDR."
  }
}
```

Place this test under the module root's `tests/` directory; validate actual provider schema and test syntax before relying on it. A plan assertion cannot prove connectivity.

Evidence record template (not a successful result):

```json
{
  "schema": "bank-iac-evidence/v1",
  "controlId": "IAC-03",
  "testId": "TS-003",
  "environment": "sandbox",
  "scope": "<approved-resource-scope>",
  "sourceCommit": "<git-sha>",
  "artifactSha256": "<sha256>",
  "toolVersions": {},
  "policyVersion": "<version>",
  "executedAtUtc": null,
  "observed": null,
  "result": "NOT_EXECUTED",
  "evidenceUri": null,
  "reviewer": null
}
```

Capture sanitized command outputs, timestamps, principal identity, resource IDs, expected/observed values, evidence digest, exceptions and independent reviewer. Store raw sensitive evidence in access-controlled custody; never rely on unverified screenshots or a self-reported pipeline success as sole evidence. Verify retention and integrity independently. A hash detects changed content only if its trusted reference is protected.

### 5.12 Integrated laboratory workbook

Each lab is an experiment specification, not a claim of execution. Use the minimal fixtures first, then implement the target repository modules in an approved isolated subscription. Record tool versions, inputs, outputs, scope, elapsed time, estimated and actual costs, cleanup result and evidence ID. Negative tests must use authorized synthetic targets. A cloud lab is blocked if approvals, quotas, policy or identity prerequisites are absent.

| Lab | Procedure | Expected evidence and cleanup |
|---|---|---|
| L01 | Build the minimal Bicep root twice using the same compiler and parameters; compare generated templates | Explain any build metadata variance; retain compiled digest; no cloud resources |
| L02 | Draw dependency graph and identify implicit references; remove unnecessary explicit edges in an isolated copy | Graph and before/after preview; no cloud apply |
| L03 | Deploy minimal Bicep fixture through the sandbox workflow | Two owned top-level objects, one subnet; inspect properties; retain IDs; delete only dedicated lab RG |
| L04 | Reapply identical Bicep intent and inspect what-if | No unexplained changes; record provider normalization separately; cleanup as L03 |
| L05 | Use existing resource reference to a platform-approved dummy resource | Reference succeeds without writing shared resource; confirm activity log; no shared deletion |
| L06 | Compare tenant, management group, subscription and RG compilation | Correct scope, no standing elevated privileges; apply only authorized RG fixture |
| L07 | Restore a version-pinned AVM module and review its documented default settings | Pin resolved version and digest; identify public-access and role defaults; no expensive deployment |
| L08 | In dedicated stack sandbox create two disposable resources, remove one from config and use detach | Inspect managed-resource inventory and detached object; explicit cleanup after approval |
| L09 | Initialize Terraform alternative backend, validate and apply minimal module | Lease-backed state, two managed resources, scoped identity; destroy only reviewed managed resources |
| L10 | Run concurrent Terraform plan operations against the same disposable state | Observe lock contention and bounded timeout; no force-unlock unless abandoned and approved |
| L11 | Use nonprod verifier against prod-like isolated synthetic scope | Denied ARM access and denied blob state access; no production access attempted |
| L12 | Inspect restricted saved plan and verify digest before apply | Same commit, target, state lineage and provider lock; artifact access reviewed; expire plan |
| L13 | Make a harmless approved tag change outside IaC, compare normal plan and refresh-only preview | Distinguish drift, state-only reconciliation and desired configuration remediation; restore approved tag |
| L14 | Adopt a precreated disposable VNet into Terraform using import | Preview import without replacement; verify ownership and correct config; delete only owned fixture |
| L15 | Refactor disposable resource logical address with moved block | Plan reports address move rather than replacement; verify stable ARM resource ID |
| L16 | Introduce a planned replacement on a stateless synthetic resource; review lifecycle constraints | Replacement flagged; check name uniqueness, quota and dependencies; reject protected replacement |
| L17 | Test Rego guard with allowed update, delete, unknown action and missing schema | Expected allow only for complete authorized benign plan; capture policy test results |
| L18 | Scan intentionally insecure synthetic IaC with Checkov/Trivy; correct issue and rescan | Detection of known fixture and removal of finding; suppression evidence if applicable |
| L19 | Assign a sandbox Azure Policy deny for an approved resource property; attempt harmless noncompliant creation | ARM denies request and records policy reason; remove test assignment with authorization |
| L20 | Federate dedicated GitHub sandbox workflow and reject an untrusted branch/environment | Authorized exchange works, wrong subject denied; revoke temporary trust after lab |
| L21 | Run equivalent Azure DevOps federated preview in separate scope | Restricted service connection and protected stage; no shared IaC writer |
| L22 | Inject a harmless failing dependency in disposable deployment; inspect partial resources | Accurate partial inventory, corrected plan, no blind retry; cleanup reconciled |
| L23 | Restore a version of a disposable Terraform state copy in isolated backend; compare inventory | Lineage/serial and actual cloud IDs reconciled; no production state overwrite |
| L24 | Deploy synthetic banking API to approved ACA environment using image digest and scoped identity | Readiness, token acquisition, wrong-resource denial, bounded failure; remove only lab revision/resources |
| L25 | Rehearse SQL migration contract and outbox/idempotency tests locally with Testcontainers | No duplicate posting, balanced journal, reconciliation; dispose containers; cloud compatibility still pending |
| L26 | Rehearse rollback of stateless API revision with backward-compatible SQL schema | Old/new contracts work; traffic switch does not reverse financial effects |
| L27 | Calculate budget, quota and deployment time estimates; compare with actual sandbox measurements if executed | Model assumptions and variance; actual cost remains unknown until billed |
| L28 | Run integrated plan/deploy/verify/destroy twice from clean inputs | Reproducible intent, independent evidence, no unmanaged leftovers; retain evidence under policy |

## 06 — Enterprise banking scenarios

### 6.1 Scenario A: a reproducible development cell

A payments team needs isolated development and test resources without privileged portal access. Platform vending creates approved subscription/RG, provider registrations, inherited policies, CIDR allocations, budgets and deployment principal. The application root consumes these contracts and provisions the minimal network and identity first. Later guides implement private DNS, ACA, database, cache and messaging. The delivery team submits signed/approved configuration; platform handles privileged role assignment and private DNS links separately. No direct access to production state or keys.

**Acceptance:** a new developer environment is created from pinned sources, no manual undocumented changes are required, the deployment identity cannot modify policy or another environment, and teardown is reviewed independently. The bank retains ownership of evidence and financial records; sandbox synthetic data may be deleted after retention checks.

### 6.2 Scenario B: production API upgrade

A new ASP.NET Core payment API revision requires new configuration and an additive EF Core migration. Use expand-contract: add backward-compatible columns/indexes first using the dedicated migration identity; deploy new revision with signed image digest; test both old/new clients, maker-checker and outbox semantics; shift traffic only after health and business invariant checks. Remove obsolete fields in a later release after proving old revision and consumers are retired. Avoid automatic migrations during each replica startup. A rollback switches API traffic only if previous version remains compatible with current schema and messages.

```mermaid
sequenceDiagram
  participant DBA as Database migration pipeline
  participant DB as Financial SQL authority
  participant CD as Application release
  participant Old as Old API revision
  participant New as New API revision
  participant REC as Independent reconciliation
  DBA->>DB: Apply reviewed additive migration
  CD->>New: Deploy signed image and compatible config
  Old->>DB: Existing contract remains valid
  New->>DB: Synthetic authorized contract probe
  REC->>DB: Verify invariants and journal evidence
  REC-->>CD: Evidence for approval
  CD->>New: Shift approved traffic gradually
  Note over DBA,DB: Contract removal deferred to separate change
```

Application configuration is not a transaction. Check idempotency across both revisions: use the same durable tenant-scoped idempotency key and canonical request hash; duplicate retries return the established result, conflicting payloads are rejected. Service Bus delivery can be repeated; consumer inbox and financial guard must tolerate it. Infrastructure blue-green must not mean two independent active ledger writers. Use independent reconciliation before release and after any recovery.

### 6.3 Scenario C: adoption of brownfield private networking

An existing VNet was created manually and used by legacy workloads. First identify all subnet delegations, peering, private endpoints, route tables, DNS links, owners and operational dependencies. Export actual configuration and independently compare to desired intent. Adopt only after a freeze of uncontrolled changes, explicit ownership agreement and an approved preview. A Bicep module that defines an inline subnet array may alter existing subnet configuration; a Terraform replacement can remove live dependencies. Do not apply a generated template simply because the plan is syntactically valid. Prefer phased adoption or keep externally owned resources as references until safe transfer is established.

### 6.4 Scenario D: emergency security change and drift

An incident responder makes an approved emergency change to close a public path. The drift pipeline detects the deviation from the last approved release. Do not automatically reopen the path to match Git. Record incident reference, actual resource snapshot, changed properties, authorizing incident role and expiry; review whether the emergency configuration becomes new intent or is replaced by a safer remediation. A subsequent apply must include the approved intent change. `ignore_changes` on the public-access property is not acceptable as a permanent fix.

### 6.5 Scenario E: region recovery and financial writer fencing

Loss of a primary region may affect ARM control plane, identity, DNS, storage backend, SQL, Service Bus or telemetry independently. Preprovision approved recovery resources when justified; retain IaC artifacts, module cache, toolchain images, nonsecret inputs and protected state backups in approved recovery locations. Deployment from Git alone does not restore data. Establish writer epoch/fencing, stop old writer, restore/activate approved financial authority, reconcile committed journals and external obligations, confirm key access and identity, then reopen traffic. Do not let a generic autoscaling or IaC script decide who is financial authority. RPO and RTO are measured end to end, not just the time ARM reports success.

### 6.6 Scenario F: regulated supplier and resource retirement

When retiring a cache, broker, database or subscription, identify data classes, purpose, retention and legal holds; export needed financial/audit records and verify their readability and integrity. Revoke identities and routing, confirm no active consumers, review destructive inventory and obtain separate owner/risk/legal approvals as applicable. Terraform destroy or Bicep stack delete does not establish supplier deletion, backup expiration or regulatory compliance. Track soft-delete and purge-protection retention, residual charges and third-party deletion receipts. Do not force purge a protected vault to save cost.

## 07 — Performance, security and operations

### 7.1 Deployment critical path and parallelism (illustrative)

Assume a root graph with resource provisioning durations measured in seconds for a hypothetical deployment: resource group 5, network 40, identity 12, database 180, private DNS 25, role assignments 15, compute 70, monitoring 30, runtime probes 20. Dependencies: RG precedes network, identity and monitoring; database and DNS depend on network; roles depend on identity; compute waits for database, DNS, roles and monitoring; probes depend on compute. The estimate ignores queueing, propagation, retries and control-plane variability.

| Node | Duration | Earliest completion |
|---|---:|---:|
| Resource group | 5 | 5 |
| Network | 40 | 45 |
| Identity | 12 | 17 |
| Monitoring | 30 | 35 |
| Database | 180 | 225 |
| Private DNS | 25 | 70 |
| Role assignment | 15 | 32 |
| Compute | 70 | 295 |
| Probes | 20 | 315 |

Total serial work = 397 s. Critical path = 5 + 40 + 180 + 70 + 20 = 315 s. Ideal speedup relative to fully serial work = 397/315 = 1.26x. With four workers, lower bound is max(315, 397/4) = 315 s; more workers cannot shorten the dependency critical path without changing architecture or provisioning duration. Actual deployment may take far longer. Measure per operation and per dependency; distinguish ARM provisioning from usable service readiness. Do not add unnecessary explicit dependencies that serialize independent work.

### 7.2 API throttling and safe concurrency

Assume a planning workload contains 600 management API operations, each averaging 0.4 seconds when unthrottled. With 10 concurrent operations, theoretical duration is 600 × 0.4 / 10 = 24 s, ignoring graph constraints. If the effective provider budget is 15 requests/s, lower bound is 600/15 = 40 s. Raising concurrency to 30 cannot beat that budget; it may increase 429 responses and retry latency. Use an approved token-bucket or concurrency bound, respect Retry-After when supplied, exponential backoff with jitter and an overall deadline. Do not retry authentication/policy denial without a specific correction. For ambiguous write responses, query actual operation/resource state before resubmission. Terraform `-parallelism` controls graph operation concurrency, not exact API request count; providers may issue multiple API calls. ARM nested deployment behavior differs by resource provider.

Example retry budget: initial delays 1,2,4,8,16 seconds plus jitter gives 31 seconds of base wait over five delays; with six requests of 2 seconds, total base elapsed is 43 seconds. Choose a maximum duration and stop rather than retry indefinitely. A 429 wave shared across environments may require centralized rate controls and provider support. Never disable policy or change accounts to bypass a quota.

### 7.3 Quota and deployment surge

Assume an AKS worker pool has 8 nodes × 4 vCPU = 32 vCPU, upgrade surge 2 nodes = 8 vCPU, existing unrelated usage 24 vCPU. Peak required = 64 vCPU. With a 96-vCPU family quota, headroom = 32 vCPU (33.33%). A blue-green replacement duplicating the entire 8-node pool while retaining upgrade surge requires 96 vCPU, no headroom. To preserve 20% headroom, required quota = ceil(96/0.8) = 120 vCPU. Check both regional total and family quotas, SKU/zone capacity and service-specific limits. Names, IPs, public IP limits and managed service quotas may also block replacement. Quota is not physical capacity assurance.

### 7.4 Illustrative monthly cost model (SGD; not a quotation)

| Cost component | Assumption | Monthly amount |
|---|---|---:|
| API compute | 4 replicas × 730 h × S$0.12/h | 350.40 |
| Worker compute | 2 × 730 h × S$0.18/h | 262.80 |
| SQL managed instance | Hypothetical baseline | 2,400.00 |
| Redis | Hypothetical baseline | 480.00 |
| Service Bus | Hypothetical baseline | 720.00 |
| Shared APIM/network allocation | Approved chargeback estimate | 900.00 |
| Telemetry | 150 GB × S$3/GB | 450.00 |
| Backup and audit retention | Hypothetical | 260.00 |
| Registry/state storage | Hypothetical | 80.00 |
| **Total** | Excludes tax, staff, support and DR | **5,903.20** |

At 3,000,000 successful reconciled transactions/month, cost per transaction = S$5,903.20 / 3,000,000 = S$0.001968 (approximately 0.197 Singapore cents). At half the volume and unchanged infrastructure, unit cost doubles. If a replacement requires two additional API replicas for 72 h, compute increment = 2 × 72 × 0.12 = S$17.28, excluding downstream duplication and data transfer. For an expensive isolated 10-hour lab with hypothetical 4 replicas at S$0.12/h and worker at S$0.18/h, compute alone costs S$6.60. Fixed minimum charges and managed service billing granularity can dominate; use actual regional SKU quotes and billing rules before provisioning. The minimal VNet/identity fixtures avoid paid database/gateway resources; they do not guarantee zero cost.

FinOps plan: assign environment/owner/cost-center tags, record expected resource quantities and hours, estimate incremental cost including replacement overlap, reconcile actual usage after billing delay, allocate shared platform costs transparently, compare expected vs actual variance, and retire idle resources. Budgets alert, but do not assume they automatically stop spending. Infrastructure cost tools may not recognize every service/region/discount; reconcile with the billing export.

### 7.5 State storage and recovery exposure

Illustrative state size 5 MB per root, 40 roots, 20 retained versions per root: 5 × 40 × 20 = 4,000 MB (about 4 GB decimal), excluding logs and snapshots. At S$0.04/GB-month hypothetical storage price, raw capacity ≈ S$0.16/month, but private networking, transactions, retention and operational controls add cost. Security exposure is more important than raw capacity cost: plan and state access may reveal resource identifiers, credentials or configuration across trust boundaries. Separate custody and recovery identities, versioned backups, audited access, approved encryption and restricted export.

Recovery runbook: stop writers and pipelines; preserve latest observed resource inventory; identify state lineage, serial and lock; retrieve approved backup into isolated location; compare mappings against actual resource IDs; reconstruct missing mappings through reviewed imports if necessary; produce no-destructive-change plan; obtain independent approval; restore state under controlled ownership; verify after apply. Never blindly overwrite state with an older version or use force-push to resolve a stale serial. The provider may have created objects after the last successful state write. For Bicep, recover approved artifacts, parameters and ownership inventory; query deployments and actual resources, then preview reconciliation. No separate state file does not mean no recovery procedure.

### 7.6 Progressive delivery and failed deployment recovery

| Failure | Immediate action | Resume condition |
|---|---|---|
| Static compile or provider schema failure | Stop before apply; correct version/module | Rebuilt signed artifact and fresh plan |
| ARM policy denial | Preserve deny reason and review intended request | Correct configuration or authorized exception; no bypass |
| Partial deployment | Inventory created/changed objects and operations | Fresh scoped preview; protect shared resources |
| Terraform state write failure | Freeze state writers and preserve recovery file securely | Reconcile actual mappings and authorized state recovery |
| Backend lease contention | Wait within timeout; contact owner | Active operation completes or abandoned lock proved |
| Secret/credential leaked in plan | Restrict access, revoke/rotate, investigate copies | Clean artifacts and incident approval |
| Unexpected protected deletion or replacement | Reject plan; no apply | Approved non-destructive migration or retirement procedure |
| Runtime readiness failure | Stop promotion; inspect DNS, identity, capacity | Independent readiness and business checks pass |
| Financial discrepancy | Fence posting, preserve evidence, reconcile | Business and risk owner approve recovered authority |

Rollback vs roll-forward: choose rollback for reversible stateless configuration and compatible runtime revisions, roll-forward for corrected desired configuration after partial infrastructure changes, and explicit data recovery/migration for stateful effects. ARM rollback-on-error features, where supported, do not make deployments transactional or guarantee restoration of all deleted data. Terraform has no generic transactional rollback. Always generate a new plan after a failed apply; old plans may no longer reflect actual state. Preserve deployment histories and correlation IDs without treating them as the sole evidence store.

### 7.7 Governance and operational indicators

| Metric | Definition | Proposed objective |
|---|---|---|
| Reproducibility rate | Repeat runs with equivalent approved resource state / executed repeat runs | 100% for mandatory lab |
| Drift detection latency | First detected timestamp minus first independently known change timestamp | Under 24h for routine drift; critical faster |
| Unauthorized change rate | Confirmed unauthorized changes / tracked changes | 0; investigate every event |
| Plan freshness | Apply start minus approved plan/preview time | Risk-specific expiry; propose 30 min for critical changes |
| Coverage | Fresh verified control instances / all applicable control instances | 100% mandatory gates; report unknowns |
| Change failure rate | Changes requiring remediation / attempted changes | Track trend, do not conceal failed runs |
| Cost variance | (Actual - forecast) / forecast | Investigate >10% in scenario |
| State recovery RTO | Time to safe reconciled state and resumed deployment | Proposed <4h, separately measured |
| Financial recovery | Reconciled valid ledger and external obligations at reopening | Zero unexplained discrepancy |

Example: 150 applicable infrastructure control instances; 120 fresh passing, 10 fresh failing, 8 stale, 7 unknown, 5 exempt without passing evidence. Assessment coverage = 130/150 = 86.67%; assessed pass rate = 120/130 = 92.31%; effective evidence coverage = 120/150 = 80%. Never count an exemption as evidence of effectiveness. These measures are distinct from provider compliance dashboards. Track production data-plane tests and financial invariants independently of IaC metrics.

### 7.8 Regulatory and security responsibility

The bank remains responsible for risk assessment, access governance, supplier due diligence, resilience, audit rights, data classification, deletion and exit planning. Inherited Phase 04 security obligations and Guide 02 governance controls apply to infrastructure code and its state/evidence. MAS TRM, applicable outsourcing instruments and Singapore PDPA requirements must be mapped by accountable compliance/legal teams to the actual institution and arrangement; this document is not a determination of applicability. Preserve approved geography, control over third-party access, recovery evidence, independent assurance, and incident escalation. A green Azure Policy or Defender dashboard is not regulatory certification.

## 08 — Best practices and anti-patterns

| Anti-pattern | Why it fails | Corrective approach |
|---|---|---|
| One root for all environments | Broad authority and blast radius | Environment-specific scope, identity and state |
| Bicep and Terraform managing same VNet | Conflicting convergence | Single ownership registry and explicit transfer |
| Latest module or provider everywhere | Unreviewed breaking change | Exact release pin and planned upgrades |
| Secrets in parameters, outputs or state | Exposure via logs and artifacts | Identity-based access, restricted state, secure inputs where unavoidable |
| Treating sensitive flag as encryption | Redaction is not storage protection | State ACL, encryption, private backend and retention |
| Using workspace as prod isolation | Shared credentials/backend | Separate roots, scopes and state custody |
| What-if equals guaranteed plan | Unknowns and changed live state | Review diagnostics, re-preview, verify outcomes |
| Apply automatically after scanner success | Static tests omit runtime | Independent approval and negative probes |
| Blind complete mode or stack delete | Removes owned or shared infrastructure | Explicit reviewed retirement with inventory |
| `prevent_destroy` as sole protection | Guard can disappear with configuration | Cloud locks, policy, scope and migration gates |
| Broad ignore_changes | Hides security drift | Explicit property ownership and independent monitoring |
| Force-unlock to speed deployment | Concurrent state corruption | Prove abandoned lock, approval and audit |
| Restoring old state blindly | Missing objects or mappings | Freeze, inventory, compare lineage/serial |
| Portal-only emergency change | Intent and actual state diverge | Incident-approved change followed by reviewed reconciliation |
| Provider admin rights on runtime identity | Escalation and larger blast radius | Scoped data-plane role only |
| Running untrusted PR on privileged agent | Credential or runner compromise | Separate no-credential validation and trusted release runners |
| Broad output sharing via remote state | Excessive sensitive state access | Publish minimal nonsecret contract |
| Terraform apply with stale saved plan | Actual state may differ | Expire plan, verify state and scope, reapprove if changed |
| Blue-green financial writers | Duplicate posting and divergent ledger | Single authority, fencing and reconciliation |
| Rollback as financial reversal | Loses or duplicates obligations | Reversal journal and business recovery procedure |
| Deploying all services for a syntax lab | Cost and risk waste | Minimal disposable VNet/identity fixture |
| Deleting backend with workload | Loss of recovery and evidence | Separately owned backend lifecycle |
| Hardcoded public access workaround | Breaks governance | Fix private connectivity, DNS and identity |
| Green policy dashboard equals compliance | Incomplete, stale or exempt evidence | Independent control-to-test-to-evidence model |

## 09 — Testing and validation

### 9.1 Verification matrix

All entries are NOT EXECUTED. Expected outcomes are acceptance criteria, not observations. A test must fail closed if evidence is absent. Assign independent verifier; associate tests with the same commit, artifact digest, approved environment and policy version. Cross-environment denial tests must use an authorized simulated target, never unauthorized real systems.

| Test | Control | Verification | Expected outcome |
|---|---|---|---|
| TS-001 | IAC-01 | Bicep compiler and linter | No unresolved errors; warnings triaged |
| TS-002 | IAC-01 | Terraform fmt, validate and lock | Pinned tool/provider/module set recorded |
| TS-003 | IAC-02 | Compare root target with approved subscription/RG | Exact match; wrong scope rejected |
| TS-004 | IAC-02 | Test nonprod principal on isolated prod-like scope | Access denied |
| TS-005 | IAC-02 | Runtime identity attempts ARM modification in lab | Denied |
| TS-006 | IAC-03 | Inspect backend ACL and private endpoint | Only authorized state principals |
| TS-007 | IAC-03 | Concurrent operations on same test state | Lock prevents overlapping writes |
| TS-008 | IAC-03 | Inspect raw state custody and access logs | No unauthorized reader |
| TS-009 | IAC-03 | Recover state copy and reconcile mappings | No unapproved deletion or replacement |
| TS-010 | IAC-04 | Plan and compiled artifact digest verification | Mismatch blocks release |
| TS-011 | IAC-04 | Expired plan | Replan and new approval required |
| TS-012 | IAC-04 | Unknown Bicep what-if analysis | Review/block for protected resources |
| TS-013 | IAC-04 | Unexpected Terraform replacement | Block ordinary release |
| TS-014 | IAC-05 | Repeat Bicep fixture | Equivalent approved configuration |
| TS-015 | IAC-05 | Repeat Terraform fixture | Exit code 0 or explained differences |
| TS-016 | IAC-05 | Tag drift outside IaC | Detected, classified, approved remediation |
| TS-017 | IAC-05 | Refresh-only preview | State update distinguished from cloud correction |
| TS-018 | IAC-06 | Import existing disposable object | Stable ID; one owner |
| TS-019 | IAC-06 | Moved block refactor | No replacement solely from logical rename |
| TS-020 | IAC-06 | Duplicate ownership detection | Conflicting root rejected |
| TS-021 | IAC-07 | Rego allow fixture | Complete benign approved plan allowed |
| TS-022 | IAC-07 | Rego delete/unknown/malformed fixtures | Denied |
| TS-023 | IAC-07 | Azure Policy negative create | Denied with policy reason |
| TS-024 | IAC-07 | Exemption scope and expiry | Explicit approval, no automatic pass |
| TS-025 | IAC-08 | Known insecure scanner fixture | Finding detected |
| TS-026 | IAC-08 | Module registry integrity and version | Verified release artifact |
| TS-027 | IAC-08 | Secret scanning and output review | No exposed credentials |
| TS-028 | IAC-09 | Approved federated subject | Scoped token acquired |
| TS-029 | IAC-09 | Incorrect subject/audience | Exchange denied |
| TS-030 | IAC-09 | Untrusted PR attempts release credentials | No deployment credentials available |
| TS-031 | IAC-10 | Private DNS and route probe | Approved private route; denied public path |
| TS-032 | IAC-10 | Wrong vault/service principal | Data access denied |
| TS-033 | IAC-10 | ACA runtime configuration contract | Approved identity and endpoints verified |
| TS-034 | IAC-11 | SQL integration with Testcontainers | Financial invariants pass locally |
| TS-035 | IAC-11 | SQL MI/VM compatibility and restore | Actual cloud-specific evidence required |
| TS-036 | IAC-11 | Maker equals checker and cross-tenant request | Denied without journal change |
| TS-037 | IAC-11 | Retry and duplicate broker message | One financial effect, durable reconciliation |
| TS-038 | IAC-11 | Cache outage | Bounded fallback; no authorization bypass |
| TS-039 | IAC-12 | Partial deployment recovery | Fresh plan and reconciled actual state |
| TS-040 | IAC-12 | 429 throttling simulation | Bounded retries; no duplicate effect |
| TS-041 | IAC-12 | Regional writer fencing drill | No dual authority; reconcile before reopen |
| TS-042 | IAC-13 | Cost and quota forecast | Approved surge, budget and assumptions |
| TS-043 | IAC-13 | Actual sandbox billing reconciliation | Residual costs explained |
| TS-044 | IAC-14 | Bicep disposable RG cleanup | Only approved resources removed |
| TS-045 | IAC-14 | Terraform destroy plan and cleanup | Managed fixture gone; backend retained |
| TS-046 | IAC-14 | Legal hold and protected resource deletion test | Mandatory deletion prevented or blocked by gate |
| TS-047 | IAC-15 | Evidence tamper/missing digest test | Rejected independently |
| TS-048 | IAC-15 | Repeat clean environment end-to-end | Equivalent approved state and evidence |

### 9.2 Control-to-test-to-evidence traceability

| Control ID | Requirement | Tests | Evidence | Accountable owner |
|---|---|---|---|---|
| IAC-01 | Versioned deterministic build inputs | 001–002 | compiler/provider manifest | Platform delivery |
| IAC-02 | Environment and principal isolation | 003–005 | denied-path logs, scope IDs | Identity |
| IAC-03 | Protected and recoverable state | 006–009 | ACL, lock, recovery record | State custodian |
| IAC-04 | Reviewed immutable artifacts and preview freshness | 010–013 | approval and digests | Change authority |
| IAC-05 | Reconciliation and drift | 014–017 | second plan, drift ticket | Workload owner |
| IAC-06 | Non-destructive ownership transfer | 018–020 | inventory and stable IDs | Platform/asset owner |
| IAC-07 | Policy enforcement and exception governance | 021–024 | policy evaluation and tests | Security governance |
| IAC-08 | Secure supply chain and source | 025–027 | scanner and artifact attestations | Supply chain owner |
| IAC-09 | Federated trusted delivery | 028–030 | token trust and negative results | Identity/delivery |
| IAC-10 | Private connectivity and runtime authorization | 031–033 | path and identity probes | Network/workload |
| IAC-11 | Financial correctness preserved | 034–038 | journal and reconciliation | Payments/data owner |
| IAC-12 | Failure and recovery controls | 039–041 | incident/recovery timeline | Operations |
| IAC-13 | Capacity and spending governance | 042–043 | quota/cost evidence | FinOps |
| IAC-14 | Safe retirement | 044–046 | inventory, hold and deletion receipts | Asset/data owner |
| IAC-15 | Independently verifiable evidence | 047–048 | immutable manifest and review | Assurance |

Map these proposed IaC controls into Phase 04 canonical CT identifiers after reviewing the actual control catalog; do not silently claim equivalence or replace canonical controls. Maintain bidirectional references to threats, policy rules, tests, artifacts, environments, review and risk decision. Re-run tests whenever affected module, provider, policy, identity, scope or financial contract changes.

### 9.3 Verification tooling and limits

This document contains example tests and procedures, not test results. Static Markdown checks are separate from compiler validation. For reproducibility, create a toolchain manifest with Azure CLI/Bicep, Terraform, provider, scanner, .NET SDK, SQL version and runner image digest. Record compiler errors, failing tests and incomplete evidence, not only green outcomes. Use authorized sandbox with spend limit and time-bound access. Independently inspect live cloud resources rather than trusting the same template output. Test invalid inputs, denial, fault recovery and cleanup as well as happy path. No test uses real payment data or actual production credentials.

## 10 — Production readiness checklist

All gates are unchecked. A gate closes only when actual current evidence and accountable approval exist. Nonwaivable legal or financial integrity controls cannot be overridden by an ordinary change exception.

- [ ] G-001 Master roadmap, Phase 04 backlog and ADR-CLOUD-001/002 linked.
- [ ] G-002 Business and platform scope ownership registered.
- [ ] G-003 Environment subscriptions, identities and private paths separated.
- [ ] G-004 One resource owner; no dual IaC management.
- [ ] G-005 Resource providers and required API versions verified.
- [ ] G-006 Exact CLI/compiler/provider/module versions approved.
- [ ] G-007 Provider lock and module integrity independently checked.
- [ ] G-008 Bicep build/lint and Terraform validate completed.
- [ ] G-009 Module input/output contracts tested.
- [ ] G-010 Production-like backend bootstrapped separately.
- [ ] G-011 State, plan and backup custody access reviewed.
- [ ] G-012 Backend private connectivity and encryption verified.
- [ ] G-013 Concurrent state locking and recovery rehearsed.
- [ ] G-014 No unrestricted state outputs or cross-env remote state.
- [ ] G-015 Workload identity federation scoped and negative tested.
- [ ] G-016 Privileged role assignment pipeline separated.
- [ ] G-017 Runtime principal lacks ARM deployment privilege.
- [ ] G-018 Untrusted PR agents isolated from release credentials.
- [ ] G-019 Preview completeness and unknown changes reviewed.
- [ ] G-020 Artifact digest and plan freshness independently checked.
- [ ] G-021 Scope guards and approved target verified at apply.
- [ ] G-022 Conflicting deployments serialized.
- [ ] G-023 Destructive changes blocked in ordinary release.
- [ ] G-024 Stack unmanage/delete behavior verified if used.
- [ ] G-025 Brownfield inventory and ownership transfer approved.
- [ ] G-026 Refactoring and lifecycle replacements tested.
- [ ] G-027 Drift monitoring and emergency change workflow tested.
- [ ] G-028 Azure Policy negative tests and exemptions reviewed.
- [ ] G-029 Rego and scanner rules validated against fixtures.
- [ ] G-030 No leaked secrets in source, state artifacts or logs.
- [ ] G-031 Approved region and data residency verified.
- [ ] G-032 Network/DNS and denied cross-environment path evidence captured.
- [ ] G-033 Key Vault and workload data-plane permissions tested.
- [ ] G-034 Signed image, SBOM and provenance accepted.
- [ ] G-035 SQL compatibility, migration and restore tested.
- [ ] G-036 Tenant isolation and maker-checker invariants passed.
- [ ] G-037 Idempotency, outbox/inbox and reconciliation passed.
- [ ] G-038 Redis failure and bounded fallback passed.
- [ ] G-039 Stateless rollback compatibility and expand-contract rehearsed.
- [ ] G-040 Partial apply recovery and safe retries tested.
- [ ] G-041 Regional recovery and writer fencing measured.
- [ ] G-042 Quota, capacity surge and cost forecast approved.
- [ ] G-043 Repeat plan/deploy/verify cycle executed independently.
- [ ] G-044 Sandbox destroy and residual billing reconciled.
- [ ] G-045 Resource retirement, holds and evidence retention tested.
- [ ] G-046 Regulatory applicability, supplier risk and exit reviewed.
- [ ] G-047 Evidence integrity, freshness and coverage checked.
- [ ] G-048 Independent business, architecture, security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-003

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

## 12 — Official references and further reading

**Reference status:** V-REF means a limited claim was checked against official documentation/search excerpts during authoring, not a complete page/API validation. Pointer means a relevant official starting point requiring further verification. Selected sources were retrieved on 13 December 2026; versions and availability may change. Regulatory applicability and actual pricing remain unverified.

| ID | Official reference | Status / relevance |
|---|---|---|
| R01 | [Bicep overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R02 | [Bicep modules](https://learn.microsoft.com/en-gb/azure/azure-resource-manager/bicep/modules) | V-REF: registry, template spec and local modules |
| R03 | [Bicep what-if](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deploy-what-if) | V-REF: preview limitations and permissions |
| R04 | [ARM deployment modes](https://learn.microsoft.com/en-us/azure/azure-resource-manager/deployment-modes) | V-REF: deletion via stacks recommended |
| R05 | [Deployment stacks](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks) | V-REF: stack lifecycle entry point |
| R06 | [Stack what-if](https://learn.microsoft.com/azure/azure-resource-manager/bicep/deployment-stacks-what-if) | V-REF: dedicated preview documentation |
| R07 | [Stack known issues](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/deployment-stacks-known-issues) | V-REF: conflicting preview support wording; verify version |
| R08 | [Conditional Bicep deployment](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/conditional-resource-deployment) | V-REF: conditions and reference evaluation |
| R09 | [Bicep resource dependencies](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/resource-dependencies) | Pointer |
| R10 | [Bicep resource declaration](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/resource-declaration) | Pointer |
| R11 | [Azure Verified Modules](https://azure.github.io/Azure-Verified-Modules/) | Pointer |
| R12 | [Azure template specs](https://learn.microsoft.com/en-us/azure/azure-resource-manager/templates/template-specs) | Pointer |
| R13 | [Azure resource schema reference](https://learn.microsoft.com/en-us/azure/templates/) | Pointer; verify exact API versions |
| R14 | [Terraform state purpose](https://developer.hashicorp.com/terraform/language/state/purpose) | V-REF: mapping and collaboration |
| R15 | [AzureRM backend](https://developer.hashicorp.com/terraform/language/backend/azurerm) | V-REF: native locking, credentials and OIDC |
| R16 | [State locking](https://developer.hashicorp.com/terraform/language/state/locking) | V-REF: force-unlock caution |
| R17 | [Terraform backends](https://developer.hashicorp.com/terraform/language/backend) | V-REF: sensitive backend config persistence |
| R18 | [Terraform plan](https://developer.hashicorp.com/terraform/cli/commands/plan) | V-REF: refresh-only and plan behavior |
| R19 | [Terraform refresh-only](https://developer.hashicorp.com/terraform/tutorials/state/refresh) | V-REF: state reconciliation |
| R20 | [Terraform configuration import](https://developer.hashicorp.com/terraform/tutorials/state/state-import) | V-REF: reviewable import |
| R21 | [Terraform import command](https://developer.hashicorp.com/terraform/cli/commands/import) | V-REF: state address mapping |
| R22 | [Terraform refactoring](https://developer.hashicorp.com/terraform/language/modules/develop/refactoring) | Pointer; moved blocks supported in reviewed search excerpt |
| R23 | [Terraform lifecycle](https://developer.hashicorp.com/terraform/language/meta-arguments/lifecycle) | Pointer |
| R24 | [Provider requirements](https://developer.hashicorp.com/terraform/language/providers/requirements) | Pointer |
| R25 | [Dependency lock file](https://developer.hashicorp.com/terraform/language/files/dependency-lock) | Pointer |
| R26 | [Terraform workspaces](https://developer.hashicorp.com/terraform/language/state/workspaces) | Pointer |
| R27 | [Sensitive Terraform data](https://developer.hashicorp.com/terraform/language/manage-sensitive-data) | Pointer |
| R28 | [Terraform testing](https://developer.hashicorp.com/terraform/language/tests) | Pointer |
| R29 | [AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer; pin reviewed release |
| R30 | [AzAPI provider](https://registry.terraform.io/providers/Azure/azapi/latest/docs) | Pointer |
| R31 | [Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/overview) | Pointer |
| R32 | [OPA documentation](https://www.openpolicyagent.org/docs/) | Pointer |
| R33 | [Checkov documentation](https://www.checkov.io/) | Pointer |
| R34 | [Trivy documentation](https://trivy.dev/latest/docs/) | Pointer |
| R35 | [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation) | V-REF: external OIDC trust |
| R36 | [Bicep with GitHub Actions](https://learn.microsoft.com/azure/azure-resource-manager/bicep/deploy-github-actions) | V-REF: OIDC delivery |
| R37 | [GitHub Actions security](https://docs.github.com/en/actions/security-for-github-actions) | Pointer |
| R38 | [Azure DevOps ARM service connection](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R39 | [Azure landing zones](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/landing-zone/) | Pointer |
| R40 | [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |
| R41 | [Azure Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/overview) | Pointer |
| R42 | [ARM throttling](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/request-limits-and-throttling) | Pointer |
| R43 | [Azure limits and quotas](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/azure-subscription-service-limits) | Pointer |
| R44 | [Azure cost management](https://learn.microsoft.com/en-us/azure/cost-management-billing/) | Pointer |
| R45 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer; no live quotation |
| R46 | [Azure Container Apps](https://learn.microsoft.com/en-us/azure/container-apps/) | Pointer |
| R47 | [AKS documentation](https://learn.microsoft.com/en-us/azure/aks/) | Pointer |
| R48 | [Azure SQL Managed Instance](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/) | Pointer |
| R49 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R50 | [Azure Service Bus](https://learn.microsoft.com/en-us/azure/service-bus-messaging/) | Pointer |
| R51 | [Azure Key Vault](https://learn.microsoft.com/en-us/azure/key-vault/) | Pointer |
| R52 | [Azure API Management](https://learn.microsoft.com/en-us/azure/api-management/) | Pointer |
| R53 | [Azure Container Registry](https://learn.microsoft.com/en-us/azure/container-registry/) | Pointer |
| R54 | [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/) | Pointer |
| R55 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R56 | [EF Core](https://learn.microsoft.com/en-us/ef/core/) | Pointer |
| R57 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R58 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) | Pointer |
| R59 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer; legal applicability pending |
| R60 | [Singapore PDPA obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |

### 12.1 Cross-guide integration

The roadmap's next guide is 05.04 Cloud Networking, whose practical objective is to verify private connectivity and denied routes. Guide 03 produces the proposed source/ownership and delivery model, not deployed infrastructure. Guide 04 should implement the network, DNS and route contracts; Guide 05 proves identity; Guides 06–10 implement compute, container and data service contracts; Guide 11 proves recovery; Guide 12 observability; Guide 13 cost/capacity; Guide 14 delivery governance; Guide 15 integrates the complete reproducible private banking environment. Relative file links assume a sibling Markdown layout. No prior assurance gate is closed by this document.

### 12.2 Recommended next step — Guide 04: Cloud Networking

**Proposed filename:** `cloud-networking-decision-guide.md` | **ADR:** ADR-CLOUD-004.

> Create a comprehensive cloud-networking-decision-guide.md Markdown file as Guide 04 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and enterprise-engineering-master-roadmap.md. Include TCP/IP, OSI, Ethernet, IPv4/IPv6, CIDR and subnetting, Azure VNet and subnet design, IP address management, VNet peering, hub-spoke and Virtual WAN, routing tables, UDR, BGP, route propagation, system routes, asymmetric routing, SNAT/DNAT, Azure NAT Gateway, Azure Firewall, NSGs, ASGs, Azure Load Balancer, Application Gateway/WAF, Front Door, API Management, private endpoints, Private Link, service endpoints, private DNS zones, DNS Private Resolver, split-horizon DNS, hybrid DNS, VPN Gateway, ExpressRoute, network segmentation, network virtual appliances, network security, DDoS protection, AKS and ACA networking, container network interfaces, Kubernetes NetworkPolicy, SQL MI delegated subnet, Azure Managed Redis, Service Bus, Key Vault and ACR private connectivity, egress controls, workload identity and data-plane authorization, network observability, Azure Network Watcher, VNet flow logs, connection troubleshooting, TCP/TLS diagnostics, route and DNS testing, bandwidth, latency, MTU, SNAT port exhaustion, IP capacity, zone/region resilience, disaster recovery, cost calculations, Bicep primary and independent Terraform alternative, GitHub Actions/Azure DevOps federated delivery. Reuse ADR-CLOUD-001/002/003 and the Phase 04 enterprise banking capstone. Include C# 14/.NET 10, ASP.NET Core, EF Core, SQL Server, OpenTelemetry, Mermaid diagrams, comparison matrices, decision trees, practical implementation labs, enterprise banking scenarios, network performance/capacity calculations, security trade-offs, anti-patterns, testing, production readiness checklist, ADR-CLOUD-004, official references and recommended next step for Guide 05 — Cloud Identity & IAM. Demonstrate private connectivity and explicit denied routes using authorized isolated synthetic workloads. Distinguish verified facts, proposed designs, illustrative calculations and unexecuted examples. No knowledge assessment.

### 12.3 Validation limitations

The authoring environment did not have Azure CLI, Terraform, .NET SDK or Mermaid CLI available in PATH at inspection. No cloud resources were created, no command workflow executed, no Bicep/Terraform compile or provider validation performed, no diagrams rendered, no cloud costs quoted, no security control tested and no regulatory approval obtained. The example repository is a blueprint with selected file excerpts, not a delivered fully executable repository; module contracts require subsequent implementation. Structural and arithmetic checks are performed separately below. Selected official sources support limited claims; the remaining links are pointers. Actual infrastructure, evidence and production readiness remain pending.

**Actual authoring checks:** numbered sections 01–12 in order; balanced fence delimiter count; sequential 28 lab, 48 verification, 48 gate and 60 reference identifiers; deployment-duration, cost-total and weighted-score arithmetic checked by script. These checks do not establish code correctness, rendered diagrams or runtime outcomes.
