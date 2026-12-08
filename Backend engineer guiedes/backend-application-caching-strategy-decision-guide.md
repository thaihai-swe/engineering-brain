# Guide 13 — Application Caching Strategy Decision Guide

**Phase 02 · Backend Engineering Handbook** | Proposed engineering standard | .NET 10 / C# 14 / EF Core 10 / SQL Server 2022 (compatibility 160) / Redis

**Purpose:** Choose, implement and operate caches without confusing acceleration with authority. The examples use synthetic Singapore-dollar banking data. No benchmark numbers are measured; execute the labs before approving deployment. Redis is disposable in the baseline, SQL Server is authoritative. See [Guide 07](backend-application-data-access-patterns-decision-guide.md), [Guide 08](backend-application-transaction-management-decision-guide.md), [Guide 09](backend-cqrs-command-processing-decision-guide.md), [Guide 10](backend-domain-events-event-sourcing-decision-guide.md) and [Guide 12](backend-exception-handling-error-contracts-decision-guide.md).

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
dotnet new web -n CacheLab -f net10.0
cd CacheLab
dotnet add package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add package Microsoft.Extensions.Caching.Hybrid --version '10.*'
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.*'
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer --version '10.*'
dotnet restore --use-lock-file
docker run --rm --name cache-lab-redis -p 127.0.0.1:6379:6379 redis:7.4 redis-server --maxmemory 128mb --maxmemory-policy allkeys-lfu
```

Use approved pinned image digests and TLS/ACLs in production. Configure `ConnectionStrings__Bank`, `ConnectionStrings__Redis`, `Auth__Authority`, `Auth__Audience` via environment/secret store; no real credentials in source. Use a test issuer with validated tenant and subject claims. SQL scripts are fresh-database scripts, not idempotent migrations.

```sql
CREATE DATABASE CacheDecisionLab;
GO
ALTER DATABASE CacheDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE CacheDecisionLab;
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
builder.Services.AddStackExchangeRedisCache(o => { o.Configuration=redis; o.InstanceName="cachelab:"; });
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
    public static string Key(int tenant,int id)=>$"bank:lab:v1:t:{tenant}:a:{id}:display";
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
  SELECT TOP(1) * FROM dbo.CacheOutbox WITH(UPDLOCK,READPAST,ROWLOCK,READCOMMITTEDLOCK)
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

To prevent stale resurrection after invalidation, retain a separate minimum-revision tombstone and compare it during fill; delete payload only, not the tombstone. Tombstone retention must exceed maximum in-flight loader duration and stale source window. Eviction/failover can still erase tombstones. For correctness-critical reads use SQL. Lease acquisition: `SET bank:lab:lock:<key> <random-token> NX PX 5000`. Release script:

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

Stop Redis (`docker stop cache-lab-redis`) in disposable lab; record errors, SQL fallback QPS and pool waits. Restart with same policy, stagger warming. The baseline deliberately has no unbounded fallback; cache failures may return 500 under provider behavior. Production implement bounded origin fallback for reads only, with concurrency limits, timeout and circuit breaker; ensure loader failures are not cached as absence. Test maxmemory eviction, malformed serialized payload, network latency, failover in separate replica topology, outbox worker crash after delete before mark, and broker redelivery if using external invalidation events. A single standalone container cannot simulate replica failover; provision a dedicated cluster/Sentinel lab for that exercise. Never run FLUSHALL or chaos experiments on shared production Redis.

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

## 11. Architecture Decision Record

**ADR-BE-013 — Selective application caching**

Status: proposed. Context: repeated expensive read projections, multiple ASP.NET Core replicas, strict payment invariants, shared SQL Server authority. Decision: start with direct indexed reads; introduce HybridCache backed by Redis for approved read-only DTOs, use short absolute L1/L2 TTLs, versioned key namespaces, authorization before lookup and transactional outbox invalidation for mutable representations. Use public output caching only for genuinely public endpoints. Use direct authoritative SQL for financial mutations and security-sensitive checks. Redis is disposable and cache errors must not create business facts. No write-behind for financial state. No distributed lease as sole correctness boundary.

Alternatives: no cache (preferred if origin meets SLO); process-local only (simple but no shared reuse); Redis only (shared but network overhead); synchronous write-through (dual-write failure); strongly coordinated cache (additional complexity; consider authority instead). Consequences: lower potential read load, added memory/network cost, stale windows, operational burden and schema evolution obligations. The lab chooses 2s L1 / 10s L2, fixed ownership, SGD minor units and one SQL database; these are educational defaults, not enterprise-wide approval. Revisit after measured load, stale-age breaches, topology changes, regulatory requirements or repeated invalidation incidents. Roll back by disabling cache path with origin admission limits and preserving SQL/outbox truth.

**ADR template:** context; decision drivers; authoritative source; eligibility and freshness; alternatives and measured evidence; keys and security; invalidation and failure semantics; capacity; tests; migration and rollback; ownership and approval; review date.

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
