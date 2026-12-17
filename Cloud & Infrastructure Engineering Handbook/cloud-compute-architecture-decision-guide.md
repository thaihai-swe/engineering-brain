# Guide 06 — Compute Architecture Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.06 of 15 | ADR-CLOUD-006**  
**Baseline:** 13 December 2026. **Status:** authored design and laboratory workbook; selected official reference checks; execution and approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) requires comparing hosting options for a payment API. This is the first implementation guide in M2. Reuse the [Phase 04 integration review](phase-04-security-engineering-integration-review.md) and [ADR-CLOUD-001](cloud-architecture-fundamentals-decision-guide.md), [002](cloud-landing-zones-governance-decision-guide.md), [003](cloud-infrastructure-as-code-decision-guide.md), [004](cloud-networking-decision-guide.md), [005](cloud-identity-iam-decision-guide.md). The previous architecture decisions remain proposed, not production approvals. SQL is the single durable financial authority; transaction-local authorization, tenant isolation, separate maker/checker, idempotency, transactional outbox/inbox, independent reconciliation, privacy receipts and regional writer fencing remain mandatory. Phase 04 D02–D16 remain open as applicable. Compute scaling must never create a second financial writer or bypass those controls.

| Evidence label | Meaning |
|---|---|
| V-DOC | Observed in retrieved handbook excerpts or roadmap |
| V-REF | Limited claim checked against official documentation search results |
| P | Proposed design, target, illustrative calculation or experiment |
| U | Unknown / not established |
| E | Executed evidence bound to artifact and environment; none for cloud/runtime here |
| A | Accountable independent approval; none here |

All examples, costs, workload thresholds and proposed deployment settings are P unless stated otherwise. Use only synthetic banking records, approved isolated subscriptions, a named cleanup owner, capped load and approved spend. Never target real financial rails or production systems. This document provides selected implementation excerpts and a reproducible experiment protocol, not a complete executable repository.

### 1.2 Compute as a resource contract

A compute platform converts instructions, memory and I/O into useful work under a scheduling and isolation contract. A vCPU is a schedulable virtual processor, not a promise of a dedicated physical core or fixed instructions per second. A replica is a running application unit; a node is a host for units; an instance may refer to a VM or a platform worker depending on context. Define units explicitly before comparing prices or performance.

| Dimension | Question | Banking consequence |
|---|---|---|
| Execution | How much CPU time does a successful request need? | Capacity depends on measured service demand, not thread count |
| Memory | What must stay resident and what grows with traffic? | GC, caches, stacks and native memory compete for limits |
| Isolation | Which failures and privileges are shared? | Container isolation is not equivalent to a separate VM or tenant |
| Scheduling | Who places work and when? | Platform scheduler, guest OS, CLR and application queues interact |
| Elasticity | How quickly can capacity become ready? | Peak traffic can arrive before autoscaling completes |
| Authority | Where does the transaction commit? | Durable SQL, not process memory or a successful HTTP response |
| Economics | What is billed and what is idle? | Include idle minimums, surge, shared overhead and recovery |
| Evidence | How do we compare platforms? | Same artifact, contracts, data shape, boundary and test protocol |

### 1.3 Physical execution, CPU and memory

A physical server has sockets, cores, hardware threads, memory controllers, RAM, buses, storage and network interfaces. Cores fetch, decode and execute instructions using pipelines, branch prediction and execution units. Superscalar execution and out-of-order scheduling can overlap independent work; dependencies, cache misses, branch misprediction and memory bandwidth constrain throughput. Clock frequency alone does not predict service capacity. SMT exposes multiple hardware threads per core; threads share some execution resources, so two logical CPUs rarely imply twice the throughput. Benchmark the actual workload and architecture (x64/Arm64), including cryptography and serialization.

```mermaid
flowchart TB
  subgraph S[Physical socket]
    subgraph C0[Core 0]
      T0[Hardware thread 0] --> EX0[Execution units]
      T1[Hardware thread 1] --> EX0
      EX0 --> L1[L1 and L2 caches]
    end
    C1[Other cores] --> L3[Shared last-level cache]
    L1 --> L3
    L3 --> MC[Memory controller]
  end
  MC --> RAM[Local DRAM]
  RAM --- R[Remote NUMA memory through interconnect]
```

| Layer | Typical characteristic (not a SKU guarantee) | Implication |
|---|---|---|
| Registers | Tiny, CPU-local | Keep hot computation local |
| L1/L2 | Small and fast | Compact structures and locality matter |
| Last-level cache | Larger, shared by groups of cores | Co-running work can interfere |
| DRAM | Larger, slower; NUMA topology matters | Remote allocation and bandwidth may limit scaling |
| SSD / managed disk | Persistent or temporary depending on device | IOPS, throughput and latency limits differ |
| Remote service | Network plus server processing | Async I/O, bounded concurrency and deadlines |

NUMA means memory access cost depends on which socket owns the memory. NUMA-aware OS/runtime scheduling can help large workloads; do not pin arbitrary threads in managed hosting. Use VM-level topology information where exposed and profile allocation patterns before tuning. Example: if remote memory accesses add an illustrative 60 ns and occur 10 million times per second on a serial critical path, the added demand is 0.6 CPU-seconds per second of elapsed work (not a general predictor; real accesses overlap). Avoid false sharing when unrelated hot counters occupy the same cache line.

### 1.4 Virtualization, scheduling and isolation

A hypervisor mediates guest execution and resource access, using hardware virtualization support. Type 1 hypervisors run on the host hardware; type 2 use a host OS. A guest OS schedules threads on vCPUs; the hypervisor schedules vCPUs on physical execution resources. Oversubscription can improve aggregate utilization but creates contention when many guests peak together. Memory overcommit may involve reclaim or paging in some virtualization systems; Azure's internal allocation details are not assumed. Dedicated hosts and isolated VM options can change isolation boundaries but do not remove application or IAM risks. Never infer host placement or oversubscription ratios from a SKU name.

```mermaid
flowchart TD
  H[Physical host] --> HV[Hypervisor]
  HV --> V1[Guest VM A]
  HV --> V2[Guest VM B]
  V1 --> K[Guest kernel and scheduler]
  K --> C1[Container A namespaces and cgroups]
  K --> C2[Container B namespaces and cgroups]
  C1 --> CLR[CLR and ThreadPool]
  CLR --> APP[ASP.NET Core requests and async continuations]
```

Containers typically share a host kernel; namespaces isolate views and cgroups account for and constrain resources on Linux. A container runtime plus admission controls, non-root user, restricted capabilities, filesystem policy and network boundaries are necessary defenses; no single layer guarantees isolation. Serverless is an operating and billing abstraction, not absence of servers. It may introduce startup latency, execution limits, platform-specific scale behavior and less control over hosts. In PaaS, platform patching does not transfer responsibility for application dependencies, authorization or ledger correctness.

Noisy-neighbor symptoms include variable CPU throughput, memory bandwidth pressure, disk latency or network variability. Record CPU utilization alongside throttling, scheduling delay, allocations and downstream latency. Compare repeated runs across time and instance placement instead of attributing every slow run to the provider. Never benchmark using unapproved stress on shared infrastructure.

### 1.5 Azure compute taxonomy

| Platform | Execution unit | Customer owns | Typical fit |
|---|---|---|---|
| Azure VM | Guest OS and process/container | OS, patching, runtime, network and app | Legacy drivers, special OS needs |
| VM Scale Sets | Scaled VM fleet | Image, health, deployment and guest | Homogeneous or flexible IaaS fleets |
| App Service | App on plan worker | App, configuration, identity | Managed HTTP hosting |
| Container Apps (ACA) | Replica of revision | Image, resource requests, scale policy | Containerized APIs and workers |
| ACA Jobs | Execution with replicas | Bounded task and retry semantics | Scheduled/manual/event-triggered finite tasks |
| Functions | Trigger invocation on host | Function code, trigger and plan settings | Event handlers and orchestration |
| AKS | Pod scheduled on node | Kubernetes workloads, policies, node configuration | Justified orchestration requirements |

Compute selection is not an instruction to deploy every product. Use the smallest platform surface satisfying mandatory requirements and operational capability. Region, SKU, quota, compatibility and licensing discovery must precede any commitment.

## 02 — Architecture and internal mechanisms

### 2.1 Azure VM design and image lifecycle

| Family class | Typical fit | Watch for |
|---|---|---|
| General purpose | Balanced API, build agent | CPU-to-memory ratio and sustained demand |
| Compute optimized | CPU-heavy stateless tasks | Memory and disk bottlenecks |
| Memory optimized | Large working set or caches | Cost and memory bandwidth |
| Storage optimized | Local I/O-intensive scratch workloads | Temporary storage loss and persistence design |
| GPU | Model inference, simulation | Driver, quota, utilization and specialized cost |
| Burstable | Intermittent low baseline CPU | Credit depletion, throttled sustained performance |

CPU credit models are SKU-specific: a burstable VM accumulates credit below baseline and consumes credit above baseline. Example P: baseline 0.4 vCPU and sustained 1.0 vCPU consumes 0.6 vCPU-minute per minute; 36 vCPU-minutes last 60 minutes if the assumed credit accounting applies. Verify actual Azure B-series model and metrics. Do not put sustained peak payment traffic on credit-dependent instances without proof.

Managed OS/data disks persist independently of a running VM subject to configuration and deletion behavior. Temporary disk and ephemeral OS disk are not authoritative stores; data can be lost on host moves or redeployments. Disk IOPS and throughput are bounded by both disk and VM limits. Accelerated networking reduces host networking overhead on supported sizes; confirm OS/driver and SKU. Proximity placement groups may reduce network latency but constrain placement and capacity; compare with zone isolation. Availability sets distribute VMs across fault/update domains within their placement model; availability zones are distinct physical failure domains within supported regions. Neither a set nor a zone guarantees application-level availability.

VMSS Flexible orchestration manages standard Azure VMs; Uniform uses scale-set-specific instances and a model for consistent fleets (V-REF R05). Review current support for networking, backup, updates and instance mixing. VM extensions are agent-mediated configuration; cloud-init bootstraps supported Linux images. Do not embed secrets in custom data or extension logs. Use Azure Compute Gallery with versioned images and approved regional replicas; build, scan, test, promote and retire images. Patch base images regularly, replace immutable instances and drain before deletion. Emergency in-place patch must be reconciled to image source.

```mermaid
flowchart LR
  SRC[Versioned image source] --> BUILD[Build and patch]
  BUILD --> SCAN[Scan and provenance]
  SCAN --> GAL[Compute Gallery version]
  GAL --> NEW[New VMSS instances]
  NEW --> HEALTH[Health and synthetic transactions]
  HEALTH --> SHIFT[Traffic shift]
  SHIFT --> DRAIN[Drain old instances]
```

Capacity reservations reserve eligible capacity subject to service conditions; reservations/savings plans are pricing commitments, not physical capacity guarantees. Spot can be evicted and has no availability SLA for the spot instances (V-REF R06–R07); use only resumable, non-critical work with durable checkpoints and a regular-capacity floor. Never use Spot as the only writer or sole reconciliation capacity.

### 2.2 App Service architecture

An App Service plan supplies worker capacity to apps. Apps in a plan can compete for CPU and memory; plan scale-out may scale multiple apps together unless supported per-app mechanisms are configured. Use distinct plans for critical or differently scaled workloads, and separate subscriptions for environments. Deployment slots provide a staging target and swap workflow on supported tiers; some settings are slot-specific, and identities, network settings and dependencies require explicit review. Do not let a staging slot process real settlement or share a production write grant by accident. Application initialization and health checks can warm instances and help route traffic away from unhealthy workers; verify actual behavior and supported tier. Always On can help avoid idle unloading where supported.

VNet integration is primarily outbound connectivity from an app to the VNet (V-REF R10); private endpoint is inbound private access. Configure both when required, along with DNS, public access controls and SCM/build access. Managed identity is a separate data-plane authorization mechanism. App Service custom containers and built-in runtimes differ in startup and operational behavior; for the benchmark use the identical OCI artifact where supported, not a different runtime package. Test deployment slot warm-up, connection drain and sticky configuration before production adoption.

### 2.3 Azure Container Apps execution model

An ACA environment defines shared networking and hosting context. Workload profiles can provide consumption-oriented or dedicated capacity depending on supported configuration. A container app has revisions; replicas execute a revision's template. Revision-scope changes include image and scale rule changes; application-level settings can affect multiple revisions. Single revision mode switches active traffic after readiness according to platform behavior; multiple revision mode allows explicitly weighted traffic and labels (V-REF R01–R02). Labels route to revision-specific URLs where supported; they are not an authentication mechanism. Session affinity for HTTP has mode restrictions (verify current documentation); avoid dependence on sticky sessions by keeping durable state external.

```mermaid
flowchart TD
  G[WAF and APIM] --> I[ACA environment ingress]
  I -->|95 percent| R1[Revision A]
  I -->|5 percent| R2[Revision B]
  R1 --> A1[Replicas A]
  R2 --> B1[Replicas B]
  A1 --> DB[(Same authorized SQL authority)]
  B1 --> DB
  MET[HTTP concurrency and event metrics] --> SCALE[Managed scaler]
  SCALE --> A1
  SCALE --> B1
```

HTTP scaling uses observed concurrent requests as a scaling signal, not a strict application admission limit. CPU and memory rules have scale-to-zero restrictions; event-driven rules use KEDA-compatible metrics. Minimum and maximum replicas bound behavior but do not guarantee immediate capacity. Scale-to-zero can save idle cost but creates startup latency and may be incompatible with always-ready payment or relay requirements. A dedicated workload profile may have billed idle node capacity; measure utilization and allocated cost. Check environment core quota, replica limits, IP consumption and workload profile capacity before rollout. Keep steady min replicas for the payment API; allow finite optional tasks to scale to zero only with durable triggering and acceptable delay.

ACA Jobs support manual, scheduled and event-driven execution. Jobs are appropriate when a task terminates after finite work; a continuous message pump or outbox poller usually belongs in a long-running app/worker. Jobs have parallelism, completion, timeout and retry controls; verify plan-specific rules. Cron schedules must be interpreted in the platform's documented time zone, and overlapping runs require distributed lease/checkpoint protection. An event-driven job can execute more than once; broker receipt does not imply exactly-once processing.

### 2.4 Azure Functions execution model

Functions hosts invoke code through triggers; bindings integrate supported services. Use the isolated .NET worker model for new C# applications where supported; verify .NET 10, trigger extension and plan compatibility at deployment. Flex Consumption supports per-function scale groups and always-ready instances (V-REF R03–R04); HTTP and other trigger grouping rules matter. Premium supplies prewarmed capacity and network features; Dedicated uses App Service plan capacity with appropriate Always On configuration. Legacy Consumption remains distinct; do not assume all features or limits are shared. Cold start depends on runtime, code, dependency initialization, network and hosting plan. Execution timeouts, HTTP front-end limits and shutdown grace differ by plan; never make a long financial workflow depend on one HTTP invocation remaining alive.

Durable Functions orchestrates stateful workflows using persisted history and replay. Orchestrators must follow determinism constraints; activities can retry and must be idempotent. Workflow history is not the authoritative ledger. External financial side effects must be committed/reconciled with durable business keys. Use async status endpoints for long work, with explicit authorization and expiry. Concurrency per host and scale-out multiply total downstream load; configure trigger-specific concurrency, lock renewal and broker delivery behavior rather than relying on default scaling.

### 2.5 AKS compute and scheduling

AKS manages Kubernetes control-plane responsibilities; teams still own workload configuration, node pool sizing, policies, version/upgrade planning and operational evidence. System node pools host critical system pods; user pools host workloads with appropriate labels, taints and tolerations. Requests influence scheduling and CPU shares; limits enforce resource bounds. CPU limits may throttle even if a node has spare capacity; memory limits may terminate a process when exceeded. Memory requests are not guaranteed process heap limits. Use allocatable capacity rather than advertised node capacity. Affinity/anti-affinity, topology spread and disruption budgets shape placement; a PDB constrains voluntary disruptions, not node failure or all rollout behavior.

```mermaid
flowchart TD
  M[Metrics and queue depth] --> H[HPA or KEDA]
  H --> D[Deployment desired replicas]
  D --> S[Scheduler]
  S -->|Fits| N[Existing nodes]
  S -->|Unschedulable| P[Pending pods]
  P --> CA[Cluster autoscaler]
  CA --> NP[Node pool scale-out]
  NP --> S
  V[VPA recommendations] --> REQ[Review CPU and memory requests]
  REQ --> S
```

HPA adjusts replicas from metrics; CPU utilization is relative to configured requests. VPA adjusts or recommends resource requests with mode-dependent disruption; coordinate with HPA to avoid competing controllers on the same metric. Cluster autoscaler responds to unschedulable pods and node utilization constraints, not directly to every CPU spike (V-REF R08). KEDA converts event signals into scaling decisions, often via HPA or ScaledJob. Node provisioning is slower than pod creation; retain sufficient ready node headroom for SLO and failover. Avoid privileged workloads or unrestricted node access. Use AKS workload identity, restricted admission, approved images and NetworkPolicy consistent with Guides 04–05.

### 2.6 Banking compute reference topology

```mermaid
flowchart LR
  C[Customer] --> GW[WAF and APIM]
  O[Operator] --> GW
  GW --> API[ACA payment API and BFF]
  API --> SQL[(SQL financial authority)]
  API --> CACHE[(Redis derived read cache)]
  SQL --> REL[Continuous outbox relay]
  REL --> BUS[Service Bus]
  BUS --> W[Settlement worker]
  W --> SQL
  REC[Independent reconciliation job] --> SQL
  REC --> EXT[Synthetic settlement records]
  API --> KV[Key Vault]
  W --> KV
  API --> OT[OpenTelemetry]
  W --> OT
  REC --> AUD[Protected evidence]
  OT --> MON[Azure Monitor and Sentinel]
```

Default candidates P: ACA API and continuous ACA worker; ACA Jobs for finite reconciliation and scheduled workloads; Functions isolated worker for bounded event handler alternative; AKS for workers requiring Kubernetes admission, placement or orchestration only when justified. SQL MI is a compatibility candidate, SQL VM fallback; local SQL Server 2022 compatibility 160 remains teaching baseline. Redis uses Azure Managed Redis as a disposable read accelerator; Service Bus durable delivery plus SQL inbox/outbox. Each worker uses environment-specific identity and permissions; reconciliation reads independently and cannot post money. Production, staging, nonproduction and DR follow separate deployment scopes and routes; DR cannot write until durable fencing. Benchmark hosts use the same synthetic business contract, not different applications.

## 03 — Capability comparison matrices

### 3.1 API hosting decision

| Criterion | ACA | App Service | AKS | VM / VMSS |
|---|---|---|---|---|
| Host OS ownership | Managed | Managed | Managed control plane; node duties | Customer |
| Deployment unit | Revision | App / slot | Deployment / pod | VM image / process |
| Scaling | Replica and event rules | Plan / supported app scaling | HPA/KEDA + node scaling | VMSS autoscale |
| Private ingress | Environment/ingress options | Private endpoint | Internal load balancer / ingress | Private LB / firewall |
| Outbound | VNet/environment design | VNet integration | Node/pod routing | Guest NIC/subnet |
| Identity | Managed identity | Managed identity | Workload identity | Managed identity |
| Runtime flexibility | Container contract | Supported runtimes/container | Broad Kubernetes | Full guest control |
| Operational burden | Lower | Lower | Higher | Highest guest burden |
| Cost drivers | Active/idle resource billing or dedicated profile | Plan workers | Nodes, disks, cluster tier, ops | VM, disks, ops |
| Best use here | Primary candidate | HTTP baseline comparison | Conditional orchestration | Legacy/OS fallback |

Score only after mandatory gates. Illustrative weighted model (1–5, subjective prior, not observed benchmark):

| Criterion | Weight | ACA | App Service | AKS | VMSS |
|---|---:|---:|---:|---:|---:|
| Security and private boundary | 25% | 4 | 4 | 4 | 4 |
| Operations simplicity | 25% | 5 | 5 | 2 | 2 |
| Elasticity fit | 20% | 5 | 3 | 5 | 3 |
| Release flexibility | 15% | 4 | 4 | 5 | 3 |
| Portability/control | 15% | 3 | 3 | 5 | 5 |
| Weighted result | 100% | 4.30 | 3.90 | 4.00 | 3.30 |

Security gates cannot be offset by scoring cost or convenience. If private ingress, authorization, financial correctness, supported runtime or recovery fails, reject candidate regardless of score. Recompute scoring with measured cost, throughput and operator effort; record uncertainty, independent approval and review triggers.

### 3.2 Worker and batch selection

| Workload | Continuous ACA worker | ACA Jobs | Functions | AKS |
|---|---|---|---|---|
| Outbox relay | Good for continuous polling/leases | Finite scans possible, overlap risk | Timer or event integration, checkpoint needed | Good when justified |
| Settlement consumer | Long-running processor | Finite event job if task contract fits | Service Bus trigger, configure concurrency | Long-running deployment |
| Reconciliation | Possible but idle burden | Preferred finite scheduled task | Timer with durable orchestration if needed | CronJob with separate identity |
| Scheduled report | Possible | Good | Timer trigger | CronJob |
| Complex custom placement | Limited | Limited | Limited | Strong |
| Scale-to-zero | Event-dependent | Natural for finite execution | Plan-dependent | Requires appropriate scaler/node design |

Keep reconciliation independent from payment runtime and posting rights. Job and function retries never automatically guarantee financial correctness. Lease fencing, transaction-local guards and idempotent business keys are mandatory across hosts.

### 3.3 Scaling and release choices

| Mechanism | Benefits | Risks / prerequisites |
|---|---|---|
| Horizontal scale | More parallel capacity | Database and broker saturation; startup delay |
| Vertical scale | More CPU/memory per instance | Restart/placement, diminishing returns, larger blast radius |
| Event-driven scale | Tracks queue demand | Stale metrics, retry amplification, lock expiry |
| Scheduled pre-scale | Predictable known peak | Overprovisioning and calendar assumptions |
| Predictive scaling | Forecast-based headroom | Forecast error, guardrail needed |
| Rolling deployment | Incremental change | Mixed versions and surge capacity |
| Blue-green | Fast traffic switch | Double capacity, compatible schema needed |
| Canary | Limited initial exposure | Representative traffic and abort criteria |
| Revision rollback | Fast code routing reversal | Cannot undo committed transactions or incompatible schema |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Workload contract and mandatory gates] --> B{Needs guest OS control?}
  B -->|Yes| V[VM or VMSS]
  B -->|No| K{Needs Kubernetes-specific control?}
  K -->|Yes| AKS[AKS with operating capability]
  K -->|No| F{Finite event or scheduled task?}
  F -->|Yes| J[Compare ACA Jobs and Functions]
  F -->|No| H{HTTP service only?}
  H -->|Yes| P[Compare ACA and App Service]
  H -->|No| W[Compare continuous ACA worker and Functions]
  V --> E[Controlled workload benchmark]
  AKS --> E
  J --> E
  P --> E
  W --> E
  E --> G{Security correctness SLO cost pass?}
  G -->|No| R[Reject or redesign and retest]
  G -->|Yes| D[Independent ADR review]
```

Decision procedure: classify business criticality and resource contracts; discover regions/SKUs and supported runtime; define mandatory security/residency and financial gates; identify minimum viable platforms; normalize workload and dependencies; collect measurements; compare cost per reconciled transaction and operator burden; record risks and exit path. Do not compare an insecure public endpoint with a private production architecture and claim platform superiority.

```mermaid
flowchart TD
  A[Latency or backlog rises] --> B{CPU saturated or throttled?}
  B -->|Yes| C[Profile CPU and requests limits]
  B -->|No| D{ThreadPool queue grows?}
  D -->|Yes| E[Remove blocking and bound concurrency]
  D -->|No| F{Downstream latency or pool wait grows?}
  F -->|Yes| G[Protect dependency and diagnose SQL or network]
  F -->|No| H[Check GC memory DNS cold start and retries]
  C --> I[Scale only inside downstream and quota budgets]
  E --> I
  G --> I
  H --> I
```

If requests are CPU-bound, measure CPU service demand and throttling; increasing threads does not create CPU. If waiting on asynchronous I/O, inspect pool limits and queue delay; increasing replicas can increase database load without improving response. If queue lag grows, estimate net drain rate, not just queue length. If GC dominates, reduce allocations and live-set size before enlarging memory. If mandatory headroom fails, pre-scale or reduce admitted traffic. If a new version violates financial invariants, stop traffic immediately and preserve evidence; rollback code only after compatibility review.

## 05 — Practical implementation examples

### 5.1 Repository and ownership

```text
banking-platform/
  src/Payments.Api/                 # same OCI image for hosting comparisons
  src/Payments.Application/         # inherited business contracts
  src/Payments.Infrastructure/      # SQL procedures, durable outbox, Redis reads
  src/Workers.Outbox/
  src/Workers.Settlement/
  src/Workers.Reconciliation/
  tests/Unit/                       # no real customer data
  tests/Integration/                # xUnit + Testcontainers
  tests/Performance/k6/
  tests/Benchmarks/
  infra/bicep/modules/compute/
  infra/bicep/roots/benchmark/
  infra/terraform-alternative/      # independent lab ownership only
  .github/workflows/
  pipelines/
  evidence/schemas/
  docs/adr/ADR-CLOUD-006.md
```

This is a proposed repository, not files delivered separately. Guide 03 ownership registry prevents Bicep and Terraform managing the same resources. Benchmark infrastructure has separate identities, namespaces, databases and synthetic datasets, with identical schema/statistics and image digest. Private load generator routes through approved WAF/APIM boundary for end-to-end tests; a second authorized internal test can isolate host overhead. Record boundary differences explicitly. Do not weaken policy for convenience.

### 5.2 ASP.NET Core .NET 10 bounded execution fixture

Illustrative excerpts, not a complete payment application. Use `net10.0`, C# 14 (SDK default for target), locked compatible packages and digest-pinned base images after validation. Configure production authentication following Guide 05; this sample intentionally assumes the real payment domain handler exists. The rate limiter is process-local, not a global quota; authorization and idempotency remain inside the domain/SQL transaction. Do not return success for uncommitted work.

```csharp
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.AspNetCore.Diagnostics.HealthChecks;
using System.Threading.RateLimiting;

var builder = WebApplication.CreateBuilder(args);
builder.Services.AddHealthChecks(); // add bounded dependency/readiness checks separately
builder.Services.AddRateLimiter(options =>
{
    options.RejectionStatusCode = StatusCodes.Status429TooManyRequests;
    options.AddConcurrencyLimiter("payments", limiter =>
    {
        limiter.PermitLimit = 24;
        limiter.QueueLimit = 0; // bounded admission; no unbounded in-process backlog
        limiter.QueueProcessingOrder = QueueProcessingOrder.OldestFirst;
    });
});
builder.Services.Configure<HostOptions>(o =>
    o.ShutdownTimeout = TimeSpan.FromSeconds(25));
// Register the existing payment handler, JWT profiles, policies, DbContext,
// deterministic workload credentials and telemetry from Guides 01-05.
var app = builder.Build();
app.UseRouting();
// app.UseAuthentication(); app.UseAuthorization(); in the integrated authenticated API
app.UseRateLimiter();
app.MapHealthChecks("/health/live", new HealthCheckOptions { Predicate = _ => false });
// This minimal readiness endpoint only proves process responsiveness.
// Replace with startup state + bounded critical dependency readiness before deployment.
app.MapHealthChecks("/health/ready");
app.MapGet("/benchmark/compute", () => Results.Ok(new { status = "fixture" }))
   .RequireRateLimiting("payments"); // synthetic isolated host-overhead test ONLY
app.Run();
```

The fixture does not implement customer authentication or payment posting; never expose it as a production endpoint. In the real pipeline place routing, authentication, authorization and rate limiting in an order appropriate for endpoint metadata and partition keys. Protect expensive unauthenticated paths at ingress; apply per-tenant/principal limits after validated identity. Configure request timeouts and cancellation; a cancelled HTTP request does not prove SQL rolled back. After ambiguous commit, retrieve result using durable idempotency key rather than creating a new financial instruction.

### 5.3 Async and ThreadPool

```csharp
// Bad: sync-over-async blocks a worker thread while I/O completes.
// var result = repository.ReadAsync(id, ct).Result;
// Good: release the worker while awaiting I/O; bound dependency concurrency separately.
var result = await repository.ReadAsync(id, ct);
```

Illustrative fragment assumes `repository`, `id`, `ct` exist. Kestrel accepts connections and parses HTTP; middleware executes on managed threads; async I/O yields while waiting on sockets and continuations resume on available workers. Do not wrap ordinary async database calls in Task.Run. CPU-bound computation still consumes CPU; isolate expensive work or bound concurrency. ThreadPool starvation can show growing queue/thread count and high latency even below full CPU (V-REF R11). Measure before changing minimum worker threads. .NET 10 BackgroundService ExecuteAsync runs fully on a background thread; put required synchronous startup validation in explicit startup lifecycle code (reference pointer R34). Startup completion is not equivalent to readiness.

```mermaid
sequenceDiagram
  participant G as Gateway
  participant K as Kestrel
  participant T as CLR ThreadPool
  participant D as SQL
  G->>K: Authorized request with idempotency key
  K->>T: Schedule middleware and handler
  T->>D: Async transaction call
  Note over T: Thread may serve other work while awaiting
  D-->>T: Commit or known outcome
  T-->>K: Result or retry-safe status
  K-->>G: Response
```

### 5.4 Database, cache and broker resource budgets

EF Core DbContext pooling reuses context instances; it is different from SqlClient connection pooling. Never store mutable tenant state across pooled contexts without explicit reset; use scoped contexts and transaction-local tenant guards. SqlClient pools are keyed by connection configuration and other identity factors; different connection strings or credential callbacks can fragment pools. Use supported Entra authentication with a deterministic credential; verify package version and token refresh semantics. Set per-replica pool max only after budgeting all replicas and workers. The example is a configuration fragment; server/database are placeholders, UAMI client ID is not a secret.

```json
{
  "ConnectionStrings": {
    "Payments": "Server=tcp:approved-private-sql.example,1433;Database=Payments;Authentication=Active Directory Managed Identity;User Id=<uami-client-id>;Encrypt=True;TrustServerCertificate=False;Max Pool Size=20;Connect Timeout=5"
  }
}
```

Reuse a long-lived StackExchange.Redis connection multiplexer with Azure Managed Redis Entra token renewal integration as in Guide 05; do not create one connection per request. Redis outage should trigger bounded fallback or degraded reads, never authorize payments. Reuse ServiceBusClient and processor; tune MaxConcurrentCalls, PrefetchCount and AutoCompleteMessages explicitly. Example fragment uses Azure.Identity and Azure.Messaging.ServiceBus packages and assumes an existing user-assigned identity and business handler.

```csharp
using Azure.Identity;
using Azure.Messaging.ServiceBus;

var credential = new ManagedIdentityCredential(
    ManagedIdentityId.FromUserAssignedClientId(clientId));
await using var bus = new ServiceBusClient(namespaceFqdn, credential);
await using var processor = bus.CreateProcessor(queueName, new ServiceBusProcessorOptions
{
    MaxConcurrentCalls = 8,
    PrefetchCount = 0,
    AutoCompleteMessages = false,
    MaxAutoLockRenewalDuration = TimeSpan.FromMinutes(2)
});
processor.ProcessMessageAsync += async args =>
{
    // Handler must commit SQL inbox + financial effect atomically and deduplicate.
    await handler.CommitIdempotentlyAsync(args.Message, args.CancellationToken);
    await args.CompleteMessageAsync(args.Message, args.CancellationToken);
};
processor.ProcessErrorAsync += args =>
{
    // Emit redacted structured diagnostic; never print message contents or tokens.
    return Task.CompletedTask;
};
await processor.StartProcessingAsync(stoppingToken);
// Host lifetime waits for cancellation and calls StopProcessingAsync within drain budget.
```

If completion fails after SQL commit, redelivery must be harmless. Prefetch increases local buffered locked messages; keep it low until processing latency and lock budgets are measured. Shutdown stops admission, drains bounded active work, checkpoints and closes clients. Lock loss is possible; never depend on broker lock as sole financial mutex. Cache credential instances per workload and scope; reuse service clients, not bearer tokens copied into configuration.

### 5.5 Bicep primary compute module

Illustrative ACA module, assumes platform-owned internal workload-profile environment and ACR, existing authorized UAMI, approved image digest and network. API version and resource settings must be compiled/validated against target. The module intentionally has no privileged grant, public environment creation or database deployment. In an internal environment `external: true` permits ingress from outside the app environment via the environment's internal network boundary; it does not by itself create public Internet reachability. Verify actual environment/ingress and APIM access. If APIM is in a supported same-environment topology, consider internal-only app ingress.

```bicep
param location string = resourceGroup().location
param name string
param environmentId string
param identityId string
param registryServer string
param image string // approved immutable digest reference
param workloadProfileName string = 'Consumption'
param minReplicas int = 3
param maxReplicas int = 10

resource api 'Microsoft.App/containerApps@2024-03-01' = {
  name: name
  location: location
  identity: {
    type: 'UserAssigned'
    userAssignedIdentities: { '${identityId}': {} }
  }
  properties: {
    managedEnvironmentId: environmentId
    workloadProfileName: workloadProfileName
    configuration: {
      activeRevisionsMode: 'Single'
      ingress: {
        external: true
        targetPort: 8080
        transport: 'auto'
        allowInsecure: false
      }
      registries: [ { server: registryServer, identity: identityId } ]
    }
    template: {
      containers: [
        {
          name: 'api'
          image: image
          resources: { cpu: json('1.0'), memory: '2Gi' }
          env: [ { name: 'ASPNETCORE_HTTP_PORTS', value: '8080' } ]
          probes: [
            { type: 'Startup', httpGet: { path: '/health/live', port: 8080 }, periodSeconds: 5, failureThreshold: 30 }
            { type: 'Readiness', httpGet: { path: '/health/ready', port: 8080 }, periodSeconds: 5, failureThreshold: 3 }
            { type: 'Liveness', httpGet: { path: '/health/live', port: 8080 }, periodSeconds: 10, failureThreshold: 3 }
          ]
        }
      ]
      scale: {
        minReplicas: minReplicas
        maxReplicas: maxReplicas
        rules: [ { name: 'http', http: { metadata: { concurrentRequests: '24' } } } ]
      }
    }
  }
}
output appId string = api.id
```

Production refinement: use separate pull and runtime UAMIs where platform permits, bind runtime client ID explicitly, deny unapproved attachments, enforce digest and environment ownership, configure Dapr only if justified, restrict ingress, protect private DNS, and validate probe behavior. Here one identity is a minimal teaching simplification and must not be adopted as production separation. Workload profile naming, API versions, memory/CPU combinations and probe schema are unverified. Use Bicep build, lint, ARM what-if, independent approval, then deploy only in a scoped authorized sandbox. No deployment claim.

### 5.6 App Service, VMSS and AKS module contracts

| Module | Required inputs | Outputs / evidence | Gate |
|---|---|---|---|
| App Service plan/app | Approved plan, digest, VNet integration, private endpoint, UAMI, health path | App ID, private DNS, slot identity matrix | No public data path, equivalent auth |
| VMSS | Gallery image version, SKU, zones, subnet, identity, LB backend, health extension | Instance IDs, image version, health and patch state | No public SSH/RDP; guest hardening |
| AKS user pool | Existing cluster, SKU, zones, labels, taints, min/max nodes | Allocatable capacity, node pool ID | Admission, workload identity, quota |
| ACA Jobs | Existing environment, identity, digest, trigger and timeout, retry/parallelism | Job ID, execution logs, checkpoint evidence | No overlapping unauthorized writer |
| Functions | Approved plan, runtime, storage/identity, trigger and network | Function app ID, trigger telemetry | Concurrency and timeout validation |

Example independent Terraform alternative (minimal ownership scaffold; no shared Bicep resources). Use pinned provider version and checked lock file; configure protected Azure Storage backend following Guide 03. This intentionally deploys only a tagged resource group, not billable compute; extend using reviewed modules after pricing and scope checks.

```hcl
terraform {
  required_providers {
    azurerm = { source = "hashicorp/azurerm", version = "~> 4.0" }
  }
  backend "azurerm" {}
}
provider "azurerm" { features {} }
variable "location" { type = string }
variable "lab_name" { type = string }
resource "azurerm_resource_group" "compute_lab" {
  name     = var.lab_name
  location = var.location
  tags     = { Environment = "sandbox", Owner = "compute-lab", IaCOwner = "terraform" }
}
```

Supply subscription ID via approved provider configuration/environment, exact backend values via controlled configuration, no tokens in state/plan output. `terraform init`, `validate`, `plan -out=...`, independently review plan and scope, `apply` saved plan; verify inventory; use reviewed destroy plan only for owned sandbox. Bicep and Terraform cannot own the same app, network or role assignment.

### 5.7 Kubernetes workload excerpt

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: payment-api
spec:
  replicas: 3
  selector:
    matchLabels: {app: payment-api}
  template:
    metadata:
      labels:
        app: payment-api
        azure.workload.identity/use: "true"
    spec:
      serviceAccountName: payment-api
      terminationGracePeriodSeconds: 40
      securityContext:
        runAsNonRoot: true
        seccompProfile: {type: RuntimeDefault}
      containers:
      - name: api
        image: approved.azurecr.io/payments@sha256:<approved-digest>
        ports: [{containerPort: 8080}]
        resources:
          requests: {cpu: "1", memory: "1Gi"}
          limits: {cpu: "2", memory: "2Gi"}
        securityContext:
          allowPrivilegeEscalation: false
          capabilities: {drop: [ALL]}
        startupProbe:
          httpGet: {path: /health/live, port: 8080}
          periodSeconds: 5
          failureThreshold: 30
        readinessProbe:
          httpGet: {path: /health/ready, port: 8080}
        livenessProbe:
          httpGet: {path: /health/live, port: 8080}
---
apiVersion: autoscaling/v2
kind: HorizontalPodAutoscaler
metadata:
  name: payment-api
spec:
  scaleTargetRef: {apiVersion: apps/v1, kind: Deployment, name: payment-api}
  minReplicas: 3
  maxReplicas: 10
  metrics:
  - type: Resource
    resource:
      name: cpu
      target: {type: Utilization, averageUtilization: 65}
```

Placeholders must be replaced, service account federation provisioned independently, metrics API available, ingress/Service/NetworkPolicy added. Add topology spread across available zones, appropriate PDB and node pool placement; avoid scheduling constraints that make all replicas pending. For parity experiments match effective CPU and memory constraints across platforms or document differences. A CPU limit of 2 and request of 1 means HPA target 65% is 0.65 cores per pod, not 65% of the 2-core limit.

### 5.8 Release and health protocol

```mermaid
sequenceDiagram
  participant CI as Federated CI
  participant R as Approved registry
  participant P as Platform
  participant V as Independent verifier
  participant G as Gateway
  CI->>R: Promote signed immutable digest
  CI->>P: Deploy candidate with zero or limited traffic
  P->>P: Startup and readiness
  V->>P: Synthetic auth and financial invariant probes
  V->>G: Approve limited canary if gates pass
  G->>P: Shift approved percentage
  V->>V: Compare latency errors and reconciliation
  alt gate fails
    V->>G: Abort candidate traffic
    Note over P: Preserve evidence; reconcile committed effects
  else gates pass
    V->>G: Approve promotion
  end
  G->>P: Drain previous version before retirement
```

Startup probe gives slow initialization time; readiness removes a replica from traffic when it cannot safely serve; liveness restarts a stuck process. Liveness must not fail merely because shared SQL is unavailable, or all replicas may restart together. Readiness checks must be bounded and carefully chosen; probe storms can overload dependencies. Separate process health, dependency degradation and transaction acceptance state. On termination stop accepting work, drain in-flight requests within platform deadline, stop receiving messages, finish or abandon safely, flush bounded telemetry. SIGTERM handling varies across runtimes/platforms; test actual grace. Schema evolution: expand first, deploy compatible versions, backfill with verification, contract only after old readers/writers removed. Rollback routes traffic, not ledger history.

### 5.9 GitHub Actions and Azure DevOps

Pipeline contract (illustrative): build once using locked SDK and dependencies; test; scan; produce SBOM and signed provenance; approve immutable digest; Bicep compile/what-if; independent deployment approval; federated environment-scoped identity; deploy and observe; capture evidence; cleanup benchmark resources. GitHub OIDC permission `id-token: write` belongs only in protected deployment job, never untrusted PR jobs. Pin action SHAs and validate actual action versions. Azure DevOps alternative uses scoped ARM workload identity federated service connection, environment checks and reviewed artifacts. Separate build, deployment, grant and verification identities. Private runners may be required for private endpoints; isolate runner network and credentials. No pipeline YAML is represented as executed.

### 5.10 Benchmark methodology and experiment harness

Two experiment tracks: A isolates compute overhead using the same synthetic fixture and private path; B runs the inherited payment API with identical authorization, payload distribution, SQL schema, dataset, cache behavior, broker and outbox/reconciliation. Track B is required for hosting selection. Use separate identical restored databases or reset sequential runs to same snapshot; no concurrent cross-candidate load on one SQL database. Record exact region, SKU, image digest, OS/architecture, CPU/memory limits, replica counts, identity configuration, database service tier, data seed, cache state, load-generator resources, APIM policy, TLS and network path. If a platform cannot match resource sizes, report measured effective capacity and actual cost rather than pretending equivalence.

| Stage | Proposed protocol | Evidence |
|---|---|---|
| Preflight | Verify authorization and negative paths; no real data | Signed test result, inventory |
| Warm baseline | 10 min warm-up; reset between runs | Startup times, baseline counters |
| Steady | 15 min at 25/50/75% planned peak, three repeats | Histograms, throughput, errors |
| Peak | 15 min target peak; verify bounded admission | Successful reconciled TPS, saturation |
| Burst | Controlled step increase; record scale lag | Replica/node timeline, rejected load |
| Cold | Approved idle/scale-zero where safe | First request and first token latency |
| Failure | One instance/zone simulation or dependency fault | Recovery, invariant and queue lag evidence |
| Soak | 2 hours at approved sustained rate | Memory trend, GC, leaks, cost |
| Reconcile | Stop traffic, drain obligations, compare SQL and external fixture | Zero unexplained financial discrepancy |

Use k6 open arrival-rate to avoid hiding saturation via coordinated omission. Distinguish generated requests, admitted requests, HTTP successes, unique committed instructions and fully reconciled transactions. Client timeouts and retries must reuse business keys. Example k6 host-overhead fixture only, not a payment API benchmark:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { steady: { executor: 'constant-arrival-rate', rate: 50,
    timeUnit: '1s', duration: '5m', preAllocatedVUs: 30, maxVUs: 100 } },
  thresholds: { http_req_failed: ['rate<0.01'], http_req_duration: ['p(95)<250'], dropped_iterations: ['count==0'] }
};
export default function () {
  const response = http.get(`${__ENV.APPROVED_LAB_URL}/benchmark/compute`, { timeout: '2s' });
  check(response, { 'fixture responds': r => r.status === 200 });
}
```

Do not execute without approved private lab URL, load cap and owner. For payment track, replace GET with existing authenticated API contract, unique synthetic idempotency keys per logical instruction, bounded retry and maker/checker fixtures. Do not place live access tokens in scripts or outputs. Verify load generator capacity and dropped iterations. Store raw histograms or suitable aggregation, not averaged p99 across runs. Report median run and worst run; randomize candidate order and repeat to reduce time-dependent bias. Never claim a platform wins without measured data.

BenchmarkDotNet microbenchmarks isolate small CPU/allocation differences, not end-to-end network or SQL latency. Example class for a synthetic fee calculation, not business fee policy:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
[MemoryDiagnoser]
public class FeeBenchmarks
{
    [Benchmark]
    public decimal SyntheticFee() => decimal.Round(1250.50m * 0.002m, 2);
}
// In a separate console project: BenchmarkRunner.Run<FeeBenchmarks>();
```

Use Release build, pinned runtime, architecture, power/CPU conditions, no debugger. Do not extrapolate a nanosecond microbenchmark into payment TPS without full-path service demand. xUnit/Testcontainers should exercise real SQL transaction guards and Redis/broker fixture semantics where supported; local broker substitutes cannot prove Azure Service Bus lock/failover behavior. Run cloud integration separately with scoped principals.

### 5.11 Runtime diagnostics and observability

Use OpenTelemetry traces, metrics and structured logs correlated with APIM requests and broker message IDs (nonsecret, bounded cardinality). Azure Monitor/Application Insights collect approved telemetry, while security audit evidence uses protected custody separate from sampled traces. Measure CPU usage/limit/throttling, working set/RSS, GC heap/committed bytes, allocation rate, GC pause, ThreadPool queue/thread count, Kestrel connections, request queue and durations, SQL pool waits, dependency durations, token acquisitions, broker lag, replica readiness, node capacity and deployment events. Avoid tenant/account IDs as metric labels. Redact tokens, connection strings, payloads and PII.

```bash
# Authorized isolated process only; discover PID with dotnet-counters ps.
dotnet-counters monitor --process-id "$LAB_PID" --counters System.Runtime
dotnet-trace collect --process-id "$LAB_PID" --duration 00:00:30
dotnet-dump collect --process-id "$LAB_PID" --type Mini
```

Commands are illustrative; validate tool versions, permissions, platform diagnostic support, output storage and sensitive-data handling. Managed PaaS may not permit host attachment; use supported sidecar/diagnostic mechanisms or local replica. Dumps can contain secrets and customer data even when called Mini; use synthetic data, restricted encrypted storage and approved deletion. Do not collect production dumps without separate authorization. Server GC uses multiple heaps/threads depending on runtime configuration and available processors; workstation GC may suit small memory-bound workloads. LOH generally holds objects at least 85,000 bytes; reduce large allocations and copying. Container memory limit includes native allocations, stacks and runtime overhead, not just managed heap. Runtime GC heap hard limits are distinct from process/container limits (V-REF R12). Avoid arbitrary GC mode or heap tuning without measurements.

### 5.12 Integrated laboratory workbook

All labs below are proposed, not executed. For each, record the commit, image digest, tool versions, subscription/resource identifiers, region, timestamp, workload seed, expected and actual outcomes, artifacts, reviewer and cleanup confirmation. Start locally where possible. Only provision approved cloud resources for labs that require them. Abort on unexpected cost, identity boundary failure, unexplained ledger discrepancy or exceeded load cap. Preserve evidence before deleting resources.

| ID | Laboratory | Procedure | Expected evidence / cleanup |
|---|---|---|---|
| L01 | CPU topology | Inspect local logical CPUs and NUMA with OS tools; run bounded CPU benchmark at 1/2/4 threads | Topology and throughput curve; stop benchmark |
| L02 | Memory locality | Compare sequential and strided synthetic arrays with same working set | Allocation/CPU counters; remove scratch data |
| L03 | VM SKU selection | Discover regional SKU restrictions and quota; compare CPU/memory/disk contracts | Timestamped inventory; no VM required |
| L04 | Burstable compute | Model credit exhaustion; optionally test approved B-series VM | Credit metrics and latency; remove VM and disks |
| L05 | Immutable VM image | Build sanitized image, scan and version in gallery | Image digest/version, patch record; retire lab image |
| L06 | VMSS rollout | Deploy small approved fleet, probe candidate, drain previous image | Health timeline and rollback evidence; delete fleet |
| L07 | App Service baseline | Deploy same image in approved private plan; run fixture | Capacity and private-path evidence; remove plan |
| L08 | App Service slots | Stage candidate, verify sticky settings and identity before swap | No unauthorized writes; remove slot |
| L09 | ACA module | Build and what-if Bicep, review and deploy approved fixture | Deployment and readiness logs; delete app |
| L10 | ACA revisions | Deploy two compatible revisions, controlled traffic split and abort | Per-revision metrics; deactivate candidate |
| L11 | ACA scale behavior | Step load within cap, compare min replica and scaling signal | Replica timeline, rejected load; restore baseline |
| L12 | Cold start | Compare supported idle/always-ready configuration | First-request distribution; restore min capacity |
| L13 | ACA Jobs | Run finite synthetic reconciliation job twice with same checkpoint | No duplicate result; delete job |
| L14 | Functions | Run isolated-worker synthetic Service Bus trigger at bounded concurrency | Invocation, delivery and lock metrics; remove app |
| L15 | Durable workflow | Replay synthetic activity with durable idempotency key | One financial effect; clear lab history per policy |
| L16 | AKS deployment | Deploy restricted pod fixture with workload identity | Admission, private path, role test; delete namespace |
| L17 | HPA | Generate capped load, measure replica adjustment | Metrics and HPA decisions; restore replicas |
| L18 | Cluster autoscaler | Create approved bounded pending workload; observe node scaling | Scheduling and quota evidence; delete workload |
| L19 | CPU limits | Compare equal synthetic CPU demand under two limits | Throttled time and throughput; reset limits |
| L20 | Memory and GC | Compare allocation-heavy and bounded fixtures | GC/working-set trace; delete diagnostic outputs securely |
| L21 | ThreadPool starvation | Local only: compare async I/O and controlled blocking fixture | Queue/thread/latency evidence; stop fixture |
| L22 | SQL pool budget | Run identical synthetic transaction mix with bounded pool sizes | Pool waits and unique commits; reset database |
| L23 | Redis reuse | Compare warm/cold cache and bounded cache-outage fallback | No financial authority change; restore cache |
| L24 | Service Bus processor | Replay synthetic message after committed inbox/outbox | One effect, completion evidence; purge only lab queue |
| L25 | Admission control | Saturate configured local permit count using approved load | Bounded queue and rejection; stop generator |
| L26 | Graceful shutdown | Terminate lab replica during synthetic request/worker activity | Reconciliation and redelivery outcomes; restore |
| L27 | Probe semantics | Inject approved dependency outage; confirm no liveness cascade | Probe timeline; remove fault |
| L28 | Canary and schema | Deploy compatible change; abort on synthetic error threshold | No unexplained ledger difference; restore baseline |
| L29 | Zone/node loss | Simulate bounded loss in sandbox; measure remaining capacity | RTO, recovery and invariant evidence; restore nodes |
| L30 | Identity boundaries | Use actual lab principals for positive and denied data operations | No cross-environment grants; remove lab grants |
| L31 | BenchmarkDotNet | Compare two synthetic pure computation implementations | Raw results and allocations; no production inference |
| L32 | k6 comparison | Run approved A/B tracks across candidate hosts with same dataset | Raw histogram, reconciled TPS and cost; remove resources |
| L33 | Terraform alternative | Plan/apply separately owned lab scope and reviewed destroy | State custody and cleanup; preserve evidence |
| L34 | FinOps | Reconcile tagged spend, idle capacity and shared allocations | Actual bill or explicit missing cost data |
| L35 | DR readiness | Rehearse isolated recovery, writer fencing and independent reconciliation | No dual writer, measured recovery; restore isolation |
| L36 | Integrated acceptance | Independent reviewer repeats benchmark and negative tests | Signed evidence manifest; retire lab resources |

## 06 — Enterprise scenarios

### 6.1 Payday traffic and admission control

A synthetic banking API receives 1,200 requests/s at peak. CPU service demand, SQL writes and external calls are measured independently. Scale ACA replicas ahead of the expected peak using an approved schedule or capacity floor; do not rely entirely on reactive autoscaling. APIM protects ingress, the API applies authenticated tenant limits and local concurrency caps, and SQL applies current maker-checker and entitlement checks. If SQL concurrency saturates, reject or defer safely rather than scale until every connection pool is full. For a timeout after commit, return a retry-safe status or let the client query the original idempotency key. Never report an ambiguous outcome as a definite failed transfer.

### 6.2 Settlement burst and broker redelivery

A downstream settlement simulator recovers after a planned outage, leaving 30,000 messages. Increase workers only within SQL and external-provider concurrency budgets. The relay publishes a durable outbox record; a worker commits inbox deduplication and state change before completing the broker message. If the host stops between commit and completion, a redelivery finds the existing effect. An independent reconciliation job compares committed journals and synthetic external settlement records. Queue lag falling does not demonstrate correctness: verify unique IDs, sums, balanced postings and unexplained discrepancies.

### 6.3 Independent reconciliation and scheduled work

A nightly ACA Job or AKS CronJob uses a separate read-only financial identity and separate evidence write scope. The scheduler may duplicate or miss triggers, so use durable run identifiers, checkpoint windows and a lease with fencing where needed. Reconciliation never repairs ledger rows directly. Discrepancies create cases for independent investigation and approved corrective entries. A missed run raises an alert based on expected completion time, not merely job failure logs. A timer-triggered Function is an alternative if its timeout, concurrency and history semantics fit.

### 6.4 Legacy dependency requiring VM

An approved legacy adapter requires a guest OS library not supported by managed application platforms. Isolate it in a dedicated VMSS or VM with private connectivity, managed identity, versioned image and patch ownership. Do not move the payment API to VMs merely because one adapter needs guest control. Keep the adapter contract asynchronous where feasible and protect against its outage. Re-evaluate migration when the library is replaced. Include backup, recovery, licensing and operational labor in TCO.

### 6.5 Failed release and zone impairment

During a synthetic canary, p99 rises and a new version produces an unexplained financial discrepancy. Immediately halt candidate admission and preserve evidence; reconcile already committed instructions before deciding whether rollback is safe. If a zone also fails, remaining replicas must serve the admitted load or explicitly shed traffic. Do not promote DR writers until the previous writer is fenced and durable recovery evidence is available. A fast traffic-manager switch without database authority fencing is unsafe. Rehearse application rollback against expanded schema; never roll back ledger rows as an application rollback technique.

### 6.6 Compute isolation and privilege compromise

An untrusted image or overprivileged deployment principal can indirectly exercise runtime permissions by changing application code or attaching an identity. Enforce signed digest, protected promotion, separate deployment/grant identities, least-privilege attachment permissions and independent audit. Contain by disabling affected routes and identity access using approved procedures, revoke relevant grants/credentials, replace compromised replicas and verify actual denial at targets. Preserve evidence; do not assume token revocation is immediate across all services. Reconcile any financial effects before reopening. MAS applicability, supplier arrangements, audit access and recovery obligations require institution-specific compliance review.

## 07 — Performance, security and operations

### 7.1 CPU sizing and service demand

Let lambda be successful requests per second, D CPU-seconds per request, C effective CPU capacity per replica in cores and U target utilization. Ideal steady replica count = ceil(lambda × D / (C × U)). This ignores GC nonlinearity, host variance, throttling, dependency limits and scaling delay. Measure D from incremental CPU seconds divided by completed requests in a stable window, with idle baseline removed where appropriate. Include worker and telemetry demand separately.

Example P: 1,200 req/s × 0.004 CPU-s = 4.8 cores of demand. At 1 vCPU/replica and 65% target, ceil(4.8/0.65) = 8 replicas. For balanced three-zone placement and loss of the largest zone, 12 replicas leaves 8; 11 leaves at most 7 in worst balanced loss. Need 12 if this is a hard simultaneous zone-loss capacity requirement and placement is verified. If 2 vCPU per replica with unchanged demand, steady minimum ceil(4.8/1.3)=4; zone-loss minimum 6. Larger replicas reduce count but increase per-replica blast radius and may change actual service demand. Validate allocation, not just configured vCPU.

CPU request versus limit: a Kubernetes pod requesting 1 core and limited to 2 can be scheduled on a node with 1 core of free allocatable request capacity, yet burst toward 2 if host capacity permits. At average 0.8 core it is at 80% of request, 40% of limit. HPA with target 65% and 6 replicas recommends ceil(6×80/65)=8 before stabilization/tolerance and metric availability rules. A CPU throttling metric must be interpreted together with actual utilization and latency.

### 7.2 Memory and node bin packing

Illustrative per-replica memory budget (MiB): managed live/working heap 700, GC transient headroom 300, native/runtime 220, stacks 80, network and serialization buffers 160, telemetry 80, safety reserve 300 = 1,840 MiB. A 2 GiB limit leaves 208 MiB. At an allocation rate of 40 MiB/s, 10 seconds of allocation is 400 MiB of churn, not necessarily retained live memory; GC can reclaim short-lived objects. Measure working set, GC committed memory, allocations and peak rollout. Use a lower GC heap limit only after accounting for non-GC memory; GC heap limit is not a guarantee that total RSS stays within container limit.

For an illustrative 8-vCPU/32-GiB AKS node with allocatable 7 vCPU/28 GiB, reserve 1 vCPU/4 GiB for DaemonSets and other scheduled overhead. Remaining 6 vCPU/24 GiB. A pod requesting 1 vCPU and 2 GiB fits min(floor(6/1), floor(24/2)) = 6 pods per node before topology constraints and pod count/IP limits. For 12 replicas plus 3 rollout surge pods, ceil(15/6)=3 nodes. To retain 12 pods after losing one of three balanced nodes, 3 nodes suffice only if remaining 2 can hold 12 and pods can be rescheduled; to handle surge simultaneously, need more capacity (e.g. 6 nodes distributed two per zone leaves 4 nodes). Distinguish immediate already-running capacity from eventual rescheduling. Include system pools, max pods and subnet IP budget from Guide 04.

### 7.3 Little's Law and queueing

L = lambda × W for stable system averages, consistent population and observation interval. At 1,200 req/s and 80 ms mean response time, expected in-flight requests = 96. At 250 ms mean during degradation, 300 requests. This is not a percentile identity and does not predict tail latency. If a service allows 24 concurrent requests per replica and 8 replicas, total local permits = 192; requests above this budget must be rejected or queued at a deliberately bounded layer. APIM limits are not exact global financial quotas; SQL remains authority.

Simple M/M/1 teaching approximation: service rate mu=100/s, arrival lambda=80/s, mean system time = 1/(mu-lambda)=0.05 s. At 95/s, mean = 0.2 s. Real payment traffic is not necessarily Poisson/exponential; multiple resources, bursts, retries, heavy tails and locks violate assumptions. Use it to explain saturation, not predict production p99. Measure tail latency, dropped work, backlog and dependency utilization under controlled arrival rates.

### 7.4 SQL connections, workers and downstream budgets

A proposed database cap of 300 usable concurrent connections is allocated: 40 operator/migration/recovery, 40 relay/settlement, 20 reconciliation, 200 API. At 8 API replicas × 20 max pooled connections = 160, leaving 40 in API budget. At 12 replicas after pre-scaling, 240 exceeds the 200 cap. Reduce per-replica max to floor(200/12)=16, or increase validated DB capacity; include multiple pool keys, old and new revisions, background tasks and reserved connections. Pool max is not identical to active SQL work; separately bound concurrent transactions. For rollout surge to 15 replicas, 13 connections each yields 195; confirm latency and queue wait at that cap. If 12 replicas each admit 24 requests, there can be 288 application permits but only 192 pooled connections at 16 each; measure waiting and avoid unbounded queueing.

Service Bus: 10 workers × 8 concurrent calls = 80 potential concurrent handlers. If each handler requires one SQL transaction and workers have a 40-connection budget, use 4 calls per worker or fewer workers, subject to measured transaction overlap. If external settlement cap is 25 concurrent requests, impose an additional scoped budget and choose worker concurrency accordingly. Use bounded retries with jitter, deadlines and retry classification. Do not retry permanent permission denial or business validation failures; redelivery must retain durable instruction identity.

### 7.5 Backlog and autoscaling

For backlog B, ongoing arrivals lambda, n workers and measured sustained completion rate r per worker, ideal drain time = B/(nr-lambda) when nr > lambda. If not, backlog cannot drain. Example: B=30,000, lambda=100/s, r=25/s, n=8 => 200/s service, net 100/s, drain 300 s. With 5 workers net 25/s, drain 1,200 s. To drain within 240 s, n >= ceil((100+30,000/240)/25)=9. If SQL or external cap allows only 180 completions/s, the target is infeasible (net 80/s; 375 s minimum). Report infeasibility rather than overriding downstream limits.

Scale lag example: arrival jumps from 400 to 1,200/s, existing capacity 600/s, new replicas ready after 45 s. Potential excess = (1,200−600)×45=27,000 requests. A synchronous payment API cannot safely buffer 27,000 arbitrary requests; pre-scale, apply admission limits and return retry-safe responses. For durable asynchronous work, queue retention and lag SLO may allow buffering; calculate net drain and expiry. Scaling rules must have a maximum that respects quota, IP, connection and token acquisition budgets. Use separate scaling signals for API requests and settlement backlog, and stabilization/cooldown to avoid oscillation.

### 7.6 Availability, quotas and capacity reservations

Three independent serial dependencies at assumed 99.95%, 99.99%, 99.9% yield 0.9995×0.9999×0.999=99.840065% (approximately 69.1 minutes per 30 days). Independence is illustrative; shared DNS, identity, region and operator failures correlate. Platform SLA credit is not an application SLO or financial recovery guarantee. Two independent replicas of availability 0.99 would give at-least-one availability 1−(0.01)^2=99.99%, but only if one can serve demand and failures truly independent. Model full path, including SQL and authorization. Define request-based availability for authorized valid requests and separate financial correctness invariant (zero unexplained discrepancies), not simply host uptime.

Quota example: 80 regional VM-family vCPU, 24 already used, planned 10 nodes×4=40 plus 2 upgrade surge×4=8 -> 72 used, 8 free (10% headroom). Proposed 20% headroom requires quota >= ceil(72/0.8)=90 vCPU. Check total regional quota as well as family quota, AKS limits and actual SKU availability; quota increase does not reserve physical capacity. Capacity reservations may help eligible IaaS critical workloads, but check support, placement, cost and failover plans. Do not assume ACA/App Service quota corresponds to VM family quota.

### 7.7 FinOps and compute cost comparison

All figures hypothetical SGD, not current provider quotes. Compare same reconciled transaction count, target availability and security; actual rates depend on region, tier, OS, commitments, usage and support. Separate marginal compute charges from full TCO and shared platform allocation.

| Monthly item | ACA | App Service | AKS | VMSS |
|---|---:|---:|---:|---:|
| API compute including idle floor | 780 | 960 | 1,200 | 1,100 |
| Worker compute | 420 | 500 | 500 | 650 |
| Shared host/control overhead | 120 | 100 | 350 | 250 |
| Disks, image and build allocation | 80 | 80 | 150 | 250 |
| Operations labor allocation | 900 | 900 | 1,800 | 2,200 |
| Total | 2,300 | 2,540 | 4,000 | 4,450 |
| At 3 million reconciled transactions | 0.000767 | 0.000847 | 0.001333 | 0.001483 |

Excluded SQL, Redis, Service Bus, networking, security, telemetry, tax, DR and supplier support; calculate full TCO separately without double counting. App Service may allocate a whole plan, AKS includes idle node/system capacity and ACA dedicated profile may have minimum charges. Consumption illustration: 4 active replicas×1 vCPU×360 h×S$0.08/vCPU-h = S$115.20, plus 4×2 GiB×360 h×S$0.012/GiB-h = S$34.56; total S$149.76 before idle billing, request meters, free grants and other costs. Rates are invented planning values, not Azure meter definitions. Compare actual usage export to estimate.

Commitment illustration: baseline compute 1,000 h/month at S$0.20/h costs S$200. A hypothetical commitment priced S$0.14/h for 1,000 h costs S$140 regardless of use; break-even utilization 70% if unused commitment cannot be reallocated. At 500 used hours, on-demand S$100 is cheaper. Real reservations and savings plans apply to eligible meters and terms; verify actual benefit and accounting. Spot is suitable for interruptible checkpointed workloads, not sole critical capacity. Rightsize using sustained utilization and tail latency, not average CPU alone. Include regional capacity and exit tests; avoid commitments before workload stability is demonstrated.

### 7.8 Security, governance and observability

| Control | Implementation | Evidence |
|---|---|---|
| Compute isolation | Environment subscriptions, separate workload pools as required | Actual denied cross-environment operations |
| Artifact integrity | Locked build, scan, signed digest, admission checks | Build provenance and pull digest |
| Runtime privilege | Non-root, restricted capabilities, deterministic MI | Container policy plus target authorization tests |
| Network | Private ingress/data paths, approved egress and DNS | Route/TLS/denial evidence |
| Deployment | Independent approval, protected federation, scope restrictions | ARM/CI logs and digest mapping |
| Financial correctness | SQL transaction guards, inbox/outbox and reconciliation | Unique effects, balanced sums, denied direct DML |
| Privacy | Synthetic lab data, redaction and sink retention | Receipt and deletion/hold evidence |
| Recovery | Graceful drain, compatible rollback, fenced regional promotion | Measured RTO/RPO and reconciled ledger |

Proposed SLOs for benchmark only: p95 <=250 ms, p99 <=600 ms for defined authorized API mix, >=99.9% successful eligible requests within deadline, zero unexplained financial discrepancies, backlog drain <=300 s for defined burst, no unapproved target access, no OOM at planned peak, steady CPU target <=65%, memory peak <=80% of limit during soak. These are illustrative targets requiring business approval. Define denominator and measurement window; rejected valid requests count against availability unless the approved SLO explicitly defines another category. Do not silently exclude timeouts or dropped load.

Monitor p50/p95/p99, errors by class, admitted and rejected requests, unique committed/reconciled TPS, CPU and throttling, GC pauses, allocation rate, working set, ThreadPool queue, database pool waits, broker oldest message age, lock lost/retry counts, scale lag, rollout events, quota headroom, identity failures and cost variance. Use independent reconciliation alerts and security evidence receipt monitoring. Runbooks: identify affected revision/zone, freeze change, inspect critical path, bound admission, restore safe capacity, reconcile effects and document root cause. No automatic restart or scaling should override a financial or identity safety gate.

## 08 — Best practices and anti-patterns

| Anti-pattern | Why it fails | Preferred engineering approach |
|---|---|---|
| vCPU equals physical core | SMT and scheduling change effective capacity | Measure CPU seconds and throughput |
| CPU average only | Hides bursts and throttling | Tail latency, per-replica metrics and saturation |
| More replicas always faster | Multiplies SQL pools and external calls | Joint downstream budget |
| Scale-to-zero critical API | Cold-start and readiness latency | Approved minimum warm capacity |
| Everything on AKS | Unjustified cluster complexity | Managed-service-first evidence |
| Everything on Functions | Finite invocation model not universal | Match workload lifecycle |
| Shared App Service plan for all apps | Noisy neighbor and shared blast radius | Critical workload plan isolation |
| Burstable VM for steady peak | Credit exhaustion | Sustained capacity benchmark |
| Spot as sole critical worker | Eviction risk | Regular-capacity floor and checkpoints |
| Temporary disk as ledger | Data loss on lifecycle event | Durable SQL authority |
| Liveness tests shared SQL | Restart cascade | Separate bounded readiness and liveness |
| Sync-over-async | ThreadPool starvation | Async I/O with admission limits |
| Unlimited task fan-out | Memory and dependency saturation | Bounded concurrency and deadlines |
| Per-request Redis/client creation | Connection/token churn | Reuse service clients and credentials |
| GC heap limit equals RSS limit | Native/stack/buffer memory ignored | Full process budget |
| Unbounded prefetch | Locked messages age in buffer | Tune to completion and lock budgets |
| Complete message before commit | Lost obligations | Commit inbox/effect first, complete after |
| Sticky session as financial state | Replica loss breaks correctness | Durable transaction state |
| Rollback ledger with code | Destroys committed history | Compatible code rollback and reconciliation |
| Same role for deploy and grant | Indirect escalation | Separate approvals and identities |
| Benchmark unauthenticated only | Removes real security cost | Separate fixture and full-contract tracks |
| Compare unequal data/services | Misattributes dependency effects | Matched fixtures and disclose differences |
| Average p99 across runs | Invalid distribution summary | Preserve histograms and per-run percentiles |
| Green dashboard equals approval | Missing negative evidence | Independent test/evidence gates |

## 09 — Testing and validation

All tests below are proposed. Actual result is **not run** until immutable evidence exists. Independent verification must use the same artifact, environment and control version. Record expected result and actual result separately. Negative tests require authorized lab scope and must verify target denial, not merely network timeout or a missing client configuration.

| ID | Verification | Expected result / evidence |
|---|---|---|
| TS-001 | SKU discovery | Current regional SKU and restrictions recorded |
| TS-002 | Quota | Total and family quotas cover peak and surge |
| TS-003 | VM image | Approved version and patch evidence |
| TS-004 | VM guest access | Public administrative ports denied |
| TS-005 | VMSS placement | Verified failure-domain distribution |
| TS-006 | App Service private ingress | Unauthorized public path denied |
| TS-007 | App Service outbound | Approved private dependencies reachable |
| TS-008 | Slot identity | Staging cannot write production ledger |
| TS-009 | ACA environment | Private network scope verified |
| TS-010 | ACA revision | Digest and revision identity match |
| TS-011 | Traffic splitting | Observed routing matches configured intent within sampling |
| TS-012 | Session state | Replica replacement preserves durable business state |
| TS-013 | Cold start | Measured distribution meets approved target |
| TS-014 | Job overlap | Duplicate scheduled run has no duplicate effect |
| TS-015 | Functions trigger | Authorized trigger and bounded concurrency |
| TS-016 | Durable activity retry | Duplicate activity produces one effect |
| TS-017 | AKS admission | Restricted workload accepted, privileged fixture denied |
| TS-018 | AKS workload identity | Correct service account accepted, wrong one denied |
| TS-019 | HPA | Replica response recorded under capped load |
| TS-020 | Node autoscaler | Pending pod and node readiness evidence |
| TS-021 | CPU throttling | Measured at defined limits |
| TS-022 | Memory limit | Peak RSS and OOM behavior recorded |
| TS-023 | GC allocation | Allocation and pause distributions captured |
| TS-024 | ThreadPool | Async fixture and blocking comparison recorded |
| TS-025 | Connection pooling | Total pool budget enforced during surge |
| TS-026 | Redis outage | Bounded fallback, no authorization bypass |
| TS-027 | Token reuse | Acquisition rate measured without token disclosure |
| TS-028 | Service Bus lock loss | Redelivery preserves unique financial effect |
| TS-029 | Admission limit | Queue bounded and excess rejected safely |
| TS-030 | Timeout | Ambiguous commit recovered by same idempotency key |
| TS-031 | Startup probe | Slow startup does not prematurely accept traffic |
| TS-032 | Readiness | Unsafe replica removed from admission |
| TS-033 | Liveness | Dependency outage does not cause restart cascade |
| TS-034 | Graceful shutdown | Drain or redelivery verified |
| TS-035 | Canary | Threshold breach stops candidate traffic |
| TS-036 | Schema compatibility | Old/new versions safe on expanded schema |
| TS-037 | Zone loss | Remaining admitted capacity and recovery measured |
| TS-038 | DR fencing | Only approved writer can commit |
| TS-039 | Cross-tenant | Unauthorized account access denied |
| TS-040 | Maker-checker | Self-approval denied in durable transaction |
| TS-041 | Direct DML | Runtime identity cannot bypass procedures |
| TS-042 | Reconciliation | Independent identity cannot post money |
| TS-043 | Artifact tamper | Unapproved image rejected |
| TS-044 | Deployment scope | Wrong environment principal denied |
| TS-045 | IaC ownership | No shared Bicep/Terraform managed resource |
| TS-046 | Telemetry redaction | No tokens or synthetic sensitive fields in disallowed sinks |
| TS-047 | Audit custody | Unauthorized delete denied |
| TS-048 | Benchmark parity | Dataset, digest and security boundary documented |
| TS-049 | Load generator | Dropped iterations and saturation reported |
| TS-050 | Steady latency | p95/p99 and eligible success rate recorded |
| TS-051 | Burst and soak | Scaling lag and memory trend recorded |
| TS-052 | Cost | Actual tagged cost and allocation reconciled |
| TS-053 | Cleanup | Inventory and residual charges checked |
| TS-054 | Independent acceptance | Reviewer confirms evidence scope and limitations |

### 9.1 Evidence record and benchmark result worksheet

```json
{"testId":"TS-048","status":"not-run","artifactDigest":null,"environmentId":null,"region":null,"toolVersions":{},"startedUtc":null,"endedUtc":null,"expected":"matched workload and boundaries","actual":null,"evidenceUris":[],"reviewer":null}
```

| Candidate | Effective CPU / memory | p95 / p99 | Unique reconciled TPS | Cost per transaction | Negative tests | Result |
|---|---|---|---|---|---|---|
| ACA | Pending | Pending | Pending | Pending | Pending | Not run |
| App Service | Pending | Pending | Pending | Pending | Pending | Not run |
| AKS | Pending | Pending | Pending | Pending | Pending | Not run |
| VMSS | Pending | Pending | Pending | Pending | Pending | Not run |

No benchmark winner has been established. Run structural, unit, integration, policy and end-to-end checks separately; test fault cases with approved blast radius and stop criteria. A missing test, stale evidence, or exception is not a pass.

## 10 — Production readiness checklist

Every gate begins unchecked. Assign accountable owner, evidence URI, artifact, scope, expiration and independent approver. Mandatory financial, security and legal failures block release.

- [ ] G-001 Business workload contract and SLO approved.
- [ ] G-002 Prior ADRs and Phase 04 open debt linked.
- [ ] G-003 Region and residency approved.
- [ ] G-004 SKU and runtime support verified.
- [ ] G-005 Quota and physical capacity risk reviewed.
- [ ] G-006 Compute platform alternatives benchmarked.
- [ ] G-007 Image digest and provenance verified.
- [ ] G-008 VM image/patch lifecycle approved if used.
- [ ] G-009 Private administrative access verified.
- [ ] G-010 App Service plan isolation verified if used.
- [ ] G-011 Slot settings and identities reviewed.
- [ ] G-012 ACA environment and revision settings validated.
- [ ] G-013 ACA replica minimum and maximum validated.
- [ ] G-014 Jobs retry/overlap semantics verified.
- [ ] G-015 Functions plan and timeout verified if used.
- [ ] G-016 AKS node pool and scheduling verified if used.
- [ ] G-017 Kubernetes admission and workload identity verified.
- [ ] G-018 CPU requests/limits and throttling tested.
- [ ] G-019 Memory budget and GC behavior tested.
- [ ] G-020 ThreadPool and async I/O measured.
- [ ] G-021 Connection pool budget covers rollout.
- [ ] G-022 Redis client reuse and fallback tested.
- [ ] G-023 Broker concurrency and lock behavior tested.
- [ ] G-024 Token acquisition and caching tested.
- [ ] G-025 Admission control and bounded retry validated.
- [ ] G-026 Startup/readiness/liveness behavior tested.
- [ ] G-027 Graceful shutdown and drain verified.
- [ ] G-028 Canary/rollback rehearsed.
- [ ] G-029 Expand-contract compatibility verified.
- [ ] G-030 Tenant isolation and actor mapping tested.
- [ ] G-031 Maker-checker and direct DML denial tested.
- [ ] G-032 Durable idempotency and ambiguous commit tested.
- [ ] G-033 Outbox/inbox and reconciliation tested.
- [ ] G-034 Zone capacity and recovery measured.
- [ ] G-035 Regional writer fencing verified.
- [ ] G-036 Independent reconciliation identity tested.
- [ ] G-037 Private network and TLS evidence fresh.
- [ ] G-038 Cross-environment data/control access denied.
- [ ] G-039 Deployment and grant identities separate.
- [ ] G-040 IaC ownership and state boundaries verified.
- [ ] G-041 Telemetry and audit redaction verified.
- [ ] G-042 Protected audit evidence independently checked.
- [ ] G-043 Benchmark workload parity documented.
- [ ] G-044 Peak, burst, cold and soak evidence captured.
- [ ] G-045 Actual cost and unit economics reviewed.
- [ ] G-046 Supplier, MAS and privacy applicability approved.
- [ ] G-047 Operational runbooks and escalation tested.
- [ ] G-048 Migration and exit path rehearsed.
- [ ] G-049 Sandbox cleanup and billing reconciled.
- [ ] G-050 Independent business, architecture, security and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-006

**Title:** Managed-service-first compute placement with measured workload capacity, bounded dependency concurrency and evidence-driven release.

**Status:** Proposed; documentation and selected references reviewed; runtime benchmark, deployment and independent approval pending.

**Context:** ADR-CLOUD-001–005 establish managed-service-first architecture, environment isolation, Bicep ownership, private routes and narrowly scoped identities. The banking capstone requires durable SQL authority and financial invariants across all compute hosts. Compute choice must account for operational cost, workload lifecycle, regional capacity and failure behavior rather than product preference.

**Decision:** Prefer ACA for stateless API/BFF and continuous workers, subject to controlled comparison with App Service, AKS and VMSS. Use ACA Jobs for bounded scheduled reconciliation/reporting, Functions for suitable event handlers/durable workflows, and AKS only for demonstrated orchestration or placement needs. Use VMs for justified guest-level compatibility. Keep independent reconciliation separate from posting authority. Select minimum warm replicas, resource requests/limits, maximum scale and downstream connection/concurrency budgets jointly. Deploy immutable signed artifacts using scoped identities and Bicep; Terraform only in separately owned lab. Use progressive rollout, compatible schema changes, bounded shutdown and independently verified financial recovery. Do not approve a candidate on hypothetical score or cost alone.

**Alternatives:** App Service first (simple HTTP hosting, plan coupling and event scaling differences); AKS first (rich orchestration, higher operational burden); VMSS first (guest control, patch and recovery burden); Functions everywhere (event-oriented execution and hosting limits). All remain viable conditional alternatives; comparative runtime evidence is pending.

**Consequences:** Reduced guest operations for chosen managed platforms, increased reliance on service-specific scale, revision, identity and network contracts. Need measured warm/cold capacity, regional quota, dependency budgets, controlled release and exit testing. May retain multiple platforms only where workload requirements justify complexity. Costs remain illustrative until billing evidence exists.

**Acceptance:** L01–L36 and applicable TS-001–054 and G-001–050 with actual evidence. Hard financial/security gates cannot be waived by higher weighted score. No dual writer. Phase 04 blocking debt remains open until verified. Business owner, platform, database, security, finance and independent risk reviewers must approve the result.

**Review triggers:** material traffic or latency changes, runtime/SKU retirement, new hosting capabilities, quota or regional capacity constraints, failed recovery, excessive cost variance, security incident, repeated throttling or dependency saturation, new regulatory obligations.

## 12 — Official references and further reading

V-REF identifies a limited claim checked against official search results during authoring. Pointer indicates a technical starting point requiring further version-specific verification. Pricing, regions, licensing, service limits and regulatory applicability must be independently confirmed. No full external-link audit was performed.

| ID | Official reference | Status |
|---|---|---|
| R01 | [ACA scaling](https://learn.microsoft.com/en-us/azure/container-apps/scale-app) | V-REF: scale rules, revision behavior |
| R02 | [ACA revisions](https://learn.microsoft.com/en-us/azure/container-apps/revisions) | V-REF: revision traffic and labels |
| R03 | [Functions hosting and scale](https://learn.microsoft.com/en-us/azure/azure-functions/functions-scale) | V-REF: plan-specific behavior |
| R04 | [Flex Consumption](https://learn.microsoft.com/en-us/azure/azure-functions/flex-consumption-plan) | V-REF: always-ready and concurrency |
| R05 | [VMSS orchestration modes](https://learn.microsoft.com/en-us/azure/virtual-machine-scale-sets/virtual-machine-scale-sets-orchestration-modes) | V-REF: Flexible vs Uniform |
| R06 | [Capacity reservations](https://learn.microsoft.com/en-us/azure/virtual-machines/capacity-reservation-overview) | V-REF: capacity reservation |
| R07 | [Spot VMSS](https://learn.microsoft.com/en-us/azure/virtual-machine-scale-sets/use-spot) | V-REF: eviction and SLA limitation |
| R08 | [AKS cluster autoscaler](https://learn.microsoft.com/en-us/azure/aks/cluster-autoscaler-overview) | V-REF: scaling layers |
| R09 | [Functions concurrency](https://learn.microsoft.com/en-us/azure/azure-functions/functions-concurrency) | V-REF: host concurrency |
| R10 | [App Service VNet integration](https://learn.microsoft.com/en-us/azure/app-service/overview-vnet-integration) | V-REF: integration |
| R11 | [ThreadPool starvation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation) | V-REF: diagnostics |
| R12 | [GC configuration](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/garbage-collector) | V-REF: container memory settings |
| R13 | [VM sizes](https://learn.microsoft.com/en-us/azure/virtual-machines/sizes/overview) | Pointer |
| R14 | [Burstable VM sizes](https://learn.microsoft.com/en-us/azure/virtual-machines/sizes/general-purpose/b-family) | Pointer |
| R15 | [Managed disks](https://learn.microsoft.com/en-us/azure/virtual-machines/managed-disks-overview) | Pointer |
| R16 | [Accelerated networking](https://learn.microsoft.com/en-us/azure/virtual-network/accelerated-networking-overview) | Pointer |
| R17 | [Availability options](https://learn.microsoft.com/en-us/azure/virtual-machines/availability) | Pointer |
| R18 | [Compute Gallery](https://learn.microsoft.com/en-us/azure/virtual-machines/azure-compute-gallery) | Pointer |
| R19 | [Cloud-init](https://learn.microsoft.com/en-us/azure/virtual-machines/linux/using-cloud-init) | Pointer |
| R20 | [App Service plans](https://learn.microsoft.com/en-us/azure/app-service/overview-hosting-plans) | Pointer |
| R21 | [App Service slots](https://learn.microsoft.com/en-us/azure/app-service/deploy-staging-slots) | Pointer |
| R22 | [App Service health check](https://learn.microsoft.com/en-us/azure/app-service/monitor-instances-health-check) | Pointer |
| R23 | [App Service private endpoint](https://learn.microsoft.com/en-us/azure/app-service/overview-private-endpoint) | Pointer |
| R24 | [ACA workload profiles](https://learn.microsoft.com/en-us/azure/container-apps/workload-profiles-overview) | Pointer |
| R25 | [ACA jobs](https://learn.microsoft.com/en-us/azure/container-apps/jobs) | Pointer |
| R26 | [ACA probes](https://learn.microsoft.com/en-us/azure/container-apps/health-probes) | Pointer |
| R27 | [ACA session affinity](https://learn.microsoft.com/en-us/azure/container-apps/sticky-sessions) | Pointer |
| R28 | [Durable Functions](https://learn.microsoft.com/en-us/azure/azure-functions/durable/durable-functions-overview) | Pointer |
| R29 | [AKS node pools](https://learn.microsoft.com/en-us/azure/aks/use-system-pools) | Pointer |
| R30 | [Kubernetes resource management](https://kubernetes.io/docs/concepts/configuration/manage-resources-containers/) | Pointer |
| R31 | [Kubernetes HPA](https://kubernetes.io/docs/tasks/run-application/horizontal-pod-autoscale/) | Pointer |
| R32 | [KEDA](https://keda.sh/docs/) | Pointer |
| R33 | [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0) | Pointer |
| R34 | [.NET 10 BackgroundService change](https://learn.microsoft.com/en-us/dotnet/core/compatibility/extensions/10.0/backgroundservice-executeasync-task) | Pointer |
| R35 | [ASP.NET Core hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0) | Pointer |
| R36 | [ASP.NET Core health checks](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/health-checks?view=aspnetcore-10.0) | Pointer |
| R37 | [Kestrel](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/kestrel?view=aspnetcore-10.0) | Pointer |
| R38 | [EF Core advanced performance](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics) | Pointer |
| R39 | [SqlClient pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling) | Pointer |
| R40 | [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication) | Pointer |
| R41 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/overview) | Pointer |
| R42 | [Service Bus processor](https://learn.microsoft.com/en-us/dotnet/api/azure.messaging.servicebus.servicebusprocessoroptions) | Pointer |
| R43 | [Service Bus locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement) | Pointer |
| R44 | [Azure Identity](https://learn.microsoft.com/en-us/dotnet/azure/sdk/authentication/credential-chains) | Pointer |
| R45 | [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters) | Pointer |
| R46 | [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace) | Pointer |
| R47 | [dotnet-dump](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-dump) | Pointer |
| R48 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R49 | [Azure Monitor OTel](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-enable) | Pointer |
| R50 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R51 | [BenchmarkDotNet](https://benchmarkdotnet.org/) | Pointer |
| R52 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R53 | [xUnit](https://xunit.net/) | Pointer |
| R54 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R55 | [ACA resource template](https://learn.microsoft.com/en-us/azure/templates/microsoft.app/containerapps) | Pointer |
| R56 | [Terraform AzureRM](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R57 | [GitHub Azure OIDC](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R58 | [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R59 | [Azure quotas](https://learn.microsoft.com/en-us/azure/azure-resource-manager/management/azure-subscription-service-limits) | Pointer |
| R60 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer |
| R61 | [Azure savings plans](https://learn.microsoft.com/en-us/azure/cost-management-billing/savings-plan/savings-plan-compute-overview) | Pointer |
| R62 | [Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |
| R63 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer |
| R64 | [PDPC obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |

### 12.1 Cross-guide handoff

Read [master roadmap](enterprise-engineering-master-roadmap.md), [Phase 04 integration](phase-04-security-engineering-integration-review.md), [Guide 01](cloud-architecture-fundamentals-decision-guide.md), [Guide 02](cloud-landing-zones-governance-decision-guide.md), [Guide 03](cloud-infrastructure-as-code-decision-guide.md), [Guide 04](cloud-networking-decision-guide.md), and [Guide 05](cloud-identity-iam-decision-guide.md). Relative links assume sibling files; repository layout not verified. Guide 06 establishes compute placement and benchmark contract; Guide 07 builds reproducible images, Guide 08 introduces Kubernetes, Guide 09 proves production orchestration, Guide 10 integrates managed data, Guide 11 proves recovery, Guide 12 observes runtime, Guide 13 validates costs, Guide 14 governs releases, Guide 15 integrates reproducible private cloud. Prior gates stay open.

### 12.2 Recommended next step — Guide 07: Container Engineering

**Proposed filename:** `cloud-container-engineering-decision-guide.md`. Roadmap evidence: build and scan a reproducible container. Carry forward the same banking API contract and ADR-CLOUD-001–006.

> Create a comprehensive cloud-container-engineering-decision-guide.md Markdown file as Guide 07 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section engineering knowledge base standard and enterprise-engineering-master-roadmap.md. Include OCI image/runtime specifications, namespaces, cgroups, Linux capabilities, seccomp, AppArmor, containerd, runc, Docker architecture, image layers, overlay filesystems, registries, Dockerfiles, multi-stage builds, BuildKit, build contexts, caching, reproducible builds, multi-architecture images, .NET 10 and C# 14 container publishing, ASP.NET Core, EF Core, chiseled/distroless images, non-root execution, read-only filesystems, PID 1, signals, graceful shutdown, health probes, CPU and memory limits, garbage collection, container networking, DNS, volumes, temporary storage, secrets, managed identity, Azure Container Registry, private connectivity, repository permissions, immutable digests, SBOM, SLSA provenance, signing and verification, vulnerability scanning, Trivy, Defender for Cloud, supply chain policy, Docker Compose for isolated local labs, Testcontainers, xUnit, ACA, AKS, Bicep, independently owned Terraform labs, GitHub Actions and Azure DevOps, OpenTelemetry, image pull and startup performance, build cache economics, image size calculations, security testing, runtime hardening, rollout and rollback, image lifecycle and retirement. Reuse the Phase 04 banking capstone and ADR-CLOUD-001–006. Include Mermaid diagrams, comparison matrices, decision trees, reusable implementation examples, integrated labs, enterprise banking scenarios, performance and cost calculations, anti-patterns, verification matrix, production readiness checklist, ADR-CLOUD-007, official technical references, and recommended next step for Guide 08 — Kubernetes Fundamentals. Demonstrate a reproducible build and scan using synthetic workloads, digest-bound evidence and negative security tests. Distinguish executed evidence from proposed examples. No knowledge assessment.

### 12.3 Validation limitations

Authored reference guide and selected official search-result checks only. Structural and arithmetic checks are recorded below. No cloud deployment, Bicep/Terraform validation, .NET compilation, actual benchmark, runtime fault injection, security testing, Mermaid rendering or independent approval was performed. Code fragments and module contracts require implementation and exact dependency/version verification. No live price quotation or legal determination was obtained. No previous handbook files were changed.

**Structural validation:** 12 ordered headings, paired fence delimiters, sequential 36 lab, 54 test, 50 gate and 64 reference identifiers verified using Python. Selected CPU, memory, availability and cost arithmetic checked. This does not validate code or diagrams. Tool discovery: az: not found, terraform: not found, dotnet: not found, mmdc: not found.
