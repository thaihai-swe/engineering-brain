# Distributed Rate Limiting, Backpressure & Flow Control Decision Guide

> Phase 03 · Guide 11 · Enterprise Engineering Knowledge Base · ADR-DS-011 (proposed)
>
> Baseline: C# 14 / .NET 10 / ASP.NET Core 10 / EF Core 10 / SQL Server 2022 compatibility 160 / Redis. Synthetic SGD minor-unit ledger. No knowledge assessment; laboratories and engineering verification only.

Companion guides: [Fundamentals](distributed-systems-fundamentals-decision-guide.md), [Network protocols](distributed-communication-network-protocols-decision-guide.md), [Replication](distributed-data-replication-consistency-decision-guide.md), [Consensus](distributed-consensus-coordination-decision-guide.md), [Saga](distributed-transactions-saga-patterns-decision-guide.md), [Messaging](distributed-messaging-event-driven-architecture-decision-guide.md), [Sharding](distributed-data-partitioning-sharding-decision-guide.md), [Caching](distributed-caching-state-management-decision-guide.md), [Gateway](distributed-service-discovery-load-balancing-api-gateway-decision-guide.md), [Resilience](distributed-resilience-fault-tolerance-decision-guide.md), [Backend concurrency](backend-concurrency-asynchronous-programming-decision-guide.md).

**Scope and evidence:** core SQL adapted from Guide 10; new rate-control algorithms, quota allocation model and experiments follow. Code blocks are source examples to assemble in a disposable environment, not a shipped application. No runtime, SQL, Redis, Kubernetes, chaos or performance results are claimed. All capacity numbers are hypothetical. The local API is fixed tenant 1, unauthenticated and loopback-only. Distributed quota scripts are traffic protection, not financial or contractual accounting. Exact package patches and image digests must be selected, recorded and tested before use.

## 01 — Core principles and mental models

### 1.1 Protect useful work, not offered traffic

A service receives offered load, admits some of it, executes a bounded subset, and returns successful **useful** results. Rate limiting caps admissions over time. Concurrency limiting caps simultaneous occupancy. Backpressure signals that a downstream cannot accept more work now. Load shedding refuses optional or unaccepted work to preserve useful throughput. Traffic shaping delays work to smooth bursts; policing rejects or marks excess. Throttling is an umbrella term. A retry is new offered work even if it represents the same business identity. A payment already durably accepted is an obligation, not a disposable HTTP request.

| Quantity | Units | Example | Control |
|---|---|---|---|
| Offered rate | requests/s | 3,000 | gateway policing |
| Admitted rate | requests/s | 1,000 | tenant and global quota |
| Occupancy | simultaneous operations | 50 SQL calls | concurrency permits |
| Queue depth | items | 500 messages | bounded queue |
| Queue age | seconds | oldest 12 s | deadline or backlog SLA |
| Goodput | correct unique results/s | 900 payments/s | end-to-end measurement |
| Work cost | normalized tokens | report costs 10 | weighted quota |

One HTTP call can fan out to many database operations. One broker message can require multiple expensive steps. Quotas must specify the resource, unit, identity, scope, burst, time horizon, failure policy and accounting point. A quota on HTTP calls is not a cap on transferred money. Monetary limits must be validated transactionally against authoritative balances and business rules. Never use a Redis traffic token as permission to debit funds.

### 1.2 Model the feedback loop

```mermaid
flowchart LR
 A[Offered load] --> B[Admission]
 B --> C[Bounded queue]
 C --> D[Worker permits]
 D --> E[Dependency]
 E --> F[Useful committed effect]
 E -->|Slowdown| G[Occupancy rises]
 G --> H[Queue age and timeouts]
 H -->|Unbounded retries| A
 H -->|Controlled feedback| B
```

If latency doubles at the same admission rate, mean occupancy doubles. A limiter permitting 1,000 requests/s cannot protect a pool of 30 connections if each request spends 100 ms holding one. If retries amplify load, queues expand, deadlines expire and the system expends CPU on work whose caller no longer wants it. Control the feedback before saturation. Distinguish an observed completion rate from capacity: a service doing 1,000 attempts/s and 300 unique correct commits/s has only 300 commits/s of financial goodput.

### 1.3 Safety, liveness and financial boundaries

Safety: balances never become negative in the modeled subledger; each accepted request identity has at most one committed posting pair; no accepted settlement obligation silently disappears. Liveness: under restored capacity and dependencies, accepted obligations progress or enter a visible governed review state. A rejected request before admission is not an accepted instruction. After commit, a dropped response creates an unknown outcome until the durable receipt is checked. Even a 429 on a later retry cannot establish that a previous attempt failed. Keep the status lookup path independently budgeted. Define retention for request IDs beyond the maximum replay horizon; never change payload on retry.

```mermaid
stateDiagram-v2
 [*] --> Offered
 Offered --> Rejected: admission denied
 Offered --> Admitted: permit acquired
 Admitted --> Committed: SQL commit
 Admitted --> Unknown: transport failure
 Unknown --> Committed: receipt verified
 Unknown --> Admitted: same identity replay
 Committed --> PendingDelivery: durable outbox
 PendingDelivery --> Completed: consumer evidence
 PendingDelivery --> Review: recovery exhausted
```

## 02 — Architecture and internal mechanisms

### 2.1 Algorithms and exact contracts

**Fixed window:** bucket `floor(t/W)`; accept cost c if count+c <= L; atomically increment. Example 100 requests/minute: 100 just before boundary and 100 just after can yield 200 in a tiny interval. Use server time and expiry. Do not use separately issued INCR and EXPIRE without handling process loss between calls. A rejected attempt may or may not count, by policy; document this.

**Sliding window log:** maintain timestamps for accepted units in `(t-W,t]`, remove older entries, accept if total cost plus requested cost <= L. With unit cost a sorted set of unique request-attempt IDs is enough; timestamp alone is not unique. For weighted cost maintain an atomic sum and per-entry cost or use another algorithm. Memory O(L) per active key, pruning cost proportional to expired entries. Cap log size, request identity length and script work; do not use arbitrary attacker-supplied keys. A repeated attempt ID must not unintentionally bypass counting unless the policy explicitly deduplicates admissions.

**Sliding window counter:** estimate usage = current + previous*(1-elapsed/W). Example previous 80, current 30, 25% elapsed: estimated 90. With limit 100, cost 11 denied. This assumes uniform arrivals in previous window; concentrated bursts can make it under- or overestimate. A segmented ring (e.g. ten 6-second segments) trades memory for smaller boundary error, not exact log semantics.

**Token bucket:** capacity B, refill r tokens/s, credit at t = min(B, old credit + r*elapsed); admit c <= credit, then subtract c. Long interval bound B+r*t from a full bucket, not a strict sliding-window maximum. Example B=20, r=10/s, requests cost 3: six immediate admits, two tokens remain; another cost 3 needs 100 ms. A token bucket allows bursts. ASP.NET Core's implementation replenishes in configured periods, so discrete replenishment differs from continuous math.

**Leaky bucket:** distinguish a paced queue shaper (enqueue within capacity, release at rate r; delay and overflow policy) from a meter that tracks excess burst as fluid debt. Shaping consumes memory and adds delay, so use bounded waiting and cancellation; do not hold a database connection while waiting. A 40-item queue drained at 20/s implies up to roughly two seconds of queue residence without further stalls.

**GCRA:** theoretical arrival time TAT, interval T=1/r, burst B >= 1 for unit requests. With cost c <= B, calculate candidate=max(TAT,t)+c*T; accept if candidate <= t+B*T, store candidate; otherwise retry delay=max(0,candidate-t-B*T). For unit cost equivalent eligibility `t >= TAT-(B-1)*T` when debt exists. TAT persists until debt drains; weighted costs advance by c*T. Example r=5/s, B=3, t=0: accepts three unit arrivals TAT=0.2,0.4,0.6; fourth waits 0.2s. Unlike a shaper it rejects early arrivals rather than delaying them. Round time and cost conservatively; never reset debt early due to a too-short TTL.

```mermaid
flowchart LR
 R[Request cost] --> T{Tokens enough?}
 T -->|Yes| A[Consume tokens]
 T -->|No| N[Reject with wait estimate]
 C[Elapsed monotonic time] --> F[Refill to capacity]
 F --> T
```

A full bucket after inactivity is intended; a full bucket after eviction or failover may violate policy. A failed response to a limiter call is ambiguous: Redis may have spent a permit. Repeating blindly can double-charge; returning an unavailable response is conservative. For strict accounting use a durable operation receipt. Traffic quotas often accept bounded loss or overcount; articulate the tolerance.

### 2.2 Local, distributed and hierarchical limits

A per-process limit L across N identical instances admits up to N*L in a window or long-run rate (subject to algorithm). Autoscaling and rolling surge change the envelope. An API gateway shared by multiple replicas is also distributed; local counters at each gateway are not global counters. Shared Redis offers one atomic primary decision per key group, but asynchronous failover can lose writes. Strong global contractual limits require a durable linearizable authority, or bounded nonoverlapping permit allocations with durable spending. Do not call a probabilistic limiter a strict limit.

```mermaid
flowchart TD
 A[Authenticated tenant and operation] --> B[Edge abuse protection]
 B --> C[Global service budget]
 C --> D[Tenant budget]
 D --> E[Operation weighted quota]
 E --> F[Local concurrency gate]
 F --> G[SQL or broker pool]
 G --> H[Durable completion]
```

Hierarchical quota semantics: all constraints must pass. An atomic check-and-consume of all relevant buckets prevents partial charges. A sequential check of independent stores can consume earlier budgets when a later gate rejects; this is conservative capacity leakage, not necessarily unsafe, but report it and avoid unreliable refund logic. When global and tenant keys are on different Redis Cluster slots, Lua cannot atomically operate across them. Putting all keys in `{quota}` enables atomicity but concentrates traffic and memory on one slot. Alternative: per-cell budget allocation, tenant keys per cell, and a governed central allocator. Tenant fairness requires capacity reservations and borrowing rules, not just a global limit.

Weighted quotas: charge 1 token for cached lookup, 4 for origin read, 10 for a report, and 2 for a payment acceptance only if measured cost supports those ratios. Apply policy using server-known route and estimated request size, never a cost supplied by untrusted caller. Reconcile estimated vs actual work to tune weights; cap expensive inputs separately. A quota on bytes protects bandwidth, not SQL locks. Measure multiple dimensions.

### 2.3 Distributed allocations and escrow permits

A controller can issue nonoverlapping rights: for epoch E and window W, total allocated <= global cap. Example global 10,000 units/min: cell A gets 4,000, B 3,000, C 2,000, reserve 1,000. Each cell durably consumes within its allocation. Unreachable cell retains its unused rights until proven revocation or epoch transition; do not reissue them based only on timeout. Allocation receipts contain epoch, window, cell, grant ID and amount. Expiry requires bounded clock uncertainty or explicit fencing at spend boundary. Local token bucket refill must be drawn from remaining grant; it cannot independently replenish an unlimited quota. A lease is not proof that an isolated process stopped. A restart cannot reset consumed quota. If grants are persisted on two stores, recovery must prevent duplicate issuance and spending; a single transactional authority is the simplest strict alternative. Window transitions must be fenced; cross-window boundary bursts remain allowed unless stricter policy is specified.

```mermaid
flowchart TD
 A[Durable allocation authority] -->|Grant 4000| B[Cell A]
 A -->|Grant 3000| C[Cell B]
 A -->|Grant 2000| D[Cell C]
 A --> E[Reserve 1000]
 B --> F[Durable spending receipts]
 C --> F
 D --> F
 F --> G[Reconcile allocations and spend]
```

Escrow trades utilization for partition availability. A cell with exhausted allocation must reject, wait for verified new grant, or use a separately allocated emergency budget; it must not mint permits. Distinguish business escrow (funds) from admission escrow (work units). An allowance for 1,000 payment API calls says nothing about total money authorized.

### 2.4 Redis execution and clocks

Redis executes Lua atomically relative to other commands on the executing server. Atomic execution is not rollback: an error after a write may leave earlier writes applied. Validate inputs and read all needed state before mutation; bound script complexity, use EVALSHA with NOSCRIPT fallback if needed, and avoid unbounded loops. Redis Cluster has 16,384 hash slots; same-slot hash tags enable multi-key scripts. A global key creates a hot slot even in a 100-node cluster. Use separate Redis capacity for limiter state vs evictable caches, access restrictions, TLS and noeviction where appropriate. A noeviction OOM is an availability event; do not silently recreate full quota. Primary time from TIME removes client clock skew but is wall time; failover, NTP steps and clock jumps still matter. Clamp backward time to the last observed time for a surviving bucket; forward jumps can create premature refill. Strict quotas need a stronger clock and authority design. Avoid claiming Lua or WAIT gives durable linearizability across failover.

### 2.5 Concurrency and adaptive control

A semaphore or concurrency limiter acquires a permit before work and releases in finally after actual resource use completes. Cancellation of the caller is not proof a remote operation stopped. Bound waiting or use zero-wait rejection; ensure disposal on success, fault and cancellation. A single global semaphore can starve settlement behind reports. Separate permits by dependency and operation, budget their sum against the same actual connection pool. Deployment surge counts. Dedicated SQL pools require separate connection strings, but SQL server CPU and IO remain shared.

AIMD: on sustained overload, multiply target by beta (e.g. 0.7); on sustained healthy intervals, add 1. Enforce min/max and hysteresis, use jitter across controllers, never cancel accepted work merely to lower a cap. Gradient controller: compare current latency to a low-load baseline; ratio `baseline/current` below 1 signals queueing. Teaching policy `next = clamp(floor(current*min(1, baseline/observed)) + headroom, min, max)` is not a complete production controller; smoothing, minimum samples, request mix, warmup and outlier handling are necessary. A high baseline caused by saturation can hide overload; periodically recalibrate under safe conditions. Avoid increasing on missing telemetry. Independent controllers may synchronize and oscillate; fixed hard ceiling remains mandatory.

### 2.6 Queueing and flow control

Little's Law L=lambda*W for a stable system with consistent boundaries and long-run averages. If 800 requests/s and mean 50 ms residence, average 40 requests occupy the boundary. M/M/1 toy queue assumes Poisson arrivals, exponential service, one server and stationary load: W=1/(mu-lambda), utilization rho=lambda/mu. At mu=100/s, lambda=90/s, W=100 ms; at lambda=99/s W=1 s. At >=100 no steady state. Real services have heavy tails, finite queues, multiple servers, locks and dependency contention; use measured distributions and arrival-rate tests.

TCP receive window limits bytes receiver can buffer; congestion window protects network path. HTTP/2 and QUIC have stream and connection flow control; neither understands database work costs. Reactive Streams demand (`request(n)`) bounds upstream emissions in a compliant chain; cancellation and terminal events must propagate. A push-only source that cannot pause needs explicit buffer/drop/error semantics. `IAsyncEnumerable<T>` provides pull-style application iteration, but underlying producer may prefetch; verify it. A bounded Channel with Wait full mode can backpressure producers that await WriteAsync; unbounded producer tasks waiting outside the channel still consume memory. Use TryWrite for optional work; never silently drop accepted payments. Broker prefetch bounds unsettled deliveries, not necessarily total memory if payloads vary. Acknowledge after durable commit. Long waits may expire message locks; acquire work permits before pulling or configure small prefetch and renew safely. Stop consuming when capacity is exhausted, not ack-and-discard.

```mermaid
flowchart LR
 P[Producer] -->|Demand or credit| Q[Bounded buffer]
 Q --> C[Consumer pool]
 C --> D[Durable effect]
 D -->|Ack after commit| P
 Q -->|Full| P
```

Priority queues: strict priority can starve low-priority work. Reserve minimum capacity for each critical class and cap emergency traffic. Weighted fair queuing approximates fluid fairness by virtual finish time F=max(V,previousF)+cost/weight; choose smallest finish time. Deficit round robin adds quantum per class each round and consumes deficit by cost; bound deficit and queue sizes. Both need tenant classification, controlled key cardinality, handling of idle queues and realistic cost estimates. Fairness in requests may be unfair in CPU, bytes or locks. Separate accepted settlement work from best-effort notifications; settlement age and clearing exposure should influence escalation, never bypass financial controls.

### 2.7 HTTP and overload signaling

429 Too Many Requests indicates a quota policy refusal; 503 Service Unavailable indicates temporary service capacity/dependency unavailability. Return a stable Problem Details type and Retry-After (integer seconds or HTTP-date) only when meaningful; avoid exposing other tenant usage. A client respects remaining deadline, retry safety and jitter; Retry-After is not permission to retry a financial command under a new ID. If commit may have occurred, provide an explicit unknown outcome code and receipt lookup. Rate limit status lookups separately with a protected floor so clients can resolve accepted obligations. Gateway and downstream limits are complementary: the gateway cannot know every SQL resource bottleneck; propagate identity via authenticated channels and validate authorization again downstream.

```mermaid
sequenceDiagram
 participant C as Client
 participant G as Gateway
 participant A as Payment API
 participant S as SQL
 C->>G: Stable request ID
 G->>A: Authenticated request
 A->>S: Conditional transaction
 S-->>A: Commit receipt
 Note over A,C: Response lost
 C->>G: Query original receipt
 G->>A: Protected lookup lane
 A->>S: Read receipt
 S-->>C: Durable outcome via API
```

## 03 — Capability comparison matrices

| Algorithm | State per key | Burst behavior | Accuracy | Best fit |
|---|---|---|---|---|
| Fixed window | O(1) | Boundary double burst | Exact aligned window | Simple coarse quotas |
| Sliding log | O(L) | Exact trailing interval | Exact if atomic | Small strict rolling rate |
| Sliding counter | O(1) or segments | Approximate | Distribution-dependent | High-volume fairness |
| Token bucket | O(1) | Configured B | Exact model within clock/storage assumptions | API policing |
| Leaky shaper | O(queue) | Smooth departures | Scheduler-dependent | Controlled batch export |
| GCRA | O(1) | Configured tolerance | Clock-dependent | Precise pacing meter |
| Concurrency | O(active leases) | Occupancy-bound | Resource lifetime-dependent | SQL and HTTP protection |

| Deployment | Scope | Failure behavior | Cost |
|---|---|---|---|
| ASP.NET Core local limiter | Process | Restart resets rate state | Low |
| YARP local route policy | Gateway process | Fleet multiplier | Low |
| Redis Lua single primary | Same slot group | Potential state loss on promotion | One network call |
| SQL durable quota ledger | Transaction boundary | Fail closed when authority unavailable | Locks and log writes |
| Escrow grant allocation | Cell within grant | Stranded rights under partition | Allocation/reconciliation |
| Broker prefetch | Consumer link | Redelivery on disconnect | Broker and memory overhead |
| Channel | Process | Volatile queued work lost on crash | Bounded memory |

| Workload | Rate policy | Concurrency policy | Failure action |
|---|---|---|---|
| Public catalog | Tenant token bucket | Origin bulkhead | Approved stale or 503 |
| Payment acceptance | Weighted tenant + global | Reserved SQL permits | 429 before acceptance, 503 unavailable |
| Receipt query | Protected quota | Separate read budget | Retry same lookup |
| Settlement worker | Durable scheduling | Reserved worker/rail capacity | Backpressure; preserve obligations |
| Reporting | Low-priority weighted | Separate pool | Defer or reject |
| Stream export | Byte rate shaper | Bounded active streams | Pause/cancel |

## 04 — Decision trees and selection criteria

```mermaid
flowchart TD
 A[Identify protected resource] --> B{Durable obligation already accepted?}
 B -->|Yes| C[Persist and backpressure; never discard]
 B -->|No| D{Rate or occupancy risk?}
 D --> E[Rate: token bucket or GCRA]
 D --> F[Occupancy: concurrency cap]
 E --> G{Strict global quota?}
 G -->|Yes| H[Durable authority or fenced grants]
 G -->|No| I[Local or Redis approximate quota]
 F --> J[Bound queue and deadline]
 H --> J
 I --> J
 C --> K[Reserved recovery capacity]
 J --> L[Measure goodput and fairness]
 K --> L
```

1. Establish objective: abuse protection, paid quota, network budget, database occupancy, fairness, or durable SLA. They are distinct policies.
2. Define identity from validated claims; choose bounded key cardinality and normalized route costs. IP address alone is unreliable behind NAT and proxies.
3. Choose allowed burst and interval. If contractual rolling limit, avoid fixed-window approximations. If low-latency API, favor rejection over long in-memory waits.
4. Determine acceptable quota loss or overcount during partitions. Strict policy fails closed or uses already allocated rights; optional read policy can use a deliberately smaller local emergency cap. Never fail open without a hard resource guard.
5. Reserve accepted-work capacity and independently budget receipt verification. Prevent tenant or workload starvation with enforceable minimums.
6. Calculate surviving capacity including zone loss and deployment surge; allocate local caps based on max fleet size or durable allocator.
7. Test error signals, clock changes, key eviction, timeout ambiguity, admission/commit races and dependency slowdown. Review measured goodput, not only rejected count.

## 05 — Practical implementation examples and laboratories

### Lab A — Environment, workload and algorithm kernels

Use an isolated SQL Server, Redis 7+ (validate chosen version), .NET 10 SDK and k6. On macOS use a supported SQL Server host or disposable remote VM if container architecture is unsupported. All services bind to loopback; no production data. Resolve and pin package patches and image digests. Set `ConnectionStrings__Bank`, `ConnectionStrings__Redis` via secrets/environment. SQL database FlowDecisionLab. Separate limiter Redis from cache workloads in production. Project assembly commands:

```bash
dotnet new sln -n FlowLab
dotnet new classlib -n Policies -f net10.0
dotnet new web -n Bank.Api -f net10.0
dotnet new xunit -n Bank.Tests -f net10.0
dotnet new web -n Gateway -f net10.0
dotnet sln add Policies Bank.Api Bank.Tests Gateway
dotnet add Bank.Api reference Policies
dotnet add Bank.Tests reference Policies
dotnet add Bank.Api package Microsoft.EntityFrameworkCore.SqlServer --version '10.*'
dotnet add Bank.Api package StackExchange.Redis
dotnet add Bank.Api package Microsoft.Extensions.Http.Resilience --version '10.*'
dotnet add Bank.Api package Microsoft.Extensions.Resilience --version '10.*'
dotnet add Gateway package Yarp.ReverseProxy
dotnet restore --use-lock-file
```

Create `Policies/TokenBucket.cs`. Thread-safe monotonic continuous bucket; validate finite parameters; a double is acceptable for soft capacity, not money. Costs exceeding burst are invalid rather than retryable. Caller supplies a bounded operation cost.

```csharp
namespace Policies;
public sealed class TokenBucket
{
    private readonly object sync = new();
    private readonly TimeProvider clock;
    private readonly double rate, burst;
    private double tokens;
    private long last;
    public TokenBucket(TimeProvider clock, double rate, double burst)
    {
        if (!double.IsFinite(rate) || !double.IsFinite(burst) || rate <= 0 || burst < 1)
            throw new ArgumentOutOfRangeException(nameof(rate));
        this.clock = clock; this.rate = rate; this.burst = burst;
        tokens = burst; last = clock.GetTimestamp();
    }
    public (bool Allowed, TimeSpan RetryAfter) TryTake(double cost)
    {
        if (!double.IsFinite(cost) || cost <= 0 || cost > burst)
            throw new ArgumentOutOfRangeException(nameof(cost));
        lock (sync)
        {
            var now = clock.GetTimestamp();
            tokens = Math.Min(burst, tokens + rate * Math.Max(0, clock.GetElapsedTime(last, now).TotalSeconds));
            last = now;
            if (tokens >= cost) { tokens -= cost; return (true, TimeSpan.Zero); }
            return (false, TimeSpan.FromSeconds((cost-tokens)/rate));
        }
    }
}
```

For extreme parameter values cap computed retry duration; lab uses rates 1–10,000 and bursts 1–100,000. Use monotonic time for duration, not UTC. Fixed window and exact log teaching kernels below accept deterministic monotonic ticks supplied by a single-threaded simulator; do not expose them directly to concurrent requests. The log uses unit costs and retains only admitted timestamps. Reject decreasing timestamps, prevent timestamp arithmetic overflow by bounding simulation domain.

```csharp
namespace Policies;
public sealed class FixedWindow(int limit, long width)
{
    private long window = -1; private int used;
    public bool Take(long t)
    {
        if (t < 0 || width <= 0 || limit <= 0) throw new ArgumentException();
        long w = t / width;
        if (w < window) throw new InvalidOperationException();
        if (w != window) { window = w; used = 0; }
        if (used == limit) return false;
        used++; return true;
    }
}
public sealed class SlidingLog(int limit, long width)
{
    private readonly Queue<long> q = new(); private long last = -1;
    public bool Take(long t)
    {
        if (t < 0 || t < last || width <= 0 || limit <= 0) throw new ArgumentException();
        last = t;
        while (q.TryPeek(out long old) && old <= t-width) q.Dequeue();
        if (q.Count >= limit) return false;
        q.Enqueue(t); return true;
    }
}
public sealed class Gcra(long interval, int burst)
{
    private long tat, last = -1;
    public bool Take(long t, int cost = 1)
    {
        if (t < 0 || t < last || interval <= 0 || burst <= 0 || cost < 1 || cost > burst)
            throw new ArgumentException();
        last = t;
        checked {
            long candidate = Math.Max(tat,t) + cost*interval;
            if (candidate > t + burst*interval) return false;
            tat = candidate; return true;
        }
    }
}
```

Experiment: limit 3, window 1000ms; send 3 at 999 and 3 at 1000. Fixed permits six, sliding permits three. GCRA interval 200ms burst 3: send four at t=0, then one at t=200. Expect true,true,true,false,true. For sliding counter implement two adjacent aligned buckets and fractional previous usage; compare against exact log for adversarial boundary bursts. For leaky shaper schedule releases every 50ms from a bounded queue, reject when full, record queue residence; contrast policing which never waits. Measure simulation accuracy separately from production capacity.

### Lab B — Authoritative SQL financial transaction and write gate

Adapted from Guide 10. Run once on disposable SQL Server with sqlcmd or SSMS. Receipt identity and signed posting pair are atomic with account updates and outbox. The epoch is trusted server configuration; only administrators update the gate. This does not fence a separately promoted database. No Redis dependency in procedure. Production remove injection flag, default epoch and direct DML permissions; add authenticated actor authorization, full accounting and real settlement workflow.

```sql
CREATE DATABASE FlowDecisionLab;
GO
ALTER DATABASE FlowDecisionLab SET COMPATIBILITY_LEVEL = 160;
ALTER DATABASE FlowDecisionLab SET QUERY_STORE = ON;
GO
USE FlowDecisionLab;
GO
CREATE TABLE dbo.WriteGate(Id int PRIMARY KEY CHECK(Id=1), Epoch bigint NOT NULL, Enabled bit NOT NULL);
INSERT dbo.WriteGate VALUES(1,1,1);
CREATE TABLE dbo.Account(
 TenantId int NOT NULL, AccountId int NOT NULL,
 OpeningMinor bigint NOT NULL CHECK(OpeningMinor>=0),
 BalanceMinor bigint NOT NULL CHECK(BalanceMinor>=0),
 Version rowversion,
 CONSTRAINT PK_Account PRIMARY KEY(TenantId,AccountId));
CREATE TABLE dbo.Receipt(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 SourceId int NOT NULL, DestinationId int NOT NULL,
 AmountMinor bigint NOT NULL CHECK(AmountMinor>0),
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 CONSTRAINT PK_Receipt PRIMARY KEY(TenantId,RequestId),
 CHECK(SourceId<>DestinationId),
 FOREIGN KEY(TenantId,SourceId) REFERENCES dbo.Account(TenantId,AccountId),
 FOREIGN KEY(TenantId,DestinationId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Posting(
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 Leg tinyint NOT NULL CHECK(Leg IN(1,2)), AccountId int NOT NULL,
 SignedMinor bigint NOT NULL CHECK(SignedMinor<>0),
 PRIMARY KEY(TenantId,RequestId,Leg),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId),
 FOREIGN KEY(TenantId,AccountId) REFERENCES dbo.Account(TenantId,AccountId));
CREATE TABLE dbo.Outbox(
 EventId uniqueidentifier NOT NULL DEFAULT NEWID() PRIMARY KEY,
 TenantId int NOT NULL, RequestId uniqueidentifier NOT NULL,
 CreatedUtc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
 SentUtc datetime2(3) NULL,
 UNIQUE(TenantId,RequestId),
 FOREIGN KEY(TenantId,RequestId) REFERENCES dbo.Receipt(TenantId,RequestId));
CREATE TABLE dbo.Catalog(
 TenantId int NOT NULL, ProductId int NOT NULL, Category int NOT NULL,
 DisplayName nvarchar(100) NOT NULL, Description nvarchar(1000) NOT NULL,
 PRIMARY KEY(TenantId,ProductId));
INSERT dbo.Account(TenantId,AccountId,OpeningMinor,BalanceMinor)
VALUES(1,1,100000,100000),(1,2,50000,50000),(2,1,100000,100000),(2,2,50000,50000);
WITH n AS (SELECT TOP (100000) ROW_NUMBER() OVER (ORDER BY (SELECT NULL)) n
 FROM sys.all_objects a CROSS JOIN sys.all_objects b)
INSERT dbo.Catalog(TenantId,ProductId,Category,DisplayName,Description)
SELECT 1,n,n%100,CONCAT(N'Product ',n),REPLICATE(N'x',500) FROM n;
GO
CREATE OR ALTER PROCEDURE dbo.PostTransfer
 @TenantId int,@RequestId uniqueidentifier,@SourceId int,
 @DestinationId int,@AmountMinor bigint,@InjectFailure bit=0,@Epoch bigint=1
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51000,'Transaction ownership required',1;
 SET XACT_ABORT ON;
 IF @TenantId IS NULL OR @TenantId<=0 OR @RequestId IS NULL OR @SourceId IS NULL
 OR @DestinationId IS NULL OR @SourceId=@DestinationId OR @AmountMinor IS NULL
 OR @AmountMinor NOT BETWEEN 1 AND 150000 THROW 51001,'Invalid transfer',1;
 BEGIN TRY
 BEGIN TRAN;
 IF NOT EXISTS(SELECT 1 FROM dbo.WriteGate WITH(HOLDLOCK) WHERE Id=1 AND Enabled=1 AND Epoch=@Epoch) THROW 51007,'Write authority unavailable',1;
 DECLARE @lock int, @resource nvarchar(255)=CONCAT('transfer:',@TenantId,':',@RequestId);
 EXEC @lock=sys.sp_getapplock @Resource=@resource,@LockMode='Exclusive',
   @LockOwner='Transaction',@LockTimeout=2000;
 IF @lock<0 THROW 51002,'Request lock unavailable',1;
 IF EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId)
 BEGIN
   IF NOT EXISTS(SELECT 1 FROM dbo.Receipt WHERE TenantId=@TenantId AND RequestId=@RequestId
     AND SourceId=@SourceId AND DestinationId=@DestinationId AND AmountMinor=@AmountMinor)
     THROW 51003,'Request payload conflict',1;
   COMMIT;
   SELECT @RequestId AS RequestId,CAST(1 AS bit) AS Replayed;
   RETURN;
 END;
 DECLARE @lo int=IIF(@SourceId<@DestinationId,@SourceId,@DestinationId),
 @hi int=IIF(@SourceId<@DestinationId,@DestinationId,@SourceId), @found int;
 SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND AccountId=@lo;
 IF @@ROWCOUNT<>1 THROW 51004,'Account missing',1;
 SELECT @found=AccountId FROM dbo.Account WITH(UPDLOCK,HOLDLOCK)
 WHERE TenantId=@TenantId AND AccountId=@hi;
 IF @@ROWCOUNT<>1 THROW 51004,'Account missing',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor-@AmountMinor
 WHERE TenantId=@TenantId AND AccountId=@SourceId AND BalanceMinor>=@AmountMinor;
 IF @@ROWCOUNT<>1 THROW 51005,'Insufficient funds',1;
 IF @InjectFailure=1 THROW 51006,'Injected failure',1;
 UPDATE dbo.Account SET BalanceMinor=BalanceMinor+@AmountMinor
 WHERE TenantId=@TenantId AND AccountId=@DestinationId;
 INSERT dbo.Receipt(TenantId,RequestId,SourceId,DestinationId,AmountMinor)
 VALUES(@TenantId,@RequestId,@SourceId,@DestinationId,@AmountMinor);
 INSERT dbo.Posting VALUES(@TenantId,@RequestId,1,@SourceId,-@AmountMinor),
                         (@TenantId,@RequestId,2,@DestinationId,@AmountMinor);
 INSERT dbo.Outbox(TenantId,RequestId) VALUES(@TenantId,@RequestId);
 COMMIT;
 SELECT @RequestId AS RequestId,CAST(0 AS bit) AS Replayed;
 END TRY
 BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
 END CATCH
END;
GO
```


The procedure owns its transaction, rejects ambient/implicit transactions, serializes equal request identities using a transaction-owned application lock, locks accounts in stable order, and checks available balance atomically. Rejection receipts are not persisted; a later retry can succeed after changed funds. Define the actual product contract before implementing terminal rejection. Signed postings model a simplified SGD subledger, not a complete general ledger. Reconciliation must compare exact legs rather than just totals.

### Lab C — Redis atomic hierarchical weighted token bucket

Place `quota.lua` in Bank.Api and copy to output or run from the working directory. Two same-slot keys implement a global and tenant bucket. Configuration is trusted and bounded to the lab; use a versioned namespace when parameters change. Server TIME in integer milliseconds; tokens measured in milli-tokens, refill rate in milli-tokens/ms equal to whole tokens/sec. Clamp backward timestamps for retained keys, cap elapsed time before multiplication, conservatively extend TTL for backwards-clock debt. Use integer arithmetic within IEEE754 exact integer range for configured bounds. Reject insufficient credit without changing either bucket. Both writes have a single atomic visibility boundary, but not transactional rollback on server errors. Redis key loss resets a bucket to full: explicitly soft quota only. Dedicated noeviction store and monitoring reduce, not eliminate, loss.

```lua
-- KEYS[1]=rl:{bank}:global:v1, KEYS[2]=rl:{bank}:tenant:1:v1
-- ARGV = global burst, global rate/s, tenant burst, tenant rate/s, cost
local gb,gr,tb,tr,c = tonumber(ARGV[1]),tonumber(ARGV[2]),tonumber(ARGV[3]),tonumber(ARGV[4]),tonumber(ARGV[5])
local function valid(n) return n and n>=1 and n<=100000 and n==math.floor(n) end
if not(valid(gb) and valid(gr) and valid(tb) and valid(tr) and valid(c)) or c>gb or c>tb or #KEYS~=2 or KEYS[1]==KEYS[2] then
  return redis.error_reply('invalid quota policy')
end
local tm=redis.call('TIME')
local now=tonumber(tm[1])*1000+math.floor(tonumber(tm[2])/1000)
local function read(k,b,r)
  local row=redis.call('HMGET',k,'credit','last')
  if (row[1] and not row[2]) or (row[2] and not row[1]) then error('partial quota state') end
  local credit=tonumber(row[1]) or b*1000
  local last=tonumber(row[2]) or now
  if credit<0 or credit>b*1000 or last<0 or last>9007199254740000 then error('invalid quota state') end
  local effective=math.max(last,now)
  local elapsed=math.min(effective-last,math.ceil(b*1000/r))
  return math.min(b*1000,credit+elapsed*r),effective
end
local g,gl=read(KEYS[1],gb,gr)
local t,tl=read(KEYS[2],tb,tr)
local charge=c*1000
if g<charge or t<charge then
  local gw=0; local tw=0
  if g<charge then gw=gl-now+math.ceil((charge-g)/gr) end
  if t<charge then tw=tl-now+math.ceil((charge-t)/tr) end
  return {0,math.max(gw,tw)}
end
local function write(k,credit,last,b,r)
  redis.call('HSET',k,'credit',credit-charge,'last',last)
  redis.call('PEXPIRE',k,math.ceil(b*1000/r)+math.max(0,last-now)+1000)
end
write(KEYS[1],g,gl,gb,gr); write(KEYS[2],t,tl,tb,tr)
return {1,0}
```

Run `redis-cli --eval quota.lua 'rl:{bank}:global:v1' 'rl:{bank}:tenant:1:v1' , 20 10 10 5 3`. Observe three immediate admissions for tenant burst 10, then a wait estimate (depending on elapsed time). Verify both keys share a slot using `CLUSTER KEYSLOT` on a cluster-enabled instance. Use an isolated Redis keyspace; delete only lab keys between runs. A script timeout at the client may mean the script executed; do not automatically retry to obtain a new permit. No script retry is required for correctness of traffic protection, and lost permit is acceptable under this policy. Forward clock jumps can over-refill; do not claim a strict global bound after time discontinuity or failover.

C# adapter `Bank.Api/Quota.cs` (top-level types separate from Program). Long-lived connection multiplexer; startup policy below is fail-closed for the quota service. Configure connection timeouts and ACLs. WaitAsync only bounds local waiting; pending Redis commands may finish later. No unbounded retry.

```csharp
using StackExchange.Redis;
public sealed class Quota(IConnectionMultiplexer mux, string script)
{
    public async Task<(bool Allowed,long WaitMs)> Take(int tenant, int cost, CancellationToken ct)
    {
        if (tenant != 1 || cost is < 1 or > 10) throw new ArgumentException();
        RedisKey[] keys = ["rl:{bank}:global:v1", $"rl:{{bank}}:tenant:{tenant}:v1"];
        RedisValue[] args = [20,10,10,5,cost];
        RedisResult result = await mux.GetDatabase().ScriptEvaluateAsync(script,keys,args)
            .WaitAsync(ct);
        var parts = (RedisResult[])result!;
        return ((long)parts[0] == 1,(long)parts[1]);
    }
}
```

### Lab D — ASP.NET Core local bulkheads, EF Core and distributed admission

The endpoint limiter represents per-node concurrency only; the Lua adapter represents shared soft rate. Separate payment and receipt lanes, and keep quota Redis calls inside bounded payment admission. The receipt endpoint does not require a Redis round trip. For real deployment authenticate before tenant classification, authorize account ownership in SQL, and use a finite key registry. No client-supplied tenant ID, weight or epoch. 429 means a known admission denial; 503 for local occupancy or dependency unavailability; SQL errors after dispatch generally mean outcome unknown except explicit business rejections. The receipt endpoint is authoritative, but a 404 means no receipt observed now, not proof a concurrent transaction cannot commit later.

```csharp
using System.Data;
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.RateLimiting;
using Microsoft.Data.SqlClient;
using Microsoft.EntityFrameworkCore;
using StackExchange.Redis;
var builder = WebApplication.CreateBuilder(args);
string sql = builder.Configuration.GetConnectionString("Bank") ?? throw new Exception("Bank missing");
string redis = builder.Configuration.GetConnectionString("Redis") ?? throw new Exception("Redis missing");
long epoch = builder.Configuration.GetValue<long>("WriteEpoch",1);
if (epoch<=0) throw new Exception("Invalid epoch");
builder.Services.AddDbContextFactory<BankDb>(o=>o.UseSqlServer(sql));
builder.Services.AddSingleton<IConnectionMultiplexer>(_=>ConnectionMultiplexer.Connect(redis));
builder.Services.AddSingleton(sp=>new Quota(sp.GetRequiredService<IConnectionMultiplexer>(),File.ReadAllText("quota.lua")));
builder.Services.AddRateLimiter(o=>{
    o.RejectionStatusCode=503;
    o.AddConcurrencyLimiter("payment",x=>{x.PermitLimit=4;x.QueueLimit=0;});
    o.AddConcurrencyLimiter("receipt",x=>{x.PermitLimit=4;x.QueueLimit=0;});
    o.AddConcurrencyLimiter("catalog",x=>{x.PermitLimit=2;x.QueueLimit=0;});
    o.OnRejected=async (c,ct)=>{
        c.HttpContext.Response.StatusCode=503;
        await c.HttpContext.Response.WriteAsJsonAsync(new {type="urn:bank:busy",status=503},ct);
    };
});
var app=builder.Build();
app.UseRateLimiter();
app.MapPost("/payments",async (Transfer x,Quota q,HttpContext http)=>{
    if(x.RequestId==Guid.Empty || x.SourceId==x.DestinationId || x.AmountMinor is <1 or >150000)
        return Results.BadRequest();
    using var budget=CancellationTokenSource.CreateLinkedTokenSource(http.RequestAborted);
    budget.CancelAfter(TimeSpan.FromSeconds(3));
    try {
        using var quotaBudget=CancellationTokenSource.CreateLinkedTokenSource(budget.Token);
        quotaBudget.CancelAfter(TimeSpan.FromMilliseconds(250));
        var permit=await q.Take(1,2,quotaBudget.Token);
        if(!permit.Allowed) {
            http.Response.Headers.RetryAfter=Math.Max(1,(long)Math.Ceiling(permit.WaitMs/1000d)).ToString(System.Globalization.CultureInfo.InvariantCulture);
            return Results.Problem(statusCode:429,type:"urn:bank:quota",title:"Quota exceeded");
        }
    } catch(Exception e) when(e is RedisException or OperationCanceledException) {
        return Results.Problem(statusCode:503,type:"urn:bank:quota-unavailable",title:"Admission unavailable");
    }
    try {
        await using var conn=new SqlConnection(sql);
        await conn.OpenAsync(budget.Token);
        await using var cmd=new SqlCommand("dbo.PostTransfer",conn){CommandType=CommandType.StoredProcedure,CommandTimeout=2};
        cmd.Parameters.Add("@TenantId",SqlDbType.Int).Value=1;
        cmd.Parameters.Add("@RequestId",SqlDbType.UniqueIdentifier).Value=x.RequestId;
        cmd.Parameters.Add("@SourceId",SqlDbType.Int).Value=x.SourceId;
        cmd.Parameters.Add("@DestinationId",SqlDbType.Int).Value=x.DestinationId;
        cmd.Parameters.Add("@AmountMinor",SqlDbType.BigInt).Value=x.AmountMinor;
        cmd.Parameters.Add("@Epoch",SqlDbType.BigInt).Value=epoch;
        await using var rd=await cmd.ExecuteReaderAsync(budget.Token);
        if(!await rd.ReadAsync(budget.Token)) throw new InvalidOperationException("Receipt absent");
        return Results.Ok(new {x.RequestId,Replayed=rd.GetBoolean(1)});
    } catch(SqlException e) when(e.Number is 51001 or 51003 or 51004 or 51005) {
        return Results.Problem(statusCode:e.Number==51001?400:409,type:"urn:bank:rejected",title:"Transfer rejected");
    } catch(Exception e) when(e is SqlException or OperationCanceledException or InvalidOperationException) {
        return Results.Problem(statusCode:503,type:"urn:bank:outcome-unknown",title:"Check original receipt",extensions:new Dictionary<string,object?>{{"requestId",x.RequestId}});
    }
}).RequireRateLimiting("payment");
app.MapGet("/payments/{id:guid}",async (Guid id,IDbContextFactory<BankDb> factory,CancellationToken ct)=>{
    await using var db=await factory.CreateDbContextAsync(ct);
    var r=await db.Receipts.AsNoTracking().SingleOrDefaultAsync(x=>x.TenantId==1 && x.RequestId==id,ct);
    return r is null ? Results.NotFound() : Results.Ok(r);
}).RequireRateLimiting("receipt");
app.MapGet("/catalog/{id:int}",async (int id,IDbContextFactory<BankDb> factory,CancellationToken ct)=>{
    await using var db=await factory.CreateDbContextAsync(ct);
    var r=await db.Products.AsNoTracking().Where(x=>x.TenantId==1 && x.ProductId==id)
        .Select(x=>new {x.ProductId,x.DisplayName}).SingleOrDefaultAsync(ct);
    return r is null?Results.NotFound():Results.Ok(r);
}).RequireRateLimiting("catalog");
app.Run();
public sealed record Transfer(Guid RequestId,int SourceId,int DestinationId,long AmountMinor);
public sealed class BankDb(DbContextOptions<BankDb> options):DbContext(options)
{
    public DbSet<ReceiptRow> Receipts=>Set<ReceiptRow>();
    public DbSet<ProductRow> Products=>Set<ProductRow>();
    protected override void OnModelCreating(ModelBuilder b){
        b.Entity<ReceiptRow>().ToTable("Receipt").HasKey(x=>new{x.TenantId,x.RequestId});
        b.Entity<ProductRow>().ToTable("Catalog").HasKey(x=>new{x.TenantId,x.ProductId});
    }
}
public sealed class ReceiptRow { public int TenantId{get;set;} public Guid RequestId{get;set;} public int SourceId{get;set;} public int DestinationId{get;set;} public long AmountMinor{get;set;} }
public sealed class ProductRow { public int TenantId{get;set;} public int ProductId{get;set;} public string DisplayName{get;set;}=""; }
```

Use `Max Pool Size=32;Connect Timeout=3;ConnectRetryCount=0;Encrypt=True` with valid server certificate configuration. The API's per-node permits 4+4+2=10, two nodes total 20 plus workers; if deployment surge permits four nodes, 40 exceeds assumed pool/resource budget. Pool size is per distinct connection string/process, not fleet capacity. EF receipt and catalog queries need explicit command timeouts and 503 mapping for production; lab uses caller cancellation and provider defaults. Connect at startup or handle lazy multiplexer creation failures at composition boundary; don't convert every configuration defect into a transient retry. For deterministic startup initialize before listening. Bind local only:

```bash
cd Bank.Api
# in two terminals, with connection strings and WriteEpoch=1 configured:
dotnet run --no-launch-profile --urls http://127.0.0.1:5081
dotnet run --no-launch-profile --urls http://127.0.0.1:5082
```

Send same UUID and exact payload to both nodes, spaced to fit rate limits. Then send changed amount with same UUID. Test 429 bursts and receipt lookup when Redis is stopped. Redis connection errors during dependency injection may yield startup/500 rather than controlled 503 in this minimal assembly; ensure readiness/warmup and exception mapping before production. Limit request body size, enforce JWT and protect route/tenant key derivation in real system. Endpoint policies rely on routing selecting endpoint; explicit `UseRouting` before rate limiter for applications with custom ordering.

### Lab E — YARP, hierarchical admission and resilience integration

YARP can apply ASP.NET Core named policies per route. It is not a global quota by itself. Gateway's quota protects edge bandwidth and backend's concurrency protects SQL; avoid duplicating same quota consumption at both layers. Example `Gateway/Program.cs`:

```csharp
using System.Threading.RateLimiting;
using Microsoft.AspNetCore.RateLimiting;
var b=WebApplication.CreateBuilder(args);
b.Services.AddRateLimiter(o=>{
    o.RejectionStatusCode=429;
    o.AddTokenBucketLimiter("edge",x=>{
        x.TokenLimit=40;x.TokensPerPeriod=20;
        x.ReplenishmentPeriod=TimeSpan.FromSeconds(1);
        x.AutoReplenishment=true;x.QueueLimit=0;
    });
});
b.Services.AddReverseProxy().LoadFromConfig(b.Configuration.GetSection("ReverseProxy"));
var app=b.Build();app.UseRateLimiter();app.MapReverseProxy();app.Run();
```

```json
{
  "ReverseProxy": {
    "Routes": {
      "bank": {"ClusterId":"nodes","Match":{"Path":"/{**rest}"},"RateLimiterPolicy":"edge"}
    },
    "Clusters": {
      "nodes": {"LoadBalancingPolicy":"PowerOfTwoChoices","Destinations":{
        "a":{"Address":"http://127.0.0.1:5081/"},
        "b":{"Address":"http://127.0.0.1:5082/"}
      }}
    }
  }
}
```

Run on loopback 5080. This deliberately simple gateway applies edge policy to all paths; production split receipt and settlement paths with reserved budgets and authentication, deny unknown routes, validate forwarded headers and TLS. Do not enable retries or hedging for payments at proxy. Optional per-tenant token bucket using `RateLimitPartition.GetTokenBucketLimiter` must use verified bounded tenant IDs and be composed with global policy; avoid unbounded partitions from random header values. Use `RateLimiter.CreateChained` for compatible limiters; earlier rate tokens may remain consumed when later limiter rejects (conservative). Concurrency leases are released on disposal. Rate middleware typically acquires one permit/request; custom weighted policy is necessary for multi-unit costs.

Standalone Polly outbound read-only client composition, not stacked with an independent duplicate retry pipeline:

```csharp
// In a separate host composition root with Microsoft.Extensions.Http.Resilience
using Microsoft.Extensions.Http.Resilience;
using Polly;
builder.Services.AddHttpClient("read-only",c=>{
    c.BaseAddress=new Uri("http://127.0.0.1:5099/");
    c.Timeout=Timeout.InfiniteTimeSpan;
}).AddStandardResilienceHandler(o=>{
    o.TotalRequestTimeout.Timeout=TimeSpan.FromSeconds(2);
    o.AttemptTimeout.Timeout=TimeSpan.FromMilliseconds(500);
    o.Retry.MaxRetryAttempts=1;
    o.Retry.Delay=TimeSpan.FromMilliseconds(100);
    o.Retry.UseJitter=true;
    o.Retry.DisableForUnsafeHttpMethods();
    o.RateLimiter.DefaultRateLimiterOptions.PermitLimit=4;
    o.RateLimiter.DefaultRateLimiterOptions.QueueLimit=0;
});
```

Verify standard handler retry predicates (including 429 and Retry-After) and circuit breaker sampling settings for pinned packages. Default HTTP strategy is not necessarily appropriate for overloaded downstream: override to avoid retrying admission rejection unless contract, deadline and budget permit. `Microsoft.Extensions.Resilience` supports named general-purpose Polly pipelines. Example standalone DI registration using Polly.RateLimiting (add package if not transitive):

```csharp
using Polly;
using Polly.RateLimiting;
builder.Services.AddResiliencePipeline("settlement-lookup", p => p
    .AddConcurrencyLimiter(permitLimit:4,queueLimit:0)
    .AddTimeout(TimeSpan.FromSeconds(2)));
```

Resolve reusable pipeline through `Polly.Registry.ResiliencePipelineProvider<string>` and execute only read/status lookup in this example. Catch `RateLimiterRejectedException` at caller boundary; do not retry limiter rejection in another nested loop. Actual transport cancellation may lag. Separate accepted settlement dispatch from optional read dependencies.

### Lab F — Bounded Channels, fair scheduling and adaptive admission

A channel is volatile; use it only for optional work or as an acceleration signal for independently persisted obligations. `TryWrite` with Wait mode returns false when full; Drop modes may report acceptance while discarding an item. Awaiting WriteAsync backpressures only callers that await; limit producers too. Example bounded worker pool for optional catalog warmups:

```csharp
using System.Threading.Channels;
public sealed class WarmupQueue
{
    private readonly Channel<int> queue=Channel.CreateBounded<int>(new BoundedChannelOptions(64){
        FullMode=BoundedChannelFullMode.Wait,SingleReader=false,SingleWriter=false});
    public bool Offer(int id)=>queue.Writer.TryWrite(id);
    public void Complete()=>queue.Writer.TryComplete();
    public Task Run(Func<int,CancellationToken,Task> load,CancellationToken ct)=>
        Task.WhenAll(Enumerable.Range(0,4).Select(_=>Consume(load,ct)));
    private async Task Consume(Func<int,CancellationToken,Task> load,CancellationToken ct){
        await foreach(var id in queue.Reader.ReadAllAsync(ct))
            await load(id,ct); // supervisor handles faults; do not silently lose durable jobs
    }
}
```

Use a supervised BackgroundService; if a worker faults, signal cancellation to siblings and restart with bounded backoff. Example intentionally leaves host lifecycle assembly to lab. With Wait mode and zero-wait Offer, overload returns false; caller may omit warmup. Use `await writer.WriteAsync(item,ct)` only when upstream waiting is itself bounded. Measure queued items and age, not just worker count.

For fairness use a deterministic deficit-round-robin teaching scheduler for finite per-class queues (single dispatcher, not thread-safe). Add quantum once per visit, consume multiple jobs while affordable, reset deficit when idle, rotate after visit. Costs and quanta are positive, bounded. A job can be more expensive than quantum, so retain deficit between rounds. Do not hold dispatcher locks while executing jobs.

```csharp
namespace Policies;
public sealed record Work(string Id,int Cost);
public sealed class FairQueue(int[] quanta,int capacityPerClass)
{
    private readonly Queue<Work>[] q=quanta.Select(_=>new Queue<Work>()).ToArray();
    private readonly long[] deficit=new long[quanta.Length];
    private int cursor; private bool visiting;
    public bool Offer(int cls,Work work){
        if(quanta.Length==0 || quanta.Any(x=>x<=0) || capacityPerClass<=0 || work.Cost is <1 or >1000) throw new ArgumentException();
        if(q[cls].Count>=capacityPerClass)return false;
        q[cls].Enqueue(work);return true;
    }
    public Work? Next(){
        if(q.All(x=>x.Count==0))return null;
        while(true){
            if(!visiting){deficit[cursor]+=quanta[cursor];visiting=true;}
            if(q[cursor].TryPeek(out var w) && w.Cost<=deficit[cursor]){
                deficit[cursor]-=w.Cost;q[cursor].Dequeue();
                if(q[cursor].Count==0){deficit[cursor]=0;Advance();}
                return w;
            }
            if(q[cursor].Count==0)deficit[cursor]=0;
            Advance();
        }
    }
    private void Advance(){cursor=(cursor+1)%q.Length;visiting=false;}
}
```

Copy and validate immutable quanta at construction in production; teaching code assumes caller does not mutate them. Compare weights 4:2:1 with unit-cost continuous backlog: departures approximately 4:2:1. With variable costs compare cost-weighted fairness, not count. Implement strict priority as control and demonstrate starvation. Add separate minimum reservation for settlement and status lookup. Use persistent queues for accepted work, not this in-memory scheduler.

Adaptive controller kernel: update once per measurement interval, single owner. Hard cap enforced elsewhere. No increase with absent samples.

```csharp
namespace Policies;
public sealed class Aimd(int min,int max,int initial)
{
    public int Target {get;private set;}=initial;
    private int bad,good;
    public int Observe(bool enoughSamples,bool overloaded){
        if(min<1||max<min||Target<min||Target>max)throw new InvalidOperationException();
        if(!enoughSamples){bad=good=0;return Target;}
        if(overloaded){good=0;if(++bad>=2){Target=Math.Max(min,(int)Math.Floor(Target*.7));bad=0;}}
        else {bad=0;if(++good>=5){Target=Math.Min(max,Target+1);good=0;}}
        return Target;
    }
}
```

Test target 8, min 2, max 16: two overload samples ->5, two more ->3, then ->2. Five healthy ->3. Build a separate `ConcurrencyLimiter` or atomic adjustable admission gate with synchronized check-and-increment; do not dispose an old limiter while its leases are active. New target below active occupancy prevents new admissions until enough work completes. A naive swap can overshoot because both old/new generations hold permits. Gradient experiment: baseline 20ms, observed 50ms, target 20, headroom 2 =>10; apply bounded change and hysteresis before adopting. Feed low-load baseline vs mixed expensive request workloads to observe false overload detection. Never apply adaptive relaxation to business transaction invariants.

### Lab G — Strict quota allocation and durable settlement work

The shared Redis lab is intentionally approximate under state loss. For contractual quota, the following single SQL authority is a teaching implementation of nonoverlapping grants. Each grant is spent centrally, not offline, so it demonstrates safety with reduced availability. For disconnected cells extend with durable local spend receipts and fencing before reallocating rights; never assume this SQL model proves offline correctness.

```sql
USE FlowDecisionLab;
GO
CREATE TABLE dbo.QuotaWindow(
 WindowId bigint PRIMARY KEY, Cap bigint NOT NULL CHECK(Cap>0),
 Allocated bigint NOT NULL DEFAULT 0 CHECK(Allocated>=0 AND Allocated<=Cap));
CREATE TABLE dbo.QuotaGrant(
 WindowId bigint NOT NULL REFERENCES dbo.QuotaWindow(WindowId),
 GrantId uniqueidentifier NOT NULL, CellId int NOT NULL,
 Units bigint NOT NULL CHECK(Units>0), Spent bigint NOT NULL DEFAULT 0 CHECK(Spent>=0 AND Spent<=Units),
 PRIMARY KEY(WindowId,GrantId));
CREATE TABLE dbo.QuotaSpend(
 WindowId bigint NOT NULL, GrantId uniqueidentifier NOT NULL, AttemptId uniqueidentifier NOT NULL,
 Units bigint NOT NULL CHECK(Units>0), PRIMARY KEY(WindowId,GrantId,AttemptId),
 FOREIGN KEY(WindowId,GrantId) REFERENCES dbo.QuotaGrant(WindowId,GrantId));
GO
CREATE OR ALTER PROCEDURE dbo.AllocateQuota @Window bigint,@Grant uniqueidentifier,@Cell int,@Units bigint AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51200,'Own transaction required',1;
 IF @Units IS NULL OR @Units<=0 OR @Grant IS NULL OR @Cell IS NULL THROW 51201,'Invalid grant',1;
 BEGIN TRY
 BEGIN TRAN;
 -- Serialize issuance on window row, then inspect stable grant identity.
 DECLARE @cap bigint;
 SELECT @cap=Cap FROM dbo.QuotaWindow WITH(UPDLOCK,HOLDLOCK) WHERE WindowId=@Window;
 IF @cap IS NULL THROW 51202,'Unknown window',1;
 IF EXISTS(SELECT 1 FROM dbo.QuotaGrant WHERE WindowId=@Window AND GrantId=@Grant)
 BEGIN
  IF NOT EXISTS(SELECT 1 FROM dbo.QuotaGrant WHERE WindowId=@Window AND GrantId=@Grant AND CellId=@Cell AND Units=@Units)
   THROW 51203,'Grant conflict',1;
  COMMIT; RETURN;
 END;
 UPDATE dbo.QuotaWindow SET Allocated=Allocated+@Units WHERE WindowId=@Window AND @Units<=Cap-Allocated;
 IF @@ROWCOUNT<>1 THROW 51204,'Quota exhausted',1;
 INSERT dbo.QuotaGrant(WindowId,GrantId,CellId,Units) VALUES(@Window,@Grant,@Cell,@Units);
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
CREATE OR ALTER PROCEDURE dbo.SpendQuota @Window bigint,@Grant uniqueidentifier,@Cell int,@Attempt uniqueidentifier,@Units bigint AS
BEGIN
 SET NOCOUNT ON; SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR (@@OPTIONS & 2)=2 THROW 51200,'Own transaction required',1;
 IF @Units IS NULL OR @Units<=0 OR @Attempt IS NULL OR @Cell IS NULL THROW 51201,'Invalid spend',1;
 BEGIN TRY
 BEGIN TRAN;
 DECLARE @found int;
 SELECT @found=CellId FROM dbo.QuotaGrant WITH(UPDLOCK,HOLDLOCK) WHERE WindowId=@Window AND GrantId=@Grant;
 IF @found IS NULL OR @found<>@Cell THROW 51202,'Grant unavailable',1;
 IF EXISTS(SELECT 1 FROM dbo.QuotaSpend WHERE WindowId=@Window AND GrantId=@Grant AND AttemptId=@Attempt)
 BEGIN
  IF NOT EXISTS(SELECT 1 FROM dbo.QuotaSpend WHERE WindowId=@Window AND GrantId=@Grant AND AttemptId=@Attempt AND Units=@Units)
   THROW 51203,'Spend conflict',1;
  COMMIT; RETURN;
 END;
 UPDATE dbo.QuotaGrant SET Spent=Spent+@Units WHERE WindowId=@Window AND GrantId=@Grant AND @Units<=Units-Spent;
 IF @@ROWCOUNT<>1 THROW 51204,'Grant exhausted',1;
 INSERT dbo.QuotaSpend VALUES(@Window,@Grant,@Attempt,@Units);
 COMMIT;
 END TRY BEGIN CATCH IF XACT_STATE()<>0 ROLLBACK; THROW; END CATCH
END;
GO
INSERT dbo.QuotaWindow(WindowId,Cap) VALUES(1,10000);
```

Window 1 is manually selected for the experiment; production must enforce current epoch/window and expiry inside the transaction, authenticate cell identity, disallow arbitrary windows and define replay policy. Run two sessions allocating 6000 units each with different GUIDs; exactly one may succeed. Allocate 3000 more; verify total <=10000. Spend 1000 twice using identical attempt ID; one debit. Spend different IDs totaling above grant; deny excess. Use `SELECT` to independently compare window Allocated vs SUM(grant Units) and grant Spent vs SUM(spend Units). A quota spend receipt authorizes admission only; SQL payment receipt is separate. The two are not atomic in this lab, so unused admission permits may be conservatively lost. Never refund automatically on ambiguous downstream failure.

Durable settlement worker exercise: use Guide 06 outbox and inbox patterns; the source Outbox above records committed facts, but relay/consumer integration is an extension. Add DueUtc, Owner, LeaseUntil, Fence and Attempts; atomic claims with UPDLOCK/READPAST/READCOMMITTEDLOCK, bounded lease and increasing fence; verify owner/fence on marking sent. Publish immutable EventId, then mark only after broker confirm. Consumer stores inbox ID and effect atomically, acknowledges only after commit. Reserve at least two worker permits independent of API calls, prefetch no more than controlled unsettled capacity, avoid holding SQL transaction during remote send. When broker unavailable stop claiming or defer with jitter; no dropping accepted events. Use oldest pending age and accepted obligation count to drive escalation. For external settlement use Guide 05 reservation Saga: unknown outcomes retain funds until provider reference resolves. Redis admission cannot release holds or decide payment completion.

### Lab H — Concurrency, fault injection and overload drills

Use controlled test accounts only. Before tests snapshot seed balances, receipt counts and gate epoch. Restore fixture between independent workloads; do not truncate a running obligation log. Example SQL commands (fresh seed):

```sql
USE FlowDecisionLab;
DECLARE @id uniqueidentifier='11111111-1111-4111-8111-111111111111';
EXEC dbo.PostTransfer 1,@id,1,2,12500,0,1;
EXEC dbo.PostTransfer 1,@id,1,2,12500,0,1;
SELECT AccountId,BalanceMinor FROM dbo.Account WHERE TenantId=1;
SELECT * FROM dbo.Receipt WHERE RequestId=@id;
SELECT * FROM dbo.Posting WHERE RequestId=@id;
-- Separate fresh identity and controlled fault:
BEGIN TRY
 EXEC dbo.PostTransfer 1,'22222222-2222-4222-8222-222222222222',1,2,100,1,1;
END TRY BEGIN CATCH SELECT ERROR_NUMBER() AS ExpectedError; END CATCH;
```

Expected initial successful transfer leaves 87500 and 62500; exactly one receipt, two postings, one outbox. Fault after debit leaves all unchanged. Concurrent sessions submit same ID or two competing 80000 debits from fresh balance 100000. Expect one unique effect for same ID; at most one competing debit success. API quota can reject before SQL, so test invariant directly through procedure as well. For stale process test update gate epoch to 2 under admin transaction, start node B epoch 2, keep A epoch 1. A must reject new writes; receipt lookup remains possible. Real storage failover is outside this test.

Chaos matrix (only isolated services; document restore commands before starting):

| Injection | Hypothesis | Abort / restore | Evidence |
|---|---|---|---|
| Stop quota Redis | Payment admission fails closed; receipt path independent | Restore when status lane exceeds threshold | No new unauthorized SQL effects; old receipts readable |
| Delete test quota keys | Soft quota may refill; strict SQL grant does not | Reset isolated namespace | Compare admitted counts and grant receipts |
| Delay Redis replies using test proxy | Pending commands may spend tokens; local waiting bounded | Remove latency fault | p99, outstanding Redis ops, no retry storm |
| Block SQL account row in separate session | Payment occupancy bounded, optional work shed | Rollback blocker | Lock waits, in-flight count, exact postings |
| Kill API after SQL commit before response (test hook) | Same identity resolves outcome | Restart process | Receipt and replay uniqueness |
| Double replica count | Local cap increases; shared soft rate stays same absent failover | Scale down | Fleet permits and admission counts |
| Stop consumer for 60 s | Outbox remains durable | Resume at bounded rate | Age, backlog, unique consumer effects |
| Saturate optional warmup Channel | Optional offers rejected; payment unaffected | Stop producer | Reject count, memory, financial goodput |
| Redis primary promotion in disposable topology | Limiter may lose state | Restore topology; reconcile strict quotas separately | Observed overshoot and documented tolerance |
| Inject skew in deterministic simulation | Backward clamp prevents retained-state refill | Reset fake clock | Refill arithmetic; no real host clock changes |

Never perform clock changes on shared hosts; simulate through fake time or isolated VM. Set maximum experiment duration, allowed test throughput, financial invariant stop condition and operator owner. Stop immediately on duplicate posting, missing accepted obligation or unexpected production connection. Record actual and expected separately.

### Lab I — Automated tests, architecture constraints and reconciliation

Create xUnit tests for pure policies (no wall-clock sleeping). Add Microsoft.Extensions.TimeProvider.Testing compatible 10.x package to Bank.Tests if testing token bucket with FakeTimeProvider. Example:

```csharp
using Policies;
using Xunit;
public class AlgorithmTests
{
    [Fact] public void BoundaryBurst(){
        var f=new FixedWindow(3,1000);var s=new SlidingLog(3,1000);
        for(int i=0;i<3;i++){Assert.True(f.Take(999));Assert.True(s.Take(999));}
        for(int i=0;i<3;i++){Assert.True(f.Take(1000));Assert.False(s.Take(1000));}
        Assert.True(s.Take(1999));
    }
    [Fact] public void GcraBurst(){
        var g=new Gcra(200,3);
        for(int i=0;i<3;i++)Assert.True(g.Take(0));
        Assert.False(g.Take(0));Assert.True(g.Take(200));
    }
    [Fact] public void AdaptiveBound(){
        var a=new Aimd(2,16,8);a.Observe(true,true);Assert.Equal(5,a.Observe(true,true));
        for(int i=0;i<5;i++)a.Observe(true,false);Assert.Equal(6,a.Target);
    }
    [Fact] public async Task ConcurrentBucketNeverExceedsBurstAtFrozenTime(){
        var b=new TokenBucket(new Frozen(),1,20);
        var result=await Task.WhenAll(Enumerable.Range(0,200).Select(_=>Task.Run(()=>b.TryTake(1).Allowed)));
        Assert.Equal(20,result.Count(x=>x));
    }
    sealed class Frozen:TimeProvider {public override long GetTimestamp()=>0;}
}
```

Architecture test: Policies project must not reference EF Core, Redis, ASP.NET Core, YARP or SqlClient. Inspect `typeof(TokenBucket).Assembly.GetReferencedAssemblies()` for disallowed names; complement with project-reference graph check in CI because unused references may not appear in compiled metadata. Extract financial command ports to application project in production; prohibit caching and rate policy from approving financial mutations. Integration tests should use real SQL Server and Redis (Testcontainers or disposable remote hosts), seed isolated database and keys, avoid parallel fixture reset, and verify exact transaction outcome. Testcontainers assembly and authentication remain extensions. Do not use EF in-memory provider as proof of SQL locking or rollback semantics.

Independent SQL reconciliation (run on quiesced lab or consistent snapshot):

```sql
-- Any row indicates mismatch: exact source and destination legs.
SELECT r.TenantId,r.RequestId
FROM dbo.Receipt r
LEFT JOIN dbo.Posting p ON p.TenantId=r.TenantId AND p.RequestId=r.RequestId
GROUP BY r.TenantId,r.RequestId,r.SourceId,r.DestinationId,r.AmountMinor
HAVING COUNT(p.Leg)<>2
 OR SUM(CASE WHEN p.Leg=1 AND p.AccountId=r.SourceId AND p.SignedMinor=-r.AmountMinor THEN 1 ELSE 0 END)<>1
 OR SUM(CASE WHEN p.Leg=2 AND p.AccountId=r.DestinationId AND p.SignedMinor=r.AmountMinor THEN 1 ELSE 0 END)<>1;
SELECT a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor+COALESCE(SUM(CONVERT(decimal(38,0),p.SignedMinor)),0) AS Expected
FROM dbo.Account a LEFT JOIN dbo.Posting p ON p.TenantId=a.TenantId AND p.AccountId=a.AccountId
GROUP BY a.TenantId,a.AccountId,a.BalanceMinor,a.OpeningMinor
HAVING a.BalanceMinor<>a.OpeningMinor+COALESCE(SUM(CONVERT(decimal(38,0),p.SignedMinor)),0);
SELECT r.TenantId,r.RequestId FROM dbo.Receipt r LEFT JOIN dbo.Outbox o
 ON o.TenantId=r.TenantId AND o.RequestId=r.RequestId WHERE o.EventId IS NULL;
SELECT w.WindowId FROM dbo.QuotaWindow w LEFT JOIN dbo.QuotaGrant g ON w.WindowId=g.WindowId
GROUP BY w.WindowId,w.Allocated,w.Cap HAVING w.Allocated<>COALESCE(SUM(g.Units),0) OR w.Allocated>w.Cap;
SELECT g.WindowId,g.GrantId FROM dbo.QuotaGrant g LEFT JOIN dbo.QuotaSpend s ON s.WindowId=g.WindowId AND s.GrantId=g.GrantId
GROUP BY g.WindowId,g.GrantId,g.Spent,g.Units HAVING g.Spent<>COALESCE(SUM(s.Units),0) OR g.Spent>g.Units;
```

Zero mismatches required but not sufficient: compare independently captured accepted request inventory, provider statements, missing source history after recovery and unauthorized transactions. The reconciliation query alone cannot detect an entire missing receipt/posting group. Test a deliberately corrupted fixture to prove detection (never edit production ledger rows).

### Lab J — Benchmarking and controlled overload

Use open-loop constant-arrival-rate k6 for admission experiments rather than only closed-loop clients whose offered load decreases as latency rises. Record dropped iterations and client capacity, separate admitted and rejected latency, unique committed results and retry overhead. Example read workload (`load.js`):

```javascript
import http from 'k6/http';
import { Counter, Trend } from 'k6/metrics';
const admitted = new Counter('admitted_reads');
const refused = new Counter('refused_reads');
const other = new Counter('unexpected_responses');
const admittedLatency = new Trend('admitted_latency', true);
export const options = { scenarios: { reads: {executor:'constant-arrival-rate',rate:100,timeUnit:'1s',duration:'60s',preAllocatedVUs:50,maxVUs:200} } };
export default function(){
  const r=http.get(`${__ENV.BASE || 'http://127.0.0.1:5080'}/catalog/1`,{timeout:'2s'});
  if(r.status===200){admitted.add(1);admittedLatency.add(r.timings.duration);}
  else if(r.status===429||r.status===503)refused.add(1);
  else other.add(1);
}
```

Run `k6 run -e BASE=http://127.0.0.1:5080 load.js`; change arrival rate in scenario for sweeps. Separate direct-node vs gateway tests. Payment workload should use unique UUIDs and finite funded accounts; stop before funds exhausted or reset isolated fixture. Do not count replay or insufficient-funds response as new commit. Use dedicated status resolution workload under overload, record how many unknown outcomes were resolved. For microbenchmark create separate console project, reference Policies, add BenchmarkDotNet. Benchmark algorithm costs with deterministic sequences and fresh state per iteration, not only an already exhausted bucket; include allocation profile and concurrent integration tests separately. Example class:

```csharp
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;
using Policies;
BenchmarkRunner.Run<LimiterBench>();
[MemoryDiagnoser]
public class LimiterBench
{
    [Benchmark] public int Fixed(){var x=new FixedWindow(100,1000);int n=0;for(int i=0;i<10000;i++)if(x.Take(i))n++;return n;}
    [Benchmark] public int Sliding(){var x=new SlidingLog(100,1000);int n=0;for(int i=0;i<10000;i++)if(x.Take(i))n++;return n;}
}
```

The methods measure whole allocation plus 10,000 decisions; report units correctly. Benchmark GCRA and token bucket separately using equivalent time units. Redis test must include RTT, script cost, global hot slot, connection saturation and pipelining; pipelining does not remove atomic script serialization. Record p50/p95/p99/p99.9 only with adequate samples. Compare constant vs burst arrivals, tenant skew, N-1, cold cache, retry amplification, queue age and restoration. No invented benchmark results:

| Experiment | Offered/s | Admitted/s | Unique goodput/s | 429/s | 503/s | p99 admitted ms | Oldest durable age | Reconciliation |
|---|---:|---:|---:|---:|---:|---:|---:|---|
| Baseline | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Overload | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Redis loss | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |
| Recovery | TBD | TBD | TBD | TBD | TBD | TBD | TBD | TBD |

## 06 — Enterprise scenarios

### 6.1 Retail banking peak traffic

Payday creates 10x balance and catalog reads. Protect SQL writes with reserved capacity and split receipt lookup from optional dashboard widgets. Edge limits by authenticated tenant and route; cacheable reads use Guide 08 bounded fallback. Don't blindly retry Redis 503 across all replicas. If stale balance is displayed, clearly mark observation time; payment authorization reads authoritative state. Measure payment success, not merely gateway 200s. Existing accepted settlements keep processing while optional reports shed load.

### 6.2 Corporate banking noisy neighbors

A high-volume tenant sends large reports and transfers. Use weighted cost based on measured CPU and SQL duration, reserve minimum capacity for small tenants, cap expensive report size, and use separate worker pools. An individual tenant's limit is a maximum, not guaranteed capacity. Dedicated cell for whale tenant may reduce blast radius; capacity planning must include shared identity, broker and database dependencies. If global bucket is exhausted, use protected lanes for accepted work; do not let cheap optional requests steal reserve. Audit policy changes and test tenant key isolation.

### 6.3 Settlement cutoff and backlog

At 16:00, accepted obligations approach clearing cutoff. Prioritize by contractual due time and operational policy within bounded class capacity. Escalate oldest unsettled age, not just count. Pause optional exports; reserve rail calls and DB connections for settlement; use provider idempotency and original reference lookup. If rail returns 429, respect Retry-After and persist next due time. A queue cannot fix a sustained arrival > capacity; reject new unaccepted work or negotiate acceptance window, while preserving existing commitments. Do not expire a fund hold solely because a worker timed out.

### 6.4 Multi-region quotas during a partition

A global cap of 10,000/min with 4,000/3,000/2,000 cell rights and 1,000 reserve preserves total if each allocation is uniquely issued and durable. Cell A disconnected after spending 2,000 retains remaining 2,000; controller cannot safely reissue them absent verified fencing. B can continue within own grant. Soft rate policy could tolerate bounded overshoot on Redis promotion; strict financial/business limits cannot. Restore through authority verification, epoch update, spend reconciliation and gradual load restoration. Do not transfer financial writer ownership simply because rate limiter healthy.

### 6.5 Streaming fraud analytics

Partitioned consumer groups process retained events. Apply broker prefetch and bounded application work queue. When fraud analysis slows, pause partitions or reduce demand; commit offset only for contiguous completed prefix (or documented mechanism). Never skip unprocessed financial events to reduce lag. Separate real-time decision obligations from derived analytics; label stale analytics and fail closed where mandatory checks unavailable. Rebalance can duplicate delivery; inbox dedup and business identity protect effects. Track lag in time and records, partition skew and oldest unprocessed event.

### 6.6 Partner API quota and security

Partner quota depends on authenticated client identity, not spoofable header. Return 429 with stable policy scope and bounded wait; never leak competitors' usage. Route expensive bulk requests through separate admission class. Enforce payload size and request deadlines before allocating expensive resources. Rotate policy version explicitly and avoid accidental simultaneous full buckets across old/new deployments. Contractual billing uses durable ledger of usage; operational Redis counters are not billing truth.

## 07 — Performance, security and operations

### 7.1 Worked capacity calculations

All calculations use illustrative inputs; measure actual service curves and confidence intervals.

| # | Model | Worked example and decision |
|---|---|---|
| 1 | Token bucket envelope B+r*t | B=100, r=50/s, t=10s -> <=600 from full; not strict 500/10s |
| 2 | Weighted admission | 40 tokens, cost 6 -> 6 admits, 4 left; refill 20/s -> next in 0.1s |
| 3 | Fixed-window burst | L=100/min -> 200 near adjacent boundary; use rolling log if prohibited |
| 4 | Sliding estimate | prev=80, now=30, elapsed=.25 ->90; 11 units denied at 100 |
| 5 | GCRA | T=0.2s, B=3 -> three simultaneous requests, next after 0.2s |
| 6 | Leaky shaper delay | queue=40, drain=20/s -> about 2s; incompatible with 500ms deadline |
| 7 | Fleet multiplier | 8 nodes*50/s=400/s; surge 12 ->600/s; shared cap needed for 400 |
| 8 | Escrow allocation | 4000+3000+2000+1000=10000; isolated unused 2000 cannot reallocate |
| 9 | Little's Law | 800/s*0.05s=40 average in-flight; not p99 occupancy |
| 10 | Concurrency throughput ceiling | 16 permits / 0.08s =200/s ideal mean; shared bottleneck can lower |
| 11 | M/M/1 | mu=100, lambda=90 -> W=.1s; lambda=99 ->1s |
| 12 | Queue saturation | arrivals1200/s, service1000/s, slots10000 ->50s from empty |
| 13 | Recovery | backlog60000, capacity1500/s, arrivals1000/s ->120s |
| 14 | Retry amplification | 3 layers*3 attempts each ->27 leaf calls per original worst case |
| 15 | Retry budget | 1000 original/s plus 5% retry budget ->50 retry/s long-run if enforced |
| 16 | Reserved settlement | 4 permits at 200ms mean ->20 steps/s, not necessarily payments/s |
| 17 | Prefetch memory | 20 consumers*50 messages*32KiB ~31.25MiB payload only |
| 18 | Sliding log memory | 100k active keys*100 entries*100B assumed ~1GB; measure allocator overhead |
| 19 | Redis outage fallback | 10k reads/s, 90% hit ->1000 normal origin; cold outage 10k ->10x |
| 20 | N-1 capacity | 6 nodes*200/s; one fails ->1000/s; demand900 ->90% utilization |
| 21 | Zone loss | 3 zones*4 nodes*100/s; lose one ->800/s; demand900 cannot fit |
| 22 | Drain time | 12k queued steps, spare 100/s ->120s; if spare<=0 no drain |
| 23 | Fair-share quantum | weights 4:2:1, 700 cost units/s ->400/200/100 under continuous backlog |
| 24 | Error budget | 99.9% of 1M eligible requests ->1000 bad; define intentional 429 denominator separately |
| 25 | Unknown exposure | 2/s*300s*SGD125 ->600 uncertain holds, SGD75k reserved, not loss |
| 26 | SQL pool budget | 2 replicas*10 permits+4 workers=24; hypothetical tested budget32 leaves8 reserve |

### 7.2 SLOs, telemetry and operational controls

Define distinct SLIs: eligible admission success; offered vs admitted rate by class; correct unique commit success for accepted requests; time to resolve unknown outcome; oldest accepted pending obligation; p99 admitted latency; quota overshoot vs contract; tenant fairness (normalized goodput per allocation); saturation time. An intentional 429 may be excluded from an availability SLI only if contract explicitly defines eligibility. Never hide capacity failure by relabeling 503 as 429. Observe request rejection reasons, active leases, queue depth and age, retry budget, SQL pool wait, lock waits, Redis script duration and evictions, key cardinality, worker goodput, outbox age and reconciliation exceptions. Use OpenTelemetry Meter counters and histograms, bounded labels `class`, `reason`, `outcome`, `cell`; avoid request IDs, account IDs, full tenant cardinality in metrics. Correlate traces with secure durable business IDs in protected logs, not raw tokens or PII.

```csharp
using System.Diagnostics.Metrics;
public static class AdmissionTelemetry
{
    public static readonly Meter Meter=new("Bank.Admission");
    public static readonly Counter<long> Decisions=Meter.CreateCounter<long>("admission.decisions");
    public static readonly Histogram<double> WaitMs=Meter.CreateHistogram<double>("admission.wait","ms");
    public static void Record(string lane,string reason,double elapsed){
        Decisions.Add(1,new KeyValuePair<string,object?>("lane",lane),new KeyValuePair<string,object?>("reason",reason));
        WaitMs.Record(elapsed,new KeyValuePair<string,object?>("lane",lane));
    }
}
```

Register meter in OTel SDK, constrain labels to finite enums, export via OTLP, sample traces with failure awareness. Track counters at actual decision point; separate offered and admitted. Example PromQL (adapt metric naming/exporter): `sum(rate(admission_decisions_total{reason="quota"}[5m]))` and `histogram_quantile(0.99,sum by(le)(rate(admission_wait_milliseconds_bucket[5m])))`. Verify exporter naming and unit conversion before deployment. Alert on backlog age plus actual processing capacity, not isolated CPU.

Security: authenticate before tenant partitioning, use trusted proxy configuration, mTLS/workload identity, Redis ACLs scoped to key prefixes and required commands, encrypted transport, restrict script deployment, protect policy config changes with approvals. Bound route cardinality, body size, cost inputs and memory. Separate global quotas from brute-force protection; lockouts can be abused to deny legitimate users. No rate-limit policy grants authorization. Avoid returning exact global credit or sensitive neighboring tenant data. Rate counters are potentially personal data; define TTL, access and retention. For durable audit store policy revision and decision metadata separately from volatile limiter state.

### 7.3 Operational runbooks

| Incident | Diagnose | Contain | Recover / prove |
|---|---|---|---|
| 429 surge | policy scope, version, tenant skew | don't blindly increase cap | replay safe after Retry-After; compare contract |
| 503 overload | occupancy, queue age, dependency wait | shed optional traffic | restore gradually; measure goodput |
| Redis down | connectivity, ACL, memory, primary | fail closed critical quota; bounded optional fallback | reconnect with jitter; verify overshoot |
| Redis hot slot | per-shard CPU, script latency | reduce optional calls | move to cell allocations, test atomic scope |
| Clock step | offset, TIME, failover event | freeze strict allocation changes | reconcile grants, verify epoch |
| Quota key eviction | evicted_keys, maxmemory policy | stop strict admissions | restore authoritative ledger, rotate namespace |
| Tenant starvation | queue age per class, weighted demand | reserve minimum, limit whale | measure weighted goodput |
| SQL lock saturation | DMV waits, blocking chain | stop optional reads, cap payments | resolve blocker safely; reconcile |
| Retry storm | attempts/original, 429/503 | disable nested retries | restore one retry owner with budget |
| Queue full | arrival/service, oldest age | backpressure or reject unaccepted | drain at bounded spare capacity |
| Consumer lock expiry | prefetch, handler latency | reduce prefetch, pause pull | dedup redelivery, check offsets |
| Lost payment response | original ID, authoritative receipt | no new identity | resolve same request, reconcile |
| Stale writer | gate epoch, promotion evidence | fence old authority | verified higher epoch, reconcile history |
| Deployment surge | old/new replica counts, cap | halt rollout | recalculate fleet envelope, drain old |
| Adaptive oscillation | controller samples, baseline | freeze conservative cap | recalibrate and add hysteresis |
| Settlement cutoff risk | accepted backlog and rail rate | reserve worker lane, escalate | reconcile pending/provider evidence |

## 08 — Best practices and anti-patterns

| Anti-pattern | Consequence | Replacement |
|---|---|---|
| Limit requests only | Occupancy unbounded under slowdown | Concurrency cap |
| Limit concurrency only | Fast requests overwhelm dependency | Rate budget |
| Treat 429 as generic transient | Retry storm | Policy-aware wait |
| Retry payments with new UUID | Duplicate effect | Original identity |
| Unlimited queue | Memory and deadline collapse | Finite queue and age policy |
| Drop oldest accepted payment | Lost obligation | Durable queue |
| Ack broker before commit | Lost effect | Commit then ack |
| Use Redis for balance authorization | Stale or lost state | SQL invariant |
| Global quota per replica | Fleet overshoot | Shared authority or grants |
| Ignore deployment surge | Capacity breach | Max replica envelope |
| Use spoofable tenant header | Cross-tenant abuse | Verified identity |
| Unlimited limiter partitions | Memory DoS | Bounded key registry |
| Fixed window as rolling SLA | Boundary violation | Exact log or proven algorithm |
| Timestamp as unique log member | Under-count | Unique attempt identity |
| INCR then EXPIRE nonatomically | Leaked counters | Lua/atomic mechanism |
| Redis multi-slot Lua | CROSSSLOT failure | Same-slot or allocation |
| One global hot slot forever | Bottleneck | Cell budgets |
| Assume script rollback | Partial mutation on error | Validate before write |
| Assume Redis failover lossless | Extra permits | Explicit soft contract |
| Refill from wall time unchecked | Clock jump overshoot | Monotonic local time/authority |
| Reissue isolated grant | Double spending rights | Verified fencing |
| Reset grant on restart | Quota breach | Durable spend ledger |
| Refund on timeout | Double permit | Conservative loss or durable receipt |
| Treat rate token as money | Financial error | Separate business limits |
| Use one pool for all lanes | Settlement starvation | Reserved resources |
| Strict priority only | Low-priority starvation | Weighted fairness/minimums |
| Count requests as equal cost | Expensive tenant dominates | Weighted measured units |
| Block while holding SQL | Resource inversion | Acquire before resource |
| Unbounded blocked writers | Memory growth | Bounded producer admission |
| Drop-mode TryWrite as success | Hidden drops | Explicit optional loss contract |
| High prefetch by default | Lock expiry/memory | Match processing capacity |
| Commit offset past gaps | Lost stream processing | Contiguous completed prefix |
| Unbounded adaptive increase | Collapse | Hard ceiling |
| Adapt on noisy single sample | Oscillation | Hysteresis and smoothing |
| Reset breaker on every request | No protection | Shared pipeline |
| Stack retry handlers | Multiplicative work | One owner |
| Use timeout as rollback | Unknown outcome misclassified | Receipt verification |
| Hide 503 as quota 429 | Misleading SLO | Accurate rejection taxonomy |
| Report only mean latency | Tail hidden | Histograms and goodput |
| Include rejection latency in admitted p99 | Artificial improvement | Separate populations |
| Assume pool size equals server capacity | Shared overload | Measured global envelope |
| Cache outage unrestricted fallback | SQL collapse | Bounded origin permits |
| Scale workers before downstream | Amplified bottleneck | Downstream-aware admission |
| Reopen all traffic immediately | Recovery storm | Gradual ramp |
| Change policy without revision | Inconsistent buckets | Versioned rollout |
| Log raw tokens or account IDs | Data exposure | Redaction and bounded labels |
| Claim benchmark without execution | False evidence | Actual measured artifacts |

## 09 — Testing and validation

Test layers: deterministic pure policy tests, concurrent process tests, real Redis/SQL integration, HTTP contract tests, multi-node experiments, fault injection and workload validation. Each test records configuration, expected property, actual observations, repeatability seed, correlation IDs and cleanup. No learning assessment. All cases below are proposed, not executed.

| ID | Scenario | Required evidence |
|---|---|---|
| T01 | Fixed-window boundary | Two adjacent windows permit documented burst |
| T02 | Sliding log expiration | Boundary t-W excluded |
| T03 | Sliding log duplicate timestamp | Distinct attempts each count |
| T04 | Sliding counter skew | Approximation error documented |
| T05 | Token bucket full burst | No more than initial credit |
| T06 | Token refill | Elapsed monotonic time yields expected credit |
| T07 | Weighted request | Exact cost consumed |
| T08 | Cost exceeds burst | Validation rejects, no infinite retry |
| T09 | GCRA burst | TAT and tolerance agree with worked example |
| T10 | Leaky shaper full | Overflow policy explicit |
| T11 | Concurrent local bucket | No overspend at frozen time |
| T12 | Clock rollback | No retained-state refill on backward time |
| T13 | Clock forward jump | Soft overshoot documented; strict authority protected |
| T14 | Redis script all-pass | Both buckets charged |
| T15 | Tenant denies | Global unchanged |
| T16 | Global denies | Tenant unchanged |
| T17 | Redis malformed state | Script errors; no financial acceptance |
| T18 | Cluster different slots | Rejected configuration |
| T19 | Redis response lost | No blind permit retry |
| T20 | Redis eviction | Soft reset observed; strict quota unaffected |
| T21 | Redis failover | Observed loss bounded by declared policy or admission halted |
| T22 | Concurrent grants | Total allocation <= cap |
| T23 | Grant duplicate same payload | One allocation |
| T24 | Grant changed payload | Conflict |
| T25 | Spend replay | One spent amount |
| T26 | Spend competing requests | No grant overspend |
| T27 | Grant isolation | Wrong cell rejected |
| T28 | Partition rights | No reissue without proof |
| T29 | Local limiter concurrency | Active operations <= cap |
| T30 | Permit release on exception | Capacity restored |
| T31 | Caller cancellation | No leak; underlying resource tracked |
| T32 | Zero queue saturation | Immediate 503 |
| T33 | Channel Wait full | TryWrite false; no accepted obligation dropped |
| T34 | Awaited producer | Backpressure and bounded producers |
| T35 | Fair queue continuous load | Cost share approaches weights |
| T36 | Strict priority control | Starvation demonstrated |
| T37 | AIMD overload | Target decreases within min |
| T38 | AIMD healthy | Slow increase within max |
| T39 | Missing telemetry | No increase |
| T40 | Gradient noisy latency | Hysteresis prevents rapid oscillation |
| T41 | YARP route policy | Correct named limiter applied |
| T42 | Replica surge | Fleet cap calculation updated |
| T43 | HTTP quota denied | 429 and valid Retry-After |
| T44 | HTTP dependency unavailable | 503 not 429 |
| T45 | Receipt lane under overload | Reserved capacity remains |
| T46 | Unauthorized tenant | No other tenant quota/data access in production extension |
| T47 | Duplicate payment across nodes | One receipt and exact posting pair |
| T48 | Changed payload | Conflict; original unchanged |
| T49 | Concurrent debit | No negative balance |
| T50 | Injected rollback | No partial financial effect |
| T51 | Lost commit response | Original receipt resolves |
| T52 | Stale epoch | No new write |
| T53 | Cache outage | No unbounded SQL fallback |
| T54 | Broker ack loss | Inbox protects committed effect in extension |
| T55 | Worker pause | Durable obligations remain |
| T56 | Consumer prefetch | Unsettled count bounded |
| T57 | Offset gap | No checkpoint beyond unfinished record |
| T58 | Architecture dependency | Policies independent of infrastructure |
| T59 | Open-loop overload | Goodput sustained; queue bounded |
| T60 | Recovery ramp | No secondary overload |
| T61 | Metrics cardinality | No unbounded identity labels |
| T62 | Reconciliation corruption fixture | Exact mismatch detected |
| T63 | Missing entire history | External acceptance inventory detects gap |
| T64 | Graceful shutdown | Accepted work persisted or recoverable |

Release evidence must include actual logs, SQL results, policy configuration, environment versions, workload distribution and measured SLOs. A passing pure simulator does not certify distributed failover or production security. A passing rate-limit test does not prove ledger correctness.

## 10 — Production readiness checklist

- [ ] Document quota unit, scope, burst and interval
- [ ] Separate offered, admitted and committed goodput
- [ ] Define strict vs soft quotas and loss tolerance
- [ ] Use verified tenant identity
- [ ] Bound tenant/route key cardinality
- [ ] Validate cost server-side
- [ ] Version quota policy and migration
- [ ] Model fixed-window boundary bursts
- [ ] Specify clock assumptions and discontinuity recovery
- [ ] Use monotonic local duration
- [ ] Validate Redis scripts before mutation
- [ ] Keep multi-key operations same-slot
- [ ] Measure hot slot capacity
- [ ] Set limiter-specific memory and eviction policy
- [ ] Configure TLS and ACLs
- [ ] Document timeout ambiguity of permit acquisition
- [ ] Avoid blind limiter retries
- [ ] Reconcile strict grants and spending
- [ ] Prevent duplicate grant issuance
- [ ] Fence before reallocating rights
- [ ] Enforce active window/epoch at authority
- [ ] Account for restart and durable spend
- [ ] Reserve payment and receipt lanes
- [ ] Reserve accepted settlement capacity
- [ ] Budget fleet concurrency including deployment surge
- [ ] Measure SQL pool and server capacity separately
- [ ] Bound producer tasks and queues
- [ ] Specify queue age and expiration policy
- [ ] Never drop accepted financial obligations
- [ ] Configure broker prefetch and lock duration
- [ ] Acknowledge after durable effect
- [ ] Preserve contiguous checkpoint semantics
- [ ] Define weighted fairness and starvation controls
- [ ] Set adaptive hard ceiling and hysteresis
- [ ] Disable increase on missing telemetry
- [ ] Use one retry owner and budget
- [ ] Respect deadlines and Retry-After
- [ ] Differentiate 429, 503 and unknown outcome
- [ ] Protect stable payment identity and payload
- [ ] Enforce transaction-owned financial invariants
- [ ] Validate stale write epochs
- [ ] Independent receipt lookup
- [ ] Test exact posting reconciliation
- [ ] Reconcile accepted inventory and external settlement
- [ ] Test Redis loss and promotion
- [ ] Test N-1 and correlated dependency failures
- [ ] Run open-loop load and recovery tests
- [ ] Track admitted p99 separately from rejection
- [ ] Bound telemetry labels and redact sensitive data
- [ ] Audit policy changes and emergency overrides
- [ ] Document rollback and gradual recovery
- [ ] Pin dependencies and image digests
- [ ] Run architecture and real-provider tests
- [ ] Collect actual benchmark evidence
- [ ] Approve security, operations and financial control signoff


## 11 — Architecture Decision Record (ADR-DS-011)

**Status:** Proposed, pending workload measurements and security/financial governance approval.

**Context:** Multi-tenant banking services share SQL, Redis, messaging and external rails. Unbounded rate, concurrency or retries can cause cascading failure. Accepted financial obligations require durable completion even during overload. A per-process quota cannot enforce a fleet-wide contract. Redis failover and wall-clock uncertainty limit strict quota guarantees.

**Decision:** Use authenticated hierarchical admission, soft distributed Redis token buckets for operational protection, durable quota authority or nonoverlapping fenced grants for strict contractual caps, per-dependency concurrency bulkheads, bounded queues and explicit shedding before durable acceptance. Reserve capacity for accepted settlements and status lookup. Use versioned policy, bounded local fallback only for approved reads, and weighted fairness. Use ASP.NET Core rate middleware and YARP for local controls; Polly for bounded outbound calls. Financial writes use authoritative SQL transaction, stable receipt identity and write epoch. No rate permit grants financial authority. Recover accepted obligations with durable outbox/inbox and Saga; reconcile independently. Adapt concurrency only within tested hard limits.

**Alternatives rejected:** local-only global quotas (fleet multiplier); unrestricted fail-open (overload); exact distributed sliding logs for every route (memory and coordination costs); one global Redis key for all growth (hot slot); custom production distributed consensus for quota (unnecessary complexity); dropping accepted payments (safety violation); automatic refund on uncertain outcome (duplicate capacity or business effects).

**Consequences:** more policy configuration and operational metrics; conservative permit leakage; potential temporary rejection when quota authority unavailable; reserved capacity may be underutilized; strict grants can strand capacity during partitions; higher engineering effort for recovery and reconciliation. Benefit: measurable overload containment, predictable scope, durable financial correctness and explicit trade-offs. Review quarterly or after material topology, provider or SLA change.

**Verification gates:** all section 10 checklist items applicable; real-provider tests; N-1 capacity evidence; zero financial mismatches; quota overshoot within explicitly approved tolerance; oldest accepted obligation within agreed threshold or visible escalation. Owners: platform admission, domain payment, database authority, security and SRE. Rollback: revert policy revision through controlled rollout without refilling active buckets unexpectedly; preserve old grant and receipt history; reduce admission conservatively; never undo committed postings by configuration rollback.

ADR template: ID / status / date / owners / context / invariants / alternatives / decision / trade-offs / failure assumptions / rollout / rollback / verification / review trigger.

## 12 — Official technical references and further reading

Selected ASP.NET Core, YARP, Redis, Polly and HTTP standards checked during authoring; other links are recommended further reading, not individually verified. Consult pinned version documentation before assembling examples.

1. [ASP.NET Core rate limiting (.NET 10)](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit?view=aspnetcore-10.0)
2. [ASP.NET Core rate limiter samples](https://learn.microsoft.com/en-us/aspnet/core/performance/rate-limit-samples?view=aspnetcore-10.0)
3. [YARP rate limiting](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/rate-limiting?view=aspnetcore-10.0)
4. [YARP request timeouts](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/timeouts?view=aspnetcore-10.0)
5. [YARP configuration](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/servers/yarp/config-files?view=aspnetcore-10.0)
6. [HTTP client-side rate limiting](https://learn.microsoft.com/en-us/dotnet/core/extensions/http-ratelimiter)
7. [HTTP resilience](https://learn.microsoft.com/en-us/dotnet/core/resilience/http-resilience)
8. [Resilience introduction](https://learn.microsoft.com/en-us/dotnet/core/resilience/)
9. [System.Threading.Channels](https://learn.microsoft.com/en-us/dotnet/core/extensions/channels)
10. [RateLimiter API](https://learn.microsoft.com/en-us/dotnet/api/system.threading.ratelimiting.ratelimiter)
11. [TimeProvider](https://learn.microsoft.com/en-us/dotnet/api/system.timeprovider)
12. [ASP.NET Core request timeouts](https://learn.microsoft.com/en-us/aspnet/core/performance/timeouts?view=aspnetcore-10.0)
13. [Azure Rate Limiting pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/rate-limiting-pattern)
14. [Throttling pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/throttling)
15. [Queue-based load leveling](https://learn.microsoft.com/en-us/azure/architecture/patterns/queue-based-load-leveling)
16. [Priority Queue pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/priority-queue)
17. [Bulkhead pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/bulkhead)
18. [Circuit Breaker pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/circuit-breaker)
19. [Retry pattern](https://learn.microsoft.com/en-us/azure/architecture/patterns/retry)
20. [Competing Consumers](https://learn.microsoft.com/en-us/azure/architecture/patterns/competing-consumers)
21. [Deployment Stamps](https://learn.microsoft.com/en-us/azure/architecture/patterns/deployment-stamp)
22. [Service Bus prefetch](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-prefetch)
23. [Service Bus message transfers](https://learn.microsoft.com/en-us/azure/service-bus-messaging/message-transfers-locks-settlement)
24. [Service Bus throttling](https://learn.microsoft.com/en-us/azure/service-bus-messaging/service-bus-throttling)
25. [API Management rate-limit-by-key](https://learn.microsoft.com/en-us/azure/api-management/rate-limit-by-key-policy)
26. [EF Core efficient querying](https://learn.microsoft.com/en-us/ef/core/performance/efficient-querying)
27. [EF Core transactions](https://learn.microsoft.com/en-us/ef/core/saving/transactions)
28. [SQL Server locking and row versioning](https://learn.microsoft.com/en-us/sql/relational-databases/sql-server-transaction-locking-and-row-versioning-guide)
29. [SQL sp_getapplock](https://learn.microsoft.com/en-us/sql/relational-databases/system-stored-procedures/sp-getapplock-transact-sql)
30. [SQL connection pooling](https://learn.microsoft.com/en-us/sql/connect/ado-net/sql-server-connection-pooling)
31. [.NET metrics](https://learn.microsoft.com/en-us/dotnet/core/diagnostics/metrics-instrumentation)
32. [ASP.NET Core integration tests](https://learn.microsoft.com/en-us/aspnet/core/test/integration-tests?view=aspnetcore-10.0)
33. [Redis rate limiter](https://redis.io/docs/latest/develop/use-cases/rate-limiter/)
34. [Redis algorithm comparison](https://redis.io/learn/howtos/ratelimiting/)
35. [Redis INCR](https://redis.io/docs/latest/commands/incr/)
36. [Redis TIME](https://redis.io/docs/latest/commands/time/)
37. [Redis EVAL](https://redis.io/docs/latest/commands/eval/)
38. [Redis scripting](https://redis.io/docs/latest/develop/programmability/eval-intro/)
39. [Redis Cluster specification](https://redis.io/docs/latest/operate/oss_and_stack/reference/cluster-spec/)
40. [Redis replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/)
41. [Redis eviction](https://redis.io/docs/latest/develop/reference/eviction/)
42. [Redis WAIT](https://redis.io/docs/latest/commands/wait/)
43. [StackExchange.Redis basics](https://stackexchange.github.io/StackExchange.Redis/Basics.html)
44. [Polly rate limiter](https://www.pollydocs.org/strategies/rate-limiter.html)
45. [Polly retry](https://www.pollydocs.org/strategies/retry.html)
46. [Polly timeout](https://www.pollydocs.org/strategies/timeout.html)
47. [RFC 6585 HTTP 429](https://www.rfc-editor.org/rfc/rfc6585.html)
48. [RFC 9110 HTTP semantics](https://www.rfc-editor.org/rfc/rfc9110.html)
49. [RFC 9113 HTTP/2](https://www.rfc-editor.org/rfc/rfc9113.html)
50. [RFC 9000 QUIC](https://www.rfc-editor.org/rfc/rfc9000.html)
51. [RFC 9293 TCP](https://www.rfc-editor.org/rfc/rfc9293.html)
52. [Reactive Streams specification](https://www.reactive-streams.org/)
53. [Google SRE handling overload](https://sre.google/sre-book/handling-overload/)
54. [Google SRE cascading failures](https://sre.google/sre-book/addressing-cascading-failures/)
55. [Netflix concurrency limits](https://github.com/Netflix/concurrency-limits)
56. [RabbitMQ consumer prefetch](https://www.rabbitmq.com/docs/consumer-prefetch)
57. [OpenTelemetry .NET](https://opentelemetry.io/docs/languages/dotnet/)
58. [Testcontainers .NET](https://dotnet.testcontainers.org/)
59. [BenchmarkDotNet](https://benchmarkdotnet.org/)
60. [k6 constant arrival rate](https://grafana.com/docs/k6/latest/using-k6/scenarios/executors/constant-arrival-rate/)
