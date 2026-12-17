# Guide 05 — Cloud Identity & IAM Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.05 of 15 | ADR-CLOUD-005**  
**Baseline:** 13 December 2026. **Status:** authored design; selected official reference checks; execution and approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited decisions

The [master roadmap](enterprise-engineering-master-roadmap.md) calls for deploying using narrowly scoped identity. Reuse the [Phase 04 security capstone](phase-04-security-engineering-integration-review.md), [ADR-CLOUD-001](cloud-architecture-fundamentals-decision-guide.md), [ADR-CLOUD-002](cloud-landing-zones-governance-decision-guide.md), [ADR-CLOUD-003](cloud-infrastructure-as-code-decision-guide.md) and [ADR-CLOUD-004](cloud-networking-decision-guide.md). SQL remains the financial authority; tenant isolation, maker-checker, durable idempotency, outbox/inbox, independent reconciliation, privacy evidence and writer fencing remain mandatory. Identity is necessary but insufficient for financial authorization. Phase 04 D02–D16 remain open as applicable. No new production system or entitlement has been created by this document.

| Evidence label | Meaning |
|---|---|
| V-DOC | Observed in retrieved prior guide/roadmap excerpts |
| V-REF | Limited claim checked against official reference search results |
| P | Proposed design, illustrative calculation or laboratory |
| U | Unknown or unverified |
| E | Executed evidence tied to artifact and environment; none here |
| A | Independent accountable approval; none here |

All examples and targets are P unless explicitly marked. Use synthetic records, dedicated approved sandbox resources, approved spend, and named cleanup owners. Never log live tokens, private keys, client assertions or customer records. No real financial rails, production credentials, or unauthorized identity testing.

### 1.2 Identity is a chain of distinct decisions

| Question | Mechanism | Banking consequence |
|---|---|---|
| Who is making the request? | Authentication, issuer and signature verification | Map to durable actor, not mutable email |
| Is the credential intended here? | Audience, token type, validity | Reject token issued to another API |
| Can this actor perform this operation? | RBAC, scopes, resource roles | Separate submit and approve |
| Can they access this object now? | Tenant entitlement, ABAC, transaction guard | Prevent cross-tenant access and stale approval |
| Is the action safe under failure? | Idempotency, fencing, durable audit | Prevent duplicate posting after retry |
| Who authorized this grant? | PIM, approval, change record, review | No self-approved elevation |

Authentication establishes identity; authorization evaluates permitted effects. A directory role is not an Azure resource role. An Azure resource role is not a SQL database grant. A private endpoint does not authenticate a caller. A token proves claims as issued, not that a business entitlement is still valid. For payment posting, evaluate current actor entitlement and maker/checker separation inside the same durable transaction as the state change.

### 1.3 Entra object model and lifecycle

A tenant is a directory and trust boundary, identified by tenant ID. Users represent people; groups collect principals for governance; administrative units scope supported directory administration (not Azure resource isolation). An app registration creates an application object in its home tenant, describing redirect URIs, credentials, app roles and requested permissions. An enterprise application is generally the tenant-local service principal representing an application; a multitenant application can have one service principal per consenting tenant. A managed identity is a special service principal managed by Azure; it does not require a customer-maintained app registration secret. The application/client ID identifies the application or identity for token requests; object/principal ID identifies the tenant-local object for role assignment. Tenant ID identifies authority. Do not substitute one GUID for another. Deleting/recreating a system-assigned identity can change its principal ID even when the resource name is unchanged.

| Identity kind | Lifecycle | Typical authority | Removal risk |
|---|---|---|---|
| Workforce member | HR joiner/mover/leaver | Entra groups, app roles, PIM | Group/role residue and existing sessions |
| B2B guest | Sponsor and external relationship | Resource-tenant grants | Sponsor expiry, home tenant trust changes |
| Customer | CIAM enrollment and account recovery | Business account entitlement | Account takeover, recovery fraud |
| App/service principal | Application owner and consent | App permissions, Azure RBAC | Orphaned grants, leaked credentials |
| System-assigned MI | Parent Azure resource | Narrow runtime grants | Recreate changes principal |
| User-assigned MI | Independent resource | Reusable intentionally scoped identity | Attachment proliferation |
| Federated workload | External issuer and subject binding | Token exchange plus target grants | Overbroad federation trust |

Joiner: verified source record, sponsor, role approval, provision, test. Mover: revoke old incompatible duties before granting new ones; review accumulated access. Leaver: disable, revoke sessions where supported, remove grants, transfer ownership, review existing tokens and resource access, verify denial. Workload retirement: drain work, remove federation, revoke permissions, detach, delete only when no dependencies remain, reconcile orphaned assignments. Preserve audit evidence according to approved retention and legal holds. Periodically compare directory inventory, application registry, role grants and owner registry.

### 1.4 OAuth 2.0 and OpenID Connect

OAuth delegates access to resources; OIDC adds authentication semantics. Use authorization code with PKCE (S256) for interactive clients; confidential BFF also authenticates itself at token endpoint. PKCE binds the authorization code to the client-generated verifier, not to the resource owner's business entitlements. Validate exact redirect URI, state for request correlation/CSRF and nonce for ID token replay protection when applicable. Avoid implicit and resource owner password flows. Client credentials is app-only, not user delegation; use certificate or federation instead of long-lived secrets where supported. Delegated permissions use the signed-in user's context and delegated scope, while application permissions grant app-only capability, often requiring administrator consent. Consent does not establish business authorization; review requested versus granted permissions and actual service enforcement.

| Token | Intended recipient | Validation / handling |
|---|---|---|
| Access token | Resource API | Signature, issuer, audience, lifetime, applicable scopes/roles, tenant and actor profile |
| ID token | OIDC client | Client audience, issuer, signature, lifetime, nonce; not an API bearer token |
| Refresh token | Authorization server | Protected client storage, rotation/revocation semantics; never sent to resource API |
| Federated assertion | Token exchange endpoint | Issuer, subject, audience, signature, lifetime; not target access token |

Claims: `iss` authority, `aud` recipient, `exp` expiry, `nbf` not-before, `tid` tenant, `oid` tenant-local object, `sub` subject, `scp` delegated permissions, `roles` app roles (can also appear for users), `azp`/`appid` client identifier depending on token version. Claims vary by issuer and token profile; do not require a claim that the approved profile does not issue or use one claim alone to classify all token types. Validate with supported middleware and explicit issuer metadata, not homemade JWT parsing. For workforce and customer issuers use separate schemes and endpoints/policies; do not turn off issuer validation to accept multitenant tokens. Map verified issuer + stable subject to internal actor; handle directory migrations explicitly. Never trust tenant ID from a request header without verifying entitlement.

### 1.5 Federation and tenant strategy

SAML uses signed XML assertions in browser federation; validate audience, recipient, issuer, time bounds, correlation and signature with maintained libraries. OIDC uses JSON-based tokens and discovery; use for modern app login. Workload federation exchanges a trusted external assertion for a cloud access token; it is distinct from interactive login. B2B collaboration grants external workforce access in the resource tenant; cross-tenant access settings govern inbound/outbound collaboration and trust of MFA/device claims where configured. They do not automatically grant applications or resources. Microsoft Entra External ID customer tenants provide customer identity capabilities; evaluate supported flows, licensing and identity proofing separately from workforce tenant. A customer's banking tenant is an application concept, not necessarily an Entra tenant. Choose one workforce tenant by default from ADR-CLOUD-002; separate customer trust, isolated environment identities and dedicated subscription scopes. Separate workforce tenants only where a documented administrative, legal or acquisition boundary justifies lifecycle complexity.

## 02 — Architecture and internal mechanisms

### 2.1 Banking identity trust architecture (P)

```mermaid
flowchart LR
  C[Customer] --> CIAM[External ID or approved CIAM]
  H[Bank operator] --> W[Workforce Entra tenant]
  CIAM --> B[BFF and customer API]
  W --> O[Operator API]
  G[GitHub or Azure DevOps] --> F[Federated deploy principal]
  F --> ARM[Scoped ARM control plane]
  ARM --> ACA[ACA payment API]
  ARM --> AKS[AKS worker when justified]
  B --> ACA
  O --> ACA
  ACA --> MI[API managed identity]
  AKS --> WI[Worker federated identity]
  MI --> SQL[(SQL financial authority)]
  MI --> K[Key Vault]
  MI --> R[Redis derived cache]
  WI --> SB[Service Bus]
  WI --> SQL
  REC[Independent reconciler identity] --> SQL
  SEC[Security monitoring identity] --> LOG[Protected evidence]
  PIM[Privileged human role via PIM] --> ARM
  REM[Policy remediation identity] --> ARM
  ACA --> LOG
  AKS --> LOG
```

No shared production/nonproduction identity. Every identity has owner, environment, allowed operations, target resource IDs, lifecycle trigger, review due date and incident contact. Runtime identities lack role assignment rights. Deployment principal may update a workload but not independently grant itself data access; deploying arbitrary code into a privileged workload can indirectly exercise its identity, so release approvers, artifact integrity, workload attachment permissions and execution permissions are part of the same threat model. Reconciliation principal is read-only for financial facts; writes discrepancies to a distinct store, never adjusts ledger. Security monitoring principal reads approved evidence and cannot delete custody objects. Policy remediation identities receive only operations required for the assigned policy, not Owner.

### 2.2 Token acquisition sequence

```mermaid
sequenceDiagram
  participant U as Customer browser
  participant B as BFF
  participant I as Approved issuer
  participant A as Payment API
  participant D as SQL authority
  U->>B: Start login
  B->>I: Authorization request with state nonce PKCE challenge
  I->>U: Authenticate and consent where relevant
  I->>B: Authorization code via exact redirect
  B->>I: Code verifier and confidential client auth
  I-->>B: ID and access tokens
  B->>A: API access token
  A->>A: Validate token profile and current actor mapping
  A->>D: Managed identity connection, scoped command
  D->>D: Current tenant entitlement and maker-checker guard
  D-->>A: Committed outcome or denial
  A-->>B: Safe response
```

A BFF stores tokens server-side with encryption and session protection; browser receives secure HttpOnly cookie with appropriate SameSite and CSRF controls. API token and SQL token differ in audience and authority. APIM can validate inbound token and authenticate to a backend using its own managed identity; if the backend needs end-user context, preserve a verifiable end-user token or use a supported delegated exchange design rather than accepting a caller-controlled identity header. Do not conflate a backend token with customer identity.

### 2.3 Managed identity internals

```mermaid
sequenceDiagram
  participant App as Azure workload
  participant SDK as Azure Identity credential
  participant EP as Platform identity endpoint
  participant E as Entra authority
  participant S as Target service
  App->>SDK: Request service scope
  SDK->>SDK: Check valid cached token
  alt cache miss
    SDK->>EP: Identity request through supported endpoint
    EP->>E: Platform-managed authentication
    E-->>EP: Service access token
    EP-->>SDK: Token and expiry
  end
  SDK-->>App: Access token
  App->>S: TLS and token
  S->>S: Validate token and resource authorization
  S-->>App: Allowed operation or denial
```

VMs use the Azure Instance Metadata Service (IMDS) at a link-local endpoint for supported managed identity requests. ACA and Functions/App Service expose platform-specific managed identity endpoints and protections; use Azure Identity rather than assuming IMDS everywhere. Enable identity on the actual hosting resource, attach approved UAMI where needed, request the target scope, grant target permissions and verify. System-assigned identity follows parent lifecycle; UAMI survives parent replacement and is suitable for stable, preprovisioned permissions. Sharing a UAMI across unrelated workloads collapses attribution and blast radius. Restrict identity assignment permissions and metadata access; protect against server-side request forgery, untrusted code and container escape. Secretless does not mean credential-free: access tokens remain sensitive bearer credentials. Platform rotates underlying MI credentials; app must handle token refresh and authorization changes, not manually rotate MI passwords.

### 2.4 Federation for AKS and CI/CD

```mermaid
flowchart LR
  subgraph Issuer
    SA[Kubernetes service account]
    JWT[Projected signed assertion]
    SA --> JWT
  end
  JWT --> X[Entra token exchange]
  FIC[Federated identity credential] --> X
  X --> AT[Target audience access token]
  AT --> S[Service]
  RBAC[Target role or service grant] --> S
```

Federated credential matches issuer, subject and audience of the external assertion. For AKS direct federation, issuer is the cluster OIDC issuer, subject `system:serviceaccount:payments:relay`, audience `api://AzureADTokenExchange` in public Azure. Enable OIDC issuer and workload identity on cluster, create UAMI and FIC, annotate service account with client ID, label pod `azure.workload.identity/use: "true"`, use Azure Identity library. Cluster identity, kubelet identity, Kubernetes API user and pod identity serve different purposes. Node image pulls use configured kubelet/registry authentication, not automatically the application pod token. V-REF: AKS workload identity docs describe projected service-account tokens and the Azure Identity SDK. Other clouds or evolving identity-binding features require explicit verification; no preview dependency is assumed.

GitHub Actions default environment-based subject example `repo:example-org/banking:environment:dev`; issuer `https://token.actions.githubusercontent.com`; restrict repo, protected environment, branch/deployment rules and reviewer policy. If subject customization is used, inspect actual configured claim format. Azure DevOps workload identity federation uses service connection's actual generated issuer and subject; do not copy GitHub values or assume all service connections use one issuer. Create one connection per environment; authorize only required pipelines. Workload tokens exchange for access tokens; they do not automatically grant ARM access. Separate privileged grant pipeline from ordinary deployment pipeline; never expose cloud credentials to untrusted pull request builds or arbitrary self-hosted runner jobs. Protect runner network paths to private services, isolate job workspaces, remove temporary credentials and logs.

### 2.5 Azure RBAC and effective permissions

```mermaid
flowchart TD
  MG[Management group] --> SUB[Production subscription]
  SUB --> RG[Payments resource group]
  RG --> KV[Key Vault]
  RG --> SB[Service Bus namespace]
  SB --> Q[Queue]
  A[Inherited platform role] -.-> MG
  B[Deployment grant] -.-> RG
  C[Runtime grant] -.-> Q
```

A role definition lists permitted operations; role assignment binds principal, role and scope. Built-in roles are provider-maintained; custom roles should enumerate required operations, avoid wildcards where practical and constrain assignable scopes. `Actions` and `NotActions` describe management-plane operations and exclusions in a role; `DataActions` and `NotDataActions` describe supported data-plane operations and exclusions. NotActions is subtraction within one role, not explicit deny across roles. Effective allows combine matching assignments (direct/group/inherited) subject to conditions and deny assignments. Deny assignments can override allows and are typically Azure-managed, not ordinary customer-authored RBAC grants. V-REF: deny assignment documentation. Azure ABAC adds conditions to supported actions/resources; not universal attribute policy for all Azure services. Azure Policy evaluates resource configuration and can deny noncompliant operations, not replace principal authorization. A resource lock protects supported management-plane operations, not necessarily data-plane deletes.

Example: role A grants read/write except delete; role B grants delete at same scope. Without a relevant deny or other enforcement, delete can be allowed. Do not use NotActions as segregation of duties. Avoid broad Contributor where a principal needs only one resource operation; Contributor generally cannot assign RBAC roles but may alter configurations exposing data or attaching identities. Inventory indirect privilege via compute execution, identity attachment, role assignment, Key Vault policy modification, storage key retrieval, deployment scripts and pipeline control. Apply separate grants for ARM and data services. Entra administrative roles and Azure RBAC have distinct permission models; privilege elevation paths must be reviewed.

### 2.6 Privileged access and human governance

PIM offers eligible/time-bound privileged roles with configured activation requirements; use justification, ticket, MFA, approval, time limit and alerting as supported. Some workloads require continuously active grants; scope them narrowly and review regularly rather than using human PIM as a runtime dependency. Conditional Access evaluates relevant sign-in conditions and policies; report-only rollout, test representative users, exclude and protect emergency access accounts according to tested design. Workload identity Conditional Access differs in support/licensing from human policies; do not assume it covers all managed identities. Access reviews certify membership/assignments and remove unneeded privileges after accountable decisions. Use at least two independently usable emergency access accounts following Microsoft guidance (V-REF); permanent active emergency administrative roles rather than reliance on PIM activation, strong phishing-resistant methods independent of normal dependencies, secure custody, alert every use, periodic drills. Emergency accounts are not daily admins or bypass for ordinary approvals. Review exact license and feature support before enabling PIM, governance, risk-based CA and workload features.

## 03 — Capability comparison matrices

### 3.1 Credential selection

| Option | Benefit | Risk / limitation | Preferred use |
|---|---|---|---|
| System-assigned MI | Lifecycle bound, no secret management | Recreate changes principal | Single resource-owned workload |
| User-assigned MI | Stable identity, pregrant | Over-sharing and attachment risk | ACA API or specific worker |
| Workload federation | Short-lived external assertion | Issuer/subject trust and runner compromise | AKS, GitHub, Azure DevOps |
| Certificate credential | Asymmetric client authentication | Key custody and rotation | Unsupported federation legacy integration |
| Client secret | Broad compatibility | Leakage and rotation burden | Time-limited exception only |
| AzureCliCredential | Local developer account | Human privilege unsuitable for service | Explicit nonprod local mode |
| DefaultAzureCredential | Convenient credential chain | Unexpected fallback/identity selection | Local development with controlled configuration |
| Specific TokenCredential | Deterministic production identity | Explicit host configuration | Production managed/workload identity |

V-REF: Microsoft .NET Azure Identity best practices recommend deterministic production credentials and reuse credential instances. Do not silently fall back from a failing workload identity to developer or environment credentials in production.

### 3.2 Proposed service role assignment matrix

| Principal (per environment) | Target and smallest practical scope | Allowed operations | Required negative proof |
|---|---|---|---|
| Customer | Customer API | Own account read/submit per entitlement | Other tenant read; approve |
| Workforce maker | Operator API | Create instruction | Self approval; direct ledger write |
| Workforce checker | Operator API | Approve assigned instruction | Own instruction approval |
| App deploy | Owned application RG/resources | Approved compute/config change | Role grants; other environment writes |
| Grant deploy | Explicit identity/resource scopes | Approved grants only | Unapproved role or scope escalation |
| Platform deploy | Platform modules/scopes | Approved network/policy operations | Financial data read |
| Policy remediation | Specific policy resources | Required DINE/Modify actions | Arbitrary write and role grant |
| API MI | SQL database | Execute designated procedures | Direct DML; reconciliation role |
| API MI | Key Vault | Key Vault Secrets User only where secret retrieval needed | Secret write/delete; key management |
| API MI | Redis instance | Configured Redis user and supported cache permissions | Other environment/cache; disallowed commands |
| Relay MI | Service Bus queue/topic | Azure Service Bus Data Sender | Receive/manage namespace |
| Settlement MI | Service Bus subscription/queue | Azure Service Bus Data Receiver | Send/manage outside assigned route |
| Settlement MI | SQL database | Execute settlement procedure | Arbitrary account update |
| Image pull identity | ACR | AcrPull or ABAC repository reader as applicable | Push/delete |
| Build identity | ACR approved repositories | AcrPush or ABAC repository writer as applicable | Unapproved repository write |
| Evidence writer | Storage container | Narrow write capability with protected custody | Delete/overwrite retained evidence |
| Evidence reader | Storage container | Storage Blob Data Reader | Write/delete |
| Telemetry collector | Applicable Azure Monitor ingestion resource | Monitoring Metrics Publisher where supported for configured ingestion | Read protected logs or change DCR |
| Reconciliation MI | SQL read-only views and evidence store | Read financial facts, write discrepancy reports separately | Post/approve/modify ledger |
| SecOps analyst | Sentinel/Log Analytics scoped | Read relevant security records, investigate | Change financial roles or delete audit |

All roles must be inspected for actual operations and mode, not inferred from names. Key Vault uses Azure RBAC permission model where configured; vault Contributor is not the same as Secrets User. Separate keys (crypto operations), secrets (retrieval) and certificates; prefer MI authentication over storing connection passwords. SQL engine grants are separate from Azure RBAC. ACR ABAC-enabled registry mode does not honor legacy AcrPull/AcrPush for repository data operations (V-REF); use Container Registry Repository Reader/Writer and appropriate conditions; catalog listing is separately granted if needed. Redis Entra data authentication requires a configured Redis user, token renewal and supported permissions (V-REF), not generic ARM Contributor. Storage Blob Data Contributor includes deletes; do not grant it to evidence writers without analyzing custody and immutability. Service Bus sessions, duplicate detection and delivery are not identity controls. APIM MI backend access requires target authorization; inbound policy and downstream identity are separate. Azure Monitor roles differ by ingestion mode (DCR, Application Insights, metrics); verify the exact scope and supported auth.

### 3.3 Governance control comparison

| Control | Enforces | Does not establish |
|---|---|---|
| Conditional Access | Applicable sign-in policy | SQL account entitlement |
| PIM | Privileged role activation lifecycle | Safe actions after activation |
| Azure RBAC | Azure resource operations | Universal database permission |
| Azure Policy | Resource configuration | Principal identity |
| Private Link | Private network path | Authentication or tenant authorization |
| App authorization | Business permission | Cloud infrastructure governance |
| SQL transaction guard | Current financial state and entitlement | Directory identity proof alone |
| Audit/Sentinel | Observation and investigation | Prevention by itself |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Caller needs access] --> B{Human interactive?}
  B -->|Yes| C{Customer or workforce?}
  C -->|Customer| D[Approved CIAM and account mapping]
  C -->|Workforce| E[Entra workforce and CA PIM as needed]
  B -->|No| F{Azure managed host?}
  F -->|Yes| G{Pod federation required?}
  G -->|Yes| H[AKS workload identity]
  G -->|No| I[Managed identity]
  F -->|No| J{Trusted external issuer supported?}
  J -->|Yes| K[Federated identity credential]
  J -->|No| L[Certificate or approved temporary exception]
  D --> M[Validate target and least privilege]
  E --> M
  H --> M
  I --> M
  K --> M
  L --> M
  M --> N[Positive and negative evidence]
```

Selection criteria: reject any option that shares prod/nonprod credentials, cannot enforce intended target permission, has no owner/revocation path, violates privacy/residency or permits self-approved financial actions. Then score remaining options for operational simplicity, token lifecycle, recovery, observability, interoperability and cost. Example P: weights 35% security, 25% operation, 20% lifecycle, 10% portability, 10% cost. For ACA runtime MI scores (5,5,4,2,4) = 4.40/5; certificate (3,2,2,4,3) = 2.65/5; shared secret fails mandatory gate. Scores are judgments, not benchmarks. Review after service or identity change.

## 05 — Practical implementation examples

### 5.1 Repository and ownership

```text
banking-platform/
  src/Payments.Api/              # customer and operator policies
  src/Settlement.Worker/          # scoped broker/SQL permissions
  src/Reconciliation.Worker/     # independent read-only authority
  infra/bicep/modules/identity/
    uami.bicep
    vault-role.bicep
    federated-credential.bicep
  infra/bicep/roots/identity/      # separate grant pipeline
  infra/bicep/parameters/          # dev/test/uat/stage/prod/dr
  infra/terraform-alternative/identity/ # independent sandbox/state
  infra/policy/identity/
  tests/Identity.Unit/
  tests/Identity.Integration/
  tests/Identity.CloudProbes/
  .github/workflows/
  pipelines/
  evidence/schemas/
```

This is a proposed tree; excerpts below do not implement every file. Keep resource ownership registry, approved role IDs, exact CLI/compiler/provider/module versions and lock files. Bicep owns main Azure resources; Terraform alternative uses separate sandbox and protected remote backend; never both. Deploy workload resources and role assignments through distinct identities. Bootstrap privileged scope and backend through independently approved platform process.

### 5.2 Bicep UAMI and federation module

Illustrative resource-group module; validate API versions in target environment. Only privileged identity pipeline may create or change federation. No automatic broad role grants.

```bicep
// uami.bicep
param name string
param location string = resourceGroup().location
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = {
  name: name
  location: location
}
output resourceId string = identity.id
output principalId string = identity.properties.principalId
output clientId string = identity.properties.clientId
```

```bicep
// federated-credential.bicep
param identityName string
param credentialName string
param issuer string
param subject string
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' existing = {
  name: identityName
}
resource fic 'Microsoft.ManagedIdentity/userAssignedIdentities/federatedIdentityCredentials@2023-01-31' = {
  parent: identity
  name: credentialName
  properties: {
    issuer: issuer
    subject: subject
    audiences: ['api://AzureADTokenExchange']
  }
}
```

Validate issuer from authorized cluster/service connection, subject from approved namespace/service account or protected CI environment; reject wildcard trust or unrelated repositories. Client and principal IDs are nonsecret identifiers but should remain subject to inventory access rules.

```bicep
// vault-role.bicep: run in vault resource group
param vaultName string
param principalId string
// Key Vault Secrets User, public Azure built-in role ID; inspect live definition
var roleId = subscriptionResourceId('Microsoft.Authorization/roleDefinitions', '4633458b-17de-408a-b874-0445c86b69e6')
resource vault 'Microsoft.KeyVault/vaults@2023-07-01' existing = {
  name: vaultName
}
resource grant 'Microsoft.Authorization/roleAssignments@2022-04-01' = {
  name: guid(vault.id, principalId, roleId)
  scope: vault
  properties: {
    principalId: principalId
    principalType: 'ServicePrincipal'
    roleDefinitionId: roleId
  }
}
```

Scope this to a dedicated sandbox vault containing only synthetic secrets for this workload; validate RBAC permission model. For more granular use, assess secret-level scope and operational trade-offs. Never use deployment output to carry secret values. Assignment propagation is asynchronous; bounded retry for expected transient authorization delay, fail closed at timeout. Never grant Owner to fix a 403.

### 5.3 Terraform independent alternative

```hcl
terraform {
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
  backend "azurerm" {}
}
provider "azurerm" {
  features {}
  subscription_id = var.sandbox_subscription_id
}
variable "sandbox_subscription_id" { type = string }
variable "resource_group_name" { type = string }
variable "vault_id" { type = string }
variable "location" { type = string }
resource "azurerm_user_assigned_identity" "reader" {
  name = "id-tf-lab-reader"
  resource_group_name = var.resource_group_name
  location = var.location
}
resource "azurerm_role_assignment" "reader" {
  scope = var.vault_id
  role_definition_name = "Key Vault Secrets User"
  principal_id = azurerm_user_assigned_identity.reader.principal_id
}
```

Use prebootstrapped private Azure Storage backend, Entra/OIDC auth, distinct state key and principal. Pin exact tested provider via committed lock file; constraint above is illustrative. Confirm vault ID belongs to sandbox ownership registry before plan/apply; no production scope. Terraform plan saved file contains sensitive material even when output marked sensitive. Protect plan/state, approvals and backup; replan on drift; review deletion plan before applying. Grant removal and identity deletion must respect dependency order. This snippet does not provision backend, vault or compute; prerequisites are explicit.

### 5.4 AKS service account example

```yaml
apiVersion: v1
kind: ServiceAccount
metadata:
  name: relay
  namespace: payments
  annotations:
    azure.workload.identity/client-id: "<relay-uami-client-id>"
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: relay
  namespace: payments
spec:
  replicas: 1
  selector:
    matchLabels: {app: relay}
  template:
    metadata:
      labels:
        app: relay
        azure.workload.identity/use: "true"
    spec:
      serviceAccountName: relay
      containers:
      - name: relay
        image: <approved-registry>/relay@sha256:<approved-digest>
        securityContext:
          runAsNonRoot: true
          allowPrivilegeEscalation: false
          readOnlyRootFilesystem: true
          capabilities: {drop: [ALL]}
          seccompProfile: {type: RuntimeDefault}
```

Namespace, OIDC issuer, federation subject, approved non-root image, network policy, registry pull identity and cluster admission controls must exist. Restrict who can create pods using the service account; namespace RBAC alone may not protect arbitrary service-account selection. Test wrong namespace, wrong service account and unrelated UAMI. ACA uses configured managed identity attached to app; grant registry image pull via supported registry identity configuration, separate from runtime data role when justified. Functions and VMs use their supported identity settings; do not copy Kubernetes token file configuration to other hosts.

### 5.5 C# 14 / .NET 10 deterministic credentials and service clients

Target `net10.0`, choose compatible pinned package versions of Azure.Identity, Azure.Security.KeyVault.Secrets, Azure.Messaging.ServiceBus, Microsoft.Data.SqlClient, Microsoft.EntityFrameworkCore.SqlServer, Microsoft.Identity.Web and OpenTelemetry packages. No package versions are asserted as tested. Code excerpts require configuration, valid resources and dependency registration. Prefer singleton credential and long-lived thread-safe service clients. Example for ACA UAMI or AKS workload federation; explicit mode, local CLI only in Development.

```csharp
using Azure.Core;
using Azure.Identity;
using Azure.Security.KeyVault.Secrets;
using Azure.Messaging.ServiceBus;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;

var builder = WebApplication.CreateBuilder(args);
var mode = builder.Configuration["Identity:Mode"]
    ?? throw new InvalidOperationException("Identity mode required");
TokenCredential credential = mode switch
{
    "AcaUserAssigned" => new ManagedIdentityCredential(
        ManagedIdentityId.FromUserAssignedClientId(
            builder.Configuration["Identity:ClientId"]
            ?? throw new InvalidOperationException("ClientId required"))),
    "SystemAssigned" => new ManagedIdentityCredential(),
    "AksFederated" => new WorkloadIdentityCredential(),
    "LocalCli" when builder.Environment.IsDevelopment() => new AzureCliCredential(),
    _ => throw new InvalidOperationException("Unsupported identity mode")
};
builder.Services.AddSingleton<TokenCredential>(credential);
builder.Services.AddSingleton(new SecretClient(
    new Uri(builder.Configuration["Vault:Uri"]!), credential));
builder.Services.AddSingleton(new ServiceBusClient(
    builder.Configuration["Bus:Namespace"]!, credential));
// Register only clients needed by this workload; relay gets Sender, not Receiver.
```

Do not initialize a Service Bus client just to make an API privileged; register per workload. For local development, use a separate test identity and test subscription, not personal production access. `DefaultAzureCredential` is convenient locally; inspect chain order and explicitly prevent unwanted credentials in production. SDK caches tokens according to supported credential behavior. Never cache tokens in shared Redis or emit bearer tokens in diagnostics.

### 5.6 SQL managed identity and EF Core

SQL Managed Instance must have configured Entra administrator, instance identity and required directory lookup permission for principal provisioning. V-REF: Microsoft SQL Entra authentication and MI configuration docs. SQL Server 2022 local Testcontainers lab uses local SQL auth with disposable test credentials, not proof of cloud Entra auth. For cloud use supported Microsoft.Data.SqlClient version and authentication mode or stable AccessTokenCallback; do not set both token callback and conflicting authentication connection string settings. Use TLS with hostname validation; no `TrustServerCertificate=True` in cloud.

```csharp
// ACA UAMI example using SqlClient's built-in auth (check selected driver version)
var cs = new SqlConnectionStringBuilder
{
    DataSource = builder.Configuration["Sql:Host"],
    InitialCatalog = "Payments",
    Authentication = SqlAuthenticationMethod.ActiveDirectoryManagedIdentity,
    UserID = builder.Configuration["Identity:ClientId"],
    Encrypt = SqlConnectionEncryptOption.Mandatory,
    TrustServerCertificate = false
}.ConnectionString;
builder.Services.AddDbContext<PaymentsDbContext>(o => o.UseSqlServer(cs));
```

For AKS use supported workload identity authentication mode or a stable callback obtaining `https://database.windows.net/.default` via the selected credential. SqlClient version-dependent package requirements and pooling semantics must be verified; do not construct a different callback or token string per request if it fragments connection pools. EF retry strategies must not blindly retry ambiguous financial commits; reuse durable idempotency key and resolve committed state. Distinguish SQL login/user mapping from Azure resource roles. Example contained database principal provisioning, run only by approved database administrator after directory lookup verification; exact SQL MI support and login strategy require validation.

```sql
-- Synthetic sandbox; existing payments procedures/views required.
CREATE USER [id-payments-api-dev] FROM EXTERNAL PROVIDER;
CREATE ROLE [payments_api_executor];
GRANT EXECUTE ON OBJECT::payments.SubmitInstruction TO [payments_api_executor];
GRANT EXECUTE ON OBJECT::payments.ApproveInstruction TO [payments_api_executor];
ALTER ROLE [payments_api_executor] ADD MEMBER [id-payments-api-dev];
-- No table DML grants; test inherited roles and ownership chains.
CREATE USER [id-reconciliation-dev] FROM EXTERNAL PROVIDER;
GRANT SELECT ON OBJECT::recon.PostedJournalView TO [id-reconciliation-dev];
```

A runtime identity does not itself identify the human maker or checker; procedures receive actor mapping only from trusted application context and validate current tenant entitlement, distinct actors, state transition, amount and idempotency under appropriate locking. Avoid dynamic SQL or ownership chain surprises. SQL RLS can reinforce isolation, but pooled session context must be managed safely; prefer explicit tenant-scoped predicates and tested RLS, never treat untrusted request tenant as authority. Separate migration identity (DDL) from runtime identity. Validate direct DML denial from the actual cloud runtime principal, not an administrator simulating a role.

### 5.7 ASP.NET Core and Microsoft.Identity.Web

Illustrative workforce API profile. Customer API uses distinct issuer/scheme and account mapping. Configure exact authority/audience supported by chosen Entra token version and Microsoft.Identity.Web options. Do not copy generic tenant aliases into a single-tenant API.

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.Identity.Web;

builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme)
    .AddMicrosoftIdentityWebApi(builder.Configuration.GetSection("AzureAd"));
builder.Services.AddAuthorization(options =>
{
    options.AddPolicy("WorkforceApprove", p => p.RequireAuthenticatedUser()
        .RequireRole("Payments.Checker")
        .RequireAssertion(ctx => ctx.User.FindAll("scp")
            .Concat(ctx.User.FindAll("http://schemas.microsoft.com/identity/claims/scope"))
            .SelectMany(c => c.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries))
            .Contains("payments.approve", StringComparer.Ordinal)));
});
// Configure explicit claim mapping and verified issuer/audience; test actual token profiles.
// Endpoint also calls transaction-local authorization service before posting.
```

Do not accept app-only token for interactive maker/checker merely because it has a role with same name. Separate app roles and delegated scope policy; validate issuer and actor profile, app authorization, token lifetime, relevant authentication assurance and current business entitlements. Do not infer MFA from arbitrary client header or assume an `amr` value always exists. Use supported Conditional Access authentication context/step-up design and verify actual claims in selected flow. Return 401 for invalid authentication; 403 or consistent privacy-preserving not-found response for authenticated but unauthorized object access. No token contents in client-facing errors.

### 5.8 Redis, broker and other service integrations

Azure Managed Redis Entra auth uses `https://redis.azure.com/.default` and configured Redis user; supported client integration (e.g., Microsoft.Azure.StackExchangeRedis with StackExchange.Redis) refreshes token before expiry (V-REF). Test initial TLS connection, renewal on long-lived connection, unauthorized principal and cache outage. Do not manually set token as permanent password. Cache keys are tenant/environment scoped; shared cache permissions do not necessarily enforce per-key tenant isolation, so verify supported ACL model or use stronger cache separation. Redis cannot authorize posting; stale entitlement cache must not bypass SQL guard.

```csharp
// Conceptual Redis setup; confirm extension/package API in locked SDK version.
using StackExchange.Redis;
var configuration = ConfigurationOptions.Parse("<approved-cache-host>:10000");
configuration.Ssl = true;
await configuration.ConfigureForAzureWithTokenCredentialAsync(credential);
var redis = await ConnectionMultiplexer.ConnectAsync(configuration);
// Host/port are service configuration, not universal defaults.
```

Use one multiplexer per appropriate client configuration, not one per request. Confirm exact namespace/import for extension and endpoint port via current service docs. Service Bus client uses namespace FQDN plus TokenCredential; sender on designated queue/topic, receiver on designated queue/subscription. Disable shared key/local auth only after compatibility and recovery testing. ACR build identity pushes signed digest, deployment identity promotes approved digest, pull identity reads; registry admin account disabled subject to verified workflow. Storage uses `BlobServiceClient` with approved URI and credential; no account keys/SAS by default. Azure Monitor ingestion uses supported Entra auth and target DCR/resource role, separate diagnostic settings deployment. APIM policy `authentication-managed-identity` uses target resource audience and approved identity client ID when necessary; do not expose backend tokens to customers. See service-specific refs and test wrong audience, wrong role and wrong environment independently.

### 5.9 CI/CD federation and privileged change

```yaml
# GitHub Actions outline; pin actions to reviewed full commit SHA before use.
name: scoped-dev-deploy
on: workflow_dispatch
permissions:
  contents: read
jobs:
  deploy:
    environment: dev
    runs-on: ubuntu-latest
    permissions:
      contents: read
      id-token: write
    steps:
      - uses: actions/checkout@<reviewed-full-sha>
      - uses: azure/login@<reviewed-full-sha>
        with:
          client-id: ${{ vars.AZURE_CLIENT_ID }}
          tenant-id: ${{ vars.AZURE_TENANT_ID }}
          subscription-id: ${{ vars.AZURE_SUBSCRIPTION_ID }}
      - name: Scope check and preview
        run: |
          set -euo pipefail
          test "$(az account show --query id -o tsv)" = "${{ vars.AZURE_SUBSCRIPTION_ID }}"
          az deployment group what-if -g rg-payments-dev --template-file infra/bicep/roots/app/main.bicep
```

Outline intentionally stops at preview; deploy after separate approval bound to reviewed compiled template, parameters, commit, scope and digest. Environment variable settings are not independent authorization; compare against separately controlled ownership registry, use role assignment scope to prevent cross-environment writes, rerun preview before deployment. GitHub OIDC `id-token: write` permits requesting assertion, not resource access by itself. Azure DevOps alternative: create Azure Resource Manager service connection using workload identity federation, approve actual generated issuer/subject, restrict pipeline authorization, use environment checks and AzureCLI task; keep privileged role assignment connection separate. Protect workflow files via CODEOWNERS and branch policies, avoid untrusted PR execution on privileged agents. No long-lived Azure client secret in pipeline.

### 5.10 Evidence contract and negative tests

```json
{
  "controlId": "IAM-007",
  "testId": "TS-007",
  "environment": "sandbox-dev",
  "principalObjectId": "<synthetic-id>",
  "targetResourceId": "<approved-resource-id>",
  "operation": "SecretGet",
  "expected": "Deny",
  "observed": null,
  "artifactSha256": null,
  "utc": null,
  "status": "NotRun",
  "reviewer": null
}
```

Evidence includes approved source host/path, principal ID, role snapshot, service correlation ID, expected and actual result, timestamps, artifact and policy versions, reviewer and expiry. Never store access tokens. Distinguish network timeout (inconclusive identity proof), invalid token (authentication denial) and valid authenticated principal lacking grant (authorization denial). A negative cloud test first establishes healthy service path and valid expected token profile; otherwise a 403 or timeout is not reliable proof of least privilege. Use disposable synthetic data and nonmutating or safely bounded operations. xUnit/Testcontainers verify local application and SQL invariants; actual Entra claims/roles require separate cloud probe against real sandbox identities. Mock authentication is not proof of cloud identity.

```csharp
// xUnit domain-level example; illustrative pure invariant, not cloud test.
public sealed class ApprovalRulesTests
{
    [Theory]
    [InlineData("tenant-a", "tenant-a", "maker", "checker", true)]
    [InlineData("tenant-a", "tenant-b", "maker", "checker", false)]
    [InlineData("tenant-a", "tenant-a", "maker", "maker", false)]
    public void ApprovalRequiresSameTenantAndDistinctActor(
        string instructionTenant, string actorTenant,
        string maker, string checker, bool expected)
    {
        bool actual = instructionTenant == actorTenant && maker != checker;
        Assert.Equal(expected, actual);
    }
}
```

Actual test must exercise canonical domain implementation, current entitlement and SQL transaction under concurrent revocation; this pure example demonstrates only two necessary conditions. Use WebApplicationFactory test issuer fixtures for wrong issuer/audience/scopes; create SQL Server Testcontainers fixture with seeded synthetic actors and procedure grants. Record engine version and image digest; cloud Entra tests run separately.

### 5.11 Integrated laboratory workbook

All laboratories require explicit authorization, a disposable synthetic sandbox, a preapproved budget, and a named cleanup owner. Capture exact CLI/SDK versions and resource IDs. These are procedures and expected outcomes, not executed results. For cloud tests use an authorized runner on the same approved private path; never broaden networking to make a test pass. For destructive operations use a dedicated lab object only.

| Lab | Procedure | Expected evidence and cleanup |
|---|---|---|
| L01 | Inventory tenant, app object and tenant-local service principal with approved directory read access; compare client ID, principal ID and tenant ID. | Three distinct identifier types recorded; remove temporary directory grant. |
| L02 | Create synthetic workforce maker/checker and customer actor mappings; exercise joiner, mover and leaver. | Old incompatible duties removed before new grant; disable test accounts. |
| L03 | Configure authorization code + PKCE through approved test client; verify exact redirect, state, nonce and API token profile. | Successful permitted login and rejected invalid correlation; delete temporary redirect. |
| L04 | Configure app-only client credentials through federation; call machine-only endpoint. | Application role accepted; delegated approval endpoint denied. Remove FIC. |
| L05 | Use test issuer fixtures in WebApplicationFactory for expired, wrong audience and wrong issuer tokens. | 401 and no protected effect; retain sanitized test report. |
| L06 | Configure synthetic B2B guest sponsor and scoped app assignment; remove assignment. | Allowed then denied after measured propagation; remove guest. |
| L07 | Exercise PIM eligible activation in approved sandbox; request approval and observe expiry. | Activation audit, expiration and no unauthorized scope; remove assignment. |
| L08 | Run Conditional Access report-only policy against test groups before enforcement. | Expected evaluated conditions, exclusions independently reviewed; remove lab policy. |
| L09 | Conduct controlled emergency access tabletop/drill with identity team. | Alert and independent access verified; secure custody restored, no emergency credential in report. |
| L10 | Deploy UAMI Bicep module to lab RG using approved grant identity; record output IDs. | No role granted implicitly; delete after dependent grants removed. |
| L11 | Enable system-assigned MI on disposable host; compare lifecycle after authorized recreation. | Principal ID lifecycle recorded; remove stale grants and host. |
| L12 | Attach UAMI to ACA test app; call dedicated Key Vault synthetic secret. | Correct principal and successful read; no secret value captured. Remove app/grant. |
| L13 | Configure AKS OIDC issuer, service account, FIC and pod labels; acquire target token via SDK. | Actual pod identity and permitted target request; remove deployment/FIC/service account. |
| L14 | Repeat L13 with wrong service account and namespace in controlled fixture. | Federation failure with valid cluster setup; remove fixture. |
| L15 | Run GitHub protected environment workflow with dedicated federated principal. | Preview and approved scoped deployment succeed; wrong environment denied; remove FIC. |
| L16 | Repeat equivalent Azure DevOps federated service connection in separate lab. | Actual issuer/subject recorded and pipeline restrictions tested; retire service connection. |
| L17 | Provision Terraform identity/grant in independent resource ownership scope; review plan and apply. | State lock and target scope verified; review destroy and remove lab resources. |
| L18 | Assign custom role with narrowly enumerated actions; test operation and unrelated denied action. | Effective permission evidence includes inherited grants; remove custom grant then definition if unused. |
| L19 | Demonstrate NotActions subtraction using non-sensitive disposable resource and two reviewed roles. | Other role may still permit excluded action; remove both grants. |
| L20 | Read Key Vault synthetic secret as Secrets User; attempt harmless denied operation on lab vault. | Read success, write denied, same healthy path; remove test secret and grant per retention. |
| L21 | Provision SQL contained users, execute approved procedure and attempt direct table write in rollback-safe fixture. | Procedure allowed, direct DML denied; drop test principal after connections drained. |
| L22 | Run concurrent maker-checker, tenant mismatch and entitlement revocation tests using canonical SQL logic and Testcontainers. | No unauthorized journal effect; dispose container and synthetic volumes. |
| L23 | Configure Redis Entra user and test long-lived client token renewal and wrong user. | Successful renewal and denied unauthorized connection; remove cache user. |
| L24 | Assign Service Bus sender/receiver to separate lab principals; try opposite operation using dedicated queue. | Sender/receiver separation, no unexpected message consumption; drain/delete queue. |
| L25 | Test ACR pull-only principal against approved repository and denied push to disposable repository. | Correct registry permission mode and no unauthorized artifact; remove grants and lab images. |
| L26 | Test evidence storage write/read custody with synthetic blobs; try prohibited delete on protected fixture. | Integrity and access evidence, retain according to approved lab policy. |
| L27 | Configure APIM managed identity backend call to approved test API; verify target audience and end-user authorization separately. | Wrong backend token and unentitled actor rejected; retire test API. |
| L28 | Configure Entra-authenticated telemetry ingestion using supported DCR/resource mode; verify collector has no broad log access. | Receipt and denied unrelated read; remove diagnostic fixture. |
| L29 | Run cross-environment probes with dev and test identities against synthetic resources in two isolated environments; establish permitted path separately. | Network and identity denial recorded distinctly; remove fixtures. |
| L30 | Inventory role assignments, service principals, FICs and owners using approved Graph/ARM read access; simulate drift in lab. | Detected unauthorized grant and reviewed removal; reconcile inventory. |
| L31 | Measure cold and warm token acquisition, bounded retry, expiry and controlled issuer failure via mock dependency or isolated fixture. | Percentiles, token fetch count and no fail-open behavior; remove fault configuration. |
| L32 | Conduct synthetic compromised runtime identity exercise: isolate workload, remove grant/FIC, replace identity if required, verify recovery. | Measured containment, residual token/session analysis and reconciled financial state. |
| L33 | Execute independent reconciliation identity read-only probe and denial of posting. | Evidence reader cannot mutate ledger; archive discrepancy report. |
| L34 | Run complete federated deployment and runtime data access acceptance; repeat with wrong principal and wrong environment. | Digest-bound deployment, positive and negative evidence, approved cleanup and residual cost check. |

### 5.12 Reproducible sandbox runbook: one permitted read, one denied operation

Preconditions: platform team has created a dedicated lab subscription/RG, private endpoint and DNS for a dedicated RBAC-mode Key Vault, synthetic secret `probe`, a supported Azure host on approved network, an identity grant pipeline and a read-only evidence reviewer. No production resource IDs. Replace placeholders from an independently controlled registry, not from untrusted workflow input. The following commands are illustrative and require version checks and separate approvals.

```bash
set -euo pipefail
: "${LAB_SUB:?approved lab subscription required}"
: "${LAB_RG:?approved lab resource group required}"
: "${LAB_VAULT:?approved lab vault required}"
test "$(az account show --query id -o tsv)" = "$LAB_SUB"
az deployment group what-if -g "$LAB_RG" -f uami.bicep -p name=id-iam-lab
# After reviewed preview and approval, same artifact/parameters:
az deployment group create -g "$LAB_RG" -f uami.bicep -p name=id-iam-lab
# Grant pipeline (different identity) runs vault-role.bicep with verified principalId.
# Host owner attaches the lab UAMI and deploys approved probe artifact.
```

On the host, use explicit ManagedIdentityCredential configured with expected client ID, then call `SecretClient.GetSecretAsync("probe")`; record status and secret identifier only, not value. A second probe attempts `SetSecretAsync` against a designated disposable name with synthetic value, expects authorization denial; if unexpectedly permitted, stop release, capture sanitized evidence and remove that synthetic secret with a separately authorized cleanup identity. The same valid credential and healthy path establish that the negative result is not a network outage. Verify no role assignment write privilege via inventory and a safe approved negative operation on lab scope; avoid broad destructive probes. Independently compare principal ID from deployment, host attachment, target service audit, role assignment and evidence manifest. Revoke grant, detach identity, stop/delete host as authorized, delete UAMI only after dependent resources removed; reconcile retained soft-deleted vault items and billing. Do not disable purge protection to speed cleanup. No success claimed here.

## 06 — Enterprise banking scenarios

### 6.1 Customer payment submission and operator approval

Customer logs in through approved customer issuer, BFF validates session and calls customer API with customer access token. Operator uses workforce issuer and step-up policy. API validates token and maps durable actor; authorization checks tenant account entitlement. SQL procedure validates instruction state, distinct maker/checker, current entitlement, version, amount/currency and idempotency under transaction. API managed identity has procedure execute only. Ledger entries and outbox commit atomically; relay identity sends obligation, consumer deduplicates and settles, independent reconciliation reads authoritative journals and external synthetic settlement receipts. A successful Entra login or role claim does not imply permission to approve a particular instruction. Test entitlement revoked after token issuance, duplicate approval, concurrent checker, other tenant and same maker. No unauthorized financial effect is acceptable.

```mermaid
sequenceDiagram
  participant M as Maker
  participant C as Checker
  participant API as Operator API
  participant DB as SQL authority
  participant R as Relay
  participant S as Service Bus
  participant Q as Independent reconciler
  M->>API: Submit with delegated token
  API->>DB: Submit as scoped runtime principal
  C->>API: Approve with step-up and delegated token
  API->>DB: Approve with durable actor context
  DB->>DB: Validate distinct actor and current entitlement
  DB->>DB: Commit journal and outbox atomically
  R->>DB: Read pending obligation
  R->>S: Publish as sender identity
  Q->>DB: Read committed journal facts
  Q->>Q: Compare independent settlement receipts
```

### 6.2 Deployment compromise and indirect privilege

An app deploy principal cannot grant Azure roles, yet can update ACA image to arbitrary code if release controls fail. That code may obtain the attached API MI token. Therefore separate pipeline reviewer, image signer, registry writer, deploy principal, runtime principal and role grant principal; enforce approved digest and environment approvals, restrict attachment, monitor config drift and test artifact provenance. After suspected compromise, freeze pipeline, isolate workload, assess issued tokens and downstream sessions, remove unauthorized trust/grants, restore reviewed artifact and rotate affected credentials if applicable. Do not assume deleting federation instantly invalidates already-issued target access tokens. Evaluate target revocation/session behavior and verify actual denial. Reconcile ledger/outbox/settlement independently before restoring write traffic.

### 6.3 Cross-environment and cross-tenant access

Dev deploy cannot write production ARM resources; dev runtime cannot read production vault, cache, queue or SQL. A blocked route is good defense but not proof of IAM; test valid dev identity against separately authorized test target with healthy reachability and no grant. Never open production network to dev for testing. Use production-like isolated replicas and approved in-environment probes with nonprivileged test identity. Customer from tenant A cannot read tenant B's payment even if both share same cloud identity tenant. Verify resource-local authorization and privacy-preserving error response. Audit no unauthorized financial effect.

### 6.4 Privileged role drift and reconciliation

An operator moves from maker to checker. HR lifecycle event triggers removal of maker entitlement and new approved checker grant; current SQL actor entitlement changes transactionally, not just token cache refresh. Existing access tokens may remain valid until expiry but cannot bypass current transaction guard. Independent risk reviewer checks incompatible roles, PIM activation logs and stale memberships. Reconciliation identity reports suspicious approvals without modifying balances. If a legitimate emergency change is needed, record change, time bound access, preserve evidence and reconcile to versioned desired state rather than silently accepting drift.

### 6.5 DR identity and writer fencing

Preprovision recovery workload identity and minimal target grants under separate DR subscription. Keep financial writer disabled until authoritative fencing and recovery verification; identity readiness does not mean permission to operate active writer. During recovery confirm private DNS, token acquisition, target identity, key custody, SQL compatibility and reconciliation. Promote only via approved runbook with durable fencing. If identity provider outage prevents new token issuance, do not bypass authentication; continue only operations explicitly safe under existing valid tokens and current entitlement controls. RTO includes identity readiness and independent reconciliation, not just compute startup.

### 6.6 Third-party integration and customer account recovery

External supplier workforce uses sponsored B2B relationship or approved machine federation with narrowly scoped application role. No shared account or access to unrelated bank records. Record purpose, data classes, consent/legal basis where applicable, expiry and supplier exit procedure. Customer account recovery is distinct from workforce PIM; protect against takeover through approved proofing and risk-based flow. Require independent review before sensitive account changes, notify via approved channel and retain minimal evidence. MAS and privacy applicability requires institution-specific assessment; technology controls alone do not establish compliance.

## 07 — Performance, security and operations

### 7.1 Token caching and acquisition latency (P)

Assume 40 API replicas, each accessing three distinct resource scopes, 100 requests/s per replica, one token-dependent operation/request, effective refresh interval 2,700 seconds (hypothetical, not an Entra token lifetime guarantee). With one reused credential per process and one token cache entry per scope, ideal steady-state upstream acquisitions = 40 × 3 / 2,700 = 0.0444/s, about 160/hour. At cold start 120 entries may require acquisition in a burst. Without reuse, worst naive design attempts 4,000 token acquisitions/s; actual SDK behavior may cache differently, so measure upstream requests rather than count GetToken calls. Randomized startup and bounded concurrency smooth bursts without extending token validity. Use SDK refresh and expiration semantics; avoid custom shared token caches for service principals unless supported and justified. Never use stale/expired bearer token as availability fallback.

Example mean token path cost: warm lookup 0.2 ms, cold acquisition 120 ms, miss fraction 0.5%. Weighted mean = 0.995 × 0.2 + 0.005 × 120 = 0.799 ms. If miss fraction rises to 5%, mean = 6.19 ms. Mean does not predict p99: even a small cold fraction may dominate tail latency; measure histogram by credential mode, target and cache outcome, with bounded cardinality. Do not log token or actor identifiers in metric labels.

### 7.2 Concurrency and throttling

Suppose rolling update starts 30 replicas simultaneously, each requesting 3 scopes, with 150 ms average remote latency and a hypothetical effective rate budget of 20 acquisitions/s. Total 90 acquisitions; rate lower bound 90/20 = 4.5 s. With 6 concurrent acquisitions, latency bound 90 × .15 / 6 = 2.25 s. Overall ideal lower bound max(4.5,2.25) = 4.5 s excluding scheduling, retry, DNS/TLS, endpoint warm-up and service limits. This is not an Entra quota. Honor Retry-After when applicable, exponential backoff with jitter, retry only transient errors, cap attempts and total deadline. Invalid tenant/subject/permission is configuration failure, not an infinite retry candidate. For 1, 2, 4 second backoffs and four attempts of 150 ms, worst modeled time 7.6 s before jitter; ensure request deadline and circuit behavior are consistent. Prefer asynchronous startup readiness and traffic admission to stampede. Monitor 429, 401, 403 separately; a 403 due to role propagation may justify bounded initial deployment retry, not broad elevation.

### 7.3 Availability and revocation

Hypothetical cold path depends serially on issuer 99.95%, network 99.99%, target 99.99%. Under independence, availability = .9995 × .9999 × .9999 = 99.930011%; equivalent ~30.24 minutes per 30-day month. Existing valid cached tokens may reduce cold dependency frequency, but target service may revalidate or require renewal; shared DNS, tenant and regional failures violate independence. Do not advertise composed SLA as contract. Measure real successful operation SLI, not only token endpoint health. For a compromised workload assume residual access until target actually denies and sessions terminate; token expiry, service-specific cache, CAE support and permission propagation vary. Example containment timeline: alert 3 min + triage 5 + isolate 4 + revoke 3 + verify 10 = 25 min; actual residual access may be longer, separately report last successful unauthorized test window and first verified denial. No universal instant revocation promise.

### 7.4 Role and evidence coverage

Use a canonical expected access matrix keyed by principal, environment, resource, operation and control version. Positive and negative cases are separate rows. Example 800 applicable control instances: 650 fresh passes, 50 fresh failures, 40 stale, 40 unknown, 20 exceptions without passing evidence. Assessment coverage = 700/800 = 87.5%; assessed pass rate = 650/700 = 92.86%; effective evidence coverage = 650/800 = 81.25%. Exceptions are not successful controls. Critical unauthorized write or grant escalation blocks release irrespective of average. If 90 of 100 privileged assignments have current review, review coverage is 90%, not proof of 90% effective least privilege. If 12 of 300 workload identities lack owner, orphan/unknown-owner rate = 4%; investigate before deletion. Track privilege scope and indirect privilege, not raw role count alone.

| Metric | Definition | Proposed target / response |
|---|---|---|
| Secretless workload coverage | Eligible workloads using MI/FIC / eligible workloads | 100% for new banking workloads; documented exceptions |
| Cross-environment denial coverage | Fresh passing deny tests / required deny tests | 100% critical |
| Standing privileged human grants | Active broad assignments excluding approved emergency accounts | Zero unapproved |
| PIM activation review | Reviewed activations / required activations | 100% high-risk |
| Unowned identity count | Principals without accountable owner | Zero for production |
| Credential expiry risk | Expiring unmanaged credentials inside review horizon | No unapproved overdue |
| Token acquisition p99 | Cold and warm separated | Set after baseline and budget |
| Authorization denial anomalies | Unexpected denied operations by workload | Investigate by resource and change |
| Revocation verification time | Incident start to proven denied access | Risk-based SLO; measure |
| Evidence freshness | Controls with fresh artifact-bound evidence / applicable | 100% mandatory |

### 7.5 Illustrative identity governance cost model

All SGD values are hypothetical monthly inputs, not Azure/Entra prices or license quotes. Confirm licensing per user/workload and region with procurement; include audit retention, shared platform labor and supplier support. Example: 150 workforce governance seats × S$12 = S$1,800; 40 privileged seats incremental × S$8 = S$320 (only if not overlapping license bundle); security log ingestion 60 GB × S$3 = S$180; archive/query S$120; federated CI runner S$350; identity operations 30 hours × S$100 = S$3,000; independent review 10 hours × S$120 = S$1,200. Total S$6,970/month. For 3 million independently reconciled transactions, allocation = S$0.002323/transaction. Do not imply MI itself has a token per-request charge; actual billing depends on products and supporting services. Sensitivity: adding 20 hours operations = S$2,000 increase; doubling log ingestion volume at same illustrative rate adds S$180. Model base licenses and incremental costs without double counting; count customer identity usage separately if applicable. Cost allocation cannot justify removing mandatory controls.

### 7.6 Identity observability and inventory

Collect Entra sign-in categories (interactive, noninteractive, service principal, managed identity where supported), directory audit, Azure Activity Log for control-plane changes, target diagnostic/audit logs for data operations, PIM and access review records, pipeline logs and application security events. Correlate resource ID, principal object ID, environment, event type, result, correlation ID, trace ID where appropriate and policy version; restrict sensitive identity metadata. Azure Activity Log does not capture all SQL/cache data operations. Sentinel analytics and Defender for Cloud posture complement but do not replace independent audit. OpenTelemetry records acquisition latency and error class without raw authorization headers, tokens, SQL connection strings or customer identifiers. Keep security custody distinct from application write access; protect evidence retention and access. Detect telemetry gaps and failed delivery.

```kusto
// Azure Resource Graph query; exact scope and table support require validation.
authorizationresources
| where type =~ 'microsoft.authorization/roleassignments'
| extend principalId=tostring(properties.principalId),
         roleDefinitionId=tostring(properties.roleDefinitionId),
         assignmentScope=tostring(properties.scope)
| project id, subscriptionId, principalId, roleDefinitionId, assignmentScope
```

ARG inventory is not a full effective permission graph: include inherited scopes, group expansion, PIM eligibility/activation, conditions, deny assignments, directory roles, service-specific grants, guest trust, FICs and app consent via separately authorized Graph/ARM/service queries. Resolve unknown principals with directory owner; an unresolved ID can reflect permissions or propagation, not necessarily orphan. Export snapshots with timestamp and collection scope, compare approved registry, classify drift as unauthorized, emergency approved or provider-generated, require reviewer and evidence. Never automatically remove broad roles without impact analysis and emergency rollback path.

```kusto
// Sentinel/Log Analytics example: confirm table schema in workspace.
AzureActivity
| where TimeGenerated > ago(24h)
| where OperationNameValue =~ 'MICROSOFT.AUTHORIZATION/ROLEASSIGNMENTS/WRITE'
   or OperationNameValue =~ 'MICROSOFT.AUTHORIZATION/ROLEASSIGNMENTS/DELETE'
| project TimeGenerated, Caller, OperationNameValue, ActivityStatusValue,
          ResourceId, CorrelationId
```

Alert on role assignment outside approved change, new FIC, privileged app consent, unexpected credential, emergency account sign-in, workload identity from unexpected host/target, repeated token acquisition failure, denied financial approval and audit gap. Tune against expected rollout and propagation; do not use sign-in success alone to claim data access. Validate actual log coverage, schema and retention in each environment.

### 7.7 Threat-to-control-to-test-to-evidence register (P)

| Control | Threat | Design | Verification | Evidence owner |
|---|---|---|---|---|
| IAM-001 | Wrong issuer/audience | Explicit token profile | TS-001–004 | API security |
| IAM-002 | Customer impersonation | Durable actor mapping and CIAM | TS-005–008 | Identity/app |
| IAM-003 | Self approval or stale role | Transaction-local guard | TS-009–012 | Payments/data |
| IAM-004 | Privilege escalation | Separate grant and deploy principals | TS-013–016 | Platform/risk |
| IAM-005 | Federation trust abuse | Exact issuer/subject/audience | TS-017–020 | IAM/platform |
| IAM-006 | Runtime fallback | Deterministic credential | TS-021–024 | Workload owner |
| IAM-007 | Unauthorized target access | Least privilege data roles | TS-025–034 | Resource owners |
| IAM-008 | Cross-environment breach | Distinct identities and routing | TS-035–038 | Platform/security |
| IAM-009 | Privilege accumulation | PIM, review, lifecycle | TS-039–042 | IAM governance |
| IAM-010 | Unobserved compromise | Protected logs and response | TS-043–046 | SOC/assurance |
| IAM-011 | Identity failure / DR | Bounded retries, recovery and fencing | TS-047–050 | SRE/payments |
| IAM-012 | False assurance | Independent scoped evidence | TS-051–054 | Independent risk |

Identity incident response: detect and validate; establish affected principal, scope, token profile and resource operations; contain host/pipeline and grant/trust; preserve logs and financial evidence; remove unauthorized grants and credentials, recover approved artifact and identity; verify denial, restore minimal access and reconcile transactions; record actual containment time, residual token risk, regulator/customer notification decision through authorized governance. Do not use emergency accounts as routine workaround. MAS TRM guidance and institution-specific outsourcing/privacy obligations should be mapped by compliance; no regulatory opinion or approval is implied.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Preferred approach |
|---|---|---|
| One MI for all services | Shared blast radius and attribution | Per responsibility/environment identity |
| Contributor for runtime | ARM privilege and indirect escalation | Target-specific data grant |
| Owner for deployment convenience | Self-grant and destructive access | Separate scoped deployment/grant pipelines |
| Treat NotActions as deny | Other role restores privilege | Evaluate effective grants/conditions/deny |
| Private endpoint means authorized | Reachability without entitlement | TLS + identity + target authorization |
| Same app registration for customer and admin | Token confusion | Explicit issuers, audiences and schemes |
| Email as actor key | Mutable/reassigned identifiers | Durable issuer-subject mapping |
| App role alone approves payment | No current object entitlement | SQL transaction-local maker-checker |
| Shared prod/nonprod principal | Environment compromise | Distinct FIC, UAMI and scopes |
| DefaultAzureCredential everywhere | Unexpected fallback | Explicit production credential mode |
| New SDK client/token per request | Throttle and socket/pool churn | Long-lived credential and clients |
| Token in Redis/logs | Bearer credential leakage | SDK protected cache; redaction |
| Long-lived pipeline secret | Persistent credential theft | Protected OIDC federation |
| Broad FIC subject | Unapproved workload obtains token | Exact reviewed trust binding |
| Pod identity equals kubelet identity | Wrong permission boundary | Separate cluster, node, pod grants |
| SQL admin for API | Bypass financial invariants | Procedure-only principal |
| Disable TLS verification | Endpoint impersonation | Trusted CA and hostname validation |
| Redis Contributor assumed data access | Wrong permission model | Configured Redis user and token renewal |
| AcrPull in ABAC mode | Unexpected denied image pull | Correct repository role and conditions |
| Storage contributor for immutable evidence | Possible delete rights | Narrow custody, immutability and separate read |
| Green Policy dashboard equals IAM proof | No runtime denial evidence | Independent positive/negative probes |
| Immediate revocation assumed | Existing token/session residual | Measure target denial and isolate source |
| PIM for emergency activation dependency | Lockout during incident | Tested independent emergency accounts |
| Blind automated orphan deletion | Service outage | Owner lookup and approved retirement |
| Test auth mocks as cloud evidence | False confidence | Real sandbox identity tests plus unit tests |
| Restore DR identity and start writer | Dual financial writers | Durable fencing and reconciliation |

## 09 — Testing and validation

All cases below are **NotRun**. Expected behavior is a test oracle, not a result. Record actual outcome, artifact digest, tenant/subscription/resource, principal, time, role/policy snapshot, correlation ID and independent reviewer. Test least privilege against valid authenticated principal and healthy path; use synthetic data and dedicated targets. Do not capture live bearer tokens. Local tests do not validate cloud federation. Negative tests must verify no financial side effect, not only HTTP status.

| Test | Expected outcome |
|---|---|
| TS-001 | Valid expected issuer and audience accepted by matching API profile. |
| TS-002 | Wrong issuer rejected with no protected effect. |
| TS-003 | Wrong audience rejected. |
| TS-004 | Expired or not-yet-valid token rejected per validated clock policy. |
| TS-005 | ID token cannot authorize API operation. |
| TS-006 | Customer token cannot access workforce approval endpoint. |
| TS-007 | App-only token cannot satisfy delegated maker/checker profile. |
| TS-008 | Mutable email change does not change durable actor mapping. |
| TS-009 | Same actor maker/checker denied transactionally. |
| TS-010 | Cross-tenant object access denied. |
| TS-011 | Revoked current entitlement denied even with still-valid token. |
| TS-012 | Concurrent approval/idempotent replay yields one financial effect. |
| TS-013 | Deployment principal can update approved sandbox workload only. |
| TS-014 | Deployment principal cannot create unauthorized role assignment. |
| TS-015 | Runtime cannot perform ARM deployment or attach another identity. |
| TS-016 | Privileged grant changes require independent approved scope. |
| TS-017 | Exact GitHub protected environment FIC succeeds. |
| TS-018 | Unapproved repo/environment assertion exchange denied. |
| TS-019 | AKS correct service account exchange succeeds. |
| TS-020 | Wrong issuer, subject or audience fails exchange. |
| TS-021 | ACA selected UAMI matches expected principal. |
| TS-022 | Production mode refuses local developer fallback. |
| TS-023 | MI recreation drift detected and stale grant reviewed. |
| TS-024 | Long-lived client refreshes supported target token before expiry. |
| TS-025 | Vault permitted synthetic secret read succeeds. |
| TS-026 | Vault write/delete or unrelated vault access denied as designed. |
| TS-027 | SQL designated procedure executes. |
| TS-028 | SQL direct table DML and DDL denied to API principal. |
| TS-029 | Redis configured user authenticates and renews. |
| TS-030 | Redis unauthorized user/command denied under supported policy. |
| TS-031 | Service Bus sender cannot receive, receiver cannot send outside scope. |
| TS-032 | ACR pull succeeds, unapproved push denied in selected role mode. |
| TS-033 | Evidence reader cannot write/delete; custody protection verified. |
| TS-034 | APIM backend and Monitor ingestion roles scoped to target. |
| TS-035 | Dev deploy cannot mutate test/prod-like target scope. |
| TS-036 | Dev runtime cannot access other environment's synthetic data target. |
| TS-037 | Private network access without correct identity does not grant data access. |
| TS-038 | B2B guest without assignment denied protected application. |
| TS-039 | PIM activation/expiry and approval verified. |
| TS-040 | CA report-only then staged enforcement matches intended user population. |
| TS-041 | Emergency access independently works and alerts. |
| TS-042 | Joiner/mover/leaver and access review remove incompatible grants. |
| TS-043 | Unauthorized role/FIC drift detected by approved inventory. |
| TS-044 | Logs correlate control-plane grant and data-plane probe without tokens. |
| TS-045 | Compromise exercise measures actual denial and residual session risk. |
| TS-046 | Protected evidence gap alerts and recovery receipts captured. |
| TS-047 | Token acquisition throttling handled within bounded deadline. |
| TS-048 | Issuer/endpoint failure never triggers unsafe auth fallback. |
| TS-049 | DR identity target permissions proven without activating writer. |
| TS-050 | Recovery promotion preserves fencing and independent reconciliation. |
| TS-051 | Terraform/Bicep ownership, state and identities independently separated. |
| TS-052 | Artifact digest and scope bound to reviewer approval and deployment result. |
| TS-053 | Evidence distinguishes network failure, authentication and authorization denial. |
| TS-054 | Cleanup removes lab grants/FICs/resources; retention and costs reconciled. |

Benchmark plan: use authorized isolated workloads, fixed synthetic request mix and SDK versions, cold vs warm separate runs, monitor token fetch count, p50/p95/p99, 429/401/403, target latency, connection pool count and CPU. Compare reused credential/client with controlled short-lived fixture, not abusive load against shared identity service. Use mock issuer for high-rate failure injection; real Entra probes bounded by approved rate and service terms. No fabricated throughput/latency results. Report sample size, warm-up, run duration, concurrency, network path and confidence/variance. Stop if unexpected privilege, real customer data, service health degradation or budget threshold appears.

## 10 — Production readiness checklist

All boxes intentionally unchecked. Every gate needs actual evidence, named owner and independent approval where applicable; mandatory financial, security and legal failures block release. No exception can waive financial correctness or nonwaivable obligations.

- [ ] G-001 Master roadmap and prior ADRs linked; open Phase 04 backlog tracked.
- [ ] G-002 Tenant strategy and customer/workforce trust approved.
- [ ] G-003 Every identity has environment, purpose, owner and expiry/review.
- [ ] G-004 Application/client/object/tenant IDs verified against inventory.
- [ ] G-005 Joiner/mover/leaver and workload retirement rehearsed.
- [ ] G-006 App consent and delegated/application permission review complete.
- [ ] G-007 Exact issuer, audience, token lifetime and profile verified.
- [ ] G-008 Authorization code/PKCE and BFF session protection tested.
- [ ] G-009 Customer and workforce API token confusion tests pass.
- [ ] G-010 Current actor mapping and step-up requirement verified.
- [ ] G-011 Maker-checker and tenant transaction guards tested.
- [ ] G-012 Durable idempotency and ambiguous commit recovery tested.
- [ ] G-013 System/user-assigned identity lifecycle documented.
- [ ] G-014 Production credentials deterministic; no developer fallback.
- [ ] G-015 SDK/package versions locked and compiled/tested.
- [ ] G-016 MI attachment permissions and indirect privilege reviewed.
- [ ] G-017 AKS OIDC issuer and workload identity configuration tested.
- [ ] G-018 Pod service account trust, admission and registry separation tested.
- [ ] G-019 GitHub OIDC protected environment trust tested.
- [ ] G-020 Azure DevOps federated alternative scope tested if adopted.
- [ ] G-021 Untrusted runner isolation and artifact integrity verified.
- [ ] G-022 Deployment and privileged grant identities separated.
- [ ] G-023 Policy remediation identities narrowly scoped.
- [ ] G-024 Azure RBAC custom role actions and conditions reviewed.
- [ ] G-025 Inherited grants, deny assignments and indirect privilege reviewed.
- [ ] G-026 Cross-environment control-plane denial proven.
- [ ] G-027 Cross-environment data-plane denial proven.
- [ ] G-028 Private connectivity and TLS validation proven.
- [ ] G-029 Key Vault RBAC read/write separation proven.
- [ ] G-030 SQL Entra configuration and database grants validated.
- [ ] G-031 SQL direct DML/DDL denial and migration identity separation proven.
- [ ] G-032 Azure Managed Redis token renewal and permission tests pass.
- [ ] G-033 Service Bus sender/receiver scope and denial proven.
- [ ] G-034 ACR role mode, repository scope and digest pull verified.
- [ ] G-035 Storage evidence custody and denied delete proven.
- [ ] G-036 Monitor ingestion and APIM backend identity scoped and tested.
- [ ] G-037 Independent reconciliation identity cannot post ledger effects.
- [ ] G-038 PIM role activation, expiration and review tested.
- [ ] G-039 Conditional Access, MFA and emergency access tested.
- [ ] G-040 B2B sponsor, cross-tenant settings and access review approved.
- [ ] G-041 No unapproved standing broad privileges or orphaned identities.
- [ ] G-042 Token cache, latency and bounded throttling benchmarked.
- [ ] G-043 Identity telemetry, redaction and evidence receipts verified.
- [ ] G-044 Identity drift detection and reviewed reconciliation tested.
- [ ] G-045 Incident containment and actual target denial measured.
- [ ] G-046 DR identity readiness, writer fencing and reconciliation tested.
- [ ] G-047 Bicep and Terraform scope/state ownership distinct.
- [ ] G-048 Identity governance cost and licensing approved.
- [ ] G-049 Supplier, MAS and privacy applicability independently reviewed.
- [ ] G-050 All mandatory positive and negative tests have fresh evidence.
- [ ] G-051 Sandbox retirement, retention and residual costs reconciled.
- [ ] G-052 Independent business, architecture, security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-005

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

## 12 — Official references and further reading

V-REF means the limited described claim was checked against retrieved official search results during authoring; it does not mean complete page or version audit. Pointer means official starting point requiring subsequent validation. Regulatory applicability and licenses remain unapproved.

| ID | Official reference | Status / relevance |
|---|---|---|
| R01 | [Entra overview](https://learn.microsoft.com/en-us/entra/fundamentals/whatis) | Pointer |
| R02 | [Application and service principal objects](https://learn.microsoft.com/en-us/entra/identity-platform/app-objects-and-service-principals) | Pointer |
| R03 | [Permissions and consent](https://learn.microsoft.com/en-us/entra/identity-platform/permissions-consent-overview) | Pointer |
| R04 | [OAuth authorization code flow](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-auth-code-flow) | Pointer |
| R05 | [Client credentials flow](https://learn.microsoft.com/en-us/entra/identity-platform/v2-oauth2-client-creds-grant-flow) | Pointer |
| R06 | [Access tokens](https://learn.microsoft.com/en-us/entra/identity-platform/access-tokens) | Pointer |
| R07 | [Access token claims](https://learn.microsoft.com/en-us/entra/identity-platform/access-token-claims-reference) | Pointer |
| R08 | [ID tokens](https://learn.microsoft.com/en-us/entra/identity-platform/id-tokens) | Pointer |
| R09 | [OAuth security BCP RFC 9700](https://www.rfc-editor.org/rfc/rfc9700) | Pointer |
| R10 | [PKCE RFC 7636](https://www.rfc-editor.org/rfc/rfc7636) | Pointer |
| R11 | [OIDC Core](https://openid.net/specs/openid-connect-core-1_0.html) | Pointer |
| R12 | [External ID](https://learn.microsoft.com/en-us/entra/external-id/external-identities-overview) | Pointer |
| R13 | [Cross-tenant access](https://learn.microsoft.com/en-us/entra/external-id/cross-tenant-access-overview) | Pointer |
| R14 | [Managed identities overview](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview) | Pointer |
| R15 | [Azure VM IMDS](https://learn.microsoft.com/en-us/azure/virtual-machines/instance-metadata-service) | Pointer |
| R16 | [Workload identity federation](https://learn.microsoft.com/en-us/entra/workload-id/workload-identity-federation) | Pointer |
| R17 | [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview) | V-REF: projected token and exchange |
| R18 | [ACA managed identity](https://learn.microsoft.com/en-us/azure/container-apps/managed-identity) | Pointer |
| R19 | [App Service managed identity](https://learn.microsoft.com/en-us/azure/app-service/overview-managed-identity) | Pointer |
| R20 | [.NET credential chains](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains) | V-REF: credential chain selection |
| R21 | [.NET identity best practices](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/best-practices) | V-REF: deterministic production credential |
| R22 | [Azure RBAC overview](https://learn.microsoft.com/en-us/azure/role-based-access-control/overview) | Pointer |
| R23 | [Role definitions](https://learn.microsoft.com/en-us/azure/role-based-access-control/role-definitions) | Pointer |
| R24 | [Deny assignments](https://learn.microsoft.com/en-us/azure/role-based-access-control/deny-assignments) | V-REF: deny overrides grants |
| R25 | [Role assignment conditions](https://learn.microsoft.com/en-us/azure/role-based-access-control/conditions-overview) | Pointer |
| R26 | [Azure built-in roles](https://learn.microsoft.com/en-us/azure/role-based-access-control/built-in-roles) | Pointer |
| R27 | [Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/overview) | Pointer |
| R28 | [PIM](https://learn.microsoft.com/en-us/entra/id-governance/privileged-identity-management/pim-configure) | Pointer |
| R29 | [Conditional Access](https://learn.microsoft.com/en-us/entra/identity/conditional-access/overview) | Pointer |
| R30 | [Access reviews](https://learn.microsoft.com/en-us/entra/id-governance/access-reviews-overview) | Pointer |
| R31 | [Emergency access accounts](https://learn.microsoft.com/en-us/entra/identity/role-based-access-control/security-emergency-access) | V-REF: independent emergency access and active roles |
| R32 | [Key Vault RBAC](https://learn.microsoft.com/en-us/azure/key-vault/general/rbac-guide) | Pointer |
| R33 | [SQL Entra authentication](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-aad-overview) | V-REF: supported SQL platforms |
| R34 | [SQL Entra configuration](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-aad-configure) | V-REF: MI directory permissions |
| R35 | [SQL Entra client connectivity](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-microsoft-entra-connect-to-azure-sql) | V-REF: SQL client auth |
| R36 | [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication) | Pointer: exact driver API |
| R37 | [Azure Managed Redis Entra auth](https://learn.microsoft.com/en-us/azure/redis/entra-for-authentication) | V-REF: scope and token lifecycle |
| R38 | [Azure Managed Redis .NET quickstart](https://learn.microsoft.com/en-us/azure/redis/dotnet) | V-REF: passwordless refresh and user setup |
| R39 | [Service Bus Entra authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/authenticate-application) | Pointer |
| R40 | [ACR ABAC repository permissions](https://learn.microsoft.com/en-us/azure/container-registry/container-registry-rbac-abac-repository-permissions) | V-REF: role mode |
| R41 | [ACR managed identity](https://learn.microsoft.com/en-us/azure/container-registry/container-registry-authentication-managed-identity) | V-REF: pull/push roles |
| R42 | [Storage authorize with Entra](https://learn.microsoft.com/en-us/azure/storage/blobs/authorize-access-azure-active-directory) | Pointer |
| R43 | [Monitor Logs ingestion API](https://learn.microsoft.com/en-us/azure/azure-monitor/logs/logs-ingestion-api-overview) | Pointer |
| R44 | [APIM managed identity policy](https://learn.microsoft.com/en-us/azure/api-management/authentication-managed-identity-policy) | Pointer |
| R45 | [GitHub OIDC Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R46 | [Azure DevOps ARM service connection](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R47 | [Bicep overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R48 | [Bicep RBAC scenarios](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/scenarios-rbac) | Pointer |
| R49 | [Terraform AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R50 | [Terraform Azure backend](https://developer.hashicorp.com/terraform/language/backend/azurerm) | Pointer |
| R51 | [Azure Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/overview) | Pointer |
| R52 | [Entra sign-in logs](https://learn.microsoft.com/en-us/entra/identity/monitoring-health/concept-sign-ins) | Pointer |
| R53 | [Azure Activity Log](https://learn.microsoft.com/en-us/azure/azure-monitor/essentials/activity-log) | Pointer |
| R54 | [Microsoft Sentinel](https://learn.microsoft.com/en-us/azure/sentinel/overview) | Pointer |
| R55 | [Defender for Cloud](https://learn.microsoft.com/en-us/azure/defender-for-cloud/defender-for-cloud-introduction) | Pointer |
| R56 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R57 | [Microsoft.Identity.Web](https://learn.microsoft.com/en-us/entra/msidweb/overview) | Pointer |
| R58 | [ASP.NET Core integration testing](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests) | Pointer |
| R59 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R60 | [MAS Technology Risk Management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer: institution applicability |
| R61 | [PDPC obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer: privacy applicability |
| R62 | [Entra pricing](https://www.microsoft.com/en-us/security/business/microsoft-entra-pricing) | Pointer: no live quote |

### 12.1 Cross-guide handoff

Read [master roadmap](enterprise-engineering-master-roadmap.md), [Phase 04 integration](phase-04-security-engineering-integration-review.md), [security identity](security-identity-authentication-decision-guide.md), [security authorization](security-authorization-access-control-decision-guide.md), [security OAuth](security-oauth2-openid-connect-decision-guide.md), [security workload identity](security-secrets-workload-identity-decision-guide.md), [Guide 01](cloud-architecture-fundamentals-decision-guide.md), [Guide 02](cloud-landing-zones-governance-decision-guide.md), [Guide 03](cloud-infrastructure-as-code-decision-guide.md) and [Guide 04](cloud-networking-decision-guide.md). Relative links assume sibling Markdown files; actual repository path layout is not verified. Guide 05 completes foundation design only, not execution gates. Guides 06–10 use these identity boundaries for compute, containers and data; Guide 11 proves recovery; Guide 12 observes; Guide 13 measures cost/capacity; Guide 14 governs release; Guide 15 integrates the private banking environment.

### 12.2 Recommended next step — Guide 06: Compute Architecture

Proposed filename: `cloud-compute-architecture-decision-guide.md`. Roadmap evidence: compare hosting options for a payment API. Carry forward ADR-CLOUD-001–005; select compute based on measured workload requirements rather than platform preference.

> Create a comprehensive cloud-compute-architecture-decision-guide.md Markdown file as Guide 06 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and the enterprise-engineering-master-roadmap.md. Include compute fundamentals, physical CPUs, virtualization, hypervisors, vCPU, memory, NUMA, scheduling, VM families, disks and networking, Azure Virtual Machines, VM Scale Sets, Azure App Service, Azure Container Apps, Azure Functions, Azure Kubernetes Service, IaaS/PaaS/serverless trade-offs, container versus VM isolation, ACA revisions, workload profiles, jobs, scaling and KEDA, App Service plans, Functions hosting plans, AKS node pools, resource requests and limits, autoscaling, cold starts, readiness/liveness/startup probes, rolling/blue-green/canary delivery, availability zones, placement and failure domains, quotas, capacity headroom, CPU/memory profiling, .NET 10 GC and thread pool, connection pooling, downstream concurrency budgets, backpressure, graceful shutdown, workload identity, private networking, image security, patching, observability, resilience, operational ownership, compute cost and FinOps. Reuse Phase 04 banking capstone and ADR-CLOUD-001–005; compare payment API hosting on ACA, App Service, AKS and VM, and worker hosting on ACA jobs/AKS/Functions as appropriate. Include C# 14, ASP.NET Core, EF Core, SQL Server/SQL MI, Azure Managed Redis, Service Bus, Entra ID, Key Vault, APIM, ACR, OpenTelemetry, Bicep, independently owned Terraform labs, GitHub Actions and Azure DevOps. Provide Mermaid internals and deployment diagrams, decision matrices, practical labs, banking scenarios, CPU/memory/capacity/availability/cost calculations, benchmark methodology, security/operational trade-offs, anti-patterns, verification matrix, production readiness checklist, ADR-CLOUD-006, official references and recommended next step for Guide 07 — Container Engineering. Distinguish verified references, proposed design, illustrative calculations and unexecuted examples; no knowledge assessment.

### 12.3 Validation limitations

This is a standalone authored Markdown guide and laboratory workbook, not a complete executable infrastructure repository. Selected official search results were checked; other references are pointers. No Azure tenant, cloud deployment, token acquisition, runtime authentication/authorization tests, C# build, IaC compilation, Mermaid rendering, benchmarking, regulatory approval or independent acceptance was performed. Structural checks and arithmetic are separate from runtime evidence. All previous guides remain unchanged.
