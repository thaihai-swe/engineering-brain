# Guide 01 — Cloud Architecture Fundamentals Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.01 of 15**  
**Baseline:** 13 December 2026 | **ADR:** ADR-CLOUD-001 | **Status:** authored design, selected reference checks; execution pending.

## 01 — Core principles and mental models

### 1.1 Purpose and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) specifies selection of a deployment model using cost and risk evidence. Phase 05 culminates in a reproducible private cloud banking environment. Here “private” means a network-isolated workload on approved infrastructure; it does not necessarily mean single-organization-owned physical cloud. Reuse the [Phase 04 integration review](phase-04-security-engineering-integration-review.md), not a new application. The authoritative SQL ledger, transaction-local authorization, distinct maker and checker, tenant-scoped data, durable outbox, consumer idempotency, independent reconciliation, privacy receipts and independently reviewed evidence remain mandatory. D02–D16 from the integration review remain open wherever applicable.

| Status | Meaning |
|---|---|
| V-DOC | Observed in retrieved roadmap or Phase 04 review |
| V-REF | Limited technical claim supported by official reference retrieved during authoring |
| P | Proposed architecture, target, cost assumption or experiment |
| U | Unknown; evidence not available |
| E | Executed experiment with recorded result; none here |
| A | Accountable approval; none here |

Cloud is not merely renting a VM. It is an operating model for on-demand provisioning, pooled resources, network access, elasticity and measured consumption. NIST SP 800-145 defines these characteristics. A data center that cannot provision automatically or meter usage may be virtualized without being a cloud. A managed database reduces some operational duties but never transfers ownership of financial data or application correctness.

### 1.2 Think in six dimensions

| Dimension | Design question | Banking implication |
|---|---|---|
| Authority | Where can state legally change? | SQL transaction, not cache or gateway |
| Abstraction | What layer is managed? | Choose PaaS if compatibility and constraints permit |
| Failure | Which dependencies fail together? | Zone, region, DNS, identity, provider and operator |
| Control | Who can create, configure and delete resources? | Separate release identity and runtime identity |
| Economics | Which resource drives marginal cost? | Database log IO, compute, network and telemetry |
| Evidence | How is a decision proved? | Artifact digest, environment, result, reviewer |

Distinguish service, resource, instance and replica. A service is a capability contract; a resource is a configured cloud object; an instance is an allocated execution environment; a replica is a copy participating in availability or capacity. Replicas do not automatically imply independent failures. A resource group is a management scope, not a network or physical failure boundary.

### 1.3 On-premises to cloud

| Property | Traditional on-premises | Cloud |
|---|---|---|
| Procurement | Hardware purchase and installation | API-driven provisioning subject to capacity and quota |
| Capacity | Forecast peaks and reserve hardware | Scale with bounds; reserve baseline if economical |
| Operations | Own facilities, hardware and software | Provider/customer split varies by service |
| Network | Physical and virtual segmentation | Software-defined policies plus provider fabric |
| Cost | Capital plus ongoing operations | Metered operating expenses, commitments and shared charges |
| Recovery | Own secondary site and replication | Service-specific zone/region features, still test recovery |
| Governance | Physical access, ITSM and configuration | IAM, policy, IaC, audit and ITSM |
| Exit | Hardware and licensing constraints | Data egress, managed API dependencies, identity and contracts |

Cloud can improve time to provision, but a poorly governed subscription is easier to misconfigure at speed. Treat automation as an amplifier of policy, good or bad.

### 1.4 Service and deployment models

IaaS exposes machines, storage and networking. PaaS manages runtime or data infrastructure while exposing configuration and application interfaces. SaaS delivers an application capability, with customer configuration and data responsibilities. FaaS is an event-driven execution model generally grouped under PaaS; serverless describes operational abstraction and often demand-based scaling, not an absence of servers or a guarantee of scale-to-zero. Managed services may still require instance sizing, upgrades, backup policy and connectivity design.

Public cloud uses provider-operated shared infrastructure; private cloud is dedicated to one organization; hybrid combines distinct environments with integration; multi-cloud uses multiple cloud providers (not necessarily portable or resilient); sovereign cloud describes a combination of jurisdictional, operational and technical assurances that must be assessed against contracts, not a universally standardized service category. Residency is where data is stored/processed, sovereignty is which legal authority and access regimes apply. Neither is proved by choosing a region alone.

### 1.5 Shared responsibility

V-REF: Microsoft documents that responsibility changes by service model, while customer data and identity protection remain customer concerns [R02]. The following is a simplified allocation, not a contractual substitute.

| Layer | On-prem | IaaS | PaaS | SaaS |
|---|---|---|---|---|
| Physical facilities/host | Customer | Provider | Provider | Provider |
| Hypervisor | Customer | Provider | Provider | Provider |
| Guest OS | Customer | Customer | Generally provider | Provider |
| Runtime/middleware | Customer | Customer | Shared/config-dependent | Provider |
| Application code | Customer | Customer | Customer | Provider application; customer extensions/config |
| Network policies | Customer | Customer/shared fabric | Shared | Shared/service controls |
| Identity and entitlements | Customer | Shared infrastructure, customer decisions | Same | Same |
| Business data, retention and authorization | Customer | Customer | Customer | Customer governance/shared controls |

Example: an SQL managed platform may patch host and database engine, but the bank must validate least-privilege procedures, tenant filtering, recovery, encryption policies, retention and transaction invariants. A contractual provider SLA does not assure a successful transfer.

## 02 — Architecture and internal mechanisms

### 2.1 Physical infrastructure and virtualization

```mermaid
flowchart TB
  P[Power cooling physical access] --> R[Rack and top of rack switch]
  R --> H[Physical host CPU RAM NIC NVMe]
  H --> V[Type 1 hypervisor and virtual switches]
  V --> A[VM A guest OS]
  V --> B[VM B guest OS]
  A --> C[Container runtime]
  C --> D[Application containers]
  B --> S[Database process]
```

A type-1 hypervisor runs directly on host hardware; a type-2 hypervisor runs over a host OS. Hardware-assisted virtualization maps guest privileged operations and memory through CPU virtualization extensions and nested page tables. vCPU scheduling, NUMA locality, storage queue depth, network contention and noisy neighbors influence performance. Cloud providers do not promise a particular hypervisor implementation unless stated in their service documentation. Containers isolate processes using kernel primitives (namespaces, cgroups, security profiles), often within VMs; they share a kernel and do not inherently create a VM-grade trust boundary. A container image is a filesystem/configuration artifact, not a running container. A pod can contain multiple containers sharing network and selected volumes.

Software-defined infrastructure separates desired logical configuration from physical topology. Virtual networks, NICs, routes, disks, identity policies and load balancers are API-addressable resources. A provider orchestrator maps requests to placement, capacity, storage and network configuration. Oversubscription and burst limits mean virtual resource counts are not performance guarantees. Benchmark sustained rather than only burst capacity.

### 2.2 Management, control and data planes

```mermaid
sequenceDiagram
  participant CI as Federated deployment pipeline
  participant ARM as Azure Resource Manager
  participant RP as Resource provider
  participant P as Workload resource
  participant C as Customer
  CI->>ARM: Authenticated deployment request
  ARM->>ARM: Scope authorization and applicable policy
  ARM->>RP: Desired resource configuration
  RP->>P: Provision or reconcile infrastructure
  RP-->>ARM: Operation status
  ARM-->>CI: Resource state
  C->>P: Application data-plane request
  P-->>C: Business response
```

V-REF: ARM control-plane operations and service-specific data-plane operations are distinct [R03, R04]. The management plane includes governance, inventory and billing; control plane creates/configures resources; data plane performs operations on their contents. Some literature uses management and control plane synonymously. An ARM Contributor is not automatically authorized to read every data object, although configuration privileges may enable indirect access: restrict role assignment, key retrieval and deployment privileges too. Data-plane authorization, private network access and token audiences must be assessed independently. A management outage can leave existing workloads running, but scale-out, replacement or credential refresh might still depend on affected systems. Test this hypothesis rather than assuming independence.

### 2.3 Azure resource hierarchy and deployment mechanics

```mermaid
flowchart TD
  T[Microsoft Entra tenant] --> M[Root management group]
  M --> P[Platform management group]
  M --> L[Landing zone management group]
  P --> N[Connectivity subscription]
  L --> A[Production subscription]
  L --> B[Nonproduction subscription]
  A --> R[Payments resource group]
  R --> C[Container Apps environment and app]
  R --> D[Data resource references]
  B --> S[Sandbox resource group]
```

Tenant is identity boundary; management groups organize subscriptions and inherit governance; subscriptions are billing, quota and management scopes; resource groups collect lifecycle-related resources; resources expose service-specific properties. A subscription can contain resources across regions. A resource group location stores its management metadata; member resources can reside elsewhere. ARM resolves resource IDs and API versions, dispatches to registered resource providers such as Microsoft.App, Microsoft.Network and Microsoft.KeyVault. A successful deployment operation is not proof of application readiness. Policy evaluates applicable requests and/or existing state; deny does not remove already existing noncompliant resources. DeployIfNotExists remediation needs correct identity and permissions. Azure RBAC governs who may perform actions, Azure Policy governs permitted resource configurations; locks reduce accidental management changes but are not a complete security boundary.

Quota is a configured allocation limit; capacity is actual available inventory; SKU availability is whether a product configuration can be offered in a location; throttling is a rate limit. Four separate failure modes. A granted quota increase does not guarantee host inventory. Record service quotas, vCPU family quotas, IP space, subnet requirements, connections, messaging entity limits and per-tenant usage. Plan approval before a peak or regional failover.

### 2.4 Geography and isolation

```mermaid
flowchart TB
  G[Approved geography] --> R1[Primary region]
  G --> R2[Approved recovery region]
  R1 --> Z1[Zone 1]
  R1 --> Z2[Zone 2]
  R1 --> Z3[Zone 3]
  Z1 --> A[API replicas]
  Z2 --> B[API replicas]
  Z3 --> C[API replicas]
  R1 --> D[(Single financial write authority)]
  D -. asynchronous replication or backups .-> E[(Recovery copy)]
  R2 --> E
```

A region is a geographic deployment area; zones provide physical separation inside supported regions. Not all services, tiers or regions offer zone redundancy. A zonal resource is pinned to a zone; a zone-redundant resource distributes or replicates across zones as specified by that service. Fault domains group shared hardware failure; update domains group planned maintenance exposure for relevant Azure availability-set VM architectures, not synonyms for zones. Region pairs, where applicable, are not a promise that any arbitrary resource replicates or fails over automatically. Regional availability and capacity must be checked per SKU, feature, API version and subscription before purchase. For Singapore primary, Southeast Asia is a candidate; recovery region is intentionally unresolved until residency, transfer, contracts, dependency availability and RPO are assessed. Do not infer a required MAS location or automatic permission to transfer data abroad.

| Dependency | Independence question | Required evidence |
|---|---|---|
| Zone power/network | Are replicas and storage on different zones? | SKU documentation and placement configuration |
| Region | Is DNS, key custody and write fencing ready? | Recovery exercise and transaction reconciliation |
| Identity | Can tokens be acquired during dependency disruption? | Expiry and controlled identity failure test |
| Control plane | Can existing instances process without changes? | Nonproduction disruption exercise |
| Pipeline | Can compromised release affect all cells? | Independent approval and limited deployment scope |
| Provider | Are alternate operators and data exports viable? | Contract, exit drill and measured transfer time |

### 2.5 Stamps and cellular architecture

A deployment stamp is a repeatable infrastructure unit. A cell is a workload partition designed to contain failures; a stamp may host one cell or multiple cells. Route tenants to their assigned cell using a versioned directory, cache only safe routing information, and prevent routing from granting entitlements. Avoid shared writable financial state across cells. Multi-tenant cells need tenant quotas and blast-radius analysis. Cross-cell payments require explicitly designed settlement and reconciliation rather than pretending distributed writes are atomic. A global directory, shared gateway or common key vault can reintroduce common-mode failures. Use bounded blast radius for deployments, not just infrastructure topology.

```mermaid
flowchart LR
  G[Gateway and tenant routing] --> A[Cell A API]
  G --> B[Cell B API]
  A --> DA[(Cell A SQL authority)]
  B --> DB[(Cell B SQL authority)]
  A --> QA[Cell A outbox and queue]
  B --> QB[Cell B outbox and queue]
  QA --> RA[Cell A reconciliation]
  QB --> RB[Cell B reconciliation]
  M[Central governance evidence] -. read only monitoring .-> A
  M -. read only monitoring .-> B
```

### 2.6 Scale, elasticity and bottlenecks

Vertical scaling increases capacity per instance; horizontal scaling adds instances. Scalability is the ability to handle more demand, elasticity is dynamically adjusting provisioned capacity. Stateless compute scales more readily than transactional state. Adding API replicas without increasing SQL connection or log capacity can worsen latency. Use admission control, bounded concurrency, timeouts, jittered retries, queue backpressure and minimum warm capacity for critical endpoints. Scale in safely: drain requests, stop accepting new obligations and let durable leases expire or complete. Autoscalers operate with observation delay, provisioning delay, warm-up and cooldown; they are not instantaneous. HPA changes pod replica count, cluster autoscaler adjusts nodes; neither changes database capacity. Cold starts include placement, image fetch, runtime startup, dependency initialization and readiness.

### 2.7 Inherited banking architecture

```mermaid
flowchart LR
  U[Customer and operator] --> W[WAF and APIM]
  U --> I[Entra customer or workforce identity]
  subgraph CELL[Private banking cell]
    W --> API[ACA ASP.NET Core API and BFF]
    API --> DB[(SQL financial authority)]
    API --> CACHE[(Redis derived cache)]
    API --> KV[Key Vault]
    DB --> REL[Outbox relay]
    REL --> BUS[Service Bus]
    BUS --> WK[AKS workers or ACA jobs]
    WK --> DB
    REC[Independent reconciliation] --> DB
    WK --> KV
  end
  CI[Federated CI pipeline] --> REG[ACR signed image]
  REG --> API
  REG --> WK
  API --> O[OpenTelemetry]
  WK --> O
  O --> MON[Azure Monitor and Sentinel]
  POL[Azure Policy and Defender] -. governance .-> CELL
```

Proposed production-like split: ACA hosts stateless API/BFF; AKS is retained as a learning and independently scaled worker option only when Kubernetes controls are justified. A smaller deployment can use ACA jobs/workers instead. SQL Server 2022 compatibility 160 remains the inherited local baseline. Evaluate Azure SQL Managed Instance and SQL Server on Azure VM against actual features; Azure SQL Database is not an interchangeable instance. Redis is nonauthoritative, Service Bus transports durable obligations; only SQL commits ledger effects. Use Entra workforce identity for operators and approved customer identity (e.g., External ID) for customers; distinguish issuer, audience, subject, role and tenant mapping. Managed identity authorizes workloads, not human financial approvals. Private endpoints require correct DNS and explicit public access configuration, and do not replace authentication.

## 03 — Capability comparison matrices

### 3.1 Compute selection (P; qualitative, verify specific plans)

| Option | Best fit | Main customer burden | Scaling | Banking constraint |
|---|---|---|---|---|
| Azure VM / VM scale set | OS dependencies, legacy SQL, agents | Guest patching, hardening, backup, placement | VM size/count | Operational burden and license economics |
| App Service | Conventional web/API apps | Code, plan, slots and networking | Plan instances/autoscale | Plan-level capacity and supported private topology |
| Container Apps | Containerized API, event workers/jobs | Image, resources, revisions, networking | Replica rules; scale-to-zero where suitable | Warm capacity, quotas, ingress and environment support |
| AKS | Kubernetes-specific policy, orchestration and workloads | Node pools, cluster upgrades, policies, networking | HPA and node scaling | High platform complexity; isolate critical pools |
| Functions | Bounded event handlers and timers | Triggers, idempotency, plan limits | Plan-dependent event scaling | Never equate retries to exactly-once financial effects |
| SaaS | Commodity capabilities | Config, data governance and supplier risk | Provider-managed | Export, audit and access requirements |

V-REF: Microsoft compute comparison identifies different operational burdens and suitable workloads [R05, R06]. Dedicated plans may outperform consumption economics at sustained load. No universal winner.

### 3.2 Cross-provider capability map (conceptual, not feature equivalence)

| Capability | Azure | AWS | Google Cloud |
|---|---|---|---|
| Organization governance | Management groups, subscriptions, Policy | Organizations, accounts, SCPs | Organization, folders, projects, organization policy |
| Virtual machines | Virtual Machines, VMSS | EC2, Auto Scaling | Compute Engine, managed instance groups |
| Managed web/container | App Service, Container Apps | App Runner, ECS with Fargate | Cloud Run |
| Managed Kubernetes | AKS | EKS | GKE |
| Functions | Azure Functions | Lambda | Cloud Run functions |
| Managed relational | Azure SQL family | RDS, Aurora (engine dependent) | Cloud SQL, AlloyDB (engine dependent) |
| Managed Redis-compatible cache | Azure Managed Redis | ElastiCache | Memorystore |
| Messaging | Service Bus, Event Grid | SQS, SNS, EventBridge | Pub/Sub, Cloud Tasks |
| Object storage | Blob Storage | S3 | Cloud Storage |
| Network | VNet, Private Link | VPC, PrivateLink | VPC, Private Service Connect |
| Key custody | Key Vault, Managed HSM | KMS, CloudHSM, Secrets Manager | Cloud KMS, Cloud HSM, Secret Manager |
| Workload identity | Managed identity, federated identity | IAM roles, workload federation mechanisms | Service accounts, Workload Identity Federation |
| Monitoring | Azure Monitor | CloudWatch | Cloud Monitoring/Logging |
| Audit | Activity Log and resource logs | CloudTrail and service logs | Cloud Audit Logs |

These are architectural capability families, not migration mappings. E.g. broker ordering scope, duplicate detection, sessions, DLQ handling and acknowledgment semantics differ; translate contracts and test replay. GCP VPC scope differs from Azure VNet scope. SQL Server compatibility must be checked separately for each managed engine. Verify current service and region support before selection.

### 3.3 Data services and private connectivity

| Need | Candidate | Rejection condition | Evidence |
|---|---|---|---|
| SQL financial authority | SQL MI, SQL VM, possibly SQL DB after compatibility review | Missing features, unacceptable recovery or privilege model | Schema/procedure regression and restore |
| Derived cache | Azure Managed Redis | Cannot isolate tenants or bound fallback | TTL, outage and stampede tests |
| Durable messaging | Service Bus | Cannot meet ordering, retry, throughput or recovery needs | Outbox/inbox crash tests |
| Object storage | Blob Storage | Retention, integrity or residency unmet | Versioning, protected retention, restore test |
| File share | Azure Files | Protocol and latency incompatible | Workload benchmark |
| VM block storage | Managed disks | IO or snapshot consistency insufficient | Latency/IOPS and restore |
| Keys/secrets | Key Vault or Managed HSM as justified | Key custody and rotation not evidenced | Rotation and recovery test |
| Private service access | Private endpoint where supported | DNS/routing/identity unresolved | Allowed and denied path evidence |

V-REF: Azure Cache for Redis retirement is documented; new design should evaluate Azure Managed Redis and check migration compatibility [R07, R08]. A private endpoint is an IP/interface in a VNet for supported service access; service endpoints have different routing and security characteristics. Private DNS, egress filtering, service firewall and authorization remain necessary.

### 3.4 Deployment model scoring

Hard gates first: approved residency/transfer, provider contract, ledger compatibility, RPO/RTO feasibility, key custody, audit access, identity and exit path. Do not average away a failed mandatory gate. Example scores from 1 (weak) to 5 (strong) are hypothetical; weights sum to 100.

| Criterion | Weight | VM-centric | Managed PaaS | Hybrid | Multi-cloud |
|---|---:|---:|---:|---:|---:|
| Financial compatibility | 25 | 5 | 4 | 5 | 3 |
| Security and governance fit | 25 | 3 | 4 | 3 | 3 |
| Operational simplicity | 20 | 2 | 5 | 2 | 1 |
| Recovery feasibility | 15 | 3 | 4 | 3 | 3 |
| Cost predictability | 10 | 3 | 4 | 2 | 2 |
| Exit feasibility | 5 | 4 | 3 | 4 | 3 |
| Weighted score / 5 | 100 | 3.35 | 4.15 | 3.25 | 2.50 |

Formula: sum(weight × score)/100. Managed PaaS is the provisional winner, conditional on hard gates. If instance-only SQL features fail managed compatibility, substitute SQL VM for the data tier without abandoning PaaS for API. Re-score using measured cost and operational evidence; weight changes need accountable approval.

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Inventory business and regulatory constraints] --> B{Mandatory gates satisfied}
  B -- No --> C[Reject or resolve missing evidence]
  B -- Yes --> D{Requires guest OS control}
  D -- Yes --> E[Evaluate VM or hybrid]
  D -- No --> F{Needs Kubernetes specific capabilities}
  F -- Yes --> G[Evaluate AKS and operations cost]
  F -- No --> H{Bounded event triggered workload}
  H -- Yes --> I[Evaluate Functions or ACA jobs]
  H -- No --> J[Compare App Service and ACA]
  E --> K[Measure cost and failure behavior]
  G --> K
  I --> K
  J --> K
  K --> L[Record ADR and acceptance gates]
```

### 4.1 Deployment decision workflow

1. Inventory data classes, system dependencies, peak demand, existing licenses and operator skills. Establish critical business service and financial invariant tests.
2. Identify prohibitions and approvals, including cross-border telemetry, recovery copies, supplier subcontracts, remote support and retention.
3. Compare managed and self-managed alternatives at component granularity. Reject incompatible data platforms before compute optimization.
4. Select zone and region topology by service capabilities, not marketing geography. Identify common identity, DNS and control-plane dependencies.
5. Specify target architecture, exit strategy, estimated cost and measured experiment. Record assumptions separately from verified results.
6. Obtain independent security/risk and business approval before production deployment. If evidence changes, reopen ADR.

### 4.2 SQL platform selection

| Requirement | Decision |
|---|---|
| OS access, unsupported extensions or instance dependencies | Evaluate SQL VM, include patching, licensing and HA |
| Instance-level compatibility with managed operations | Evaluate SQL MI against actual feature matrix |
| Database-scoped workload with compatible features | Evaluate SQL DB; do not assume full instance semantics |
| Local testing | SQL Server 2022 container where licensed/supported; not HA representative |

Check SQL Agent jobs, cross-database transactions, CLR, linked servers, authentication, backup/restore, encryption and auditing individually. Reconcile committed journal counts and monetary totals on migration and recovery. Use shadow read comparison, explicit cutover fencing and rollback conditions; never permit two uncontrolled financial writers.

### 4.3 Migration patterns and exit

| Pattern | Use when | Risk / mitigation |
|---|---|---|
| Retain | Regulation, latency or compatibility blocks move | Track end-of-life and hybrid dependence |
| Retire | Capability unused | Confirm retention and deletion obligations |
| Rehost | Time constrained, guest compatibility needed | Do not carry weak network/identity controls forward |
| Replatform | Managed service fit with modest changes | Test feature differences and operational semantics |
| Refactor | Architecture limits scalability or resilience | Incremental strangler, financial parity and rollback |
| Repurchase | Commodity SaaS substitutes own app | Contract, data migration, export and exit testing |
| Relocate | Move existing virtualization platform | Check supported versions, licensing and network |

Vendor lock-in is a trade-off, not intrinsically bad. Use standard HTTP/OpenAPI, OAuth/OIDC, OpenTelemetry and portable OCI images where meaningful; keep business logic separated from cloud adapters. Do not build a least-common-denominator abstraction that obscures transactional and broker semantics. Exit plan specifies export format, key access, target storage and identity, egress charges, duration, vendor cooperation, retention and deletion attestation, reconciliation, approval and periodic drill.

### 4.4 CAF and Well-Architected Framework

Cloud Adoption Framework (CAF) addresses organizational adoption and landing zone foundations; Well-Architected Framework (WAF) evaluates workload design across reliability, security, cost optimization, operational excellence and performance efficiency. Do not confuse WAF framework with web application firewall. Landing zones establish subscription, connectivity, identity and governance boundaries. Workload teams remain accountable for service correctness and SLOs. Use WAF review outputs as inputs to backlog/ADR; a completed questionnaire is not proof of control effectiveness.

## 05 — Practical implementation examples

### 5.1 Proposed repository and version policy

```text
banking-platform/
  src/Banking.Api/                  # inherited ASP.NET Core boundary
  src/Banking.Application/          # payment commands and authorization
  src/Banking.Infrastructure/       # EF Core and service adapters
  src/Banking.OutboxRelay/
  src/Banking.Reconciliation/
  tests/Banking.IntegrationTests/   # SQL and Redis Testcontainers
  infra/bicep/                      # primary Azure IaC
  infra/terraform-lab/              # isolated alternative, never same resource ownership
  deploy/aks/                       # optional worker topology
  .github/workflows/
  pipelines/                       # alternative Azure DevOps
  evidence/                        # manifests, no customer data
  docs/adr/ADR-CLOUD-001.md
```

Use .NET 10 / C# 14 (`net10.0`), EF Core 10-compatible packages, SQL Server baseline 2022, Redis and Service Bus adapters. Pin tested SDK, NuGet lock files, image digests, Bicep CLI/provider versions and Terraform provider lock. No actual version lock has been generated. Do not copy prior guide implementation blocks into each guide; canonical repository resolves Phase 04 duplicate-block debt. The snippets below are independent illustrative fragments, not a complete runnable repository.

### 5.2 Local API health and capacity configuration

```xml
<Project Sdk="Microsoft.NET.Sdk.Web">
  <PropertyGroup>
    <TargetFramework>net10.0</TargetFramework>
    <LangVersion>14.0</LangVersion>
    <Nullable>enable</Nullable>
    <ImplicitUsings>enable</ImplicitUsings>
  </PropertyGroup>
</Project>
```

```csharp
using Microsoft.AspNetCore.Diagnostics.HealthChecks;
using Microsoft.AspNetCore.RateLimiting;
using System.Threading.RateLimiting;

var builder = WebApplication.CreateBuilder(args);
builder.Services.AddHealthChecks();
// Register authenticated identity, application authorization and an actual
// database readiness check in the inherited capstone before deployment.
builder.Services.AddRateLimiter(o =>
{
    o.RejectionStatusCode = StatusCodes.Status429TooManyRequests;
    o.AddConcurrencyLimiter("payments", p =>
    {
        p.PermitLimit = 32; // illustrative per replica, not a global tenant limit
        p.QueueLimit = 0;
        p.QueueProcessingOrder = QueueProcessingOrder.OldestFirst;
    });
});
var app = builder.Build();
app.UseRouting();
app.UseRateLimiter();
app.MapHealthChecks("/health/live", new HealthCheckOptions { Predicate = _ => false });
// This teaching endpoint intentionally cannot be mistaken for a real payment API.
app.MapPost("/lab/admission", () => Results.Ok(new { status = "synthetic" }))
    .RequireRateLimiting("payments");
app.Run();
```

Liveness should not restart every replica on transient database failure. Readiness should reflect ability to accept work and avoid leaking details; use cached bounded dependency checks where appropriate. The above fragment omits production identity, authorization, and readiness intentionally; do not expose it as a payment API. Health endpoints must be limited by routing and authentication policy appropriate to their consumers.

### 5.3 Azure SDK identity and connection lifetime

```csharp
// Illustrative registrations. Requires Azure.Identity and Azure.Messaging.ServiceBus.
// Use a dedicated user-assigned identity per workload in Azure.
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Core;

TokenCredential credential = new ManagedIdentityCredential(
    ManagedIdentityId.FromUserAssignedClientId(config["Identity:ClientId"]!));
services.AddSingleton(credential);
services.AddSingleton(_ => new ServiceBusClient(
    config["ServiceBus:Namespace"]!, credential));
```

Local development uses an explicitly selected developer credential in an isolated tenant. AKS workloads use workload identity federation and a workload-appropriate credential, not the ACA managed identity example. Service Bus clients are long-lived and disposed at shutdown. Sender and receiver permissions are scoped separately. SQL connectivity should use provider-supported Entra authentication with encrypted transport and certificate validation; verify driver support for the selected SQL platform. EF Core DbContext scoped per unit of work; do not share across threads. Retry entire transactional unit only with durable idempotency and ambiguous commit reconciliation. Redis connections should be reused, timeout-bounded and never used to authorize posting.

### 5.4 Transaction and deployment sequencing

```mermaid
sequenceDiagram
  participant U as Checker
  participant API as ACA API
  participant DB as SQL authority
  participant REL as Relay
  participant SB as Service Bus
  participant WK as Worker
  U->>API: Approve with idempotency key
  API->>DB: Validate tenant entitlement maker checker and post
  DB->>DB: Commit journal and outbox atomically
  DB-->>API: Committed outcome
  API-->>U: Durable reference
  REL->>DB: Read leased outbox
  REL->>SB: Publish stable event ID
  SB-->>REL: Acknowledgment
  REL->>DB: Record publication progress
  SB->>WK: Deliver event possibly repeated
  WK->>DB: Apply idempotent effect and inbox atomically
  WK-->>SB: Complete only after commit
```

Failures after publish but before relay acknowledgment cause duplicate publication. Broker duplicate detection is bounded by configuration and does not replace durable inbox deduplication. If commit outcome is unknown, query stable idempotency record and reconcile; do not blindly post again. Deployment rollback cannot undo financial facts; use authorized compensating transactions.

### 5.5 Bicep: bounded synthetic resource group deployment

```bicep
// main.bicep — illustrative resource-group scope; no database or app deployed.
param location string = resourceGroup().location
param identityName string
param tags object = {
  workload: 'banking-lab'
  environment: 'sandbox'
  dataClassification: 'synthetic'
}
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = {
  name: identityName
  location: location
  tags: tags
}
output principalId string = identity.properties.principalId
output clientId string = identity.properties.clientId
```

```bash
# Execute only after confirming sandbox subscription and identity permissions.
az account show --query '{subscription:id,tenant:tenantId}' -o json
az deployment group validate -g "$LAB_RG" -f main.bicep -p identityName=bank-lab-api-id
az deployment group what-if -g "$LAB_RG" -f main.bicep -p identityName=bank-lab-api-id
# Separate approval is required before az deployment group create.
```

The API version is an illustrative pinned choice, not live-schema validated. Do not assign broad Contributor to runtime identity. The deployment principal needs narrowly scoped management permissions; runtime identity needs only specific data actions. What-if can be incomplete for dynamic expressions or provider behavior; review actual deployment and drift too. Do not delete a shared group for cleanup.

### 5.6 Terraform alternative

```hcl
terraform {
  required_version = ">= 1.8, < 2.0"
  required_providers {
    azurerm = {
      source  = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
}
variable "subscription_id" { type = string }
variable "resource_group" { type = string }
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
data "azurerm_resource_group" "lab" {
  name = var.resource_group
}
resource "azurerm_user_assigned_identity" "lab" {
  name                = "bank-tf-lab-id"
  location            = data.azurerm_resource_group.lab.location
  resource_group_name = data.azurerm_resource_group.lab.name
  tags = { environment = "sandbox", dataClassification = "synthetic" }
}
```

Initialize in a dedicated sandbox state, commit the provider lock file, use federated credentials, encrypt and restrict remote state with locking. `terraform fmt -check`, `terraform validate`, `terraform plan -out=review.tfplan` are separate gates; plans may contain sensitive data. Apply only approved plan against its intended state. Bicep and Terraform must never independently manage the same object without an explicit ownership migration. State is an operational dependency, not an application ledger.

### 5.7 Kubernetes illustrative worker resource

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: reconciliation-worker
spec:
  replicas: 2
  selector:
    matchLabels:
      app: reconciliation-worker
  template:
    metadata:
      labels:
        app: reconciliation-worker
        azure.workload.identity/use: "true"
    spec:
      serviceAccountName: reconciliation
      securityContext:
        runAsNonRoot: true
        seccompProfile:
          type: RuntimeDefault
      containers:
        - name: worker
          image: registry.example.invalid/reconciliation@sha256:REPLACE_WITH_APPROVED_DIGEST
          securityContext:
            allowPrivilegeEscalation: false
            readOnlyRootFilesystem: true
            capabilities:
              drop: [ALL]
          resources:
            requests: {cpu: "250m", memory: "256Mi"}
            limits: {cpu: "1", memory: "512Mi"}
```

Not deployable until the placeholder digest, service account annotation, federated credential, registry access, environment, volumes, probes, network policies and topology constraints are provided. Requests influence scheduling; limits affect CPU throttling and memory termination. Two replicas may be placed on one node unless constrained. Workload identity and least-privilege SQL permissions are required; the reconciler must not post corrective transactions without separately authorized workflow.

### 5.8 Delivery pipeline and observability

```mermaid
flowchart LR
  PR[Reviewed change] --> V[Build test IaC validate]
  V --> S[Scan SBOM and provenance]
  S --> P[Plan or what if]
  P --> A[Independent environment approval]
  A --> D[Federated deploy pinned digest]
  D --> T[Smoke security and reconciliation]
  T --> E[Evidence manifest]
  T -. failure .-> R[Stop rollout and recover safely]
```

GitHub Actions: use environment-scoped approvals, short-lived OIDC federation, minimal `permissions` (`id-token: write` only for jobs requiring federation, `contents: read` as needed), immutable action pins, protected branches and artifact attestation. Azure DevOps alternative: workload identity federation service connection, environment approvals/checks and scoped pipeline permissions. Do not embed secrets in pipeline YAML or logs. Validate policy and artifact digest before promotion. Keep SQL schema migration backward compatible and separate from traffic switch. OpenTelemetry traces request, SQL and Service Bus spans; propagate W3C trace context but use independent durable payment ID for reconciliation. No token, account balance, secret or PII in telemetry labels. Audit evidence must not be sampled away; separate it from trace sampling. Correlation ID is not proof of authorization.

### 5.9 Read-only discovery commands

```bash
az provider show --namespace Microsoft.App --query registrationState -o tsv
az account list-locations --query '[].{name:name,display:displayName}' -o table
az vm list-usage --location southeastasia -o table
az vm list-skus --location southeastasia --resource-type virtualMachines --all -o json
```

These commands inspect subscription-specific metadata, not guarantee capacity. Review service-specific product availability, feature registration, resource provider API versions and contractual tier. No commands were executed here. Record UTC timestamp and subscription/environment alias in lab evidence; do not publish sensitive resource inventory.

### 5.10 Integrated laboratory workbook (P)

All labs use synthetic payments and an isolated subscription or local environment. Obtain owner authorization, budget, explicit resource scope and cleanup plan before deploying. Never use production customer data, keys, broker endpoints or real payment rails. All expected outcomes are hypotheses; actual result is **not executed** for every lab. Preserve evidence with commit SHA, image digest, environment alias, tool version, date, inputs, result and reviewer. Lab order deliberately advances from non-billable design to bounded deployment.

| Lab | Procedure and expected evidence | Acceptance / cleanup |
|---|---|---|
| L01 Service models | Inventory every capstone layer; map provider/bank ownership for VM, ACA and SQL MI. Interview platform owner about incident handoff. | No unassigned recovery or patch owner; save responsibility matrix. |
| L02 Physical abstraction | Run two local containers and inspect CPU/memory limits; compare with a test VM if available. Generate synthetic CPU load within agreed bounds. | Distinguish host from container quotas; record sustained throughput and contention; stop workloads. |
| L03 Plane separation | In sandbox, give one identity narrow resource read and another test data access. Execute permitted metadata read and denied business read; reverse roles. | Both negative cases denied; no keys or broad privileges; revoke lab roles. |
| L04 Region and SKU | Run read-only discovery in 5.9; check each candidate service feature and reliability guide. Record location, SKU, quota, backup region and DNS dependencies. | No unsupported SKU assumed; unresolved transfer approvals recorded. |
| L05 Decision score | Reproduce matrix 3.4; change operational weight and SQL compatibility assumption; apply hard gates before scores. | Record ranking sensitivity and rejected alternatives. |
| L06 IaC validation | Use Bicep fragment; validate and what-if in existing isolated resource group; peer review plan, then deploy only if approved. | Resource identity and tags match intent; remove only created identity after dependent roles removed. |
| L07 Terraform alternative | In separate state and resource group, fmt, init, validate, plan, review, apply if authorized; inspect drift after harmless tag change. | State locking and independent resource ownership; destroy reviewed lab resources only. |
| L08 Identity | Assign narrow sender role to relay; attempt send and receiver operation with same identity, plus wrong principal. | Send allowed, unauthorized receive denied; remove assignments, preserve sanitized evidence. |
| L09 Private connectivity | In approved sandbox, inspect resolution from allowed VNet and isolated client; test SQL TLS and forbidden external path. | Correct private DNS, public path blocked when intended, TLS validation on. |
| L10 Compute benchmark | Deploy same signed synthetic API digest on candidate ACA and App Service plans; prewarm; run equal load, then idle/scale test. | Compare p50/p95/p99, success rate, CPU, memory, cost and startup; destroy paid services. |
| L11 Quotas and scaling | Model 3-zone loss, then run bounded local or sandbox scale-up; compare requested/ready replicas and DB pool demand. | Cap concurrency under downstream budget; no uncontrolled quota exhaustion. |
| L12 SQL compatibility | Restore synthetic schema and run procedure/integration suite on candidate SQL platform; compare features and query plans. | No invariant difference; record unsupported features and restore reconciliation. |
| L13 Cache and broker | Stop test Redis, simulate cache miss; interrupt relay after send in isolated fixture, replay stable event ID. | SQL authority remains intact; no duplicate financial effect; bounded fallbacks. |
| L14 Kubernetes alternative | Apply completed worker manifest to isolated cluster after validating admission, identity and digest; drain one test node with approval. | Worker lease recovery and no duplicate effect; delete namespace or dedicated cluster. |
| L15 Cost and FinOps | Enter hypothetical meter quantities from 7.4 in approved calculator with current region, tier and agreement; compare with budget. | Export dated estimate; include labor and migration; no real prices inferred from examples. |
| L16 Recovery exercise | Restore synthetic database to isolated target, disable old writer in fixture, validate fencing and reconcile independent expected journal. | Record actual RTO, RPO and gaps; no dual writes; delete recovery data according to policy. |
| L17 Supplier exit | Export synthetic ledger and audit manifest, validate checksum, restore on alternate compatible SQL target and compare totals. | Record transfer duration, semantic parity, key access and deletion obligations. |
| L18 Capstone ADR | Combine results from L01–L17, select model and write residual-risk record. | Independent acceptance for design only; implementation approval stays separate. |

For each deployment lab follow: baseline inventory → estimate cost → inspect plan → approval → deploy → observe → inject approved bounded fault if needed → verify invariant → clean up → compare final inventory and delayed billing. A budget alert is not a hard spending cap. Abort if scope expands, customer data appears, unexpected cost spikes occur, or recovery boundary is uncertain.

## 06 — Enterprise scenarios

### 6.1 Banking cell: cardless synthetic account transfer

Scenario: customer initiates a synthetic transfer and a bank checker approves it after independent authentication. The API/BFF on ACA accepts a request only after verified issuer, audience and application authorization. Tenant and entitlement are derived from trusted identity mapping, not caller-provided headers. APIM rate limiting protects ingress but cannot grant account access. The SQL transaction validates distinct maker/checker, current state, sufficient funds, idempotency key and account ownership; posts balanced journal and outbox; commits all or none. Outbox relay publishes to Service Bus; worker processes stable event ID with inbox uniqueness. Redis serves nonauthoritative reads with tenant namespace and TTL; failures fall back only within admission budget. Independent reconciliation compares expected instruction and settlement simulator evidence with committed ledger. Use exact money representation, explicit currency, reversal rather than history edit.

| Invariant | Infrastructure consequence | Evidence |
|---|---|---|
| Tenant separation | No shared cache keys; scoped DB principal and row/object controls | Cross-tenant denial test |
| Distinct maker/checker | Workforce identity, step-up and authoritative transaction checks | Same actor approval denied |
| Balance conservation | Single authoritative SQL commit | Sum debits equals credits per currency |
| No duplicate effect | Durable idempotency and inbox; broker retries tolerated | Replay after ambiguous commit |
| No lost obligation | Atomic outbox, lease recovery | Crash after commit, before publish |
| Recoverable authoritative state | Restore, fencing and reconciliation | Measured RTO/RPO |
| Traceability | Separate protected audit from operational traces | Artifact-bound audit evidence |

### 6.2 Bank migration with legacy instance requirements

A bank has SQL Agent jobs, instance-level features and vendor software requiring a specific OS. Rehost the compatibility-sensitive database component to SQL VM if managed alternatives fail tests; replatform HTTP APIs independently. Use private hybrid connectivity and measure cross-site round trips. An API with four sequential 20 ms intersite calls spends at least 80 ms on network alone, before query processing or queuing. Avoid chatty transactions across a WAN. Define ownership during migration, capture change stream if supported, freeze/fence writer during final cutover, compare counts and signed monetary totals, and release writes only after independent sign-off. Rollback may be impossible after new authoritative writes; plan forward reconciliation rather than restoring stale state blindly.

### 6.3 Regional degradation during peak settlement

Assume one zone fails while payment traffic peaks and the control plane is slow. Maintain minimum warm replicas and preallocated downstream headroom. Shed noncritical dashboard/read traffic before write capacity is exhausted. Keep admission local and conservative; gateway and API enforce limits at different layers. Outbox backlog grows during broker outage; do not report asynchronous settlement as complete merely because API returned accepted. If regional write authority is uncertain, stop posting, fence old writer, prove target consistency and obtain explicit recovery approval. DNS switch alone is not fencing. A recovery copy with unknown replication lag is not authoritative.

### 6.4 Privacy and outsourcing scenario

A new cloud region is cheaper but stores logs or backups outside approved jurisdiction. First assess data flow, subcontractors, operational support access, legal transfer basis, retention and exit. Masking or encryption does not necessarily eliminate privacy obligations. Obtain legal/compliance determination and documented business acceptance before enabling geography-replicated storage. Create an approved data flow inventory including DNS logs, identity telemetry, crash dumps, snapshots, backups and SIEM exports. Use data minimization and per-sink deletion/hold evidence. Never treat provider certification as institution-specific compliance.

### 6.5 Regulatory governance in Singapore

V-REF: MAS operational resilience and third-party risk management pages distinguish applicable regulatory instruments for banks/merchant banks from other financial institutions [R09, R10]. For banks, review Notice 658 and Guidelines on Outsourcing (Banks); merchant banks review Notice 1121 and applicable guidance. Institution-specific applicability, scope, current instruments, classification, timelines and legal interpretation remain U. TRM, BCM, Cyber Hygiene, applicable notices and PDPA are additional review inputs, not a blanket cloud restriction or approval.

| Governance concern | Engineering evidence | Accountable function |
|---|---|---|
| Critical business service and recovery | Service dependency map, RTO/RPO exercises, reconciliation | Business continuity and service owner |
| Outsourcing classification and diligence | Supplier inventory, contract, subcontractors, access/inspection, audit rights | Third-party risk and legal |
| Technology risk | Architecture review, risk register, change records, security tests | Technology risk and CISO |
| Data protection and cross-border transfer | Processing inventory, location and support matrix, approved basis | Data protection/legal |
| Exit and concentration risk | Export/restore exercise, dependency concentration analysis | Procurement and architecture |
| Incident management | Detection, contact tree, escalation and regulatory decision workflow | SOC and compliance |

The first line owns controls and outcomes; second line independently challenges and oversees risk; third line provides independent audit assurance. A cloud architect cannot sign off regulatory applicability alone. Reference Phase 04 Guide 15 and carry forward its pending control evidence. Review actual current legal texts before contractual or production decisions.

## 07 — Performance, security and operations

### 7.1 Availability mathematics (illustrative assumptions, not provider SLAs)

SLA is a contractual commitment with defined measurement, exclusions and remedies; SLO is internal target; SLI is actual measured behavior. Use business-meaningful numerator and denominator: successfully completed authorized payment commands within latency target divided by eligible attempts. Separate correctly denied unauthorized requests from availability failures; monitor security rejection rates separately. A health endpoint being green is not proof that payments succeed.

For serial independent dependencies, availability product A = A1 × A2 × ... . For two independent redundant components with perfect failover, A = 1 − (1 − A1)(1 − A2). These assumptions frequently fail due to shared DNS, identity, data tier, control plane, deployment or network. Do not multiply contractual SLAs as a guaranteed end-to-end SLA. Where a component is optional (cache), do not blindly include it in a serial chain; measure degraded success and latency instead.

| Example | Calculation | Result |
|---|---|---|
| Gateway, API, SQL each 99.9% independent | 0.999^3 | 99.7002999% |
| Two independent 99.9% instances | 1 − 0.001^2 | 99.9999% |
| Common dependency 99.95% with above pair | 0.9995 × 0.999999 | 99.94990005% |
| Monthly 99.95% error budget | 30 × 24 × 60 × 0.0005 | 21.6 minutes |
| Monthly 99.99% error budget | 43,200 × 0.0001 | 4.32 minutes |
| Serial three 99.9% outage equivalent | 43,200 × (1 − 0.999^3) | 129.47 minutes |

For requests instead of time, 10 million eligible attempts at 99.95% allows 5,000 failures. A regional outage can burn this budget quickly when traffic peaks. Use rolling windows and segmented SLIs for critical journeys, not averaged component health. Report partial degradation and queued obligations separately from complete settlement.

### 7.2 Capacity and scaling model

Assumptions (P): peak ingress 600 requests/s; 20% write commands; one replica can sustain 120 requests/s at chosen CPU/latency bound based on a hypothetical future benchmark. Plan 70% of that envelope for headroom (84 requests/s). Equal placement in three zones is idealized and must be supported by chosen platform.

- Normal minimum replicas = ceil(600 / 84) = 8.
- With equal three-zone allocation, total 12 (4 per zone); after losing one zone, 8 × 84 = 672 requests/s. A 9-replica deployment leaves 6 × 84 = 504 requests/s and cannot meet target.
- 600 × 20% = 120 write commands/s. If each write generates 12 KiB of log traffic, baseline = 1,440 KiB/s = 1.40625 MiB/s. With 3× burst = 4.219 MiB/s. Include actual log flush latency, replication and transaction group commit; this is not a provisioned disk recommendation.
- Little's Law, L = λW: 600 requests/s × 0.15 s mean in-system latency = 90 mean concurrent requests. p95 is not a valid substitute for mean in this formula. Apply separate bounded admission, not simply a 90-request limit.
- At 12 replicas × 32 SQL connections per pool, theoretical 384 connections. If safe DB connection budget for API is 240, cap each replica at 20 with 12 replicas, or lower maximum replica count; reserve worker/admin pools separately. Pools multiply by connection string and identity; connection count is not identical to active query count.
- A 4 GiB node with 0.75 GiB system reserve and 0.5 GiB workload requests fits floor(3.25/0.5)=6 pods by memory; CPU, daemonsets, IPs and actual allocatable limits can reduce that number.

Autoscaling feedback loop: metric sample → desired replicas → quota/capacity decision → scheduling → image load → readiness → load balancing. If demand rises by 300 requests/s for 60 seconds while capacity stays fixed, potential excess = 18,000 requests. For synchronous payments shed excess quickly; for durable async jobs accept only within backlog/age budget. Bounded timeout and retry backoff prevent cascading retries. Scale on a combination of concurrency, CPU, request rate and queue age, depending on service capabilities.

### 7.3 Queue, cache and recovery sizing

Suppose workers can each process 25 messages/s, incoming rate is 120/s. Six workers provide 150/s nominal; with one failed worker capacity is 125/s, just 5/s spare. A 36,000-message backlog drains at 30/s in 1,200 seconds (20 min) with six healthy workers and unchanged ingress; five workers take 7,200 seconds (2 h). Formula backlog / (service rate − arrival rate), valid only when denominator positive and rates stable. Include poison messages, lock renewal, retries, per-key ordering and database write capacity. Monitor oldest message age, not only count.

Redis: 250,000 entries × 1.5 KiB payload = 366.21 MiB; hypothetical 1.6× memory overhead = 585.94 MiB; at target 65% utilization, capacity ≥ 901.44 MiB before replication, fragmentation variations and failover reserve. Measure actual used memory, TTL distribution, eviction, hit ratio and hot keys. With 480 read requests/s and 90% cache hit rate, 48/s hit DB; complete cache loss increases to 480/s (10×). Do not allow an unlimited fallback to erase write headroom.

Recovery RTO example: detect 5 min + authorize/fence 10 + provision/restore 25 + reconcile 15 + traffic switch 5 = 60 min if sequential. Some tasks overlap; use measured critical path. RPO is permissible data loss measured against committed state, not backup schedule alone. A 5-min replication lag at 120 writes/s can expose up to 36,000 instructions for reconciliation; not every instruction is lost, and replays must use durable IDs. Proposed RTO ≤ 60 min and RPO ≤ 5 min for exercise only; bank owner must approve actual critical-service objectives. A claim of zero data loss needs demonstrated durability/fencing and settlement evidence.

### 7.4 FinOps and total cost of ownership

All prices below are fictional SGD-equivalent planning inputs, NOT Azure quotes, FX conversions or current pricing. No provider calculator was run. Compare equal capacity, reliability, support and operational scope. Use dated regional calculator estimates and actual agreement rates before procurement. 730 hours/month is a planning convention; annualized figures use 12 such months. Exclude tax for simplicity.

| Monthly meter | Quantity × assumed unit price | SGD |
|---|---|---:|
| ACA API vCPU | 5,840 vCPU-h × 0.08 | 467.20 |
| ACA memory | 11,680 GiB-h × 0.012 | 140.16 |
| AKS worker nodes | 3 × 730 h × 0.25 | 547.50 |
| AKS cluster/control overhead | assumed fixed | 180.00 |
| SQL primary + recovery capacity | assumed bundled | 2,200.00 |
| Redis | assumed bundled | 240.00 |
| Service Bus | assumed bundled | 500.00 |
| APIM/WAF | assumed bundled | 900.00 |
| Private networking and DNS | assumed bundled | 220.00 |
| Internet/region egress | 1,000 GB × 0.09 | 90.00 |
| Telemetry ingestion | 300 GB × 3 | 900.00 |
| Backup/object storage | 2,000 GB-month × 0.04 | 80.00 |
| Support/shared platform allocation | assumed bundled | 400.00 |
| **Direct + shared monthly cloud bill** | sum | **6,864.86** |
| Operations labor | 0.6 FTE × 12,000 | 7,200.00 |
| **Recurring monthly TCO** | bill + labor | **14,064.86** |

Compute quantities are aggregate assumed consumption, not derived from the peak 12-replica capacity example; reconcile actual CPU/memory meter semantics, active/idle and minimum billing per service. No guarantee ACA supports this exact pricing model. Include SQL licensing, support tiers, snapshots, NAT, cross-region replication, reserved capacity, IPs, registry and log retention in real estimate; avoid double counting bundled meters. At 3 million successfully posted synthetic payments/month, bill per successful payment = 6,864.86/3,000,000 = SGD 0.0022883; full recurring TCO per payment = SGD 0.0046883. Count committed unique payments, not retries, requests or queue messages. Cost per successful payment rises if success rate falls even with unchanged spend.

Three-year alternatives (fictional, undiscounted):

| Model | One-time migration/CapEx | Monthly recurring | 36-month TCO |
|---|---:|---:|---:|
| Existing on-prem refresh | 150,000 | 12,000 | 582,000 |
| VM-centric cloud | 50,000 | 17,000 | 662,000 |
| Managed PaaS model | 80,000 | 14,064.86 | 586,334.96 |
| Hybrid | 60,000 | 19,000 | 744,000 |

On-prem and PaaS are near parity under these assumptions; do not claim universal savings. PaaS is SGD 4,334.96 more than on-prem over three years; qualitative agility and risk benefits need explicit evidence. Break-even recurring PaaS cost vs on-prem = (582,000 − 80,000)/36 = SGD 13,944.44/month. Add migration dual-run, decommissioning, exit, financing, depreciation, inflation, contract discounts and downtime risk in actual business case. CapEx is upfront asset investment; OpEx recurring consumption/operations; cloud commitments may create prepayment obligations and accounting treatment varies. Finance owns accounting determination.

A simple workload break-even: fixed hosting SGD 600/month vs demand plan SGD 100 fixed + SGD 0.00002 per request gives crossover (600−100)/0.00002 = 25 million requests/month, ignoring memory, idle, concurrency and downstream costs. Model realistic peak-to-average shape, not only total requests. Use commitments for stable baseline only after measurements; spot/preemptible capacity only for interruptible replay-safe work, not financial authority. Track commitment coverage and utilization separately.

FinOps lifecycle: allocate spend by service/owner/environment, detect anomaly, compare unit cost, optimize sizing/retention/idle resources, forecast and review value. Tags do not automatically allocate all shared costs; define allocation rule for gateway, networking, telemetry and platform staff. Set budgets and alerts, anomaly owner, reservation approval, and resource expiration policy. Do not reduce audit retention or recovery replicas solely for savings.

### 7.5 Security and operational control ownership

| Layer | Required control | Evidence |
|---|---|---|
| Ingress | WAF, APIM throttling, explicit auth and TLS | Negative request tests, policy review |
| API | Resource authorization, bounded admission, correct retries | Phase 04 regression results |
| SQL | Least-privilege posting, tenant controls, encrypted connection | Procedure tests, denied direct DML, restore |
| Redis | Tenant scope, no authoritative data, bounded fallback | Cache outage and isolation |
| Messaging | Scoped send/receive, stable ID, DLQ procedures | Replay and recovery |
| Keys | Per-workload identity, versioned encryption keys and rotation | Old ciphertext decrypts after rotation |
| Network | Private access where supported, DNS, egress allow policy | Allowed and denied route tests |
| Delivery | Signed digest, SBOM, independent deploy approval | Provenance and gate results |
| Monitoring | Redacted traces, independent audit and protected retention | Correlation and access tests |
| Recovery | Write fencing, restore and independent reconciliation | Recovery drill and financial totals |

For production, establish a service owner, platform owner, data owner, security owner and on-call escalation. Separate break-glass access with audit and expiry; ensure recovery remains possible if identity or secret services degrade. Security must fail closed for new unauthorized effects; degraded read-only or queued mode needs explicit business contract. Carry forward Phase 04 assurance backlog, including regional fencing and ambiguous settlement recovery. Defender for Cloud and Sentinel can support inventory/detection; their green status cannot prove financial authorization correctness.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mechanism | Replacement |
|---|---|---|
| Lift and shift everything | Old operational debt becomes metered cloud debt | Select model component by component |
| Kubernetes by default | Cluster operations dominate small workload | ACA/App Service first unless specific need |
| Serverless equals free | Idle baseline, downstream and telemetry cost ignored | Compare workload-shaped unit cost |
| Scale API without DB budget | Pool exhaustion, log saturation and retry storm | Bound global connection and work capacity |
| Multi-zone equals DR | Region-wide dependencies and data loss unresolved | Separate region recovery/fencing exercise |
| Multi-cloud equals HA | Shared application/identity and operator errors persist | Explicit independence and measured recovery |
| Resource group as security perimeter | Logical grouping is not a network boundary | Scope RBAC, policy, network and data controls |
| Private endpoint equals authorization | Network reachability mistaken for entitlement | Require service authentication and authorization |
| Managed service equals outsourced accountability | Missing customer-side config and recovery | Responsibility matrix and named owners |
| Gateway owns business authorization | Token validity mistaken for object entitlement | Enforce transaction-local authorization |
| Redis as ledger | Eviction or failover corrupts authoritative state | SQL financial authority; disposable cache |
| Broker exactly-once assumption | Retries cause duplicate effect | Durable inbox/outbox and idempotency |
| Active-active SQL without fencing | Conflicting balances and settlement ambiguity | Single writer authority per partition |
| Terraform and Bicep same ownership | Competing reconciliation and drift | One resource owner and explicit migration |
| Manual production configuration | Irreproducible drift and hidden privilege | Reviewed IaC, policy and emergency audit |
| Production data in labs | Privacy and operational risk | Synthetic fixture and scoped sandbox |
| SLA multiplication as contractual proof | Independence and exclusions ignored | Measure business SLI and common modes |
| Tagging as full cost allocation | Shared services and untaggable costs hidden | Explicit allocation model |
| Region choice as legal proof | Support, backups and logs may cross borders | Approved end-to-end processing inventory |
| Provider certificate as compliance | Institution-specific control gaps remain | Independent applicability and evidence review |

## 09 — Testing and validation

### 9.1 Test architecture

Use unit tests for domain invariants, real SQL Server/Redis Testcontainers for integration, isolated Azure sandbox for provider semantics, synthetic load for performance, approved fault exercises for recovery. Local containers do not reproduce managed-service HA, IAM or regional failover. Separate test data lifecycle and infrastructure lifecycle. Benchmark same image digest, database fixture and workload mix; repeat runs after warmup, record distributions and confidence/variance rather than a single best result. Capture p50/p95/p99 latency, throughput, errors, CPU, memory, SQL waits, pool saturation, queue age, cache hit ratio and cost meter quantities. Monitor load generator saturation too.

```csharp
// Illustrative xUnit invariant test; no external services needed for this assertion.
using Xunit;
public sealed class CapacityMathTests
{
    [Theory]
    [InlineData(600, 84, 8)]
    [InlineData(601, 84, 8)]
    [InlineData(673, 84, 9)]
    public void ReplicasCoverDemand(int peak, int safeCapacity, int expected)
    {
        var n = (int)Math.Ceiling((decimal)peak / safeCapacity);
        Assert.Equal(expected, n);
        Assert.True(n * safeCapacity >= peak);
    }
}
```

An integration fixture should create a SQL Testcontainer using a pinned licensed test image, apply canonical schema, seed two synthetic tenants and independent actors, then run actual authorization, concurrent approval and replay tests. Use `Testcontainers.MsSql`, `Testcontainers.Redis`, and `WebApplicationFactory` versions verified against the target SDK. Do not replace SQL transaction tests with EF Core InMemory. Cloud IAM and private endpoints need separate live sandbox tests; fake JWT handlers cannot prove issuer validation or federated identity. This file does not include a complete fixture or claim execution.

### 9.2 Verification catalog

| ID | Experiment | Pass condition | Owner / evidence |
|---|---|---|---|
| T01 | Compare service models | Every layer assigned to accountable owner | Architect / responsibility matrix |
| T02 | Resource hierarchy | No sandbox identity can deploy into production | Platform / denied operation |
| T03 | Control vs data plane | Narrow resource read cannot access business rows | IAM / audit |
| T04 | Quota inventory | Peak and recovery quotas documented | Platform / dated inventory |
| T05 | Region feature check | Exact tier/region/network capability approved | Architect / official links |
| T06 | SQL compatibility | Canonical schema/procedure tests pass | DBA / test report |
| T07 | TLS validation | Invalid certificate connection denied | Security / test log |
| T08 | Private DNS | Expected private resolution and forbidden route denied | Network / path tests |
| T09 | Workload identity | Wrong principal denied | IAM / resource audit |
| T10 | Customer identity | Wrong issuer/audience rejected | API / token validation results |
| T11 | Tenant isolation | No cross-tenant object or cache access | Security / test results |
| T12 | Maker-checker | Self-approval and unauthorized approval denied | Domain / journal evidence |
| T13 | Duplicate command | Same key produces one financial effect | DBA / journal count |
| T14 | Outbox fault | Committed obligation eventually published | Integration / event ledger |
| T15 | Inbox replay | Repeat delivery cannot repost | Worker / inbox and journal |
| T16 | Cache failure | Controlled fallback and no authorization change | API / load trace |
| T17 | Replica loss | Remaining capacity meets proposed SLO | Platform / load report |
| T18 | Cold start | Readiness delay measured, not assumed | Platform / time series |
| T19 | Pool saturation | Admission prevents cascading failure | DBA / connection metrics |
| T20 | Broker backlog | Oldest age and drain rate meet approved threshold | Integration / queue metrics |
| T21 | Key rotation | Old and new authorized ciphertext recoverable | Security / rotation evidence |
| T22 | Artifact integrity | Tampered/unsigned artifact rejected | DevSecOps / CI proof |
| T23 | IaC drift | Unexpected change detected and reviewed | Platform / plan output |
| T24 | Policy deny | Noncompliant resource rejected in sandbox | Governance / evaluation log |
| T25 | Telemetry privacy | No synthetic sensitive marker in forbidden sinks | SOC / redacted test report |
| T26 | Restore | RTO/RPO measured; journal totals reconcile | DBA / recovery report |
| T27 | Writer fencing | Old writer cannot post after handover | DBA / negative write test |
| T28 | Independent reconciliation | Missing/duplicate settlement detected | Finance / comparison report |
| T29 | Exit exercise | Data and key access recover on approved target | Risk / export restore evidence |
| T30 | Cost comparison | Meter quantities and workload parity documented | FinOps / dated model |
| T31 | Cleanup | No orphaned lab resources or credentials | Platform / inventory delta |
| T32 | ADR review | Hard gates and residual risks independently reviewed | Architecture board / signed decision |

All T01–T32 status: U, not executed. No performance target is represented as observed. Use this evidence manifest template for each test:

```yaml
id: T13
status: not-executed
source_commit: null
artifact_digest: null
environment_alias: synthetic-sandbox
started_at_utc: null
finished_at_utc: null
inputs_hash: null
expected: one committed financial effect for repeated idempotency key
actual: null
result_uri: null
reviewer: null
residual_risk: pending
```

### 9.3 Benchmark protocol and acceptance

Proposed workload: 80% reads, 20% writes; 600 peak requests/s; synthetic tenant skew with one hot tenant; consistent payment fixture and fixed message size. Execute warmup, stable steps at 150/300/600 requests/s, then controlled overload and recovery. Record load tool version and concurrency, request rate, actual offered/achieved load, timeout, rejection, duplicate count, p95/p99 and cost. Stop on any financial invariant failure, unauthorized data exposure or agreed resource/cost threshold. Compare ACA vs App Service using comparable capacity and HA; compare AKS only if cluster operations are included. Proposed p95 API latency ≤ 250 ms at peak, 99.95% successful eligible requests, zero unauthorized financial effects, zero duplicate postings. These are teaching SLOs, not contractual or approved bank targets. Verify performance across zone-loss and cache-loss scenarios; no fault exercise against production without separate authorization and blast-radius controls.

## 10 — Production readiness checklist

Every box starts unchecked. Documentation completion does not close a gate. Assign owner, evidence URI, scope, expiration and approver. Any financial integrity, security or legal mandatory failure blocks release; exceptions require documented authority and cannot waive nonwaivable legal requirements.

### Governance and decision

- [ ] G01 Business service owner and risk appetite identified.
- [ ] G02 Phase 04 unresolved risk/debt register linked; no implicit closure.
- [ ] G03 Deployment model mandatory gates passed.
- [ ] G04 Supplier due diligence, outsourcing applicability and contract reviewed.
- [ ] G05 Data classification, residency, transfers and support locations approved.
- [ ] G06 CAF landing zone ownership and separation agreed.
- [ ] G07 ADR-CLOUD-001 alternatives, evidence and review triggers signed.
- [ ] G08 Cost assumptions independently validated and budget approved.

### Platform and resilience

- [ ] G09 Subscription and resource group scopes isolated.
- [ ] G10 Provider registration, API versions, SKU and quotas verified.
- [ ] G11 Zone placement and failure assumptions validated per service.
- [ ] G12 Recovery geography approved, including backup/log destinations.
- [ ] G13 Private DNS, routing, egress and public access tested.
- [ ] G14 Runtime and deployment identities separate and least privileged.
- [ ] G15 Bicep/Terraform ownership, lock files and drift controls established.
- [ ] G16 Artifact digest, SBOM and release approval verified.
- [ ] G17 Minimum replicas and downstream concurrency budget proven.
- [ ] G18 Alert thresholds and on-call ownership assigned.
- [ ] G19 Restore and regional writer fencing exercised.
- [ ] G20 RTO/RPO and independent reconciliation measured.

### Workload and financial assurance

- [ ] G21 SQL compatibility, schema evolution and restore tests passed.
- [ ] G22 Tenant isolation and resource authorization tests passed.
- [ ] G23 Maker-checker and step-up integration passed.
- [ ] G24 Durable idempotency and ambiguous commit tests passed.
- [ ] G25 Outbox/inbox recovery and settlement reconciliation passed.
- [ ] G26 Redis outage and bounded fallback validated.
- [ ] G27 Key rotation and workload identity negative cases passed.
- [ ] G28 Audit integrity and privacy controls validated across sinks.
- [ ] G29 Load, degradation and zone-loss objectives verified.
- [ ] G30 Exit/export restore and deletion workflow exercised.
- [ ] G31 Lab cleanup, inventory reconciliation and actual spend checked.
- [ ] G32 Independent security/risk/business acceptance recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-001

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

## 12 — Official references and further reading

Reference ledger: V-REF denotes relevant official search result retrieved during authoring and limited claim checked; **Pointer** denotes official starting URL supplied for follow-up, not live verified here. No blanket page-by-page reference, version, SKU or legal audit was performed. References are not substitutes for current support contracts.

| ID | Official source | Status / use |
|---|---|---|
| R01 | [NIST SP 800-145 Cloud definition](https://csrc.nist.gov/pubs/sp/800/145/final) | Pointer; cloud characteristics |
| R02 | [Azure shared responsibility](https://learn.microsoft.com/azure/security/fundamentals/shared-responsibility) | V-REF; customer data/identity |
| R03 | [ARM control and data plane](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/control-plane-and-data-plane) | V-REF; operation distinction |
| R04 | [ARM overview](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/overview) | V-REF; metadata and management |
| R05 | [Azure compute decision tree](https://learn.microsoft.com/en-us/azure/architecture/guide/technology-choices/compute-decision-tree) | V-REF; compute alternatives |
| R06 | [Microservices compute choices](https://learn.microsoft.com/en-us/azure/architecture/microservices/design/compute-options) | V-REF; scaling/operations |
| R07 | [Azure Cache for Redis retirement](https://learn.microsoft.com/azure/azure-cache-for-redis/retirement-faq) | V-REF; migration baseline |
| R08 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/overview) | V-REF; managed cache candidate |
| R09 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience) | V-REF; regulatory entry points |
| R10 | [MAS third-party risk management](https://www.mas.gov.sg/regulation/third-party-risk-management) | V-REF; banks/merchant banks instruments |
| R11 | [Azure landing zones](https://learn.microsoft.com/azure/cloud-adoption-framework/ready/landing-zone) | V-REF; platform/workload foundation |
| R12 | [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) | V-REF; workload principles |
| R13 | [Azure availability zones](https://learn.microsoft.com/azure/reliability/availability-zones-overview) | V-REF; service-specific support |
| R14 | [Azure regions](https://learn.microsoft.com/en-us/azure/reliability/regions-list) | V-REF; region/zone inventory |
| R15 | [Azure SQL options](https://learn.microsoft.com/en-us/azure/azure-sql/azure-sql-iaas-vs-paas-what-is-overview) | V-REF; model choices |
| R16 | [SQL MI differences](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/transact-sql-tsql-differences-sql-server) | V-REF; compatibility |
| R17 | [AWS regions and zones](https://docs.aws.amazon.com/global-infrastructure/latest/regions/aws-regions-availability-zones.html) | V-REF; geography concepts |
| R18 | [Google Cloud locations](https://cloud.google.com/about/locations) | Pointer; region inventory |
| R19 | [Google Cloud architecture framework](https://cloud.google.com/architecture/framework) | Pointer; cross-provider design |
| R20 | [AWS Well-Architected](https://aws.amazon.com/architecture/well-architected/) | Pointer; cross-provider design |
| R21 | [C# 14](https://learn.microsoft.com/en-us/dotnet/csharp/whats-new/csharp-14/) | V-REF; .NET 10 language baseline |
| R22 | [Azure subscription guidance](https://learn.microsoft.com/en-us/azure/cloud-adoption-framework/ready/landing-zone/design-area/resource-org-subscriptions) | V-REF; scope and quota |
| R23 | [Azure service limits](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/azure-subscription-service-limits) | Pointer; exact quotas |
| R24 | [Azure Private Link](https://learn.microsoft.com/en-us/azure/private-link/private-link-overview) | Pointer; private connectivity |
| R25 | [Azure managed identities](https://learn.microsoft.com/en-us/entra/identity/managed-identities-azure-resources/overview) | Pointer; SDK/identity configuration |
| R26 | [Azure Service Bus](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-messaging-overview) | Pointer; broker semantics |
| R27 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer; IaC validation |
| R28 | [Terraform Azure provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer; version/schema |
| R29 | [Kubernetes documentation](https://kubernetes.io/docs/) | Pointer; scheduling and policies |
| R30 | [OpenTelemetry](https://opentelemetry.io/docs/) | Pointer; tracing and metrics |
| R31 | [Azure pricing calculator](https://azure.microsoft.com/pricing/calculator/) | Pointer; actual estimate required |
| R32 | [Azure SLA](https://azure.microsoft.com/support/legal/sla/) | Pointer; contract-specific availability |
| R33 | [FinOps Framework](https://www.finops.org/framework/) | Pointer; unit economics |
| R34 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer; integration tests |
| R35 | [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0) | Pointer; test host |
| R36 | [PDPC Singapore](https://www.pdpc.gov.sg/) | Pointer; privacy applicability |
| R37 | [GitHub Actions OIDC for Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer; federated delivery |
| R38 | [Azure DevOps Azure service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer; alternative delivery |
| R39 | [Azure Policy overview](https://learn.microsoft.com/en-us/azure/governance/policy/overview) | Pointer; governance |
| R40 | [Azure Architecture Center patterns](https://learn.microsoft.com/en-us/azure/architecture/patterns/) | Pointer; stamp/cell patterns |

### 12.1 Cross-guide handoff

| Dependency | Carry-forward contract |
|---|---|
| [Phase 04 integration review](phase-04-security-engineering-integration-review.md) | D02–D16 remain open as applicable; traceability and independent approvals |
| [Guide 14 security testing](security-testing-assurance-decision-guide.md) | Negative and concurrency tests; no undocumented green status |
| [Guide 15 security governance](security-governance-compliance-decision-guide.md) | Regulatory mapping, control evidence, risk acceptance |
| [Master roadmap](enterprise-engineering-master-roadmap.md) | 15 Phase 05 guides; reproducible private cloud banking environment |

Guide 01 delivers a provisional model selection and planning workbook. It does not create a new cloud environment, close Phase 04 debt or mark an operational control effective. The exact source path layout for the user's repository is unknown; relative links assume sibling Markdown files.

### 12.2 Recommended next step — Guide 02: Cloud Landing Zones & Governance

**Proposed filename:** `cloud-landing-zones-governance-decision-guide.md`. Roadmap evidence: design isolated dev/test/prod environments. Translate ADR-CLOUD-001 into a governed resource hierarchy, subscription vending, identity, connectivity, centralized logs, policy and cost ownership before deploying the banking cell.

Ready-to-use creation prompt:

> Create a comprehensive cloud-landing-zones-governance-decision-guide.md Markdown file as Guide 02 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and the enterprise-engineering-master-roadmap.md. Include Azure Cloud Adoption Framework, platform and application landing zones, management group hierarchy, subscriptions, resource groups, subscription vending, environment isolation, tenant strategy, Azure RBAC, PIM, workload identity, Azure Policy definitions, initiatives, assignments, exemptions and remediation, resource locks, naming and tagging, FinOps budgets, cost allocation, hub-spoke and Virtual WAN trade-offs, private DNS, private endpoints, centralized connectivity, logging, Defender for Cloud, Sentinel, security baselines, policy as code, Bicep and Terraform modules, GitHub Actions or Azure DevOps federated deployment, change approval, drift detection, disaster recovery governance, regional restrictions, MAS TRM and outsourcing considerations, risk registers, control-to-evidence traceability, enterprise banking scenarios, Mermaid diagrams, comparison matrices, decision trees, integrated implementation laboratories, cost and quota calculations, testing, production readiness checklist, ADR-CLOUD-002, official technical references and recommended next step for Guide 03 — Infrastructure as Code. Reuse ADR-CLOUD-001 and Phase 04 security capstone; demonstrate isolated dev/test/prod design with denied cross-environment access. Distinguish verified references, proposed design and actual executed evidence. No knowledge assessment.

### 12.3 Validation limitations

This is authored teaching and decision material. Structural checks (section order, paired code fences and sequential test/gate/lab identifiers) are performed separately after authoring. The container has no .NET SDK, Docker, Azure CLI, Terraform or Mermaid CLI in PATH at inspection. No compilation, IaC validation, policy evaluation, live region/SKU discovery, Mermaid rendering, cloud deployment, load/chaos test or legal applicability approval occurred. Numerical examples are hypothetical and checked arithmetically; no current provider price or actual performance is claimed. Code examples deliberately omit full application infrastructure, identity setup and secure production configuration; adapt and test in an authorized isolated environment. No original source document was modified. No knowledge assessment is included.
