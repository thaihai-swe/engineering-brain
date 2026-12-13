# Guide 11 — Enterprise Cloud & Container Security

**Phase 04 — Enterprise Security Engineering Handbook | ADR-SEC-011 | December 2026**

Baseline: C# 14, .NET 10, ASP.NET Core, EF Core 10, SQL Server 2022 compatibility 160, Redis, Azure Service Bus, Linux containers and Azure. Use disposable subscriptions, clusters, synthetic SGD data and explicitly authorized test identities. Examples are teaching implementations, not a certified banking platform. No production targets, real customer records or credentials are necessary. All runtime tests below are proposed, not executed.

Prerequisites: [Threat modeling](guide-01-architecture-and-threat-modeling.md), [Identity](guide-02-identity-and-authentication.md), [Authorization](guide-03-authorization-and-access-control.md), [OAuth/OIDC](guide-04-oauth2-and-openid-connect.md), [Web/API security](guide-05-api-and-web-application-security.md), [Cryptography](guide-06-cryptography-and-key-management.md), [Secrets](guide-07-secrets-and-workload-identity.md), [Database security](guide-08-database-and-data-security.md), [Zero Trust](guide-09-zero-trust-and-network-security.md), [Supply chain](guide-10-secure-software-supply-chain.md), [Distributed capstone](../../system-design/distributed-systems/decision-guides/enterprise-reference-architecture.md), [Regional recovery](../../system-design/distributed-systems/decision-guides/multi-region-and-disaster-recovery.md), [Backend capstone](../../system-design/decision-guides/enterprise-reference-architecture.md). The SQL/API baseline is taken from Guide 10; do not combine unrelated lab schemas.

## 01 — Core principles and mental models

### 1.1 Cloud security is a set of overlapping authorities

A cloud resource has a management plane (create, configure, delete, assign roles), a data plane (read secrets, execute SQL, send messages), a workload execution plane (processes, kernel, cluster), and a financial authority (who can commit a specific business effect). A principal may control one and not another. However, a principal able to change a workload or attach an identity can often indirectly obtain its data-plane privileges. Threat-model these transitive privileges, not merely the names of roles. A private endpoint restricts network reachability, not data authorization. A signed image establishes provenance under a specific signer, not benign behavior. A healthy Kubernetes deployment establishes neither payment correctness nor exclusive regional ownership.

| Model | Provider normally manages | Customer still owns |
|---|---|---|
| IaaS VM | Physical facilities, hypervisor, physical network | Guest OS, patching, runtime, app, identity, data, network policy |
| Managed AKS | Managed control plane and underlying cloud infrastructure | Cluster configuration, node lifecycle choices, workloads, identities, policies, data and upgrade validation |
| Azure Container Apps | Managed orchestration and infrastructure | Image, revision configuration, ingress, identity, dependency permissions, application and data |
| Azure App Service | Managed hosting platform | App/runtime selection, custom images where used, ingress, deployment credentials, app authorization and data |
| Azure SQL Database | Managed database infrastructure and engine lifecycle | Data model, permissions, identities, query safety, protection configuration and business recovery |

Service-specific contracts, tier, region and configuration affect the boundary. A managed platform reduces operational burden, not accountability. For Kubernetes, distinguish control plane, nodes, kubelet, CNI, CSI, admission, controllers and application containers. For container apps or App Service, do not assume host-level controls such as seccomp profiles or custom eBPF agents are customer-configurable.

### 1.2 Security invariants

| ID | Invariant | Evidence |
|---|---|---|
| I01 | Production creation and modification require governed identities and approved scope | Effective role graph and activity audit |
| I02 | Deployment consumes exact verified image digest and approved configuration | Release manifest and running image identity |
| I03 | Workloads run without unnecessary kernel privileges | Pod spec and actual process capability status |
| I04 | Workload isolation is proportional to risk | Node/cluster/cell placement, isolation tests |
| I05 | Service accounts and cloud identities are workload-specific | Federation subject and target grants |
| I06 | No static cloud credentials in images or source | Scans and deployment identity evidence |
| I07 | Private resources require both permitted network path and resource identity | Positive and negative connectivity tests |
| I08 | Tenant and object access is current and explicit | API and SQL tests |
| I09 | Distinct maker and checker, current scope and funds guard every financial posting | Authoritative transaction receipts |
| I10 | Revocation and regional fencing reject obsolete financial writers | Independent authority and negative commit tests |
| I11 | Every accepted instruction is recoverable or durably reviewed | Receipt/outbox/provider evidence |
| I12 | Admission and policy exceptions are scoped, approved and expiring | Policy revision and exception register |
| I13 | Runtime detection and audit evidence remain independently available | Protected export, alert delivery test |
| I14 | Recovery validates exact postings and expected history before reopening | Independent reconciliation |

### 1.3 Threat model and scope

Assets: source and artifacts, cluster administration, node kernel, workloads, workload tokens, secret stores, persistent volumes, customer data, payment ledger, backups and evidence. Actors: external unauthorized callers, compromised workload, malicious or mistaken operator, compromised CI/CD identity, vulnerable dependency and unavailable cloud control plane. Trust boundaries: internet/edge, cloud organization/subscription, cluster API/node, pod/service account, application/database, broker/provider, backup/recovery and independent audit. Treat same namespace, subnet, node and region as potentially correlated failures. No control can establish absolute isolation from a compromised shared kernel or privileged cloud administrator.

```mermaid
flowchart TD
    U[Customers and partners] --> E[WAF and private origin gateway]
    E --> A[Cell A payment API]
    E --> B[Cell B payment API]
    A --> SA[(Cell A authoritative SQL)]
    B --> SB[(Cell B authoritative SQL)]
    A --> Q[Scoped Service Bus]
    B --> Q
    Q --> W[Settlement workers]
    A -. derived .-> R[(Redis)]
    G[Landing zone policy and identity] -. governs .-> A
    G -. governs .-> B
    D[Trusted release and admission] -. governs .-> A
    D -. governs .-> B
    SA --> V[Independent reconciliation]
    SB --> V
    W --> V
```

Cells own disjoint financial consistency boundaries; the diagram does not imply multi-primary updates to the same account. Reconciliation is an independent comparison of expected instructions, exact posting legs and outstanding provider obligations, not merely sum of balances.

## 02 — Architecture and internal mechanisms

### 2.1 Azure landing zones and governance

Use a management-group hierarchy for policy inheritance and delegated administration, separate platform connectivity/management subscriptions, production and nonproduction workload subscriptions, and narrower resource groups. Management groups govern subscriptions; they are not network firewalls. A subscription provides administrative, quota and billing boundaries, not guaranteed physical isolation. Separate Entra tenants only when the identity-governance boundary warrants the operational burden. Keep emergency identities outside ordinary deployment trust and monitor their use. Define ownership for policy, exceptions, network, identity, security operations, runtime and data.

```mermaid
flowchart TD
    T[Entra tenant and root management group] --> P[Platform management group]
    T --> L[Landing zones management group]
    P --> C[Connectivity subscription]
    P --> M[Management and evidence subscription]
    L --> PR[Production management group]
    L --> NP[Nonproduction management group]
    PR --> A[Banking cell A subscription]
    PR --> B[Banking cell B subscription]
    NP --> X[Disposable test subscription]
    M --> S[Independent audit and incident operations]
```

Azure RBAC role assignments are principal + role definition + scope. Scope inheritance matters; inspect parent assignments, group memberships, custom roles, eligible activations and managed identity assignment permissions. Actions/NotActions describe management-plane grants; DataActions/NotDataActions describe supported data-plane permissions. NotActions subtract from a role definition, not a universal explicit deny against other roles. Azure deny assignments differ from RBAC exclusions. Avoid broad Owner or User Access Administrator privileges on automation. Role assignment administration and policy administration must be independently governed. Resource locks protect against some management-plane changes, not ordinary data-plane writes. Privileged Identity Management supports time-bound governed activation where available; it does not make activated privileges harmless.

Azure Policy evaluates resource configuration against definitions, initiatives and assignments. `audit` surfaces noncompliance; `deny` blocks evaluated create/update requests; `modify` or `deployIfNotExists` may require a managed identity and remediation tasks. Existing resources need assessment and remediation; a newly assigned deny policy does not retroactively remove every existing insecure resource. Check provider aliases and resource type support, policy mode, exclusions, exemptions, assignment scope, enforcement mode and evaluation delay. Azure Policy for Kubernetes applies a different enforcement path through the cluster extension/add-on and admission controls. Test both ARM and Kubernetes effective state. Never rely solely on a compliance percentage.

| Governance layer | Control | Example negative test |
|---|---|---|
| Management group | Inherited policy | Attempt approved disposable resource with public exposure; expect policy denial |
| Subscription | Resource provider/role boundary | Nonprod deployer cannot mutate prod |
| Resource group | Narrow deployment scope | Pipeline cannot change unrelated Key Vault |
| Resource | Data-plane role | Registry puller cannot push or assign permissions |
| Cluster | Kubernetes RBAC and admission | App identity cannot create privileged workloads |
| Resource transaction | SQL authorization | Reachable authenticated service cannot self-approve |

### 2.2 CSPM, CWPP and CNAPP

Cloud security posture management (CSPM) discovers assets and assesses configuration, exposure and compliance drift. Cloud workload protection platforms (CWPP) protect workloads through vulnerability assessment, runtime signals and other workload-specific mechanisms. Cloud-native application protection platforms (CNAPP) combine posture, workload, code and identity-related risk views. These categories overlap; verify purchased plan features and supported resource types. Microsoft Defender for Cloud offers posture recommendations and workload protection plans, including Defender for Containers. Its security graph and recommendations help prioritize exposure; they do not authorize a payment, replace independent evidence, or guarantee detection. Record actual plan, enabled sensors/extensions, coverage, agent health, alert latency, retention and regional support. A disabled sensor must be visible as a coverage gap, not counted as a healthy workload.

Risk prioritization: combine asset criticality, reachable attack surface, identity privilege, known exploitation, vulnerability applicability, compensating controls and recovery impact. CVSS describes severity rather than local exploitability. EPSS estimates likelihood of exploitation in a specified window, not probability that a particular bank will be compromised. A VEX assertion is evidence about specific product applicability, not a universal exception. Expiring exceptions require a named owner, scope, evidence, mitigation and review date. Guide 10 defines digest-bound release verification; rescan already running artifacts as new advisories emerge.

### 2.3 Docker and Linux container isolation internals

A container is a process group using the host kernel, not a hardware virtual machine. Namespaces constrain what a process can see; cgroups constrain and account for resources. Container image layers are normally read-only with a writable overlay unless disabled; writable volumes are separate trust boundaries. OCI runtime config combines namespaces, mounts, user, capabilities and security profiles. A container runtime and its socket are privileged infrastructure; access to a rootful Docker socket can effectively grant host administration. Never mount it into banking applications. Avoid privileged containers, host PID/IPC/network, uncontrolled hostPath, device access and broad capabilities. Dedicated nodes or clusters reduce some shared-host exposure but do not make an unsafe container safe.

| Kernel mechanism | Responsibility | Boundary/limitation |
|---|---|---|
| PID namespace | Process ID visibility | Host kernel still shared |
| Mount namespace | Mount view | Writable host mounts defeat isolation |
| Network namespace | Interfaces/routes/ports | Requires policy and controlled host access |
| IPC namespace | IPC resources | Does not prevent network IPC |
| UTS namespace | Hostname | Not an identity proof |
| User namespace | UID/GID mapping | Kernel and mapping configuration matter |
| cgroup v2 | CPU, memory, I/O, process limits | Not access control |
| Linux capabilities | Split root privileges | Some capabilities remain highly privileged |
| seccomp | Restrict system calls | Not pathname access policy |
| AppArmor | Profile-based mandatory access control | Node must support and load profiles |
| SELinux | Label/type-based mandatory access control | Correct labels/policy required |
| no_new_privs | Prevent privilege gain through exec | Not a substitute for dropping existing privileges |

```mermaid
flowchart TD
    P[Application process non-root] --> N[Namespaces and user mapping]
    P --> C[Capabilities and no new privileges]
    P --> S[seccomp syscall restrictions]
    P --> M[AppArmor or SELinux policy]
    P --> G[cgroups resource accounting and limits]
    N --> K[Shared Linux kernel]
    C --> K
    S --> K
    M --> K
    G --> K
    K --> H[Host and hardware]
```

Rootless Docker runs daemon and containers without host root, typically using user namespaces. A non-root process inside a rootful container is a different defense. A non-root process may still possess dangerous capabilities or access sensitive mounts. User namespaces can reduce host privilege mapping but must be supported by runtime, kernel and storage/network setup. Never claim a container escape is impossible. Patch host kernel and runtime, isolate high-risk workloads in separate trust domains, restrict admin and debug access, detect abnormal activity and rehearse replacement of compromised nodes. Consider sandboxed runtimes or VM-isolated workloads for adversarial multi-tenancy; evaluate performance, support and operational complexity.

### 2.4 Image and filesystem hardening

Use a pinned, approved runtime base digest, multi-stage build, minimal runtime dependencies, non-root numeric UID, read-only root filesystem, bounded writable temporary paths, no embedded build credentials, no compiler in runtime, and explicit container port. Minimal/chiseled/distroless images reduce installed components but still require patching. Verify globalization/time-zone and native library support for financial workloads; invariant globalization can change formatting/parsing behavior. Financial amounts are integer minor units or approved fixed-point decimal; never rely on culture-dependent signatures or floating point. Non-root port 8080 avoids binding privileged ports. Do not place persistent keys, logs or business receipts in ephemeral root or emptyDir. Read-only root filesystem is not a Pod Security Standards Restricted requirement: add a separate policy. tmpfs and emptyDir consume capacity and may contain sensitive data; set limits and avoid secret persistence. ASP.NET Data Protection needs a durable shared protected key ring for cookie/BFF deployments; a stateless bearer API is simpler. Never solve write errors with root or broad writable mounts.

### 2.5 Kubernetes security architecture

The API server authenticates requests, authorizes verbs/resources/subresources, then runs admission before persistence. Controllers reconcile desired state into Pods; scheduler selects nodes, kubelet and runtime create containers. Protect etcd and control-plane access (provider-managed portions in AKS), kubelet APIs, node credentials, controller identities and admission webhooks. Restrict anonymous access, unmanaged admin kubeconfigs, privileged service accounts and control-plane network exposure. Kubernetes RBAC is additive and generally lacks explicit deny rules; permissions can be inherited through groups and bindings. Roles are namespaced; ClusterRoles can be bound within a namespace using RoleBinding or cluster-wide using ClusterRoleBinding. Review aggregate roles and privileges such as `bind`, `escalate`, `impersonate`, token creation, pod creation, exec, port-forward and ephemeral containers. A user able to create a pod using a privileged service account may indirectly exercise that identity; constrain serviceAccountName through admission. Access to Secrets or ability to mount them is sensitive. Namespace boundaries alone do not isolate shared nodes or protect against cluster-admin.

```mermaid
sequenceDiagram
    participant U as Approved deployer
    participant A as API server
    participant R as Authn and RBAC
    participant P as Admission controls
    participant D as Desired state
    participant K as Kubelet/runtime
    U->>A: Submit digest-bound workload
    A->>R: Verify principal and verb
    R-->>A: Authorized or denied
    A->>P: Validate security and provenance policy
    P-->>A: Admit or reject
    A->>D: Persist authorized object
    D-->>K: Reconciled pod assignment
    K->>K: Pull image and enforce runtime context
```

Pod Security Standards (PSS) define Privileged, Baseline and Restricted profiles. Pod Security Admission (PSA) supports `enforce`, `audit`, `warn` namespace labels and version selection. Restricted requires non-root, prevents privilege escalation, restricts volume types, requires an approved seccomp profile and dropping ALL capabilities (only NET_BIND_SERVICE may be added under the standard). Confirm exact version and OS-specific requirements; test Windows separately. PSA evaluates Pods and warns/audits workload templates, but enforcement rejection of controller-created pods may leave a Deployment object accepted and replicas unavailable. Check actual pod creation and rollout status. PSA does not verify image signatures, resources, read-only roots or application permissions. Policies added later do not evict all existing pods; independently inventory and remediate. Pin the version appropriate to the tested cluster rather than silently changing policy during upgrades.

Admission controllers: built-in PSA for standard privilege restrictions, ValidatingAdmissionPolicy/CEL for supported declarative checks, OPA Gatekeeper for constraint templates and inventory-based policy, Kyverno for Kubernetes-native policy and image verification. Mutating webhooks alter submitted objects; validate final object after mutation, account for sidecar and init containers, and inspect actual running pod specs. Enforce exact allowed registry and digest, trusted signer/source/build provenance, limits, dedicated service account, and deny unsafe mounts. Webhook outage policy is a tradeoff: fail closed for critical deploys, engineer availability and narrow exemptions for recovery rather than setting blanket fail-open. Existing workloads do not necessarily stop when admission is unavailable. Exceptions require expiration, owner, scope, reason, compensating controls and audit.

### 2.6 Identity, Secrets, networking and mesh

A Kubernetes service account is a cluster workload identity, not automatically an Azure managed identity. AKS Workload ID uses projected service account OIDC assertions and federation configured for the exact issuer, subject and audience. Use a dedicated service account per capability; bind to a narrow cloud identity and resource-level grants. Prevent unauthorized service account assignment and token request. Disable default automatic Kubernetes API token mount where unnecessary; workload identity webhook may inject a distinct projected federation token. Test exact admitted spec and token audience. Do not expose projected tokens through logs, debug endpoints or sidecars. Kubernetes Secrets are base64 encoded, not inherently encrypted by encoding; verify actual encryption at rest and access policy. Prefer direct Key Vault access or approved CSI where needed; see Guide 07 for secret renewal and connection-pool rotation.

NetworkPolicy requires supporting CNI and is additive. Isolate ingress and egress, permit only approved source/destination/port combinations; verify DNS and cloud dependencies. Node-level paths, hostNetwork and NAT require separate review. Cilium uses eBPF for supported network enforcement and Hubble for observability; eBPF programs and agents are privileged infrastructure, not a general application sandbox. Istio service mTLS authenticates peers; AuthorizationPolicy constrains peer principals and operations, but application JWT and SQL authorization remain independent. Do not trust caller-supplied identity headers. Keep certificate rotation, trust bundle rotation and mesh control plane health observable. Guide 09 contains explicit default-deny flows and workload mTLS examples. Sidecar injection must not silently relax security context or increase privileges; validate actual pod after mutation.

### 2.7 Azure runtime selection and secure configuration

AKS: choose private API endpoint for production where justified; govern DNS and admin path, disable local accounts where supported and required, use Entra authentication and appropriate Azure RBAC/Kubernetes RBAC model. Separate system and user pools, taints/tolerations and affinity for workload placement; do not consider labels or taints a hard security boundary if untrusted users can create workloads. Isolate high-risk workloads in separate clusters/subscriptions. Enforce node OS and Kubernetes upgrades, maintain approved images, validate surge capacity, protect kubelet and node identities, limit node public IPs, secure persistent disks, and monitor admission and audit. Private cluster protects API reachability, not permission to create pods or runtime egress. AKS Automatic and Standard have different defaults and configurable features; inspect actual settings rather than assuming a profile.

Azure Container Apps (ACA): use a suitable environment network topology, private environment endpoint where supported, restricted ingress, managed identities for ACR pull and dependency access, explicit revision traffic controls, authentication at the app boundary, resource limits and protected logs. Distinguish internal app ingress from private endpoint access to the environment. Platform authentication and environment peer encryption are distinct from current financial resource authorization. Control identities available to job/init/main phases where feature support permits. Starting a job or editing a revision may indirectly enable use of its credentials; restrict these operations. Avoid secrets in revision templates or command args. Test revision-specific routes and old revision retirement. Health probes do not establish financial authority.

Azure App Service: disable FTP/basic publishing auth where supported, use HTTPS-only and approved TLS policy, deployment identity separate from runtime identity, managed identity for dependencies, private endpoints for inbound and VNet integration for outbound (not interchangeable), secure SCM/Kudu access independently, restrict slots and slot-specific settings. Disable remote debugging in production. Review platform authentication, custom container image digest support and actual resolved content; do not assume a mutable image tag produces immutable deployments. Use health checks and controlled slot swaps; prewarm may contact dependencies and must not run unsafe migration or settlement work. Separate deployment slots from financial write ownership and validate compatibility of shared state.

Azure Container Registry: disable admin user, restrict public access where private connectivity is ready, scope pull/push identities and verify actual role model. Classic RBAC uses AcrPull/AcrPush; registries configured for repository ABAC use appropriate repository roles and conditions (check current docs; do not assume AKS attach-acr supports that model). Separate builder from runtime puller. Verify exact manifest/platform digest, signature and attestation; retention must preserve approved rollback artifacts and signatures. Replication improves availability but is not independent backup or proof of content trust. Never use mutable tags as approval identity. Control delete and retention privileges independently; verify cold pulls from recovery region.

### 2.8 Runtime detection and incident boundaries

Falco observes runtime events and applies rules to detect suspicious behavior; its kernel/eBPF instrumentation requires trusted node privileges and compatible driver configuration. Defender for Containers provides supported runtime detection and vulnerability assessment. Neither guarantees prevention or complete event coverage. Distinguish detection from enforcement; do not automatically kill financial workers without accounting for unknown external effects. Use rules for unexpected shells, unexpected writes, privilege changes, anomalous network destinations and policy changes, scoped to workload identity, image digest and expected behavior. Protect telemetry from workload alteration, bound label cardinality, record sensor drops and alert health. Capture evidence under authorized incident procedure, isolate suspect workload or node, fence financial writes, revoke relevant identities and terminate target sessions where necessary, rebuild from trusted artifacts, reconcile obligations before reopening. Do not attempt container escapes or run malicious payloads in these labs.

```mermaid
flowchart LR
    E[Runtime event] --> D[Detection engine]
    D --> A[Alert with workload and digest]
    A --> T[Security triage]
    T --> F[Contain and fence authority]
    F --> I[Independent evidence capture]
    I --> R[Trusted replacement]
    R --> C[Financial reconciliation]
    C --> O[Controlled reopening]
```

### 2.9 Regional banking cells and disaster recovery

Design cells with independent quotas, node pools or clusters, identities, private networks, registry access and data ownership. Shared management, DNS, identity or telemetry services may remain correlated failure domains. Maintain pre-provisioned recovery capacity and independently tested identity/key access. A healthy cluster, traffic manager failover or successful container deployment is not evidence that an old SQL writer is fenced. Enforce current financial epoch and independently verify exclusive authority (Guide 17 distributed). In-flight requests may have committed despite connection loss; recover original receipt and provider reference, keep uncertain settlement obligations, do not generate a new instruction or restore an old database over committed history. Reconcile external expected manifest, exact signed postings, balances, inbox/outbox and provider records. Recovery requires verified security configuration, not merely restored availability.

## 03 — Capability comparison matrices

| Decision | Prefer | Alternative | Trade-off |
|---|---|---|---|
| Simple managed HTTP/API | App Service or ACA | AKS | Less host control, lower platform operations |
| Complex platform with custom CNI/admission | AKS | VM platform | More control and operational responsibility |
| Untrusted tenant execution | Separate VM/sandbox/cluster | Shared pod kernel | Higher isolation cost; validate boundary |
| Cloud governance | Azure Policy + RBAC | Manual review | Enforce supported settings; review effective state |
| Standard pod privilege baseline | PSA Restricted | Baseline with approved exception | Restricted may block legacy workloads |
| Custom workload restrictions | CEL/Gatekeeper/Kyverno | CI-only checks | Admission adds enforcement and availability dependency |
| Signed image verification | Trusted admission verifier | Digest-only check | Digest identifies bytes but does not prove provenance |
| Secretless identity | Managed identity/federation | Vault leases | Target support and trust configuration |
| Workload isolation | NetworkPolicy + service identity | Flat network | Requires dependency graph and CNI testing |
| Runtime detection | Defender/Falco | Logs alone | Coverage and resource overhead must be measured |
| Data boundary | SQL procedure-only authority | Broad ORM writes | Narrow privileges, current authorization at commit |
| Recovery | Rebuild, fence, reconcile | Restart only | More effort but verifies history and trust |

| Control | Stops or limits | Does not establish |
|---|---|---|
| cgroups | Resource pressure | Authorization |
| seccomp | Disallowed syscalls | Full isolation |
| AppArmor/SELinux | Restricted resource access | Financial correctness |
| Non-root | Some privileged operations | Host safety on its own |
| Private API | Public control-plane reachability | RBAC correctness |
| Read-only root | Persistent image filesystem writes | Protection of writable volumes |
| Kubernetes RBAC | API operations | SQL permissions |
| WAF | Selected HTTP threats | Maker-checker |
| Runtime sensor | Observable suspicious events | Complete prevention |
| IaC plan | Intended changes | Actual runtime state |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
    A[Workload risk and operational requirements] --> B{Need custom cluster controls?}
    B -- No --> C{Managed web or container platform?}
    C -- Web hosting --> D[App Service]
    C -- Revision and job orchestration --> E[Container Apps]
    B -- Yes --> F{Adversarial isolation required?}
    F -- Yes --> G[Separate cluster or VM isolated runtime]
    F -- No --> H[Private AKS with restricted workloads]
    D --> I[Explicit identity and private data plane]
    E --> I
    G --> I
    H --> I
    I --> J[Verified release and financial authority]
```

Selection sequence: classify data and workload trust, choose managed hosting with the least necessary control surface, choose isolation boundaries, define allowed service graph, provision distinct identities, enforce admission and release controls, measure runtime overhead and recoverability. Reject any design whose required control cannot be enforced or independently tested. Use a formal exception when a platform cannot support an invariant; choose another platform if a hard financial or data-isolation gate fails. Establish threat-to-control-to-test traceability before production. For privileged infrastructure agents, use separate namespace and approved minimal capabilities rather than weakening the application namespace.

## 05 — Practical implementation examples and integrated laboratories

### Lab A — Isolated environment and source baseline

Use a disposable Linux Docker host, dedicated cluster or test AKS subscription, test Entra registrations, SQL Server 2022 and Redis test instance. Install reviewed patched .NET 10 SDK, SqlClient, JWT bearer, EF Core, Azure.Identity, Azure.Messaging.ServiceBus, StackExchange.Redis and Azure Redis token extension packages at approved exact versions. Use Guide 10 lock files, source mapping, SBOM and digest verification. Create `CloudSecurityLab/Api`, `Tests`, `infra`, `policy`, `evidence`. Provision approved HTTPS certificates and private test DNS, synthetic maker/checker actors and API scopes per Guides 04–05. Do not store credentials in Dockerfile, manifests or build args. All placeholders must be replaced with approved test values. Record SDK, cluster, node OS, runtime, CNI, policy-engine and detector versions. No cloud resources are deployed by this document.

```bash
dotnet new sln -n CloudSecurityLab
dotnet new web -n Api -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Api Tests
# Add reviewed exact package versions and commit lock files per Guide 10.
dotnet restore --locked-mode
dotnet build -c Release --no-restore
dotnet test -c Release --no-build --no-restore
```

The SQL/API code in Lab B is reused from Guide 10 and renamed `CloudSecurityFinancialLab`; the core remains an internal transfer, not a complete external settlement system. It requires actual identity setup and SQL permissions. The hardened container probe in Lab C is a separate anonymous local diagnostic fixture with no financial data; never expose it as a production banking API.

### Lab B — Financial application baseline (reused, not a new ledger)

The following blocks are adapted from Guide 10 Lab B, renamed `CloudSecurityFinancialLab`. They establish the application whose releases must be protected. The test identity setup, scope and client allowlists are described in Guide 04 and Guide 05. Configure actual test Entra application IDs and database principals; grant only mapped procedures. The core is an internal transfer lab, not external settlement. Production step-up proof and risk decisions remain separate integration requirements. Cloud deployment and admission controls cannot bypass this financial authorization.

#### B.1 SQL financial authority

Reused SQL core from Guide 04, including mapped wrappers and restricted role. It deliberately serializes membership changes with financial effects. Mapping is immutable in fixture; production mapping changes must share the authoritative serialization boundary. A compromised runtime with procedure access can impersonate a mapped subject, so independently verified transaction proof and workload isolation remain necessary for that threat. Do not grant runtime direct table access. Apply both blocks before assigning role. Replace fixture directory/object IDs with dedicated test registration/user values, retaining internal actor IDs.

```sql
CREATE DATABASE CloudSecurityFinancialLab;
GO
ALTER DATABASE CloudSecurityFinancialLab SET COMPATIBILITY_LEVEL = 160;
GO
USE CloudSecurityFinancialLab;
GO
CREATE TABLE dbo.Member(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 CanMake bit NOT NULL, CanCheck bit NOT NULL, Active bit NOT NULL,
 ApprovalLimitMinor bigint NOT NULL DEFAULT 0 CHECK(ApprovalLimitMinor>=0),
 EntitlementRevision bigint NOT NULL DEFAULT 1,
 PRIMARY KEY(TenantId,ActorId));
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 OwnerId uniqueidentifier NOT NULL,
 PRIMARY KEY(TenantId,AccountId),
 FOREIGN KEY(TenantId,OwnerId) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.Payment(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 MakerId uniqueidentifier NOT NULL, CheckerId uniqueidentifier NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 150000),
 State varchar(12) NOT NULL DEFAULT 'Pending',
 Version rowversion NOT NULL,
 PRIMARY KEY(TenantId,PaymentId),
 FOREIGN KEY(TenantId,MakerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,CheckerId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId),
 CHECK(SourceId<>DestinationId),
 CHECK((State='Pending' AND CheckerId IS NULL) OR
       (State='Posted' AND CheckerId IS NOT NULL AND CheckerId<>MakerId)));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.SecurityAudit(
 AuditId bigint IDENTITY PRIMARY KEY, TenantId int NOT NULL,
 PaymentId uniqueidentifier NOT NULL, ActorId uniqueidentifier NOT NULL,
 Action varchar(20) NOT NULL, PolicyVersion bigint NULL, EntitlementRevision bigint NULL, OccurredUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME());
CREATE TABLE dbo.Outbox(
 TenantId int NOT NULL, PaymentId uniqueidentifier NOT NULL,
 EventType varchar(50) NOT NULL, CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL, PRIMARY KEY(TenantId,PaymentId,EventType));
-- Replace the first two UUIDs with test users' approved internal IDs.
INSERT dbo.Member(TenantId,ActorId,CanMake,CanCheck,Active) VALUES
 (1,'11111111-1111-1111-1111-111111111111',1,1,1),
 (1,'22222222-2222-2222-2222-222222222222',0,1,1),
 (2,'33333333-3333-3333-3333-333333333333',1,1,1);
INSERT dbo.Account VALUES
 (1,1,100000,'11111111-1111-1111-1111-111111111111'),
 (1,2,50000,'22222222-2222-2222-2222-222222222222'),
 (2,1,90000,'33333333-3333-3333-3333-333333333333');
CREATE TABLE dbo.CheckerScope(
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL, SourceId int NOT NULL,
 PRIMARY KEY(TenantId,ActorId,SourceId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.PolicyGate(Id int PRIMARY KEY CHECK(Id=1),
 Version bigint NOT NULL, Frozen bit NOT NULL);
INSERT dbo.PolicyGate VALUES(1,1,0);
UPDATE dbo.Member SET ApprovalLimitMinor=50000 WHERE TenantId=1;
INSERT dbo.CheckerScope VALUES
 (1,'22222222-2222-2222-2222-222222222222',1),
 (1,'11111111-1111-1111-1111-111111111111',1);
GO
CREATE OR ALTER PROCEDURE dbo.CreatePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
 IF @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 150000
    OR @SourceId IS NULL OR @DestinationId IS NULL OR @SourceId=@DestinationId
    THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanMake=1)
    THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@ActorId)
    THROW 51002,'Not authorized',1;
  IF EXISTS(SELECT 1 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId
    AND MakerId=@ActorId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request identity conflict',1;
   COMMIT; RETURN;
  END;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@DestinationId)
    THROW 51001,'Invalid instruction',1;
  INSERT dbo.Payment(TenantId,PaymentId,MakerId,SourceId,DestinationId,AmountMinor)
    VALUES(@TenantId,@PaymentId,@ActorId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action)
    VALUES(@TenantId,@PaymentId,@ActorId,'Created');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApprovePayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier,
 @ExpectedVersion binary(8),@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Caller transaction not supported',1;
 DECLARE @maker uniqueidentifier,@checker uniqueidentifier,@state varchar(12),
  @version binary(8),@limit bigint,@policy bigint,@revision bigint,@frozen bit,@src int,@dst int,@amount bigint,@lo int,@hi int,@dummy bigint;
 BEGIN TRY
  BEGIN TRAN;
  SELECT @policy=Version,@frozen=Frozen FROM dbo.PolicyGate WITH(HOLDLOCK) WHERE Id=1;
  IF @policy IS NULL OR @frozen=1 THROW 51002,'Not authorized',1;
  SELECT @limit=ApprovalLimitMinor,@revision=EntitlementRevision FROM dbo.Member WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND Active=1 AND CanCheck=1;
  IF @limit IS NULL THROW 51002,'Not authorized',1;
  SELECT @maker=MakerId,@checker=CheckerId,@state=State,@version=Version,
    @src=SourceId,@dst=DestinationId,@amount=AmountMinor
  FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK)
  WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  IF @maker IS NULL THROW 51004,'Not found',1;
  IF @maker=@ActorId OR @amount>@limit THROW 51002,'Not authorized',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.CheckerScope WITH(HOLDLOCK)
    WHERE TenantId=@TenantId AND ActorId=@ActorId AND SourceId=@src)
    THROW 51002,'Not authorized',1;
  -- Check role and distinct actor BEFORE returning replay outcome.
  IF @state='Posted' AND @checker=@ActorId BEGIN COMMIT; RETURN; END;
  IF @state<>'Pending' OR @ExpectedVersion IS NULL OR @version<>@ExpectedVersion
    THROW 51003,'State conflict',1;
  SET @lo=IIF(@src<@dst,@src,@dst); SET @hi=IIF(@src<@dst,@dst,@src);
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@lo;
  SELECT @dummy=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
    WHERE TenantId=@TenantId AND AccountId=@hi;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@amount
    WHERE TenantId=@TenantId AND AccountId=@src AND OwnerId=@maker AND BalanceMinor>=@amount;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  IF @InjectFailure=1 THROW 51006,'Lab rollback test',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@amount
    WHERE TenantId=@TenantId AND AccountId=@dst;
  IF @@ROWCOUNT<>1 THROW 51005,'Cannot post instruction',1;
  INSERT dbo.Posting VALUES(@TenantId,@PaymentId,@src,-@amount),(@TenantId,@PaymentId,@dst,@amount);
  UPDATE dbo.Payment SET State='Posted',CheckerId=@ActorId
    WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
  INSERT dbo.SecurityAudit(TenantId,PaymentId,ActorId,Action,PolicyVersion,EntitlementRevision)
    VALUES(@TenantId,@PaymentId,@ActorId,'Approved',@policy,@revision);
  INSERT dbo.Outbox(TenantId,PaymentId,EventType) VALUES(@TenantId,@PaymentId,'PaymentPosted');
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadPayment
 @TenantId int,@ActorId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 SELECT p.PaymentId,p.MakerId,p.SourceId,p.DestinationId,p.AmountMinor,p.State,p.Version
 FROM dbo.Payment p JOIN dbo.Member m ON m.TenantId=p.TenantId AND m.ActorId=@ActorId
 WHERE p.TenantId=@TenantId AND p.PaymentId=@PaymentId AND m.Active=1
 AND ((m.CanMake=1 AND p.MakerId=@ActorId) OR (m.CanCheck=1 AND EXISTS(SELECT 1 FROM dbo.CheckerScope c WHERE c.TenantId=p.TenantId AND c.ActorId=@ActorId AND c.SourceId=p.SourceId)));
END;
GO
CREATE ROLE payment_api;



-- Production: remove the failure switch from the deployed procedure signature.
-- Provision a separate least-privilege login/user using approved identity tooling.
-- ALTER ROLE payment_api ADD MEMBER [approved_api_user];
```

```sql
USE CloudSecurityFinancialLab;
GO
CREATE TABLE dbo.ExternalIdentity(
 DirectoryId uniqueidentifier NOT NULL, ObjectId uniqueidentifier NOT NULL,
 TenantId int NOT NULL, ActorId uniqueidentifier NOT NULL,
 PRIMARY KEY(DirectoryId,ObjectId,TenantId),
 UNIQUE(TenantId,ActorId),
 FOREIGN KEY(TenantId,ActorId) REFERENCES dbo.Member(TenantId,ActorId));
GO
-- DBA only: replace placeholders with actual test directory/OIDs and keep internal actor IDs unchanged.
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<maker-oid>',1,'11111111-1111-1111-1111-111111111111');
-- INSERT dbo.ExternalIdentity VALUES('<directory>','<checker-oid>',1,'22222222-2222-2222-2222-222222222222');
CREATE OR ALTER PROCEDURE dbo.CreateMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.CreatePayment @TenantId,@actor,@PaymentId,@SourceId,@DestinationId,@AmountMinor;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ApproveMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier,@ExpectedVersion binary(8)
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ApprovePayment @TenantId,@actor,@PaymentId,@ExpectedVersion;
END;
GO
CREATE OR ALTER PROCEDURE dbo.ReadMapped
 @TenantId int,@DirectoryId uniqueidentifier,@ObjectId uniqueidentifier,@PaymentId uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @actor uniqueidentifier;
 SELECT @actor=ActorId FROM dbo.ExternalIdentity WHERE DirectoryId=@DirectoryId AND ObjectId=@ObjectId AND TenantId=@TenantId;
 IF @actor IS NULL THROW 51002,'Not authorized',1;
 EXEC dbo.ReadPayment @TenantId,@actor,@PaymentId;
END;
GO
GRANT EXECUTE ON dbo.CreateMapped TO payment_api;
GRANT EXECUTE ON dbo.ApproveMapped TO payment_api;
GRANT EXECUTE ON dbo.ReadMapped TO payment_api;
GO
-- DBA: separate authorization transaction for revocation, same member row locked by approval.
CREATE OR ALTER PROCEDURE dbo.RevokeMember @TenantId int,@ActorId uniqueidentifier AS
BEGIN
 SET XACT_ABORT ON; SET NOCOUNT ON;
 UPDATE dbo.Member SET Active=0,EntitlementRevision=EntitlementRevision+1
 WHERE TenantId=@TenantId AND ActorId=@ActorId;
END;
GO
```

#### B.2 Hardened ASP.NET Core bearer API

Adapted Guide 04 API with strict JSON contract, small body cap, no-store, safe error mapping, security response headers and bounded concurrency. Use HTTPS endpoint directly; if deployed behind proxy configure forwarded headers only for known proxies before authentication and scheme handling. The code below is a single Program.cs for the bearer API, not the BFF or upload host. .NET 10 System.Text.Json rejects duplicate properties using AllowDuplicateProperties=false; verify this with real HTTP integration tests. Body cap covers this JSON API only, not upload extension. Configure ingress header limits, connection limits and timeouts independently. No HTTP body logging. Do not enable developer exception page. Existing handler maps unknown SQL outcomes conservatively.

```csharp
using System.Data;
using System.Text.Json.Serialization;
using System.Security.Claims;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.AspNetCore.Authorization;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.IdentityModel.Tokens;

var b = WebApplication.CreateBuilder(args);
b.WebHost.ConfigureKestrel(o => {
    o.Limits.MaxRequestBodySize = 16 * 1024;
    o.Limits.MaxRequestHeadersTotalSize = 16 * 1024;
    o.Limits.RequestHeadersTimeout = TimeSpan.FromSeconds(10);
});
b.Services.ConfigureHttpJsonOptions(o => {
    var j = o.SerializerOptions;
    j.PropertyNameCaseInsensitive = false;
    j.UnmappedMemberHandling = JsonUnmappedMemberHandling.Disallow;
    j.AllowDuplicateProperties = false;
    j.NumberHandling = JsonNumberHandling.Strict;
    j.MaxDepth = 8;
});
string Required(string k) => b.Configuration[k] ?? throw new InvalidOperationException(k);
var directory = Guid.Parse(Required("Auth:Directory"));
var issuer = $"https://login.microsoftonline.com/{directory:D}/v2.0";
var audience = Guid.Parse(Required("Auth:Audience")).ToString("D");
var interactive = b.Configuration.GetSection("Auth:InteractiveClients").Get<string[]>()
    ?.Select(Guid.Parse).ToHashSet() ?? throw new InvalidOperationException("InteractiveClients");
if (interactive.Count == 0) throw new InvalidOperationException("No approved client");
var worker = Guid.Parse(Required("Auth:WorkerClient"));
if (interactive.Contains(worker)) throw new InvalidOperationException("Separate workload required");
var cs = Required("ConnectionStrings:Bank");
b.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o =>
{
    o.Authority = issuer;
    o.Audience = audience;
    o.MapInboundClaims = false;
    o.RequireHttpsMetadata = true;
    o.SaveToken = false;
    o.IncludeErrorDetails = false;
    o.TokenValidationParameters = new TokenValidationParameters
    {
        ValidateIssuer = true, ValidIssuer = issuer,
        ValidateAudience = true, ValidAudience = audience,
        IgnoreTrailingSlashWhenValidatingAudience = false,
        ValidateLifetime = true, RequireExpirationTime = true,
        ValidateIssuerSigningKey = true, RequireSignedTokens = true,
        ClockSkew = TimeSpan.FromSeconds(30),
        ValidAlgorithms = [SecurityAlgorithms.RsaSha256]
    };
});
static bool ClaimGuid(ClaimsPrincipal p, string type, Guid expected) =>
    Guid.TryParse(p.FindFirst(type)?.Value, out var value) && value == expected;
static bool HasScope(ClaimsPrincipal p, string required) =>
    p.FindAll("scp").SelectMany(x => x.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries))
       .Contains(required, StringComparer.Ordinal);
b.Services.AddAuthorization(o =>
{
    foreach (var scope in new[] { "Payments.Read", "Payments.Create", "Payments.Approve" })
        o.AddPolicy(scope, p => p.RequireAuthenticatedUser().RequireAssertion(c =>
            ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
            Guid.TryParse(c.User.FindFirst("oid")?.Value,out _) &&
            Guid.TryParse(c.User.FindFirst("azp")?.Value,out var client) && interactive.Contains(client) &&
            c.User.FindFirst("idtyp")?.Value != "app" && HasScope(c.User,scope)));
    o.AddPolicy("Settlement.Read",p => p.RequireAuthenticatedUser().RequireAssertion(c =>
        ClaimGuid(c.User,"tid",directory) && c.User.FindFirst("ver")?.Value == "2.0" &&
        ClaimGuid(c.User,"azp",worker) && c.User.FindFirst("idtyp")?.Value == "app" &&
        !c.User.HasClaim(x=>x.Type=="scp") && c.User.FindAll("roles").Any(x=>x.Value=="Settlement.Read")));
    // Unclassified endpoints deny by default (not merely authenticated).
    o.FallbackPolicy = new AuthorizationPolicyBuilder().RequireAssertion(_=>false).Build();
    o.DefaultPolicy = o.FallbackPolicy;
});
b.Services.AddProblemDetails();
b.Services.AddRateLimiter(o => {
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("db",x=>{x.PermitLimit=12;x.QueueLimit=0;});
});
b.Services.AddSingleton(new Store(cs));
var app=b.Build();
app.UseExceptionHandler();
app.UseStatusCodePages();
app.Use(async (ctx,next)=>{
    ctx.Response.Headers.CacheControl="no-store";
    ctx.Response.Headers["X-Content-Type-Options"]="nosniff";
    ctx.Response.Headers["Referrer-Policy"]="no-referrer";
    await next();
});
if (!app.Environment.IsDevelopment()) app.UseHsts();
app.UseHttpsRedirection();
app.UseAuthentication(); app.UseAuthorization(); app.UseRateLimiter();
static Guid ActorObject(ClaimsPrincipal p)=>Guid.Parse(p.FindFirst("oid")!.Value);
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,CreateDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    if(tenant<=0 || id==Guid.Empty || body.SourceId<=0 || body.DestinationId<=0 ||
       body.SourceId==body.DestinationId || body.AmountMinor is <1 or >150000) return Results.BadRequest();
    try { await store.Create(tenant,directory,ActorObject(user),id,body,ct);
      return Results.Accepted($"/tenants/{tenant}/payments/{id}"); }
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Create").RequireRateLimiting("db");
app.MapGet("/tenants/{tenant:int}/payments/{id:guid}",async (int tenant,Guid id,ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    try {var result=await store.Read(tenant,directory,ActorObject(user),id,ct);
      return result is null?Results.NotFound():Results.Ok(result);}
    catch(SqlException e) when(e.Number==51002){return Results.NotFound();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Read").RequireRateLimiting("db");
app.MapPost("/tenants/{tenant:int}/payments/{id:guid}/approve",async (int tenant,Guid id,ApproveDto body,
 ClaimsPrincipal user,Store store,CancellationToken ct)=>{
    byte[] version;
    try {version=Convert.FromBase64String(body.Version??"");}
    catch(FormatException){return Results.BadRequest();}
    if(version.Length!=8) return Results.BadRequest();
    try {await store.Approve(tenant,directory,ActorObject(user),id,version,ct);return Results.NoContent();}
    catch(SqlException e){return Map(e);}
}).RequireAuthorization("Payments.Approve").RequireRateLimiting("db");
// Deliberately nonfinancial probe, not a settlement write grant.
app.MapGet("/worker/capability",()=>Results.Ok(new{capability="Settlement.Read"}))
   .RequireAuthorization("Settlement.Read");
app.Run();
static IResult Map(SqlException e)=>e.Number switch
{
    51001=>Results.Problem(statusCode:400,title:"Invalid instruction"),
    51002=>Results.Problem(statusCode:403,title:"Not authorized"),
    51004=>Results.NotFound(),
    51003 or 51005=>Results.Problem(statusCode:409,title:"Payment conflict"),
    _=>Results.Problem(statusCode:503,title:"Outcome not established",
         detail:"Verify the original payment identity before any replay.")
};
public record CreateDto(
    [property:JsonRequired] int SourceId,
    [property:JsonRequired] int DestinationId,
    [property:JsonRequired] long AmountMinor);
public record ApproveDto([property:JsonRequired] string Version);
public record PaymentView(Guid PaymentId,Guid MakerId,int SourceId,int DestinationId,long AmountMinor,string State,byte[] Version);
public sealed class Store(string cs)
{
    static SqlCommand Command(SqlConnection c,string proc,int t,Guid d,Guid actor,Guid id)
    {
        var q=new SqlCommand(proc,c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        q.Parameters.Add("@TenantId",SqlDbType.Int).Value=t;
        q.Parameters.Add("@DirectoryId",SqlDbType.UniqueIdentifier).Value=d;
        q.Parameters.Add("@ObjectId",SqlDbType.UniqueIdentifier).Value=actor;
        q.Parameters.Add("@PaymentId",SqlDbType.UniqueIdentifier).Value=id;
        return q;
    }
    public async Task Create(int t,Guid d,Guid a,Guid id,CreateDto x,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.CreateMapped",t,d,a,id);
        q.Parameters.Add("@SourceId",SqlDbType.Int).Value=x.SourceId;
        q.Parameters.Add("@DestinationId",SqlDbType.Int).Value=x.DestinationId;
        q.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=x.AmountMinor;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task Approve(int t,Guid d,Guid a,Guid id,byte[] v,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ApproveMapped",t,d,a,id);
        q.Parameters.Add("@ExpectedVersion",SqlDbType.Binary,8).Value=v;
        await q.ExecuteNonQueryAsync(ct);
    }
    public async Task<PaymentView?> Read(int t,Guid d,Guid a,Guid id,CancellationToken ct){
        await using var c=new SqlConnection(cs);await c.OpenAsync(ct);
        await using var q=Command(c,"dbo.ReadMapped",t,d,a,id);
        await using var r=await q.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetGuid(1),r.GetInt32(2),r.GetInt32(3),r.GetInt64(4),r.GetString(5),r.GetFieldValue<byte[]>(6)):null;
    }
}
public partial class Program { }
```

The JSON naming policy remains camelCase. Expected create body is `{"sourceId":1,"destinationId":2,"amountMinor":12500}`. Extra fields or duplicate names should return a generic 400; unsupported content type should fail. For approvals version is Base64 from GET; version comparison is authoritative SQL. `Accepted` means a pending instruction exists, not posted or externally settled. A subsequent 403/429/503 does not disprove a prior commit. For invalid token, 401; for scope refusal, 403; hidden read resource, 404. No automatic unsafe HTTP retry. A dedicated API audience and required scope protect against ID-token substitution; test actual issuer claim profiles. App-only capability route is nonfinancial. Add edge/global limits before expensive auth; the local 12-permit limiter is not fleet-wide protection. Safe log configuration must also cover reverse proxy and framework diagnostics; do not infer redaction from this code alone.

#### B.3 EF Core and parameterized access

The core API intentionally uses procedure-only SqlClient. The following is a separate read-side extension using an approved projection and distinct constrained read identity. A tenant filter does not authorize account access; call current resource policy before materializing protected data, or expose a principal-scoped view/procedure. This example demonstrates only parameterization against a synthetic catalogue, not customer statements.

```csharp
using Microsoft.EntityFrameworkCore;
public sealed class ProductRow {
 public int TenantId {get;set;} public int Id {get;set;}
 public string Name {get;set;} = "";
 public long PriceMinor {get;set;}
}
public sealed record ProductView(int Id,string Name,long PriceMinor);
public sealed class CatalogDb(DbContextOptions<CatalogDb> options, int tenant):DbContext(options) {
 public DbSet<ProductRow> Products => Set<ProductRow>();
 protected override void OnModelCreating(ModelBuilder m) {
  var e=m.Entity<ProductRow>();e.ToTable("Product");e.HasKey(x=>new{x.TenantId,x.Id});
  e.HasQueryFilter("Tenant",x=>x.TenantId==tenant);
 }
 public Task<List<ProductView>> Search(string term,string order,CancellationToken ct) {
  if(term.Length>64) throw new ArgumentException("Term too long");
  var q=Products.AsNoTracking().Where(x=>x.Name.Contains(term));
  q=order switch {
   "name"=>q.OrderBy(x=>x.Name).ThenBy(x=>x.Id),
   "price"=>q.OrderBy(x=>x.PriceMinor).ThenBy(x=>x.Id),
   _=>throw new ArgumentException("Unsupported order")};
  return q.Take(50).Select(x=>new ProductView(x.Id,x.Name,x.PriceMinor)).ToListAsync(ct);
 }
}
```

Fixture: create `dbo.Product(TenantId int, Id int, Name nvarchar(64), PriceMinor bigint, PRIMARY KEY(TenantId,Id))` in separate DB; seed two tenants. Explicitly construct context with verified tenant, not route value alone. Grant read-only catalogue permissions; no payment ledger access. Inspect SQL generated by `ToQueryString` with synthetic data only, verify parameters and tenant predicate, test unsupported sort and maximum length. For raw SQL use `FromSql` interpolated overload on DbSet or explicit `SqlParameter` with constant statement; do not build raw SQL text by concatenation. Use Guide 03 RLS exercise for independent principal enforcement. Disable sensitive data logging. A compromised app with shared reader can bypass filter; distinct tenant principal/RLS for stronger boundary. Architecture checks prohibit `IgnoreQueryFilters` and raw SQL outside reviewed infrastructure.

### Lab C — Harden a .NET 10 container and observe its effective privileges

Build a separate `Probe` web project, using the following Program.cs. It returns only synthetic readiness and process state. It does not disclose environment variables, tokens, filesystem paths or customer data. Do not deploy this diagnostic route publicly. The payment API in Lab B is a separate build using the same hardening pattern, with required HTTPS/identity configuration and private dependencies.

```csharp
var builder = WebApplication.CreateBuilder(args);
builder.WebHost.ConfigureKestrel(o => {
    o.Limits.MaxRequestBodySize = 16 * 1024;
    o.Limits.MaxRequestHeadersTotalSize = 16 * 1024;
    o.Limits.RequestHeadersTimeout = TimeSpan.FromSeconds(10);
});
var app = builder.Build();
app.MapGet("/live", () => Results.Ok(new { status = "alive" }));
app.MapGet("/ready", () => Results.Ok(new { status = "probe-ready" }));
app.Run();
```

Use pinned full image references supplied by the approved build controller. Build stage uses a reviewed SDK, runtime uses compatible ASP.NET image. Chiseled images require checking native dependencies, ICU and tzdata. The following Dockerfile assumes a locked Probe.csproj and no external project references; adjust COPY for actual solution dependency graph. Build credentials, if needed, are supplied through approved BuildKit secret mounts, not persistent layers.

```dockerfile
ARG SDK_IMAGE
ARG RUNTIME_IMAGE
FROM ${SDK_IMAGE} AS build
WORKDIR /src
COPY Probe.csproj packages.lock.json ./
RUN dotnet restore --locked-mode
COPY Program.cs ./
RUN dotnet publish -c Release --no-restore -o /out /p:UseAppHost=false
FROM ${RUNTIME_IMAGE}
WORKDIR /app
COPY --from=build /out/ ./
USER 1654:1654
ENV ASPNETCORE_HTTP_PORTS=8080
EXPOSE 8080
ENTRYPOINT ["dotnet", "Probe.dll"]
```

UID 1654 is the standard app UID on supported Microsoft Linux .NET images; verify against the exact image before using this template. Root-owned app files should be readable but not writable by the runtime user. Use `.dockerignore` to exclude source credentials, test reports and unneeded files. Pin approved image digest (not merely `10.0`). Local testing only:

```bash
# Set SDK_IMAGE and RUNTIME_IMAGE to reviewed digest-qualified references.
docker build --build-arg SDK_IMAGE="$SDK_IMAGE" --build-arg RUNTIME_IMAGE="$RUNTIME_IMAGE" -t bank-probe:lab .
docker run --rm --name bank-probe --read-only --tmpfs /tmp:rw,noexec,nosuid,nodev,size=32m \
  --user 1654:1654 --cap-drop ALL --security-opt no-new-privileges=true \
  --memory 256m --cpus 0.5 --pids-limit 128 -p 127.0.0.1:8080:8080 bank-probe:lab
# In another terminal:
curl --fail http://127.0.0.1:8080/live
docker inspect bank-probe --format '{{json .HostConfig}}' > evidence/probe-hostconfig.json
```

Do not export raw inspect of a secret-bearing container; this fixture contains no secrets. Verify non-root via configured UID and authorized host-side process inspection, effective capability mask, no-new-privs and seccomp status. Verify read-only root by attempting a benign test write to a dedicated fixture path using a test-only build, and permitted bounded /tmp write. Do not use privileged mode to troubleshoot. Compare rootless Docker in a separate host context: check `docker info` security options and actual UID mappings, confirm quotas supported by host cgroup configuration. AppArmor/SELinux profiles must be loaded by approved node policy; test benign permitted/denied fixture operations. The default seccomp profile is a baseline, not a guarantee against kernel vulnerabilities.

### Lab D — Kubernetes admission, least privilege and deployment

Deploy only to owned namespace and cluster. Substitute `REVIEWED_DIGEST` and approved registry, pin PSA version to the tested cluster minor (example v1.33, not a recommendation to run an unsupported cluster). Probe image is intentionally separate from real payment deployment. Private registry pull identity and connectivity must exist first.

```yaml
apiVersion: v1
kind: Namespace
metadata:
  name: cloud-bank-lab
  labels:
    pod-security.kubernetes.io/enforce: restricted
    pod-security.kubernetes.io/enforce-version: v1.33
    pod-security.kubernetes.io/audit: restricted
    pod-security.kubernetes.io/audit-version: v1.33
    pod-security.kubernetes.io/warn: restricted
    pod-security.kubernetes.io/warn-version: v1.33
---
apiVersion: v1
kind: ServiceAccount
metadata:
  name: probe
  namespace: cloud-bank-lab
automountServiceAccountToken: false
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: probe
  namespace: cloud-bank-lab
spec:
  replicas: 2
  selector:
    matchLabels: {app: probe}
  template:
    metadata:
      labels: {app: probe}
    spec:
      serviceAccountName: probe
      automountServiceAccountToken: false
      securityContext:
        runAsNonRoot: true
        runAsUser: 1654
        runAsGroup: 1654
        fsGroup: 1654
        seccompProfile: {type: RuntimeDefault}
      containers:
      - name: probe
        image: approved.azurecr.io/probe@sha256:REVIEWED_DIGEST
        ports:
        - {name: http, containerPort: 8080}
        securityContext:
          allowPrivilegeEscalation: false
          readOnlyRootFilesystem: true
          capabilities: {drop: [ALL]}
        resources:
          requests: {cpu: 100m, memory: 128Mi, ephemeral-storage: 16Mi}
          limits: {cpu: 500m, memory: 256Mi, ephemeral-storage: 64Mi}
        volumeMounts:
        - {name: tmp, mountPath: /tmp}
        readinessProbe:
          httpGet: {path: /ready, port: http}
        livenessProbe:
          httpGet: {path: /live, port: http}
        startupProbe:
          httpGet: {path: /live, port: http}
          periodSeconds: 2
          failureThreshold: 30
      volumes:
      - name: tmp
        emptyDir: {sizeLimit: 32Mi}
---
apiVersion: v1
kind: Service
metadata:
  name: probe
  namespace: cloud-bank-lab
spec:
  type: ClusterIP
  selector: {app: probe}
  ports:
  - {port: 8080, targetPort: http}
```

Apply namespace first, then remaining resources with server-side dry run and approved actual apply. A Deployment dry run alone is not sufficient to test PSA pod enforcement. Use a separate synthetic Pod manifest with the same valid context, change `runAsUser` to 0, and perform server-side dry run; expect denial. Do not actually run an unsafe pod. Inspect events and `kubectl rollout status deployment/probe -n cloud-bank-lab`. Confirm running imageIDs and manifest/platform digest relationships; no shell in minimal image is expected. Pod probes from kubelet have different network path from ordinary workloads; test both.

Role example: operations observer can inspect pods and events but not exec, Secrets or mutation. Bind a reviewed real test group rather than a broad authenticated group. Workload probe has no Kubernetes API role.

```yaml
apiVersion: rbac.authorization.k8s.io/v1
kind: Role
metadata: {name: observer, namespace: cloud-bank-lab}
rules:
- apiGroups: [""]
  resources: [pods, events]
  verbs: [get, list, watch]
---
apiVersion: rbac.authorization.k8s.io/v1
kind: RoleBinding
metadata: {name: observer, namespace: cloud-bank-lab}
subjects:
- kind: Group
  name: APPROVED_TEST_GROUP
  apiGroup: rbac.authorization.k8s.io
roleRef:
  kind: Role
  name: observer
  apiGroup: rbac.authorization.k8s.io
```

Use the actual authorized observer context for `kubectl auth can-i get pods -n cloud-bank-lab`, `kubectl auth can-i get secrets -n cloud-bank-lab`, `kubectl auth can-i create pods/exec -n cloud-bank-lab` (expect yes/no/no). The ability to impersonate using `--as` is itself privileged; only authorized admin may perform separate simulation. Test no `create pods`, `create serviceaccounts/token`, `patch rolebindings`, or cross-namespace access. Use separate node and workload identities, avoid assigning cluster-admin to pipeline.

### Lab E — Additional admission and provenance controls

Use CEL ValidatingAdmissionPolicy on supported Kubernetes versions to require approved image digest and read-only root for regular, init and ephemeral containers. This example applies only to Pod creation/update in a disposable labeled namespace; it is supplementary to PSA. Include the `pods/ephemeralcontainers` subresource. The namespace label must be controlled by governance administrators. Check CEL expression compatibility with the selected API version. Digest regex is only a syntax check; actual signatures and provenance must be verified separately.

```yaml
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicy
metadata:
  name: bank-container-baseline
spec:
  failurePolicy: Fail
  matchConstraints:
    resourceRules:
    - apiGroups: [""]
      apiVersions: [v1]
      operations: [CREATE, UPDATE]
      resources: [pods, pods/ephemeralcontainers]
  validations:
  - expression: >-
      object.spec.containers.all(c,
      c.image.matches('^approved[.]azurecr[.]io/[a-z0-9/_-]+@sha256:[a-f0-9]{64}$') &&
      has(c.securityContext) && has(c.securityContext.readOnlyRootFilesystem) &&
      c.securityContext.readOnlyRootFilesystem)
    message: Regular containers require approved digest and read-only root
  - expression: >-
      !has(object.spec.initContainers) || object.spec.initContainers.all(c,
      c.image.matches('^approved[.]azurecr[.]io/[a-z0-9/_-]+@sha256:[a-f0-9]{64}$') &&
      has(c.securityContext) && has(c.securityContext.readOnlyRootFilesystem) &&
      c.securityContext.readOnlyRootFilesystem)
    message: Init containers require approved digest and read-only root
  - expression: >-
      !has(object.spec.ephemeralContainers) || size(object.spec.ephemeralContainers) == 0
    message: Ephemeral debug containers require separate governed procedure
---
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicyBinding
metadata:
  name: bank-container-baseline
spec:
  policyName: bank-container-baseline
  validationActions: [Deny]
  matchResources:
    namespaceSelector:
      matchLabels: {bank.example.com/runtime-policy: restricted}
```

Apply policy and binding under authorized admin, label the dedicated namespace, check status/type-checking warnings and dry-run positive/negative Pod fixtures. Test sidecar injection compatibility and exact admitted spec. Add separate limits and allowed service account policy. For OPA Gatekeeper, implement a ConstraintTemplate that evaluates AdmissionReview input for regular/init/ephemeral lists and checks approved registry/digest, security context and service account. Use `enforcementAction: dryrun` during analysis, then `deny` after verified coverage. Use Gatekeeper audit to find existing violations. For Kyverno, use version-matched `verifyImages` rules with trusted signer identity/issuer, digest verification and required attestation predicates (source, builder, SBOM); configure Enforce and verify webhook availability, exclusions and cache behavior. Do not deploy both alternative policies blindly; define owner, precedence and test mutation interactions. Reuse Guide 10 trusted build and release manifest. Run benign signed fixture verification plus wrong signer, wrong digest, missing evidence, stale policy and detector outage exercises. No real compromised artifact is needed.

### Lab F — Azure landing zone and IaC verification

Use approved existing test management group/subscription and identity. The following Bicep module assigns a built-in definition chosen by the administrator (confirm its effect and parameters). It does not create a complete landing zone. Example deny-public-access policy must be matched to the exact resource type and aliases; choose the official built-in definition ID from the target subscription and provide required parameters. Do not invent policy IDs.

```bicep
targetScope = 'subscription'
param assignmentName string
param definitionId string
param definitionParameters object = {}
resource assignment 'Microsoft.Authorization/policyAssignments@2022-06-01' = {
  name: assignmentName
  properties: {
    displayName: 'Banking approved security baseline'
    policyDefinitionId: definitionId
    parameters: definitionParameters
    enforcementMode: 'Default'
  }
}
```

Use `az bicep build --file baseline.bicep` and approved subscription `az deployment sub what-if` with reviewed parameter file; validate effective policy before deployment. For remediation effects, provision distinct managed identity and only required remediation rights; not included above. Test a benign noncompliant resource via approved dry-run/isolated deployment and record actual policy response. Restrict policy exemption administration. Terraform equivalent pattern (existing provider and authenticated test environment; use approved locked provider version):

```hcl
variable "subscription_id" { type = string }
variable "policy_definition_id" { type = string }
variable "policy_parameters" { type = any }
resource "azurerm_subscription_policy_assignment" "bank" {
  name                 = "bank-security-baseline"
  subscription_id      = "/subscriptions/${var.subscription_id}"
  policy_definition_id = var.policy_definition_id
  parameters           = jsonencode(var.policy_parameters)
  enforce              = true
}
```

Pin provider and modules, commit lock file, run `terraform init -lockfile=readonly`, `terraform validate`, `terraform plan -out=reviewed.tfplan`. Protect plan/state because they can contain secrets. Apply exact independently approved plan after freshness check; state locking and remote backend access are required. Compare resource inventory, policy compliance, RBAC assignments and effective data-plane access with approved manifest. `what-if`/plan do not guarantee no side effects or actual enforcement. Detect drift by scheduled comparison, prioritize risky drift and remediate through reviewed changes; never blindly undo emergency containment.

### Lab G — Private AKS and workload identity design

Use approved private network/subnets, DNS, egress and registry from Guide 09. Provision a private AKS cluster through reviewed IaC or official CLI templates with Entra integration, appropriate Kubernetes authorization, local accounts disabled where supported, OIDC issuer and workload identity enabled, approved node OS and patch strategy. Verify exact feature compatibility and quotas. Separate system pool from payment workloads; use trusted taints/affinity and dedicated clusters for stronger isolation. Test admin access from approved private path; verify public endpoint unreachable from an owned external test host. Use no public node IPs unless exception. Do not deploy a full cluster from unreviewed sample defaults. Configure Defender for Containers and Azure Policy through approved plan and inspect actual sensor coverage.

```yaml
apiVersion: v1
kind: ServiceAccount
metadata:
  name: payment-api
  namespace: cloud-bank-lab
  annotations:
    azure.workload.identity/client-id: APPROVED_CLIENT_ID
automountServiceAccountToken: false
```

For the payment deployment, set `spec.template.metadata.labels.azure.workload.identity/use: "true"` and `serviceAccountName: payment-api`. Configure federated identity credential on approved user-assigned identity with exact cluster OIDC issuer, subject `system:serviceaccount:cloud-bank-lab:payment-api`, audience `api://AzureADTokenExchange`. Restrict identity assignment and creation of pods using this service account. Use distinct kubelet pull identity and workload identity. Verify projected token and Azure authentication with SDK success/failure, never print token. Verify wrong namespace/service account cannot exchange an assertion under approved test fixture. Workload identity does not require broad Kubernetes API permissions. Restrict Azure SQL roles to mapped procedures and Redis/Service Bus resource permissions.

### Lab H — NetworkPolicy and service mesh integration

The following policies isolate the diagnostic namespace and allow only a labeled synthetic client to reach probe. These policies intentionally omit cloud egress for the probe; financial API needs separately reviewed SQL, Entra, DNS, mesh, Redis and Service Bus flows. Ensure CNI enforcement and inspect namespace labels. Do not attach these unchanged to production workloads.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: deny-all, namespace: cloud-bank-lab}
spec:
  podSelector: {}
  policyTypes: [Ingress, Egress]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: client-to-probe, namespace: cloud-bank-lab}
spec:
  podSelector: {matchLabels: {app: client}}
  policyTypes: [Egress]
  egress:
  - to:
    - podSelector: {matchLabels: {app: probe}}
    ports: [{protocol: TCP, port: 8080}]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: probe-from-client, namespace: cloud-bank-lab}
spec:
  podSelector: {matchLabels: {app: probe}}
  policyTypes: [Ingress]
  ingress:
  - from:
    - podSelector: {matchLabels: {app: client}}
    ports: [{protocol: TCP, port: 8080}]
```

Use approved restricted diagnostic client image (no privileged debugging) and one bounded connection to known test Service IP or pod IP; DNS intentionally absent, so use actual approved DNS rules from Guide 09 for Service names. Compare allowed client vs reporting label, and inspect CNI/Hubble decision. In financial deployment, use exact approved network graph; ensure both egress and ingress permit where required. Apply Istio PeerAuthentication STRICT and explicit AuthorizationPolicy for gateway service account, using correct trust domain and workload selectors. Guide 09 Lab H includes mTLS examples. Confirm mesh version, ambient/sidecar mode, injection, CNI and health probe behavior. Test wrong peer identity, expired certificate fixture, unavailable issuer and missing API JWT; transport success must not allow financial posting.

### Lab I — Azure SQL, Redis and Service Bus resource adapters

The following adapters reuse Guide 07's proven-design (not runtime-tested) snippets. For the core API, replacing `new SqlConnection(cs)` with a singleton factory `Create()` is a deliberate extension: change Store constructor to accept the factory, register the singleton and verify the actual Azure SQL principal and exact database grants. Do not expose raw database credentials in configuration. Deploy separate principals for payment API, relay and reporting. Private endpoint reachability is prerequisite, not identity.

```csharp
using Azure.Core;
using Azure.Identity;
using Microsoft.Data.SqlClient;

public sealed class AzureSqlFactory
{
    private readonly string _connectionString;
    private readonly Func<SqlAuthenticationParameters, CancellationToken,
        Task<SqlAuthenticationToken>> _callback;

    public AzureSqlFactory(string connectionString, TokenCredential credential)
    {
        _connectionString = connectionString;
        _callback = async (parameters, ct) =>
        {
            // Public Azure SQL only; do not accept arbitrary audience from callers.
            if (parameters.Resource.TrimEnd('/') != "https://database.windows.net")
                throw new InvalidOperationException("Unexpected SQL resource");
            AccessToken token = await credential.GetTokenAsync(
                new TokenRequestContext(["https://database.windows.net/.default"]), ct);
            return new SqlAuthenticationToken(token.Token, token.ExpiresOn);
        };
    }
    public SqlConnection Create() => new(_connectionString) { AccessTokenCallback = _callback };
    public void ClearIdlePool()
    {
        using var connection = Create();
        SqlConnection.ClearPool(connection);
    }
}
```

Use `Server=tcp:<approved-server>.database.windows.net,1433;Database=<approved-db>;Encrypt=True;TrustServerCertificate=False;Connect Timeout=5;Max Pool Size=32;Min Pool Size=0;` with callback (no conflicting authentication mode or password). Alternatively use SqlClient's supported `Authentication=Active Directory Managed Identity;User ID=<user-assigned-client-id>`; check dependency requirements for selected driver version. Do not combine these two approaches. Reuse the factory and credential for each identity and pool boundary. Token callback is part of pool identity; creating a fresh closure on each connection fragments pools. Existing physical connections can remain authenticated beyond token expiry. ClearPool discards idle connections and marks active connections to be discarded on return; it is not a forceful remote session termination. In an emergency, revoke resource grants, isolate workloads, terminate sessions under authorized operations, and verify.

Register the factory and credential as singleton services in the existing API, not as a separate anonymous host. Example: `new ManagedIdentityCredential(ManagedIdentityId.FromUserAssignedClientId(clientId))` on an approved Azure host; `new WorkloadIdentityCredential()` on configured AKS. Configure `AddDbContext` with `UseSqlServer(factory.Create(), contextOwnsConnection: true)` only for a separately permissioned read model. Do not use direct EF access to bypass mapped financial procedures. Reuse the stable callback for each identity generation.

Azure Managed Redis supports Microsoft Entra authentication using the Microsoft.Azure.StackExchangeRedis extension. Provision a narrow Redis data access policy for the workload, use TLS and private access, and verify command/key permissions. Example after registering TokenCredential:

```csharp
using Azure.Core;
using StackExchange.Redis;
using Azure.Messaging.ServiceBus;

static async Task<ConnectionMultiplexer> ConnectCacheAsync(
    string approvedEndpoint, TokenCredential credential)
{
    var options = ConfigurationOptions.Parse(approvedEndpoint);
    options.Ssl = true;
    await options.ConfigureForAzureWithTokenCredentialAsync(credential);
    return await ConnectionMultiplexer.ConnectAsync(options);
}

static ServiceBusClient CreateBus(string approvedNamespace, TokenCredential credential)
    => new(approvedNamespace, credential);
```

Use the SDK's token-refresh support and singleton connections; verify exact package API for the selected release. Do not put access token text in Redis configuration. For Azure Service Bus, assign Azure Service Bus Data Sender or Data Receiver at the narrowest supported scope, not namespace management permissions. Use separate identities for send and receive. Sender publishes the immutable outbox event identity as MessageId; receiver commits inbox and local effect before completion. Broker permissions do not authorize financial state transitions. If send acknowledgment is lost, retain outbox and retry same event ID. Receiver must deduplicate even outside broker duplicate-detection window. Example sender adapter (caller owns durable outbox claim and fenced mark):

```csharp
static async Task PublishAsync(ServiceBusSender sender, Guid eventId,
    BinaryData immutableBody, CancellationToken ct)
{
    var message = new ServiceBusMessage(immutableBody)
    {
        MessageId = eventId.ToString("D"),
        ContentType = "application/json",
        Subject = "PaymentPosted.v1"
    };
    await sender.SendMessageAsync(message, ct);
}
```

For self-hosted Redis, use ACLs restricting command categories and key patterns, TLS, named users and distinct credentials. Rotating a password or disabling a user must be accompanied by testing existing client connection behavior and targeted termination as needed. Cache loss should not admit unauthorized transfers; optional catalog reads may degrade with bounded SQL fallback. Redis is never the source of financial authority, secret escrow or regional fencing. Disabling access-key authentication on Azure Managed Redis can disconnect clients: stage deployment and verify reconnect capacity. Do not use cache keys as a credential registry.

### Lab J — ACA, App Service and ACR alternative hosting

Use a reviewed approved digest and test subscription. In ACA configure a suitable VNet-integrated environment with private connectivity, internal ingress where appropriate, managed identity, registry pull identity, resource requests/limits and revision traffic policy. Run the diagnostic probe on target port 8080. Do not assume a custom Kubernetes Pod spec is accepted by ACA. Verify ingress from approved client, external direct origin denied, deployment identity cannot read runtime secrets, and old revision traffic is drained. For jobs, restrict start/update permissions because job configuration can reference identities/secrets. In App Service configure approved custom container, HTTPS only, deployment auth restrictions, private inbound endpoint and outbound VNet integration, managed identity, slot settings and SCM network/access policy. Test cold start, private DNS and slot swap with no financial mutation on startup. Verify actual resolved image identity; if platform lacks digest pinning or attestation enforcement required by policy, use approved compensating evidence or select AKS. Do not imply unsupported runtime controls.

ACR Bicep teaching resource (Premium for private endpoint capability; actual pricing/region not covered):

```bicep
param registryName string
param location string = resourceGroup().location
resource acr 'Microsoft.ContainerRegistry/registries@2023-07-01' = {
  name: registryName
  location: location
  sku: { name: 'Premium' }
  properties: {
    adminUserEnabled: false
    publicNetworkAccess: 'Disabled'
  }
}
```

Provision private endpoint and DNS and authorized build/pull path before disabling public access, or in one reviewed provisioning workflow. Use correct registry authorization mode and scoped role assignments; verify puller cannot push/delete/assign roles. Perform clean pull in candidate recovery cell, validate digest and provenance, record elapsed time and failure reason. A registry outage must not trigger use of unverified public images. Keep approved compatible rollback images and evidence under retention control.

### Lab K — Runtime detection, cloud posture and drift

Use Defender for Cloud recommendations, Defender for Containers alerts and approved Falco deployment in isolated cluster. Falco driver/eBPF sensor needs infrastructure permissions; use dedicated security namespace, reviewed chart and approved exception, not application privileges. The following example is a synthetic detection rule for a benign process invocation in a dedicated fixture with a shell. Confirm actual Falco event fields and macros against installed rules version. Chiseled application images may not have shells; use separate approved fixture, never add shell to production for the test.

```yaml
- rule: Bank Lab Unexpected Shell
  desc: Observe a benign shell invocation in the isolated security fixture
  condition: >-
    spawned_process and container and
    container.name = security-fixture and proc.name in (sh, bash)
  output: "Bank lab shell process (container=%container.name process=%proc.name)"
  priority: NOTICE
  tags: [bank_lab, runtime]
```

Validate rule syntax with the installed Falco tooling, run one harmless `sh -c 'true'` in the dedicated fixture under authorized test identity, verify alert routing and bounded fields. Do not log command arguments or environment variables. Verify sensor heartbeat, event drops, workload coverage and alert latency; a rule that never sees the fixture is not evidence of absence. Test benign detection suppression for approved scoped maintenance with expiry; avoid broad suppression. For drift, export approved resource and Kubernetes inventory, compare exact normalized fields (image digest, security context, identity, network rules, role assignments, policy version); exclude status and generated timestamps. Do not export secret values. Reconcile Defender findings with actual resource configuration and vulnerability applicability. Use a harmless fixture label change to demonstrate drift detection; use dry run for unsafe configurations.

### Lab L — Architecture, concurrency and fault injection

Use actual Lab B SQL/API with test maker and checker. Run concurrent duplicate creation and approval attempts using same payment identity and expected revision. Verify one effect, exact two signed postings and one audit/outbox effect. Simulate controlled pod termination after SQL commit but before HTTP response using a test-only hook or owned proxy, never public fault endpoint. Retry or read original identity; do not create a new payment. Test before-commit rollback, checker revocation, network loss, Redis failure, broker unavailability, admission webhook outage and node drain. Distinguish denial before dispatch from unknown outcome after dispatch. The SQL lab has no external provider settlement; integrate durable Saga from Phase 03 for that scenario. Use approved nonfinancial probe for runtime privilege tests. No real attacks or escape attempts.

The following .NET test model checks release eligibility separately from financial effects. It is a pure model, not production authorization. Put in Tests project.

```csharp
public sealed record RuntimeEvidence(bool TrustedDigest, bool RestrictedContext,
    bool CurrentIdentity, bool NetworkAllowed, bool PolicyCurrent);
public static class RuntimeGate
{
    public static bool Eligible(RuntimeEvidence e) => e is
        { TrustedDigest: true, RestrictedContext: true, CurrentIdentity: true,
          NetworkAllowed: true, PolicyCurrent: true };
}
public sealed class RuntimeGateTests
{
    [Xunit.Fact]
    public void EachControlIsRequired()
    {
        var ok = new RuntimeEvidence(true,true,true,true,true);
        Xunit.Assert.True(RuntimeGate.Eligible(ok));
        foreach (var e in new[] { ok with {TrustedDigest=false},
            ok with {RestrictedContext=false}, ok with {CurrentIdentity=false},
            ok with {NetworkAllowed=false}, ok with {PolicyCurrent=false} })
            Xunit.Assert.False(RuntimeGate.Eligible(e));
    }
    [Xunit.Fact]
    public async Task RepeatedObservationDoesNotGrantExtraAuthority()
    {
        var e = new RuntimeEvidence(true,true,false,true,true);
        var results = await Task.WhenAll(Enumerable.Range(0,32)
            .Select(_ => Task.Run(() => RuntimeGate.Eligible(e))));
        Xunit.Assert.All(results, r => Xunit.Assert.False(r));
    }
}
```

Architecture checks: enumerate endpoint metadata in test host and require explicit authorization except approved health endpoints; inspect project references for prohibited direct financial writes, use real provider to verify denied base-table permissions; check every deployment regular/init/ephemeral container, service account and image digest; check IaC plans and actual resources; verify nonprod principal cannot deploy prod. Unit tests do not establish Kubernetes or SQL enforcement. Capture independent snapshots, and test real service permissions with approved test identities.

### Lab M — Recovery, benchmarking and observability

Run identical synthetic workload against approved baseline and hardened image/mesh/sensor profile. Use k6 constant arrival rate with bounded duration, test token supplied via protected test environment, never log credentials. Use only approved read route with existing synthetic payment identity; writes require a separate known manifest and distinct maker/checker. Record goodput, 401/403/429/503, p50/p95/p99, CPU throttling, working set, OOM, node pressure, request occupancy, SQL pool, sensor dropped events and audit delay. Example read-only script:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = { scenarios: { reads: { executor: 'constant-arrival-rate',
  rate: 20, timeUnit: '1s', duration: '60s', preAllocatedVUs: 10, maxVUs: 30 } } };
export default function () {
  const r = http.get(__ENV.APPROVED_READ_URL, {
    headers: { Authorization: `Bearer ${__ENV.TEST_TOKEN}` }, timeout: '5s' });
  check(r, { 'authorized read succeeds': x => x.status === 200 });
}
```

Run only in test environment; do not disable TLS verification, record request bodies or attach real tokens to test artifacts. Use exact approved route from Lab B. Warm up separately; repeat at least five runs, alternate baseline/hardened order, hold dataset and hardware constant, report median and dispersion. For kernel controls compare approved baseline and Restricted profiles only; do not disable safety on shared infrastructure. Use `dotnet-counters`, OpenTelemetry, Kubernetes metrics and SQL Query Store/DMVs with scoped readers. For node drain use approved disruption on isolated test pool, verify PDB behavior and capacity, do not treat PDB as protection against involuntary loss. Recover candidate cell by checking policy, private DNS, identities, keys, image pull, authoritative epoch, expected history and independent reconciliation before traffic. Record measured RPO/RTO and unresolved gaps. No measured results are supplied here.

## 06 — Enterprise banking scenarios

| Scenario | Threat/failure | Required architecture and verification |
|---|---|---|
| Corporate payment approval | Compromised gateway or pod | JWT, resource policy, distinct checker, SQL current scope and exact postings |
| Settlement relay | Worker restart after send | Durable outbox, immutable MessageId, consumer inbox, original provider reference |
| Reporting cell | Resource saturation | Separate pool/cluster and quota, read-only resource identity, bounded fallback |
| Partner integration | Unapproved destination | Private/fixed routes, TLS identity, exact evidence binding |
| Registry outage | Cold node cannot pull approved image | Pre-positioned approved artifacts, verified recovery registry, no public fallback |
| Node compromise | Shared kernel trust lost | Fence affected financial writers, isolate node, revoke resource grants, rebuild |
| Privileged operator | Unauthorized role or policy change | PIM/JIT, independent approval, protected activity and Kubernetes audit |
| Regional disaster | Old owner may still write | Independent fencing, higher epoch, verified keys/history and reconciliation |
| Admission outage | Deployment blocked | Redundant admission services, scoped recovery procedure, no blanket fail-open |
| Legacy container | Requires write path or root | Refactor bounded mounts/non-root, isolated exception or different platform |

For each incident classify financial acceptance separately from HTTP response. A response timeout does not prove no posting, and an alert does not prove compromise. Preserve source evidence and distinguish known/unknown effects. The synthetic core models an internal transfer only. Real settlement must retain uncertain obligations and reconcile independently with provider records. For cross-region recovery, do not infer exclusive authority from private routing or a healthy deployment.

## 07 — Performance, security and operations

### 7.1 Worked capacity calculations

All numbers are hypothetical teaching assumptions, not cloud service limits or measured results. Use decimal units for network/storage unless MiB/GiB explicitly named. Independently budget CPU, memory, connections, I/O, quotas and external dependencies. Do not trade away a security invariant solely to satisfy a performance target.

**P01 — CPU requests.** 24 pods × 0.25 core = 6 requested cores; schedule against allocatable, not physical total.

**P02 — CPU limits.** 24 × 0.5 = 12 cores aggregate limit; actual contention may occur before that.

**P03 — Node allocatable.** 8 cores − 1.2 reserved = 6.8 cores per node.

**P04 — Node count.** ceil(6 / (6.8 × 0.7)) = 2 nodes by CPU only; add failure reserve and placement constraints.

**P05 — Memory requests.** 24 × 256 MiB = 6 GiB requested.

**P06 — Memory limits.** 24 × 512 MiB = 12 GiB aggregate limits; account for node and sidecars.

**P07 — Sidecar overhead.** 24 × 80 MiB = 1.875 GiB additional working set.

**P08 — Sensor overhead.** 6 nodes × 0.15 core = 0.9 core total assumed detector cost.

**P09 — TLS handshakes.** 4,000 requests/s ÷ 20 requests/connection = 200 handshakes/s; at 1.5 ms CPU each, 0.3 cores.

**P10 — Mesh CPU.** 4,000 × 0.15 ms × 2 proxies / 1000 = 1.2 cores assumed incremental demand.

**P11 — CPU throttling.** 9 throttled seconds / 60 elapsed seconds = 15% illustrative throttled-time ratio; use actual cgroup counters and semantics.

**P12 — SQL occupancy.** 600/s × 0.025 s = 15 concurrent operations mean; add headroom.

**P13 — Pool bound.** 12 replicas × 32 connections = 384 potential connections per generation.

**P14 — Rolling overlap.** (12 + 3) × 32 = 480 potential connections during surge.

**P15 — Identity overlap.** 480 × 2 credential generations = 960 configured upper bound if both pools coexist.

**P16 — Redis outage.** 2,000 reads/s × (1 − 0.95) = 100 normal misses/s; full outage 2,000/s, 20× amplification.

**P17 — Broker backlog.** (300 − 200) × 120 s = 12,000 events accumulated.

**P18 — Backlog drain.** 12,000 / (500 − 300) = 60 s when consumer goodput exceeds arrival.

**P19 — Registry transfer.** 1.2 GB × 20 cold pulls = 24 GB; at 200 MB/s shared throughput, at least 120 s.

**P20 — Image reduction.** (600 − 180)/600 = 70% bytes removed; not 70% vulnerability reduction.

**P21 — Audit ingestion.** 1,000 events/s × 800 B = 0.8 MB/s; 69.12 GB/day.

**P22 — Audit retention.** 69.12 × 30 × 2 = 4,147.2 GB raw for two copies.

**P23 — Sensor loss.** 500 dropped / 100,000 observed plus dropped = 0.5% if denominator is total events; verify counter semantics.

**P24 — Admission concurrency.** 40 requests/s × 0.15 s = 6 mean evaluations; ceil(6/0.7)=9 permits.

**P25 — Admission latency.** 80 ms + 40 ms + 60 ms = 180 ms sequential model; actual webhook ordering/concurrency differs.

**P26 — Policy rollout.** 600 pods / 30 verified pods/min = 20 min lower bound, excluding retries.

**P27 — Canary exposure.** 1,000/s × 0.01 × 600 s = 6,000 requests; not necessarily unique payments.

**P28 — Zero failures.** 3/6000 = 0.05% approximate 95% upper bound under independent trials.

**P29 — Zone loss.** 3 zones × 20 replicas − 20 = 40 survivors; at 100/s each and 70% target, 2,800/s.

**P30 — Disruption budget.** 12 replicas with minAvailable 10 = 2 voluntary disruptions permitted in healthy steady state; not an involuntary loss guarantee.

**P31 — Recovery duration.** 5 detect + 8 fence + 12 restore + 20 reconcile + 5 reopen = 50 min sequential estimate.

**P32 — Replication exposure.** 150 accepted/s × 8 s lag = 1,200 potentially affected identities; not established loss.

**P33 — Temporary storage.** 24 pods × 32 MiB = 768 MiB configured temporary capacity; account for node storage.

**P34 — Retry amplification.** 500/s × (1 + 0.1 + 0.01) = 555 attempts/s if at most two retries and independent 10% failure probability.

### 7.2 Observability contract

Use Azure Activity Log for management operations, resource-specific diagnostics, AKS audit categories, Entra workload sign-in logs where available, Defender alerts, VNet flow logs, CNI/Hubble, mesh metrics, container runtime logs and application OpenTelemetry. Separate liveness, readiness and business correctness. Alert on missing coverage, dropped events, policy denials, unauthorized role modifications, image changes, unexpected egress, CPU throttling, memory OOM, node pressure, pod restarts, cold-pull failures, identity failures and financial reconciliation mismatch. Correlate cloud resource ID, cluster/namespace/workload, image digest, release revision, policy revision, trace ID and opaque payment identity in protected logs; do not use high-cardinality identity or payment IDs as metric labels. Never log tokens, secrets, raw SQL customer parameters or sensitive request bodies. Use protected independent retention, access controls and audit custody. Monitor p95/p99 and goodput rather than average alone. Review false positives and sensor gaps.

### 7.3 Incident runbooks

| Trigger | Immediate action | Verification before release |
|---|---|---|
| Public exposure drift | Restrict approved network path; preserve change evidence | Effective public/ private access test, root cause |
| Suspicious role assignment | Restrict privileged principal, preserve audit | Effective role graph and resource access |
| Unverified image | Freeze rollout, isolate affected workload | Trusted digest, signer and provenance |
| Unexpected process | Triage approved runtime evidence, isolate if warranted | Clean replacement, identity and financial effects |
| Suspect node | Fence affected writes, isolate/drain under incident plan | Trusted replacement node and independent evidence |
| Token compromise | Revoke resource grants, terminate sessions as needed | Old principal denied at target |
| Admission unavailable | Freeze critical changes, restore webhook availability | Negative admission test and exception review |
| OOM or CPU saturation | Bound work, scale safe capacity | Measured goodput, no missing effects |
| Registry outage | Preserve running trusted workloads, use approved recovery path | Cold pull and provenance verification |
| SQL timeout | Treat dispatched outcome as unknown | Original receipt and exact postings |
| Redis outage | Disable optional reads or bound fallback | No authorization bypass, SQL budget |
| Broker outage | Retain durable outbox and bounded retries | Inbox dedup and backlog reconciliation |
| Certificate expiry | Restore approved trust and rotate | Peer identity and denied obsolete certificate |
| Region failure | Independently fence obsolete writer | Current epoch, keys, history, reconciliation |
| Sensor failure | Mark coverage gap and restore detection | Test alert and dropped-event baseline |
| Backup restore failure | Keep authority closed, recover keys/history | Independent restored dataset and financial checks |

## 08 — Best practices and anti-patterns

| Anti-pattern | Corrective decision |
|---|---|

| Shared production/nonprod subscription | Separate governance and identities |
| Owner pipeline | Scoped deployment role |
| Assume RBAC NotActions deny all | Inspect effective additive roles |
| Policy audit equals enforcement | Test deny and actual resource state |
| Permanent policy exception | Expire and independently approve |
| Public origin behind WAF | Restrict direct origin |
| Private endpoint equals authorization | Require resource identity |
| Root container for convenience | Use non-root and bounded writable paths |
| Privileged application pod | Remove unnecessary capabilities and isolate infrastructure agents |
| Docker socket mount | Separate trusted build infrastructure |
| HostPath for application config | Use scoped config/secret delivery |
| Host networking by default | Use governed network isolation |
| Unlimited CPU/memory | Set requests and limits based on measurements |
| Read-only root with broad writable mount | Bound specific writable paths |
| Distroless equals invulnerable | Patch and scan exact image |
| Tag as release identity | Deploy verified digest |
| Same identity for pull and push | Separate builder and runtime |
| Registry admin credentials | Use scoped workload identity |
| Cluster-admin CI | Namespace or target-specific roles |
| Service account reuse | One identity per capability |
| Default token mount everywhere | Disable unless required |
| Namespace as hard tenant boundary | Use stronger isolation when needed |
| Trust arbitrary pod labels | Govern label and workload mutation |
| PSA restricted verifies signature | Add independent admission verifier |
| PSA changes evict old pods | Inventory and remediate existing workloads |
| Ignore injected init containers | Validate final admitted spec |
| Webhook always fail-open | Engineer availability and scoped recovery |
| Secret base64 equals encryption | Protect at rest and access |
| Default-deny without CNI | Verify dataplane |
| Network allow equals financial permission | Verify JWT and current SQL guard |
| mTLS equals user authorization | Separate workload and actor identity |
| Private AKS means no egress | Enforce routes and destination policy |
| Public SCM with private app | Restrict deployment endpoint |
| Start job granted casually | Treat as indirect workload authority |
| Sensor installed equals coverage | Test heartbeat, drops and alert route |
| Log environment and tokens | Allowlisted protected telemetry |
| Auto-kill settlement worker without review | Preserve unknown obligations and fence |
| Restore old database to rollback release | Use compatible rollback/forward fix and reconcile |
| PDB guarantees uptime | Plan involuntary failure reserve |
| Scale all cells from failed control plane | Preprovision static stability |
| Restart means incident resolved | Rebuild and verify trusted state |
| Healthy pod equals safe writer | Check authoritative epoch |
| Canary no HTTP errors equals correctness | Independently compare financial effects |
| Policy compliance score as release proof | Require invariant-specific evidence |
## 09 — Testing and validation

### 9.1 Authorized verification matrix

Run only on owned isolated environments using synthetic fixtures. For unsafe configuration tests use server-side dry run, policy evaluation or isolated disposable fixtures; do not attempt real exploitation. Each row is a proposed test with expected evidence, not a passing result. Record environment, exact release, policy revision, principal, timestamp, observed outcome, evidence location and reviewer. A test is incomplete if it checks only HTTP status without checking durable effects where relevant.

| ID | Test | Expected evidence |
|---|---|---|

| V01 | Nonprod principal targets production | Denied management operation |
| V02 | Runtime attempts role assignment | Denied; activity evidence |
| V03 | Expired PIM activation | Privileged operation denied |
| V04 | Policy deny test fixture | Rejected create/update |
| V05 | Existing noncompliant resource | Detected by assessment |
| V06 | Expired exemption | Requires remediation/reapproval |
| V07 | Drift label fixture | Drift detected and reviewed |
| V08 | Registry puller attempts push | Denied |
| V09 | Registry admin disabled | Verified effective setting |
| V10 | Private registry cold pull | Approved digest retrieved |
| V11 | Unsigned fixture | Admission rejection |
| V12 | Wrong signer fixture | Admission rejection |
| V13 | Wrong provenance source | Admission rejection |
| V14 | Mutable tag | Digest policy denies |
| V15 | Incorrect runtime digest | Inventory mismatch alert |
| V16 | Root Pod dry run | PSA rejects |
| V17 | Privileged Pod dry run | PSA rejects |
| V18 | HostPID fixture dry run | PSA rejects |
| V19 | HostPath fixture dry run | PSA rejects |
| V20 | Capability addition fixture | PSA rejects unapproved capability |
| V21 | Unconfined seccomp fixture | PSA rejects |
| V22 | Privilege escalation fixture | PSA rejects |
| V23 | Writable root fixture | Supplementary policy rejects |
| V24 | Init container missing digest | Policy rejects |
| V25 | Ephemeral container request | Scoped policy rejects |
| V26 | Sidecar injection | Final spec satisfies baseline |
| V27 | No PSA on namespace | Inventory flags missing baseline |
| V28 | Old pod violates new policy | Audit flags existing pod |
| V29 | Observer lists pods | Allowed |
| V30 | Observer reads Secrets | Denied |
| V31 | Observer exec | Denied |
| V32 | Observer cross namespace | Denied |
| V33 | Observer creates token | Denied |
| V34 | Observer changes RBAC | Denied |
| V35 | Workload API token absent | No default token mount |
| V36 | Wrong federation subject | Token exchange denied |
| V37 | Correct federation subject | Scoped resource access succeeds |
| V38 | Payment identity reads unrelated vault | Denied |
| V39 | Service Bus sender receives | Denied under sender-only grant |
| V40 | Redis unrelated key access | Denied by approved policy |
| V41 | Azure SQL direct balance update | Denied |
| V42 | Private SQL connection approved | TLS and managed identity pass |
| V43 | Public SQL path test | Denied |
| V44 | Unauthorized diagnostic client | Network denied |
| V45 | Approved diagnostic client | Transport passes |
| V46 | Missing cloud egress | Readiness fails or bounded dependency error |
| V47 | Wrong mesh peer | Denied |
| V48 | Missing JWT on valid mesh | 401/403 |
| V49 | Cross-tenant payment read | No unauthorized record |
| V50 | Maker self-approval | No postings |
| V51 | Out-of-scope checker | No postings |
| V52 | Amount over limit | No postings |
| V53 | Revoked checker | No new effect |
| V54 | Concurrent identical create | One logical instruction |
| V55 | Concurrent approval | One posting pair |
| V56 | Changed same payment identity | Conflict/no second effect |
| V57 | Connection lost after commit | Original receipt recoverable |
| V58 | Failure before commit | No partial posting |
| V59 | Pod termination during operation | Unknown outcome resolved using original ID |
| V60 | Node drain | Measured availability and no missing effects |
| V61 | Node loss | Capacity and recovery evidence |
| V62 | Memory limit fixture | Bounded failure and alert |
| V63 | CPU throttling fixture | Metrics and bounded degradation |
| V64 | Registry outage | No untrusted fallback |
| V65 | Redis outage | Bounded fallback, no permission bypass |
| V66 | Broker outage | Durable outbox retained |
| V67 | Admission outage | Critical changes blocked; existing state assessed |
| V68 | Runtime shell fixture | Expected alert delivered |
| V69 | Sensor unavailable | Coverage gap alert |
| V70 | Audit export unavailable | Gap detected, protected retry |
| V71 | Sensitive data logging test | Synthetic markers absent from logs |
| V72 | ACA direct origin test | Only approved ingress path |
| V73 | ACA revision rollback | Compatible state and authority |
| V74 | App Service SCM access | Unapproved caller denied |
| V75 | App Service slot swap | No unintended financial mutation |
| V76 | Certificate expiry fixture | No insecure validation fallback |
| V77 | Restore historical key | Authorized decryption verified |
| V78 | Regional candidate with stale authority | No financial commit |
| V79 | Regional restored history missing receipt | Reconciliation blocks reopening |
| V80 | Recovery with current authority | Exact expected effects and controlled reopening |
### 9.2 Reconciliation and performance evidence

Use independent expected instruction manifest generated before the test; compare by tenant/payment identity with actual durable receipts. Validate exact source/destination signed posting legs, amount/currency, independent approval and audit, one expected outbox fact and balances reconstructed from opening balances plus postings. A zero aggregate balance delta is not sufficient; offsetting incorrect postings can cancel. For provider extension compare original provider reference and definitive status, retain unknown holds and manual review. Capture immutable evidence outside workload authority. Benchmark fixed traffic profiles and report successful unique business goodput, error rates, latency distributions, resource utilization, cost and security sensor coverage. Compare cold and warm startup, rolling surge, node loss, credential rollover and registry failure. No numerical example in section 07 is a benchmark result.

## 10 — Production readiness checklist

Every gate is initially unverified. Record owner, evidence, policy/release revision, reviewer and date. A failed hard financial, identity, data isolation or recovery invariant blocks release; risk exceptions cannot override these requirements.

### Governance

- [ ] Management group inheritance reviewed
- [ ] Production subscription isolated
- [ ] Effective RBAC and indirect privilege graph reviewed
- [ ] Deployment and runtime identities separate
- [ ] PIM/JIT governed
- [ ] Azure Policy deny tested
- [ ] Existing compliance assessed
- [ ] Exceptions scoped and expiring

### Artifact and runtime

- [ ] Exact image digest approved
- [ ] Signature and provenance verified
- [ ] SBOM and vulnerability policy current
- [ ] Approved patched runtime base
- [ ] Non-root user verified
- [ ] Capabilities dropped
- [ ] No privilege escalation
- [ ] Seccomp profile verified
- [ ] AppArmor/SELinux policy where required
- [ ] Root filesystem read-only
- [ ] Writable mounts bounded
- [ ] No runtime socket/hostPath
- [ ] CPU/memory/storage limits tested
- [ ] Node OS/runtime patch process verified

### Cluster

- [ ] Private API and admin path tested
- [ ] Entra authentication and RBAC tested
- [ ] Local accounts disabled where required
- [ ] System and workload pools separated
- [ ] PSA Restricted and version reviewed
- [ ] Init/sidecar/ephemeral coverage verified
- [ ] Admission availability and fail behavior tested
- [ ] Existing workloads independently inventoried
- [ ] Service account assignment governed
- [ ] Projected tokens and federation scoped
- [ ] Kubernetes Secret storage/access reviewed
- [ ] NetworkPolicy enforced by CNI
- [ ] Mesh peer authorization verified

### Managed services

- [ ] ACA ingress and revisions verified
- [ ] App Service inbound/outbound boundaries verified
- [ ] SCM/deployment access restricted
- [ ] ACR admin and public access restricted
- [ ] Pull and push privileges separated
- [ ] Recovery registry cold pull verified
- [ ] Private DNS and TLS validated
- [ ] SQL scoped identity verified
- [ ] Redis ACL/data role verified
- [ ] Service Bus sender/receiver separated

### Financial assurance

- [ ] Maker-checker enforced at SQL
- [ ] Current checker scope and limits verified
- [ ] Duplicate identity and revision tests pass
- [ ] Unknown outcome procedure tested
- [ ] Exact postings reconciled
- [ ] Outbox and inbox recovery verified
- [ ] Independent provider evidence where applicable
- [ ] Regional fencing and current epoch verified

### Operations

- [ ] Defender coverage and plan verified
- [ ] Runtime detection alert test passed
- [ ] Sensor drops and heartbeat monitored
- [ ] Protected audit and activity export verified
- [ ] Secrets redacted
- [ ] Drift detection and remediation tested
- [ ] Capacity under node/zone loss measured
- [ ] Backup keys and restore tested
- [ ] Recovery RPO/RTO measured
- [ ] Independent evidence retained
- [ ] Incident roles and runbooks rehearsed
- [ ] Compatible rollback/forward recovery tested

## 11 — Architecture Decision Record — ADR-SEC-011

**Status:** Proposed reference decision; production approval requires evidence. **Context:** Financial services run on Azure-managed platforms with independently governed application and data authority. Threats include compromised images, unsafe privileges, cloud misconfiguration, lateral movement, credential abuse, node failure and incomplete recovery. Need selective isolation without unjustified platform complexity.

**Decision:** Adopt governed Azure landing zones, explicit cloud and Kubernetes authorization, digest-bound trusted releases, non-root restricted workloads, independent runtime detection, private resource connectivity and current authoritative financial enforcement. Prefer managed platforms when their supported controls meet requirements; use AKS for justified cluster-level control. Separate deployment, node, runtime, security monitoring, data and recovery privileges. Use dedicated clusters or stronger isolation for incompatible trust domains. Fail closed on critical deployment policy, engineer recovery and enforce financial authority independently of routing and runtime identity. Do not rely on container sandbox alone.

**Alternatives:** Flat shared subscription/cluster (lower cost, unacceptable correlated privilege/failure risk for critical cells); all workloads on self-managed VMs (greater control but more patching and operations); universal AKS (unnecessary complexity for simple services); managed-only hosting (insufficient when custom admission/runtime isolation required). Choose per workload with evidence.

**Consequences:** More governance, explicit connectivity, separate identities, upgrade testing, detector overhead and policy availability requirements. Reduced unnecessary privileges and more verifiable release/recovery boundaries; no guarantee of absence of compromise. Requires approved exception workflow and independent evidence custody. Revisit after platform feature changes, workload trust changes, material incidents or measured capacity failures.

**Verification:** I01–I14, V01 onward and section 10 gates. Link release manifest to exact artifact, policy, environment, identity, migration and configuration. Financial correctness verified independently. Review owners: platform security, application owner, data owner, financial risk, operations and independent checker.

**Reusable ADR template:** Context; assets and trust boundaries; alternatives; decision; supported feature/version constraints; security and financial invariants; failure modes; operational ownership; evidence and benchmarks; exceptions and expiry; recovery plan; approval and review date.

## 12 — Official technical references

Selected Microsoft and Kubernetes baseline sources were retrieved during authoring; other links are official further-reading references, not individually live-verified. Verify current supported versions, regional availability, API schemas, service tiers and pricing before deploying. No regulatory compliance certification is claimed.

- [NIST application container security](https://csrc.nist.gov/pubs/sp/800/190/final)
- [NIST Zero Trust](https://csrc.nist.gov/pubs/sp/800/207/final)
- [NIST SSDF](https://csrc.nist.gov/pubs/sp/800/218/final)
- [Azure shared responsibility](https://learn.microsoft.com/azure/security/fundamentals/shared-responsibility)
- [Azure landing zones](https://learn.microsoft.com/azure/cloud-adoption-framework/ready/landing-zone/)
- [Azure management groups](https://learn.microsoft.com/azure/governance/management-groups/overview)
- [Azure RBAC](https://learn.microsoft.com/azure/role-based-access-control/overview)
- [Azure role definitions](https://learn.microsoft.com/azure/role-based-access-control/role-definitions)
- [Azure Policy](https://learn.microsoft.com/azure/governance/policy/overview)
- [Azure Policy effects](https://learn.microsoft.com/azure/governance/policy/concepts/effect-basics)
- [Defender for Cloud](https://learn.microsoft.com/azure/defender-for-cloud/defender-for-cloud-introduction)
- [Defender for Containers](https://learn.microsoft.com/azure/defender-for-cloud/defender-for-containers-introduction)
- [AKS secure deployment](https://learn.microsoft.com/azure/aks/secure-aks)
- [AKS baseline](https://learn.microsoft.com/azure/architecture/reference-architectures/containers/aks/baseline-aks)
- [AKS security baseline](https://learn.microsoft.com/azure/aks/security-baseline)
- [AKS cluster security](https://learn.microsoft.com/azure/aks/operator-best-practices-cluster-security)
- [AKS private cluster](https://learn.microsoft.com/azure/aks/private-clusters)
- [AKS workload identity](https://learn.microsoft.com/azure/aks/workload-identity-overview)
- [AKS ACR integration](https://learn.microsoft.com/azure/aks/cluster-container-registry-integration)
- [Azure Container Apps security](https://learn.microsoft.com/azure/container-apps/security)
- [ACA secure deployment](https://learn.microsoft.com/azure/container-apps/secure-deployment)
- [ACA private endpoint](https://learn.microsoft.com/azure/container-apps/how-to-use-private-endpoint)
- [ACA managed identity](https://learn.microsoft.com/azure/container-apps/managed-identity)
- [App Service security](https://learn.microsoft.com/azure/app-service/overview-security)
- [App Service private endpoint](https://learn.microsoft.com/azure/app-service/overview-private-endpoint)
- [App Service VNet integration](https://learn.microsoft.com/azure/app-service/overview-vnet-integration)
- [ACR roles](https://learn.microsoft.com/azure/container-registry/container-registry-rbac-built-in-roles-overview)
- [ACR private link](https://learn.microsoft.com/azure/container-registry/container-registry-private-link)
- [Docker security](https://docs.docker.com/engine/security/)
- [Docker rootless](https://docs.docker.com/engine/security/rootless/)
- [Docker seccomp](https://docs.docker.com/engine/security/seccomp/)
- [Docker AppArmor](https://docs.docker.com/engine/security/apparmor/)
- [Linux cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html)
- [Linux capabilities](https://man7.org/linux/man-pages/man7/capabilities.7.html)
- [Kubernetes security checklist](https://kubernetes.io/docs/concepts/security/security-checklist/)
- [Kubernetes kernel constraints](https://kubernetes.io/docs/concepts/security/linux-kernel-security-constraints/)
- [Pod Security Standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/)
- [Pod Security Admission](https://kubernetes.io/docs/concepts/security/pod-security-admission/)
- [Kubernetes RBAC](https://kubernetes.io/docs/reference/access-authn-authz/rbac/)
- [Kubernetes admission](https://kubernetes.io/docs/reference/access-authn-authz/admission-controllers/)
- [ValidatingAdmissionPolicy](https://kubernetes.io/docs/reference/access-authn-authz/validating-admission-policy/)
- [Service accounts](https://kubernetes.io/docs/concepts/security/service-accounts/)
- [Secrets](https://kubernetes.io/docs/concepts/configuration/secret/)
- [NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/)
- [Resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/)
- [Disruptions](https://kubernetes.io/docs/concepts/workloads/pods/disruptions/)
- [Gatekeeper](https://open-policy-agent.github.io/gatekeeper/website/docs/)
- [Kyverno verify images](https://kyverno.io/docs/policy-types/cluster-policy/verify-images/)
- [Cilium security](https://docs.cilium.io/en/stable/security/)
- [Istio security](https://istio.io/latest/docs/concepts/security/)
- [SPIFFE](https://spiffe.io/docs/latest/spiffe-about/overview/)
- [Falco](https://falco.org/docs/)
- [eBPF](https://ebpf.io/)
- [Bicep what-if](https://learn.microsoft.com/azure/azure-resource-manager/bicep/deploy-what-if)
- [Terraform plan](https://developer.hashicorp.com/terraform/cli/commands/plan)
- [Terraform lock files](https://developer.hashicorp.com/terraform/language/files/dependency-lock)
- [.NET container images](https://learn.microsoft.com/dotnet/core/docker/container-images)
- [ASP.NET Core health checks](https://learn.microsoft.com/aspnet/core/host-and-deploy/health-checks?view=aspnetcore-10.0)
- [Azure Identity .NET](https://learn.microsoft.com/dotnet/azure/sdk/authentication/credential-chains)
- [SqlClient Entra authentication](https://learn.microsoft.com/sql/connect/ado-net/sql/azure-active-directory-authentication)
- [Azure Managed Redis Entra](https://learn.microsoft.com/azure/redis/entra-for-authentication)
- [Service Bus managed identity](https://learn.microsoft.com/azure/service-bus-messaging/service-bus-managed-service-identity)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
- [k6](https://grafana.com/docs/k6/latest/)
- [OWASP ASVS](https://owasp.org/www-project-application-security-verification-standard/)
- [Sigstore](https://docs.sigstore.dev/)
- [SLSA](https://slsa.dev/)
- [Azure VNet flow logs](https://learn.microsoft.com/azure/network-watcher/vnet-flow-logs-overview)
### Authoring status and limitations

The guide reuses the actual Guide 10 financial SQL/API and Guide 09 secretless connectivity blocks. Core SQL/API and extension examples are separated. The diagnostic container is not a financial service and the Kubernetes manifests do not constitute a complete AKS deployment. Full Azure landing zone provisioning, real Entra and Defender configuration, exact production admission signature verification, mesh installation, actual runtime detector rollout, cloud service integration, independent regional fencing and external settlement remain implementation work. No .NET SDK, Docker, sqlcmd or kubectl was available for execution in the authoring environment. Compilation, SQL execution, policy schema validation, Mermaid rendering, cloud provisioning and benchmarks have not been performed. Structural validation only. Do not treat this guide as production approval.

Phase 04 authoring progress: 11/15 (73.3%); overall 63/128 (49.2%), assuming the established roadmap and prior guides. Next: Guide 12 — Privacy & Data Governance.

