# Guide 08 — Kubernetes Fundamentals Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.08 of 15 | ADR-CLOUD-008**  
**Baseline:** 13 December 2026. **Status:** proposed design and laboratory workbook; selected official references checked; execution and approval pending.

## 01 — Core principles and mental models

### 1.1 Scope, prerequisites and evidence discipline

The [master roadmap](enterprise-engineering-master-roadmap.md) requires rolling out a healthy service and testing recovery. This guide teaches Kubernetes as a reconciliation system, not as a requirement to move every application into a cluster. The [Phase 04 integration review](phase-04-security-engineering-integration-review.md) establishes the synthetic banking cell and unresolved D02–D16 backlog. Do not close that backlog by authoring another guide.

| Prior decision | Binding design constraint |
|---|---|
| [ADR-CLOUD-001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first; SQL MI compatibility assessment with SQL VM fallback |
| [ADR-CLOUD-002](cloud-landing-zones-governance-decision-guide.md) | Separate environment subscriptions and governed ownership |
| [ADR-CLOUD-003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary; independently owned Terraform laboratory |
| [ADR-CLOUD-004](cloud-networking-decision-guide.md) | Private routes, distinct prod/nonprod hubs, approved DNS |
| [ADR-CLOUD-005](cloud-identity-iam-decision-guide.md) | Separate deployment, pull, runtime, grant and reconciliation identities |
| [ADR-CLOUD-006](cloud-compute-architecture-decision-guide.md) | ACA preferred unless Kubernetes capabilities are justified; measured resource and dependency budgets |
| [ADR-CLOUD-007](cloud-container-engineering-decision-guide.md) | Locked .NET builds, digest promotion, signatures, SBOM, restricted runtime |

SQL remains the single financial authority. Tenant entitlements and distinct maker/checker actors must be checked at transaction time. Redis is derived state, Service Bus conveys durable obligations, and independent reconciliation must compare committed records to independent expected instructions or external settlement. Regional promotion requires exclusive durable writer fencing. Kubernetes cannot provide these application guarantees merely by restarting a Pod.

| Label | Meaning |
|---|---|
| V-DOC | Observed in retrieved handbook material |
| V-REF | Limited claim checked against official documentation during authoring |
| P | Proposed design, illustrative example, threshold or calculation |
| U | Unknown/unverified |
| E | Executed evidence bound to artifact/environment; none for runtime here |
| A | Independent accountable approval; none here |

All configurations and labs are P unless stated otherwise. Use only synthetic records, authorized isolated clusters, approved spending, scoped identities, and a named cleanup owner. No real financial rails, live credentials, customer data, or unauthorized fault experiments. The snippets are teaching fixtures and integration contracts, not a complete deployable banking repository.

### 1.2 Orchestration as a feedback system

A container runtime starts an individual container. An orchestrator manages the lifecycle of a fleet: placement, replacement, configuration, networking, resource budgets and updates. Kubernetes exposes a declarative API whose controllers repeatedly reconcile desired state against observations. Convergence is eventual and conditional on permissions, capacity, reachable dependencies and functioning controllers. It is not an atomic transaction across cloud resources.

```mermaid
flowchart LR
  Git[Reviewed desired state] --> API[API server]
  API --> Store[(etcd)]
  API --> Controller[Controller reconciliation]
  Controller --> Action[Create or update child object]
  Action --> Node[Node execution]
  Node --> Status[Observed status]
  Status --> API
  API --> Controller
  Controller --> Retry[Retry with bounded backoff]
  Retry --> Controller
```

| Mental model | Correct interpretation | Common error |
|---|---|---|
| Desired state | API specification of intent | Assuming spec means workload is running |
| Observed state | Status reported by controllers/agents | Treating stale status as proof of current health |
| Reconciliation | Repeatable convergence despite interruptions | Assuming one API call is a distributed transaction |
| Ownership | Controller relationship or field manager | Assuming a label grants ownership or authorization |
| Scheduling | Select feasible node based on requests and constraints | Using instantaneous CPU as the default scheduling criterion |
| Availability | Serving correct requests with sufficient healthy capacity | Counting Running Pods as healthy |
| Recovery | Recreate compute and recover durable obligations | Assuming restarted process means lost payments are recovered |

Declarative configuration is idempotent when the same intent converges without duplicate side effects. Controllers may repeat operations after crashes or watch reconnects. External payment effects need their own idempotency and transaction protocol. An imperative `kubectl scale` may be useful during an authorized incident but must be reconciled with Git and autoscaler ownership afterward.

### 1.3 Objects and API semantics

An API object has `apiVersion`, `kind`, `metadata`, usually `spec` and `status`. Core objects use `v1`; grouped objects use e.g. `apps/v1`, `batch/v1`, `networking.k8s.io/v1`. The API group/version defines a schema and conversion contract, not the cluster version. CustomResourceDefinitions extend the API but do not themselves implement an operator. Discover supported APIs with `kubectl api-resources` and `kubectl explain` before choosing versions.

| Field | Semantics | Engineering use |
|---|---|---|
| name / namespace | Object locator within scope | Names can be reused after deletion |
| uid | Unique identity of object incarnation | Distinguish replacements from restarts |
| resourceVersion | Opaque concurrency/watch token | Conditional updates, list-watch continuity; never parse numerically |
| generation | Desired-state revision for applicable resources | Detect spec changes; exact behavior varies by kind |
| observedGeneration | Controller-observed generation where exposed | Compare with generation plus conditions; not universal |
| labels | Selectable key/value grouping | Service selectors, policy, scheduling |
| annotations | Nonselectable metadata | Tool configuration, trace links; never secrets |
| ownerReferences | API ownership relationship | Garbage collection and controller lineage |
| finalizers | Delay deletion until cleanup | Diagnose terminating objects; do not blindly remove |
| deletionTimestamp | Deletion requested | Stop new work; allow finalization |
| managedFields | Field managers and ownership | Investigate server-side apply conflicts |

Namespaced resources include Pods, Services, Deployments, Secrets, Roles and PVCs. Nodes, PVs, StorageClasses, CRDs and ClusterRoles are cluster-scoped. Namespaces aid administrative separation but are neither physical isolation nor an automatic network security boundary. Hard trust separation may require separate clusters/subscriptions.

REST examples: `GET /api/v1/namespaces/bank-lab/pods`, `POST /apis/apps/v1/namespaces/bank-lab/deployments`, `PATCH` for controlled mutations, `DELETE` with propagation policy. Authentication establishes caller; authorization checks verb/resource/scope; admission validates or mutates applicable writes; persistence records accepted objects. List-watch consumers must handle disconnect and expired versions by relisting. A `409 Conflict` can indicate optimistic concurrency or field ownership conflict; reread and merge intentional changes rather than retrying blindly.

### 1.4 Kubernetes CLI and ownership

`kubeconfig` contains clusters, credentials and contexts. Treat it as sensitive, especially exec-plugin configuration from untrusted sources. A context combines cluster, user and default namespace; always check the actual target before writes. Use separate kubeconfigs for environments and avoid admin credentials for ordinary deployment.

```bash
kubectl config current-context
kubectl config get-contexts
kubectl --context "$LAB_CONTEXT" get namespaces
kubectl --context "$LAB_CONTEXT" api-resources
kubectl --context "$LAB_CONTEXT" explain deployment.spec.strategy
kubectl --context "$LAB_CONTEXT" auth can-i create deployments -n bank-lab
```

Client-side apply traditionally uses a last-applied configuration annotation to calculate a patch. Server-side apply (SSA) uses API-server field ownership and structured merge semantics. Distinct managers may own disjoint fields; conflicting field edits can be rejected. Do not routinely force conflicts; agree ownership between GitOps, HPA and operators. If HPA owns replica count, omit conflicting replica declarations from continuous reconciliation after a reviewed migration. Server dry-run exercises applicable admission/defaulting but does not prove scheduling, image pulling or runtime access. `kubectl diff` compares projected state and uses exit code 1 for differences, not necessarily an error. Deletion may cascade to owned resources; PVC and external asset lifecycle require separate review.

### 1.5 Workload units and lifecycle

Pods are disposable scheduling units sharing network namespace (IP, ports) and optionally volumes; they are not durable virtual machines. Containers in one Pod communicate via localhost and share the Pod lifecycle. Choose multiple containers only for tightly coupled functions, such as a local proxy or collector; independent services deserve independent Pods. Init containers complete before ordinary app containers start, with special native sidecar semantics on supported versions (restartable init container with `restartPolicy: Always`). Ephemeral containers are for authorized debugging, not normal application deployment; they cannot be treated as ordinary restartable workload containers. Restrict the `pods/ephemeralcontainers` subresource.

Pod phases: Pending, Running, Succeeded, Failed, Unknown. Container states: Waiting, Running, Terminated. CrashLoopBackOff and ImagePullBackOff are waiting reasons/CLI display states, not Pod phases. Conditions (Ready, ContainersReady, PodScheduled, etc.) provide more detail. A Pod may be Running but not Ready. A replacement has a new UID/IP; a container restart may preserve Pod UID. Restart policies Always, OnFailure, Never govern container restarts in applicable workloads; Deployments require Always, Jobs use Never/OnFailure. Node disappearance may delay control-plane detection, deletion and replacement.

```mermaid
stateDiagram-v2
  [*] --> Pending
  Pending --> Running: scheduled and started
  Pending --> Failed: terminal error
  Running --> Running: container restart
  Running --> Succeeded: all containers complete successfully
  Running --> Failed: terminal failure
  Running --> Unknown: status unavailable
  Unknown --> Running: observation restored
  Succeeded --> [*]
  Failed --> [*]
```

A Pod replacement cannot recover uncommitted memory state. A readiness probe gates traffic, startup probe postpones readiness/liveness probing until successful, and liveness probe triggers restart when its failure threshold is reached. Never use a transient database outage as a liveness failure: mass restart worsens a downstream outage. Graceful termination has a finite grace budget; `preStop` consumes that same budget. Endpoint changes and connection draining are asynchronous. Handle SIGTERM, stop accepting new work, drain bounded in-flight requests, and ensure ambiguous commits are recovered using durable idempotency.

## 02 — Architecture and internal mechanisms

### 2.1 Control plane and worker architecture (V-REF R01)

```mermaid
flowchart TB
  Client[kubectl or CI] --> API[kube-apiserver]
  subgraph CP[Control plane]
    API <--> ETCD[(etcd quorum)]
    Scheduler[kube-scheduler] <--> API
    CM[controller manager] <--> API
    CCM[cloud controller manager] <--> API
  end
  subgraph Node[Worker node]
    KL[kubelet] <--> Runtime[containerd via CRI]
    Runtime --> Pod[Application Pod]
    Runtime --> CNI[CNI networking]
    KL --> CSI[CSI node plugin]
    Proxy[kube-proxy or equivalent] --> Pod
  end
  KL <--> API
  Proxy <--> API
  CCM --> Azure[Cloud APIs]
  CSI --> Disk[Storage provider]
```

API server provides the cluster API and authenticates, authorizes and admits requests. etcd stores Kubernetes API state; applications should not access it directly. Scheduler watches unscheduled Pods and binds them to feasible nodes. Controller manager runs reconciliation loops (Deployment, ReplicaSet, Job, Node, etc.). Cloud controller manager integrates cloud-specific node, route or load-balancer lifecycle where applicable. Kubelet ensures assigned Pods run on the node, reports status and integrates probes/volumes. Container runtime executes containers via CRI; Kubernetes does not require Docker Engine. CNI is a network plugin interface, CSI a storage plugin interface; kube-proxy or equivalent implements Service forwarding. These components communicate through distinct APIs, not a single synchronous chain.

AKS manages control-plane infrastructure; customer retains responsibility for workload configuration, node pool choices, version/upgrade strategy, data recovery and security. Direct etcd access/backup procedures for self-managed clusters are not assumed available in AKS. Recover application data and declarative configuration separately.

### 2.2 etcd and Raft fundamentals

Raft uses leader election, log replication and majority agreement to commit replicated entries. For N voting members, quorum is floor(N/2)+1. Three members tolerate one unavailable member; five tolerate two. Four still tolerate only one. Loss of quorum prevents committed writes even if some nodes are running. Leader election temporarily delays writes; network partitions and disk fsync latency affect consensus. etcd revisions and Kubernetes resourceVersion are not application ledger sequence numbers. Protect API data, access and backups; secrets stored in etcd require appropriate encryption and access controls. A control-plane outage need not immediately stop existing Pods, but scheduling, updates and endpoint convergence may fail; never equate running containers with a fully available cluster.

```mermaid
sequenceDiagram
  participant C as Client
  participant A as API server
  participant L as etcd leader
  participant F as Follower A
  participant G as Follower B
  C->>A: Authorized desired-state update
  A->>L: Persist update
  L->>F: Replicate log entry
  L->>G: Replicate log entry
  F-->>L: Acknowledge
  Note over L,F: Majority permits commit
  L-->>A: Committed result
  A-->>C: API response
```

### 2.3 API write and controller workflow

```mermaid
sequenceDiagram
  participant U as Deployment pipeline
  participant A as API server
  participant E as etcd
  participant D as Deployment controller
  participant R as ReplicaSet controller
  participant S as Scheduler
  participant K as Kubelet
  U->>A: Apply Deployment
  A->>A: Authn authz admission
  A->>E: Persist spec
  A-->>U: Accepted object
  D->>A: Observe Deployment and create ReplicaSet
  R->>A: Create missing Pods
  S->>A: Bind feasible Pod to node
  K->>A: Observe assignment
  K->>K: Pull image mount volumes start containers
  K->>A: Report Pod status
  D->>A: Reconcile available replicas
  U->>A: Watch rollout conditions
```

API success is not deployment success. Wait for observed generation and applicable conditions, inspect EndpointSlices, perform independent requests and negative tests, and check financial invariants. Controllers may be temporarily stale; use bounded rollout timeouts and preserve diagnostics before cleanup.

### 2.4 Scheduling framework and resource model

Scheduler queues unscheduled Pods, evaluates feasibility, scores candidates and binds a selected node. Plugins implement extension points (PreFilter, Filter, PostFilter, PreScore, Score, Reserve, Permit, PreBind, Bind, PostBind). Failed constraints produce Pending Pods; scheduling retries or preemption may help. Preemption considers priority and potential victims but cannot fix impossible affinity or missing storage topology. Default scheduling relies on requested resources, not instantaneous utilization. Node allocatable subtracts platform/OS/kubelet reservations and relevant eviction thresholds from physical capacity. DaemonSets consume allocatable resources too.

```mermaid
flowchart TD
  P[Pending Pod] --> F[Filter nodes]
  F --> Q{Feasible nodes}
  Q -->|None| W[Pending and events]
  W --> P
  Q -->|Some| S[Score candidates]
  S --> R[Reserve and permit]
  R --> B[Bind]
  B --> K[Kubelet admits and starts]
```

| Constraint | Effect | Caveat |
|---|---|---|
| nodeSelector | Required matching labels | Simple exact match |
| node affinity | Required or preferred node predicates | Preferred does not guarantee placement |
| taint / toleration | Repels Pods unless tolerated | Toleration permits, does not attract |
| Pod affinity | Colocate with matching Pods | Can reduce capacity options |
| Pod anti-affinity | Separate matching Pods | Hard rules can block rollout |
| topology spread | Bound skew across topology domains | Verify eligible domains and `minDomains` behavior |
| resource requests | Reserve schedulable CPU/memory/storage | Not an execution ceiling |
| resource limits | CPU throttling or memory termination | No guaranteed latency |
| priority class | Scheduling/eviction priority | Govern to prevent abuse |

CPU `500m` means half a CPU unit; `1000m` means one. Memory `512Mi` is binary, `512M` decimal. CPU limit enforcement commonly uses cgroup quota; memory overrun can result in OOM kill. Ephemeral storage limits and node pressure can trigger eviction; memory-backed emptyDir consumes memory. QoS Guaranteed requires CPU and memory requests and limits set and equal for every relevant container under traditional container-level rules; Burstable has at least one request/limit but does not qualify; BestEffort has neither. QoS influences eviction but does not guarantee protection. Check version-specific Pod-level resource features separately.

ResourceQuota constrains aggregate namespace consumption/object counts; LimitRange supplies defaults or constraints per object. Neither creates extra node capacity. HPA uses metrics and replica targets; for CPU utilization, missing requests can prevent valid utilization calculations. VPA recommends or changes requests according to mode/add-on; updates may recreate Pods and conflict with HPA on the same metric. Cluster autoscaler responds to unschedulable Pods and safe scale-down conditions, not simply high CPU. KEDA supplies event-driven scaling metrics/triggers; constrain downstream SQL/broker capacity.

### 2.5 Controllers and rollout mechanics

| Controller | Contract | Banking candidate |
|---|---|---|
| ReplicaSet | Maintain number of matching Pods | Owned by Deployment, rarely directly managed |
| Deployment | Manage ReplicaSets and rolling replacement | Stateless payment API, relay, settlement workers |
| StatefulSet | Stable ordinal/name, optional persistent volume identity and ordered behavior | Lab-only stateful demonstration, not production financial ledger default |
| DaemonSet | Pod on eligible nodes | Node-level agent when necessary |
| Job | Run to completion with retry/parallelism | Bounded reconciliation run |
| CronJob | Schedule Jobs approximately | Scheduled reconciliation/reporting with durable run key |

Deployment rollout occurs on Pod template change; changing a ConfigMap alone does not necessarily trigger rollout. `maxSurge` limits additional rollout replicas and `maxUnavailable` limits unavailable desired replicas, with percentages rounded up/down respectively. Terminating Pods may temporarily consume more resources than nominal desired + surge. Revision history supports template rollback, not reversal of database migrations, external effects or arbitrary configuration changes. `progressDeadlineSeconds` reports lack of progress; it does not automatically undo a rollout. `minReadySeconds` requires stable readiness before counting available replicas.

```mermaid
sequenceDiagram
  participant P as Pipeline
  participant D as Deployment
  participant O as Old ReplicaSet
  participant N as New ReplicaSet
  participant S as Service
  P->>D: Apply verified new digest
  D->>N: Scale within surge budget
  N-->>D: Pods become Ready and Available
  S->>N: Include ready endpoints
  D->>O: Reduce old replicas
  O->>O: Drain and terminate
  P->>S: Validate requests and invariants
  Note over P,D: Roll back template only if compatible
```

StatefulSet stable Pod names and PVC association do not ensure replicated application consistency. Deleting a StatefulSet does not necessarily delete its PVCs; retention policy and storage reclaim policy matter. Use a headless Service for stable identities when needed. DaemonSets have different rolling behavior from Deployments; account for node agent overhead. Jobs may execute a task more than once even with parallelism 1 and completions 1; use durable idempotency. `backoffLimit`, `activeDeadlineSeconds`, `ttlSecondsAfterFinished`, `parallelism`, `completions` bound execution and cleanup; deadlines do not undo committed work. CronJob `concurrencyPolicy` Allow/Forbid/Replace applies to Jobs of that CronJob only. `suspend` prevents new schedules, not existing Jobs; missed schedules can run after resumption. Set `timeZone: Etc/UTC` or approved timezone, `startingDeadlineSeconds` and history limits, and alert on missing runs. Never rely on CronJob alone for exactly-once reconciliation.

### 2.6 Service networking and DNS

```mermaid
flowchart LR
  C[Client Pod] --> DNS[CoreDNS]
  DNS --> Name[Service DNS answer]
  C --> VIP[ClusterIP and port]
  VIP --> Proxy[Service data plane]
  Proxy --> E[Ready endpoint from EndpointSlice]
  E --> P[Destination Pod targetPort]
  P --> Auth[Application TLS and authorization]
```

Pod IPs are generally routable within the cluster network model; actual routing, source NAT and enforcement depend on CNI. A Service selects endpoints using labels or explicitly managed EndpointSlices. ClusterIP gives a stable virtual address; NodePort exposes a port on nodes subject to network design; LoadBalancer requests provider integration; ExternalName returns a DNS CNAME and does not proxy; headless Services (`clusterIP: None`) return endpoint-oriented DNS rather than a VIP. EndpointSlices represent endpoint addresses and conditions; inspect selector, namespace, readiness and targetPort before blaming DNS. kube-proxy may implement forwarding through iptables, IPVS or nftables depending on version/configuration; some CNI data planes replace it. Do not assume traffic distribution is perfectly even or connections migrate when endpoints change.

CoreDNS resolves `payments-api.bank-lab.svc.cluster.local` if that cluster domain is configured; shorter names depend on search suffix and namespace. DNS queries may use UDP or TCP 53. `ndots` and search expansion may add queries; use correct FQDN and respect TTL. DNS resolution, TCP connection, TLS hostname verification, application auth and business permission are separate stages. ExternalName may create certificate hostname or HTTP Host mismatches. Never disable TLS validation to make an integration work.

Ingress resources describe HTTP routing and require an implementing controller. Gateway API separates GatewayClass, Gateway, HTTPRoute and other route types to support role-oriented delegation; it requires CRDs and a compatible implementation, not just YAML. Validate feature conformance, lifecycle support, TLS, private/public exposure and route attachment. Cross-namespace references may require ReferenceGrant where applicable; do not assume namespace isolation is automatic. Azure internal load-balancer annotations and APIM connectivity depend on service tier and supported configuration. Prefer private workload ingress behind the approved WAF/APIM path; never expose SQL or management API to the public internet for convenience.

### 2.7 NetworkPolicy, authorization and trust boundaries (V-REF R12)

NetworkPolicy is namespaced L3/L4 allow-list semantics. A Pod is isolated for ingress or egress if any policy selects it for that direction. Allowed connections are the union of applicable policies; source egress and destination ingress must both permit traffic when isolated. Default-deny selects all Pods with empty allow lists. NetworkPolicy requires enforcing CNI; existence of policy object is not proof of enforcement. `namespaceSelector` and `podSelector` in the same peer item intersect; separate list items are OR. DNS must be explicitly allowed under egress isolation. IPBlock behavior around NAT and Service translation varies; use provider firewall/private endpoints and actual path tests for external services. NetworkPolicy does not validate TLS, identity, HTTP verbs or tenant ownership. Node/host-network paths and existing connections require implementation-specific tests.

### 2.8 Configuration and secret lifecycle

ConfigMaps store nonsecret configuration. Secrets are base64-encoded, not encrypted merely by encoding; protect etcd, RBAC, audit and mounts. Environment variables are process-start snapshots; mounted volumes may update eventually, except `subPath` mounts do not receive automatic updates. Applications must reload safely or roll out with versioned config; never assume rotation is complete because a source changed. Use immutable/versioned config for auditable release. Avoid syncing Key Vault values to Kubernetes Secrets unless necessary; sync adds another copy and lifecycle risk. Secrets Store CSI Driver can mount provider secrets using a supported identity; verify rotation support, access scope and application reload. Use SDK workload identity for direct resource access when possible.

Service accounts identify workloads inside Kubernetes. Use short-lived projected tokens with explicit audiences; disable automatic API token mounts for workloads that do not need them. AKS Workload ID uses a projected token with the cluster OIDC issuer, exact `system:serviceaccount:<namespace>:<name>` subject and configured audience, exchanged with Entra for a target Azure token. A Pod label enables mutation in the supported AKS setup; service account annotation selects client ID. The workload identity is not the kubelet registry pull identity, cluster infrastructure identity or CI deploy identity. Kubernetes RBAC controls API operations, Azure RBAC controls Azure resources (and optionally Kubernetes API authorization in AKS), SQL grants control database operations. All must be independently tested.

```mermaid
sequenceDiagram
  participant P as Pod
  participant K as Projected SA token
  participant E as Entra ID
  participant V as Key Vault
  P->>K: Read projected assertion
  P->>E: Exchange assertion for target token
  E->>E: Validate issuer subject audience and trust
  E-->>P: Scoped access token
  P->>V: TLS request with token
  V->>V: Evaluate target RBAC
  V-->>P: Authorized response or denial
```

### 2.9 Admission and workload security

Authentication validates credentials; authorization evaluates actions; admission checks applicable mutating requests after authz. Role is namespace-scoped; ClusterRole defines reusable or cluster-wide permissions. RoleBinding can reference a ClusterRole but grants namespaced permissions within its namespace; ClusterRoleBinding grants across scope. RBAC permissions are additive, no general deny rule. Avoid wildcard verbs/resources and unrestricted `bind`, `escalate`, `impersonate`, Secret access or workload creation under privileged service accounts. Ability to edit a Pod may indirectly grant access to its runtime identity. Use Entra authentication and appropriately scoped AKS access; disable local accounts where supported and tested; preserve governed emergency access.

Pod Security Admission enforces Baseline/Restricted profiles via namespace labels, with audit/warn modes and version pinning. Restricted requires relevant security context settings (non-root, no privilege escalation, allowed seccomp, drop ALL capabilities with limited exceptions, restricted volumes, etc.); read-only root filesystem and digest pinning require additional policy. Validate manifests against the supported cluster version. ValidatingAdmissionPolicy uses CEL for API-level validation on supported releases; signature verification generally needs a trusted external verifier or supported admission implementation. Digest pinning alone does not verify signer/provenance. Admission applies to writes, not retroactively to every running Pod; inventory and continuous scanning remain mandatory. Set appropriate failure policy, availability, exception lifecycle and recovery for admission dependencies.

### 2.10 Storage architecture

```mermaid
flowchart LR
  Pod[Pod] --> Claim[PVC]
  Claim --> PV[PersistentVolume]
  SC[StorageClass] --> CSI[CSI provisioner]
  CSI --> PV
  PV --> Disk[Azure Disk or Files]
  Pod --> Tmp[emptyDir ephemeral volume]
```

PVC requests storage capacity/access mode/class; PV represents provisioned storage. StorageClass specifies provisioner, parameters, reclaim policy, expansion and binding mode. Dynamic provisioning creates backing storage after claim. `WaitForFirstConsumer` delays binding to align storage topology with Pod placement where supported. RWO is read-write by a single node, not necessarily one Pod; RWOP is single Pod with supported CSI; RWX allows multiple nodes if backend supports it; ROX read-only multiple nodes. Azure Disk is block storage (typical RWO); Azure Files provides file shares with suitable access modes and protocol/identity constraints. Check SKU, zone, throughput, IOPS and mount support. Delete reclaim can remove backing storage after claim deletion; Retain requires deliberate cleanup. `emptyDir` survives container restart in same Pod but not Pod deletion, and is not financial storage. Snapshot or volume backup is not equivalent to database-consistent recovery. SQL backup/log restore, independent reconciliation, and writer fencing remain separate gates.

### 2.11 Banking workload and trust architecture (P)

```mermaid
flowchart TB
  U[Customer and workforce] --> W[Approved WAF and APIM]
  CI[Reviewed federated pipeline] --> ACR[Private ACR signed digest]
  subgraph Prod[Governed production subscription and private spoke]
    W --> ACA[ACA API preferred baseline]
    subgraph AKS[Private AKS when justified]
      GW[Private Gateway implementation] --> API[Payment API comparative deployment]
      REL[Outbox relay Deployment]
      SET[Settlement Deployment]
      REC[Independent reconciliation CronJob]
      REPORT[Reporting CronJob]
      OT[OpenTelemetry collector]
    end
    ACA --> DB[(SQL financial authority)]
    API --> DB
    API --> Cache[(Azure Managed Redis)]
    ACA --> Cache
    REL --> DB
    REL --> SB[Azure Service Bus]
    SB --> SET
    SET --> DB
    REC --> DB
    REPORT --> DB
    API --> KV[Key Vault]
    OT --> MON[Azure Monitor]
  end
  ACR --> AKS
  ACR --> ACA
  W -. comparative route only .-> GW
  E[Independent evidence custody] <-->|Approved receipts| MON
  DR[Separate fenced DR cell] -. controlled replication .-> DB
```

The comparative AKS API is not an additional independently authorized financial writer. In a benchmark, use isolated cloned synthetic datasets and identical contracts. In a migration, any concurrent API front ends call the same authoritative SQL transaction contract and writer epoch. Do not deploy a second independently writable database. Prod, staging, test and dev use separate subscriptions/identities; prefer separate production and nonproduction clusters. Do not share a production cluster with untrusted training workloads. Reconciliation reads authoritative records through a restricted read principal and writes evidence to a different authorized sink, never posts payments.

| Workload | Namespace example | Controller | Identity / authority | Scaling signal |
|---|---|---|---|---|
| Payment API | bank-payments | Deployment | API UAMI, SQL approved procedure calls only | HTTP concurrency, CPU, SLO |
| Continuous outbox | bank-relay | Deployment | SQL outbox lease/update, broker send | Pending obligation age |
| Settlement | bank-settlement | Deployment | Broker receive, approved SQL settle procedure | Queue age and backlog |
| Reconciliation | bank-recon | CronJob/Job | Read authoritative ledger, independent evidence write | Scheduled run completeness |
| Reporting | bank-reporting | CronJob | Approved scoped read model | Schedule and completion |
| Monitoring | bank-observability | Deployment/DaemonSet | Telemetry read/ingest, no ledger authority | Ingestion lag and bounded buffers |

### 2.12 AKS integration architecture (V-REF R30–R37; design P)

AKS supplies a managed control plane and node pools. Separate Linux system pool (platform add-ons) from user pools for business workloads when production requirements justify. System pool mode is not a complete isolation policy: taints, tolerations, scheduling and supported add-ons matter. Select supported Kubernetes version, node OS, VM SKU, zones, network mode and service tier after regional discovery. Private cluster API reachability, DNS and approved private deployment runner are separate from private application ingress. Do not enable public access to solve CI connectivity. Use Azure CNI Overlay for candidate address-efficient designs; each node receives a /24 Pod CIDR block and maxPods is configurable within provider constraints (official reference currently documents up to 250). Node subnet, overlay Pod CIDR, service CIDR and connected network ranges must be planned independently and must not overlap where routing requires distinction. Choose a supported policy-capable data plane (e.g. Azure CNI powered by Cilium) and verify specific policy support, including host-network and external paths. Do not rely on legacy Azure NPM for a new design without support lifecycle review.

Separate cluster control-plane managed identity (Azure infrastructure), kubelet identity (registry pulls), workload federation (Pod data access), human/CI Kubernetes API identity and privileged grant identity. Pull identity needs ACR permissions matching registry role mode; for ABAC-enabled registry use appropriate repository reader roles and conditions instead of assuming legacy AcrPull works. Disable admin credentials and test private ACR DNS/443 from actual nodes. Workload identity cannot fix image pull failures because the workload is not running yet. Key Vault private endpoints and workload grants are independent. Azure Policy for AKS may provide admission/policy enforcement; verify exact policy effect, supported version and exemptions. Defender for Containers contributes posture/vulnerability/runtime signals, not blanket proof of security. Azure Monitor Container Insights collects operational logs/inventory and managed Prometheus scrapes metrics through supported setup; Grafana or approved dashboards query metrics. OpenTelemetry application traces/metrics/logs complement infrastructure telemetry. Avoid high-cardinality account IDs or raw tokens in telemetry, and store independent audit evidence outside ordinary workload control.

## 03 — Capability comparison matrices

### 3.1 Local and managed learning environments

| Dimension | kind | k3d | Minikube | AKS |
|---|---|---|---|---|
| Model | Kubernetes nodes in containers | k3s nodes in containers | Local cluster via driver/VM/container | Managed Azure control plane |
| Best use | Repeatable API/controller tests in CI | Lightweight local multi-node experiments | Interactive development, driver/add-on experiments | Actual Azure identity, networking, CSI and operations |
| Runtime | Typically containerd in node | k3s runtime defaults | Driver/version dependent | Supported AKS runtime |
| Network policy | Requires verified enforcing CNI | Verify installed CNI/policy engine | Verify selected CNI | Select supported policy-capable mode |
| LoadBalancer | Requires local implementation/tunnel | Local proxy or configured load balancer | Tunnel or supported addon | Azure cloud integration |
| Persistent storage | Local/test provisioner | Local paths by default | Driver-dependent local provisioner | Azure CSI and approved storage |
| Identity | Kubernetes RBAC/service accounts | Kubernetes RBAC/service accounts | Kubernetes RBAC/service accounts | Entra, Azure RBAC, workload federation |
| Failure simulation | Delete/recreate local node, not real zone | Local nodes share host | Local host limitations | Real cloud failure-domain tests with approval |
| Cost | Developer/CI resources | Developer/CI resources | Developer resources | Cloud meters, staff, quota and cleanup |

Local success proves only the selected local test scope. It cannot prove private Azure DNS, Entra federation, Azure disk failover, ACR repository grants, zone capacity, regional recovery or actual Azure billing. For Apple Silicon developers, match Arm64 images where supported; SQL Server container support is architecture/platform-specific, and emulation is not evidence of production performance. Run SQL Server 2022 compatibility baseline on a supported x86-64 lab host when needed.

### 3.2 Kubernetes versus ACA

| Capability | AKS | Azure Container Apps | Default decision |
|---|---|---|---|
| Workload API | Kubernetes API, extensibility | Managed app/revision/job abstraction | ACA for uncomplicated stateless apps |
| Scheduling | Node pools, affinity, taints, topology | Platform-managed placement | AKS if placement requirement demonstrated |
| Networking | CNI, Service, policy, Gateway ecosystem | Managed ingress/private environment | Compare controls and supported service topology |
| Scale | HPA, KEDA, VPA, node autoscaler | Managed replica scaling/KEDA-based features | ACA if sufficient |
| Admission | PSA, CEL, external admission, policy | Service-specific deployment controls | AKS if mandatory admission can be operated reliably |
| Upgrade ownership | Node/control-plane version strategy and workloads | More platform-managed | ACA lower orchestration burden |
| Stateful operators | Available, high operational responsibility | Not equivalent generic Kubernetes | Prefer managed financial data |
| Cost model | Nodes, cluster tier, add-ons, labor | Workload profile/consumption and labor | Compare measured equivalent workloads |
| Portability | Kubernetes API portable in principle; integrations differ | Azure-specific service contract | Exit exercise, not assumed portability |

Proposed mandatory gates: tenant isolation, financial correctness, private network/identity, digest verification, operational recovery, approved regulatory constraints. A failure cannot be outweighed by a cost or simplicity score. Illustrative weights after gates: operations 25%, placement flexibility 20%, runtime policy 20%, elasticity 15%, portability 10%, cost 10%. ACA scores [5,2,3,5,3,4] = 3.70; AKS scores [2,5,5,4,4,3] = 3.80. This scenario intentionally weights Kubernetes-specific needs heavily; no benchmark or production verdict. For a simple HTTP API, lower placement/policy weights and higher operations weight may reverse ranking. Record actual workload requirements before assigning weights.

### 3.3 Networking and storage selection

| Need | Candidate | Avoid |
|---|---|---|
| Internal service | ClusterIP, private DNS | Public NodePort for every service |
| Private external caller | Internal LB or private Gateway implementation | Assuming ClusterIP accessible from on-premises |
| Public customer entry | Approved WAF/APIM and private backend | Exposing node/control plane directly |
| Pod-level allow-list | Enforcing NetworkPolicy plus target IAM | Trust based only on Pod IP |
| Stable DNS per replica | Headless Service + StatefulSet | Persisting ephemeral Pod IP |
| Shared file data | Azure Files where suitable | Treating RWO disk as multi-node writable |
| Single-node block data | Azure Disk CSI | Hardcoding zone without scheduling plan |
| Financial database | Managed SQL MI compatibility assessment / SQL VM fallback | Production ledger on emptyDir |

### 3.4 Responsibility matrix

| Responsibility | Platform | Workload | Security/risk | Finance/data |
|---|---|---|---|---|
| Cluster/network/upgrade policy | A/R | C | C | I |
| Namespaced app manifests | C | A/R | C | I |
| Privileged grants/admission exemptions | R | C | A | I |
| Financial procedures and invariants | C | R | C | A |
| Independent reconciliation | I | C | C | A/R |
| Evidence custody and verification | R | R | A | C |
| Cloud spend | R | R | C | A |

A=accountable, R=responsible, C=consulted, I=informed; proposed, confirm organization-specific ownership. No self-approval for material privileged changes or financial reconciliation exceptions.

## 04 — Decision trees and selection criteria

### 4.1 Platform selection

```mermaid
flowchart TD
  A[Workload requirements] --> B{Requires OS-level control}
  B -->|Yes| VM[VM or VMSS evaluate]
  B -->|No| C{Required Kubernetes APIs or placement}
  C -->|No| D[Evaluate ACA or App Service first]
  C -->|Yes| E{Team can operate Kubernetes safely}
  E -->|No| F[Close capability gap or redesign]
  E -->|Yes| G[AKS candidate]
  D --> H[Mandatory security and financial gates]
  G --> H
  VM --> H
  H --> I{All gates passed}
  I -->|No| J[Block release]
  I -->|Yes| K[Compare measured SLO cost and risk]
```

### 4.2 Controller selection

```mermaid
flowchart TD
  A[Workload] --> B{Runs to completion}
  B -->|Yes| C{Scheduled repeatedly}
  C -->|Yes| D[CronJob with durable run key]
  C -->|No| E[Job with bounded retries]
  B -->|No| F{One agent per eligible node}
  F -->|Yes| G[DaemonSet]
  F -->|No| H{Requires stable ordinal or volume identity}
  H -->|Yes| I[StatefulSet or managed service]
  H -->|No| J[Deployment]
```

### 4.3 Recovery decision workflow

If a Pod is unhealthy, identify whether failure is scheduling, startup, readiness, application or dependency. A Pending Pod with FailedScheduling needs constraint/capacity diagnosis, not liveness tuning. An ImagePullBackOff needs digest, registry reachability, TLS and kubelet role checks. A CrashLoopBackOff needs prior logs/exit reason and resource/config diagnosis. A Running but unready Pod needs probe and dependency analysis. A healthy Pod with failed requests needs endpoint, DNS, route, TLS, authorization and SQL investigation. Restore serving capacity before retrying financial operations, but do not replay ambiguous transactions without checking durable idempotency. If node failure leaves an old writer uncertain, fence authority at SQL rather than trusting Kubernetes deletion. If a rollback would violate schema compatibility, choose controlled roll-forward or explicitly approved recovery.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository layout and ownership

```text
banking-platform/
  src/Payments.Api/                 canonical .NET 10 application
  src/Outbox.Relay/
  src/Settlement.Worker/
  src/Reconciliation.Job/
  src/Reporting.Job/
  tests/Unit/                       xUnit financial invariants
  tests/Integration/                Testcontainers fixtures
  tests/Cluster/                    black-box positive/negative probes
  infra/bicep/modules/aks/           platform-owned cluster root
  infra/bicep/modules/identity/      grant-owned workload federation
  infra/bicep/modules/network/       approved private routes and DNS
  infra/terraform-alternative/aks/  independent sandbox ownership/state
  k8s/base/                         shared workload templates
  k8s/overlays/local/               synthetic no-cloud fixture
  k8s/overlays/aks-dev/             Azure workload integration
  k8s/overlays/aks-prod/            proposed production overlay
  k8s/policies/                     versioned RBAC/network/admission
  .github/workflows/               trusted build and release
  pipelines/                       Azure DevOps alternative
  evidence/schema/                 result and approval contracts
```

The snippets below are separate files or illustrative excerpts. Do not deploy all of them as a concatenated YAML file. Pin exact SDK, image digest, Kubernetes minor version, provider/API version and tooling after compatibility checks. The local fixture is self-contained for HTTP rollout and network testing only; it intentionally does not implement payments or simulate real Azure identity. Integrate the canonical banking repository for financial tests. The Azure examples require preexisting approved networking and identity resources.

### 5.2 Local ASP.NET Core fixture (C# 14 / .NET 10)

Create `src/KubeLab/KubeLab.csproj`:

```xml
<Project Sdk="Microsoft.NET.Sdk.Web">
  <PropertyGroup>
    <TargetFramework>net10.0</TargetFramework>
    <LangVersion>14.0</LangVersion>
    <Nullable>enable</Nullable>
    <ImplicitUsings>enable</ImplicitUsings>
    <RestorePackagesWithLockFile>true</RestorePackagesWithLockFile>
  </PropertyGroup>
</Project>
```

`Program.cs`: only synthetic diagnostics; never return credentials or financial details. Kestrel binds port 8080, supports SIGTERM through Generic Host, and emits structured stdout logs. The readiness fixture deliberately has no SQL dependency; production readiness needs a bounded application-specific condition, not a broad dependency fan-out.

```csharp
using Microsoft.AspNetCore.Diagnostics.HealthChecks;
using Microsoft.Extensions.Diagnostics.HealthChecks;
var builder = WebApplication.CreateBuilder(args);
builder.Logging.AddJsonConsole();
builder.Services.AddHealthChecks()
    .AddCheck("self", () => HealthCheckResult.Healthy(), tags: ["live", "ready"]);
builder.Services.Configure<HostOptions>(o => o.ShutdownTimeout = TimeSpan.FromSeconds(20));
var app = builder.Build();
app.MapHealthChecks("/health/live", new HealthCheckOptions
{ Predicate = c => c.Tags.Contains("live") });
app.MapHealthChecks("/health/ready", new HealthCheckOptions
{ Predicate = c => c.Tags.Contains("ready") });
app.MapGet("/", (IConfiguration c) => Results.Ok(new
{
    service = "kube-lab", release = c["RELEASE_ID"] ?? "unknown",
    pod = Environment.GetEnvironmentVariable("HOSTNAME") ?? "local"
}));
app.Run();
```

`Dockerfile` (run from fixture directory). Replace both base arguments with approved platform or index digest references. Generate and review `packages.lock.json` before locked restore. Use an approved .NET 10 `global.json` SDK version. The numeric UID is illustrative, verify compatibility with base and file permissions. Do not use a shell-form entrypoint.

```dockerfile
ARG SDK_IMAGE
ARG RUNTIME_IMAGE
FROM ${SDK_IMAGE} AS build
WORKDIR /src
COPY KubeLab.csproj packages.lock.json ./
RUN dotnet restore --locked-mode
COPY Program.cs ./
RUN dotnet publish -c Release --no-restore -o /out /p:UseAppHost=false
FROM ${RUNTIME_IMAGE}
WORKDIR /app
COPY --from=build /out/ ./
ENV ASPNETCORE_HTTP_PORTS=8080
EXPOSE 8080
USER 1654
ENTRYPOINT ["dotnet","KubeLab.dll"]
```

Local build plan (unexecuted):

```bash
# Run only on a dedicated lab host with approved SDK/container tooling.
cd src/KubeLab
dotnet restore --use-lock-file
# Review and commit packages.lock.json, then verify locked restore.
dotnet restore --locked-mode
dotnet build -c Release --no-restore
: "${SDK_IMAGE:?approved mcr SDK image digest required}"
: "${RUNTIME_IMAGE:?approved ASP.NET runtime digest required}"
docker build --build-arg SDK_IMAGE="$SDK_IMAGE" \
  --build-arg RUNTIME_IMAGE="$RUNTIME_IMAGE" -t kube-lab:v1 .
# Record source commit, platform, image ID, base digests and scan results.
```

Local imported images can use unique nonmutable-by-convention tags with `IfNotPresent`; this is explicitly a local exception. Production uses registry-resolvable manifest/index digests and verifies signatures. The build fixture is not a financial endpoint. Do not use it for production deployment or claim it validates business authorization.

### 5.3 Local kind cluster and safety guard

Choose a pinned compatible kind node image; install a policy-capable CNI separately following its official version matrix. A default kind network alone must not be assumed to enforce NetworkPolicy. This fixture targets local `kind-bank-lab` and never uses the active production context. For network policy labs use a fresh cluster with default CNI disabled and an approved policy-capable CNI installation (validate its routing, DNS and readiness before continuing).

```yaml
# kind-lab.yaml — simple rollout lab; not policy-enforcement proof
kind: Cluster
apiVersion: kind.x-k8s.io/v1alpha4
nodes:
- role: control-plane
- role: worker
- role: worker
```

```bash
set -euo pipefail
: "${KIND_NODE_IMAGE:?pin a supported kindest/node digest}"
kind create cluster --name bank-lab --image "$KIND_NODE_IMAGE" --config kind-lab.yaml
LAB_CONTEXT=kind-bank-lab
kubectl --context "$LAB_CONTEXT" cluster-info
kubectl --context "$LAB_CONTEXT" wait --for=condition=Ready nodes --all --timeout=180s
kind load docker-image kube-lab:v1 --name bank-lab
# Abort if a command would write anywhere other than this dedicated cluster.
```

A policy-enabled variant sets `networking.disableDefaultCNI: true`, picks approved nonoverlapping pod/service ranges and installs a compatible CNI release via its documented pinned installation procedure. This guide deliberately does not select an unverified plugin version. Confirm nodes, CoreDNS and enforcement probe before claiming policy results. For k3d import the image using its documented import workflow; for Minikube use its supported image load command. Match architecture and cluster version. Local cloud emulators do not establish actual Entra or Service Bus cloud behavior.

### 5.4 Namespace, configuration, service account and workload YAML

```yaml
apiVersion: v1
kind: Namespace
metadata:
  name: bank-lab
  labels:
    pod-security.kubernetes.io/enforce: restricted
    pod-security.kubernetes.io/audit: restricted
    pod-security.kubernetes.io/warn: restricted
---
apiVersion: v1
kind: ServiceAccount
metadata:
  name: api
  namespace: bank-lab
automountServiceAccountToken: false
---
apiVersion: v1
kind: ConfigMap
metadata:
  name: api-config-v1
  namespace: bank-lab
immutable: true
data:
  RELEASE_ID: v1
---
apiVersion: apps/v1
kind: Deployment
metadata:
  name: payments-api
  namespace: bank-lab
spec:
  replicas: 2
  revisionHistoryLimit: 3
  minReadySeconds: 5
  progressDeadlineSeconds: 180
  selector:
    matchLabels: {app: payments-api}
  strategy:
    type: RollingUpdate
    rollingUpdate: {maxSurge: 1, maxUnavailable: 0}
  template:
    metadata:
      labels: {app: payments-api}
    spec:
      serviceAccountName: api
      automountServiceAccountToken: false
      terminationGracePeriodSeconds: 40
      securityContext:
        runAsNonRoot: true
        runAsUser: 1654
        runAsGroup: 1654
        seccompProfile: {type: RuntimeDefault}
      containers:
      - name: api
        image: kube-lab:v1
        imagePullPolicy: IfNotPresent
        ports:
        - {name: http, containerPort: 8080}
        envFrom:
        - configMapRef: {name: api-config-v1}
        securityContext:
          allowPrivilegeEscalation: false
          readOnlyRootFilesystem: true
          capabilities: {drop: [ALL]}
        resources:
          requests: {cpu: 250m, memory: 128Mi, ephemeral-storage: 64Mi}
          limits: {cpu: 1, memory: 512Mi, ephemeral-storage: 256Mi}
        startupProbe:
          httpGet: {path: /health/live, port: http}
          periodSeconds: 2
          failureThreshold: 30
        readinessProbe:
          httpGet: {path: /health/ready, port: http}
          periodSeconds: 3
          timeoutSeconds: 2
        livenessProbe:
          httpGet: {path: /health/live, port: http}
          periodSeconds: 10
          timeoutSeconds: 2
        volumeMounts:
        - {name: tmp, mountPath: /tmp}
      volumes:
      - name: tmp
        emptyDir: {sizeLimit: 64Mi}
---
apiVersion: v1
kind: Service
metadata:
  name: payments-api
  namespace: bank-lab
spec:
  type: ClusterIP
  selector: {app: payments-api}
  ports:
  - {name: http, port: 80, targetPort: http}
---
apiVersion: policy/v1
kind: PodDisruptionBudget
metadata:
  name: payments-api
  namespace: bank-lab
spec:
  minAvailable: 1
  selector:
    matchLabels: {app: payments-api}
```

Production uses signed digest, explicit approved Pod Security version labels (pin minor supported by target), topology spread, dedicated identity, TLS/authn and monitored readiness. The local Pod listens plain HTTP inside a synthetic isolated cluster and uses port-forward only for diagnostics; it does not demonstrate production TLS. Readiness/health port should not be publicly exposed. The quota and limit examples below are intentionally generous for the local cluster; adjust based on actual node capacity.

```yaml
apiVersion: v1
kind: ResourceQuota
metadata: {name: bank-budget, namespace: bank-lab}
spec:
  hard:
    requests.cpu: '4'
    requests.memory: 4Gi
    limits.cpu: '8'
    limits.memory: 8Gi
    pods: '12'
---
apiVersion: v1
kind: LimitRange
metadata: {name: container-defaults, namespace: bank-lab}
spec:
  limits:
  - type: Container
    default: {cpu: 500m, memory: 256Mi}
    defaultRequest: {cpu: 100m, memory: 64Mi}
```

Apply namespace separately before server-side dry run of namespaced resources. Verify fields and API compatibility. The following assumes `namespace.yaml`, `workloads.yaml` and `quota.yaml` have been split from the snippets.

```bash
set -euo pipefail
K=(kubectl --context kind-bank-lab)
"${K[@]}" apply -f namespace.yaml
"${K[@]}" apply --server-side --dry-run=server -f quota.yaml -f workloads.yaml
# diff exit 1 means expected change; other nonzero status is an error.
rc=0; "${K[@]}" diff --server-side -f workloads.yaml || rc=$?
[[ "$rc" -le 1 ]] || exit "$rc"
"${K[@]}" apply --server-side --field-manager=bank-lab-ci -f quota.yaml -f workloads.yaml
"${K[@]}" -n bank-lab rollout status deployment/payments-api --timeout=180s
"${K[@]}" -n bank-lab get deploy,rs,pod,svc,endpointslice -o wide
"${K[@]}" -n bank-lab get deployment payments-api -o json
# Run in separate terminal, loopback only; stop it after test.
"${K[@]}" -n bank-lab port-forward svc/payments-api 18080:80 --address 127.0.0.1
# In another terminal: curl --fail --max-time 5 http://127.0.0.1:18080/
```

A Service port-forward may select a Pod and does not prove ordinary ClusterIP routing. Use actual in-cluster probes below. Save status, object UIDs, image IDs, observedGeneration and condition timestamps; no tokens or sensitive data in public logs.

### 5.5 Network isolation and positive/negative probes

Apply only on policy-capable authorized cluster. Use a vetted digest-pinned diagnostic image containing `curl` and DNS tools and supporting numeric nonroot execution. Create a legitimate probe Pod with label `app: allowed-probe` and a denied one with label `app: denied-probe`; both use same namespace, resource constraints and security settings. Grant only the allowed probe egress to API and API ingress from allowed probe. DNS allows both to establish that denied request is not simply DNS failure. DNS labels/namespace vary by distro; inspect actual CoreDNS deployment. Policy must allow DNS UDP and TCP; test the actual data plane including Service translation. Local Pod-to-Pod probes are plain HTTP and do not replace AKS TLS tests.

```yaml
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: default-deny, namespace: bank-lab}
spec:
  podSelector: {}
  policyTypes: [Ingress, Egress]
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: dns-egress, namespace: bank-lab}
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
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: allow-api-ingress, namespace: bank-lab}
spec:
  podSelector:
    matchLabels: {app: payments-api}
  policyTypes: [Ingress]
  ingress:
  - from:
    - podSelector:
        matchLabels: {app: allowed-probe}
    ports:
    - {protocol: TCP, port: 8080}
---
apiVersion: networking.k8s.io/v1
kind: NetworkPolicy
metadata: {name: probe-egress, namespace: bank-lab}
spec:
  podSelector:
    matchLabels: {app: allowed-probe}
  policyTypes: [Egress]
  egress:
  - to:
    - podSelector:
        matchLabels: {app: payments-api}
    ports:
    - {protocol: TCP, port: 8080}
```

Probe manifest template (render `PROBE_IMAGE` with approved digest and `PROBE_NAME` with `allowed-probe` or `denied-probe`; do not apply literal placeholders):

```yaml
apiVersion: v1
kind: Pod
metadata:
  name: PROBE_NAME
  namespace: bank-lab
  labels: {app: PROBE_NAME}
spec:
  automountServiceAccountToken: false
  restartPolicy: Never
  securityContext:
    runAsNonRoot: true
    runAsUser: 10001
    seccompProfile: {type: RuntimeDefault}
  containers:
  - name: probe
    image: PROBE_IMAGE
    command: ["sleep", "600"]
    securityContext:
      allowPrivilegeEscalation: false
      readOnlyRootFilesystem: true
      capabilities: {drop: [ALL]}
    resources:
      requests: {cpu: 50m, memory: 32Mi}
      limits: {cpu: 200m, memory: 128Mi}
```

Run tests as an authorized lab operator with narrowly scoped exec permission (normal application identities must not have it). Ensure probe pods are Ready and DNS works on both before testing. A denied request must fail to establish an authorized connection; exact timeout/reset behavior is implementation-specific. Capture baseline before and after, target Pod IP and Service name, timestamps, policy and CNI version. Verify target still responds from allowed source immediately after negative test. Test cross-namespace source from a separately controlled namespace, including direct Pod IP and Service FQDN; include policy changes or label spoofing threats in control review. No unauthorized scanning.

```bash
K=(kubectl --context kind-bank-lab -n bank-lab)
"${K[@]}" exec allowed-probe -- nslookup payments-api.bank-lab.svc.cluster.local
"${K[@]}" exec denied-probe -- nslookup payments-api.bank-lab.svc.cluster.local
"${K[@]}" exec allowed-probe -- curl -fsS --max-time 5 http://payments-api/
# Record actual exit status, stdout/stderr; must not succeed.
if "${K[@]}" exec denied-probe -- curl -fsS --max-time 5 http://payments-api/; then
  echo 'FAIL: denied probe reached service' >&2; exit 1
fi
"${K[@]}" exec allowed-probe -- curl -fsS --max-time 5 http://payments-api/
```

A failed command is not automatically proof of a policy denial: inspect DNS, image/tools, exit code, endpoint health and network telemetry; classify unknown if baseline cannot be established. The ingress port is target Pod port; Service port mapping behavior must be tested under the chosen CNI. Application production overlay adds explicit egress to approved SQL, Redis, Service Bus, Vault, telemetry and Entra endpoints through approved paths; not `0.0.0.0/0` all-port egress. See prior networking guide for IPAM and routes.

### 5.6 RBAC and admission negative tests

```yaml
apiVersion: v1
kind: ServiceAccount
metadata: {name: release-agent, namespace: bank-lab}
automountServiceAccountToken: false
---
apiVersion: rbac.authorization.k8s.io/v1
kind: Role
metadata: {name: release-agent, namespace: bank-lab}
rules:
- apiGroups: [apps]
  resources: [deployments]
  resourceNames: [payments-api]
  verbs: [get, patch, update]
- apiGroups: [apps]
  resources: [replicasets]
  verbs: [get, list, watch]
- apiGroups: ['']
  resources: [pods, services]
  verbs: [get, list, watch]
---
apiVersion: rbac.authorization.k8s.io/v1
kind: RoleBinding
metadata: {name: release-agent, namespace: bank-lab}
subjects:
- kind: ServiceAccount
  name: release-agent
  namespace: bank-lab
roleRef:
  apiGroup: rbac.authorization.k8s.io
  kind: Role
  name: release-agent
```

This narrowly scoped updater cannot create deployments, create role bindings, list Secrets or directly exec into Pods via these rules. It can still change code that runs with the API's runtime permissions; that indirect privilege requires signed artifacts, protected release gates and admission enforcement. `resourceNames` does not restrict create in the general case. An administrator bootstrap owns RBAC and namespace creation. Use `kubectl auth can-i` for initial checks with authorized impersonation, then test actual limited credential to verify real behavior. For watch/list with resourceNames, specific field selectors may be necessary; avoid granting unnecessary discovery. Negative tests against actual credential are stronger than impersonation alone.

```bash
K=(kubectl --context kind-bank-lab)
SA=system:serviceaccount:bank-lab:release-agent
"${K[@]}" auth can-i patch deployment/payments-api -n bank-lab --as="$SA"
"${K[@]}" auth can-i get secrets -n bank-lab --as="$SA"
"${K[@]}" auth can-i patch deployment/payments-api -n other-lab --as="$SA"
"${K[@]}" auth can-i create rolebindings -n bank-lab --as="$SA"
"${K[@]}" auth can-i create pods/exec -n bank-lab --as="$SA"
```

PSA negative fixture: take the existing valid local Deployment template, create a distinct lab Pod name, set `securityContext.privileged: true` on container and submit with `--dry-run=server`; expect Restricted policy refusal. Do not actually run privileged containers. Verify policy's error identifies intended control, not an unrelated schema mistake. Positive dry-run with unchanged restricted settings must pass. For production add digest pin validation, trusted signer validation, allowed service accounts, namespace scope, approved registries, read-only root, resource budget and no host namespaces. CEL policy example for digest shape (not signature verification) on supported API versions:

```yaml
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicy
metadata: {name: require-digest}
spec:
  failurePolicy: Fail
  matchConstraints:
    resourceRules:
    - apiGroups: ['']
      apiVersions: [v1]
      operations: [CREATE, UPDATE]
      resources: [pods]
  validations:
  - expression: "object.spec.containers.all(c, c.image.matches('^.+@sha256:[a-f0-9]{64}$'))"
    message: 'App containers must use a sha256 digest'
---
apiVersion: admissionregistration.k8s.io/v1
kind: ValidatingAdmissionPolicyBinding
metadata: {name: require-digest-lab}
spec:
  policyName: require-digest
  validationActions: [Deny]
  matchResources:
    namespaceSelector:
      matchLabels: {bank.example/digest-required: 'true'}
```

This excerpt checks ordinary containers only; extend to init and ephemeral containers and relevant subresources as applicable, namespace labels controlled by platform. Do not bind to `bank-lab` until local tags are replaced by approved registry digests. Audit/warn first in a governed test namespace, then enforce after negative tests. Validate cluster version supports API and CEL expression. External signature verifier must check exact artifact digest, trusted signer/issuer and provenance, fail closed where mandated, and have an authorized recovery procedure. Do not claim this policy alone verifies signatures.

### 5.7 Rollout, rollback and Pod failure lab

Build a second verified fixture `kube-lab:v2` using same approved build contract, load into local nodes, create immutable `api-config-v2` with `RELEASE_ID=v2`, and change both image and ConfigMap reference in a reviewed copy of Deployment. Do not change selector. Use SSA same field manager as original. Repeatedly issue bounded in-cluster GETs via allowed probe during rollout, capture success rate and release IDs. Avoid port-forward as primary continuity measure because selected Pod may disappear. Use actual Service path. The local update changes only diagnostics, not database. In banking overlay, require N/N-1 schema/message compatibility and durable financial tests before rollback.

```bash
K=(kubectl --context kind-bank-lab -n bank-lab)
kind load docker-image kube-lab:v2 --name bank-lab
"${K[@]}" apply --server-side --field-manager=bank-lab-ci -f release-v2.yaml
"${K[@]}" rollout status deployment/payments-api --timeout=180s
"${K[@]}" rollout history deployment/payments-api
"${K[@]}" get rs,pods -o wide
# Prefer reapplying the reviewed v1 manifest in Git-driven systems.
"${K[@]}" rollout undo deployment/payments-api
"${K[@]}" rollout status deployment/payments-api --timeout=180s
# Reconcile imperative rollback to Git/SSA ownership before resuming automation.
```

After a stable baseline, select exactly one owned API Pod, record UID and readiness, delete it normally (no forced zero grace), watch replacement and EndpointSlice readiness. Bound request load, preserve evidence. Never delete production nodes/Pods without approval. A deletion command can succeed while workload recovery fails. Stop test if serving capacity falls below agreed limit. Compare old/new UID, recovery duration, error rate and durable state. PDB does not prevent direct deletion and does not replace rollout limits.

```bash
K=(kubectl --context kind-bank-lab -n bank-lab)
"${K[@]}" get pods -l app=payments-api -o wide
# Set this explicitly to one reviewed lab-owned Pod name.
: "${LAB_POD:?select one payments-api lab Pod}"
"${K[@]}" get pod "$LAB_POD" -l app=payments-api -o json
# Independently confirm matching label/owner before executing.
"${K[@]}" delete pod "$LAB_POD" --wait=true --timeout=120s
"${K[@]}" rollout status deployment/payments-api --timeout=180s
"${K[@]}" get pods -l app=payments-api -o wide
"${K[@]}" get endpointslice -l kubernetes.io/service-name=payments-api
```

### 5.8 Worker and job templates (banking integration excerpts)

Use separate verified images and service accounts for each workload. Replace all `REGISTRY/...@sha256:DIGEST` placeholders with verified actual digests; manifests are not runnable as written. Worker code must honor SIGTERM, stop accepting work and release/expire leases safely. Service Bus PeekLock processing completes only after durable inbox/business commit. If completion fails after commit, redelivery returns same business outcome without another financial posting. Lock duration, auto-renew, prefetch, maximum concurrency and SQL budget must be sized jointly. Never scale an outbox poller using CPU alone; measure pending age and SQL contention. Prefer low bounded concurrency and explicit backpressure.

```yaml
apiVersion: apps/v1
kind: Deployment
metadata: {name: settlement-worker, namespace: bank-settlement}
spec:
  replicas: 2
  selector:
    matchLabels: {app: settlement-worker}
  template:
    metadata:
      labels:
        app: settlement-worker
        azure.workload.identity/use: 'true'
    spec:
      serviceAccountName: settlement
      automountServiceAccountToken: false
      terminationGracePeriodSeconds: 60
      securityContext:
        runAsNonRoot: true
        runAsUser: 1654
        seccompProfile: {type: RuntimeDefault}
      containers:
      - name: worker
        image: REGISTRY/settlement@sha256:DIGEST
        env:
        - {name: Worker__MaxConcurrentCalls, value: '8'}
        securityContext:
          allowPrivilegeEscalation: false
          readOnlyRootFilesystem: true
          capabilities: {drop: [ALL]}
        resources:
          requests: {cpu: 500m, memory: 256Mi}
          limits: {cpu: 1, memory: 768Mi}
        volumeMounts:
        - {name: tmp, mountPath: /tmp}
      volumes:
      - name: tmp
        emptyDir: {sizeLimit: 64Mi}
```

The relay uses analogous Deployment with its own image/identity and outbox lease contract; never reuse settlement identity. Worker health should measure its own loop progress and bounded initialization, not expose unrestricted diagnostics. Production implement suitable probes for actual worker health endpoints/commands; avoid liveness depending on broker availability.

```yaml
apiVersion: batch/v1
kind: CronJob
metadata: {name: reconciliation, namespace: bank-recon}
spec:
  schedule: '15 * * * *'
  timeZone: Etc/UTC
  concurrencyPolicy: Forbid
  startingDeadlineSeconds: 300
  successfulJobsHistoryLimit: 3
  failedJobsHistoryLimit: 5
  suspend: true # Enable only after approved run-key and recovery tests.
  jobTemplate:
    spec:
      completions: 1
      parallelism: 1
      backoffLimit: 2
      activeDeadlineSeconds: 900
      ttlSecondsAfterFinished: 86400
      template:
        metadata:
          labels:
            app: reconciliation
            azure.workload.identity/use: 'true'
        spec:
          serviceAccountName: recon
          automountServiceAccountToken: false
          restartPolicy: Never
          securityContext:
            runAsNonRoot: true
            runAsUser: 1654
            seccompProfile: {type: RuntimeDefault}
          containers:
          - name: reconcile
            image: REGISTRY/reconciliation@sha256:DIGEST
            securityContext:
              allowPrivilegeEscalation: false
              readOnlyRootFilesystem: true
              capabilities: {drop: [ALL]}
            resources:
              requests: {cpu: 500m, memory: 256Mi}
              limits: {cpu: 1, memory: 768Mi}
            volumeMounts:
            - {name: tmp, mountPath: /tmp}
          volumes:
          - name: tmp
            emptyDir: {sizeLimit: 64Mi}
```

Use business period + tenant + reconciliation definition/version as durable run key, not Pod UID or a nondeterministic current timestamp. Pass explicit period for manual Jobs, persist run status and independently compare expected vs posted records. CronJob scheduled timestamp annotation is version-dependent and on Jobs, not automatically exposed to application containers. A scheduler adapter may create Jobs with explicit validated parameters. Reporting uses a separate CronJob/image/read authority. Recovery procedure handles missing period, repeated run, partially completed evidence and superseded report; never self-correct ledger discrepancies without governed financial workflow.

### 5.9 AKS infrastructure and workload identity (illustrative Bicep modules)

The platform team supplies the approved node subnet, private DNS/routing, outbound paths, cluster identity grants and separate registry. Validate actual ARM API version, region/SKU availability and policies before use. This module is an excerpt, not a full landing zone; private API DNS, firewall/UDR integration, monitoring, separate user pool, Azure RBAC assignments and private endpoints are separate owned modules. Use a pre-granted user-assigned cluster identity. Do not grant subscription Owner to deployment or kubelet identities.

```bicep
// modules/aks/main.bicep — proposed, uncompiled
param name string
param location string = resourceGroup().location
param nodeSubnetId string
param clusterIdentityId string
param kubernetesVersion string
param vmSize string
param podCidr string
param serviceCidr string
param dnsServiceIP string
resource aks 'Microsoft.ContainerService/managedClusters@2024-10-01' = {
  name: name
  location: location
  sku: { name: 'Base', tier: 'Standard' }
  identity: {
    type: 'UserAssigned'
    userAssignedIdentities: { '${clusterIdentityId}': {} }
  }
  properties: {
    dnsPrefix: name
    kubernetesVersion: kubernetesVersion
    enableRBAC: true
    disableLocalAccounts: true
    aadProfile: { managed: true, enableAzureRBAC: true }
    apiServerAccessProfile: { enablePrivateCluster: true }
    oidcIssuerProfile: { enabled: true }
    securityProfile: { workloadIdentity: { enabled: true } }
    agentPoolProfiles: [
      {
        name: 'system'
        mode: 'System'
        count: 3
        vmSize: vmSize
        osType: 'Linux'
        type: 'VirtualMachineScaleSets'
        vnetSubnetID: nodeSubnetId
        maxPods: 50
      }
    ]
    networkProfile: {
      networkPlugin: 'azure'
      networkPluginMode: 'overlay'
      networkDataplane: 'cilium'
      podCidr: podCidr
      serviceCidr: serviceCidr
      dnsServiceIP: dnsServiceIP
      outboundType: 'userDefinedRouting'
    }
  }
}
output clusterId string = aks.id
output issuer string = aks.properties.oidcIssuerProfile.issuerURL
```

This configuration assumes a supported Cilium/Overlay combination and working UDR egress to required AKS destinations; it may be rejected by an actual API version, policy or SKU. Check documentation, Bicep build, what-if, and private runner access before any deployment. For production, explicitly design zones, user pools, surge, autoscaling, patch/upgrade policy and resource reservations in Guide 09. The `system` pool here is only a starting fixture; add a separate user pool using approved managedClusters/agentPools module, node subnet and capacity budget. Do not schedule banking production workloads on a lab system-only pool.

```bicep
// modules/identity/federation.bicep — privileged grant pipeline owns
param identityName string
param federationName string
param issuer string
param namespace string
param serviceAccount string
resource identity 'Microsoft.ManagedIdentity/userAssignedIdentities@2023-01-31' existing = {
  name: identityName
}
resource fic 'Microsoft.ManagedIdentity/userAssignedIdentities/federatedIdentityCredentials@2023-01-31' = {
  parent: identity
  name: federationName
  properties: {
    issuer: issuer
    subject: 'system:serviceaccount:${namespace}:${serviceAccount}'
    audiences: ['api://AzureADTokenExchange']
  }
}
output clientId string = identity.properties.clientId
```

```yaml
apiVersion: v1
kind: ServiceAccount
metadata:
  name: settlement
  namespace: bank-settlement
  annotations:
    azure.workload.identity/client-id: APPROVED_SETTLEMENT_CLIENT_ID
# Disable ordinary Kubernetes API token mount if unnecessary;
# the workload identity webhook projects a separate federation token.
automountServiceAccountToken: false
```

Grant the identity Azure Service Bus Data Receiver at the approved queue/subscription scope and create an Entra SQL database principal restricted to settlement procedures. Avoid granting SQL server admin or namespace-wide Secret read. Create separate sender identity for relay, and read-only SQL identity for reconciliation. Grant Key Vault Secrets User only to workloads requiring particular secrets, at appropriate scope and vault authorization mode. Kubelet identity requires registry pull permission, not the settlement identity. Obtain its actual principal ID from the cluster configuration and use the appropriate ACR authorization mode. Separate ACR push principal, build signer and deployment principal.

### 5.10 .NET cloud runtime integration contract

Reuse Guide 05 credential design: deterministic `WorkloadIdentityCredential` on AKS with supported Azure.Identity package; managed identity credential on ACA; explicit developer credential only in local development. Reuse client instances and their caches. Pin reviewed dependency versions, compile and test against actual selected services. The following is an excerpt to integrate into canonical host, not a complete application.

```csharp
using Azure.Core;
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Security.KeyVault.Secrets;
using Microsoft.EntityFrameworkCore;

// Production AKS only. Configuration values are nonsecret approved endpoints.
builder.Services.AddSingleton<TokenCredential>(_ => new WorkloadIdentityCredential());
builder.Services.AddSingleton(sp => new ServiceBusClient(
    builder.Configuration["Bus:FullyQualifiedNamespace"]!,
    sp.GetRequiredService<TokenCredential>()));
builder.Services.AddSingleton(sp => new SecretClient(
    new Uri(builder.Configuration["Vault:Uri"]!),
    sp.GetRequiredService<TokenCredential>()));
// Use supported SqlClient workload identity connection authentication;
// connection string contains no password. Verify package version support.
builder.Services.AddDbContextPool<PaymentsDbContext>(o => o.UseSqlServer(
    builder.Configuration.GetConnectionString("Payments")));
```

Illustrative SQL connection string: `Server=tcp:<approved-sql-fqdn>,1433;Database=Payments;Authentication=Active Directory Workload Identity;User Id=<workload-client-id>;Encrypt=True;TrustServerCertificate=False;Max Pool Size=20;`. Check Microsoft.Data.SqlClient version and supported authentication modes, UAMI client ID, SQL MI endpoint/port and private DNS. Prefer provider-managed token refresh; do not inject a static expired token into a long-lived pool. EF Core DbContext pooling is not the same as connection pooling. Dispose contexts per unit of work; never use one context concurrently. Azure Managed Redis uses Entra authentication with token renewal on persistent connections, as described in Guide 05. Reuse multiplexer and bound fallback to SQL; do not turn Redis failure into uncontrolled load on ledger.

Worker correctness skeleton (pseudocode in C#):

```csharp
// Existing financial transaction procedure is authoritative.
async Task HandleAsync(ProcessMessageEventArgs args)
{
    var eventId = ParseValidatedEventId(args.Message);
    // Must atomically commit durable inbox + authorized financial effect.
    // A duplicate event returns recorded result without reposting.
    await settlement.ApplyOnceAsync(eventId, args.CancellationToken);
    // If completion fails after commit, redelivery is safe by design.
    await args.CompleteMessageAsync(args.Message, args.CancellationToken);
}
```

Use `AutoCompleteMessages=false`, bounded MaxConcurrentCalls, lock renewal and poison-message handling with approved dead-letter workflow. A failed database transaction must not complete the message. Do not swallow cancellation or acknowledge work simply to drain quickly. Outbox relay marks send result using durable lease and idempotent event identifier; duplicate broker sends remain possible and are handled by consumer. A reconciliation Job has no posting procedure permission. Use xUnit and Testcontainers against canonical SQL Server 2022 baseline with actual schema/procedures; verify MI compatibility separately. Include tenant/maker-checker, duplicate command, duplicate delivery, crash after commit before ack, direct DML denial and independent reconciliation tests. Local Redis or messaging fixtures do not prove Azure service authentication/lock behavior.

### 5.11 HPA, topology and persistent storage examples

```yaml
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata: {name: payments-api, namespace: bank-lab}
spec:
  scaleTargetRef: {apiVersion: apps/v1, kind: Deployment, name: payments-api}
  minReplicas: 2
  maxReplicas: 6
  metrics:
  - type: Resource
    resource:
      name: cpu
      target: {type: Utilization, averageUtilization: 65}
  behavior:
    scaleDown:
      stabilizationWindowSeconds: 300
```

Requires a working resource metrics API and adequate namespace/node capacity. Do not apply in the base rollout experiment unless deliberately testing HPA; remove SSA ownership conflict with Deployment replicas through reviewed procedure. The production Pod template adds topology spread, with actual eligible nodes and zones validated:

```yaml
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
```

Do not assume these constraints create capacity or guarantee a zone-loss SLO. A strict zone spread can block scheduling during constrained recovery; test eligible domains, autoscaler behavior and controlled relaxation under approval. PDB protects only relevant eviction requests (V-REF R20), not all failures or Deployment rollouts. Use `maxUnavailable: 0` or measured capacity plan for critical API updates, bounded surge and actual healthy endpoint checks.

A lab PVC uses a discovered existing StorageClass, not hardcoded provider defaults:

```yaml
apiVersion: v1
kind: PersistentVolumeClaim
metadata: {name: lab-state, namespace: bank-lab}
spec:
  accessModes: [ReadWriteOnce]
  storageClassName: APPROVED_LAB_CLASS
  resources:
    requests: {storage: 1Gi}
```

Mount into a separate restricted test Pod and write a synthetic marker. Delete the Pod normally and reattach the claim to another Pod; verify marker and actual backing volume. Test wrong-zone scheduling and reclaim behavior on a dedicated disposable claim. Never delete production PVC to demonstrate recovery. StatefulSet example design: `serviceName: lab-headless`, `replicas: 2`, Pod label matching headless Service, `volumeClaimTemplates` for one PVC per ordinal, non-root writable data directory. Stable ordinal is not replicated data; test actual app replication separately. Azure Disk/File CSI experiments require an approved AKS environment; local provisioner is not equivalent.

### 5.12 Terraform independent alternative and CI/CD

Terraform alternative manages a separate authorized sandbox subscription or explicitly disjoint resource scope; separate remote state and identities from Bicep. Pin tested AzureRM provider and dependency lock; private Azure Storage backend with Entra data-plane access and locking. Example intentionally incomplete because subnet permissions and provider features are environment-specific:

```hcl
resource "azurerm_kubernetes_cluster" "lab" {
  name                = var.cluster_name
  location            = var.location
  resource_group_name = var.resource_group_name
  dns_prefix          = var.cluster_name
  kubernetes_version  = var.kubernetes_version
  private_cluster_enabled = true
  oidc_issuer_enabled     = true
  workload_identity_enabled = true
  default_node_pool {
    name = "system"
    node_count = 2
    vm_size = var.vm_size
    vnet_subnet_id = var.node_subnet_id
  }
  identity { type = "SystemAssigned" }
  network_profile {
    network_plugin = "azure"
    network_plugin_mode = "overlay"
    pod_cidr = var.pod_cidr
    service_cidr = var.service_cidr
    dns_service_ip = var.dns_service_ip
    outbound_type = "userDefinedRouting"
  }
}
```

Before use add Entra authorization/local-account restrictions, approved network-policy mode, cluster identity preauthorization (prefer pregranted UAMI if required), private DNS, node-pool separation and governed egress. Validate provider schema; this excerpt does not satisfy the full security baseline. Run `terraform init -lockfile=readonly`, `validate`, reviewed saved plan, apply exact approved plan, verify actual endpoints and negative tests. Destroy only after reviewed scope/data-retention check. Do not store plan/state as unprotected CI artifacts; they may include sensitive data. No overlapping tool ownership.

GitHub Actions proposed pipeline: PR lint/compile/test/scan without deployment credentials; build trusted immutable digest; record SBOM, provenance and signature; server-side dry-run and diff using target-scoped identity; independently approve exact digest and manifest revision; use protected environment and OIDC on isolated runner with private API path; deploy through SSA; wait for rollout; run positive and negative probes; reconcile financial records; publish signed evidence manifest. Azure DevOps alternative uses workload identity federation service connection scoped to authorized subscription plus separate cluster API permissions and environment approvals. ARM authentication alone does not authorize Kubernetes API. Pin action versions by reviewed commit SHA and tool versions. Do not export cluster-admin kubeconfig or long-lived service account token. Use Entra/kubelogin supported method and check `kubectl auth can-i` against actual deploy identity.

### 5.13 Integrated laboratories

All labs below are proposed, unexecuted. Record exact tooling, cluster context, node architecture, source and image digests, start/end UTC, expected vs actual results, raw redacted evidence, cost and cleanup. Use one dedicated synthetic environment, establish a positive baseline before each negative test, never target production. For managed exercises create only required services after budget approval. Stop on unexpected write scope or invariant failure. Cleanup only resources in reviewed lab ownership registry; retain independent evidence.

| Lab | Procedure and expected evidence | Cleanup |
|---|---|---|
| L01 | Inspect API discovery, namespaced and cluster scopes; capture `api-resources` and `explain` | None |
| L02 | Create pinned kind cluster; record node versions and Ready conditions | Delete dedicated cluster at end |
| L03 | Compare k3d/Minikube using same fixture and record capability gaps | Delete comparison clusters |
| L04 | Build locked .NET fixture, record digest/ID and nonroot metadata | Remove lab images if unneeded |
| L05 | SSA apply twice; record stable desired state and managedFields | Delete owned manifest |
| L06 | Two field managers change same field; observe conflict and reviewed resolution | Restore original ownership |
| L07 | Dry-run valid and invalid manifests; inspect admission results | No persisted negative fixture |
| L08 | Watch Deployment → ReplicaSet → Pod owner references and UID | Restore baseline |
| L09 | Observe scheduling events with feasible and impossible CPU request | Remove Pending fixture |
| L10 | Add lab-only taint/affinity and verify placement decisions | Restore node labels/taints |
| L11 | Test ResourceQuota/LimitRange using bounded dry-run | Remove lab quota only after tests |
| L12 | Compare Pod/container states during controlled crash | Remove faulty deployment |
| L13 | Validate readiness/startup/liveness separately with controlled fixture | Restore valid probes |
| L14 | Resolve Service FQDN and inspect EndpointSlices | Remove diagnostic Pod |
| L15 | Misalign Service selector in separate fixture; observe empty endpoints | Restore selector |
| L16 | Compare ClusterIP, headless Service and local LB capability | Delete test Services |
| L17 | Install approved policy-capable CNI in isolated variant; verify baseline | Delete variant cluster |
| L18 | Default-deny and explicit DNS egress; verify DNS and blocked request | Restore approved policies |
| L19 | Allow named probe, deny sibling and other namespace; capture both positive baselines | Delete probe Pods |
| L20 | Apply Role/RoleBinding; test patch allowed, secrets/grants denied with actual principal | Revoke fixture grants |
| L21 | PSA restricted positive and privileged negative server dry-run | Keep no privileged Pod |
| L22 | Digest admission shape and trusted signature verifier positive/negative fixtures | Remove test binding |
| L23 | Versioned ConfigMap update and controlled rollout; compare env versus mount | Delete unused lab config |
| L24 | Projected service-account token audience test without logging token | Delete test identity |
| L25 | Rolling update v1→v2 during bounded requests; record endpoint availability | Keep approved version |
| L26 | Compatible rollback; inspect history and Git reconciliation | Restore desired revision |
| L27 | Delete one owned Pod normally; measure replacement and request errors | Restore steady replicas |
| L28 | Compare PDB-controlled eviction vs direct deletion in lab; record semantics | Restore PDB and node state |
| L29 | Run HPA with controlled load and resource metrics; inspect scaling/limits | Remove HPA and reconcile replicas |
| L30 | Observe CPU throttling and bounded memory failure in dedicated fixture | Remove stress fixture |
| L31 | PVC marker survives Pod replacement; check reclaim policy separately | Retire only disposable volumes |
| L32 | Job duplicate run key; demonstrate durable duplicate handling in canonical fixture | Retain evidence, remove Jobs |
| L33 | CronJob suspend/resume and missed-run handling with synthetic schedule | Suspend/delete fixture |
| L34 | Bicep private AKS preview and scoped deployment (if approved) | Reviewed resource retirement |
| L35 | AKS workload identity access to designated Key Vault secret metadata/value in memory, never log value | Revoke lab grants |
| L36 | Wrong federation subject/identity and cross-environment access denied | Remove negative identity |
| L37 | Private ACR pull via kubelet and wrong-repository denial | Remove lab artifact only if unused |
| L38 | Azure Disk/File CSI and Key Vault CSI supported configuration, rotation/reload tests | Retire dedicated claims/secrets |
| L39 | OTel traces, Container Insights and Prometheus metrics; verify redaction/receipt | Remove lab telemetry agents |
| L40 | Independently owned Terraform plan/apply/validate/destroy lab | Review state and residual bills |
| L41 | SQL financial invariants, ambiguous commit, outbox/inbox and independent reconciliation | Preserve evidence, retire synthetic data |
| L42 | Bounded benchmark, node/Pod recovery and approved cost review | Remove load generator |
| L43 | Integrated acceptance with artifact-bound evidence and denied paths | Retire complete owned sandbox |

For L32/L41 use actual canonical procedures and tests from Phase 04; they are not implemented by the HTTP fixture. For L28 do not drain a shared host or bypass eviction safeguards; exercise a dedicated local node after verifying capacity. Guide 09 expands controlled node drain/upgrade architecture.

## 06 — Enterprise banking scenarios

### 6.1 Payment API release and schema evolution

Current release N writes through approved SQL procedures and records tenant, maker/checker and idempotency key. Release N+1 introduces optional read-model metadata. Add compatible schema first, prove N and N+1 can coexist, deploy new image by digest, check rollout and actual transactions, then migrate data and remove obsolete schema only after rollback window closes. Never roll back SQL blindly with Deployment rollback. A duplicate client retry after Pod termination must return same committed business result. Record unique committed and independently reconciled transactions, not only HTTP successes. If mismatch exists, stop promotion and escalate to financial control. SLO alone cannot waive invariant failure.

### 6.2 Broker backlog during node failure

A worker loses its node after SQL settlement commit but before Service Bus complete. Lock expires and another worker receives the message. Durable inbox recognizes event ID and returns prior result without double debit. A new Pod UID is irrelevant to financial identity. Autoscaling increases workers only within measured SQL/broker capacity. If SQL saturates, cap receiver concurrency and allow backlog under approved age SLO rather than producing unbounded retries. Reconciliation independently detects missing/duplicate effects. Evidence: message ID, database transaction correlation, inbox record, broker disposition and independent expected/actual comparison; never log sensitive payloads.

### 6.3 Cross-tenant and cross-environment attack prevention

A dev service account can reach its own synthetic services only; prod data routes and Azure grants deny dev. A production API Pod with valid identity must still deny a request for another tenant's account or self-approval. Test network denial and identity denial independently: a blocked network cannot establish a target authorization denial. Use an approved reachable negative fixture with correct TLS but wrong principal to isolate authz. Namespaces alone do not prevent cross-namespace requests. Platform prevents unapproved workload mutation or label spoofing; RBAC and admission guard indirect authority. Financial transaction guard verifies current entitlement in SQL and records immutable effect/audit evidence.

### 6.4 Registry outage and compromised image

Existing Pods may continue while new Pods cannot pull images. Freeze rollout, preserve healthy capacity, investigate ACR private DNS, TLS, repository grants and approved digest availability. Do not switch to public untrusted image or enable broad registry admin. Ensure active and approved rollback digests and associated signatures remain retained/replicated. If image suspected compromised, invoke authorized incident procedure: quarantine affected digest, preserve evidence, assess runtime identities, revoke/rotate as needed, deploy clean verified artifact and reconcile transactions. New image scan does not close compromise until actual target denial and financial evidence are verified.

### 6.5 Independent scheduled reconciliation

CronJob schedule is approximate and duplicate/missed Jobs can occur. Reconciliation stores period/tenant/version run key and reads authoritative ledger plus independently sourced expected instructions. Partial evidence write must be retryable with deduplication. Reporting must not share posting identity. Missed period alerts even if latest Pod is healthy. An overdue or mismatched reconciliation blocks release according to risk policy; do not use same projection as both expected and actual. Retain audit receipts separately from ephemeral Job logs.

### 6.6 Regional disaster recovery

A secondary AKS cluster restores configuration from trusted Git and pulls approved digests using separate regional identity and private DNS. Application storage and SQL recovery follow approved data-residency and backup contracts. No second active financial writer: durable epoch/fence in authoritative storage must reject stale region even if its network and Pods still run. Verify effective database writer fencing before changing routing, then reconcile pending outbox, inbox and settlement. Kubernetes readiness, StatefulSet ordinal and leader-election Lease are not cross-region financial fencing. Measure RTO from service impact to correct reconciled service, and RPO from actual recovered durable data. Guide 11 expands multi-region recovery.

## 07 — Performance, security and operations

### 7.1 CPU, memory and Pod density workbook (P)

Assume a user node has 8 vCPU and 32 GiB physical memory. Measured allocatable is assumed 7.5 vCPU, 29 GiB. Node agents request 500m and 2 GiB. Reserve another 1 vCPU and 3 GiB as operational headroom. Available application budget is 6 vCPU and 24 GiB. API Pod requests 500m CPU and 1 GiB memory. CPU density=floor(6000/500)=12 Pods; memory density=floor(24/1)=24. If maxPods=50 and agents count 5, Pod-slot density=45. Effective homogeneous density=min(12,24,45)=12 Pods/node. Mixed workloads require multidimensional bin-packing, not dividing totals independently. Init containers and sidecars affect effective requests; check actual Kubernetes resource calculation and Pod overhead. Include ephemeral storage and topology limits.

At peak 1,200 req/s and 4 ms CPU/request, CPU demand=4.8 cores. A 500m request operated at 65% CPU utilization provides 0.325 core per replica. Required replicas=ceil(4.8/0.325)=15. This is a service-demand model, not empirical throughput. If each replica limits active DB work to 8 and max pool size 20, 15 replicas imply up to 120 active DB requests and 300 possible connections per connection pool. If rollout surge 4 plus terminating overlap 2, peak 21 replicas gives 168 active requests and 420 possible connections. Cap scale based on downstream capacity, number of distinct connection strings, workers and migration pools. If SQL can allow only 150 active requests, peak API budget must be reduced to floor((150-reserved worker demand)/21), or change rollout/scale plan. Connection pooling does not guarantee all pools open maximum but plan worst case.

For memory, suppose a 1 GiB Pod has 420 MiB managed heap, 140 MiB GC headroom, 120 MiB native/runtime, 60 MiB stacks, 80 MiB buffers, 40 MiB telemetry and 80 MiB reserve. Total 940 MiB, remaining 84 MiB. Container memory limits include more than managed heap. Measure RSS/working set, GC pauses, allocation rate, native memory and cgroup events; do not infer safety from heap size. CPU throttling may increase latency even with modest average CPU; correlate throttled periods with request tail latency and ThreadPool queue. `dotnet-counters`, `dotnet-trace`, `dotnet-dump` in authorized diagnostic workflows; dumps may contain sensitive data, never broadly expose.

### 7.2 Zone failure and rollout surge

Assume 15 required API replicas and 3 evenly distributed zones. Need N such that N-ceil(N/3)>=15; smallest N=23 (23-8=15), or 24 for equal 8/zone. With density 12 Pods/node, one node per zone could fit 8 API Pods in the simplified example; mixed worker/agent budgets may require more. If three nodes total and one zone lost, surviving 2 nodes have 24 nominal app slots but only 16 currently healthy API replicas for N=24. Scheduling recovery requires actual eligible capacity and time, not just arithmetic. During rolling release maxSurge=25% of 24 = ceil(6)=6; maxUnavailable=0. Nominal peak 30 Pods; terminating overlap 3 yields 33. Three nodes have 36 nominal slots before other workload demand. If one zone down, two nodes cannot host 33. Suspend or replan rollout during degraded capacity. PDB minAvailable=18 for 24 desired allows up to 6 voluntary disruptions when all healthy, but one-zone loss already leaves 16, blocking further applicable evictions. PDB is not a protection against node loss. Distinguish steady, failure and rollout budgets; never assume all three conditions can coexist.

### 7.3 AKS Overlay IP calculations (V-REF R30/R31)

Use independent IPAM verification. Example from approved-style address plan: node subnet `10.40.5.0/24` (Guide 04 illustrative production AKS allocation); ordinary Azure IPv4 usable addresses=256-5=251 before extra provider requirements. Overlay Pod CIDR `10.240.0.0/16` and Service CIDR `10.241.0.0/20`, DNS `10.241.0.10` are proposed separate ranges, not verified against real networks. A /16 contains 2^(24-16)=256 /24 blocks. Azure CNI Overlay assigns one /24 per node, independent of configured maxPods. For 60 maximum nodes + 12 upgrade surge + 8 future/repair allowance=80 nodes, 80 blocks used, 176 theoretical blocks left. /18 provides only 64 blocks and cannot meet plan. /17 provides 128 blocks; /16 leaves more growth. Node subnet 251 ordinary addresses covers 80 node IPs in simple model, but reserve private infrastructure, other consumers and actual AKS rules. MaxPods=50 permits at most 50 Pods/node, not 256. Service CIDR /20 contains 4096 total addresses; do not assume all usable due to system/reserved allocation and service count limits. Validate no overlap, region-specific limits, CIDR expansion support, peering and on-prem routes. Overlay source NAT can obscure Pod source addresses outside cluster; preserve workload identity and telemetry.

For comparison, flat CNI model with one routable IP per node plus 50 Pods per node and 80 nodes would require about 80*51=4080 addresses before reservations, so a /20 with 4096 total leaves very little room; use provider-specific allocation formulas rather than this simplified bound. Dynamic Pod subnet and static block allocation models differ. Confirm actual CNI mode.

### 7.4 Autoscaling and queue capacity

HPA approximate desired replicas=ceil(current replicas * current metric / desired metric) before tolerance, stabilization and missing-metric handling. 10 replicas at 90% CPU utilization, target 60%, yields 15. A 6-replica maximum would cap at 6; max scale is an architecture safety control, not arbitrary. If 5 new Pods cannot fit, node autoscaler must allocate a suitable node and wait for boot, CNI, image pull and readiness. For 15-second metrics delay + 30-second autoscaling decision + 100-second node provision + 20-second image/startup + 10-second readiness, illustrative scale-out path=175 s (stages may overlap). Protect baseline warm capacity for burst.

Queue backlog 30,000, arrival 100/s, worker rate 25/s, 8 workers, SQL completion cap 160/s. Effective throughput=min(200,160)=160/s. Net drain=60/s; recovery=30,000/60=500 s (8.33 min) after scale is ready. Increasing to 12 workers cannot exceed 160/s. If arrival reaches 160/s, no net drain. Little's Law: at 160 completions/s and average 0.25 s service residence, average in-flight work=40; do not confuse with p99 or required max concurrency. Measure lock lost, redelivery, age of oldest message and financial reconciliation lag. Use KEDA external metric with supported identity, cooldown and max replicas; don't combine multiple controllers competing for scale target without understood ownership.

### 7.5 Storage, recovery and registry calculations

A synthetic reporting Job writes 4 GiB intermediate files per run and peaks at 2 concurrent runs due to separate CronJobs/manual retry. 8 GiB plus 25% headroom=10 GiB storage budget; limit emptyDir and Pod ephemeral storage accordingly, or use approved durable/object storage if necessary. Node ephemeral capacity also consumed by image layers, logs and writable layers. Suppose a node has 100 GiB disk, reserve 25 GiB OS/kubelet, 20 GiB eviction headroom, 15 GiB image cache: 40 GiB available for workloads. At 2 GiB per Pod maximum theoretical density=20 before other constraints. Memory-backed emptyDir affects memory budget instead. Distinguish compressed registry bytes from unpacked disk usage.

Backup example: 120 GiB data, effective restore 80 MiB/s, transfer lower bound=120*1024/80=1536 s=25.6 min; plus 12 min log replay and 8 min validation gives 45.6 min sequential illustrative RTO. Database restore and writer fencing/reconciliation may increase time. RPO from last recovered committed transaction and log chain, not snapshot schedule alone. A disk snapshot taken every hour with 10-minute copy lag could lose more than one hour under certain failures; measure actual recoverable point. For 20 new nodes pulling 120 MiB uncached image over shared 200 Mbit/s at 70% efficiency, aggregate transfer lower bound=20*120*1048576*8/(200e6*.7)=143.8 s, excluding auth, unzip and startup. Registry retention must preserve approved rollout and rollback images.

### 7.6 Availability and capacity planning

Ideal independent node availability 99.9%, three nodes with at least one healthy gives 1-(.001)^3=99.9999999%. This is not the service availability because required capacity may need multiple nodes, shared zones, API/control-plane dependencies, SQL, DNS, identity and ingress. For a service requiring all of three independent serial dependencies at 99.95%, composite=.9995^3=99.8500749875%, equivalent ~64.77 min in a 30-day month. Actual SLA contract and failure correlations differ; use measured SLI for correct completed requests. Define numerator as successful authorized requests with correct durable effects, denominator as eligible requests under stated SLO policy; report latency/availability separately from financial integrity. A 99.9% 30-day SLO allows 43.2 minutes equivalent unavailability, not permission to lose payments. Control-plane API availability and application data-path availability are distinct.

### 7.7 Cost workbook (SGD, illustrative only)

| Monthly item | Calculation | SGD |
|---|---|---:|
| User nodes | 6 × 730h × 0.18/h | 788.40 |
| System nodes | 3 × 730h × 0.12/h | 262.80 |
| Cluster tier | hypothetical fixed monthly | 120.00 |
| Disks and backup | planning input | 180.00 |
| Load balancing/private connectivity allocation | planning input | 350.00 |
| Registry transfer/storage | planning input | 90.00 |
| Logs/metrics/traces | planning input | 300.00 |
| Platform/security operations | 40h × 60/h | 2400.00 |
| Total | sum | 4491.20 |

At 3 million independently reconciled transactions per month, allocated cluster-related unit cost=4491.20/3,000,000=S$0.0014971. Excludes SQL, Redis, Service Bus, shared licensing, tax, DR and additional supplier support. Compare ACA equivalent security/availability/throughput, actual bill plus allocated labor; do not compare only node price. Example nonproduction schedule reduction of 4 user nodes by 300 hours/month saves 4*300*.18=S$216 before other fixed costs and capacity/restart effects. Reservations/savings plans require eligibility and demand confidence, not guessed savings. Spot nodes only for interruptible noncritical tasks with durable retries and approved policy; never sole required payment/reconciliation capacity. Actual Azure region, tiers, prices, commitments, exchange and usage must be verified.

### 7.8 Observability and troubleshooting runbook

| Symptom | First discriminating checks | Next action |
|---|---|---|
| Pending | `describe pod`, FailedScheduling, node allocatable, quotas, affinity, PVC binding | Correct constraint or approved capacity |
| ImagePullBackOff | events, exact digest/platform, ACR DNS/TLS, kubelet role and registry mode | Fix actual pull path; do not broaden permissions blindly |
| CrashLoopBackOff | previous logs, exit reason, config, probe, process arguments | Correct root cause, preserve evidence |
| OOMKilled | limit, working set, GC/native memory, node pressure | Profile and resize, bound concurrency |
| Failed readiness | actual health endpoint and dependency contract | Stop traffic to unready replicas; avoid restart storm |
| Service no endpoints | selectors, readiness, namespace, EndpointSlice | Correct label/port and verify actual path |
| DNS failure | CoreDNS health, search suffix, UDP/TCP 53 policy, private forwarding | Correct DNS policy/zone links |
| Network denial | known-good source, target Pod IP, policy selectors, CNI | Verify required allowed path and preserve denied path |
| 401/403 | token issuer/audience/subject, target role, DB grants | Fix scope/credential, never disable auth |
| Slow requests | CPU throttling, GC, ThreadPool, SQL waits, network, downstream queue | Correlate traces with infrastructure metrics |
| Node not ready | node conditions, kubelet, network, disk, provider health | Restore capacity; fence financial writes if uncertain |
| Stuck terminating | owner/finalizer, CSI, unreachable node | Investigate cleanup authority; avoid force removal |

```bash
K=(kubectl --context "$LAB_CONTEXT" -n bank-lab)
"${K[@]}" get pods -o wide
"${K[@]}" describe pod "$LAB_POD"
"${K[@]}" logs "$LAB_POD" -c api --tail=100
"${K[@]}" logs "$LAB_POD" -c api --previous --tail=100
"${K[@]}" get events --sort-by=.metadata.creationTimestamp
"${K[@]}" top pods # requires resource metrics API
"${K[@]}" get endpointslice -l kubernetes.io/service-name=payments-api
"${K[@]}" rollout status deployment/payments-api --timeout=120s
```

Previous logs exist only when relevant prior container instance is available; events/logs are transient. Store redacted diagnostic evidence with controlled access. Avoid running `exec` as default production observability; use audited break-glass and scoped ephemeral debugging when authorized. Keep OTel resource attributes `service.name`, `service.version`, environment, cluster and workload identity alias; trace request → SQL/outbox → broker → settlement using propagation/linking where appropriate. Use bounded cardinality metrics, sample traces appropriately, never sample away mandatory audit events. Observe `container_cpu_cfs_throttled_periods_total` or supported equivalent, memory working set, restart count, pending age, available replicas, scheduling latency, HPA desired/current, node allocatable, queue age, SQL pool wait, reconciliation completeness. Metric names and labels depend on exporters; verify. Azure Monitor/Container Insights and managed Prometheus have distinct ingestion/query/storage models. Establish retention, cost and independent audit receipts.

### 7.9 Benchmark protocol

Run local controller tests and Azure platform benchmark as separate tracks. Record fixture commit, image digest/platform, exact node SKU/count/zone, cluster version/CNI, resource requests/limits, metrics configuration, dependency tiers and test data seed. Use same authenticated synthetic banking contract across ACA/AKS alternatives, equivalent network/TLS/identity and SQL compatibility. Establish warm-up, steady state, ramp, burst, rollout, Pod failure, cold image pull and soak windows; bound load and abort on invariant breach, unexpected spend or saturation beyond safety limit. Run at least three independent repetitions with documented variance and time alignment. Collect offered vs achieved RPS, errors/timeouts, p50/p95/p99, CPU service demand, GC, throttling, node/Pod utilization, queue age, unique committed and reconciled TPS, actual spend. Separate load generator resource bottlenecks. Open-loop arrival tests avoid coordinated omission from purely closed-loop concurrency; report dropped iterations. Benchmark results template remains empty:

| Metric | ACA baseline | AKS candidate | Acceptance target (P) |
|---|---|---|---|
| p95 authorized API latency | Pending | Pending | <= 250 ms at agreed load |
| p99 latency | Pending | Pending | <= 750 ms |
| Unique reconciled TPS | Pending | Pending | Meet agreed business load |
| Unexpected financial discrepancy | Pending | Pending | 0 |
| Rollout HTTP error rate | Pending | Pending | <= 0.1% eligible requests |
| Pod failure recovery | Pending | Pending | <= 120 s under declared test |
| Cross-environment access | Not run | Not run | Denied |
| Unit cost | Pending | Pending | Approved with parity |

Targets are proposed, not approved or measured. Financial integrity failures are hard blockers independent of performance targets. Use k6 or equivalent for authorized HTTP loads, xUnit/Testcontainers for deterministic correctness, and independent reconciliation for end-to-end effect counts. No benchmarks run here.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure mechanism | Better engineering |
|---|---|---|
| AKS for everything | Operational burden without required capability | ACA-first conditional selection |
| Flat cluster with prod/dev namespaces | Shared cluster administration and failure domain | Separate governed clusters/subscriptions for hard boundaries |
| Tag `latest` in prod | Mutable artifact identity | Signed digest and retention |
| Trusting image scan once | New CVEs after deployment | Continuous rescan and patch workflow |
| Cluster-admin CI | Privilege escalation and broad impact | Narrow namespace grants and independent release controls |
| One service account for all Pods | Shared data-plane authority | Per-workload federated identity |
| Granting workload identity ACR pull | Wrong lifecycle stage | Scope kubelet pull identity independently |
| Secrets in ConfigMap/Git | Credential exposure | Workload identity or approved Vault/CSI |
| Unrestricted exec | Bypass workload controls | Scoped audited diagnostics |
| NetworkPolicy without enforcing CNI | False isolation | Positive and negative probes |
| Default-deny without DNS allowance | Broken service resolution | Controlled DNS and target path allowances |
| Broad egress to fix errors | Exfiltration and environment crossover | Explicit approved destinations |
| Trusting Service DNS as identity | Reachability mistaken for authorization | TLS and target permissions |
| CPU limits without requests | Bad placement and scaling metrics | Measured resource requests and limits |
| HPA unlimited | SQL/broker overload | Joint downstream concurrency budget |
| Liveness checks all dependencies | Restart cascade | Process health separate from readiness |
| Counting Running Pods | Readiness/endpoint failures ignored | Available replicas + actual service tests |
| PDB as HA guarantee | Involuntary failures not protected | Zone capacity and measured recovery |
| Force deleting Pods to fix state | Old process may still act | Normal termination and durable fencing |
| Rollback reverses data changes | Schema/event incompatibility | Expand-contract and compatible rollback |
| CronJob guarantees once | Duplicate/missed schedules | Durable run keys and independent completion evidence |
| StatefulSet means database HA | Stable names not replication | Managed SQL and proven backup/recovery |
| PVC delete as normal cleanup | Data loss | Reclaim/retention review and dedicated disposable volumes |
| Logging raw tokens/account IDs | Privacy/credential leakage | Redaction and protected audit |
| GitOps overrides HPA replicas | Control loop conflict | Field ownership contract |
| Blind `--force-conflicts` | Accidental manager takeover | Review managedFields and intentional migration |
| Public cluster API for CI convenience | Expanded attack surface | Private authorized runner path |
| Dashboard green means compliance | Evidence scope/freshness missing | Independent control tests and approval |

Security/regulatory considerations: apply Phase 04 control catalog and MAS technology risk management/outsourcing review, PDPA data minimization, retention and transfer obligations. Confirm actual institution-specific applicability, supplier contracts, recovery region, support access and incident reporting with accountable compliance/legal. No regulator approval or formal compliance determination is made here.

## 09 — Testing and validation

### 9.1 Evidence model and test levels

Static checks: YAML parse, schema/API version check, Bicep build, Terraform validate, image digest/signature and policy lint. Server-side dry-run validates admission/schema, not runtime. Local tests verify controller mechanics and CNI only where installed/enforced. AKS tests verify actual private API, ACR kubelet permissions, workload federation, target service auth and cloud CSI. Financial integration verifies durable authority and independent expected/actual records. Fault and load tests require separate approval, bounded blast radius and abort criteria. Independent reviewer verifies evidence scope, freshness, exact artifact and actual result; missing evidence is Unknown, not Pass.

```json
{
  "testId": "TS-024",
  "environment": "authorized-sandbox",
  "clusterUid": "record-actual-uid",
  "sourceCommit": "record-actual-sha",
  "imageDigest": "record-actual-digest",
  "manifestDigest": "record-actual-digest",
  "startedUtc": null,
  "completedUtc": null,
  "expected": "unauthorized peer cannot connect; allowed peer succeeds",
  "actual": null,
  "status": "NotRun",
  "evidenceUri": null,
  "independentReviewer": null
}
```

### 9.2 Verification matrix

Every scenario is NotRun. Expected outcomes are acceptance requirements, not claims of test success.

| ID | Scenario | Expected evidence / assertion |
|---|---|---|
| TS-001 | API discovery | Supported group/version and kind inventory |
| TS-002 | Context guard | Writes limited to approved cluster |
| TS-003 | SSA repeat | No unintended changes on repeat |
| TS-004 | Field conflict | Conflict observed, reviewed manager resolution |
| TS-005 | Dry-run | Invalid schema rejected without persistence |
| TS-006 | Owner lineage | Deployment/RS/Pod owner UIDs correct |
| TS-007 | Finalizer lifecycle | Controlled cleanup completes |
| TS-008 | Node readiness | Approved nodes Ready |
| TS-009 | Scheduling CPU | Impossible request Pending with reason |
| TS-010 | Quota | Over-quota request denied |
| TS-011 | LimitRange | Defaults/constraints match intent |
| TS-012 | Taint and affinity | Only eligible placement |
| TS-013 | Topology spread | Actual skew within target |
| TS-014 | CPU throttle | Measured cgroup and latency relation |
| TS-015 | Memory cap | Bounded fixture OOM observed |
| TS-016 | Ephemeral storage | Bounded storage/eviction behavior |
| TS-017 | Startup probe | No premature liveness restart |
| TS-018 | Readiness | Unready endpoint excluded |
| TS-019 | Liveness | Process failure restarts fixture |
| TS-020 | Service selector | Correct EndpointSlice membership |
| TS-021 | DNS | Expected FQDN resolves |
| TS-022 | Service port | Actual targetPort works |
| TS-023 | CNI enforcement | Policy-capable mode confirmed |
| TS-024 | Denied network peer | Denied path plus healthy allowed baseline |
| TS-025 | Cross-namespace path | Explicit unauthorized source denied |
| TS-026 | TLS hostname | Wrong certificate name rejected |
| TS-027 | Private ACR DNS | Node resolves approved endpoint |
| TS-028 | Image pull | Approved digest pulled by kubelet |
| TS-029 | Wrong registry role | Unauthorized repository pull denied |
| TS-030 | Digest shape | Mutable image rejected where required |
| TS-031 | Signature trust | Untrusted signer/digest denied |
| TS-032 | Restricted PSA | Privileged dry-run rejected |
| TS-033 | Root filesystem | Unapproved write denied |
| TS-034 | Runtime identity | Nonroot/capabilities verified |
| TS-035 | RBAC read | Allowed scoped operation succeeds |
| TS-036 | RBAC secrets | Secret read denied |
| TS-037 | RBAC grants | Privilege grant denied |
| TS-038 | Cross-environment ARM | Wrong deploy principal denied |
| TS-039 | Cross-environment data | Wrong runtime principal denied |
| TS-040 | Federation subject | Incorrect subject denied |
| TS-041 | Vault access | Approved identity allowed, wrong denied |
| TS-042 | SQL procedure | Approved principal executes allowed procedure |
| TS-043 | SQL direct DML | Unauthorized direct write denied |
| TS-044 | Redis token renewal | Supported renewal and bounded outage behavior |
| TS-045 | Broker role | Sender/receiver separation verified |
| TS-046 | Config version | Expected release config observed |
| TS-047 | Secret rotation | New version consumed without leaking value |
| TS-048 | Rolling release | Healthy endpoints and expected digest |
| TS-049 | Compatible rollback | Old version serves compatible contracts |
| TS-050 | Pod failure | Replacement UID and recovery duration |
| TS-051 | PDB eviction | Applicable eviction denied at budget |
| TS-052 | HPA | Scale respects bounds and actual capacity |
| TS-053 | Node capacity | Unschedulable reason and safe recovery |
| TS-054 | PVC persistence | Synthetic marker recovered after replacement |
| TS-055 | CSI topology | Supported placement/mount and access mode |
| TS-056 | CronJob duplicate | Same durable run key no duplicate effect |
| TS-057 | Maker-checker | Self-approval rejected transactionally |
| TS-058 | Tenant isolation | Cross-tenant request denied |
| TS-059 | Idempotency | Duplicate command one durable effect |
| TS-060 | Outbox/inbox | Crash after commit before ack recovers safely |
| TS-061 | Independent reconciliation | Expected/actual records match |
| TS-062 | Writer fencing | Stale regional writer denied |
| TS-063 | Telemetry | No raw tokens/customer data, receipts intact |
| TS-064 | Benchmark | Raw parity results and variance recorded |
| TS-065 | Recovery RTO/RPO | Measured correct service and recovered state |
| TS-066 | Retirement | No unapproved residual resources or billing |

### 9.3 Structural versus operational checks

Authoring checks count sections, paired fences and sequential identifiers; they do not validate Mermaid rendering, Kubernetes API compatibility, code compilation or actual security. Record coverage separately: with 66 required scenarios, hypothetical 48 fresh passes, 6 fresh failures, 5 stale, 4 unknown and 3 exceptions without passing evidence, assessment coverage=54/66=81.82%, assessed pass rate=48/54=88.89%, effective passing coverage=48/66=72.73%. Actual here: no runtime tests executed; do not report hypothetical percentages as results. Hard financial/security failures block release regardless of aggregate score.

## 10 — Production readiness checklist

All items initially unchecked. Assign accountable owner, evidence URI, scope, expiry and independent reviewer. Mandatory failures block release.

- [ ] G-001 Prior ADRs and Phase 04 backlog linked.
- [ ] G-002 Business workload selection evidence approved.
- [ ] G-003 ACA alternative evaluated.
- [ ] G-004 Cluster environment and subscription isolation verified.
- [ ] G-005 Private API access and DNS verified.
- [ ] G-006 Supported cluster version and node OS approved.
- [ ] G-007 Node SKU capacity and quotas verified.
- [ ] G-008 System/user pools and placement reviewed.
- [ ] G-009 CNI and IPAM nonoverlap verified.
- [ ] G-010 Overlay Pod block and node surge budget verified.
- [ ] G-011 Explicit allowed and denied network paths tested.
- [ ] G-012 DNS egress and external target paths tested.
- [ ] G-013 Private ingress and TLS verified.
- [ ] G-014 Private ACR path and kubelet role tested.
- [ ] G-015 Digest and trusted signature verified.
- [ ] G-016 SBOM and fresh vulnerability evidence reviewed.
- [ ] G-017 Separate build/pull/deploy/grant identities verified.
- [ ] G-018 Workload identity exact trust tested.
- [ ] G-019 Target data-plane grants independently tested.
- [ ] G-020 Cross-environment control/data denial tested.
- [ ] G-021 Kubernetes RBAC and indirect privilege reviewed.
- [ ] G-022 Restricted PSA and admission negative tests passed.
- [ ] G-023 Config and secret rotation tested.
- [ ] G-024 Runtime nonroot and filesystem constraints proved.
- [ ] G-025 CPU/memory/ephemeral budgets measured.
- [ ] G-026 ResourceQuota and LimitRange tested.
- [ ] G-027 Node allocatable and mixed bin-packing verified.
- [ ] G-028 Topology constraints and zone-loss capacity proved.
- [ ] G-029 HPA/KEDA and downstream budgets tested.
- [ ] G-030 VPA/cluster autoscaler interactions reviewed.
- [ ] G-031 Startup/readiness/liveness semantics tested.
- [ ] G-032 Graceful termination and drain measured.
- [ ] G-033 PDB and rollout constraints verified.
- [ ] G-034 Compatible rolling update and rollback rehearsed.
- [ ] G-035 Storage access mode/topology/reclaim verified.
- [ ] G-036 Backup/restore and RTO/RPO measured.
- [ ] G-037 CronJob duplicate/missed-run tests passed.
- [ ] G-038 SQL financial authority and compatibility verified.
- [ ] G-039 Tenant isolation and current entitlements verified.
- [ ] G-040 Maker-checker and direct DML denial tested.
- [ ] G-041 Durable idempotency and ambiguous commit tested.
- [ ] G-042 Outbox/inbox and broker recovery tested.
- [ ] G-043 Independent reconciliation and evidence custody tested.
- [ ] G-044 Regional writer fencing verified.
- [ ] G-045 OTel/Monitor telemetry and redaction verified.
- [ ] G-046 Independent evidence freshness/integrity checked.
- [ ] G-047 Benchmark parity and actual measurements reviewed.
- [ ] G-048 Cost and operational staffing approved.
- [ ] G-049 Bicep and Terraform ownership/state separated.
- [ ] G-050 CI federation and scoped private runner tested.
- [ ] G-051 Change, incident and rollback runbooks rehearsed.
- [ ] G-052 Supplier/MAS/PDPA applicability approved.
- [ ] G-053 Sandbox cleanup and residual spend reconciled.
- [ ] G-054 Guide 09 production architecture gaps tracked.
- [ ] G-055 Mandatory tests passed with actual evidence.
- [ ] G-056 Independent business/security/risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-008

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

## 12 — Official references and further reading

V-REF denotes a limited claim checked against official search results during authoring, not exhaustive page/API verification. Pointer denotes an official starting point requiring version-specific checks before use. Regulatory sources require applicability review. Reference URLs may change; validate exact version and capture reviewed date/source excerpt in release evidence.

| ID | Official reference | Status / scope |
|---|---|---|
| R01 | [Cluster architecture](https://kubernetes.io/docs/concepts/architecture/) | V-REF |
| R02 | [Kubernetes objects](https://kubernetes.io/docs/concepts/overview/working-with-objects/) | Pointer |
| R03 | [API concepts](https://kubernetes.io/docs/reference/using-api/api-concepts/) | Pointer |
| R04 | [Server-side apply](https://kubernetes.io/docs/reference/using-api/server-side-apply/) | Pointer |
| R05 | [Scheduler](https://kubernetes.io/docs/concepts/scheduling-eviction/kube-scheduler/) | Pointer |
| R06 | [Scheduling framework](https://kubernetes.io/docs/concepts/scheduling-eviction/scheduling-framework/) | Pointer |
| R07 | [Pod lifecycle](https://kubernetes.io/docs/concepts/workloads/pods/pod-lifecycle/) | V-REF |
| R08 | [Deployments](https://kubernetes.io/docs/concepts/workloads/controllers/deployment/) | Pointer |
| R09 | [StatefulSets](https://kubernetes.io/docs/concepts/workloads/controllers/statefulset/) | Pointer |
| R10 | [Jobs](https://kubernetes.io/docs/concepts/workloads/controllers/job/) | Pointer |
| R11 | [CronJobs](https://kubernetes.io/docs/concepts/workloads/controllers/cron-jobs/) | V-REF: schedule/API nuances |
| R12 | [NetworkPolicy](https://kubernetes.io/docs/concepts/services-networking/network-policies/) | V-REF |
| R13 | [Services](https://kubernetes.io/docs/concepts/services-networking/service/) | Pointer |
| R14 | [DNS](https://kubernetes.io/docs/concepts/services-networking/dns-pod-service/) | Pointer |
| R15 | [Ingress](https://kubernetes.io/docs/concepts/services-networking/ingress/) | Pointer |
| R16 | [Gateway API](https://gateway-api.sigs.k8s.io/) | Pointer |
| R17 | [ConfigMap](https://kubernetes.io/docs/concepts/configuration/configmap/) | Pointer |
| R18 | [Secrets](https://kubernetes.io/docs/concepts/configuration/secret/) | Pointer |
| R19 | [Resources](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/) | Pointer |
| R20 | [Disruptions](https://kubernetes.io/docs/concepts/workloads/pods/disruptions/) | V-REF |
| R21 | [RBAC](https://kubernetes.io/docs/reference/access-authn-authz/rbac/) | Pointer |
| R22 | [Service accounts](https://kubernetes.io/docs/concepts/security/service-accounts/) | Pointer |
| R23 | [Pod Security Standards](https://kubernetes.io/docs/concepts/security/pod-security-standards/) | Pointer |
| R24 | [ValidatingAdmissionPolicy](https://kubernetes.io/docs/reference/access-authn-authz/validating-admission-policy/) | Pointer |
| R25 | [Persistent volumes](https://kubernetes.io/docs/concepts/storage/persistent-volumes/) | Pointer |
| R26 | [Storage classes](https://kubernetes.io/docs/concepts/storage/storage-classes/) | Pointer |
| R27 | [HPA](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/) | Pointer |
| R28 | [etcd](https://etcd.io/docs/) | Pointer |
| R29 | [Raft](https://raft.github.io/) | Pointer |
| R30 | [AKS Overlay](https://learn.microsoft.com/en-us/azure/aks/concepts-network-azure-cni-overlay) | V-REF |
| R31 | [AKS IP planning](https://learn.microsoft.com/en-us/azure/aks/concepts-network-ip-address-planning) | V-REF |
| R32 | [AKS baseline](https://learn.microsoft.com/en-us/azure/architecture/reference-architectures/containers/aks/baseline-aks) | V-REF |
| R33 | [AKS managed identities](https://learn.microsoft.com/en-us/azure/aks/managed-identity-overview) | V-REF |
| R34 | [AKS workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-overview) | V-REF |
| R35 | [Configure workload identity](https://learn.microsoft.com/en-us/azure/aks/workload-identity-deploy-cluster) | V-REF |
| R36 | [AKS Key Vault CSI identity](https://learn.microsoft.com/en-us/azure/aks/csi-secrets-store-identity-access) | V-REF |
| R37 | [AKS CNI concepts](https://learn.microsoft.com/en-us/azure/aks/concepts-network-cni-overview) | V-REF |
| R38 | [AKS private clusters](https://learn.microsoft.com/en-us/azure/aks/private-clusters) | Pointer |
| R39 | [AKS ACR integration](https://learn.microsoft.com/en-us/azure/aks/cluster-container-registry-integration) | Pointer |
| R40 | [AKS Azure RBAC](https://learn.microsoft.com/en-us/azure/aks/manage-azure-rbac) | Pointer |
| R41 | [AKS Azure Policy](https://learn.microsoft.com/en-us/azure/governance/policy/concepts/policy-for-kubernetes) | Pointer |
| R42 | [Defender for Containers](https://learn.microsoft.com/en-us/azure/defender-for-cloud/defender-for-containers-introduction) | Pointer |
| R43 | [AKS monitoring](https://learn.microsoft.com/en-us/azure/aks/monitor-aks) | Pointer |
| R44 | [Managed Prometheus](https://learn.microsoft.com/en-us/azure/azure-monitor/essentials/prometheus-metrics-overview) | Pointer |
| R45 | [Azure Disk CSI](https://learn.microsoft.com/en-us/azure/aks/azure-csi-disk-storage-provision) | Pointer |
| R46 | [Azure Files CSI](https://learn.microsoft.com/en-us/azure/aks/azure-csi-files-storage-provision) | Pointer |
| R47 | [AKS autoscaler](https://learn.microsoft.com/en-us/azure/aks/cluster-autoscaler-overview) | Pointer |
| R48 | [AKS ARM schema](https://learn.microsoft.com/en-us/azure/templates/microsoft.containerservice/managedclusters) | Pointer |
| R49 | [Federated identity ARM schema](https://learn.microsoft.com/en-us/azure/templates/microsoft.managedidentity/userassignedidentities/federatedidentitycredentials) | Pointer |
| R50 | [Terraform AKS resource](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs/resources/kubernetes_cluster) | Pointer |
| R51 | [kind](https://kind.sigs.k8s.io/) | Pointer |
| R52 | [k3d](https://k3d.io/) | Pointer |
| R53 | [Minikube](https://minikube.sigs.k8s.io/docs/) | Pointer |
| R54 | [KEDA](https://keda.sh/docs/) | Pointer |
| R55 | [Container Apps](https://learn.microsoft.com/en-us/azure/container-apps/overview) | Pointer |
| R56 | [Azure Identity .NET](https://learn.microsoft.com/en-us/dotnet/api/overview/azure/identity-readme) | Pointer |
| R57 | [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication) | Pointer |
| R58 | [EF Core performance](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics) | Pointer |
| R59 | [Service Bus SDK](https://learn.microsoft.com/en-us/dotnet/api/overview/azure/messaging.servicebus-readme) | Pointer |
| R60 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R61 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R62 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R63 | [GitHub Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R64 | [Azure DevOps service connection](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R65 | [Cosign verification](https://docs.sigstore.dev/cosign/verifying/verify/) | Pointer |
| R66 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer |
| R67 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer: applicability |
| R68 | [PDPC obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer: applicability |

### 12.1 Recommended next step — Guide 09: Kubernetes Production Architecture

**Proposed filename:** `cloud-kubernetes-production-architecture-decision-guide.md`. Roadmap practical evidence: exercise a controlled rollout and node drain. Advance from basic reconciliation to production AKS architecture, with measured capacity, operational recovery and independent governance. Reuse all prior ADRs; do not assume AKS deployment has been approved simply because this guide exists.

Ready-to-use prompt:

> Create a comprehensive cloud-kubernetes-production-architecture-decision-guide.md Markdown file as Guide 09 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and enterprise-engineering-master-roadmap.md. Include production AKS architecture, private clusters, control-plane tiers, system and user node pools, VM sizing, availability zones, topology spread, taints/tolerations, affinity, priority classes, PodDisruptionBudgets, controlled node drain, Kubernetes version and node OS upgrades, maxSurge, maintenance windows, node image updates, cluster autoscaler, HPA, VPA, KEDA, resource quotas, admission control, policy as code, trusted signature enforcement, private ACR, Entra workload identity, Azure RBAC, Azure CNI Overlay/Cilium, private DNS, Gateway API and ingress architecture, WAF/APIM, network policies, egress governance, service-to-service TLS, CSI storage, backups, recovery, workload isolation, multi-cluster topology, GitOps and progressive delivery, canary and rollback, SLOs, Prometheus, Container Insights, OpenTelemetry, Defender for Containers, security monitoring, fault injection, cost and capacity engineering, operational runbooks and incident response. Reuse Phase 04 banking capstone and ADR-CLOUD-001–008, C# 14/.NET 10, SQL authority, Azure Managed Redis, Service Bus, independent reconciliation, writer fencing, Bicep primary, independently owned Terraform lab, GitHub Actions and Azure DevOps. Design and test a controlled rollout and node drain in an authorized isolated environment with explicit denied routes and identities, durable financial invariants, measured recovery and cost, Mermaid diagrams, implementation examples, decision matrices, calculations, practical laboratories, test/evidence matrix, production readiness checklist, ADR-CLOUD-009, official references and recommended next step for Guide 10 — Cloud Data Platforms. Clearly distinguish verified findings, proposed architecture and unexecuted examples. No knowledge assessment.

### 12.2 Validation limitations and disposition

The environment inspection found no kubectl, Docker, .NET SDK, Azure CLI, Terraform or Mermaid CLI in PATH. No cluster provisioning, image builds, compilation, deployment, admission evaluation, network/identity testing, fault injection, recovery, financial testing or benchmarks were executed. YAML excerpts can be parsed structurally where tooling is available but parsing is not schema validation. No current Azure price quotation or regulatory approval. The local HTTP fixture is not a complete banking implementation; cloud infrastructure modules and production overlays are intentionally partial and require actual environment configuration, compatibility checks and independent review. All prior handbook source files remain unchanged. No knowledge assessment.

**Actual authoring validation:** 12 numbered sections, paired fences, 43 laboratory IDs, 66 verification IDs, 56 gate IDs and 68 reference IDs checked programmatically. 13 YAML blocks parsed structurally (not API validation). Selected arithmetic and illustrative CIDR nonoverlap checked. All execution gates remain open.
