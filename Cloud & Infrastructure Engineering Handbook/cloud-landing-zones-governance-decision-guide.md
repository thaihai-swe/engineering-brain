# Guide 02 — Cloud Landing Zones & Governance Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.02 of 15 | ADR-CLOUD-002**  
**Baseline:** 13 December 2026. **Status:** authored design and selected reference checks; deployment, execution and independent approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) requires isolated dev/test/prod design. [Guide 01](cloud-architecture-fundamentals-decision-guide.md) proposes managed-service-first Azure, ACA for the API, AKS only where justified, SQL MI compatibility assessment with SQL VM fallback, Azure Managed Redis, Service Bus, Key Vault, Bicep and GitHub OIDC. The [Phase 04 integration review](phase-04-security-engineering-integration-review.md) establishes one durable financial authority, transaction-local authorization, distinct maker/checker, tenant-scoped data, idempotency, outbox/inbox, independent reconciliation, privacy receipts and regional write fencing. Its D02–D16 backlog is not closed by this guide.

| Label | Meaning |
|---|---|
| V-DOC | Observed in preceding handbook sources |
| V-REF | Selected limited claim checked against official documentation |
| P | Proposed design, target, calculation assumption or experiment |
| U | Unknown or unverified |
| E | Executed evidence tied to artifact and environment; none here |
| A | Independent accountable approval; none here |

All topology, roles, thresholds, costs and examples below are P unless specifically identified otherwise. No real customer data, production credentials or real payment rails in labs. Use a dedicated authorized sandbox with spend approval and cleanup ownership. A landing zone is a governed deployment environment, not merely a VNet or a template. It combines identity, resource organization, networking, security, management, governance and automation with operating responsibilities. CAF separates platform landing zones (shared capabilities) from application landing zones (workloads); see R01–R04, V-REF. Enterprise-scale does not mean maximum complexity: start with the smallest hierarchy that enforces necessary boundaries.

### 1.2 Mental models

| Dimension | Question | Design rule |
|---|---|---|
| Scope | Where does a decision apply? | Assign controls to stable policy archetypes, not transient projects |
| Identity | Who can cause an effect? | Separate human, deployment, remediation and runtime principals |
| Connectivity | Which paths exist? | Default deny inter-environment paths; authorize each exception |
| Data | Who can read or change information? | Data-plane authorization is distinct from ARM permissions |
| Lifecycle | Who creates, changes and retires resources? | Versioned vending, ownership, expiration and verified cleanup |
| Evidence | How is control effectiveness proved? | Independent negative tests, not merely green policy dashboards |
| Economics | Who pays for shared capabilities? | Meter, allocate, reconcile; never hide shared costs |

Azure resource hierarchy: Entra tenant establishes directory trust; management groups organize subscriptions; subscriptions define management/billing/quota scopes; resource groups organize lifecycle; resources provide capabilities. Billing agreements have their own hierarchy, not identical to ARM. A resource group location describes its metadata location, not every resource's data residency. Management groups are not network boundaries. Subscription separation is useful but not sufficient: inherited roles, peering, data identities and shared services can defeat isolation. Azure RBAC grants add across assignments; NotActions subtract from a role's allowed actions, not other grants. Azure Policy Deny constrains evaluated resource operations, not arbitrary principal access. Azure deny assignments are a distinct mechanism, generally system-managed (R08). A lock is not data-plane access control. A budget is not a hard spending cap. A private endpoint is not a substitute for authentication.

### 1.3 Governance operating model

Platform product team publishes paved roads, service catalog, vending and network/DNS contracts. Workload teams own application reliability, financial correctness and costs within the boundaries. Security/risk independently challenges risk acceptance; internal audit samples evidence without administering the controls. Finance owns allocation policy. Architecture board owns deviations and ADR review. Use central mandatory guardrails and local deployment autonomy; avoid central ticket queues for every routine change. Escalate novel service/SKU/region choices to design review. Emergency access is exceptional, monitored and periodically tested; do not grant standing Owner to all engineers.

## 02 — Architecture and internal mechanisms

### 2.1 Proposed management hierarchy

```mermaid
flowchart TD
 T[Workforce Entra tenant] --> R[Tenant root management group]
 R --> B[Bank intermediate root]
 B --> P[Platform]
 B --> L[Landing zones]
 B --> S[Sandbox]
 B --> X[Decommissioned]
 P --> C[Connectivity subscription]
 P --> M[Management and monitoring subscription]
 P --> Q[Security evidence subscription]
 P --> I[Identity services subscription if needed]
 L --> N[Nonproduction archetype]
 L --> H[Production archetype]
 N --> D[Payments dev subscription]
 N --> E[Payments test subscription]
 N --> U[Payments UAT subscription]
 H --> G[Payments staging subscription]
 H --> F[Payments production subscription]
 H --> DR[Payments recovery subscription]
```

This is a tailored CAF hierarchy, not the exact Microsoft reference hierarchy. CAF recommends organizing workload groups by policy requirements (for example Online/Corp/Local) and avoiding unnecessary environment-based groups. Here regulated production and nonproduction differ in policy, identity, data and connectivity; if that distinction disappears, simplify groups, retain subscription isolation. Staging uses production-grade guardrails but synthetic data and no production writer. DR belongs under production-grade policy, with distinct roles and geography only after approval. Tenant root stays minimal; bank intermediate root carries bank-wide assignments. Avoid permanent Owner at root. Separate customer CIAM from workforce administration; use an approved Entra External ID configuration for customer authentication, not customer accounts in administrative roles. Separate workforce tenants only when legal, acquisition or administrative trust requirements justify duplicate identity operations; document cross-tenant access and recovery.

### 2.2 Subscription topology and contracts

| Subscription | Resources | Access owner | Boundary |
|---|---|---|---|
| connectivity | Hub VNets, firewall, DNS resolver, ER/VPN | Network platform | No workload write access |
| management | Monitor workspaces, action groups, inventory | Operations | Prod and nonprod access scopes separated |
| security | Evidence storage, Sentinel workspaces as approved | Security operations | Independent custody, restricted ingest/read |
| identity | Optional directory-related infrastructure | Identity team | Not where Entra directory itself lives |
| dev | ACA, SQL lab, cache, broker | Dev team | Synthetic data only |
| test | Dedicated integration fixtures | QA | Separate credentials and endpoints |
| UAT | Release candidate, synthetic scenarios | Business acceptance | No live customer data |
| staging | Prod-like configuration, isolated ledger | Release team | No production settlement routes |
| prod | Approved payment cell | Payments operations | Federated release identity only |
| recovery | Standby and restoration facilities | Recovery team | Writer fenced by default |
| sandbox | Disposable approved experiments | Named lab owner | No corporate/prod peering; expiry and limits |

Within each workload subscription: `rg-pay-<env>-network`, `rg-pay-<env>-app`, `rg-pay-<env>-data`, `rg-pay-<env>-integration`. Split by lifecycle and access, not merely service type. A subnet is a network boundary, not a resource-group boundary. Assign `owner`, `costCenter`, `environment`, `dataClass`, `serviceId`, `managedBy`, `expiry` where applicable; never put secrets or personal data in tags. Names use `<type>-<workload>-<env>-<region>-<nn>` with service-specific length/charset/global uniqueness rules. Resource tags do not automatically inherit from resource groups; use explicit IaC or supported Modify policy and track exceptions.

### 2.3 ARM control path

```mermaid
sequenceDiagram
 participant CI as Federated deployment identity
 participant ARM as Azure Resource Manager
 participant RB as Azure RBAC
 participant PO as Azure Policy
 participant RP as Resource provider
 CI->>ARM: Scoped deployment request
 ARM->>RB: Authorize management operation
 ARM->>PO: Evaluate applicable request policies
 alt Denied by applicable control
 PO-->>ARM: Denial
 ARM-->>CI: Failure with correlation ID
 else Allowed
 ARM->>RP: Provision resource
 RP-->>ARM: Operation result
 ARM-->>CI: Status
 end
 Note over PO,RP: Post-provision evaluation and remediation are asynchronous
```

Conceptual flow, not a guarantee of exact internal ordering for every provider. ARM handles management API requests; providers expose resource types and API versions. Data requests (SQL query, Key Vault secret read, Service Bus message send) have separate endpoint and authorization semantics. Provider registration is per subscription for relevant providers; register approved namespaces using vending identity, check supported locations/API versions and required features. Do not grant application deployers blanket registration authority if provisioning can be centrally managed. Registration does not prove quota or feature entitlement.

### 2.4 Subscription vending state machine

```mermaid
stateDiagram-v2
 [*] --> Requested
 Requested --> Classified
 Classified --> Approved
 Approved --> Provisioning
 Provisioning --> Quarantined: Partial failure
 Quarantined --> Provisioning: Reconcile and retry
 Provisioning --> Validating
 Validating --> Quarantined: Gate failed
 Validating --> Active: Gates passed
 Active --> Suspended: Risk or expiry
 Suspended --> Active: Approved recovery
 Active --> Retiring
 Retiring --> Archived: Evidence and deletion verified
 Archived --> [*]
```

Use immutable request ID, idempotent operation journal and authoritative mapping from service/environment to subscription GUID. Validate billing authority and enrollment model before attempting subscription creation. Request includes owner, criticality, region, data class, connectivity, RTO/RPO, quota, budget, expiry, identity groups and ADR. Platform workflow creates or adopts subscription, places in correct group, registers providers, configures roles/policy/network/logging/budget, validates isolation, then releases ownership. A partially configured subscription is quarantined, not handed to app team. Moving a subscription changes inherited assignments and potentially disrupts resources: preview effective roles, policy applicability, exemptions and dependencies. Retirement requires retention/legal-hold check, backup/export, revoke access, unlink DNS/peering, remove locks under approval, delete resources, reconcile residual charges and archive evidence. Subscription cancellation follows billing agreement and provider retention processes.

### 2.5 Identity architecture and explicit access boundaries

```mermaid
flowchart LR
 H[Human operator] --> P[PIM eligible role and approval]
 G[GitHub environment OIDC] --> F[Per-environment deployment principal]
 A[Azure DevOps federated service connection] --> F2[Alternative deployment principal]
 F --> ARM[Scoped ARM operations]
 F2 --> ARM
 P --> ARM
 APP[ACA API managed identity] --> SQL[(Scoped SQL user)]
 APP --> KV[Key Vault key or secret scope]
 WK[AKS workload identity] --> SB[Service Bus receiver role]
 REC[Reconciliation identity] --> RO[Independent read scope]
 ARM -. not runtime credentials .-> APP
```

Use Entra groups for human assignments, eligible PIM with approval/MFA/time limit where appropriate, access reviews, monitored emergency access accounts and independent recovery exercises. Directory roles differ from Azure resource roles. Custom roles use explicit Actions/DataActions and assignable scopes; no blanket wildcard for routine deployer, no roleAssignments/write or policyExemptions/write. Account for escalation via VM extensions, deployment scripts, managed identity assignment, listKeys/action and modifying code executed by powerful identities. Workload deployment is privileged even without direct SQL data permissions; review reachable runtime identity powers. Separate deployment, role assignment, policy assignment, remediation, evidence and runtime principals. Federated credentials bind issuer/subject/audience; protect the GitHub environment or Azure DevOps connection, repository, branch and approval chain. OIDC removes stored long-lived secret, not trust in pipeline code. Avoid shared identities across environments. AKS service account federation binds exact namespace/service account and issuer. ACA uses managed identity; use explicit identity client ID when multiple user-assigned identities exist. Role changes can have propagation delay; verify actual authorization, not just assignment listings.

| Principal | Dev | Test | UAT | Stage | Prod | DR |
|---|---|---|---|---|---|---|
| dev deploy | scoped write | deny | deny | deny | deny | deny |
| QA deploy | deny | scoped write | deny | deny | deny | deny |
| UAT deploy | deny | deny | scoped write | deny | deny | deny |
| stage release | deny | deny | deny | scoped write | deny | deny |
| prod release | deny | deny | deny | deny | scoped write | deny |
| DR release | deny | deny | deny | deny | deny | scoped write |
| runtime principal | own data only | own data only | own data only | own data only | own data only | fenced standby |
| security reader | evidence only | evidence only | evidence only | evidence only | evidence only | evidence only |

Deny here is desired effective result, not an assertion that Azure RBAC supports arbitrary user-authored deny assignments. Prove with actual authorized negative requests from each principal. Check inherited group membership, service principals, indirect escalation paths and data-plane roles. Network paths, identity grants and application tenant authorization must all independently hold.

### 2.6 Network topology and trust boundaries

```mermaid
flowchart LR
 Internet[Customers] --> Edge[Approved WAF and APIM ingress]
 Corp[Bank on-premises] --> HubP[Production hub firewall and DNS]
 Edge --> Prod[Prod spoke ACA and optional AKS]
 HubP --> Prod
 HubP --> DR[Recovery spoke fenced]
 Lab[Developer access] --> HubN[Nonproduction hub firewall and DNS]
 HubN --> Dev[Dev spoke]
 HubN --> Test[Test spoke]
 HubN --> UAT[UAT spoke]
 HubN --> Stage[Staging spoke]
 Prod --> PE[Private endpoints]
 PE --> Data[(SQL MI or VM / Redis / SB / KV)]
 Prod --> Logs[Approved telemetry ingestion]
 Test --> Logs
 Logs --> Sec[Restricted security readers]
```

No prod/nonprod hub peering by default. Staging inherits prod-grade governance but remains network isolated; its placement in nonprod connectivity is deliberate. Production hub contains approved ingress/egress and hybrid routes. Sandbox isolated from both hubs. Hub-spoke peering is not transitive by itself; UDRs, forwarding and firewall policy determine paths. NSGs constrain subnet/NIC traffic; Azure Firewall centrally enforces network/application egress rules; neither grants application authorization. Disable public access on data services where supported and required; Private Link endpoints map to a specific resource service, with service-specific DNS and approval. A private endpoint alone does not disable the public endpoint. SQL MI is a VNet-injected service with service-specific networking requirements; do not model every data service as an identical endpoint. Private DNS zones and DNS Private Resolver forward approved suffixes; avoid conflicting zone ownership, broad VNet linking and accidental public fallback. Test resolution from actual runtime and pipeline runner. ExpressRoute provides private connectivity, not automatic end-to-end encryption; assess encryption requirements. VPN Gateway can provide encrypted tunnels; design redundant paths, route filters and BGP failover. Virtual WAN can simplify large branch/region networks, but validate routing intent, cost, segmentation and feature limits before replacing hubs.

| Source → target | Expected path | Required evidence |
|---|---|---|
| Internet → APIM | approved ingress only | TLS, WAF, token tests |
| Internet → SQL/Redis/KV | denied | public endpoint negative probe |
| Dev → prod private endpoint | denied | DNS, route and connection test |
| Test deployer → prod ARM | denied | actual 403 with correlation ID |
| Prod API → own SQL | allowed restricted user | login + allowed procedure; direct write denied |
| Prod API → other tenant account | denied | resource authorization test |
| AKS settlement → own queue | scoped receive | correct queue allowed, other queue denied |
| DR worker → live ledger | denied until fencing protocol | failover drill and epoch evidence |
| Prod telemetry → collector | allow ingestion only | no read-back and redaction tests |

### 2.7 Azure Policy architecture

Definitions describe a rule and effect; initiatives group definitions with stable policyDefinitionReferenceId; assignments bind scope, parameters, enforcement and optional identity; exemptions document scoped exceptions against assignments. Parent assignments apply to descendants unless applicable exclusions/exemptions; child assignment cannot simply override an ancestor Deny. Definitions are not enforcement until assigned. Built-in versions can evolve; pin supported versions where possible and track changes. Resource provider aliases and modes determine which properties/resources are evaluated. V-REF R05–R07: remediation for Modify and DeployIfNotExists uses assignment identity, distinct from evaluation; existing resources require remediation tasks. Exempt is not compliant.

```mermaid
flowchart TD
 D[Versioned definitions] --> I[Initiative with control IDs]
 I --> A[Assignment at archetype scope]
 A --> E[Request and periodic evaluation]
 E --> S[Compliance state and timestamp]
 S --> R[Remediation plan for supported effects]
 R --> M[Least privilege remediation identity]
 M --> V[Re-evaluate and independently test]
 S --> X[Exception review with expiry]
 X --> V
 V --> C[Evidence custody and release decision]
```

| Effect | Purpose | Timing / trap |
|---|---|---|
| Audit | report property violation | no blocking |
| Deny | reject matching create/update requests | does not repair existing resources |
| AuditIfNotExists | detect missing related resource | post-provision, not synchronous guarantee |
| DeployIfNotExists | deploy related configuration | delayed, scoped identity and template needed |
| Modify | alter supported properties/tags | alias modifiability; conflict effect; remediation |
| Disabled | skip rule | controlled temporary change only |
| Manual | manual attestation | evidence and expiration matter |

Rollout: discover aliases, audit/dry-run, quantify affected resources and exceptions, pilot in sandbox, remediate, test rollback, progressively enforce in nonprod then prod, observe denied operations and failures. `DoNotEnforce` permits evaluation without enforcing assignment effects on requests; do not equate it with Disabled. Check effect-specific behavior. Exclusion (`notScopes`) removes scope from evaluation; exemption remains visible and can carry expiry, category Waiver/Mitigated and justification. Expired exemption object may remain but no longer applies; independently alert and remove after review. Never allow application deployer to create its own waiver. Remediation identities can modify resources; grant only necessary operations at target scope, track completion and verify service behavior, not just job success.

## 03 — Capability comparison matrices

### 3.1 Operating and topology choices

| Choice | Benefit | Cost/risk | Decision |
|---|---|---|---|
| Single subscription all environments | minimal setup | shared quota and broad blast radius | rejected for banking |
| Separate subscriptions, same tenant | scope and quota isolation, unified identity | inherited grant risk | default with negative tests |
| Separate tenants | directory isolation | duplicate lifecycle, cross-tenant complexity | conditional |
| Centralized platform | consistent guardrails | bottleneck/shared failure | central guardrails only |
| Fully decentralized | autonomy | inconsistent policy, duplicated services | reject unrestricted model |
| Hub-spoke | explicit routes and isolation | operational route/DNS ownership | initial baseline |
| Virtual WAN | managed large-scale transit | cost and routing constraints | assess for scale |
| Shared cluster all envs | lower infrastructure cost | node/control-plane and privilege coupling | reject production sharing |
| Dedicated workload cluster | Kubernetes controls | operational overhead | only where justified |
| ACA environment per boundary | reduced cluster operations | service-specific networking/quotas | preferred API runtime |

### 3.2 Responsibility matrix (R responsible, A accountable, C consulted, I informed)

| Activity | Platform | App | Security/risk | Finance | Audit | Business |
|---|---|---|---|---|---|---|
| Vending workflow | A/R | C | C | C | I | I |
| Workload release | C | R | C | I | I | A |
| Policy baseline | R | C | A | I | I | C |
| Risk exception | C | R | C | I | I | A* |
| Evidence custody | R | C | A | I | C | I |
| Cost allocation | R | C | I | A | I | C |
| Reconciliation | C | R | C | I | C | A |
| Independent audit | I | I | C | I | A/R | I |

*Actual risk acceptance authority depends on delegated limits; above appetite escalate to designated committee. No self-approval or waiver of binding requirements. Internal audit remains independent, not release operator.

### 3.3 Controls by enforcement layer

| Requirement | Primary | Supporting | Cannot prove alone |
|---|---|---|---|
| Approved location | Azure Policy | IaC, contracts, service inventory | data residency of all copies |
| No public data endpoint | Policy + network | Private Link/DNS, probe | tenant authorization |
| Least privilege | RBAC + data roles | PIM, access review | absence of indirect escalation |
| Required tags | IaC + Modify/Deny | Resource Graph | real owner accuracy |
| Delete protection | locks + approvals | backup, roles | immutable data |
| Artifact trust | signed digest + admission | SBOM, CI approvals | financial correctness |
| Audit custody | separate restricted store | Activity Log, diagnostics | completeness without receipts |
| Budget | Cost Management alerts | quotas, workload limits | hard spend cap |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[New workload request] --> B{Sensitive or critical?}
 B -->|Yes| C[Production-grade archetype]
 B -->|No| D[Nonproduction or sandbox archetype]
 C --> E{Live financial authority?}
 E -->|Yes| F[Dedicated prod subscription and writer controls]
 E -->|No| G[Isolated staging or recovery]
 D --> H{Needs shared corporate connectivity?}
 H -->|Yes| I[Governed nonprod spoke]
 H -->|No| J[Isolated expiring sandbox]
 F --> K[Approve region identity quota and cost]
 G --> K
 I --> K
 J --> K
 K --> L{Mandatory evidence complete?}
 L -->|No| M[Quarantine and remediate]
 L -->|Yes| N[Activate workload zone]
```

Decision sequence: classify information and critical services; decide tenant trust; select policy archetype and subscription; assign ownership and cost center; select approved regions/SKUs; allocate network and DNS; establish identity and role boundaries; determine logging and retention; reserve quota; test isolation; approve release. Hard constraints precede weighted scoring. An inexpensive option with failed residency, maker-checker or writer-fencing gate is ineligible, not merely lower score. Example eligible options: hub-spoke vs Virtual WAN score on isolation 30%, operability 25%, recovery 20%, cost 15%, portability 10%. Ratings hub (5,4,4,4,3) gives 4.2; WAN (4,4,4,3,3) gives 3.75. P scores, not measured; collect route/incident and bill evidence before deciding. Use one IaC owner per resource: Bicep primary, Terraform alternative for separately owned lab, never dual management.

## 05 — Practical implementation examples

### 5.1 Repository and execution contract

```text
bank-platform/
  governance/{controls,policies,initiatives,exemptions}/
  platform/{management-groups,subscriptions,connectivity,identity,monitoring}/
  modules/{network,dns,role-assignment,diagnostics,workload}/
  environments/{dev,test,uat,stage,prod,dr,sandbox}/
  terraform-lab/
  src/{Payments.Api,Settlement.Worker,Reconciliation.Worker}/
  tests/{Policy,Infrastructure,Security,Integration}/
  evidence/{manifests,results,approvals}/
  .github/workflows/
```

Examples are illustrative fragments, not a deployable complete repository. All IDs are placeholders; resolve supported API versions, aliases, region/SKU and role definitions before execution. Run plan/what-if and sandbox tests first. Never execute against production using tutorial credentials. For each module specify owner, inputs, outputs, allowed scope, test cases, version, rollback strategy and cost. Do not output secrets.

### 5.2 Vending request contract

```json
{
  "requestId": "LZ-PAY-DEV-001",
  "serviceId": "payments",
  "environment": "dev",
  "archetype": "nonproduction",
  "dataClass": "synthetic",
  "ownerGroup": "payments-dev-operators",
  "costCenter": "CC-PAY",
  "requestedRegion": "southeastasia",
  "monthlyBudgetSgd": 1500,
  "connectivityProfile": "nonprod-isolated-spoke",
  "requiresPublicDataEndpoint": false
}
```

The requested region is not an approved residency determination. Store approvals separately; validate request schema, caller authorization, allowed environment, billing and budget. Provisioning service obtains actual subscription ID and performs idempotent reconciliation; do not trust caller-provided arbitrary management group IDs. Prevent duplicate active requests by unique `(serviceId,environment)` mapping. If policy assignment succeeds but DNS fails, record partial state and retry; don't blindly delete subscriptions.

### 5.3 Management group Bicep skeleton

```bicep
targetScope = 'tenant'
param bankRootId string
param tenantRootId string
resource bank 'Microsoft.Management/managementGroups@2023-04-01' = {
  name: bankRootId
  properties: {
    displayName: 'Bank'
    details: { parent: { id: '/providers/Microsoft.Management/managementGroups/${tenantRootId}' } }
  }
}
resource platform 'Microsoft.Management/managementGroups@2023-04-01' = {
  name: '${bankRootId}-platform'
  properties: {
    displayName: 'Platform'
    details: { parent: { id: bank.id } }
  }
}
resource landing 'Microsoft.Management/managementGroups@2023-04-01' = {
  name: '${bankRootId}-landing'
  properties: {
    displayName: 'Landing zones'
    details: { parent: { id: bank.id } }
  }
}
```

Requires tenant-scope deployment authority and approved hierarchy; not routine application CI. Extend via reviewed module for archetypes and subscription association after billing-dependent vending. Test in isolated tenant or approved nonprod hierarchy; root-level changes have broad impact.

### 5.4 Custom allowed location policy (illustrative)

```bicep
targetScope = 'managementGroup'
param allowedLocations array
param effect string = 'Audit'
resource locationPolicy 'Microsoft.Authorization/policyDefinitions@2023-04-01' = {
  name: 'bank-approved-regional-resources'
  properties: {
    displayName: 'Bank approved locations for taggable regional resources'
    mode: 'Indexed'
    policyType: 'Custom'
    parameters: {
      locations: { type: 'Array' }
      effect: { type: 'String', allowedValues: ['Audit', 'Deny', 'Disabled'] }
    }
    policyRule: {
      'if': {
        allOf: [
          { field: 'location', notIn: '[parameters(\'locations\')]' }
          { field: 'location', notEquals: 'global' }
        ]
      }
      then: { effect: '[parameters(\'effect\')]' }
    }
  }
}
resource assignment 'Microsoft.Authorization/policyAssignments@2022-06-01' = {
  name: 'bank-locations'
  properties: {
    displayName: 'Approved locations'
    policyDefinitionId: locationPolicy.id
    parameters: {
      locations: { value: allowedLocations }
      effect: { value: effect }
    }
  }
}
```

This intentionally narrow example does not cover all resources, global services, resource group metadata, replication, logs, backups or data plane. Compare official built-ins and actual applicability; use additional explicit controls. Audit first; do not turn Deny on globally without inventory and deployment tests. Initiative should contain location, public access, diagnostics, approved SKU and identity policies with independent reference IDs and parameter mappings. Review built-in versions and aliases per service; no universal `publicNetworkAccess` assumption.

### 5.5 Remediation and exception contracts

```yaml
controlId: LZ-LOG-001
policyEffect: DeployIfNotExists
assignmentScope: /subscriptions/<test-subscription-id>
remediationPrincipal: test-diagnostics-remediator
requiredOperations: [service-specific-diagnostic-setting-write]
allowedDestination: approved-test-workspace
approval: pending
verification: send-synthetic-event-and-check-receipt
```

For DINE, specify related resource type, existence condition, deployment scope, evaluation delay, deployment template and roleDefinitionIds; grant role separately, validate workspace access, create remediation task for existing resources, then verify records arrive. For Modify, validate supported alias and operations, conflict effect and existing-resource remediation; never use broad Contributor solely to fix tags. Example exemption record:

```json
{
  "controlId": "LZ-NET-004",
  "resourceId": "/subscriptions/<test-id>/resourceGroups/<rg>/providers/<type>/<name>",
  "assignmentId": "<full-assignment-id>",
  "policyDefinitionReferenceIds": ["private-access"],
  "category": "Mitigated",
  "reason": "Temporary isolated compatibility fixture",
  "compensatingControl": "No customer data; restricted source; monitored access",
  "expiresOn": "2027-01-15T00:00:00Z",
  "approvalTicket": "<independent-approval-required>"
}
```

This is governance metadata, not exact ARM exemption payload. Convert to supported API structure after approval; expiry is illustrative. Restrict scope and references, monitor expiration and prevent self-approval. Never exempt hard financial integrity or binding legal requirements.

### 5.6 Bicep scoped role assignment

```bicep
targetScope = 'resourceGroup'
param principalId string
param approvedRoleDefinitionId string
resource role 'Microsoft.Authorization/roleAssignments@2022-04-01' = {
  name: guid(resourceGroup().id, principalId, approvedRoleDefinitionId)
  properties: {
    principalId: principalId
    principalType: 'ServicePrincipal'
    roleDefinitionId: approvedRoleDefinitionId
  }
}
```

Role assignment pipeline is separate from workload deploy pipeline. Validate full role definition ID against approved catalog. Deterministic GUID aids idempotency. Avoid arbitrary role ID supplied by untrusted requester. Custom role design: explicitly enumerate provider read/write and deployment operations required for a module; exclude identity grants, policy edits, listKeys and deletion unless independently approved; test actual operations and indirect escalation. Data roles separately scoped to service instances/queues/containers. A workload deployer able to alter privileged code can exercise its runtime authority: signed artifacts and approval are mandatory.

### 5.7 Terraform alternative: isolated resource group and VNet

```hcl
terraform {
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
}
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
variable "subscription_id" { type = string }
variable "location" { type = string }
resource "azurerm_resource_group" "lab" {
  name = "rg-pay-dev-network-lab"
  location = var.location
  tags = { environment = "dev", serviceId = "payments", owner = "platform-lab" }
}
resource "azurerm_virtual_network" "lab" {
  name = "vnet-pay-dev-lab"
  location = azurerm_resource_group.lab.location
  resource_group_name = azurerm_resource_group.lab.name
  address_space = ["10.120.0.0/16"]
}
```

Version range is illustrative, resolve and commit provider lock file; use separately owned sandbox, remote state with least privilege, encryption, locking and backup. State and saved plans may contain sensitive values. No peering/public resources in this fragment. Confirm CIDR via IPAM and provider registration permissions; never use Terraform and Bicep to manage same objects. Terraform plan is not a runtime test. Bicep what-if may show noisy or incomplete changes; inspect unexpected replacements, deletions and unknowns.

### 5.8 GitHub Actions federated preview (template)

```yaml
name: landing-zone-preview
on: workflow_dispatch
permissions:
  contents: read
  id-token: write
jobs:
  preview:
    runs-on: ubuntu-latest
    environment: dev
    steps:
      # Replace placeholders with reviewed immutable action commit SHAs.
      - uses: actions/checkout@<reviewed-sha>
      - uses: azure/login@<reviewed-sha>
        with:
          client-id: ${{ vars.AZURE_CLIENT_ID }}
          tenant-id: ${{ vars.AZURE_TENANT_ID }}
          subscription-id: ${{ vars.AZURE_SUBSCRIPTION_ID }}
      - run: az deployment sub what-if --location southeastasia --template-file platform/main.bicep --parameters @environments/dev/main.parameters.json
```

Template intentionally non-runnable until SHA and repository files are supplied. Use protected environment, required independent approver for prod, exact federated subject, no untrusted pull request deployment, isolated runners for private paths, separate preview and apply grants as practicable. What-if requires management permissions appropriate to preview; verify effective scope. Use signed commit and artifact digest; after approval verify deployment input hash has not changed. Azure DevOps alternative: workload identity federation service connection per environment, authorize only designated pipelines, environment checks/approvals, reviewed templates, protected agent pools. Do not run both apply systems for same state. Emergency change follows incident record, narrowly scoped time-bound access, post-change reconciliation and independent review.

### 5.9 Inventory and drift queries

```kusto
Resources
| extend env = tostring(tags['environment']), owner = tostring(tags['owner'])
| summarize resources=count(), missingOwner=countif(isempty(owner)) by subscriptionId, env, type
| order by missingOwner desc
```

Azure Resource Graph query is inventory, not all data-plane state. Page results, track authorization scope and timestamp; compare with vending registry and approved inventory. Resource Graph eventual consistency and caller access can hide changes. Query PolicyResources for policy state using actual supported schema; join by normalized resource ID plus assignment/reference ID; distinguish missing from compliant. Compare ARM export and IaC desired state, Activity Log writes and deployment digest; reconcile drift rather than overwrite blindly. Alert on unapproved role assignment, policy assignment/exemption, public endpoint, routing change and missing diagnostics. Centralize activity logs and service diagnostics to approved Monitor/Log Analytics destinations with access partitioning, retention and cost limits. Defender for Cloud recommendations and Microsoft Cloud Security Benchmark support posture assessment; Sentinel correlation and response complement, not replace protected financial audit. Separate log readers and evidence custodians; redact sensitive fields before export, monitor ingestion gaps and sink health.

### 5.10 Runtime workload identity example (.NET 10 / C# 14)

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Security.KeyVault.Secrets;
using Microsoft.Data.SqlClient;

// Illustrative DI configuration; pin compatible packages and validate configuration.
var builder = WebApplication.CreateBuilder(args);
var identityId = builder.Configuration["Identity:ClientId"]
    ?? throw new InvalidOperationException("Expected managed identity client ID");
var credential = new ManagedIdentityCredential(ManagedIdentityId.FromUserAssignedClientId(identityId));
var ns = builder.Configuration["ServiceBus:Namespace"]
    ?? throw new InvalidOperationException("Expected namespace");
var vault = new Uri(builder.Configuration["KeyVault:Uri"]!);
builder.Services.AddSingleton(new ServiceBusClient(ns, credential));
builder.Services.AddSingleton(new SecretClient(vault, credential));
// SQL connection must target approved environment; configure Entra authentication
// supported by selected SQL platform and provider, with no stored password.
var app = builder.Build();
app.MapGet("/health/live", () => Results.Ok());
app.Run();
```

No financial endpoint is implemented here. Use explicit managed identity in ACA, workload identity credential in AKS configured through supported SDK; use local test credentials only in isolated dev. Validate trusted configuration hosts, secure deployment settings and fail closed on wrong environment. SQL Server/MI identity compatibility must be proved; use EF Core with parameterized procedures and transaction-local authorization; separate migration and runtime users. Redis is disposable derived state; managed service identity support and TLS/private endpoint behavior must be checked per SKU. Service Bus sender/receiver scopes separate; Key Vault roles match operation, not Administrator; do not fetch secrets if identity authentication suffices. APIM validates token contract, backend validates issuer/audience and account entitlement; neither landing zone nor gateway authorizes a payment. Add OpenTelemetry traces, metrics and logs using approved exporter and bounded labels; no tokens, customer identifiers or account balances in telemetry. Readiness verifies essential dependencies with bounded timeouts; liveness does not depend on remote service health. Compile and exercise negative identity cases before use.

### 5.11 Evidence manifest

```json
{
  "controlId": "LZ-ISO-002",
  "testId": "TS-003",
  "environment": "test",
  "artifactSha256": "<actual digest>",
  "scopeResourceIds": ["<actual source>", "<actual target>"],
  "observedAtUtc": null,
  "result": "NOT_RUN",
  "expected": "Cross-environment request denied",
  "evidenceUri": null,
  "reviewer": null
}
```

Capture test command/version, actor ID (not token), source/target, policy version, request correlation ID, expected/actual, UTC timestamp, content hash and reviewer. Store raw evidence encrypted in separately administered storage with appropriate immutable retention, access audit and legal-hold rules. A hash alone does not prove completeness; use independent inventory reconciliation and signed manifests. Never fabricate timestamps or results.

### 5.12 Integrated laboratory workbook

All expected results below are hypotheses, not observations. Before each exercise record authorized scope, cost ceiling, owner, time limit, cleanup plan, prerequisites and artifact version. Use synthetic data and least-privilege test principals. Stop on unexpected access, real data, unapproved charges or shared-service impact. For every lab retain raw results, negative cases, correlation IDs and independent review. Cleanup only lab-owned resources after evidence preservation.

| Lab | Setup and procedure | Expected result and evidence |
|---|---|---|
| L01 | Model hierarchy and classify payment cell; map each resource to an owner and policy archetype | Approved hierarchy and no orphan subscriptions; diagram and inventory |
| L02 | Submit duplicate vending request; simulate failure after role setup | Single subscription mapping, quarantine until validation; operation journal |
| L03 | Compare parent and child effective policy/role assignments | Inheritance visible; no accidental privilege; exported assignments |
| L04 | Create separate dev/test identities in isolated subscription scopes; issue harmless read/write requests to own and other scope | Own permitted operation succeeds, other denied; request receipts |
| L05 | Activate approved time-limited PIM role and test after expiry | Scoped activation and later denied request; sign-in and audit events |
| L06 | Register required providers and inspect regional quota and SKU | Document approved capacity and unsupported features; quota snapshot |
| L07 | Deploy Audit location policy, create allowed and disallowed disposable resource configurations | Applicable disallowed item reported; evaluation timestamp |
| L08 | Promote reviewed policy to Deny in sandbox; repeat disallowed request | Request rejected with assignment details; no resource created |
| L09 | Assign Modify tag policy with narrow remediation identity; remediate existing lab resource | Required tag added; unrelated change denied; remediation and resource history |
| L10 | Configure DINE diagnostic settings for supported resource; trigger synthetic event | Diagnostic child exists and event receipt arrives; distinguish delay from failure |
| L11 | Create approved short-lived exception in sandbox; evaluate before and after expiry | Exempt before expiry, evaluated afterward; no permanent exclusion |
| L12 | Configure dev and test spokes with private DNS; resolve own endpoint and probe prohibited path | Own private endpoint accessible; cross-boundary route denied |
| L13 | Review prod-like staging firewall routes; attempt approved nonprod probe to isolated staging target | Only explicitly allowed flows; firewall decision logs |
| L14 | Bind GitHub OIDC to dev environment; compare wrong subject/target environment | Correct token exchange and scope; wrong identity cannot deploy |
| L15 | Deploy disposable managed-identity workload; access own lab vault and another lab vault | Own scoped operation succeeds; other vault denied; no token in logs |
| L16 | Inventory lab via Resource Graph; change a harmless tag outside pipeline under approval | Drift detected and ticketed; compare desired and observed state |
| L17 | Configure budget alerts and a synthetic allocation report; verify receiver and escalation | Alert configuration and cost allocation reconciled; no assumption of automatic shutdown |
| L18 | Simulate missing telemetry receipt; verify independent alert and queue for bounded retry | Gap visible, audit retained separately; incident record |
| L19 | Model DR activation, then exercise isolated writer-fencing simulator and reconcile | At most one write epoch accepted; reconciliation difference zero |
| L20 | Rehearse subscription retirement using disposable RG, legal hold check and cleanup inventory | No retained unapproved resources or charges; archive evidence |
| L21 | Run Bicep build/what-if and Terraform validate/plan in separate ownership scopes | Reviewed plan, no unintended delete or shared ownership; versioned outputs |
| L22 | Conduct integrated vending acceptance with independent platform/security reviewer | All mandatory gates either passed with evidence or explicitly blocked; approval manifest |

Suggested sequence: L01–L06 design/identity; L07–L11 policy; L12–L15 connectivity and deployment; L16–L18 assurance/FinOps; L19–L22 recovery and lifecycle. Actual production scope requires a separate change and approval, not merely completion of lab exercises.

## 06 — Enterprise scenarios

### 6.1 Payments expansion from dev to production

A payments team requests a test subscription after developing a .NET 10 API locally. The vending workflow checks service owner, synthetic data class, quota and nonprod connectivity. QA owns deployment principal; application principal has only own SQL procedure rights and queue roles. Promote the same signed image digest through test, UAT and stage; use different configuration and identities, never export a production connection string. Production release requires independently reviewed change, policy state, connectivity tests, current tenant entitlement and financial invariants. Stage cannot reach production DB even if someone accidentally supplies production DNS name. A deployment identity failure must not cause ledger writes to be retried blindly. Reconciliation compares committed journals with simulated external settlement, not a cache or projection against itself.

### 6.2 Acquired business and tenant strategy

An acquisition has its own Entra tenant and billing boundary. Evaluate separate directory administration, legal separation, privileged identity compromise and supplier contracts. Do not immediately collapse tenants. Define cross-tenant collaboration for named human groups, deny workload trust by default, review guest lifecycle and conditional access, inventory subscriptions and federation subjects. A migration requires mapping immutable actor IDs, customer tenant IDs and financial account entitlements; never equate Entra tenant identifier with business tenant without verified mapping. Evidence: approved identity trust matrix, access review, revoked-user test, rollback and reconciliation plan.

### 6.3 Policy Deny blocks a critical update

A newly enforced location policy rejects an update to an existing resource outside approved regions. Do not remove root policy to unblock one application. Inspect denial details and applicable scope; assess operational risk and legal restrictions. If permissible, approve scoped time-limited exception with compensating control and migration deadline; otherwise use approved recovery path. Existing resources are not automatically relocated by Deny. Capture assignment version, impact, incident timeline, remediation and renewed negative test. Pilot changes across representative resource types before widening enforcement.

### 6.4 Central DNS or firewall outage

Shared hub services introduce common-mode failure. Define separate prod/nonprod DNS and routing dependencies, redundant supported service topology, owner and alert. Test controlled resolver failure in lab; application must not silently fall back to public data endpoint. A failed policy telemetry exporter must not allow unauthorized transaction; preserve local durable audit and alarm on missing receipts. Evaluate recovery of management plane separately from data-plane availability. Emergency network changes require rollback, authorization and post-change review.

### 6.5 Recovery activation and cloud exit

Recovery subscription retains separate deployment/runtime identities and approved data copies. No DR worker can write until authoritative fencing and recovery protocol establish a new writer epoch. Restore data, verify ledger and outbox/inbox state, reconcile external obligations, confirm privacy deletion/hold journal and rotate/revoke obsolete identities. Recovery sign-off requires financial control owner. Cloud supplier exit plan must include export formats, key access, data deletion confirmation, replacement connectivity, operational transfer, contract termination and timing/cost. Retain evidence that obligations are reconciled and recovery copy complies with residency. Multi-region replication is not a legal approval or a guarantee of zero loss.

### 6.6 MAS and privacy governance mapping

V-REF: MAS third-party risk management portal and operational resilience portal identify applicable instruments for banks and merchant banks, including Notices 658/1121 and Guidelines on Outsourcing (Banks). Do not apply a nonbank instrument indiscriminately. Legal/compliance must classify entity, service, outsourced relevant service, materiality and relevant obligations, including applicable exemptions, notification/reporting, audit and access rights. This is an engineering crosswalk, not legal advice or a formal determination. Consult current instruments and contracts; do not infer that deployment in Singapore alone establishes compliance. PDPA transfer limitation, protection, retention, accountability and breach obligations require assessment across all copies, support access and subprocessors. No universal residency mandate is asserted here.

| Engineering theme | Control candidate | Evidence and accountability |
|---|---|---|
| Technology risk management | approved architecture, least privilege, change gates, vulnerability remediation | architecture review, access tests, signed release; technology risk owner |
| Outsourcing governance | service inventory, due diligence, concentration assessment, contractual audit/access/exit | supplier file, contract, exit rehearsal; outsourcing owner and legal |
| Operational resilience | critical service dependency map, recovery targets, realistic exercises | observed RTO/RPO, reconciliation, incident response; business owner |
| Data transfer and protection | classify data, approve regions and support paths, encryption and access | copy inventory, key custody, transfer assessment; privacy owner |
| Auditability | protected evidence, independent sampling, retention | manifest, source receipts, reviewer report; audit/evidence owner |
| Third-party change | monitor provider service terms, subcontractor and region changes | change assessment, renewed acceptance; vendor owner |

Maintain regulatory obligation ID, exact instrument/version and clause, applicability determination, control ID, accountable owner, evidence cadence, gap and decision. Map common controls to multiple frameworks without duplicating evidence or assuming equivalence. Microsoft Cloud Security Benchmark and Defender regulatory compliance dashboards are posture tools: provider-managed, manual and unsupported controls need different evidence. Keep legal approval separate from platform compliance score.

## 07 — Performance, security and operations

### 7.1 Cost allocation worked example (P, SGD/month)

These are fictional planning inputs, not provider pricing or budget approval. Shared costs: connectivity 2,400; monitoring 1,200; security 900; platform labor 3,500 = 8,000. Direct dev 1,200; test 1,800; UAT 900; stage 1,600; prod 8,500; DR 3,000 = 17,000. Total 25,000. Assume allocation weights dev 10%, test 15%, UAT 5%, stage 10%, prod 45%, DR 15% based on agreed usage and criticality drivers. Reconcile weights to 100%.

| Environment | Direct | Shared allocated | Total |
|---|---:|---:|---:|
| Dev | 1,200 | 800 | 2,000 |
| Test | 1,800 | 1,200 | 3,000 |
| UAT | 900 | 400 | 1,300 |
| Stage | 1,600 | 800 | 2,400 |
| Prod | 8,500 | 3,600 | 12,100 |
| DR | 3,000 | 1,200 | 4,200 |
| Total | 17,000 | 8,000 | 25,000 |

At 2 million successfully posted synthetic transactions/month, production-only unit cost = 12,100/2,000,000 = S$0.00605. Full platform cost per transaction = 25,000/2,000,000 = S$0.0125. Label denominator and environment scope; do not count retries as distinct successful payments. At 1.4 million transactions with unchanged cost, full unit cost rises to S$0.01786. Showback informs owner; chargeback posts allocated cost under finance rules. Use tags plus subscription/usage mapping; reconcile untaggable resources and shared costs. Budget actual/forecast alerts at proposed 60/80/100% with named recipients and action runbook. Billing delay means alerts are not immediate; quotas, replica limits and approved cleanup reduce exposure. Do not shut down critical financial services automatically on cost alert. Estimate current prices separately by region, tier, reservation, telemetry, taxes, currency, egress and support; never present this table as Azure quotation.

### 7.2 Quota, IP and capacity calculations (P)

Assume a subscription regional VM family quota of 80 vCPU and regional total quota 120 vCPU; existing usage 24 family and 45 total. Requested AKS node pool 10 nodes x 4 vCPU = 40; rolling upgrade max surge 2 x 4 = 8; peak family 72/80 = 90%, total 93/120 = 77.5%. Family headroom 8 vCPU; if policy requires 20% headroom, permitted peak 64, short by 8. Request quota increase or revise node pool and prove capacity. Quota is permission ceiling, not guaranteed regional physical capacity. Check actual SKU restrictions, subscription offer and service-specific limits for ACA, Service Bus, Redis, SQL MI and APIM; no numeric defaults are asserted. Record quota metric, current/peak use, surge, DR simultaneous demand, owner and increase lead time.

For an Azure IPv4 /24 subnet, 256 addresses minus five Azure-reserved addresses = 251 usable before service-specific reservations. If 180 are in use and planned expansion is 50, remaining 21 (8.4%). A 20% headroom requirement on usable addresses needs at least 51 free, short by 30. AKS network mode, max pods, surge and platform services determine actual IP consumption; do not assume one IP per pod for every CNI mode. ACA and SQL MI have delegated subnet sizing requirements; validate separately. Avoid overlapping hybrid CIDRs, reserve future peering/DR and record IPAM ownership.

### 7.3 Compliance coverage and operational metrics

Suppose 1,200 applicable policy/control instances in independent inventory: 950 fresh pass, 80 fresh fail, 70 stale, 50 unknown, 50 exempt without passing evidence. Total = 1,200. Fresh assessed coverage = 1,030/1,200 = 85.83%; assessed pass rate = 950/1,030 = 92.23%; effective evidence coverage = 950/1,200 = 79.17%; exception share = 4.17%. Exempt does not mean passing. Define a canonical instance key `(controlId, resourceId, scope, version)`; distinguish policy states and manual tests, deduplicate overlapping assignments according to reporting rules. Inventory independently enumerates expected resources, including items inaccessible to collector. A failed mandatory gate cannot be averaged away. Record freshness windows by risk; do not remove unknowns to improve score.

| Metric | Formula / P target | Owner / action |
|---|---|---|
| Vending lead time | p95 approved-to-active < 2 working days | Platform; investigate queue and blocked gates |
| Orphan ownership | unowned / inventory = 0 critical | Platform; quarantine or assign owner |
| Cross-environment denial | passed negative cases / required cases = 100% | Security; stop promotion on failure |
| Privileged standing access | count of unjustified standing roles = 0 | Identity; revoke/review |
| Exception expiry | expired active bypasses = 0 | Risk; alert and remove |
| Evidence freshness | fresh pass / applicable ≥ 95%, mandatory 100% | Control owners; remediate stale/unknown |
| Drift age | p95 time from observed to triaged < 1 day | Platform; create ticket and reconcile |
| Quota headroom | (limit - planned peak)/limit ≥ 20% | Capacity owner; request increase |
| Budget deviation | (forecast - approved)/approved | Finance; investigate positive variance |
| Log receipt completeness | received unique expected IDs / emitted IDs | SOC; gap investigation, no fake success |

### 7.4 Evidence capacity and governance availability

Assume 120 resource changes/day, average sanitized evidence package 250 KiB, 365 days, two retained copies: 120 x 250 x 365 x 2 = 21,900,000 KiB ≈ 20.89 GiB, excluding index, retention overhead and logs. At 20% annual growth and fixed retention, next year's comparable volume ≈ 25.06 GiB. Use compression assumptions only after measuring; ensure encryption, legal holds and immutable retention. For 10,000 resource-control instances evaluated by a collector at 40 instances/s, one full scan needs at least 250 s before paging/retries; with 25% overhead ~312.5 s. Schedule with jitter and bound concurrency to avoid ARM throttling. Respect Retry-After and checkpoint partial scans; never label partial inventory complete. A policy evaluation delay is not a data-plane outage; design separate governance SLIs and freshness targets. Shared hub + DNS + application each 99.9% available, independent serial assumption gives 99.7003% ≈129.47 min downtime per 30-day month. Shared failures invalidate independence, and actual contractual SLA differs; measure paths and failure domains.

### 7.5 Risk register (P)

| Risk | Impact | Mitigation and evidence | Owner |
|---|---|---|---|
| R-LZ01 inherited broad admin | prod compromise | effective role graph, PIM, negative access | Identity |
| R-LZ02 hub route leak | cross-env traffic | separate hubs, firewall, route tests | Network |
| R-LZ03 policy rollout outage | critical change blocked | audit pilot, controlled rollback | Platform |
| R-LZ04 evidence blind spot | false assurance | independent inventory and receipts | Security |
| R-LZ05 wrong region/transfer | legal risk | copy inventory, legal approval | Privacy |
| R-LZ06 quota exhaustion | recovery or release failure | surge/DR headroom tests | Capacity |
| R-LZ07 CI federation compromise | unauthorized deployment | exact subject, protected environments, digest verification | Release |
| R-LZ08 DR duplicate writer | financial loss | epoch fencing and independent reconciliation | Payments |
| R-LZ09 supplier concentration | operational disruption | due diligence, exit drill, contractual rights | Vendor |
| R-LZ10 shared remediation privilege | unauthorized modification | narrow operations, separate identity and audit | Platform |

Risk likelihood, impact and residual acceptance require institution-specific assessment; none approved. Apply Phase 04 threat/control/test/evidence model, keep P0 financial and mandatory legal risks blocking. Escalate exceptions before expiry; no automatic renewal.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mode | Better engineering practice |
|---|---|---|
| One subscription and one Owner for all | broad blast radius | distinct environment scopes and delegated roles |
| Environment group for every team | hierarchy proliferation | stable policy archetypes, tags for reporting |
| Policy Deny as identity authorization | management control misused | RBAC/data-plane/application authorization |
| NotActions as global denial | additive grants defeat intent | evaluate all effective grants and negative test |
| Private endpoint with public access enabled | alternate path remains | service-specific disable-public control and probe |
| Same pipeline identity for all environments | compromise spans boundaries | exact federation per environment |
| DINE identity Contributor everywhere | excessive remediation privilege | narrow scoped actions and independent review |
| Policy green equals legal compliance | blind spots and stale data | applicable inventory, runtime tests, legal mapping |
| Permanent broad exemptions | hidden drift | bounded scope/expiry and evidence |
| Resource locks as immutable audit | data-plane writes still possible | protected evidence custody and permissions |
| Budgets as spend cap | delayed alerts | quotas, max replicas, cost ownership |
| Shared prod/nonprod logs accessible to all | sensitive disclosure | partition reader rights and redact |
| IaC dual ownership | configuration oscillation | single desired-state owner |
| Production snapshots in test | privacy violation | synthetic fixtures and controlled anonymization |
| DR environment with live credentials | duplicate effects | separate identities and writer fencing |
| Automatic drift overwrite | destroys legitimate incident changes | classify, approve and reconcile |
| Region allowlist as residency proof | backups/support outside scope | complete data flow and contract assessment |
| Root-level deny rollout without pilot | broad outage | sandbox, canary assignments, staged enforcement |

## 09 — Testing and validation

### 9.1 Verification matrix

All tests below are NOT_RUN. Execute in isolated approved environments. Verify positive controls before interpreting negative results: a wrong DNS name or expired token is not proof of least privilege. Test actual target and actor; retain evidence of reason and correlation ID, not merely a screenshot. For policy tests, compare synchronous deployment outcomes and eventual compliance state. For runtime cases, validate current financial state before/after. Testcontainers/xUnit can exercise SQL transaction boundaries locally, but cannot prove cloud network or identity controls; supplement with authorized live sandbox integration tests. No scanning or fault injection against real production without separate authorization.

| Test | Scenario | Expected evidence |
|---|---|---|
| TS-001 | Vending duplicate request | Same mapping; no duplicate subscription |
| TS-002 | Wrong management group placement | Quarantine and inherited assignment diff |
| TS-003 | Dev identity accesses prod ARM | 403 on known valid target and own-scope success |
| TS-004 | QA identity accesses dev ARM | 403, own-scope success |
| TS-005 | UAT pipeline accesses stage | Denied target operation |
| TS-006 | Stage principal accesses prod data | Denied connection/authentication |
| TS-007 | DR principal writes live ledger | Rejected and no journal change |
| TS-008 | Unapproved principal assigns role | 403 and activity evidence |
| TS-009 | Workload deployer edits policy | 403 and no assignment change |
| TS-010 | Workload deployer creates exemption | 403 and no exception |
| TS-011 | Expired PIM activation | Actual protected action denied |
| TS-012 | Wrong OIDC subject | Token exchange fails |
| TS-013 | Correct OIDC wrong subscription | ARM request denied |
| TS-014 | Wrong AKS service account | Target token/operation denied |
| TS-015 | ACA own vault operation | Scoped success and no broader read |
| TS-016 | Public SQL path | Connection denied from authorized probe |
| TS-017 | Public Redis path | Connection denied |
| TS-018 | Dev to prod private path | No permitted route or firewall deny |
| TS-019 | Private DNS resolution | Own private IP and correct TLS host |
| TS-020 | DNS outage | No public fallback; bounded failure |
| TS-021 | Approved location | Resource accepted and evaluated |
| TS-022 | Disallowed location | Deny response with assignment ID |
| TS-023 | Existing resource after Deny | Still inventoried, noncompliant if applicable |
| TS-024 | Modify remediation | Expected tag changed only |
| TS-025 | DINE remediation | Diagnostic settings plus receipt |
| TS-026 | Exception before expiry | Exempt, not counted as pass |
| TS-027 | Exception after expiry | Evaluated normally after refresh |
| TS-028 | Resource lock deletion | ARM deletion denied; data roles separately tested |
| TS-029 | Missing owner tag | Policy/inventory identifies item |
| TS-030 | Unapproved configuration drift | Ticket and desired/actual comparison |
| TS-031 | Artifact digest mismatch | Release blocked |
| TS-032 | Budget alert configuration | Expected recipient and escalation |
| TS-033 | Quota surge shortfall | Capacity gate blocks activation |
| TS-034 | Telemetry ingestion gap | Gap alert and preserved local audit |
| TS-035 | Tenant A accesses tenant B | Denied and financial state unchanged |
| TS-036 | Maker equals checker | Denied in SQL transaction |
| TS-037 | Duplicate payment message | Single financial effect |
| TS-038 | Regional failover | At most one writer; reconciliation zero |
| TS-039 | Evidence tampering | Digest/signature validation fails |
| TS-040 | Retirement with legal hold | Deletion blocked pending approved disposition |

### 9.2 Control-to-test-to-evidence traceability

| Control | Threat / failure | Test | Required evidence | Accountable |
|---|---|---|---|---|
| LZ-ISO-001 | Cross-env ARM access | TS-003–005 | denied requests, role inventory | Identity |
| LZ-ISO-002 | Network/data access across boundaries | TS-006,018,019 | DNS/route/probe logs | Network |
| LZ-ID-001 | Privilege escalation | TS-008–011 | denied changes and effective roles | Identity |
| LZ-ID-002 | Wrong deployment/workload principal | TS-012–015 | token exchange and scoped result | Release |
| LZ-NET-001 | Public data endpoints | TS-016,017,020 | service config and negative probe | Network |
| LZ-POL-001 | Unauthorized location | TS-021–023 | policy version and evaluation result | Platform |
| LZ-POL-002 | Missing diagnostics or tags | TS-024,025,029 | remediation records and sink receipts | Platform |
| LZ-EXC-001 | Unbounded waiver | TS-010,026,027 | independent approval and expiry | Risk |
| LZ-DRIFT-001 | Unreviewed changes | TS-030,031 | plan, digest, activity log | Release |
| LZ-COST-001 | Spend and quota risk | TS-032,033 | forecast, quota and headroom | Finance/platform |
| LZ-AUD-001 | Evidence loss or manipulation | TS-034,039 | signed manifest and custody record | Security |
| LZ-FIN-001 | Unauthorized/duplicate financial effect | TS-035–038 | transaction and reconciliation evidence | Payments |
| LZ-LIFE-001 | Improper retirement | TS-040 | hold and disposal approval | Data owner |

Example test harness pseudocode: enumerate expected source principals and target resource IDs from approved inventory; authenticate each test principal in its own runner; assert own-scope harmless operation succeeds; assert cross-scope same operation is denied by correct layer; capture response metadata excluding secrets; compare ledger counts for any financial test; store signed evidence. Use dedicated test endpoints and approved operations. xUnit fixture can orchestrate an injected scoped client; never use a broad administrator to impersonate an unprivileged test by simply changing headers. No runtime test is claimed here.

## 10 — Production readiness checklist

All gates begin unchecked. Attach actual scoped evidence, timestamp, artifact digest, owner and independent approver. Mandatory failure blocks release; no inferred pass from documentation.

- [ ] G-001 Business service and resource owners approved.
- [ ] G-002 Phase 04 debt carried forward with owners.
- [ ] G-003 ADR-CLOUD-001 compatibility constraints retained.
- [ ] G-004 Tenant strategy and directory trust approved.
- [ ] G-005 Management group hierarchy reviewed.
- [ ] G-006 Subscription vending billing authority confirmed.
- [ ] G-007 Dev/test/UAT/stage/prod/DR subscription scopes separated.
- [ ] G-008 Sandbox expiration and cleanup policy approved.
- [ ] G-009 Provider registrations and API versions checked.
- [ ] G-010 Regional SKU availability and quota measured.
- [ ] G-011 Surge and DR simultaneous quota headroom proved.
- [ ] G-012 IPAM and service subnet sizes validated.
- [ ] G-013 No unapproved inherited Owner or Contributor.
- [ ] G-014 Custom role escalation paths reviewed.
- [ ] G-015 PIM activation and expiry tested.
- [ ] G-016 Emergency access tested and monitored.
- [ ] G-017 Access review and separation of duties evidenced.
- [ ] G-018 Per-environment federated deployment identities tested.
- [ ] G-019 Runtime identities scoped and negative tested.
- [ ] G-020 Role assignment pipeline separated.
- [ ] G-021 Policy definitions and built-in versions recorded.
- [ ] G-022 Initiative references and assignment inheritance tested.
- [ ] G-023 Audit-to-Deny rollout and rollback rehearsed.
- [ ] G-024 Modify/DINE remediation identity scope verified.
- [ ] G-025 Exemptions time-bound and independently approved.
- [ ] G-026 Public data endpoints denied and probed.
- [ ] G-027 Prod/nonprod routing and DNS isolation verified.
- [ ] G-028 Hybrid connectivity and failure recovery tested.
- [ ] G-029 Approved logging destinations and redaction tested.
- [ ] G-030 Defender/Sentinel posture and receipt monitoring configured.
- [ ] G-031 Evidence custody and integrity independently verified.
- [ ] G-032 Asset inventory reconciled to vending registry.
- [ ] G-033 Drift workflow and incident changes tested.
- [ ] G-034 Naming/tagging/ownership compliance checked.
- [ ] G-035 Budget alerts and allocation reconciled.
- [ ] G-036 Supplier due diligence and exit plan approved.
- [ ] G-037 MAS applicability and privacy assessment approved.
- [ ] G-038 SQL compatibility and tenant isolation proved.
- [ ] G-039 Maker-checker and durable idempotency proved.
- [ ] G-040 Outbox/inbox and independent reconciliation proved.
- [ ] G-041 DR writer fencing and measured recovery proved.
- [ ] G-042 Change approval and artifact digest verified.
- [ ] G-043 Retirement and legal hold workflow rehearsed.
- [ ] G-044 Independent security, risk and business release approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-002

**Title:** Federated workload autonomy within centrally governed and isolated Azure landing zones.  
**Status:** Proposed; design authored, not deployed or approved.  
**Context:** ADR-CLOUD-001 selects managed-service-first Azure subject to compatibility, legal and operational evidence. Phase 04 demands financial authority, isolation, independent assurance and recovery. A flat shared subscription undermines environment boundaries; overcentralized operations delay safe delivery.  
**Decision:** One workforce tenant by default with separate customer identity trust; shallow management hierarchy organized by policy archetype; dedicated environment subscriptions for the banking cell; distinct prod/nonprod connectivity, private data paths, scoped runtime/deployment/remediation identities; production-grade staging and DR with no live writer; centrally versioned policy, evidence and vending; delegated workload ownership. Bicep primary, Terraform separate comparison lab, GitHub Actions OIDC primary, Azure DevOps alternative. Select regions/SKUs and shared service placement only after current availability, cost, compatibility, legal and resilience evidence. No standing broad privilege or self-approved exceptions.  
**Alternatives:** Flat subscription (low setup, high blast radius); fully separate tenants (stronger administrative boundary, greater lifecycle complexity); unrestricted team-owned subscriptions (autonomy, inconsistent controls); centralized all-change platform (consistency, throughput bottleneck); Virtual WAN first (potential transit scale, premature complexity).  
**Consequences:** Additional subscriptions, identities, DNS/firewall ownership, evidence and shared cost allocation. Better scope and responsibility separation, but inherited privileges and common dependencies still require testing. Policy rollout and central service failures require controlled recovery. Preserve SQL financial invariants regardless of environment.  
**Acceptance:** L01–L22, TS-001–040 and mandatory G-001–044 with actual evidence; institution-specific obligations approved; Phase 04 blocking debt not silently closed.  
**Review triggers:** new geography/tenant, new regulated service, acquisition, quota constraints, policy/provider change, identity compromise, material supplier change, repeated drift, failed recovery or cost variance.  
**Owners:** enterprise architecture, platform, network, identity, payments and security/risk; finance and legal/privacy consulted; independent assurance required. Actual signatures pending.

## 12 — Official references and further reading

Reference status: **V-REF** means the specific limited claim was checked against an official search result during authoring, not that every page, API or regulation was exhaustively reviewed. **Pointer** means official starting point for subsequent verification. Regulatory links are portals; confirm actual applicable instruments and versions with compliance before implementation.

| ID | Official reference | Status / relevance |
|---|---|---|
| R01 | [Azure landing zones](https://learn.microsoft.com/azure/cloud-adoption-framework/ready/landing-zone) | V-REF: platform/workload and inheritance |
| R02 | [Management groups design](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/landing-zone/design-area/resource-org-management-groups) | V-REF: hierarchy design |
| R03 | [Subscription vending](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/landing-zone/design-area/subscription-vending) | V-REF: scope and ownership |
| R04 | [Vending architecture](https://learn.microsoft.com/en-us/azure/architecture/landing-zones/subscription-vending) | V-REF: automation modules |
| R05 | [Policy effects](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/effects) | V-REF: effect distinction |
| R06 | [Policy remediation](https://learn.microsoft.com/en-us/azure/governance/policy/how-to/remediate-resources) | V-REF: assignment identity |
| R07 | [Policy exemptions](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/exemption-structure) | V-REF: exemption scope/state |
| R08 | [Deny assignments](https://learn.microsoft.com/en-us/azure/role-based-access-control/deny-assignments) | V-REF: denies distinct from grants |
| R09 | [Policy compliance states](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/compliance-states) | V-REF: evaluation state |
| R10 | [Policy compliance data](https://learn.microsoft.com/en-us/azure/governance/policy/how-to/get-compliance-data) | V-REF: asynchronous evaluation |
| R11 | [Policy scope](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/scope) | V-REF: scope/exclusion/exemption |
| R12 | [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation) | V-REF: federation scenarios |
| R13 | [DNS security and private resolution](https://learn.microsoft.com/en-us/azure/networking/design-guide/dns-security) | V-REF: hybrid DNS |
| R14 | [MAS third-party risk management](https://www.mas.gov.sg/regulation/third-party-risk-management) | V-REF: bank/nonbank distinction |
| R15 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience) | V-REF: instrument categories |
| R16 | [Azure RBAC](https://learn.microsoft.com/en-us/azure/role-based-access-control/overview) | Pointer |
| R17 | [Custom roles](https://learn.microsoft.com/en-us/azure/role-based-access-control/custom-roles) | Pointer |
| R18 | [PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure) | Pointer |
| R19 | [Emergency access](https://learn.microsoft.com/en-us/entra/identity/role-based-access-control/security-emergency-access) | Pointer |
| R20 | [Access reviews](https://learn.microsoft.com/en-us/entra/id-governance/access-reviews-overview) | Pointer |
| R21 | [ARM overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/overview) | Pointer |
| R22 | [Resource providers](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/resource-providers-and-types) | Pointer |
| R23 | [Azure limits and quotas](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/azure-subscription-service-limits) | Pointer |
| R24 | [Resource locks](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/lock-resources) | Pointer |
| R25 | [Resource naming](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/azure-best-practices/resource-naming) | Pointer |
| R26 | [Resource tags](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/tag-resources) | Pointer |
| R27 | [Cost budgets](https://learn.microsoft.com/en-us/azure/cost-management-billing/costs/tutorial-acm-create-budgets) | Pointer |
| R28 | [Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/overview) | Pointer |
| R29 | [Hub-spoke architecture](https://learn.microsoft.com/en-us/azure/architecture/networking/architecture/hub-spoke) | Pointer |
| R30 | [Virtual WAN](https://learn.microsoft.com/en-us/azure/virtual-wan/virtual-wan-about) | Pointer |
| R31 | [Azure Firewall](https://learn.microsoft.com/en-us/azure/firewall/overview) | Pointer |
| R32 | [NSGs](https://learn.microsoft.com/en-us/azure/virtual-network/network-security-groups-overview) | Pointer |
| R33 | [Private Link](https://learn.microsoft.com/en-us/azure/private-link/private-link-overview) | Pointer |
| R34 | [Private endpoint DNS](https://learn.microsoft.com/en-us/azure/private-link/private-endpoint-dns) | Pointer |
| R35 | [DNS Private Resolver](https://learn.microsoft.com/en-us/azure/dns/dns-private-resolver-overview) | Pointer |
| R36 | [ExpressRoute](https://learn.microsoft.com/en-us/azure/expressroute/expressroute-introduction) | Pointer |
| R37 | [VPN Gateway](https://learn.microsoft.com/en-us/azure/vpn-gateway/vpn-gateway-about-vpngateways) | Pointer |
| R38 | [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/overview) | Pointer |
| R39 | [Defender for Cloud](https://learn.microsoft.com/en-us/azure/defender-for-cloud/defender-for-cloud-introduction) | Pointer |
| R40 | [Microsoft Sentinel](https://learn.microsoft.com/en-us/azure/sentinel/overview) | Pointer |
| R41 | [Cloud security benchmark](https://learn.microsoft.com/en-us/security/benchmark/azure/overview) | Pointer |
| R42 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer |
| R43 | [PDPC data protection obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |
| R44 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R45 | [Terraform AzureRM](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R46 | [GitHub Actions Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R47 | [Azure DevOps ARM service connection](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R48 | [Azure SDK for .NET](https://learn.microsoft.com/en-us/dotnet/azure/) | Pointer |
| R49 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R50 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |

### 12.1 Cross-guide handoff

Read [Guide 01](cloud-architecture-fundamentals-decision-guide.md), [Phase 04 integration](phase-04-security-engineering-integration-review.md), [security testing](security-testing-assurance-decision-guide.md), [security governance](security-governance-compliance-decision-guide.md) and [master roadmap](enterprise-engineering-master-roadmap.md). Sibling-file paths are assumed; adjust repository layout. Guide 03 implements the approved topology as versioned modules; Guide 04 proves routing and DNS; Guide 05 proves identity; Guides 06–10 deploy workloads; Guide 11 proves recovery; Guide 12 measures observability; Guide 13 validates costs; Guide 14 governs infrastructure delivery; Guide 15 integrates the reproducible private banking environment. No prior gate is closed merely by moving forward.

### 12.2 Recommended next step — Guide 03: Infrastructure as Code

Filename: `cloud-infrastructure-as-code-decision-guide.md` (proposed). Roadmap evidence: plan, deploy and destroy a sandbox reproducibly. Carry forward ADR-CLOUD-001/002, one resource owner, policy boundaries, isolated subscriptions, evidence and financial invariants.

Ready-to-use prompt:

> Create a comprehensive cloud-infrastructure-as-code-decision-guide.md Markdown file as Guide 03 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and the enterprise-engineering-master-roadmap.md. Include declarative versus imperative IaC, desired state, idempotency, ARM, Bicep, Terraform, providers, modules, Azure Verified Modules, registries, parameterization, dependency graphs, deployment scopes, state, remote backends, locking, sensitive state, drift, imports, moved blocks, lifecycle, plan/apply, what-if, version pinning, policy as code, reusable landing zone modules, subscription vending, environment configuration, GitHub Actions and Azure DevOps OIDC federation, secure runners, approval gates, signed plans and artifacts, change and rollback strategies, deployment stacks, destructive change controls, secrets management, infrastructure unit/integration tests, negative policy tests, cost estimation, cleanup, disaster recovery, state recovery, governance evidence, C# 14 and .NET 10 banking integration, SQL Server, Azure Managed Redis, Service Bus, ACA, AKS, APIM, Key Vault and OpenTelemetry where appropriate. Reuse ADR-CLOUD-001/002 and Phase 04 banking capstone; implement a reproducible isolated dev/test/prod design with Bicep primary and Terraform alternative in separate ownership scopes. Include Mermaid diagrams, comparison matrices, decision trees, code examples, practical labs, enterprise banking scenarios, deployment and capacity calculations, anti-patterns, verification matrix, production readiness checklist, ADR-CLOUD-003, official references, and recommended next step for Guide 04 — Cloud Networking. Clearly separate verified technical findings, proposed architecture and unexecuted examples. No knowledge assessment.

### 12.3 Validation limitations

This authored guide has structural and arithmetic checks only, plus the selected official reference checks described above. No Azure CLI, Bicep, Terraform, .NET SDK or Mermaid CLI was available in PATH at inspection. No deployment, code compilation, IaC plan, policy evaluation, live identity or network test, billing quote, regulatory approval or Mermaid rendering was performed. Code fragments require compatible versions and environment-specific inputs; the repository tree is a design, not delivered executable source. All lab results and readiness gates remain open. No original handbook source was modified. No knowledge assessment.
