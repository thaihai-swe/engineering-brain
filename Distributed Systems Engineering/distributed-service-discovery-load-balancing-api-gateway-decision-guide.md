# Guide 09 — Distributed Service Discovery, Load Balancing & API Gateway Decision Guide

**Phase 03 · Distributed Systems Engineering Handbook** | C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 compatibility 160 / Redis | Proposed engineering standard

Builds on [network protocols](distributed-communication-network-protocols-decision-guide.md), [replication](distributed-data-replication-consistency-decision-guide.md), [coordination](distributed-consensus-coordination-decision-guide.md), [Saga](distributed-transactions-saga-patterns-decision-guide.md), [sharding](distributed-data-partitioning-sharding-decision-guide.md), [caching](distributed-caching-state-management-decision-guide.md), [backend resilience](backend-performance-resilience-decision-guide.md) and [backend security](backend-application-security-decision-guide.md). The lab deliberately uses a single authoritative SQL database behind two API processes, a YARP gateway, synthetic SGD minor units and loopback-only endpoints. Product configurations outside the core are independent exercises. No runtime or benchmark results are claimed. Resolve and lock compatible package versions; never use these local configurations as public production ingress.

## 01. Core principles and mental models

Service discovery answers **where can I reach an instance?** Load balancing answers **which eligible instance should receive this unit of work?** A gateway answers **which externally visible contract and policy applies?** None answers **which database owner is allowed to commit this payment?** A healthy server is not necessarily authorized to write. Build the architecture from these independent decisions.

| Concern | Unit | Authority | Failure behavior |
|---|---|---|---|
| Discovery | Endpoint set | Registry/control plane | Stale or missing membership |
| Routing | Request/connection | Data-plane policy | Wrong route, no route |
| Health | Instance capability | Probe plus observed results | False positive/negative |
| Admission | Resource budget | Local/global limiter | Explicit rejection or queue |
| Identity | Caller/workload | Trusted issuer and policy | Fail closed |
| Financial authority | Account/ledger | Transactional owner and epoch | Fail closed or unknown outcome |
| Release | Version cohort | Deployment controller | Halt, drain, rollback code |

```mermaid
flowchart TD
 C[Customer] --> E[Global ingress and WAF]
 E --> G[Regional gateway and API policy]
 G --> A[API replica A]
 G --> B[API replica B]
 D[Discovery control plane] -. endpoint snapshots .-> G
 A --> S[Authoritative SQL transaction]
 B --> S
 A --> R[Redis derived catalog]
 B --> R
 S --> O[Durable outbox]
 O --> W[Settlement worker]
 S --> Q[Independent reconciliation]
```

North-south traffic crosses the system edge; east-west traffic traverses internal services. Edge authentication does not eliminate downstream authorization. Design for independently failing registry, DNS, proxies, backend processes, certificate authorities, database, network links and deployment controller. A gateway is not a business workflow orchestrator; aggregating two responses is not a distributed transaction. Distinguish desired state, observed state and data-plane applied state. A config write being acknowledged does not prove every proxy uses that version.

An endpoint may be reachable but overloaded; ready but wrong version; authorized for reads but not writes; alive but unable to reach its database; or terminating while existing streams still run. Route eligibility is operation-specific. Separate liveness (restart needed?) from readiness (accept new requests?) and startup (initialization finished?). Do not use every downstream dependency as a liveness check: a shared SQL outage could restart every API and amplify failure.

## 02. Architecture and internal mechanisms

### 2.1 Discovery lifecycle and consistency

Registration includes stable service identity, unique instance identity, addresses, port, protocol, zone, version, capabilities and lease/health state. Endpoints are ephemeral; service names are stable. Use authenticated registrars; do not let arbitrary workloads register as payment authority. Deregistration is best effort; expiry and health checks clean up abandoned records. Registry snapshots must have revision, validation, expiry policy and atomic replacement. A control plane may fail while the data plane continues using last-known-good routes for an approved bounded period. Security revocation and financial owner changes require stricter treatment than optional catalog routes.

```mermaid
sequenceDiagram
 participant I as Instance
 participant R as Registry
 participant P as Proxy
 participant C as Client
 I->>R: Register identity and endpoint
 R->>P: Snapshot revision 17
 P->>I: Active readiness probe
 C->>P: Request
 P->>I: Forward if eligible
 I->>R: Mark draining
 R->>P: Revision 18 removes endpoint
 Note over P,I: Existing streams may remain
 I->>I: Finish or terminate at deadline
```

Client-side discovery: library resolves service and chooses endpoint, useful for gRPC channels and shard-aware clients. It duplicates policy in SDKs and may have uneven adoption. Server-side discovery: stable VIP or proxy resolves endpoints and selects backends, centralizes controls but adds hops and a critical data plane. DNS discovery uses A/AAAA or SRV records, resolver caches, negative caching and TTL. DNS TTL is not a guaranteed cutover deadline: OS/JVM/application caches, connection pools and existing TCP sessions can outlive changes. SRV carries port, priority and weight only if client supports it. Do not treat DNS responses as credentials. Avoid registering pod IPs in long-lived client configuration without a discovery refresh mechanism.

Consul combines service catalog, checks and DNS/API discovery; use ACLs, TLS, scoped service identity and blocking queries with index tracking. Consul Raft governs control state, not every proxied request. etcd provides ordered key-value transactions, leases and watches; build registration under scoped keys and use a revisioned list/watch loop, re-list after compaction or reset. A lease expiry is not proof the instance stopped executing. Neither registry should become the per-request database for financial authorization.

### 2.2 Kubernetes discovery

A ClusterIP Service supplies a stable virtual address and DNS name; selectors lead controllers to EndpointSlices. Data-plane implementations may use iptables, IPVS or eBPF; do not assume request-level balancing from a connection-level Service. NodePort exposes a node port; LoadBalancer requests provider integration; ExternalName is DNS indirection without normal proxying. A headless Service (`clusterIP: None`) exposes endpoint addresses through DNS, useful for direct client selection and StatefulSets. Readiness, `serving` and `terminating` conditions have different meanings; terminating endpoints normally have ready=false, while serving can describe ongoing drainage. `publishNotReadyAddresses` alters readiness publication and requires care. See [EndpointSlices](https://kubernetes.io/docs/concepts/services-networking/endpoint-slices/) and [Pod termination](https://kubernetes.io/docs/concepts/workloads/pods/pod-termination/).

```mermaid
flowchart LR
 D[Deployment] --> P1[Pod A]
 D --> P2[Pod B]
 P1 --> ES[EndpointSlice controller]
 P2 --> ES
 S[Service selector] --> ES
 ES --> DP[Service data plane]
 DNS[CoreDNS] --> S
 C[Client] --> DNS
 C --> DP
 DP --> P1
 DP --> P2
```

Topology hints and locality features depend on version and data-plane implementation. `externalTrafficPolicy: Local` can preserve source IP and avoid extra hops, but can skew load and exclude nodes without local endpoints; `Cluster` gives wider routing. Test provider behavior. A headless client must remove disappeared addresses and drain existing channels. Never rely on a StatefulSet ordinal alone as a write fence.

### 2.3 L4 versus L7

L4 selects by connection metadata (IP, port, transport); NAT, direct server return and connection tracking are implementation details. It can pass encrypted TLS through without seeing application headers. L7 parses HTTP/gRPC and routes by host, path, method, header or validated identity. It can terminate TLS, apply WAF/auth/rate policies and retry, but incurs parsing, buffering and connection management cost. HTTP/2 multiplexing means one TCP connection may contain thousands of requests; L4 round robin can place all those streams on one backend. L7 least outstanding requests is not least TCP connections. WebSocket upgrades and gRPC streaming are long-lived allocations; drain explicitly.

| Algorithm | Selection | Advantages | Caveats |
|---|---|---|---|
| Round robin | Next eligible endpoint | Cheap, fair counts | Unequal duration/capacity |
| Weighted round robin | Proportional to capacity | Heterogeneous fleet | Static weights lag load |
| Least connections | Fewest open connections | Long-lived TCP | HTTP/2 streams not counted |
| Least requests | Fewest outstanding requests | Variable request cost | Local view; herd effects |
| Power of two choices | Sample two, select less loaded | Cheap approximation | Random sampling, stale counts |
| Consistent hash | Ring successor of key | Stable affinity | Hot keys, ring imbalance |
| Rendezvous | Highest deterministic score per key | Stable remapping | O(N) scoring |
| Locality-aware | Prefer zone/region | Lower RTT/egress | Local overload/failover |
| Session affinity | Cookie/validated key | Legacy state locality | Skew, failover state loss |

Smooth weighted round robin adds each weight to a running score, picks highest score and subtracts total weight from winner. For 5:1:1, seven decisions deliver five, one, one; a deterministic tie-break matters. For P2C sample distinct healthy endpoints and compare outstanding cost normalized by capacity. Release count in finally when response body completes, not merely headers. All counters are local estimates; avoid choosing global least-loaded based on slow telemetry. Weighted rendezvous can rank by `-log(U)/weight` ascending with uniform U in (0,1); stable hashing requires canonical bytes and endpoint identity. Never use process-randomized string GetHashCode for routing. Affinity is optimization, not correctness: stateful workflows need durable state and recoverable identity even when routed elsewhere.

### 2.4 Proxies, gateways and BFF

Forward proxy acts on behalf of clients for egress policy, often CONNECT tunnels. Reverse proxy represents servers. API gateway adds published contracts, auth, quotas, transformations, analytics and governance. BFF shapes responses for a specific client; keep business invariants in owning services, not duplicated BFFs. Gateway routing should use allowlisted upstreams; untrusted URLs create SSRF and credential leakage. Preserve method, content type, cancellation, streaming and error semantics. Never blindly copy hop-by-hop headers or trust inbound X-Forwarded-* from arbitrary clients; overwrite at trusted boundary and configure downstream known proxies. Enforce maximum request body, headers, timeouts and streaming limits without buffering unlimited content.

YARP integrates with ASP.NET Core routes, clusters, destination health, session affinity and load balancing policies. Built-ins include RoundRobin, LeastRequests, PowerOfTwoChoices and Random; custom weighted/canary policy requires deliberate implementation. Default parameterless MapReverseProxy includes standard proxy middleware. A dynamic provider publishes coherent route/cluster snapshots through IProxyConfigProvider; validate before swap and signal a change token, preserve stable IDs, dispose obsolete resources only after draining. [YARP configuration](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-files?view=aspnetcore-10.0), [load balancing](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/load-balancing?view=aspnetcore-10.0), [health checks](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/dests-health-checks?view=aspnetcore-10.0).

Envoy has listeners, filters, routes, clusters and endpoints; xDS (LDS/RDS/CDS/EDS/SDS) distributes configuration and secrets. ACK/NACK and version telemetry identify rejected config; validate route/cluster dependencies and rollout order. NGINX uses upstream groups, proxy_pass, keepalive and configurable balancing. Active health checking and dynamic capabilities differ by edition; passive failure detection is not equivalent to active probing. Both support TLS termination and upstream TLS under configured verification; neither should disable certificate verification for convenience.

Azure Front Door is global HTTP(S) edge routing/WAF; Application Gateway is regional L7 ingress/WAF; Azure Load Balancer is L4; API Management is API policy, lifecycle and developer-facing governance. APIM also offers backend pool capabilities in supported configurations; do not assume it replaces global/regional ingress or a mesh. Verify tier and feature availability before design. Private origin connectivity, origin authentication and network restrictions prevent direct bypass. Avoid stacking products unless a distinct requirement warrants each hop.

### 2.5 Service mesh control and data planes

```mermaid
flowchart LR
 CP[Mesh control plane] -. config and identity .-> PA[Proxy A]
 CP -. config and identity .-> PB[Proxy B]
 A[Service A] --> PA
 PA -->|mTLS| PB
 PB --> B[Service B]
```

Sidecars proxy traffic per workload, giving granular policy and per-pod resource costs. Sidecarless architecture is implementation-specific: Istio ambient uses node-level ztunnel for secure L4 and optional waypoint proxies for L7 policies. Not all sidecar policies have identical ambient support. Mesh control plane distributes identity, endpoint and route configuration; data plane forwards requests, applies limits, emits metrics. A control plane outage may leave working existing routes but delay revocation, updates and cert rotation. Plan expiry and fail-closed boundaries. Mesh mTLS authenticates workloads, not end-user entitlement. Use SPIFFE-like identity or equivalent trust domains, certificate rotation, SAN verification, authorization policies, NetworkPolicy, egress allowlists. Watch for duplicate retries and telemetry across gateway, mesh and application.

### 2.6 Health, ejection and overload

Active health sends probes independent of real traffic; passive health observes actual requests. Outlier detection ejects individual unhealthy destinations relative to peers, often with consecutive errors or success-rate thresholds. Circuit breaker limits requests or stops calls to an unhealthy dependency; terminology differs (Envoy resource limits versus Polly stateful breaker). A 400 business validation failure should not eject a backend. Global SQL failure can cause all nodes to fail readiness; fail closed for writes, preserve separately safe reads when feasible, avoid endless restarts and stampeding health checks. Ejection reduces available capacity; cap ejection and design N-1 capacity. Fail-open behavior in particular proxy products needs explicit review. Prefer fail-closed for authoritative writes if no eligible owner exists. Probe detection is not instantaneous and readiness can race requests. The backend still enforces safety.

### 2.7 TLS, identity and policy

TLS termination decrypts traffic at proxy; re-encrypt to backend and verify upstream identity. TLS passthrough retains end-to-end application TLS but prevents ordinary L7 parsing. mTLS authenticates both peer certificates; authorization still checks allowed service identity, token audience, issuer, expiration, scope and resource ownership. A gateway may validate end-user JWT and relay it to a backend with same intended audience; when audiences differ, use supported token exchange/on-behalf-of or explicit service credential and authenticated delegation, never invent identity headers. Browser BFF uses secure HttpOnly cookies, CSRF protection, controlled CORS and server-side token handling. Enforce tenant-specific admission after verified claims, and resource-level authorization at owner. WAF is not authorization. Rate limit by verified principal/tenant and route, plus coarse unauthenticated IP budget; distributed limiters need a defined failure policy and atomic counter semantics. A per-replica limit multiplies with replica count.

### 2.8 Traffic splitting, deadlines and release safety

Canary sends a controlled cohort to new code; choose request-level random or sticky deterministic cohort based on desired sample unit. Header overrides must be trusted, not arbitrary user input. Blue-green keeps two environments and changes traffic pointer; database compatibility and state migration still matter. Never mirror financial POSTs to live settlement systems: shadow only sanitized safe reads or isolated sinks. Compare control and canary by route, tenant cohort, region and version; account for sample size and traffic mix. Use expand-contract migrations, tolerate N/N-1 event/schema versions, avoid rollback of irreversible effects. Halt rollout on reconciliation discrepancy even if latency improves.

```mermaid
stateDiagram-v2
 [*] --> Warm
 Warm --> Ready: dependency and compatibility checks
 Ready --> Canary: small cohort
 Canary --> Stable: evidence passes
 Canary --> Draining: abort
 Stable --> Draining: replacement
 Draining --> Stopped: finish or deadline
 Stopped --> [*]
```

Connection draining: stop new admissions, publish not-ready, allow propagation, stop accepting new streams, finish bounded in-flight operations, close idle connections, signal GOAWAY where supported, terminate by deadline. Kubernetes preStop time counts toward termination grace. Use durable receipts for calls whose response is cut off. Deadline budget includes discovery, connection, queueing, transport, server and retries. Propagate remaining time via trusted protocol (gRPC deadline or validated internal header), use monotonic timers locally, cap incoming values. Retry only replay-safe operations with total attempts and jitter; payment retries require stable identity and unchanged payload, not automatic blind POST replay. Hedging can reduce safe-read tail latency but duplicates load, must cancel losers and preserve total budget; never hedge payment writes. Circuit breaker recovery half-open probes require capacity and jitter to avoid a synchronized surge.

### 2.9 Multi-region routing and financial ownership

Global routing selects region by latency, geography, priority or weights; regional proxy selects healthy instance. DNS failover is slower and cache-dependent; anycast HTTP ingress can reroute at request boundaries but existing streams may break. A region can be healthy but read-only. Require exclusive financial authority before promotion, replication watermark checks, recovery epoch, fencing at storage, and reconciliation against external receipts. Routing weights cannot prevent two writers after partition. Failback is a new fenced migration, not a DNS reversal. Prefer stable tenant home region for writes and authorized derived views elsewhere; distinguish data residency, read freshness, and failover RPO/RTO.

```mermaid
flowchart TD
 G[Global edge] --> A[Region A healthy APIs]
 G --> B[Region B healthy APIs]
 A --> WA[Write gate epoch 12 active]
 B --> WB[Write gate disabled]
 WA --> DB[Authoritative database]
 WB --> X[Reject or forward to verified owner]
 DB --> RP[Read replica]
 B --> RP
```

## 03. Capability comparison matrices

| Technology | Scope | Discovery | Policy strengths | Cost/risk |
|---|---|---|---|---|
| DNS | Name/address | Resolver | Simple indirection | TTL and connection staleness |
| Kubernetes Service | Cluster transport | EndpointSlices | Stable service and endpoint selection | Connection skew |
| Consul | Registry/control | DNS/API/watch | Health and catalog | ACL and quorum operations |
| etcd | Coordination KV | Custom list/watch | Revisions, lease, compare transactions | Build routing semantics yourself |
| YARP | L7 reverse proxy | Config/custom provider | .NET extensibility | Own availability and policy |
| Envoy | L4/L7 data plane | xDS/static | Rich traffic and mesh policy | Control-plane complexity |
| NGINX | L4/L7 proxy | Config/DNS | Mature ingress | Edition/version differences |
| Azure API Management | API gateway | Backend config | API contracts, policy, quotas | Tier/latency and dependency |
| Application Gateway | Regional HTTP ingress | Backend pool | Regional WAF and TLS | Regional scope |
| Azure Front Door | Global HTTP ingress | Origins | Edge routing/WAF | Origin bypass if misconfigured |
| Istio ambient/sidecar | East-west | Platform registry | Workload identity and policy | Resource and operational cost |

| Requirement | Preferred starting point | Avoid |
|---|---|---|
| Homogeneous HTTP fleet | P2C or round robin | Sticky sessions by default |
| Variable long requests | Least requests with bounds | Least connections on multiplexed streams |
| Legacy session state | Temporary affinity plus durable migration | Treat affinity as HA |
| Shard-aware writes | Authoritative directory + fence | Arbitrary hash-based write owner |
| External API governance | APIM or equivalent | Business logic in gateway |
| Global failover | Global ingress + explicit authority | Health-only promotion |
| East-west mTLS | Mesh or application TLS | Assume internal network trusted |
| Burst control | Admission + bulkheads | Infinite pending requests |

## 04. Decision trees and selection criteria

```mermaid
flowchart TD
 A{Public HTTP API?} -->|Yes| B[Edge TLS/WAF and API policy as required]
 A -->|No| C{Needs L7 policy?}
 C -->|No| D[Service VIP or L4]
 C -->|Yes| E[Gateway or mesh]
 B --> F{Financial mutation?}
 E --> F
 D --> F
 F -->|Yes| G[Resolve authoritative owner and fence]
 F -->|No| H[Choose locality and freshness]
 G --> I{Owner available?}
 I -->|No| J[Reject or retain durable accepted obligation]
 I -->|Yes| K[Idempotent local transaction]
```

Selection workflow: inventory routes and their safety classes; decide public/private ingress; define discovery freshness; choose balancing unit (request/connection/stream); estimate per-zone capacity; set timeouts and admission; define identity propagation; separate write authority from routing; plan draining and rollout; test failure before enabling. Do not pick a mesh simply because many services exist: measure operational burden and policy consistency. Use service discovery only where addresses actually change; a small fixed gateway configuration may be simplest. For regional payment failover, require database owner evidence before any write traffic shift.

## 05. Practical implementation examples and laboratories

### Lab A — Environment and routing algorithms

Prerequisites: .NET 10 SDK, SQL Server 2022, Redis, curl, optional Docker/Kubernetes. Use isolated infrastructure and synthetic data. On macOS use a remote disposable SQL Server if the local architecture cannot run the SQL Server container. Pin approved versions and container digests after restore. `dotnet new sln` may create `.slnx`; commands use the discovered solution. Do not run public listeners.

```bash
mkdir GatewayLab && cd GatewayLab
dotnet new sln
dotnet new web -n BankNode -f net10.0
dotnet new web -n Gateway -f net10.0
dotnet new classlib -n Routing -f net10.0
dotnet new xunit -n Tests -f net10.0
dotnet sln add BankNode Gateway Routing Tests
dotnet add Tests reference Routing
dotnet add Gateway package Yarp.ReverseProxy
dotnet add BankNode package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add BankNode package Microsoft.Extensions.Caching.StackExchangeRedis --version '10.*'
dotnet restore --use-lock-file
```

`Routing/Placement.cs` models deterministic selection over immutable endpoint snapshots. It is an educational library, not wired into YARP's built-in policies. Validate unique IDs, bounded weights and healthy candidate list before constructing a snapshot.

```csharp
using System.Buffers.Binary;
using System.Security.Cryptography;
using System.Text;
namespace Routing;
public sealed record Target(string Id, int Weight, int Outstanding, bool Ready);
public static class Placement
{
    public static Target P2C(IReadOnlyList<Target> all, Random random)
    {
        var a = all.Where(x => x.Ready && x.Weight > 0).ToArray();
        if (a.Length == 0) throw new InvalidOperationException("No eligible target");
        if (a.Length == 1) return a[0];
        int i = random.Next(a.Length), j = random.Next(a.Length - 1);
        if (j >= i) j++;
        return (double)a[i].Outstanding/a[i].Weight <=
               (double)a[j].Outstanding/a[j].Weight ? a[i] : a[j];
    }
    public static Target Rendezvous(string key, IEnumerable<Target> all)
    {
        static double Score(string key, Target x)
        {
            // Length prefix prevents ambiguous concatenation; use invariant encoding.
            var bytes = Encoding.UTF8.GetBytes($"{key.Length}:{key}{x.Id}");
            ulong h = BinaryPrimitives.ReadUInt64BigEndian(SHA256.HashData(bytes));
            double u = ((h >> 12) + 0.5) / 4503599627370496.0;
            return -Math.Log(u)/x.Weight;
        }
        return all.Where(x => x.Ready && x.Weight > 0)
            .OrderBy(x => Score(key,x)).ThenBy(x => x.Id,StringComparer.Ordinal).First();
    }
    public static int Cohort(Guid subject)
    {
        var h = SHA256.HashData(Encoding.ASCII.GetBytes(subject.ToString("D")));
        return (int)(BinaryPrimitives.ReadUInt64BigEndian(h)%10000);
    }
}
```

Use `Cohort(subject) < 500` for an illustrative 5% stable rollout; do not use request identity for customer-level stickiness. Use an HMAC secret for untrusted IDs if cohort manipulation matters. Compare 100,000 unique keys before and after adding a target; record moved fraction, per-target counts and variance. For weighted targets 1:2:3, expected allocation is approximately 1/6, 2/6, 3/6 under uniform scores; not a contractual guarantee. Repeat with one hot key and quantify request skew versus key-count skew. No healthy targets must produce a controlled failure.

### Lab B — Authoritative financial schema and transaction

The following SQL core is adapted from Guide 08 for continuity. Redis invalidation intent is committed with the ledger, but this lab's active Redis endpoint caches only nonfinancial catalog data; no balance is authorized from Redis. Run fresh scripts on a disposable SQL Server. The actor and tenant supplied by the trusted application are fixed in this local-only lab; production must derive them from authenticated claims and check current entitlements. Ownership is immutable in the lab. Do not grant table modification rights to ordinary API users.

```sql
CREATE DATABASE GatewayDecisionLab;
GO
ALTER DATABASE GatewayDecisionLab SET COMPATIBILITY_LEVEL = 160;
GO
USE GatewayDecisionLab;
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

```sql
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@Actor nvarchar(100),@RequestId uniqueidentifier,
 @SourceId int,@DestinationId int,@AmountMinor bigint,@Inject bit=0
AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (2 & @@OPTIONS)=2 THROW 51000,'Procedure owns transaction',1;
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

Create a nonfinancial catalog in the same lab database for read load and a separate write-authority gate. This example demonstrates an atomic gate integrated into the transaction, not regional failover. The owner epoch must be validated by every write path; never re-enable a restored old database without verified exclusive authority.

```sql
CREATE TABLE dbo.Product(Id int PRIMARY KEY, Name nvarchar(100) NOT NULL);
INSERT dbo.Product VALUES(1,N'Savings product'),(2,N'Current account');
CREATE TABLE dbo.WriteGate(Id int PRIMARY KEY CHECK(Id=1), Epoch bigint NOT NULL, Enabled bit NOT NULL);
INSERT dbo.WriteGate VALUES(1,1,1);
GO
```

For the core lab, modify `PostTransfer` before deploying it: add `@Epoch bigint=1` after `@Inject`; immediately after `BEGIN TRAN;` insert the following check. Shared held lock permits concurrent transactions, while a gate-changing exclusive update waits for existing transactions to finish. The SQL gate is local to this authoritative database; replication/restore and exclusive cross-region activation remain separate control-plane obligations.

```sql
IF NOT EXISTS (SELECT 1 FROM dbo.WriteGate WITH(HOLDLOCK)
 WHERE Id=1 AND Enabled=1 AND Epoch=@Epoch)
 THROW 51007,'Write authority unavailable',1;
```

Use `UPDATE dbo.WriteGate SET Enabled=0 WHERE Id=1;` to stop new writes in a drill. Re-enable in this *single database lab* using `UPDATE dbo.WriteGate SET Enabled=1,Epoch=Epoch+1 WHERE Id=1 AND Enabled=0;`. Old API epochs must be rejected, even if the instance is ready. Test roles and procedure grants separately. Fault switch remains SQL-only, remove in production. A successful replay returns no second posting; an unknown outcome is resolved by the original request and actor. Expected S$125 transfer: balances 87500/62500, receipt 1, postings 2 and cache events 2.

### Lab C — Two ASP.NET Core API nodes with EF Core and Redis

`BankNode/Program.cs` below shares the same connection string on two processes. Uses fixed tenant 1/alice, no real authentication; restrict to localhost and never expose through a public tunnel. Optional catalog fallback is bounded by a process-wide semaphore; financial SQL operations are independently bounded by endpoint concurrency limits and connection pool. Readiness tests SQL connectivity; gate authority remains independent. Use `ConnectionStrings__Bank`, `ConnectionStrings__Redis`, `NODE_ID`, `WRITE_EPOCH`. Redis uses a distinct cache namespace. No cached balance endpoint. `RequestAborted` cancellation does not prove rollback. The read receipt endpoint is the recovery authority.

```csharp
using System.Data;
using System.Text.Json;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using Microsoft.Extensions.Caching.Distributed;
using System.Threading.RateLimiting;
var b=WebApplication.CreateBuilder(args);
string bank=b.Configuration.GetConnectionString("Bank") ?? throw new Exception("Bank connection missing");
string redis=b.Configuration.GetConnectionString("Redis") ?? "localhost:6379,abortConnect=false";
string node=b.Configuration["NODE_ID"] ?? "A";
long epoch=long.Parse(b.Configuration["WRITE_EPOCH"] ?? "1");
b.Services.AddDbContextFactory<BankDb>(o=>o.UseSqlServer(bank));
b.Services.AddStackExchangeRedisCache(o=>{o.Configuration=redis;o.InstanceName="gateway-lab:";});
b.Services.AddRateLimiter(o=>{
 o.RejectionStatusCode=429;
 o.AddConcurrencyLimiter("financial",x=>{x.PermitLimit=16;x.QueueLimit=0;});
});
b.Services.AddProblemDetails();
var app=b.Build();
app.UseExceptionHandler();
app.Use(async (ctx,next)=>{ctx.Response.Headers["X-Lab-Node"]=node; await next();});
app.UseRateLimiter();
var origin=new SemaphoreSlim(8,8);
app.MapGet("/live",()=>Results.Ok());
app.MapGet("/ready",async (IDbContextFactory<BankDb> f,CancellationToken ct)=>{
 using var timeout=CancellationTokenSource.CreateLinkedTokenSource(ct);
 timeout.CancelAfter(TimeSpan.FromSeconds(1));
 try {await using var db=await f.CreateDbContextAsync(timeout.Token);
 return await db.Database.CanConnectAsync(timeout.Token)?Results.Ok():Results.StatusCode(503);}
 catch(Exception e) when(e is SqlException or OperationCanceledException){return Results.StatusCode(503);}
});
app.MapGet("/node",()=>Results.Ok(new {node,epoch}));
app.MapPost("/payments",async (Transfer cmd,CancellationToken ct)=>{
 if(cmd.RequestId==Guid.Empty||cmd.SourceId!=1||cmd.DestinationId!=2||cmd.AmountMinor is <1 or >150000)
  return Results.BadRequest();
 try {
  await using var cn=new SqlConnection(bank);await cn.OpenAsync(ct);
  await using var sql=new SqlCommand("dbo.PostTransfer",cn){CommandType=CommandType.StoredProcedure,CommandTimeout=5};
  sql.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
  sql.Parameters.Add("@Actor",SqlDbType.NVarChar,100).Value="alice";
  sql.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=cmd.RequestId;
  sql.Parameters.Add("@SourceId",SqlDbType.Int).Value=cmd.SourceId;
  sql.Parameters.Add("@DestinationId",SqlDbType.Int).Value=cmd.DestinationId;
  sql.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=cmd.AmountMinor;
  sql.Parameters.Add("@Epoch",SqlDbType.BigInt).Value=epoch;
  await sql.ExecuteNonQueryAsync(ct);
  return Results.Ok(new {cmd.RequestId,status="committed"});
 } catch(SqlException e) when(e.Number is 51001 or 51003){return Results.BadRequest();}
 catch(SqlException e) when(e.Number is 51004 or 51005){return Results.Conflict();}
 catch(SqlException){return Results.Problem(statusCode:503,title:"Payment outcome not established",detail:"Query or retry the original request identity and payload.");}
}).RequireRateLimiting("financial");
app.MapGet("/payments/{id:guid}",async (Guid id,IDbContextFactory<BankDb> f,HttpContext ctx,CancellationToken ct)=>{
 ctx.Response.Headers.CacheControl="no-store";
 await using var db=await f.CreateDbContextAsync(ct);
 var r=await db.Receipts.AsNoTracking().Where(x=>x.TenantId==1&&x.Actor=="alice"&&x.RequestId==id)
 .Select(x=>new {x.RequestId,x.SourceId,x.DestinationId,x.AmountMinor}).SingleOrDefaultAsync(ct);
 return r is null?Results.NotFound():Results.Ok(r);
}).RequireRateLimiting("financial");
app.MapGet("/catalog/{id:int}",async (int id,IDistributedCache cache,IDbContextFactory<BankDb> f,CancellationToken ct)=>{
 if(id is <1 or >10000)return Results.BadRequest();
 string key=$"product:v1:{id}";
 try {var hit=await cache.GetStringAsync(key,ct);if(hit is not null)return Results.Content(hit,"application/json");}
 catch(StackExchange.Redis.RedisException){/* record cache failure */}
 if(!await origin.WaitAsync(0,ct))return Results.StatusCode(503);
 try {
  await using var db=await f.CreateDbContextAsync(ct);
  var p=await db.Products.AsNoTracking().SingleOrDefaultAsync(x=>x.Id==id,ct);
  if(p is null)return Results.NotFound();
  string json=JsonSerializer.Serialize(p);
  try {await cache.SetStringAsync(key,json,new DistributedCacheEntryOptions{AbsoluteExpirationRelativeToNow=TimeSpan.FromSeconds(20+Random.Shared.Next(10))},ct);}
  catch(StackExchange.Redis.RedisException){/* record cache failure */}
  return Results.Content(json,"application/json");
 }finally{origin.Release();}
});
app.Run();
public sealed record Transfer(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed class Receipt {public int TenantId{get;set;} public string Actor{get;set;}="";public Guid RequestId{get;set;} public int SourceId{get;set;}public int DestinationId{get;set;}public long AmountMinor{get;set;}}
public sealed class Product{public int Id{get;set;}public string Name{get;set;}="";}
public sealed class BankDb(DbContextOptions<BankDb> o):DbContext(o){
 public DbSet<Receipt> Receipts=>Set<Receipt>(); public DbSet<Product> Products=>Set<Product>();
 protected override void OnModelCreating(ModelBuilder m){m.Entity<Receipt>().ToTable("Receipt").HasKey(x=>new{x.TenantId,x.Actor,x.RequestId});m.Entity<Product>().ToTable("Product");}
}
```

Redis client timeouts must be configured and tested: cancellation of a wrapper is not cancellation of already issued network commands. Set a finite connect/async timeout in the Redis connection string; fallback semaphore alone cannot bound queued Redis work. Add endpoint deadline and overall admission in production. Do not retry the SQL command automatically after a timeout. EF read retries, if enabled, need a shared deadline. Receipt absence is not proof a concurrent or unresolved attempt cannot commit later. For exact outcome verification, query authority, then safely replay original identity and payload. Configure SQL `Max Pool Size=32;Connect Timeout=2` for the experiment; measure aggregate across replicas. Start each process separately:

```bash
# Set connection strings securely in each terminal first.
NODE_ID=A WRITE_EPOCH=1 dotnet run --project BankNode --no-launch-profile --urls http://127.0.0.1:5101
NODE_ID=B WRITE_EPOCH=1 dotnet run --project BankNode --no-launch-profile --urls http://127.0.0.1:5102
```

### Lab D — YARP gateway, active/passive health and admission

`Gateway/Program.cs` (local only): exact route allowlist excludes health and diagnostics except `/node` for this lab. Gateway concurrency budget is independent from backend limits. No automatic financial retries or hedges. ASP.NET Core request timeout middleware can provide an overall budget for nonstreaming requests; use explicit streaming policies separately. YARP activity timeout is an inactivity timeout, not a total request deadline. The lab intentionally uses plaintext loopback; production requires HTTPS/mTLS and actual JWT checks at both layers.

```csharp
using Microsoft.AspNetCore.RateLimiting;
using System.Threading.RateLimiting;
var b=WebApplication.CreateBuilder(args);
b.Services.AddReverseProxy().LoadFromConfig(b.Configuration.GetSection("ReverseProxy"));
b.Services.AddRateLimiter(o=>{o.RejectionStatusCode=429;
 o.AddConcurrencyLimiter("edge",x=>{x.PermitLimit=48;x.QueueLimit=0;});});
b.Services.AddRequestTimeouts(o=>o.AddPolicy("edge",TimeSpan.FromSeconds(8)));
b.Services.AddProblemDetails();
var app=b.Build();
app.UseExceptionHandler();
app.UseRouting();
app.UseRequestTimeouts();
app.UseRateLimiter();
app.MapReverseProxy().RequireRateLimiting("edge").WithRequestTimeout("edge");
app.Run();
```

`Gateway/appsettings.json`:

```json
{
 "ReverseProxy": {
  "Routes": {
   "payment-post":{"ClusterId":"bank","Match":{"Path":"/payments","Methods":["POST"]}},
   "payment-read":{"ClusterId":"bank","Match":{"Path":"/payments/{id}","Methods":["GET"]}},
   "catalog":{"ClusterId":"bank","Match":{"Path":"/catalog/{id}","Methods":["GET"]}},
   "node-lab":{"ClusterId":"bank","Match":{"Path":"/node","Methods":["GET"]}}
  },
  "Clusters": {
   "bank": {
    "LoadBalancingPolicy":"PowerOfTwoChoices",
    "HealthCheck": {
     "Active":{"Enabled":true,"Interval":"00:00:03","Timeout":"00:00:02","Policy":"ConsecutiveFailures","Path":"/ready"},
     "Passive":{"Enabled":true,"Policy":"TransportFailureRate","ReactivationPeriod":"00:00:15"}
    },
    "HttpRequest":{"ActivityTimeout":"00:00:06"},
    "Destinations":{"a":{"Address":"http://127.0.0.1:5101/"},"b":{"Address":"http://127.0.0.1:5102/"}}
   }
  }
 }
}
```

```bash
dotnet run --project Gateway --no-launch-profile --urls http://127.0.0.1:5200
# another terminal
for i in $(seq 1 20); do curl -s http://127.0.0.1:5200/node; echo; done
curl -i http://127.0.0.1:5200/catalog/1
```

Compare RoundRobin and LeastRequests by changing policy, saving config and observing reload. Sequential requests under P2C may be biased by ties; test concurrent mixed latency workloads. Stop A, wait for probes and observe B. Do not assert exact unhealthy-detection time; active failure thresholds, probe cadence and passive policies matter. Test all backends down, record actual gateway status and whether fallback-to-unhealthy behavior exists for chosen config. A healthy probe does not establish payment authority; disable SQL gate and prove POST fails even while `/ready` succeeds. Record gateway error classification without treating it as proof of noncommit.

### Lab E — Registry discovery and Kubernetes deployment

Consul local disposable experiment (CLI/agent prerequisites, development mode only; never expose outside isolated environment):

```bash
consul agent -dev -client=127.0.0.1
# another terminal; backend running on same host
cat > service.json <<'JSON'
{"ID":"bank-a","Name":"bank","Address":"127.0.0.1","Port":5101,"Check":{"HTTP":"http://127.0.0.1:5101/ready","Interval":"5s","Timeout":"2s","DeregisterCriticalServiceAfter":"1m"}}
JSON
curl -fsS -X PUT --data @service.json http://127.0.0.1:8500/v1/agent/service/register
curl -fsS 'http://127.0.0.1:8500/v1/health/service/bank?passing=true'
dig @127.0.0.1 -p 8600 bank.service.consul SRV
curl -fsS -X PUT http://127.0.0.1:8500/v1/agent/service/deregister/bank-a
```

etcd isolated local client exercise (server installed with secured production equivalent): `etcdctl lease grant 15`, `etcdctl put /services/bank/a 127.0.0.1:5101 --lease=<returned-hex-id>`, `etcdctl get /services/bank/ --prefix -w json`, `etcdctl watch /services/bank/ --prefix --rev=<snapshot-revision-plus-one>`, `etcdctl lease keep-alive <id>`. Replace placeholders, do not type angle brackets in shell. Watch compaction and reconnect require a fresh consistent list. Never accept registry-provided arbitrary URL schemes or destination addresses outside allowlisted network ranges. In a dynamic YARP adapter, maintain immutable validated snapshot; publish route/cluster together, monotonic revision per registry epoch, atomically signal previous change token; retain last-known-good only for approved interval. This adapter is a design exercise, not a complete implementation.

Kubernetes example, independently deployed in disposable namespace. Build BankNode image targeting port 8080 and supply `bank-lab-config` Secret with connection strings and write epoch. Use nonpublic network, test-only identity. Build image locally or push to approved registry. Readiness and liveness are independent. Use `publishNotReadyAddresses` only if discovery use case explicitly requires it.

```yaml
apiVersion: apps/v1
kind: Deployment
metadata:
  name: bank
spec:
  replicas: 3
  selector:
    matchLabels: {app: bank}
  template:
    metadata:
      labels: {app: bank, version: v1}
    spec:
      terminationGracePeriodSeconds: 40
      containers:
      - name: bank
        image: bank-node:lab
        imagePullPolicy: IfNotPresent
        ports: [{name: http, containerPort: 8080}]
        envFrom: [{secretRef: {name: bank-lab-config}}]
        env:
        - name: ASPNETCORE_URLS
          value: http://+:8080
        - name: NODE_ID
          valueFrom: {fieldRef: {fieldPath: metadata.name}}
        startupProbe:
          httpGet: {path: /live, port: http}
          periodSeconds: 2
          failureThreshold: 30
        readinessProbe:
          httpGet: {path: /ready, port: http}
          periodSeconds: 3
          timeoutSeconds: 2
          failureThreshold: 2
        livenessProbe:
          httpGet: {path: /live, port: http}
          periodSeconds: 10
        resources:
          requests: {cpu: 100m, memory: 128Mi}
          limits: {cpu: '1', memory: 512Mi}
---
apiVersion: v1
kind: Service
metadata: {name: bank}
spec:
  selector: {app: bank}
  ports: [{name: http, port: 80, targetPort: http}]
---
apiVersion: v1
kind: Service
metadata: {name: bank-headless}
spec:
  clusterIP: None
  selector: {app: bank}
  ports: [{name: http, port: 80, targetPort: http}]
```

The example does not implement application pre-drain; add readiness gate and graceful shutdown hooks before production. Restrict ingress with NetworkPolicy where supported. Observe `kubectl get endpointslices -l kubernetes.io/service-name=bank -w`, `kubectl get pods -w`, and DNS from a temporary debug pod. Scale up/down; delete a pod during requests; record endpoint condition transitions. Kubernetes rollout alone does not guarantee every old connection is drained. Add PodDisruptionBudget for voluntary disruptions, spread across zones and confirm autoscaler behavior. Do not expose this unauthenticated lab as a public Service.

### Lab F — Envoy, NGINX, mesh and secure gateway extensions

Example Envoy static configuration fragment (complete bootstrap/listeners/admin and TLS config are separate exercise). Local endpoints only. Set connect timeout, per-route timeout, outlier limits; keep financial retries disabled.

```yaml
clusters:
- name: bank
  type: STRICT_DNS
  connect_timeout: 0.5s
  lb_policy: LEAST_REQUEST
  outlier_detection:
    consecutive_5xx: 5
    interval: 5s
    base_ejection_time: 15s
    max_ejection_percent: 50
  load_assignment:
    cluster_name: bank
    endpoints:
    - lb_endpoints:
      - endpoint:
          address:
            socket_address: {address: bank-a, port_value: 8080}
      - endpoint:
          address:
            socket_address: {address: bank-b, port_value: 8080}
```

NGINX standalone fragment inside `http` (DNS resolvable on isolated container network):

```nginx
upstream bank {
  least_conn;
  server bank-a:8080 max_fails=2 fail_timeout=10s;
  server bank-b:8080 max_fails=2 fail_timeout=10s;
  keepalive 16;
}
server {
  listen 8080;
  location /payments {
    proxy_pass http://bank;
    proxy_http_version 1.1;
    proxy_set_header Connection "";
    proxy_set_header X-Forwarded-For $remote_addr;
    proxy_connect_timeout 500ms;
    proxy_read_timeout 6s;
    proxy_next_upstream off;
  }
}
```

Use exact route rules, TLS, trusted headers and identity in production; proxy_read_timeout is between reads, not total duration. NGINX upstream name resolution behavior depends on resolver configuration and version. Envoy ejection of 5xx can conflate shared dependency failures; separate local-origin errors and bound ejection. Verify circuit breaker pending and active requests, not merely health state. Compare gateway connection counts, requests per connection and per-target outstanding load. Never chain all these proxies without a reason.

For Istio canary, deploy v1/v2 labels and a Service selecting both. Apply an appropriately scoped VirtualService and DestinationRule in an installed compatible mesh; example uses sidecar-mode HTTP routing, not an ambient configuration guarantee:

```yaml
apiVersion: networking.istio.io/v1
kind: DestinationRule
metadata: {name: bank}
spec:
  host: bank
  subsets:
  - name: stable
    labels: {version: v1}
  - name: canary
    labels: {version: v2}
---
apiVersion: networking.istio.io/v1
kind: VirtualService
metadata: {name: bank}
spec:
  hosts: [bank]
  http:
  - timeout: 8s
    retries: {attempts: 0}
    route:
    - destination: {host: bank, subset: stable}
      weight: 95
    - destination: {host: bank, subset: canary}
      weight: 5
```

Validate against installed CRDs and inspect actual routing. Add strict PeerAuthentication and AuthorizationPolicy with service principals, validate certificates and workload membership; do not assume ambient L7 rules apply without waypoint. Secure YARP extension: add JwtBearer package, register `AddAuthentication().AddJwtBearer(...)` with exact trusted issuer/audience, `AddAuthorization` with required delegated scope or app role, insert `UseAuthentication` and `UseAuthorization` before proxy, set `AuthorizationPolicy` per route, configure backend same trust checks or token exchange. Do not use the fixed lab actor in production. Use validated tenant claims, check resource ownership in SQL, protect forwarded headers with known proxies, use private backend interfaces and TLS/mTLS. Test direct backend access denied, wrong audience, expired token, missing scope, forged tenant header, cross-tenant receipt. No real issuer or certificates are provided.

### Lab G — Rollout, draining and multi-region authority

A canary algorithm belongs to route policy, not random request header supplied by a caller. Use separate stable and canary clusters, deterministic validated subject cohort, policy version and stable fallback rules. For YARP, implement a trusted routing provider or route-selection policy as separate extension; the core gateway demonstrates standard P2C, not weighted rollout. Use Istio weights above for runnable-in-mesh experiment after prerequisites. Keep both versions compatible with SQL schema and event contracts. Record cohort and version without raw identity in metric labels. If canary failures exceed thresholds, stop new canary requests, drain in-flight calls and verify receipts; rollback binary only. Do not delete committed payments.

```mermaid
sequenceDiagram
 participant E as Edge
 participant A as Old API
 participant B as New API
 participant S as SQL
 E->>A: POST request K
 A->>S: Commit receipt and postings
 Note over A,E: Response lost during drain
 E->>B: Replay original K and payload
 B->>S: Check durable receipt
 S-->>B: Existing outcome
 B-->>E: Same committed result
```

Drain exercise: stop selecting A via gateway configuration, wait for applied config and active request count to fall, then send SIGTERM. Repeat deliberately terminating before response completes. Query receipt through B. For blue-green test, apply additive schema, deploy compatible v2, shift traffic, verify financial invariants and rollback v1 while schema remains compatible. Remove old columns only after all supported consumers retire. Simulate failover by disabling local SQL gate and raising epoch only in same database, restart B with epoch 2, leave A at epoch 1. Verify A remains reachable but cannot commit. Actual multi-region promotion requires storage fencing, replication evidence and non-regressing epoch outside restored state; this lab is not an AG failover mechanism.

### Lab H — Concurrency, partial failures and reconciliation

Run on a fresh database for each independent scenario. The following shell functions target loopback only; use a new GUID for each new logical payment, and keep the exact original payload for retry. Do not reset a database while requests are in flight.

```bash
K=$(uuidgen | tr '[:upper:]' '[:lower:]')
BODY="{\"requestId\":\"$K\",\"sourceId\":1,\"destinationId\":2,\"amountMinor\":12500}"
post() { curl -sS -i -H 'Content-Type: application/json' -d "$BODY" "$1/payments"; }
post http://127.0.0.1:5101 > a.txt &
P1=$!
post http://127.0.0.1:5102 > b.txt &
P2=$!
wait "$P1" "$P2"
cat a.txt b.txt
curl -sS http://127.0.0.1:5200/payments/$K
```

Expected: both accepted identical requests identify the same committed receipt. The two nodes share no in-memory deduplication. Changed amount with same key must conflict; the original remains intact. Run competing S$800 debits with different IDs on fresh balances: exactly one commits, one fails insufficient funds; never accept both because two nodes are healthy. To reproduce blocking, open SQL session A, `BEGIN TRAN; SELECT * FROM dbo.Account WITH(UPDLOCK,HOLDLOCK) WHERE TenantId=1 AND AccountId=1;` and hold it briefly. Submit from session B through gateway and observe timeout and cancellation. Release A with ROLLBACK, query original receipt, then replay. Do not assume a cancelled client means database cancellation succeeded. Run injected rollback directly using a privileged test session with `@Inject=1,@Epoch=1`; compare durable tables before/after. Test write gate with pending transactions: UPDATE gate should block until existing held shared locks release; subsequent commands using old epoch reject. Never enable both databases after a simulated region split.

Independent reconciliation (fresh synthetic dataset with opening balances as seeded; compare after quiescence, not arbitrary cross-query snapshots):

```sql
-- Wrong or missing posting pair: exact identities and signed amounts.
SELECT r.TenantId,r.Actor,r.RequestId
FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.Actor=r.Actor AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.Actor,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.AccountId)<>2 OR COALESCE(SUM(p.DeltaMinor),0)<>0
 OR SUM(CASE WHEN p.AccountId=r.SourceId AND p.DeltaMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.AccountId=r.DestinationId AND p.DeltaMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
-- Account balance compared to independent opening manifest plus postings.
WITH Opening AS (SELECT * FROM (VALUES(1,1,100000),(1,2,50000),(2,1,100000),(2,2,50000)) x(TenantId,AccountId,OpeningMinor)),
 Movement AS (SELECT TenantId,AccountId,SUM(DeltaMinor) Delta FROM dbo.Posting GROUP BY TenantId,AccountId)
SELECT o.*,a.BalanceMinor,COALESCE(m.Delta,0) Delta
FROM Opening o LEFT JOIN dbo.Account a ON a.TenantId=o.TenantId AND a.AccountId=o.AccountId
LEFT JOIN Movement m ON m.TenantId=o.TenantId AND m.AccountId=o.AccountId
WHERE a.AccountId IS NULL OR a.BalanceMinor<>o.OpeningMinor+COALESCE(m.Delta,0);
-- Every account revision from the fresh lab corresponds to an invalidation obligation.
SELECT a.TenantId,a.AccountId,a.Revision,COUNT(o.EventId) AS EventCount
FROM dbo.Account a LEFT JOIN dbo.CacheOutbox o ON o.TenantId=a.TenantId AND o.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.Revision
HAVING COUNT_BIG(o.EventId)<>a.Revision OR COALESCE(MAX(o.Revision),0)<>a.Revision;
```

Additionally compare receipts against an independent command manifest: absence, duplicate identity, incorrect amount or destination may not be detected by sum conservation alone. For external settlement, compare rail statements and holds. Outbox rows are retained in this exercise, not published; cleanup invalidates the simple count check. Production must reconcile retained archive and high-watermarks.

### Lab I — Automated architecture and routing tests

`Tests/PlacementTests.cs` (xUnit):

```csharp
using Routing;
using Xunit;
public class PlacementTests
{
 [Fact] public void UnreadyNodeNeverSelected(){
  Target[] t=[new("a",1,0,false),new("b",1,100,true)];
  Assert.Equal("b",Placement.P2C(t,new Random(42)).Id);
  Assert.Equal("b",Placement.Rendezvous("key",t).Id);
 }
 [Fact] public void NoEligibleTargetFails(){
  Target[] t=[new("a",1,0,false)];
  Assert.Throws<InvalidOperationException>(()=>Placement.P2C(t,new Random(42)));
 }
 [Fact] public void AddingMemberOnlyMovesKeysToNewMember(){
  Target[] old=[new("a",1,0,true),new("b",1,0,true)];
  Target[] next=[..old,new("c",1,0,true)];
  for(int i=0;i<10000;i++){
   string key=i.ToString(System.Globalization.CultureInfo.InvariantCulture);
   var a=Placement.Rendezvous(key,old);var b=Placement.Rendezvous(key,next);
   Assert.True(a.Id==b.Id||b.Id=="c");
  }
 }
 [Fact] public void CohortStable(){var id=Guid.Parse("6c457a22-e409-4ced-8c80-fd55a047d3f0");
  Assert.Equal(Placement.Cohort(id),Placement.Cohort(id));Assert.InRange(Placement.Cohort(id),0,9999);}
}
```

Architecture enforcement: Gateway project must not reference EF Core, SQL client, domain mutation libraries or Redis financial authority. Routing pure library must not reference gateway, HTTP or database SDK. CI inspect project references and resolved dependency graph (transitive as well as direct); use NetArchTest or ArchUnitNET for assembly dependency rules once solution grows. Example shell gate for direct package/project references only:

```bash
python3 - <<'PY'
import xml.etree.ElementTree as ET
for name in ('Gateway','Routing'):
    root=ET.parse(f'{name}/{name}.csproj').getroot()
    banned=('entityframework','sqlclient','banknode','stackexchange.redis')
    for e in root.iter():
        if e.tag.split('}')[-1] in ('PackageReference','ProjectReference'):
            v=e.attrib.get('Include','').lower()
            assert not any(x in v for x in banned), (name,v)
PY
```

Run `dotnet test` and independently use Testcontainers MsSql/Redis to provision fresh database and cache per test suite, load schema and start two Kestrel hosts on distinct ports (WebApplicationFactory tests application pipeline but cannot substitute for real network forwarding; use actual loopback Kestrel for transport faults). Fixtures should own startup readiness, cleanup and isolation; never share mutable payment keys across parallel tests. Build host configuration with isolated credentials. Assert SQL state via independent connection, not only HTTP status. Test traffic routing without financial side effects first, then separate controlled transfer tests. Full Testcontainers fixture and JWT integration are extensions, not supplied as compiled project.

### Lab J — Benchmarking and chaos experiments

Use k6 constant-arrival-rate for nonfinancial catalog and `/node`; record dropped iterations alongside offered and achieved rate. Do not load-test real payment systems or reuse production tokens. Reset synthetic financial database separately; use controlled command manifests and enough funds when testing writes, rather than interpreting insufficient-funds responses as infrastructure failures.

```javascript
import http from 'k6/http';
import { check } from 'k6';
import { Counter } from 'k6/metrics';
const a=new Counter('node_a');const b=new Counter('node_b');
export const options={scenarios:{read:{executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'2m',preAllocatedVUs:30,maxVUs:100}},thresholds:{http_req_failed:['rate<0.01'],http_req_duration:['p(95)<100','p(99)<250'],dropped_iterations:['count==0']}};
export default function(){
 const r=http.get('http://127.0.0.1:5200/catalog/1',{timeout:'2s'});
 check(r,{'catalog success':x=>x.status===200});
 if(r.headers['X-Lab-Node']==='A')a.add(1);
 if(r.headers['X-Lab-Node']==='B')b.add(1);
}
```

BenchmarkDotNet independent project references Routing; test CPU cost with prebuilt endpoint arrays of 8, 64, 512 targets. Avoid generating random data inside timed method unless measuring allocation as part of real behavior. Example:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Routing;
BenchmarkRunner.Run<PickerBench>();
[MemoryDiagnoser]
public class PickerBench{
 [Params(8,64,512)] public int N{get;set;}
 Target[] targets=[];Random rng=new(42);
 [GlobalSetup]public void Setup()=>targets=Enumerable.Range(0,N).Select(i=>new Target($"n{i}",1,i%7,true)).ToArray();
 [Benchmark(Baseline=true)]public Target P2C()=>Placement.P2C(targets,rng);
 [Benchmark]public Target HRW()=>Placement.Rendezvous("synthetic-key",targets);
}
```

This naive P2C allocates an eligible array per selection and HRW hashes each endpoint; production may prefilter and optimize allocations, benchmark that variant separately. Use Release, pinned SDK, CPU/memory limits, repeat runs and report median/error intervals. k6 thresholds are illustrative, not bank SLAs.

Chaos matrix: baseline 2 nodes; kill A, hold SQL lock, disconnect Redis, stop both nodes, change gateway config, restore stale epoch, simulate DNS old address, rotate certificate in secure extension, introduce 100ms delay using isolated network proxy, return 5xx from test backend, force canary incompatibility. Before each experiment specify hypothesis, blast radius, stop condition, rollback command and durable evidence. Never inject on shared production infrastructure. Compare p50/p95/p99, goodput, rejects, in-flight, SQL connections, cache miss amplification, destination ejections, discovery revision age, payment duplicates and balance differences. Stop immediately on financial discrepancy, unexpected traffic outside lab, or sustained resource pressure. Restore dependency, drain backlog and verify before next case.

| Measurement | Baseline | Failure | Recovery |
|---|---|---|---|
| Offered RPS / successful goodput | TBD | TBD | TBD |
| p95/p99 latency | TBD | TBD | TBD |
| 429/503/timeout | TBD | TBD | TBD |
| Per-node request and connection distribution | TBD | TBD | TBD |
| SQL connection wait and Redis hit rate | TBD | TBD | TBD |
| Duplicate financial effects | TBD | TBD | TBD |
| Reconciliation discrepancies | TBD | TBD | TBD |

## 06. Enterprise scenarios

### 6.1 Retail banking ingress

Use global WAF/edge for internet-facing traffic, regional private gateway for API policy and independently authenticated services. Customer profile and product catalog may use local-region derived reads. Payment POST resolves tenant/account ownership and checks authoritative SQL. Gateway never fabricates success from cache or transforms 503 into payment rejection. A payment accepted asynchronously returns 202 only after durable acceptance, with stable status URI. An unaccepted request may be retried with original key. External payment rail timeouts retain reservations and enter durable review according to Guide 05.

### 6.2 Corporate treasury and partner gRPC

Use mTLS partner certificate and explicit delegated entitlements; long-lived gRPC channels require client balancing or L7 routing, bounded streams, idle/overall deadlines and reconnect support. Terminating proxy must drain or explicitly close streams. A client reconnects with last confirmed sequence and stable operation identities. Restrict exports and stream authorization per tenant; no raw IBAN or customer ID in metric labels. For batch payroll, durable batch manifest plus per-item receipts; gateway request acknowledgement does not mean every salary posted.

### 6.3 Regional disaster recovery

Distinguish application availability from ledger availability. Region A loses database reachability while health endpoint still returns alive. Remove A from eligible write routing, do not blindly enable B. Verify replication and RPO, fence old owner, raise epoch, promote and verify authoritative ledger, then update routes. If the old owner cannot be fenced, halt affected writes; safe reads may continue under separate freshness policy. Reconcile acknowledged requests near failover boundary and external obligations. If promotion loses acknowledged history, do not assume retry cannot duplicate an external payment. Failback requires reseeding and higher epoch. A single database gate alone cannot establish exclusive authority across independent databases.

### 6.4 Canary on payment approval

Cohort 5% of eligible traffic to version 2, stable 95%, both same owner and supported schema. Verify approval policy, idempotency contract, exact journal movements, error classification and audit before expanding. Compare by business outcome not generic HTTP status; 409 insufficient funds is not a proxy outage. Never duplicate mutations for shadow testing. On abort, stop new v2 admissions, drain and query receipts; v1 handles recovery if contract-compatible. Irreversible commits are not rolled back by deployment rollback.

### 6.5 Tenant isolation and noisy neighbors

A high-volume corporate tenant can consume shared proxy queues and SQL pool. Use verified tenant-based limits, reserved capacity for critical payments, per-route concurrency budgets and dedicated shards where justified. Separate optional reporting cluster from payment processing, but ensure shared SQL capacity is actually isolated or budgeted. Session affinity can concentrate heavy tenants; use stateless API and durable session/workflow state. Redis session eviction must cause reauthentication or loss of optional preferences, not lost payment instruction.

### 6.6 Control plane failure

If Consul/etcd/Kubernetes API is unavailable, data plane may continue known endpoints within approved freshness window. Revoked identities and expired certs must not be accepted because registry is stale. New routing snapshots must have validated revision and controlled source; never let old snapshot overwrite new. Freeze administrative changes when state is ambiguous; reconcile actual endpoints and desired topology before resuming. Protect control plane with scoped credentials, audit, backups and tested restore.

## 07. Performance, security and operations

### Worked calculations (illustrative, not measurements)

1. **Little's Law:** 2,000 requests/s × 0.08 s = 160 average in-flight requests. Peak concurrency needs measured burst margin; do not set queue size to mean occupancy.
2. **N-1 capacity:** 5 replicas each sustainable 500/s = 2,500/s; after one loss 2,000/s. At 1,800/s remaining utilization 90%; if target 70%, require ceil(1800/(500×0.7))+1 = 7 replicas.
3. **Zone outage:** three zones with 4 nodes each at 300/s; losing one zone leaves 2,400/s. Target 70% after failure gives 1,680/s supported offered load before extra reserves.
4. **Connection skew:** 10 HTTP/2 client connections randomly across 4 backends, 100 streams each. Expected connections 2.5/backend, but one backend can receive several hundred more streams. Connection counts are not request counts; use L7 policy if necessary.
5. **Weighted allocation:** weights 5:3:2 at 2,000/s yield expected 1,000,600,400/s; a 500/s-capacity first node overloads despite balanced counts relative to weights. Derive weights from measured capacity.
6. **P2C local view:** sampling 2 distinct endpoints from 10 where 3 are overloaded gives chance both overloaded C(3,2)/C(10,2)=3/45=6.67%; assumes uniform sampling and perfect labels, not real algorithm performance.
7. **Rendezvous movement:** adding one equal-weight node to 8 moves expected 1/9=11.11% keys; a hot key may move far more traffic than key fraction. Do not apply hash redistribution to financial ownership without migration.
8. **Affinity skew:** 10 tenants each 100/s except one 1,000/s; tenant-pinned routes can exceed a 500/s node even when total 1,900/s fits four 500/s nodes. Split independent work, not authoritative invariants.
9. **Probe detection:** interval 3s, threshold 2, timeout 1s: worst approximate 7s from fault just after probe under simple start-to-start model; actual schedules vary. Add propagation and data-plane adoption.
10. **Probe load:** 20 gateways × 100 backends / 5s = 400 probes/s; a SQL query per probe can overload dependency. Cache/coalesce safe health evidence within bounded observation age.
11. **Canary sample:** 5% of 1,000/s for 10 min ≈30,000 requests; zero errors gives approximate 95% upper bound 3/30,000=0.01% assuming independent trials. Cohort correlation and rare paths invalidate simple confidence.
12. **Retry amplification:** 3 layers × 3 maximum attempts each gives 3³=27 deepest calls per logical request. Assign one retry owner and total attempt budget.
13. **Hedging:** 1,000 safe reads/s, 5% exceed threshold and start second request → up to 1,050 attempts/s before retries; cancelled losers may still execute. Reserve capacity, never hedge mutations.
14. **Deadline:** 500ms total less 80ms edge/application reserve gives 420ms; 150ms attempt, 50ms maximum backoff allows two attempts (350ms) but not three (550ms). Do not consume remaining budget on hopeless attempts.
15. **SQL pool ceiling:** 8 replicas plus 2 surge × 32 connections = 320 per independent pool. Two differently keyed pools double to 640. Compare SQL capacity and worker reserve, not just max pool settings.
16. **Gateway memory:** 4,000 concurrent requests × 64KiB buffered payload = 250MiB raw payload alone. Streaming and bounded bodies prevent unbounded growth; account for headers, TLS, runtime and proxy overhead.
17. **Cache outage:** 10,000/s, 90% hit →1,000 origin reads/s; outage →10,000/s, 10×. If origin admits 2,000/s, shed or serve approved stale reads; preserve payment budget.
18. **Drain time:** 20s maximum in-flight deadline + 8s discovery propagation + 5s safety margin = 33s grace, plus actual hook overhead. Streams require separate resumability contract; infinite streams cannot fit finite grace.
19. **Error budget:** 99.95% monthly request success at 10M eligible requests permits 5,000 bad outcomes. Separate accepted-payment correctness and read availability; zero tolerance for duplicate posting is not a percentage budget.
20. **Regional latency:** edge RTT 20ms, edge-to-origin RTT 60ms, service 40ms, database 10ms gives rough serial 130ms; cross-region dependency may add another RTT. Actual overlap and queueing require trace measurement.
21. **RTO decomposition:** detection 30s + authority/fencing 90s + recovery 120s + route propagation 30s + verification 60s = 330s sequential model. RPO is not inferred from this duration; inspect actual durable log position and receipts.
22. **Global availability:** two independent gateway instances each 99.9% available yield 1-(0.001)^2=99.9999% availability by count only. Shared DNS, certificate, SQL and configuration faults break independence.

### Observability and governance

Instrument end-to-end request duration including queue, DNS/connect/TLS, proxy duration, backend response, SQL transaction and downstream call. Use OpenTelemetry W3C context with trust-boundary baggage filtering. Record stable route template, cluster, destination group, region, version, status class, retry count, health state and applied config revision. Do not use raw request ID, tenant, URL query, account or token as metric label. Correlate via restricted trace/log access; redact sensitive headers and bodies. Metrics must distinguish logical requests from attempts, HTTP status from financial outcome, and health probes from business traffic. Track config push ACK/NACK, endpoint age, number eligible, ejection rate, queue occupancy, connection errors, TLS expiration, certificate rotation, cache fallback, SQL waits and reconciliation. SLO examples: eligible receipt reads p99 under 250ms, payment acceptance availability 99.95%, projection freshness p95 under 5s; these are proposed targets requiring workload and risk approval. Financial duplicate postings and unauthorized approvals trigger immediate incident independent of SLO burn.

### Operational runbooks

| Incident | Diagnose | Contain and recover | Evidence before close |
|---|---|---|---|
| No healthy backends | Probe status, network, SQL, config | Stop writes if authority absent; restore dependencies | Healthy route and receipts |
| Gateway 502/503 spike | Connect reset, timeout, config revision | Reduce optional traffic, restore last good config | Goodput and backend distribution |
| 429 spike | Queue/permit usage, tenant skew | Apply fair admission, add proven capacity | Critical-route capacity restored |
| Registry stale | Revision, lease, watch disconnect | Freeze changes, relist, validate endpoints | Applied revision and identity |
| DNS change ignored | TTL, resolver, pooled channels | Rotate/drain pools with bounded reconnect | New connections target correct endpoints |
| Hot backend | Per-node outstanding work, HTTP/2 streams | Adjust balancing unit or weights | Per-node p99 and utilization |
| Shared SQL outage | Waits, connectivity, gate | Avoid restart storm; pause writes, bound safe reads | Recovery and ledger checks |
| Redis outage | Cache errors, memory, replication | Bound origin fallback, shed optional reads | SQL reserve and cache warmup |
| Canary regression | Version cohort and error budget | Halt cohort, drain, rollback compatible code | Independent receipt comparison |
| Drain timeout | Active streams/requests | Close resumable streams, resolve unknown outcomes | No abandoned durable obligations |
| Certificate failure | Expiry, SAN, trust roots | Rotate verified certs; never disable verification | Peer identity and policy tests |
| Direct-origin bypass | Network path and auth logs | Block public backend access, revoke compromised credentials | Denied bypass tests |
| Regional partition | Ownership/replication/epoch | Fence old owner; only promote verified authority | Single writer, RPO and reconciliation |
| Ambiguous payment | Original request ID and SQL receipt | Query/replay same identity, never new instruction | Exact posting pair and outbox |
| Retry storm | Attempts/logical request and saturation | Disable redundant retries, shed traffic | Stable goodput and retry budget |
| Control-plane compromise | Audit config changes, identity | Freeze config, isolate credentials, restore trusted state | Signed/approved config and access review |

Security operations: manage TLS certs and JWT issuer metadata rotation; restrict registry writes to workload identity; separate control plane/admin plane from public listener; audit route changes; deploy least-privileged SQL stored procedure grants and read projections; protect Redis with TLS and ACLs. Validate URL path normalization, encoded slashes, Host and forwarded headers; prevent request smuggling via consistent HTTP parsing and patched proxy versions. Use WAF as defense in depth, not as substitute for application validation. Protect health endpoints from exposing detailed dependency failures to untrusted callers.

CI/CD: pin image digests, lock NuGet versions, scan dependencies and SBOM, validate config schema, test routes with synthetic identity, run real-provider concurrency tests, validate migrations on N-1, produce immutable artifact, roll to canary, compare SLO and reconciliation, approve expansion, retain audit trail. Config itself needs version control and progressive rollout. Maintain emergency rollback with compatibility checks. Benchmark baseline and candidate under equal offered load; reject improvement claims based solely on p50 or throughput with higher errors. No actual measured results are included.

## 08. Best practices and anti-patterns

| Anti-pattern | Consequence | Preferred control |
|---|---|---|
| Treat discovery as authorization | Rogue endpoint | Scoped registration and service identity |
| Registry call on every request | Critical path dependency | Validated cached snapshot |
| Ignore watch revision | Stale routes | List/watch with monotonic revision |
| Assume DNS TTL is failover bound | Persistent stale connections | Pool lifetime and draining |
| Hard-code ephemeral pod IP | Broken routing | Service DNS or discovery provider |
| Use liveness for SQL connectivity | Restart storm | Separate readiness |
| Probe every dependency per request | Overload | Bounded health sampling |
| Treat healthy as financial owner | Split brain | Resource-enforced epoch |
| Route write to nearest region | Wrong authority | Tenant owner mapping |
| Promote on gateway health | Lost/duplicate effects | Fenced promotion and reconciliation |
| Fail back by DNS reversal | Divergent histories | New governed migration |
| L4 round robin as request balancing | HTTP/2 skew | Match balancing unit |
| Use least connections for all traffic | Misleading load | Outstanding cost or request count |
| Static weights without measurement | Unequal saturation | Measured capacity and update policy |
| Use GetHashCode for stable routing | Restart remaps | Stable hash encoding |
| Sticky sessions as durability | Session loss | Shared durable workflow state |
| Affinity key from arbitrary header | Tenant abuse | Trusted normalized identity |
| Gateway implements ledger rules | Duplicated invariants | Owner enforces transaction |
| Unbounded BFF fan-out | Tail latency | Bulkhead and deadline |
| Forward arbitrary upstream URL | SSRF | Allowlisted routes |
| Trust client forwarded headers | Spoofed identity | Known proxies and overwrite |
| Disable TLS validation | Impersonation | Verified trust roots and SAN |
| mTLS implies user entitlement | Privilege escalation | Separate authz checks |
| Auth only at edge | Origin bypass | Backend identity verification |
| Log raw tokens | Credential leak | Redaction and restricted access |
| Rate limit only by IP | Shared NAT unfairness | Verified tenant and route budgets |
| Per-replica quota assumed global | Excess demand | Aggregate budget or distributed limiter |
| Infinite proxy queue | Memory and latency | Bounded admission |
| Retry all POSTs | Duplicate obligations | Stable identity and explicit safety |
| Retry in every layer | Amplification | One retry owner |
| Hedge financial commands | Duplicate load/effects | Safe reads only |
| Treat timeout as rejection | Incorrect retry/refund | Unknown outcome recovery |
| Eject all 5xx blindly | Fleet collapse | Classify errors and cap ejection |
| Mesh retries hidden | Budget violation | Inventory all layers |
| Assume ambient equals sidecar | Missing policy | Verify mode and waypoint |
| Unlimited streams | Exhausted sockets | Stream limits and resume |
| Ignore config NACK | Partial rollout | Applied revision observability |
| Mirror financial writes | Double processing | Sanitized safe shadows |
| Canary by arbitrary header | Untrusted cohort | Policy-owned cohort |
| Compare aggregate metrics only | Cohort bias | Route/version/region stratification |
| Roll back DB destructively | Lost committed effects | Expand-contract |
| Kill pod immediately | Lost response | Drain and receipt recovery |
| Assume preStop is extra grace | Premature termination | Budget within grace |
| Cache available funds for debit | Overspending | Atomic authoritative check |
| Redis outage causes unlimited SQL | Cascading failure | Origin bulkhead |
| Count HTTP 200 as settlement | False success | Business evidence |
| Ignore failed load iterations | Inflated benchmark | Offered and achieved load |
| Reconcile totals only | Equal wrong movements | Exact per-instruction reconciliation |

## 09. Testing and validation

The following is a verification plan, not executed results. Run each with documented versions, independent test state, bounded duration and expected outcome. For security and production identity tests use the secure extension, not loopback fixed actor. For control-plane and mesh tests provision corresponding supported infrastructure. Tests must assert durable facts separately from transport results.

| ID | Scenario | Expected invariant/evidence |
|---|---|---|
| T01 | RoundRobin homogeneous fleet | Approximate equal request counts |
| T02 | Weighted policy 5:3:2 | Proportional long-run counts within tolerance |
| T03 | P2C excludes unready | No unready selection in kernel |
| T04 | Empty eligible list | Controlled failure |
| T05 | HRW add member | Moved keys only to new member |
| T06 | HRW remove member | Unaffected keys remain |
| T07 | Hash repeat across process | Stable mapping |
| T08 | Hot key | Measure skew; no correctness assumption |
| T09 | HTTP/2 long-lived channel | Observe connection vs request imbalance |
| T10 | DNS change | New pooled connections resolve new endpoint |
| T11 | Registry watch reset | Relist and replace snapshot |
| T12 | Stale registry revision | Reject regression |
| T13 | Malicious registry address | Reject outside allowlist |
| T14 | Consul lease/check failure | Endpoint leaves eligible set |
| T15 | etcd compaction | Recover watch via fresh snapshot |
| T16 | EndpointSlice readiness false | New normal traffic stops after propagation |
| T17 | Pod terminating | Observe ready/serving/terminating |
| T18 | Startup slow | Startup probe protects liveness |
| T19 | SQL down | Readiness fails; liveness remains alive |
| T20 | Backend A killed | B handles eligible requests |
| T21 | All backends unavailable | No fabricated success |
| T22 | False-positive health | Backend still protects write gate |
| T23 | Outlier 5xx | Ejection bounded; capacity monitored |
| T24 | Shared backend dependency failure | No retry/ejection storm |
| T25 | Gateway config invalid | No partial unsafe config; observe rejection |
| T26 | Config reload in flight | In-flight behavior bounded |
| T27 | Concurrency limit reached | 429/explicit rejection |
| T28 | Optional Redis miss burst | SQL fallback bounded |
| T29 | Redis unavailable | Financial writes independent |
| T30 | Gateway deadline | Unknown outcome not final rejection |
| T31 | Lost HTTP response after commit | Same original receipt recovered |
| T32 | Duplicate simultaneous POST via A/B | Exactly one receipt and posting pair |
| T33 | Changed payload with same ID | Conflict; no added postings |
| T34 | Competing affordable debits | At most one if combined exceeds funds |
| T35 | Failure after debit | No partial state |
| T36 | Destination constraint error | Entire local transaction rolled back |
| T37 | Gate disabled | Reachable node cannot commit |
| T38 | Old epoch after new activation | Stale write rejected |
| T39 | Gate update while transaction active | Update waits for shared lock |
| T40 | Direct backend access secure extension | Unauthorized bypass denied |
| T41 | Forged forwarded identity | Not trusted |
| T42 | JWT wrong issuer/audience | Denied |
| T43 | Expired JWT | Denied |
| T44 | Missing resource scope | Denied |
| T45 | Cross-tenant receipt | No disclosure |
| T46 | Invalid peer certificate | TLS fails closed |
| T47 | Certificate rotation | No unauthorized peer accepted |
| T48 | Untrusted canary override | Ignored/rejected |
| T49 | Cohort stability | Same validated subject maps consistently |
| T50 | Canary aborted | New canary admissions stop |
| T51 | Blue-green compatibility | Both versions handle additive schema |
| T52 | Drain during commit | Recover via receipt; no duplicate |
| T53 | Regional failover simulation | Only verified owner writes |
| T54 | Failback plan | Higher epoch; no stale owner |
| T55 | Hedge safe read | Budget bounded, loser cancelled best effort |
| T56 | Payment retry policy | No blind proxy retry or hedge |
| T57 | Gateway dependency architecture | No SQL/ledger mutation dependency |
| T58 | Routing library architecture | No transport/data SDK dependency |
| T59 | Independent reconciliation | Exact receipt/posting/amount consistency |
| T60 | k6 overload | Offered vs goodput, errors and drops visible |
| T61 | Soak | No unbounded memory/socket growth |
| T62 | Mesh control plane outage | Known policy bounded by expiry |
| T63 | Telemetry collector outage | Business execution safe; telemetry loss visible |
| T64 | Recovery backlog | Drains within measured capacity |

Acceptance evidence: reproducible seed and topology, commit hash, SDK/package lock, container digests, config revision, test manifest, SQL reconciliation output, trace IDs under restricted storage, raw histogram exports and incident stop conditions. No knowledge assessment; these are engineering validation experiments. The implementation is educational and not production-certified.

## 10. Production readiness checklist

- [ ] Service identity and ownership documented independently of network address.
- [ ] Registry mutation ACLs and authentication configured.
- [ ] Endpoint revision, expiry, validation and relist behavior tested.
- [ ] DNS TTL and pooled connection lifetime aligned with migration requirements.
- [ ] Client versus server discovery chosen explicitly.
- [ ] Kubernetes EndpointSlice and termination behavior verified on deployed version.
- [ ] Startup, readiness and liveness checks have distinct semantics.
- [ ] Health probe load budgeted.
- [ ] Health does not establish financial write authority.
- [ ] L4/L7 and balancing unit explicitly chosen.
- [ ] Load algorithm evaluated on workload variance.
- [ ] Affinity not required for durable financial state.
- [ ] Zone and N-1 capacity demonstrated.
- [ ] Gateway routes and upstream destinations allowlisted.
- [ ] Gateway does not implement ledger invariants.
- [ ] BFF aggregation bounded by fan-out and deadline.
- [ ] Control/data/admin planes isolated.
- [ ] Config validation and applied revision observable.
- [ ] Public origin bypass blocked.
- [ ] TLS certificates validated and rotated.
- [ ] mTLS identity and application authorization distinct.
- [ ] JWT issuer, audience, lifetime, scope and tenant validated.
- [ ] Resource authorization enforced at backend.
- [ ] Forwarded headers trusted only from known proxies.
- [ ] CSRF/CORS policies tested where applicable.
- [ ] Rate limit and quota semantics documented across replicas.
- [ ] Per-route and per-tenant concurrency budgets enforced.
- [ ] Maximum body, header, stream and queue limits configured.
- [ ] Total deadlines and per-attempt budgets coordinated.
- [ ] One retry owner; financial retries preserve request identity.
- [ ] Hedging limited to approved safe reads.
- [ ] Circuit breaker and outlier behavior tested under shared outage.
- [ ] Cache fallback bounded and independent of financial writes.
- [ ] Connection pool aggregate includes rollout surge.
- [ ] Canary cohorts controlled and auditable.
- [ ] Shadow traffic cannot duplicate real mutations.
- [ ] Blue-green database schema compatibility verified.
- [ ] Connection draining and stream resumability tested.
- [ ] Financial transaction gate checks ownership epoch atomically.
- [ ] Regional promotion requires fencing and replication evidence.
- [ ] Failback uses new governed epoch and reconciliation.
- [ ] Original receipt recovery covers ambiguous commit.
- [ ] Exact posting and outbox reconciliation independent of HTTP results.
- [ ] Architecture and real-provider tests pass.
- [ ] Chaos experiments have blast-radius and stop conditions.
- [ ] Benchmark baselines measured, not invented.
- [ ] SLO and business correctness indicators separately defined.
- [ ] Operational runbooks rehearsed and release evidence approved.

## 11. Architecture Decision Record

**ADR-DS-009 — Health-aware traffic routing with independent financial authority**

Status: Proposed. Context: enterprise banking APIs need scalable ingress, dynamic service discovery, controlled rollout and regional recovery without treating network reachability as authorization or financial ownership. Options: direct static clients; DNS/Service VIP; application gateway; full mesh; combined global and regional ingress with targeted mesh. Decision: prefer stable service DNS/Kubernetes Service for simple internal transport, YARP for .NET extensible reverse proxy laboratory, managed edge/API policies where operationally justified, mesh only for concrete east-west security/routing requirements. Select P2C or least requests for measured homogeneous HTTP workloads; use weighted/locality policies when capacity warrants. Use independent tenant/resource authorization, durable request identity, SQL transaction and epoch gate for financial commands. No automatic unsafe retries, hedging or live mutation mirroring. Deploy compatible versions with canary and drain; promote regions only after exclusive ownership and recovery evidence. Consequences: extra policy/config management and gateway availability obligations; financial writes may become unavailable during ambiguous authority, which is intentional. Alternative considered: global active-active financial write routing rejected absent proven partitioned ownership or escrow protocol. Revisit when traffic, latency, mesh policy needs, tenant skew, residency, RPO/RTO or operational cost change materially. Evidence: T01–T64, reconciliation, measured capacity and runbooks. Owners: platform, payments, security and SRE (roles, not named personnel).

Reusable ADR template: title/status/date; business invariant; context and failure model; options with measured trade-offs; chosen topology and identity contract; health and authority semantics; migration/rollback; capacity/security; consequences; verification and owners; review triggers. Explicitly record unverified assumptions and exceptions. ADR approval is not implementation certification.

## 12. Official technical references

Selected YARP, Kubernetes, Azure architecture and Istio references were retrieved during authoring. The remaining links are official further-reading starting points; verify exact deployed version and SKU before applying. No claim that every reference was individually opened.

### Microsoft and .NET

- [YARP overview](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/yarp-overview?view=aspnetcore-10.0)
- [YARP configuration files](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-files?view=aspnetcore-10.0)
- [YARP load balancing](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/load-balancing?view=aspnetcore-10.0)
- [YARP destination health checks](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/dests-health-checks?view=aspnetcore-10.0)
- [YARP middleware](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/middleware?view=aspnetcore-10.0)
- [YARP authentication and authorization](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/authn-authz)
- [YARP configuration providers](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-providers)
- [YARP session affinity](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/session-affinity)
- [YARP transforms](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/transforms)
- [API gateways](https://learn.microsoft.com/en-us/azure/architecture/microservices/design/gateway)
- [Azure load balancing options](https://learn.microsoft.com/en-us/azure/architecture/guide/technology-choices/load-balancing-overview)
- [Application delivery and performance](https://learn.microsoft.com/en-us/azure/networking/design-guide/app-delivery)
- [Mission-critical global HTTP ingress](https://learn.microsoft.com/en-us/azure/architecture/guide/networking/global-web-applications/mission-critical-global-http-ingress)
- [Application Gateway and APIM reference architecture](https://learn.microsoft.com/en-us/azure/architecture/reference-architectures/apis/protect-apis)
- [Front Door before APIM](https://learn.microsoft.com/en-us/azure/api-management/front-door-api-management)
- [API Management backends](https://learn.microsoft.com/en-us/azure/api-management/backends)
- [Azure Front Door overview](https://learn.microsoft.com/en-us/azure/frontdoor/front-door-overview)
- [Application Gateway overview](https://learn.microsoft.com/en-us/azure/application-gateway/overview)
- [Backends for Frontends](https://learn.microsoft.com/en-us/azure/architecture/patterns/backends-for-frontends)
- [Gateway routing pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/gateway-routing)
- [Gateway aggregation pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/gateway-aggregation)
- [Circuit breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
- [Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
- [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
- [ASP.NET Core health checks](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/health-checks?view=aspnetcore-10.0)
- [ASP.NET Core rate limiting](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
- [ASP.NET Core request timeouts](https://learn.microsoft.com/en-us/aspnet/core/performance/timeouts?view=aspnetcore-10.0)
- [Proxy and load balancer configuration](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/proxy-load-balancer?view=aspnetcore-10.0)
- [JWT bearer authentication](https://learn.microsoft.com/en-us/aspnet/core/security/authentication/configure-jwt-bearer-authentication?view=aspnetcore-10.0)
- [HTTP client guidelines](https://learn.microsoft.com/en-us/dotnet/fundamentals/networking/http/httpclient-guidelines)
- [.NET HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
- [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
- [EF Core testing strategy](https://learn.microsoft.com/en-us/ef/core/testing/choosing-a-testing-strategy)
- [SQL Server application locks](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
- [SQL Server availability groups](https://learn.microsoft.com/en-us/sql/database-engine/availability-groups/windows/overview-of-always-on-availability-groups-sql-server)
- [Distributed caching](https://learn.microsoft.com/en-us/aspnet/core/performance/caching/distributed?view=aspnetcore-10.0)

### Platform, protocols and engineering tools

- [Kubernetes Services](https://kubernetes.io/docs/concepts/services-networking/service/)
- [Kubernetes EndpointSlices](https://kubernetes.io/docs/concepts/services-networking/endpoint-slices/)
- [Kubernetes pod termination](https://kubernetes.io/docs/concepts/workloads/pods/pod-termination/)
- [Kubernetes probes](https://kubernetes.io/docs/concepts/configuration/liveness-readiness-startup-probes/)
- [Kubernetes DNS](https://kubernetes.io/docs/concepts/services-networking/dns-pod-service/)
- [Consul service discovery](https://developer.hashicorp.com/consul/docs/discover)
- [Consul agent service API](https://developer.hashicorp.com/consul/api-docs/agent/service)
- [etcd API guarantees](https://etcd.io/docs/v3.5/learning/api_guarantees/)
- [etcd API overview](https://etcd.io/docs/v3.5/learning/api/)
- [Envoy architecture](https://www.envoyproxy.io/docs/envoy/latest/intro/arch_overview/arch_overview)
- [Envoy outlier detection](https://www.envoyproxy.io/docs/envoy/latest/intro/arch_overview/upstream/outlier)
- [NGINX upstream module](https://nginx.org/en/docs/http/ngx_http_upstream_module.html)
- [Istio ambient data plane](https://istio.io/latest/docs/ambient/architecture/data-plane/)
- [Istio destination rules](https://istio.io/latest/docs/reference/config/networking/destination-rule/)
- [Istio virtual services](https://istio.io/latest/docs/reference/config/networking/virtual-service/)
- [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
- [RFC 9110 HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9113 HTTP/2](https://www.rfc-editor.org/rfc/rfc9113)
- [RFC 8446 TLS 1.3](https://www.rfc-editor.org/rfc/rfc8446)
- [W3C Trace Context](https://www.w3.org/TR/trace-context/)
- [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
- [Testcontainers for .NET](https://dotnet.testcontainers.org/)
- [BenchmarkDotNet](https://benchmarkdotnet.org/)
- [k6 arrival rate executors](https://grafana.com/docs/k6/latest/using-k6/scenarios/concepts/arrival-rate-vu-allocation/)

**Validation status:** structural checks only. SDK, Docker and sqlcmd are unavailable in the authoring environment. Compile the examples, run SQL scripts after applying the explicit gate modification, validate manifest/config schemas and verify all runtime behavior in an isolated environment. The sample is not a deployable production repository; dynamic registry provider, canary integration in YARP, real JWT/mTLS, actual HA promotion, broker delivery, complete financial accounting and Testcontainers fixture are extensions. No measured benchmark or production readiness claim is made.
