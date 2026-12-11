# Distributed Systems Engineering Handbook — Guide 16
# Distributed Observability & Troubleshooting Decision Guide

**Phase 03 | ADR-DS-016 | Baseline: C# 14, .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 (compatibility 160), Redis | Status: proposed | 2026-12-11**

Audience: backend engineers, architects, DBAs, SREs and financial platform operators. This guide extends Backend Guide 17 into cross-process, cross-broker and cross-region diagnostic architecture; it builds on Distributed Guides 01–15. All accounts, thresholds and workloads below are synthetic. Code is an educational reference, not a certified banking platform. Package versions should be pinned after compatibility and security verification. No live runtime or database benchmarks are claimed.

## 01. Core principles and mental models

Monitoring asks whether known conditions are healthy; observability asks whether available evidence allows investigators to infer internal behavior, including unanticipated failures. Instrumentation produces evidence; collection moves it; analysis turns it into decisions. More telemetry is not automatically more observability. A useful signal has an owner, purpose, bounded cost, privacy classification and response action.

| Signal | Question | Banking example | Limitation |
|---|---|---|---|
| Metrics | How much, how often, how long? | Payment p99 and rejection ratio | Aggregation loses individual context |
| Logs | What happened? | Sanitized command outcome | Search cost and missing context |
| Traces | Where did one operation spend time? | API → SQL → event relay | Sampling and incomplete propagation |
| Profiles | Which code consumes resources? | CPU stacks or allocation hotspots | Collection overhead and sensitive stacks |
| Durable audit | Who authorized what? | Maker/checker and immutable receipt | Must not depend on sampled telemetry |
| Reconciliation | Did business effects agree? | Per-account ledger movement | Requires authoritative evidence |

A trace marked successful does not prove a payment settled. A failed HTTP request does not prove a rollback. A healthy process does not imply its queue is progressing. A dashboard showing zero errors may mean no traffic or failed ingestion. Treat missing evidence as unknown, not green.

```mermaid
flowchart LR
  U[Customer] --> A[API]
  A --> D[(SQL authoritative state)]
  D --> W[Outbox worker]
  W --> B[Broker]
  B --> P[Projection]
  A --> T[Telemetry pipeline]
  W --> T
  P --> T
  D --> R[Reconciliation]
  T --> O[Operator]
  R --> O
```

### Reliability vocabulary

SLI is a measured indicator with an explicit numerator, denominator, scope, window and exclusions. SLO is a target for that indicator. SLA is a contractual commitment with defined remedies and terms. An internal SLO should normally provide headroom above the SLA. Distinguish request availability from durable acceptance, settlement timeliness and financial integrity. Financial correctness is an invariant, not permission to lose a fraction of transactions.

RED: rate, errors, duration for request-oriented services. USE: utilization, saturation, errors for resources (CPU, memory, connection pools, disks). Golden signals: latency, traffic, errors, saturation. Use all three lenses: a slow API can have normal CPU but saturated SQL connections.

### Distributed evidence contract

Each hop has its own owner and failure mode. For an accepted payment define a durable operation ID, an immutable request fingerprint, the event ID, producer commit position (if supported), external provider reference and consumer receipt. Correlation ID groups related work; causation ID points to the triggering event; trace ID identifies a diagnostic execution graph; span ID identifies one observed operation. A retry can have a new trace ID but must preserve the business identity. A replay can legitimately produce multiple trace graphs for one fact. Never use trace identifiers as the uniqueness constraint.

| Boundary | Observable indicator | Authoritative evidence |
|---|---|---|
| Gateway | offered requests, status, latency, shed rate | authenticated request acceptance contract |
| Payment API | attempt outcomes, SQL latency | receipt and signed postings |
| Relay | oldest unpublished age, publish attempts | outbox and broker confirmation |
| Consumer | lag, redelivery, handler duration | inbox and local committed effect |
| Settlement | unresolved duration and counts | provider status and independent statement |
| Regional recovery | replica lag and failover duration | fenced ownership epoch and reconciled history |

Use a distinct outcome for unknown commitment. A 503 after dispatch is not a business rejection. Trace sampling is never the retention policy for required financial evidence. Maintain a durable, access-controlled mapping of operation to provider reference; include a pseudonymous operation reference in restricted diagnostic logs only when justified. Metrics must remain low-cardinality.


## 02. Architecture and internal mechanisms

### 2.1 Signal pipeline and ownership

```mermaid
flowchart LR
  A[ASP.NET Core SDK] -->|OTLP| C[Collector receiver]
  W[Worker SDK] --> C
  C --> M[Memory limiter]
  M --> F[Approved filters]
  F --> S[Trace sampling]
  S --> B[Batch and export]
  B --> T[Trace store]
  F --> P[Metrics backend]
  F --> L[Log backend]
  T --> G[Grafana or APM]
  P --> G
  L --> G
```

OpenTelemetry is a vendor-neutral instrumentation and transport ecosystem, not a storage backend. OTLP uses gRPC or HTTP/protobuf; conventional ports are 4317 and 4318. Collector receivers accept signals, processors transform them, exporters send them, extensions add supporting functions. Each pipeline must explicitly reference components. Resource attributes identify service, environment, version and instance. Instrumentation scope identifies library. Span attributes describe an operation. Do not attach request identifiers to metric dimensions. Use TLS, authentication and bounded queues in production; keep diagnostics outside the financial commit path.

### 2.2 Structured logging

Use `ILogger<T>` as the application contract. Message templates preserve named properties; interpolation destroys useful structure and may allocate even when filtered. Use source-generated `LoggerMessage` methods on hot paths. Categories and levels: Trace/Debug for restricted diagnostics, Information for meaningful milestones, Warning for recoverable anomalies, Error for failed operations requiring attention, Critical for severe service/integrity incidents. Log exceptions once at the responsible boundary, and avoid raw exception messages when they can expose SQL or secrets. Serilog is an optional provider with structured sinks, enrichment and filtering; avoid exporting the same event through both Serilog and an OpenTelemetry provider unintentionally.

```csharp
internal static partial class PaymentLog
{
    [LoggerMessage(1001, LogLevel.Information,
        "Payment request completed with outcome {Outcome}")]
    internal static partial void Completed(ILogger logger, string outcome);
}
```

`BeginScope` attaches contextual fields to related events; confirm the selected provider includes scopes. Trace ID is an execution correlation identifier, not a request deduplication key, authorization credential or durable transaction ID. A business correlation ID may persist across retries and multiple traces; store it in protected business records, not every metric. Never log bearer tokens, cookies, PAN, passwords, connection strings, full payloads or unreviewed exception objects. Use allowlisted fields, masking/tokenization where appropriate, and verify actual exporter output. Hashing predictable customer identifiers is not anonymization.

### 2.3 Distributed tracing and propagation

`ActivitySource` creates activities (spans) when listeners request them; `StartActivity` can return null. `Activity.Current` flows through async execution context. A trace has a 16-byte trace ID, spans have 8-byte span IDs, parent relationships and optional links. W3C `traceparent` contains version, trace ID, parent span ID and flags; `tracestate` carries vendor information. Treat inbound context as untrusted diagnostic data; it cannot establish identity. Baggage is propagated metadata, can cross network boundaries and is not necessarily automatically recorded as span attributes. Allowlist only low-risk baggage, bound length, strip at external trust boundaries. Do not put tenant secrets or personal data in it.

```mermaid
sequenceDiagram
  participant C as Client
  participant A as API server span
  participant S as SQL client span
  participant W as Relay producer
  participant P as Consumer
  C->>A: traceparent
  A->>S: Execute database command
  S-->>A: Receipt
  A-->>C: Response
  Note over A,W: Persist approved propagation context with outbox
  W->>P: Message with trace context
  Note over P: Consumer span or linked span for independent processing
```

HTTP instrumentation normally injects/extracts context automatically. For a broker, explicitly use the configured propagator; persist only approved context and business correlation separately. On long-lived workflows or batches, start a new trace with links to causal contexts rather than creating indefinitely long traces. Retry spans should expose attempt count, not disguise duplicate financial effects. Clock skew can distort cross-host timelines; use monotonic timers for local durations, synchronized UTC for event timestamps.

### 2.4 Metrics instruments

| Instrument | Semantics | Example |
|---|---|---|
| Counter | Nonnegative increments, cumulative or delta export | Completed payment attempts |
| UpDownCounter | Signed changes | In-flight operations |
| Histogram | Distribution of observations | SQL or request duration in seconds |
| ObservableGauge | Current sampled value | Oldest pending job age |
| ObservableCounter | Observe monotonic cumulative source | Process bytes transmitted |

Use stable units, e.g. seconds and bytes, and consistent bounded labels (operation, outcome, region). Observable callbacks must be cheap and nonblocking: read an atomic snapshot, never query SQL from a callback. Export separate last-success timestamp and poll failure counter, so an old gauge cannot masquerade as fresh state. Histograms support aggregation across replicas when bucket boundaries align; never average p99s. Exemplars optionally associate individual observations with trace context; support depends on SDK, exporter, backend and sampling. A trace ID belongs in an exemplar, not a label.

Cardinality upper bound: product of label value counts. 20 routes × 5 statuses × 4 regions × 10 instances = 4,000 series per instrument before histogram buckets. A histogram with 12 finite buckets plus +Inf, sum and count may create 60,000 classic Prometheus series. Adding 100,000 customer IDs makes the design untenable. Use route templates rather than raw paths, fixed outcome vocabulary, bounded dependency names. Monitor actual series churn and backend limits.

### 2.5 Sampling and telemetry failure

Head sampling decides at trace start, usually parent-based ratio sampling. Tail sampling buffers traces and decides later using latency, error and attributes. It cannot restore spans already dropped at the head. Route all spans of a trace to the same tail sampler; size buffers for arrival rate × decision window and account for late spans. Metrics used for SLOs should not be derived from sampled traces unless statistically justified. Audit and financial receipt storage are separate unsampled durable obligations. Backpressure and exporter failure must be bounded; telemetry can be lost, and that loss itself must be measured via collector self-metrics and independent probes.

### 2.6 Health checks and probes

Liveness detects a stuck process; avoid dependency checks that cause cascading restarts. Readiness indicates whether the instance can serve its assigned traffic; use bounded essential dependency checks. Startup probes give initialization time before liveness takes effect. A Redis outage may be degraded readiness rather than unready if bounded origin fallback is safe. Distinguish accepting jobs from processing them; expose backlog age independently. Do not expose connection strings, exception details or infrastructure names in public health responses. Protect detailed endpoints and management ports.

### 2.7 Database and cache correlation

EF Core logging, diagnostic events and interceptors reveal command execution, not every database wait. `ToQueryString()` is for diagnostics and may not match the exact executed command. Keep sensitive data logging disabled. SQL client spans show elapsed dependency time including network and client overhead. Query Store retains aggregated runtime statistics and compiled plans, not individual trace IDs or universally actual plans. DMVs show current/cumulative state with reset boundaries; Extended Events capture targeted events. Correlate UTC interval, stable operation tag, database, query hash/plan hash where available, client connection ID and session evidence. Do not inject a unique trace ID into SQL text: it can fragment query/plan identities. For exact execution correlation, use carefully scoped session context or connection/session identifiers plus timestamps; pooled connection reuse must be handled and tested. Redis latency includes serialization, client queue and network; server slowlog measures execution, not network time.

### 2.8 Cross-boundary trace topology and causal diagnosis

```mermaid
sequenceDiagram
 participant G as Gateway
 participant A as Payment API
 participant S as Source SQL
 participant R as Relay
 participant B as Broker
 participant C as Consumer
 participant D as Consumer SQL
 G->>A: HTTP traceparent, request identity
 A->>S: Commit receipt + outbox
 S-->>A: Durable result
 A-->>G: Response (may be lost)
 R->>S: Read pending event and recorded context
 R->>B: Publish immutable event, producer span context
 B->>C: Deliver (possibly repeatedly)
 C->>D: Inbox + effect transaction
 D-->>C: Commit
 C-->>B: Acknowledge
```

An HTTP/gRPC call normally creates a client span and a server span with a remote parent. A delayed message, batch or fan-in is often better represented by a new consumer trace with links to originating spans. For a single message, a parent-child relationship may also be appropriate under the applicable messaging semantic conventions. A link does not inherit sampling decisions. Preserve the creation context separately from delivery attempt context; do not overwrite the immutable event identity. Batch links must be bounded; store omitted counts, not thousands of arbitrary attributes. A workflow engine replay must not emit a fresh business success log for every replayed decision. Record actual activity attempts and use replay-aware instrumentation for decision logic.

W3C traceparent version 00 has four hexadecimal fields: version (2), trace ID (32), parent ID (16), flags (2). All-zero trace or span IDs are invalid. Tracestate is vendor metadata, not an authorization channel. Baggage propagates user-defined values but is not automatically a span attribute; allowlist at each trust boundary, never propagate credentials or account details. Treat external sampling flags as untrusted resource hints. Use framework propagation for HTTP and gRPC; for messaging use explicit metadata injection/extraction, not ambient context that may leak between concurrent consumers.

### 2.9 Critical path versus summed span time

```mermaid
flowchart LR
 A[Gateway 15 ms] --> B[API setup 10 ms]
 B --> C[Risk 80 ms]
 B --> D[Profile 30 ms]
 C --> E[Join 5 ms]
 D --> E
 E --> F[SQL 40 ms]
 F --> G[Response 10 ms]
```

Under the illustrated dependencies the critical path is 15+10+max(80,30)+5+40+10 = 160 ms; summing both parallel branches gives 190 ms, which is work, not latency. Inclusive span duration includes nested work, and overlapping children must be unioned before subtracting from parent duration. Even exclusive span time is not necessarily CPU time: it includes waiting, scheduling and uninstrumented activity. Cross-host wall clocks can skew. Use local monotonic elapsed measurements and causal relationships; do not silently shift timestamps to fabricate a precise causal ordering. Asynchronous follow-up outside the response path belongs to an acceptance-to-settlement latency SLI, not synchronous HTTP latency.

A dependency map is a sampled observation of calls, not a complete inventory. Compare it with deployment configuration and network policy. A missing edge may mean missing instrumentation, unsampled traffic, zero traffic or a failed dependency. Identify a hypothesis, predicted signal, counterexample and controlled verification before claiming a root cause.

### 2.10 Collector failure domains and tail sampling

```mermaid
flowchart LR
 A[SDK bounded buffer] --> B[Node agent]
 B --> C[Trace ID affinity router]
 C --> D[Gateway sampler A]
 C --> E[Gateway sampler B]
 D --> F[Durable exporter queue]
 E --> F
 F --> G[Trace backend]
 B --> H[Unsampled metrics pipeline]
 H --> I[Metrics backend]
 J[Independent synthetic probe] --> K[External alert channel]
```

Head sampling makes an early decision, reducing network and collector costs, but cannot select errors that have not happened yet. Tail sampling buffers spans and evaluates completed or sufficiently observed traces; late spans, restarts and incomplete traces create bias. Route all spans for a trace to the same sampling instance, including across scaled gateways. Membership changes can redistribute in-flight traces. A tail sampler cannot recover spans dropped by SDK head sampling. Keep metrics used for SLOs independent of sampled traces. Use sampling-aware counts for trace-derived estimates only when inclusion probabilities are known; error-biased traces are not a random population.

Collector memory limiter, bounded sending queue, retry backoff, persistent file storage and independent self-monitoring reduce loss but do not guarantee delivery. Queue persistence does not persist all in-flight tail sampling state. Separate metrics and log pipelines where their throughput or failure budgets differ. Do not make payment readiness depend on collector reachability. Define overload policy: retain essential bounded operational counters and required audit separately, reduce verbose traces/logs, alert on telemetry drops. Use tenant-aware access, TLS, resource limits and controlled upgrades. See [Collector resiliency](https://opentelemetry.io/docs/collector/resiliency/) and [tail sampling processor](https://github.com/open-telemetry/opentelemetry-collector-contrib/tree/main/processor/tailsamplingprocessor).

### 2.11 Profiles and exemplars

A profile samples stacks or allocations over a period; it answers where CPU time, blocking or memory allocation concentrates. Compare profiles for the same workload and version; sampling is not exact accounting. A flame graph width denotes samples, not elapsed chronology. Continuous profiling requires approved overhead, access controls and retention. OpenTelemetry profile support and backend interoperability vary by release; do not assume every OTLP pipeline accepts profiles. Exemplars associate selected metric observations with trace/span references when supported by SDK, exporter and backend. They are navigation aids, not all observations. Verify exemplars survive translation to Prometheus/OpenMetrics and that linked traces are retained; never use trace ID as a normal metric label.


## 03. Capability comparison matrices

| Technology | Role | Strength | Caution |
|---|---|---|---|
| ILogger | Logging abstraction | Framework integration | Provider-dependent fields |
| Serilog | Structured logging provider | Sinks and enrichment | Duplicate export, sink backpressure |
| OpenTelemetry SDK | Instrumentation | Portable signals | Version and semantic convention changes |
| Collector | Routing and processing | Central policy | Capacity, queue loss, security |
| Azure Monitor/Application Insights | Managed APM | Azure integration and KQL | Ingestion cost, sampling configuration |
| Prometheus | Time-series metrics | Pull model and PromQL | Cardinality, retention and HA |
| Grafana | Visualization/alerting | Multi-source dashboards | Not inherently a telemetry store |
| Jaeger/Tempo | Trace storage/query | Distributed timelines | Retention and sampling |
| Query Store | SQL query history | Plan regression evidence | Aggregated intervals |
| DMVs | SQL runtime state | Blocking/wait diagnosis | Reset and permission scope |
| Extended Events | Targeted database events | Deadlocks, errors, durations | Sensitive payload and overhead |
| dotnet-trace / profiler | Runtime stack evidence | CPU/allocation diagnosis | Sampling bias and overhead |

| Workload | Primary SLI | Supporting signal | Durable evidence |
|---|---|---|---|
| Payment API | eligible successful responses / eligible requests | SQL p99, errors, pool wait | Request receipt |
| Settlement | completed by cutoff / required items | backlog age, retries | frozen manifest and journal |
| CQRS | applied source position lag and freshness | checkpoint, gaps | inbox + checkpoint |
| Outbox | oldest unsent age | claim/retry rate | outbox records |
| Redis | hit ratio, latency, availability | evictions, memory | SQL source |
| Security | audit ingestion freshness | denied attempts by category | protected audit |

### Distributed backend selection

| Tool | Primary role | Design considerations |
|---|---|---|
| Prometheus | Metrics collection and PromQL | Counter resets, histogram buckets, retention, remote write |
| Grafana | Visualization and alerting | Access control, datasource isolation, provisioned dashboards |
| Jaeger | Distributed trace search | Storage backend and retention sizing |
| Tempo | Trace storage and search | Object storage, ingestion capacity, TraceQL and exemplars |
| Loki | Log aggregation | Low-cardinality stream labels; structured metadata for IDs |
| Azure Monitor / Application Insights | Managed APM, logs and metrics | Workspace access, ingestion cost, sampling and regional policy |
| OpenTelemetry Collector | Signal processing and routing | Queue limits, trace affinity, exporter failure, config rollout |
| SQL Query Store / DMVs | Database workload and runtime evidence | Plan history vs instantaneous snapshots; permissions |
| Redis INFO / SLOWLOG | Cache engine evidence | Slowlog excludes network/client queue delay |

Choose a supported backend combination, not all tools by default. Grafana is a UI, not a replacement for a durable trace store. Keep resource attributes consistent across all signals (`service.name`, `service.version`, deployment environment, instance identity); avoid aggregating production and test by accident. For managed Azure deployments select one approved SDK/distro path and avoid double instrumentation/export.


## 04. Decision trees and selection criteria

```mermaid
flowchart TD
  A[Observed symptom] --> B{Business integrity at risk?}
  B -->|Yes| C[Contain writes and reconcile]
  B -->|No| D{User-facing SLI failing?}
  D -->|Yes| E[Inspect RED and traces]
  D -->|No| F[Inspect USE and pipeline health]
  E --> G{SQL dependency slow?}
  G -->|Yes| H[DMVs then Query Store and targeted XE]
  G -->|No| I[Runtime stacks and downstream spans]
  F --> J[Check queue age and saturation]
```

Selection rules: start with built-in framework instrumentation and low-cardinality business metrics. Add custom spans only where they answer a diagnostic question. Adopt a collector when central routing, tail sampling, redaction or multiple backends justify it. Choose managed APM when operational simplicity and organizational controls outweigh portability/cost concerns; choose self-managed components when skills and capacity exist. Never use telemetry as a substitute for authorization or financial reconciliation. Every alert must have an owner, action, severity and tested runbook. Prefer symptoms for paging, causes for diagnosis.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and deterministic database

Use isolated local SQL Server 2022 and Redis, .NET 10 SDK, a collector and an OTLP-compatible backend. Keep credentials in user secrets/environment variables. Create a new database only on a disposable instance; do not run against production. Use trusted TLS certificates outside local development. Pin approved versions of packages; the commands below intentionally do not invent current patch numbers.

```bash
dotnet new web -n ObsLab -f net10.0
cd ObsLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.0.*'
dotnet add package OpenTelemetry.Extensions.Hosting
dotnet add package OpenTelemetry.Instrumentation.AspNetCore
dotnet add package OpenTelemetry.Instrumentation.Http
dotnet add package OpenTelemetry.Instrumentation.SqlClient
dotnet add package OpenTelemetry.Exporter.OpenTelemetryProtocol
dotnet add package StackExchange.Redis
dotnet restore --use-lock-file
```

SqlClient instrumentation package maturity/version varies; verify compatibility. Lock resolved versions before reproducible builds (`dotnet restore --locked-mode`).

```sql
CREATE DATABASE DistributedObsDecisionLab;
GO
ALTER DATABASE DistributedObsDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE DistributedObsDecisionLab SET QUERY_STORE = ON;
GO
USE DistributedObsDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 PRIMARY KEY(TenantId,RequestId),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account,
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account);
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,RequestId,AccountId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt,
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account);
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL,
 UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt);
CREATE INDEX IX_Outbox_Pending ON dbo.Outbox(CreatedUtc) WHERE SentUtc IS NULL;
CREATE TABLE dbo.ProjectionProgress(
 PartitionId int PRIMARY KEY, SourcePosition bigint NOT NULL,
 AppliedPosition bigint NOT NULL, LastAppliedUtc datetime2 NOT NULL,
 CHECK(AppliedPosition>=0 AND SourcePosition>=AppliedPosition));
INSERT dbo.Account VALUES(1,1,100000,100000),(1,2,50000,50000),
 (2,1,100000,100000),(2,2,50000,50000);
INSERT dbo.ProjectionProgress VALUES(1,0,0,SYSUTCDATETIME());
GO
```

### Lab B — Transaction-owning financial operation

The procedure is intentionally narrow: two existing accounts, SGD minor units, no external settlement. Request identity is tenant-scoped; a production API must also establish actor entitlements and scope receipt visibility. Use a database role with EXECUTE only for mutation. Failure injection is for DBA-controlled lab calls only; remove it from production procedure. `sp_getapplock` serializes identical requests; ordered account locks reduce opposing transfer deadlocks. No Redis or telemetry call is inside the transaction.

```sql
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,
 @DestinationId int,@AmountMinor bigint,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)<>0 THROW 51000,'Procedure owns transaction',1;
 IF @TenantId IS NULL OR @RequestId IS NULL OR @SourceId IS NULL
 OR @DestinationId IS NULL OR @AmountMinor IS NULL
 OR @AmountMinor<=0 OR @SourceId=@DestinationId
 THROW 51001,'Invalid instruction',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lock int,@resource nvarchar(255)=CONCAT('transfer:',@TenantId,':',@RequestId);
  EXEC @lock=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
   @LockOwner='Transaction',@LockTimeout=5000;
  IF @lock<0 THROW 51002,'Request lock unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
     AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request conflict',1;
   COMMIT; SELECT CAST(1 AS bit) AS Replayed; RETURN;
  END;
  DECLARE @lo int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
   @hi int=IIF(@SourceId<@DestinationId,@DestinationId,@SourceId), @v bigint;
  SELECT @v=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@lo;
  IF @@ROWCOUNT<>1 THROW 51004,'Account not found',1;
  SELECT @v=BalanceMinor FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
   WHERE TenantId=@TenantId AND AccountId=@hi;
  IF @@ROWCOUNT<>1 THROW 51004,'Account not found',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @InjectFailure=1 THROW 51006,'Lab rollback',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
   WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,AmountMinor)
   VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.Posting VALUES(@TenantId,@RequestId,@SourceId,-@AmountMinor),
   (@TenantId,@RequestId,@DestinationId,@AmountMinor);
  INSERT dbo.Outbox(EventId,TenantId,RequestId) VALUES(NEWID(),@TenantId,@RequestId);
  COMMIT;
  SELECT CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

### Lab C — Instrumented ASP.NET Core API

The following core single-project example is deliberately loopback-only with fixed tenant 1 and no production authentication. Never expose it publicly. Backend Guide 16 supplies the real identity and resource policy boundary. Replace Program.cs with the following; set `ConnectionStrings__Bank` and `OTEL_EXPORTER_OTLP_ENDPOINT` (e.g. http://localhost:4317). No sensitive command parameter logging. Provider defaults should be inspected before production use.

```csharp
using System.Data;
using System.Diagnostics;
using System.Diagnostics.Metrics;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Diagnostics.HealthChecks;
using OpenTelemetry.Logs;
using OpenTelemetry.Metrics;
using OpenTelemetry.Resources;
using OpenTelemetry.Trace;

var builder = WebApplication.CreateBuilder(args);
var cs = builder.Configuration.GetConnectionString("Bank")
    ?? throw new InvalidOperationException("Bank connection required");
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(cs));
builder.Services.AddSingleton<Signals>();
builder.Services.AddHostedService<BacklogPoller>();
builder.Services.AddHealthChecks().AddCheck<SqlReady>("sql", tags: ["ready"]);
builder.Services.AddProblemDetails();
builder.Logging.ClearProviders();
builder.Logging.AddJsonConsole(o => o.IncludeScopes = true);
builder.Logging.AddOpenTelemetry(o => {
    o.SetResourceBuilder(ResourceBuilder.CreateDefault().AddService("bank-obs-lab"));
    o.IncludeScopes = true;
    o.IncludeFormattedMessage = false;
    o.AddOtlpExporter();
});
builder.Services.AddOpenTelemetry()
    .ConfigureResource(r => r.AddService("bank-obs-lab", serviceVersion: "1.0.0"))
    .WithTracing(t => t.AddSource(Signals.Name)
        .SetSampler(new ParentBasedSampler(new AlwaysOnSampler()))
        .AddAspNetCoreInstrumentation().AddHttpClientInstrumentation()
        .AddSqlClientInstrumentation().AddOtlpExporter())
    .WithMetrics(m => m.AddMeter(Signals.Name)
        .AddMeter("Microsoft.AspNetCore.Hosting", "System.Runtime")
        .AddView("bank.payment.duration", new ExplicitBucketHistogramConfiguration {
            Boundaries = [0.005,0.01,0.025,0.05,0.1,0.25,0.5,1,2,5] })
        .AddOtlpExporter());
var app = builder.Build();
app.UseExceptionHandler();
app.MapHealthChecks("/live", new() { Predicate = _ => false });
app.MapHealthChecks("/ready", new() { Predicate = r => r.Tags.Contains("ready") });
app.MapPost("/transfers", async (Transfer input, Signals s,
    ILogger<Program> log, CancellationToken ct) => {
    using var span = s.Source.StartActivity("payment.post");
    var start = Stopwatch.GetTimestamp();
    var outcome = "unexpected";
    try {
        if (input.RequestId == Guid.Empty || input.AmountMinor <= 0 ||
            input.SourceId == input.DestinationId) {
            outcome = "invalid"; return Results.BadRequest(new { code = "payment.invalid" });
        }
        await using var conn = new SqlConnection(cs);
        await conn.OpenAsync(ct);
        await using var cmd = new SqlCommand("dbo.PostTransfer", conn) {
            CommandType = CommandType.StoredProcedure, CommandTimeout = 10 };
        cmd.Parameters.Add("@TenantId", SqlDbType.Int).Value = 1;
        cmd.Parameters.Add("@RequestId", SqlDbType.UniqueIdentifier).Value = input.RequestId;
        cmd.Parameters.Add("@SourceId", SqlDbType.Int).Value = input.SourceId;
        cmd.Parameters.Add("@DestinationId", SqlDbType.Int).Value = input.DestinationId;
        cmd.Parameters.Add("@AmountMinor", SqlDbType.BigInt).Value = input.AmountMinor;
        var replay = (bool)(await cmd.ExecuteScalarAsync(ct))!;
        outcome = replay ? "replayed" : "committed";
        return Results.Ok(new { input.RequestId, Replayed = replay });
    } catch (SqlException ex) when (ex.Number is 51003 or 51005 or 51004) {
        outcome = ex.Number switch { 51003 => "conflict", 51005 => "funds", _ => "not_found" };
        return Results.Conflict(new { code = "payment." + outcome });
    } catch (OperationCanceledException) when (ct.IsCancellationRequested) {
        outcome = "cancelled_unknown"; throw;
    } catch (SqlException) {
        outcome = "unknown";
        span?.SetStatus(ActivityStatusCode.Error);
        return Results.Problem(statusCode: 503, title: "Outcome not established",
            extensions: new Dictionary<string,object?> { ["code"] = "payment.outcome_unknown" });
    } finally {
        span?.SetTag("bank.outcome", outcome);
        s.Attempts.Add(1, new KeyValuePair<string,object?>("outcome",outcome));
        s.Duration.Record(Stopwatch.GetElapsedTime(start).TotalSeconds,
            new KeyValuePair<string,object?>("outcome",outcome));
        log.LogInformation("Transfer attempt outcome {Outcome}", outcome);
    }
});
app.MapGet("/receipts/{id:guid}", async (Guid id, IDbContextFactory<BankDb> factory, CancellationToken ct) => {
    await using var db = await factory.CreateDbContextAsync(ct);
    var receipt = await db.Receipts.AsNoTracking().TagWith("obs.receipt.v1")
        .Where(r => r.TenantId == 1 && r.RequestId == id)
        .Select(r => new { r.RequestId, r.AmountMinor }).SingleOrDefaultAsync(ct);
    return receipt is null ? Results.NotFound() : Results.Ok(receipt);
});
app.Run("http://127.0.0.1:5080");

record Transfer(Guid RequestId, int SourceId, int DestinationId, long AmountMinor);
sealed class ReceiptRow {
    public int TenantId {get;set;} public Guid RequestId {get;set;}
    public long AmountMinor {get;set;}
}
sealed class BankDb(DbContextOptions<BankDb> options) : DbContext(options) {
    public DbSet<ReceiptRow> Receipts => Set<ReceiptRow>();
    protected override void OnModelCreating(ModelBuilder b) {
        b.Entity<ReceiptRow>().ToTable("Receipt").HasKey(x => new {x.TenantId,x.RequestId});
    }
}
sealed class Signals : IDisposable {
    public const string Name = "Bank.Observability";
    public ActivitySource Source {get;} = new(Name);
    private readonly Meter meter = new(Name);
    public Counter<long> Attempts {get;}
    public Counter<long> PollErrors {get;}
    public Histogram<double> Duration {get;}
    private long oldestBits, pending, lastSuccess;
    public Signals() {
        Attempts = meter.CreateCounter<long>("bank.payment.attempts");
        PollErrors = meter.CreateCounter<long>("bank.poll.errors");
        Duration = meter.CreateHistogram<double>("bank.payment.duration", "s");
        meter.CreateObservableGauge("bank.outbox.pending", () => Interlocked.Read(ref pending));
        meter.CreateObservableGauge("bank.outbox.oldest_age", () => BitConverter.Int64BitsToDouble(Interlocked.Read(ref oldestBits)), "s");
        meter.CreateObservableGauge("bank.poll.last_success", () => Interlocked.Read(ref lastSuccess), "s");
    }
    public void Observe(long count,double age) {
        Interlocked.Exchange(ref pending,count);
        Interlocked.Exchange(ref oldestBits,BitConverter.DoubleToInt64Bits(age));
        Interlocked.Exchange(ref lastSuccess,DateTimeOffset.UtcNow.ToUnixTimeSeconds());
    }
    public void Dispose() { Source.Dispose(); meter.Dispose(); }
}
sealed class BacklogPoller(IConfiguration cfg, Signals s, ILogger<BacklogPoller> log) : BackgroundService {
    protected override async Task ExecuteAsync(CancellationToken stoppingToken) {
        using var timer = new PeriodicTimer(TimeSpan.FromSeconds(10));
        do {
            try {
                await using var c = new SqlConnection(cfg.GetConnectionString("Bank"));
                await c.OpenAsync(stoppingToken);
                await using var cmd = new SqlCommand("SELECT COUNT_BIG(*), COALESCE(DATEDIFF_BIG(second,MIN(CreatedUtc),SYSUTCDATETIME()),0) FROM dbo.Outbox WHERE SentUtc IS NULL",c) {CommandTimeout=3};
                await using var r = await cmd.ExecuteReaderAsync(stoppingToken);
                await r.ReadAsync(stoppingToken);
                s.Observe(r.GetInt64(0),Math.Max(0,r.GetInt64(1)));
            } catch (OperationCanceledException) when (stoppingToken.IsCancellationRequested) {break;}
              catch (Exception) {s.PollErrors.Add(1); log.LogWarning("Backlog poll failed");}
        } while (await timer.WaitForNextTickAsync(stoppingToken));
    }
}
sealed class SqlReady(IConfiguration cfg) : IHealthCheck {
    public async Task<HealthCheckResult> CheckHealthAsync(HealthCheckContext context, CancellationToken cancellationToken = default) {
        using var timeout = CancellationTokenSource.CreateLinkedTokenSource(cancellationToken);
        timeout.CancelAfter(TimeSpan.FromSeconds(2));
        try {
            await using var c = new SqlConnection(cfg.GetConnectionString("Bank"));
            await c.OpenAsync(timeout.Token);
            await using var cmd = new SqlCommand("SELECT 1",c) {CommandTimeout=1};
            await cmd.ExecuteScalarAsync(timeout.Token);
            return HealthCheckResult.Healthy();
        } catch {return HealthCheckResult.Unhealthy("Essential dependency unavailable");}
    }
}
```

Use `curl` to submit identical request twice; verify the same receipt and only two postings. A missing receipt after a timeout is not proof of rollback if the first request is still in progress; safe replay uses the original key. HTTP metrics count attempts, not unique posted transfers. The poller snapshots are independent gauges, not atomic multi-field state; for coherent dashboards publish an immutable snapshot via Volatile.Read/Write. SQL readiness only proves a trivial query, not settlement readiness. Redis is an optional lab extension, not needed for the core API.

### Lab D — Collector, Prometheus and Grafana

Run a pinned compatible OpenTelemetry Collector distribution with the following local configuration. Bind host ports to loopback only. The debug exporter is for synthetic data, never production sensitive traffic. The Prometheus exporter exposes metrics for scraping; traces and logs need separate storage in a real deployment.

```yaml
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
    limit_mib: 256
    spike_limit_mib: 64
  batch: {}
exporters:
  debug:
    verbosity: basic
  prometheus:
    endpoint: 0.0.0.0:9464
service:
  pipelines:
    traces:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
    metrics:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [prometheus]
    logs:
      receivers: [otlp]
      processors: [memory_limiter, batch]
      exporters: [debug]
```

Example Prometheus scrape configuration (assuming service DNS in a private container network):

```yaml
global:
  scrape_interval: 15s
scrape_configs:
  - job_name: bank-collector
    static_configs:
      - targets: ['collector:9464']
```

In Grafana configure Prometheus as a data source. Verify exported names and label normalization at `/metrics`; the following names assume classic Prometheus translation of the custom instruments. Backend versions can differ.

```promql
sum(rate(bank_payment_attempts_total[5m])) by (outcome)
histogram_quantile(0.99, sum by (le) (rate(bank_payment_duration_seconds_bucket[5m])))
max(bank_outbox_oldest_age_seconds)
time() - max(bank_poll_last_success_seconds)
```

Create panels for rate, error ratio, p50/p95/p99, pending count, oldest pending age and sample freshness. Add `up` and absent-series alerts. Multiple replicas observing the same global SQL backlog must not be summed. Use max for worst age, and isolate by database/environment when appropriate. A count of zero with missing poll freshness is unknown.

For traces, replace debug with an approved OTLP trace backend exporter. For logs, choose a backend with restricted access and retention. For production, add an allowlisted attribute policy and TLS/mTLS, authenticated endpoints, exporter queues and bounded retry. Collector queues are not an audit log. A persistent sending queue can reduce loss but does not guarantee end-to-end delivery.

### Lab E — Logging, propagation, Azure Monitor and sampling

Serilog alternative (add Serilog.AspNetCore, Serilog.Sinks.Console, Serilog.Formatting.Compact as compatible pinned packages):

```csharp
// Alternative host setup, not in addition to the existing logging pipeline.
builder.Host.UseSerilog((context, services, config) => config
    .MinimumLevel.Information()
    .Enrich.FromLogContext()
    .WriteTo.Console(new Serilog.Formatting.Compact.CompactJsonFormatter()));
```

With the corresponding `using Serilog;`, use the same `ILogger<T>` application abstraction. Inspect emitted structured JSON and trace correlation; add explicit safe enrichment if the sink does not provide it. Do not enable automatic request-body or arbitrary header logging. Never attach exception objects to unrestricted telemetry sinks.

For Azure Monitor, choose the currently supported Azure Monitor OpenTelemetry distro documented by Microsoft, configure its connection string using environment configuration, and replace equivalent OTLP registrations rather than duplicating instrumentation. The established `Azure.Monitor.OpenTelemetry.AspNetCore` distribution supports `AddOpenTelemetry().UseAzureMonitor()` (namespace `Azure.Monitor.OpenTelemetry.AspNetCore`). Check the current Microsoft guidance for migration to newer distro packages and capabilities. Use a nonproduction resource and inspect dependencies, requests, traces and metrics. Example workspace-based Application Insights KQL (schema differs for classic resources):

```kusto
AppRequests
| where TimeGenerated > ago(30m)
| summarize Requests=sum(ItemCount),
    Failures=sumif(ItemCount, Success == false),
    P95=percentile(DurationMs,95) by Name, bin(TimeGenerated,5m)
```

The percentile above describes recorded observations; it is not necessarily an unbiased all-request percentile under sampling. For a trace already selected in the UI:

```kusto
union AppRequests, AppDependencies, AppTraces
| where TimeGenerated > ago(1h)
| where OperationId == '<approved trace id>'
| order by TimeGenerated asc
```

Compare sampling approaches on a synthetic workload. Change the application sampler to `new ParentBasedSampler(new TraceIdRatioBasedSampler(0.1))` for head sampling. For tail sampling restore AlwaysOn root sampling and use a contrib collector with this trace processor before batch:

```yaml
tail_sampling:
  decision_wait: 15s
  num_traces: 20000
  expected_new_traces_per_sec: 500
  policies:
    - name: errors
      type: status_code
      status_code: {status_codes: [ERROR]}
    - name: slow
      type: latency
      latency: {threshold_ms: 1000}
    - name: baseline
      type: probabilistic
      probabilistic: {sampling_percentage: 5}
```

Add the processor under `processors` and reference it in the traces pipeline only. Test whether relevant errors actually set span status; a business rejection need not be a technical error. Policies retain matching traces under ordinary OR policy semantics; validate exact behavior against the deployed collector. With multiple collectors, route spans by trace ID before tail sampling. Verify late-span behavior and memory limits. Test propagation using an inbound synthetic traceparent and two HTTP services; ensure both share trace ID but have distinct spans. For broker propagation use `Propagators.DefaultTextMapPropagator.Inject/Extract` with `PropagationContext` and a carrier dictionary, validated headers, and `ActivitySource.StartActivity` with the extracted parent context. For delayed work, consider `ActivityLink` instead. Do not propagate arbitrary baggage.

### Lab F — SQL Server execution-plan correlation

Run this on the isolated database with an operator account. Query Store runtime stats are aggregated by plan and interval; aggregate weighted by execution count, not average-of-averages. Durations below are microseconds converted to milliseconds.

```sql
SELECT TOP (20) q.query_id,p.plan_id,
 SUM(rs.count_executions) AS executions,
 SUM(CONVERT(float,rs.avg_duration)*rs.count_executions)/
 NULLIF(SUM(rs.count_executions),0)/1000 AS weighted_avg_ms,
 MAX(rs.max_duration)/1000.0 AS max_ms
FROM sys.query_store_query_text t
JOIN sys.query_store_query q ON q.query_text_id=t.query_text_id
JOIN sys.query_store_plan p ON p.query_id=q.query_id
JOIN sys.query_store_runtime_stats rs ON rs.plan_id=p.plan_id
JOIN sys.query_store_runtime_stats_interval i
 ON i.runtime_stats_interval_id=rs.runtime_stats_interval_id
WHERE t.query_sql_text LIKE N'%obs.receipt.v1%'
 AND i.end_time>DATEADD(hour,-1,SYSUTCDATETIME())
 AND rs.execution_type=0
GROUP BY q.query_id,p.plan_id
ORDER BY weighted_avg_ms DESC;

SELECT r.session_id,r.blocking_session_id,r.wait_type,r.wait_time,
 r.cpu_time,r.total_elapsed_time,r.logical_reads,r.query_hash,r.query_plan_hash
FROM sys.dm_exec_requests r
WHERE r.database_id=DB_ID() AND r.session_id<>@@SPID;

SELECT plan_id,query_plan FROM sys.query_store_plan WHERE query_id=1; -- replace ID
```

Query Store interval overlap is not exact request-level filtering; use finer windows or targeted XE when needed. Current requests may disappear before polling. SQL Server 2022 server-level DMVs may require VIEW SERVER PERFORMANCE STATE; use least privilege and separate operator identity. Wait statistics are cumulative and must be compared as deltas across a known uptime/reset interval. `LCK_M_*` suggests blocking, `WRITELOG` log flush waits, `PAGEIOLATCH_*` page-read I/O, `SOS_SCHEDULER_YIELD` CPU scheduling pressure, `RESOURCE_SEMAPHORE` memory grants, `THREADPOOL` worker pressure. No single wait proves root cause.

Before/after exercise:

```sql
SET STATISTICS IO,TIME ON;
SELECT RequestId,AmountMinor,CreatedUtc FROM dbo.Receipt
WHERE TenantId=1 ORDER BY CreatedUtc DESC,RequestId DESC OFFSET 0 ROWS FETCH NEXT 20 ROWS ONLY;
CREATE INDEX IX_Receipt_Recent ON dbo.Receipt(TenantId,CreatedUtc DESC,RequestId DESC)
 INCLUDE(AmountMinor);
SELECT RequestId,AmountMinor,CreatedUtc FROM dbo.Receipt
WHERE TenantId=1 ORDER BY CreatedUtc DESC,RequestId DESC OFFSET 0 ROWS FETCH NEXT 20 ROWS ONLY;
SET STATISTICS IO,TIME OFF;
```

Seed many synthetic valid transfers in a disposable instance first; tiny fixtures may favor scans. Capture actual execution plans in SSMS, compare estimates vs actual rows, logical reads, CPU, elapsed time, sort/spill and memory grant. Candidate improvement: ordered covering access instead of sort/lookup, not guaranteed. Record added index write and log costs. Never clear server caches in shared environments. Query Store plan forcing is a reversible mitigation, not a substitute for root cause analysis; verify force success and rollback.

Targeted Extended Events example for a disposable instance; use an approved writable SQL Server path if switching to event_file. Ring buffer is bounded and can lose/truncate data.

```sql
CREATE EVENT SESSION ObsLabDeadlocks ON SERVER
ADD EVENT sqlserver.xml_deadlock_report
ADD TARGET package0.ring_buffer;
ALTER EVENT SESSION ObsLabDeadlocks ON SERVER STATE=START;
SELECT CAST(t.target_data AS xml) FROM sys.dm_xe_session_targets t
JOIN sys.dm_xe_sessions s ON s.address=t.event_session_address
WHERE s.name='ObsLabDeadlocks';
-- After the exercise:
-- ALTER EVENT SESSION ObsLabDeadlocks ON SERVER STATE=STOP;
-- DROP EVENT SESSION ObsLabDeadlocks ON SERVER;
```

The built-in system_health session also commonly captures deadlock reports on SQL Server. Use narrow event predicates for duration/statement capture; plan capture can be expensive, so enable only for a controlled window. SQL text and plans can contain sensitive data. Exact trace-to-query mapping requires deliberate correlation instrumentation, not merely similar timestamps.

### Lab G — Redis and runtime diagnostics

Use a private lab Redis endpoint. Register a shared ConnectionMultiplexer, not one per request. Measure GET hit/miss/error and duration separately; a timeout is not a miss. Record connection failure/restoration categories without connection strings. Example diagnostic wrapper:

```csharp
// Using StackExchange.Redis and System.Diagnostics.Metrics
static async Task<RedisValue> ReadAsync(IDatabase cache, RedisKey key,
    Histogram<double> duration, Counter<long> reads)
{
    var started = Stopwatch.GetTimestamp();
    var outcome = "error";
    try {
        var value = await cache.StringGetAsync(key);
        outcome = value.IsNull ? "miss" : "hit";
        return value;
    } finally {
        reads.Add(1,new KeyValuePair<string,object?>("outcome",outcome));
        duration.Record(Stopwatch.GetElapsedTime(started).TotalSeconds);
    }
}
```

Use approved client timeout settings; stopping a caller's wait does not cancel already dispatched Redis work. Check `INFO stats`, `INFO memory`, `INFO replication`, `SLOWLOG GET 10`, `LATENCY DOCTOR` (where enabled and permitted). Slowlog arguments can contain confidential information; restrict collection. Do not use `MONITOR` continuously or `KEYS *` in production. Evaluate hit ratio as delta hits/(delta hits+delta misses); global server hits may mix unrelated workloads. Compare client-side latency to server-side execution, evictions, blocked clients, replication lag and connection restoration.

```bash
dotnet tool install --global dotnet-counters
dotnet tool install --global dotnet-stack
dotnet tool install --global dotnet-trace
dotnet-counters monitor --process-id <pid> --counters System.Runtime,Microsoft.AspNetCore.Hosting
dotnet-stack report --process-id <pid>
dotnet-trace collect --process-id <pid> --duration 00:00:30
```

Use a controlled runtime/tool version and permissions. Analyze CPU stacks, GC pauses, allocations, ThreadPool queue/thread count and lock contention. Profiles and dumps can expose sensitive data; capture on authorized hosts, protect artifacts, set retention. A profile with no sampled stack is not proof the code never ran. Compare baseline and injected sync-over-async on a nonfinancial synthetic endpoint; remove it after lab.

### Lab H — Background jobs, CQRS and outbox freshness

A worker should report claims, completions, retries, terminal failures, active work and duration. Record oldest eligible pending age, schedule lateness, lease expirations, poison job count and last successful run. Use fixed job type labels rather than job IDs. For settlement, the authoritative manifest determines missing jobs, including jobs that were never enqueued.

```sql
SELECT COUNT_BIG(*) AS pending,
 COALESCE(DATEDIFF_BIG(second,MIN(CreatedUtc),SYSUTCDATETIME()),0) AS oldest_seconds
FROM dbo.Outbox WHERE SentUtc IS NULL;
SELECT PartitionId,SourcePosition-AppliedPosition AS lag_events,
 DATEDIFF_BIG(second,LastAppliedUtc,SYSUTCDATETIME()) AS checkpoint_age_seconds
FROM dbo.ProjectionProgress;
```

Checkpoint age is not event processing lag when a partition is idle. Measure source heartbeat/watermark freshness and oldest unapplied event time, and distinguish source unavailable from zero lag. Partition positions need contiguous, commit-safe semantics; SQL IDENTITY allocation is not commit order. For lab-only simulation insert a source position of 100 and applied position of 80, then advance it to 100; check a 20-event lag returns to zero. Simulate a stalled outbox by leaving SentUtc null. The core lab intentionally does not run a broker or real projection. Do not mark events sent in production without a broker acknowledgement and verified lease ownership. Follow Backend Guides 09, 10 and 15 and Distributed Guides 06 and 15 for durable worker implementations.

```mermaid
flowchart LR
  S[Source watermark] --> Q[Gap and age calculation]
  C[Consumer checkpoint] --> Q
  Q --> A{Fresh enough?}
  A -->|No| W[Warn or reject stale read]
  A -->|Yes| R[Serve approved projection]
  Q --> D[Dashboard and alert]
```

### Lab I — Financial reconciliation and failure injection

Run after each isolated test. All rows returned by these exception queries require investigation. A zero-sum journal alone is insufficient: reconcile the specific account and request, missing outbox and duplicate effects.

```sql
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.AccountId)<>2 OR COALESCE(SUM(p.DeltaMinor),0)<>0
 OR SUM(CASE WHEN p.AccountId=r.SourceId AND p.DeltaMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.DestinationId AND p.DeltaMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId FROM dbo.Account a
LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.OpeningMinor,a.BalanceMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(p.DeltaMinor),0);
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r
LEFT JOIN dbo.Outbox o ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId
WHERE o.EventId IS NULL;
```

Two-session lab (reset fixture or use a fresh database): A and B execute the same instruction with different request keys and each debits 80,000 minor units from account 1 with opening 100,000. Expect exactly one committed request; the other receives insufficient funds. Repeat with same request key and payload: both may return success but only one receipt/two postings. Repeat with changed amount: conflict. Use a third session to hold an account lock briefly to see blocked requests, then release it. Run `EXEC dbo.PostTransfer 1,'00000000-0000-0000-0000-000000000099',1,2,100,1;` to inject rollback on a fixture with sufficient funds; expect no receipt or postings for that ID. Simulate lost acknowledgement by discarding a successful response and replaying identical key. A genuine network interruption during commit requires fault-proxy testing; discarded response is not identical to a transport failure. Verify receipt on authoritative primary, not lagging replica. Reconciliation failure is an incident even when all HTTP metrics are green.

### Lab J — SLO rules, load testing and chaos exercises

For an illustrative 99.9% availability SLO define eligible HTTP attempts as admitted valid requests, including known business rejection as successful service behavior if returned correctly; include timeouts and infrastructure failures. Actual policy must explicitly account for 429, cancellations, planned maintenance and gateway errors. Application custom counters omit requests that fail before endpoint invocation; use gateway/client synthetic measurements for end-to-end availability. Do not build contractual availability from the lab counter alone.

For internal telemetry practice only, use the following Prometheus recording/alerting rules (verify exported names):

```yaml
groups:
  - name: payment-lab
    rules:
      - record: bank:payment_attempt_rate:5m
        expr: sum(rate(bank_payment_attempts_total[5m]))
      - record: bank:payment_bad_rate:5m
        expr: sum(rate(bank_payment_attempts_total{outcome=~"unexpected|unknown|cancelled_unknown"}[5m]))
      - alert: LabPaymentFailureRatio
        expr: (bank:payment_bad_rate:5m / bank:payment_attempt_rate:5m > 0.0144) and (bank:payment_attempt_rate:5m > 1)
        for: 5m
        labels: {severity: warning}
        annotations:
          summary: Investigate payment attempt failure ratio
      - alert: LabOutboxStale
        expr: max(bank_outbox_oldest_age_seconds) > 60
        for: 2m
        labels: {severity: warning}
```

Initialize expected outcome series or use `or vector(0)` for absent error series only when total telemetry is confirmed fresh. Alert separately on no traffic, missing exporter and stale poll. Production multi-window burn rules in section 07 are preferable to this simple lab threshold. Use a load tool such as k6: fixed arrival rate, unique request IDs for new instructions, identical IDs for explicit retry tests; compare receipt reads under warm cache and cold cache. Do not exhaust balances and call resulting business rejections capacity errors. Use a separately provisioned synthetic fixture or dedicated read benchmark. Benchmark instrumentation off, metrics only, traces 10%, traces 100%, collector outage. Keep workload, pool sizes, sample rates and data distributions constant.

Chaos matrix: stop collector, drop exporter network, pause Redis, hold SQL lock, exhaust worker permits, stop projector, interrupt worker after durable effect, introduce clock skew in a disposable test host. Define expected customer impact and abort thresholds beforehand; verify no unauthorized or duplicate financial effects. Restore dependencies, wait for recovery, reconcile every committed request. Never test destructive chaos against production without explicit approval and controls.

### Distributed extensions to Labs C–H — real interprocess context and consumer recovery

The following exercises extend the inherited single-process lab. Keep the same SQL transfer procedure and add an independently committed consumer database. A direct HTTP relay is used as a disposable broker simulator: it can duplicate sends and lose responses, but it does not reproduce real broker retention, ownership or settlement. The original polling gauge tracks unsent source events. Run only on loopback with synthetic data.

**Setup:** in the source database add recorded context fields; capture the server activity context on first acceptance, not on replay. Change the procedure signature and outbox insertion before running the API. Keep context optional for noninstrumented callers. Trace context is diagnostic metadata and never part of the financial fingerprint.

```sql
ALTER TABLE dbo.Outbox ADD TraceParent varchar(55) NULL, TraceState nvarchar(512) NULL;
-- In PostTransfer add optional @TraceParent varchar(55)=NULL,
-- @TraceState nvarchar(512)=NULL after @InjectFailure.
-- Replace the INSERT dbo.Outbox line with:
-- INSERT dbo.Outbox(EventId,TenantId,RequestId,TraceParent,TraceState)
-- VALUES(NEWID(),@TenantId,@RequestId,@TraceParent,@TraceState);
```

In Lab C before ExecuteScalarAsync:

```csharp
cmd.Parameters.Add("@TraceParent", SqlDbType.VarChar, 55).Value =
    (object?)Activity.Current?.Id ?? DBNull.Value;
cmd.Parameters.Add("@TraceState", SqlDbType.NVarChar, 512).Value =
    (object?)Activity.Current?.TraceStateString ?? DBNull.Value;
```

Use W3C IDs (default in modern .NET); validate format and length on untrusted inputs. A null activity must not prevent acceptance. Tracestate may contain vendor-specific information; retain only under approved policy. The source database must never persist baggage indiscriminately.

Create a separate SQL database for consumer state:

```sql
CREATE DATABASE DistributedObsConsumerLab;
GO
USE DistributedObsConsumerLab;
GO
CREATE TABLE dbo.Inbox(
 EventId uniqueidentifier NOT NULL PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 AppliedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 UNIQUE(TenantId,RequestId));
GO
CREATE OR ALTER PROCEDURE dbo.ApplyNotice
 @EventId uniqueidentifier,@TenantId int,@RequestId uniqueidentifier,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)<>0 THROW 51100,'Transaction ownership',1;
 IF @EventId IS NULL OR @TenantId IS NULL OR @RequestId IS NULL OR @AmountMinor IS NULL OR @AmountMinor<=0
  THROW 51101,'Invalid event',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lock int,@key nvarchar(255)=CONCAT('notice:',@EventId);
  EXEC @lock=sys.sp_getapplock @Resource=@key,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=3000;
  IF @lock<0 THROW 51102,'Lock unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@EventId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Inbox WHERE EventId=@EventId AND TenantId=@TenantId AND RequestId=@RequestId AND AmountMinor=@AmountMinor)
    THROW 51103,'Conflicting event',1;
   COMMIT; SELECT CAST(1 AS bit); RETURN;
  END;
  INSERT dbo.Inbox(EventId,TenantId,RequestId,AmountMinor) VALUES(@EventId,@TenantId,@RequestId,@AmountMinor);
  COMMIT; SELECT CAST(0 AS bit);
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Here the inbox row is itself the immutable reporting effect. Any additional mutable projection must update in the same transaction. A duplicate business ID under a different event ID fails the unique constraint and is investigated, not blindly acknowledged. In a real consumer trust the event only after broker authentication, schema and producer authorization checks.

Create `dotnet new web -n Consumer -f net10.0`, add SqlClient and the OTel packages from Lab A. Configure `ConnectionStrings__Consumer` and an OTLP endpoint. Replace Program.cs:

```csharp
using System.Data;
using System.Diagnostics;
using Microsoft.Data.SqlClient;
using OpenTelemetry.Trace;
using OpenTelemetry.Resources;
var b = WebApplication.CreateBuilder(args);
var cs = b.Configuration.GetConnectionString("Consumer")!;
using var source = new ActivitySource("Bank.Consumer");
b.Services.AddOpenTelemetry().ConfigureResource(r=>r.AddService("bank-consumer"))
 .WithTracing(t=>t.AddSource("Bank.Consumer").AddAspNetCoreInstrumentation()
 .AddSqlClientInstrumentation().AddOtlpExporter());
var app=b.Build();
app.MapPost("/notice",async (Notice n,CancellationToken ct)=> {
 var links = ActivityContext.TryParse(n.OriginTraceParent,n.OriginTraceState,true,out var origin)
  ? new[]{new ActivityLink(origin)} : Array.Empty<ActivityLink>();
 using var span=source.StartActivity("payment.notice.apply",ActivityKind.Consumer,
  Activity.Current?.Context ?? default,links:links);
 try {
  await using var c=new SqlConnection(cs); await c.OpenAsync(ct);
  await using var cmd=new SqlCommand("dbo.ApplyNotice",c){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
  cmd.Parameters.Add("@EventId",SqlDbType.UniqueIdentifier).Value=n.EventId;
  cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=n.TenantId;
  cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=n.RequestId;
  cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=n.AmountMinor;
  var duplicate=(bool)(await cmd.ExecuteScalarAsync(ct))!;
  span?.SetTag("bank.outcome",duplicate?"duplicate":"applied");
  return Results.Ok(new{n.EventId,Duplicate=duplicate});
 } catch(SqlException){span?.SetStatus(ActivityStatusCode.Error);return Results.StatusCode(503);}
});
app.Run("http://127.0.0.1:5081");
record Notice(Guid EventId,int TenantId,Guid RequestId,long AmountMinor,string? OriginTraceParent,string? OriginTraceState);
```

For a real broker, extract `traceparent` and `tracestate` from authenticated message properties using the OpenTelemetry propagator; use a consumer span with the extracted parent or links as appropriate. The HTTP simulation instead links the historical origin to the HTTP delivery trace. The consumer does not log raw identifiers or payloads. Instrument gRPC client with the compatible gRPC instrumentation package and use automatic HTTP/2 propagation; verify metadata on the server and do not inject a second conflicting header. For custom transports use `ActivityContext.TryParse` and explicit context rather than `Activity.Current` from another worker. For a delayed job, store origin context on durable enqueue, link it on each execution attempt, and record job-type outcome metrics. Workflow signals link to the original signal and activity history; avoid duplicate logs during deterministic replay.

Create a small relay console project using SqlClient, OTel hosting/HTTP packages, `System.Net.Http.Json`. The following loop body assumes `SqlConnection c` already open, `HttpClient client` reused and `CancellationToken ct`; `source` is a registered ActivitySource. Assemble with a bounded polling loop (one relay for this exercise), cancellation and failure backoff. No locks are held during network calls. Multi-relay fencing is an extension from Guide 06; duplicate publication here is safe, but unbounded concurrent retries are not.

```csharp
Notice? item=null;
await using(var cmd=new SqlCommand("""
 SELECT TOP(1) o.EventId,o.TenantId,o.RequestId,r.AmountMinor,o.TraceParent,o.TraceState
 FROM dbo.Outbox o JOIN dbo.Receipt r ON r.TenantId=o.TenantId AND r.RequestId=o.RequestId
 WHERE o.SentUtc IS NULL ORDER BY o.CreatedUtc,o.EventId
 """,c)) {
 await using var rd=await cmd.ExecuteReaderAsync(ct);
 if(await rd.ReadAsync(ct)) item=new(rd.GetGuid(0),rd.GetInt32(1),rd.GetGuid(2),rd.GetInt64(3),
  rd.IsDBNull(4)?null:rd.GetString(4),rd.IsDBNull(5)?null:rd.GetString(5));
}
if(item is not null){
 using var span=source.StartActivity("outbox.publish",ActivityKind.Producer);
 using var response=await client.PostAsJsonAsync("http://127.0.0.1:5081/notice",item,ct);
 if(response.IsSuccessStatusCode){
  // Inject a crash here to model committed consumer effect with lost acknowledgement.
  await using var mark=new SqlCommand("UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME() WHERE EventId=@id AND SentUtc IS NULL",c);
  mark.Parameters.Add("@id",SqlDbType.UniqueIdentifier).Value=item.EventId;
  await mark.ExecuteNonQueryAsync(ct);
 }
}
```

Configure HTTP client tracing and finite timeout, record attempt metrics, never mark sent on non-success. The `Notice` record is the same contract as consumer. A real relay marks publication after broker acceptance, not consumer completion; this direct simulator intentionally combines those acknowledgement stages. Use distinct service names and instance IDs for gateway, relay, API replicas and consumer; replace the fixed `app.Run` URL with `app.Run()` and set `ASPNETCORE_URLS` per process (5080, 5082). Run two API instances against the same source SQL and send identical requests. Stop collector or consumer and restart; confirm durable receipts remain unchanged and the consumer eventually applies the single effect. Record a trace link rather than assuming a long-lived parent trace survives sampling.

**Independent cross-database comparison:** run on the disposable instance after quiescing the relay and writes. A production deployment should export consistent cut manifests from both stores with independently verified watermarks.

```sql
SELECT o.EventId,r.TenantId,r.RequestId,r.AmountMinor,i.EventId AS ConsumerEvent
FROM DistributedObsDecisionLab.dbo.Outbox o
JOIN DistributedObsDecisionLab.dbo.Receipt r ON r.TenantId=o.TenantId AND r.RequestId=o.RequestId
FULL OUTER JOIN DistributedObsConsumerLab.dbo.Inbox i ON i.EventId=o.EventId
WHERE o.EventId IS NULL OR i.EventId IS NULL OR i.TenantId<>r.TenantId
 OR i.RequestId<>r.RequestId OR i.AmountMinor<>r.AmountMinor;
```

A pending source-only row during active processing is a lagging obligation, not necessarily an integrity violation. A consumer-only row or payload mismatch requires investigation. Compare exact source and destination data, not just counts. Include independent client acceptance and provider manifests to detect history lost from both databases. The lab does not implement external settlement.

### Distributed telemetry backend exercises

Extend Lab D with a compatible OTLP exporter to Jaeger or Tempo, using internal DNS and configured receiver ports. For Tempo deploy an approved pinned configuration and object storage in production; for Loki use its supported native OTLP HTTP ingestion and map resource attributes to low-cardinality labels. Avoid indexing operation ID as a Loki label. Example LogQL (adapt actual mapped labels):

```logql
{service_name="bank-consumer"} | json | outcome="duplicate"
```

For local diagnostics select Jaeger all-in-one or Tempo, not both unless comparison is the experiment. Configure Grafana data sources and link exemplars to trace search. Azure Monitor alternative: use the supported Azure Monitor OTel distro with approved credentials; query workspace tables `AppRequests`, `AppDependencies`, `AppTraces`. Never assume trace sampling weights equal one.

```kusto
AppRequests
| where TimeGenerated > ago(1h)
| summarize Attempts=sum(ItemCount), Bad=sumif(ItemCount, Success == false),
    P95=percentilew(DurationMs, ItemCount, 95) by AppRoleName, bin(TimeGenerated, 5m)
| extend ErrorRatio=todouble(Bad)/Attempts
```

```kusto
let op = "replace-with-restricted-lab-operation-id";
union withsource=Table AppRequests, AppDependencies, AppTraces
| where OperationId == op
| project TimeGenerated, Table, AppRoleName, OperationId, ParentId
| order by TimeGenerated asc
```

The second query uses Application Insights trace operation ID, not the financial request ID. Temporal ordering is illustrative across hosts. Diagnose a failed call using ParentId/Id, result codes, dependency type and local duration; joins by timestamp alone are not causal proof. Profiles use `dotnet-trace`, `dotnet-counters` and `dotnet-stack` on isolated replicas. For a trace-backend outage leave metrics and external probes running.

**Collector tail sampling exercise:** add to traces pipeline before batch; require all spans of a trace arrive at one collector. This local example is not a full HA deployment.

```yaml
processors:
  tail_sampling:
    decision_wait: 20s
    num_traces: 20000
    expected_new_traces_per_sec: 500
    policies:
      - name: errors
        type: status_code
        status_code: {status_codes: [ERROR]}
      - name: slow
        type: latency
        latency: {threshold_ms: 1000}
      - name: baseline
        type: probabilistic
        probabilistic: {sampling_percentage: 5}
```

Use the contrib distribution and validate the full configuration with the pinned binary. Add `file_storage` extension to persistent exporter queues only on supported exporters; mount storage with explicit capacity and access protection. Example exporter fragment (replace endpoint and TLS configuration):

```yaml
extensions:
  file_storage:
    directory: /var/lib/otelcol/queue
exporters:
  otlp/traces:
    endpoint: trace-backend:4317
    sending_queue:
      enabled: true
      storage: file_storage
      queue_size: 2000
    retry_on_failure:
      enabled: true
      max_elapsed_time: 120s
```

Reference `file_storage` in `service.extensions` and `otlp/traces` in the traces pipeline. Queue units vary by configuration/version; size by actual serialized batches and memory measurements. Never expose unauthenticated OTLP publicly. Observe accepted/refused spans, exporter failures, queue size/capacity and process memory via collector internal telemetry; verify names against the pinned version. An independent synthetic trace should cross the pipeline and be searchable within a defined latency, but its absence is a telemetry incident, not proof of payment failure.


## 06. Enterprise banking scenarios

| Scenario | Evidence to collect | Decision / response |
|---|---|---|
| Payment timeout after possible commit | Request identity, receipt, trace, SQL session evidence | Verify authoritative state or replay original identity; never mint a replacement automatically |
| End-of-day batch late | Required run manifest, oldest eligible work, per-stage durations, external acknowledgement | Escalate before business cutoff; reconcile each item |
| CQRS account summary stale | Source watermark, applied checkpoint, heartbeat, projection age | Return explicit stale status or use authoritative read under approved policy |
| Redis failover | Client reconnects, hit ratio, origin load, failover timeline | Bound origin fallback and prevent cache-dependent financial authorization |
| SQL query regression | Deployment timestamp, stable query tag, Query Store plan and runtime history | Compare plans and reversible mitigation; validate write cost |
| Security incident | Protected actor audit, denied actions, entitlement changes | Restrict access, preserve evidence and investigate with security team |
| Fraud screening unavailable | Dependency availability and decision status | Hold or reject according to approved policy; never invent approval |
| Duplicate broker delivery | Inbox identity, consumer receipt, redelivery count | Verify one local effect and acknowledge safely |
| Missing outbox publication | Receipt-to-outbox reconciliation, relay lag, broker confirmation | Recover using stable event ID; verify downstream effect |
| Unknown external settlement | Original rail reference, settlement status and bank statement | Resolve via rail status/reconciliation before resubmitting |
| Telemetry blackout | Independent synthetic probes, collector queue/export errors, storage ingestion health | Restore evidence path; do not infer all transactions succeeded |

A financial control plane should maintain separate dashboards for service reliability, data freshness, processing obligations, security and financial integrity. A customer-facing status dashboard must not disclose internal topology or tenant details. Business audit records must capture authenticated actor, authorization decision, policy version, action, resource, outcome and UTC time under an approved immutable/tamper-evident design. Denials may require audit even when business transactions roll back; use an independent protected audit channel. The core lab does not implement this production audit subsystem.

## 07. Performance, security and operations

### 7.1 SLI and error budgets

Define a 30-day rolling window and a 99.9% illustrative availability target. With 10 million eligible attempts the budget is 10,000 bad attempts. If 3,000 fail, 70% of budget remains. For a time-based SLO over 30 days, 0.1% is 43.2 minutes; this is not interchangeable with a request-based SLO under varying traffic. Latency SLO example: 99% of eligible requests complete within 300 ms; use histogram bucket counts at 0.3 s or native histogram queries with understood accuracy. Do not compute compliance from average latency. Add the required 0.3 bucket in the relevant instrument before applying that SLO.

| SLI | Example target | Source | Exclusions / caveats |
|---|---|---|---|
| API availability | 99.9% / rolling 30d | Gateway + client probes | Approved eligibility policy, missing data separate |
| Payment acceptance latency | 99% within 300 ms | Unsampled request histogram | Includes defined dependency time |
| Outbox freshness | 99% published within 60 s | Durable event timestamps | Broker acknowledgement, not attempted send |
| Projection freshness | 99% within 5 s | Source and consumer watermarks | Idle and missing-source distinct |
| Settlement cutoff | 100% required items resolved or approved exception | Manifest and external confirmation | Not merely successful jobs |
| Ledger reconciliation | Zero unexplained differences | Independent SQL/rail controls | Immediate escalation, no error-budget allowance |

Burn rate = observed bad fraction / allowed bad fraction. For 99.9%, a 1.44% bad fraction burns at 14.4×. At constant volume, that consumes 2% of a 30-day budget in one hour. A 6× burn over six hours consumes 5%. For varying traffic calculate consumed bad events relative to eligible event budget; the simple time approximation assumes stable traffic.

```mermaid
flowchart LR
  A[Eligible requests] --> B[Good and bad counts]
  B --> C[Long window burn]
  B --> D[Short window burn]
  C --> E{Both breach?}
  D --> E
  E -->|Yes| F[Page owner]
  E -->|No| G[Observe or ticket]
```

Recommended starting multi-window alerts for 30 days: 14.4× over 1h AND 5m; 6× over 6h AND 30m; slower 1× over 3d AND 6h for ticketing. Tune low traffic and delayed ingestion separately. Example pseudocode: `bad_ratio_1h > 14.4*0.001 AND bad_ratio_5m > 14.4*0.001`, with matching scope, positive eligible traffic and freshness. Use full request population counts, not sampled error spans. Alert immediately for financial integrity breaches, security violations and approaching settlement deadlines even if aggregate availability is healthy.

### 7.2 Capacity and telemetry economics

| Model | Inputs | Worked result |
|---|---|---|
| Little's Law | 1,000 req/s × 0.15 s | 150 mean in-flight requests |
| SQL connections | 1,000 req/s × 2 operations × 0.025 s | 50 mean occupied connections; not pool ceiling |
| CPU instrumentation | 1,000 req/s × 200 µs | 0.2 CPU cores average |
| Logs | 1,000 events/s × 600 B × 86,400 | 51.84 GB/day raw |
| Traces | 1,000 traces/s × 8 spans × 10% × 800 B × 86,400 | 55.296 GB/day raw |
| Tail buffer | 500 traces/s × 15 s × 8 spans × 800 B | 48 MB raw payload, before runtime overhead |
| Outbox recovery | 30,000 pending, 500/s service, 300/s arrival | 150 s ideal drain |
| Cardinality | 4,000 labels combinations × 15 series | 60,000 classic histogram series |

At 30 days the illustrative logs plus sampled traces occupy 3,214.08 GB raw before compression, indexes, replication, storage metadata and metrics. Cost = billable ingestion GB × ingestion price + retained GB-month × retention price + query/egress charges. Use measured vendor billable volume and actual contracted rates, not raw bytes as a billing guarantee. Set per-service ingestion budgets, retention classes, burst limits, sampling budgets, and alerts on unexpected volume. Protect audit retention from ordinary telemetry sampling/deletion. For tail sampling, measure peak memory, refusal counters and trace completeness before scaling.

### 7.3 Benchmark methodology

Use release builds, identical fixtures, warmed and cold trials separately, fixed arrival rate as well as concurrency tests, repeated runs and reported variability. Record environment, CPU quota, memory, network RTT, SDK/exporter versions, sampling policy and collector limits. Measure p50/p95/p99, throughput, CPU, GC allocations, SQL logical reads, pool wait, queue lag, ingestion bytes and dropped signals. Avoid coordinated omission: a closed-loop test can hide latency when the server is saturated. Compare equivalent business outcomes. Never remove financial checks to improve benchmark throughput.

| Trial | p95 ms | p99 ms | CPU | alloc/request | SQL reads | telemetry bytes/s | dropped | integrity |
|---|---|---|---|---|---|---|---|---|
| No exporter baseline | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Metrics only | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| 10% head sampling | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Full traces | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Tail sampling | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Collector outage | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Covering index added | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

For logging microbenchmarks use BenchmarkDotNet on a separate console project; compare interpolation, message templates and source-generated methods with both disabled and enabled levels. Use a controlled in-memory sink to isolate construction costs, then test real sinks independently. Measure allocation and elapsed cost; benchmark a sink outage separately. Do not extrapolate microbenchmark results to system throughput without end-to-end evidence.

### 7.4 Security and governance

Telemetry is a sensitive data system. Classify data at source, transport, collector, backend, exports, profiles and backups. Use service identities, encrypted transport, private endpoints, restricted query rights, tenant separation and access auditing. Apply redaction before data leaves the process where possible; collector filters are secondary defense. SQL parameters, exception stacks, URL query strings, HTTP headers and Redis keys need explicit review. Pseudonymized IDs remain potentially sensitive. Do not send production financial payloads to public debug endpoints. Separate security audit access from ordinary engineering access. Use approved retention schedules, legal holds, deletion controls and recovery tests; do not assert a universal banking retention period.

### 7.5 Incident management and RCA

Establish incident commander, communications owner, technical leads and decision log. Record detection time, customer impact, scope, deployment history, hypothesis, evidence and changes. First contain integrity or security risk, then restore availability. Capture volatile evidence before restart when safe; protect artifacts. Separate correlation from causation: a deployment and CPU rise occurring together is not proof. Compare control cohorts, reproduce in isolation, test competing hypotheses, document contributing factors and assign corrective actions with measurable verification. Avoid blame. For unknown financial effects, reconciliation is part of restoration, not a later optional activity.

| Runbook | First checks | Mitigation | Exit evidence |
|---|---|---|---|
| API p99 spike | RED, traces, dependency p99, pool wait | Bound traffic, revert verified regression | SLO recovery and integrity checks |
| SQL blocking | DMVs, blocking chain, transaction age | Resolve owner transaction via approved process | No persistent blockers, no unknown payments |
| SQL plan regression | Query Store before/after plan and stats | Approved plan force or rollback | Stable actual workload, no side regression |
| ThreadPool starvation | Queue, worker count, CPU, stacks | Remove sync blocking, bound work | Queue and latency normalize |
| Redis outage | Client errors, origin load, memory | Bounded bypass, degrade reads | Recovered cache without overload |
| Outbox stall | Oldest age, lease, broker errors | Restore relay, replay stable events | Pending backlog drained and reconciled |
| Projection lag | Source/consumer watermarks, poison event | Repair and replay contiguous sequence | Freshness restored, per-account verification |
| Collector blackout | Export failures, queue, independent probes | Restore route, capacity, credentials | Fresh signals and known loss interval |
| Audit leak | Access trail, affected sink and fields | Restrict access, stop offending export, follow incident policy | Exposure contained and remediation verified |
| Reconciliation mismatch | Receipt, postings, balances, external status | Fence affected writes, investigate and approved correction | Zero unexplained discrepancy |

### Distributed SLO and capacity extension

Use separate SLIs for gateway availability, latency, accepted-to-posted completeness, accepted-to-settled timeliness, consumer projection freshness and telemetry freshness. A receipt lookup that returns 200 while the payment remains unknown is not a successful settlement. For a 30-day 99.9% request SLO, error budget is 0.001 of eligible requests. At 10 million requests, 10,000 errors are permitted by the availability objective; financial integrity breaches are never budgeted. At a steady 1.44% error ratio the burn is 14.4; at constant traffic a 1-hour incident consumes 2% of a 30-day budget. At 0.6% it burns 6x, consuming 5% in 6 hours. These are illustrative starting thresholds, not a contractual banking SLO.

| Long window | Short window | Burn threshold | Action |
|---|---|---|---|
| 1h | 5m | 14.4 | Page |
| 6h | 30m | 6 | Page |
| 3d | 6h | 1 | Ticket |

Use AND within each pair and OR between page pairs. At variable traffic the actual consumed budget is measured by error counts over the complete objective window, not time multiplication alone. Low traffic may need synthetic probes and minimum sample policy. Never convert missing telemetry into good requests. Example gateway counters (instrument separately; not the endpoint-only lab counters):

```yaml
groups:
- name: gateway-slo
  rules:
  - alert: GatewayAvailabilityFastBurn
    expr: |
      (sum(rate(bank_gateway_bad_total[1h])) / sum(rate(bank_gateway_eligible_total[1h])) > 0.0144)
      and
      (sum(rate(bank_gateway_bad_total[5m])) / sum(rate(bank_gateway_eligible_total[5m])) > 0.0144)
    labels: {severity: page}
    annotations: {summary: "Gateway availability budget burning rapidly"}
  - alert: GatewayAvailabilitySlowBurn
    expr: |
      (sum(rate(bank_gateway_bad_total[6h])) / sum(rate(bank_gateway_eligible_total[6h])) > 0.006)
      and
      (sum(rate(bank_gateway_bad_total[30m])) / sum(rate(bank_gateway_eligible_total[30m])) > 0.006)
    labels: {severity: page}
    annotations: {summary: "Sustained gateway availability budget burn"}
```

Scope rules to one service/environment and initialize counters. Add explicit scrape/export freshness and missing series alerts. Validate with promtool and synthetic counter series; do not page solely from an absent denominator.

### Worked distributed calculations (additional to application baseline)

| Model | Assumptions | Result and operational interpretation |
|---|---|---|
| Trace ingress | 2,000 requests/s × 12 spans × 600 B | 14.4 MB/s raw; before sampling |
| Trace storage | 14.4 MB/s × 86400 × 7 × 0.1 | 870.912 GB at 10% uniform retention, before indexes |
| Tail state | 2,000 traces/s × 20 s × 12 × 600 B | 288 MB raw span payload; actual heap larger |
| Export outage | 5 MB/s × 120 s | 600 MB queue payload, plus encoding/metadata |
| Drain | 600 MB / (8−5 MB/s) | 200 s while ingress continues |
| Metric cardinality | 10 routes × 5 outcomes × 8 instances × 12 histogram series | 4,800 series for one histogram family |
| Bad label | preceding series × 100,000 operation IDs | theoretical 480 million; prohibit |
| Scrape volume | 4,800 / 15 s | 320 samples/s, excluding other metrics |
| Span links | 200 batch entries × 32 B IDs | 6.4 KB raw IDs, plus object overhead; bound links |
| Fan-out tail | 20 independent calls, 1% slow each | 1−0.99^20 = 18.21% chance at least one slow |
| Replication transport lag | 12,000 KB send queue / 4,000 KB/s shipping | 3 s to drain if no new log; not observed RPO |
| Redo catch-up | 60,000 KB / (6,000−4,000 KB/s) | 30 s with ongoing incoming log; rate must exceed generation |
| Consumer lag | 100,000 records / (2,500−2,000/s) | 200 s recovery, assuming actual backlog count |
| Queue age | oldest eligible at 10:00, now 10:07 | 420 s; distinguish scheduled future work |
| Workflow exposure | 4 unknown payments/s × 900 s × S$125 | S$450,000 mean held exposure; not loss |
| Mean activity concurrency | 800/s × 0.075 s | 60 concurrent; reserve headroom |
| Retry amplification | 3 layers × 3 attempts each | 27 downstream attempts worst case, not 9 |
| Clock error | two hosts each ±50 ms | pairwise wall-clock difference uncertainty up to 100 ms |
| Sampling chance | 1% head sampling, 100 independent failures | 1−0.99^100 ≈ 63.4% chance at least one trace |
| Budget burn | 0.3% errors / 0.1% allowed | 3x, assuming same denominator definition |
| Export bandwidth | 8 MB/s payload × 8 | 64 Mbit/s before transport overhead |
| Recovery detection | 15 s scrape + 30 s evaluation/hold + 10 s dispatch | illustrative 55 s upper model, verify actual alert path |

### Distributed incident playbooks

| Trigger | Evidence and discriminating test | Containment / restoration | Exit evidence |
|---|---|---|---|
| HTTP success falls, SQL healthy | gateway rejects vs endpoint counters; check offered rate | shed optional requests, preserve receipt capacity | eligible goodput and receipt lookup recover |
| Trace missing middle hop | compare propagation metadata, SDK sampling and collector drops | fix instrumentation or affinity; don't infer rollback | synthetic linked trace observed |
| Collector overload | queue size, refused spans, memory, export latency | reduce verbose signal load, restore backend, scale carefully | queue drains, drop rate bounded |
| Consumer lag grows | compare ingress and committed processing rate per partition | isolate poison record, bound prefetch, add capacity only if downstream fits | contiguous progress and exact inbox coverage |
| Replication send queue grows | AG log send rate, network loss, log generation | restore path, preserve primary authority | send queue drains, RPO independently verified |
| Redo queue grows | redo rate, secondary CPU and blocking | address redo bottleneck, avoid unsafe promotion | readable progress and recovery eligibility |
| Workflow unknown grows | provider status latency and original references | retain holds, stop blind resubmission, prioritize status checks | obligations reconciled or assigned review |
| Regional failover | old epoch, replication history and independent manifests | fence old owner, verify restored history before writes | exclusive authority plus reconciled history |
| Financial mismatch | exact signed legs, external statement, receipts, expected manifest | stop affected writes/settlement closure, preserve evidence | authorized remediation and independent sign-off |

For root-cause analysis create incident timeline with UTC timestamps, source clock uncertainty and verified causal edges. Assign commander, communications lead, technical owners and financial reconciliation owner. Distinguish trigger, contributing conditions and systemic control gaps. Record why mitigation worked, evidence that rejects alternative hypotheses, corrective action owner/deadline and validation drill. Do not use a sampled trace as the entire incident population.


## 08. Best practices and anti-patterns

| Anti-pattern | Corrective action |
|---|---|
| Monitoring only infrastructure | Instrument user and business outcomes |
| Treating logs as authoritative ledger | Store durable receipts and postings |
| Counting retries as unique payments | Use business identity and reconciliation |
| Averaging p99 across replicas | Aggregate histogram buckets |
| Averaging Query Store interval means | Weight by executions |
| Metric labels contain request IDs | Use trace/log correlation instead |
| Raw URLs as metric labels | Use bounded route templates |
| Unbounded dynamic span names | Stable operation vocabulary |
| Logging full JWTs | Never log credentials |
| Logging payment payloads | Allowlist safe fields |
| Sensitive EF logging in production | Keep disabled and inspect exports |
| Unique SQL trace comments | Use stable operation tags |
| Query Store treated as per-request trace | Correlate with targeted evidence |
| Always-on expensive plan capture | Time-bound narrow XE |
| Assuming DMV counters never reset | Track uptime/reset and deltas |
| Confusing Redis error with miss | Separate outcomes |
| Summing replicated backlog gauges | Aggregate by authoritative source |
| Zero gauge interpreted as fresh | Track last successful observation |
| Checkpoint age interpreted as lag | Compare source watermark and activity |
| Polling DB in observable callback | Refresh atomic snapshots asynchronously |
| Head sampling then expecting all errors | Tail sample from sufficiently complete traces |
| Splitting a trace across tail samplers | Route by trace ID |
| Sampling audit records | Independent durable audit |
| Ignoring exporter drops | Monitor telemetry pipeline |
| Unbounded telemetry queues | Set limits and loss policy |
| Exporting synchronously in SQL transaction | Decouple telemetry from financial commit |
| Duplicate SDK instrumentation | Single ownership per signal |
| Treating correlation ID as authorization | Authenticate and authorize separately |
| Trusting arbitrary baggage | Allowlist and sanitize |
| External dependencies in liveness | Keep liveness process-local |
| Public detailed health output | Restrict management access |
| Paging on every business rejection | Alert on defined bad outcomes |
| No-data treated as success | Independent missing-data alert |
| SLO without denominator definition | Publish eligibility and window |
| SLO used to tolerate accounting errors | Zero unexplained integrity mismatch |
| Retrying unknown payments with new IDs | Verify or replay original key |
| Closing incident before reconciliation | Verify business effects |
| Ignoring profile confidentiality | Restrict capture and retention |
| Guessing telemetry cost from payload alone | Measure billable usage |
| No alert owner or action | Require operational ownership |

## 09. Testing and validation

Test at unit, contract, integration, architecture, multi-session, chaos and performance boundaries. Tests below are planned assertions, not executed results. Use real SQL Server for transactions; EF InMemory cannot validate SQL isolation, constraints or plans. Use an isolated Collector and inspect actual serialized outputs. For xUnit add a test project targeting net10.0 and reference the app; expose `public partial class Program { }` when using WebApplicationFactory. Because the lab binds loopback explicitly, use a test-host variant that lets WebApplicationFactory own the server. Production auth is a separate test fixture.

Example metric contract test using `MeterListener` (place in same assembly or expose internal types to test assembly):

```csharp
[Fact]
public void OutcomeCounterUsesBoundedLabel()
{
    using var s = new Signals();
    using var listener = new MeterListener();
    long seen = 0;
    listener.InstrumentPublished = (instrument, l) => {
        if (instrument.Meter.Name == Signals.Name && instrument.Name == "bank.payment.attempts")
            l.EnableMeasurementEvents(instrument);
    };
    listener.SetMeasurementEventCallback<long>((_, measurement, tags, _) => {
        Assert.Equal(1,tags.Length);
        Assert.Equal("outcome",tags[0].Key);
        Assert.Equal("committed",tags[0].Value);
        seen += measurement;
    });
    listener.Start();
    s.Attempts.Add(1,new KeyValuePair<string,object?>("outcome","committed"));
    Assert.Equal(1L,seen);
}
```

Example trace contract: register `ActivityListener` for the named source, set `Sample` to `AllDataAndRecorded`, start parent and child, assert same trace ID, distinct span IDs and correct parent span ID. Verify no listener case returns null without affecting business execution. Disable parallel test execution for shared global listeners or isolate processes. Architecture tests should enforce Domain has no EF/Redis/exporter dependencies, Application depends on telemetry abstraction or BCL instrumentation only, Infrastructure owns providers, API owns composition root, and no cache/telemetry calls inside posting transaction. An assembly-reference test can inspect `GetReferencedAssemblies()` for prohibited dependency names; supplement with source analyzers because reflection does not prove all runtime behavior. Extract the core lab's single project into layers before enforcing those rules.

| ID | Test | Expected result |
|---|---|---|
| T01 | Log template fields | Structured safe properties |
| T02 | Disabled log level | No expensive message construction |
| T03 | Secret canary in request header | Never exported |
| T04 | Sensitive SQL parameter | Not exported |
| T05 | Exception with secret | Public response sanitized; restricted telemetry policy enforced |
| T06 | Counter outcomes | Fixed vocabulary only |
| T07 | Histogram seconds | Correct unit and buckets |
| T08 | Metric label budget | No user/account/trace identifiers |
| T09 | Gauge callback | No I/O or blocking |
| T10 | Poll failure | Error counter rises; last success not advanced |
| T11 | Empty outbox | Zero pending with fresh timestamp |
| T12 | Stalled outbox | Age rises |
| T13 | Multi-replica gauge | No duplicated aggregate |
| T14 | Parent-child activity | Same trace, different span |
| T15 | Missing listener | Business operation still works |
| T16 | Malformed traceparent | Safe new context |
| T17 | Baggage allowlist | Unapproved metadata removed |
| T18 | Broker propagation | Approved context and stable event ID |
| T19 | Head sampling | Observed rate near configured policy over large fixture |
| T20 | Tail slow trace | Kept if complete and policy matches |
| T21 | Tail error trace | Kept if status recorded and trace complete |
| T22 | Collector restart | Bounded telemetry loss, business state intact |
| T23 | Export queue full | Drop/refusal observable; no unbounded memory |
| T24 | No telemetry | Independent missing-data alert |
| T25 | SQL down | Readiness fails, liveness remains process-local |
| T26 | Redis down | Approved degraded behavior; bounded origin demand |
| T27 | SQL blocking | DMV chain visible while held |
| T28 | Deadlock | XE evidence; bounded replay-safe recovery |
| T29 | Query Store regression | Distinct plan/runtime history |
| T30 | Covering index | Actual plan/reads measured, no assumed improvement |
| T31 | Concurrent debits | No negative balance |
| T32 | Duplicate request | One receipt and two postings |
| T33 | Changed request payload | Conflict, no new effect |
| T34 | Injected precommit failure | All effects rolled back |
| T35 | Lost response | Replay returns original result |
| T36 | Projection gap | Lag detectable, checkpoint not falsely advanced |
| T37 | Idle partition | No false freshness alarm if source heartbeat healthy |
| T38 | Missing expected settlement job | Manifest comparison detects obligation |
| T39 | Journal mismatch | Critical incident independent of API SLO |
| T40 | SLO synthetic burn | Both windows evaluated correctly |
| T41 | Low traffic | Defined alert behavior, no divide-by-zero false success |
| T42 | Trace profile access | Unauthorized principal denied |
| T43 | Retention expiry | Approved data expires; legal hold preserved |
| T44 | Domain architecture | No provider coupling |
| T45 | Load/chaos benchmark | Measured overhead and recovery, reconciled effects |

### Distributed verification extension

| Test | Fault or input | Required evidence |
|---|---|---|
| DS16-01 | Two API replicas same key concurrently | one receipt, two exact postings, one outbox |
| DS16-02 | Relay crash after consumer commit | one consumer effect after redelivery |
| DS16-03 | Changed event payload with same ID | rejection and no new effect |
| DS16-04 | New event ID for same business identity | uniqueness violation and quarantine review |
| DS16-05 | Missing trace context | business processing unaffected |
| DS16-06 | Malformed external traceparent | no unsafe metadata propagation |
| DS16-07 | Baggage contains secret | allowlist removes before export |
| DS16-08 | Parallel consumer deliveries | no context leakage between activities |
| DS16-09 | Long delay between publish and delivery | separate traces link when sampled |
| DS16-10 | Collector unavailable | bounded memory; financial commit unaffected |
| DS16-11 | Tail sampler restarted midtrace | measured incomplete trace rate |
| DS16-12 | Affinity router membership changes | quantified trace fragmentation |
| DS16-13 | Persistent queue volume full | bounded rejection and external alert |
| DS16-14 | Metric cardinality adversarial IDs | series count remains bounded |
| DS16-15 | Exporter backend throttles | bounded retries, no app retry storm |
| DS16-16 | Missing denominator or stale scrape | telemetry alert, not false green |
| DS16-17 | Synthetic 14.4x burn both windows | alert at defined threshold |
| DS16-18 | High short-window burn only | no paired page unless other rule fires |
| DS16-19 | Idle partition | distinguish checkpoint age from lag |
| DS16-20 | Future source timestamp | quarantine diagnostic anomaly |
| DS16-21 | Consumer offset jump | source-domain gap detected where contract requires contiguous positions |
| DS16-22 | SQL replica redo blocked | distinguish send and apply queues |
| DS16-23 | Redis latency induced | cache miss and fallback occupancy measured separately |
| DS16-24 | Lost payment response | original receipt verification succeeds |
| DS16-25 | Independent manifest contains missing payment | reconciliation blocks closure |
| DS16-26 | Telemetry says success but ledger mismatches | integrity incident independent of SLO |
| DS16-27 | Cross-host clock skew | causal analysis uses IDs and local elapsed time |
| DS16-28 | Workflow replay | no duplicate committed activity effects |
| DS16-29 | Telemetry disabled | domain financial invariant tests still pass |
| DS16-30 | Regional restore loses history | no reopen until exclusive ownership and reconciliation |

Architecture testing: keep financial domain project independent of OpenTelemetry SDK/exporter and broker libraries. Use a project-reference test or NetArchTest after splitting the teaching single-project API. Test ActivityListener and MeterListener with local instrumentation, not a live SaaS dependency; test actual OTLP collection separately with pinned collector and real SQL/Redis containers. Assert bounded label values from a fixed set and use redaction tests over serialized logs. Test no request IDs, account numbers, SQL parameter values or provider credentials in metric labels. For chaos tests use disposable infrastructure, one fault at a time first, abort when memory/latency or financial safety limits are crossed; compare authoritative manifests after restoration.


## 10. Production readiness checklist

- [ ] Service owner and on-call escalation established.
- [ ] SLI definitions specify eligible population and good/bad outcomes.
- [ ] Availability, latency and freshness targets approved.
- [ ] Financial integrity controls independent of error budgets.
- [ ] Gateway/client telemetry covers failures before endpoint execution.
- [ ] Business receipt identity distinguished from trace identity.
- [ ] Stable resource attributes and service versions configured.
- [ ] Structured logging and event vocabulary reviewed.
- [ ] Sensitive payloads, headers, tokens and SQL parameters excluded.
- [ ] Exception telemetry redaction tested at destination.
- [ ] Metric labels bounded; cardinality budget measured.
- [ ] Histogram units and SLO thresholds verified.
- [ ] Exemplars supported and tested where enabled.
- [ ] Observable callbacks nonblocking; freshness tracked.
- [ ] W3C context propagation tested across services.
- [ ] Baggage allowlist and trust boundary controls enforced.
- [ ] Sampling policy documented and trace completeness tested.
- [ ] Durable audit not sampled.
- [ ] Collector TLS, authentication and network restrictions enforced.
- [ ] Queue, batch, retry and memory limits load-tested.
- [ ] Independent telemetry loss detection operational.
- [ ] No duplicate instrumentation/export paths.
- [ ] Liveness, readiness and startup probes have distinct semantics.
- [ ] SQL Query Store capacity and capture policy reviewed.
- [ ] DMV and XE permissions restricted to operators.
- [ ] Actual-plan capture restricted and time-bound.
- [ ] Redis error, latency and eviction monitoring operational.
- [ ] Background job manifest and backlog age monitored.
- [ ] Outbox and CQRS freshness reflect authoritative source positions.
- [ ] Reconciliation verifies individual requests and accounts.
- [ ] Multi-window burn alerts and missing-data alerts tested.
- [ ] Incident runbooks exercised with named owners.
- [ ] Telemetry cost, retention, access and legal hold approved.
- [ ] Benchmarks and failure-injection tests executed in isolation.
- [ ] Recovery includes financial and security verification.
- [ ] Package versions pinned, scanned and deployment rollback tested.
- [ ] No production release solely on document review.

### Distributed release gates

- [ ] Cross-service resource names and version labels are standardized.
- [ ] Gateway and consumer SLIs have explicit eligibility rules.
- [ ] Financial operation identity is independent of trace identity.
- [ ] Cross-process context propagation verified for HTTP and gRPC.
- [ ] Messaging and delayed jobs use explicit parent/link policy.
- [ ] Workflow replay does not duplicate business outcome logs.
- [ ] Baggage allowlist and external trace trust boundary tested.
- [ ] Trace-affinity routing and tail-sampler capacity tested.
- [ ] Collector storage queues bounded and recovery verified.
- [ ] Telemetry outage cannot stop authoritative financial commits.
- [ ] External synthetic probe and independent alert route tested.
- [ ] Exemplar links verified without high-cardinality labels.
- [ ] Per-partition lag and oldest eligible age measured.
- [ ] Replication transport and redo lag distinguished.
- [ ] Multi-window alerts tested with missing data cases.
- [ ] Cross-database reconciliation and independent manifests verified.
- [ ] Regional incident runbook has fencing and recovery sign-off.


## 11. Architecture Decision Record

### ADR-DS-016 — Adopt cross-boundary observability with independent financial evidence

**Status:** Proposed. **Context:** ASP.NET Core banking services require cross-service diagnosis, SQL regression analysis, queue and projection visibility, and controlled telemetry costs. Security and financial evidence must survive observability pipeline outages.

**Decision:** Standardize on ILogger, ActivitySource and Meter, with OpenTelemetry SDK and OTLP. Use a collector when routing or central policy warrants it. Choose managed Azure Monitor/Application Insights or approved Prometheus/Grafana plus trace/log backend per deployment. Use bounded labels, explicit histogram units, source-side redaction, controlled sampling, and independent pipeline health. Use Query Store, DMVs and targeted Extended Events for SQL diagnostics. Keep financial audit, receipts, outbox and reconciliation authoritative and independent of sampled telemetry. Adopt user-facing SLOs and multi-window burn alerting; integrity breaches page immediately. Instrument cross-service boundaries explicitly; retain a separate trace context and durable business identity. Use trace-affinity routing for tail sampling and independent telemetry health. Prefer local SQL authority per financial consistency boundary; regional recovery must verify exclusive authority and retained history.

**Alternatives:** Vendor-only SDK (simpler initial integration, more coupling); logs-only (insufficient latency/causal evidence); full unsampled traces everywhere (high cost and risk); sampled audit (unacceptable for required evidence); self-host every backend (operational burden). **Consequences:** Additional runtime overhead, collector capacity, schema governance, storage budget and operator training. Benefits include portability, consistent diagnostics and explicit recovery evidence.

**Acceptance:** Execute section 09 tests, establish baseline benchmark and ingestion budget, demonstrate incident recovery with no unexplained financial effects, and secure sign-off from security, DBA, application and SRE owners. **Revisit:** backend migration, cost breach, cardinality growth, changed compliance requirements or persistent signal loss. **Rollback:** revert instrumentation configuration or exporter without changing authoritative business transaction semantics; preserve required audit and incident evidence.

Reusable ADR fields: ID, title, status/date, owners, business context, constraints, considered options, decision, trade-offs, risks, verification, rollback, revisit trigger, references.

## 12. Official references

Microsoft documentation researched for this guide (selected pages verified through search; additional links are starting points and were not individually opened):

1. [.NET observability with OpenTelemetry](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-with-otel)
2. [OTLP example](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-otlp-example)
3. [Prometheus, Grafana and Jaeger example](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-prgrja-example)
4. [ASP.NET Core metrics](https://learn.microsoft.com/en-us/aspnet/core/metrics/overview?view=aspnetcore-10.0)
5. [Distributed tracing instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing-instrumentation-walkthroughs)
6. [Metrics instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics-instrumentation)
7. [Logging in .NET](https://learn.microsoft.com/en-us/dotnet/core/extensions/logging)
8. [High-performance logging](https://learn.microsoft.com/en-us/dotnet/core/extensions/high-performance-logging)
9. [Logging source generation](https://learn.microsoft.com/en-us/dotnet/core/extensions/logger-message-generator)
10. [ASP.NET Core health checks](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/health-checks?view=aspnetcore-10.0)
11. [Azure Monitor OpenTelemetry enablement](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-enable)
12. [Azure Monitor OpenTelemetry configuration](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-configuration)
13. [Add and modify Azure Monitor OpenTelemetry](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-add-modify)
14. [Azure Monitor live metrics](https://learn.microsoft.com/en-us/azure/azure-monitor/app/live-stream)
15. [Azure Monitor data collection](https://learn.microsoft.com/en-us/azure/azure-monitor/app/opentelemetry-collect-detect)
16. [EF Core logging and diagnostics](https://learn.microsoft.com/en-us/ef/core/logging-events-diagnostics/)
17. [EF Core interceptors](https://learn.microsoft.com/en-us/ef/core/logging-events-diagnostics/interceptors)
18. [EF Core performance diagnosis](https://learn.microsoft.com/en-us/ef/core/performance/performance-diagnosis)
19. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
20. [Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store?view=sql-server-ver16)
21. [Tune performance with Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/tune-performance-with-the-query-store)
22. [Query Store collection](https://learn.microsoft.com/en-us/sql/relational-databases/performance/how-query-store-collects-data)
23. [Query Store best practices](https://learn.microsoft.com/en-us/sql/relational-databases/performance/best-practice-with-the-query-store)
24. [Query profiling infrastructure](https://learn.microsoft.com/en-us/sql/relational-databases/performance/query-profiling-infrastructure)
25. [Extended Events overview](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/extended-events)
26. [Extended Events packages](https://learn.microsoft.com/en-us/sql/relational-databases/extended-events/sql-server-extended-events-packages)
27. [sys.dm_exec_requests](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-exec-requests-transact-sql)
28. [sys.dm_os_wait_stats](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-os-wait-stats-transact-sql)
29. [Display an actual execution plan](https://learn.microsoft.com/en-us/sql/relational-databases/performance/display-an-actual-execution-plan)
30. [dotnet-counters](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-counters)
31. [dotnet-trace](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-trace)
32. [dotnet-stack](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/dotnet-stack)
33. [ThreadPool starvation diagnosis](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation)
34. [Hosted services](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/host/hosted-services?view=aspnetcore-10.0)
35. [Azure Well-Architected reliability metrics](https://learn.microsoft.com/en-us/azure/well-architected/reliability/metrics)
36. [Azure Well-Architected monitoring](https://learn.microsoft.com/en-us/azure/well-architected/operational-excellence/observability)

Additional primary references:

37. [W3C Trace Context](https://www.w3.org/TR/trace-context/)
38. [W3C Baggage](https://www.w3.org/TR/baggage/)
39. [OpenTelemetry sampling](https://opentelemetry.io/docs/concepts/sampling/)
40. [Collector configuration](https://opentelemetry.io/docs/collector/configuration/)
41. [Collector processors](https://opentelemetry.io/docs/collector/components/processor/)
42. [Prometheus histograms](https://prometheus.io/docs/practices/histograms/)
43. [Grafana documentation](https://grafana.com/docs/grafana/latest/)
44. [Serilog ASP.NET Core](https://github.com/serilog/serilog-aspnetcore)
45. [Redis INFO](https://redis.io/docs/latest/commands/info/)
46. [Redis SLOWLOG](https://redis.io/docs/latest/commands/slowlog-get/)
47. [Google SRE workbook: alerting on SLOs](https://sre.google/workbook/alerting-on-slos/)
48. [BenchmarkDotNet](https://benchmarkdotnet.org/)

49. [Collector resilience](https://opentelemetry.io/docs/collector/resiliency/)
50. [Tail sampling processor](https://github.com/open-telemetry/opentelemetry-collector-contrib/tree/main/processor/tailsamplingprocessor)
51. [Messaging semantic conventions](https://opentelemetry.io/docs/specs/semconv/messaging/)
52. [OTLP specification](https://opentelemetry.io/docs/specs/otlp/)
53. [Jaeger documentation](https://www.jaegertracing.io/docs/)
54. [Grafana Tempo documentation](https://grafana.com/docs/tempo/latest/)
55. [Grafana Loki documentation](https://grafana.com/docs/loki/latest/)
56. [Prometheus query functions](https://prometheus.io/docs/prometheus/latest/querying/functions/)
57. [SQL AG performance monitoring](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/monitor-performance-for-always-on-availability-groups?view=sql-server-ver16)
58. [SQL AG log send troubleshooting](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/availability-groups/troubleshooting-log-send-queuing-in-alwayson-availability-group)
59. [SQL AG redo troubleshooting](https://learn.microsoft.com/en-us/troubleshoot/sql/database-engine/availability-groups/troubleshooting-recovery-queuing-in-alwayson-availability-group)
60. [Google SRE monitoring](https://sre.google/workbook/monitoring/)
61. [Azure Monitor AppRequests table](https://learn.microsoft.com/en-us/azure/azure-monitor/reference/tables/apprequests)
62. [Azure Monitor AppDependencies table](https://learn.microsoft.com/en-us/azure/azure-monitor/reference/tables/appdependencies)
63. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
64. [k6 documentation](https://grafana.com/docs/k6/latest/)

### Related distributed guides

- [Backend Guide 17 — Application observability](backend-application-observability-decision-guide.md)
- [Guide 02 — Communication](distributed-communication-network-protocols-decision-guide.md)
- [Guide 03 — Replication](distributed-data-replication-consistency-decision-guide.md)
- [Guide 06 — Messaging](distributed-messaging-event-driven-architecture-decision-guide.md)
- [Guide 10 — Resilience](distributed-resilience-fault-tolerance-decision-guide.md)
- [Guide 12 — Idempotency](distributed-idempotency-deduplication-retry-decision-guide.md)
- [Guide 13 — Streams](distributed-ordering-stream-processing-decision-guide.md)
- [Guide 14 — Workflows](distributed-workflow-orchestration-state-machines-decision-guide.md)
- [Guide 15 — Scheduling](distributed-scheduling-job-processing-decision-guide.md)


**Related handbook topics:** Guide 06 API Design; 07 Data Access; 08 Transaction Management; 09 CQRS; 10 Event Sourcing; 12 Error Contracts; 13 Caching; 14 Concurrency; 15 Background Jobs; 16 Application Security; SQL Server Observability & Troubleshooting Decision Guide.

**Verification status:** Markdown structure and code fence balance checked. C# compilation, SQL execution, Collector validation, Mermaid rendering, Redis/Azure integration, chaos and performance tests remain unexecuted. The core lab uses synthetic accounts, fixed tenant, loopback-only API, no authentication, no actual broker, and simplified internal transfers. The distributed extension provides an HTTP relay body and independent SQL consumer; assemble the relay host and configure instrumentation before execution. Production broker adapters, complete HA telemetry infrastructure, regional failover and real external settlement are extensions. It is not production-ready. Proposed thresholds and retention calculations require organizational approval. All benchmark cells intentionally remain TBD.
