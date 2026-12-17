# Guide 12 — Cloud Observability Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.12 of 15 | ADR-CLOUD-012**  
**Baseline:** 14 December 2026. **Status:** authored architecture and laboratory workbook; selected documentation checked; execution and independent approval pending.

## 01 — Core principles and mental models

### 1.1 Scope, prerequisites and evidence discipline

The [master roadmap](enterprise-engineering-master-roadmap.md) specifies correlating infrastructure and application latency. This guide applies that objective to the existing synthetic banking cell, not a new application. The [Phase 04 integration review](phase-04-security-engineering-integration-review.md) remains the security baseline. Its unresolved D02–D16 and prior acceptance gates remain open where applicable.

| ADR | Inherited constraint |
|---|---|
| [001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first; SQL MI compatibility assessment with SQL VM fallback |
| [002](cloud-landing-zones-governance-decision-guide.md) | Environment subscriptions, centrally governed guardrails |
| [003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary; Terraform separately owned |
| [004](cloud-networking-decision-guide.md) | Private connectivity and explicit denied paths |
| [005](cloud-identity-iam-decision-guide.md) | Separate deployment, grant, runtime, monitoring and assurance identities |
| [006](cloud-compute-architecture-decision-guide.md) | ACA preferred unless AKS requirements justify complexity; measured resource budgets |
| [007](cloud-container-engineering-decision-guide.md) | Locked dependencies, signed immutable digests, SBOM |
| [008](cloud-kubernetes-fundamentals-decision-guide.md) | Declarative workload lifecycle and isolated labs |
| [009](cloud-kubernetes-production-architecture-decision-guide.md) | Controlled rollout/drain and multi-zone capacity |
| [010](cloud-data-platforms-decision-guide.md) | SQL authority, Redis derived state, Bus obligations, protected evidence |
| [011](cloud-resilience-multi-region-decision-guide.md) | Active-passive financial authority; independent exclusion of former writer |

| Label | Meaning |
|---|---|
| V-DOC | Observed in actual earlier guide or roadmap text |
| V-REF | Limited claim checked against selected official documentation |
| P | Proposed design, target, illustrative model or unexecuted example |
| U | Unknown or unverified |
| E | Executed, artifact/environment-bound evidence; none for runtime here |
| A | Accountable independent approval; none here |

Everything below is P unless explicitly labeled otherwise. All lab data is synthetic, all destinations authorized, no real credentials or customer records. Never collect tokens, raw account numbers, authorization proofs, payment payloads or SQL parameter values. A trace is not a receipt. SQL transaction-local authorization, tenant isolation, distinct maker/checker, durable idempotency, outbox/inbox, independent reconciliation and writer fencing remain required even when all dashboards are green.

### 1.2 Monitoring versus observability

Monitoring asks whether a known condition occurred. Observability is the ability to infer internal behavior from external outputs, including previously unanticipated failure combinations. Neither is a product license. A mature system has explicit signal contracts, known blind spots, controlled perturbation and independent validation. Black-box monitoring exercises externally visible behavior (DNS/TLS/HTTP and synthetic end-to-end journeys); white-box monitoring examines queues, resource saturation, internal state and spans. Both are necessary: a successful health endpoint may bypass SQL; a healthy CPU gauge can coexist with deadlocked transactions.

| Signal | Question | Cost/limitation | Banking use |
|---|---|---|---|
| Metrics | How much, how often, distribution? | Aggregation loses individual history | Request rate, connection waits, queue age |
| Logs | What event happened and with which context? | Volume, PII, schema drift | Bounded reason code, deployment event |
| Traces | Where did a distributed operation spend time? | Sampling, missing spans, async discontinuities | HTTP -> SQL, relay -> settlement |
| Events | Which discrete transition occurred? | Duplicate/out-of-order delivery | Release, failover stage, credential rotation |
| Profiles | Which code consumes CPU/allocation? | Overhead and sensitive memory | ThreadPool starvation, GC allocation |
| Independent evidence | Did required durable effects occur? | Custody, reconciliation cost | Journal/outbox/settlement completeness |

RED = rate, errors, duration per service. USE = utilization, saturation, errors per resource. Four golden signals = latency, traffic, errors, saturation. Use RED for payment routes and settlement handler operations; USE for SQL, worker CPU and NIC; join them by bounded time windows and known deployment/resource identity. Averages conceal tails; a low CPU average hides one saturated scheduler or hot shard. Distinguish utilization (work done / capacity) from saturation (waiting work), e.g. pool used 100% with no wait vs pool used 100% and growing queue.

### 1.3 Metric contracts

Counters are cumulative monotonic quantities between resets (requests, completed obligations); gauges describe current observations (connections, oldest age); histograms count observations in buckets and retain sum/count; summaries calculate quantiles at the observation source with implementation-specific windows. Never sum or average quantiles across replicas. Aggregate compatible histogram buckets first. Classic Prometheus buckets are cumulative; `le` is inclusive upper bound and `+Inf` includes all observations. Exemplars associate selected measurements with trace references without creating a label per trace. Native histogram support, export temporality and aggregation compatibility need version-specific tests.

| Instrument | Unit | Allowed dimensions | Forbidden dimensions |
|---|---|---|---|
| bank.command.attempts | {attempt} | operation, outcome, region, env | account, transaction ID, request ID |
| bank.command.duration | s | route template, outcome, region | raw URL, token, SQL text |
| bank.sql.pool.wait | s | workload, database alias | connection string |
| bank.cache.requests | {request} | hit/miss/error, cache alias | cache key |
| bank.obligation.completed | {obligation} | kind, region | event ID |
| bank.obligation.oldest | s | kind, state | message body |
| bank.reconcile.mismatch | {record} | run class, reason enum | customer ID |
| bank.telemetry.last_verified | s since epoch | source class, region | random run ID |

Counter reset handling uses rate/increase per series before summing; do not subtract cumulative counters across restarts without checking start time. Gauge aggregation depends on semantics: max queue age, sum disjoint queue counts, never sum multiple replicas reporting the same global count. Histogram bucket boundaries must fit the SLO (e.g. 0.05, 0.1, 0.25, 0.5, 1, 2 seconds). Document unit conversion, temporality (delta vs cumulative), measurement location, timestamp, frequency, expected dimensions, schema version and owner. P50 means at least half observations at or below value under chosen quantile definition; p95/p99 describe tails, not guarantees. Missing metric is not zero; annotate resets and low sample counts.

### 1.4 Correlation and instrumentation

W3C Trace Context `traceparent` carries version, 128-bit trace ID, 64-bit parent span ID and flags; `tracestate` carries vendor context. Baggage propagates application properties, not authorization; never use it for tenant proof or PII. Accept inbound context only within validated protocol and bounded length. Cross-trust-boundary context can be restarted and linked. ActivitySource produces spans in .NET, Meter produces metrics, ILogger emits structured logs. Resource attributes identify service.name, service.version, deployment.environment.name and cloud region; record approved digest as bounded release metadata, not a unique metric label on every signal. Semantic conventions evolve: pin packages and test schema changes. Correlation IDs may identify a support interaction across traces; use opaque IDs, not payment references exposed externally. A message processed after long delay may start a new trace with a link to producer context; correlation does not prove causality or delivery.

Automatic instrumentation observes frameworks with little code; manual spans capture domain transitions and explicit dependencies. Avoid duplicate instrumentation of the same SQL call (EF and SqlClient may produce nested spans); distinguish parent/child time. Inclusive time includes children; exclusive time subtracts union of overlapping child intervals, not sum; parallel dependencies follow critical path. Never infer unobserved time to be CPU. Measure queuing and network separately.

### 1.5 Sampling, freshness and completeness

Head sampling decides early with parent-consistent propagation; cheap but cannot know downstream failure. Tail sampling buffers trace fragments and decides on outcome, latency or policy; requires routing all fragments to the same decision instance, sufficient memory and decision wait. Late spans may be dropped or treated differently. Adaptive/rate-limited sampling adjusts rate under load; rare routes can disappear. Keep independent unsampled SLI counters (subject to telemetry delivery gaps) and durable audit records. V-REF: Azure Monitor OTel supports fixed ratio and rate-limited sampling and attaches sampling metadata for count adjustment (R04–R06). Weighted counts only work when exporter and table actually supply correct weights; a selective tail sample is not an unbiased population. Percentiles from preferentially retained errors are biased. Sampling never justifies dropping financial evidence.

Accuracy = agreement with ground truth; completeness = observed expected / expected; freshness = age since measurement or last verification. At event time 12:00, arrival 12:03, query 12:05, ingestion lag 3 min and age 5 min differ. A missing heartbeat means unknown, not healthy. Maturity stages: instrument -> standardize -> correlate -> SLO -> experimentally validate -> optimize. Each stage requires actual artifact-bound tests.

## 02 — Architecture and internal mechanisms

### 2.1 Target telemetry planes and trust boundaries

```mermaid
flowchart TB
  subgraph Workloads[Environment-specific workloads]
    API[ACA payment API BFF]
    RELAY[Outbox relay]
    WORK[Settlement workers ACA or AKS]
    REC[Independent reconciliation job]
    SQL[(SQL authority)]
    REDIS[(Redis derived cache)]
    BUS[Service Bus]
  end
  API --> SQL
  API --> REDIS
  SQL --> RELAY --> BUS --> WORK --> SQL
  SQL --> REC
  API --> OTel[OTel instrumentation]
  RELAY --> OTel
  WORK --> OTel
  REC --> OTel
  OTel --> GW[Regional collector gateway or direct distro]
  GW --> AI[Workspace Application Insights]
  SQL --> DIAG[Resource diagnostics]
  REDIS --> DIAG
  BUS --> DIAG
  DIAG --> LAW[Log Analytics workspace]
  AI --> LAW
  AKS[AKS metrics scrape] --> PROM[Azure Monitor workspace Prometheus]
  PROM --> DASH[Grafana and workbooks]
  LAW --> DASH
  REC --> EVID[Independent signed evidence storage]
  SQL --> EVID
  EVID --> VERIFY[Independent assurance]
```

Separate operational telemetry from durable evidence by account, role, retention, purpose and integrity controls. Use environment-specific workspaces and identities; central security views through explicitly scoped read access, not unrestricted cross-environment exports. Primary region and recovery region have separate ingress paths; approved independent synthetic probe observes both. Network location is not authority: private endpoints and Entra roles together. No implicit DR region selection; check residency, SKU, service support and supplier contracts before provisioning. Exported trace data may traverse a different geography than application compute; inventory every sink, replicas, backup, support access and processing location.

### 2.2 Azure Monitor component architecture

| Component | Data path and operational responsibility |
|---|---|
| Azure Monitor Metrics | Resource-native numeric time series; namespaces, aggregation and dimensions; query separately from logs |
| Activity Log | Subscription control-plane changes; route retention per approved requirements; not data-plane record |
| Resource logs | Service-specific diagnostic categories; enable explicitly and test destination |
| Diagnostic settings | Routes supported logs/metrics to workspace, storage or Event Hub; categories/tables vary; no blanket retroactive collection |
| Azure Monitor Agent (AMA) | Guest/cluster collection where supported; DCR association controls streams |
| Data Collection Rule (DCR) | Stream, input, destination and supported transformations; version and test schema |
| Data Collection Endpoint (DCE) | Configuration and ingestion endpoint for applicable collection paths |
| Log Analytics | Workspace tables, access scopes, retention, plans, KQL and ingestion quotas |
| Application Insights | Workspace-based APM; requests, dependencies, exceptions, traces, maps and transaction search |
| Azure Monitor workspace | Prometheus metrics store distinct from Log Analytics workspace |
| Azure Managed Grafana | Query configured data sources under scoped identities; not evidence custody |
| Azure Resource Graph | ARM inventory and configuration metadata, not live data-plane verification |
| Service Health / Resource Health | Provider notices and resource health; correlate independently with user impact |
| Workbooks / dashboards | Parameterized investigations and summary views; restrict access to underlying data |
| Alerts / action groups | Metric thresholds, log queries, destinations and incident automation |
| Alert processing rules | Suppression/routing during approved maintenance; must not erase underlying signal |

V-REF: DCEs are not used by all diagnostic settings or Application Insights ingestion paths (R07); diagnostic settings can use a Microsoft internal channel outside AMPLS access-mode control (R08). AMPLS groups supported monitoring resources behind private endpoints with shared DNS implications. Design private ingestion and private query separately; scope modes, public flags, DNS, DCEs and supported regional endpoints must be validated for each client. Azure Managed Prometheus uses its own documented private-link arrangements; do not assume one AMPLS automatically secures all metrics and Grafana connectivity. For App Insights connection strings, endpoint routing is distinct from authentication. Entra-authenticated ingestion needs appropriate role on supported target; disable local authentication only after proving supported clients, synthetic probes and rollback.

```mermaid
flowchart LR
  AG[AMA or supported agent] --> DCE[DCE where required]
  DCE --> DCR[DCR stream mapping]
  DCR --> LAW[Log Analytics]
  APP[Application SDK] --> AI[App Insights ingestion]
  AI --> LAW
  RES[Azure resource] --> DS[Diagnostic setting]
  DS --> LAW
  PE[Private endpoint and DNS] --> DCE
  PE --> AI
  USER[Authorized analyst] --> PE --> LAW
```

Application Map derives dependency relationships from telemetry, not an authoritative CMDB. Transaction Search locates sampled traces; Live Metrics is a near-real-time operational view with separate connection/support constraints. Availability tests should be designed from authorized vantage points: public synthetic probes cannot reach arbitrary private endpoints; run private synthetic clients in designated network and export bounded results. Dynamic thresholds learn patterns but may lag incidents or seasonal changes; use fixed safety thresholds for invariants. Alert queries must handle missing data and window delays explicitly. Monitor alert delivery itself with synthetic notifications and independent acknowledgements.

### 2.3 OpenTelemetry execution pipeline

```mermaid
flowchart LR
  SDK[SDK providers and processors] --> AG[Optional node agent]
  SDK --> GW[Gateway OTLP receiver]
  AG --> GW
  GW --> LIM[Memory limiter]
  LIM --> RED[Allowlist and redaction]
  RED --> SAM[Tail sampler if selected]
  SAM --> BATCH[Batch processor]
  BATCH --> Q[Exporter sending queue]
  Q --> EXP[Exporter]
  EXP --> BACK[Approved backend]
  Q -. persistent WAL .-> DISK[Encrypted bounded volume]
  GW --> SELF[Independent collector health metrics]
```

SDK API defines signals, SDK provides processing and export, instrumentation libraries create measurements, resources identify process. OTLP gRPC typically uses 4317 and HTTP/protobuf 4318, not interchangeable paths; require TLS/mTLS and scoped authentication. Collector receivers accept signals; processors mutate/filter/batch; exporters deliver; connectors bridge pipelines (e.g. span metrics; if sampling occurs before connector, derived metrics reflect sampled input). Agent DaemonSet suits node-local metadata/log collection; gateway Deployment centralizes policy and export. ACA can use direct Azure Monitor distro or supported gateway route; do not assume Kubernetes DaemonSet access in ACA. Choose one export owner for each signal; sending both direct SDK and Collector can double billing and counts. For Azure Monitor direct distro, use Azure Monitor-supported exporters; generic OTLP receiver compatibility is not proof a backend accepts OTLP. Version-check supported components and authentication.

V-REF: persistent sending queues can survive Collector restart using `file_storage` (R09); they do not guarantee zero loss. Capacity, disk failure, retry expiration, exporter rejection, shutdown and duplication still matter. Store only already-redacted telemetry on encrypted storage; enforce retention and quota. Monitor accepted/refused/dropped/failed/sent signal counts, queue size/capacity, exporter latency, memory/RSS, CPU and disk. Queue size units may be requests, items or bytes depending on exporter configuration/version; do not compare mismatched units. Tail sampling gateway requires trace-ID affinity (e.g. load-balancing exporter upstream) and limits rolling changes; head-dropped spans cannot be recovered. Batch timeout trades efficiency for freshness; memory limiter can reject and rely on upstream retry, with possible loss if unsupported.

### 2.4 Banking trace and message propagation

```mermaid
sequenceDiagram
  participant C as Client
  participant A as Payment API
  participant R as Redis
  participant S as SQL
  participant O as Outbox relay
  participant B as Service Bus
  participant W as Settlement worker
  participant I as Independent verifier
  C->>A: W3C trace context
  A->>R: Authorized derived read span
  A->>S: Transaction span, durable effect and outbox
  S-->>A: Committed outcome
  A-->>C: Response or ambiguous disconnect
  O->>S: Read stable outbox event
  O->>B: Publish event and trace context
  B-->>W: Delivery, possibly repeated
  W->>S: Atomic inbox and business effect
  W->>B: Complete after commit
  I->>S: Independently compare expected and actual
```

Use Azure SDK diagnostics or explicit ActivitySource instrumentation for Service Bus producer/consumer, not both blindly. Keep stable event identity in durable message contracts independently of trace ID. Store sanitized producer context as optional outbox metadata if needed; worker may link delayed messages rather than use parent relationship, particularly for batches. EF Core and SqlClient instrument query calls; use stored-procedure operation names and avoid command parameters. StackExchange.Redis instrument logical cache operations and physical connection events separately; Azure.Storage.Blobs uses SDK diagnostics or manual spans for evidence upload (no SAS URL). Trace context propagation is not authorization; every handler validates actual entitlement and event contract. Independently reconcile missing acknowledged transactions, duplicate effects and unresolved external outcomes. Never infer exactly-once from one span.

### 2.5 Prometheus metrics architecture

```mermaid
flowchart LR
  P[Application metrics endpoint] --> SCR[Scrape collector]
  N[Node and container exporters] --> SCR
  K[kube-state-metrics] --> SCR
  SD[Service discovery and relabeling] --> SCR
  SCR --> STORE[Managed Prometheus time series]
  STORE --> RULE[Recording and alert rules]
  STORE --> GRAF[Grafana]
  RULE --> ONCALL[Incident routing]
```

Prometheus pull collects samples periodically; scrape interval determines resolution and volume, not event count. Service discovery discovers targets, relabeling selects or rewrites labels; restrict endpoints and scrape identity. `up` measures scrape success not financial readiness. Managed Prometheus default targets, label profiles, supported custom scrape CRDs and private connectivity vary; verify selected AKS add-on rather than installing duplicate Prometheus stacks. kube-state-metrics exposes API object state; node exporter/cAdvisor-like metrics observe runtime resource consumption; metrics-server serves autoscaling resource metrics, not necessarily historical Prometheus. KEDA and cluster autoscaler have distinct state sources. Azure Monitor managed Prometheus stores metrics in Azure Monitor workspace and Grafana queries it using scoped access. Use recording rules for frequently queried expensive aggregations; alert rules evaluate time series, missing-data behavior needs explicit `absent` or heartbeat.

### 2.6 Regional monitoring and independent evidence

```mermaid
flowchart TB
  subgraph P[Primary region]
    PW[Workload and dependencies] --> PG[Regional collector]
  end
  subgraph D[Recovery region]
    DW[Standby workload and dependencies] --> DG[Regional collector]
  end
  PG --> PS[Approved operational store]
  DG --> DS[Approved recovery store]
  X[Independent probes and incident clock] --> PW
  X --> DW
  X --> E[Independent protected evidence]
  R[Independent reconciliation] --> E
  PS --> V[Recovery dashboard]
  DS --> V
  E --> V
```

Neither region may depend entirely on the other's telemetry gateway, DNS, identity or collector disk. Independent probe records failure from outside the workload fault domain. Prevalidate DR export path, alert routing and protected evidence retrieval. Define `unknown` on stale or missing telemetry, not automatic failover. Health signals may trigger investigation, but never alone promote a financial writer. Writer epoch observation is corroborative only; independent former-writer exclusion plus authoritative guard required. Signed evidence manifests include source high-watermark, expected counts, digest, run identity, timestamps, verifier and custody receipts. Separate monitoring reader from audit destruction authority. No replay from sampled logs alone.

### 2.7 Workload and dependency signal matrix

| Layer | Inspect | Correlate / distinguish |
|---|---|---|
| APIM / WAF | gateway latency, backend latency, status, policy rejects | gateway vs app time; policy denial vs failure |
| ACA | replica/revision CPU, memory, restarts, request latency, scale events, Jobs status | revision digest, startup, downstream waits; inspect platform log schema |
| AKS | Pending, CPU throttling, node pressure, OOM, HPA desired/actual, KEDA trigger, scheduler and autoscaler logs | requests vs usage, pod placement, zone and rollout surge |
| Functions | execution counts/duration, failed triggers, cold starts, dependency spans | hosting plan, concurrency and duplicate retries |
| .NET/Kestrel | active requests, connection queue, ThreadPool queue/thread count, GC pause/heap/allocation | blocking sync-over-async, CPU quota, native memory |
| SQL MI | SQL command time, pool acquisition/hold, Query Store, wait deltas, log rate, file I/O, replication lag | blocking vs CPU vs storage vs log governance; query hash and plan ID |
| Redis | hit/miss/error, connection events, server latency, memory, evictions, per-shard skew | client queue, network, token renewal vs server saturation |
| Service Bus | active/dead-letter/scheduled counts, incoming/outgoing, throttles, lock loss, oldest obligation age | delivery vs unique business completion; outbox lag |
| Storage | requests, success, end-to-end/server latency, throughput, throttles | network/client retry vs server; evidence write receipt |
| Network | VNet flow logs, firewall, effective routes, DNS, TLS tests | L3 reachability vs L7 authorization; flow logs don't contain app latency |
| Entra / Key Vault | sign-in failures, token acquisition latency, vault requests, key version | expired tokens vs wrong audience/role vs path failure |
| Registry | digest pulls, errors, scan freshness | node identity vs workload identity; cold-start bottleneck |
| Security | Activity Log, SQL Audit, Sentinel, Defender signals | incident and independent evidence; detections not proof of completeness |

Use Resource Graph for inventory to identify missing diagnostic settings or inconsistent tags, then ARM/provider queries for actual settings. The resource inventory is eventually updated and RBAC filtered. Track source-specific resource IDs with stable aliases in the bounded metric contract; keep exact IDs in access-controlled logs if needed.

## 03 — Capability comparison matrices

| Decision | Option A | Option B | Selected direction (P) |
|---|---|---|---|
| APM | Azure Monitor distro direct | Generic OTel + gateway | Direct for simple ACA; gateway for verified AKS/multi-backend policy need |
| Logs | Resource diagnostics / AMA | Application ILogger via OTel | Both, distinct source contracts |
| Metrics | Azure Monitor native | Managed Prometheus | Native PaaS metrics + workload Prometheus |
| Visualization | Workbooks (KQL) | Grafana (PromQL and Azure data sources) | Workbooks for incident joins; Grafana for metrics |
| Sampling | Head | Tail | Head for simple baseline; tail only with measured affinity and memory |
| Audit | Operational logs | Protected independent records | Separate custody, no sampling |
| Deployment | Regional gateway | Central shared gateway | Regional to limit common-mode failures |
| Alert | Static threshold | Dynamic anomaly | Static invariants; dynamic supporting context |
| Workspace | One shared | Environment-isolated | Isolated by risk and residency; approved cross-workspace query |
| Retention | Long hot retention | Tiered / archive | Class-specific retention and retrieval proof |

Illustrative weighted decision (scores 1–5): operational simplicity 25%, private/security 25%, portability 20%, signal fidelity 20%, cost 10%. Direct distro scores 5,4,3,4,4 => 4.05; gateway scores 3,4,5,4,3 => 3.85. Mandatory gates (redaction, supported identity, private path, completeness) precede weighted score. This is not a benchmark or actual price comparison. Select gateway if explicit routing/processing need changes weights; do not deploy both to inflate telemetry.

| Role | Permission boundary | Explicit denial |
|---|---|---|
| Runtime telemetry sender | Ingest into assigned destination | Query unrelated workspace, alter retention |
| Collector identity | Export approved signals | Read financial ledger, grant access |
| Operations reader | Query own environment and approved dashboards | Delete evidence, read nonauthorized prod |
| Security analyst | Scoped security logs, Sentinel investigation | Modify financial records |
| Independent verifier | Read authoritative reconciliation and evidence | Post payments, erase audit |
| IaC deployer | Approved resource configuration | Unapproved role assignment or evidence deletion |
| Custodian | Controlled evidence storage policy | Application runtime authority |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[New monitoring requirement] --> B{Durable proof required?}
  B -->|Yes| C[Independent evidence path and receipt]
  B -->|No| D{Numeric distribution or count?}
  D -->|Yes| E[Metric with bounded labels]
  D -->|No| F{Cross service timing?}
  F -->|Yes| G[Trace with approved sampling]
  F -->|No| H[Structured log or profile]
  E --> I[Validate schema and privacy]
  G --> I
  H --> I
  C --> I
  I --> J[Prove delivery, freshness, access and cost]
```

```mermaid
flowchart TD
  A[Latency or failure alert] --> B{Signal fresh and independent probe confirms?}
  B -->|No| C[Investigate monitoring outage or unknown]
  B -->|Yes| D{Traffic or release changed?}
  D --> E[Compare baseline and control region]
  E --> F{CPU or memory saturation?}
  F -->|Yes| G[Profile and verify quotas]
  F -->|No| H{SQL pool or dependency waits?}
  H -->|Yes| I[Inspect SQL waits plans and dependency traces]
  H -->|No| J[Check DNS TLS broker and network]
  G --> K[Bounded mitigation and independent reconciliation]
  I --> K
  J --> K
```

Before choosing any telemetry feature ask: decision owner, action on alert, data contract, sampling effect, cardinality, freshness tolerance, access, ingestion path, expected spend, failure fallback, validation. Reject unbounded dimensions and unsanitized payloads. If a health signal is stale, treat status unknown; do not trigger writer promotion. If evidence of missing/duplicate effects is credible, stop financial admission, preserve records and invoke Guide 11. If dependency latency rises but saturation does not, examine change history, plan changes, DNS, retries and queueing rather than scaling blindly.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository and execution prerequisites

```text
banking-platform/
  src/Payments.Api/          # existing application and instrumentation
  src/Outbox.Relay/
  src/Settlement.Worker/
  src/Reconciliation.Job/
  tests/Observability.Tests/
  infra/bicep/observability/{workspace,appinsights,diagnostics,alerts,ampls}.bicep
  infra/terraform-observability-lab/  # separate subscription/RG/state
  ops/otel/{agent,gateway}.yaml
  ops/kql/  ops/promql/  ops/workbooks/  ops/grafana/
  ops/runbooks/  ops/slo/  ops/evidence/
  .github/workflows/  pipelines/
```

Examples below are selected excerpts, not an end-to-end deployable repo. Pin supported SDK/package versions in Directory.Packages.props and lock files; target net10.0 with C# 14; `dotnet restore --locked-mode`. Pin Collector image and exporter components, K8s API versions and Bicep API versions after supported feature discovery. Use synthetic IDs and separate lab resources, explicit budget/expiry, cleanup owner, no real financial rail calls. Use approved private CI agent and federated credentials. Never export raw logs as public artifacts. Before test, record git commit, artifact digest, resource IDs, UTC clock offset, schema versions, sampling config and independent probe settings.

### 5.2 .NET OpenTelemetry direct Azure Monitor path

V-REF: Microsoft documents enabling Azure Monitor OTel distribution (R03) and adding custom instrumentation (R02). Exact packages and supported automatic libraries require version validation. Use one of direct distro or gateway examples, not both exporters for same signal.

```csharp
// Program.cs excerpt; NuGet Azure.Monitor.OpenTelemetry.AspNetCore,
// OpenTelemetry.Extensions.Hosting, Azure.Identity; pin compatible versions.
using System.Diagnostics;
using System.Diagnostics.Metrics;
using Azure.Identity;
using Azure.Monitor.OpenTelemetry.AspNetCore;
using OpenTelemetry.Resources;
using OpenTelemetry.Trace;
using OpenTelemetry.Metrics;

var builder = WebApplication.CreateBuilder(args);
var region = builder.Configuration["Bank:Region"] ?? "lab";
var environment = builder.Environment.EnvironmentName;
var version = builder.Configuration["Bank:Release"] ?? "local";
// Validate region/environment against allowlists before telemetry startup.
var credential = new ManagedIdentityCredential(
    ManagedIdentityId.FromUserAssignedClientId(
        builder.Configuration["Bank:TelemetryIdentityClientId"]
        ?? throw new InvalidOperationException("Missing telemetry identity")));
builder.Services.AddOpenTelemetry()
    .ConfigureResource(r => r.AddService("payments-api", serviceVersion: version)
        .AddAttributes(new Dictionary<string, object> {
            ["deployment.environment.name"] = environment,
            ["cloud.region"] = region }))
    .WithTracing(t => t.AddSource(BankTelemetry.SourceName))
    .WithMetrics(m => m.AddMeter(BankTelemetry.SourceName))
    .UseAzureMonitor(o => {
        o.ConnectionString = builder.Configuration["APPLICATIONINSIGHTS_CONNECTION_STRING"];
        o.Credential = credential;
        o.SamplingRatio = 1.0f; // lab only; deliberate production policy required
    });
var app = builder.Build();
app.MapGet("/health/live", () => Results.Ok());
app.MapGet("/lab/measure", async (CancellationToken ct) => {
    // Synthetic teaching endpoint; never enable in production.
    using var span = BankTelemetry.Source.StartActivity("lab.measure");
    var started = Stopwatch.GetTimestamp();
    try {
        await Task.Delay(15, ct);
        BankTelemetry.Attempts.Add(1, new KeyValuePair<string, object?>("outcome", "ok"));
        return Results.Ok(new { result = "synthetic" });
    } finally {
        BankTelemetry.Duration.Record(Stopwatch.GetElapsedTime(started).TotalSeconds);
    }
});
app.Run();
static class BankTelemetry {
    public const string SourceName = "Bank.Payments";
    public static readonly ActivitySource Source = new(SourceName);
    public static readonly Meter Meter = new(SourceName);
    public static readonly Counter<long> Attempts = Meter.CreateCounter<long>("bank.command.attempts");
    public static readonly Histogram<double> Duration = Meter.CreateHistogram<double>("bank.command.duration", "s");
}
```

Use `WorkloadIdentityCredential` for AKS federated runtime and explicit local developer credential in isolated lab, not the ACA managed-identity implementation verbatim. Role assignments and local-auth settings depend on ingestion support; validate with actual Entra identity. In production remove teaching endpoint, instrument actual payment route with bounded outcomes including exceptions, cancellations and rejected operations, and record attempts at admission, not only success. Do not treat example counter as SLI. Configure histogram boundaries using explicit view; inspect exported metric names/unit mapping. No raw exception messages if they might contain secrets; use sanitized error classifications. SDK default instrumentation may capture URL paths, query strings, headers or database text depending on configuration; configure and test source-level allowlist plus downstream sanitization. Logs and traces have independent processors. Use `ILogger` structured template with event ID and bounded outcome, never serialize arbitrary request or exception objects.

### 5.3 Dependency instrumentation with stable business identifiers

```csharp
// Pseudocode-style C# excerpt using existing scoped services.
// No customer data or connection strings in attributes.
using var span = BankTelemetry.Source.StartActivity("sql.post-payment", ActivityKind.Internal);
var t0 = Stopwatch.GetTimestamp();
await using var connection = new Microsoft.Data.SqlClient.SqlConnection(approvedConnectionString);
await connection.OpenAsync(ct);
var acquired = Stopwatch.GetTimestamp();
PoolWait.Record(Stopwatch.GetElapsedTime(t0, acquired).TotalSeconds);
try {
    await using var command = new Microsoft.Data.SqlClient.SqlCommand("bank.PostApproved", connection) {
        CommandType = System.Data.CommandType.StoredProcedure,
        CommandTimeout = 5
    };
    // Add typed parameters from already validated command contract. Procedure enforces current
    // entitlement, maker/checker, idempotency and exclusive writer guard within SQL transaction.
    await ExecuteExistingCommandAsync(command, ct);
} finally {
    // In actual implementation measure through successful dispose/return to pool.
    PoolHold.Record(Stopwatch.GetElapsedTime(acquired).TotalSeconds);
}
```

Connection open includes physical connection creation, DNS/TLS/auth and pool wait; separate cold creation from pool exhaustion using SqlClient runtime counters/events, not label all OpenAsync time as pool wait. `PoolWait`/`PoolHold` are illustrative custom instruments. EF Core AddDbContextPool pools context instances, not SQL connections; track pool keys and process counts. Use EnableRetryOnFailure only with idempotent transaction boundary and ambiguous-commit recovery (Guide 10); never retry arbitrary non-idempotent writes. Query Store does not assign trace IDs; correlate database alias, normalized query hash, plan, interval and measured command time under controlled conditions. For Redis, reuse singleton ConnectionMultiplexer, Entra token renewal and separate cache command duration from reconnect. For Bus, reuse ServiceBusClient, set processor concurrency and auto-completion deliberately; complete only after durable inbox/effect. For Blob, reuse BlobServiceClient with `TokenCredential`; use create-only evidence write semantics and independently signed manifest. Azure.Identity credential instances reused, token acquisition instrumented without token contents.

```csharp
// Explicit context link for delayed processing; sanitized outbox context is optional.
ActivityContext.TryParse(savedTraceParent, savedTraceState, true, out var producerContext);
var links = producerContext == default ? Array.Empty<ActivityLink>() :
    new[] { new ActivityLink(producerContext) };
using var processing = BankTelemetry.Source.StartActivity("settlement.process",
    ActivityKind.Consumer, parentContext: default(ActivityContext), links: links);
// Existing handler must commit durable inbox + effect before completion.
// Trace linkage is not event identity, not authentication, not proof of commit.
await existingIdempotentHandler.HandleAsync(message, cancellationToken);
await receiver.CompleteMessageAsync(message, cancellationToken);
```

This illustrates manual linkage when SDK instrumentation does not already provide it; parent selection must account for ambient activity. Use SDK-supported propagation as default and verify exact producer/consumer spans. Do not put untrusted trace headers into SQL commands. For failed completion after commit, redelivery reuses stable event ID and durable inbox. External settlement ambiguity needs provider receipt reconciliation, not trace retry.

### 5.4 Generic OTLP local path and Collector configuration

For local lab install pinned OpenTelemetry.Extensions.Hosting, OpenTelemetry.Instrumentation.AspNetCore/Http/SqlClient and OTLP exporter packages (verify stable compatibility). Set explicit `OTEL_EXPORTER_OTLP_ENDPOINT`, protocol and TLS trust. Instrument sources/meters once. Use `WithTracing(t => t.AddAspNetCoreInstrumentation().AddHttpClientInstrumentation().AddSource("Bank.Payments").AddOtlpExporter())` and corresponding metrics pipeline with ASP.NET/runtime instrumentation where available. Configure OTel logging provider and OTLP log exporter separately. For local transport only, bind collector to an isolated Docker network; no host exposure. For cloud use authenticated TLS endpoint, network policies, per-environment identity and supported backend exporter. Below config uses contrib distribution components and an illustrative approved OTLP destination, not an assertion Azure Monitor ingestion accepts arbitrary OTLP.

```yaml
extensions:
  file_storage:
    directory: /var/lib/otel/queue
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 0.0.0.0:4317
      http:
        endpoint: 0.0.0.0:4318
processors:
  memory_limiter:
    check_interval: 1s
    limit_mib: 512
    spike_limit_mib: 128
  attributes/redact:
    actions:
      - key: db.statement
        action: delete
      - key: db.query.text
        action: delete
      - key: url.full
        action: delete
      - key: http.request.header.authorization
        action: delete
      - key: http.request.header.cookie
        action: delete
  batch:
    timeout: 2s
    send_batch_size: 512
exporters:
  otlp/approved:
    endpoint: ${env:APPROVED_OTLP_ENDPOINT}
    tls:
      ca_file: /etc/otel/trust/ca.pem
      cert_file: /etc/otel/trust/client.pem
      key_file: /etc/otel/trust/client-key.pem
    sending_queue:
      enabled: true
      queue_size: 2000
      storage: file_storage
    retry_on_failure:
      enabled: true
      max_elapsed_time: 300s
service:
  extensions: [file_storage]
  pipelines:
    traces:
      receivers: [otlp]
      processors: [memory_limiter, attributes/redact, batch]
      exporters: [otlp/approved]
    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [otlp/approved]
    logs:
      receivers: [otlp]
      processors: [memory_limiter, attributes/redact, batch]
      exporters: [otlp/approved]
```

**Security boundary:** this deletion list is only defense in depth, not complete redaction. It does not sanitize log body, resource attributes, span events, metric labels, exception stack, arbitrary baggage or alternate attribute names. Source allowlist and downstream test of every signal required before connecting real data. Receiver shown without TLS for isolated lab only; production receiver must configure TLS client authentication or equivalent trusted sidecar plus network restrictions. File queue encrypted volume and capacity limit required. Verify queue persistence and actual unit semantics with pinned distribution. For local lab replace exporter with `debug` only on sanitized synthetic data, remove queue/extension as appropriate. Never print production payload to console. Validate config using exact binary supported `validate` command. Set container memory limit above limiter with measured headroom; monitor self-telemetry independently.

Tail sampling extension example (traces only, after redaction, before batch; all spans for a trace must reach same sampler):

```yaml
tail_sampling:
  decision_wait: 15s
  num_traces: 30000
  expected_new_traces_per_sec: 1000
  policies:
    - name: errors
      type: status_code
      status_code:
        status_codes: [ERROR]
    - name: slow
      type: latency
      latency:
        threshold_ms: 1000
    - name: baseline
      type: probabilistic
      probabilistic:
        sampling_percentage: 10
```

This is a processor fragment, not full configuration. Status ERROR is not equivalent to business failure; ensure domain errors instrumented. Late settlement traces may require links rather than 15s buffer. The OR policy can retain more than 10%; measure actual rate, memory and evictions. If only 30k traces fit, at 2k/s and 15s decision wait capacity is already consumed. Keep audit separate.

### 5.5 Azure Monitor Bicep modules (P)

Workspace and App Insights skeleton: create in authorized lab resource group, pin supported API versions after discovery. Private flags deliberately parameterized for staged configuration; do not accept public production ingestion/query as default. Deploy AMPLS and DNS first or staged isolated test with explicit exception; verify ingestion/query before cutover.

```bicep
param location string = resourceGroup().location
param workspaceName string
param appName string
param privateOnly bool = true
param tags object
resource law 'Microsoft.OperationalInsights/workspaces@2023-09-01' = {
  name: workspaceName
  location: location
  tags: tags
  properties: {
    sku: { name: 'PerGB2018' }
    retentionInDays: 30
    publicNetworkAccessForIngestion: privateOnly ? 'Disabled' : 'Enabled'
    publicNetworkAccessForQuery: privateOnly ? 'Disabled' : 'Enabled'
  }
}
resource ai 'Microsoft.Insights/components@2020-02-02' = {
  name: appName
  location: location
  kind: 'web'
  tags: tags
  properties: {
    Application_Type: 'web'
    WorkspaceResourceId: law.id
    publicNetworkAccessForIngestion: privateOnly ? 'Disabled' : 'Enabled'
    publicNetworkAccessForQuery: privateOnly ? 'Disabled' : 'Enabled'
    DisableLocalAuth: true
  }
}
output workspaceId string = law.id
output appInsightsId string = ai.id
```

No credentials in outputs. Separate role-grant module owned by grant principal; assign appropriate monitoring ingestion role (verify Monitoring Metrics Publisher target and support) and scoped query role. Diagnostic setting module example for an existing Service Bus namespace; discover categories before selecting.

```bicep
param namespaceName string
param workspaceId string
param diagnosticCategories array
resource bus 'Microsoft.ServiceBus/namespaces@2024-01-01' existing = {
  name: namespaceName
}
resource diag 'Microsoft.Insights/diagnosticSettings@2021-05-01-preview' = {
  name: 'bank-observability'
  scope: bus
  properties: {
    workspaceId: workspaceId
    logAnalyticsDestinationType: 'Dedicated'
    logs: [for category in diagnosticCategories: {
      category: category
      enabled: true
    }]
  }
}
```

Discover supported logs with `az monitor diagnostic-settings categories list --resource "$RESOURCE_ID"`; not every resource supports Dedicated mode. AMPLS module contract: scopedResources entries for workspace, AI and relevant DCE, access modes, private endpoint group ID and DNS zone group from official service guidance, environment-specific resolver, verified ingestion/query clients. DCR module contract: dataSources/streams, supported transform, dataFlows, destinations, DCE association where required. Do not set a broad transform on all records without testing supported tables and resulting schema. Azure Monitor workspace and managed Grafana modules require private connectivity and scoped reader roles independently. Alert module contract: source resource, supported metric aggregation, evaluation frequency, threshold, missing-data policy, action group, suppression owner, runbook URI. Production alert routing must not automatically authorize financial failover.

### 5.6 Independently owned Terraform laboratory

```hcl
terraform {
  required_version = ">= 1.6, < 2.0"
  required_providers {
    azurerm = {
      source = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
  backend "azurerm" {} # separately provisioned and protected state backend
}
provider "azurerm" {
  features {}
  subscription_id = var.subscription_id
}
variable "subscription_id" { type = string }
variable "location" { type = string }
variable "name" { type = string }
resource "azurerm_resource_group" "lab" {
  name = "rg-${var.name}-tfobs-lab"
  location = var.location
}
resource "azurerm_log_analytics_workspace" "lab" {
  name = "law-${var.name}-tfobs-lab"
  location = azurerm_resource_group.lab.location
  resource_group_name = azurerm_resource_group.lab.name
  sku = "PerGB2018"
  retention_in_days = 30
  internet_ingestion_enabled = false
  internet_query_enabled = false
}
```

This creates a workspace intentionally not publicly reachable; add independently owned private connectivity before using it. Pin exact tested provider via lock file, configure federated backend authentication, protected state account and environment-specific identity. Never import Bicep-owned resources. `terraform init -backend-config=...`, `terraform validate`, `terraform plan -out=reviewed.tfplan`, review and apply exact saved plan, inventory, test authorized private query, reviewed destroy plan. Protect plan/state contents; no raw secrets or sensitive evidence in outputs. Do not destroy evidence under legal hold.

### 5.7 CI/CD and versioned evidence

GitHub Actions environment-specific OIDC identity and Azure DevOps workload-identity federated service connection are alternatives. Pin actions by reviewed commit and tool versions. Workflow: build locked image -> static redaction tests -> validate Bicep or Terraform plan -> independent approval -> private agent deployment -> controlled synthetic requests -> query output redaction -> evidence digest and independent signature -> release. CI read-only verifier must not have write/grant authority. Private agent must resolve AMPLS and AKS API endpoints; federated login alone does not establish reachability. Store query definitions, exact windows, raw sanitized aggregate exports, data-source IDs and sampling settings. Reject evidence when query is stale, schema differs or access denied. Roll back schema via compatible readers; telemetry configuration rollback never rolls back business state.

### 5.8 KQL fundamentals and workbook queries

Use workspace schema `AppRequests`, `AppDependencies`, `AppTraces` (V-REF R10–R12); application-scoped query names differ (`requests`, `dependencies`, `traces`). Check table/schema and ingestion plan before running. All queries below are unexecuted, using bounded windows. For custom tables create DCR and typed columns first; no such tables are assumed to exist. Use `getschema`, `take 5` on authorized sanitized data to validate field names. KQL `where` early, `project` needed columns, `extend` derived fields, `summarize` grouped aggregate, `bin` aligned UTC time. `datetime_part`, `datetime_diff`, `startofday` provide calendar/difference operations; `bin` buckets durations/time. Use `union` for compatible schemas, `join` with unique grain to avoid multiplication, `parse` fixed format, `extract` regex, `mv-expand` arrays with bounded size. Use `make-series` and decomposition for anomaly signals, not authoritative incident judgment. Avoid broad `search *`, unbounded joins, repeated expensive parsing, excessive cross-workspace unions. Use narrow table/column projections and query statistics; billing differs by table plan and scanned data.

```kusto
// Q01: weighted count estimates and observed sampled latency distribution.
AppRequests
| where TimeGenerated > ago(1h)
| where AppRoleName == 'payments-api'
| extend Weight = coalesce(ItemCount, 1)
| summarize EstimatedRequests=sum(Weight),
            EstimatedFailures=sumif(Weight, Success == false),
            RetainedRows=count(), ObservedP95=percentile(DurationMs,95),
            ObservedP99=percentile(DurationMs,99)
  by bin(TimeGenerated, 5m), Name
| extend EstimatedErrorRate=iff(EstimatedRequests>0,
    todouble(EstimatedFailures)/EstimatedRequests, real(null))
| order by TimeGenerated asc
```

Weighting is conditional on correct exporter ItemCount; p95 here is retained-row distribution, not corrected population. Use unsampled metric histogram for SLO. Separate expected client rejection from server failure according to SLI definition. Avoid Name if unbounded raw paths; verify normalized route first.

```kusto
// Q02: exact trace inspection; replace with authorized synthetic trace ID.
let traceId = '00000000000000000000000000000001';
union (AppRequests | project TimeGenerated, OperationId, Id, ParentId, Name, DurationMs, AppRoleName, Kind='request'),
      (AppDependencies | project TimeGenerated, OperationId, Id, ParentId, Name, DurationMs, AppRoleName, Kind='dependency')
| where TimeGenerated > ago(30m) and OperationId == traceId
| order by TimeGenerated asc
```

For performance move time/id predicates into both branches. ParentId identifies immediate parent; OperationId shared trace. Don't sum all DurationMs to compute end-to-end latency; parallel children overlap and async work may have separate linked traces.

```kusto
// Q03: request/dependency association at immediate parent grain.
let t0=ago(30m);
let req=AppRequests | where TimeGenerated>=t0 and AppRoleName=='payments-api'
    | summarize arg_max(TimeGenerated, DurationMs, Success) by OperationId, Id
    | project OperationId, ParentId=Id, RequestMs=DurationMs;
let dep=AppDependencies | where TimeGenerated>=t0
    | summarize arg_max(TimeGenerated, DurationMs, DependencyType) by OperationId, ParentId, Id
    | summarize DependencyCalls=count(), MaxDependencyMs=max(DurationMs) by OperationId, ParentId, DependencyType;
req | join kind=leftouter dep on OperationId, ParentId
| project OperationId, ParentId, RequestMs, DependencyType, DependencyCalls, MaxDependencyMs
```

This returns one row per request/dependency type, not one per request: do not count requests from joined rows. Nested dependencies need span-tree reconstruction, not merely direct join. `arg_max` handles duplicated telemetry conditionally; IDs can still conflict across untrusted sources; filter correct app/resource scope.

```kusto
// Q04: infrastructure/application latency aligned to a time bin.
// BankResourceSample_CL is a proposed normalized custom table with one row per
// resource/metric/sample, fields Region_s, Metric_s, Value_d, ResourceAlias_s.
let from=ago(2h);
let req=AppRequests | where TimeGenerated>=from and AppRoleName=='payments-api'
    | extend Region=tostring(Properties['cloud.region'])
    | summarize P95Ms=percentile(DurationMs,95), Samples=count()
      by T=bin(TimeGenerated,5m),Region;
let sql=BankResourceSample_CL | where TimeGenerated>=from
    | where Metric_s=='sql.cpu.percent' and ResourceAlias_s=='payments-sql'
    | summarize SqlCpu=max(Value_d) by T=bin(TimeGenerated,5m),Region=Region_s;
req | join kind=leftouter sql on T,Region
| project T, Region, P95Ms, Samples, SqlCpu
| order by T asc
```

Do not replace missing SqlCpu with zero. Validate region attribute mapping in actual exporter. Binned association is correlation, not proof of causality. Control request mix, deployment version, offered load and region. Run authorized isolated perturbation to test hypothesis. Never join independent clocks without skew bounds; align event timestamp rather than ingestion timestamp. For native resource metric via AzureMetrics use actual `_ResourceId`, MetricName, aggregation and time grain; resource metrics are not automatically all exported to logs.

```kusto
// Q05: SQL/cache/broker normalized source data; compare same regional window.
BankResourceSample_CL
| where TimeGenerated > ago(2h)
| where Metric_s in ('sql.pool.wait.p95.ms','sql.log.mibps','redis.hit.ratio',
                     'bus.oldest.age.seconds','bus.active','outbox.oldest.age.seconds')
| summarize arg_max(TimeGenerated, Value_d) by Region_s, ResourceAlias_s, Metric_s
| project Region_s, ResourceAlias_s, Metric_s, TimeGenerated, Value_d,
          AgeSeconds=datetime_diff('second',now(),TimeGenerated)
```

If `arg_max` is used as standalone aggregation, project returned columns by actual names; test syntax against workspace. Max/latest gauges should not be summed across duplicate reporters. For message age obtain oldest unresolved durable obligation timestamp (not only broker metrics); broker active count excludes some states and does not prove delivery completeness.

```kusto
// Q06: bounded error classification; sanitized structured properties preferred.
AppTraces
| where TimeGenerated > ago(1h)
| extend Reason=tostring(Properties['reason_code'])
| where Reason in ('pool_timeout','cache_unavailable','broker_throttle','dns_failure')
| summarize ObservedRows=count() by bin(TimeGenerated,5m),AppRoleName,Reason
```

```kusto
// Q07: parse only synthetic fixed-format log, not real payload.
AppTraces
| where TimeGenerated > ago(15m) and Message startswith 'LAB stage='
| parse Message with 'LAB stage=' Stage ' elapsed_ms=' Elapsed:long
| extend StageCode=extract('^[a-z_]{1,32}$',0,Stage)
| where isnotempty(StageCode)
| summarize percentile(Elapsed,95) by StageCode
```

```kusto
// Q08: bounded array expansion from synthetic test summaries.
AppTraces
| where TimeGenerated > ago(15m) and tostring(Properties['kind'])=='lab_summary'
| extend Checks=todynamic(Properties['checks'])
| mv-expand Check=Checks limit 20
| project TimeGenerated, CheckName=tostring(Check.name), Passed=tobool(Check.passed)
```

```kusto
// Q09: trend/anomaly exploration; missing values preserved.
AppRequests
| where TimeGenerated > ago(7d) and AppRoleName=='payments-api'
| make-series P95=percentile(DurationMs,95) default=double(null)
    on TimeGenerated from ago(7d) to now() step 15m
// Before series_decompose_anomalies, choose and document missing-bin handling;
// never replace unknown with good. Use only after checking adequate seasonality.
```

For a complete numeric series with validated interpolation policy, `extend (Anomalies,Score,Baseline)=series_decompose_anomalies(P95,1.5,-1,'linefit')`. Anomaly score is statistical cue, not proof of incident. KQL DCR transform example for a proposed stream: `source | project TimeGenerated, Region_s, Reason_s, DurationMs_d` after validating schema and permitted operators. Filter data before persistent buffering; ingestion-time transformation is downstream defense, not source redaction. Table-level support and billing effects must be checked.

```kusto
// Q10: regional SLI from independently collected unsampled interval counts.
// BankSliInterval_CL: unique Region_s, WindowStart_t, Contract_s, Good_d, Eligible_d,
// expected interval schedule checked by independent collector.
BankSliInterval_CL
| where WindowStart_t >= ago(24h) and Contract_s=='command-success-v1'
| summarize Good=sum(Good_d), Eligible=sum(Eligible_d), Bins=dcount(WindowStart_t) by Region_s
| extend SLI=iff(Eligible>0,Good/Eligible,real(null))
```

In actual contract deduplicate per region/window/source, detect missing expected bins and conflicting duplicate counts; don't declare pass from these sums alone. `dcount` approximate; use exact distinct windows for evidence. Exclude unknown from success; report coverage separately and apply agreed fail-closed decision.

```kusto
// Q11: recovery timeline, operational observation only.
BankRecoveryStage_CL
| where TimeGenerated > ago(24h) and DrillId_s=='synthetic-approved-drill'
| project Stage_s, OccurredAt_t, TimeGenerated, Outcome_s, EvidenceDigest_s
| order by OccurredAt_t asc
```

Independent verifier compares immutable manifest and authoritative transaction high-watermark; log query does not establish evidence authenticity. RTO starts at agreed business interruption, ends sustained restoration with reconciliation acceptance; RPO based on missing acknowledged durable outcomes at recovery point, not replication lag alone. Record UTC plus monotonic local durations and measured clock uncertainty.

```kusto
// Q12: expected sources vs heartbeat freshness (custom tables).
let expected=BankExpectedSource_CL | summarize arg_max(TimeGenerated,*) by Source_s,Region_s
    | where Enabled_b==true | project Source_s,Region_s,MaxAgeSec_d;
let last=BankHeartbeat_CL | where TimeGenerated>ago(24h)
    | summarize LastEvent=max(ObservedAt_t),LastIngest=max(TimeGenerated) by Source_s,Region_s;
expected | join kind=leftouter last on Source_s,Region_s
| extend AgeSec=datetime_diff('second',now(),LastEvent)
| extend State=case(isnull(LastEvent),'unknown',AgeSec<0,'clock_error',AgeSec>MaxAgeSec_d,'stale','fresh')
```

Expected-source registry must itself have verified freshness and independent owner. If no expected rows query returns empty, not green. For critical evidence compare signed manifest and exact source totals. Query cost engineering: cap time, avoid `mv-expand` on unbounded arrays, use materialize only if measured, choose join strategy after cardinality inspection, preaggregate repeated queries, check ingestion lag and query statistics. Never expose PII in workbook parameters or URL query strings.

### 5.9 PromQL and dashboard examples

Names below `bank_*` are proposed exported metric names; verify actual naming conversion/unit suffix and label schema. Built-in metrics vary by managed scrape profile. Use counter rate before aggregation and windows with sufficient scrapes. `irate` uses last two points for noisy instantaneous views; `rate` for alerting, `increase` estimates reset-adjusted count over range. No arbitrary quantile average.

```promql
# Q13 Request rate (unsampled application counter)
sum by (region, operation) (rate(bank_command_attempts_total[5m]))
# Q14 p95 seconds (compatible classic histograms)
histogram_quantile(0.95, sum by (le, region) (rate(bank_command_duration_seconds_bucket[5m])))
# Q15 fraction <=250ms (all eligible durations if contract matches)
sum by (region) (rate(bank_command_duration_seconds_bucket{le="0.25"}[5m]))
/ sum by (region) (rate(bank_command_duration_seconds_count[5m]))
# Q16 error ratio; instrument all outcomes including zero series where appropriate
sum by (region) (rate(bank_command_attempts_total{outcome="server_error"}[5m]))
/ sum by (region) (rate(bank_command_attempts_total[5m]))
# Q17 unique completions rate and outstanding age (separate panels)
sum by (region) (rate(bank_obligation_completed_total[5m]))
max by (region) (bank_obligation_oldest_seconds)
# Q18 missing independent source (example scope)
absent_over_time(bank_telemetry_heartbeat{region="lab-primary"}[5m])
# Q19 CPU throttled periods fraction, verify cAdvisor collection
sum by (namespace,pod) (rate(container_cpu_cfs_throttled_periods_total{container!="",container!="POD"}[5m]))
/ sum by (namespace,pod) (rate(container_cpu_cfs_periods_total{container!="",container!="POD"}[5m]))
# Q20 restarts in last 30 minutes
sum by (namespace,pod) (increase(kube_pod_container_status_restarts_total[30m]))
# Q21 unscheduled Pending pods (investigate events for exact reason)
sum by (namespace) (kube_pod_status_phase{phase="Pending"} == 1)
# Q22 memory working set (verify runtime and cgroup semantics)
sum by (namespace,pod) (container_memory_working_set_bytes{container!="",container!="POD"})
```

No denominator traffic -> no SLI estimate; handle absent and zero separately. Q19 ratio is throttled periods fraction, not lost CPU percentage. CPU usage seconds rate = cores; compare per container with requests/limits using correct label joins. Inspect `kube_pod_container_status_last_terminated_reason{reason="OOMKilled"}` cautiously; last reason can persist; correlate restart increase and events. HPA desired/actual from kube-state-metrics if enabled; KEDA trigger health and cluster autoscaler diagnostics distinct; inspect `kubectl describe hpa` and events. For ACA use native replica/revision metrics instead of pretending node-level access.

```yaml
groups:
  - name: bank-slo
    interval: 30s
    rules:
      - record: bank:command_error_ratio:rate5m
        expr: sum by (region) (rate(bank_command_attempts_total{outcome="server_error"}[5m])) / sum by (region) (rate(bank_command_attempts_total[5m]))
      - alert: BankCommandFastBurn
        expr: |
          (sum by (region) (rate(bank_command_attempts_total{outcome="server_error"}[1h])) / sum by (region) (rate(bank_command_attempts_total[1h])) > 0.0005 * 14.4)
          and on (region)
          (bank:command_error_ratio:rate5m > 0.0005 * 14.4)
        for: 2m
        labels:
          severity: page
        annotations:
          summary: "Bank command fast burn in {{ $labels.region }}"
```

Generic Prometheus rules YAML; managed rule group ARM schema differs. Use complete SLI contract, minimum volume, missing-data alert and independent correctness gate. Do not use 2m pending interval without measuring alert delay. Test `promtool check rules` and rule unit tests before converting to managed rules. Multi-window design section 7. Grafana dashboard example JSON fragment: query refs and datasource UID must be bound to authorized workspace.

```json
{
  "title": "Bank regional latency and saturation",
  "panels": [
    {"id":1,"type":"timeseries","title":"Command p95 (seconds)","datasource":{"type":"prometheus","uid":"REPLACE_APPROVED_UID"},"targets":[{"refId":"A","expr":"histogram_quantile(0.95, sum by (le,region) (rate(bank_command_duration_seconds_bucket[5m])))"}],"gridPos":{"x":0,"y":0,"w":12,"h":8}},
    {"id":2,"type":"timeseries","title":"Oldest outstanding obligation (seconds)","datasource":{"type":"prometheus","uid":"REPLACE_APPROVED_UID"},"targets":[{"refId":"A","expr":"max by (region) (bank_obligation_oldest_seconds)"}],"gridPos":{"x":12,"y":0,"w":12,"h":8}}
  ],"schemaVersion":39,"version":1
}
```

Import into sandbox Grafana after schema/version validation. Set nulls to gaps, not zero. Add SLO threshold lines, region filter bounded to approved values, visible sample count and freshness panel. Workbook design: parameters `TimeRange`, `Region`, `ResourceAlias` from approved inventory; tiles Q01 error/latency, Q04 infrastructure correlation, Q11 recovery, Q12 freshness. Workbook JSON fragment (item schema version must match export from target portal):

```json
{"version":"Notebook/1.0","items":[{"type":1,"content":{"json":"## Bank operational assurance\nUnknown or stale data is not a pass."}},{"type":3,"content":{"version":"KqlItem/1.0","query":"AppRequests | where TimeGenerated > ago(1h) | summarize Rows=count() by bin(TimeGenerated,5m)","size":0,"queryType":0,"resourceType":"microsoft.operationalinsights/workspaces","title":"Retained request rows"}}],"isLocked":true}
```

Bind workspace through resource configuration and independently validate viewer access. This is a layout fragment, not a guaranteed importable complete resource. No raw payment payload drill-through. Keep operational and assurance views separate.

### 5.10 SQL and runtime investigations

```sql
-- Authorized lab read-only diagnostics, version/permission dependent.
SELECT wait_type, waiting_tasks_count, wait_time_ms, signal_wait_time_ms
FROM sys.dm_os_wait_stats
WHERE wait_type IN ('WRITELOG','PAGEIOLATCH_SH','SOS_SCHEDULER_YIELD','THREADPOOL','RESOURCE_SEMAPHORE','LCK_M_X');
SELECT DB_NAME(database_id) AS db_name, file_id, num_of_reads, io_stall_read_ms,
       num_of_writes, io_stall_write_ms, num_of_bytes_written
FROM sys.dm_io_virtual_file_stats(NULL,NULL);
```

Capture two snapshots with server start time, interval and resource identity; delta waits and I/O counters, don't clear global stats. Delta write latency = delta stall / delta writes, not cumulative average. SQL MI permissions and views vary. Query Store compare same query/plan and runtime interval; weighted duration by execution count, avoid joining runtime stats to multiple intervals without grouping. Query text is sensitive; inspect only approved normalized hash. Query Store plans reveal shapes, not necessarily per-execution actual plan; measure representative actual plans in lab, don't run costly production query simply to profile. Replication monitoring uses appropriate failover-group/AG DMVs and provider metrics; lag metrics don't establish business RPO. SQL log rate governance and storage I/O must be assessed alongside CPU and waits.

```bash
# Local authorized synthetic process only; verify tool versions and available counters.
dotnet-counters monitor --process-id "$PID" --counters System.Runtime,Microsoft.AspNetCore.Hosting
dotnet-trace collect --process-id "$PID" --duration 00:00:30
# Dump only with explicit approval and protected encrypted path; may contain secrets.
# dotnet-dump collect --process-id "$PID" --output /approved-private/lab.dmp
kubectl --context "$LAB_CONTEXT" -n bank-lab get pods -o wide
kubectl --context "$LAB_CONTEXT" -n bank-lab describe pod "$POD"
kubectl --context "$LAB_CONTEXT" -n bank-lab logs "$POD" --previous
kubectl --context "$LAB_CONTEXT" -n bank-lab top pod
```

ThreadPool starvation: growing queue, increasing thread count, low or moderate CPU, blocked stacks. CPU throttling: cgroup quota and throttled periods, high latency despite nominal host spare CPU. GC: allocation rate, heap, collections, pause time, fragmentation and native memory; OOM limit includes more than managed heap. Kestrel active requests and connection counters help locate admission queue. BenchmarkDotNet measures isolated function cost and allocations, not service throughput; use release build, fixed hardware, warmup, distributions. k6 open arrival rate tests service behavior, track dropped iterations. Diagnostics tools may need same UID/namespace and diagnostics socket; never loosen production isolation without approval. Dumps and trace files are sensitive and require separate retention and deletion.

### 5.11 Reproducible local correlation experiment

Use a dedicated synthetic SQL Server 2022 instance with compatibility level 160, local Redis, and supported Service Bus emulator or separately authorized namespace. Testcontainers can supply SQL and Redis fixtures; emulator support does not establish cloud identity, private link, replication, or full broker feature parity. Pin images by approved digest. Use existing Phase 04 banking contracts; if unavailable, restrict experiment to nonfinancial HTTP/SQL/cache/message fixture, mark banking checks blocked. Seed deterministic dataset, stable event IDs and expected outcomes in independent test harness. Configure API -> SQL -> relay -> Bus -> worker, cache only for derived read. Export local telemetry to isolated collector and supported test backend. For Azure repeat using actual private SQL MI/Redis/Bus and federated identities, not local secrets. No real customer data or external payment destinations.

1. Establish a 5-minute warm-up, 15-minute steady baseline at agreed fixed offered load; record release, resource SKU, CPU/memory limits, pool keys, cache hit ratio and broker age. Run independent probe and exact ground truth counters.
2. Run separate single-factor perturbations with bounded intensity and explicit abort: safe synthetic SQL blocking transaction released on timer, constrained pool, CPU quota, Redis unavailability, bounded worker pause. Do not run these against shared production. Preserve baseline/control workload and equal request mix. Record start and end UTC plus monotonic timestamps.
3. Collect per-route histograms, trace sample, SQL wait deltas, client pool acquisition time, CPU throttling, cache misses, outbox/broker age and independent completions. Compare p95 and p99 distributions, not just means. Validate same trace IDs and links across HTTP, SQL, Redis and Bus. Compare unique committed effects with expected instructions after each run.
4. Restore perturbation and measure recovery; verify no retry amplification, missing committed effects, unauthorized tenant access or evidence gaps. Stop if any correctness invariant fails or telemetry cannot observe experiment safely. Repeat at least three times per condition in randomized order, record raw sanitized aggregates and confidence/variation.
5. Compare telemetry disabled vs instrumented vs selected sampling strategy using identical workload. Measure CPU, allocation, p95, exporter bytes, collector drops, retained traces and overhead. Never disable authoritative audit for comparison. Delete only disposable lab resources; retain approved evidence separately.

```javascript
// k6 smoke fixture for lab GET only, not a payment benchmark.
import http from 'k6/http';
import { check } from 'k6';
export const options = {
  scenarios: { controlled: { executor: 'constant-arrival-rate', rate: 20,
    timeUnit: '1s', duration: '2m', preAllocatedVUs: 10, maxVUs: 30 } },
  thresholds: { http_req_failed: ['rate<0.01'], http_req_duration: ['p(95)<250'],
    dropped_iterations: ['count==0'] }
};
export default function () {
  const url = __ENV.LAB_BASE_URL;
  if (!url || !url.startsWith('http://') && !url.startsWith('https://'))
    throw new Error('Explicit approved lab URL required');
  const r = http.get(`${url}/lab/measure`, { tags: { name: 'lab.measure' } });
  check(r, { 'synthetic response': x => x.status === 200 });
}
```

Authorize target in CI allowlist, don't rely on URL prefix check as authorization. Full banking benchmark uses approved token acquisition, valid maker/checker sequence, stable idempotency IDs, synthetic values, expected duplicate replays, separate committed/reconciled counters. Generator saturation is not server success; report dropped iterations and offered vs achieved load. Use xUnit integration assertions against known fixture and Testcontainers; compare actual SQL journal effects and independently expected amounts. Mock exporters can test sanitized attributes before network export; sink capture test must verify actual logs, traces, metrics, queue spool and dashboard/export. BenchmarkDotNet microbenchmark example contract: compare structured bounded tags vs string interpolation with identical inputs, MemoryDiagnoser, warmup and release configuration; use allocated bytes/op and distribution, not assumed savings.

### 5.12 Integrated laboratory workbook

All laboratories below are unexecuted. Each uses the same authorization prerequisites and evidence envelope in 5.1, resets only the synthetic fixture, removes lab resources after export, and must stop on financial/security invariant violation. The expected result is an acceptance target, not an observed outcome. Actual cloud and local capabilities differ.

| ID | Laboratory | Procedure | Expected evidence |
|---|---|---|---|
| L01 | Signal inventory | Map each workload and dependency to an owner, metric contract and independent source. | Inventory covers API, relay, worker, reconciliation, report and DR; gaps explicit. |
| L02 | Metric semantics | Emit counter resets, gauge changes and histogram observations in local fixture. | Reset-aware rates and bucket totals match generator counts. |
| L03 | Percentile accuracy | Feed known durations and compare raw percentile to histogram estimate. | Difference explained by interpolation and bucket boundaries. |
| L04 | Cardinality guard | Generate bounded route/status tags, reject random request-id metric labels. | Series count within budget; high-cardinality negative fixture rejected. |
| L05 | Trace context | Send valid and malformed traceparent to synthetic HTTP endpoint. | Valid context linked per policy; malformed context ignored/restarted without privilege. |
| L06 | Structured logs | Emit synthetic bounded reason and sensitive sentinel canaries. | No sentinel in exported logs or span fields. |
| L07 | Locked .NET build | Restore pinned dependencies and build exact net10.0 fixture. | Lock hash, digest, build log and dependency versions recorded. |
| L08 | Direct Azure Monitor | Deploy isolated App Insights with scoped identity; emit known requests. | Authorized ingestion and workspace query work; counts and schema match. |
| L09 | Generic OTLP | Run pinned collector and local backend with explicit protocol. | All intended signals accepted once; no duplicate exporter. |
| L10 | Collector failure | Disconnect approved sink briefly and restore. | Queue growth/recovery and dropped count recorded; loss reported not hidden. |
| L11 | Persistent queue | Restart collector during bounded sink outage. | Retained data replay measured, duplicates detected; spool encrypted and bounded. |
| L12 | Tail sampling | Generate normal, slow and failed synthetic traces through trace-affine gateway. | Retention by policy measured, missing/late spans counted. |
| L13 | Sampling counts | Compare direct sampled AppRequests ItemCount against ground truth. | Weighted estimates and sampling bias quantified; exact SLI separate. |
| L14 | Private ingestion | Deploy supported AMPLS/DCE path and test authorized private client. | Private DNS, TLS, role and actual ingestion evidenced. |
| L15 | Private query denial | Use unauthorized environment principal and public client to query restricted workspace. | Explicit denial; authorized control succeeds. |
| L16 | Diagnostic categories | Discover categories, enable approved diagnostic setting and generate event. | Expected category appears with correct resource identity and freshness. |
| L17 | DCR transformation | Send custom synthetic stream with prohibited field. | Approved output schema, prohibited field absent; source redaction independently tested. |
| L18 | Terraform ownership | Plan/apply independent workspace lab and reviewed cleanup. | No Bicep resource/state ownership overlap; private flags checked. |
| L19 | KQL basic | Execute Q01 and Q06 on known fixture. | Count weighting, grouping and bounded reason verified. |
| L20 | KQL trace join | Run Q02/Q03 with parallel dependency spans. | No request count multiplication; critical path checked from actual spans. |
| L21 | KQL time correlation | Run Q04 with controlled SQL delay and matched control. | Temporal association and measured intervention separated. |
| L22 | KQL schema/anomaly | Run Q07–Q09 on synthetic known values and missing intervals. | Correct parse/expansion and unknown handling; anomalies validated against injected events. |
| L23 | Prometheus scraping | Configure supported lab scrape and verify target identity. | Scrape interval, labels, freshness and target count match. |
| L24 | PromQL histograms | Run Q13–Q17 on known counter/bucket sequences. | Correct rate-before-sum, no percentile averaging, zero traffic unknown. |
| L25 | Recording and alerts | Validate rule config and trigger bounded error burst. | Correct regional label, window, action-group receipt and reset behavior. |
| L26 | Grafana | Import example dashboard with approved source. | Region filter, unit, null handling and denied viewer tested. |
| L27 | Workbook | Bind Q01/Q04/Q11/Q12 to authorized workspace. | Tiles reflect timestamps, coverage and correct access scopes. |
| L28 | ACA revision | Roll synthetic revision and capture digest, replica and latency series. | Old/new revision boundaries and cold-start stage evidence. |
| L29 | AKS CPU throttling | Apply approved CPU quota to fixture under bounded load. | Throttled-period ratio, usage and p95 observed independently. |
| L30 | AKS memory pressure | Run bounded allocation fixture within isolated test node/pod. | OOM/GC/working-set differences captured; no shared node damage. |
| L31 | Autoscaler evidence | Generate controlled load within quota and inspect desired/actual replicas. | Scale timeline includes scheduling, image pull and readiness. |
| L32 | ThreadPool diagnosis | Use bounded local blocking fixture and async baseline. | Queue/thread metrics and trace stacks distinguish starvation. |
| L33 | GC profiling | Compare allocation-heavy synthetic operation to bounded allocation baseline. | Allocation rate, pause and native memory distinguished. |
| L34 | SQL pool exhaustion | Reduce fixture pool capacity, hold connections briefly with timer. | Open latency, active pool and actual hold times measured; no unsafe retry. |
| L35 | SQL waits and plans | Collect two DMV snapshots and Query Store interval under controlled block. | Wait deltas, normalized query and plan correlate with latency. |
| L36 | Redis outage | Disconnect only lab cache and bound SQL read admission. | Read fallback cap, shed count, command capacity and no stale authorization. |
| L37 | Redis hot key | Use synthetic skewed distribution and compare per-shard metrics. | Skew and memory pressure measured; no key labels leaked. |
| L38 | Service Bus backlog | Pause bounded worker fixture, then resume with capped concurrency. | Oldest durable age, arrival/unique completion rates and actual drain time. |
| L39 | Outbox/inbox trace | Inject crash after send/commit in authorized fixture. | Repeated spans and deliveries but one durable effect; independent receipt. |
| L40 | Storage evidence | Create synthetic manifest and attempt unauthorized overwrite. | Expected receipt, integrity verification, denied mutation. |
| L41 | Network diagnostics | Compare allowed private path with explicit denied path and DNS failure. | Source network, DNS, route, TLS and authorization evidence distinct. |
| L42 | Identity diagnostics | Use invalid audience or unauthorized principal in lab. | Denial and sanitized identity diagnostic events; no token values. |
| L43 | Regional SLI | Generate exact success/failure counts and a missing window. | Correct denominator and unknown coverage, no false green. |
| L44 | Recovery timeline | Execute approved Guide 11 drill or mark blocked without infrastructure. | Measured stage timestamps and independent business RTO/RPO evidence. |
| L45 | Former writer exclusion | Under Guide 11 approval test stale-writer denial. | Independent authority exclusion evidence; epoch telemetry alone insufficient. |
| L46 | Monitoring outage | Stop one regional collector and preserve independent probe. | Missing telemetry alert, no automatic financial promotion. |
| L47 | Reconciliation dashboard | Seed known missing/duplicate synthetic outcomes. | Independent verifier flags exact mismatch even if APM healthy. |
| L48 | FinOps forecast | Measure sanitized export bytes and query usage over fixed run. | Forecast reconciles to billing data with uncertainty and no double counting. |
| L49 | Benchmark overhead | Run repeated matched telemetry configurations and k6 load. | Offered/achieved load, CPU, allocation, latency and loss compared. |
| L50 | Integrated acceptance | Run full authorized HTTP/SQL/cache/Bus correlation and recovery experiment. | Fresh independent evidence, explicit denials, reconciliation and approval or documented failure. |

## 06 — Enterprise banking scenarios

### 6.1 Latency degradation with healthy CPU

Synthetic payment p95 increases from 180 to 800 ms, CPU stays 45%. Hypotheses: SQL blocking, pool starvation, token renewal, DNS, broker sync dependency, thread starvation or changed mix. First establish external probe confirms impact and compare route, release, region and sample coverage. Check Kestrel queue, ThreadPool queue, SQL open vs execution/hold and Query Store wait deltas. Suppose measured intervention in lab later shows blocking waits increase while pool fills; then reduce admission, stop offending lab transaction, preserve exact journal outcomes and verify recovery. Do not scale replica count reflexively: each replica adds connection demand. If traces show parallel Redis and SQL calls, subtract interval union to find non-overlapping time; slowest child on critical path matters. Record alternative hypotheses and falsifying evidence, not a single chosen dashboard.

### 6.2 Cache outage with financial command protection

Guide 10/11 scenario: 960 eligible reads/s, 90% hit => 96 misses/s; loss => 960 SQL reads/s versus 250 safe fallback. Need shed/degrade 710 reads/s, separate 240 writes/s budget. Record cache hit/miss/error and fallback admitted/rejected counter, SQL pool wait/hold, command good/eligible, stale view served only if approved and labeled, cache generation and fill rate. A rising hit ratio may mean dropped read traffic; use original eligible denominator. Financial authorization and posting always use current SQL. Warm cache under bounded read cap; verify old generation cannot overwrite current view. SQL fallback utilization and command correctness independently gate resumption.

### 6.3 Queue backlog and ambiguous commit

At 66,000 outstanding obligations, 240 arrivals/s and 350 unique completions/s, ideal drain 600s. Broker delivery metrics may count duplicates; use durable inbox/business completion rate and authoritative obligation age. Trace relay attempt, message ID reference (restricted log only), delivery count, lock loss and completion acknowledgement separately. Worker SQL commit may succeed then broker completion fail; a second delivery is expected and must not duplicate financial effect. External settlement timeout requires independent provider inquiry. DLQ, deferred and scheduled obligations remain in business denominator. A decreasing active queue with rising DLQ is not recovery. At 200 completions/s backlog grows 40/s; cap admission, investigate provider/SQL bottleneck, avoid increasing workers beyond downstream budget.

### 6.4 Regional recovery dashboard

Primary traffic interruption, former writer exclusion, SQL recovery, regional dependency checks, cache reconstruction, reconciled outbox replay, independent financial reconciliation, new epoch and canary resumption follow Guide 11. Track stage start/end and status (`not_started`, `running`, `verified`, `failed`, `unknown`) with evidence digest and independent verifier. Local probes check primary and DR separately. A replication lag gauge of 45s does not prove <=60s business RPO. Compare independently retained acknowledged IDs and effects at recovery cut to actual restored state; report missing IDs, amount totals, oldest unresolved age, duplicate effects, privacy deletion replay receipts. Track writer epoch by authoritative read plus independent proof old writer cannot commit. Never let monitoring system promote authority. If telemetry disappears during regional fault, mark unknown and use incident clock and separate evidence channel. Failback has fresh higher epoch and same proof obligations.

### 6.5 Security and audit incident

Detection of unexpected role assignment, access to telemetry workspace or abnormal token failures triggers scoped identity investigation. Use Activity Log, Entra sign-in and workload logs, Key Vault and Defender/Sentinel correlations; event coverage varies and identities/log timestamps need independent verification. Revoke or isolate compromised principal through approved response, preserve evidence, test authorized replacement. Operational logs may contain sensitive attributes; restrict analyst queries and exports, verify privacy deletion and legal holds before removal. Immutable storage protects retained objects, not completeness or legal applicability. An alert is a lead, not proof of compromise. Independent evidence records grant and data-plane denial tests.

### 6.6 Monitoring common-mode failure

Both regions depend on shared DNS, identity, deployment or monitoring destination. A single common-mode failure can hide both outages. Keep independent regional probes, alternate incident communication, versioned local runbooks and separately governed protected evidence. Record freshness of expected-source registry, per-signal drop rate and collector last success. Do not infer application outage merely from missing telemetry or infer healthy because errors vanish. Compare provider Service Health with actual synthetic user path; provider green is not business green.

## 07 — Performance, security and operations

### 7.1 Inherited engineering gaps and measurement contracts (V-DOC values, P proposed resolutions)

Actual Guide 11 text carries forward Guide 09 and 10 models. None is measured production data. Preserve the distinctions between hypothetical workload variants and canonical earlier Phase 04 target; business owner must resolve 60 vs 120-minute RTO and earlier load assumptions rather than silently relax.

| Gap | Inherited illustrative input | Required measurement | Proposed acceptance to validate |
|---|---|---|---|
| Zone loss | 18 max vs 24 balanced warm replicas in strict model | Per-zone ready pods, actual per-pod CPU service demand, p95, placement, SQL budget, loss drill | Surviving capacity meets offered peak with agreed headroom; no unsafe effects |
| SQL connection headroom | 272 of 300, 28 free=9.33% | Sum peak pool envelopes across processes/keys/regions, active and waiting, hold p95, login failures | <=240 allocated or validated 340 capacity for 20% reserve; no pool wait SLO violation |
| Cache loss | 960 eligible reads/s vs 250 fallback | Eligible read count, miss/error/fallback admitted, shed, separate write budget | <=250 fallback, 710 shed/degrade in model, command correctness preserved |
| Queue drain | 66,000 / (350−240)=600s | Unique durable completions, actual arrivals, oldest unresolved age, worker startup, DLQ | Measured drain within approved business deadline |
| Restore | 600 GiB at 100 MiB/s plus 55min =157.4min vs 120 | Actual restore stage elapsed, verified bytes/size, redo, fencing, reconciliation, business interruption | <=120 min proposed; confirm stricter 60 min requirement if applicable |
| RPO | Guide 11 illustrative 78s vs 60s | Independent acknowledged outcome ledger, restore cut, clock uncertainty, missing effects | Approved business RPO and no unexplained missing/duplicate effect |
| Common-mode failure | correlated regional outage scenario | Regional independent probes, shared dependencies, actual failure overlap and telemetry coverage | Recovery evidence remains available during shared-path fault |

Connection model 33 API processes ×4 +16 settlement ×5 +4 relay ×5 +40 reserve =272. Reducing API pool from 4 to 3 gives 239 total, 61 free; at 24 steady API pods×3=72 pool slots, 1,200 ops/s×100ms hold=120 mean concurrent demand, impossible if all operations hold SQL that long. Actual SQL hold != request latency. At 240 writes+250 fallback reads/s×0.1s=49 mean simultaneous connections; tail and pool-key skew still matter. Use Little's Law only under stable workload and matching scope. Track operation mix, wait/hold distribution and actual concurrency. Effective restore throughput required =614,400 MiB / (65×60s)=157.54 MiB/s; service-managed restore time may not be controllable as transfer rate. Warm standby target and measured recovery require actual drill. At 160 MiB/s only 1 minute margin; choose observed p95 recovery stages, not best run.

### 7.2 Histogram and percentile calculations

Illustrative latency sample sorted (ms): 20, 30, 40, 50, 60, 80, 100, 150, 300, 800. Nearest-rank p50 = fifth value 60, p95 = tenth 800, p99=800; other quantile algorithms interpolate, report method. Mean=163 ms. With 1,000 observed requests cumulative buckets <=50ms 100, <=100ms 500, <=250ms 950, <=500ms 990, <=1000ms 999, +Inf 1000. SLI <=250ms =950/1000=95%; p99 at 500ms by cumulative boundary under linear interpolation; p95 at 250ms. For p90 target 900 falls between 100 and 250: 100 + (900−500)/(950−500)×150=233.33ms. Histogram estimate not exact quantile; need tighter buckets near target. If two replicas p95=100 and 600, mean p95=350 is not combined p95. Aggregate counts by same bucket, time and region; don't merge different bucket boundaries without supported conversion. For latency SLO include failed requests in denominator as specified (e.g. good means successful AND <=250ms); a latency histogram of successes only cannot represent all requests. Report sampling and missing intervals.

### 7.3 SLI, SLO, SLA and error budgets

SLA is contractual promise with conditions; SLO is internal objective; SLI is actual measured indicator. Define population before calculation, not retrospectively exclude inconvenient failures. P targets below are teaching objectives, require BIA and risk owner approval. Availability and correctness separate: zero unexplained duplicate financial effects is a mandatory safety invariant, not an error-budget trade.

| SLI | Good / eligible | Proposed SLO/window | Data source |
|---|---|---|---|
| Payment command success | Valid eligible financial attempts reaching agreed boundary with correct terminal outcome within deadline / all such attempts | 99.95% over rolling 30d | Independent admission counters + authoritative outcomes |
| Payment latency | Eligible commands successful and <=250ms / all eligible commands | 95% / rolling 30d | Unsampled histogram with outcome dimension, validated against probe |
| Settlement deadline | Unique obligations completed and independently reconciled before due time / obligations due | 99.9% / 30d | Durable obligation and receipts, not deliveries |
| Financial correctness | No unexplained missing/duplicate effects; balanced journals; current entitlement | Hard gate, continuous and every recovery | SQL plus independent expectations |
| Evidence freshness | Required sources verified within declared freshness / required instances | 100% critical sources, each decision | Expected-source registry + independent manifest |
| Regional recovery | Sustained correct service by approved RTO; verified recovered point | RTO and RPO per BIA | Independent incident clock + reconciliation |

Expected validation rejection (bad input/unauthorized) tracked separately and excluded only by predeclared contract; 429 caused by server overload on valid eligible request is failure, not client error exclusion. Retries count as separate attempt for user-facing SLI if contract is attempts; unique financial command SLI uses durable IDs and agreed deadlines; never mix. Unobserved eligible requests cannot be silently removed. No traffic -> no request-ratio estimate; synthetic probes cover availability. Distinguish missing data from zero errors.

At 99.95% over 30 days, time budget 43,200 min×0.0005=21.6 min if time-based. Request budget at 10m eligible requests=5,000 bad. If 1,200 failed, consumed 24% budget, 3,800 remain. 0.72% error rate /0.05%=14.4 burn; 14.4×1h/720h=2% of monthly budget if uniform traffic/time model. Actual request burn fraction uses actual denominator share. At 0.3% errors burn=6; 6h consumes 5% at uniform load. Multi-window alert policy: 1h and 5m both >14.4 burn page; 6h and 30m both >6 page; 24h and 2h >3 ticket, subject to actual traffic and detection latency. Short window reduces stale alerts; long window establishes sustained budget burn. For low traffic use synthetic probes and absolute count with explicit severity. Financial mismatch, security boundary break, stale critical evidence or inability to fence are immediate incidents regardless of rate. Suppression windows require owner and expiration; never suppress hard safety gates.

### 7.4 Telemetry volume, sampling and cardinality

Model 1,200 requests/s peak for 4h/day and 200/s for 20h: requests/day=17.28m+14.4m=31.68m; average 366.67/s. Assume 6 spans/request and 450 bytes/span serialized: 85.536 GB/day raw decimal (before compression/backend overhead). 10% uniform head sampling =>8.5536 GB/day trace input estimate; if 2% of traces are errors retained fully and 10% normal retained by ideal tail policy, rate=0.02+0.98×0.1=11.8%, ≈10.093248 GB/day if same span size. Real errors may larger; measure. One 300B operational log per request=9.504 GB/day; filter to 20% approved event coverage=1.9008 GB/day. No audit sampling. Ingest billable bytes differ from wire bytes; measure actual `_BilledSize` where supported and billing export. Compression affects wire/disk but not necessarily billed ingestion. Sampling probability 0.1, rare event count 5, independent sampling chance miss all=0.9^5=59.049%; never rely on trace sample for rare critical failures.

Cardinality upper bound: 5 services×2 regions×3 environments×20 route templates×6 outcomes×10 replicas=36,000 series for one metric if all combinations exist. Classic histogram 10 finite buckets +Inf +sum +count =13 series per combination ->468,000. At 30s scrape, 2,880 samples/day/series ->1,347,840,000 samples/day if all active. Remove replica label at aggregation/recording stage only if semantically safe; ingestion cost may remain if raw series already collected. Reduce dimensions at source: retain route and outcome only where required, separate metrics by service, use bounded code enums, avoid pod UID and request ID labels. Cardinality forecasts count actual distinct tuples and active/stale series; don't multiply sparse dimensions blindly. Managed Prometheus usage, data collection profile, DCR and pricing differ; check actual samples and billing. Use exemplars sparingly for trace links; no unbounded labels. Metrics may leak sensitive values even if logs redacted.

### 7.5 Collector capacity and failure math

At peak 1,200 requests/s×6 spans×450B=3.24 MB/s before sampling; all-signal budget example 5 MB/s. Ten-minute downstream outage buffers 3,000 MB raw (≈2.79 GiB), provision 2× overhead=6 GB plus filesystem reserve, encryption and quota. Queue is finite; measure actual serialized batch/WAL overhead and throughput. At 8 MB/s healthy export and 5 MB/s arrival, net drain 3 MB/s =>1,000s to clear 3GB backlog, excluding retry overhead. If backend accepts only 4MB/s backlog grows; increasing replicas may overload it further. Peak tail sample in-flight traces=1,200×15s=18,000, spans=108,000; at hypothetical 1KiB per in-memory span ~105.5MiB plus indexes, batch, queues, logs and metrics; memory limiter and actual RSS measured. Scale gateway based on refused/sent rates, memory, queue occupancy and tail affinity; CPU-only HPA insufficient. At least two replicas per region when justified; each should survive expected traffic after one fails, persistent volume per replica with safe ownership. Rolling upgrade may lose tail sampling decisions; measure coverage. Queue retry policy must fit outage/freshness target; expired records become explicit gap. Monitoring data path never blocks financial SQL commit; protected audit failure behavior remains separate Phase 04 policy.

### 7.6 Latency decomposition and causality

Example request 500ms, SQL child 100–380ms, Redis child 70–140ms, parallel overlap 40ms. Child interval union =310ms (70–380), unaccounted parent=190ms; sum child=350 gives incorrect 150ms. Unaccounted time includes queue, application, network, omitted child spans; cannot equate CPU. For distributed clocks account for offset; durations monotonic within process. Controlled study: steady offered load 600/s, compare p95 baseline 180ms vs injected bounded SQL delay 400ms condition; record actual values later, use repeated experiments and distribution confidence. Correlation between CPU and latency can be driven by load or release. Stratify by route, revision, region, cache hit, offered rate; compare same workload, inspect dependency critical path and wait deltas. Avoid Simpson's paradox when region mix changes. Profile only authorized synthetic process. Capacity forecasting from measured trend: 3m reconciled/month with 10% monthly growth, after 6 months 3m×1.1^6≈5.31m; peak rate and mix may not grow linearly. Use separate workload scenarios and stress validation.

### 7.7 Recovery and operational runbooks

| Trigger | Immediate action | Diagnose | Recovery proof |
|---|---|---|---|
| High latency / pool wait | Limit admitted work; preserve command budget | Query Store, waits, pool hold, CPU/ThreadPool | SLI sustained, exact reconciliation |
| Cache unavailable | Open cache circuit, bounded SQL fallback | DNS/TLS/token/server/shard | No stale entitlement, controlled warm-up |
| Broker age rising | Bound concurrency, inspect downstream | Active/DLQ/outbox age, lock loss, receipts | Unique completion, unresolved obligations drain |
| Collector queue full | Preserve audit; switch approved telemetry path or reduce optional detail | Queue units, disk, exporter error, sampling | No unexplained gaps, freshness restored |
| Identity denial surge | Contain credential if confirmed; preserve evidence | Audience/issuer/grants/DNS | Authorized positive and explicit negative tests |
| Regional failure | Invoke Guide 11 incident command; close admission | Independent outage and fencing authority | Measured RTO/RPO, new epoch, verified reconciliation |
| Financial mismatch | Stop affected financial commands | Independent expected vs SQL and provider | Accountable resolution; no error-budget waiver |

Incident command: severity based on business impact and integrity, named commander, technical lead, business owner, security/risk and evidence custodian. Declare UTC start, blast radius, decision log, communication cadence, escalation and authority. Record detection time, acknowledgement, mitigation, sustained restoration and closure separately. Root-cause review includes timeline, contributing factors, alternatives rejected, customer impact, evidence uncertainty, corrective owners/dates, verification plan. Do not blame a single metric. Alert routing uses environment/team/incident key; deduplicate related symptoms without suppressing distinct failures. Synthetic alert receipt confirms notification path. Azure Chaos Studio or local fault injection only for supported targets under explicit authorization, isolated blast radius, abort and cleanup; no claim that every PaaS supports every fault. If uncertainty grows, stop experiment. Recovery telemetry must survive the fault, not rely on failed region. Track error budgets and repeat incidents; capacity recommendations require actual measurements.

### 7.8 Security, privacy and regulatory governance

Classification: operational bounded nonpersonal metrics; restricted logs/traces potentially containing identifiers; highly restricted audit and financial evidence; diagnostics dumps may contain secrets. Minimize before instrumentation, no raw payload, cookies, headers, tokens, connection strings, SAS, account or payment references in general telemetry. Pseudonymous IDs can still be personal data; use purpose-bound random correlation IDs or approved keyed mapping and limited retention. Never put identities into metric labels. Validate redaction at SDK, collector, disk queue, backend, dashboard and export. Enforce environment-specific workspaces, private network, scoped query/ingest permissions, PIM for privileged operations, no shared admin credentials. Resource-context vs workspace-context access and table-level role support must be tested; a dashboard filter is not access control. Restrict diagnostic export destination, workspace data export, alert payloads and webhook receivers. Signed evidence manifests and immutable receipts prove retained objects and integrity; completeness requires independently expected records, sequence/high-watermark, receipt comparison and replay procedure. Hashing is not anonymization or proof of truth.

Retention by class, approved business/legal basis and minimum necessary: illustrative hot operational 30d, longer aggregate trend only with review, security evidence per approved schedule, no blanket indefinite retention. Legal hold and privacy deletion can conflict; legal/risk owner determines policy; do not delete held data or make all logs immutable by default. Verify deletion across replica, backup, export, queue and restored copy; privacy replay before restored data serves. Source residence, backup/export geography, supplier access, subprocessors, incident notification and exit requirements documented. MAS TRM, BCM, operational resilience and third-party risk instruments and Singapore PDPA require institution-specific mapping and current legal review; V-REF MAS operational resilience portal and BCM landing page (R13–R14) identify relevant guidance, not a compliance determination. Do not equate Azure compliance dashboard with regulatory approval. Review actual applicable instrument/version and accountable control owner. Control-to-test-to-evidence IDs mapped in sections 9/10. Monitor read/access changes and periodic access reviews independently. Retain minimum evidence to demonstrate denial without storing sensitive requested content.

### 7.9 Observability FinOps workbook

Illustrative incremental monthly SGD budget, not live Azure prices. Use decimal GB for model; actual service bills may use different units and plans. Do not sum wire bytes and billed bytes or duplicate same shared platform allocation across guides. At 10% head trace example 8.5536 GB/day×30=256.608 GB/month; logs 1.9008×30=57.024 GB; native resource diagnostics assume 4 GB/day×30=120 GB; total 433.632 GB. At hypothetical blended S$3/GB ingestion = S$1,300.896; actual table prices, included retention, reservations, transforms, commitment tiers and query charges differ. At 30d hot retention steady-state ~433.632GB before billable representation; extended 60d additional ~867.264GB at hypothetical S$0.12/GB-month = S$104.07168. Export 50GB×S$0.15=S$7.50. Managed Prometheus assume 50m billable samples/month×S$0.50/million=S$25 (separate actual sample forecast); query cost S$80; Grafana S$180; collector compute S$300; storage/independent evidence S$150; operational labor S$1,800. Total illustrative S$3,947.47 (round after sum), cost /3m reconciled=~S$0.001316. Do not assume all rates charged or that hot retention is free; verify selected service/tier, data plan, region and pricing meter. Audit retention separate from operational cost cap.

| Cost lever | Benefit | Risk / constraint |
|---|---|---|
| Source allowlist and bounded dimensions | Lower volume and cardinality | Preserve necessary evidence and SLI |
| Head sampling | Lower SDK/network load | Miss rare traces and exact count |
| Tail sampling | Retain errors and slow paths | More memory and routing cost |
| Recording rules | Lower repeated query work | Extra stored series, aggregation semantics |
| Table plan/retention | Reduce hot storage cost | Query/restore delay and feature differences |
| Regional collector | Policy and isolation | Compute, storage and staffing |
| Budget alerts | Early spend warning | Not automatic hard cap; never silently drop audit |

Forecast cost with actual billing export by resource, tags and allocation policy; use daily run-rate normalized by traffic, separate fixed vs variable, compare forecast vs actual, reconcile unallocated shared costs. Track per successful reconciled transaction, not per HTTP request; if completion falls, denominator shrinks. Set thresholds for telemetry ingestion, cardinality, retention and query workload; when exceeded, reduce noncritical optional detail through approved change, not mandatory evidence. Guide 13 should reconcile costs across guides rather than sum overlapping illustrative estimates.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Required replacement |
|---|---|---|
| Dashboard is financial authority | Sampled data can miss durable effects | Independent SQL and provider reconciliation |
| Average p95 across pods | Invalid population quantile | Compatible bucket aggregation |
| HTTP 200 means payment committed | Ambiguous response and async status | Durable idempotency outcome |
| Queue depth equals obligations | DLQ/deferred and duplicates hidden | Authoritative outstanding and age |
| CPU low means spare capacity | Blocking/pool/starvation ignored | USE plus traces and waits |
| Increase pods when SQL saturated | Pool budget breach | Bound admission and validate capacity |
| Use account/trace ID metric labels | Cardinality and privacy breach | Bounded dimensions, restricted log IDs |
| Log entire payload for debugging | Credential/PII leakage | Source allowlist and synthetic diagnostics |
| Tail sampling after head drops | Missing trace cannot be recovered | Explicit sampling ownership |
| All signals exported twice | Double cost and counts | One export owner per signal |
| Treat missing logs as success | Monitoring outage masks errors | Expected-source freshness and unknown |
| Assume private endpoint means authorized | Network != identity | Actual scoped positive/negative tests |
| Clear global SQL wait stats | Destroy shared diagnostic history | Delta snapshots and reset tracking |
| Long-lived CI admin secret | Privilege and leakage risk | Scoped OIDC and private agent |
| Use trace ID for authorization | Untrusted metadata | Validate current entitlements in SQL |
| Automatically fail over on alert | Unsafe dual writer | Independent exclusion and approval |
| Cost cap drops audit | Financial evidence loss | Separate protected evidence path |
| Keep all logs forever | Privacy and cost risk | Approved classification and retention |
| Treat preview feature as approved | Unsupported behavior | Version, availability and acceptance gate |
| Alert on every symptom | Fatigue and duplicate response | Incident grouping and actionable runbook |

## 09 — Testing and validation

### 9.1 Evidence contract

Each result contains test ID, control ID, authorized environment/resource IDs, commit/digest, config hash, tool versions, timestamps and clock uncertainty, workload seed, expected result, actual sanitized measurements, pass/fail/blocked/unknown, independent verifier, source count and coverage, signed artifact digest and retention receipt. Example JSON schema-shaped record (not executed):

```json
{"testId":"T-001","controlId":"OBS-SIGNAL","environment":"synthetic-lab","status":"not_run","artifactDigest":null,"queryHash":null,"startedUtc":null,"endedUtc":null,"expected":"Counter matches synthetic ground truth","actual":null,"coverage":null,"verifier":null,"evidenceUri":null}
```

Never prefill pass. Independently recompute selected counts from source or expected harness. Keep evidence under distinct custody and access scope. All tests below unexecuted; use matching laboratory and prerequisite gate. Test positive and denial with same conditions except identity/policy to avoid false negatives caused by broken DNS. Include failure injection and restore checks. Do not close Phase 04 gaps from instrumentation alone.

| Test | Control | Verification | Expected result | Status |
|---|---|---|---|---|
| T-001 | OBS-01 | L01: Signal inventory | Inventory covers API, relay, worker, reconciliation, report and DR; gaps explicit. | Not run |
| T-002 | OBS-02 | L02: Metric semantics | Reset-aware rates and bucket totals match generator counts. | Not run |
| T-003 | OBS-03 | L03: Percentile accuracy | Difference explained by interpolation and bucket boundaries. | Not run |
| T-004 | OBS-04 | L04: Cardinality guard | Series count within budget; high-cardinality negative fixture rejected. | Not run |
| T-005 | OBS-05 | L05: Trace context | Valid context linked per policy; malformed context ignored/restarted without privilege. | Not run |
| T-006 | OBS-06 | L06: Structured logs | No sentinel in exported logs or span fields. | Not run |
| T-007 | OBS-07 | L07: Locked .NET build | Lock hash, digest, build log and dependency versions recorded. | Not run |
| T-008 | OBS-08 | L08: Direct Azure Monitor | Authorized ingestion and workspace query work; counts and schema match. | Not run |
| T-009 | OBS-09 | L09: Generic OTLP | All intended signals accepted once; no duplicate exporter. | Not run |
| T-010 | OBS-10 | L10: Collector failure | Queue growth/recovery and dropped count recorded; loss reported not hidden. | Not run |
| T-011 | OBS-11 | L11: Persistent queue | Retained data replay measured, duplicates detected; spool encrypted and bounded. | Not run |
| T-012 | OBS-12 | L12: Tail sampling | Retention by policy measured, missing/late spans counted. | Not run |
| T-013 | OBS-13 | L13: Sampling counts | Weighted estimates and sampling bias quantified; exact SLI separate. | Not run |
| T-014 | OBS-14 | L14: Private ingestion | Private DNS, TLS, role and actual ingestion evidenced. | Not run |
| T-015 | OBS-15 | L15: Private query denial | Explicit denial; authorized control succeeds. | Not run |
| T-016 | OBS-16 | L16: Diagnostic categories | Expected category appears with correct resource identity and freshness. | Not run |
| T-017 | OBS-17 | L17: DCR transformation | Approved output schema, prohibited field absent; source redaction independently tested. | Not run |
| T-018 | OBS-18 | L18: Terraform ownership | No Bicep resource/state ownership overlap; private flags checked. | Not run |
| T-019 | OBS-19 | L19: KQL basic | Count weighting, grouping and bounded reason verified. | Not run |
| T-020 | OBS-20 | L20: KQL trace join | No request count multiplication; critical path checked from actual spans. | Not run |
| T-021 | OBS-21 | L21: KQL time correlation | Temporal association and measured intervention separated. | Not run |
| T-022 | OBS-22 | L22: KQL schema/anomaly | Correct parse/expansion and unknown handling; anomalies validated against injected events. | Not run |
| T-023 | OBS-23 | L23: Prometheus scraping | Scrape interval, labels, freshness and target count match. | Not run |
| T-024 | OBS-24 | L24: PromQL histograms | Correct rate-before-sum, no percentile averaging, zero traffic unknown. | Not run |
| T-025 | OBS-25 | L25: Recording and alerts | Correct regional label, window, action-group receipt and reset behavior. | Not run |
| T-026 | OBS-26 | L26: Grafana | Region filter, unit, null handling and denied viewer tested. | Not run |
| T-027 | OBS-27 | L27: Workbook | Tiles reflect timestamps, coverage and correct access scopes. | Not run |
| T-028 | OBS-28 | L28: ACA revision | Old/new revision boundaries and cold-start stage evidence. | Not run |
| T-029 | OBS-29 | L29: AKS CPU throttling | Throttled-period ratio, usage and p95 observed independently. | Not run |
| T-030 | OBS-30 | L30: AKS memory pressure | OOM/GC/working-set differences captured; no shared node damage. | Not run |
| T-031 | OBS-31 | L31: Autoscaler evidence | Scale timeline includes scheduling, image pull and readiness. | Not run |
| T-032 | OBS-32 | L32: ThreadPool diagnosis | Queue/thread metrics and trace stacks distinguish starvation. | Not run |
| T-033 | OBS-33 | L33: GC profiling | Allocation rate, pause and native memory distinguished. | Not run |
| T-034 | OBS-34 | L34: SQL pool exhaustion | Open latency, active pool and actual hold times measured; no unsafe retry. | Not run |
| T-035 | OBS-35 | L35: SQL waits and plans | Wait deltas, normalized query and plan correlate with latency. | Not run |
| T-036 | OBS-36 | L36: Redis outage | Read fallback cap, shed count, command capacity and no stale authorization. | Not run |
| T-037 | OBS-37 | L37: Redis hot key | Skew and memory pressure measured; no key labels leaked. | Not run |
| T-038 | OBS-38 | L38: Service Bus backlog | Oldest durable age, arrival/unique completion rates and actual drain time. | Not run |
| T-039 | OBS-39 | L39: Outbox/inbox trace | Repeated spans and deliveries but one durable effect; independent receipt. | Not run |
| T-040 | OBS-40 | L40: Storage evidence | Expected receipt, integrity verification, denied mutation. | Not run |
| T-041 | OBS-41 | L41: Network diagnostics | Source network, DNS, route, TLS and authorization evidence distinct. | Not run |
| T-042 | OBS-42 | L42: Identity diagnostics | Denial and sanitized identity diagnostic events; no token values. | Not run |
| T-043 | OBS-43 | L43: Regional SLI | Correct denominator and unknown coverage, no false green. | Not run |
| T-044 | OBS-44 | L44: Recovery timeline | Measured stage timestamps and independent business RTO/RPO evidence. | Not run |
| T-045 | OBS-45 | L45: Former writer exclusion | Independent authority exclusion evidence; epoch telemetry alone insufficient. | Not run |
| T-046 | OBS-46 | L46: Monitoring outage | Missing telemetry alert, no automatic financial promotion. | Not run |
| T-047 | OBS-47 | L47: Reconciliation dashboard | Independent verifier flags exact mismatch even if APM healthy. | Not run |
| T-048 | OBS-48 | L48: FinOps forecast | Forecast reconciles to billing data with uncertainty and no double counting. | Not run |
| T-049 | OBS-49 | L49: Benchmark overhead | Offered/achieved load, CPU, allocation, latency and loss compared. | Not run |
| T-050 | OBS-50 | L50: Integrated acceptance | Fresh independent evidence, explicit denials, reconciliation and approval or documented failure. | Not run |
| T-051 | OBS-COVERAGE | Delete one expected source from the ingestion stream, not the registry | Missing source reported unknown | Not run |
| T-052 | OBS-CLOCK | Inject bounded skew in test events | Clock error marked and recovery duration uncertainty reported | Not run |
| T-053 | OBS-PRIVACY | Search every authorized sink for synthetic secret canaries | No prohibited value retained | Not run |
| T-054 | OBS-SAMPLING | Compare sampled traces to exact independent transaction ledger | Missing traces never interpreted as missing financial effects | Not run |
| T-055 | OBS-FENCE | Attempt stale writer after approved failover | Denied commit and independent evidence | Not run |
| T-056 | OBS-DUP | Deliver same stable event twice | Exactly one durable effect | Not run |
| T-057 | OBS-ACCESS | Try cross-environment query with real scoped lab identity | Denied while positive control succeeds | Not run |
| T-058 | OBS-REGION | Disable one regional telemetry route | Independent probe and custody remain available | Not run |
| T-059 | OBS-BUDGET | Exceed optional telemetry budget in lab | Optional reduction approved; audit unaffected | Not run |
| T-060 | OBS-ROLLBACK | Revert telemetry config after schema change | Compatible readers and evidence preserved | Not run |

## 10 — Production readiness checklist

Every gate remains open until independent evidence is reviewed. Assign owner, scope, evidence URI, freshness limit and approval.

- [ ] G-001 Signal inventory: Inventory covers API, relay, worker, reconciliation, report and DR; gaps explicit.
- [ ] G-002 Metric semantics: Reset-aware rates and bucket totals match generator counts.
- [ ] G-003 Percentile accuracy: Difference explained by interpolation and bucket boundaries.
- [ ] G-004 Cardinality guard: Series count within budget; high-cardinality negative fixture rejected.
- [ ] G-005 Trace context: Valid context linked per policy; malformed context ignored/restarted without privilege.
- [ ] G-006 Structured logs: No sentinel in exported logs or span fields.
- [ ] G-007 Locked .NET build: Lock hash, digest, build log and dependency versions recorded.
- [ ] G-008 Direct Azure Monitor: Authorized ingestion and workspace query work; counts and schema match.
- [ ] G-009 Generic OTLP: All intended signals accepted once; no duplicate exporter.
- [ ] G-010 Collector failure: Queue growth/recovery and dropped count recorded; loss reported not hidden.
- [ ] G-011 Persistent queue: Retained data replay measured, duplicates detected; spool encrypted and bounded.
- [ ] G-012 Tail sampling: Retention by policy measured, missing/late spans counted.
- [ ] G-013 Sampling counts: Weighted estimates and sampling bias quantified; exact SLI separate.
- [ ] G-014 Private ingestion: Private DNS, TLS, role and actual ingestion evidenced.
- [ ] G-015 Private query denial: Explicit denial; authorized control succeeds.
- [ ] G-016 Diagnostic categories: Expected category appears with correct resource identity and freshness.
- [ ] G-017 DCR transformation: Approved output schema, prohibited field absent; source redaction independently tested.
- [ ] G-018 Terraform ownership: No Bicep resource/state ownership overlap; private flags checked.
- [ ] G-019 KQL basic: Count weighting, grouping and bounded reason verified.
- [ ] G-020 KQL trace join: No request count multiplication; critical path checked from actual spans.
- [ ] G-021 KQL time correlation: Temporal association and measured intervention separated.
- [ ] G-022 KQL schema/anomaly: Correct parse/expansion and unknown handling; anomalies validated against injected events.
- [ ] G-023 Prometheus scraping: Scrape interval, labels, freshness and target count match.
- [ ] G-024 PromQL histograms: Correct rate-before-sum, no percentile averaging, zero traffic unknown.
- [ ] G-025 Recording and alerts: Correct regional label, window, action-group receipt and reset behavior.
- [ ] G-026 Grafana: Region filter, unit, null handling and denied viewer tested.
- [ ] G-027 Workbook: Tiles reflect timestamps, coverage and correct access scopes.
- [ ] G-028 ACA revision: Old/new revision boundaries and cold-start stage evidence.
- [ ] G-029 AKS CPU throttling: Throttled-period ratio, usage and p95 observed independently.
- [ ] G-030 AKS memory pressure: OOM/GC/working-set differences captured; no shared node damage.
- [ ] G-031 Autoscaler evidence: Scale timeline includes scheduling, image pull and readiness.
- [ ] G-032 ThreadPool diagnosis: Queue/thread metrics and trace stacks distinguish starvation.
- [ ] G-033 GC profiling: Allocation rate, pause and native memory distinguished.
- [ ] G-034 SQL pool exhaustion: Open latency, active pool and actual hold times measured; no unsafe retry.
- [ ] G-035 SQL waits and plans: Wait deltas, normalized query and plan correlate with latency.
- [ ] G-036 Redis outage: Read fallback cap, shed count, command capacity and no stale authorization.
- [ ] G-037 Redis hot key: Skew and memory pressure measured; no key labels leaked.
- [ ] G-038 Service Bus backlog: Oldest durable age, arrival/unique completion rates and actual drain time.
- [ ] G-039 Outbox/inbox trace: Repeated spans and deliveries but one durable effect; independent receipt.
- [ ] G-040 Storage evidence: Expected receipt, integrity verification, denied mutation.
- [ ] G-041 Network diagnostics: Source network, DNS, route, TLS and authorization evidence distinct.
- [ ] G-042 Identity diagnostics: Denial and sanitized identity diagnostic events; no token values.
- [ ] G-043 Regional SLI: Correct denominator and unknown coverage, no false green.
- [ ] G-044 Recovery timeline: Measured stage timestamps and independent business RTO/RPO evidence.
- [ ] G-045 Former writer exclusion: Independent authority exclusion evidence; epoch telemetry alone insufficient.
- [ ] G-046 Monitoring outage: Missing telemetry alert, no automatic financial promotion.
- [ ] G-047 Reconciliation dashboard: Independent verifier flags exact mismatch even if APM healthy.
- [ ] G-048 FinOps forecast: Forecast reconciles to billing data with uncertainty and no double counting.
- [ ] G-049 Benchmark overhead: Offered/achieved load, CPU, allocation, latency and loss compared.
- [ ] G-050 Integrated acceptance: Fresh independent evidence, explicit denials, reconciliation and approval or documented failure.
- [ ] G-051 All mandatory positive, denial and failure tests executed.
- [ ] G-052 No unexplained missing or duplicate financial effect.
- [ ] G-053 Business SLO, RTO and RPO approved and independently measured.
- [ ] G-054 Actual ingestion, retention, query and export costs reconciled.
- [ ] G-055 MAS and PDPA applicability and supplier obligations reviewed.
- [ ] G-056 Independent evidence custody and access certification approved.
- [ ] G-057 Prior Phase 04 and Phase 05 unresolved gates tracked.
- [ ] G-058 Sandbox cleanup and residual spend checked.
- [ ] G-059 Operational staffing and incident escalation accepted.
- [ ] G-060 Independent business, security, architecture and risk approval recorded.

## 11 — Architecture Decision Record — ADR-CLOUD-012

**Title:** Regional, correlated cloud observability with bounded telemetry and independent financial assurance.

**Status:** Proposed; selected documentation reviewed; no deployment, instrumentation, security testing, benchmarking or independent approval performed.

**Context:** ADR-CLOUD-001–011 establish managed-service-first hosting, isolated environments, reproducible IaC, private paths, scoped identities, trusted artifacts, conditional AKS, separate data authority and active-passive financial recovery. Guide 12 must correlate infrastructure and application latency while preventing sampled telemetry from being mistaken for financial evidence.

**Decision:** Use Azure Monitor native signals, workspace-based Application Insights and Log Analytics, OpenTelemetry instrumentation, Managed Prometheus and Grafana where justified. Prefer supported direct distro for simple ACA; deploy regional Collector gateways only where policy, routing or scaling requires them. Separate operational metrics/logs/traces from independently protected financial evidence. Enforce source allowlists, bounded dimensions, measured sampling, freshness checks, private paths and scoped reader/ingestion identities. Keep one export owner per signal. Define SLOs from eligible populations and independent outcome counts, with financial integrity as a hard gate. Validate inherited capacity and recovery gaps through matched experiments and Guide 11 drills. Use Bicep primary, separately owned Terraform alternative, federated delivery and independent evidence approval.

**Alternatives:** Central shared monitoring gateway (simpler operations but common-mode and cross-environment exposure); vendor-only agent (simpler setup but portability and schema coupling); self-hosted full observability stack (greater control but operating burden); full unsampled traces (high cost and privacy exposure). None can replace durable audit and financial reconciliation.

**Consequences:** Additional instrumentation ownership, schema management, access reviews and cost budget. Collector routing, exporter support, private connectivity, data residency and actual retention must be verified. Lower diagnostic cost may reduce trace completeness; mandatory audit and unsampled SLI contracts remain separate. Monitoring failure is explicit unknown, not permission to resume financial traffic. No automatic writer promotion from alerts.

**Review triggers:** New region or supplier, changes in data residency, SDK/Collector or Azure API versions, new telemetry category, security incident, SLO breach, cardinality growth, >20% cost variance, recovery failure, financial discrepancy, or new Kubernetes requirement. Owners: platform, application, data engineering and SRE; independent security, risk, finance and business acceptance.

## 12 — Official references and further reading

Selected checks on 14 December 2026 used official search results. V-REF indicates limited claim verification, not exhaustive review. Other entries are starting pointers; verify version, support, pricing, and applicability before deployment.

| ID | Reference | Review |
|---|---|---|
| R01 | [Azure Monitor overview](https://learn.microsoft.com/en-us/azure/azure-monitor/fundamentals/overview) | Pointer |
| R02 | [Add and modify OpenTelemetry](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-add-modify) | V-REF |
| R03 | [Enable OpenTelemetry](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-enable) | V-REF |
| R04 | [Configure OpenTelemetry](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-configuration) | V-REF |
| R05 | [Application Insights sampling](https://learn.microsoft.com/en-us/azure/azure-monitor/app/sampling) | V-REF |
| R06 | [Application Insights telemetry data model](https://learn.microsoft.com/en-us/azure/azure-monitor/app/data-model-request-telemetry) | V-REF |
| R07 | [Data collection endpoints](https://learn.microsoft.com/en-us/azure/azure-monitor/data-collection/data-collection-endpoint-overview) | V-REF |
| R08 | [Private Link design](https://learn.microsoft.com/en-us/azure/azure-monitor/fundamentals/private-link-design) | V-REF |
| R09 | [Collector resiliency](https://opentelemetry.io/docs/collector/resiliency/) | V-REF |
| R10 | [AppRequests](https://learn.microsoft.com/en-us/azure/azure-monitor/reference/tables/apprequests) | V-REF |
| R11 | [AppDependencies](https://learn.microsoft.com/en-us/azure/azure-monitor/reference/tables/appdependencies) | V-REF |
| R12 | [AppTraces](https://learn.microsoft.com/en-us/azure/azure-monitor/reference/tables/apptraces) | Pointer |
| R13 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience) | V-REF |
| R14 | [MAS BCM guidelines](https://www.mas.gov.sg/regulation/guidelines/guidelines-on-business-continuity-management) | V-REF |
| R15 | [W3C Trace Context](https://www.w3.org/TR/trace-context/) | Pointer |
| R16 | [W3C Baggage](https://www.w3.org/TR/baggage/) | Pointer |
| R17 | [OpenTelemetry concepts](https://opentelemetry.io/docs/concepts/) | Pointer |
| R18 | [OTel semantic conventions](https://opentelemetry.io/docs/specs/semconv/) | Pointer |
| R19 | [OTel .NET](https://opentelemetry.io/docs/languages/net/) | Pointer |
| R20 | [OTel Collector configuration](https://opentelemetry.io/docs/collector/configuration/) | Pointer |
| R21 | [OTel sampling](https://opentelemetry.io/docs/concepts/sampling/) | Pointer |
| R22 | [OTLP specification](https://opentelemetry.io/docs/specs/otlp/) | Pointer |
| R23 | [Prometheus concepts](https://prometheus.io/docs/concepts/) | Pointer |
| R24 | [Prometheus histograms](https://prometheus.io/docs/practices/histograms/) | Pointer |
| R25 | [PromQL functions](https://prometheus.io/docs/prometheus/latest/querying/functions/) | Pointer |
| R26 | [Prometheus alerting](https://prometheus.io/docs/prometheus/latest/configuration/alerting_rules/) | Pointer |
| R27 | [Grafana dashboards](https://grafana.com/docs/grafana/latest/dashboards/) | Pointer |
| R28 | [KQL reference](https://learn.microsoft.com/en-us/kusto/query/) | Pointer |
| R29 | [Azure diagnostic settings](https://learn.microsoft.com/en-us/azure/azure-monitor/essentials/diagnostic-settings) | Pointer |
| R30 | [Data collection rules](https://learn.microsoft.com/en-us/azure/azure-monitor/data-collection/data-collection-rule-overview) | Pointer |
| R31 | [Azure Monitor Agent](https://learn.microsoft.com/en-us/azure/azure-monitor/agents/azure-monitor-agent-overview) | Pointer |
| R32 | [Azure Monitor workbooks](https://learn.microsoft.com/en-us/azure/azure-monitor/visualize/workbooks-overview) | Pointer |
| R33 | [Azure Monitor alerts](https://learn.microsoft.com/en-us/azure/azure-monitor/alerts/alerts-overview) | Pointer |
| R34 | [Azure Monitor metrics](https://learn.microsoft.com/en-us/azure/azure-monitor/essentials/data-platform-metrics) | Pointer |
| R35 | [Azure Resource Graph](https://learn.microsoft.com/en-us/azure/governance/resource-graph/overview) | Pointer |
| R36 | [Azure Service Health](https://learn.microsoft.com/en-us/azure/service-health/overview) | Pointer |
| R37 | [Managed Prometheus](https://learn.microsoft.com/en-us/azure/azure-monitor/metrics/prometheus-metrics-overview) | Pointer |
| R38 | [Container Insights](https://learn.microsoft.com/en-us/azure/azure-monitor/containers/container-insights-overview) | Pointer |
| R39 | [Azure Managed Grafana](https://learn.microsoft.com/en-us/azure/managed-grafana/overview) | Pointer |
| R40 | [Container Apps monitoring](https://learn.microsoft.com/en-us/azure/container-apps/observability) | Pointer |
| R41 | [Azure Functions monitoring](https://learn.microsoft.com/en-us/azure/azure-functions/functions-monitoring) | Pointer |
| R42 | [.NET diagnostics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/) | Pointer |
| R43 | [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters) | Pointer |
| R44 | [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace) | Pointer |
| R45 | [dotnet-dump](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-dump) | Pointer |
| R46 | [EF Core logging and diagnostics](https://learn.microsoft.com/en-us/ef/core/logging-events-diagnostics/) | Pointer |
| R47 | [SQL Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) | Pointer |
| R48 | [SQL wait stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql) | Pointer |
| R49 | [SQL MI monitoring](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/monitoring-sql-managed-instance-azure-monitor) | Pointer |
| R50 | [Azure Managed Redis](https://learn.microsoft.com/en-us/azure/redis/) | Pointer |
| R51 | [Service Bus monitoring](https://learn.microsoft.com/en-us/azure/service-bus-messaging/monitor-service-bus) | Pointer |
| R52 | [Blob monitoring](https://learn.microsoft.com/en-us/azure/storage/blobs/monitor-blob-storage) | Pointer |
| R53 | [Network Watcher](https://learn.microsoft.com/en-us/azure/network-watcher/network-watcher-monitoring-overview) | Pointer |
| R54 | [Entra monitoring](https://learn.microsoft.com/en-us/entra/identity/monitoring-health/) | Pointer |
| R55 | [Microsoft Sentinel](https://learn.microsoft.com/en-us/azure/sentinel/overview) | Pointer |
| R56 | [Defender for Cloud](https://learn.microsoft.com/en-us/azure/defender-for-cloud/defender-for-cloud-introduction) | Pointer |
| R57 | [Chaos Studio](https://learn.microsoft.com/en-us/azure/chaos-studio/chaos-studio-overview) | Pointer |
| R58 | [SRE alerting on SLOs](https://sre.google/workbook/alerting-on-slos/) | Pointer |
| R59 | [Azure Monitor pricing](https://azure.microsoft.com/en-us/pricing/details/monitor/) | Pointer |
| R60 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer |
| R61 | [Bicep documentation](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/) | Pointer |
| R62 | [AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R63 | [GitHub Actions OIDC Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R64 | [Azure DevOps service connections](https://learn.microsoft.com/en-us/azure/devops/pipelines/library/service-endpoints) | Pointer |
| R65 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R66 | [xUnit](https://xunit.net/) | Pointer |
| R67 | [BenchmarkDotNet](https://benchmarkdotnet.org/) | Pointer |
| R68 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R69 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer |
| R70 | [PDPC data protection obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |
| R71 | [Azure Well-Architected](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |
| R72 | [Azure Monitor data reference](https://learn.microsoft.com/en-us/azure/azure-monitor/fundamentals/monitor-azure-monitor-reference) | Pointer |

### 12.1 Recommended next step — Guide 13: Cloud Cost & Capacity Engineering

**Filename:** `cloud-cost-capacity-engineering-decision-guide.md`. **ADR-CLOUD-013.** Roadmap objective: estimate and measure cost per transaction. Reconcile overlapping illustrative cost estimates from Guides 01–12, using actual billing and independently reconciled financial transaction counts.

> Create a comprehensive cloud-cost-capacity-engineering-decision-guide.md Markdown file as Guide 13 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following the established 12-section standard and master roadmap. Include FinOps framework, cost allocation, tagging, budgets, forecasts, Azure Cost Management exports, pricing meters, amortized versus actual costs, reservations, savings plans, Azure Hybrid Benefit, Spot, rightsizing, demand modeling, Little's Law, CPU/memory/IOPS/log throughput, SQL connection pools, cache memory, messaging backlog, Kubernetes and ACA capacity, IP/quotas, regional surge and standby, telemetry cardinality and ingestion, unit economics, cost per reconciled transaction, shared cost allocation, variance analysis, scenario sensitivity, risk and SLO constraints. Reuse Phase 04 and ADR-CLOUD-001–012, explicitly address all inherited capacity gaps and avoid double counting costs. Provide diagrams, matrices, decision trees, Bicep and independent Terraform labs, C# and Python calculations, KQL/PromQL, billing export analysis, benchmark protocols, banking scenarios, tests, readiness gates, ADR-CLOUD-013, official references and next prompt for Guide 14. Clearly distinguish actual bills and measurements from illustrative assumptions. No knowledge assessment.

### 12.2 Authoring verification limits

This document is a design and teaching workbook, not a complete deployable repository. Selected references were checked, not all links or API versions. No .NET compilation, cloud deployment, KQL or PromQL execution, Collector validation, infrastructure plan/apply, runtime security, performance benchmark, financial reconciliation or Mermaid rendering was performed. All runtime acceptance remains open. Relative links assume sibling handbook files.
