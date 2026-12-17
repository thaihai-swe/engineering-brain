# Guide 10 — Cloud Data Platforms Decision Guide

**Phase 05 — Cloud & Infrastructure Engineering Handbook | 05.10 of 15 | ADR-CLOUD-010**  
**Baseline:** 14 December 2026. **Status:** proposed architecture and laboratory workbook; selected official references checked; execution and independent approval pending.

## 01 — Core principles and mental models

### 1.1 Scope and inherited contracts

The [master roadmap](enterprise-engineering-master-roadmap.md) specifies deployment of private managed data dependencies as practical evidence. This completes M2 authoring, not M2 implementation acceptance. Reuse [Phase 04 integration](phase-04-security-engineering-integration-review.md) and its unresolved D02–D16 backlog. The previous decisions remain proposed:

| ADR | Inherited contract |
|---|---|
| [001](cloud-architecture-fundamentals-decision-guide.md) | Managed-service-first; SQL MI compatibility assessment against SQL Server 2022, SQL VM fallback |
| [002](cloud-landing-zones-governance-decision-guide.md) | Separate environment subscriptions and governance |
| [003](cloud-infrastructure-as-code-decision-guide.md) | Bicep primary; Terraform owns separate lab resources and state |
| [004](cloud-networking-decision-guide.md) | Private data paths, isolated networks, DNS and negative connectivity tests |
| [005](cloud-identity-iam-decision-guide.md) | Distinct scoped runtime, deployment, grant and reconciliation identities |
| [006](cloud-compute-architecture-decision-guide.md) | ACA preferred; AKS conditional; measured dependency budgets |
| [007](cloud-container-engineering-decision-guide.md) | Immutable signed images, locked builds and provenance |
| [008](cloud-kubernetes-fundamentals-decision-guide.md) | Declarative orchestration; local tests distinct from Azure tests |
| [009](cloud-kubernetes-production-architecture-decision-guide.md) | Conditional private multi-zone AKS; coordinated scaling and maintenance |

| Evidence | Meaning |
|---|---|
| V-DOC | Observed in retrieved handbook excerpts |
| V-REF | Limited claim supported by retrieved official documentation |
| P | Proposed design, assumption, calculation or unexecuted example |
| U | Unknown or unverified |
| E | Executed evidence bound to exact artifact and environment; none for runtime here |
| A | Independent accountable approval; none here |

Use only synthetic records, approved isolated subscriptions, capped load, budget and named cleanup owner. All design targets, prices and snippets are P unless specifically marked. No real payment rails or production credentials. Relative links assume sibling files. This is an engineering workbook, not a turnkey repository.

### 1.2 Authority before technology

A database provides a contract for durable state, concurrency and recovery. A cache trades freshness for latency. A broker transfers obligations across time and failure boundaries. Object storage preserves byte sequences under access and retention policies. Managed services change the operating responsibility boundary, not the application consistency model.

| State | Authority | Permitted loss | Recovery source |
|---|---|---|---|
| Payment instructions, journals, balances, entitlements | SQL | Only within independently approved RPO; acknowledged missing effects require resolution | SQL recovery plus external reconciliation |
| Idempotency keys and outbox/inbox | Same SQL transaction boundary | Same as financial transaction | SQL and independent delivery receipts |
| Read cache | Redis | Entire cache | Authorized SQL reads, bounded rebuild |
| Messages | Service Bus | No silent obligation loss | Durable outbox, broker recovery, inbox and settlement evidence |
| Audit evidence | Protected Blob Storage | According to approved retention and audit RPO | Independent evidence receipts and protected copies |

ACID is not equivalent to geographic durability. A successful HTTP response, cache write, broker acknowledgement, transaction commit and external settlement are distinct events. Exactly-once financial effects are achieved by business keys, atomic transactions and reconciliation, not by a claim of exactly-once message transport.

### 1.3 Workload and service models

| Dimension | OLTP | OLAP |
|---|---|---|
| Access | Small selective reads/writes | Large scans and aggregations |
| Latency | Low transaction latency | Throughput and time-to-insight |
| Design | Rowstore, constraints, selective indexes | Columnar formats, partitions, star schemas |
| Isolation | Current transaction semantics | Explicit freshness/snapshot contract |
| Banking use | Posting and entitlements | Reporting and risk analytics |

Relational models express keys, joins and integrity constraints; document models optimize aggregate-shaped access; key-value models optimize lookup; wide-column and analytical systems serve distinct workloads. Cosmos DB partition key and RU economics require workload redesign, not a drop-in SQL migration. PostgreSQL Flexible Server is a strong relational alternative but T-SQL, SQL Server isolation behavior and EF provider differences require porting. Use read replicas for eligible reads only; stale replicas cannot decide current spending authority.

| Responsibility | SQL VM | SQL MI/SQL Database | Application owner always |
|---|---|---|---|
| Guest OS and engine patch | Customer-managed with optional automation | Platform-managed | Verify maintenance impact |
| HA infrastructure | Design/configure | Tier-dependent managed mechanisms | Select topology, test failover |
| Backup | Configure and verify | Automated service backup with selected retention | Restore, reconcile, approve retention |
| Schema and queries | Customer | Customer | Correctness and tuning |
| Identity and keys | Shared | Shared | Least privilege, rotation and recovery |

## 02 — Architecture and internal mechanisms

### 2.1 Banking data cell

```mermaid
flowchart TB
  C[Customer and workforce] --> G[WAF and APIM]
  G --> A[ACA payment API or conditional AKS]
  A --> S[(SQL MI or SQL VM)]
  A --> R[(Azure Managed Redis)]
  S --> O[Outbox relay]
  O --> B[Service Bus Premium]
  B --> W[Settlement worker]
  W --> S
  S --> I[Independent reconciliation]
  X[Independent expected instructions and settlement receipts] --> I
  I --> E[(Protected evidence blobs)]
  A --> T[OTel and Azure Monitor]
  W --> T
  T --> E
```

Each arrow is a separately tested network and identity contract. Evidence collection uses its own scoped identity; telemetry is not the authoritative ledger. A reconciliation job compares independent sources, never a projection against itself. A regional standby is not a second active writer.

### 2.2 SQL service architecture and compatibility

SQL Database exposes database-centric PaaS, including single databases, elastic pools (shared provisioned resources) and eligible serverless options (compute elasticity with tier-specific auto-pause behavior). SQL MI exposes an instance-oriented managed service with broader SQL Server compatibility and VNet-native deployment. SQL VM exposes guest and engine control. A compatibility level controls selected database behavior, not availability of instance features or OS access.

General Purpose typically separates compute from durable remote storage; Business Critical uses local storage and replicated compute/storage for low-latency workloads. SQL Database Hyperscale separates log service, page servers and compute replicas; do not assume its architecture or limits apply to MI. MI has tier-specific storage architecture and limits, including evolving Next-gen General Purpose options. vCore count is a sizing unit, not a universal CPU throughput guarantee. Verify hardware generation, region, licensing and exact limits (R01–R04).

```mermaid
flowchart LR
  Q[SQL client] --> C[Compute engine]
  C --> P[Buffer pool and query processors]
  P --> L[Write-ahead transaction log]
  L --> D[Durable log boundary]
  P --> F[Data pages and indexes]
  D --> H[HA or geo replication]
  F --> K[Backup and restore]
```

Write-ahead logging requires log durability before corresponding dirty pages are persisted. Commit latency depends on log flush, synchronous replication, CPU scheduling and contention. Group commit can amortize log flushes; log rate governance may throttle even when CPU is idle. Check WRITELOG, LOG_RATE_GOVERNOR where applicable, waits and log bytes per second rather than assuming more vCores solves every bottleneck. Data I/O includes read misses, writes, tempdb spills and backup/restore competition. Query Store captures query/plan/runtime history and can support plan regression analysis; it is not full distributed tracing. Monitor baseline p95/p99, logical reads, physical reads, log flush latency, blocking, deadlocks, plan variability, memory grants, tempdb, and statistics freshness.

| Compatibility probe | MI candidate | VM fallback trigger |
|---|---|---|
| T-SQL procedures, triggers, constraints, ledger | Run full baseline suite and digest verification | Required feature unavailable or divergent |
| SQL Agent jobs | Inventory job subsystems, credentials, external dependencies | Unsupported subsystem required |
| Cross-database queries | Verify supported topology and permission chain | Cross-instance/linked-server semantics incompatible |
| CLR, FILESTREAM, FileTable, extended procedures | Compare documented restrictions and test actual dependencies | Required OS/file integration unavailable |
| Backup/restore | Test native supported formats and managed PITR | Required backup chain cannot be migrated |
| Logins, certificates, system DBs | Recreate supported principals and jobs | Instance recovery contract unmet |
| Collation, compatibility level | Compare query results, plans and sort behavior | Unacceptable semantic change |
| RLS, Always Encrypted, Audit | Prove exact feature and driver behavior | Mandatory security invariant fails |

V-REF: MI has documented T-SQL/instance differences and system databases are not replicated through failover groups (R01); a migration cannot assume full instance equivalence. Inventory server-level dependencies separately. Capture source build, target update policy, database compatibility level, schema checksum, row counts by tenant, financial sums, execution plans and test results. Use representative SQL Server baseline backups with synthetic data; compare restore paths and supported versions. No production migration in a teaching lab.

### 2.3 Availability and database recovery

Local HA mitigates selected infrastructure failures, zone redundancy reduces zone-correlated loss where supported, and geo-replication/failover groups address regional failure. Readable secondaries may lag. Planned failover can synchronize where supported; forced failover can lose unreplicated data. Do not use DNS change as writer fencing. SQL Database failover groups and MI failover groups have differing prerequisites and scope; test listener DNS, target identity, private routing and login/job recreation. Automated backups support point-in-time restore within configured retention; LTR addresses longer retention and has separate cost. Restore creates a recoverable database, not a verified business service. Verify backup redundancy, supported restore regions, keys, logins, schema and data integrity. Recovery point is measured from recovered committed facts, not backup job start time.

```mermaid
sequenceDiagram
  participant A as Application
  participant P as Primary SQL
  participant S as Standby SQL
  participant R as Recovery coordinator
  A->>P: Commit instruction and outbox
  P-->>S: Replicate according to configured mode
  R->>R: Stop ingress and prove old writer fenced
  R->>S: Promote only under approved recovery procedure
  R->>S: Validate epoch, recovered journal and inbox
  R->>R: Reconcile independent receipts
  R-->>A: Resume authorized traffic after gate
```

A database-local epoch stored in an asynchronously replicated database cannot alone prevent a disconnected former primary accepting writes. Require storage/platform-level fencing or externally enforced exclusive write authority, independently verified before promotion. If fencing is uncertain, stop writes. Restore from backup to isolated network first; never attach restored writer to live broker until environment, epoch and data identity are approved.

### 2.4 Private SQL connectivity and identity

MI native VNet deployment uses a dedicated delegated subnet with service-managed networking requirements; private endpoints may provide additional private paths subject to endpoint limitations. Do not apply generic private endpoint templates to MI native endpoints. Validate delegated subnet size, route/NSG intent policy, supported ports and connection policy. SQL VM requires private IP, firewall, TLS certificate, patch and HA design. SQL Database private endpoints require correct private DNS and public access restriction. Always connect using approved FQDN, validate certificate and hostname, never use TrustServerCertificate=true as a production workaround.

```mermaid
sequenceDiagram
  participant A as API identity
  participant E as Entra
  participant N as Private DNS
  participant S as SQL endpoint
  A->>E: Acquire SQL resource token
  E-->>A: Short-lived access token
  A->>N: Resolve approved FQDN
  N-->>A: Approved private IP
  A->>S: TLS and token authentication
  S->>S: Database principal and procedure permission
  S->>S: Current tenant and maker-checker validation
  S-->>A: Committed result or explicit denial
```

Use Entra admin bootstrap via privileged identity, database principals mapped to workload identity, procedure-only grants for runtime, separate migration DDL principal, independent reconciliation read views. SQL MI login/user creation and directory lookup permissions differ from SQL Database contained user patterns; verify chosen syntax and identity resolution. Azure RBAC resource Contributor does not confer SQL database rights. Row-level security is defense in depth; tenant context must come from authenticated actor, not request payload; pooled connections require context reset/isolation tests. TDE encrypts files and backups at rest, not data seen by privileged SQL queries. Always Encrypted protects selected columns through compatible clients and key stores, with query restrictions and optional enclave requirements. TLS protects transport. CMK rotation requires old-key retention through backup recovery, identity permissions, expiry and purge protection. SQL Audit records relevant operations; do not log PAN, credentials or sensitive query parameters in ordinary telemetry.

### 2.5 Redis mechanics and consistency

Redis strings, hashes, sets, sorted sets, lists, streams and bitmaps support different access patterns. Most command execution is serialized within a shard; networking/I/O and background work may be threaded. A long Lua script or large key operation blocks competing work on that shard. Clustering distributes 16,384 hash slots using key hashing; hash tags co-locate keys for supported multi-key operations but can create hot shards. Azure Managed Redis offers clustering policies with differing client requirements (R05). Replicas and persistence improve recoverability but do not make a cache a financial authority. Eviction (allkeys/volatile LRU, LFU, TTL or noeviction as supported) differs from expiry; expired keys may be removed lazily or actively. Inspect memory including allocator fragmentation, replication buffers, client buffers, persistence and operational headroom.

```mermaid
flowchart LR
  A[API cache client] --> P[Cluster endpoint or routing client]
  P --> S1[Shard 1 slots]
  P --> S2[Shard 2 slots]
  S1 --> R1[Replica]
  S2 --> R2[Replica]
  A --> D[(SQL authority on authorized miss)]
```

Cache-aside reads cache then SQL on miss; read-through delegates miss loading to a caching abstraction; write-through updates cache as part of application write path but cannot atomically commit independent Redis and SQL without an explicit distributed protocol. For banking use cache-aside for non-authorizing read views; versioned outbox events invalidate/update derived entries. Never read cached balance or entitlements to authorize a transaction. Use tenant-aware key schema, bounded TTL with jitter, request coalescing, negative caching only for non-sensitive non-authorizing results, bounded SQL fallback and cache bypass for current decisions. Protect against stampede (many concurrent misses), penetration (repeated nonexistent keys) and avalanche (mass expiry or node loss). Redis WATCH/MULTI/EXEC supports optimistic concurrency within Redis, Lua scripts atomic within execution constraints; neither guarantees cross-system atomicity. Distributed locks can expire while work continues: use monotonically increasing fencing tokens enforced by the authoritative storage, not just Redis lock ownership.

```mermaid
sequenceDiagram
  participant A as API
  participant D as SQL
  participant R as Relay
  participant C as Cache
  A->>D: Commit financial change and invalidation outbox
  D-->>A: Commit result
  R->>D: Read committed event and version
  R->>C: Invalidate or version-guard update
  Note over C: Stale fills may race with invalidation
  A->>D: Authorize next transaction using current state
```

A stale fill after invalidation can resurrect old data. For versioned views maintain a monotonic version watermark with atomic compare/update in the same slot, or accept bounded stale display with short TTL and explicit freshness. On cache outage shed nonessential reads, cap fallback concurrency, avoid synchronized retries. Use singleton StackExchange.Redis multiplexer, asynchronous commands, pipelining for independent commands (not atomicity), observe timeout and pending queues. V-REF: Azure Managed Redis Entra authentication requires renewal before token expiry on established connections (R06–R07). Use a supported token-refresh integration; avoid manual one-time token-as-password. TLS, private endpoint, DNS and cache data access policy remain independent controls.

### 2.6 Service Bus mechanics

A namespace contains queues and topics. Queue consumers compete; a topic fans out to subscription queues with filters and actions. Each subscription has independent delivery, lock and DLQ state. Standard supports topics, sessions, transactions and duplicate detection; Premium offers dedicated messaging units and private connectivity (V-REF R08). Select Premium for proposed private banking workloads, subject to tier, region and quota validation. Entity limits (size, message size, sessions, connections, operations) differ by tier and protocol; record actual limits rather than hardcode universal values.

```mermaid
flowchart LR
  O[Outbox relay] --> T[Payment events topic]
  T --> S[Settlement subscription]
  T --> A[Audit subscription]
  S --> W[Competing settlement workers]
  A --> E[Evidence consumer]
  S --> D[Dead-letter queue]
```

Peek-lock delivers a message under a temporary lock; Complete removes it, Abandon releases it for redelivery, DeadLetter moves it to DLQ, Defer leaves it retrievable by sequence number. Receive-and-delete risks loss before processing; reject for financial obligations. Lock renewal is bounded and can fail during network loss or service updates; delivery count can rise on abandon or lock expiry. TTL expiration can drop or dead-letter depending on configuration; expired obligations still need reconciliation. Scheduled delivery is not a precise execution-time guarantee. Duplicate detection uses message identity within a configured time window, not permanent business deduplication (R09). Sessions serialize handling for a session when configured correctly; order is session-scoped, not global and not a guarantee of ordered business effects under retries or DLQ replay. Assign session key to the actual ordering domain, not arbitrary global tenant if throughput matters. Broker transactions cover supported broker operations, not an external SQL transaction. Geo-DR metadata replication differs from data replication. V-REF: Premium geo-replication can replicate message state/data, and forced promotion may still yield duplicates or missing recent changes (R10). Retain durable outbox history and independent receipts.

```mermaid
sequenceDiagram
  participant P as Payment API
  participant D as SQL authority
  participant R as Outbox relay
  participant B as Service Bus
  participant W as Settlement worker
  P->>D: Atomic ledger and outbox commit
  R->>D: Claim pending outbox with lease
  R->>B: Send stable MessageId
  B-->>R: Accepted
  R->>D: Record send observation
  B->>W: Peek-lock delivery
  W->>D: Atomic inbox uniqueness and business effect
  D-->>W: Committed or existing outcome
  W->>B: Complete after durable commit
```

Crash after send before marking outbox leads to retry; crash after inbox commit before Complete leads to redelivery. Both must preserve one effect. Claim leases improve relay efficiency but are not financial authority. Stable event IDs and payload hashes identify immutable obligations. For external settlement, use provider idempotency key and query ambiguous outcomes before retry; inbox commit alone cannot atomically commit external rails. DLQ requires accountable review, reason classification, payload minimization and controlled replay with original business key. Never bulk replay blindly. Prefetch increases throughput but lock time starts before processing; cap prefetch and MaxConcurrentCalls with measured processing latency, lock duration, memory and SQL capacity. Track oldest message age as well as queue count; queue count alone misses stalled sessions or poison messages.

### 2.7 Storage mechanics and protection

Storage accounts expose service-specific endpoints. Blob block blobs suit evidence documents; append blobs suit append-oriented records but appending alone is not WORM; page blobs suit random-access page workloads. Azure Files offers SMB/NFS shares subject to tier and auth support. Queue Storage is simple asynchronous delivery without Service Bus sessions/topics; Table Storage is partition-key/row-key NoSQL for simple access patterns. Do not substitute either for SQL financial transactions. Block blob tiers hot, cool, cold and archive vary in access costs, retention/early deletion and restore latency. Archive is offline and requires rehydration; do not archive records needed within minutes. Lifecycle policies transition/delete eligible data; legal holds and immutable retention constrain deletion.

| Redundancy | Local copies | Regional behavior |
|---|---|---|
| LRS | Within primary location | No regional secondary |
| ZRS | Across primary zones | No regional secondary |
| GRS | Primary local plus async secondary | Secondary access after failover |
| GZRS | Primary zones plus async secondary | Secondary access after failover |
| RA-GRS | GRS | Read secondary before failover |
| RA-GZRS | GZRS | Read secondary before failover |

Durability is probability of retaining data, availability is ability to access it. Asynchronous replication has lag and cannot guarantee zero RPO. Redundancy is not backup: deletion or corruption can replicate. Versioning, soft delete, snapshots and backups have differing recovery scope. WORM retention/holds preserve protected records; locked policies can be difficult or impossible to shorten. Use a separate evidence account, approved retention classification and legal review before lock. V-REF: Blob immutable storage supports WORM policies and legal holds (R11). Store hash and signed manifest in independently controlled custody; WORM does not prove source truth or completeness. Avoid indefinite retention of personal data; reconcile deletion requests with lawful retention and hold ledger. Use Entra data-plane roles rather than broad account keys. SAS is a bearer delegation, short-lived and least privilege; prefer user delegation SAS where supported, avoid logging URLs containing tokens (R12). Disable shared key access only after compatibility review. Private endpoints per service subresource, private DNS, TLS, public access restrictions, CMK lifecycle and independent access verification.

```mermaid
flowchart TB
  W[Evidence producer] --> M[Redacted record and content hash]
  M --> B[Protected blob version]
  M --> J[Independent signed manifest]
  B --> L[Retention or legal hold]
  J --> V[Independent verifier]
  L --> V
  V --> R[Receipt and discrepancy register]
```

### 2.8 Private data path and recovery boundaries

```mermaid
flowchart TB
  subgraph P[Production subscription and private network]
    A[ACA or AKS workload subnet] --> F[Approved private DNS]
    A --> S[MI delegated subnet]
    A --> E[Private endpoint subnet]
    E --> R[Managed Redis]
    E --> B[Service Bus]
    E --> K[Key Vault]
    E --> O[Blob evidence]
  end
  N[Nonproduction isolated network] -. denied .-> P
  D[DR network and identities] -. controlled promotion .-> P
```

| Target | Connection contract | Authorization contract |
|---|---|---|
| SQL | Native private MI FQDN or approved alternative | SQL principal + procedure/view grants |
| Redis | Private endpoint, TLS, correct cluster policy | Entra cache user + supported command policy |
| Service Bus | Premium private endpoint, AMQP/TLS or approved WebSockets | Data Sender or Receiver at narrow entity scope |
| Storage | Blob private endpoint, HTTPS | Evidence writer/read-only verifier roles |
| Key Vault | Private endpoint, TLS | Key/secret-specific role and separate administration |

Use service-specific DNS zones and record mappings from approved module catalog, not guessed suffixes. Resolve from actual workload network and check certificate hostname and target access. Cross-environment denial requires separate identities, routes and target grants; a timeout is not proof of authorization denial. Test reachable but unauthorized targets separately using approved synthetic principal. No production data copy to nonprod.

## 03 — Capability comparison matrices

### 3.1 Platform fit and mandatory gates

| Capability | SQL Database | SQL MI | SQL VM | PostgreSQL Flexible Server | Cosmos DB NoSQL |
|---|---|---|---|---|---|
| Canonical T-SQL compatibility | Database-centric subset | Broad instance compatibility, not identical | Closest to baseline with matching version/config | Port required | Redesign required |
| Guest access | No | No | Yes | No | No |
| Instance jobs | Alternative orchestration | SQL Agent with restrictions | SQL Agent | Alternative scheduler | Application workflows |
| Scaling model | Tier, vCore, elastic pool, eligible serverless | Instance tier/vCore/storage | VM and disk sizing | Compute/storage tier, replicas | RU or supported capacity model, partitions |
| Managed HA/backup | Tier-specific | Tier-specific | Customer config and operations | Managed options | Account consistency/regions/backup options |
| Financial cross-row invariants | Relational transactions | Relational transactions | Relational transactions | Relational transactions with port | Transaction scope constrained by logical partition |
| Operational burden | Lower | Lower than VM | Higher | Lower than VM | Lower infrastructure, higher redesign |
| Phase 05 role | Conditional greenfield option | Preferred compatibility candidate | Fallback | Separate workload candidate | Document/telemetry candidate |

Mandatory acceptance gates: semantic equivalence, security feature compatibility, restore and reconciliation, availability, capacity, data residency, private connectivity and approved cost. Weighted scores are subordinate to hard gates. Illustrative weights compatibility 35%, operations 20%, reliability 20%, security 15%, cost 10%. MI scores 4,5,4,4,3 -> 4.10; VM 5,2,3,4,3 -> 3.65; SQL Database 2,5,4,4,4 -> 3.50. These are subjective preliminary scores, not evidence of compatibility or actual prices.

### 3.2 Data access and delivery decisions

| Requirement | Prefer | Reject as default | Reason |
|---|---|---|---|
| Current payment authorization | SQL transaction | Cache or read replica | Fresh entitlement and concurrency |
| Bounded stale catalog/read view | Redis cache-aside | Synchronous dual writes | Cache disposable, SQL durable |
| Durable asynchronous payment | Service Bus peek-lock plus outbox/inbox | Receive-and-delete | Crash safety |
| Per-account ordered handling | Sessions + sequence/invariant checks | Global ordering assumption | Parallelism across ordering domains |
| Fan-out audit and settlement | Topic/subscriptions | One competing queue for both | Independent obligations |
| Simple noncritical work | Queue Storage if appropriate | Premium broker automatically | Cost/feature trade-off |
| Protected evidence | Block blobs, retention and signed receipt | Mutable logs alone | Integrity and custody |
| Low-latency shared files | Azure Files if required | Blob pretending to be POSIX | Different filesystem semantics |
| Analytical workloads | Separate read model or analytical platform | Large scans on primary posting DB | Isolate OLTP performance |

### 3.3 Security and recovery comparison

| Feature | Prevents or mitigates | Does not establish |
|---|---|---|
| Private Link | Public network exposure | Data-plane identity |
| Entra token | Authentication | Current tenant authorization |
| TDE | Offline file/backup disclosure | Privileged query disclosure |
| Always Encrypted | Selected plaintext visibility at engine | Universal query support |
| RLS | Unintended row access | Correct maker-checker procedure |
| SQL Ledger | Tamper evidence with external digest | Impossibility of administrator tampering |
| Redis persistence | Cache rebuild cost | Financial durability |
| Service Bus duplicate detection | Some duplicate sends in window | Permanent deduplication |
| Blob WORM | Modification/deletion within scope | Evidence completeness |
| Geo replication | Regional resilience | Zero RPO by default |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
  A[Classify state and correctness] --> B{Financial authority?}
  B -->|Yes| C{Existing SQL Server dependencies?}
  C -->|Yes| D[Assess SQL MI]
  D --> E{All mandatory gates pass?}
  E -->|No| F[SQL VM compatibility fallback]
  E -->|Yes| G[Managed SQL candidate]
  C -->|No| H[Compare relational platforms]
  B -->|No| I{Derived view or obligation?}
  I -->|Derived| J[Redis with bounded fallback]
  I -->|Obligation| K[Service Bus with outbox and inbox]
  I -->|Evidence| L[Protected Blob Storage]
```

```mermaid
flowchart TD
  A[Recovery incident] --> B{Old writer conclusively fenced?}
  B -->|No| C[Stop financial writes and escalate]
  B -->|Yes| D{Recovered data and keys verified?}
  D -->|No| E[Restore isolated and investigate]
  D -->|Yes| F{Independent reconciliation passes?}
  F -->|No| G[Quarantine missing or ambiguous effects]
  F -->|Yes| H[Controlled promotion and monitor]
```

Selection procedure: inventory schema and engine requirements; classify data, latency and loss tolerance; obtain region/SKU quota and pricing evidence; compare private connectivity and identity; build isolated candidate; execute migration, load, security and restore tests; obtain accountable risk and cost approval. Do not replace SQL MI merely because SQL Database is cheaper or Redis is faster. Avoid selecting an enterprise SKU without demonstrating workload need. Revisit decision on compatibility, cost, regulatory geography, failed SLO, vendor retirement or new dependency.

## 05 — Practical implementation examples and integrated laboratories

### 5.1 Repository and ownership contract

```text
banking-platform/
  src/Payments.Api/              # canonical Phase 02/04 API
  src/Outbox.Relay/              # sender only
  src/Settlement.Worker/         # receiver and scoped settlement procedures
  src/Reconciliation.Job/        # independently owned read/receipt identity
  src/Reporting.Job/             # non-authoritative reads
  db/migrations/                 # separately authorized DDL
  db/tests/                      # invariant and compatibility fixtures
  infra/bicep/modules/data/      # sql-mi, redis, servicebus, storage, private-endpoint
  infra/bicep/roots/data/        # per-environment parameters
  infra/terraform-alternative/   # different resource ownership and state
  tests/Integration/            # xUnit and Testcontainers
  tests/CloudAcceptance/        # actual private endpoints and workload identities
  tests/Load/                    # k6 controlled load
  evidence/schemas/              # immutable result contracts
  .github/workflows/             # approved federated pipeline
  pipelines/                    # Azure DevOps alternative
```

Keep application schema releases separate from infrastructure deployments. Bicep owns shared Azure resources; independently owned Terraform lab does not import or modify the same resources. Use environment-specific subscriptions, protected state, approved identities, separate grant pipeline and no account keys in parameters, outputs or state. Module contracts:

| Module | Inputs | Outputs (nonsecret) | Acceptance |
|---|---|---|---|
| sql-mi | approved subnet, SKU, storage, admin bootstrap, identity, backup policy | resource ID, FQDN | compatibility, private path, restore, role denial |
| redis | approved tier, clustering, capacity, identity policy | resource ID, host/port | token refresh, private access, memory, fallback |
| servicebus | Premium capacity, queues/topics, lock/TTL/session policy | namespace FQDN, entity names | private access, sender/receiver denial, redelivery |
| storage | redundancy, retention, public/shared-key restrictions | resource ID, endpoint | authorized write, denied delete, restore |
| private-endpoint | resource ID, exact subresource, subnet, zone | endpoint ID | DNS from actual workload, denied external path |
| identity-grants | scoped principal IDs, role definitions | assignment IDs | independent authorization tests |
| diagnostics | approved destination and category | setting ID | redaction, receipt completeness |

### 5.2 Bicep teaching module: private Service Bus and evidence storage

The following excerpts are proposed for a dedicated lab resource group. Validate API versions and properties against current resource provider schemas before deployment. Storage names must be globally unique; Service Bus Premium minimum capacity and regional availability need approval. MI and Redis modules are intentionally contracts rather than guessed full deployment definitions: generate the supported current AVM/provider template, pin version, inspect network, SKU, encryption, identity and backup defaults; validate separately. Do not deploy expensive MI merely to test syntax. Example uses existing private DNS zones and endpoint subnet supplied by platform team. No role assignments are silently made by resource deployment.

```bicep
// modules/data/servicebus.bicep
param location string = resourceGroup().location
param namespaceName string
param endpointSubnetId string
param privateDnsZoneId string
resource ns 'Microsoft.ServiceBus/namespaces@2024-01-01' = {
  name: namespaceName
  location: location
  sku: { name: 'Premium', tier: 'Premium', capacity: 1 }
  properties: {
    disableLocalAuth: true
    publicNetworkAccess: 'Disabled'
    minimumTlsVersion: '1.2'
  }
}
resource queue 'Microsoft.ServiceBus/namespaces/queues@2024-01-01' = {
  parent: ns
  name: 'settlement'
  properties: {
    lockDuration: 'PT1M'
    maxDeliveryCount: 10
    defaultMessageTimeToLive: 'P7D'
    deadLetteringOnMessageExpiration: true
    requiresDuplicateDetection: true
    duplicateDetectionHistoryTimeWindow: 'PT10M'
  }
}
module pe 'private-endpoint.bicep' = {
  name: 'sb-pe'
  params: {
    endpointName: '${namespaceName}-pe'
    targetId: ns.id
    groupId: 'namespace'
    subnetId: endpointSubnetId
    zoneId: privateDnsZoneId
  }
}
output namespaceId string = ns.id
output queueId string = queue.id
```

```bicep
// modules/data/private-endpoint.bicep
param endpointName string
param targetId string
param groupId string
param subnetId string
param zoneId string
resource pe 'Microsoft.Network/privateEndpoints@2023-11-01' = {
  name: endpointName
  location: resourceGroup().location
  properties: {
    subnet: { id: subnetId }
    privateLinkServiceConnections: [{
      name: 'target'
      properties: { privateLinkServiceId: targetId, groupIds: [groupId] }
    }]
  }
}
resource zoneGroup 'Microsoft.Network/privateEndpoints/privateDnsZoneGroups@2023-11-01' = {
  parent: pe
  name: 'default'
  properties: {
    privateDnsZoneConfigs: [{
      name: 'approved-zone'
      properties: { privateDnsZoneId: zoneId }
    }]
  }
}
output endpointId string = pe.id
```

```bicep
// modules/data/evidence-storage.bicep
param accountName string
param endpointSubnetId string
param privateDnsZoneId string
resource st 'Microsoft.Storage/storageAccounts@2023-05-01' = {
  name: accountName
  location: resourceGroup().location
  sku: { name: 'Standard_ZRS' }
  kind: 'StorageV2'
  properties: {
    supportsHttpsTrafficOnly: true
    minimumTlsVersion: 'TLS1_2'
    allowBlobPublicAccess: false
    allowSharedKeyAccess: false
    publicNetworkAccess: 'Disabled'
    networkAcls: { defaultAction: 'Deny', bypass: 'None' }
  }
}
resource blob 'Microsoft.Storage/storageAccounts/blobServices@2023-05-01' = {
  parent: st
  name: 'default'
  properties: {
    isVersioningEnabled: true
    deleteRetentionPolicy: { enabled: true, days: 14 }
    containerDeleteRetentionPolicy: { enabled: true, days: 14 }
  }
}
resource evidence 'Microsoft.Storage/storageAccounts/blobServices/containers@2023-05-01' = {
  parent: blob
  name: 'evidence'
  properties: { publicAccess: 'None' }
}
module pe 'private-endpoint.bicep' = {
  name: 'blob-pe'
  params: {
    endpointName: '${accountName}-pe'
    targetId: st.id
    groupId: 'blob'
    subnetId: endpointSubnetId
    zoneId: privateDnsZoneId
  }
}
output accountId string = st.id
output containerId string = evidence.id
```

The storage excerpt enables versioning and recovery, **not WORM**. Create and test a short-lived unlocked retention policy in a separate disposable fixture before independently approving any locked policy. Do not lock an account that must be destroyed as part of a lab. Review encryption defaults, CMK requirements and region eligibility. Ensure DNS zone links and endpoint approvals are owned by the platform team. For sessions, create a separate session-enabled queue/entity at provisioning and adapt processor API; this sample is non-session.

### 5.3 Reproducible provisioning and independent Terraform laboratory

Create a reviewed root referencing the modules, use nonsecret environment parameters, approved subnet/zone IDs, exact subscription and resource group. Obtain approval before any billable operation. Use private runners for target probes. Example commands are unexecuted; `data-main.bicep` and `lab.bicepparam` are root artifacts to assemble from the above contracts.

```bash
set -euo pipefail
: "${LAB_SUBSCRIPTION:?approved sandbox subscription required}"
: "${LAB_RG:?approved dedicated resource group required}"
az account set --subscription "$LAB_SUBSCRIPTION"
[[ "$(az account show --query id -o tsv)" == "$LAB_SUBSCRIPTION" ]]
az group show --name "$LAB_RG" --query '{id:id,tags:tags}'
az bicep build --file data-main.bicep
az deployment group validate -g "$LAB_RG" -f data-main.bicep -p lab.bicepparam
az deployment group what-if -g "$LAB_RG" -f data-main.bicep -p lab.bicepparam
# Independent approval, exact artifact digest and environment check before create:
# az deployment group create -g "$LAB_RG" -f data-main.bicep -p lab.bicepparam
```

Terraform alternative: use a separate approved resource group/subscription, dedicated identity and remote backend with Entra access, locking and encrypted state. Pin provider version after compatibility checks; commit lock file. This illustrative minimal storage resource has public network disabled but requires an independently owned private endpoint and DNS module for access; it is not a full data platform.

```hcl
terraform {
  required_providers {
    azurerm = {
      source  = "hashicorp/azurerm"
      version = "~> 4.0"
    }
  }
  backend "azurerm" {}
}
provider "azurerm" { features {} }
variable "rg" { type = string }
variable "location" { type = string }
variable "name" { type = string }
resource "azurerm_storage_account" "lab" {
  name                            = var.name
  resource_group_name             = var.rg
  location                        = var.location
  account_tier                    = "Standard"
  account_replication_type        = "LRS"
  public_network_access_enabled   = false
  shared_access_key_enabled       = false
  allow_nested_items_to_be_public = false
  min_tls_version                 = "TLS1_2"
}
```

Run `terraform init` with approved backend configuration, `terraform validate`, `terraform plan -out=lab.plan`; protect plan as sensitive, obtain review, apply exact approved plan. Test private path and scoped storage identity, inventory state, compare drift. For retirement create `terraform plan -destroy -out=destroy.plan`, independently review retained evidence/holds and state ownership, then apply approved destroy plan. For Bicep remove only approved disposable lab resources after hold/dependency checks; incremental deployment does not delete omitted resources. Reconcile private endpoints, DNS records, role assignments, logs, backups and billing; never delete shared hub or real evidence.

### 5.4 .NET 10 data access and identity contracts

Use locked NuGet dependencies: Microsoft.Data.SqlClient, Microsoft.EntityFrameworkCore.SqlServer, Azure.Identity, StackExchange.Redis, Microsoft.Azure.StackExchangeRedis, Azure.Messaging.ServiceBus, Azure.Storage.Blobs, OpenTelemetry packages. Target net10.0 with C# 14. Confirm package versions and API signatures. The following excerpts are not a complete compiled app. SQL connection uses Microsoft.Data.SqlClient built-in Entra managed identity mode; for UAMI set User ID to supported client ID. AKS use supported workload identity authentication mode with appropriate driver version; local SQL container uses separate test fixture credentials. Keep connection strings stable to avoid pool fragmentation. Explicitly bound maximum pool size per process, connection string and identity. `DbContext` pooling is separate from SqlClient connection pooling.

```csharp
// Program.cs fragments: Azure ACA UAMI example; not for local developer fallback.
using Azure.Core;
using Azure.Identity;
using Azure.Messaging.ServiceBus;
using Azure.Storage.Blobs;
using Microsoft.EntityFrameworkCore;
using Microsoft.Data.SqlClient;
using StackExchange.Redis;

var builder = WebApplication.CreateBuilder(args);
var cfg = builder.Configuration;
var clientId = cfg["Identity:ClientId"] ?? throw new InvalidOperationException("Missing identity");
TokenCredential credential = new ManagedIdentityCredential(clientId);
builder.Services.AddSingleton(credential);
var cs = new SqlConnectionStringBuilder {
    DataSource = cfg["Sql:Host"], InitialCatalog = "Banking",
    Authentication = SqlAuthenticationMethod.ActiveDirectoryManagedIdentity,
    UserID = clientId, TrustServerCertificate = false,
    MaxPoolSize = 10, ConnectTimeout = 10
};
cs["Encrypt"] = "True";
builder.Services.AddDbContextPool<BankingContext>(o =>
    o.UseSqlServer(cs.ConnectionString, sql => sql.CommandTimeout(15)));
builder.Services.AddSingleton(_ => new ServiceBusClient(cfg["Bus:Namespace"], credential));
builder.Services.AddSingleton(_ => new BlobServiceClient(new Uri(cfg["Evidence:Uri"]!), credential));
// Register only the clients the specific workload is authorized to use.
// BankingContext and application authorization come from canonical repository.
```

For AKS, use `WorkloadIdentityCredential` for SDK clients, projected token and explicit federation. Do not accidentally fall back to node identity. Do not attach settlement, relay and evidence writer identities to the API merely for convenience. Driver built-in authentication or a reused stable AccessTokenCallback is preferred over setting a freshly acquired AccessToken on each connection (token value may partition pools). EnableRetryOnFailure is not a blanket correctness solution: EF retry execution strategy must encompass a user transaction as a unit and verify commit ambiguity with stable idempotency key. Never blindly replay an external settlement side effect. Preserve original cancellation and end-to-end deadline, cap retries, use jitter and distinguish transient errors from authorization and validation failures.

```csharp
// Redis connection initialization fragment; package API must be validated.
var options = ConfigurationOptions.Parse(cfg["Redis:HostAndPort"]!);
options.Ssl = true;
options.AbortOnConnectFail = false;
await options.ConfigureForAzureWithTokenCredentialAsync(credential);
var mux = await ConnectionMultiplexer.ConnectAsync(options);
// Register singleton, dispose on host shutdown; never create per HTTP request.
builder.Services.AddSingleton<IConnectionMultiplexer>(mux);
```

Use a cache adapter that catches only expected transient Redis errors, enforces a short timeout and shares a bounded fallback semaphore. SQL authorization and spending checks always bypass cache. Versioned display keys e.g. `tenant:{tenantId}:account:{accountId}:view:v3` must be constructed from server-derived tenant and authorized account identifiers; avoid PII in keys/logs. Use `SET NX` with expiry only for best-effort coalescing, not authority. Observe cache hits separately from authorization decisions.

### 5.5 SQL financial invariant fixture

This illustrative SQL fragment demonstrates atomic idempotency, maker/checker, tenant scope and outbox. It intentionally does not replace the Phase 04 canonical ledger or implement external settlement, full actor entitlement schema, ledger digests, multi-currency balancing or regional fencing infrastructure. Use synthetic identifiers. In production a trusted API actor mapping and current database entitlement check are mandatory; passing an actor parameter alone is not authentication. A separate SQL migration principal creates tables/procedures; runtime only executes approved procedures. For ledger tables and append-only SQL Ledger support verify exact SQL Server/MI version, configure external digest custody and verify tamper evidence; regular INSERT-only permissions alone are not immutable against administrators.

```sql
CREATE TABLE dbo.PaymentInstruction (
    TenantId uniqueidentifier NOT NULL,
    InstructionId uniqueidentifier NOT NULL,
    MakerId uniqueidentifier NOT NULL,
    Amount decimal(19,4) NOT NULL CHECK (Amount > 0),
    Currency char(3) NOT NULL,
    Status varchar(16) NOT NULL CHECK (Status IN ('Pending','Approved')),
    CONSTRAINT PK_Instruction PRIMARY KEY(TenantId,InstructionId)
);
CREATE TABLE dbo.ActorEntitlement (
    TenantId uniqueidentifier NOT NULL,
    ActorId uniqueidentifier NOT NULL,
    CanApprove bit NOT NULL,
    CONSTRAINT PK_ActorEntitlement PRIMARY KEY(TenantId,ActorId)
);
CREATE TABLE dbo.Approval (
    TenantId uniqueidentifier NOT NULL,
    InstructionId uniqueidentifier NOT NULL,
    CheckerId uniqueidentifier NOT NULL,
    RequestHash binary(32) NOT NULL,
    EventId uniqueidentifier NOT NULL UNIQUE,
    CONSTRAINT PK_Approval PRIMARY KEY(TenantId,InstructionId),
    CONSTRAINT FK_ApprovalInstruction FOREIGN KEY(TenantId,InstructionId)
      REFERENCES dbo.PaymentInstruction(TenantId,InstructionId)
);
CREATE TABLE dbo.Outbox (
    EventId uniqueidentifier NOT NULL PRIMARY KEY,
    TenantId uniqueidentifier NOT NULL,
    InstructionId uniqueidentifier NOT NULL,
    EventType varchar(40) NOT NULL,
    CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(),
    SentAt datetime2 NULL
);
GO
CREATE PROCEDURE dbo.ApproveInstruction
    @TenantId uniqueidentifier, @InstructionId uniqueidentifier,
    @CheckerId uniqueidentifier, @RequestHash binary(32)
AS
BEGIN
    SET NOCOUNT ON; SET XACT_ABORT ON;
    BEGIN TRY
      BEGIN TRAN;
      -- Trusted actor mapping is a prerequisite; lock current entitlement.
      IF NOT EXISTS (SELECT 1 FROM dbo.ActorEntitlement WITH (UPDLOCK,HOLDLOCK)
          WHERE TenantId=@TenantId AND ActorId=@CheckerId AND CanApprove=1)
        THROW 51000,'Not authorized',1;
      DECLARE @maker uniqueidentifier, @status varchar(16);
      SELECT @maker=MakerId,@status=Status FROM dbo.PaymentInstruction WITH (UPDLOCK,HOLDLOCK)
       WHERE TenantId=@TenantId AND InstructionId=@InstructionId;
      IF @maker IS NULL OR @maker=@CheckerId THROW 51001,'Invalid approval',1;
      IF EXISTS (SELECT 1 FROM dbo.Approval WHERE TenantId=@TenantId AND InstructionId=@InstructionId)
      BEGIN
        IF NOT EXISTS (SELECT 1 FROM dbo.Approval WHERE TenantId=@TenantId
            AND InstructionId=@InstructionId AND CheckerId=@CheckerId AND RequestHash=@RequestHash)
          THROW 51002,'Idempotency conflict',1;
        SELECT EventId FROM dbo.Approval WHERE TenantId=@TenantId AND InstructionId=@InstructionId;
        COMMIT; RETURN;
      END;
      IF @status<>'Pending' THROW 51003,'Invalid state',1;
      DECLARE @event uniqueidentifier=NEWID();
      INSERT dbo.Approval VALUES(@TenantId,@InstructionId,@CheckerId,@RequestHash,@event);
      UPDATE dbo.PaymentInstruction SET Status='Approved'
       WHERE TenantId=@TenantId AND InstructionId=@InstructionId;
      INSERT dbo.Outbox(EventId,TenantId,InstructionId,EventType)
       VALUES(@event,@TenantId,@InstructionId,'PaymentApproved');
      COMMIT;
      SELECT @event AS EventId;
    END TRY
    BEGIN CATCH
      IF XACT_STATE()<>0 ROLLBACK;
      THROW;
    END CATCH
END;
GO
CREATE ROLE payment_runtime;
GRANT EXECUTE ON dbo.ApproveInstruction TO payment_runtime;
-- No direct table DML grants; verify effective permissions and inherited roles.
```

This approves an instruction; it does not post money. Posting must invoke canonical balanced journal transaction with exact decimal amounts, currency-specific scale and rounding, overdraft rules, unique business key and enforced writer epoch. Hash must be server-computed from canonical operation and payload, not accepted as proof from client. Avoid emitting success before commit: the existing-result branch should capture event ID and return after COMMIT in production; this snippet is a teaching example and clients must treat incomplete responses as ambiguous. SQL read committed snapshot reduces reader/writer blocking but does not protect all write-skew invariants; use appropriately locked rows, constraints or serializable transactions. Deadlock victims can retry idempotently with bounded jitter. Index tenant and business keys; examine actual execution plan and locks before changing isolation. Test pooled actor context leakage if RLS uses SESSION_CONTEXT. Reconciliation principal reads approved views, no update or execution of posting procedures.

### 5.6 Relay, settlement and evidence examples

```csharp
// Relay fragment: event is read from committed SQL outbox.
var sender = busClient.CreateSender("settlement");
var message = new ServiceBusMessage(BinaryData.FromObjectAsJson(evt)) {
    MessageId = evt.EventId.ToString("D"),
    ContentType = "application/json"
};
await sender.SendMessageAsync(message, ct);
// Then persist send observation in SQL. A crash here can cause a duplicate send.
await outbox.MarkObservedSentAsync(evt.EventId, ct);
```

```csharp
// Non-session worker fragment. ApplyAsync commits inbox + local business effect atomically.
var processor = busClient.CreateProcessor("settlement", new ServiceBusProcessorOptions {
    AutoCompleteMessages = false,
    MaxConcurrentCalls = 8,
    PrefetchCount = 8,
    MaxAutoLockRenewalDuration = TimeSpan.FromMinutes(2)
});
processor.ProcessMessageAsync += async args => {
    var evt = ParseAndValidate(args.Message.Body); // typed schema, tenant and source checks
    await settlement.ApplyAsync(evt, args.CancellationToken);
    await args.CompleteMessageAsync(args.Message, args.CancellationToken);
};
processor.ProcessErrorAsync += args => {
    // Sanitized structured logging only; do not log message bodies or tokens.
    logger.LogWarning("Broker error {Source} {Type}", args.ErrorSource,
        args.Exception.GetType().Name);
    return Task.CompletedTask;
};
await processor.StartProcessingAsync(ct);
// On host shutdown stop accepting messages, await bounded in-flight work,
// dispose processor and client. Unfinished work is redelivered after lock loss.
```

Use `ServiceBusSessionProcessor` for session-enabled entities with appropriate SessionId and independent session concurrency; never mix session and non-session examples. Validate poison messages and dead-letter explicitly with redacted reason. `ApplyAsync` must reject payload hash mismatch for duplicate ID, persist outcome and return existing result; do not commit inbox before external side effect without a durable state machine and provider idempotency. Never complete before local durable outcome. Use long-lived clients and sender/processor instances, not per message. Record send/settlement observations and independent receipts so missing obligations remain discoverable even if broker replication loses them.

```csharp
// Evidence fragment: create-only upload, hash in separately signed manifest.
using Azure;
using Azure.Storage.Blobs.Models;
using System.Security.Cryptography;
byte[] bytes = SerializeRedactedEvidence(result);
string hash = Convert.ToHexString(SHA256.HashData(bytes));
var blob = blobService.GetBlobContainerClient("evidence").GetBlobClient($"runs/{runId}/{hash}.json");
await blob.UploadAsync(BinaryData.FromBytes(bytes), new BlobUploadOptions {
    Conditions = new BlobRequestConditions { IfNoneMatch = ETag.All },
    HttpHeaders = new BlobHttpHeaders { ContentType = "application/json" }
}, ct);
// Independently verify blob version, hash and approved WORM/retention state.
```

Conditional create avoids accidental overwrite; it is not retention enforcement. On HTTP 412 compare existing bytes/hash and expected metadata before recording receipt. Use separate evidence verifier identity and independently controlled signed manifest; writer must not be able to delete protected records or alter policy. Blob Data Contributor is often too broad for write-only custody: design narrow data actions and verify actual effective rights. Configure privacy minimization before writing immutable records.

### 5.7 Local test harness, cloud tests and CI/CD

Local SQL Server containers (supported architecture; check Apple Silicon emulation/compatibility), Redis containers and a fake or supported Service Bus emulator are test dependencies. Emulators do not establish Premium Private Link, real Entra authentication, broker geo-replication, managed backup or Azure service limits. Use xUnit and Testcontainers with pinned image digests and isolated network; use generated per-run SQL password from secret store in local fixture only. Never use a local fixture credential in Azure. Run canonical migrations, seed synthetic tenants, concurrent approval tests, duplicate processing, kill-before/after commit and independent reconciliation. A sample test contract:

```csharp
[Fact]
public async Task ConcurrentApprovalProducesOneObligation()
{
    var i = await fixture.SeedPendingAsync();
    var calls = Enumerable.Range(0, 20)
        .Select(_ => fixture.ApproveAsync(i, i.Checker, i.StableRequestHash));
    var results = await Task.WhenAll(calls);
    Assert.Single(results.Select(x => x.EventId).Distinct());
    Assert.Equal(1, await fixture.CountOutboxAsync(i));
    Assert.Equal(0, await fixture.CountUnbalancedJournalsAsync());
}
```

Fixture types are contracts from canonical repository, not supplied implementations. Add independent expected instructions and assert no unauthorized payment effect; a zero journal count alone does not prove successful posting. Cloud acceptance runs from private runner/workload using real scoped identities. Record resource IDs, exact service tiers, region, configuration digest, code/image digest, client version, timestamp, request ID, expected/actual outcome and cleanup receipt. Test allowed operation then denied operation on reachable service with a distinct principal; also test external network path denial. Use DNS lookup and TCP/TLS diagnostics without logging tokens. For MI inspect server endpoint policy and SQL driver result; for Redis use token-refresh-capable client and approved command; for Service Bus send/receive only authorized synthetic queue; for storage create protected evidence and test unauthorized overwrite/delete using disposable sample.

CI/CD workflow: protected GitHub environment with OIDC `id-token: write` and `contents: read`, approved federated identity, pinned action commit SHAs, independent what-if approval, deployment identity without grant rights, separate migration identity and verification runner. Azure DevOps alternative uses approved workload identity federated ARM connection and environment checks; never let both pipelines own same deployment concurrently. Store approved compiled IaC and parameter digest; Terraform saved plans are protected. Run expand-contract migrations: add backward-compatible columns/structures, deploy readers/writers, backfill bounded batches, verify, remove old schema only after rollback window. Application rollback never reverses committed financial data automatically. OTel instrumentation traces SQL, HTTP and messaging with redacted tags, no PII, raw SQL parameters, access tokens or message payloads. Use stable workload identifiers and correlate trace IDs with durable business IDs through protected mapping.

### 5.8 Integrated laboratory workbook

All experiments below are proposed, not executed. For each run, record an approved sandbox ID, exact versions/configuration, artifact hash, independent expected result, timestamp, actual result, cleanup owner and cost. Stop on scope mismatch, unexpected public access or real data. Use separate short-lived disposable fixtures for destructive tests; preserve evidence outside the fixture.

| Lab | Procedure | Acceptance evidence and cleanup |
|---|---|---|
| L01 | Inventory canonical SQL Server version, schema, jobs and server dependencies; compare MI feature documentation. | Feature-by-feature disposition and unresolved blockers; retain inventory only. |
| L02 | Restore synthetic baseline into candidate MI; run schema and compatibility suite. | Row counts, hashes, per-currency totals and semantic parity; retire restored copy. |
| L03 | Compare SQL DB and PostgreSQL with a read-only synthetic workload. | Document incompatible SQL/features, not a migration endorsement; remove copies. |
| L04 | Validate Bicep modules and what-if against approved resource group. | Exact artifact digest and reviewed plan; no accidental create. |
| L05 | Provision private MI through approved pinned module. | Delegation, FQDN, subnet, NSG/route and identity evidence; retire only lab instance. |
| L06 | Resolve each service from workload and disallowed network. | Private addresses and external-path denial; remove test clients. |
| L07 | Authenticate to SQL with scoped runtime identity, invoke procedure. | Correct allowed effect and target principal audit; revoke fixture grant. |
| L08 | Attempt direct DML/DDL with runtime identity on reachable SQL. | Explicit denial and unchanged rows; revoke fixture grant. |
| L09 | Test cross-tenant and maker=self-checker calls. | Denial, no outbox or journal effect; reset synthetic seed. |
| L10 | Race concurrent identical and conflicting approval hashes. | One stable event, conflict denial; preserve result manifest. |
| L11 | Inject lost commit response; query outcome with same business key. | No duplicate effect and verified response; reset fixture. |
| L12 | Compare READ COMMITTED/RCSI and locked invariant transactions. | Captured schedules, waits and invariant outcomes; reset isolation in lab. |
| L13 | Measure connection pool acquisition under bounded load and rollout overlap. | Pool wait, active sessions, max concurrency; stop load. |
| L14 | Capture Query Store and actual execution plans before/after index change. | Controlled workload and logical reads/latency delta; revert lab index. |
| L15 | Measure log generation/flush and data I/O under synthetic writes. | Bytes/s, IOPS and waits; stop load at approved limit. |
| L16 | Rotate disposable encryption key with old backup retained. | Restore/decrypt with approved custody; do not purge required key. |
| L17 | Configure SQL auditing and test redaction/receipt pipeline. | Authorized and denied events with receipt; retain approved evidence. |
| L18 | Provision private Redis with Entra cache user and TLS. | Actual target authentication and denied unrelated principal. |
| L19 | Keep multiplexer alive across token refresh; observe reconnects. | Continued authorized operation without token disclosure; stop client. |
| L20 | Generate skewed key access and measure shard saturation. | Per-shard CPU/latency and hot-key evidence; delete lab keys. |
| L21 | Force cache miss, concurrent fill and invalidation race. | Bounded staleness and no stale financial authorization. |
| L22 | Simulate cache outage using test adapter, then actual isolated service path. | Bounded SQL fallback and intentional shedding; restore path. |
| L23 | Exercise TTL jitter, coalescing and memory eviction. | Eviction/hit rate and DB concurrency under cap; clear fixture. |
| L24 | Demonstrate expired Redis lock with late worker; authoritative fence rejects it. | No stale write; remove disposable lock. |
| L25 | Deploy Premium namespace and private endpoint using module. | No public access, DNS and scoped send/receive; remove namespace. |
| L26 | Send with sender-only principal, try receive with same principal. | Send allowed, receive denied on reachable target. |
| L27 | Use receiver-only principal and attempt send. | Receive allowed, send denied; settle synthetic message. |
| L28 | Crash relay after send before marking SQL. | Redelivery/retry, one inbox effect; reconcile queue. |
| L29 | Crash consumer after SQL commit before Complete. | Redelivery with unchanged effect; complete duplicate. |
| L30 | Test duplicate detection inside and beyond configured window. | Broker behavior and durable inbox protection; clear queue. |
| L31 | Run session-enabled fixture with multiple ordering domains. | Session ordering and replay limitations recorded; retire entity. |
| L32 | Exercise TTL, defer, scheduled message and DLQ workflow. | Explicit obligation disposition and review receipts. |
| L33 | Inject slow worker and lock renewal failure. | No duplicate effects, bounded concurrency and retry; stop injection. |
| L34 | Benchmark prefetch/concurrency with same synthetic arrival rate. | Throughput, oldest age, lock loss and SQL headroom; stop generator. |
| L35 | Restore broker obligations from durable outbox/independent receipt inventory. | Missing/duplicate IDs accounted for; no blind replay. |
| L36 | Deploy private storage, versioning and soft delete. | Authorized upload, version restore and access denial; retire fixture. |
| L37 | Test short-lived unlocked retention policy in disposable container. | Denied overwrite/delete under configured policy; cleanup after permitted expiry. |
| L38 | Verify evidence hash, signature and independent receipt. | Tampered copy rejected; preserve original evidence. |
| L39 | Exercise lifecycle tier transitions on synthetic evidence. | Cost/rehydration estimate and retention compatibility; remove fixture. |
| L40 | Run independently owned Terraform storage alternative. | Plan/state ownership, private access and reviewed destroy evidence. |
| L41 | Execute SQL point-in-time restore to isolated endpoint. | Actual restore duration, recovered watermark, keys and integrity. |
| L42 | Reconcile recovered SQL against independent expected instructions. | Missing/duplicate/unbalanced effects classified and resolved before release. |
| L43 | Rehearse planned regional promotion and old writer denial. | Actual fencing evidence and recovery time; no real payment rails. |
| L44 | Test privacy deletion journal and legal hold after restore. | Required deletions replayed and holds preserved. |
| L45 | Compare telemetry with database/broker observations during throttling. | Correlated trace IDs and redacted metrics; stop load. |
| L46 | Measure actual lab costs and transaction denominator. | Billing reconciliation, no double counting shared costs. |
| L47 | Run k6 baseline, burst, cache loss and recovery with independent verifier. | Raw samples, p95/p99 and reconciled TPS; stop generator. |
| L48 | Exercise supplier exit/export and restore in approved alternative. | Export integrity, portability blockers and time estimate. |
| L49 | Execute reviewed sandbox retirement and residual resource inventory. | No orphaned billable resources; retained evidence documented. |
| L50 | Integrated private data platform acceptance. | Same artifact/environment evidence for all mandatory gates; independent approval pending. |

## 06 — Enterprise banking scenarios

### 6.1 Payment approval and ambiguous commit

A client times out after SQL commits approval. It retries with the same stable business key and canonical request hash. The API verifies current actor entitlement and queries the original outcome, not Redis. The approval procedure must return the same event identity or reject conflicting payload. A unique constraint prevents duplicate approval even under competing replicas. The relay later publishes that event; consumers deduplicate by event ID and business key. Independent reconciliation compares expected approved instructions to posted journals and settlement receipts. Alert if any approved obligation has no outcome by its deadline. Acceptance: same-currency debit/credit equality, no self-approval, no cross-tenant access, one durable effect for each approved business instruction, no orphaned outbox. Include crash points before commit, after commit before response, after send before SQL mark and after consumer commit before settlement.

### 6.2 Cache failure during peak payment traffic

Redis latency spikes and a circuit opens. Payment commands continue only if SQL authorization and transaction capacity are healthy; display reads may be shed or return explicitly stale permitted views. Cache miss fallback has independent concurrency quota; do not allow each replica to amplify database requests. Use short cache timeout and jittered recovery, rebuild hot keys gradually and avoid all-at-once expiry. Validate the absence of incorrect cached authorizations, p99, SQL pool wait, rejected display load and recovery time. Never interpret cache hit as proof of sufficient funds.

### 6.3 Broker outage and replay

SQL records obligations even when Service Bus is unavailable, within approved backlog/admission limits. Relay pauses or retries with bounded backoff. The business service distinguishes accepted instruction from externally settled payment. On recovery, calculate drain capacity from actual downstream throughput; preserve original message identity and compare independent receipts before replay. For sessions, maintain ordering domain and version checks; do not let a poison event silently skip required predecessor. Escalate expired/DLQ obligations to named operations owner. Replay is an auditable business decision, not a generic DLQ purge.

### 6.4 Disaster recovery and migration cutover

Pre-copy synthetic source, establish delta replication or approved offline window, compare schema and data, freeze/stop writes, confirm source fenced, capture committed watermark, apply final changes, verify target data and identity, then switch private routing. If cutover fails before target writes, revert after proving source authority; if target has written, rollback requires reconciled migration of those effects or roll-forward. Do not run two independent writers. Restore key versions, login/job configuration, policy, outbox and inbox, protected evidence references and privacy deletion journal. Verify regional data residency and supplier dependency. Recovery success is measured only after independent financial reconciliation and controlled traffic resumption.

### 6.5 Evidence retention and regulated data

Classify data (public, internal, confidential, restricted financial/personal); maintain asset inventory, purpose, legal basis, approved geography, retention and deletion/hold owner. Record primary, replicas, backups, caches, broker DLQ, support exports and log sinks. Data residency is storage/processing location; sovereignty also includes jurisdiction and access/legal control. MAS third-party risk management and operational resilience guidance require institution-specific applicability assessment (R13–R14); outsourcing does not transfer accountability. Review applicable MAS technology risk management instruments, bank outsourcing notices/guidelines and PDPA obligations with compliance/legal. No claim of compliance follows from Azure certifications. Obtain supplier due diligence, contracts, access/audit rights, subcontractor oversight, exit strategy and recovery exercises. Preserve protected evidence without storing tokens or unnecessary personal data; reconcile privacy deletion after restore across all sinks subject to legal holds.

## 07 — Performance, security and operations

### 7.1 SQL sizing workbook (P)

All numbers are illustrative, not service limits or benchmarks. Assume peak 1,200 API requests/s, 20% financial writes (240 TPS), 4 ms CPU per request, and 65% target CPU utilization. Application CPU demand = 1,200 × 0.004 = 4.8 cores, minimum effective compute 4.8/0.65 = 7.39 cores before failure/rollout. Database CPU must be measured separately; if 2.5 ms SQL CPU/write and 960 reads/s × 1.5 ms, demand = 0.6 + 1.44 = 2.04 cores, at 65% target 3.14 equivalent cores. Select candidate SKU only after actual query, log, memory and I/O evidence.

| Resource | Assumption | Calculation |
|---|---|---|
| Log generation | 240 writes/s × 32 KiB | 7.5 MiB/s |
| Log with 30% overhead | 7.5 × 1.30 | 9.75 MiB/s |
| Data IOPS | 960 reads/s × 6 physical pages + 240 writes/s × 4 | 6,720 IOPS (simplified) |
| Data throughput | 6,720 × 8 KiB | 52.5 MiB/s |
| Average in-flight SQL | 1,200 operations/s × 0.025 s | 30 operations (Little's Law) |
| Data growth | 3 million transactions/month × 12 KiB | 34.33 GiB/month before indexes/overhead |
| 12-month data with 50% overhead | 34.33 × 12 × 1.5 | 617.98 GiB approximately |
| Storage at 75% target utilization | 618 / 0.75 | 824 GiB plus log, system, tempdb and recovery needs as applicable |

Physical page operations are not necessarily storage requests; read-ahead, write coalescing, buffer hits and I/O sizes change actual metrics. Use engine DMVs and service telemetry to measure log rate, log flush latency, IOPS, throughput and available storage; compare current SKU-specific limits (R02). Provision for growth and restore, not just steady state. Query Store, plan regression detection, index/statistics management and controlled maintenance windows remain customer tasks. Use `sys.dm_db_log_stats`, `sys.dm_io_virtual_file_stats`, `sys.dm_exec_requests`, Query Store and appropriate resource statistics after verifying permissions and platform support. Snapshot counters at two times and calculate deltas; never compare cumulative totals without elapsed time/reset context.

### 7.2 Connection envelope and Guide 09 design gap

Guide 09's illustrative connection envelope allocates 300 connections with no unallocated headroom. Its HPA maximum of 18 is insufficient for the stated strict zone-loss requirement of 24. Reassess jointly; do not simply increase replicas. Example revised proposal: API 24 steady + 6 surge + 3 terminating = 33 processes × 4 pooled connections = 132; settlement 12 + 4 overlap = 16 × 5 = 80; relay 4 × 5 = 20; operations/reconciliation/migration 40; total 272, leaving 28 (9.33%). If 20% free headroom is required, target maximum allocated 240; need another 32 connections of reduction or evidence-based expansion to at least 340 total. Each pool is per process and connection string; multiple identities/strings multiply budgets. Pool cap does not establish engine session capacity or throughput. If transaction latency rises to 100 ms at 1,200 operations/s, Little's Law gives 120 concurrent operations; admission control must prevent uncontrolled queueing. Enforce a global allocation contract and per-process bounded concurrency; measure actual pool wait p99 and timeout rate. Do not use an arbitrary max pool size in code as final capacity design.

### 7.3 Redis memory and cache economics

Assume 500,000 entries × (600 bytes payload + 180 bytes key/object overhead) = 390 MB decimal. Allocator factor 1.25 gives 487.5 MB. Add 100 MB for buffers and operational overhead = 587.5 MB. At 70% target, primary usable capacity requirement = 839.29 MB (~0.782 GiB). Replica capacity and service reserve are separate; verify tier/shard memory metrics and skew. If one shard owns 40% of data in a four-shard design, size for 40%, not mean 25%. Measure MEMORY USAGE on representative keys where supported and compare memory metrics, evictions, fragmentation and latency.

At 960 eligible reads/s and 90% hit ratio, SQL misses = 96/s; outage increases to 960/s (10×). If SQL safe read fallback is 250/s, reject/degrade 710/s unless approved stale views satisfy policy. With 240 writes/s preserved, total fallback operations = 490/s. Cache hit ratio needed for at most 250 misses/s = 1 − 250/960 = 73.96%. An 85% hit rate means 144 SQL reads/s. These rates exclude retries and coalescing. Do not cache commands or entitlement decisions to meet load targets.

Cache economics: if additional SQL capacity avoided is S$900/month and cache costs S$480 plus S$100 operations, hypothetical net saving S$320/month. Validate causality: avoid claiming saved SQL cost if tier cannot actually be reduced or cache outage still requires same provisioned capacity. Compare measured p99, availability and degradation constraints, not just mean cost.

### 7.4 Broker sizing and recovery

Assume 240 events/s, payload 2 KiB, two subscriptions. Ingress payload = 480 KiB/s, egress = 960 KiB/s, total 1.40625 MiB/s before protocol, replication and retry overhead. Premium messaging units are dedicated resources, not a fixed events/s guarantee; sessions, filters, transactions and message size affect throughput. Benchmark actual SKU and workload. At 8 concurrent handlers, 40 ms mean service time, ideal worker rate 200/s; measured safe rate may be 120/s. Four workers at 120/s give 480/s, but SQL/settlement cap 350/s yields effective 350/s. With arrivals 240/s, 66,000 messages drain in 600 s. If cap falls to 200/s, backlog grows 40/s, not drains. With 60 s lock, 8 prefetch + 8 active at 120/s are small compared to lock duration in steady state, but tail latency, retries and shutdown dominate; measure lock losses and never extrapolate from average alone. Keep max scale coordinated with SQL envelope and external rail quota.

### 7.5 Storage, backup and evidence capacity

Assume 3 million reconciled transactions/month × 2 redacted receipts × 1.5 KiB = 9,216,000,000 bytes ≈ 8.58 GiB/month. Add 20% manifest/version overhead -> 10.30 GiB/month. Over 12 months ≈ 123.60 GiB logical storage, before replication billing, logs, legal holds and backup copies. 6 million small writes/month may cost more than capacity; batch compatible evidence only when retention, integrity and retrieval contracts permit. Archive rehydration time and retrieval cost must meet audit access SLA. Backup estimate: 600 GiB base plus 15 GiB daily changed data × 30 days = 1,050 GiB simplified logical estimate, not actual managed backup billing (compression/deduplication/backup type differ). Restore 600 GiB at observed hypothetical 100 MiB/s = 6,144 s = 102.4 min transfer lower bound, plus provisioning, log replay, integrity, keys and reconciliation.

### 7.6 Availability and recovery objectives

Illustrative independent serial dependencies with availability 99.95% API, 99.99% SQL and 99.95% mandatory gateway: product = 99.890035%, about 47.51 min downtime per 30-day month. Redis and broker are not necessarily synchronous availability dependencies if approved degraded behavior exists; settlement has its own SLO. Correlated faults invalidate independence. Contractual SLA definitions and exclusions differ. RTO target example 120 min; actual recovery stages assumed detection 5, decision/fencing 10, restore 102.4, log replay 10, validation/reconciliation 25, traffic 5 = 157.4 min. This fails target by 37.4 min; improve topology or measured recovery, do not redefine RTO. RPO example last verified recovered commit 10:00:42, failure 10:02:00 -> 78 s; target 60 s fails. Identify missing acknowledged instructions and reconcile before service restoration. A replicated secondary timestamp alone is not business RPO.

### 7.7 FinOps and total cost of ownership

All values are invented SGD planning inputs, not current Azure pricing. Obtain actual region, SKU, license, reservation, storage, egress and contract quotes. Azure Hybrid Benefit requires eligible licenses and terms; reservation/commitment discounts may not reserve physical capacity. Compare provisioned vs serverless on utilization, auto-pause suitability, warm latency, minimum charges and HA. Do not assume MI has SQL Database serverless/elastic pool semantics.

| Monthly cost item | SGD |
|---|---:|
| SQL compute and licensing | 2,400 |
| SQL data storage and backups | 650 |
| Azure Managed Redis | 480 |
| Service Bus Premium | 720 |
| Evidence storage/operations | 180 |
| Private connectivity and transfer allocation | 260 |
| Data telemetry | 300 |
| Operations and independent assurance labor | 2,000 |
| **Total** | **6,990** |

At 3 million reconciled transactions/month, data platform cost = S$0.00233 per transaction. Three-year steady TCO = 36 × 6,990 + 18,000 migration/exit rehearsal = S$269,640, excluding DR, taxes, shared app compute and growth. A separate DR scenario must include standby compute, replicas, backup transfer and drills. Avoid double counting shared networking/telemetry allocations from Guides 04/09. Use cost allocation tags and actual metered consumption; per-transaction denominator is unique independently reconciled financial effects, not HTTP calls or broker messages. Forecast low/base/high demand, data retention, cache hit, queue backlog and license sensitivity. Rightsize only after measuring degraded-mode capacity and migration risk.

### 7.8 Operational telemetry and runbooks

| Signal | Diagnosis path | Safe response |
|---|---|---|
| SQL p99 and pool wait | Correlate API traces, active sessions, waits, Query Store, log and I/O | Bound admission, identify blocker or plan regression; do not restart blindly |
| Log rate throttling | Log bytes/s, flush latency, tier limits | Reduce batch size/concurrency, tune transaction, evaluate tier |
| Redis timeouts/evictions | Shard metrics, memory, connections, token refresh | Circuit breaker, bounded SQL fallback, gradual warm-up |
| Broker oldest age rising | Arrivals/completions, active/DLQ, lock loss, sessions, throttling | Bound sender and worker concurrency, triage poison obligations |
| Blob write failure | DNS/TLS, role denial, throttling, retention conditions | Durable evidence retry with create-only hash; independent missing receipt alert |
| Private endpoint outage | Resolve FQDN inside workload, route, TCP/TLS, target principal | Restore approved path; never enable public access as automatic workaround |
| Identity failure | Entra and target logs, token audience, role, renewal, clock | Stop affected operations, revoke compromised access and verify actual denial |
| Regional incident | Durable writer fencing, recovered watermark, missing obligations | Freeze writes, restore/reconcile, controlled promotion |

Use Azure Monitor, Log Analytics, Application Insights, OpenTelemetry and Defender for Cloud with diagnostic settings and protected log destinations. Use service-specific metrics and query store rather than assuming a common metrics schema. SLI examples: reconciled payments / accepted instructions within deadline, p99 API latency, oldest unresolved obligation, independent evidence receipt completeness, restore RTO/RPO. Alert on symptoms and sustained burn, not every retry. Retain enough traces for errors and tail latency without exposing payload. Incident commander coordinates database owner, application owner, security and independent reconciler. Test fault injection only in authorized isolated environment: adapter faults, throttled test clients, private route interruption, consumer kill and isolated restore. Stop on unintended scope or cost.

## 08 — Best practices and anti-patterns

| Anti-pattern | Why dangerous | Replacement |
|---|---|---|
| Treat SQL MI as identical SQL Server | Instance features and recovery differ | Compatibility inventory, executable suite, VM fallback |
| Cache current authorization/balance | Stale data permits invalid transactions | Current SQL guard; derived display only |
| Redis lock as global write authority | Expiry and partition allow stale worker | Enforced durable fence at authority |
| Dual-write SQL and broker | Crash leaves inconsistent state | Atomic outbox and inbox, reconciliation |
| Broker completion before SQL commit | Lost work on crash | Complete after committed outcome |
| Permanent dedup via broker window | Window expires | Durable unique inbox/business key |
| Global session ID | Serialization/hot partition | Actual ordering domain and sequence checks |
| Unbounded retry or prefetch | Retry storm, lock expiry, SQL saturation | Deadline, jitter, bounded concurrency |
| Connection pool per request/token | Connection churn and pool fragmentation | Stable client and credential instances |
| Treat geo replica as backup | Corruption/deletion replicate | Independent restore and backup verification |
| Restore directly into live broker | Duplicate or stale financial effects | Isolated restore and fenced promotion |
| Public endpoint for troubleshooting | Governance bypass | Approved private diagnostic runner |
| Broad Contributor or storage account key | Excess privilege and data leakage | Separate scoped target data roles |
| WORM without retention classification | Irreversible privacy/cleanup conflict | Legal review and disposable unlocked lab |
| Immutable logs as proof of completeness | Missing or false events remain missing/false | Independent signed manifest and receipts |
| Scale workers without SQL budget | Saturation and retries | Joint resource envelope |
| Rollback schema destructively | Existing commits/data incompatible | Expand-contract and forward recovery |
| Report hypothetical savings as actual | Unvalidated business decision | Billing and measured reconciled denominator |

## 09 — Testing and validation

### 9.1 Benchmark and evidence protocol

Use the same canonical artifact, workload mix, dataset, tenant skew, authorization, private network and durability contract for each platform. Pin region/SKU, runtime and dependency versions, record warm/cold cache and database state. Repeat at least three runs after warmup with randomized candidate order where feasible. Open-loop constant arrival rate exposes saturation; record offered load, achieved load, dropped iterations, errors, p50/p95/p99, SQL waits and CPU, log throughput, Redis hits/evictions, queue oldest age, lock losses, reconciled throughput and cost. Separate compute-only fixture from full transactional workload. Never use GET-only benchmark to claim payment throughput. Use approved k6 generator with synthetic credentials supplied via secure runtime, not source. Example contract:

```javascript
import http from 'k6/http';
import { check } from 'k6';
import exec from 'k6/execution';
export const options = {
  scenarios: { peak: { executor: 'constant-arrival-rate', rate: 50,
    timeUnit: '1s', duration: '2m', preAllocatedVUs: 30, maxVUs: 80 } },
  thresholds: { http_req_failed: ['rate<0.01'], http_req_duration: ['p(95)<250'] }
};
export default function () {
  // Read-only synthetic fixture only; full payment suite uses canonical seeded IDs.
  const r = http.get(`${__ENV.LAB_BASE_URL}/health/ready`, {
    headers: { 'X-Lab-Run': __ENV.RUN_ID, 'X-Lab-Iteration': String(exec.scenario.iterationInTest) }
  });
  check(r, { 'ready': x => x.status === 200 });
}
```

This is a readiness-path smoke load only, not a financial benchmark. The full payment harness must create unique seeded instructions, use separate maker/checker identities, inject duplicate keys, verify terminal state and reconcile independently. Collect raw results and compare the same release under baseline, peak, burst, soak, cache loss, broker interruption and restore. Abort on mandatory invariant failure regardless of p99. Evidence manifest fields: run ID, UTC timestamps, environment/subscription, resource IDs, exact artifact/image digest, schema version, fixture seed, expected and actual outcomes, log URI/hash, independent verifier and expiry. Store immutable evidence only under approved retention. No fabricated green results.

### 9.2 Verification matrix (all pending)

| ID | Control | Required result | Evidence |
|---|---|---|---|
| T-001 | SQL compatibility | Full baseline procedure/feature suite matches | Compatibility report and raw results |
| T-002 | Schema migration | Old and new clients coexist during expand-contract | Migration and rollback logs |
| T-003 | Private SQL | Approved workload resolves and connects privately | DNS/TLS/SQL audit |
| T-004 | Public SQL denial | Unapproved network cannot connect | Negative probe |
| T-005 | SQL identity | Runtime procedure execution allowed | Target audit |
| T-006 | Direct DML denial | Runtime cannot mutate tables directly | Denied query and unchanged checksum |
| T-007 | DDL denial | Runtime cannot alter schema | Denied query |
| T-008 | Tenant isolation | Other tenant instruction denied | Audit and zero effects |
| T-009 | Maker-checker | Self approval denied | Zero approval/outbox |
| T-010 | Entitlement revocation | Current transaction checks deny revoked actor | Concurrent schedule evidence |
| T-011 | Idempotency | Same request returns same durable ID | Unique row count |
| T-012 | Hash conflict | Same business key different payload denied | Conflict and unchanged rows |
| T-013 | Ambiguous commit | Outcome lookup resolves lost response | One effect |
| T-014 | Balanced journal | Debit equals credit per currency | Independent SQL totals |
| T-015 | Concurrency | No write skew or unauthorized overdraft | Schedule and invariant results |
| T-016 | Deadlock retry | Bounded retry preserves key | Retry count and effects |
| T-017 | SQL pool | Rollout and zone-loss stay inside budget | Sessions/pool wait |
| T-018 | Log throughput | Peak within measured capacity | Bytes/s and waits |
| T-019 | Query Store | Regression detected and explained | Plans and runtime deltas |
| T-020 | TDE/CMK | Restore can decrypt required key versions | Restore result |
| T-021 | Always Encrypted | Supported client sees authorized plaintext only | Positive and negative query |
| T-022 | Audit | Expected allowed and denied actions captured | Independent receipt |
| T-023 | Redis private | TLS private FQDN and target identity | Connection evidence |
| T-024 | Redis renewal | Token refresh works on long-lived client | Sanitized metrics |
| T-025 | Redis denied user | Unrelated principal denied | Target auth result |
| T-026 | Redis stale view | No financial authorization from cache | Invariant tests |
| T-027 | Invalidation race | Version guard or approved stale bound | Concurrent test |
| T-028 | Cache outage | Fallback cap and shedding enforced | SQL peak and latency |
| T-029 | Eviction | Derived keys recover without durable loss | Metrics and reconciliation |
| T-030 | Hot keys | Shard skew measured | Per-shard metrics |
| T-031 | Redis fence | Expired lock cannot authorize stale write | SQL denial |
| T-032 | Bus private | Premium private route and TLS | Network evidence |
| T-033 | Sender role | Send allowed, receive denied | Target outcomes |
| T-034 | Receiver role | Receive allowed, send denied | Target outcomes |
| T-035 | Relay crash | Retry safe after send-before-mark | Outbox and inbox count |
| T-036 | Consumer crash | Redelivery safe after commit-before-complete | One effect |
| T-037 | Duplicate window | Durable inbox works beyond broker window | Repeated delivery results |
| T-038 | Sessions | Ordering domain and replay checked | Sequence records |
| T-039 | DLQ | Poison handled with reason and review | Disposition receipt |
| T-040 | TTL/defer | Expired/deferred obligations accounted for | Reconciliation |
| T-041 | Lock loss | No duplicate effect after expiry | Delivery and SQL result |
| T-042 | Backpressure | Bounded prefetch/concurrency | Metrics |
| T-043 | Geo replication | Missing/duplicate state reconciled | Recovery inventory |
| T-044 | Storage private | Approved blob route and identity | DNS/TLS and audit |
| T-045 | Storage public denial | Public endpoint denied | Negative probe |
| T-046 | Create-only evidence | Same blob cannot overwrite via conditional request | 412 and hash |
| T-047 | WORM | Configured retention prevents deletion | Policy and denial |
| T-048 | Receipt integrity | Tampered evidence rejected | Independent digest check |
| T-049 | Soft delete/version | Recover disposable record | Restored hash |
| T-050 | Privacy replay | Deletion journal and holds respected | Sink receipts |
| T-051 | Backup restore | Isolated restore meets data integrity | Actual timings and totals |
| T-052 | Writer fencing | Former primary cannot commit | Independent denial proof |
| T-053 | RPO | Recovered watermark within approved target | Missing effects report |
| T-054 | RTO | Reconciled service within approved target | Stage timestamps |
| T-055 | Cross-env identity | Wrong environment denied at all targets | Access matrix |
| T-056 | IaC ownership | Bicep and Terraform scopes disjoint | Inventory and state review |
| T-057 | Pipeline approval | Exact artifact deployed by scoped identity | Approval and Activity Log |
| T-058 | Telemetry redaction | No tokens/PII in logs | Redaction tests |
| T-059 | Benchmark parity | Same workload and security contract | Manifest and raw samples |
| T-060 | Cost | Actual billing and denominator reconcile | FinOps evidence |
| T-061 | Exit | Export/restore tested with integrity | Portability report |
| T-062 | Retirement | No orphaned resources or lost evidence | Inventory and receipts |
| T-063 | Regulatory review | Applicable instruments independently mapped | Risk/compliance signoff |
| T-064 | Integrated acceptance | All mandatory gates passed on same scope | Independent business/security approval |

## 10 — Production readiness checklist

All gates start open. Assign accountable owner, actual evidence URI, artifact/environment scope, expiry and independent approver. Hard financial/security/legal failures block release; no weighted score can compensate.

- [ ] G-001 SQL compatibility: Full baseline procedure/feature suite matches; independent evidence: Compatibility report and raw results.
- [ ] G-002 Schema migration: Old and new clients coexist during expand-contract; independent evidence: Migration and rollback logs.
- [ ] G-003 Private SQL: Approved workload resolves and connects privately; independent evidence: DNS/TLS/SQL audit.
- [ ] G-004 Public SQL denial: Unapproved network cannot connect; independent evidence: Negative probe.
- [ ] G-005 SQL identity: Runtime procedure execution allowed; independent evidence: Target audit.
- [ ] G-006 Direct DML denial: Runtime cannot mutate tables directly; independent evidence: Denied query and unchanged checksum.
- [ ] G-007 DDL denial: Runtime cannot alter schema; independent evidence: Denied query.
- [ ] G-008 Tenant isolation: Other tenant instruction denied; independent evidence: Audit and zero effects.
- [ ] G-009 Maker-checker: Self approval denied; independent evidence: Zero approval/outbox.
- [ ] G-010 Entitlement revocation: Current transaction checks deny revoked actor; independent evidence: Concurrent schedule evidence.
- [ ] G-011 Idempotency: Same request returns same durable ID; independent evidence: Unique row count.
- [ ] G-012 Hash conflict: Same business key different payload denied; independent evidence: Conflict and unchanged rows.
- [ ] G-013 Ambiguous commit: Outcome lookup resolves lost response; independent evidence: One effect.
- [ ] G-014 Balanced journal: Debit equals credit per currency; independent evidence: Independent SQL totals.
- [ ] G-015 Concurrency: No write skew or unauthorized overdraft; independent evidence: Schedule and invariant results.
- [ ] G-016 Deadlock retry: Bounded retry preserves key; independent evidence: Retry count and effects.
- [ ] G-017 SQL pool: Rollout and zone-loss stay inside budget; independent evidence: Sessions/pool wait.
- [ ] G-018 Log throughput: Peak within measured capacity; independent evidence: Bytes/s and waits.
- [ ] G-019 Query Store: Regression detected and explained; independent evidence: Plans and runtime deltas.
- [ ] G-020 TDE/CMK: Restore can decrypt required key versions; independent evidence: Restore result.
- [ ] G-021 Always Encrypted: Supported client sees authorized plaintext only; independent evidence: Positive and negative query.
- [ ] G-022 Audit: Expected allowed and denied actions captured; independent evidence: Independent receipt.
- [ ] G-023 Redis private: TLS private FQDN and target identity; independent evidence: Connection evidence.
- [ ] G-024 Redis renewal: Token refresh works on long-lived client; independent evidence: Sanitized metrics.
- [ ] G-025 Redis denied user: Unrelated principal denied; independent evidence: Target auth result.
- [ ] G-026 Redis stale view: No financial authorization from cache; independent evidence: Invariant tests.
- [ ] G-027 Invalidation race: Version guard or approved stale bound; independent evidence: Concurrent test.
- [ ] G-028 Cache outage: Fallback cap and shedding enforced; independent evidence: SQL peak and latency.
- [ ] G-029 Eviction: Derived keys recover without durable loss; independent evidence: Metrics and reconciliation.
- [ ] G-030 Hot keys: Shard skew measured; independent evidence: Per-shard metrics.
- [ ] G-031 Redis fence: Expired lock cannot authorize stale write; independent evidence: SQL denial.
- [ ] G-032 Bus private: Premium private route and TLS; independent evidence: Network evidence.
- [ ] G-033 Sender role: Send allowed, receive denied; independent evidence: Target outcomes.
- [ ] G-034 Receiver role: Receive allowed, send denied; independent evidence: Target outcomes.
- [ ] G-035 Relay crash: Retry safe after send-before-mark; independent evidence: Outbox and inbox count.
- [ ] G-036 Consumer crash: Redelivery safe after commit-before-complete; independent evidence: One effect.
- [ ] G-037 Duplicate window: Durable inbox works beyond broker window; independent evidence: Repeated delivery results.
- [ ] G-038 Sessions: Ordering domain and replay checked; independent evidence: Sequence records.
- [ ] G-039 DLQ: Poison handled with reason and review; independent evidence: Disposition receipt.
- [ ] G-040 TTL/defer: Expired/deferred obligations accounted for; independent evidence: Reconciliation.
- [ ] G-041 Lock loss: No duplicate effect after expiry; independent evidence: Delivery and SQL result.
- [ ] G-042 Backpressure: Bounded prefetch/concurrency; independent evidence: Metrics.
- [ ] G-043 Geo replication: Missing/duplicate state reconciled; independent evidence: Recovery inventory.
- [ ] G-044 Storage private: Approved blob route and identity; independent evidence: DNS/TLS and audit.
- [ ] G-045 Storage public denial: Public endpoint denied; independent evidence: Negative probe.
- [ ] G-046 Create-only evidence: Same blob cannot overwrite via conditional request; independent evidence: 412 and hash.
- [ ] G-047 WORM: Configured retention prevents deletion; independent evidence: Policy and denial.
- [ ] G-048 Receipt integrity: Tampered evidence rejected; independent evidence: Independent digest check.
- [ ] G-049 Soft delete/version: Recover disposable record; independent evidence: Restored hash.
- [ ] G-050 Privacy replay: Deletion journal and holds respected; independent evidence: Sink receipts.
- [ ] G-051 Backup restore: Isolated restore meets data integrity; independent evidence: Actual timings and totals.
- [ ] G-052 Writer fencing: Former primary cannot commit; independent evidence: Independent denial proof.
- [ ] G-053 RPO: Recovered watermark within approved target; independent evidence: Missing effects report.
- [ ] G-054 RTO: Reconciled service within approved target; independent evidence: Stage timestamps.
- [ ] G-055 Cross-env identity: Wrong environment denied at all targets; independent evidence: Access matrix.
- [ ] G-056 IaC ownership: Bicep and Terraform scopes disjoint; independent evidence: Inventory and state review.
- [ ] G-057 Pipeline approval: Exact artifact deployed by scoped identity; independent evidence: Approval and Activity Log.
- [ ] G-058 Telemetry redaction: No tokens/PII in logs; independent evidence: Redaction tests.
- [ ] G-059 Benchmark parity: Same workload and security contract; independent evidence: Manifest and raw samples.
- [ ] G-060 Cost: Actual billing and denominator reconcile; independent evidence: FinOps evidence.
- [ ] G-061 Exit: Export/restore tested with integrity; independent evidence: Portability report.
- [ ] G-062 Retirement: No orphaned resources or lost evidence; independent evidence: Inventory and receipts.
- [ ] G-063 Regulatory review: Applicable instruments independently mapped; independent evidence: Risk/compliance signoff.
- [ ] G-064 Integrated acceptance: All mandatory gates passed on same scope; independent evidence: Independent business/security approval.

## 11 — Architecture Decision Record — ADR-CLOUD-010

**Title:** Private managed banking data platforms with explicit authority, bounded dependencies and independently verified recovery.

**Status:** Proposed; selected documentation checks completed; infrastructure, application tests, benchmark, restore and approvals not performed.

**Context:** ADR-CLOUD-001–009 define managed-service-first Azure, isolated landing zones, Bicep ownership, private network, least privilege, compute budgets, reproducible containers and conditional AKS. Phase 04 requires one SQL financial authority, current tenant entitlements, distinct maker/checker, durable idempotency, outbox/inbox, independent reconciliation and exclusive writer fencing. Guide 09 highlights connection budget and zone-loss mismatch. The roadmap requires deployment of private managed data dependencies.

**Decision:** Evaluate SQL MI against canonical SQL Server 2022 baseline using actual compatibility, security, performance and restore tests; retain SQL VM fallback. Use Azure Managed Redis for derived read views only, with Entra token renewal, TTL/version semantics and bounded SQL fallback. Use Service Bus Premium for private durable obligations, with transactional outbox/inbox, stable IDs, peek-lock, scoped sender/receiver and controlled replay. Use separate protected Blob Storage for redacted evidence, independently signed manifests and approved WORM/hold policy. Use Bicep primary and independently owned Terraform lab, separate grant/migration/runtime/reconciliation identities, private endpoints/native MI paths and independently verified denial. Coordinate replica, connection, cache, broker and storage budgets. No promotion without exclusive durable writer fence and independent reconciliation.

**Alternatives:** SQL Database for compatible database-centric greenfield workload; SQL VM for required engine/OS features; PostgreSQL/Cosmos DB for separately justified workloads rather than transparent replacement; Queue Storage for simpler obligations without required Service Bus features; no cache when cost/failure trade-off is unfavorable; mutable logs only rejected for protected evidence. ACA remains preferred where AKS complexity not justified.

**Consequences:** Lower guest operations with managed services but service-specific limits, migration differences, identity and recovery contracts. Premium broker/private network and independent evidence cost more than minimal public shared designs. Bounded degraded behavior may reject requests rather than risk incorrect financial effects. Need measured capacity, compatibility, legal applicability, supplier exit and operational staffing.

**Owners:** database and application owners; platform/network/identity engineering; independent reconciliation; security/risk/compliance and business owner; finance for actual cost. Review on SKU/region/version changes, failed invariant or SLO, connection budget breach, data residency/retention changes, new supplier dependencies, failed restore, material cost deviation or Phase 05 integration review. Pending acceptance: all mandatory tests and gates above; carry forward D02–D16 and Guide 09 capacity gap.

## 12 — Official references and further reading

V-REF means only the stated limited claim was checked in retrieved official search results on 14 December 2026. Pointer means official documentation entry for subsequent validation, not a claim that its content or current URL was fully audited. Verify exact API versions, SDK signatures, service tier, region and regulatory applicability before use.

| ID | Official reference | Status |
|---|---|---|
| R01 | [MI T-SQL differences](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/transact-sql-tsql-differences-sql-server) | V-REF: compatibility differences/system DB failover |
| R02 | [MI resource limits](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/resource-limits) | V-REF: tier/storage limits |
| R03 | [Azure SQL service comparison](https://learn.microsoft.com/en-us/azure/azure-sql/azure-sql-iaas-vs-paas-what-is-overview) | Pointer |
| R04 | [SQL Database service tiers](https://learn.microsoft.com/en-us/azure/azure-sql/database/service-tiers-sql-database-vcore) | Pointer |
| R05 | [Managed Redis clustering policy](https://learn.microsoft.com/azure/redis/choose-clustering-policy) | V-REF: policy/client differences |
| R06 | [Managed Redis Entra authentication](https://learn.microsoft.com/en-us/azure/redis/entra-for-authentication) | V-REF: refresh before expiry |
| R07 | [Managed Redis .NET quickstart](https://learn.microsoft.com/en-us/azure/redis/dotnet-how-to-use-azure-redis-cache) | V-REF: passwordless renewal approach |
| R08 | [Service Bus Premium](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-premium-messaging) | V-REF: tier features and private connectivity |
| R09 | [Service Bus duplicate detection](https://learn.microsoft.com/en-us/azure/service-bus-messaging/duplicate-detection) | V-REF: Standard/Premium feature; verify window configuration |
| R10 | [Service Bus geo-replication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-geo-replication) | V-REF: data/state replication and duplicate risk |
| R11 | [Blob immutable storage](https://learn.microsoft.com/en-us/azure/storage/blobs/immutable-storage-overview) | V-REF: WORM |
| R12 | [Storage SAS overview](https://learn.microsoft.com/en-us/azure/storage/common/storage-sas-overview) | V-REF: delegated access and service scope |
| R13 | [MAS third-party risk management](https://www.mas.gov.sg/regulation/third-party-risk-management) | V-REF: applicability varies by institution |
| R14 | [MAS operational resilience](https://www.mas.gov.sg/regulation/operational-resilience) | V-REF: related regulatory instruments |
| R15 | [MAS technology risk management](https://www.mas.gov.sg/regulation/technology-risk-management) | Pointer |
| R16 | [PDPC data protection obligations](https://www.pdpc.gov.sg/overview-of-pdpa/the-legislation/personal-data-protection-act/data-protection-obligations) | Pointer |
| R17 | [Azure SQL MI overview](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/sql-managed-instance-paas-overview) | Pointer |
| R18 | [MI networking](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/connectivity-architecture-overview) | Pointer |
| R19 | [MI private endpoints](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/private-endpoint-overview) | Pointer |
| R20 | [MI failover groups](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/failover-group-sql-mi) | Pointer |
| R21 | [Azure SQL automated backups](https://learn.microsoft.com/en-us/azure/azure-sql/database/automated-backups-overview) | Pointer |
| R22 | [SQL MI restore](https://learn.microsoft.com/en-us/azure/azure-sql/managed-instance/point-in-time-restore) | Pointer |
| R23 | [SQL long-term retention](https://learn.microsoft.com/en-us/azure/azure-sql/database/long-term-retention-overview) | Pointer |
| R24 | [SQL Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store) | Pointer |
| R25 | [SQL transaction log](https://learn.microsoft.com/en-us/sql/relational-databases/logs/the-transaction-log-sql-server) | Pointer |
| R26 | [SQL Ledger](https://learn.microsoft.com/en-us/sql/relational-databases/security/ledger/ledger-overview) | Pointer |
| R27 | [SQL row-level security](https://learn.microsoft.com/en-us/sql/relational-databases/security/row-level-security) | Pointer |
| R28 | [Always Encrypted](https://learn.microsoft.com/en-us/sql/relational-databases/security/encryption/always-encrypted-database-engine) | Pointer |
| R29 | [TDE](https://learn.microsoft.com/en-us/azure/azure-sql/database/transparent-data-encryption-tde-overview) | Pointer |
| R30 | [SQL Entra authentication](https://learn.microsoft.com/en-us/azure/azure-sql/database/authentication-aad-overview) | Pointer |
| R31 | [SqlClient Entra authentication](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql/azure-active-directory-authentication) | Pointer |
| R32 | [SQL connection pooling](https://learn.microsoft.com/en-us/dotnet/framework/data/adonet/sql-server-connection-pooling) | Pointer |
| R33 | [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency) | Pointer |
| R34 | [EF Core performance](https://learn.microsoft.com/en-us/ef/core/performance/) | Pointer |
| R35 | [PostgreSQL Flexible Server](https://learn.microsoft.com/en-us/azure/postgresql/flexible-server/overview) | Pointer |
| R36 | [Cosmos DB partitioning](https://learn.microsoft.com/en-us/azure/cosmos-db/partitioning-overview) | Pointer |
| R37 | [Managed Redis configuration](https://learn.microsoft.com/en-us/azure/redis/configure) | V-REF: auth and cluster settings |
| R38 | [Managed Redis architecture best practices](https://learn.microsoft.com/en-us/azure/well-architected/service-guides/azure-managed-redis) | V-REF: private DNS/TLS/token tests |
| R39 | [Redis data types](https://redis.io/docs/latest/develop/data-types/) | Pointer |
| R40 | [Redis eviction](https://redis.io/docs/latest/develop/reference/eviction/) | Pointer |
| R41 | [Redis transactions](https://redis.io/docs/latest/develop/using-commands/transactions/) | Pointer |
| R42 | [Redis cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/) | Pointer |
| R43 | [StackExchange.Redis](https://stackexchange.github.io/StackExchange.Redis/) | Pointer |
| R44 | [Service Bus queues/topics/subscriptions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-queues-topics-subscriptions) | Pointer |
| R45 | [Service Bus locks and settlement](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement) | Pointer |
| R46 | [Service Bus sessions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-sessions) | Pointer |
| R47 | [Service Bus dead lettering](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-dead-letter-queues) | Pointer |
| R48 | [Service Bus transactions](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-transactions) | Pointer |
| R49 | [Service Bus quotas](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-quotas) | Pointer |
| R50 | [Service Bus Entra authentication](https://learn.microsoft.com/en-us/azure/service-bus-messaging/authenticate-application) | Pointer |
| R51 | [Service Bus private endpoints](https://learn.microsoft.com/en-us/azure/service-bus-messaging/private-link-service) | Pointer |
| R52 | [Azure Storage introduction](https://learn.microsoft.com/en-us/azure/storage/common/storage-introduction) | Pointer |
| R53 | [Storage redundancy](https://learn.microsoft.com/en-us/azure/storage/common/storage-redundancy) | Pointer |
| R54 | [Blob access tiers](https://learn.microsoft.com/en-us/azure/storage/blobs/access-tiers-overview) | Pointer |
| R55 | [Blob lifecycle](https://learn.microsoft.com/en-us/azure/storage/blobs/lifecycle-management-overview) | Pointer |
| R56 | [Blob versioning](https://learn.microsoft.com/en-us/azure/storage/blobs/versioning-overview) | Pointer |
| R57 | [Storage private endpoints](https://learn.microsoft.com/en-us/azure/storage/common/storage-private-endpoints) | Pointer |
| R58 | [Blob Entra authorization](https://learn.microsoft.com/en-us/azure/storage/blobs/authorize-access-azure-active-directory) | Pointer |
| R59 | [Storage encryption](https://learn.microsoft.com/en-us/azure/storage/common/storage-service-encryption) | Pointer |
| R60 | [Azure Files](https://learn.microsoft.com/en-us/azure/storage/files/storage-files-introduction) | Pointer |
| R61 | [Bicep](https://learn.microsoft.com/en-us/azure/azure-resource-manager/bicep/overview) | Pointer |
| R62 | [Azure Verified Modules](https://azure.github.io/Azure-Verified-Modules/) | Pointer |
| R63 | [AzureRM provider](https://registry.terraform.io/providers/hashicorp/azurerm/latest/docs) | Pointer |
| R64 | [Azure Identity .NET](https://learn.microsoft.com/en-us/dotnet/api/overview/azure/identity-readme) | Pointer |
| R65 | [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/) | Pointer |
| R66 | [Azure Monitor](https://learn.microsoft.com/en-us/azure/azure-monitor/overview) | Pointer |
| R67 | [Defender for Cloud](https://learn.microsoft.com/en-us/azure/defender-for-cloud/defender-for-cloud-introduction) | Pointer |
| R68 | [Testcontainers .NET](https://dotnet.testcontainers.org/) | Pointer |
| R69 | [k6](https://grafana.com/docs/k6/latest/) | Pointer |
| R70 | [Azure pricing calculator](https://azure.microsoft.com/en-us/pricing/calculator/) | Pointer, no quotes obtained |
| R71 | [Azure Hybrid Benefit](https://azure.microsoft.com/en-us/pricing/hybrid-benefit/) | Pointer |
| R72 | [GitHub OIDC Azure](https://docs.github.com/en/actions/security-for-github-actions/security-hardening-your-deployments/configuring-openid-connect-in-azure) | Pointer |
| R73 | [Azure DevOps ARM service connection](https://learn.microsoft.com/en-us/azure/devops/pipelines/release/azure-rm-endpoint) | Pointer |
| R74 | [Azure Well-Architected Framework](https://learn.microsoft.com/en-us/azure/well-architected/) | Pointer |

### 12.1 Next step — Guide 11: Cloud Resilience & Multi-region

**Proposed filename:** `cloud-resilience-multi-region-decision-guide.md`. Roadmap evidence: perform a nonproduction recovery drill. Move from M2 implementation authoring to M3 production integration. Reuse all previous decisions and pending gates.

> Create a comprehensive cloud-resilience-multi-region-decision-guide.md Markdown file as Guide 11 of Phase 05 — Cloud & Infrastructure Engineering Handbook, following our established 12-section standard and enterprise-engineering-master-roadmap.md. Include reliability engineering, failure domains, zones, regional failures, fault trees, dependency availability, SLA/SLO/error budgets, RTO/RPO, active-passive versus active-active, deployment stamps, regional routing, Front Door/Traffic Manager, private network/DNS recovery, SQL MI/SQL VM failover and backup restore, exclusive durable writer fencing, split-brain prevention, Redis rebuild, Service Bus geo-replication versus metadata-only disaster recovery, outbox/inbox replay, independent financial reconciliation, Blob redundancy and protected evidence, key recovery, privacy deletion replay, ACA/AKS regional capacity and reconstruction, Bicep, independent Terraform lab, GitOps, identity, OpenTelemetry, incident command, fault injection, game days, failback, supplier exit, MAS operational resilience and PDPA applicability, costs, capacity and recovery calculations. Reuse the Phase 04 banking capstone and ADR-CLOUD-001–010. Provide Mermaid diagrams, matrices, decision trees, implementation excerpts, controlled nonproduction recovery labs, measured acceptance criteria, production readiness checklist, ADR-CLOUD-011, official references and next step Guide 12 Cloud Observability. Distinguish verified facts from proposals and unexecuted experiments; no knowledge assessment.

### 12.2 Authoring validation and limitations

Structural checks and selected arithmetic only; no actual database deployment, compilation, migration, backup restoration, authorization testing, reconciliation, benchmark or Mermaid rendering. MI and Redis provisioning modules require exact version-specific implementation; example Bicep and Terraform are unvalidated. The SQL approval fixture is not a full financial ledger. Relative links, all reference URLs and regulatory applicability require independent review. All prior guides remain unchanged. No knowledge assessment.
