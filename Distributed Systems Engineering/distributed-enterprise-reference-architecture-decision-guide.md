# Enterprise Distributed Systems Reference Architecture — Decision Guide

**Phase 03 · Guide 18 (final capstone) | Enterprise Engineering Knowledge Base | ADR-DS-018**  
**Baseline:** C# 14 / .NET 10, ASP.NET Core 10, EF Core 10, SQL Server 2022 compatibility 160, Redis, YARP, Azure Service Bus, Kafka, OpenTelemetry. **Status:** proposed reference architecture and educational laboratories; not an approved banking deployment.  
**Scope:** synthetic SGD payments, one authoritative subledger per consistency boundary, independent rail simulator and reporting consumer; a path from modular backend to isolated distributed cells. Never use actual customer data, payment credentials or live rails in these experiments.

This guide consolidates all 17 authored Phase 03 guides, rather than the original proposed sequence in the [master roadmap](enterprise-engineering-master-roadmap.md). The original roadmap used different grouping/numbering; the authored Guide IDs below govern cross-references. Contract/schema evolution was embedded in the messaging and workflow guides rather than authored separately; it is explicitly included here. The Phase 01 [database architecture](sql-server-enterprise-database-architecture-decision-guide.md) and Phase 02 [backend capstone](backend-enterprise-reference-architecture-decision-guide.md) remain prerequisites. All previous ADRs are proposals, not approvals. The reference architecture is deliberately evolutionary, not a mandate to deploy every listed technology.

## 01 — Core principles and mental models

A process boundary creates partial failure: a remote operation can execute but its response can disappear. A replicated database can be reachable but behind; a healthy API can lack authority; an available cache can contain an obsolete value. Treat these as independent states. An invariant is a statement that must hold at every authoritative commit, not a dashboard target. The architecture starts with business ownership, derives transaction boundaries, then selects transport, topology and recovery policy.

| Principle | Consequence | Counterexample |
|---|---|---|
| Local ACID for a local invariant | Reserve/capture/release in one SQL transaction | Debit in one service then credit over HTTP |
| Single writer per invariant boundary | Explicit home cell, resource-enforced epoch | Two regions approve the same available balance |
| Stable business identity | Same instruction survives retries, broker redelivery, restore | New UUID per retry |
| Durable acceptance | Acknowledge only after intent or effect commits | Return 202 then start detached task |
| Uncertainty is a state | Keep a hold or explicit obligation until evidence resolves it | Timeout interpreted as rejection |
| Narrow consistency scope | Per-account/tenant ownership, separate derived views | Global serial ordering for dashboards |
| Bounded resources | Admission, queue age, retry budget, protected settlement capacity | Unlimited retries during outage |
| Independent evidence | Compare accepted manifest, ledger and rail | Trust green traces or zero net aggregate |
| Evolvability | Versioned contracts, compatible migrations, replay tests | Rewrite old events in place |
| Fail closed on ambiguous financial authority | Temporary unavailability is preferable to double spend | Promote from health probe alone |

### 1.1 Correctness contract

Use signed minor units in the teaching subledger; production uses a complete double-entry chart of accounts with debit/credit conventions, currencies, value dates, FX, fees, interest, clearing, settlement finality, returns and period controls. Integer units avoid binary floating point; validate currency exponent, overflow and amount boundaries. An account's available amount is book balance minus active holds (plus approved credit facilities in real banking, omitted here). The following invariants are separate:

- **I1 identity:** `(tenant, operation type, business ID)` binds exact immutable instruction; repeat returns existing outcome or conflict, not a new effect.
- **I2 authorization:** maker and checker are distinct verified principals, with current permissions, exact revision and applicable risk policy; user-supplied tenant/actor fields are not authority.
- **I3 solvency:** available funds cannot be negative in this no-overdraft model; hold accounting serializes competing approvals.
- **I4 accounting:** capture creates exact expected signed legs and updates balances atomically; each account balance equals opening plus signed postings; no mutation of historical postings.
- **I5 settlement:** external reference remains stable; confirmed final evidence permits capture, definitive rejection permits release; ambiguity retains obligation.
- **I6 delivery:** each committed transition has immutable outbox intent; at-least-once publication is expected; inbox and local consumer effect commit together.
- **I7 ordering:** aggregate revision and optional committed stream position are not wall timestamps or broker offsets. Snapshot consumers may advance to newer full states; delta consumers must recover missing positions.
- **I8 authority:** stale workers and regional writers cannot mutate the protected resource; restored epochs must not regress.
- **I9 completeness:** independent accepted-instruction manifest and provider statements detect lost entire histories; aggregate conservation alone is insufficient.
- **I10 liveness:** under restored dependencies, fair capacity and valid authority, pending work eventually progresses or is durably routed to an accountable review owner. Liveness is conditional, not a universal promise.

### 1.2 Distributed reasoning foundations

CAP concerns consistency (linearizability in the theorem) and availability of operations during a partition, not a permanent choice of two letters. PACELC adds the latency/consistency tradeoff outside partition. Serializability orders transactions equivalently to a serial history; linearizability respects real-time operation precedence; neither automatically means durable external effects. Read-your-writes/session consistency requires a scoped position or authoritative read. Causal consistency preserves dependency order; eventual consistency allows convergence only with a suitable update model and eventual communication. An account balance is not a last-write-wins register. CRDTs can merge suitable counters/preferences, but bounded rights require an escrow protocol and proven invariant; do not merge arbitrary concurrent financial debits.

Clocks: UTC is for timestamps, `TimeProvider.GetTimestamp()` for elapsed budgets, Lamport for causal precedence, vector clocks for detecting concurrency under a membership model, hybrid logical clocks for approximate physical time plus logical tie-breaks. None independently proves commit order. Use transactionally assigned revision or log position where order matters. A timeout is an imperfect failure detector; consensus requires a quorum and appropriate timing assumptions for progress. Raft terms, votes, log matching and majority commit coordinate replicated control state; a leader term is not a fence unless the resource checks it. Do not build custom production consensus from the teaching simulators.

## 02 — Architecture and internal mechanisms

### 2.1 System context, ownership and trust boundaries

```mermaid
flowchart TB
 C[Corporate and retail clients] --> G[Global ingress / WAF]
 G --> A[Regional stamp A]
 G --> B[Regional stamp B]
 A --> P[Payments API / YARP]
 B --> P2[Payments API / YARP]
 P --> D[Directory / home-cell routing]
 P2 --> D
 D --> L[Authoritative payments and ledger SQL]
 L --> W[Durable settlement workers]
 W --> R[Independent payment rail]
 L --> O[Transactional outbox relay]
 O --> SB[Service Bus integration topic]
 SB --> V[Consumer SQL inbox and views]
 O --> K[Kafka analytics topic via independent delivery]
 K --> F[Risk analytics and fraud signals]
 F --> Q[Risk policy / review service]
 W --> Q
 P --> X[Redis derived catalog and advisory quota]
 L --> REC[Independent reconciliation]
 R --> REC
 V --> REC
```

Target only: the two regional stamps route to the correct home cell, not necessarily the nearest database. No shared writable database across independent financial owners. The local capstone uses two loopback API replicas, one SQL source database, an independent simulator database and an independently transactional consumer database on a disposable instance. That tests transaction boundaries but not physical failure isolation. Analytics, identity, actual risk decisions and regional deployment are explicit extension boundaries. Do not deploy the lab API publicly.

| Bounded context | Owns | Does not own | Contract |
|---|---|---|---|
| Identity & entitlements | Principal membership and policy inputs | Financial balance | Validated subject, tenant, role, revocation version |
| Payments + ledger (same local boundary initially) | Instructions, holds, postings, receipt, revision | External finality | Commands + status + immutable transition events |
| Risk & fraud | Versioned decisions, evidence, review cases | Ledger mutations | Decision bound to instruction hash and expiry |
| Settlement | Provider reference and delivery workflow | Independent provider books | Submit, status, verified outcome |
| Reporting | Derived views, generation, checkpoints | Financial authorization | Freshness and completeness metadata |
| Reconciliation | Independent manifest, discrepancies, closure evidence | Silent correction of ledger | Governed exception and compensating instruction |
| Platform | Directory, quotas, routing, telemetry, recovery control | Business approval | Authenticated configuration and epoch evidence |

Start with Phase 02 modular monolith; extract workers and reporting first, risk next when independent scaling/ownership warrants it. Keep payments/ledger together until cross-boundary invariant proof and capacity evidence justify separation. Service-per-table is not a bounded context. Use database roles and private network access to enforce ownership, not convention alone.

### 2.2 Network contracts and routing

```mermaid
sequenceDiagram
 participant C as Client
 participant G as Gateway
 participant P as Home-cell API
 participant S as SQL authority
 C->>G: POST stable payment ID
 G->>P: Authenticated route and remaining deadline
 P->>S: Create immutable instruction
 S->>S: Commit state and history/outbox
 S-->>P: Durable identity
 Note over C,P: Response may disappear
 C->>G: GET original payment ID
 G->>P: Route to authoritative owner
 P->>S: Read current state
 P-->>C: Status with revision
```

Public REST/JSON over TLS; internal gRPC/Protobuf when typed streaming or measured efficiency justifies it; SSE for one-way status notifications; WebSocket only for bidirectional use cases. HTTP/2 multiplexing changes connection balancing; L4 counts connections, L7 sees requests. HTTP/3/QUIC may improve some loss behavior but needs network compatibility. DNS/Service VIP for simple service discovery; registry watches require revisioned snapshots and bounded staleness; use Kubernetes EndpointSlice conditions for terminating endpoints. YARP for .NET route policy, Azure API Management for product governance, Front Door for global HTTP edge, Traffic Manager for DNS routing, Application Gateway for regional ingress when justified. Mesh/mTLS for workload identity and east-west controls if operational cost justified. Health and readiness are separate from liveness and financial authority. Drain connections before termination and preserve compatible schema versions. Never route or authorize using untrusted forwarded headers.

### 2.3 Data placement, replication and coordination

```mermaid
flowchart LR
 K[Tenant and account key] --> H[Stable hash to virtual bucket]
 H --> D[Authoritative bucket directory]
 D --> A[Cell A SQL / epoch 7]
 D --> B[Cell B SQL / epoch 4]
 A -. log replication .-> AR[Standby A]
 B -. log replication .-> BR[Standby B]
 Q[Independent recovery control] --> D
 Q --> A
 Q --> B
```

Partition tables for maintenance and local scan elimination; shard only when capacity/residency/noisy-neighbor evidence warrants it. Directory-based fixed buckets support incremental migration; use stable SHA-256 hash, not process-dependent `GetHashCode`. Range keys preserve locality but may hotspot; consistent hash or rendezvous reduces expected movement. A single hot account cannot be made independently writable by hashing without changing invariant semantics. Global indexes are derived and may lag; scatter-gather returns explicit partial completeness, never a misleading total. Cross-shard payments use durable outbound/inbound clearing obligations or Saga; not a pair of independent HTTP balance updates. Source clearing debit/credit and destination clearing debit/credit each commit locally, stable transfer identity prevents duplicated destination credit. A balanced global sum does not imply all settlements completed.

Directory migration: freeze source writes under resource lock, copy verified snapshot and CDC boundary, apply final changes, verify exact history, enable target with higher epoch, publish route. Before enabling target it is possible to safely abort if original authority still exclusive; after new writes, rollback means a higher-epoch reverse migration. Preserve independent manifest and archive. Redis Cluster slots or Cosmos DB logical partitions do not establish financial ownership. Global secondary indexes and read replicas need explicit freshness. For a minimum-version read, use authoritative SQL or wait boundedly until a scoped token is met; never compare epochs or sequence numbers across unrelated owners.

Synchronous replication may add remote acknowledgement latency and can sacrifice availability depending on configured requirements. Asynchronous commit admits potential loss of accepted history on forced promotion. SQL AG transport and redo lag differ; durable remote log does not imply immediately readable rows. Redis replication and eviction permit loss of derived keys; cache entries are not receipts. Regional quorum must survive intended failures: 5 voters in 2/2/1 placement retain majority after any single region loss assuming remaining connectivity. Independent fencing must prevent the old writer even if the network is asymmetric. Local epochs alone are insufficient across separately restored databases.

### 2.4 Financial workflow and settlement

```mermaid
stateDiagram-v2
 [*] --> AwaitingApproval
 AwaitingApproval --> Reserved: independent checker and hold
 AwaitingApproval --> Released: expiry or cancellation
 Reserved --> Released: cancel before dispatch
 Reserved --> Submitting: persist dispatch intent
 Submitting --> Unknown: timeout
 Submitting --> Confirmed: verified final result
 Submitting --> Rejected: definitive refusal
 Unknown --> Unknown: bounded status verification
 Unknown --> Confirmed: verified final result
 Unknown --> Rejected: definitive refusal
 Unknown --> Review: exhausted budget
 Submitting --> Review: unresolved evidence
 Confirmed --> Captured: atomic posting
 Rejected --> Released: release hold
 Captured --> [*]
 Released --> [*]
```

Risk/sanctions/fraud branches must be bound to exact instruction revision, policy version, expiry and identity. The target gates dispatch on all mandatory checks. Late or conflicting checks create review, not automatic approval. Real-time fraud stream is a signal source, not the authoritative decision: use event-time windows for velocity, corrections for late events, no implicit pass from missing data. In the executable-intent teaching path only maker-checker/hold are implemented; risk integration is a required extension, never pretend it passed. A supported durable engine (Temporal, Durable Functions, Dapr Workflow or Camunda for human-centric BPMN) is preferable for complex processes; a narrow SQL state machine demonstrates invariants without requiring another engine. Persist workflow definition version, command identities, activities, timers, history, owner/fence and next due time. Pure replay cannot call arbitrary wall clock, random or HTTP. Compensation is a new authorized transaction, never rollback of a remote side effect. 2PC is selective for short supported enlisted resource managers, not arbitrary HTTP rails. Unknown outcomes retain funds. Provider accepted/pending/final states must reflect actual contract; simulator returns immutable final status under permanent deduplication.

```mermaid
sequenceDiagram
 participant W as Worker
 participant L as Local SQL
 participant R as Independent rail
 participant N as Recovery worker
 W->>L: Claim and persist dispatch intent
 W->>R: Submit original provider reference
 R->>R: Commit immutable result
 Note over W,R: Response lost
 N->>L: Claim higher fence after expiry
 N->>R: Verify or safely replay same reference
 R-->>N: Original final evidence
 N->>L: Fenced confirmation and capture
 W->>L: Late completion
 L-->>W: Stale claim rejected
```

### 2.5 Messaging, ordering and stream processing

Source commits financial state, history and event together; relay claims with lease and publishes stable EventId; mark only after confirmed broker acceptance. Separate delivery rows per destination if both Service Bus and Kafka are required. One `SentUtc` cannot mean both destinations accepted. Consumer applies inbox and business effect in its own SQL transaction before ACK. Message ID and business identity differ. Broker duplicate window is an optimization, not an enduring invariant. Service Bus sessions can order related deliveries within a session; a relay that sends revisions out of order cannot repair business order merely by adding SessionId. Kafka partitions order appends, not necessarily original occurrence; key by tenant/payment for related events; broker offsets may contain gaps. Kafka transactions can atomically commit output records and input offsets within Kafka, not SQL and a rail. A monotonic latest-state projection is safe for full snapshots, not for additive deltas. Delta projectors require contiguous committed domain positions, durable buffering and gap recovery; don't jump to MAX. Global total order is costly; use narrowest scope. Logical clocks are for dependency tracking, not ledger commit ordering.

```mermaid
flowchart LR
 T[SQL commit] --> O[Immutable outbox]
 O --> R[Relay claim]
 R --> B[Broker confirm]
 B --> M[Mark delivery]
 B --> C[Consumer]
 C --> I[Atomic inbox + view]
 I --> A[ACK / offset commit]
 B -. lost confirm .-> R
 I -. crash before ACK .-> C
```

Event time vs ingestion vs processing time; watermarks are monotonic estimates, not proof all events exist. Tumbling windows for minute totals, hopping/sliding for velocity, session windows for activity; late facts produce revisioned corrections until allowed lateness expires, then durable review. Min active partition watermark with explicit idle policy, future timestamp rejection and bounded state. Stateful joins require time bounds and compatible partitioning; aggregate partial sums and counts rather than average of averages. Kafka Streams/Flink for stateful processing, Event Hubs for managed ingestion, Azure Stream Analytics for managed windows, Redis Streams for lower-risk derived workload. Checkpoint and state must align; restore compatible savepoints, replay into shadow generation, compare exact output before switching. Do not use a replay to resend financial provider calls.

### 2.6 Contract evolution and compatibility (cross-cutting consolidation)

Envelope `{eventId, tenantId, paymentId, revision, kind, amountMinor, currency, schemaVersion}`; source immutability and version binding matter. The inherited lab uses a fixed SGD V1 subset and typed SQL fields; transport adapter adds schema/currency without changing source payload. Store a schema registry compatibility policy for Kafka/Avro/Protobuf, and JSON schema tests for Service Bus. Add optional fields with safe defaults; do not reuse Protobuf field numbers; semantic changes require new event type/version even when syntactically compatible. Unknown required version is quarantined, not silently skipped. Test old reader/new writer and new reader/old writer; preserve old history. Expand DB schema, deploy compatible readers, backfill with stable checkpoint, deploy writers, verify lag/old clients, contract only after retirement. Upcast old facts in memory deterministically; do not mutate durable historical source. For rolling gateway and API upgrades maintain stable contracts and canary by tenant cohort. Version workflow definition separately from event schema; active work pinned or migrated with audited mapping. Dead-letter redrive preserves original event identity, not a new ID to bypass dedup.

### 2.7 Cache, resource protection and resilience

Redis L2, HybridCache L1 for approved derived data; cache-aside, expiration jitter, instance-local coalescing, bounded fallback. Durable invalidation outbox and version floors reject obsolete fills while fence remains valid; lost floor requires controlled reinitialization. Remote L1 may stay stale; authorize before returning cache; use minimum revision or SQL when freshness required. Avoid cache-based available funds, membership or settlement decisions. Cache failure does not authorize payments; protect SQL with distinct pools/reservations. Redis leases reduce duplicate polling only; compare-delete token, expiration may allow overlap, SQL fence controls effect. Cluster multi-key Lua requires same slot; failover can lose quota state. Strict global quotas use durable authority or fenced nonoverlapping grants, not approximate Redis counters.

```mermaid
flowchart TB
 R[Requests] --> G[Edge rate limit]
 G --> T[Tenant weighted token bucket]
 T --> P[Payment concurrency]
 T --> V[Optional read concurrency]
 Q[Durable accepted obligations] --> W[Reserved settlement workers]
 P --> S[SQL budget]
 V --> C[Redis cache]
 C --> F[Bounded SQL fallback]
 F --> S
 W --> S
 W --> E[Bounded rail calls]
```

Rate controls arrivals; concurrency controls occupancy; bounded queues control buffered work; backpressure propagates downstream limits; load shedding rejects before durable acceptance. Token bucket allows bounded bursts, GCRA controls arrival spacing, fixed windows permit boundary bursts, sliding log is exact but stores history. Use hierarchical tenant/global limits, weighted costs, DRR or weighted fairness, minimum reserved capacity for receipts and accepted settlement. ASP.NET Core limiter is local; Redis Lua soft fleet quota, durable grants for strict limits. AIMD/gradient controller under hard cap, never unbounded auto-tuning. TCP and HTTP flow control do not cap SQL connections. Bounded Channels with bounded producers, broker prefetch/lock duration aligned with service time, partition-affine workers. Reject 429 known quota, 503 capacity, respect Retry-After if replay safe. A later 429 cannot disprove earlier commit. End-to-end deadline includes queue, retries, network and execution; cancellation doesn't prove rollback. One retry owner, exponential backoff with full/equal/decorrelated jitter, finite retry budget, circuit breaker and dependency bulkheads. Hedging only approved independent reads under spare capacity, never financial mutation. Static stability before emergency autoscaling. Preserve accepted work even when rejecting new work.

### 2.8 Scheduling and batch closure

Cron schedules are launch hints; approved business calendar defines obligations. Persist business date, timezone, cutoff UTC, calendar version, stable occurrence ID. DST nonexistent/ambiguous local time policy explicit; monotonic elapsed time for delays, authority clock for leases. Duplicate schedulers materialize same frozen manifest atomically. Job claim, heartbeat, fence, stale-worker rejection, bounded retries and durable quarantine. Hangfire for application jobs; Quartz.NET clustered persistent store for complex calendars; Kubernetes CronJobs/ACA Jobs for finite launchers (ACA cron UTC). DAG with cycle detection and durable dependency results; per-item receipts and contiguous progress, not maximum completed ID. End-of-day closure compares independent expected instructions, postings, provider statements and pending/review cases. A successful container exit is not proof of financial close.

### 2.9 Observability and recovery

```mermaid
flowchart LR
 A[API] --> C[OTLP collector]
 W[Worker] --> C
 B[Consumer] --> C
 C --> M[Metrics / traces / logs]
 M --> S[SLOs and investigation]
 A --> D[Authoritative SQL evidence]
 W --> D
 D --> R[Independent reconciliation]
 E[Provider statement / accepted manifest] --> R
```

Use OpenTelemetry SDK, ActivitySource, Meter, ILogger, W3C traceparent/tracestate, span links for asynchronous work, bounded labels and redacted logs. Never encode account, payment ID or trace ID in metric labels. Durable business identity and trace identity separate. Collector buffering/export queues, independent pipeline health, head vs tail sampling (trace-affinity required), profiles and exemplars. RED/USE/golden signals plus queue age, consumer lag, unknown outcome age, oldest outbox, replication transport/redo lag, workflow age, invariant discrepancy. Trace critical path follows dependency edges, not summed parallel spans; cross-host clock skew matters. Prometheus/Grafana/Tempo/Loki or Azure Monitor/Application Insights. Sampled telemetry cannot prove absence of a payment. RPO is accepted-history loss tolerance; RTO time to recover a defined function, including financial verification. Restore isolated immutable backups, prove actual PITR and restore credentials. Regional evacuation: stop unsafe traffic, independently fence old authority, inspect retained history/manifest, reconcile provider evidence, allocate higher epoch, promote, gradually shift traffic, drain backlog, reconcile. Failback is a new higher-epoch migration. Never promote merely on Front Door/DNS health.

```mermaid
flowchart TD
 A[Detect regional loss] --> F{Exclusive fence verified?}
 F -- No --> H[Hold financial writes and investigate]
 F -- Yes --> V{Accepted history and provider evidence verified?}
 V -- No --> H
 V -- Yes --> E[Allocate non-regressing epoch]
 E --> P[Promote candidate]
 P --> T[Gradual traffic restoration]
 T --> R[Reconcile and drain]
 R --> C[Close recovery with evidence]
```

## 03 — Capability comparison matrices

| Decision | Simpler default | Distributed option | Escalation trigger | Cost / risk |
|---|---|---|---|---|
| Service boundary | Modular monolith | Independent cells/services | Scaling, team ownership, isolation | Network uncertainty and operational complexity |
| Storage | Single SQL authority | Directory-sharded SQL | Measured capacity/residency | Cross-shard workflow, migrations |
| Consistency | Local serializable invariant as needed | Scoped consensus / escrow | Distributed ownership unavoidable | Latency, availability tradeoff |
| Communication | REST | gRPC, broker | Streaming/latency/durable async | Compatibility and retries |
| Coordination | SQL transaction | etcd/managed consensus | Replicated control state | Quorum and operational safety |
| External effect | Local ACID when possible | Durable Saga | Independent rail | Holds, compensation, unknowns |
| Messaging | SQL outbox | Service Bus | Independent consumption | Delivery lag, dedup storage |
| Analytics | SQL projection | Kafka/Flink | Retained high-volume stream | State, replay, schema evolution |
| Cache | No cache / L1 | Redis L2 | Measured read amplification | Coherence, loss, fallback |
| Ingress | Stable DNS | YARP / APIM / global edge | Multiple nodes/governance | Shared dependency and route drift |
| Rate control | Local token bucket | Redis / durable rights | Fleet fairness/contractual cap | Clock/failover uncertainty |
| Workflow | SQL narrow lifecycle | Durable engine | Complex branching / human process | Replay and migration |
| Scheduler | Hosted worker | Quartz/Hangfire / platform jobs | Durable calendar or batch | Misfires, duplicate launch |
| Recovery | Verified backups | Regional standby | Approved RTO/RPO | Capacity and authority fencing |
| Telemetry | Native .NET | OTel collector/backend | Cross-service diagnosis | Sampling, cardinality, cost |
| Data/transport platform | Scope of guarantee | Appropriate use | Not sufficient for |
|---|---|---|---|
| SQL Server | Local ACID / unique keys | Financial source, receipt, inbox | External rail transaction |
| Azure Service Bus | Broker delivery, optional duplicate detection and sessions | Work commands and integration facts | SQL effect once forever |
| Kafka | Partition log; transactional Kafka processing | Analytics, replay, event history | Arbitrary SQL/HTTP atomicity |
| Redis | Atomic command on current primary; topology-dependent durability | Derived cache, soft quota | Durable financial receipt |
| Cosmos DB | Local logical partition transaction; configurable consistency | Independent document workloads | Unproved cross-account invariant |
| etcd / Consul | Supported replicated coordination primitives | Directory/leadership | Storage fence unless enforced |
| YARP | HTTP reverse proxy policies | .NET edge / internal proxy | Authorization by route alone |
| Temporal / Durable / Dapr / Camunda | Durable orchestration progress | Long-running work | Exactly-once arbitrary activity |
| Data class | Authority | Read policy | Loss handling |
|---|---|---|---|
| Ledger, holds, receipts | Home-cell SQL | Authoritative | Stop writes on uncertain history |
| Risk decision | Risk service evidence | Exact instruction revision | Fail closed mandatory checks |
| Rail final result | Provider | Original reference | Poll/review; hold retained |
| Payment view | Consumer SQL | Revision/freshness stated | Rebuild shadow generation |
| Catalog cache | SQL origin | Approved TTL | Bounded fallback |
| Telemetry | Diagnostics backend | Best effort | Investigate pipeline, not mutate money |
| Settlement run | Approved manifest + SQL | Exact item receipts | Resume missing obligations |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify business invariant] --> B{One authoritative transaction possible?}
 B -- Yes --> L[Keep local ACID]
 B -- No --> C{Independent external or shard boundary?}
 C -- Yes --> S[Durable Saga / clearing with stable identities]
 C -- No --> E[Reconsider domain boundaries]
 L --> D{Measured scale or residency need?}
 D -- No --> M[Modular backend + independent workers]
 D -- Yes --> P[Fixed virtual buckets and isolated cells]
 S --> R{Unknown outcome possible?}
 R -- Yes --> U[Verify original identity; retain obligation]
 R -- No --> V[Record definitive evidence]
 P --> F[Plan fenced migration and reconciliation]
```

Decision sequence: (1) identify authoritative business facts and legal/contractual requirements; (2) define invariants and fault model; (3) measure load and correlated dependencies; (4) pick smallest transaction/ownership scope that works; (5) design durable acceptance and ambiguity recovery; (6) choose communication and event contracts; (7) provision isolation and bounded capacity; (8) prove restoration and independent reconciliation; (9) record ADR and residual risk; (10) reassess with production evidence.

Do not adopt microservices to cure a missing SQL index, sharding to cure one hot key, consensus to cure an application race, a broker to hide synchronous failure, a cache to hide unbounded queries, or a mesh to substitute authorization. Select Service Bus for managed work and pub/sub with distinct durable subscriptions; Kafka for retained analytics and replay; both only when justified. Prefer existing supported orchestrator over a generic homegrown workflow engine. Select active-active stateless APIs plus single financial owner unless disjoint cell ownership is demonstrably enforced. For stronger RPO, verify synchronous commit requirements and failure behavior; no unsupported zero-loss claim. Quantify capacity, latency, regulatory constraints and operational skill before approval.

## 05 — Integrated implementation laboratories

### Capstone assembly and execution contract

The primary executable-intent path reuses the actual SQL/C# maker-checker workflow from Guide 14, not incompatible fragments from seventeen unrelated schemas. Labs A–E, H–J below retain its concrete code; Lab G retains its SQL consumer/outbox and Redis exercise. Lab F adds a gateway and messaging/telemetry adapters using the same envelope and table contract. This is an authored integration, not a tested turnkey repository. Copy code fences into the indicated files and run SQL batches in order; no need to run other guides' database setup scripts for this path. All examples use one fixed tenant, two accounts, and simulator final results; production risk dispatch gate, regional authority, true authentication, external provider and full GL are design extensions, not implemented in this core. The original Guide 14 schema has per-payment fences, not a regional write gate; apply the separate regional exercise to a disposable Guide 17 database instead of pretending a local fence proves regional exclusion. The lab is a single SQL instance with three independent databases/transactions, not physical multi-region isolation.

```text
WorkflowLab/
  Rules/Reducer.cs
  Node/Program.cs              # source API + bounded worker (Lab E)
  Gateway/Program.cs           # separate YARP host (Lab F)
  Gateway/appsettings.json
  Relay/                       # adapter exercise (Lab F; assemble host)
  Consumer/                    # adapter exercise (Lab F; assemble host)
  Tests/ReducerTests.cs
  Bench/Program.cs
  source.sql                   # Labs B and C
  rail.sql                     # Lab D
  integration.sql              # Lab G
  status.js                    # Lab J
```

Execution order: A (SDK/project setup), B+C (source), D (rail), G (outbox/inbox schemas), E (API/worker), F (gateway and integration adapters), H/I/J (controlled tests). Lab H direct SQL tests require stopping workers first. Relay/consumer adapters require broker namespace/topic/subscription provisioning and host assembly. Use local or isolated remote SQL Server on macOS; verify platform support (especially ARM). Use disposable credentials, no real data, pinned package versions and independent least-privilege roles in production. The lab command strings deliberately permit TrustServerCertificate only for isolated development. No production authentication claim.

### Lab A — Environment, pure reducer and replay

Use a disposable SQL Server instance, Redis and .NET 10 SDK. No real payment credentials or production data. On macOS ARM, use a supported remote x64 SQL Server test host if the local image is unsupported; check vendor platform support rather than assuming emulation is production-safe. SQL scripts run on fresh databases. Set connection strings through user secrets or environment variables, not source control. The example APIs below bind loopback and use a fixed synthetic tenant; they are not production authentication examples.

```bash
dotnet new sln -n WorkflowLab
dotnet new classlib -n Rules -f net10.0
dotnet new web -n Node -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add Rules Node Tests
dotnet add Node reference Rules
dotnet add Tests reference Rules
dotnet add Node package Microsoft.Data.SqlClient
dotnet add Node package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Node package StackExchange.Redis
dotnet add Node package Microsoft.Extensions.Http.Resilience
```

Pin resolved compatible package versions and commit lock files after restore in your actual environment. The following reducer demonstrates replay of accepted facts; SQL enforces stronger actor, hold and lease guards. Domain time is part of the accepted fact, not retrieved from the local system during replay.

```csharp
namespace Rules;
public enum Stage { AwaitingApproval, Reserved, Submitting, Unknown,
    Confirmed, Rejected, Captured, Released, Review }
public sealed record Fact(long Revision, string Kind, DateTimeOffset At);
public sealed record Snapshot(long Revision, Stage Stage);
public static class Reducer
{
    public static Snapshot Apply(Snapshot s, Fact f)
    {
        if (f.Revision != checked(s.Revision + 1))
            throw new InvalidOperationException("History gap");
        var next = (s.Stage, f.Kind) switch
        {
            (Stage.AwaitingApproval, "Reserved") => Stage.Reserved,
            (Stage.AwaitingApproval, "Released") => Stage.Released,
            (Stage.Reserved, "Released") => Stage.Released,
            (Stage.Reserved, "Submitting") => Stage.Submitting,
            (Stage.Submitting or Stage.Unknown, "Unknown") => Stage.Unknown,
            (Stage.Submitting or Stage.Unknown, "Confirmed") => Stage.Confirmed,
            (Stage.Submitting or Stage.Unknown, "Rejected") => Stage.Rejected,
            (Stage.Submitting or Stage.Unknown, "Review") => Stage.Review,
            (Stage.Confirmed, "Captured") => Stage.Captured,
            (Stage.Rejected, "Released") => Stage.Released,
            _ => throw new InvalidOperationException("Illegal history")
        };
        return new(f.Revision, next);
    }
    public static Snapshot Replay(IEnumerable<Fact> history) =>
        history.Aggregate(new Snapshot(1, Stage.AwaitingApproval), Apply);
}
```

Start event revision 1 is validated separately by the history reader. Do not sort corrupt history to conceal duplicate/gap errors; read authoritative sequence and validate the start record, exact payload and version. A true event-sourced reducer must also reconstruct all data and policy decisions; this teaching reducer reconstructs lifecycle only.

### Lab B — SQL durable workflow, maker-checker and hold

Use integer minor units; fixed accounts 1 (customer) and 2 (clearing) and two fixed principals. Production needs tenant-aware account entitlements, real authentication, immutable audit records, currency and limits. The SQL procedures own transactions, no ambient transaction or implicit transactions. All writes to payment state use the procedures; callers are trusted service identities, not raw client parameters. Script is self-contained for one isolated database.

```sql
CREATE DATABASE WorkflowDecisionLab;
GO
ALTER DATABASE WorkflowDecisionLab SET COMPATIBILITY_LEVEL=160;
GO
USE WorkflowDecisionLab;
GO
CREATE TABLE dbo.Member(TenantId int NOT NULL, ActorId int NOT NULL,
 CanMake bit NOT NULL,CanCheck bit NOT NULL,Active bit NOT NULL,
 PRIMARY KEY(TenantId,ActorId));
INSERT dbo.Member VALUES(1,10,1,0,1),(1,20,0,1,1),(1,30,1,1,1);
CREATE TABLE dbo.Account(TenantId int NOT NULL,AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL,BookMinor bigint NOT NULL,HeldMinor bigint NOT NULL,
 PRIMARY KEY(TenantId,AccountId),CHECK(HeldMinor>=0 AND BookMinor>=HeldMinor));
INSERT dbo.Account VALUES(1,1,100000,100000,0),(1,2,50000,50000,0);
CREATE TABLE dbo.Payment(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Maker int NOT NULL,Checker int NULL,AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 100000000),
 State varchar(20) NOT NULL CHECK(State IN ('AwaitingApproval','Reserved','Submitting','Unknown','Confirmed','Rejected','Captured','Released','Review')),
 Revision bigint NOT NULL,DefinitionVersion int NOT NULL,ApprovalDue datetime2 NOT NULL,
 DueUtc datetime2 NOT NULL,Owner uniqueidentifier NULL,Fence bigint NOT NULL DEFAULT 0,
 LeaseUntil datetime2 NULL,DispatchAttempts int NOT NULL DEFAULT 0,Evidence nvarchar(200) NULL,
 PRIMARY KEY(TenantId,PaymentId),CHECK(Checker IS NULL OR Checker<>Maker),
 FOREIGN KEY(TenantId,Maker) REFERENCES dbo.Member(TenantId,ActorId),
 FOREIGN KEY(TenantId,Checker) REFERENCES dbo.Member(TenantId,ActorId));
CREATE TABLE dbo.History(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,ActorId int NULL,
 RecordedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(), Evidence nvarchar(200) NULL,
 DefinitionVersion int NOT NULL,
 PRIMARY KEY(TenantId,PaymentId,Revision),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId));
CREATE TABLE dbo.Posting(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 AccountId int NOT NULL,SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,PaymentId,AccountId),
 FOREIGN KEY(TenantId,PaymentId) REFERENCES dbo.Payment(TenantId,PaymentId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,Revision bigint NOT NULL,
 Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,CreatedUtc datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2 NULL,Owner uniqueidentifier NULL,Fence bigint NOT NULL DEFAULT 0,LeaseUntil datetime2 NULL,
 UNIQUE(TenantId,PaymentId,Revision),FOREIGN KEY(TenantId,PaymentId,Revision) REFERENCES dbo.History(TenantId,PaymentId,Revision));
CREATE INDEX IX_Payment_Due ON dbo.Payment(State,DueUtc,LeaseUntil);
GO
-- Internal helper; grant no direct execute to public application roles.
CREATE OR ALTER PROC dbo.AppendFact @TenantId int,@PaymentId uniqueidentifier,@ActorId int=NULL
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 THROW 51000,'Requires transaction',1;
 INSERT dbo.History(TenantId,PaymentId,Revision,Kind,ActorId,Evidence,DefinitionVersion)
 SELECT TenantId,PaymentId,Revision,State,@ActorId,Evidence,DefinitionVersion
 FROM dbo.Payment WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 INSERT dbo.Outbox(TenantId,PaymentId,Revision,Kind,AmountMinor)
 SELECT TenantId,PaymentId,Revision,State,AmountMinor FROM dbo.Payment
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
END;
GO
CREATE OR ALTER PROC dbo.CreatePayment @TenantId int,@PaymentId uniqueidentifier,@Maker int,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @TenantId IS NULL OR @TenantId<>1 OR @PaymentId IS NULL OR @Maker IS NULL OR @AmountMinor IS NULL OR @AmountMinor NOT BETWEEN 1 AND 100000000 THROW 51001,'Invalid input',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Maker AND Active=1 AND CanMake=1) THROW 51003,'Unauthorized',1;
 DECLARE @old bigint,@oldMaker int;
 SELECT @old=AmountMinor,@oldMaker=Maker FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NOT NULL
 BEGIN
 IF @old<>@AmountMinor OR @oldMaker<>@Maker THROW 51002,'Identity conflict',1;
 COMMIT; RETURN;
 END;
 DECLARE @due datetime2=DATEADD(minute,10,SYSUTCDATETIME());
 INSERT dbo.Payment(TenantId,PaymentId,Maker,AmountMinor,State,Revision,DefinitionVersion,ApprovalDue,DueUtc)
 VALUES(@TenantId,@PaymentId,@Maker,@AmountMinor,'AwaitingApproval',1,1,@due,@due);
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Maker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROC dbo.Approve @TenantId int,@PaymentId uniqueidentifier,@Checker int,@ExpectedRevision bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Checker IS NULL OR @ExpectedRevision IS NULL THROW 51001,'Invalid input',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Checker AND Active=1 AND CanCheck=1) THROW 51003,'Unauthorized',1;
 DECLARE @state varchar(20),@maker int,@oldChecker int,@amount bigint,@rev bigint,@due datetime2;
 SELECT @state=State,@maker=Maker,@oldChecker=Checker,@amount=AmountMinor,@rev=Revision,@due=ApprovalDue
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @state IS NULL OR @maker=@Checker THROW 51003,'Unauthorized',1;
 -- Idempotent approval acknowledgement even if later workflow steps completed.
 IF @oldChecker=@Checker BEGIN COMMIT; RETURN; END;
 IF @state<>'AwaitingApproval' OR @rev<>@ExpectedRevision OR @due<=SYSUTCDATETIME() THROW 51004,'State conflict',1;
 UPDATE dbo.Account SET HeldMinor=HeldMinor+@amount WHERE TenantId=@TenantId AND AccountId=1 AND BookMinor-HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
 UPDATE dbo.Payment SET Checker=@Checker,State='Reserved',Revision=Revision+1,DueUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Checker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
-- Timer or maker cancellation. Timer is a trusted internal command, never a public flag.
CREATE OR ALTER PROC dbo.CancelOrExpire @TenantId int,@PaymentId uniqueidentifier,@Maker int=NULL,@Timer bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 BEGIN TRY BEGIN TRAN;
 IF @Timer=0 AND NOT EXISTS(SELECT 1 FROM dbo.Member WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND ActorId=@Maker AND Active=1 AND CanMake=1) THROW 51003,'Unauthorized',1;
 DECLARE @state varchar(20),@m int,@due datetime2,@amount bigint;
 SELECT @state=State,@m=Maker,@due=ApprovalDue,@amount=AmountMinor FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @state IS NULL THROW 51004,'Missing',1;
 IF @Timer=1 AND (@state<>'AwaitingApproval' OR @due>SYSUTCDATETIME()) BEGIN COMMIT; RETURN; END;
 IF @Timer IS NULL OR (@Timer=0 AND (@Maker IS NULL OR @Maker<>@m)) THROW 51003,'Unauthorized',1;
 IF @state='Released' BEGIN COMMIT; RETURN; END;
 IF @state NOT IN ('AwaitingApproval','Reserved') THROW 51004,'Cannot cancel after dispatch',1;
 IF @state='Reserved'
 BEGIN
 UPDATE dbo.Account SET HeldMinor=HeldMinor-@amount WHERE TenantId=@TenantId AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 END;
 UPDATE dbo.Payment SET State='Released',Revision=Revision+1,Owner=NULL,LeaseUntil=NULL WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact @TenantId,@PaymentId,@Maker;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Approval is the atomic reservation point. A failed funds check leaves the instruction awaiting approval and may be retried before expiry; define sticky rejection policy separately. Checker rejection is modeled as a distinct authorized command in the target transition table; this core implements maker cancellation and timer expiry only. Production grants must separate maker, checker, timer and worker procedure access and derive identity from authentication; `@Timer` must not be client-controlled. Authorization uses role membership, not individual account entitlements; fixed account universe deliberately simplifies the lab. Approval retries return current status, not an immutable HTTP response. Avoid exposing membership or payment existence to unauthorized callers.

### Lab C — Fenced workers, durable retry and atomic capture

Claim one due instance. The worker must use a unique owner per process incarnation and retain the returned revision and fence. A claim of Submitting/Unknown increments dispatch attempts even if the worker crashes before calling the rail; this conservative accounting avoids infinite crash loops. A separate claim on Reserved persists dispatch intent before any rail call. No call is made directly from Reserved. On exhaustion, transition to Review, retaining the hold. For simplicity, claims and transitions use fixed 30-second leases; long-running activities need renewable leases, bounded provider calls and a distinct heartbeat protocol.

```sql
CREATE OR ALTER PROC dbo.Claim @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL THROW 51001,'Invalid owner',1;
 ;WITH candidate AS (
 SELECT TOP(1) * FROM dbo.Payment WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE State IN ('Reserved','Submitting','Unknown','Confirmed','Rejected')
 AND DueUtc<=SYSUTCDATETIME() AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME())
 ORDER BY DueUtc,PaymentId)
 UPDATE candidate SET Owner=@Owner,Fence=Fence+1,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME()),
 DispatchAttempts=DispatchAttempts+CASE WHEN State IN ('Submitting','Unknown') AND DispatchAttempts<6 THEN 1 ELSE 0 END
 OUTPUT inserted.PaymentId,inserted.State,inserted.Revision,inserted.Fence,inserted.AmountMinor,inserted.DispatchAttempts;
END;
GO
CREATE OR ALTER PROC dbo.Transition
 @PaymentId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint,@Revision bigint,
 @Next varchar(20),@Evidence nvarchar(200)=NULL,@DelaySeconds int=0,@InjectFailure bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL OR @Fence IS NULL OR @Revision IS NULL OR @Next IS NULL OR @DelaySeconds IS NULL OR @DelaySeconds NOT BETWEEN 0 AND 3600 THROW 51001,'Invalid transition',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @state varchar(20),@actualOwner uniqueidentifier,@actualFence bigint,@rev bigint,@until datetime2,@amount bigint,@attempt int;
 SELECT @state=State,@actualOwner=Owner,@actualFence=Fence,@rev=Revision,@until=LeaseUntil,@amount=AmountMinor,@attempt=DispatchAttempts
 FROM dbo.Payment WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1 AND PaymentId=@PaymentId;
 IF @state IS NULL OR @actualOwner IS NULL OR @actualOwner<>@Owner OR @actualFence<>@Fence OR @rev<>@Revision OR @until IS NULL OR @until<=SYSUTCDATETIME() THROW 51007,'Stale claim',1;
 IF NOT ((@state='Reserved' AND @Next='Submitting') OR
 (@state IN ('Submitting','Unknown') AND @Next IN ('Confirmed','Rejected','Unknown','Review')) OR
 (@state='Confirmed' AND @Next='Captured') OR (@state='Rejected' AND @Next='Released')) THROW 51004,'Illegal transition',1;
 IF @Next IN ('Confirmed','Rejected') AND NULLIF(@Evidence,'') IS NULL THROW 51008,'Evidence required',1;
 IF @Next='Unknown' AND @attempt>=6 THROW 51004,'Review required',1;
 IF @Next='Captured'
 BEGIN
 UPDATE dbo.Account SET BookMinor=BookMinor-@amount,HeldMinor=HeldMinor-@amount WHERE TenantId=1 AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 IF @InjectFailure=1 THROW 51009,'Injected rollback',1;
 UPDATE dbo.Account SET BookMinor=BookMinor+@amount WHERE TenantId=1 AND AccountId=2;
 IF @@ROWCOUNT<>1 THROW 51006,'Clearing missing',1;
 INSERT dbo.Posting VALUES(1,@PaymentId,1,-@amount),(1,@PaymentId,2,@amount);
 END;
 IF @Next='Released'
 BEGIN
 UPDATE dbo.Account SET HeldMinor=HeldMinor-@amount WHERE TenantId=1 AND AccountId=1 AND HeldMinor>=@amount;
 IF @@ROWCOUNT<>1 THROW 51006,'Hold discrepancy',1;
 END;
 UPDATE dbo.Payment SET State=@Next,Revision=Revision+1,Evidence=COALESCE(@Evidence,Evidence),
 DueUtc=DATEADD(second,@DelaySeconds,SYSUTCDATETIME()),Owner=NULL,LeaseUntil=NULL
 WHERE TenantId=1 AND PaymentId=@PaymentId;
 EXEC dbo.AppendFact 1,@PaymentId;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

Evidence is supplied by a trusted adapter that validates the provider response. Merely passing a nonempty string is not cryptographic verification; production must validate provider identity, signature, immutable reference, amount, currency and finality. The lab uses permanent provider idempotency and a bounded retry count; after the sixth dispatch claim, the worker may choose Review without a final network call. Never add a timeout-based release transition. Local capture/release failures can leave the state Confirmed/Rejected until retry or operator intervention; alert on age and classify persistent failures. Real recovery epochs must be enforced outside a restored database; the local fence only protects a single non-regressing authority.

### Lab D — Independent settlement simulator and unknown outcomes

Use a separate database and independent connection. A real external rail can acknowledge acceptance rather than final settlement; this simulator intentionally returns immutable final results. It has no real external side effects. The same provider reference is permanently bound to amount. A threshold determines deterministic success/rejection for testing. Querying an absent reference returns no receipt, not proof that a concurrent submission cannot later commit.

```sql
CREATE DATABASE WorkflowRailLab;
GO
USE WorkflowRailLab;
GO
CREATE TABLE dbo.RailReceipt(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),Outcome varchar(20) NOT NULL CHECK(Outcome IN ('Confirmed','Rejected')),
 PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.Submit @TenantId int,@PaymentId uniqueidentifier,@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51100,'Transaction owner required',1;
 IF @TenantId<>1 OR @TenantId IS NULL OR @PaymentId IS NULL OR @AmountMinor IS NULL OR @AmountMinor<=0 THROW 51101,'Invalid',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @old bigint;
 SELECT @old=AmountMinor FROM dbo.RailReceipt WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @old IS NULL INSERT dbo.RailReceipt VALUES(@TenantId,@PaymentId,@AmountMinor,CASE WHEN @AmountMinor<=90000 THEN 'Confirmed' ELSE 'Rejected' END);
 ELSE IF @old<>@AmountMinor THROW 51102,'Identity conflict',1;
 COMMIT;
 SELECT Outcome FROM dbo.RailReceipt WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

A rail crash after COMMIT but before returning the result is indistinguishable from a timeout before dispatch to the caller. The recovery worker repeats the original reference under this simulator's permanent deduplication contract. Production should prefer status verification; if provider idempotency expires or finality is uncertain, stop automatic resubmission and escalate. Record raw evidence in protected storage and persist a reference/digest in the workflow history. An independent callback can be persisted by inbox before dispatching the state transition; the core uses polling/replay rather than implementing the callback server.

```mermaid
sequenceDiagram
 participant W as Worker A
 participant S as Workflow DB
 participant R as Rail DB
 participant B as Worker B
 W->>S: Persist Submitting
 W->>R: Submit stable reference
 R->>R: Commit receipt
 Note over W,R: Acknowledgement lost
 W->>S: Unknown if lease still valid
 B->>S: Claim higher fence
 B->>R: Repeat original reference
 R-->>B: Existing final receipt
 B->>S: Confirm then capture atomically
 W->>S: Old fence rejected
```

### Lab E — ASP.NET Core, EF Core, durable worker and scheduling

The following core program illustrates the API and worker in the same host for convenience; production deploys them independently. Run two loopback nodes with different ports and a shared core connection string. Fixed synthetic maker 10 and checker 20 are route-specific identities, not authentication; anyone with access can act as either. Never bind publicly. Use real JWT validation and derive actor/tenant from authenticated identity, then revalidate membership in SQL. SqlClient procedure calls own transactions; EF is used only for read models. No automatic retry of arbitrary SQL commands; durable retries are driven by state. All commands use typed parameters via the helper (size for strings). `Rail` points to independent database. The worker uses a fresh connection per call and does not retain a DbContext across iterations.

```csharp
// Node/Program.cs
using System.Data;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
var b = WebApplication.CreateBuilder(args);
var core = b.Configuration.GetConnectionString("Core") ?? throw new Exception("Core required");
var rail = b.Configuration.GetConnectionString("Rail") ?? throw new Exception("Rail required");
b.Services.AddSingleton(new Store(core, rail));
b.Services.AddDbContext<ReadDb>(o => o.UseSqlServer(core));
b.Services.AddHostedService<Worker>();
b.Services.AddProblemDetails();
var app = b.Build();
app.UseExceptionHandler();
app.Use(async (ctx, next) => { ctx.Response.Headers.CacheControl = "no-store"; await next(ctx); });
app.MapPost("/payments/{id:guid}", async (Guid id, Instruction req, Store store, CancellationToken ct) =>
{
    if (id == Guid.Empty || req.AmountMinor is < 1 or > 100000000) return Results.BadRequest();
    try { await store.Exec("dbo.CreatePayment", ct, Store.P("@TenantId",1), Store.P("@PaymentId",id), Store.P("@Maker",10), Store.P("@AmountMinor",req.AmountMinor));
        return Results.Accepted($"/payments/{id}",new {id}); }
    catch(SqlException e) { return Error(e); }
});
app.MapPost("/payments/{id:guid}/approve", async (Guid id, Approval req, Store store, CancellationToken ct) =>
{
    if(req.Revision<1) return Results.BadRequest();
    try { await store.Exec("dbo.Approve",ct,Store.P("@TenantId",1),Store.P("@PaymentId",id),Store.P("@Checker",20),Store.P("@ExpectedRevision",req.Revision)); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Error(e); }
});
app.MapPost("/payments/{id:guid}/cancel", async (Guid id, Store store, CancellationToken ct) =>
{
    try { await store.Exec("dbo.CancelOrExpire",ct,Store.P("@TenantId",1),Store.P("@PaymentId",id),Store.P("@Maker",10)); return Results.Accepted($"/payments/{id}"); }
    catch(SqlException e) { return Error(e); }
});
app.MapGet("/payments/{id:guid}", async (Guid id, ReadDb db, CancellationToken ct) =>
{
    var p=await db.Payments.AsNoTracking().Where(p=>p.TenantId==1 && p.PaymentId==id)
        .Select(p=>new {p.PaymentId,p.State,p.Revision,p.AmountMinor,p.ApprovalDue,p.DefinitionVersion}).SingleOrDefaultAsync(ct);
    return p is null ? Results.NotFound() : Results.Ok(p);
});
app.Run(b.Configuration["LabUrl"] ?? "http://127.0.0.1:5081");
static IResult Error(SqlException e)=>e.Number switch
{
    51001=>Results.BadRequest(),51003=>Results.StatusCode(403),
    51002 or 51004 or 51005=>Results.Conflict(new {code="instruction_conflict"}),
    _=>Results.Problem(statusCode:503,title:"Outcome may be unknown; verify original identity")
};
record Instruction(long AmountMinor);
record Approval(long Revision);
public sealed class PaymentRow
{
    public int TenantId {get;set;}
    public Guid PaymentId {get;set;}
    public string State {get;set;}="";
    public long Revision {get;set;}
    public long AmountMinor {get;set;}
    public DateTime ApprovalDue {get;set;}
    public int DefinitionVersion {get;set;}
}
public sealed class ReadDb(DbContextOptions<ReadDb> options):DbContext(options)
{
    public DbSet<PaymentRow> Payments=>Set<PaymentRow>();
    protected override void OnModelCreating(ModelBuilder m)=>m.Entity<PaymentRow>().ToTable("Payment").HasKey(x=>new{x.TenantId,x.PaymentId});
}
public sealed record Claim(Guid Id,string State,long Revision,long Fence,long Amount,int Attempts);
public sealed class Store(string core,string rail)
{
    public static SqlParameter P(string name,object value)=>value switch
    {
        int x=>new(name,SqlDbType.Int){Value=x},
        long x=>new(name,SqlDbType.BigInt){Value=x},
        Guid x=>new(name,SqlDbType.UniqueIdentifier){Value=x},
        bool x=>new(name,SqlDbType.Bit){Value=x},
        string x=>new(name,SqlDbType.NVarChar,200){Value=x},
        _=>throw new ArgumentException("Unsupported parameter")
    };
    static SqlCommand Cmd(SqlConnection cn,string proc,SqlParameter[] args)
    {
        var cmd=new SqlCommand(proc,cn){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
        cmd.Parameters.AddRange(args);return cmd;
    }
    public async Task Exec(string proc,CancellationToken ct,params SqlParameter[] args)
    {
        await using var cn=new SqlConnection(core);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,proc,args);await cmd.ExecuteNonQueryAsync(ct);
    }
    public async Task<Claim?> ClaimNext(Guid owner,CancellationToken ct)
    {
        await using var cn=new SqlConnection(core);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,"dbo.Claim",[P("@Owner",owner)]);
        await using var r=await cmd.ExecuteReaderAsync(ct);
        return await r.ReadAsync(ct)?new(r.GetGuid(0),r.GetString(1),r.GetInt64(2),r.GetInt64(3),r.GetInt64(4),r.GetInt32(5)):null;
    }
    public async Task<string> Submit(Claim c,CancellationToken ct)
    {
        await using var cn=new SqlConnection(rail);await cn.OpenAsync(ct);
        await using var cmd=Cmd(cn,"dbo.Submit",[P("@TenantId",1),P("@PaymentId",c.Id),P("@AmountMinor",c.Amount)]);
        var result=(string?)await cmd.ExecuteScalarAsync(ct);
        return result is "Confirmed" or "Rejected" ? result : throw new InvalidOperationException("Unverified outcome");
    }
    public async Task Expire(CancellationToken ct)
    {
        // Poll durable due times; each candidate is rechecked atomically by procedure.
        var ids=new List<Guid>();
        await using(var cn=new SqlConnection(core))
        {
            await cn.OpenAsync(ct);
            await using var cmd=new SqlCommand("SELECT TOP(16) PaymentId FROM dbo.Payment WHERE TenantId=1 AND State='AwaitingApproval' AND ApprovalDue<=SYSUTCDATETIME() ORDER BY ApprovalDue",cn){CommandTimeout=5};
            await using var r=await cmd.ExecuteReaderAsync(ct);
            while(await r.ReadAsync(ct)) ids.Add(r.GetGuid(0));
        }
        foreach(var id in ids) await Exec("dbo.CancelOrExpire",ct,P("@TenantId",1),P("@PaymentId",id),P("@Timer",true));
    }
    public Task Move(Claim c,Guid owner,string next,string? evidence,int delay,CancellationToken ct)=>
        Exec("dbo.Transition",ct,P("@PaymentId",c.Id),P("@Owner",owner),P("@Fence",c.Fence),P("@Revision",c.Revision),
            P("@Next",next),new SqlParameter("@Evidence",SqlDbType.NVarChar,200){Value=(object?)evidence??DBNull.Value},P("@DelaySeconds",delay));
}
public sealed class Worker(Store store,ILogger<Worker> log):BackgroundService
{
    readonly Guid owner=Guid.NewGuid();
    protected override async Task ExecuteAsync(CancellationToken stop)
    {
        using var timer=new PeriodicTimer(TimeSpan.FromMilliseconds(500));
        while(await timer.WaitForNextTickAsync(stop))
        {
            try
            {
                await store.Expire(stop);
                for(int i=0;i<8;i++)
                {
                    var c=await store.ClaimNext(owner,stop);if(c is null)break;
                    string next; string? evidence=null; int delay=0;
                    switch(c.State)
                    {
                        case "Reserved":next="Submitting";break;
                        case "Confirmed":next="Captured";break;
                        case "Rejected":next="Released";break;
                        case "Submitting":case "Unknown":
                            if(c.Attempts>=6){next="Review";break;}
                            try { next=await store.Submit(c,stop);evidence=$"simulator:{c.Id}:{next}"; }
                            catch(SqlException) { next="Unknown";delay=Math.Min(60,1<<c.Attempts)+Random.Shared.Next(0,3); }
                            catch(InvalidOperationException) { next="Review"; }
                            break;
                        default:throw new InvalidOperationException("Unexpected claim");
                    }
                    await store.Move(c,owner,next,evidence,delay,stop);
                }
            }
            catch(OperationCanceledException) when(stop.IsCancellationRequested){return;}
            catch(Exception e){log.LogWarning("Worker cycle failed: {Type}",e.GetType().Name);}
        }
    }
}
```

The worker does not call the rail in a SQL transaction. It persists the next retry due time and retains the original reference. Connection open time plus command time can exceed the lease; stale completions are rejected and another worker recovers. Set connection timeout in the lab connection strings, e.g. 3 seconds; real providers need total deadlines and cancellation. A claim budget is not a guarantee every attempt actually dispatched. Permanent SQL errors should become incidents rather than repeated polling indefinitely. The worker currently uses bounded cycles, not separate protected worker pools. Start a second process by setting `LabUrl=http://127.0.0.1:5082`. Use a disposable database and synthetic credentials:

```bash
export ConnectionStrings__Core='Server=localhost;Database=WorkflowDecisionLab;Integrated Security=false;User ID=lab_user;Password=REPLACE;Encrypt=true;TrustServerCertificate=true;Connect Timeout=3'
export ConnectionStrings__Rail='Server=localhost;Database=WorkflowRailLab;Integrated Security=false;User ID=lab_user;Password=REPLACE;Encrypt=true;TrustServerCertificate=true;Connect Timeout=3'
dotnet run --project Node --no-launch-profile
# another terminal with same environment, different port
LabUrl=http://127.0.0.1:5082 dotnet run --project Node --no-launch-profile
```

TrustServerCertificate is only for isolated development certificates. Replace with trusted TLS and managed identity/least-privilege credentials where supported. `LabUrl` must remain loopback. Use different identities for maker, checker, worker and read adapters in production; do not give worker direct table modification rights. Core examples require assembly into projects, not a prebuilt repository.

### Lab F — Gateway, integration transport, risk contract and telemetry

This lab extends the primary API without replacing its tables. First run the API nodes from E; add the gateway separately. The gateway limiter protects local capacity only; a global or per-tenant policy requires authenticated identity and coordinated quotas. Use no unsafe automatic retries or mutation mirroring. In production TLS, JWT validation, trusted forwarded headers, private backend paths and resource authorization are mandatory. Local fixed-actor routes remain intentionally insecure and loopback-only.

```bash
dotnet new web -n Gateway -f net10.0
dotnet sln add Gateway
dotnet add Gateway package Yarp.ReverseProxy
```

```csharp
// Gateway/Program.cs
using Microsoft.AspNetCore.RateLimiting;
using System.Threading.RateLimiting;
var b=WebApplication.CreateBuilder(args);
b.Services.AddReverseProxy().LoadFromConfig(b.Configuration.GetSection("ReverseProxy"));
b.Services.AddRateLimiter(o=>{
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("payments",p=>{p.PermitLimit=16;p.QueueLimit=0;});
});
var app=b.Build();
app.UseRateLimiter();
app.MapReverseProxy();
app.Run("http://127.0.0.1:5070");
```

```json
{
  "ReverseProxy": {
    "Routes": {
      "payments": { "ClusterId": "bank", "Match": { "Path": "/payments/{**rest}" }, "RateLimiterPolicy": "payments" }
    },
    "Clusters": {
      "bank": { "LoadBalancingPolicy": "PowerOfTwoChoices", "Destinations": {
        "a": { "Address": "http://127.0.0.1:5081/" },
        "b": { "Address": "http://127.0.0.1:5082/" }
      } }
    }
  }
}
```

Run `dotnet run --project Gateway --no-launch-profile`. Send POST/GET through 5070; preserve original ID across retries. To add active health, first expose a readiness endpoint that checks actual dependency eligibility with bounded timeout, then configure YARP active health path and policy. Do not route based on fabricated health. Readiness checks must not be used as write authority or cause every replica to restart when SQL unavailable. A separate receipt lookup limiter and worker pool is required for production isolation.

**Broker adapter contract.** Lab G defines `dbo.ClaimEvent`, `dbo.MarkEvent`, and `dbo.ApplyNotice`. Use the returned fields, not a new event ID; construct Notice with explicit Currency="SGD" and SchemaVersion=1. Require both fields on the wire (missing values fail validation). The source outbox has one destination marker, so choose Service Bus OR Kafka for the lab; for both, add per-destination delivery table atomically at source commit and independent claims/marks. In production use workload identity with least privilege, provision a durable subscription first, and record trace context separately from business identity. Source order by CreatedUtc is not a domain ordering guarantee; the consumer applies monotonic full-state snapshots. The snippets below are adapter functions, not a complete hosted worker. Use bounded loops and SQL helper from E (or equivalent helper targeting correct database). Validate trusted source, schema, type, range, exact amount and currency; reject unauthorized or conflicting envelopes into governed quarantine. Never use an untrusted message to approve/capture.

```csharp
// Shared V1 transport envelope (fixed SGD source contract)
public sealed record Notice(Guid EventId,int TenantId,Guid PaymentId,long Revision,
    string Kind,long AmountMinor,string Currency,int SchemaVersion);
public sealed record Delivery(Notice Notice,long Fence);
public static class Contract
{
    public static void Check(Notice n)
    {
        string[] kinds=["AwaitingApproval","Reserved","Submitting","Unknown","Confirmed","Rejected","Captured","Released","Review"];
        if(n.EventId==Guid.Empty || n.PaymentId==Guid.Empty || n.TenantId!=1 || n.Revision<1 ||
           n.AmountMinor is <1 or >100000000 || n.Currency!="SGD" || n.SchemaVersion!=1 || !kinds.Contains(n.Kind))
            throw new InvalidDataException("Invalid V1 envelope");
    }
}
```

```csharp
// Service Bus adapter; requires Azure.Messaging.ServiceBus package.
using Azure.Messaging.ServiceBus;
using System.Text.Json;
static async Task Publish(ServiceBusSender sender,Delivery delivery,Guid owner,
    Func<Guid,Guid,long,CancellationToken,Task> mark,CancellationToken ct)
{
    Contract.Check(delivery.Notice);
    var message=new ServiceBusMessage(BinaryData.FromObjectAsJson(delivery.Notice))
    {
        MessageId=delivery.Notice.EventId.ToString("D"),
        ContentType="application/json",Subject="payment.snapshot.v1"
    };
    // If sessions enabled, set SessionId to tenant/payment and use a session receiver.
    await sender.SendMessageAsync(message,ct);
    await mark(delivery.Notice.EventId,owner,delivery.Fence,ct);
}
static async Task Consume(ProcessMessageEventArgs args,
    Func<Notice,CancellationToken,Task> apply)
{
    Notice n;
    try {
        if(args.Message.Body.ToMemory().Length>65536 || args.Message.Subject!="payment.snapshot.v1")
            throw new InvalidDataException("Envelope size/type");
        n=args.Message.Body.ToObjectFromJson<Notice>()??throw new InvalidDataException("Missing notice");
        Contract.Check(n);
        if(args.Message.MessageId!=n.EventId.ToString("D"))throw new InvalidDataException("Identity mismatch");
    } catch(Exception e) when(e is JsonException or InvalidDataException) {
        await args.DeadLetterMessageAsync(args.Message,"InvalidContract",cancellationToken:args.CancellationToken);return;
    }
    // apply calls dbo.ApplyNotice in the separate consumer DB and returns after commit.
    await apply(n,args.CancellationToken);
    await args.CompleteMessageAsync(args.Message,args.CancellationToken);
}
```

Create `ServiceBusProcessor` with `AutoCompleteMessages=false`, `MaxConcurrentCalls=4`, `PrefetchCount=8`, a bounded auto-lock renewal duration and explicit error handler. `mark` calls `dbo.MarkEvent` with returned event ID, owner, fence; SQL expiry may make mark fail after send, requiring same-ID resend. A transient consumer error is not success; let redelivery occur under bounded policy. Production distinguishes permanent SQL payload/unique conflicts from transient ones, quarantines with evidence and prevents infinite poison loops. Do not skip failures and then checkpoint beyond missing work. Service Bus duplicate detection is scoped to configured history window [official documentation](https://learn.microsoft.com/azure/service-bus-messaging/duplicate-detection); the SQL inbox remains authoritative.

```csharp
// Kafka alternative adapter; requires Confluent.Kafka. A single sequential consumer loop.
using Confluent.Kafka;
using System.Text.Json;
static async Task KafkaPublish(IProducer<string,string> producer,string topic,Notice n,CancellationToken ct)
{
    Contract.Check(n);
    await producer.ProduceAsync(topic,new Message<string,string>{Key=$"{n.TenantId}:{n.PaymentId:D}",Value=JsonSerializer.Serialize(n)},ct);
}
static async Task KafkaConsume(IConsumer<string,string> consumer,
    Func<Notice,CancellationToken,Task> apply,CancellationToken ct)
{
    while(!ct.IsCancellationRequested)
    {
        var record=consumer.Consume(ct);
        var n=JsonSerializer.Deserialize<Notice>(record.Message.Value)??throw new InvalidDataException();
        Contract.Check(n);
        if(record.Message.Key!=$"{n.TenantId}:{n.PaymentId:D}")throw new InvalidDataException("Key mismatch");
        await apply(n,ct); // durable SQL transaction
        consumer.Commit(record); // only after effect; stop/recover on failure
    }
}
```

Producer configuration `EnableIdempotence=true`, `Acks=Acks.All`; consumer `EnableAutoCommit=false`, `EnableAutoOffsetStore=false`, unique group per projection, compatible topic retention and rebalance policy. Producer idempotence does not dedup relay restart by business ID; SQL inbox still needed. Stop on malformed event rather than continue and commit a later position; production quarantine must be durable and authorized with explicit completeness policy. Consumer timeout/rebalance can cause duplicate delivery; commit only processed contiguous partition work. For parallel processing use partition-affine bounded workers and checkpoint coordination; no arbitrary Task.WhenAll on one partition. Kafka is an alternative relay destination for this source snapshot lab, not a complete fraud stream deployment.

**Risk extension contract (not wired into the core).** A mandatory risk decision is immutable `(tenant, payment, instruction revision, policy version, decision ID, result, expiry, evidence reference)`. Before changing Reserved to Submitting, SQL must atomically verify all expected mandatory branch results against the approved instruction version; handle revocation and expiry. Never permit dispatch on absence of risk result. The following pure gate illustrates validation; authoritative persistence and transactional checks are required separately.

```csharp
public sealed record CheckResult(string Name,long InstructionRevision,string PolicyVersion,
    bool Passed,DateTimeOffset ExpiresAt);
public static bool MayDispatch(long revision,string policy,DateTimeOffset now,
    IReadOnlyList<CheckResult> facts)
{
    string[] required=["sanctions","fraud","risk"];
    return required.All(name=>{
        var matching=facts.Where(x=>x.Name==name).ToArray();
        return matching.Length==1 && matching[0].Passed && matching[0].InstructionRevision==revision &&
            matching[0].PolicyVersion==policy && matching[0].ExpiresAt>now;
    });
}
```

For analytics, derive one immutable `Captured` fact per payment from deduplicated transition events, not one amount per snapshot. Partition by account/tenant where needed, use minute event-time windows and late corrections with output key `(tenant, window start, policy version)` and monotonically versioned replacement. Source snapshots omit event time in this adapter: add immutable recorded timestamp to source envelope in a compatible schema before using event-time analytics. Do not invent timestamp from consumer arrival and label it event time. Guide 13 has executable-intent clock/window reducer exercises.

**Read-side resilience and cache extension.** The core source GET intentionally reads authoritative SQL. Do not add a cache for its authorization or minimum-revision contract. The following separate catalog-only adapter uses a bounded origin semaphore and Redis cache-aside. Cache failures fall back only if a permit is available; the semaphore is shared per host and not a fleet-wide budget. Use a trusted normalized key, positive finite TTL, bounded payload, and a separately authorized data source. In production use provider timeouts, cache telemetry, coalescing, invalidation/version floors (Guide 08), separate resource pools and a controlled fallback policy. This adapter is not wired into the source API.

```csharp
using StackExchange.Redis;
public sealed class CatalogReader(IDatabase cache)
{
    private readonly SemaphoreSlim originGate=new(8,8);
    public async Task<string?> Read(string publicSku,Func<CancellationToken,Task<string?>> origin,
        CancellationToken ct)
    {
        if(string.IsNullOrWhiteSpace(publicSku)||publicSku.Length>64 ||
           publicSku.Any(c=>!char.IsAsciiLetterOrDigit(c)&&c!='-'))
            throw new ArgumentException("Invalid SKU");
        RedisKey key=$"catalog:v1:{publicSku}";
        try {
            var value=await cache.StringGetAsync(key).WaitAsync(ct);
            if(value.HasValue)return value.ToString();
        } catch(RedisException) { /* count failure; never authorize using cache */ }
        if(!await originGate.WaitAsync(0,ct))throw new InvalidOperationException("Origin capacity exhausted");
        try {
            var value=await origin(ct);
            if(value is not null && value.Length<=16384)
                try { await cache.StringSetAsync(key,value,TimeSpan.FromSeconds(20+Random.Shared.Next(11))).WaitAsync(ct); }
                catch(RedisException) { /* record cache degradation */ }
            return value;
        } finally { originGate.Release(); }
    }
}
```

Register one shared `ConnectionMultiplexer` and one `CatalogReader` per process; map capacity exception to 503, not an unbounded retry. `WaitAsync(ct)` limits the caller's wait, not the underlying Redis operation; configure Redis transport timeouts and measure outstanding commands. The cache is for public catalog only; if mutable catalog data needs stronger freshness add the version floor protocol. No negative caching here. This narrow adapter does not implement HybridCache coalescing.

```csharp
// Separate replay-safe upstream GET client; not the payment rail submit path.
// Requires Microsoft.Extensions.Http.Resilience and Polly.
using Microsoft.Extensions.Http.Resilience;
using Polly;
b.Services.AddHttpClient("catalog-upstream",c=>{
    c.BaseAddress=new Uri("http://127.0.0.1:5099/");
    c.Timeout=Timeout.InfiniteTimeSpan;
}).AddStandardResilienceHandler(o=>{
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
    o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(600);
    o.Retry.MaxRetryAttempts=1;
    o.Retry.UseJitter=true;
    o.Retry.BackoffType=DelayBackoffType.Exponential;
    o.Retry.DisableForUnsafeHttpMethods();
    o.CircuitBreaker.MinimumThroughput=10;
    o.CircuitBreaker.SamplingDuration=TimeSpan.FromSeconds(10);
    o.RateLimiter.DefaultRateLimiterOptions.PermitLimit=8;
    o.RateLimiter.DefaultRateLimiterOptions.QueueLimit=0;
});
```

An upstream simulator must be provided separately. A generic pipeline is not a complete retry budget across the fleet. The settlement worker continues using durable state and original provider identity. Test deadline propagation, cancellation, Retry-After and rejection rates independently. Never layer an additional generic retry around the same upstream client.

**Instrumentation extension.** Add packages `OpenTelemetry.Extensions.Hosting`, `OpenTelemetry.Instrumentation.AspNetCore`, `OpenTelemetry.Instrumentation.Http`, `OpenTelemetry.Exporter.OpenTelemetryProtocol` to Node/Gateway/Relay/Consumer as appropriate. Insert registrations before Build and configure `OTEL_EXPORTER_OTLP_ENDPOINT=http://127.0.0.1:4317` for a local collector. Use distinct service names. Never attach raw payment data to attributes.

```csharp
using OpenTelemetry.Resources;
using OpenTelemetry.Trace;
using OpenTelemetry.Metrics;
// insert into Node registrations before Build
b.Services.AddOpenTelemetry().ConfigureResource(r=>r.AddService("bank.payments"))
    .WithTracing(t=>t.AddAspNetCoreInstrumentation().AddHttpClientInstrumentation()
        .AddSource("Bank.Workflow").AddOtlpExporter())
    .WithMetrics(m=>m.AddAspNetCoreInstrumentation().AddMeter("Bank.Workflow").AddOtlpExporter());
```

```csharp
using System.Diagnostics;
using System.Diagnostics.Metrics;
public static class BankTelemetry
{
    public static readonly ActivitySource Source=new("Bank.Workflow");
    public static readonly Meter Meter=new("Bank.Workflow");
    public static readonly Counter<long> Attempts=Meter.CreateCounter<long>("bank.workflow.attempts");
    public static readonly Histogram<double> Duration=Meter.CreateHistogram<double>("bank.workflow.duration","s");
    public static async Task Observe(string operation,Func<Task> work)
    {
        using var a=Source.StartActivity(operation);
        var start=Stopwatch.GetTimestamp(); var outcome="ok";
        try { await work(); }
        catch { outcome="error";a?.SetStatus(ActivityStatusCode.Error);throw; }
        finally { Attempts.Add(1,new KeyValuePair<string,object?>("outcome",outcome));
            Duration.Record(Stopwatch.GetElapsedTime(start).TotalSeconds,new KeyValuePair<string,object?>("outcome",outcome)); }
    }
}
```

For delayed workflow execution, persist validated originating context separately and create a new activity with a link when appropriate. Trace headers are untrusted diagnostic inputs; strip baggage with sensitive fields. The SQL lab doesn't persist context by default. For local Collector contrib config (debug only, no sensitive fields), verify installed version supports the components:

```yaml
receivers:
  otlp:
    protocols:
      grpc:
        endpoint: 0.0.0.0:4317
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
    endpoint: 0.0.0.0:8889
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
```

Expose ports only on loopback in local container deployment. Prometheus scrape endpoint; confirm actual exported names/units before query. Production exporters require TLS, bounded persistent queues where supported, retry limits, redaction and telemetry health. If Collector stops, financial effect still commits; independently verify SQL. Full Grafana/Tempo/Loki or Azure Monitor setup is covered in Guide 16.

### Lab G — Outbox, inbox, callbacks and Redis coordination

Publication and acknowledgement are separate from business transactions. The outbox contains immutable transition envelopes, with `EventId`, payment, revision, kind, amount and tenant. A relay must preserve exact payload identity across retries. Claim and mark are atomic SQL statements; claim can expire and be reclaimed. An old relay may publish after losing its lease, so downstream deduplication is essential. The core implements SQL claim/mark and consumer projection; actual broker adapter is an exercise.

```sql
USE WorkflowDecisionLab;
GO
CREATE OR ALTER PROC dbo.ClaimEvent @Owner uniqueidentifier
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Transaction owner required',1;
 IF @Owner IS NULL THROW 51001,'Invalid owner',1;
 ;WITH c AS(SELECT TOP(1) * FROM dbo.Outbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
 WHERE SentUtc IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<=SYSUTCDATETIME()) ORDER BY CreatedUtc,EventId)
 UPDATE c SET Owner=@Owner,Fence=Fence+1,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.PaymentId,inserted.Revision,inserted.Kind,inserted.AmountMinor,inserted.Fence;
END;
GO
CREATE OR ALTER PROC dbo.MarkEvent @EventId uniqueidentifier,@Owner uniqueidentifier,@Fence bigint
AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.Outbox SET SentUtc=SYSUTCDATETIME(),Owner=NULL,LeaseUntil=NULL
 WHERE EventId=@EventId AND Owner=@Owner AND Fence=@Fence AND SentUtc IS NULL AND LeaseUntil>SYSUTCDATETIME();
 IF @@ROWCOUNT<>1 THROW 51007,'Stale relay',1;
END;
GO
CREATE DATABASE WorkflowConsumerLab;
GO
USE WorkflowConsumerLab;
GO
CREATE TABLE dbo.Inbox(EventId uniqueidentifier PRIMARY KEY,TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,
 UNIQUE(TenantId,PaymentId,Revision));
CREATE TABLE dbo.PaymentView(TenantId int NOT NULL,PaymentId uniqueidentifier NOT NULL,
 Revision bigint NOT NULL,Kind varchar(20) NOT NULL,AmountMinor bigint NOT NULL,PRIMARY KEY(TenantId,PaymentId));
GO
CREATE OR ALTER PROC dbo.ApplyNotice @EventId uniqueidentifier,@TenantId int,@PaymentId uniqueidentifier,@Revision bigint,@Kind varchar(20),@AmountMinor bigint
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51200,'Transaction owner required',1;
 IF @EventId IS NULL OR @TenantId IS NULL OR @PaymentId IS NULL OR @Revision IS NULL OR @Kind IS NULL OR @AmountMinor IS NULL OR @Revision<1 OR @AmountMinor<=0 THROW 51201,'Invalid notice',1;
 BEGIN TRY BEGIN TRAN;
 DECLARE @old uniqueidentifier,@r bigint,@k varchar(20),@a bigint,@t int,@p uniqueidentifier;
 SELECT @old=EventId,@r=Revision,@k=Kind,@a=AmountMinor,@t=TenantId,@p=PaymentId FROM dbo.Inbox WITH(UPDLOCK,HOLDLOCK) WHERE EventId=@EventId;
 IF @old IS NOT NULL
 BEGIN
 IF @r<>@Revision OR @k<>@Kind OR @a<>@AmountMinor OR @t<>@TenantId OR @p<>@PaymentId THROW 51202,'Payload conflict',1;
 COMMIT; RETURN;
 END;
 INSERT dbo.Inbox VALUES(@EventId,@TenantId,@PaymentId,@Revision,@Kind,@AmountMinor);
 DECLARE @current bigint;
 SELECT @current=Revision FROM dbo.PaymentView WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 IF @current IS NULL INSERT dbo.PaymentView VALUES(@TenantId,@PaymentId,@Revision,@Kind,@AmountMinor);
 ELSE IF @Revision>@current UPDATE dbo.PaymentView SET Revision=@Revision,Kind=@Kind,AmountMinor=@AmountMinor WHERE TenantId=@TenantId AND PaymentId=@PaymentId;
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
```

The consumer implements a latest-state view, not a contiguous-history projector: late older revisions remain in inbox but cannot regress current state. A different EventId for the same revision violates uniqueness and must be quarantined. An ordered financial consumer requiring all transitions must instead enforce contiguous committed revisions and recover gaps (Guide 13). Authenticate event producer and schema before applying. Use Azure Service Bus `MessageId=EventId`, PeekLock, Complete after SQL commit; abandon transient failures and quarantine permanent payload conflicts with bounded retry policy. Broker acceptance then SQL marking is not atomic; repeat send on uncertainty with same EventId. Use a durable subscription provisioned before publication, not an ephemeral topic subscription. No actual broker is required to test the SQL boundary.

Redis advisory lease reduces redundant status polling only. Use one shared `ConnectionMultiplexer` per process, atomic SET NX with TTL and compare-delete; never allow Redis failure to authorize financial writes.

```csharp
using StackExchange.Redis;
static async Task PollOnce(IDatabase redis,Guid id,Func<Task> poll)
{
    RedisKey key=$"workflow:poll:{id:N}";
    RedisValue token=Guid.NewGuid().ToString("N");
    if(!await redis.StringSetAsync(key,token,TimeSpan.FromSeconds(10),When.NotExists))return;
    try { await poll(); }
    finally
    {
        await redis.ScriptEvaluateAsync("if redis.call('GET',KEYS[1]) == ARGV[1] then return redis.call('DEL',KEYS[1]) else return 0 end",[key],[token]);
    }
}
```

The lease can expire while polling; poll must be safe to repeat, and result recording must validate SQL owner/fence. Redis outages can degrade polling optimization; use bounded authoritative fallback. Do not use cached workflow state for approval or release. In a real callback handler, maintain a separate durable inbox keyed by provider and callback identity, bind exact payload, and atomically persist a pending outcome fact. Acknowledge only after commit. A trusted resolver applies the fact using the same workflow lock and verifies current state; callbacks are not direct public invocations of `Transition`. If callback arrives before intent, retain it for review without accepting it as authoritative. If both polling and callbacks deliver same final evidence, deduplicate by provider reference and effect identity; conflicting final outcomes are incidents.

### Lab H — Concurrency, timers and fault injection

Stop API workers before controlled SQL drills. Run in fresh database, use unique IDs and reset only by recreating disposable lab databases. No fault switch in production. Example manual steps:

```sql
USE WorkflowDecisionLab;
DECLARE @id uniqueidentifier='10000000-0000-0000-0000-000000000001';
EXEC dbo.CreatePayment 1,@id,10,12500;
EXEC dbo.Approve 1,@id,20,1;
SELECT State,Revision,Checker FROM dbo.Payment WHERE PaymentId=@id;
SELECT * FROM dbo.Account;
-- expected Reserved, revision 2, held 12500, book unchanged.
```

Two concurrent identical CreatePayment calls must yield one row and one start history. Repeat same ID with changed amount: conflict. Create using actor 30 and attempt self-approval as 30: reject even though both roles are active. Two checker sessions race to approve; only one reservation may commit. Revoke role in separate session; membership lock serializes the decision with revocation. Timer race: in isolated SQL setup set approval deadline to the near future before starting the two sessions; the timer checks after row lock. Test cancel racing dispatch: either release before intent or persist intent and reject cancellation, never both. SQL deadlocks are allowed technical failures; retry same identity after checking state, not by inventing a new payment.

Fencing drill: claim Reserved as worker A; record Submitting using the returned fields; claim Submitting again. Pause A beyond lease; claim as B, use new fence, attempt A completion with old values and expect 51007. B submits same reference, records confirmed evidence, then claims Confirmed and captures. Test injected failure in capture: pass `@InjectFailure=1` to `Transition` as current owner, confirm rollback of debit and hold; after lease expires retry with new fence and no injection. Verify rail receipt remains committed. Test cancellation after Submitting: reject and retain hold. Inject lost acknowledgement by committing rail Submit manually and killing the worker before transition; next worker repeats stable reference. For genuine network fault use isolated proxy or network partition between worker and rail, not merely throw after return. Stop rail until attempts exhaust; payment stays Review with hold. Do not manually release Review without verified outcome and authorized resolution.

### Lab I — Independent reconciliation and architecture tests

Quiesce acceptance and workers for a consistent teaching snapshot. Cross-database queries on one instance are convenient for inspection, not a general distributed snapshot; across hosts capture manifests/watermarks and independent rail exports. The following checks should return no rows. Independent source of expected instruction manifests and external receipts is required to detect wholesale loss; internal checks alone cannot detect all missing history.

```sql
USE WorkflowDecisionLab;
-- Expected exact postings, not just sum-zero.
WITH Expected AS(
 SELECT TenantId,PaymentId,1 AccountId,-AmountMinor SignedMinor FROM dbo.Payment WHERE State='Captured'
 UNION ALL SELECT TenantId,PaymentId,2,AmountMinor FROM dbo.Payment WHERE State='Captured')
SELECT 'MissingOrWrong' AS Issue,* FROM (SELECT * FROM Expected EXCEPT SELECT * FROM dbo.Posting) x
UNION ALL SELECT 'ExtraOrWrong',* FROM (SELECT * FROM dbo.Posting EXCEPT SELECT * FROM Expected) y;
-- Book balance reconstructed from opening and actual ledger.
SELECT a.* FROM dbo.Account a OUTER APPLY(SELECT SUM(p.SignedMinor) Delta FROM dbo.Posting p WHERE p.TenantId=a.TenantId AND p.AccountId=a.AccountId)x
WHERE a.BookMinor<>a.OpeningMinor+COALESCE(x.Delta,0);
-- Holds reconstructed from active reserved obligations.
SELECT a.* FROM dbo.Account a OUTER APPLY(SELECT SUM(p.AmountMinor) ExpectedHeld FROM dbo.Payment p WHERE p.TenantId=a.TenantId AND a.AccountId=1 AND p.State IN ('Reserved','Submitting','Unknown','Confirmed','Rejected','Review'))h
WHERE a.HeldMinor<>COALESCE(h.ExpectedHeld,0);
-- History continuity and current revision agreement.
SELECT p.PaymentId FROM dbo.Payment p OUTER APPLY(SELECT COUNT_BIG(*) N,MIN(Revision) Lo,MAX(Revision) Hi FROM dbo.History h WHERE h.TenantId=p.TenantId AND h.PaymentId=p.PaymentId)h
WHERE h.N<>p.Revision OR h.Lo<>1 OR h.Hi<>p.Revision;
SELECT p.PaymentId FROM dbo.Payment p LEFT JOIN dbo.History h ON h.TenantId=p.TenantId AND h.PaymentId=p.PaymentId AND h.Revision=p.Revision WHERE h.Kind IS NULL OR h.Kind<>p.State;
-- Every history fact has exactly one outbox (unique constraint prevents extras).
SELECT h.PaymentId,h.Revision FROM dbo.History h LEFT JOIN dbo.Outbox o ON o.TenantId=h.TenantId AND o.PaymentId=h.PaymentId AND o.Revision=h.Revision WHERE o.EventId IS NULL OR o.Kind<>h.Kind;
-- External final evidence mismatch or orphaned external settlement.
SELECT p.PaymentId,p.State,r.Outcome FROM dbo.Payment p LEFT JOIN WorkflowRailLab.dbo.RailReceipt r ON r.TenantId=p.TenantId AND r.PaymentId=p.PaymentId
WHERE (p.State IN ('Confirmed','Captured') AND (r.Outcome IS NULL OR r.Outcome<>'Confirmed' OR r.AmountMinor<>p.AmountMinor))
OR (p.State='Released' AND r.Outcome='Confirmed') OR (p.State='Rejected' AND (r.Outcome IS NULL OR r.Outcome<>'Rejected'));
SELECT r.* FROM WorkflowRailLab.dbo.RailReceipt r LEFT JOIN dbo.Payment p ON p.TenantId=r.TenantId AND p.PaymentId=r.PaymentId WHERE p.PaymentId IS NULL;
-- Nonterminal obligations are not necessarily errors: age and exposure report.
SELECT State,COUNT_BIG(*) Instances,SUM(AmountMinor) AmountMinor,MIN(DueUtc) OldestDue FROM dbo.Payment WHERE State NOT IN ('Captured','Released') GROUP BY State;
```

A pending provider-confirmed payment is an outstanding obligation, not a reconciliation success; report it by age. The exact external match check above is partial: production also verifies immutable currency/destination, provider finality, all reversals and independent manifests. Never rely solely on aggregate sums: two opposite incorrect postings may cancel numerically.

```csharp
// Tests/ReducerTests.cs
using Rules;
using Xunit;
public class ReducerTests
{
    static Fact F(long n,string kind)=>new(n,kind,DateTimeOffset.UnixEpoch.AddSeconds(n));
    [Xunit.Fact] public void ReplayIsRepeatable()
    {
        Fact[] facts=[F(2,"Reserved"),F(3,"Submitting"),F(4,"Unknown"),F(5,"Confirmed"),F(6,"Captured")];
        Assert.Equal(Reducer.Replay(facts),Reducer.Replay(facts));
        Assert.Equal(Stage.Captured,Reducer.Replay(facts).Stage);
    }
    [Xunit.Fact] public void UnknownCannotRelease()=>Assert.Throws<InvalidOperationException>(()=>
        Reducer.Replay([F(2,"Reserved"),F(3,"Submitting"),F(4,"Unknown"),F(5,"Released")]));
    [Xunit.Fact] public void GapFails()=>Assert.Throws<InvalidOperationException>(()=>Reducer.Replay([F(3,"Reserved")]));
    [Xunit.Fact] public void DuplicateFails()=>Assert.Throws<InvalidOperationException>(()=>Reducer.Replay([F(2,"Reserved"),F(2,"Reserved")]));
    [Xunit.Fact] public void DomainHasNoInfrastructureReferences()=>Assert.DoesNotContain(typeof(Reducer).Assembly.GetReferencedAssemblies(),a=>a.Name!.Contains("SqlClient")||a.Name.Contains("EntityFramework")||a.Name.Contains("Redis"));
}
```

Extend with real-provider Testcontainers integration fixtures (not supplied): apply SQL scripts using batch splitting on GO, inject connections to isolated databases, use independent parallel connections, assert actual row counts and values after each fault. Test authorization with production-like validated identities and separate principals, not only fixed routes. Add golden historical replay fixtures per definition version; test transitions exhaustively across state and input combinations, with generated legal/illegal histories and duplicate facts. Architecture tests should reject dependencies from pure workflow decision code to I/O, DateTime.UtcNow, Random and unrecorded configuration. Assembly-reference checks alone cannot detect all nondeterminism; use analyzers and engine replay tests. No knowledge assessment; all tests are engineering verification.

### Lab J — Benchmarking and chaos engineering

Microbenchmark pure reducer replay using BenchmarkDotNet; add a console project referencing Rules and package BenchmarkDotNet. Warmup, allocations and history length are important; do not compare this pure function directly with distributed engine throughput.

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Rules;
BenchmarkRunner.Run<ReplayBench>();
[MemoryDiagnoser]
public class ReplayBench
{
    [Params(10,100,1000)] public int Length{get;set;}
    private Fact[] facts=[];
    [GlobalSetup] public void Setup()
    {
        facts=Enumerable.Range(2,Length).Select(i=>new Fact(i,i==2?"Reserved":i==3?"Submitting":"Unknown",DateTimeOffset.UnixEpoch)).ToArray();
    }
    [Benchmark] public Snapshot Replay()=>Reducer.Replay(facts);
}
```

This synthetic history tests repeated Unknown transitions, deliberately not the core's bounded-attempt SQL policy. Use open-loop k6 for status reads and separate acceptance load (unique operation IDs from a deterministic manifest; do not mix reused IDs with unique throughput). Seed a known payment before status benchmark. Preserve independent command manifest and reconcile after write workload. Example:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{status:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:20,maxVUs:80}},thresholds:{http_req_duration:['p(95)<250'],checks:['rate>0.99'],dropped_iterations:['count==0']}};
export default function(){const r=http.get(`http://127.0.0.1:5081/payments/${__ENV.PAYMENT_ID}`);check(r,{'status 200':x=>x.status===200});}
```

Report offered/admitted/completed payments separately, p50/p95/p99 latency, queue wait, activity attempts, workflow transition rate, history bytes, SQL CPU/log writes, Redis timeouts, unknown age and reconciliation discrepancy counts. Benchmark cold and warm workers, 1/2/4 worker processes, no fault versus rail outage, approval bursts, duplicate storms, history growth. Stop experiments on financial invariant violation, unexpected host traffic, database log saturation or hold exposure beyond lab budget. Restore connectivity, drain bounded backlog, verify original identities and exact postings, then reset disposable data. Chaos matrix: kill worker after intent, after rail commit, after local capture, after publish confirm; lose Redis; stop SQL; expire lease; inject delayed approval; deploy incompatible reducer in a separate test; restore older snapshot in isolation. Never run failover experiments against live payment rails. No measured benchmark numbers are claimed; collect actual results in the following table.

| Run | Workload | Offered/s | Completed/s | p95 | p99 | Max unknown age | Discrepancies |
|---|---|---:|---:|---:|---:|---:|---:|
| Baseline | status/read mix | TBD | TBD | TBD | TBD | TBD | TBD |
| Worker crash | settlement | TBD | TBD | TBD | TBD | TBD | TBD |
| Rail outage | settlement | TBD | TBD | TBD | TBD | TBD | TBD |
| Recovery | backlog drain | TBD | TBD | TBD | TBD | TBD | TBD |

### Capstone cross-guide failure exercises (after core labs)

Use the source guide's own disposable database/schema for each separate experiment; never combine incompatible tables. These integration contracts are mandatory evidence for the target design, not claims that the core already implements them.

| Source guide | Extension exercise | Acceptance evidence |
|---|---|---|
| 01 / 04 | Partition two API nodes; expire simulated owner and test quorum placement | Only current fence can commit; no quorum means no new ownership |
| 02 / 09 | Route through YARP, stop one node; test discovery staleness and drain | Stable ID recovered; routing not authority |
| 03 / 07 | Copy fixed bucket into disabled shard; freeze old owner and activate higher epoch | Exact manifest match; stale source rejected |
| 08 / 11 | Redis outage, version-floor loss, quota clock regression | Bounded SQL fallback, no cached authorization |
| 10 / 12 | Lose acknowledgement, duplicate storm, deadlock, deadline expiry | One instruction effect; bounded retries and unknown tracked |
| 13 | Replay out-of-order snapshots and delta gaps, late window events | Snapshot revision non-regression; no skipped delta position |
| 15 | Duplicate business-date materialization; kill partition worker | Immutable manifest and exact close barrier |
| 16 | Collector failure and trace loss | Financial reconciliation still valid; pipeline failure visible |
| 17 | Shared SQL epoch gate, isolated PITR restore, simulated lost history | Old epoch rejected; no unsafe promotion on missing history |

### End-to-end demonstration script

Start with fresh A–G databases and workers stopped. Create a unique ID, submit S$125 via node A, repeat via node B with same ID, then changed amount (conflict). Approve revision 1 via independent synthetic checker. Confirm book balance S$1,000, hold S$125, available S$875; clearing S$500. Run worker to persist Submitting, stop before rail call or commit rail manually and stop before outcome transition, restart worker, verify original rail result and eventual Captured. Expected book S$875 / S$625, hold zero, exact signed postings -12500/+12500, one rail receipt and complete history. Invoke relay adapter for each outbox row, lose ACK after consumer commit, redeliver and verify one inbox record per EventId. Deliver full snapshots out of order; latest view must not regress. Execute Lab I exact SQL checks and separately compare expected manifest. Then repeat with new ID in fresh seed for rejection, stale lease, approval race, injected rollback, exhausted retry review. Do not reuse production IDs. Record actual results, not the expected values as if measured.

## 06 — Enterprise banking scenarios

### 6.1 Corporate domestic transfer

A maker creates an immutable instruction, sees a durable ID and status URL; separate checker authorizes exact beneficiary/currency/amount/revision and policy. Local hold prevents competing approval from overspending. Risk/fraud mandatory checks bind exact instruction revision. The accepted workflow is not final settlement; API responds 202 with status, not success of rail. Worker persists dispatch intent, uses stable provider reference, verifies finality and captures. Independent consumer updates reporting with revision. A customer-facing status distinguishes pending approval, reserved, submitted, unknown, settled/captured and rejected. Do not show a projected balance as authoritative available funds. Scenario evidence: SQL exact legs, provider final statement, approval audit, independent manifest and consumer checkpoint. If checker is revoked, enforce policy before future authorization; do not delete previous authorized actions.

### 6.2 Cross-cell transfer and geographic constraints

Tenant A home cell may not write tenant B's accounts. Validate both entitlement and legal routing; reserve source, capture to outbound clearing, create durable obligation; destination inbox commits credit and inbound clearing using original transfer identity. Verify destination receipt and mark delivered; independent clearing reconciliation by transfer and currency. If destination outage, source obligation stays pending with age and exposure monitoring. Compensation after an actual credit requires new authorized return; do not release money on unknown. For restricted data, keep payload, backups, telemetry, keys and operator access in approved geography; replicate only permitted minimized metadata. Residency and sovereignty require organization/legal approval, not assumed from Azure region names. Migration closes old ownership before new one accepts writes; global directory stale reads are harmless only if resource rejects old writes.

### 6.3 Real-time fraud and risk

A retained stream of immutable payment facts feeds a velocity model: five-minute event-time windows, per-account key, allowed lateness and corrected replacement outputs. Risk decision stores policy/model version and exact instruction revision. If fraud engine is unavailable, mandatory checks fail closed or route to authorized manual review; optional enrichment may degrade according to approved policy. Separate quotas for streaming analytics and financial commands; do not let replay starve settlement. Privacy-minimize analytics features, protect model inputs and measure false positives/negatives separately. Do not allow ML outputs to directly mutate ledger. Investigate lag, state restore, schema compatibility, late data and per-key skew. A corrected alert is not a reversal of a committed payment.

### 6.4 End-of-day settlement and independent closure

Approve calendar version, freeze manifest of expected instructions from independent accepted log, group by currency and clearing account, materialize stable batch occurrence. Duplicate scheduler fire is same occurrence. Partition only independent work, bounded worker pools and durable per-item receipts. Reconcile exact postings and rail final evidence, not merely count or net zero. Nonterminal unknown/review cases keep batch incomplete or explicit signed exception under policy; never silently close. Late facts belong to approved next-period/correction procedure. Verify clearing exposure, unprocessed outbox, missing inbox and archived evidence. An immutable close record includes approver, evidence digest, calendar and watermark. Guide 15 close barrier proves local completion only; external finality still independent.

### 6.5 Regional outage during settlement

Region A unreachable after provider accepted a payment. Front Door can move read traffic but cannot promote financial owner. Independently fence A, verify backup/replica state and accepted manifest. If accepted history missing, reconstruct under governed procedure using original IDs, provider statements and audit; do not replay blindly into restored database. Allocate higher recovery epoch from non-regressing authority. Promote B only after exclusive authority and recovery evidence, admit traffic gradually under static capacity. Invalidate cache namespace, resume original workflows, reconcile all outstanding obligations. Failback re-seeds A and repeats protocol. Track RPO actual missing identities, RTO to safe write restoration, backlog clearance time separately. Financial integrity incidents override ordinary availability objectives.

### 6.6 Noisy tenant and dependency outage

A report tenant floods cache misses while Redis is down. Local read bulkhead and global tenant quota shed reporting, protect authoritative receipt queries and settlement capacity. Do not grant more payment permits merely because cached quota lost. Use soft quota fail-closed or conservative local allowance under documented policy; strict contractual grants are durable. Use circuit breakers for dependencies, avoid retries at every layer, cap SQL pool and queue. Accepted obligations remain discoverable and are drained with bounded retries when recovery occurs. Track offered vs admitted vs committed goodput, p99, queue age, retry tokens and reconciliation. Report a quota rejection as this attempt only, not a statement about prior payment identity.

## 07 — Performance, security and operations

### 7.1 Worked capacity calculations (illustrative, never measured)

Use decimal storage units and explicit assumptions. These are sizing hypotheses, not production benchmarks. Validate with representative distributions and real failure tests.

**C01 — Little’s Law.** 800 requests/s × 0.05 s = 40 mean in-flight requests; at 70% target need ceil(40/0.7)=58 permits, subject to SQL cap.

**C02 — N-1 capacity.** 3 zones × 4 replicas × 250/s = 3000/s; lose one zone: 2000/s; 1400/s at 70% utilization.

**C03 — Cell sizing.** Demand 7200/s, cell tested sustainable 1800/s, target 70%: ceil(7200/1260)=6 cells before extra failure reserve; tenant mobility may be constrained.

**C04 — Queue saturation.** Arrival 1200/s, processing 1000/s, empty 10000-slot buffer: 50 s until full; reject or defer excess before acceptance.

**C05 — Backlog drain.** 400/s × 300s outage = 120000 jobs; recovery 700/s leaves 300/s spare; 400s to drain if ingress unchanged.

**C06 — Retry amplification.** 3 independently retrying layers × 3 total attempts each: 3³=27 downstream attempts per original worst case.

**C07 — Retry budget.** 1000 original calls/s with 10% extra retry budget allows at most 100 retry attempts/s in chosen accounting interval plus configured burst.

**C08 — Full jitter.** 100/200/400/800 ms bounds: total expected wait 750 ms, max 1500 ms, excluding attempts.

**C09 — Deadline.** 2 s total minus 400 ms elapsed minus 200 ms backoff minus 600 ms attempt = 800 ms remaining; reserve response margin.

**C10 — Fan-out tail.** Independent 5% slow probability, 20 calls: 1-0.95^20=64.15% at least one slow; correlated failures invalidate independence.

**C11 — M/M/1.** Service 100/s, arrivals 90/s: mean 1/(100-90)=100 ms; at 99/s mean 1 s. Model assumes Poisson/exponential single server.

**C12 — L1/L2.** 10000 reads/s, L1 hits 80%, conditional L2 hits 90%: SQL 200/s; Redis loss with warm L1 gives 2000/s (10×).

**C13 — SQL connection envelope.** 8 nodes × pool 32 + 4 workers × pool 16 = 320 potential connections before other applications; distinct connection strings may create distinct pools.

**C14 — Shard skew.** 8000/s across 8 shards, hot shard 30%=2400/s, average 1000/s; if each capacity 2000/s hot shard overloaded despite 50% fleet average.

**C15 — Bucket movement.** Add one equal-capacity shard to 4: ideal consistent/rendezvous hashing moves 1/5=20% keys vs modulo change ~80% under uniform assumptions.

**C16 — Migration.** 600 GB at 150 MB/s =4000s copy; 20 MB/s changes add 80 GB; replay 100 MB/s gives spare 80 MB/s, catch-up 1000s before final freeze.

**C17 — Stream capacity.** 12 partitions × 500/s =6000/s; 5000/s ingress, 10min outage=3M backlog; 1000/s spare -> 50min drain.

**C18 — Event storage.** 2000 events/s × 800B ×86400=138.24 GB/day raw; 7 days ×3 copies=2.90 TB, excluding overhead.

**C19 — Dedup storage.** 500 unique/s ×300B ×30×86400=388.8 GB raw; retain business identity longer than broker duplicate window.

**C20 — Window state.** 100k keys × 5 overlapping windows × 128B=64 MB raw; joins, indexes, timer and runtime overhead additional.

**C21 — Workflow occupancy.** 40 workflows/s ×900s mean lifetime=36000 active instances; not 36000 threads.

**C22 — Activity permits.** 40/s ×6 activities ×1.2 attempts ×0.2s=57.6 concurrent; ceil(57.6/.7)=83 permits before dependency constraints.

**C23 — History storage.** 100 workflows/s ×20 events ×500B ×86400=86.4 GB/day raw.

**C24 — Heartbeat rate.** 2000 active leases /10s interval=200 renewals/s; 30s lease nominal margin 20s before pauses/network.

**C25 — Batch deadline.** 1M items / 3600s=278/s minimum average; 70% utilization implies 397/s tested capacity plus retry/verification headroom.

**C26 — DAG critical path.** Parallel branches 8s, 12s, 5s followed by 4s join: 16s minimum, not sum 29s.

**C27 — Synchronous latency.** Local harden 2ms, remote RTT 35ms + harden 3ms: max(2,38)=38ms lower bound, excluding queue/group commit.

**C28 — Quorum.** 5 voters majority 3; placement 2/2/1 survives any single region loss with connected remaining voters; 3/2 loses quorum when 3-voter region lost.

**C29 — RPO exposure.** 12s lag ×400 accepted/s =4800 potentially affected identities; ×SGD125 mean =SGD600k gross exposure, not proven loss.

**C30 — RTO.** Detection 30 + fence 60 + restore 180 + verify 240 + cutover 30 =540s sequential recovery; backlog drain separate.

**C31 — Backup restore.** 2 TB / 250 MB/s =8000s (133.3 min) raw copy minimum; log replay, decryption and verification add time.

**C32 — Telemetry volume.** 2000 requests/s ×12 spans ×600B=14.4 MB/s ingress; 10% retention gives 124.4 GB/day raw, full tail-sampling ingress may still needed.

**C33 — Metric cardinality.** 10 services ×3 regions ×20 routes ×5 status classes=3000 combinations; adding 1M account IDs yields theoretical 3B, unacceptable.

**C34 — SLO error budget.** 99.9% of 10M eligible requests allows 10000 bad; 5000 observed consumes 50%.

**C35 — Burn rate.** 2% error rate /0.1% budget=20× burn; at constant rate 30-day budget consumed in 36h.

**C36 — Financial exposure.** 300 Unknown payments × average SGD125=SGD37500 gross reserved exposure; actual sum from authoritative rows, not average estimate.

**C37 — Cross-shard cost.** 15% of 2000 payments/s=300 cross-shard workflows/s; at least 600 local effect transactions/s plus workflow and relay writes.

**C38 — Relay lease safety.** 30s lease, connect 3s + send deadline 8s + mark 5s leaves 14s nominal margin; pauses can exceed it, so stale marks rejected.

**C39 — Canary error.** 5% canary at 5% errors, stable 0.1%: aggregate 0.345%; canary-specific alert catches hidden regression.

**C40 — Regional headroom.** 2 regions each 6×500/s =6000/s; one region loss leaves 3000/s; demand 1800/s =>60% utilization assuming all traffic eligible.

### 7.2 SLOs and diagnostics

Illustrative objectives (business owners must approve): 99.9% eligible status/acceptance API responses within contract over 30 days; p95 <250ms for status reads under defined workload; 99% of admitted local settlements complete within 60s excluding human approval and external pending windows, explicitly report excluded categories. Unknown outcomes tracked by age and exposure, no integrity discrepancy allowed. Define accepted intent vs completed effect separately. Count terminal business refusal as a correct response only if contract says so; don't hide overload, timeouts or unknown outcomes. Separate user-facing goodput from transport success. Multi-window burn alert thresholds 14.4× over 1h/5m and 6× over 6h/30m for 30-day objective; low-traffic and missing data handled independently. Any duplicate financial effect or unauthorized action is an integrity incident regardless of error budget.

```promql
# Example recording rule names; create from verified exporter metrics first.
(bank:bad_ratio:1h > 14.4 * 0.001 and bank:bad_ratio:5m > 14.4 * 0.001)
 or (bank:bad_ratio:6h > 6 * 0.001 and bank:bad_ratio:30m > 6 * 0.001)
```

```kusto
// Application Insights workspace-based schema; validate actual names.
AppRequests
| where TimeGenerated > ago(1h)
| summarize Requests=sum(ItemCount), Bad=sumif(ItemCount, Success==false),
    P95=percentilew(DurationMs, ItemCount, 95) by AppRoleName, bin(TimeGenerated, 5m)
| extend BadRatio=todouble(Bad)/Requests
```

SQL diagnostic baseline: Query Store plan regressions, lock waits/deadlocks, log flush latency, CPU, connection pool saturation, actual plans, IO and memory grants. Redis INFO/SLOWLOG/latency, evictions, replication state, hot-key/skew sampling under controlled conditions; never run expensive production-wide KEYS. Broker backlog/oldest age, processing lag per partition, rebalance count and lock loss. Workflow states by age, claim failures, retry due lag, Unknown exposure. Collector drops/export failures and independent canary. Profiles via dotnet-counters/dotnet-trace, compare warmed workloads. Critical path uses parallel maximum, not sum. Correlation IDs in protected logs/trace attributes only, not metric dimensions or plaintext sensitive data. Financial audit is unsampled, access-controlled and retained separately.

### 7.3 Security and operating model

Trust boundaries: public client→gateway, gateway→home-cell API, API→SQL, worker→rail, relay→broker, broker→consumer, operator→control plane, backup→restore, telemetry→backend. Authenticate workloads with managed identities/certificates and validate issuer/audience/scopes for clients; resource-level tenant and actor authorization at SQL/application boundary. Separate maker/checker and recovery approval roles. Private endpoints/firewalls and mTLS where justified. TLS everywhere including broker and Redis; no public development ports. Store secrets in vault; rotate, revoke, audit; avoid secrets in logs, trace baggage or message payload. Encrypt at rest and in transit, classify PII, retention and deletion policies apply to backups/events/telemetry. Minimize payload, use opaque IDs. Protect immutable audit and independent manifests from application and recovery operators; segregate backup custody. Secure supply chain: pin packages/images by version/digest, SBOM, provenance, scan, signed releases, migration review. Formal threat modeling and negative tests are Phase 04 gates, not assumed solved here.

### 7.4 Operational runbooks

| Incident | Immediate containment | Verify and restore | Required evidence |
|---|---|---|---|
| Lost payment response | Stop blind retries/new IDs | Read original authoritative status; replay identical intent only if contract permits | Exact receipt and provider reference |
| Duplicate debit suspected | Freeze affected scope | Compare exact legs and independent accepted manifest; governed correction | Duplicate/extra evidence and approvals |
| Unknown rail outcome | Retain hold, stop unsafe resubmission | Query original reference; review if dedup expired | Provider finality and immutable response |
| SQL outage | Reject new writes, preserve accepted work | Recover authority/history before reopening | SQL health + reconciliation |
| SQL blocking/deadlock | Reduce optional load | Identify blocker, plan and lock order; bounded same-ID retries | XE/Query Store and post-fault effects |
| Redis loss | Shed optional reads | Bound fallback, rebuild namespace/fences | Origin occupancy and unchanged ledger |
| Broker outage | Retain outbox | Restore delivery, throttle replay | Per-destination delivery + inbox |
| Poison event | Stop affected processing or quarantine durably | Verify contract, fix adapter and redrive same ID | No skipped financial facts |
| Consumer lag | Protect sink | Compare ingress/goodput, skew, checkpoint and state | Verified lag recovery and completeness |
| Sequence gap | Stop delta progress | Recover missing domain position or governed rebuild | Contiguous checkpoint |
| Stale worker | Reject fence | Expire/reclaim; verify no stale effect | Claim/fence audit |
| Missed settlement date | Freeze close | Compare approved calendar and manifests; materialize same occurrence | Exact expected receipts |
| Approval race/revocation | Contain access | Check actor role/version and transaction order | Maker-checker audit |
| Regional partition | Stop unsafe write promotion | Independently fence, verify history, promote higher epoch | Recovery journal + accepted history |
| Restore older backup | Keep isolated | PITR, compare external statements and manifest | Restore checks, no epoch regression |
| Telemetry outage | Preserve business paths | Restore collector, verify drops and independent audit | Pipeline canary and financial checks |
| Canary regression | Stop rollout, drain | Roll back compatible code, not committed effects | Cohort SLO and schema evidence |
| Cross-shard discrepancy | Hold affected ownership | Compare clearing obligations and receipts | Exact transfer IDs and currency totals |

Incident record: severity, UTC timeline, affected cells/tenants, business exposure, authority state, known/unknown facts, actions/approvers, traces and independent evidence, mitigation, recovery and residual risk. Blameless RCA distinguishes trigger from contributing conditions and failed controls. Assign actions/owners/due dates; test improvements with repeatable failure drill.

## 08 — Best practices and anti-patterns

| Anti-pattern | Failure | Preferred engineering decision |
|---|---|---|
| Microservice per table | Cross-service invariants | Bounded contexts, local ACID |
| Global active-active balance writes | Double spend | Exclusive owner or proven rights |
| CAP as choose any two | Wrong consistency contract | Define partition behavior per operation |
| Timestamp as commit order | Clock skew | Committed revision |
| Broker offset as business identity | Replay conflict | Stable operation ID |
| New ID per retry | Duplicate debit | Same immutable identity |
| Hash arbitrary JSON | Serialization changes | Canonical versioned encoding |
| Hash as unique business instruction | Legitimate identical payment collision | Separate identity and fingerprint |
| Check then insert without atomicity | Concurrent duplicate | Unique key and transaction |
| Cache receipt only | Eviction loss | Durable receipt |
| Remote call inside SQL transaction | Locks and ambiguity | Persist intent then call |
| Timeout equals rollback | Incorrect release | Unknown state and verification |
| Retry every exception | Permanent failure amplification | Classify and budget |
| Nested retries | Retry storm | One owner |
| Hedge mutations | Duplicate effect | Only approved reads |
| Unlimited queue | Memory/age growth | Bounded admission |
| Unbounded Channel producers | Waiter explosion | Bound producer count |
| Rate only | Long requests saturate | Concurrency caps |
| Process limit as global quota | Fleet overrun | Shared or allocated rights |
| Redis strict quota without recovery | Failover loss | Durable grant authority |
| Shared pool for all work | Reporting starves settlement | Reserved resources |
| Strict priority forever | Starvation | Weighted fairness |
| Cache authorize funds | Stale balance | Authoritative transaction |
| Cache delete alone | Late stale fill | Version-aware updates |
| L1 invalidation assumed global | Remote stale copy | Explicit freshness policy |
| Redis lock as authority | Expiry/failover overlap | Resource fence |
| Lease without fence | Stale completion | Check increasing token |
| Restored epoch reused | Split brain | Non-regressing independent authority |
| Health probe promotes writer | Dual ownership | Verified fence and history |
| DNS change fences source | Old connections | Resource-enforced exclusion |
| One outbox flag for two brokers | Lost delivery | Per-destination marker |
| Send then SQL commit | Ghost events | Atomic outbox |
| ACK before consumer commit | Lost effect | Inbox transaction first |
| Dedup window as permanent uniqueness | Late replay duplicates | Durable business identity |
| MAX offset for domain sequence | Skipped effects | Contiguous position or full snapshot |
| Additive event interpreted as snapshot | Wrong totals | Versioned semantics |
| Unbounded window state | OOM | Watermark and retention |
| Average of averages | Wrong weighted result | Sum and count |
| Replay resends provider calls | Duplicate settlement | Shadow derived view replay |
| Workflow current time/random on replay | Nondeterminism | Recorded input |
| Compensation as deletion | Lost audit | New authorized reversal |
| Cancel after unknown releases hold | Overspend | Retain until evidence |
| Risk timeout passes check | Unauthorized dispatch | Fail closed/review |
| Maker equals checker | Privilege abuse | Independent identity |
| Cron fire equals obligation | Missed date | Durable calendar reconciliation |
| Highest item checkpoint | Skipped missing jobs | Per-item receipts |
| Container exit closes EOD | Incomplete settlement | Exact manifest barrier |
| Green dashboard means ledger correct | Hidden discrepancy | Independent reconciliation |
| Payment ID metric label | Cardinality/privacy | Bounded dimensions |
| Sampled trace as audit | Missing evidence | Durable audit |
| Sum spans for latency | Parallel double count | Causal critical path |
| Forced failover assumes zero loss | Missing accepted history | Verify independent manifest |
| Untested backup | Unrecoverable data | Actual isolated restore |
| Failback by enabling old node | Split brain | Higher-epoch migration |
| Schema contract before old readers retire | Breaking rollout | Expand/contract |
| Redrive with new event ID | Bypassed dedup | Preserve identity |
| Direct mutable reporting writes to ledger | Ownership violation | Derived view only |
| Use real bank data in test | Privacy/financial risk | Synthetic isolated lab |
| Measure RPS only | Overload hides bad outcomes | Goodput, age, integrity |
| Declare readiness from guide authoring | False confidence | Executed evidence and approval |
## 09 — Testing and validation

Verification is an engineering test program, not a knowledge assessment. Tests have expected outcomes; none are reported as executed unless actual evidence is captured. Start with pure deterministic reducer, real SQL integration, contract tests, multi-process concurrency, broker delivery, fault injection, chaos and performance regressions. Use xUnit and Testcontainers with supported SQL/Redis environments, isolated namespace/topic/group per test, deterministic synthetic manifest, independent SQL connections and cleanup. Use real provider semantics; EF in-memory does not establish SQL locks/transactions. Protect production from test credentials, network and destructive chaos.

| Category | Test case | Required evidence |
|---|---|---|
| T001 · Identity | same ID same payload concurrent | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T002 · Identity | same ID changed amount | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T003 · Identity | same payload different legitimate IDs | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T004 · Identity | cross-tenant key isolation | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T005 · Identity | key retention beyond broker window | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T006 · Identity | restore missing receipt detects manifest discrepancy | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T007 · Authorization | maker self-approval | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T008 · Authorization | checker missing role | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T009 · Authorization | revoked checker races approval | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T010 · Authorization | obsolete expected revision | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T011 · Authorization | unauthenticated gateway bypass | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T012 · Authorization | cross-tenant status query | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T013 · Authorization | risk decision obsolete version | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T014 · Authorization | mandatory risk branch unavailable | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T015 · Financial | two approvals compete for last funds | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T016 · Financial | hold prevents overdraft | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T017 · Financial | capture exact signed legs | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T018 · Financial | release before dispatch | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T019 · Financial | reject after dispatch with definitive evidence | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T020 · Financial | cancel after unknown rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T021 · Financial | injected rollback after debit | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T022 · Financial | book reconstruction matches postings | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T023 · Financial | hold reconstruction matches obligations | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T024 · Financial | duplicate capture rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T025 · Financial | unknown review retains hold | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T026 · Financial | provider amount/reference conflict | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T027 · Workflow | deterministic replay same history | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T028 · Workflow | illegal transition rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T029 · Workflow | history revision gap | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T030 · Workflow | duplicate history fact | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T031 · Workflow | worker crash before dispatch | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T032 · Workflow | worker crash after rail commit | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T033 · Workflow | worker crash after local capture | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T034 · Workflow | lease expiry with paused owner | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T035 · Workflow | old fence completion rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T036 · Workflow | approval expiry race | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T037 · Workflow | bounded retry exhausts into review | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T038 · Workflow | new definition on old history | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T039 · Workflow | parallel branch duplicate | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T040 · Workflow | migration retains provider identity | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T041 · Messaging | outbox source atomicity | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T042 · Messaging | lost broker confirmation | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T043 · Messaging | mark sent stale lease | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T044 · Messaging | consumer crash before commit | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T045 · Messaging | consumer crash after commit before ACK | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T046 · Messaging | duplicate EventId identical payload | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T047 · Messaging | duplicate EventId changed payload | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T048 · Messaging | different EventId same domain revision | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T049 · Messaging | out-of-order full snapshots | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T050 · Messaging | delta sequence gap | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T051 · Messaging | consumer rebalance during work | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T052 · Messaging | poison event quarantine | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T053 · Messaging | per-destination delivery failure | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T054 · Messaging | old/new schema compatibility | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T055 · Messaging | unknown required version rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T056 · Capacity | fixed-window boundary | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T057 · Capacity | weighted token consumption | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T058 · Capacity | quota clock regression | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T059 · Capacity | Redis failover lost quota | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T060 · Capacity | strict grant double spend rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T061 · Capacity | bounded origin fallback | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T062 · Capacity | Redis stale fill race | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T063 · Capacity | remote L1 stale read | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T064 · Capacity | burst admission rejection | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T065 · Capacity | queue saturation | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T066 · Capacity | slow rail circuit breaker | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T067 · Capacity | nested retry budget | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T068 · Capacity | read-only hedge capacity | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T069 · Capacity | noisy tenant fairness | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T070 · Capacity | consumer backlog recovery | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T071 · Regional | old owner alive after network partition | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T072 · Regional | quorum unavailable | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T073 · Regional | source freeze race | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T074 · Regional | stale route after shard cutover | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T075 · Regional | forced failover missing history | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T076 · Regional | restored epoch regression | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T077 · Regional | isolated PITR restore | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T078 · Regional | backup credential unavailable | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T079 · Regional | regional evacuation capacity | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T080 · Regional | failback reverse migration | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T081 · Regional | data residency routing denial | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T082 · Batch and analytics | duplicate scheduled occurrence | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T083 · Batch and analytics | DST gap/fold calendar | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T084 · Batch and analytics | missed business date | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T085 · Batch and analytics | partition crash before receipt | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T086 · Batch and analytics | MAX checkpoint gap | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T087 · Batch and analytics | DAG cyclic dependency rejected | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T088 · Batch and analytics | late event correction | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T089 · Batch and analytics | expired lateness review | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T090 · Batch and analytics | window duplicate suppression | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T091 · Batch and analytics | shadow projection rebuild | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T092 · Batch and analytics | batch close with missing item | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T093 · Batch and analytics | external settlement mismatch blocks close | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T094 · Observability | trace propagation HTTP | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T095 · Observability | span link delayed worker | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T096 · Observability | collector outage | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T097 · Observability | metric high-cardinality rejection | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T098 · Observability | no secrets in logs | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T099 · Observability | multi-window burn alert | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T100 · Observability | SQL plan regression | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T101 · Observability | replication transport vs redo lag | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T102 · Observability | independent reconciliation despite missing spans | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T103 · Architecture | domain has no I/O dependencies | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T104 · Architecture | no cross-service SQL writes | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T105 · Architecture | provider adapter outside transaction | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T106 · Architecture | no Redis-authoritative approval | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T107 · Architecture | no unsafe automatic HTTP retry | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T108 · Architecture | broker consumer ACK after commit | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T109 · Architecture | contract version fixture | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
| T110 · Architecture | deployment config excludes public lab endpoints | Capture actual input, result, durable before/after state and applicable invariant; compare with section 01 and relevant laboratory. |
### 9.1 Evidence and failure test protocol

Use independent client manifest for accepted identities; record request attempt ID, expected instruction hash, response status, SQL receipt/history, exact postings, rail evidence, outbox/inbox and revision. For each failure capture steady state, fault boundary, expected invariant, abort condition, restoration, backlog and reconciliation. Kill process after durable intent, after provider commit, after SQL capture, after broker confirmation and after consumer commit. Simulated exception is not a network partition; run real isolated proxy or host network tests separately. Test asymmetric partition and stale owner with actual resource fencing, not only shared SQL. Chaos abort if any duplicate effect, unauthorized write, unexpected network target, excessive synthetic held exposure, disk saturation or unbounded queue. Restore from known snapshot only after evidence preserved. Never run against real rails.

Performance protocol: fixed software versions, hardware and dataset, seed manifest, warmup, open-loop offered load, report admitted/committed goodput, p50/p95/p99, errors/unknowns, dropped iterations, queue age, log IO, CPU/GC, pool saturation and discrepancies. Compare baseline, duplicate storm, loss of one node, Redis loss, slow rail, broker unavailable, recovery. Use BenchmarkDotNet for isolated CPU/allocations, k6 for distributed offered load. Record results with confidence intervals where useful, not extrapolated from arithmetic models. Set regression gates against measured baseline and approved SLO. The inherited Lab J status workload is read-only; unique payment load requires a separate manifest and independent checker automation, not a test that repeatedly calls one ID and claims unique throughput.

| Evidence artifact | Owner | Status |
|---|---|---|
| SQL schema/procedure execution transcript | Database engineering | Pending execution |
| .NET build and unit tests | Backend engineering | Pending execution |
| Real-provider concurrency tests | QA / database engineering | Pending execution |
| Broker and contract integration | Integration engineering | Pending execution |
| Regional failover/failback drill | Platform / SRE | Pending infrastructure |
| Independent reconciliation report | Financial controls | Pending execution |
| Load and chaos results | SRE / performance | Pending execution |
| Threat model and assurance | Security | Phase 04 work |

## 10 — Production readiness checklist

All unchecked: document authoring is complete, not readiness certification. Obtain sign-off from financial controls, product, architecture, database, security and SRE roles. No actual approval implied.

### Ownership and architecture

- [ ] Every financial invariant assigned one authority
- [ ] Explicit bounded contexts and database ownership
- [ ] Documented consistency contracts per API
- [ ] Tenant/cell routing authenticated and authorized
- [ ] No unproved overlapping multi-region writes
- [ ] Sharding justified by measurements
- [ ] Migration plan with source freeze and higher epoch
- [ ] Dependency failure domains and shared fate mapped
### Financial integrity

- [ ] Stable business identity and payload binding
- [ ] Atomic receipt/hold/posting/outbox
- [ ] Maker-checker and entitlement revocation tested
- [ ] Available funds protected under concurrent approvals
- [ ] Full ledger/accounting design reviewed
- [ ] External provider contract and dedup expiry verified
- [ ] Unknown outcomes retain obligation
- [ ] Compensation uses new authorized instruction
- [ ] Independent accepted manifest retained
- [ ] Exact per-instruction postings reconciled
- [ ] Independent provider statements reconciled
- [ ] Batch closure blocked on missing evidence
### Integration and workflows

- [ ] Immutable versioned event contracts
- [ ] Outbox per-destination delivery state
- [ ] Inbox/effect atomic and durable
- [ ] ACK only after committed effect
- [ ] Poison quarantine and governed redrive
- [ ] Scoped ordering and gap recovery
- [ ] Late event policy and bounded windows
- [ ] Shadow rebuild tested
- [ ] Workflow deterministic replay verified
- [ ] In-flight migration versioned and fenced
- [ ] Durable timers and calendar reconciled
- [ ] Worker lease renewal/fence tested
- [ ] Retry exhaustion leaves durable review
### Capacity and resilience

- [ ] End-to-end deadlines and retry owner
- [ ] Retry budgets and jitter measured
- [ ] No unsafe hedging
- [ ] Bounded queues and producer counts
- [ ] Tenant/global quotas and recovery semantics
- [ ] Strict quota grants durable where required
- [ ] Reserved settlement and receipt capacity
- [ ] Redis fallback bounded
- [ ] Cache authorization independent
- [ ] N-1/static stability measured
- [ ] Connection pools budgeted across fleet
- [ ] Canary and drain exercised
- [ ] Backlog recovery meets agreed objective
### Security and privacy

- [ ] Production authentication and resource authorization
- [ ] Least privilege service/database/broker roles
- [ ] TLS and workload identity
- [ ] Secrets rotation and custody
- [ ] Threat model and negative tests
- [ ] Residency for primary/replica/backups/logs
- [ ] Retention and minimization approved
- [ ] Immutable audit and segregated duties
- [ ] Dependency versions pinned, SBOM and provenance
- [ ] No real customer data in tests
### Observability and recovery

- [ ] User-facing SLI/SLO approved
- [ ] Burn-rate and missing data alerts tested
- [ ] Bounded labels and source redaction
- [ ] Collector outage does not block financial commit
- [ ] Independent audit and reconciliation
- [ ] RPO/RTO include history verification
- [ ] Immutable backup and actual PITR restore
- [ ] Independent old-owner fencing verified
- [ ] Recovery epoch cannot regress
- [ ] Regional promotion and failback rehearsed
- [ ] Capacity during evacuation measured
- [ ] Unknown histories reconciled before reopening
- [ ] Operational runbooks and ownership rehearsed
- [ ] Financial integrity incident escalation tested
### Evidence and governance

- [ ] All relevant ADRs reviewed and approved
- [ ] Build, integration, concurrency tests captured
- [ ] Chaos and benchmarking results captured
- [ ] Residual risks and exception owners documented
- [ ] Release rollback compatible with committed effects
- [ ] Phase 04 security gates completed before production
### Phase 03 exit and Phase 04 transition

All 18 authored distributed guides now exist including this capstone. Overall authored count: Phase 01 14/14, Phase 02 20/20, Phase 03 18/18 = 52/128 (40.625%). The original master roadmap has a different Phase 03 sequence, documented in the crosswalk below; it is not silently overwritten. Completion means authored artifacts, not mastery, test execution, architecture approval or deployment readiness. Remaining phase exit evidence: compile all labs in appropriate environments; verify real provider behavior; complete failure and performance tests; review contracts, security and financial controls; obtain decision sign-off. Phase 04 starts from the threat model, not by treating earlier examples as production secure.

| Phase 04 guide | Security deliverable carried into banking capstone |
|---|---|
| 04.01 — Security Architecture & Threat Modeling | Trust boundaries, assets, abuse cases and threat modeling; evidence: Produce a banking data-flow threat model. |
| 04.02 — Identity & Authentication | Identity lifecycle, MFA, federation and credential handling; evidence: Verify authentication flows in a sandbox. |
| 04.03 — Authorization & Access Control | RBAC, ABAC, policy enforcement and least privilege; evidence: Test cross-tenant denial and maker-checker rules. |
| 04.04 — OAuth 2.0 & OpenID Connect | Token flows, PKCE, audience, issuer and scopes; evidence: Test an authorized client and invalid token cases. |
| 04.05 — API & Web Application Security | Input handling, injection prevention, CSRF, CORS and SSRF defense; evidence: Run authorized negative security tests. |
| 04.06 — Cryptography & Key Management | Encryption, hashing, signatures, rotation and custody; evidence: Rotate a test key and restore dependent data. |
| 04.07 — Secrets & Workload Identity | Vaults, managed identities and short-lived credentials; evidence: Remove static credentials from a deployment. |
| 04.08 — Database & Data Security | RLS, masking, classification and encryption boundaries; evidence: Verify tenant and sensitive-column access. |
| 04.09 — Zero Trust & Network Security | Segmentation, explicit verification and service identity; evidence: Test permitted and denied service paths. |
| 04.10 — Secure Software Supply Chain | Dependency scanning, SBOM, provenance and artifact signing; evidence: Verify artifact integrity and dependency policy. |
| 04.11 — Cloud & Container Security | IAM, workload isolation, images and runtime policy; evidence: Scan and harden a lab container. |
| 04.12 — Privacy & Data Governance | Minimization, retention, residency and access evidence; evidence: Build a data inventory and retention workflow. |
| 04.13 — Security Monitoring & Incident Response | Audit, detection, triage and containment; evidence: Run a synthetic credential compromise tabletop. |
| 04.14 — Security Testing & Assurance | SAST, DAST, dependency and authorization testing; evidence: Build gated security regression tests. |
| 04.15 — Enterprise Security Reference Architecture | Layered controls, residual risks and recovery; evidence: Deliver a threat-to-control evidence matrix. |
Prioritize Phase 04.01 Security Architecture & Threat Modeling: map trust boundaries and assets from section 02, STRIDE threats and abuse cases, classify ledger/PII/keys, define threat-to-control matrix and residual risk owners. Then identity, authorization and OAuth/OIDC before public API deployment; cryptography, vaults, data and network controls before regional operations; supply chain and container policies before release; privacy, detection and assurance before production sign-off. Phase 04 capstone is defense-in-depth banking security baseline. Follow the actual master roadmap's 15 topics above.

## 11 — Architecture Decision Record

### 11.1 Consolidated ADR register (authored guide sequence)

The following register summarizes the proposed ADRs in the actual source files; it is a synthesis, not a verbatim transcription. Full source decisions, consequences, alternatives and review triggers remain in those files. The capstone does not retroactively mark them accepted. The original roadmap's different sequence is reconciled by scope, not by pretending the IDs match.

| ADR | Source guide | Consolidated decision / capstone realization |
|---|---|---|
| ADR-DS-001 | [Guide 01 — Distributed Systems Fundamentals](distributed-systems-fundamentals-decision-guide.md) | Define correctness and failure semantics first; narrow ownership, durable recovery, local ACID and explicit consistency. |
| ADR-DS-002 | [Guide 02 — Distributed Communication & Network Protocols Decision Guide](distributed-communication-network-protocols-decision-guide.md) | REST/TLS default; typed RPC selectively, durable asynchronous obligations, bounded transport and recovery. |
| ADR-DS-003 | [Guide 03 — Distributed Data Replication & Consistency Decision Guide](distributed-data-replication-consistency-decision-guide.md) | Single write owner; explicit read consistency, replication contract and controlled promotion; CRDT only suitable data. |
| ADR-DS-004 | [Guide 04 — Distributed Consensus & Coordination Decision Guide](distributed-consensus-coordination-decision-guide.md) | Supported consensus for control state; resource-enforced fencing; no custom consensus in production. |
| ADR-DS-005 | [Guide 05 — Distributed Transactions & Saga Patterns Decision Guide](distributed-transactions-saga-patterns-decision-guide.md) | Local ACID plus durable Saga; holds, capture/release, original provider identity, ambiguity retains funds. |
| ADR-DS-006 | [Guide 06 — Distributed Messaging & Event-Driven Architecture Decision Guide](distributed-messaging-event-driven-architecture-decision-guide.md) | Transactional outbox/inbox, stable events and at-least-once delivery; Service Bus work, Kafka retained stream. |
| ADR-DS-007 | [Guide 07 — Distributed Data Partitioning & Sharding Decision Guide](distributed-data-partitioning-sharding-decision-guide.md) | Evidence-driven fixed virtual buckets, explicit directory and fenced migration; durable clearing across owners. |
| ADR-DS-008 | [Guide 08 — Distributed Caching & State Management Decision Guide](distributed-caching-state-management-decision-guide.md) | Selective cache; explicit freshness, version floors, durable invalidation and bounded fallback; Redis derived only. |
| ADR-DS-009 | [Guide 09 — Distributed Service Discovery, Load Balancing & API Gateway Decision Guide](distributed-service-discovery-load-balancing-api-gateway-decision-guide.md) | Trusted discovery, health-aware routing and YARP; independent authorization/financial authority; controlled rollout. |
| ADR-DS-010 | [Guide 10 — Distributed Resilience & Fault Tolerance Decision Guide](distributed-resilience-fault-tolerance-decision-guide.md) | Isolated cells, static capacity, bounded deadlines and retries, bulkheads and durable recovery. |
| ADR-DS-011 | [Guide 11 — Distributed Rate Limiting, Backpressure & Flow Control Decision Guide](distributed-rate-limiting-backpressure-flow-control-decision-guide.md) | Hierarchical admission, local concurrency, soft Redis quota vs strict durable rights, weighted fairness. |
| ADR-DS-012 | [Guide 12 — Distributed Idempotency, Deduplication & Retry Decision Guide](distributed-idempotency-deduplication-retry-decision-guide.md) | Immutable operation identity, SQL-authoritative dedup, bounded replay and verified unknown outcomes. |
| ADR-DS-013 | [Guide 13 — Distributed Ordering & Stream Processing Decision Guide](distributed-ordering-stream-processing-decision-guide.md) | Narrow committed ordering, event-time analytics, idempotent checkpoints, deterministic replay and corrections. |
| ADR-DS-014 | [Guide 14 — Distributed Workflow Orchestration & State Machines](distributed-workflow-orchestration-state-machines-decision-guide.md) | Durable orchestration, deterministic decisions, idempotent activities, maker-checker and fenced lifecycle. |
| ADR-DS-015 | [Guide 15 — Distributed Scheduling & Job Processing](distributed-scheduling-job-processing-decision-guide.md) | Durable occurrence identities, calendar reconciliation, partitioned jobs and exact close barriers. |
| ADR-DS-016 | [Guide 16 — Distributed Observability & Troubleshooting](distributed-observability-troubleshooting-decision-guide.md) | OpenTelemetry and bounded signal dimensions; independent audit/reconciliation and SLO-driven diagnostics. |
| ADR-DS-017 | [Guide 17 — Distributed Multi-Region Architecture & Disaster Recovery Decision Guide](distributed-multi-region-architecture-disaster-recovery-decision-guide.md) | Regional stamps, exclusive writer, verified fencing/history, immutable backups and higher-epoch failback. |
| ADR-DS-018 | This capstone | Evolutionary isolated banking cells, local authoritative financial invariants, durable workflow and messaging, independent reconciliation and controlled regional recovery. |

### 11.2 ADR-DS-018 — Adopt evolutionary distributed banking cells with explicit authority

**Status:** Proposed, pending engineering, security, financial control and business approval. **Context:** Phase 02 modular backend must evolve to meet independent scale, availability, tenant isolation and regional needs. Cross-network effects and lost acknowledgements cannot be eliminated by synchronous transport or broker guarantees. Financial integrity and verifiable recovery outweigh indiscriminate availability.

**Decision:** Retain Payments/Ledger as one local transactional authority per cell. Separate workers and consumer/reporting first; risk and settlement integrations through explicit contracts and durable workflow. Regional stateless APIs route by approved home cell, YARP where .NET extensibility useful; use managed edge and API products selectively. Introduce sharding by evidence using directory-managed fixed buckets and fenced migration. Use SQL for immutable instructions, holds, postings, outbox and receipts; Service Bus for work/integration and Kafka for retained analytics where justified, independent destination tracking. Redis derived/advisory only. Use supported consensus for control state, independently verified regional fencing and non-regressing epochs. Local and global admission, reserved settlement capacity, bounded retries/deadlines, deterministic workflow state and calendar obligations. OpenTelemetry for diagnosis, independent accepted manifests/provider statements for financial reconciliation. Security architecture and assurance remain Phase 04 gates. Implement only needed layers; no universal service mesh, engine or multi-region mandate.

**Alternatives:** (A) modular monolith with SQL and durable workers — preferred while scale/ownership does not justify distribution; (B) service-per-context immediately — higher operational complexity and cross-service invariants; (C) overlapping active-active ledger writes — rejected absent proven serialization/rights; (D) distributed 2PC everywhere — unsupported across external HTTP and long human waits; (E) event sourcing everywhere — unnecessary storage/replay burden; (F) broker exactly-once as business guarantee — scope mismatch; (G) unrestricted cache/failover availability — unacceptable financial risk.

**Consequences:** Some financial writes unavailable during uncertain authority; cross-cell/rail workflows expose pending states; redundant capacity and independent evidence increase cost; contract migration, dedup retention and operations require explicit ownership. Benefits: bounded blast radius, recoverable accepted obligations, independently verifiable correctness, evolutionary scaling and clearer incident evidence.

**Acceptance evidence:** Section 09 actual executed results, no duplicate or unauthorized effects, exact postings/hold/receipt/provider reconciliation, durable batch closure, contract compatibility, measured SLO/capacity, verified RPO/RTO and regional fencing, Phase 04 assurance. **Review triggers:** cross-cell ratio, hot account contention, residence policy changes, sustained saturation, recovery objectives, provider dedup contract changes, new currencies/accounting rules, ownership changes, measured operating cost. **Reversal:** consolidate services/buckets via governed fenced migration; preserve business identities and historical evidence; no undo of committed financial transactions by code rollback. **Owners:** architecture, payments, accounting, risk, database, security, platform and SRE (roles only).

### 11.3 Original roadmap crosswalk

Original Phase 03 topics vs authored guide numbers (scope mapping, not renamed files): fundamentals→01; consistency/CAP→01/03; data ownership→03/07; messaging/event-driven/outbox/inbox→06/12; ordering/streams→13; transactions/Sagas→05/14; idempotency/retry→12; communication→02/09; resilience→10; caching/coordination→08/04; consensus→04; rate/backpressure→11; schema evolution→06/13/14 and capstone section 2.6; observability→16; multi-region→17; reference architecture→18. Additional dedicated scheduling→15. No standalone schema-evolution guide was authored in Phase 03; its scope is integrated rather than claimed as a missing numbered file. All 17 actual source files are present and linked above.

Reusable ADR template: ID/title; status/date; scope and invariant; constraints and evidence; alternatives; decision; failure semantics; security/privacy impact; operational cost; consequences; migration and reversal; validation gates; review triggers; accountable roles. Preserve prior decision record and supersession links rather than rewriting approved history.

## 12 — Official technical references

Selected web-checked foundations for this capstone: [Azure Deployment Stamps](https://learn.microsoft.com/azure/architecture/patterns/deployment-stamp), [Saga pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/saga), [Service Bus prevent message loss and duplicate processing](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-message-loss-and-duplicates), [Service Bus paired namespaces](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-paired-namespaces), [Service Bus message settlement](https://learn.microsoft.com/azure/service-bus-messaging/message-transfers-locks-settlement), [Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions). These support independent stamps, local transactions plus Saga and broker-scoped guarantees. The additional references below are curated from the authored source guides; they were not all independently re-opened in this turn. Validate version-specific API, support matrix, licensing and operational constraints before implementation.

### Guide 01 reference selection

- [Time, Clocks, and the Ordering of Events in a Distributed System (1978)](https://doi.org/10.1145/359545.359563)
- [Brewer's conjecture and the feasibility of consistent, available, partition-tolerant web services (2002)](https://doi.org/10.1145/564585.564601)
- [Consistency Tradeoffs in Modern Distributed Database System Design: CAP is Only Part of the Story (2012)](https://doi.org/10.1109/MC.2012.33)
- [Linearizability: A Correctness Condition for Concurrent Objects (1990)](https://doi.org/10.1145/78969.78972)
- [How to Make a Multiprocessor Computer That Correctly Executes Multiprocess Programs (1979)](https://doi.org/10.1109/TC.1979.1675439)
- [Impossibility of Distributed Consensus with One Faulty Process (1985)](https://doi.org/10.1145/3149.214121)

### Guide 02 reference selection

- [RFC 9001 — Using TLS to secure QUIC](https://www.rfc-editor.org/rfc/rfc9001)
- [RFC 9002 — QUIC loss detection and congestion control](https://www.rfc-editor.org/rfc/rfc9002)
- [RFC 9114 — HTTP/3](https://www.rfc-editor.org/rfc/rfc9114)
- [RFC 768 — UDP](https://www.rfc-editor.org/rfc/rfc768)
- [RFC 9113 — HTTP/2](https://www.rfc-editor.org/rfc/rfc9113)
- [RFC 8446 — TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446)

### Guide 03 reference selection

- [Microsoft: Always On availability groups overview](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/always-on-availability-groups-sql-server)
- [Microsoft: AG availability modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/availability-modes-always-on-availability-groups)
- [Microsoft: Failover modes](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/failover-and-failover-modes-always-on-availability-groups)
- [Microsoft: HADR database replica states DMV](https://learn.microsoft.com/en-us/sql/relational-databases/system-dynamic-management-views/sys-dm-hadr-database-replica-states-transact-sql)
- [Microsoft: Forced manual failover](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/perform-a-forced-manual-failover-of-an-availability-group-sql-server)
- [Redis: WAITAOF](https://redis.io/docs/latest/commands/waitaof/)

### Guide 04 reference selection

- [Lamport — Paxos Made Simple](https://lamport.azurewebsites.net/pubs/paxos-simple.pdf)
- [Ongaro and Ousterhout — Raft, USENIX ATC 2014](https://www.usenix.org/conference/atc14/technical-sessions/presentation/ongaro)
- [Dwork, Lynch, Stockmeyer — Consensus in the Presence of Partial Synchrony](https://doi.org/10.1145/42282.42283)
- [Chandra and Toueg — Unreliable Failure Detectors for Reliable Distributed Systems](https://doi.org/10.1145/226643.226647)
- [Castro and Liskov — Practical Byzantine Fault Tolerance](https://www.usenix.org/legacy/events/osdi99/full_papers/castro/castro.pdf)
- [Flexible Paxos](https://arxiv.org/abs/1608.06696)

### Guide 05 reference selection

- [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
- [SqlClient distributed transactions](https://learn.microsoft.com/en-us/sql/connect/ado-net/distributed-transactions)
- [Prevent Service Bus message loss and duplicates](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-message-loss-and-duplicates)
- [Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions)
- [Transactional outbox with Cosmos DB](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-outbox-cosmos)
- [.NET cloud-native distributed data](https://learn.microsoft.com/en-us/dotnet/architecture/cloud-native/distributed-data)

### Guide 06 reference selection

- [Microsoft — Transactional Outbox](https://learn.microsoft.com/en-us/azure/architecture/databases/guide/transactional-out-box-cosmos)
- [Microsoft — Messaging service comparison](https://learn.microsoft.com/en-us/azure/event-grid/compare-messaging-services)
- [Microsoft — Service Bus architecture best practices](https://learn.microsoft.com/en-us/azure/well-architected/service-guides/azure-service-bus)
- [Microsoft — Service Bus queues, topics, subscriptions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-queues-topics-subscriptions)
- [Microsoft — Service Bus .NET quickstart](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dotnet-get-started-with-queues)
- [Microsoft — Event Hubs partition load balancing](https://learn.microsoft.com/en-us/azure/event-hubs/event-processor-balance-partition-load)

### Guide 07 reference selection

- [Microsoft Azure Architecture Center — Sharding pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/sharding)
- [Partition around limits](https://learn.microsoft.com/en-us/azure/architecture/guide/design-principles/partition)
- [Well-Architected — Partition data](https://learn.microsoft.com/en-us/azure/well-architected/design-guides/partition-data)
- [Multitenant storage architecture](https://learn.microsoft.com/azure/architecture/guide/multitenant/approaches/storage-data)
- [Multitenancy and Azure SQL Database](https://learn.microsoft.com/en-us/azure/architecture/guide/multitenant/service/sql-database)
- [Azure SQL elastic shard map management](https://learn.microsoft.com/en-us/azure/azure-sql/database/elastic-scale-shard-map-management)

### Guide 08 reference selection

- [Cache-Aside pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cache-aside)
- [Caching guidance](https://learn.microsoft.com/en-us/azure/architecture/best-practices/caching)
- [HybridCache in ASP.NET Core 10](https://learn.microsoft.com/aspnet/core/performance/caching/hybrid?view=aspnetcore-10.0)
- [In-memory caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/memory?view=aspnetcore-10.0)
- [Distributed caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/distributed?view=aspnetcore-10.0)
- [Output caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/output?view=aspnetcore-10.0)

### Guide 09 reference selection

- [YARP overview](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/yarp-overview?view=aspnetcore-10.0)
- [YARP configuration files](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-files?view=aspnetcore-10.0)
- [YARP load balancing](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/load-balancing?view=aspnetcore-10.0)
- [YARP destination health checks](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/dests-health-checks?view=aspnetcore-10.0)
- [YARP middleware](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/middleware?view=aspnetcore-10.0)
- [YARP authentication and authorization](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/authn-authz)

### Guide 10 reference selection

- [Debug ThreadPool starvation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/debug-threadpool-starvation)
- [Garbage collection and performance](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/performance)
- [Workstation and server GC](https://learn.microsoft.com/en-us/dotnet/standard/garbage-collection/workstation-server-gc)
- [GC runtime configuration](https://learn.microsoft.com/en-us/dotnet/core/runtime-config/garbage-collector)
- [EF Core advanced performance topics](https://learn.microsoft.com/en-us/ef/core/performance/advanced-performance-topics)
- [Test HTTP resilience with Dev Proxy](https://learn.microsoft.com/en-us/microsoft-cloud/dev/dev-proxy/how-to/test-dotnet-http-resilience)

### Guide 11 reference selection

- [ASP.NET Core rate limiter samples](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit-samples?view=aspnetcore-10.0)
- [YARP rate limiting](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/rate-limiting?view=aspnetcore-10.0)
- [YARP request timeouts](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/timeouts?view=aspnetcore-10.0)
- [HTTP client-side rate limiting](https://learn.microsoft.com/en-us/dotnet/core/extensions/http-ratelimiter)
- [RateLimiter API](https://learn.microsoft.com/en-us/dotnet/api/system.threading.ratelimiting.ratelimiter)
- [TimeProvider](https://learn.microsoft.com/en-us/dotnet/api/system.timeprovider)

### Guide 12 reference selection

- [RFC 6585 — Additional HTTP Status Codes](https://www.rfc-editor.org/rfc/rfc6585)
- [RFC 8785 — JSON Canonicalization](https://www.rfc-editor.org/rfc/rfc8785)
- [RFC 9562 — UUIDs](https://www.rfc-editor.org/rfc/rfc9562)
- [Microsoft — HttpRetryStrategyOptions](https://learn.microsoft.com/en-us/dotnet/api/microsoft.extensions.http.resilience.httpretrystrategyoptions)
- [Microsoft — Async request-reply](https://learn.microsoft.com/en-us/azure/architecture/patterns/async-request-reply)
- [Microsoft — SQL unique constraints](https://learn.microsoft.com/en-us/sql/relational-databases/tables/create-unique-constraints)

### Guide 13 reference selection

- [Hybrid Logical Clocks paper](https://cse.buffalo.edu/tech-reports/2014-04.pdf)
- [Chandy–Lamport snapshots](https://lamport.azurewebsites.net/pubs/chandy.pdf)
- [Kafka Streams core concepts](https://kafka.apache.org/43/documentation/streams/core-concepts/)
- [Kafka Streams developer guide](https://kafka.apache.org/documentation/streams/developer-guide/)
- [Flink event time](https://nightlies.apache.org/flink/flink-docs-stable/docs/concepts/time/)
- [Flink watermark generators](https://nightlies.apache.org/flink/flink-docs-stable/docs/dev/datastream/event-time/built_in/)

### Guide 14 reference selection

- [Temporal — Workflow definition and determinism](https://docs.temporal.io/workflow-definition)
- [Temporal — Activity definition](https://docs.temporal.io/activity-definition)
- [Temporal — Retry policies](https://docs.temporal.io/encyclopedia/retry-policies)
- [Temporal — Workflows](https://docs.temporal.io/workflows)
- [Temporal — .NET SDK documentation](https://docs.temporal.io/develop/dotnet)
- [Temporal — .NET SDK repository](https://github.com/temporalio/sdk-dotnet)

### Guide 15 reference selection

- [.NET 10 BackgroundService ExecuteAsync change](https://learn.microsoft.com/en-us/dotnet/core/compatibility/extensions/10.0/backgroundservice-executeasync-task)
- [Worker Services](https://learn.microsoft.com/en-us/dotnet/core/extensions/workers)
- [IHostedService timer implementation](https://learn.microsoft.com/en-us/dotnet/core/extensions/timer-service)
- [PeriodicTimer](https://learn.microsoft.com/en-us/dotnet/api/system.threading.periodictimer?view=net-10.0)
- [Scoped services within BackgroundService](https://learn.microsoft.com/en-us/dotnet/core/extensions/scoped-service)
- [Generic Host](https://learn.microsoft.com/en-us/dotnet/core/extensions/generic-host)

### Guide 16 reference selection

- [OTLP example](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-otlp-example)
- [Prometheus, Grafana and Jaeger example](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/observability-prgrja-example)
- [ASP.NET Core metrics](https://learn.microsoft.com/en-us/aspnet/core/metrics/overview?view=aspnetcore-10.0)
- [Distributed tracing instrumentation](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing-instrumentation-walkthroughs)
- [Logging in .NET](https://learn.microsoft.com/en-us/dotnet/core/extensions/logging)
- [High-performance logging](https://learn.microsoft.com/en-us/dotnet/core/extensions/high-performance-logging)

### Guide 17 reference selection

- [Azure SQL failover groups](https://learn.microsoft.com/en-us/azure/azure-sql/database/failover-group-sql-db)
- [Azure SQL reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-sql-database)
- [Cosmos DB disaster recovery](https://learn.microsoft.com/en-us/azure/cosmos-db/disaster-recovery-guidance)
- [Service Bus Geo-Replication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-geo-replication)
- [Service Bus Geo-DR](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-geo-dr)
- [Service Bus reliability](https://learn.microsoft.com/en-us/azure/reliability/reliability-service-bus)

### Additional implementation entry points

- [YARP documentation](https://learn.microsoft.com/aspnet/core/fundamentals/servers/yarp/yarp-overview)
- [ASP.NET Core rate limiting](https://learn.microsoft.com/aspnet/core/performance/rate-limit)
- [HTTP resilience in .NET](https://learn.microsoft.com/dotnet/core/resilience/http-resilience)
- [EF Core transactions](https://learn.microsoft.com/ef/core/saving/transactions)
- [SQL Server availability groups](https://learn.microsoft.com/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server)
- [Azure Service Bus .NET SDK](https://learn.microsoft.com/dotnet/api/overview/azure/messaging.servicebus-readme)
- [Apache Kafka documentation](https://kafka.apache.org/documentation/)
- [Confluent .NET client overview](https://docs.confluent.io/kafka-clients/dotnet/current/overview.html)
- [Redis Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
- [OpenTelemetry Collector](https://opentelemetry.io/docs/collector/)
- [W3C Trace Context](https://www.w3.org/TR/trace-context/)
- [Google SRE Workbook — Alerting on SLOs](https://sre.google/workbook/alerting-on-slos/)
- [Kubernetes CronJobs](https://kubernetes.io/docs/concepts/workloads/controllers/cron-jobs/)
- [Temporal documentation](https://docs.temporal.io/)
- [Durable Functions overview](https://learn.microsoft.com/azure/azure-functions/durable/durable-functions-overview)
- [Dapr Workflow](https://docs.dapr.io/developing-applications/building-blocks/workflow/workflow-overview/)
- [Camunda documentation](https://docs.camunda.io/)
- [RFC 9110 HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6 documentation](https://grafana.com/docs/k6/latest/)

### Verification status and limitations

The guide was assembled from the actual 17 Phase 03 source files and the master roadmap. Primary laboratory code is adapted from Guide 14, retaining its three database names and contracts; new gateway and broker adapter exercises are provided above. Structural validation checks numbered headings, balanced fences and relative links. No .NET SDK, Docker, sqlcmd or Redis executable was found in the authoring environment; no C# compilation, SQL execution, broker provisioning, Redis/Collector integration, Mermaid rendering, actual regional promotion, fault/chaos tests or benchmarks were performed. All calculations are modeled, expected test outcomes are not executed results. The code is educational and requires implementation/validation before use. Fixed synthetic actors, single tenant, two accounts, simplified signed subledger and permanent-idempotency rail simulator are explicit simplifications. The local fence is not independent regional authority. Production JWT/mTLS, mandatory risk gate, full accounting, independent restore authority, complete relay/consumer hosts, multi-destination tracking, actual global infrastructure and end-to-end external settlement remain extensions. The original roadmap file is unchanged. Phase 03 authoring is complete; operational certification remains pending.

