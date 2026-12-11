# Guide 08 — Distributed Caching & State Management Decision Guide

**Phase 03 · Distributed Systems Engineering Handbook** | Proposed standard | C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 (compatibility 160) / Redis

This guide extends the application-level caching foundation from [Backend Guide 13](backend-application-caching-strategy-decision-guide.md) with multi-node consistency, Redis topology, distributed session ownership, bounded fallback and state recovery. The integrated laboratory adapts that guide's SQL and API core so that experiments remain comparable. See also [replication](distributed-data-replication-consistency-decision-guide.md), [coordination](distributed-consensus-coordination-decision-guide.md), [Saga](distributed-transactions-saga-patterns-decision-guide.md), [messaging](distributed-messaging-event-driven-architecture-decision-guide.md), [sharding](distributed-data-partitioning-sharding-decision-guide.md) and [resilience](backend-performance-resilience-decision-guide.md). Synthetic SGD minor units only. No runtime results are claimed; SDK, Docker and SQL tooling are unavailable in the authoring environment. Run all exercises in disposable infrastructure. Authenticated core requires a configured test JWT issuer; do not expose it publicly.

## 01. Core principles and mental models

A cache is a derived representation retained to reduce repeated work. A hit is useful only if the representation is admissible under the caller's freshness, authorization and consistency contract. A cache miss is not a business absence; a cache outage is not a database outage. Identify the owner of truth, acceptable data age, key equivalence, invalidation mechanism, failure behavior and cost before choosing technology.

| Layer | Stored unit | Managed by | Typical objective | Failure consequence |
|---|---|---|---|---|
| CPU L1/L2/L3 | Cache lines | Hardware | Avoid slower memory access | Performance only |
| Process application L1 | Objects/bytes | Runtime/application | Avoid serialization/network | Cold process |
| Distributed application L2 | Serialized values | Redis or other provider | Reuse across replicas | Shared misses/outage |
| HTTP browser/CDN | Representations | HTTP caches | Avoid origin requests | Stale/public disclosure risk |
| SQL Server buffer pool | Database pages | Storage engine | Avoid physical reads | More storage I/O |
| SQL Server plan cache | Compiled plans | Query processor | Avoid recompilation | More compilation CPU |
| CQRS projection | Derived business rows | Projector | Efficient read model | Lag/rebuild obligation |

CPU coherence protocols do not make application caches coherent. A SQL logical read can hit the buffer pool yet still incur SQL CPU, network and mapper costs. Application caching removes some calls altogether; it does not replace index design. A projection can be durable and queryable even after cache eviction; the projection is still not necessarily the authoritative write model.

```mermaid
flowchart TD
 C[Client] --> H[HTTP cache when safe]
 H --> A[API authorization]
 A --> L1[Process L1]
 L1 -->|miss| L2[Redis L2]
 L2 -->|miss| R[Read model or SQL authority]
 R --> B[SQL buffer pool]
 B --> D[Storage]
 A -->|financial command| W[Authoritative transaction]
 W --> D
```

### Correctness contract

* Freshness: maximum acceptable age since authoritative observation, not merely time since last access.
* Consistency: eventual, bounded-age under stated assumptions, read-your-writes, monotonic reads, or authoritative read. A TTL alone cannot prove a hard bound if a stale replica or late writer repopulates the cache.
* Scope: environment, tenant, entity, representation version, locale, currency, authorization dimensions and normalized query parameters as appropriate.
* Availability: decide whether to bypass, serve explicitly stale data or reject under overload; do not conflate a cache error with a missing value.
* Ownership: an invalidation event is a hint to a derived store, never a financial posting.

For the lab, account display balances may be stale for a short period and include an observation timestamp. Available funds authorization, limits, sanctions checks and posting use authoritative state. Do not cache a positive authorization decision merely because it was recently true.

### Cache patterns

| Pattern | Read flow | Write flow | Trade-off |
|---|---|---|---|
| Cache-aside | App reads cache, loads source on miss | Commit source then invalidate | Simple; stale-fill race remains |
| Read-through | Cache abstraction loads on miss | Defined by provider | Centralized loading; loader ownership matters |
| Write-through | Reads cached | Write path synchronously updates backing store and cache | Extra latency; two independent writes are not atomic |
| Write-behind | Read cached state | Cache acknowledges before deferred persistence | Risk of lost/reordered writes; unsuitable for authoritative money |
| Write-around | Miss loads source | Bypass cache on write, invalidate existing entry | Avoid pollution from write-heavy data |
| Refresh-ahead | Read cached | Refresh near expiry before demand | Predictable load but wasted refreshes on cold keys |
| Stale-while-revalidate | Return approved stale value | One refresh, replace after success | Tail latency reduction; explicit hard-age bound needed |

Use write-behind only where loss is explicitly acceptable or a durable queue is the actual acknowledgement boundary. Never call two independent Redis/SQL writes a single transaction.

## 02. Architecture and internal mechanisms

### 2.1 Cache-aside and invalidation races

```mermaid
sequenceDiagram
 participant R as Reader
 participant S as SQL
 participant W as Writer
 participant C as Cache
 R->>C: Miss
 R->>S: Read version 7
 W->>S: Commit version 8 + outbox
 W->>C: Delete key
 R->>C: Late fill version 7
 Note over C: Stale value resurrected
```

Deleting after commit reduces a common race but does not eliminate it. Deleting before commit allows readers to reload old state. Delayed double delete is probabilistic, not a correctness proof. Use short absolute TTL, source-consistent reads and versioned representations. For high-risk reads bypass the cache. For stronger derived-store ordering use compare-and-set against a monotonic generation, not timestamps from different clocks. A Redis eviction or failover can lose the generation fence: do not treat it as a durable business lock.

Versioned keys such as `bank:prod:v3:t:42:a:9:rev:81` are immutable only if revision 81 actually identifies the payload. Resolve the revision from a trustworthy source or a projection whose lag is explicitly accepted. Old keys expire; do not scan the whole cluster on every write. A schema version changes on representation incompatibility; a data revision changes on business mutation. Do not confuse them.

### 2.2 L1/L2 and HybridCache

`IMemoryCache` stores process-local objects. `GetOrCreateAsync` is not a per-key synchronization guarantee. Shared size limits require every entry to declare size; use a dedicated cache if enforcing size budgets, rather than imposing a limit on a framework-owned shared cache. Values should be immutable or defensively copied. Never cache a tracked EF entity, a DbContext, a stream or an IQueryable.

`IDistributedCache` exposes byte/string operations (get, set, refresh, remove), not atomic compare-and-set or distributed locks. Serialize explicit DTO contracts. Redis-backed `IDistributedCache` is shared, but latency includes network and serialization. `HybridCache` combines local caching, optional distributed backing, serialization and per-process request coalescing. Its factory token represents combined caller cancellation; avoid capturing a request-scoped DbContext that can be disposed while other callers still await a shared fill. Use `IDbContextFactory<T>` and a context created inside the factory. Removing a key invalidates the caller's local cache and the distributed entry; another process's L1 can remain stale. Tag invalidation is logical, not guaranteed physical removal. Neither tags nor local coalescing are a cluster-wide coherence protocol. See [Microsoft HybridCache guidance](https://learn.microsoft.com/aspnet/core/performance/caching/hybrid?view=aspnetcore-10.0).

```mermaid
flowchart LR
 A[Replica A L1] --> R[Redis L2]
 B[Replica B L1] --> R
 R --> S[(SQL)]
 W[Outbox relay] --> R
 W -. optional broadcast hint .-> A
 W -. optional broadcast hint .-> B
```

### 2.3 Expiration, eviction and memory

Absolute expiration measures a fixed lifetime; sliding expiration extends on access and must be combined with an absolute cap for mutable data. TTL is expiration, not a memory guarantee. Eviction can occur before TTL; values may remain physically allocated after logical expiration until housekeeping. Jitter TTL across keys (e.g. 60 seconds plus 0–15 seconds; include maximum in freshness budget). For hot keys consider early refresh with bounded concurrency. Cache TTL is distinct from durable business expiration, which belongs in authoritative data.

Redis `maxmemory` policies include `noeviction`, `allkeys-lru`, `allkeys-lfu`, `allkeys-random`, `volatile-lru`, `volatile-lfu`, `volatile-random`, `volatile-ttl`. Volatile policies only select keys with expiration; with no eligible keys writes can fail. LRU/LFU are approximate in Redis. Use allkeys-lfu/lru as workload-tested candidates for disposable caches, isolate durable workloads and reserve memory for allocator fragmentation, replication buffers and persistence fork copy-on-write. `noeviction` can fail writes; it is not a durability guarantee.

### 2.4 Stampede, penetration, avalanche and hot keys

| Problem | Mechanism | Mitigations | Residual risk |
|---|---|---|---|
| Stampede | Many simultaneous misses for same key | Single-flight, jitter, refresh-ahead | One slow loader blocks waiters |
| Penetration | Repeated misses for absent/random keys | Validate key, negative cache, rate limit, Bloom filter | High cardinality exhausts memory |
| Avalanche | Many keys expire or Redis fails together | Jitter, staggered warming, bulkhead, admission | Origin capacity still finite |
| Hot key | One key dominates traffic | L1, replication for tolerated stale reads, coalescing | One cluster slot remains hot |

Negative caching stores an explicit absence sentinel with short TTL only after authorized authoritative lookup. Never cache timeouts, denied access or database failures as absence. Invalidate on creation; scope to visibility. Bloom filters trade space for false positives; no false negatives only when built and maintained correctly for the complete set. Incomplete or stale filters must not reject real financial accounts. Formula: `m = -n ln(p)/(ln 2)^2`, `k ≈ (m/n) ln 2`. For 1 million identifiers and 1% false positives: 9.59 million bits (~1.14 MiB), 7 hashes, before implementation overhead. A positive means possibly present, not confirmed. Rebuild with generation swap; never delete bits in ordinary Bloom filters.

Single-flight is one loader per key per coordinator. Bound waiter count, timeouts and distinct in-flight keys. A distributed lease may reduce duplicate computation: `SET lock token NX PX 5000`; release only if token matches via atomic Lua. Lease expiry does not stop the original worker. Fencing must be enforced at the actual protected resource if correctness depends on ownership. Failover can violate exclusivity due to asynchronous replication. Use SQL constraints/transactions for financial invariants.

### 2.5 HTTP caching and ETags

HTTP response caching follows client/proxy cache semantics (`Cache-Control`, `Vary`, freshness and revalidation). ASP.NET Core response caching middleware follows HTTP rules; output caching is server policy and can coalesce requests. Default output policy avoids authenticated requests, responses setting cookies and non-GET/HEAD requests; do not override these protections casually. Use `Cache-Control: no-store` for sensitive account data; `private` prevents shared storage but permits private cache storage. `no-cache` means revalidate, not no storage. `ETag` is a representation validator; `If-None-Match` on GET can return 304, `If-Match` on mutation uses strong validators to protect preconditions. Weak ETags are not suitable for If-Match. A rowversion can back a strong ETag only when it covers the full representation and encoding variants. Authentication and authorization must precede conditional response handling.

### 2.6 Redis topology and durability

```mermaid
flowchart TD
 C[Cluster-aware client] --> P1[Primary shard 1]
 C --> P2[Primary shard 2]
 P1 -->|asynchronous| R1[Replica 1]
 P2 -->|asynchronous| R2[Replica 2]
 P1 --> A1[RDB / AOF optional]
 P2 --> A2[RDB / AOF optional]
```

Redis standalone is one primary; replication copies changes asynchronously. Sentinel coordinates failover for non-cluster deployments; Redis Cluster partitions keys across 16,384 hash slots and uses replicas for failover. Hash tags `{...}` co-locate related keys for multi-key commands/scripts; excessive co-location causes hotspots. A single key is not automatically distributed across shards. RDB snapshots trade recovery time and possible data loss; AOF records writes with configurable fsync, often every second, still allowing loss. Both can increase I/O and memory pressure. Replication is not backup, and Redis failover does not guarantee linearizable writes. WAIT can improve replication acknowledgement but not make Redis strongly consistent. Test client reconnection, DNS, topology redirects, TLS, failover data loss and cold-cache origin protection. For disposable caches persistence may be unnecessary; for non-disposable workloads require a separate ADR and durability analysis.

### 2.7 Distributed state classification and ownership

| State | Authority | Loss policy | Coordination |
|---|---|---|---|
| Stateless API | None in process | Restart freely | External durable identity |
| UI preferences | Session store | Recreate if lost | Last-write-wins only if acceptable |
| Authentication ticket | Identity system / protected ticket | Reauthenticate | Shared key ring, revocation policy |
| Payment workflow | SQL Saga state | Recover every accepted obligation | Transaction, inbox, fencing |
| Financial balance | SQL ledger | No unaccounted loss | Atomic debit and posting |
| Derived catalog | SQL or service | Rebuild | Cache expiration / invalidation |
| Rate limit counter | Policy-defined | Conservative degraded mode | Atomic Redis operation or local budget |
| Distributed lock | Coordination system | Ownership may expire | Resource-enforced fence |

Stateless does not mean a system has no state: it means request processing need not depend on private state in one API process. Sticky sessions conceal locality but do not protect against restarts. Stateful actors can improve locality yet need durable recovery and placement ownership. Redis session state is ephemeral unless a separate durability contract is established. Authentication and payment workflow progress must not rely solely on session existence. Do not store bearer tokens, PAN, PIN, or private keys in general-purpose caches. Use an explicit server-side durable store if session loss would violate a business requirement.

### 2.8 Redis internals and topology

Redis primarily executes ordinary commands serially on a server's main execution thread, with other threads/processes performing selected I/O and background work. Large commands and scripts can monopolize command execution. Network pipelining reduces round trips but does not turn independent commands into one atomic operation. Multiplexing a long-lived StackExchange.Redis connection reduces socket overhead; separate workloads if large replies cause head-of-line delays. Measure rather than assuming one connection per request or one per CPU.

```mermaid
flowchart LR
 A[API replicas] --> M[Shared multiplexer per process]
 M --> P[Redis primary shard]
 P --> R[Asynchronous replica]
 P --> X[RDB snapshot or AOF]
 S[Sentinel or Cluster control plane] -. failover .-> P
```

| Structure | Operations / representation | Candidate use | Hazard |
|---|---|---|---|
| String | GET SET INCR; binary-safe | Serialized DTO, counter | Large payload copies |
| Hash | HGET HSET | Versioned fields | Partial mutation contract |
| List | LPUSH BRPOP | Simple work list | No built-in durable processing receipt |
| Set | SADD SISMEMBER | Membership | Unbounded cardinality |
| Sorted set | ZADD ZRANGE | Ranking / due-time index | Score precision and hot key |
| Stream | XADD XREADGROUP XACK | Retained derived events | Pending recovery and trimming |
| Bitmap | SETBIT GETBIT | Dense flags | Sparse offsets allocate memory |
| HyperLogLog | PFADD PFCOUNT | Approximate distinct count | Not exact financial count |
| Bloom filter | BF.ADD BF.EXISTS where supported | Avoid negative lookups | False positives; stale filter false negatives relative to live source |

Small hashes and sorted sets may use compact encodings; growth can trigger representation changes. Memory includes allocator fragmentation, key overhead, client buffers, replication backlog and copy-on-write during fork. `maxmemory` is not a process RSS ceiling. Track `used_memory`, `used_memory_rss`, `mem_fragmentation_ratio`, `mem_not_counted_for_evict`, allocator statistics, eviction counters and host limits. Avoid `KEYS *`, unbounded HGETALL or large synchronous deletes on production hot paths. Use SCAN with bounded batches (not a consistent snapshot), UNLINK where suitable and payload limits.

| Policy | Candidates | Selection |
|---|---|---|
| noeviction | None | Writes may fail; state workload with explicit capacity |
| allkeys-lru | All keys | Approximate recency |
| allkeys-lfu | All keys | Approximate frequency |
| allkeys-random | All keys | Uniform access baseline |
| volatile-lru / lfu / random | Expiring keys | Mixed data only with strict operational review |
| volatile-ttl | Expiring keys | Shortest remaining TTL preference |

Separate disposable caches from sessions, locks, queues and durable Redis workloads to avoid competing memory and eviction policies. If no eligible volatile keys exist, a write requiring memory can fail. Redis uses passive and active expiration; expiration is not a reliable scheduler or proof that an old worker stopped.

RDB provides point-in-time snapshots; AOF records changes and can use different fsync policies. Both can be combined. AOF everysec has a loss window and rewrite costs; always-fsync increases write latency. RDB fork and AOF rewrite may cause memory spikes. Replication is normally asynchronous; `WAIT` acknowledges replication progress, not consensus, and `WAITAOF` concerns specified persistence acknowledgements. Neither guarantees lossless promotion in every failure. Restore from backups and test cold rebuild rather than assuming persistence guarantees business durability.

Sentinel monitors non-clustered primary/replica groups, detects failure and coordinates promotion; its quorum for objective-down detection differs from the majority authorization needed for failover. Cluster partitions keys across 16,384 slots (CRC16 modulo 16384), maps slot ownership and supports MOVED/ASK redirects. Hash tags co-locate selected keys for multi-key operations. Cluster failover and Sentinel cannot make asynchronous replication a linearizable financial store. A single hot key still lives on one shard; adding shards does not split its load. Use cluster-aware clients and test advertised endpoint reachability from each node. Never use a single large tenant-wide hash tag by default.

### 2.9 Coherence protocols and stale-fill suppression

```mermaid
sequenceDiagram
 participant A as Node A L1
 participant B as Node B L1
 participant R as Redis L2
 participant S as SQL primary
 A->>S: Read revision 7
 B->>S: Commit revision 8 plus outbox
 B->>R: Raise minimum version to 8
 A->>R: Attempt late fill revision 7
 R-->>A: Reject obsolete fill
 Note over A,B: Existing L1 may still contain revision 7
```

A delete-only invalidation can race a reader who already loaded old data. A version-aware write reduces resurrection while its fence survives. Use a durable source revision that increases on all representation-affecting changes; multi-row projections need a revision of the projection, not an arbitrary account revision. For deletes preserve a tombstone and incarnation ID so a recreated record cannot reuse a version. After failover or restore, namespace with a durable recovery epoch; never assume Redis counter continuity. Compare source versions, not wall-clock timestamps. If a cache loses its fence, it is no longer safe to assert monotonicity. Existing L1 entries are unaffected unless they also validate an epoch/version or receive and apply invalidation. Pub/sub and keyspace notifications are transient hints; reconnect must clear potentially stale near-cache entries or validate them against a durable watermark. Redis client tracking can assist invalidation; ensure client support and reconnect behavior before relying on it.

For a read-your-writes contract, return the authoritative commit revision and require subsequent reads to meet it. If the cache is behind, bypass to primary or return pending/unavailable; never return stale as if it satisfied the token. Token includes tenant/entity/epoch and is validated; it is not an authorization credential. Monotonic reads can carry the maximum observed revision. Hard freshness requires a trustworthy observation time, bounded clock uncertainty and known source lag, not simply a renewed TTL.

### 2.10 Stampede, penetration and refresh algorithms

Cache-aside misses fall through; single-flight coalesces same-key overlapping loads inside one process. HybridCache coordinates only within an instance, not across replicas, and invalidation does not clear every other process L1 (Microsoft HybridCache documentation, reference below). Distributed single-flight can use an advisory lease with bounded wait and jitter; a lease holder pause can cause two loaders, so maintain an independent origin limit. Do not block all callers indefinitely waiting for a crashed loader. Cancellation of one waiter must not cancel shared work required by other waiters; bound the shared work independently.

Negative caching stores an explicit not-found marker, not exceptions or permission failures. Use tenant-scoped keys, short TTL and invalidate on creation. A Bloom filter with m bits, n inserted items and k hash functions has approximate false-positive probability `(1-exp(-kn/m))^k`; optimum k≈(m/n)ln2. A negative answer is safe only relative to the represented insert set; incomplete updates, deletes/rebuild errors and stale replicas can make it wrong relative to the source. Never use it to deny an authoritative financial command. Use exact lookup for positive answers and when filter epoch/completeness is uncertain.

For expiry avalanche apply independent TTL jitter, e.g. 60 ± 10 seconds, constrained by the actual maximum age. For early refresh use the XFetch-style rule `now + beta * loadDuration * (-ln(U)) >= softExpiry`, U uniform in (0,1]; beta controls eagerness. With remaining time r and observed duration d, refresh probability is exp(-r/(beta*d)). Clamp d and use monotonic durations; this is a scheduling heuristic, not a correctness guarantee. Enqueue bounded refresh, deduplicate by key, and apply admission limits. For hot keys prefer replicated local read-only values, batching, smaller payloads, or splitting truly independent data. Do not split a financial invariant to relieve cache load.

Soft expiry permits stale-while-revalidate only for explicitly approved data. Hard expiry rejects stale data even if origin is down. Stale-if-error is a separate policy with bounded age and clear response metadata. Sliding TTL without absolute age can preserve outdated hot values indefinitely. Expiry jitter applies to refresh timing, not a relaxation of regulatory freshness limits.

### 2.11 Redis transactions and optimistic concurrency

`MULTI/EXEC` executes queued commands without interleaving; runtime command errors do not undo earlier successful commands. `WATCH` detects modifications to watched keys before EXEC; abort requires bounded reread/retry. In StackExchange.Redis prefer transaction conditions or Lua; do not assume raw WATCH on a multiplexed connection gives isolated connection ownership. Lua scripts execute atomically with respect to other commands, but errors after mutations do not roll back earlier mutations. Validate inputs before writes. Multi-key scripts must use keys in one cluster slot. Redis transactions cannot enlist arbitrary SQL transactions. The same applies to write-through designs: choose one source of truth and recover the other via outbox.

```mermaid
flowchart TD
 Q[Request] --> H{Approved cached value?}
 H -->|yes| F{Freshness satisfied?}
 F -->|yes| OK[Return representation]
 H -->|no| G{Origin permit available?}
 F -->|no| G
 G -->|yes| DB[Read primary with deadline]
 G -->|no| ST{Stale permitted?}
 ST -->|yes| OLD[Return explicitly stale]
 ST -->|no| BUSY[503 and bounded retry guidance]
 DB --> V[Version-aware cache fill]
```

Cache errors, deserialization errors, misses, expired entries and policy rejections are separate metrics. A timeout does not necessarily cancel work already submitted to Redis. Avoid multiplying timeout retries; cap outstanding operations and isolate origin fallback. For strict endpoints, return authoritative failure rather than inventing a cached success.


## 03. Capability comparison matrices

| Capability | IMemoryCache | IDistributedCache + Redis | HybridCache | Direct SQL |
|---|---|---|---|---|
| Scope | Process | Shared | Process + shared | Authority |
| Serialization | Optional | Required | Configurable | Provider mapping |
| Cross-process reuse | No | Yes | Yes | Not a cache |
| Built-in coalescing | No | No | Local | No |
| Native atomic Redis ops | No | No | No | SQL transactions |
| Invalidation | Local | Shared entry | Local + shared entry; remote L1 caveat | N/A |
| Best use | Stable small DTOs | Shared reusable payloads | Hot read-mostly DTOs | Financial decisions |

| Data | Suggested freshness | Strategy | Failure behavior |
|---|---|---|---|
| Public product catalog | Minutes, business-approved | Output + HybridCache | Bounded stale if allowed |
| Tenant branch list | Tens of seconds | Tenant key, L1/L2 | Bypass under budget |
| Display balance | Seconds, explicitly labeled | Short TTL or authoritative | No silent stale for decisions |
| Available funds | Current transaction | No application cache | Reject/defer when unavailable |
| Fraud/permission decision | Policy-dependent, often immediate revocation | Authority or explicit security design | Fail closed |
| Historical statement | Immutable version | Versioned key, private access | Regenerate with bounded load |
| FX quote | Explicit valid-until and quote ID | Cache indicative display only | Revalidate contractual quote |

| Invalidation strategy | Advantages | Limitations |
|---|---|---|
| TTL only | Simple | Staleness window, stale source |
| Delete after commit | Low latency | Late fill, crash window |
| Outbox delete | Durable retry intent | Lag, duplicate delivery, late fill |
| Versioned key | Old fills isolated | Revision lookup overhead |
| Redis CAS with generation | Prevent older overwrite while fence survives | Fence loss, same-slot requirement |
| Broadcast | Fast local invalidation | Lost messages, reconnect gaps |
| Authoritative read | Stronger freshness | Origin cost, isolation semantics |

### Distributed workload selection matrix

| Workload | L1 | L2 | Consistency and failure action |
|---|---|---|---|
| Public product catalog | Yes | Yes | Soft/hard expiry, stale-if-error |
| Customer dashboard | Short | Yes | Tenant authorization, observed time, minimum version |
| Available funds | No | No | SQL authority or unavailable |
| Payment receipt | Optional derived copy | Optional | Authoritative lookup for unknown outcomes |
| Workflow checkpoint | No | No | Durable SQL transaction |
| Session preferences | Optional | Yes | Reauthenticate or reconstruct on loss |
| Rate limit | Local budget | Shared counter | Explicit conservative outage behavior |
| Revocation / entitlements | Usually avoid | Only with proven contract | Fail closed for critical actions |
| Market prices | Policy specific | Yes | Source sequence, age and trading halt policy |


## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A{Does stale data risk money or authorization?} -->|Yes| B[Authoritative transaction or read]
 A -->|No| C{Repeated expensive reads?}
 C -->|No| D[Do not cache]
 C -->|Yes| E{Multiple app replicas?}
 E -->|No| F[Consider IMemoryCache]
 E -->|Yes| G{Hot keys and local reuse?}
 G -->|Yes| H[HybridCache with Redis]
 G -->|No| I[Distributed cache-aside]
 H --> J[Define TTL and invalidation contract]
 I --> J
 F --> J
 J --> K[Load test and verify isolation]
```

Decision procedure: first profile SQL and network, estimate repeat-key distribution and working set, identify safe stale duration and invalidation source, then test the smallest architecture. Use a weighted score (correctness 40%, latency 20%, availability 15%, cost 15%, operability 10%) only after hard correctness/security gates pass. Example scores out of 5 for a public catalog: local 4/5/3/5/5 = 4.30; distributed 4/4/4/3/3 = 3.75; hybrid 4/5/4/3/3 = 3.95. These are illustrative; multi-replica consistency could change the scores. Do not score a cached debit authorization as a viable candidate.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and authoritative schema

Use an isolated SQL Server 2022 database and local Redis (never expose a development Redis port publicly). Install .NET 10 SDK. Pin compatible package versions in a lock file; commands below use major-version placeholders, resolve exact supported patches in your environment.

```bash
dotnet new web -n DistributedCacheLab -f net10.0
cd DistributedCacheLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add package Microsoft.Extensions.Caching.Hybrid --version '10.*'
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.*'
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.*'
dotnet restore --use-lock-file
docker run --rm --name ds8-redis -p 127.0.0.1:6379:6379 redis:7.4 redis-server --maxmemory 128mb --maxmemory-policy allkeys-lfu
```

Use approved pinned image digests and TLS/ACLs in production. Configure `ConnectionStrings__Bank`, `ConnectionStrings__Redis`, `Auth__Authority`, `Auth__Audience` via environment/secret store; no real credentials in source. Use a test issuer with validated tenant and subject claims. SQL scripts are fresh-database scripts, not idempotent migrations.

```sql
CREATE DATABASE DistributedCacheDecisionLab;
GO
ALTER DATABASE DistributedCacheDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE DistributedCacheDecisionLab;
GO
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OwnerId nvarchar(100) COLLATE Latin1_General_100_BIN2 NOT NULL,
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor BETWEEN 0 AND 1000000000000),
 Revision bigint NOT NULL DEFAULT 0 CHECK(Revision>=0),
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, Actor nvarchar(100) COLLATE Latin1_General_100_BIN2 NOT NULL,
 RequestId uniqueidentifier NOT NULL, SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor BETWEEN 1 AND 150000),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,Actor,RequestId),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, Actor nvarchar(100) COLLATE Latin1_General_100_BIN2 NOT NULL,
 RequestId uniqueidentifier NOT NULL, AccountId int NOT NULL, DeltaMinor bigint NOT NULL CHECK(DeltaMinor<>0),
 PRIMARY KEY(TenantId,Actor,RequestId,AccountId),
 FOREIGN KEY(TenantId,Actor,RequestId) REFERENCES dbo.Receipt(TenantId,Actor,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.CacheOutbox(
 EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL, AccountId int NOT NULL, Revision bigint NOT NULL,
 CreatedAt datetime2 NOT NULL DEFAULT SYSUTCDATETIME(), SentAt datetime2 NULL,
 LeaseToken uniqueidentifier NULL, LeaseUntil datetime2 NULL,
 UNIQUE(TenantId,AccountId,Revision),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE INDEX IX_CacheOutbox_Pending ON dbo.CacheOutbox(CreatedAt,EventId)
 INCLUDE(TenantId,AccountId,Revision,LeaseUntil) WHERE SentAt IS NULL;
INSERT dbo.Account(TenantId,AccountId,OwnerId,BalanceMinor) VALUES
 (1,1,N'alice',100000),(1,2,N'bob',50000),(2,1,N'carol',100000),(2,2,N'dan',50000);
GO
```

### Lab B — Atomic transfer, durable receipt and invalidation intent

The database owns this transaction. No outer EF transaction. Lock all writers in ascending account order; the request key application lock coordinates duplicate requests. The lock resource is based on tenant, actor and GUID; a SHA-256 digest avoids truncation of long names. Check permissions before replay; this lab assumes immutable ownership and actor strings without trailing spaces. SQL grants must prohibit direct table writes to ordinary API principals. Fault injection is a test-only procedure parameter, not exposed in HTTP.

```sql
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@Actor nvarchar(100),@RequestId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint,@Inject bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 THROW 51000,'Procedure owns transaction',1;
 IF @TenantId IS NULL OR @Actor IS NULL OR @RequestId IS NULL OR
    @SourceId IS NULL OR @DestinationId IS NULL OR @AmountMinor IS NULL OR
    @SourceId=@DestinationId OR @AmountMinor NOT BETWEEN 1 AND 150000
    THROW 51001,'Invalid request',1;
 BEGIN TRY
  BEGIN TRAN;
  DECLARE @lock int, @resource nvarchar(255)=CONCAT('transfer:',CONVERT(varchar(64),HASHBYTES('SHA2_256',CONCAT(@TenantId,':',@Actor,':',@RequestId)),2));
  EXEC @lock=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=5000;
  IF @lock<0 THROW 51002,'Request lock unavailable',1;
  DECLARE @lo int=CASE WHEN @SourceId<@DestinationId THEN @SourceId ELSE @DestinationId END,
          @hi int=CASE WHEN @SourceId<@DestinationId THEN @DestinationId ELSE @SourceId END,
          @found int;
  SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@lo;
  IF @found IS NULL THROW 51003,'Account unavailable',1;
  SET @found=NULL;
  SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=@TenantId AND AccountId=@hi;
  IF @found IS NULL THROW 51003,'Account unavailable',1;
  IF NOT EXISTS(SELECT 1 FROM dbo.Account WHERE TenantId=@TenantId AND AccountId=@SourceId AND OwnerId=@Actor)
    THROW 51003,'Account unavailable',1;
  IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND Actor=@Actor AND RequestId=@RequestId)
  BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND Actor=@Actor AND RequestId=@RequestId AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
    THROW 51004,'Request conflict',1;
   COMMIT; RETURN;
  END;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor,Revision=Revision+1
   WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
  IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
  IF @Inject=1 THROW 51006,'Injected failure',1;
  UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor,Revision=Revision+1
   WHERE TenantId=@TenantId AND AccountId=@DestinationId;
  INSERT dbo.Receipt VALUES(@TenantId,@Actor,@RequestId,@SourceId,@DestinationId,@AmountMinor);
  INSERT dbo.Posting VALUES(@TenantId,@Actor,@RequestId,@SourceId,-@AmountMinor),(@TenantId,@Actor,@RequestId,@DestinationId,@AmountMinor);
  INSERT dbo.CacheOutbox(TenantId,AccountId,Revision)
   SELECT TenantId,AccountId,Revision FROM dbo.Account WHERE TenantId=@TenantId AND AccountId IN(@SourceId,@DestinationId);
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH
END;
GO
```

Expected transfer of 12,500 minor units from account 1 to 2: 87,500 and 62,500, two postings, one receipt, two invalidation events. A replay has no new effects. Destination balance constraint failures roll back all writes. Unknown outcome after commit must be resolved with original actor/request ID and payload, not a new transfer. The model is a closed two-account transfer lab, not a complete double-entry general ledger.

### Lab C — EF Core, Redis and HybridCache application

Create `Program.cs` below. The authenticated display endpoint first checks source ownership against SQL even when the DTO is cached. This adds an origin call by design; it demonstrates safe authorization and is not a claim of improved total latency for this tiny query. In a real workload cache an expensive authorized projection, and separately optimize the authorization mechanism. SQL ownership is fixed in this lab; mutable ACLs require revalidation at the appropriate consistency boundary. Cache values are explicitly display-only. Local TTL 2 seconds, L2 TTL 10 seconds, no sliding. HybridCache factory opens its own context. Missing values are not cached here.

```csharp
using System.Diagnostics;
using System.Security.Claims;
using Microsoft.AspNetCore.Authentication.JwtBearer;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Caching.Hybrid;

var builder = WebApplication.CreateBuilder(args);
var sql = builder.Configuration.GetConnectionString("Bank") ?? throw new InvalidOperationException("Bank connection missing");
var redis = builder.Configuration.GetConnectionString("Redis") ?? throw new InvalidOperationException("Redis connection missing");
builder.Services.AddDbContextFactory<BankDb>(o => o.UseSqlServer(sql));
builder.Services.AddStackExchangeRedisCache(o => { o.Configuration=redis; o.InstanceName="dscachelab:"; });
builder.Services.AddHybridCache(o => {
    o.MaximumPayloadBytes=64*1024;
    o.MaximumKeyLength=256;
    o.DefaultEntryOptions=new HybridCacheEntryOptions {
        Expiration=TimeSpan.FromSeconds(10), LocalCacheExpiration=TimeSpan.FromSeconds(2) };
});
builder.Services.AddSingleton<DisplayCache>();
builder.Services.AddHostedService<InvalidationWorker>();
builder.Services.AddAuthentication(JwtBearerDefaults.AuthenticationScheme).AddJwtBearer(o => {
    o.Authority=builder.Configuration["Auth:Authority"];
    o.Audience=builder.Configuration["Auth:Audience"];
    o.MapInboundClaims=false;
});
builder.Services.AddAuthorization();
builder.Services.AddProblemDetails();
var app=builder.Build();
app.UseExceptionHandler();
app.UseAuthentication(); app.UseAuthorization();
app.MapGet("/accounts/{id:int}/display", async (int id, ClaimsPrincipal user, HttpContext http,
    IDbContextFactory<BankDb> factory, DisplayCache cache, CancellationToken ct) => {
    http.Response.Headers.CacheControl="no-store";
    if (!Identity.TryRead(user,out var tenant,out var actor)) return Results.Forbid();
    await using var db=await factory.CreateDbContextAsync(ct);
    if (!await db.Accounts.AnyAsync(a=>a.TenantId==tenant && a.AccountId==id && a.OwnerId==actor,ct))
        return Results.NotFound();
    var value=await cache.GetAsync(tenant,id,ct);
    return Results.Ok(value);
}).RequireAuthorization();
app.MapPost("/transfers", async (TransferInput input, ClaimsPrincipal user, HttpContext http,
    IDbContextFactory<BankDb> factory, CancellationToken ct) => {
    http.Response.Headers.CacheControl="no-store";
    if (!Identity.TryRead(user,out var tenant,out var actor)) return Results.Forbid();
    if(input.RequestId==Guid.Empty || input.SourceId<=0 || input.DestinationId<=0 ||
       input.SourceId==input.DestinationId || input.AmountMinor is <1 or >150000)
        return Results.BadRequest(new {code="request.invalid"});
    await using var db=await factory.CreateDbContextAsync(ct);
    try {
        await db.Database.ExecuteSqlInterpolatedAsync($"EXEC dbo.PostTransfer {tenant},{actor},{input.RequestId},{input.SourceId},{input.DestinationId},{input.AmountMinor}",ct);
        return Results.Ok(new {input.RequestId, status="committed"});
    } catch(SqlException ex) when(ex.Number is 51003 or 51004 or 51005) {
        return ex.Number==51003 ? Results.NotFound() : Results.Conflict(new {code=ex.Number==51004?"request.conflict":"funds.insufficient"});
    } catch(SqlException ex) when(ex.Number is -2 or 1205 or 51002) {
        // Conservatively report unknown for this group; original request can be replayed.
        return Results.Problem(statusCode:503,title:"Transfer outcome unavailable",extensions:new Dictionary<string,object?> { ["code"]="transfer.verify_or_replay",["requestId"]=input.RequestId });
    }
}).RequireAuthorization();
app.Run();

public sealed record TransferInput(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed record BalanceDisplay(long BalanceMinor,long Revision,DateTimeOffset ObservedAt);
public sealed class Account {
    public int TenantId {get;set;} public int AccountId {get;set;}
    public string OwnerId {get;set;}=""; public long BalanceMinor {get;set;} public long Revision {get;set;}
}
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options) {
    public DbSet<Account> Accounts=>Set<Account>();
    protected override void OnModelCreating(ModelBuilder b) {
        b.Entity<Account>().ToTable("Account","dbo").HasKey(a=>new {a.TenantId,a.AccountId});
        b.Entity<Account>().Property(a=>a.OwnerId).HasMaxLength(100);
    }
}
public static class Identity {
    public static bool TryRead(ClaimsPrincipal user,out int tenant,out string actor) {
        actor=user.FindFirstValue("sub")??"";
        return int.TryParse(user.FindFirstValue("tenant_id"),out tenant) && tenant>0 && actor.Length is >0 and <=100 && actor==actor.Trim();
    }
}
public sealed class DisplayCache(HybridCache cache,IDbContextFactory<BankDb> factory) {
    public static string Key(int tenant,int id)=>$"bank:ds8:v1:t:{tenant}:a:{id}:display";
    public async ValueTask<BalanceDisplay> GetAsync(int tenant,int id,CancellationToken ct) =>
        await cache.GetOrCreateAsync(Key(tenant,id),async token=> {
            await using var db=await factory.CreateDbContextAsync(token);
            var observed=DateTimeOffset.UtcNow; // conservative timestamp before read
            var row=await db.Accounts.AsNoTracking().Where(a=>a.TenantId==tenant && a.AccountId==id)
                .Select(a=>new {a.BalanceMinor,a.Revision}).SingleAsync(token);
            return new BalanceDisplay(row.BalanceMinor,row.Revision,observed);
        },cancellationToken:ct);
}
```

The example does not promise a hard age bound. If the caller needs a hard freshness limit, check `ObservedAt`, reject or bypass stale data, and read the primary under the required isolation. A late fill may outlive a delete; other replicas retain their own L1. Unexpected transport exceptions are handled by global middleware; the client contract must classify any interrupted financial response as requiring verification. No automatic HTTP mutation retries are configured.

### Lab D — Durable outbox invalidation worker

Use an atomic lease claim and conditional completion. This worker is deliberately sequential and polling. Duplicate delete is harmless except for extra misses. Never mark sent before delete. Redis and SQL cannot commit atomically; failure after delete leads to repeat deletion. SQL lease tokens fence the completion record, not Redis operations. A delayed worker can delete a newer value (extra miss), not change authoritative state. Use a distinct least-privilege worker principal in production.

```sql
CREATE OR ALTER PROCEDURE dbo.ClaimCacheEvent @Token uniqueidentifier AS
BEGIN
 SET NOCOUNT ON;
 ;WITH candidate AS (
  SELECT TOP(1) * FROM dbo.CacheOutbox WITH(UPDLOCK,READPAST,READCOMMITTEDLOCK)
  WHERE SentAt IS NULL AND (LeaseUntil IS NULL OR LeaseUntil<SYSUTCDATETIME())
  ORDER BY CreatedAt,EventId
 )
 UPDATE candidate SET LeaseToken=@Token,LeaseUntil=DATEADD(second,30,SYSUTCDATETIME())
 OUTPUT inserted.EventId,inserted.TenantId,inserted.AccountId;
END;
GO
CREATE OR ALTER PROCEDURE dbo.MarkCacheEvent @Id uniqueidentifier,@Token uniqueidentifier AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.CacheOutbox SET SentAt=SYSUTCDATETIME(),LeaseToken=NULL,LeaseUntil=NULL
 WHERE EventId=@Id AND LeaseToken=@Token AND SentAt IS NULL;
END;
GO
```

`READPAST` can skip row locks, not page locks. `READCOMMITTEDLOCK` supports this pattern under RCSI at READ COMMITTED; test under actual database settings. Invalidation order need not be strict for deletes. For event-carried updates use monotonic per-entity revisions and explicit gap policies.

Append to `Program.cs` (type declaration after top-level statements is valid):

```csharp
public sealed class InvalidationWorker(IConfiguration config,HybridCache cache,
    ILogger<InvalidationWorker> log):BackgroundService {
    protected override async Task ExecuteAsync(CancellationToken stoppingToken) {
        while(!stoppingToken.IsCancellationRequested) {
            try {
                var token=Guid.NewGuid();
                await using var conn=new SqlConnection(config.GetConnectionString("Bank"));
                await conn.OpenAsync(stoppingToken);
                await using var claim=new SqlCommand("dbo.ClaimCacheEvent",conn) {CommandType=System.Data.CommandType.StoredProcedure};
                claim.Parameters.Add("@Token",System.Data.SqlDbType.UniqueIdentifier).Value=token;
                Guid id=default; int tenant=0,account=0;
                await using(var reader=await claim.ExecuteReaderAsync(stoppingToken)) {
                    if(await reader.ReadAsync(stoppingToken)) {id=reader.GetGuid(0);tenant=reader.GetInt32(1);account=reader.GetInt32(2);}
                }
                if(id!=Guid.Empty) {
                    // Release SQL connection during cache network operation.
                    await conn.CloseAsync();
                    await cache.RemoveAsync(DisplayCache.Key(tenant,account),stoppingToken);
                    await conn.OpenAsync(stoppingToken);
                    await using var mark=new SqlCommand("dbo.MarkCacheEvent",conn) {CommandType=System.Data.CommandType.StoredProcedure};
                    mark.Parameters.Add("@Id",System.Data.SqlDbType.UniqueIdentifier).Value=id;
                    mark.Parameters.Add("@Token",System.Data.SqlDbType.UniqueIdentifier).Value=token;
                    await mark.ExecuteNonQueryAsync(stoppingToken);
                    continue;
                }
            } catch(OperationCanceledException) when(stoppingToken.IsCancellationRequested) {break;}
              catch(Exception ex) {log.LogWarning("Cache relay failed: {Category}",ex.GetType().Name);}
            await Task.Delay(TimeSpan.FromSeconds(1),stoppingToken);
        }
    }
}
```

Production additions: retry budgets, attempt counter, poison isolation, health and alerting, separate connection string, batch leases, expiry metrics, worker fencing and integration tests. Verify provider behavior on Redis errors; a cache API may internally tolerate some backend failures. If strict confirmation of Redis invalidation is required, use an explicit Redis operation whose failure is observable, and handle L1 separately. The lab's sent flag means the cache abstraction returned, not proof that every replica removed its value.

### Lab E — Compare IMemoryCache, IDistributedCache and HybridCache

Independent snippets (not added to the core app). Register `AddMemoryCache`, `AddStackExchangeRedisCache` and `AddHybridCache` as appropriate. Use same authorized key and same payload for fair comparison.

```csharp
// IMemoryCache: no guaranteed coalescing
var result=await memory.GetOrCreateAsync(key,async entry=> {
    entry.AbsoluteExpirationRelativeToNow=TimeSpan.FromSeconds(10);
    entry.SlidingExpiration=TimeSpan.FromSeconds(3);
    return await LoadAsync(ct);
});
// IDistributedCache: explicitly serialize; distinguish null from a negative sentinel
var bytes=await distributed.GetAsync(key,ct);
var dto=bytes is null ? null : System.Text.Json.JsonSerializer.Deserialize<BalanceDisplay>(bytes);
if(dto is null) {
    dto=await LoadAsync(ct);
    await distributed.SetAsync(key,System.Text.Json.JsonSerializer.SerializeToUtf8Bytes(dto),
        new Microsoft.Extensions.Caching.Distributed.DistributedCacheEntryOptions {AbsoluteExpirationRelativeToNow=TimeSpan.FromSeconds(10)},ct);
}
```

For concurrent test use a counter in a synthetic loader and 100 simultaneous callers behind a barrier. Assert one loader in a single HybridCache instance for an overlapping miss, not one globally. Two app replicas may each run a loader. Compare cancellation of one waiter with cancellation of all; assert no captured disposed scoped resources. Use a unique key per test run. Do not use timing alone to prove coalescing.

### Lab F — Version fences, leases and stale-while-revalidate

Standalone Redis Lua illustration for a versioned hash; not compatible with HybridCache's internal serialization/storage format. Use separate namespace. Fixed-width 19-digit nonnegative bigint revision strings avoid Lua floating point precision loss. Compare lexicographically. Both keys must share a cluster hash tag if using multiple keys. A missing fence is treated as an uninitialized cache, not proof of freshness.

```lua
-- KEYS[1] = derived hash; ARGV[1] = padded revision, [2] = payload, [3] = TTL ms
local old=redis.call('HGET',KEYS[1],'revision')
if old and old>ARGV[1] then return 0 end
redis.call('HSET',KEYS[1],'revision',ARGV[1],'payload',ARGV[2])
redis.call('PEXPIRE',KEYS[1],ARGV[3])
return 1
```

To prevent stale resurrection after invalidation, retain a separate minimum-revision tombstone and compare it during fill; delete payload only, not the tombstone. Tombstone retention must exceed maximum in-flight loader duration and stale source window. Eviction/failover can still erase tombstones. For correctness-critical reads use SQL. Lease acquisition: `SET bank:ds8:lock:<key> <random-token> NX PX 5000`. Release script:

```lua
if redis.call('GET',KEYS[1])==ARGV[1] then
 return redis.call('DEL',KEYS[1])
end
return 0
```

Use bounded asynchronous refresh queue and explicit soft/hard expiry: before soft expiry return fresh; between soft and hard expiry return stale only if policy permits and enqueue one refresh; after hard expiry await bounded refresh or reject. Do not launch unobserved fire-and-forget tasks in a request. Refresh workers own their scopes and cancellation. Test lease expiry while worker is paused; second worker must not be able to corrupt authority, and first worker cannot delete second worker's lease.

### Lab G — HTTP caching, output cache and conditional requests

Add to builder before Build for an independent public catalog route. Optionally install `Microsoft.AspNetCore.OutputCaching.StackExchangeRedis` 10.x and register `AddStackExchangeRedisOutputCache` (distinct from distributed cache registration). Never apply this policy to account or transfer endpoints.

```csharp
// Before Build:
builder.Services.AddOutputCache(o=>o.AddPolicy("catalog",p=>p.Expire(TimeSpan.FromSeconds(30)).Tag("catalog")));
// After authentication/authorization middleware:
app.UseOutputCache();
app.MapGet("/public/catalog",()=>Results.Ok(new { currency="SGD", product="Savings" }))
   .AllowAnonymous().CacheOutput("catalog");
```

For HTTP response caching instead register `AddResponseCaching()` and `UseResponseCaching()`, set public `Cache-Control: public,max-age=30` on an intentionally public representation and correct `Vary` dimensions. Use different routes when comparing response vs output caching. Verify `Age`, `Cache-Control`, `Vary`, 304, cookies, auth and content negotiation with curl. ETag exercise: compute strong ETag from exact representation bytes (SHA-256 hex, quoted); compare parsed `If-None-Match` validators using weak comparison for GET, handle `*`, return 304 without body. For `If-Match` on PUT use strong comparison and atomic SQL revision predicate. Do not use raw header string equality for lists of ETags. Evict output tags via `IOutputCacheStore.EvictByTagAsync` on approved public catalog updates.

### Lab H — Multi-session SQL correctness and failure injection

Start from fresh fixture. Use these calls in separate SQL sessions (use different GUIDs for independent requests). Both 80,000 debits are individually affordable from opening balance 100,000; at most one may commit. Cache state must not affect outcomes.

```sql
-- Session A
EXEC dbo.PostTransfer 1,N'alice','11111111-1111-1111-1111-111111111111',1,2,80000;
-- Session B, concurrently
EXEC dbo.PostTransfer 1,N'alice','22222222-2222-2222-2222-222222222222',1,2,80000;
-- Repeat winning request exactly: no further postings.
-- Fresh fixture for rollback case:
EXEC dbo.PostTransfer 1,N'alice','33333333-3333-3333-3333-333333333333',1,2,12500,1;
```

Observe 51005 for losing request (or transient lock failure requiring replay); after settling expected balances 20,000/130,000, two postings, one receipt. For rollback injection expect original balances on fresh fixture, zero new receipts/outbox. To deterministically overlap transactions, hold `UPDLOCK,HOLDLOCK` on source account in a third session, launch A and B, then release. Do not keep locks open in production. Simulate lost acknowledgment by discarding successful result and replaying original key. Verify with SQL:

```sql
SELECT TenantId,SUM(BalanceMinor) AS Total FROM dbo.Account GROUP BY TenantId;
SELECT TenantId,Actor,RequestId FROM dbo.Posting GROUP BY TenantId,Actor,RequestId
 HAVING COUNT(*)<>2 OR SUM(DeltaMinor)<>0;
SELECT a.TenantId,a.AccountId,a.BalanceMinor,
 CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END+COALESCE(SUM(p.DeltaMinor),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor
HAVING a.BalanceMinor<>CASE a.AccountId WHEN 1 THEN 100000 ELSE 50000 END+COALESCE(SUM(p.DeltaMinor),0);
```

Check every receipt has exactly two postings with correct account IDs and signed amounts; totals alone cannot establish financial integrity. Compare revisions to outbox coverage for this fixed fixture. Reconciliation failures block release and trigger incident handling.

### Lab I — Cache chaos, projection consistency and security

Run two API processes on different ports with the same Redis/database. Warm both L1 caches, commit transfer through A, delay relay, observe A/B display and timestamps; then process relay and observe B until L1 expires. Pause a loader after reading SQL, commit and invalidate, release loader; reproduce late fill. Switch versioned keys and prove older revision never populates newer revision key. Test a minimum-revision query by reading authoritative revision or checking a projection checkpoint; when it is behind, bypass to authority or return explicit pending. Do not use maximum allocated identity as a commit-order checkpoint (Guide 09).

Stop Redis (`docker stop ds8-redis`) in disposable lab; record errors, SQL fallback QPS and pool waits. Restart with same policy, stagger warming. The baseline deliberately has no unbounded fallback; cache failures may return 500 under provider behavior. Production implement bounded origin fallback for reads only, with concurrency limits, timeout and circuit breaker; ensure loader failures are not cached as absence. Test maxmemory eviction, malformed serialized payload, network latency, failover in separate replica topology, outbox worker crash after delete before mark, and broker redelivery if using external invalidation events. A single standalone container cannot simulate replica failover; provision a dedicated cluster/Sentinel lab for that exercise. Never run FLUSHALL or chaos experiments on shared production Redis.

Security tests: identical account IDs in tenant 1 and 2, different actors in same tenant, invalid JWT, revoked account access (extend model), user-controlled key attempts, oversized payloads, authorization before 304, authenticated requests never served by public output cache. Ensure keys contain no raw customer identifiers beyond approved pseudonymous IDs, no tokens, no PAN or secret payloads. Lab key has internal synthetic tenant/account IDs; assess production sensitivity. Use Redis ACL, TLS and network isolation; Redis logical DB numbers are not security boundaries.

### Lab J — Benchmarking and architecture enforcement

Run release build with pinned packages, fixed DB snapshot, representative key distribution (uniform and Zipf-like), equivalent DTOs, same auth path. Warm runtime and DB separately from cache. Test no cache, L1, Redis, hybrid, and failure mode; record cold and warm phases, 1/2/4 replicas, payload sizes 0.5/5/50 KiB, TTL 2/10/60 seconds. Use k6 or load generator with fixed arrival rate and report achieved rate, dropped iterations, p50/p95/p99, errors, allocation rate, GC, SQL logical reads, CPU, waits, connections, Redis memory, evictions, command latency, actual cache hit rates by layer and stale age. Include writes and invalidation traffic; never compare an authorized SQL query against an unauthorized cache hit.

For reproducible load, use an approved test JWT in environment, not script source:

```javascript
import http from 'k6/http';
import { check } from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'60s',preAllocatedVUs:30,maxVUs:100}}};
export default function(){
 const r=http.get(`${__ENV.BASE_URL}/accounts/1/display`,{headers:{Authorization:`Bearer ${__ENV.TEST_TOKEN}`}});
 check(r,{'display success':x=>x.status===200});
}
```

This intentionally hot-key smoke test is not a representative banking benchmark; extend with a seeded account distribution and distinct authorized subjects. Architecture tests: Domain references no Redis/EF/HTTP packages; Application owns read ports; command handler has no cache dependency; infrastructure implements caching decorator; composition root alone selects implementations. Example xUnit assertion in a multi-project solution:

```csharp
[Fact]
public void Domain_has_no_infrastructure_dependencies() {
 var refs=typeof(Bank.Domain.Transfer).Assembly.GetReferencedAssemblies();
 Assert.DoesNotContain(refs,r=>r.Name!.StartsWith("Microsoft.EntityFrameworkCore") ||
     r.Name.StartsWith("StackExchange.Redis") || r.Name.StartsWith("Microsoft.Extensions.Caching") || r.Name.StartsWith("Bank.Infrastructure"));
}
```

This is a template for split projects, not directly runnable against the single-project lab. Add transitive dependency checks and tests that a fake cache throwing on every call cannot change the command-side financial outcome. Build tests using real SQL/Redis containers; EF InMemory cannot reproduce locks, SQL constraints or Redis failover. Benchmark tables remain blank until measured.

### Distributed extensions to Labs C, D, F, I and J

These additional experiments are part of the ten laboratories above, not a second independent application. Use a distinct Redis namespace for custom scripts, separate from HybridCache internals. Run two instances with identical SQL/Redis configuration and different ports; use trusted test tokens. On macOS ARM use a supported remote SQL Server or an approved compatible environment; do not assume SQL Server Linux images run natively on ARM. Pin exact package/image versions and verify compatibility before use.

**Lab C extension — bounded fallback and minimum revision.** The existing DisplayCache uses HybridCache for display-only values. Add this independent service for a public synthetic product projection (no customer secrets). Register as singleton. It bounds origin concurrency per process and holds the permit until SQL work exits. It does not guarantee fleet-wide concurrency. An origin permit refusal should map to 503 with a short bounded retry policy; distinguish client cancellation. This sample is separate from HybridCache to make fallback behavior explicit.

```csharp
using Microsoft.Extensions.Caching.Distributed;
using System.Text.Json;
using Microsoft.EntityFrameworkCore;
using StackExchange.Redis;
public sealed class OriginBusy : Exception { }
public sealed class BoundedOrigin(IDbContextFactory<BankDb> factory)
{
    private readonly SemaphoreSlim gate = new(8, 8);
    public async Task<BalanceDisplay> Read(int tenant,int id,CancellationToken ct)
    {
        if (!await gate.WaitAsync(0,ct)) throw new OriginBusy();
        try {
            using var deadline=CancellationTokenSource.CreateLinkedTokenSource(ct);
            deadline.CancelAfter(TimeSpan.FromMilliseconds(300));
            await using var db=await factory.CreateDbContextAsync(deadline.Token);
            db.Database.SetCommandTimeout(1);
            var observed=DateTimeOffset.UtcNow;
            var row=await db.Accounts.AsNoTracking()
              .Where(a=>a.TenantId==tenant && a.AccountId==id)
              .Select(a=>new {a.BalanceMinor,a.Revision}).SingleAsync(deadline.Token);
            return new(row.BalanceMinor,row.Revision,observed);
        } finally { gate.Release(); }
    }
}
public sealed class VersionedDisplay(IDistributedCache l2,BoundedOrigin origin)
{
    public async Task<BalanceDisplay> Get(int tenant,int id,long minimum,CancellationToken ct)
    {
        var key=$"ds8:display:v2:{tenant}:{id}";
        BalanceDisplay? value=null;
        try {
            var bytes=await l2.GetAsync(key,ct);
            if(bytes is not null) value=JsonSerializer.Deserialize<BalanceDisplay>(bytes);
        } catch(RedisException) { /* increment cache-error counter */ }
          catch(JsonException) { /* increment invalid-payload counter */ }
        if(value is not null && value.Revision>=minimum &&
           DateTimeOffset.UtcNow-value.ObservedAt is var age &&
           age>=TimeSpan.Zero && age<=TimeSpan.FromSeconds(5)) return value;
        value=await origin.Read(tenant,id,ct);
        if(value.Revision<minimum) throw new OriginBusy(); // pending or invalid token in real API
        try {
            await l2.SetAsync(key,JsonSerializer.SerializeToUtf8Bytes(value),
              new DistributedCacheEntryOptions {AbsoluteExpirationRelativeToNow=TimeSpan.FromSeconds(5)},ct);
        } catch(RedisException) { /* record failed fill */ }
        return value;
    }
}
```

The simple fill above can overwrite newer cache data; each read checks its supplied minimum, but callers without tokens can regress. It is an intentionally weaker baseline, not the version-fenced design below. The age check is only illustrative because host clock skew is unbounded in this lab. The provider can wrap exceptions differently; verify actual exception classifications and metrics. Set Redis connection/operation timeouts and limit pending commands; a caller cancellation does not necessarily abort Redis operations. Authorization must be performed before calling either display service, and its SQL calls need their own budget. Never invoke display cache from payment authorization. A real token needs scope, incarnation, recovery epoch and authenticated ownership; test excessive minimum values and reject invalid tokens rather than allowing unlimited origin work.

**Lab D/F extension — atomic version floor and fill.** Use fixed-width 19-digit nonnegative revisions (C# `revision.ToString("D19", CultureInfo.InvariantCulture)`). Both keys use identical cluster hash tags: `ds8:{t1:a1}:floor`, `ds8:{t1:a1}:data`. The floor's lifetime must exceed any late fill, source lag and retry horizon, but eviction and failover still defeat this assumption. For the lab keep the floor without TTL, in a dedicated bounded namespace; explicitly garbage collect only after draining old loaders. This design is advisory, not authoritative.

```lua
-- invalidate.lua KEYS[1]=floor KEYS[2]=hash; ARGV[1]=revision
local floor=redis.call('GET',KEYS[1])
if not floor or floor<ARGV[1] then redis.call('SET',KEYS[1],ARGV[1]) end
local version=redis.call('HGET',KEYS[2],'v')
if version and version<ARGV[1] then redis.call('DEL',KEYS[2]) end
return 1
```

```lua
-- fill.lua KEYS[1]=floor KEYS[2]=hash; ARGV=revision,payload,ttl_ms
local ttl=tonumber(ARGV[3])
if not ttl or ttl<1 or ttl>60000 or string.len(ARGV[1])~=19 or not string.match(ARGV[1],'^%d+$') then return redis.error_reply('bad arguments') end
local floor=redis.call('GET',KEYS[1])
if not floor then return -1 end -- uninitialized: do not claim fence protection
local current=redis.call('HGET',KEYS[2],'v')
if floor>ARGV[1] or (current and current>ARGV[1]) then return 0 end
redis.call('HSET',KEYS[2],'v',ARGV[1],'payload',ARGV[2])
redis.call('PEXPIRE',KEYS[2],ttl)
return 1
```

Initialize floor only from a current primary read after establishing a new cache epoch or draining old fills; never initialize it from a delayed loader. The scripts assume immutable payload semantics at a given revision and correct key types. Production invalidation validates all inputs before mutation and handles partial script errors as uncertainty. A `-1` fill result means bypass/reinitialize through a controlled procedure. Test `invalidate(v8)`, `fill(v7)` → 0; `fill(v8)` → 1; `invalidate(v7)` → preserves v8; delete floor → next fill returns -1. If a stale floor is restored from replica state, old fills may still pass: SQL remains the authority. Relay must pass event revision to the script and mark completion only after successful script response; existing HybridCache delete worker is a baseline, not wired to this extension.

```csharp
// Separate script adapter; load script text from deployment artifact.
var db = multiplexer.GetDatabase();
var result = (long)await db.ScriptEvaluateAsync(fillScript,
    [ (RedisKey)"ds8:{t1:a1}:floor", (RedisKey)"ds8:{t1:a1}:data" ],
    [ (RedisValue)revision.ToString("D19",System.Globalization.CultureInfo.InvariantCulture),
      (RedisValue)payload, (RedisValue)5000 ]);
```

**Lab E extension — session farm.** In a separate web app register Redis distributed cache, `AddSession` and shared Data Protection keys. Configure shared application name and protect the key ring with platform-managed encryption; the example filesystem must be a protected shared volume, not a public folder. Do not let eviction of general cache keys destroy the key ring. This demo is for harmless UI preferences; concurrent session requests are non-locking and can overwrite one another. Persist important changes in SQL with rowversion checks.

```csharp
using Microsoft.AspNetCore.DataProtection;
var builder=WebApplication.CreateBuilder(args);
builder.Services.AddStackExchangeRedisCache(o=>o.Configuration=builder.Configuration.GetConnectionString("SessionRedis"));
builder.Services.AddDataProtection().SetApplicationName("BankSessionLab")
    .PersistKeysToFileSystem(new DirectoryInfo(builder.Configuration["KeyRing"]!));
builder.Services.AddSession(o=>{
    o.IdleTimeout=TimeSpan.FromMinutes(10);
    o.Cookie.HttpOnly=true;
    o.Cookie.SecurePolicy=CookieSecurePolicy.Always;
    o.Cookie.SameSite=SameSiteMode.Lax;
});
var app=builder.Build();
app.UseSession();
app.MapGet("/preference",async (HttpContext c)=>{
    await c.Session.LoadAsync(c.RequestAborted);
    return Results.Ok(c.Session.GetString("theme")??"default");
});
// Set preference from an authenticated, CSRF-protected endpoint in the full app.
app.Run();
```

Use HTTPS and a shared cookie across the two hosts; delete only the lab session key and observe default state. Simulate loss of the key ring in disposable infrastructure and observe ticket/session-cookie recovery. Never treat a session ID as proof of identity; enforce authentication and authorization independently. Test logout, session fixation, key rotation, cookie size, cross-tenant isolation and simultaneous updates. The demo does not implement login or key-ring encryption.

**Lab F extension — deterministic refresh and Bloom sizing.** Use a pure function so no wall-clock sleeps are required. Uniform random sample must be greater than zero. An early refresh request is a hint, never a replacement for the hard age gate.

```csharp
public static class RefreshPolicy
{
    public static bool ShouldRefresh(double remainingMs,double loadMs,double beta,double u)
    {
        if(!double.IsFinite(remainingMs)||!double.IsFinite(loadMs)||loadMs<=0||
            !double.IsFinite(beta)||beta<=0||!(u>0&&u<=1)) throw new ArgumentOutOfRangeException();
        return remainingMs<=-beta*loadMs*Math.Log(u);
    }
    public static (long Bits,int Hashes) BloomSize(long n,double p)
    {
        if(n<=0||!(p>0&&p<1)) throw new ArgumentOutOfRangeException();
        var m=checked((long)Math.Ceiling(-n*Math.Log(p)/Math.Pow(Math.Log(2),2)));
        return (m,Math.Max(1,checked((int)Math.Round((double)m/n*Math.Log(2)))));
    }
}
```

Use a bounded `Channel<string>` with `FullMode=Wait`, `TryWrite` for optional refresh (drop hint when false), a bounded per-key in-flight registry, and a fixed worker count. Remove deduplication entry in finally when refresh completes or enqueue fails. Workers own their scope and deadline; shutdown cancels and awaits workers. Never acknowledge a durable obligation through this lossy refresh queue. Test 1000 requests for the same key, a full queue, cancellation, refresh failure, and eviction during refresh. Compare expected refresh probability at r=200ms, d=100ms, beta=1: exp(-2)=13.5%. For one million items and 1% target Bloom false positives, about 9.59 million bits (1.14 MiB) and 7 hashes, before metadata. Use a supported Redis Bloom implementation or tested client library rather than writing a production Bloom filter from scratch.

**Lab I extension — Redis topology and fault experiments.** Use disposable Redis only. Start a primary and replica on a private Docker network; no host port exposure required for CLI experiments. The main API lab still uses its separate standalone Redis port.

```bash
docker network create ds8-net
docker run -d --name ds8-primary --network ds8-net redis:7.4 redis-server --appendonly yes
docker run -d --name ds8-replica --network ds8-net redis:7.4 redis-server --replicaof ds8-primary 6379
docker exec ds8-primary redis-cli SET ds8:probe v1
docker exec ds8-primary redis-cli INFO replication
docker exec ds8-replica redis-cli GET ds8:probe
docker network disconnect ds8-net ds8-replica
docker exec ds8-primary redis-cli SET ds8:probe v2
docker exec ds8-replica redis-cli GET ds8:probe
docker network connect ds8-net ds8-replica
docker exec ds8-primary redis-cli INFO replication
# Cleanup after observation
docker rm -f ds8-primary ds8-replica
docker network rm ds8-net
```

Expected: disconnected replica may serve v1 depending on stale-data settings; reconnect may use partial or full resync. Do not assert deterministic immediate lag without observing offsets and polling a bounded deadline. `SET` and `WAIT` must run on the same client connection for meaningful acknowledgement of preceding writes; separate redis-cli invocations are not a valid WAIT experiment. Use interactive redis-cli or a dedicated connection and record acknowledgement count. A manual promotion while old primary still accepts writes is a split-brain demonstration only; never reconnect those histories expecting automatic merge. For Sentinel use three independent Sentinel processes plus primary/replica with documented monitor configuration and quorum=2; test detection, election authorization, client rediscovery, old-primary fencing and full resync. For Cluster use at least three masters with replicas across separate failure domains for HA; use `redis-cli --cluster create` with explicit reachable node endpoints and `--cluster-replicas 1`, then `CLUSTER KEYSLOT`, `CLUSTER SHARDS`, `redis-cli -c`, `--cluster reshard` in isolated topology. Verify same-tag multi-key commands succeed and mismatched slots return CROSSSLOT. These Sentinel/Cluster deployment exercises are specifications, not complete compose manifests.

**Lab J extension — test matrix for distributed cache behavior.** Build a real-provider fixture (Testcontainers MsSql and Redis) or run the isolated environment above. Use distinct databases/namespaces and independent clients; do not share a DbContext between tasks. Test stale resurrection with explicit barriers: reader loads revision 7, writer commits 8, relay raises floor, then release reader; assert script rejects 7. For L1, warm both nodes, invalidate on A, observe B until its local TTL; no global invalidation guarantee. Repeat with Redis outage, maxmemory eviction and replica promotion; assert SQL receipts, account balances, posting identities and reconciliation are unchanged. For single-flight, instrument loader invocation counts with a barrier; overlapping requests in one instance coalesce, two instances may each load. For origin admission hold eight permits with controlled tasks, launch ninth and assert immediate refusal; ensure cancellation returns permits only after work terminates. Measure queue length and SQL pool occupancy under cache outage. Architecture tests forbid domain references to StackExchange.Redis and HybridCache, enforce only SQL command adapter can change balances, and verify no controller directly writes financial tables. A reflection test is a smoke check; also inspect project references and CI analyzers.

```javascript
// load.js: run only against isolated authenticated lab, supply a test token.
import http from 'k6/http';
import {check} from 'k6';
export const options={scenarios:{reads:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:30,maxVUs:100}},thresholds:{http_req_duration:['p(95)<250'],dropped_iterations:['count==0']}};
export default function(){
 const r=http.get(`${__ENV.BASE}/accounts/1/display`,{headers:{Authorization:`Bearer ${__ENV.TEST_TOKEN}`}});
 check(r,{'classified response':x=>[200,503].includes(x.status)});
}
```

The check above is classification only, not an availability gate. Add separate 200 goodput and 503 thresholds appropriate to each experiment. Compare warm L1/L2, cold, skewed, synchronized expiry, Redis failure, recovery, and rolling restart scenarios. Record actual hit ratios conditional by tier, source QPS, p50/p95/p99, error/timeout/rejection rate, memory, connection occupancy and exact reconciliation. Use identical offered traffic and dataset; include dropped iterations and warmup. Use BenchmarkDotNet for isolated serializer/lookup/allocation comparisons, not network SLO claims. No results are fabricated.


## 06. Enterprise scenarios

| Scenario | Decision | Acceptance evidence |
|---|---|---|
| Product catalog | Public output cache, versioned DTO | Locale/currency variants never collide; publish invalidates tag |
| Customer dashboard | Private display-only cache, observation timestamp | Tenant and owner checks precede lookup; UI labels stale balance |
| Funds authorization | No cached decisions; conditional SQL debit | Concurrent debits cannot overdraw even with Redis offline |
| Transaction history | Keyset query; cache immutable statement pages only | Revision/watermark included; no cross-user reuse |
| Fraud screening | Authoritative policy and valid-until evidence | Dependency failure cannot become approved result |
| FX rate display | Short TTL and source timestamp | Executable quote verified by ID, currency pair, amount and expiry |
| Settlement status | CQRS projection with explicit lag | Unknown is not failed; read-your-writes can bypass |
| Reference data | Versioned keys; refresh ahead if hot | Last known good only until approved hard age |
| Multi-region read | Local cache, region-specific freshness | Region failover does not authorize a duplicate transfer |
| End-of-day statements | Immutable statement generation ID | Corrected statement creates new version, prior access governed |

CQRS + cache: cache a projection only after it is applied, not solely because a write event arrived. A delete triggered before projection catches up can refill stale projection data. Publish projection-updated invalidation after projection commit or use projection revision keys. Track command-to-projection lag separately from projection-to-cache lag. If users require read-your-writes, return a committed revision in the command receipt, and require at least that revision in subsequent read. An untrusted client-supplied minimum revision must not induce unbounded waiting or arbitrary key growth.

```mermaid
sequenceDiagram
 participant C as Command
 participant W as Write SQL
 participant P as Projector
 participant R as Read model
 participant K as Cache
 C->>W: Commit business change + outbox
 W-->>C: Receipt / revision
 W->>P: Durable event delivery
 P->>R: Apply + inbox + checkpoint atomically
 R->>K: Invalidate after projection commit
 Note over K: Derived data may lag; bypass for authority
```

## 07. Performance, security and operations

### 7.1 Quantitative sizing

Let request rate be R, local hit fraction h1, distributed hit fraction h2 conditional on local miss. Combined hit fraction H = h1 + (1-h1)h2. Origin requests per second = R(1-h1)(1-h2), assuming one origin load per miss and no coalescing or refresh. With 2,000/s, h1=0.60, h2=0.75, combined hit=90%, L2 QPS=800, origin=200/s. If Redis fails and L1 remains warm, origin can jump to 800/s; if both cold, to 2,000/s. Provision admission control for the failure case, not just steady-state averages. Auth checks in Lab C are additional origin calls not eliminated by caching.

If L1 lookup is 0.1 ms, incremental L2 access 1 ms, incremental origin work 12 ms, expected sequential latency = 0.1 + 0.4×1 + 0.1×12 = 1.7 ms, excluding cache writes, serialization not included in those times, queueing and auth. No-cache comparison 12 ms under same assumptions. Mean latency does not predict p99: misses dominate the tail. At 90% hits, p95 may still lie among misses.

For 500,000 live keys at measured average 1,200 bytes including key/value overhead, base memory = 600 MB (decimal). With modeled allocator factor 1.2 and target 70% occupancy, provision ~1.03 GB primary memory (600×1.2/0.7). One replica doubles provisioned data memory; add buffers, fork headroom and system overhead separately. Measure `MEMORY USAGE` samples and `INFO memory`; RSS is not the same as used_memory. Avoid counting the same overhead twice. L1 budgets multiply by replica count: 100 MiB × 8 = 800 MiB application memory. TTL-limited live set for 1,000 distinct insertions/s and 60s lifetime is ~60,000 keys assuming no repeat/early eviction. High-cardinality filters require quotas.

Refresh-ahead load: 10,000 hot keys refreshed every 30s ≈333 origin reads/s even if nobody asks; refresh only hot entries and budget it. Stampede model: 100 concurrent same-key misses × 12 ms origin occupancy = 1.2 connection-seconds without coalescing; one loader = 0.012 connection-seconds, not a guarantee of 100× end-to-end latency improvement. A per-instance single-flight across 8 replicas can still cause 8 loads.

### 7.2 Metrics and profiling

| Metric | Interpretation | Action |
|---|---|---|
| L1/L2 hit, miss, error counters | Separate conditional and total rates | Check key cardinality and TTL |
| Origin QPS and pool waits | Cache dependency on origin | Apply bulkheads and fix queries |
| Fill duration / waiters | Stampede and slow loaders | Timeouts, coalescing, backpressure |
| Observed data age | Freshness, not just hit ratio | Reject stale or bypass as required |
| Oldest pending outbox age | Invalidation delivery lag | Investigate worker and Redis |
| Redis evicted_keys delta | Memory pressure | Sample key sizes and policy |
| Redis used_memory/RSS | Logical vs physical memory | Investigate fragmentation and buffers |
| Redis replication lag | Failover/stale read risk | Review topology and health |
| SQL logical reads and CPU | Origin efficiency | Actual execution plan, Query Store |
| Financial reconciliation mismatch | Correctness incident | Stop affected writes, investigate |

Trace cache lookup, fill and source read using ActivitySource/OpenTelemetry; avoid raw keys and high-cardinality labels. Aggregate metrics by operation, tier and outcome, not tenant or account ID. Use `INFO`, `SLOWLOG GET`, `LATENCY DOCTOR` when supported and authorized, and incremental `SCAN` for sampled diagnostics, not `KEYS *` in production. SQL Server use actual execution plans and `SET STATISTICS IO,TIME ON` for origin query; Query Store for regressions. Measure warm vs cold database cache without clearing shared production buffer pools.

### 7.3 Benchmark recording sheet

| Variant | p50/p95/p99 | achieved RPS | SQL QPS | CPU/GC | Redis memory | stale age | errors |
|---|---|---|---|---|---|---|---|
| No cache | TBD | TBD | TBD | TBD | N/A | TBD | TBD |
| IMemoryCache | TBD | TBD | TBD | TBD | N/A | TBD | TBD |
| Redis cache-aside | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| HybridCache | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Redis unavailable | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Cold restart / avalanche | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Write-heavy invalidation | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

Define sample size, load duration, warmup, environment, versions and confidence intervals. Measure absolute origin load as well as hit percentage. A high hit ratio on cheap requests may not reduce the expensive workload. Report financial correctness separately as a hard gate.

### 7.4 Operational runbooks

| Trigger | First action | Recovery verification |
|---|---|---|
| Redis unavailable | Open cache circuit; cap origin concurrency; shed noncritical reads | Origin stable, cache reconnect and gradual warming |
| Memory eviction surge | Inspect key sizes/cardinality and maxmemory policy | Evictions and miss load return within budget |
| Hot key | Identify operation via sampled telemetry; enable bounded coalescing | Reduced origin load, no stale breach |
| Outbox lag | Inspect pending age, lease failures and dependency health | Drain backlog; verify sample revisions |
| Stale balance complaints | Bypass cache for affected display and compare authority | Restore freshness, verify no financial misuse |
| Tenant leak | Disable affected cache path, contain access, preserve evidence | Isolation tests, incident review, credential response |
| Redis failover | Confirm topology and reconnect; expect lost cache entries | Warm safely, compare SQL authority |
| Financial mismatch | Stop affected mutation path, preserve receipts and journal | Authorized reconciliation and correction only |

Illustrative SLO candidates: 99.9% eligible display requests successful within agreed latency, 99% observed age below 10s under normal load, outbox oldest pending <5s under normal load, zero accepted overdrafts or tenant leaks. These are proposals, not measured promises. Define separate error budgets; correctness failures are not ordinary latency error-budget consumption. Retention of sent outbox rows requires approved cleanup and replay needs. Keep receipts according to business idempotency policy, not cache TTL.

### 7.5 Security and deployment

Use TLS, managed identity where supported, secret rotation, scoped Redis ACLs and network segmentation. Avoid sensitive payloads even with encryption; shared caches have larger blast radius than per-request memory. Treat serialization as untrusted data: explicit types, payload limits, no arbitrary type activation, schema migration strategy. Validate key lengths and dimensions, canonicalize with unambiguous encoding, use keyed HMAC for identifiers if necessary (not a substitute for authorization). Protect diagnostics, backups, dumps and persistence files. Azure Managed Redis is a candidate for Azure deployment; verify current SKU availability, networking, clustering and migration guidance rather than assuming compatibility with every Redis command or module. Separate production and test environments, and cache-only versus durable workloads. Deploy namespace changes with rolling compatibility and budget simultaneous old/new keyspace memory. Never use a global flush as a routine migration.

### Distributed capacity and consistency models

| Calculation | Example and interpretation |
|---|---|
| Tier hit rate | L1=80%, conditional L2=90% → total hit 98%, origin miss 2% |
| Origin load | 10,000 reads/s × 0.02 = 200/s, plus authorization and refresh |
| L2 outage | L1 still 80% → 2,000 origin reads/s; cold L1 → 10,000/s |
| Required admission | 8 permits/node × 10 nodes = 80 concurrent, not a global 8 |
| Little's Law | 200 reads/s × 0.04 s = 8 average concurrent origin calls |
| Mean latency | 0.8×0.2 + 0.18×2 + 0.02×35 = 1.22 ms, assuming full-path conditional means |
| Tail latency | 2% origin misses can dominate p99; cannot compute p99 by weighted percentiles |
| Near-cache memory | 100k entries × 2 KiB × 10 nodes ≈ 1.91 GiB payload only |
| Redis memory | 1M entries × 600 B = 600 MB payload; add measured key/allocator overhead and headroom |
| Replication bandwidth | 5k updates/s × 800 B × 2 replicas = 8 MB/s payload |
| Expiry burst | 60k keys expiring in 1 s → 60k potential loads; uniform 20 s jitter ≈ 3k/s mean |
| Single-flight | 100 concurrent requests on 10 nodes → up to 10 overlapping loaders for one key, not one globally |
| Hot key | 40% of 20k QPS = 8k/s on one slot owner |
| Bloom memory | n=1M, p=.01 → ~9.59M bits and 7 hashes |
| Refresh probability | r=200ms, d=100ms, beta=1 → 13.5% |
| Invalidation backlog | 500/s × 120s outage = 60k; restored 800/s drains in 200s if arrivals continue |
| Session memory | 200k sessions × 2 KiB ≈ 391 MiB payload; include TTL and peak churn |
| Stale exposure | 2k reads/s × 5s invalidation delay = up to 10k reads in that window, not all stale necessarily |

A single cache hit rate is insufficient. Report `L1 hits / eligible lookups`, `L2 hits / L1 misses`, and origin loads including refresh, negative lookup, authorization and retries. Monitor invalidation age from SQL commit to applied revision, oldest pending event, local stale observations, fence loss, Redis command p99, client pending work, replication offsets, connection failures, rejected connections, memory, evictions, expired keys, Lua duration, session load failure and origin admission refusal. Bound label cardinality: no account IDs or raw keys in metric labels. Trace cache result categories and origin durations; never log payloads or credentials. Define cache SLO separately from financial correctness. Cache loss may reduce read availability but must not silently authorize a debit.

### Distributed incident playbooks

| Incident | Immediate action | Evidence before recovery |
|---|---|---|
| Redis total outage | Shed optional reads; cap fallback; keep writes independent | SQL capacity, receipt reconciliation, controlled warmup |
| L1 stale after invalidation | Bypass/clear affected namespace; lower TTL only after measuring | Two-node observed revisions and source identity |
| Redis failover loses floor | Disable version claims; rotate epoch, rebuild from primary | Fresh floors, no old loaders, controlled routing |
| Hot slot | Isolate offending workload, reduce payload, enable safe near-cache | Per-slot QPS and p99, no invariant changes |
| Session loss | Reauthenticate or reconstruct preferences; fail closed for sensitive actions | Key ring, identity validity, no workflow loss |
| Stampede during deployment | Stagger rollout and warmup; preserve origin permits | Origin QPS, queue, p99 and rejection recovery |
| Memory pressure | Separate workload, inspect big keys/fragmentation, adjust policy | Measured RSS headroom incl. fork buffers |
| Poisoned cache payload | Bypass namespace, revoke writer, inspect source and audit | Verified serializer, scoped credentials and epoch |


## 08. Best practices and anti-patterns

| Anti-pattern | Corrective practice |
|---|---|
| Cache everything | Select based on repeated expensive work |
| Cache is source of truth for money | SQL atomic invariants |
| Use cached available funds for approval | Conditional debit at authority |
| Cache authorization without revocation design | Authoritative policy or explicit approved contract |
| Tenant omitted from key | Trusted tenant scope in every lookup |
| User-provided raw key | Canonical bounded server-generated key |
| Cache tracked EF entities | Immutable projection DTOs |
| Capture scoped DbContext in shared factory | Factory-owned context |
| Assume GetOrCreate is single-flight | Measure and use explicit coalescing |
| Assume HybridCache coordinates all servers | Account for per-process coordination |
| Assume tag invalidation deletes all bytes | Logical invalidation semantics |
| Assume remove clears all L1s | Bound local TTL or explicit broadcast |
| Infinite TTL for mutable values | Absolute freshness policy |
| Sliding expiration alone | Absolute maximum age |
| Identical expirations for millions of keys | TTL jitter and staged warming |
| Delete before transaction commit | Commit then durable invalidation |
| Assume delete after commit prevents all races | Versioned keys or authoritative bypass |
| Mark outbox sent before cache operation | Retryable delivery and lease checks |
| Treat Redis lock as financial lock | SQL invariants, fencing at protected resource |
| Release lease without owner check | Atomic compare-and-delete |
| Cache timeout as not-found | Separate error from absence |
| Bloom filter as definitive authorization | Verify authoritative state |
| Write-behind financial postings | Durable ACID before acknowledgement |
| Unlimited origin fallback | Bulkhead, admission, circuit breaker |
| Cache unbounded query permutations | Allowlist and key quotas |
| Use Redis DB number as tenant boundary | ACL/network and explicit isolation |
| Public cache for authenticated balance | no-store, authorization before lookup |
| ETag from incomplete representation | Strong validator covering entire representation |
| Retry all cache operations indefinitely | Bounded budgets and backoff |
| Use KEYS or FLUSHALL on production | Sampled SCAN and namespace rollouts |
| Treat replicas as synchronous | Test failover and stale reads |
| Tune cache before SQL profiling | Measure origin first |
| Benchmark only warm hits | Cold, mixed, failure and write workloads |
| Confuse cache TTL with receipt retention | Independent durable idempotency policy |

### Additional distributed anti-patterns

| Anti-pattern | Correction |
|---|---|
| Treat Redis Sentinel as consensus-backed financial state | Keep durable financial authority in SQL |
| Use WAIT as a guarantee against every failover loss | Document exact acknowledgement and promotion semantics |
| Assume HybridCache coalesces across hosts | Per-instance coalescing plus origin budget |
| Use Pub/Sub as durable invalidation history | Durable outbox and repair sweep |
| Compare 64-bit revision with Lua tonumber | Fixed-width strings or safe integer encoding |
| Reinitialize missing floor from old loader | New epoch and authoritative initialization |
| Use allkeys eviction for session key ring | Separate durable protected key storage |
| Use one hash tag for entire fleet | Co-locate only required atomic key groups |
| Confuse sliding TTL with maximum source age | Absolute hard-age policy |
| Retry every failed Redis operation | Bounded retry budget and classification |
| Assume Redis transaction rolls back runtime error | Validate before mutation and reconcile partial effects |
| Use Bloom negative to deny payments | Authoritative lookup for financial decisions |
| Increase shard count to fix one hot key | Redesign access distribution, not financial ownership |
| Count rejected reads as successful goodput | Separate availability and overload metrics |


## 09. Testing and validation

| ID | Test | Expected evidence |
|---|---|---|
| T01 | Cold load | Same DTO as SQL projection |
| T02 | Warm hit | Correct DTO; reduced projection SQL calls |
| T03 | Absolute TTL | Entry eventually expires |
| T04 | Sliding plus absolute | Hot reads cannot extend beyond absolute cap |
| T05 | Single-instance coalescing | One overlapping loader per key |
| T06 | Two-instance coalescing | No global single-flight assumption |
| T07 | One waiter cancels | Remaining caller behavior verified |
| T08 | All waiters cancel | Loader cancellation observed, no leaked scope |
| T09 | Loader throws | Error not cached as absence |
| T10 | Negative caching | Only authoritative absence retained |
| T11 | Create after negative | Invalidate absence or respect short TTL |
| T12 | Stale fill race | Reproduce and document age; versioned fix |
| T13 | Remote L1 invalidation | Other replica may retain old entry until expiry |
| T14 | Outbox crash after commit | Pending event remains discoverable |
| T15 | Crash after delete | Duplicate delete safe |
| T16 | Expired lease | Stale token cannot mark newer claim sent |
| T17 | Redis outage | Bounded failure/fallback, no unbounded SQL flood |
| T18 | Eviction | Correct refill, authority unchanged |
| T19 | Failover | Lost cache entries do not change financial state |
| T20 | Hot key | Bounded fill concurrency |
| T21 | Avalanche | Staged warming and load protection |
| T22 | Malformed cache payload | Safe error or bounded regeneration |
| T23 | Schema rollout | Old/new DTO contracts isolated |
| T24 | Tenant same account ID | No collision or disclosure |
| T25 | Same tenant other owner | Not found/denied before cache |
| T26 | Invalid token | 401, no protected content |
| T27 | Privileged fields in request | No mass assignment |
| T28 | Public output cache | No authenticated account content |
| T29 | Conditional GET | Correct 304, no body, authorization preserved |
| T30 | Competing debits | At most one accepted when funds insufficient |
| T31 | Redis down during debit | Financial command independent of cache |
| T32 | Fault after debit | Complete SQL rollback |
| T33 | Duplicate request | One receipt and posting pair |
| T34 | Same key changed amount | Conflict, original unchanged |
| T35 | Lost acknowledgement | Original key replay resolves outcome |
| T36 | Projection behind | Minimum revision contract respected |
| T37 | Bloom filter stale | No false rejection of authoritative account |
| T38 | Lease holder pause | Cannot delete successor lease |
| T39 | Architecture references | Domain independent of cache provider |
| T40 | Load test | Recorded percentiles, QPS, resource usage |
| T41 | Reconciliation | Per-account and per-receipt consistency |
| T42 | Sensitive logging | No secrets, tokens or payload disclosure |

Testing layers: pure unit tests for keys and age policy (inject TimeProvider); serializer golden fixtures; integration tests against actual Redis and SQL; HTTP tests with WebApplicationFactory and test auth; multi-process tests for remote L1; deterministic barriers for races; chaos only in isolated environments with stop criteria. For property-style testing generate random tenant/account pairs and assert canonical keys cannot collide; generate valid random transfer sequences and compare SQL state to an independent in-memory ledger oracle, including duplicate and rejected commands. Seed generator and save minimal counterexamples. Never test correctness solely by checking aggregate total. For performance regression compare equivalent workloads with tolerances approved by owners, not arbitrary universal thresholds.

### Distributed verification extensions

| ID | Controlled experiment | Required evidence |
|---|---|---|
| DS01 | Two nodes share L2, warm independent L1 | Both values and observed versions recorded |
| DS02 | Invalidate on one node | Remote L1 may remain; hard policy not violated |
| DS03 | Pause old reader before fill | Version floor rejects obsolete revision |
| DS04 | Out-of-order invalidation | Floor never regresses while retained |
| DS05 | Evict floor | Fill refuses uninitialized cache |
| DS06 | Restore stale replica | No claim of monotonicity without new epoch |
| DS07 | Redis partition before SQL debit | SQL outcome independent of cache |
| DS08 | Redis failure after SQL commit | Receipt and postings survive; relay pending |
| DS09 | Concurrent duplicate financial request | One receipt, exactly two signed postings |
| DS10 | Cancel shared loader waiter | Other waiter semantics preserved |
| DS11 | Exhaust origin permits | Bounded rejection, no SQL queue explosion |
| DS12 | Cancel SQL query | Permit released after work exits |
| DS13 | Invalid minimum version | Reject scope/epoch mismatch or bounded pending |
| DS14 | Negative cache then create entity | Invalidate or expire; exact authority remains |
| DS15 | Incomplete Bloom rebuild | Bypass filter for uncertain generation |
| DS16 | Redis Cluster slot mismatch | CROSSSLOT classified; no unsafe fallback |
| DS17 | WATCH/condition conflict | No partial semantic success, bounded retry |
| DS18 | Session concurrent preference update | Document lost-update behavior |
| DS19 | Session store unavailable | Reauth/default; no payment state loss |
| DS20 | Shared key rotation | Approved cookies validate across hosts |
| DS21 | Rolling restart | Cold-cache load bounded |
| DS22 | Expiry avalanche | Origin budget maintained |
| DS23 | Cache serialization migration | Old/new readers tested; distinct schema keys |
| DS24 | Tenant-key collision attempts | No cross-tenant disclosure |
| DS25 | Fault after debit before credit | Transaction rollback and no invalidation event |
| DS26 | Lost HTTP response after commit | Same request resolves to same receipt |
| DS27 | Architecture dependency scan | Domain cannot use cache authority |
| DS28 | Soak with Redis maxmemory | No unbounded memory or pending work |


## 10. Production readiness checklist

- [ ] Authority and data ownership documented.
- [ ] Cache eligibility per operation approved.
- [ ] Financial commands never rely on cached balances.
- [ ] Freshness contract and observation timestamp defined.
- [ ] Tenant and authorization dimensions verified.
- [ ] Keys canonical, bounded and versioned.
- [ ] DTO serialization compatibility tested.
- [ ] Sensitive data classification approved.
- [ ] TLS, ACLs and credential rotation configured.
- [ ] Absolute TTL and optional sliding cap chosen.
- [ ] Memory budget and eviction policy measured.
- [ ] L1 memory multiplied across replicas.
- [ ] Remote L1 invalidation limitation accepted.
- [ ] Stampede and hot-key tests completed.
- [ ] Negative caching distinguishes error and absence.
- [ ] Stale-fill race mitigated or accepted explicitly.
- [ ] Outbox committed with business mutation.
- [ ] Lease ownership and duplicate delivery tested.
- [ ] Outbox retry, quarantine and retention defined.
- [ ] Projection consistency contract documented.
- [ ] Redis outage behavior bounded.
- [ ] Origin capacity and pool limits tested.
- [ ] Failover and cold restart exercises completed.
- [ ] No unsafe global cache flush in deployment.
- [ ] HTTP caching excludes protected data.
- [ ] ETag semantics and conditional authorization tested.
- [ ] Cancellation and scope ownership verified.
- [ ] Architecture dependency tests enforced.
- [ ] SQL concurrency and rollback tests passed.
- [ ] Durable receipt replay verified.
- [ ] Reconciliation and incident runbooks exercised.
- [ ] Benchmark results recorded and reviewed.
- [ ] SLOs and alert thresholds approved.
- [ ] Rollback, namespace migration and security review complete.

### Distributed release gates

- [ ] Separate disposable cache, session and coordination workloads where their failure policies differ.
- [ ] Validate all cluster multi-key operations use the intended hash slots.
- [ ] Test Sentinel/Cluster failover, client reconnect and stale near-cache eviction.
- [ ] Document cache recovery epoch and version-floor initialization.
- [ ] Verify source revision covers all fields in each derived representation.
- [ ] Verify version-token tenant, entity and incarnation scope.
- [ ] Bound origin concurrency across deployment surge replicas.
- [ ] Define Redis command timeouts and pending work limit.
- [ ] Measure cold-start, expiry storm, outage and recovery goodput.
- [ ] Protect shared Data Protection keys independently from ephemeral cache.
- [ ] Record session loss and concurrent update policies.
- [ ] Test Bloom filter completeness/rebuild and negative cache invalidation.
- [ ] Set explicit soft/hard age and stale-if-error contracts.
- [ ] Independently reconcile all financial effects after chaos experiments.


## 11. Architecture Decision Record

**ADR-DS-008 — Distributed caches are derived state with explicit consistency and admission contracts.** Status: proposed. Owners: application architecture, platform, security, financial control. Context: multiple API replicas, Redis replication and sharding, costly read models, strict financial invariants and variable network conditions. Alternatives: no application cache (simplest semantics but higher origin load), L1 only (fast but isolated), L2 only (shared but network dependent), L1/L2 (lower latency but coherence complexity), write-behind (risk of lost acknowledged changes), consensus-backed state (stronger control guarantees at higher coordination cost). Decision: choose per representation; SQL remains financial authority. HybridCache for approved reusable reads; use short L1 expiry, shared L2, durable invalidation intent, explicit revision tokens when necessary and bounded origin fallback. Custom version-floor scripts are an optional derived-state optimization, not a correctness boundary. Use separate Redis workloads for incompatible eviction/durability policies. Redis leases are advisory; enforce financial fencing in SQL. Session preferences may be ephemeral, durable workflows may not. No caching of financial authorization decisions. Adopt measured per-tier budgets and explicit outage policy. Consequences: additional SQL and cache instrumentation, stale windows, cache rebuild and key governance; lower repeated origin work where measured. Review on material hit-rate regression, security boundary change, new hard freshness requirement, regional failover, or workload growth beyond capacity. Rollback: disable cache reads/fills by feature flag while retaining origin admission and durable financial processing; progressively warm a new namespace after verifying primary state. Evidence: approved threat model, real-provider tests, measured load/fault results and independent reconciliation.

**ADR template:** ID/title; status; context and invariants; constraints; options and trade-offs; decision; consistency/failure contract; security; capacity; migration and rollback; validation evidence; owners and review trigger.

## 12. Official references

Microsoft documentation researched for this guide:

1. [Cache-Aside pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cache-aside)
2. [Caching guidance](https://learn.microsoft.com/en-us/azure/architecture/best-practices/caching)
3. [HybridCache in ASP.NET Core 10](https://learn.microsoft.com/aspnet/core/performance/caching/hybrid?view=aspnetcore-10.0)
4. [In-memory caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/memory?view=aspnetcore-10.0)
5. [Distributed caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/distributed?view=aspnetcore-10.0)
6. [Output caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/output?view=aspnetcore-10.0)
7. [Response caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/response?view=aspnetcore-10.0)
8. [Response caching middleware](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/middleware?view=aspnetcore-10.0)
9. [Caching in .NET](https://learn.microsoft.com/dotnet/core/extensions/caching)
10. [No-caching antipattern](https://learn.microsoft.com/en-us/azure/architecture/antipatterns/no-caching/)
11. [Event-driven cache updates](https://learn.microsoft.com/en-us/azure/architecture/databases/architecture/event-driven-cache-updates-azure-managed-redis-cosmos-db)
12. [ASP.NET Core caching overview](https://learn.microsoft.com/aspnet/core/performance/caching/overview)

Additional official reading (links not individually live-verified in this session):

13. [Azure Managed Redis overview](https://learn.microsoft.com/en-us/azure/redis/overview)
14. [EF Core DbContext configuration](https://learn.microsoft.com/en-us/ef/core/dbcontext-configuration/)
15. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
16. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
17. [EF Core concurrency](https://learn.microsoft.com/en-us/ef/core/saving/concurrency)
18. [EF Core connection resiliency](https://learn.microsoft.com/en-us/ef/core/miscellaneous/connection-resiliency)
19. [SQL Server transaction locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
20. [SQL Server Query Store](https://learn.microsoft.com/en-us/sql/relational-databases/performance/monitoring-performance-by-using-the-query-store)
21. [CQRS pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cqrs)
22. [Materialized View pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/materialized-view)
23. [Circuit Breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
24. [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
25. [Resource-based authorization](https://learn.microsoft.com/en-us/aspnet/core/security/authorization/resourcebased?view=aspnetcore-10.0)
26. [Distributed tracing in .NET](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/distributed-tracing)
27. [SQL Server memory management architecture](https://learn.microsoft.com/en-us/sql/relational-databases/memory-management-architecture-guide)

Redis and protocol references for further verification:

- [Redis eviction](https://redis.io/docs/latest/develop/reference/eviction/)
- [Redis persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/)
- [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
- [Redis Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
- [Redis distributed locks](https://redis.io/docs/latest/develop/clients/patterns/distributed-locks/)
- [Redis Bloom filter](https://redis.io/docs/latest/develop/data-types/probabilistic/bloom-filter/)
- [HTTP semantics RFC 9110](https://www.rfc-editor.org/rfc/rfc9110)
- [HTTP caching RFC 9111](https://www.rfc-editor.org/rfc/rfc9111)

**Validation status:** Markdown structure and fence pairing checked programmatically. C# compilation, SQL execution, Redis runtime tests, Mermaid rendering, failover and benchmarks not performed; runtime tools unavailable in authoring environment. The lab is illustrative, with fixed accounts and ownership, no real identity provider configuration, no full accounting or broker deployment, and no implemented bounded origin fallback or production poison-event quarantine. The SQL worker and HTTP code require integration testing before use. All performance calculations are modeled, not measured.

### Distributed additions (official technical references)

Selected Microsoft and Redis pages below were retrieved during authoring; the remaining URLs are further reading, not individually verified. Pin product versions before applying examples.

- [Microsoft: HybridCache .NET 10](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/hybrid?view=aspnetcore-10.0) — instance-local coalescing and invalidation scope.
- [Microsoft: distributed caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/distributed?view=aspnetcore-10.0)
- [Microsoft: session state](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/app-state)
- [Microsoft: caching overview](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/overview)
- [Microsoft: Data Protection configuration](https://learn.microsoft.com/en-us/aspnet/core/security/data-protection/configuration/overview)
- [Microsoft: cache-aside pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/cache-aside)
- [Microsoft: bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
- [Redis: eviction](https://redis.io/docs/latest/reference/eviction/)
- [Redis: persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/)
- [Redis: replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
- [Redis: client-side caching](https://redis.io/docs/latest/develop/clients/client-side-caching/)
- [Redis: client handling](https://redis.io/docs/latest/develop/reference/clients/)
- [Redis: Sentinel](https://redis.io/docs/latest/operate/oss_and_stack/management/sentinel/)
- [Redis: Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
- [Redis: transactions](https://redis.io/docs/latest/develop/using-commands/transactions/)
- [Redis: Lua scripting](https://redis.io/docs/latest/develop/programmability/eval-intro/)
- [Redis: Bloom filters](https://redis.io/docs/latest/develop/data-types/probabilistic/bloom-filter/)
- [Redis: WAIT](https://redis.io/docs/latest/commands/wait/)
- [Redis: WAITAOF](https://redis.io/docs/latest/commands/waitaof/)
- [StackExchange.Redis documentation](https://stackexchange.github.io/StackExchange.Redis/)
- [RFC 9111 HTTP caching](https://www.rfc-editor.org/rfc/rfc9111)
- [RFC 5861 stale cache controls](https://www.rfc-editor.org/rfc/rfc5861)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6 documentation](https://grafana.com/docs/k6/latest/)

**Verification status:** structural checks only. The adapted core, standalone extensions and proposed tests require project assembly, test identity configuration, package resolution and live execution. No production-grade Sentinel/Cluster topology, complete versioned relay integration, hard cross-host freshness guarantee, real payment rail, or full general ledger is supplied. The existing display endpoint's SQL ownership check is deliberately retained; it also consumes capacity and needs independent admission in a production design. All performance numbers are illustrative.
