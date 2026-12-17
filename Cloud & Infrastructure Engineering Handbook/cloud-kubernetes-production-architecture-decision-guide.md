# Guide 09 — Kubernetes Production Architecture Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.09 of 15 | ADR-CLOUD-009**  
**Baseline:** 13 December 2026. **Status:** proposed architecture and laboratory workbook; selected official documentation checked; execution and independent approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) requires a controlled rollout and node drain. This guide builds on [Phase 04 integration](phase-04-security-engineering-integration-review.md) and the preceding cloud guides. No prior acceptance gate is closed by this document. D02–D16 remain open where applicable.

| ADR | Inherited design contract |
|---|---|
| [001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first; SQL MI compatibility assessment, SQL VM fallback |
| [002](cloud-landing-zones-governance-decision-guide.md) | Separate environment subscriptions and governance boundaries |
| [003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary; Terraform alternative owns separate resources and state |
| [004](cloud-networking-decision-guide.md) | Private paths, isolated hubs, IPAM, explicit denied connections |
| [005](cloud-identity-iam-decision-guide.md) | Distinct scoped deployment, runtime, pull, grant and assurance identities |
| [006](cloud-compute-architecture-decision-guide.md) | ACA preferred unless orchestration needs justify AKS; measured budgets |
| [007](cloud-container-engineering-decision-guide.md) | Locked builds, digest promotion, signature, SBOM, restricted execution |
| [008](cloud-kubernetes-fundamentals-decision-guide.md) | Declarative workload lifecycle, local labs distinct from Azure integration |

SQL is the single financial authority. Transaction-local tenant authorization, distinct maker and checker, durable idempotency, transactional outbox/inbox, independent reconciliation, privacy receipts and exclusive regional writer fencing are mandatory. A Pod lease, replica count, healthy dashboard, broker lock or Kubernetes leader election is not a financial fencing mechanism.

| Evidence label | Meaning |
|---|---|
| V-DOC | Observed in retrieved handbook excerpts |
| V-REF | Limited claim checked against retrieved official documentation |
| P | Proposed design, illustrative calculation or experiment |
| U | Unverified or unknown |
| E | Executed artifact-bound runtime result; none here |
| A | Independent approval; none here |

All configurations, thresholds, costs and experiments are P unless specified. Use synthetic data, approved isolated clusters, capped traffic and budget, named cleanup owners, and explicit authorization. Do not drain production nodes as a learning exercise. This is a workbook with excerpts, not a complete executable banking repository.

### 1.2 Production is a multidimensional contract

| Dimension | Required property | Typical misleading signal |
|---|---|---|
| Availability | Enough ready, reachable capacity during maintenance and failure | Running Pods |
| Correctness | Unique authorized financial effects and independent reconciliation | HTTP 200 counts |
| Security | Constrained identity, network, artifact and admission authority | Private IP alone |
| Recoverability | Tested restoration and bounded data loss | Backup succeeded |
| Operability | Observable changes, bounded queues, incident ownership | Dashboard exists |
| Economics | Measured useful work per total cost | Low node price |

Kubernetes reconciles resources asynchronously. Each controller has its own inputs, delay, limits and failure modes. Production engineering is the design of stable interactions between those controllers and application invariants. The control plane can be unavailable while existing traffic still works; a healthy control plane does not imply healthy data-plane workloads. Control-plane SLA is not payment-service SLA.

## 02 — Architecture and internal mechanisms

### 2.1 Target production topology (P)

```mermaid
flowchart TD
  U[Customers and workforce] --> W[Approved WAF and APIM]
  W --> G[Private gateway and internal load balancer]
  subgraph P[Production subscription and spoke]
    A[Private managed AKS API]
    G --> X[Payment API replicas]
    X --> D[(SQL MI or SQL VM)]
    X --> R[(Derived Redis)]
    D --> O[Outbox relay]
    O --> B[Service Bus]
    B --> S[Settlement workers]
    S --> D
    D --> C[Independent reconciliation job]
    K[Key Vault] --- X
    K --- S
  end
  CI[Private federated deployment agents] --> A
  REG[Private ACR and signatures] --> X
  REG --> S
  X --> M[Monitor and OTel]
  C --> E[Protected evidence]
  DR[Separate recovery cluster, no active writer] -. approved promotion .-> D
```

Separate production, staging, nonproduction and DR resource boundaries according to ADR-CLOUD-002. Use private API access and private agents, not public Kubernetes admin endpoints. Regional selection requires approved residency, actual SKU availability and quota checks. Use system pool for core add-ons and separate user pools for API and asynchronous workers; dedicated pools for reconciliation where risk requires, without assuming pools are hard tenant boundaries. A shared control plane, node kernel, admission system and network can still create common-mode risks. Use separate clusters for mutually untrusted tenants or materially different compliance boundaries. Fleet management may coordinate upgrades and inventory, but each cluster retains independently scoped access and release gates.

### 2.2 Managed control plane, tiers and access

V-REF: Microsoft's AKS baseline and API server VNet integration guidance (R01–R03) support private production architecture. Private Link based private clusters and API server VNet integration are distinct designs: the latter projects an endpoint into a delegated subnet. Validate DNS, supported regions and network permissions before selecting either. Private API access does not make the OIDC issuer or every Azure dependency private; approve required endpoints explicitly.

| Choice | Fit | Constraints |
|---|---|---|
| Free tier | Disposable learning | No production control-plane SLA assumption |
| Standard tier | Proposed production baseline | Verify contractual uptime, region and version |
| Premium tier | Extended support requirements | Verify LTS eligibility, supported versions, costs |
| AKS Automatic | Managed defaults and lifecycle | Assess supported workload/network/policy requirements |
| Standard operating model | Explicit pool and lifecycle control | Higher platform responsibility |

Use Entra authentication, Kubernetes RBAC or Azure RBAC for Kubernetes authorization according to a documented model. Azure ARM Contributor is not equivalent to Kubernetes workload authorization; cluster-admin can indirectly exercise workload privileges. Disable local accounts after testing Entra recovery. Use privileged access activation and separately approved emergency access with private route. Private runner must resolve API DNS and authenticate using scoped federation; do not expose production credentials to pull-request code. Separate platform add-on and application deployer privileges. Review identities that can change Pod service accounts, exec into workloads, mutate admission policies or read secrets.

### 2.3 Node pools and scheduling

```mermaid
flowchart LR
  S[Scheduler] --> F[Filter requests, taints and topology]
  F --> Q[Score feasible nodes]
  Q --> B[Bind]
  B --> Z1[Zone 1 user pool]
  B --> Z2[Zone 2 user pool]
  B --> Z3[Zone 3 user pool]
  SYS[System pool] --> DNS[CoreDNS and platform agents]
```

Node capacity is hardware capacity minus kubelet/system reservations and eviction allowances; node allocatable is the scheduler's usable baseline, not free memory at runtime. Subtract DaemonSet requests and other scheduled workloads from allocatable before estimating application density. Linux and Windows pools require compatible images, OS-specific scheduling and security controls; do not assume Linux Cilium, seccomp or capabilities semantics apply to Windows. Validate supported combinations and maintain a Linux baseline unless Windows compatibility is demonstrated.

| Mechanism | Effect | Trap |
|---|---|---|
| nodeSelector / required affinity | Hard placement | Unsatisfiable rules cause Pending |
| preferred affinity | Scoring preference | Not guaranteed |
| taints / tolerations | Repel unmatched workloads | Toleration is permission, not attraction |
| Pod anti-affinity | Separate matching Pods | Can exhaust domains and prevent rollouts |
| topology spread | Limit skew across eligible domains | Missing domains and constraints can block placement |
| priority class | Scheduling and preemption priority | Can displace lower priority workloads |
| ResourceQuota | Namespace aggregate admission budget | Not a physical reservation |
| LimitRange | Default/min/max requests and limits | Defaults can alter HPA and placement |

Use three-zone placement only where supported; separate node pools by zone when predictable placement or storage topology requires it. A zone-spanning pool does not guarantee exact equal distribution. Confirm topology labels and available capacity. Dedicated nodes still share cluster privileges. Namespace boundaries need RBAC, quotas, admission and NetworkPolicy; they do not isolate mutually hostile arbitrary code by themselves.

### 2.4 Availability, drain and upgrades

```mermaid
sequenceDiagram
  participant O as Operator
  participant A as API server
  participant P as PDB and eviction
  participant K as Kubelet
  participant D as Deployment controller
  O->>A: Cordon approved node
  O->>A: Drain via eviction API
  A->>P: Evaluate disruption allowance
  alt Allowed
    A->>K: Terminate Pod with grace period
    A->>D: Observe missing replica
    D->>A: Create replacement
    K-->>A: Termination complete
  else Blocked
    P-->>O: Retry or stop, investigate
  end
  O->>A: Verify replacement Ready and financial invariants
  O->>A: Uncordon after maintenance
```

Cordon stops ordinary new scheduling, not existing work or all DaemonSets. Drain requests eviction, respecting PDB unless bypassed; mirror/static Pods and DaemonSets require special handling. Never normalize `--disable-eviction`, force deletion or deleting emptyDir data without a reviewed loss decision. PDB regulates certain voluntary evictions, not involuntary failures or Deployment rollout strategy. An unhealthy replica can reduce allowed disruptions; unhealthyPodEvictionPolicy is version-dependent and must be reviewed. For payment API, 6 replicas and minAvailable 5 give one healthy voluntary eviction allowance, not immunity to node loss. Check actual `disruptionsAllowed` and all affected workloads before drain. A blocked drain is a safety signal, not a reason to bypass policy.

Graceful termination: mark terminating, stop accepting work, allow endpoint propagation, drain requests, stop receiving broker messages, complete durable transactions and acknowledge only after commit; otherwise abandon or allow redelivery. preStop consumes the same termination grace period. Readiness should reflect ability to serve safely; liveness should detect unrecoverable local failure, not transient SQL outage. Startup probe protects slow initialization from liveness restart loops. Use bounded timeouts and test actual load-balancer behavior. An abrupt kill must still preserve idempotency.

```mermaid
sequenceDiagram
  participant P as Platform team
  participant A as AKS
  participant N as Surge nodes
  participant W as Workloads
  P->>A: Check supported versions, APIs, quota and maintenance
  A->>N: Provision upgrade capacity
  A->>W: Cordon and evict old nodes
  W-->>A: Replacement readiness and disruption status
  A->>A: Upgrade or replace node batch
  P->>W: Soak, reconcile and check SLO
  P->>A: Approve next batch or stop
```

V-REF R04–R06: AKS upgrade planning combines surge, PDB, drain timeout, soak time and maintenance windows. Platform-initiated upgrades can have different fallback behavior; retrieved documentation explicitly describes possible PDB override in some circumstances. Do not assume PDB is an absolute protection. Node OS image updates and Kubernetes version upgrades have distinct channels and cadence. Validate supported version skew and deprecated APIs against target release; upgrade staging first, then canary pool or cluster. Confirm control-plane and pool versions separately. Review add-on, CSI, CNI, admission webhook and client compatibility. Do not promise in-place Kubernetes downgrade; prefer validated roll-forward or parallel cluster replacement with compatible application artifacts. Maintenance windows are scheduling controls, not absolute guarantees against emergency platform maintenance.

### 2.5 Autoscaling control loops

```mermaid
flowchart LR
  M[CPU, request or queue metrics] --> H[HPA or KEDA managed HPA]
  H --> P[Desired Pods]
  P --> S[Scheduler]
  S -->|Unschedulable| C[Cluster autoscaler]
  C --> N[More nodes]
  N --> S
  V[VPA recommendations] --> R[Resource request review]
  R --> S
  P --> D[Bounded SQL and broker capacity]
  D --> M
```

HPA approximates desired replicas = ceil(current replicas × current metric / target metric), subject to tolerance, missing metrics, readiness and scaling behavior. CPU utilization uses requests as denominator; missing requests can prevent utilization calculation. KEDA observes external event metrics and may manage an HPA; avoid another independent HPA controlling the same target. Scale-to-zero applies only where event and platform support allows; keep latency-sensitive API warm. VPA recommendations change requests and therefore HPA denominator; avoid simultaneous unmanaged CPU-based vertical and horizontal feedback. Start VPA in recommendation-only mode. Cluster autoscaler reacts primarily to unschedulable Pods and node utilization/removability, not raw CPU pressure alone. It cannot fix impossible affinity or quota. Use stabilization, bounded step rates and cooldown as applicable. Autoscaling must remain constrained by SQL connection budgets, broker concurrency, storage IOPS, IP availability and budget.

### 2.6 Networking and ingress

```mermaid
flowchart LR
  U[Client] --> W[WAF]
  W --> A[APIM]
  A --> L[Internal gateway]
  L --> P[API Pods]
  P --> D[Private SQL path]
  P --> R[Redis private endpoint]
  P --> B[Service Bus private endpoint]
  P --> DNS[CoreDNS and private resolver]
  P --> F[Firewall approved egress]
  N[Nonprod] -. denied .-> P
```

V-REF R07–R10: Azure CNI Overlay allocates separate Pod address space with per-node blocks; plan nonoverlap with all connected networks and service CIDRs. Cilium provides policy enforcement on supported combinations; validate Windows and feature limitations. For external destinations Overlay generally translates source to node IP; target sees node rather than original Pod address, so enforce Pod policy and target identity separately. Node subnet NSGs must permit required cluster flows; do not blindly block Pod CIDR traffic. Review Azure Firewall, UDR, asymmetric routing, DNS resolver paths, SNAT destination tuple limits and approved Azure control-plane egress. NetworkPolicy is additive; both relevant ingress and egress must permit traffic, and implementation must enforce it. Standard NetworkPolicy is not an FQDN firewall. Test DNS UDP/TCP 53, actual CoreDNS labels, node-local DNS if used, and private endpoint addresses. Cilium-specific policy is a portability decision. Private ACR requires both registry and data endpoint DNS/connectivity where applicable.

| Ingress choice | Use | Constraint |
|---|---|---|
| Internal load balancer | Private L4 exposure | No application-aware WAF |
| Gateway API | Role-oriented L7 routing | Requires installed supported controller and CRDs |
| Ingress | Existing supported controller | API is stable but feature development shifts toward Gateway API |
| Application Gateway/WAF | Regional application ingress | Validate private backend and health probes |
| Front Door | Global public edge when justified | Validate origin restrictions and private origin support |
| APIM | API policies and identity | Not a substitute for transaction-local authorization |
| Service mesh | mTLS, traffic identity, telemetry when justified | Sidecar/ambient overhead, policy and certificate failure domains |

Do not stack every ingress product by default. For banking use an approved WAF/APIM path and internal gateway with explicit TLS trust. mTLS proves endpoint identity, not account entitlement. Network, identity and business authorization tests must be distinct.

### 2.7 Admission, supply chain and identity

```mermaid
flowchart TD
  R[Reviewed source] --> I[Signed digest, SBOM and provenance]
  I --> G[Approved Git manifest]
  G --> A[API authentication and authorization]
  A --> P[PSA and admission policies]
  P --> V[Independent signature verification]
  V --> K[Scheduler and kubelet]
  K --> W[Restricted Pod with workload identity]
  W --> D[Scoped data plane]
```

Use Restricted Pod Security Standards pinned to reviewed version, plus explicit non-root, RuntimeDefault seccomp, dropped capabilities and read-only filesystem where compatible. PSA does not require read-only root or verify signatures. ValidatingAdmissionPolicy CEL can enforce image digest syntax and approved repository, but cannot independently fetch and validate signature material. Use supported signature verifier/admission controller and a trust policy for exact signer, issuer, digest, provenance and revocation; test failure modes. V-REF R11: retrieved AKS Image Integrity documentation labels it preview; do not rely on it as a production-approved control. Azure Policy for AKS and Gatekeeper can enforce constraints; test audit versus deny, policy propagation, exemptions, webhook timeout, failurePolicy, replica availability and dependency outages. Fail-closed for mandatory controls with protected recovery path, narrowly scoped bootstrap exemptions and expiry. Avoid duplicate conflicting policy owners.

V-REF R12–R13: kubelet identity pulls images; application workload identity exchanges projected service-account token with Entra using exact issuer, subject and audience. ABAC-enabled registry requires repository reader roles rather than legacy AcrPull; verify repository conditions and pull identity. Pod label `azure.workload.identity/use: "true"` enables webhook injection. Do not grant runtime identity ARM deployment access. Key Vault CSI rotation updates mounted files when configured; application must reload and validate, environment variables do not automatically refresh. Prefer direct SDK token access when appropriate. Protect federation changes and monitor indirect privilege from Pod mutation. Contain compromise by stopping affected workload, revoking target permissions/federation, isolating network, preserving evidence and measuring actual denial; tokens already issued may persist until expiry or target revocation behavior takes effect.

### 2.8 Storage and recovery

Azure Disk CSI is typical block storage; topology and access mode constrain scheduling. Azure Files CSI provides shared file semantics where supported; assess SMB/NFS identity, locking, latency and protocol compatibility. RWO means one node, not necessarily one Pod; RWOP requires compatible CSI and versions. StorageClass `WaitForFirstConsumer` delays provisioning until placement; `Immediate` may bind in an unsuitable zone. Volume expansion requires driver support and filesystem handling; shrinking is not general-purpose. Retain reclaim policy and legal hold must be reviewed; Delete may remove underlying storage. emptyDir is lost when Pod is removed from node. Volume snapshots are not automatically application-consistent. Keep production SQL outside general-purpose Kubernetes storage unless separately justified; backup/restore SQL using database-native procedures and independently reconcile. V-REF R14: AKS Backup has prerequisites and policy/identity constraints; verify supported volume types, vault region and restore scope. GitOps reconstructs desired state, not financial data or all external identity and DNS bindings.

```mermaid
flowchart TD
  F[Regional failure] --> X[Fence old financial writer]
  X --> R[Restore or promote authoritative SQL]
  R --> V[Verify durable epoch and ledger consistency]
  V --> K[Reconstruct or activate recovery cluster]
  K --> I[Verify identity, DNS, private paths and image trust]
  I --> Q[Replay durable obligations idempotently]
  Q --> C[Independent reconciliation]
  C --> A[Independent traffic promotion approval]
```

## 03 — Capability comparison matrices

| Dimension | ACA | AKS | VMSS |
|---|---|---|---|
| General Kubernetes API | No | Yes | Self-managed if installed |
| Node management | Abstracted | Managed service with operator decisions | Guest ownership |
| Scheduling extensions | Limited | Rich | Custom |
| Workload policy | Platform features | Admission/RBAC/network policy | OS and agent policies |
| Rollout | Revisions | Deployment/GitOps/controllers | Image rollout |
| Cost model | Consumption or dedicated | Nodes, tier and operations | VMs and operations |
| Best fit | Stateless managed workloads | Justified orchestration | Guest compatibility |

| Isolation | Namespace | Dedicated pool | Separate cluster |
|---|---|---|---|
| Resource quotas | Yes | With namespace policy | Independent |
| Kernel sharing | Possible | Reduced across pools | Reduced across clusters |
| API/admission blast radius | Shared | Shared | Separate |
| Cost/operations | Lowest | Medium | Highest |
| Banking use | Same trust domain | Placement and resource separation | Environment or strong trust boundaries |

| Scaling mechanism | Signal | Changes | Failure mode |
|---|---|---|---|
| HPA | Resource/custom metrics | Replica count | Missing metrics or oscillation |
| KEDA | Event sources | HPA and activation | Broker identity or metric failure |
| VPA | Historical resource demand | Requests/recommendations | Restart or HPA interaction |
| Cluster autoscaler | Pending Pods and removability | Node count | Quota or constraints |

| Delivery tool | Strength | Trade-off |
|---|---|---|
| Flux | Pull reconciliation and Azure extension option | Controller trust, bootstrap and ownership |
| Argo CD | Application-centric UI and sync controls | Additional management surface |
| Helm | Parameterized package lifecycle | Template complexity and ownership |
| Kustomize | Overlay patches and composition | Patch drift and base compatibility |
| Direct CI apply | Simple lab | Drift and privileged push identity |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Workload requirement] --> B{ACA meets mandatory requirements?}
  B -->|Yes| C[Prefer ACA and benchmark]
  B -->|No| D{Kubernetes capability justified?}
  D -->|No| E[Evaluate App Service or VM]
  D -->|Yes| F{Isolation and operational staffing proven?}
  F -->|No| G[Resolve blockers]
  F -->|Yes| H[Private AKS pilot]
  H --> I{Measured security, recovery, cost gates pass?}
  I -->|No| G
  I -->|Yes| J[Independent approval]
```

For workload placement: use Deployment for continuous stateless API/relay/settlement; Job or CronJob for bounded reconciliation/reporting; StatefulSet only for stable identity and storage need, not automatic database HA. Prefer dedicated cluster when strong trust isolation is required. For scaling, use CPU only when correlated with service demand, queue age/backlog for workers, bounded replicas from SQL budget. If metrics unavailable, hold safe capacity and alert; do not silently scale down. For upgrade: reject unsupported target or incompatible API; preflight quota and PDB; run nonprod rehearsal; measure canary; stop on invariant violation; roll forward or replace cluster if downgrade unsupported.

Proposed weighted decision (1–5, subjective): mandatory gates first. Weights security .30, operability .25, orchestration .20, economics .15, portability .10. ACA scores 4,5,2,4,3 => 3.75; AKS 4,3,5,3,4 => 3.80. Difference is not meaningful without actual measurements; retain ACA default for workloads without specific Kubernetes needs.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository and ownership

```text
banking-platform/
  src/Payments.Api/  src/Outbox.Relay/  src/Settlement.Worker/
  src/Reconciliation.Job/  src/Reporting.Job/  tests/
  infra/bicep/modules/aks.bicep
  infra/bicep/roots/platform/  infra/bicep/roots/banking/
  infra/terraform-alternative/  # separate sandbox and backend
  deploy/base/  deploy/overlays/{dev,test,stage,prod,dr}/
  deploy/charts/  gitops/clusters/  policy/  evidence/
```

Bicep owns Azure cluster/network/identity resources; GitOps owns approved Kubernetes workload objects; platform controller owns its generated children. HPA owns replica scaling, so remove replica field from continually reconciled workloads or configure field ownership carefully. Do not let Terraform manage Bicep resources or GitOps fight direct CI apply. Separate grant pipeline from deploy pipeline; exact role IDs and conditions independently reviewed.

### 5.2 Bicep cluster module excerpt (P)

The following is an illustrative private AKS module, not validated. Existing approved node subnet, UAMI and DNS/network grants are prerequisites. API version and SKU are candidates to validate with provider schemas and region. This example uses Private Link based private API, not API server VNet integration; choose one reviewed approach. Configure VNet integration separately with delegated subnet and supported API properties. Add dedicated zonal pools, diagnostics, policy and backup via separately owned modules; do not deploy as-is to production.

```bicep
param name string
param location string = resourceGroup().location
param subnetId string
param identityId string
param kubernetesVersion string
param adminGroupIds array
param vmSize string
param podCidr string
param serviceCidr string
param dnsServiceIp string
resource aks 'Microsoft.ContainerService/managedClusters@2024-10-01' = {
  name: name
  location: location
  sku: { name: 'Base', tier: 'Standard' }
  identity: {
    type: 'UserAssigned'
    userAssignedIdentities: { '${identityId}': {} }
  }
  properties: {
    dnsPrefix: name
    kubernetesVersion: kubernetesVersion
    enableRBAC: true
    disableLocalAccounts: true
    aadProfile: { managed: true, enableAzureRBAC: true, adminGroupObjectIDs: adminGroupIds }
    apiServerAccessProfile: { enablePrivateCluster: true, enablePrivateClusterPublicFQDN: false }
    oidcIssuerProfile: { enabled: true }
    securityProfile: { workloadIdentity: { enabled: true } }
    networkProfile: {
      networkPlugin: 'azure'
      networkPluginMode: 'overlay'
      networkDataplane: 'cilium'
      podCidr: podCidr
      serviceCidr: serviceCidr
      dnsServiceIP: dnsServiceIp
      outboundType: 'userDefinedRouting'
    }
    agentPoolProfiles: [
      {
        name: 'system'
        count: 3
        vmSize: vmSize
        mode: 'System'
        osType: 'Linux'
        type: 'VirtualMachineScaleSets'
        vnetSubnetID: subnetId
        availabilityZones: ['1', '2', '3']
        nodeTaints: ['CriticalAddonsOnly=true:NoSchedule']
        maxPods: 50
        upgradeSettings: { maxSurge: '1' }
      }
    ]
  }
}
output clusterId string = aks.id
output issuer string = aks.properties.oidcIssuerProfile.issuerURL
```

User pool module contract: cluster name, pool name, subnet, zone list, VM size, min/max count, maxPods, labels, taints and surge. Use `Microsoft.ContainerService/managedClusters/agentPools` with independently reviewed supported API version. Validate required routes, outbound firewall rules, UAMI Network Contributor or narrower required grants, private DNS ownership, regional availability and quotas before ARM what-if and deployment. Do not grant Owner to simplify provisioning.

### 5.3 Independent Terraform laboratory (P)

```hcl
terraform {
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
  backend "azurerm" {}
}
provider "azurerm" { features {} }
variable "lab_resource_group" { type = string }
variable "location" { type = string }
variable "cluster_name" { type = string }
variable "vm_size" { type = string }
resource "azurerm_kubernetes_cluster" "lab" {
  name                = var.cluster_name
  location            = var.location
  resource_group_name = var.lab_resource_group
  dns_prefix          = var.cluster_name
  private_cluster_enabled = true
  oidc_issuer_enabled = true
  workload_identity_enabled = true
  default_node_pool {
    name = "system"
    node_count = 1
    vm_size = var.vm_size
  }
  identity { type = "SystemAssigned" }
}
```

This reduced sandbox illustrates provider ownership only; it does not implement production network/identity baseline. Bootstrap private backend separately with Entra access and locking, pin actual provider lock file, approved subscription and private agent. `terraform init -backend-config=...`, `terraform validate`, `terraform plan -out=lab.plan`, independent digest-bound approval, `terraform apply lab.plan`. Review destroy plan and apply only to owned sandbox; confirm residual disks/IPs/logs and charges. Never point this state at Bicep cluster.

### 5.4 Production workload base manifests (P)

Render image placeholder to an actual reviewed registry digest before applying. The API must implement probes and financial contract from preceding guides. All IDs, names and paths are synthetic. Namespace label version must be pinned to target minor rather than relying on latest in production.

```yaml
apiVersion: v1
kind: Namespace
metadata:
  name: payments
  labels:
    pod-security.kubernetes.io/enforce: restricted
    pod-security.kubernetes.io/audit: restricted
    pod-security.kubernetes.io/warn: restricted
---
apiVersion: v1
kind: ServiceAccount
metadata:
  name: payments-api
  namespace: payments
  annotations:
    azure.workload.identity/client-id: "REPLACE_WITH_APPROVED_CLIENT_ID"
automountServiceAccountToken: false
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: payments-api
  namespace: payments
spec:
  replicas: 6
  revisionHistoryLimit: 5
  minReadySeconds: 15
  progressDeadlineSeconds: 600
  strategy:
    type: RollingUpdate
    rollingUpdate:
      maxSurge: 2
      maxUnavailable: 0
  selector:
    matchLabels: {app: payments-api}
  template:
    metadata:
      labels:
        app: payments-api
        azure.workload.identity/use: "true"
    spec:
      serviceAccountName: payments-api
      terminationGracePeriodSeconds: 60
      nodeSelector: {kubernetes.io/os: linux, workload: api}
      tolerations:
        - {key: workload, operator: Equal, value: api, effect: NoSchedule}
      topologySpreadConstraints:
        - maxSkew: 1
          topologyKey: topology.kubernetes.io/zone
          whenUnsatisfiable: DoNotSchedule
          labelSelector:
            matchLabels: {app: payments-api}
        - maxSkew: 1
          topologyKey: kubernetes.io/hostname
          whenUnsatisfiable: ScheduleAnyway
          labelSelector:
            matchLabels: {app: payments-api}
      securityContext:
        runAsNonRoot: true
        runAsUser: 1654
        seccompProfile: {type: RuntimeDefault}
      containers:
        - name: api
          image: "REPLACE_WITH_APPROVED_IMAGE_DIGEST"
          ports: [{name: http, containerPort: 8080}]
          env:
            - {name: ASPNETCORE_HTTP_PORTS, value: "8080"}
          resources:
            requests: {cpu: 500m, memory: 1Gi, ephemeral-storage: 256Mi}
            limits: {cpu: "1", memory: 2Gi, ephemeral-storage: 1Gi}
          securityContext:
            allowPrivilegeEscalation: false
            readOnlyRootFilesystem: true
            capabilities: {drop: [ALL]}
          volumeMounts: [{name: tmp, mountPath: /tmp}]
          startupProbe:
            httpGet: {path: /health/live, port: http}
            periodSeconds: 5
            failureThreshold: 24
          readinessProbe:
            httpGet: {path: /health/ready, port: http}
            periodSeconds: 5
            failureThreshold: 2
          livenessProbe:
            httpGet: {path: /health/live, port: http}
            periodSeconds: 10
            failureThreshold: 3
      volumes:
        - name: tmp
          emptyDir: {sizeLimit: 128Mi}
---
apiVersion: v1
kind: Service
metadata: {name: payments-api, namespace: payments}
spec:
  selector: {app: payments-api}
  ports: [{port: 80, targetPort: http}]
---
apiVersion: policy/v1
kind: PodDisruptionBudget
metadata: {name: payments-api, namespace: payments}
spec:
  minAvailable: 5
  selector:
    matchLabels: {app: payments-api}
```

The fixed PDB is illustrative for six minimum replicas. At HPA max, it may permit too many disruptions; choose percentage or other target after availability analysis. DoNotSchedule topology can block replacements if a domain is unavailable: test degraded topology and define reviewed recovery procedure. Read-only root needs writable /tmp and any actual application paths. BFF data-protection keys need durable separately protected storage; do not silently store them in ephemeral filesystem. Workload federation needs explicit projected token injected by webhook; verify actual token volume even with default automount disabled.

### 5.5 Namespace guardrails and network policy

```yaml
apiVersion: v1
kind: ResourceQuota
metadata: {name: workload-budget, namespace: payments}
spec:
  hard:
    requests.cpu: "24"
    requests.memory: 48Gi
    limits.cpu: "48"
    limits.memory: 96Gi
    pods: "48"
---
apiVersion: v1
kind: LimitRange
metadata: {name: container-budget, namespace: payments}
spec:
  limits:
    - type: Container
      defaultRequest: {cpu: 250m, memory: 256Mi}
      default: {cpu: "1", memory: 1Gi}
      max: {cpu: "4", memory: 8Gi}
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: default-deny, namespace: payments}
spec:
  podSelector: {}
  policyTypes: [Ingress, Egress]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: allow-api-ingress, namespace: payments}
spec:
  podSelector:
    matchLabels: {app: payments-api}
  policyTypes: [Ingress]
  ingress:
    - from:
        - namespaceSelector:
            matchLabels: {kubernetes.io/metadata.name: approved-gateway}
          podSelector:
            matchLabels: {app: gateway}
      ports: [{protocol: TCP, port: 8080}]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: allow-dns, namespace: payments}
spec:
  podSelector: {}
  policyTypes: [Egress]
  egress:
    - to:
        - namespaceSelector:
            matchLabels: {kubernetes.io/metadata.name: kube-system}
          podSelector:
            matchLabels: {k8s-app: kube-dns}
      ports:
        - {protocol: UDP, port: 53}
        - {protocol: TCP, port: 53}
```

This deliberately blocks all other egress until approved rules are rendered. Inspect actual DNS/gateway labels and CNI behavior; do not assume this policy is sufficient for AKS token exchange or managed dependencies. Add narrowly scoped policies for private SQL, Redis, broker, Key Vault, telemetry and approved identity endpoints. IP-based policy must account for endpoint changes and CNI address translation. SQL MI may require additional service-specific ports depending on connection policy. Use firewall FQDN rules for approved external identity services where supported, not a broad Internet allow. Test allow and deny from the actual Pod identity and network. A timeout alone cannot prove policy enforcement: verify an allowed control path, DNS, effective routes, target auth, and policy telemetry.

### 5.6 Workload federation and target grants

```bicep
param identityName string
param issuer string
param namespace string
param serviceAccount string
param location string = resourceGroup().location
resource id 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' = {
  name: identityName
  location: location
}
resource fic 'Microsoft.ManagedIdentity/userAssignedIdentities/federatedIdentityCredentials@2023-01-31' = {
  parent: id
  name: 'aks-workload'
  properties: {
    issuer: issuer
    subject: 'system:serviceaccount:${namespace}:${serviceAccount}'
    audiences: ['api://AzureADTokenExchange']
  }
}
output clientId string = id.properties.clientId
output principalId string = id.properties.principalId
```

Grant pipeline separately assigns approved data-plane permissions. SQL grants are database principals and stored-procedure execution, not ARM roles. Entra database principal setup requires approved administrator and directory resolution; verify SQL MI support and compatibility. Reconciliation can read approved views and write evidence to separate append-only custody, never post ledger entries. Relay gets Service Bus Data Sender for specific entity where supported; settlement gets Data Receiver for its entity and scoped procedure execution. API gets only required Redis data access, not financial authority. Kubelet has registry pull role; builder has push rights; application identity has neither by default. Azure Monitor ingestion role is scoped to ingestion resource where applicable. Use Key Vault Secrets User only for actual required secrets and scope; avoid giving every workload vault-wide access. Test revoked and wrong identity at target, not only token issuance.

### 5.7 Restricted workload admission and policy lifecycle

```yaml
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicy
metadata: {name: approved-image-digest}
spec:
  failurePolicy: Fail
  matchConstraints:
    resourceRules:
      - apiGroups: [""]
        apiVersions: [v1]
        operations: [CREATE, UPDATE]
        resources: [pods, pods/ephemeralcontainers]
  validations:
    - expression: "object.spec.containers.all(c, c.image.matches('^banklab[.]azurecr[.]io/.+@sha256:[0-9a-f]{64}$'))"
      message: Approved registry and digest required
    - expression: "!has(object.spec.initContainers) || object.spec.initContainers.all(c, c.image.matches('^banklab[.]azurecr[.]io/.+@sha256:[0-9a-f]{64}$'))"
      message: Init image digest required
    - expression: "!has(object.spec.ephemeralContainers) || object.spec.ephemeralContainers.all(c, c.image.matches('^banklab[.]azurecr[.]io/.+@sha256:[0-9a-f]{64}$'))"
      message: Debug image digest required
---
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicyBinding
metadata: {name: approved-image-digest}
spec:
  policyName: approved-image-digest
  validationActions: [Deny]
  matchResources:
    namespaceSelector:
      matchLabels: {kubernetes.io/metadata.name: payments}
```

Requires Kubernetes version supporting stable ValidatingAdmissionPolicy; test CEL type checking and subresource matching in server dry-run. Substitute approved registry. This is syntax/location policy only. A correctly formatted unsigned digest must still be denied by the signature control. Choose a supported Sigstore policy-controller or Ratify/Gatekeeper integration following trust requirements; configure verifier trust roots, exact issuer/subject, repository mapping, attestation predicates, revocation and offline behavior. Neither installed CRDs nor a CI signature check alone establish admission enforcement. Test a signed approved image, unsigned image, signed wrong signer, altered digest, inaccessible registry, unavailable webhook and expired exemption. Protect exemption approval separately and never exempt financial invariants. Roll out Audit/Warn in staging before Deny; evaluate actual generated Pods, including Job and injected sidecars.

Example Gatekeeper policy-as-code workflow: version ConstraintTemplates and Constraints; unit-test positive and negative objects using the compatible gator tool; dry-run staging; observe audit findings; switch enforcement to deny after independent approval; reconcile exceptions with expiry. Do not deploy a duplicate policy if Azure Policy already owns the same constraint. Monitor admission latency and failure counts, webhook endpoints, certificates and availability. Runtime Defender findings trigger containment and new artifact release, not in-place package patching inside a running Pod.

### 5.8 Autoscaling and worker contracts

```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata: {name: payments-api, namespace: payments}
spec:
  scaleTargetRef: {apiVersion: apps/v1, kind: Deployment, name: payments-api}
  minReplicas: 6
  maxReplicas: 18
  metrics:
    - type: Resource
      resource:
        name: cpu
        target: {type: Utilization, averageUtilization: 65}
  behavior:
    scaleUp:
      stabilizationWindowSeconds: 0
      policies: [{type: Pods, value: 3, periodSeconds: 60}]
    scaleDown:
      stabilizationWindowSeconds: 300
      policies: [{type: Percent, value: 25, periodSeconds: 60}]
```

```yaml
apiVersion: keda.sh/v1alpha1
kind: TriggerAuthentication
metadata: {name: settlement-auth, namespace: workers}
spec:
  podIdentity:
    provider: azure-workload
    identityId: REPLACE_WITH_APPROVED_SCALER_CLIENT_ID
---
apiVersion: keda.sh/v1alpha1
kind: ScaledObject
metadata: {name: settlement, namespace: workers}
spec:
  scaleTargetRef: {name: settlement}
  minReplicaCount: 2
  maxReplicaCount: 12
  pollingInterval: 30
  cooldownPeriod: 300
  triggers:
    - type: azure-servicebus
      metadata:
        namespace: REPLACE_WITH_NAMESPACE
        queueName: settlement
        messageCount: "100"
      authenticationRef: {name: settlement-auth}
```

KEDA excerpt requires approved installed version, matching scaler identity configuration and required broker metrics permissions; validate exact CRD and authentication schema. Scaler identity is separate from worker receiver. With minReplicaCount 2, zero activation is not relevant. KEDA cooldown primarily governs scale to zero, whereas HPA behavior controls nonzero scaling. Do not install a competing HPA. Monitor queue age, not merely depth, and cap scaling by SQL budget. Use per-message lock renewal only within bounded processing; duplicate delivery remains possible. Receiver commits idempotent inbox and financial effect before completion. Outbox relay publishes stable message ID, marks sent after send and tolerates ambiguous send result. Broker deduplication is not a substitute for durable inbox. Job completion is not proof that every financial obligation is reconciled.

```yaml
apiVersion: batch/v1
kind: CronJob
metadata: {name: independent-reconciliation, namespace: assurance}
spec:
  schedule: "*/15 * * * *"
  timeZone: Etc/UTC
  concurrencyPolicy: Forbid
  startingDeadlineSeconds: 300
  successfulJobsHistoryLimit: 2
  failedJobsHistoryLimit: 3
  jobTemplate:
    spec:
      backoffLimit: 2
      activeDeadlineSeconds: 600
      ttlSecondsAfterFinished: 3600
      template:
        metadata:
          labels: {azure.workload.identity/use: "true"}
        spec:
          serviceAccountName: reconciliation
          restartPolicy: Never
          securityContext:
            runAsNonRoot: true
            runAsUser: 1654
            seccompProfile: {type: RuntimeDefault}
          containers:
            - name: reconciliation
              image: REPLACE_WITH_APPROVED_RECONCILIATION_DIGEST
              resources:
                requests: {cpu: 250m, memory: 256Mi}
                limits: {cpu: "1", memory: 1Gi}
              securityContext:
                allowPrivilegeEscalation: false
                capabilities: {drop: [ALL]}
                readOnlyRootFilesystem: true
```

Prerequisites: separate assurance namespace, restricted PSA, dedicated federation, approved read views, protected evidence sink, network policies and writable paths if required. CronJob scheduling is approximate; duplicate or missed executions are possible even with Forbid. Use unique reconciliation window ID, watermark, durable checkpoint and expected record set independent of posting projection. Reporting CronJob has separate identity and data minimization rules. Do not use Spot nodes for unique time-critical reconciliation capacity without proven on-demand fallback.

### 5.9 GitOps, Helm and Kustomize

```mermaid
sequenceDiagram
  participant CI as Trusted build
  participant G as Reviewed Git repository
  participant F as Flux or Argo CD
  participant A as Admission and API
  participant R as Independent reviewer
  CI->>G: Propose immutable digest and evidence reference
  R->>G: Approve environment promotion
  F->>G: Pull approved revision
  F->>A: Reconcile owned fields
  A-->>F: Admission and resource status
  F-->>R: Observed revision and health
  R->>R: Compare runtime digest, SLO and ledger evidence
```

Git is approved desired state, cluster is observed state, financial database is actual financial authority. GitOps drift correction can be hazardous during incident response: suspend only affected reconciliation with independent approval, record emergency change and reconcile Git before resuming. Use environment-scoped Git credentials, controller service accounts, repository branch protections, signed commits where required, bounded sync/prune and namespace restrictions. Never permit unreviewed changes in production path. Flux and Argo CD alternatives must not manage same object. Protect CRDs and namespace deletion; use separate infrastructure and application reconciliation. On fresh cluster restore, bootstrap controller and trust configuration independently; verify source authentication before sync.

```yaml
# deploy/overlays/prod/kustomization.yaml (excerpt)
apiVersion: kustomize.config.k8s.io/v1beta1
kind: Kustomization
resources:
  - ../../base
images:
  - name: REPLACE_WITH_APPROVED_IMAGE_DIGEST
    newName: banklab.azurecr.io/payments-api
    digest: sha256:REPLACE_WITH_64_HEX_DIGEST
```

Use actual base image name and rendered digest; placeholder intentionally prevents accidental release. Remove `replicas` from HPA-managed overlay if GitOps would reset it; first initialize ownership safely to avoid unintended scale-down. Helm chart fragment below illustrates values contract; never use unconstrained user values to bypass security.

```gotemplate
# templates/deployment.yaml excerpt, not full manifest
image: {{ required "approved image repository required" .Values.image.repository }}@{{ required "approved digest required" .Values.image.digest }}
resources:
  {{- toYaml .Values.resources | nindent 2 }}
```

Helm template output must be schema-validated and policy-tested; run `helm lint`, `helm template`, `kustomize build` or `kubectl kustomize`, compare rendered artifacts and use server-side dry-run with authorized cluster. Never assume `helm rollback` rolls back SQL migrations, external permissions or broker effects. A Helm hook can execute twice; migration identities and scripts must be idempotent and separately approved.

### 5.10 Progressive delivery and rollback contract

```mermaid
flowchart LR
  S[Signed stable digest] --> T[Stable Service]
  C[Signed candidate digest] --> U[Canary Service]
  G[Gateway weighted routes] --> T
  G --> U
  T --> D[(Same fenced SQL authority)]
  U --> D
  M[Metrics and independent reconciliation] --> A{Acceptance}
  A -->|Pass| P[Promote reviewed Git revision]
  A -->|Fail| B[Shift traffic back, preserve evidence]
```

Deployment rolling update controls replica replacement, not precise request weighting. Use supported Gateway API implementation or progressive delivery controller for canary weights; verify controller-specific status and actual traffic distribution. Blue-green needs double workload capacity plus terminating overlap, and cannot create two regional financial writers. For compatible release, expand schema first, deploy old/new compatible binaries, backfill idempotently, verify, then contract only after rollback window closes. Do not roll back to binary incompatible with current schema. Revert Git promotion, not just `kubectl rollout undo` while GitOps would restore the bad revision. In lab without GitOps, `rollout undo` is acceptable if prior digest remains trusted and schema compatible. Canary acceptance includes authorization denial, ledger conservation and independent reconciliation, not latency alone.

### 5.11 Controlled rollout and node drain laboratory protocol

Use a dedicated multi-node sandbox (kind for controller semantics; separately authorized AKS for real node/zone/identity tests). Pin versions, source and digest; set scope explicitly. Use Guide 08 HTTP fixture for pure rollout lab; it does not implement financial effects. Use full canonical banking implementation only when available and verified. No live customer data or production cluster. Start a synthetic workload generator on a separate client, collect baseline errors, latency, successful unique requests and, for full banking variant, independently reconciled transaction IDs. Validate image digest, security policy and dependencies before any maintenance.

```bash
set -euo pipefail
: "${LAB_CONTEXT:?set exact authorized sandbox context}"
: "${LAB_NODE:?set approved sandbox worker node}"
: "${APPROVED_DIGEST:?set verified registry image digest}"
[[ "$LAB_CONTEXT" == bank-aks-lab-* || "$LAB_CONTEXT" == kind-banklab ]]
[[ "$APPROVED_DIGEST" =~ @sha256:[0-9a-f]{64}$ ]]
k() { kubectl --context "$LAB_CONTEXT" "$@"; }
k cluster-info
k get nodes -L topology.kubernetes.io/zone,workload
k -n payments get deploy,pods,pdb -o wide
k -n payments rollout status deployment/payments-api --timeout=5m
# For direct-apply sandbox only; GitOps environment uses reviewed Git instead.
k -n payments set image deployment/payments-api api="$APPROVED_DIGEST"
k -n payments rollout status deployment/payments-api --timeout=10m
k -n payments get endpointslices
# Inspect affected workloads and independently authorize drain before continuing.
k get pods -A --field-selector "spec.nodeName=$LAB_NODE" -o wide
k get pdb -A
k cordon "$LAB_NODE"
# Do not force, bypass eviction or delete local data automatically.
k drain "$LAB_NODE" --ignore-daemonsets --timeout=5m
k -n payments rollout status deployment/payments-api --timeout=5m
k -n payments get pods,pdb -o wide
# After explicit maintenance verification and approval:
k uncordon "$LAB_NODE"
```

The context name guard is not security proof: independently verify subscription, cluster UID, node pool and authorized target. If drain blocks due to emptyDir (the example API has one), do not rerun blindly: inspect every affected emptyDir and confirm ephemeral scratch contains no durable state, obtain approval, then use `--delete-emptydir-data` only for that isolated node. If PDB blocks, stop and assess readiness, replacement capacity and topology; recover or uncordon after approval. Preserve partially drained state evidence. Never bypass PDB merely to meet a deadline. For deliberate negative PDB test, configure a separate test Deployment with minAvailable equal to healthy replicas and verify eviction refusal with bounded timeout; do not force deletion. Restore baseline PDB and confirm positive eviction path. For a controlled involuntary failure simulation, delete one test Pod only after checking capacity; observe recovery separately from eviction-based drain. Measure timestamps from first disruption to readiness and restored SLO, not only command duration.

### 5.12 AKS upgrade rehearsal and recovery commands

```bash
# Read-only discovery against explicitly authorized sandbox.
az account show --query '{subscription:id,tenant:tenantId}'
az aks get-upgrades -g "$LAB_RG" -n "$LAB_AKS" -o table
az aks nodepool list -g "$LAB_RG" --cluster-name "$LAB_AKS" -o table
az aks show -g "$LAB_RG" -n "$LAB_AKS" --query '{version:kubernetesVersion,auto:autoUpgradeProfile}'
# After independent approval, confirm exact target version and supported CLI flags.
# az aks upgrade -g "$LAB_RG" -n "$LAB_AKS" --kubernetes-version "$TARGET_VERSION" --control-plane-only
# az aks nodepool upgrade -g "$LAB_RG" --cluster-name "$LAB_AKS" -n "$POOL" --kubernetes-version "$TARGET_VERSION"
# az aks nodepool upgrade -g "$LAB_RG" --cluster-name "$LAB_AKS" -n "$POOL" --node-image-only
```

Commented commands are intentionally not auto-executed. Select supported version progression using actual service results and current version-skew policy. Inspect deprecated API use via audit logs, manifest scanning and target-cluster server dry-run. Check PDB, surge quota, node subnet and Overlay blocks, zones, disks, webhook endpoints, registry and egress. Upgrade one controlled pool/batch, soak, verify control-plane and node versions, all workloads, actual image digests, telemetry, identity and financial invariants. Stop on SLO or invariant failure. Azure-managed upgrade may continue after client disconnect; inspect operation status rather than immediately retrying. If blocked, diagnose PDB or provisioning; don't override safety gates. A supported replacement cluster can reconstruct workloads from Git and approved IaC, restore external data separately and shift traffic only after writer fencing. Validate actual maintenance configuration and supported channel names at execution.

### 5.13 ASP.NET Core and financial workload integration (P)

Use C# 14/.NET 10 locked SDK and dependencies from Guide 07, ASP.NET Core Kestrel on 8080, deterministic WorkloadIdentityCredential in AKS, EF Core SQL Server provider with approved Entra connectivity. Do not use developer credentials fallback in production. The following health/limiter excerpt belongs in the canonical API; it is not a full Program.cs or payment implementation.

```csharp
using Microsoft.AspNetCore.Diagnostics.HealthChecks;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Extensions.Diagnostics.HealthChecks;
using System.Threading.RateLimiting;

var builder = WebApplication.CreateBuilder(args);
builder.Services.AddHealthChecks()
    .AddCheck("process", () => HealthCheckResult.Healthy(), tags: ["live"]);
// Register an actual bounded readiness check separately; it must prove safe
// ability to accept work, not perform writes or unbounded dependency polling.
builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode = StatusCodes.Status429TooManyRequests;
    options.GlobalLimiter = PartitionedRateLimiter.Create<HttpContext, string>(_ =>
        RateLimitPartition.GetConcurrencyLimiter("global", _ => new()
        {
            PermitLimit = 40, QueueLimit = 0,
            QueueProcessingOrder = QueueProcessingOrder.OldestFirst
        }));
});
builder.Services.Configure<HostOptions>(o =>
    o.ShutdownTimeout = TimeSpan.FromSeconds(45));
var app = builder.Build();
app.MapHealthChecks("/health/live", new HealthCheckOptions
{
    Predicate = r => r.Tags.Contains("live")
}).DisableRateLimiting();
// Readiness endpoint intentionally omitted until a real readiness check is
// registered. Do not deploy the full production manifest with this excerpt.
app.UseRateLimiter();
app.Run();
```

Health endpoint should not expose secrets or topology. If process-only local fixture is used, label it synthetic. Separate tenant-aware rate limiting and fair admission after authentication; global limiter bounds per-replica work, not aggregate database concurrency. Use async I/O, cancellation and bounded connection pools, but cancellation after an ambiguous commit does not prove rollback. Retry with same tenant-scoped idempotency key, query durable result, and independently reconcile. Redis connection multiplexer and Service Bus clients are long-lived; use deterministic credential and token renewal. SQL connection pool is per process and connection string/auth configuration; count old and new Pods during rollout. EF Core DbContext pooling is separate from physical connections. Service Bus processor concurrency and prefetch must respect locks and downstream capacity. Stop accepting new messages on cancellation; finish or abandon safely. Do not acknowledge before durable commit. Workload identity token exchange and Azure SDK client versions need compilation and actual cloud tests.

Testcontainers/xUnit integration contract: start isolated pinned SQL Server fixture on supported architecture, apply canonical migrations with migration identity, seed synthetic actors and tenant accounts, invoke API using test auth handler only in test environment, issue duplicate and conflicting requests concurrently, verify one effect and maker/checker denial via independent SQL reader. Use Redis fixture for cache miss and stale value tests; use approved Service Bus emulator where compatible or deterministic in-memory messaging contract fixture, then separately test actual Service Bus lock/redelivery/identity behavior. Local SQL container does not prove SQL MI Entra compatibility. Never embed production secrets in fixture. Use xUnit collection fixtures and dispose resources even after failure.

### 5.14 Storage and observability examples

```yaml
apiVersion: storage.k8s.io/v1
kind: StorageClass
metadata: {name: bank-lab-disk}
provisioner: disk.csi.azure.com
parameters:
  skuName: Premium_LRS
reclaimPolicy: Retain
allowVolumeExpansion: true
volumeBindingMode: WaitForFirstConsumer
---
apiVersion: v1
kind: PersistentVolumeClaim
metadata: {name: synthetic-report-workspace, namespace: assurance}
spec:
  storageClassName: bank-lab-disk
  accessModes: [ReadWriteOnce]
  resources:
    requests: {storage: 32Gi}
```

Azure-specific fixture; check driver, supported SKU, zone, permissions and actual expansion behavior. Retain means manual cleanup, not indefinite free storage. Separate scratch from immutable evidence and financial SQL. Use Azure Files only when shared file semantics required and tested. Backup configuration and eligible volumes with approved supported mechanism; independent restore drill must verify application consistency and evidence retention.

Prometheus alert expressions (adapt metric labels and scrape availability):

```promql
sum by (namespace, pod) (rate(container_cpu_cfs_throttled_periods_total{container!=""}[5m]))
/
clamp_min(sum by (namespace, pod) (rate(container_cpu_cfs_periods_total{container!=""}[5m])), 1e-9)
```

```promql
kube_deployment_status_replicas_available{namespace="payments"}
< kube_deployment_spec_replicas{namespace="payments"}
```

Metrics depend on exporter and runtime; confirm existence, semantics and cardinality. Use Azure Monitor Container Insights for inventory/logs and managed Prometheus for metrics, Grafana dashboards with scoped access, OpenTelemetry ASP.NET Core/HTTP/SQL traces and Application Insights via approved exporter. Avoid duplicate ingestion. Correlate deployment UID, digest, trace ID and opaque transaction reference without logging tokens, account numbers or personal data. Control-plane diagnostics and Kubernetes audit logs need explicit supported configuration and protected sink. Collect audit independently from application stdout; log retention and access controls are separate. Alert on telemetry gaps, not just failures.

### 5.15 CI/CD and independent evidence

GitHub Actions workflow concept: untrusted PR job runs lint, scan, unit and rendered YAML policy tests without cloud credentials; trusted branch build signs approved digest; promotion job uses protected environment, pinned action commit SHAs, OIDC `id-token: write` and minimum `contents: read`; private runner resolves private cluster and ACR; independently reviewed Git commit updates environment overlay; GitOps reconciles. Azure DevOps alternative uses workload identity federation service connection, protected environments, checks and private agent; avoid long-lived kubeconfig or client secret. Pin tools and actions to verified versions; never run untrusted code on privileged persistent runner. Separate build, grant, deployment and assurance roles. Evidence collector records git revision, digest/index and platform manifest, signatures, SBOM, admission results, target cluster UID and namespace, observed runtime digest, policy version, test results, time, identity, raw artifact hash and independent reviewer. Store in protected append-only/immutable evidence location according to retention and legal hold. Do not publish tokens or sensitive logs.

### 5.16 Integrated laboratory workbook

All expected outcomes below are hypotheses, not executed results. Common prerequisites: approved sandbox, pinned tools and artifacts, private access where Azure is involved, synthetic data, a budget and cleanup owner. Save redacted raw outputs and timestamps, including failures. Restore changes after each exercise; delete only owned resources after retention approval.

| ID | Procedure | Acceptance evidence |
|---|---|---|
| L01 | Compare ACA and AKS workload requirements and mandatory gates | Signed decision matrix and unresolved constraints |
| L02 | Render Bicep and what-if against sandbox | Scope, API version, reviewed change set |
| L03 | Provision private AKS via approved pipeline | API reachable from private agent, denied elsewhere |
| L04 | Verify Entra access, disabled local accounts and emergency recovery | Allowed and denied operations with principal IDs |
| L05 | Compare system and user pools and OS labels | Actual placement and system isolation |
| L06 | Measure allocatable and DaemonSet overhead | Node inventory and density worksheet |
| L07 | Apply topology spread and inspect placement | Zone skew and insufficient-domain test |
| L08 | Apply taints and required node affinity | Expected Pending and recovery |
| L09 | Test quotas and LimitRanges in isolated namespace | Admission refusal and accepted control |
| L10 | Test priority and preemption with low-priority synthetic Pods | Scheduling events and protected baseline |
| L11 | Deploy restricted API and Service | Ready endpoints and verified image IDs |
| L12 | Run baseline load and capture latency and reconciliation | Raw client and independent ledger evidence |
| L13 | Roll candidate digest with maxUnavailable zero | Ready replicas, surge peak, request outcomes |
| L14 | Cordon one approved node | New workload avoids node |
| L15 | Drain using eviction, with reviewed ephemeral data | Eviction events and rescheduled Pods |
| L16 | Set test PDB to disallow eviction and attempt bounded drain | Refusal; no bypass; restore policy |
| L17 | Delete one test Pod with sufficient headroom | Recovery timeline; distinguish involuntary loss |
| L18 | Exercise SIGTERM during requests and broker processing | Commit/ack timing, duplicate safety |
| L19 | Roll back compatible artifact in direct-apply sandbox | Prior digest, schema compatibility, reconciled work |
| L20 | Review AKS upgrade targets and deprecated APIs | Target compatibility report |
| L21 | Rehearse approved upgrade in staging | Version, surge, drain, soak and invariant evidence |
| L22 | Rehearse node image update and maintenance configuration | Node image IDs, patch status |
| L23 | Trigger HPA using bounded synthetic load | Metrics, desired/actual replicas, SLO |
| L24 | Evaluate VPA recommendations without mutating requests | Recommendation versus observed resource data |
| L25 | Create feasible Pending Pods to trigger node scaling | Node readiness and scheduling delay |
| L26 | Trigger KEDA with synthetic queue backlog | Queue age, processing rate and cap |
| L27 | Limit SQL concurrency while load increases | Admission rejects, no pool exhaustion |
| L28 | Exercise bounded CPU throttling and memory pressure | cgroup/metrics and OOM events |
| L29 | Check Overlay blocks and node subnet surge capacity | IPAM calculation and actual allocations |
| L30 | Apply default-deny and approved DNS rules | Allowed and denied probes |
| L31 | Test private SQL, Redis, Vault, Bus and ACR paths | DNS, route, TLS, target auth and denial |
| L32 | Verify internal gateway and weighted canary | Actual traffic distribution and TLS |
| L33 | Test workload federation with wrong service account | Target denial and valid control |
| L34 | Test registry pull identity and repository boundaries | Successful pull and denied unrelated repo |
| L35 | Test restricted PSA and digest CEL policy | Privileged and tagged images refused |
| L36 | Test signature verifier and its outage behavior | Signed/unsigned/wrong signer cases |
| L37 | Rehearse expiring exception and policy recovery | Independent approval and restored enforcement |
| L38 | Mount and rotate Key Vault CSI test secret | File update and safe app reload |
| L39 | Provision/expand synthetic CSI volume | Topology, capacity and observed filesystem |
| L40 | Restore synthetic volume and separately restore SQL | Checksums and reconciliation |
| L41 | Render Helm and Kustomize and validate output | Render hashes and schema/admission results |
| L42 | Configure one GitOps controller and observe drift | Reconciliation status and scope |
| L43 | Exercise controlled GitOps suspension and resume | Approved emergency change and Git convergence |
| L44 | Verify Prometheus, logs and OTel correlation | Trace, metrics, audit receipt and redaction |
| L45 | Simulate image pull or DNS failure in isolated namespace | Diagnosis and bounded recovery |
| L46 | Test Terraform-owned alternative and reviewed cleanup | State lock, plan hash, residual inventory |
| L47 | Rehearse cluster reconstruction without promoting writer | Recovery timings and identity/network checks |
| L48 | Rehearse regional writer fencing and replay with synthetic data | Exclusive epoch, reconciled journal, measured RPO |
| L49 | Measure cluster costs and compare ACA baseline | Actual allocated costs and reconciled TPS |
| L50 | Integrated rollout/drain acceptance exercise | Complete evidence manifest and independent disposition |

## 06 — Enterprise banking scenarios

### 6.1 Payment API peak during a node drain

A maintenance request coincides with a peak of 1,200 HTTP requests/s. The operator checks SLO burn, healthy endpoints, actual PDB allowance, headroom by zone, admission health and downstream budgets. At six replicas with minAvailable five, only one voluntary eviction is permitted while all six healthy; a node hosting two API replicas cannot drain both immediately. Replacements need eligible capacity. Cordon and drain one node, observe replacement readiness and traffic propagation, verify independently reconciled unique transaction IDs and then proceed. If latency or error budget exceeds approved threshold, stop further evictions, recover capacity, preserve evidence. Do not reduce PDB merely to complete maintenance.

### 6.2 Broker lock expires during shutdown

Worker commits financial effect, but its message lock expires before acknowledgement. Service Bus redelivers. Replacement worker checks durable inbox with unique tenant/message key inside the same transaction, reads existing result and completes without reposting. Outbox relay can also publish twice after an ambiguous send; stable message ID and consumer inbox handle it. Kubernetes replacement cannot make messaging exactly once. Reconcile expected instructions against committed debit/credit and independent settlement simulator. Record one financial effect despite two deliveries.

### 6.3 Upgrade and incompatible schema

A candidate binary introduces a required column while old replicas remain. Use expand-contract: nullable/additive schema first, compatible binaries, idempotent backfill, validation, then contract after rollback period. Dedicated migration principal, explicit change approval and backup. Canary traffic must use same fenced SQL authority. If candidate fails, shift traffic and revert Git digest only if old binary remains compatible. Database rollback may destroy committed work; use reviewed repair/roll-forward instead. Kubernetes rollout status is not schema compatibility evidence.

### 6.4 Admission webhook outage

New Pods cannot be admitted while signature verification is unavailable. Existing healthy Pods may continue serving but scale and recovery are impaired. Protect verifier replicas across zones and independent capacity, monitor timeout and certificates, prewarm necessary images. Incident commander assesses existing capacity and registry/identity health. Restore mandatory policy through protected bootstrap path; no broad fail-open. A time-limited exemption requires scoped risk approval, exact digest and alternative verification; never waive mandatory legal or financial invariants. Verify refusal of unsigned image after recovery.

### 6.5 Regional failover with ambiguous commits

Primary region becomes unreachable. Do not promote DR just because DNS changed. Establish durable exclusive writer fencing in the authoritative data layer and demonstrate old writer cannot commit; if impossible, suspend new writes. Determine last recoverable committed position and ambiguous requests. Restore/promote SQL, validate ledger, activate workload identities and private paths, replay durable outbox/inbox idempotently, independently reconcile against expected instructions and external settlement. Approve traffic only after measured data-loss and business acceptance. DNS TTL and existing connections may retain old routes; authority guard must remain valid. Redis is disposable derived cache and must rebuild from authoritative records.

### 6.6 Tenant and identity isolation incident

A compromised nonprod Pod attempts production SQL and broker access. Separate subscription, cluster, routing domain, DNS and Entra target permissions should deny. Capture permitted control path and denied operations, isolate compromised workload, remove target grants and federation as approved, check token validity window and audit. A Pod namespace alone is not tenant authorization. Application SQL procedure must reject cross-tenant and same maker/checker even for otherwise valid runtime token. Independent security and financial teams assess actual effects.

## 07 — Performance, security and operations

### 7.1 Capacity worksheet (P, illustrative)

Assume a user node has 8 vCPU and 32 GiB. Actual allocatable discovered from API is assumed 7 CPU and 28 GiB; DaemonSet requests 0.5 CPU/2 GiB; additional headroom 0.5 CPU/2 GiB. Effective 6 CPU/24 GiB. API Pod request 500m/1 GiB, application slot cap 45. CPU density floor(6/0.5)=12; memory density floor(24/1)=24; slot density 45. Homogeneous upper bound 12 Pods per node. Mixed workloads require vector bin packing across CPU, memory, storage, topology and extended resources. A 2 CPU/4 GiB worker consumes four API CPU slots. Actual requests of init containers and Pod overhead matter. Limits affect runtime but requests drive ordinary scheduling.

Peak CPU demand = 1,200 requests/s × 4 ms CPU/request = 4.8 CPU. At 0.5 CPU effective per replica × 65% target = 0.325 CPU, need ceil(4.8/0.325)=15 replicas. Six warm replicas cover only 487.5 requests/s in this model; if peak can arrive faster than scale-out, raise minimum or shed load. For strict one-zone loss with equal three-zone allocation, 8 replicas/zone =24 total leaves 16 survivors. At 15 steady replicas and maxSurge 25%, ceil(15×.25)=4 extra, plus three terminating overlap =22. With 24 resilient baseline, surge six plus three overlap =33. Check that remaining zones can schedule peak and do not assume all planned surge arrives instantly. HPA max 18 in example manifest is a teaching fixture, insufficient for this strict zone-loss target; production sizing must change only after SQL and node capacity validation. This explicitly identifies a design gap rather than claiming readiness.

### 7.2 Node upgrade and IP budget

Assume six system nodes and 30 user nodes maximum, user upgrade surge 20% =6 and system surge one, plus four repair/growth nodes: peak 47. At 8 vCPU per node (simplified same family), 376 vCPU required; 400 quota leaves 24, only 6% headroom. Proposed 20% reserve requires ceil(376/.8)=470 vCPU quota. Quota is not a reservation or regional capacity guarantee. For separate pools, evaluate each family and regional total separately. Overlay /18 yields 2^(24-18)=64 per-node /24 blocks; 47 occupied leaves 17. Node subnet /25 gives 128-5=123 ordinary addresses before other services; reserve private endpoint and LB addresses where relevant. Pod CIDR and service CIDR must not overlap VNet, peers or hybrid routes. Example only: node subnet 10.40.5.0/24 (ADR-CLOUD-004), overlay 172.20.0.0/18 and service 172.21.0.0/20, subject to enterprise IPAM. No claim of actual availability.

### 7.3 Disruption and rollout math

For healthy six replicas and minAvailable five, one disruption allowed. With one already unavailable, zero allowed. Percentage `maxUnavailable` for PDB rounds up; 25% of 7 rounds to 2, not 1. Deployment rollingUpdate percentage maxUnavailable rounds down, maxSurge rounds up. They are different mechanisms. For 15 desired, 25% surge and 0 unavailable, up to 19 nonterminating Pods; terminating Pods can add temporary overhead. If max node drain duration 5 min, provisioning 4 min and soak 2 min, serial batch ideal 11 min. Six batches ≈66 min under simple sequential assumption; actual overlap, quota, PDB and provider timing dominate. Measure actual, not promise a fixed maintenance duration.

### 7.4 Autoscaling, queues and downstream limits

HPA example: 6 replicas at 90% CPU target 65% => ceil(6×90/65)=9 before stabilization and constraints. Scale delay 30s metrics + 15s controller + 120s node provisioning + 20s pull + 15s readiness =200s illustrative upper sequential estimate; actual overlap and tails vary. At arrivals 1,200/s and initial capacity 500/s, potential excess work 140,000 over 200s; unbounded in-memory queue is unacceptable. Rate limit, shed with 429/503 as appropriate, retry with jitter and idempotency; bounded durable queue only for accepted obligations. Little's Law: 600/s × 0.08s mean response =48 concurrent requests. Do not substitute p99 for mean in Little's Law.

SQL pool budget: server approved concurrent connection envelope 300, reserve 60 for ops/reconciliation/migrations, leaving 240. API max 18 + 5 surge + 3 terminating =26 processes × 6 pool cap =156; settlement 12 + 3 surge + 2 terminating =17 ×4=68; relay 4×4=16; total 240. No remaining headroom; revise caps or allocate extra reserve, and count distinct connection strings. Raising API max to 24 for zone loss makes this budget fail unless revised. EF Core context pooling does not reduce SQL connection pool cap. Actual useful DB concurrency may be much lower; benchmark transaction log and lock waits.

Queue recovery: 30,000 messages, 100 arrivals/s, 12 workers ×20 completions/s =240/s but SQL cap 180/s => net 80/s, recovery 375s (6.25 min) excluding startup/retries. With SQL degraded to 90/s, backlog grows 10/s regardless of more workers. Monitor oldest age and redelivery, not only count. Set Service Bus processor concurrency per worker from measured service time and DB capacity. Redis outage fallback must be bounded and never use stale cache as financial authority.

### 7.5 Storage, image and recovery calculations

At 4 KiB random IO and 5,000 IOPS, theoretical throughput 19.53 MiB/s; at 256 KiB and 5,000 IOPS, 1,250 MiB/s theoretical but disk/VM throughput cap dominates. Actual bound min(IOPS×size, disk bandwidth, VM bandwidth). For synthetic 200 GiB volume restore at effective 100 MiB/s, lower bound 2,048s =34.13min, excluding provisioning, replay and verification. Volume snapshot does not equal SQL recovery. Example RTO: detect 3 min + decision/fencing 7 + SQL restore 25 + cluster readiness 10 + replay/reconcile 12 + approval 3 =60min sequential; target 45min would fail. RPO example latest confirmed durable recovery point 12:02 and failure 12:05 => 3 min potential loss interval, not proof of number of lost transactions. Verify committed journal and independent source. RPO zero claim requires actual data and replication evidence.

Image pull: 120 MiB compressed over effective 80 Mbit/s =12.58s transfer lower bound. Ten cold nodes share 400 Mbit/s effective aggregate link => 25.17s aggregate bound before unpack/auth. Cache cannot be assumed after node replacement. CPU throttled periods ratio measures periods with throttling, not fraction of CPU time lost. Memory requests are scheduling hints, limits can trigger OOM; node eviction can occur independently. Monitor working set, RSS, managed heap, GC pauses and native memory; use `dotnet-counters`, `dotnet-trace`, `dotnet-dump` in authorized isolated workloads with protected dumps and resource overhead considerations.

### 7.6 Availability and SLOs

Illustrative 30-day SLO 99.95% gives 21.6 minutes unavailability. At 3 million eligible requests, error budget 1,500 failed requests; define eligible denominator and treatment of rejected overload and invalid clients. Request SLO and time-based SLO are different. Two independent serial dependencies at 99.95% each yield 99.900025%; correlated zone, DNS, identity and operator failures violate independence. Three zones do not guarantee availability without spare capacity and dependent service resilience. Track payment acceptance latency p95/p99, unique authorized commit ratio, settlement age, reconciliation mismatch count, availability, saturation and telemetry receipt. Financial mismatch is a hard stop irrespective of error budget. For 99.9% target, observed 2% failure implies burn rate 20×. Use multi-window alerts and independent invariant alarms; do not page solely on individual Pod restarts.

### 7.7 FinOps and unit economics (P)

| Monthly cost item | Assumption | SGD |
|---|---|---:|
| System nodes | 3 × 730h × .16 | 350.40 |
| User nodes | 9 × 730h × .22 | 1,445.40 |
| AKS tier | Hypothetical | 140.00 |
| Private networking and ingress | Allocation | 480.00 |
| Storage and backup | Allocation | 230.00 |
| Metrics, logs and traces | Allocation | 420.00 |
| ACR and artifact transfer | Allocation | 100.00 |
| Platform operations | 40h × 80 | 3,200.00 |
| Total | Excludes SQL/Redis/Bus, DR, tax | 6,365.80 |

At 3 million independently reconciled transactions, cluster cost per transaction = SGD 0.00212193. Do not use raw HTTP requests as denominator. Compare ACA with same security, staffing, availability and workload parity, not node bill alone. Allocate shared system nodes by agreed CPU/memory request or measured usage weighting; reconcile allocated total to actual invoice and retain unattributed cost. Example 60% payments/30% settlement/10% assurance of 1,445.40 user node cost => 867.24/433.62/144.54. Upgrade surge 6 nodes × .22/h × 2h = 2.64 incremental compute, excluding overhead. Overprovision 3 idle nodes for 730h × .22 = 481.80/month; compare against measured failure capacity and SLO value, not eliminate safety headroom blindly. Savings plans and reservations are billing commitments, capacity reservations address capacity subject to conditions; evaluate separately. Spot nodes are interruptible, only use for retryable workloads with fallback and no sole financial critical capacity. No live quote obtained.

### 7.8 Operational diagnostic runbooks

| Symptom | First evidence | Safe resolution path |
|---|---|---|
| Pending | describe Pod, events, requests, quota, taints, topology | Correct feasible placement or approved capacity |
| CrashLoopBackOff | logs --previous, exit code, probes | Fix config or compatible image, not repeated restarts |
| ImagePullBackOff | events, digest, registry DNS/TLS and kubelet role | Restore approved path or role, never broad admin secret |
| OOMKilled | last state, memory limit, working set, GC | Measure leaks/native buffers, resize with capacity review |
| Failed readiness | endpoint conditions, actual health semantics | Restore dependency or shed; don't fake green |
| DNS failure | CoreDNS endpoints, policies, resolver forwarding | Restore allowed DNS and private zone links |
| Network denial | source/destination selectors, CNI telemetry, routes | Approved minimal rule, test deny remains |
| Storage attachment | PVC/PV events, zone, CSI logs, access mode | Recover topology/attachment with data owner |
| Node pressure | conditions, eviction events, ephemeral storage | Cordon as approved, free/replace capacity |
| Failed upgrade | AKS operation, PDB, quota, surge and events | Stop further changes, resolve blockage, roll forward |
| Control-plane unavailable | private DNS/API path and Azure health | Preserve running workloads, no blind cluster rebuild |
| Admission failures | webhook endpoints, certs, latency, policy version | Restore verifier; protected scoped recovery |

Read-only first: `kubectl --context "$LAB_CONTEXT" get events -A --sort-by=.metadata.creationTimestamp`, `describe pod`, `logs --previous`, `top pod` (metrics provider required), `get endpointslices`, `auth can-i` under actual test identity, `get nodes -o wide`. Do not use privileged debug Pod without separate authorization. If packet capture required, limit to approved synthetic traffic and protect capture. Incident timeline records detection, scope, containment, evidence, recovery, financial verification and risk decision. Avoid secrets in logs or dumps. Monitor control-plane API error rate, etcd-related symptoms exposed by provider, scheduler latency, node Ready, Pod availability, DNS and admission failure, queue age and reconciliation lag. Assign on-call owner for each alert.

## 08 — Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred pattern |
|---|---|---|
| AKS for every container | Unnecessary platform cost and operational surface | ACA unless orchestration justified |
| Shared prod/nonprod cluster | Common administration and failure blast radius | Separate governed environment boundaries |
| PDB treated as HA | Does not prevent node failure or all platform actions | Capacity, topology, tests and PDB |
| Force drain by default | Bypasses intended safety | Eviction, bounded timeout, diagnose |
| HPA without downstream cap | Database overload and retries | Joint budgets and admission |
| Multiple scaling owners | Oscillation and drift | One owner per target field |
| CPU limits interpreted as reserved CPU | Scheduling based on requests | Measure actual service demand |
| Broad DNS/egress allow | Weak network boundary | Explicit approved destinations and telemetry |
| Namespace as hard tenant boundary | Shared kernel/API risks | Dedicated cluster for hostile trust domains |
| Tag-only release | Artifact changes without review | Signed digest and runtime verification |
| Digest regex as signature check | Unsigned digest still valid syntax | Independent trust verifier |
| Broad fail-open admission | Recovery bypass becomes vulnerability | HA policy, controlled scoped recovery |
| Runtime identity pulls/pushes images | Unnecessary privilege | Distinct kubelet/build/runtime identities |
| GitOps and CI both mutate | Reconciliation conflict | Explicit field ownership |
| GitOps as database backup | Git lacks financial data | Native SQL backup and independent restore |
| Replica readiness as financial correctness | Duplicate/unauthorized effects possible | Independent invariant tests |
| DNS failover as fencing | Old writers may remain active | Durable target-enforced exclusive epoch |
| Spot-only critical workers | Unbounded interruption risk | On-demand baseline and tested fallback |
| Cost per request only | Rewards dropped/duplicate work | Cost per independently reconciled transaction |

## 09 — Testing and validation

### 9.1 Controlled benchmark methodology

Reuse Guide 06 two-track experiment: HTTP fixture isolates compute/rollout mechanics; full canonical banking API proves financial contracts. Pin source, SDK, image digest, region/SKU, node pools, dependency tiers, test data, network, auth, client capacity, telemetry sampling and test duration. Repeat each stage at least three times as a proposed protocol; report distributions and raw samples, not best result. Warm up, steady baseline, peak, burst, rollout, drain, scale-out, failure and soak. Use k6 constant-arrival-rate with adequate VUs and record dropped iterations (not successful work). Separate latency for accepted, rejected and failed requests; use independent reconciliation denominator. Stop on invariant violation, unapproved cost or sustained error burn. Compare ACA candidate under equivalent workload and security, not against unsecured lab.

```javascript
// k6 read-only synthetic probe; full payment scenario requires canonical test client.
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { baseline: { executor: 'constant-arrival-rate', rate: 50,
    timeUnit: '1s', duration: '2m', preAllocatedVUs: 20, maxVUs: 100 } },
  thresholds: { http_req_failed: ['rate<0.001'], http_req_duration: ['p(95)<250'],
    dropped_iterations: ['count==0'] }
};
export default function () {
  const base = __ENV.LAB_BASE_URL;
  if (!base || !base.startsWith('https://')) throw new Error('Approved HTTPS lab URL required');
  const r = http.get(`${base}/health/ready`, { timeout: '2s' });
  check(r, { 'ready response': x => x.status === 200 });
}
```

Explicitly authorize actual host before running; URL guard is not proof. Health endpoint benchmark does not represent payment throughput. Full workload must use authorized synthetic token profiles and unique idempotency keys, retry same key on ambiguity, collect expected instructions independently and query reconciliation evidence. Do not log tokens or customer payloads. Record client errors, CPU/GC, DB waits, connection pools, broker age, Pod placement, scaling events, node utilization, image pulls and change timestamps. Proposed acceptance: no unauthorized or duplicated effects; every committed transaction reconciles; approved SLO and bounded recovery meet thresholds; no mandatory security gate bypass. Targets require owner approval.

### 9.2 Verification matrix

All rows status U (not executed). Evidence must identify artifact, scope, time, principal and expected/actual result. Negative test requires valid positive control, not merely generic error. Independent reviewer checks raw output.

| ID | Test | Expected acceptance evidence |
|---|---|---|
| TS-001 | Private API | Approved runner reaches API; external path denied |
| TS-002 | Entra auth | Approved role can operate; invalid principal denied |
| TS-003 | Local accounts | Static local access unavailable; recovery tested |
| TS-004 | Prod isolation | Nonprod principal denied control and data plane |
| TS-005 | System pool | App Pods do not occupy protected system capacity |
| TS-006 | Dedicated pool | Taints and selectors place only intended Pods |
| TS-007 | Zone spread | Actual placement and degraded scheduling evidence |
| TS-008 | Quota | Excess request denied; valid control accepted |
| TS-009 | Priority | Preemption limited to approved workloads |
| TS-010 | Allocatable | Requests fit with DaemonSet overhead |
| TS-011 | Readiness | Unready endpoints excluded from traffic |
| TS-012 | Startup | Slow valid startup not prematurely killed |
| TS-013 | Liveness | Local unrecoverable failure restarts safely |
| TS-014 | Rollout | Ready capacity and observed digest meet contract |
| TS-015 | Cordon | New ordinary Pods avoid target node |
| TS-016 | Drain | Evictions and replacement readiness recorded |
| TS-017 | PDB block | Eviction refused at zero allowance |
| TS-018 | Pod loss | Recovery measured independently of PDB |
| TS-019 | Termination | Inflight work drains or retries safely |
| TS-020 | Compatible rollback | Prior trusted digest and schema verified |
| TS-021 | Version skew | Target versions supported |
| TS-022 | Deprecated APIs | Target API validation passes |
| TS-023 | Upgrade surge | Node and IP quota fits actual peak |
| TS-024 | Node image update | Approved image and health verified |
| TS-025 | HPA | Scale response and stabilization measured |
| TS-026 | VPA | Recommendations reviewed without conflicting owner |
| TS-027 | Cluster autoscaler | Feasible Pending Pods trigger capacity |
| TS-028 | KEDA | Queue metrics auth and bounded replicas |
| TS-029 | SQL limit | Aggregate pool and active concurrency bounded |
| TS-030 | Redis outage | Safe bounded fallback, no stale authority |
| TS-031 | Queue recovery | Actual backlog and age recover within target |
| TS-032 | CPU throttling | Metrics and latency impact measured |
| TS-033 | Memory pressure | OOM/eviction recovery and no durable loss |
| TS-034 | IPAM | Nonoverlap and surge allocation verified |
| TS-035 | DNS | Private names resolve from actual source |
| TS-036 | NetworkPolicy | Allowed control and denied path verified |
| TS-037 | Egress | Approved endpoint reachable, unapproved denied |
| TS-038 | TLS | Hostname/trust validation and invalid cert denial |
| TS-039 | Registry pull | Kubelet identity scoped to intended repository |
| TS-040 | Workload federation | Exact subject works; wrong subject denied |
| TS-041 | Runtime privilege | No ARM mutation or unrelated target access |
| TS-042 | PSA | Privileged Pod denied |
| TS-043 | Digest policy | Tag-only image denied |
| TS-044 | Signature | Unsigned/wrong signer denied independently |
| TS-045 | Webhook outage | Mandatory policy remains safe; recovery rehearsed |
| TS-046 | Exception expiry | Expired exemption no longer permits operation |
| TS-047 | Secret rotation | Mounted content refresh and safe reload |
| TS-048 | CSI binding | Correct topology and access mode |
| TS-049 | Volume expansion | Filesystem size and data verified |
| TS-050 | Restore | Independent integrity checks pass |
| TS-051 | GitOps ownership | No competing controller; drift converges |
| TS-052 | Canary | Measured traffic split and invariant evidence |
| TS-053 | Migration | Old/new binary compatibility verified |
| TS-054 | Tenant guard | Cross-tenant financial access denied |
| TS-055 | Maker-checker | Self-approval denied under concurrency |
| TS-056 | Idempotency | Duplicate and ambiguous requests one effect |
| TS-057 | Outbox/inbox | Duplicate delivery no duplicate posting |
| TS-058 | Reconciliation | Independent expected vs committed comparison exact |
| TS-059 | Writer fencing | Old epoch cannot commit after promotion |
| TS-060 | Observability | Trace, metrics and audit receipts correlated |
| TS-061 | Privacy | No secret/customer payload in logs |
| TS-062 | Cluster recovery | Rebuild timings and external dependencies verified |
| TS-063 | Cost | Actual invoice allocation and unit cost reconciled |
| TS-064 | Cleanup | Owned resources retired; legal holds preserved |

### 9.3 Evidence schema

```json
{
  "testId": "TS-016",
  "status": "not-run",
  "clusterUid": null,
  "environment": "authorized-sandbox",
  "gitRevision": null,
  "imageDigest": null,
  "policyRevision": null,
  "startedUtc": null,
  "completedUtc": null,
  "expected": "approved eviction and replacement readiness",
  "actual": null,
  "rawArtifactSha256": null,
  "independentReviewer": null
}
```

Evidence coverage example: 100 applicable control instances, 75 fresh pass, 10 fresh fail, 5 stale, 5 unknown, 5 exceptions without passing evidence. Assessment coverage 85%, assessed pass rate 75/85=88.24%, effective coverage 75%. Mandatory failures block approval regardless of aggregate. Store evidence protected and independently verifiable; don't fabricate values for unavailable tests.

## 10 — Production readiness checklist

All gates start unchecked. Each requires owner, evidence URI, version, freshness, residual risk and independent decision. Hard financial, security and applicable regulatory failures block release.

- [ ] G-001 Workload-specific AKS justification and ACA comparison approved.
- [ ] G-002 Prior ADRs and Phase 04 debt tracked.
- [ ] G-003 Environment subscriptions and clusters isolated.
- [ ] G-004 Region, SKU and zone support confirmed.
- [ ] G-005 Private API and DNS access proven.
- [ ] G-006 Entra and Azure/Kubernetes RBAC model reviewed.
- [ ] G-007 Local accounts disabled and emergency recovery exercised.
- [ ] G-008 Private federated deployment agents scoped.
- [ ] G-009 System and user pool separation verified.
- [ ] G-010 Windows compatibility reviewed if applicable.
- [ ] G-011 Node allocatable and mixed workload capacity measured.
- [ ] G-012 Topology and one-zone loss capacity validated.
- [ ] G-013 Quota and IPAM surge budget approved.
- [ ] G-014 Namespace quotas and limits tested.
- [ ] G-015 Priority and preemption rules reviewed.
- [ ] G-016 Warm minimum and maximum replica budget measured.
- [ ] G-017 PDB voluntary eviction allowance tested.
- [ ] G-018 Rollout maxSurge and maxUnavailable validated.
- [ ] G-019 Controlled cordon and drain completed.
- [ ] G-020 Involuntary Pod failure recovery measured.
- [ ] G-021 Graceful shutdown and broker lock recovery tested.
- [ ] G-022 Kubernetes versions and skew supported.
- [ ] G-023 Deprecated APIs and add-on compatibility checked.
- [ ] G-024 Node OS patch and maintenance plan approved.
- [ ] G-025 Upgrade staging and soak evidence captured.
- [ ] G-026 Upgrade failure and replacement strategy rehearsed.
- [ ] G-027 HPA stabilization and metric availability verified.
- [ ] G-028 VPA and autoscaler ownership reviewed.
- [ ] G-029 KEDA scaler identity and event metrics tested.
- [ ] G-030 SQL pool and concurrency cap validated.
- [ ] G-031 Redis outage and bounded fallback verified.
- [ ] G-032 Queue backlog recovery measured.
- [ ] G-033 CNI Overlay and Cilium compatibility confirmed.
- [ ] G-034 Default-deny network policies and DNS paths tested.
- [ ] G-035 Private endpoints, firewall and egress verified.
- [ ] G-036 Ingress TLS and gateway routing validated.
- [ ] G-037 Mesh trade-offs approved if used.
- [ ] G-038 Restricted PSA and security contexts enforced.
- [ ] G-039 Digest and independent signature checks tested.
- [ ] G-040 SBOM and provenance bound to release.
- [ ] G-041 Admission outage and exemption process tested.
- [ ] G-042 ACR pull role and repository scope verified.
- [ ] G-043 Workload identity federation and target grants tested.
- [ ] G-044 Secret rotation and compromise containment tested.
- [ ] G-045 CSI storage topology and expansion verified.
- [ ] G-046 Backup restore and application consistency proven.
- [ ] G-047 GitOps ownership and drift reconciliation tested.
- [ ] G-048 Helm/Kustomize rendered artifacts validated.
- [ ] G-049 Canary and compatible rollback rehearsed.
- [ ] G-050 Tenant isolation and transaction-local entitlements proven.
- [ ] G-051 Maker-checker and direct DML denial proven.
- [ ] G-052 Idempotency and outbox/inbox recovery proven.
- [ ] G-053 Independent reconciliation and writer fencing proven.
- [ ] G-054 Metrics logs traces and protected audit verified.
- [ ] G-055 Benchmark SLO and error budget evidence reviewed.
- [ ] G-056 Actual costs and capacity forecast approved.
- [ ] G-057 MAS supplier and privacy applicability reviewed.
- [ ] G-058 Sandbox cleanup and residual billing reconciled.
- [ ] G-059 Independent business security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-009

**Title:** Conditional private multi-zone AKS architecture with governed lifecycle, bounded scaling and independently verified financial recovery.

**Status:** Proposed; authored and selected official documentation checked. No cluster provisioning, drain, upgrade, deployment, financial test or independent approval performed.

**Context:** ADR-CLOUD-001–008 establish managed-service-first Azure, governed environment isolation, Bicep primary, private connectivity, scoped identity, measured compute, trusted containers and conditional Kubernetes adoption. The roadmap calls for controlled rollout and node drain. The banking capstone requires one durable SQL financial authority, current transaction authorization, maker-checker, tenant separation, durable idempotency, outbox/inbox, independent reconciliation and exclusive writer fencing. Kubernetes recovery is not a substitute for financial recovery.

**Decision:** Retain ACA for workloads not requiring Kubernetes capabilities. Where justified, choose private AKS with separately scoped environments, managed Entra access, local account restrictions, isolated system/user pools, approved multi-zone placement, Overlay/Cilium where compatible, private registry and data services, deterministic workload identity, restricted admission and independent signature verification. Manage infrastructure with Bicep and separately owned Terraform laboratory; application delivery via one approved GitOps controller and immutable digest promotion. Establish capacity budgets across Pod/node surge, zone loss, IPAM, SQL, broker, storage and registry. Use PDB, controlled eviction, maintenance windows, staged upgrades, compatible rollout/rollback and tested replacement. Monitor workload SLO, policy health and independent financial invariants. No active dual writer.

**Alternatives:** ACA-first without AKS (preferred where sufficient); shared cluster (lower cost, weaker blast-radius isolation); self-managed Kubernetes on VMs (higher responsibility); multi-cluster per workload (stronger isolation, greater cost and complexity); service mesh everywhere (additional control and operational dependency). Select only when measured requirements justify.

**Consequences:** Increased platform staffing and change management; separate pool, quota, policy and evidence ownership; need verified regional availability, managed service compatibility, private runner, storage recovery and recurring testing. PDB cannot guarantee uninterrupted platform operations. The illustrative HPA/SQL/zone-loss worksheet exposes capacity mismatches that must be resolved before approval. No empirical platform winner established.

**Acceptance:** L01–L50, TS-001–064 and all mandatory gates with executed evidence, actual costs and independent approval. Resolve Phase 04 blocking debt. **Owners:** platform, network, identity, application, database, financial control, security/risk and operations; actual signatures pending. **Review triggers:** changed AKS tier/version, new region, policy/identity incident, failed upgrade, new workload, capacity/cost variance, security requirement, supplier change or failed recovery.

## 12 — Official references and further reading

V-REF identifies limited claims checked against retrieved official documentation during authoring. Pointer means an official starting link, not verified exhaustively or checked for current version compatibility. Review exact target versions before implementation.

| ID | Reference | Status |
|---|---|---|
| R01 | [AKS baseline architecture](https://learn.microsoft.com/en-us/azure/architecture/reference-architectures/containers/aks/baseline-aks) | V-REF: private clusters and pools |
| R02 | [API server VNet integration](https://learn.microsoft.com/azure/aks/api-server-vnet-integration) | V-REF |
| R03 | [Private AKS clusters](https://learn.microsoft.com/en-us/azure/aks/private-clusters) | V-REF |
| R04 | [AKS upgrade options](https://learn.microsoft.com/en-us/azure/aks/upgrade-options) | V-REF |
| R05 | [Platform-initiated upgrades](https://learn.microsoft.com/en-us/azure/aks/platform-initiated-upgrades) | V-REF: PDB override caveat |
| R06 | [Rolling node upgrades](https://learn.microsoft.com/en-us/azure/aks/upgrade-aks-node-pools-rolling) | V-REF |
| R07 | [Azure CNI Overlay](https://learn.microsoft.com/en-us/azure/aks/concepts-network-azure-cni-overlay) | V-REF |
| R08 | [AKS network policies](https://learn.microsoft.com/azure/aks/use-network-policies) | V-REF |
| R09 | [Pod networking planning](https://learn.microsoft.com/en-us/azure/aks/plan-pod-networking) | V-REF |
| R10 | [CNI overview](https://learn.microsoft.com/en-us/azure/aks/concepts-network-cni-overview) | V-REF |
| R11 | [AKS Image Integrity](https://learn.microsoft.com/azure/aks/image-integrity) | V-REF: preview label |
| R12 | [AKS permissions reference](https://learn.microsoft.com/en-us/azure/aks/aks-service-permissions) | V-REF: kubelet and ABAC |
| R13 | [AKS workload identity architecture](https://learn.microsoft.com/azure/architecture/aws-professional/eks-to-aks/workload-identity) | V-REF |
| R14 | [AKS Backup prerequisites](https://learn.microsoft.com/en-us/azure/backup/azure-kubernetes-service-cluster-backup-concept) | V-REF |
| R15 | [AKS monitoring](https://learn.microsoft.com/en-us/azure/aks/monitor-aks) | V-REF |
| R16 | [AKS multitenant architecture](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/service/aks) | V-REF |
| R17 | [AKS reliability best practices](https://learn.microsoft.com/en-us/azure/aks/best-practices-app-cluster-reliability) | V-REF |
| R18 | [AKS tiers](https://learn.microsoft.com/azure/aks/free-standard-pricing-tiers) | Pointer |
| R19 | [AKS system pools](https://learn.microsoft.com/azure/aks/use-system-pools) | Pointer |
| R20 | [AKS workload identity](https://learn.microsoft.com/azure/aks/workload-identity-overview) | Pointer |
| R21 | [AKS cluster autoscaler](https://learn.microsoft.com/azure/aks/cluster-autoscaler) | Pointer |
| R22 | [AKS maintenance](https://learn.microsoft.com/azure/aks/planned-maintenance) | Pointer |
| R23 | [AKS node OS upgrades](https://learn.microsoft.com/azure/aks/auto-upgrade-node-os-image) | Pointer |
| R24 | [AKS storage](https://learn.microsoft.com/azure/aks/concepts-storage) | Pointer |
| R25 | [Key Vault CSI](https://learn.microsoft.com/azure/aks/csi-secrets-store-driver) | Pointer |
| R26 | [Azure Policy for Kubernetes](https://learn.microsoft.com/azure/governance/policy/concepts/policy-for-kubernetes) | Pointer |
| R27 | [Azure Defender for Containers](https://learn.microsoft.com/azure/defender-for-cloud/defender-for-containers-introduction) | Pointer |
| R28 | [Azure Fleet Manager](https://learn.microsoft.com/azure/kubernetes-fleet/overview) | Pointer |
| R29 | [AKS resource schemas](https://learn.microsoft.com/azure/templates/microsoft.containerservice/managedclusters) | Pointer |
| R30 | [Bicep](https://learn.microsoft.com/azure/azure-resource-manager/bicep/overview) | Pointer |
| R31 | [AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R32 | [Kubernetes disruptions](https://kubernetes.io/docs/concepts/workloads/pods/disruptions/) | Pointer |
| R33 | [Safely drain a node](https://kubernetes.io/docs/tasks/administer-cluster/safely-drain-node/) | Pointer |
| R34 | [Deployments](https://kubernetes.io/docs/concepts/workloads/controllers/deployment/) | Pointer |
| R35 | [Version skew](https://kubernetes.io/releases/version-skew-policy/) | Pointer |
| R36 | [Deprecated API migration](https://kubernetes.io/docs/reference/using-api/deprecation-guide/) | Pointer |
| R37 | [Topology spread](https://kubernetes.io/docs/concepts/scheduling-eviction/topology-spread-constraints/) | Pointer |
| R38 | [Node affinity](https://kubernetes.io/docs/concepts/scheduling-eviction/assign-pod-node/) | Pointer |
| R39 | [Taints](https://kubernetes.io/docs/concepts/scheduling-eviction/taint-and-toleration/) | Pointer |
| R40 | [Priority and preemption](https://kubernetes.io/docs/concepts/scheduling-eviction/pod-priority-preemption/) | Pointer |
| R41 | [Resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/) | Pointer |
| R42 | [HPA](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/) | Pointer |
| R43 | [VPA](https://github.com/kubernetes/autoscaler/tree/master/vertical-pod-autoscaler) | Pointer |
| R44 | [KEDA](https://keda.sh/docs/) | Pointer |
| R45 | [NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/) | Pointer |
| R46 | [Gateway API](https://gateway-api.sigs.k8s.io/) | Pointer |
| R47 | [Cilium](https://docs.cilium.io/) | Pointer |
| R48 | [Pod Security Standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/) | Pointer |
| R49 | [ValidatingAdmissionPolicy](https://kubernetes.io/docs/reference/access-authn-authz/validating-admission-policy/) | Pointer |
| R50 | [Gatekeeper](https://open-policy-agent.github.io/gatekeeper/website/docs/) | Pointer |
| R51 | [Sigstore policy controller](https://docs.sigstore.dev/policy-controller/overview/) | Pointer |
| R52 | [Ratify](https://ratify.dev/) | Pointer |
| R53 | [Cosign](https://docs.sigstore.dev/cosign/verifying/verify/) | Pointer |
| R54 | [SLSA](https://slsa.dev/) | Pointer |
| R55 | [Persistent volumes](https://kubernetes.io/docs/concepts/storage/persistent-volumes/) | Pointer |
| R56 | [Storage classes](https://kubernetes.io/docs/concepts/storage/storage-classes/) | Pointer |
| R57 | [Flux](https://fluxcd.io/flux/) | Pointer |
| R58 | [Argo CD](https://argo-cd.readthedocs.io/) | Pointer |
| R59 | [Helm](https://helm.sh/docs/) | Pointer |
| R60 | [Kustomize](https://kubernetes.io/docs/tasks/manage-kubernetes-objects/kustomization/) | Pointer |
| R61 | [Prometheus](https://prometheus.io/docs/) | Pointer |
| R62 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R63 | [ASP.NET Core health checks](https://learn.microsoft.com/aspnet/core/host-and-deploy/health-checks) | Pointer |
| R64 | [Azure Identity .NET](https://learn.microsoft.com/dotnet/api/overview/azure/identity-readme) | Pointer |
| R65 | [EF Core performance](https://learn.microsoft.com/ef/core/performance/) | Pointer |
| R66 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R67 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R68 | [GitHub Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R69 | [Azure DevOps service connections](https://learn.microsoft.com/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R70 | [Azure pricing calculator](https://azure.microsoft.com/pricing/calculator/) | Pointer |
| R71 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer |
| R72 | [PDPC obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |

### 12.1 Cross-guide handoff and next step

The prior relative links assume sibling Markdown files; repository layout is not verified. Guide 10 integrates private managed data platforms; Guide 11 proves resilience; Guide 12 measures observability; Guide 13 validates costs; Guide 14 governs infrastructure changes; Guide 15 integrates the private banking environment. The roadmap's Guide 10 practical target is deployment of private managed data dependencies. No prior gate closes by authoring the next guide.

**Recommended next deliverable:** `cloud-data-platforms-decision-guide.md` — Guide 10, ADR-CLOUD-010.

> Create a comprehensive cloud-data-platforms-decision-guide.md Markdown file as Guide 10 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and enterprise-engineering-master-roadmap.md. Include Azure SQL Database versus SQL Managed Instance versus SQL Server on Azure VMs, PostgreSQL managed service comparisons, database compatibility, transaction correctness, SQL identity and procedure grants, private networking, delegated subnets, HA, backup/PITR, restore and failover, transaction log throughput, storage IOPS, connection pools, capacity, maintenance and data sovereignty; Azure Managed Redis architecture, clustering, TTL, eviction, cache-aside, token renewal, fallback, persistence and recovery; Azure Service Bus queues/topics/subscriptions, sessions, locks, retries, dead lettering, duplicate detection, transactions, outbox/inbox, idempotency and backlog recovery; Azure Storage blob/file/queue capabilities, redundancy, lifecycle, immutability, encryption, managed identity, private endpoints and audit evidence. Include C# 14/.NET 10, ASP.NET Core, EF Core, Azure SDK, Bicep, independent Terraform labs, GitHub Actions/Azure DevOps, xUnit, Testcontainers, OpenTelemetry and Azure Monitor. Reuse Phase 04 capstone and ADR-CLOUD-001–009. Preserve SQL as sole financial authority, Redis as derived cache, Service Bus as durable obligations, scoped identities, tenant isolation, maker-checker, independent reconciliation and regional writer fencing. Provide architecture and sequence diagrams, comparison matrices, decision trees, practical implementation examples, integrated labs, capacity and cost calculations, security trade-offs, anti-patterns, verification matrix, readiness checklist, ADR-CLOUD-010, official references and recommended next step for Guide 11 — Cloud Resilience & Multi-region. Demonstrate private managed dependencies and denied access in authorized synthetic labs. Distinguish proposed designs, illustrative calculations and executed evidence. No knowledge assessment.

### 12.2 Validation limitations

This document contains selected checked official references and static authoring checks. Code, manifest schemas, Bicep, Terraform, GitOps, k6, runtime behavior, cloud deployment, signature checks, drain, upgrades, financial reconciliation, recovery, benchmarks and Mermaid rendering have not been executed. The examples are excerpts and protocols, not a complete production repository. Costs and SLO targets are illustrative. No actual regulatory or production acceptance. No previous handbook files modified.
